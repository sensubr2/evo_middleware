/******************************************************************************
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Service Provider Referemce API implementation
*  Task/Module Name    : SP MIDDLEWARE
*  File Name           : vwss_sp_middleware_resp.c
*  Author              :
*  Originated          : 29-March-2018
*
*  Description         : This file provides the response for interfaces needed for internal usage
*
******************************************************************************/

    /* CMCF Includes */
#include "systemconfig_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemutil_thread.h"
#include "systemutil_dlist.h"
#include "systemitc_api.h"
#include "systemtime.h"
#include "systemlang.h"
#include "dbengine_api.h"
#include "systemutil_json.h"
#include "threadpool_api.h"

#include "vwsc_common.h"
#include "device.h"
#include "xtv1_037.h"
#include "suppress.h"

#include "apitype.h"
#include "apisvm.h"
#include "ucos.h"
#include "apievent.h"
#include "apisienq.h"
#include "apiplay.h"
#include "apirtc.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apimodem.h"
#include "apidev.h"
#include "apicontext.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apioig.h"
#include "apierror.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_ffs.h"
#include "locator.h"
#include "apidld.h"
#include "content_util.h"

#include "dvb.h"
#include "coretask.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "service_common.h"
#include "apidlddg.h"
/* APP ENGINE INCLUDES */
#include "appbase.h"
#include "streamstate.h"
#include "parental.h"
#include "remoteaction.h"
#include "transportstream.h"
#include "videoguard.h"
#include "dvbsim.h"
#include "storage.h"
#include "vws_mem.h"
#include "dvbeim.h"
#include "purchase.h"
#include "storage.h"
#include "storage_api.h"
#include "context.h"
#include "diagnostics.h"
#include "stream.h"
#include "system.h"
#include "xtvcontrol.h"
#include "appip.h"
#include "ip.h"
#include "pluggabledevice.h"
#include "xtvpluggabledevice.h"
#include "dcssprgm.h"
#include "networksearch.h"
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
#include "wifi.h"
#endif

#ifdef ENABLE_DRM_SUPPORT
#include "apicagen.h"
#include "sac_support.h"
#include "vgc_drm.h"
#include "vg_common.h"
#include "vg_drm.h"
#include "vg_dsam.h"
#include "vgc_dsam.h"
#endif

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

    /* VWSS includes */
#include "vws_json.h"
#include "vwss_api.h"
#include "vwss_req_types.h"
#include "vwss_api_types.h"
#include "vwss_diag.h"
#include "vwss_common.h"
#include "vwss_util.h"
#include "vwss_sp.h"
#include "vwss_sp_util.h"
#include "vwss_sp_common.h"
#include "vwss_conv.h"
#include "vws_platform.h"
#include "vwss_sp_middleware_api.h"
#include "vwss_sp_ref_devices.h"
#ifdef ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT
#include "hdivideo.h"
#include "dldcore.h"
#endif

#ifdef FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT
#include "apimhsi.h"
#include "ibsi.h"
#endif /* FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT */

/* data provider includes */
#include "dp_db_planner.h"

#include "nwm.h"
#include "vws_ref_error.h"

#ifdef ENABLE_CLOUD_SYNC_SEK_UPDATE
#include "dp_db_service.h"
#include "sek_update.h"
#endif

#ifdef ENABLE_THUMBNAIL_SCRUBBING
#include "tnl_api.h"
#endif

#ifdef ENABLE_GENERIC_QR_CODE_ENCODE
#include "qrcode.h"
#endif /* ENABLE_GENERIC_QR_CODE_ENCODE */

#ifdef ENABLE_CLOUD_LOGGING
#include "cloud_logger_client.h"
#include "cloud_logger_common.h"
#endif /* ENABLE_CLOUD_LOGGING */

static char *ServiceListStatus[] =
{
    "NOT_AVAILABLE",
    "SUCCESS",
    "TIME_OUT",
    "TIME_OUT_SAC_FAILURE",
    "UPDATE"
};

static UBYTE *system_state[] = { "NONE", "LIVE", "PVR" };
static UBYTE *cloud_sync_state[] = { "none", "success", "failed", "pending" };

#ifdef FEATURE_IP_SUPPORT
static SPPingTMSStatusCallback f_SPPingStatusCBHandler = NULL;;
static void PingRequestAppEngCallbackFun(PING_HANDLE handle, ULONG round_trip_time,
            PING_STATUS ping_status, PING_ERROR_CODE error_code);
#endif /* FEATURE_IP_SUPPORT */

#ifdef ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT
static SYSTEM_STATUS GetDownloadParameters(VWS_JSON_Context_t *json_resp,
        UBYTE manufacturer_id, UBYTE hardware_id, UBYTE model_id);
static SYSTEM_STATUS MapDownloadModeAndAddJson(VWS_JSON_Context_t *json_resp, UBYTE download_mode);
static SYSTEM_STATUS MapDownloadTypeAndAddJson(VWS_JSON_Context_t *json_resp, UBYTE download_type);
static SYSTEM_STATUS AddDownloadPathToJson(VWS_JSON_Context_t *json_resp,
                        UBYTE manufacturer_id, UBYTE hardware_id, UBYTE model_id);
static SYSTEM_STATUS AddDownloadLinkToJson(VWS_JSON_Context_t *json_resp, const char *name, const char *href);
#endif /* ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT */

#ifdef FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT
static SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessDBInfoReq(
                        SP_MIDDLEWARE_API_CONTEXT *ctx);
static SYSTEM_STATUS GetDBInfoAndFrameJSON(VWS_JSON_Context_t *json_resp, UBYTE *lang_code);
static SYSTEM_STATUS GetDBFileListAndFrameJson(VWS_JSON_Context_t *json_resp,
                        char * dir_db_name, IBSI_DIR_DB_TYPE db_type, UBYTE *lang_code);
#endif /* FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT */

#ifdef ENABLE_MGW_IPC_TIME_SUPPORT
static SYSTEM_STATUS ProcessDateandTimeReq(
                        SP_MIDDLEWARE_API_CONTEXT *ctx);
static SYSTEM_STATUS GetCurrentDateAndTimeAndFrameJSON(SP_MIDDLEWARE_API_CONTEXT *ctx);
static SYSTEM_STATUS GetDateAndTimeAndFrameJSON(VWS_JSON_Context_t *json_resp);

#endif /* ENABLE_MGW_IPC_TIME_SUPPORT */
static SYSTEM_STATUS ProcessServiceListStatusReq(SP_MIDDLEWARE_API_CONTEXT *ctx);
static SYSTEM_STATUS ProcessDeviceModeReq(SP_MIDDLEWARE_API_CONTEXT *ctx);
static SYSTEM_STATUS ProcessGetConnectionStateReq(SP_MIDDLEWARE_API_CONTEXT *ctx);
static SYSTEM_STATUS ProcessGetCloudSyncStatus(SP_MIDDLEWARE_API_CONTEXT *ctx);
static STATUS CheckCloudSyncBit(USHORT sync_flag);
static SYSTEM_STATUS ProcessGetUheServerListReq(SP_MIDDLEWARE_API_CONTEXT *ctx, VWSC_SERVER_TYPE server_type);
static SYSTEM_STATUS ProcessGetAdReportingDiagnosticInfoAndFrameJson(SP_MIDDLEWARE_API_CONTEXT *ctx);
static SYSTEM_STATUS AddXPVRDiagsToABRDiagnosticsJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS ProcessGetAppDataFileAndFrameJson(SP_MIDDLEWARE_API_CONTEXT *ctx);
static SYSTEM_STATUS ProcessGetSwDownloadAvailableStatusReq(SP_MIDDLEWARE_API_CONTEXT *ctx);
#ifdef ENABLE_THUMBNAIL_SCRUBBING
static SYSTEM_STATUS FrameThumbnailResp(SP_MIDDLEWARE_API_CONTEXT *ctx,TNL_DECODE_RESP *decode_resp);
static SYSTEM_STATUS ProcessGetTrickmodeDiagnosticInfoAndFrameJson(SP_MIDDLEWARE_API_CONTEXT *ctx);
static SYSTEM_STATUS AddThumbnailDiagnosticsInfoToJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS FrameThumbnailIframeSegmentInfoPerPeriodToJson(VWS_JSON_Context_t *json_resp, uint32_t iframe_init_count, TNL_IFRAME_INFO_PER_PERIOD *iframe_info_per_period);
#endif /* ENABLE_THUMBNAIL_SCRUBBING */
static SYSTEM_STATUS ProcessGetCloudLoggerReq(SP_MIDDLEWARE_API_CONTEXT *ctx);
static SYSTEM_STATUS ProcessGetVoiceAssistantDiagnosticsReq(SP_MIDDLEWARE_API_CONTEXT *ctx);
static SYSTEM_STATUS FormatVskReceivedTimeAndAddJson(
                                    VWS_JSON_Context_t  *json_resp,
                                    NDS_TIME            last_vsk_received_time);
static SYSTEM_STATUS MapMqttConnectionErrorAndAddJson(
                                                VWS_JSON_Context_t      *json_resp,
                                                VC_MQTT_CONNECT_ERROR   mqtt_connect_error);
static SYSTEM_STATUS MapMqttConnectionStateAndAddJson(
                                                VWS_JSON_Context_t      *json_resp,
                                                VC_MQTT_CONNECT_STATE   mqtt_connect_state);
static SYSTEM_STATUS MapMqttStateAndAddJson(VWS_JSON_Context_t  *json_resp,
                                                     VC_MQTT_STATE        mqtt_state);
static SYSTEM_STATUS MapVSKStatusAndAddJson(VWS_JSON_Context_t    *json_resp,
                                                     VC_VSK_SESSION_STATE  vsk_status);

SYSTEM_STATUS VWSS_SP_Middlware_API_ExecAndFrameJSONResp(SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    if ((!ctx) && !(ctx->request_params))
    {
        VWSS_LOG_ERROR(("VWSS_SP_Middlware_API_ExecAndFrameJSONResp Invalid parameters failed.."));
        return status;
    }

    if (ctx->request_params->method_code == HTTP_GET)
    {
        switch(ctx->ref_mw_req_type)
        {
#ifdef ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT
            case MIDDLEWARE_API_REQ_TYPE_BOOTSTRAP:
                status = VWSS_SP_Middleware_API_ProcessBootstrapReq(ctx);
                VWSS_LOG_INFO(("VWSS_SP_Middleware_API_ProcessBootstrapReq  status[0x%x]",status));
                break;
#endif /* ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT */
#ifdef FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT
            case MIDDLEWARE_API_REQ_TYPE_DB_INFO:
                status = VWSS_SP_Middleware_API_ProcessDBInfoReq(ctx);
                VWSS_LOG_INFO(("VWSS_SP_Middleware_API_ProcessDBInfoReq status[0x%x]",status));
                break;
#endif /* FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT */
#ifdef ENABLE_MGW_IPC_TIME_SUPPORT
            case MIDDLEWARE_API_REQ_TYPE_TIME:
                status = ProcessDateandTimeReq(ctx);
                VWSS_LOG_INFO(("ProcessDateandTimeReq status[0x%x]",status));
                break;
#endif /* ENABLE_MGW_IPC_TIME_SUPPORT */
            case MIDDLEWARE_API_REQ_TYPE_SERVICE_LIST_STATUS:
                status = ProcessServiceListStatusReq(ctx);
                VWSS_LOG_INFO(("ProcessServiceListStatusReq status[0x%x]",status));
                break;
            case MIDDLEWARE_API_REQ_TYPE_DEVICE_MODE:
                status = ProcessDeviceModeReq(ctx);
                VWSS_LOG_INFO(("ProcessDeviceModeReq status[0x%x]",status));
                break;
            case MIDDLEWARE_API_REQ_TYPE_CONNECTION_STATE:
                status = ProcessGetConnectionStateReq(ctx);
                VWSS_LOG_INFO(("ProcessGetConnectionStateReq status[0x%x]",status));
                break;
            case MIDDLEWARE_API_REQ_TYPE_CLOUD_SYNC_STATUS:
                status = ProcessGetCloudSyncStatus(ctx);
                VWSS_LOG_INFO(("ProcessGetCloudSyncStatus status[0x%x]",status));
                break;
            case MIDDLEWARE_API_REQ_TYPE_UHE_SERVER_LIST:
                status = ProcessGetUheServerListReq(ctx, VWSC_SERVER_CSDS);
                VWSS_LOG_INFO(("ProcessGetUheServerListReq status[0x%x]",status));
                break;
            case MIDDLEWARE_API_REQ_TYPE_XPVR_AD_REPORTING_DIAGNOSTICS:
                status = ProcessGetAdReportingDiagnosticInfoAndFrameJson(ctx);
                VWSS_LOG_INFO(("ProcessGetAdReportingDiagnosticInfoAndFrameJson status[0x%x]",status));
                break;
#ifdef ENABLE_THUMBNAIL_SCRUBBING
            case MIDDLEWARE_API_REQ_TYPE_TRICKMODE_DIAGNOSTICS:
                status = ProcessGetTrickmodeDiagnosticInfoAndFrameJson(ctx);
                VWSS_LOG_INFO(("ProcessGetTrickmodeDiagnosticInfoAndFrameJson status[0x%x]",status));
                break;
#endif /* ENABLE_THUMBNAIL_SCRUBBING */
            case MIDDLEWARE_API_REQ_TYPE_APP_DATA_FILE:
                status = ProcessGetAppDataFileAndFrameJson(ctx);
                VWSS_LOG_INFO(("ProcessGetAppDataFileAndFrameJson status[0x%x]",status));
                break;
            case MIDDLEWARE_API_REQ_TYPE_SW_DOWNLOAD_AVAILABLE_STATUS:
                status = ProcessGetSwDownloadAvailableStatusReq(ctx);
                VWSS_LOG_INFO(("ProcessGetSwDownloadAvailableStatusReq status[0x%x]",status));
                break;
            case MIDDLEWARE_API_REQ_TYPE_CLOUD_LOGGER:
                status = ProcessGetCloudLoggerReq(ctx);
                VWSS_LOG_INFO(("ProcessGetCloudLoggerReq status[0x%x]",status));
                break;
            case MIDDLEWARE_API_REQ_TYPE_VOICE_ASSISTANCE_DIAGNOSTICS:
                status = ProcessGetVoiceAssistantDiagnosticsReq(ctx);
                VWSS_LOG_INFO(("ProcessGetVoiceAssistantDiagnosticsReq status[0x%x]",status));
                break;
            default:
                break;
        }
    }
    else if ((ctx->request_params->method_code == HTTP_POST) || (ctx->request_params->method_code == HTTP_PUT))
    {
        if (f_mw_api_req_hander[ctx->ref_mw_req_type].req_handler)
        {
            status = f_mw_api_req_hander[ctx->ref_mw_req_type].req_handler(ctx);
        }
        VWSS_LOG_INFO(("VWSS_SP_Middlware_API_ExecAndFrameJSONResp  status[0x%x]",status));
    }
    else if (ctx->request_params->method_code == HTTP_DELETE)
    {
        switch(ctx->ref_mw_req_type)
        {
            case MIDDLEWARE_API_REQ_TYPE_QR_CODE:
                status = VWSS_SP_Middleware_API_ProcessDeleteQRCode(ctx);
                VWSS_LOG_INFO(("VWSS_SP_Middleware_API_ProcessDeleteQRCode status[0x%x]",status));
                break;
            default:
                VWSS_LOG_ERROR(("VWSS_SP_Middlware_API_ExecAndFrameJSONResp [%d] request not supported [0x%x]",ctx->ref_mw_req_type));
                break;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessManageConnectionReq(SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

#ifdef ALIGN_WITH_OVP /* cannot proceed if NWM is not available*/
    if (!ctx)
    {
        VWSS_LOG_ERROR(("Invalid Parameter"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        if(SYSTEM_STATUS_OK != VWS_NWM_SetConnectionMode(ctx->payload_params.connection_params.enable_connection, ctx->payload_params.connection_params.persist_state))
        {
            VWSS_LOG_ERROR(("VWS_NWM_SetConnectionMode failed"));
        }
        else
        {
            VWS_JSON_SendHttpResponse(&(ctx->request_params->response_callback), ctx->request_params->user_data,HTTP_STATUS_CODE_200, "", NULL);
             status = VWSS_API_STATUS_OK;
        }
    }
#endif

    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessSwDownloadAction(SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS                   status = VWSS_API_STATUS_OK;
    DOWNLOAD_EMM_OPERATION_PARAM    emm_param = {0};
    NDS_TIME                        nds_time = {0};

    VWSS_LOG_FN_ENTRY();

    if (!ctx)
    {
        VWSS_LOG_ERROR(("Invalid Parameter"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        switch (ctx->payload_params.sw_dwld_action_params.download_command)
        {
            case SW_DOWNLOAD_ACTION_TRIGGER_EMM:
                /* Trigger software download EMM */
                if(APIInitiateSoftwareDownload(ctx->payload_params.sw_dwld_action_params.download_type,
                                                ctx->payload_params.sw_dwld_action_params.download_version,
                                                SW_DWLD_NORMAL) != OK)
                {
                    VWSS_LOG_ERROR(("APIInitiateSoftwareDownload Failed"));
                }
                break;
            case SW_DOWNLOAD_ACTION_RESET_EMM:
                /* Cancel the software download request */
                if(APICancelSoftwareDownload() != OK)
                {
                    VWSS_LOG_ERROR(("APICancelSoftwareDownload Failed"));
                }
                /* Clear the download EMM info from persistence */
                if(APIDownloadEMMPerformOperation(DOWNLOAD_EMM_INFO_REMOVE, NULL) != OK)
                {
                    VWSS_LOG_ERROR(("APIDownloadEMMPerformOperation Failed"));
                }
                break;
            case SW_DOWNLOAD_ACTION_SNOOZE_TIME:
                /* Perform snooze operation */
                APIGetUtcNdsCurrentTime(&nds_time);
                emm_param.emm_snooze_time = (nds_time.mutc + ctx->payload_params.sw_dwld_action_params.snooze_duration) * MILLISECS_PER_SEC;
                if (APIDownloadEMMPerformOperation(DOWNLOAD_EMM_HANDLE_SNOOZE_TIMER, &emm_param) != OK)
                {
                    VWSS_LOG_ERROR(("Software download snooze timer already running"));
                }
                else
                {
                    /* Notify Engine that software download popup is shown */
                    ENGAPISystemSetSoftwareDownloadState(TRUE);
                }
                break;
             default:
                status = VWSS_API_STATUS_INVALID_PARAMETER;
                break;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessStorageDeviceRemovalReq(SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    SYSTEM_STATUS xstatus = ERROR;
    VWSS_LOG_FN_ENTRY();

    VWSS_LOG_INFO(("VWSS_SP_Middleware_API_ProcessStorageDeviceRemovalReq"));

    xstatus = XTVPLUGGABLEDEVICE_RemoveStorageDevice();
    if(XSTATUS_OK == xstatus || XSTATUS_ASYNCHRONOUS == xstatus)
    {
        VWSS_LOG_ERROR(("XTVPLUGGABLEDEVICE_RemoveStorageDevice SUCCESS"));
    }
    else
    {
        VWSS_LOG_ERROR(("XTVPLUGGABLEDEVICE_RemoveStorageDevice Failed"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessDcssTSScanReq(SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE lnb_mode = 0;

    VWSS_LOG_FN_ENTRY();

    if (!ctx)
    {
        VWSS_LOG_ERROR(("Invalid Parameter"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }
    if (OK != ENGAPIStorageGetLNBMode(&lnb_mode))
    {
        VWSS_LOG_ERROR(("ENGAPIStorageGetLNBMode failed"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else if (lnb_mode != SUPER_LNB_DEVICE){
        VWSS_LOG_ERROR(("The Current LNB Mode is not DCSS. Operation Not Permitted"));
        status = VWSS_API_STATUS_FORBIDDEN_NOT_SUPPORTED;
    }
    else
    {
        switch (ctx->payload_params.settings_params.dcss_ts_scan_action)
        {
#ifdef FEATURE_DCSS_REPROGRAMMING
        case MW_API_PLATFORM_LNB_SETTINGS_DCSS_TS_SCAN_ACTION_START:
            if (OK != ENGAPIDCSSStartTSScan())
            {
                VWSS_LOG_ERROR(("Failed for ENGAPIDCSSStartTSScan"));
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            }
            break;

        case MW_API_PLATFORM_LNB_SETTINGS_DCSS_TS_SCAN_ACTION_STOP:
            if (OK != ENGAPINetworkSearchStopSearch())
            {
                VWSS_LOG_ERROR(("Failed for ENGAPIDCSSStopReProgramming"));
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            }
            break;
#endif
        default:
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
        }
    }
Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessTriggerDrmActivateReq(SP_MIDDLEWARE_API_CONTEXT *ctx)
{
#ifdef ENABLE_DRM_SUPPORT
    VGC_DSAM_STATUS dsam_status = VGC_DSAM_STATUS_OK;
    uint32_t drm_handle = VGC_DSAM_INVALID_OBJECT_HANDLE;
    VGDRM_SAC_STATUS_INFO sac_status = {0};
#endif
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

#ifdef ENABLE_DRM_SUPPORT
    sac_status.sac_error_type = VGDRM_SAC_STATUS_DOWN;
    VGDRM_Support_GetSACStatus(&sac_status);
    VWSS_LOG_INFO(("VWSS_SP_Middleware_API_ProcessTriggerDrmActivateReq:: sac_status %d", sac_status));

    if (VGDRM_SAC_STATUS_OK != sac_status.sac_error_type)
    {
        VGDRM_Support_GetActivationObjectHandle(&drm_handle);
        if (VGC_DSAM_INVALID_OBJECT_HANDLE != drm_handle)
        {
            dsam_status = VGC_DSAM_Activation_PerformOperation(drm_handle, VGC_DSAM_OPERATION_TYPE_FULL_REACTIVATE);
            VWSS_LOG_INFO(("VGC_DSAM_Activation_PerformOperation -- dsam_status %d", dsam_status));

            if (dsam_status != VGC_DSAM_STATUS_OK)
            {
                VWSS_LOG_ERROR(("DRM Reactivation during HUB launch in TLC was failed"));
                status = VWSS_API_STATUS_ERROR;
            }
        }
        else
        {
            status = VWSS_API_STATUS_ERROR;
        }
    }
#endif

    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessTriggerCloudConnectivityReq(SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

#ifdef ALIGN_WITH_OVP /* cannot proceed if NWM is not available*/
    if (!ctx)
    {
        VWSS_LOG_ERROR(("Invalid Parameter"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    status = PostEventToVWSNWMThread(VWS_NWM_EVENT_USER_RETRY_CONNECTION, NULL,0);

    if (!SYSTEM_STATUS_IS_OK(status))
    {
        VWSS_LOG_ERROR(("PostEventToVWSNWMThread failed, status = %d ", status));
        goto Exit;
    }
    else
    {
        VWSS_LOG_INFO(("PostEventToVWSNWMThread success, status = %d ", status));
    }

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject for Empty string fetch failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp, "")))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for Empty string failed."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject for Empty string fetch failed.."));
    }

Exit:
#endif /* ALIGN_WITH_OVP */
    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessCheckCloudServerStatusReq(SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

#ifdef ALIGN_WITH_OVP /* cannot proceed if NWM is not available*/
    if (!ctx)
    {
        VWSS_LOG_ERROR(("Invalid Parameter"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    status = PostEventToVWSNWMThread(VWS_NWM_EVENT_REQUEST_WAITING_ROOM_STATUS, NULL,0);

    if (!SYSTEM_STATUS_IS_OK(status))
    {
        VWSS_LOG_ERROR(("PostEventToVWSNWMThread failed, status = %d ", status));
        goto Exit;
    }
    else
    {
        VWSS_LOG_INFO(("PostEventToVWSNWMThread success, status = %d ", status));
    }

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject for Empty string fetch failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp, "")))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for Empty string failed."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject for Empty string fetch failed.."));
    }

Exit:
#endif /* ALIGN_WITH_OVP */
    VWSS_LOG_FN_EXIT(status);
    return status;
}


SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessActivateDevice(SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    VWSS_LOG_FN_ENTRY();
    VWSS_LOG_INFO(("VWSS_SP_PostActivateDeviceInfo  Posting to APP task for activate device  "));
    if(OSQEasyPost(NULL,0,APP_EV_QUEUE,OSGetTaskID(),APP_TASK,EV_VWSS_DEVICE_ACTIVATION_HTTP_REQUEST))
    {
        VWSS_LOG_ERROR(("Post EV_VWSS_DEVICE_ACTIVATION_HTTP_REQUEST to Engine failed = [%x] ", status));
    }
    else
    {
        VWSS_LOG_INFO(("post EV_VWSS_DEVICE_ACTIVATION_HTTP_REQUEST to app task success"));
        status = VWSS_API_STATUS_OK;
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_SP_Middleware_API_DecodeThumbnail(SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
#ifdef ENABLE_THUMBNAIL_SCRUBBING
    STATUS plyr_status = NOT_OK;
    TNL_DCANDCL_REQ decode_clnp_req = {0};
    TNL_DECODE_RESP *decode_resp = NULL;
#endif

    VWSS_LOG_FN_ENTRY();

#ifdef ENABLE_THUMBNAIL_SCRUBBING
    if (ctx->payload_params.thumbnail_params.is_valid_param)
    {
        switch (ctx->payload_params.thumbnail_params.command)
        {
            case TND_DCANDCL:
            {
                decode_clnp_req.del_start_segment = ctx->payload_params.thumbnail_params.del_start_segment;
                decode_clnp_req.del_segment_count = ctx->payload_params.thumbnail_params.del_segment_count;
                /* Fall through is intentional. Do Not break. */
            }

            case TND_DECODE:
            {
                decode_clnp_req.start_segment = ctx->payload_params.thumbnail_params.start_segment;
                decode_clnp_req.segment_count = ctx->payload_params.thumbnail_params.segment_count;
                decode_clnp_req.frame_limit = ctx->payload_params.thumbnail_params.frame_limit;
                if(decode_clnp_req.segment_count > 0)
                {
                    decode_resp = (TNL_DECODE_RESP *)VWS_alloc(decode_clnp_req.segment_count * sizeof(TNL_DECODE_RESP));
                    if(decode_resp != NULL)
                    {
                        plyr_status = Player_DecodeAndCleanUp_Thumbnail(&decode_clnp_req,decode_resp);
                        if(OK != plyr_status)
                        {
                            VWSS_LOG_ERROR(("Player_DecodeAndCleanUp_Thumbnail()  failed with status = [%d] ", plyr_status));
                            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                        }
                    }
                    else
                    {
                        VWSS_LOG_ERROR(("Player_DecodeAndCleanUp_Thumbnail()  malloc failed with status = [%d] ", plyr_status));
                        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                    }
                }
                else
                {
                    status = VWSS_API_STATUS_INVALID_PARAMETER;
                }
            }
            break;

            case TND_CLEANUP:
            {
                decode_clnp_req.del_start_segment = ctx->payload_params.thumbnail_params.del_start_segment;
                decode_clnp_req.del_segment_count = ctx->payload_params.thumbnail_params.del_segment_count;

                plyr_status = Player_DecodeAndCleanUp_Thumbnail(&decode_clnp_req,decode_resp);
                if(OK != plyr_status)
                {
                    VWSS_LOG_ERROR(("Player_Delete_Thumbnail()  failed with status = [%d] ", plyr_status));
                    status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                }
            }
            break;

            default:
            {
                status = VWSS_API_STATUS_INVALID_PARAMETER;
            }
            break;
        }
    }
    else
    {
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }

    /* Frame JSON response with pos,indx,url for requests with decode */
    if ( (status == VWSS_API_STATUS_OK) && \
        ( (ctx->payload_params.thumbnail_params.command == TND_DECODE) || (ctx->payload_params.thumbnail_params.command == TND_DCANDCL)) )
    {
        status = FrameThumbnailResp(ctx,decode_resp);
    }

    if(decode_resp)
    {
        VWS_free(decode_resp);
        decode_resp = NULL;
    }
#else
    VWSS_LOG_ERROR(("Player_DecodeAndCleanUp_Thumbnail()  FEATURE NOT ENABLED "));
    status = VWSS_API_STATUS_FORBIDDEN_NOT_SUPPORTED;
#endif

    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessTriggerEmmPull(SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    STATUS        eng_status = ERROR;
    USHORT        casm_status = ERROR;

    VWSS_LOG_FN_ENTRY();

    VWSS_LOG_INFO(("Calling ENGAPIVideoguardInitiateCACallback from ProcessTriggerEmmPul"));
    if(OK == (eng_status = ENGAPIVideoguardInitiateCACallback(
        EPG_REPORTBACK_TYPE_NONE, (void*)NULL, &casm_status)))
    {
        VWSS_LOG_INFO(("ProcessTriggerEmmPull success casm_status[0x%x]", casm_status));
        status = VWSS_API_STATUS_OK;
    }
    else
    {
        VWSS_LOG_ERROR(("ProcessTriggerEmmPull failed casm_status[0x%x] eng_status[0x%x]",
            casm_status, eng_status));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessTriggerCloudLog(SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS      status = VWSS_API_STATUS_FORBIDDEN_NOT_SUPPORTED;
#ifdef ENABLE_CLOUD_LOGGING
    CL_Client_Status   cl_status = CLOUD_LOGGER_CLIENT_STATUS_FAILED;
    size_t payload_len = 0;
    VWSS_LOG_FN_ENTRY();

    /* If CLOUD_LOGGING is not defined
        then status is initialized with VWSS_API_STATUS_FORBIDDEN_NOT_SUPPORTED */
    /* If CLOUD_LOGGING is defined
        then status is initialized with VWSS_API_STATUS_INTERNAL_SERVER_ERROR */
    status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;

    /* Validate CTX is not NULL */
    if (!ctx)
    {
        VWSS_LOG_ERROR(("VWSS_SP_Middleware_API_ProcessTriggerCloudLog Invalid parameters CTX is NULL failed.."));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
        return status;
    }
    /* Validate Scenario Name is not Empty */
    if (ctx->payload_params.trigger_cloud_log_params.scenario_name[0] == '\0')
    {
        VWSS_LOG_ERROR(("VWSS_SP_Middleware_API_ProcessTriggerCloudLog Invalid parameters scenario name empty failed.."));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
        return status;
    }
    VWSS_LOG_INFO(("EPGAPP_PROCESS_NAME:%s ctx->payload_params.trigger_cloud_log_params.scenario_name:%s",
                    EPGAPP_PROCESS, ctx->payload_params.trigger_cloud_log_params.scenario_name));

    payload_len = strnlen_s( (const char *)ctx->payload_params.trigger_cloud_log_params.scenario_name,
                            VWS_TEMP_STRING_LENGTH_32B);

    VWSS_LOG_INFO(("Calling CloudloggerClient_notify_logController with payload_len:%zu",payload_len ));

    cl_status = CloudloggerClient_notify_logController(EPGAPP_PROCESS,
                                                       TRIGGER_REASON_ERROR_DETECTION,
                                                       ctx->payload_params.trigger_cloud_log_params.scenario_name,
                                                       payload_len);
    if (CLOUD_LOGGER_CLIENT_STATUS_SUCCESS != cl_status)
    {
        VWSS_LOG_ERROR(("CloudloggerClient_notify_logController failed status:[0x%x]",cl_status));
        /* status will be returned as  VWSS_API_STATUS_INTERNAL_SERVER_ERROR  */
    }
    else
    {
        VWSS_LOG_INFO(("CloudloggerClient_notify_logController success"));
        status = VWSS_API_STATUS_OK;
    }
    VWSS_LOG_FN_EXIT(status);
 #endif /*   ENABLE_CLOUD_LOGGING  */
    return status;
}

SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessGenerateQRCode(SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    STATUS        eng_status = ERROR;
#ifdef ENABLE_GENERIC_QR_CODE_ENCODE
    QRCODE_REQUEST_PARAM qr_code_req_param = {0};
#endif /* ENABLE_GENERIC_QR_CODE_ENCODE */
    VWSS_LOG_FN_ENTRY();

    VWSS_LOG_INFO(("VWSS_SP_Middleware_API_ProcessGenerateQRCode called"));

    if(( ctx->payload_params.qr_code_params.qr_data ) &&
       ( ctx->payload_params.qr_code_params.qr_data_length > 0 ))/* Just to avoid any raise condition */
    {
#ifdef ENABLE_GENERIC_QR_CODE_ENCODE
        qr_code_req_param.request_type = VWSS_SP_QR_CODE_MW_REQ_TYPE_EPG_DATA;
        qr_code_req_param.data_payload = ctx->payload_params.qr_code_params.qr_data;
        qr_code_req_param.data_length = ctx->payload_params.qr_code_params.qr_data_length;
        qr_code_req_param.image_width = ctx->payload_params.qr_code_params.qr_image_width;
        qr_code_req_param.image_height = ctx->payload_params.qr_code_params.qr_image_height;

        if( OK == ( eng_status = ENGAPIRequestQRCodeEx( &qr_code_req_param ) ) )
        {
            VWSS_LOG_INFO(("ENGAPIRequestQRCodeEx success..!"));
            status = VWSS_API_STATUS_OK;
        }
        else
        {
            VWSS_LOG_ERROR(("ENGAPIRequestQRCodeEx failed status[0x%x]",eng_status));
        }
#else
        {
            status = VWSS_API_STATUS_FORBIDDEN_NOT_SUPPORTED;
            VWSS_LOG_ERROR(("QR COde Feature is not Enabled this API should not be called return status[0x%x]",status ));
        }
#endif /* ENABLE_GENERIC_QR_CODE_ENCODE */

        VWS_free(ctx->payload_params.qr_code_params.qr_data);
        ctx->payload_params.qr_code_params.qr_data = NULL;
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}


#ifdef FEATURE_IP_SUPPORT
SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessPingHostReq
        (SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    SYSTEM_STATUS sys_status = ERROR;

    VWSS_LOG_FN_ENTRY();

    if(!SYSTEM_STATUS_IS_OK(sys_status = ENGAPIIPPingRemoteHost(
        (const BYTE *)ctx->payload_params.ping_params.host_name,
            ctx->payload_params.ping_params.timeout,
                ctx->payload_params.ping_params.max_retries,
                    PingRequestAppEngCallbackFun,
                        &ctx->payload_params.ping_params.ping_handle)))
    {
        VWSS_LOG_ERROR(("ENGAPIIPPingRemoteHost failed status[0x%x]",sys_status));
    }
    else if(!SYSTEM_STATUS_IS_OK (status = VWS_JSON_StartObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject PING failed status[0x%x]",status));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(&ctx->json_resp,
        MW_API_PING_REQUEST_HANDLE, ctx->payload_params.ping_params.ping_handle)))
    {
        VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON PING failed status[0x%x]",status));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject PING failed status[0x%x]",status));
    }
    else
    {
        VWSS_LOG_INFO(("ENGAPIIPPingRemoteHost success pingHandle[0x%x] ",
            ctx->payload_params.ping_params.ping_handle));
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS SP_RegisterTMSPingStatusHandler(SPPingTMSStatusCallback handler)
{
    VWSS_LOG_FN_ENTRY();

    if(handler)
        f_SPPingStatusCBHandler = handler;

    return (SYSTEM_STATUS_OK);
}
#endif /* FEATURE_IP_SUPPORT */

SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessCloudSyncFlagsReq(SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS               status = VWSS_API_STATUS_ERROR;
    NVRAM_GENERAL_SETTINGS_EX   general_settings = {0};
    BOOLEAN                     update_flag = TRUE;

    VWSS_LOG_FN_ENTRY();

    if (!ctx)
    {
        VWSS_LOG_ERROR(("Invalid Parameter"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else
    {
        /**
         * Before any user profile operation,
         * profile_flag will be called with true and once profile added/updated/deleted/selected successfuly
         * in both cloud and middleware, profile_flag called with false.
         */
        if (ctx->payload_params.cloud_sync_flags_params.sync_flags_feature == SP_REF_CLOUD_SYNC_FLAGS_PROFILE)
        {
            if (OK == STORAGE_API_GetGeneralSettingsEx(&general_settings))
            {
                /**
                 * Dishonour the consequent request when already sync operation is pending.
                 * Avoid cloud_sync_flag getting reset when previous/bootup sync is still pending.
                 *
                 * Usecase: When user is adding/editing/deleting profile, general_settings.cloud_sync_flag will be set.
                 *          Before general_settings.cloud_sync_flag gets reset (add to cloud succeed
                 *          and before adding in local) if there is a power reset,
                 *          cloud sync module tries to sync on bootup and if there is any failure on sync flow,
                 *          current sync operation gets hold and STB moves to connected mode.
                 *          From MUP screen when user tries to select any profile MW won't have the data or mismatch.
                 *          So we are trying to avoid cloud_sync_flags getting reset when previous data is not yet sync.
                 */
                if (((general_settings.cloud_sync_flag & E_NV_GSEX_CS_PROFILE_BIT_MASK) > 0) &&
                    (TRUE == ctx->payload_params.cloud_sync_flags_params.profile_flag))
                {
                    VWSS_LOG_INFO(("CloudSyncFlags put request for profile received when already "
                        "previous sync process pending. Avoiding set"));
                    update_flag = FALSE;
                }
                if (((general_settings.cloud_sync_flag & E_NV_GSEX_CS_PROFILE_BIT_MASK) == 0) &&
                    (FALSE == ctx->payload_params.cloud_sync_flags_params.profile_flag))
                {
                    VWSS_LOG_INFO(("CloudSyncFlags put request for profile received when already "
                        "previous sync process pending. Avoiding reset"));
                    update_flag = FALSE;
                }
            }

            if (TRUE == update_flag)
            {
                if (OK == STORAGE_API_UpdateGeneralSettingsExSyncFlag(E_NV_GSEX_CS_PROFILE_BIT_MASK,
                                        !ctx->payload_params.cloud_sync_flags_params.profile_flag))
                {
                    status = VWSS_API_STATUS_OK;
                }
                else
                {
                    status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                    VWSS_LOG_ERROR(("STORAGE_API_UpdateGeneralSettingsExSyncFlag failed, "
                        "update_flag:%d", update_flag));
                }
            }
            else
            {
                status = VWSS_API_STATUS_CONFLICT_IN_CURRENT_REQUEST;
                VWSS_LOG_ERROR(("Can't update the flag, profile_flag:%d cloud_sync_flag:%d",
                    ctx->payload_params.cloud_sync_flags_params.profile_flag,
                    general_settings.cloud_sync_flag));
            }
        }
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

/*************************Static Functions Definitions **************************/

#ifdef FEATURE_IP_SUPPORT
static void PingRequestAppEngCallbackFun(PING_HANDLE handle,
        ULONG round_trip_time, PING_STATUS ping_status, PING_ERROR_CODE error_code)
{
    VWSS_LOG_FN_ENTRY();

    VWSS_LOG_INFO(("PingRequestAppEngCallbackFun : \
        request_handle[0x%x] round_trip_time[0x%x] ping_status[0x%x] error_code[0x%x] \n",
            handle,round_trip_time,ping_status,error_code));

    if(f_SPPingStatusCBHandler)
    {
        f_SPPingStatusCBHandler(handle, round_trip_time, ping_status, error_code);
    }
}
#endif /* FEATURE_IP_SUPPORT */

#ifdef ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT
SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessBootstrapReq
        (SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    if(!SYSTEM_STATUS_IS_OK (status = VWS_JSON_StartObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject PING failed status[0x%x]",status));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = GetDownloadParameters(&ctx->json_resp,
        ctx->payload_params.bootstrap_params.manufacturer_id,
        ctx->payload_params.bootstrap_params.hardware_id,
        ctx->payload_params.bootstrap_params.model_id)))
    {
        VWSS_LOG_ERROR(("GetDownloadParameters failed status[0x%x]",status));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject SwVersion failed status[0x%x]",status));
    }
    else
    {
        VWSS_LOG_INFO(("VWSS_SP_Middleware_API_ProcessBootstrapReq Done! "));
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetDownloadParameters(VWS_JSON_Context_t *json_resp,
        UBYTE manufacturer_id, UBYTE hardware_id, UBYTE model_id)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    USHORT loop_count = 0;
    STORAGE_IPC_SW_IMAGE_INFO ipc_image_info[EPGE_NV_MAX_IPC_SW_IMAGES] = {{0,},};
    STATUS storage_status = ERROR;

    VWSS_LOG_FN_ENTRY();

    storage_status = STORAGE_API_GetIpcSwImageInfo(ipc_image_info);
    if (OK == storage_status)
    {
        status = VWSS_API_STATUS_OK_BUT_NO_CONTENT; /* Return No content found if you don't get the matching entry in the NVRAM */
        for (loop_count = 0; loop_count < EPGE_NV_MAX_IPC_SW_IMAGES ; loop_count++)
        {
            if((ipc_image_info[loop_count].manufacture_id == manufacturer_id) &&
                (ipc_image_info[loop_count].hardware_id == hardware_id) &&
                (ipc_image_info[loop_count].model_id == model_id))
            {
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                if(!SYSTEM_STATUS_IS_OK(MapDownloadModeAndAddJson(json_resp,
                                   ipc_image_info[loop_count].download_mode)))
                {
                    VWSS_LOG_ERROR(("MapDownloadModeAndAddJson failed."));
                }
                else if (!SYSTEM_STATUS_IS_OK(VWS_Format_Int32_Property_To_JSON(json_resp,
                         MW_API_BOOTSTRAP_DOWNLOAD_VERSION, ipc_image_info[loop_count].version)))
                {
                    VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed."));
                }
                else if(!SYSTEM_STATUS_IS_OK(MapDownloadTypeAndAddJson(json_resp,
                                   ipc_image_info[loop_count].download_type)))
                {
                    VWSS_LOG_ERROR(("MapDownloadTypeAndAddJson failed."));
                }
                else if(!SYSTEM_STATUS_IS_OK(VWS_Format_String_Property_To_JSON(json_resp,
                                    MW_API_BOOTSTRAP_DOWNLOAD_PROTOCOL, MW_API_BOOTSTRAP_DOWNLOAD_PROTOCOL_TFTP)))
                {
                    VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed."));
                }
                else if(!SYSTEM_STATUS_IS_OK(AddDownloadPathToJson(json_resp,
                                   manufacturer_id, hardware_id, model_id)))
                {
                    VWSS_LOG_ERROR(("AddDownloadPathToJson failed."));
                }
                else
                {
                    status = VWSS_API_STATUS_OK;
                }
                break;
            }
        }
    }
    else
    {
        VWSS_LOG_ERROR(("STORAGE_API_GetIpcSwImageInfo failed. storage_status %x",storage_status));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapDownloadModeAndAddJson(VWS_JSON_Context_t *json_resp, UBYTE download_mode)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    const char *downloadmode_str = NULL;

    VWSS_LOG_FN_ENTRY();

    switch(download_mode)
    {
        case IMMEDIATE_COMMENCEMENT:
            downloadmode_str = MW_API_BOOTSTRAP_DOWNLOAD_MODE_IMMEDIATE;
            break;
        case GET_USER_PERMISSION:
            downloadmode_str = MW_API_BOOTSTRAP_DOWNLOAD_MODE_NORMAL;
            break;
        default:
            VWSS_LOG_ERROR(("Invalid download Mode value"));
            break;
    }

    if((downloadmode_str) && (SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                MW_API_BOOTSTRAP_DOWNLOAD_MODE, downloadmode_str))))
    {
        status = VWSS_API_STATUS_OK;
        VWSS_LOG_INFO(("MapDownloadModeAndAddJson Filled "));
    }
    else
        VWSS_LOG_INFO(("MapDownloadModeAndAddJson Failed [%x] ", status));

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapDownloadTypeAndAddJson(VWS_JSON_Context_t *json_resp, UBYTE download_type)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    const char *downloadtype_str = NULL;

    VWSS_LOG_FN_ENTRY();

    switch(download_type)
    {
        case SECOND_LOADER_DOWNLOAD_TYPE:
            downloadtype_str = MW_API_BOOTSTRAP_DOWNLOAD_TYPE_SECOND_LOADER;
            break;
        case DISASTER_MAIN_SOFTWARE_DOWNLOAD_TYPE:
            downloadtype_str = MW_API_BOOTSTRAP_DOWNLOAD_TYPE_MAIN_SOFTWARE;
            break;
        case RESIDENT_APPLICATION_SOFTWARE_DOWNLOAD:
            downloadtype_str = MW_API_BOOTSTRAP_DOWNLOAD_TYPE_RESIDENT_SOFTWARE;
            break;
        case RUN_TIME_DOWNLOAD:
            downloadtype_str = MW_API_BOOTSTRAP_DOWNLOAD_TYPE_RUNTIME;
            break;
        default:
            VWSS_LOG_ERROR(("Invalid download Mode value"));
            break;
    }

    if((downloadtype_str) && (SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                MW_API_BOOTSTRAP_DOWNLOAD_TYPE, downloadtype_str))))
    {
        status = VWSS_API_STATUS_OK;
        VWSS_LOG_INFO(("MapDownloadTypeAndAddJson Filled "));
    }
    else
        VWSS_LOG_INFO(("MapDownloadTypeAndAddJson Failed [%x] ", status));

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS AddDownloadPathToJson(VWS_JSON_Context_t *json_resp,
                        UBYTE manufacturer_id, UBYTE hardware_id, UBYTE model_id)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    char download_filename[MAX_DOWNLOAD_FILENAME] = {0};

    VWSS_LOG_FN_ENTRY();

    snprintf(download_filename, MAX_DOWNLOAD_FILENAME, "/%02X%02X%02X.bin",manufacturer_id, model_id, hardware_id);
    if (SYSTEM_STATUS_IS_OK(status = AddDownloadLinkToJson(json_resp,
                           MW_API_BOOTSTRAP_DOWNLOAD_PATH_TFTP, download_filename)))
    {
        status = VWSS_API_STATUS_OK;
        VWSS_LOG_INFO(("AddDownloadPathToJson Filled "));
    }
    else
        VWSS_LOG_INFO(("AddDownloadPathToJson Failed [%x] ", status));

    VWSS_LOG_FN_EXIT(status);
    return status;
}


static SYSTEM_STATUS AddDownloadLinkToJson(VWS_JSON_Context_t *json_resp, const char *name, const char *href)
{
    SYSTEM_STATUS ret_status = VWS_STATUS_OK;

    if(!json_resp || !name || !href)
    {
        ret_status  = VWS_STATUS_INVALID_PARAMETER;
    }
    else
    {
        VWS_JSON_AddItem(json_resp, JSON_FIELD_LINKS);
        VWS_JSON_StartObject(json_resp);
        VWS_JSON_AddItem(json_resp, name);
        VWS_JSON_StartObject(json_resp);
        VWS_Format_String_Property_To_JSON(json_resp, (const char *)JSON_FIELD_LINK_HREF, (const char *)href);
        VWS_JSON_EndObject(json_resp);
        VWS_JSON_EndObject(json_resp);
    }
    return ret_status;
}
#endif /* ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT */

#ifdef FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT
static SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessDBInfoReq(
                            SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    VWSS_LOG_FN_ENTRY();

    if (!ctx)
    {
        VWSS_LOG_ERROR(("Invalid Parameter"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject for dbinfo fetch failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status =
            GetDBInfoAndFrameJSON(&ctx->json_resp, ctx->payload_params.dbinfo_params.lang_code)))
    {
        VWSS_LOG_ERROR(("GetDBInfoAndFrameJSON failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject for dbinfo fetch failed.."));
    }

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetDBInfoAndFrameJSON(VWS_JSON_Context_t *json_resp, UBYTE *lang_code)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    char dir_db_name[MHSI_MAX_FILE_NAME_LENGTH] = {0};
    char rmd_db_name[MHSI_MAX_FILE_NAME_LENGTH] = {0};

    VWSS_LOG_FN_ENTRY();

    MHSI_API_GetActiveDirectoryName(dir_db_name);
    RMD_GetCurrentDirectoryDBName(rmd_db_name);

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp,
                            MW_API_DBINFO_AVAILABLE_DBS)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for DB Info failed."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartArray failed."));
        status = VWSS_API_STATUS_ERROR;
    }
    else
    {
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, NULL)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem failed."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject failed."));
        }
        else
        {
            VWS_Format_String_Property_To_JSON(json_resp, MW_API_DBINFO_DB_NAME,
                        SP_SERVICE_DB);
            VWS_Format_String_Property_To_JSON(json_resp, MW_API_DBINFO_DB_STATUS,
                        MW_API_DBINFO_DB_STATUS_ACQUIRED);
            VWS_Format_String_Property_To_JSON(json_resp, MW_API_DBINFO_DB_TYPE,
                        MW_API_DBINFO_DB_TYPE_SERVICE);

            if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_EndObject failed."));
            }
        }

        if (dir_db_name[0] != '\0')
        {
            if (!SYSTEM_STATUS_IS_OK(status =
                        GetDBFileListAndFrameJson(json_resp, dir_db_name, IBSI_DIR_DB_BASIC, lang_code)))
            {
                VWSS_LOG_ERROR(("GetDBFileListAndFrameJson failed."));
            }
        }

        if (rmd_db_name[0] != '\0')
        {
            if (!SYSTEM_STATUS_IS_OK(status =
                        GetDBFileListAndFrameJson(json_resp, rmd_db_name, IBSI_DIR_DB_RMD, lang_code)))
            {
                VWSS_LOG_ERROR(("GetDBFileListAndFrameJson failed."));
            }
        }

        if (SYSTEM_STATUS_IS_OK(status))
        {
            status = VWS_JSON_EndArray(json_resp);
        }
    }

    if (!SYSTEM_STATUS_IS_OK(status))
    {
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetDBFileListAndFrameJson(VWS_JSON_Context_t *json_resp,
                                                char * dir_db_name, IBSI_DIR_DB_TYPE db_type, UBYTE *lang_code)
{
    USHORT idx= 0;
    uint32_t number_of_db_infos_copied = 0;
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    MHSI_API_CURRENT_FILE_LIST_INFO *db_info_list;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, NULL)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem failed."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject failed."));
    }
    else
    {
        VWS_Format_String_Property_To_JSON(json_resp, MW_API_DBINFO_DB_NAME,
                    dir_db_name);
        VWS_Format_String_Property_To_JSON(json_resp,
                    MW_API_DBINFO_DB_STATUS,
                    MW_API_DBINFO_DB_STATUS_ACQUIRED);
        VWS_Format_String_Property_To_JSON(json_resp, MW_API_DBINFO_DB_TYPE,
                    ((db_type == IBSI_DIR_DB_RMD) ? MW_API_DBINFO_DB_TYPE_RMD : \
                    MW_API_DBINFO_DB_TYPE_BASIC));

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject failed."));
        }
    }

    db_info_list = (MHSI_API_CURRENT_FILE_LIST_INFO *)VWS_alloc(
                                sizeof(MHSI_API_CURRENT_FILE_LIST_INFO) * MHSI_MAXIMUM_NUMBER_FILES);
    if (db_info_list)
    {
        memset_s(db_info_list, sizeof(MHSI_API_CURRENT_FILE_LIST_INFO) * \
            MHSI_MAXIMUM_NUMBER_FILES, 0x00,sizeof(MHSI_API_CURRENT_FILE_LIST_INFO) * \
            MHSI_MAXIMUM_NUMBER_FILES);
        if (db_type == IBSI_DIR_DB_RMD)
        {
            RMD_GetCurrentFileListInfo(db_info_list, &number_of_db_infos_copied, lang_code);
        }
        else
        {
            MHSI_API_GetCurrentFileListInfo(db_info_list, &number_of_db_infos_copied, lang_code);
        }
        for (idx=0; idx < number_of_db_infos_copied; idx++)
        {
            if (db_info_list[idx].file_collection_status == \
                                MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED)
            {
                if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, NULL)))
                {
                    VWSS_LOG_ERROR(("VWS_JSON_AddItem failed."));
                }
                else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
                {
                    VWSS_LOG_ERROR(("VWS_JSON_StartObject failed."));
                }
                else
                {
                    VWS_Format_String_Property_To_JSON(json_resp, MW_API_DBINFO_DB_NAME,
                                db_info_list[idx].filename);
                    VWS_Format_String_Property_To_JSON(json_resp,
                        MW_API_DBINFO_DB_STATUS,
                        MW_API_DBINFO_DB_STATUS_ACQUIRED);
                    VWS_Format_String_Property_To_JSON(json_resp, MW_API_DBINFO_DB_TYPE,
                                ((db_type == IBSI_DIR_DB_RMD) ? MW_API_DBINFO_DB_TYPE_RMD : \
                                MW_API_DBINFO_DB_TYPE_BASIC));

                    VWSS_LOG_INFO(("DBInfo FileName:: %s ", db_info_list[idx].filename));
                }
                if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
                {
                    VWSS_LOG_ERROR(("VWS_JSON_EndObject failed."));
                }
            }
        }
        VWS_free(db_info_list);
    }
    else
    {
        VWSS_LOG_ERROR(("GetDBFileListAndFrameJson Failed to Memory Allocate Size=%d",
                            sizeof(MHSI_API_CURRENT_FILE_LIST_INFO) * MHSI_MAXIMUM_NUMBER_FILES));
    }

    if (!SYSTEM_STATUS_IS_OK(status))
    {
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}
#endif /* FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT */


#ifdef ENABLE_MGW_IPC_TIME_SUPPORT
SYSTEM_STATUS ProcessDateandTimeReq(SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    VWSS_LOG_FN_ENTRY();

    if (!ctx)
    {
        VWSS_LOG_ERROR(("Invalid Parameter"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    status = GetCurrentDateAndTimeAndFrameJSON(ctx);

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetCurrentDateAndTimeAndFrameJSON(SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject for date and time fetch failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status =
            GetDateAndTimeAndFrameJSON(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("GetDateAndTimeAndFrameJSON failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject for date and time fetch failed.."));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetDateAndTimeAndFrameJSON(VWS_JSON_Context_t *json_resp)
{
    STATUS rtc_Status=ERROR;
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    NDS_TIME nds_time = {0};
    LONG localOffset = 0;

    VWSS_LOG_FN_ENTRY();

    rtc_Status = APIGetUtcNdsCurrentTime(&nds_time);
    if (rtc_Status == ERROR)
    {
        VWSS_LOG_ERROR(("Invalid APIGetUtcNdsCurrentTime"));
        /* Set default time to avoid error scenarios */
        nds_time.mjd = MJD_01JAN1970;
        nds_time.mutc = 0;
        localOffset = 0;
    }
    else
    {
        VWSS_LOG_INFO(("APIGetUtcNdsCurrentTime Success MJD<%d> seconds<%u> "
                    , nds_time.mjd, nds_time.mutc));

        rtc_Status = APIGetLocalTimeOffsetSeconds(&localOffset);
        if (rtc_Status == ERROR)
        {
            localOffset = 0;
            VWSS_LOG_ERROR(("Invalid APIGetUtcNdsCurrentTime"));
        }
        else
        {
            VWSS_LOG_INFO(("APIGetLocalTimeOffsetSeconds Success local Offset seconds<%u>"
                                , localOffset));
        }
    }

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp,
                                     JSON_REF_TIME_COMPONENT)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for date and time fetch failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject for date and time fetch failed.."));
    }
    else
    {
        VWS_Format_Uint32_Property_To_JSON(json_resp,
            JSON_REF_TIME_MJD,
            nds_time.mjd);

        VWS_Format_Uint32_Property_To_JSON(json_resp,
            JSON_REF_TIME_SECONDS,
             nds_time.mutc);

        VWS_Format_Int32_Property_To_JSON(json_resp,
            JSON_REF_TIME_LOCAL_OFFSET,
            localOffset);

        VWSS_LOG_INFO(("VWS_JSON_StartObject Success MJD<%d> seconds<%u> Offset<%u>"
                    , nds_time.mjd, nds_time.mutc, localOffset ));

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject for date and time fetch failed.."));
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}
#endif /*ENABLE_MGW_IPC_TIME_SUPPORT*/

/*During boot-up it may be possible that BAT is acquired first and then NIT,
using this REF call UI can check NIT and BAT both acquisition before calling first tune*/
static SYSTEM_STATUS ProcessServiceListStatusReq(SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    SERVICE_LIST_UPDATE_INFO srv_list_update = {0};
    BOOLEAN is_nit_loaded = FALSE;
    VWSS_LOG_FN_ENTRY();

    do
    {
        if (!ctx)
        {
            VWSS_LOG_ERROR(("Invalid Parameter"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        if(!SYSTEM_STATUS_IS_OK(ENGAPIDvbSimGetServiceListUpdateStatus(&srv_list_update, SOURCE_HOME_NETWORK)))
        {
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        if(!SYSTEM_STATUS_IS_OK(ENGAPIDvbSimGetSITableLoadStatus(NIT_TABLE_ID,&is_nit_loaded)))
        {
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject for service list status.."));
            break;
        }

        if ((srv_list_update.srv_list_status == STATUS_SUCCESS) &&
            ((srv_list_update.table_id_mask & NIT_TABLE_ID_MASK) == NIT_TABLE_ID_MASK))
        {
            /*It may be possible in boot-up flow BAT is acquired but not NIT*/
            srv_list_update.srv_list_status = ((is_nit_loaded == TRUE)?STATUS_SUCCESS:STATUS_NOT_AVAILABLE);
        }

        VWS_Format_String_Property_To_JSON(&ctx->json_resp,MW_REQUEST_API_SERVICE_LIST_STATUS,
                                            ServiceListStatus[srv_list_update.srv_list_status]);

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject for service list status.."));
            break;
        }
    }while(0);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ProcessDeviceModeReq(SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    DVR_SYSTEM_MODE system_mode = DBP_GetCurrentDVRSystemMode();

    VWSS_LOG_FN_ENTRY();

    do
    {
        if (!ctx)
        {
            VWSS_LOG_ERROR(("Invalid Parameter"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject for ProcessDeviceModeReq failed.."));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK( status = VWS_Format_String_Property_To_JSON(&ctx->json_resp,
            MW_REQUEST_API_DEVICE_MODE, (const char *)system_state[system_mode])))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for ProcessDeviceModeReq failed [%s]", system_state[system_mode]));
            break;
        }

        /* As it is not mandatory, not throwing any error when api fails */
        if (!SYSTEM_STATUS_IS_OK( VWSS_Ref_Devices_GetChipIDAndFrameJson(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWSS_Ref_Devices_GetChipIDAndFrameJson for ProcessDeviceModeReq failed"));
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject for ProcessDeviceModeReq failed.."));
            break;
        }
    }while(0);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ProcessGetConnectionStateReq(SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;

#ifdef ALIGN_WITH_OVP /* cannot proceed if NWM is not available*/
    char* connection_state = (VWS_NWM_IsConnected(FALSE) == TRUE)?
                                                    MW_API_CONNECTION_STATE_CONNECTED: MW_API_CONNECTION_STATE_DISCONNECTED;

    VWSS_LOG_FN_ENTRY();

    do
    {
        if (!ctx)
        {
            VWSS_LOG_ERROR(("Invalid Parameter"));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject for ProcessDeviceModeReq failed.."));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK( status = VWS_Format_String_Property_To_JSON(&ctx->json_resp,
            MW_REQUEST_API_CONNECTION_STATE, (const char *)connection_state)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for connection_state failed [%s]", connection_state));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject for ProcessDeviceModeReq failed.."));
            break;
        }

        status = VWSS_API_STATUS_OK;
    }while(0);
#endif

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static STATUS CheckCloudSyncBit(USHORT sync_flag)
{
     STATUS status = MIDDLEWARE_SYNC_STATUS_NONE;
     NVRAM_GENERAL_SETTINGS_EX general_setting = {0};

     VWSS_LOG_FN_ENTRY();
#ifdef ALIGN_WITH_OVP /* cannot proceed if NWM is not available*/

     if (OK != STORAGE_API_GetGeneralSettingsEx(&general_setting))
     {
        VWSS_LOG_ERROR(("Invalid Parameter"));
        return status;
     }

     else if(!(general_setting.cloud_sync_flag & sync_flag))
     {
         status = MIDDLEWARE_SYNC_STATUS_SUCCESS;
     }

     else if((general_setting.cloud_sync_flag & sync_flag) && (VWS_NWM_IsConnected(FALSE)))
     {
         status = MIDDLEWARE_SYNC_STATUS_FAILED;
     }
     else if((general_setting.cloud_sync_flag & sync_flag) && (!VWS_NWM_IsConnected(FALSE)))
     {
         status = MIDDLEWARE_SYNC_STATUS_PENDING;
     }
#endif
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ProcessGetCloudSyncStatus(SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    NVRAM_GENERAL_SETTINGS_EX general_setting = {0};
    USHORT  nvram_syncbits =0;

    VWSS_LOG_FN_ENTRY();

    do
    {
        if (!ctx)
        {
            VWSS_LOG_ERROR(("Invalid Parameter"));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject for ProcessGetCloudSyncStatus failed.."));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK( status = VWS_Format_String_Property_To_JSON(&ctx->json_resp,
            MW_REQUEST_API_DEPLOYMENTMODE, (const char *)cloud_sync_state[CheckCloudSyncBit(E_NV_GSEX_CS_DEPLOYMENTMODE_BIT_MASK)])))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for MW_REQUEST_API_DEPLOYMENTMODE failed "));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK( status = VWS_Format_String_Property_To_JSON(&ctx->json_resp,
            MW_REQUEST_API_UI_LANGUAGE, (const char *)cloud_sync_state[CheckCloudSyncBit(E_NV_GSEX_CS_UI_LANG_BIT_MASK)])))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for MW_REQUEST_API_UI_LANGUAGE failed"));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK( status = VWS_Format_String_Property_To_JSON(&ctx->json_resp,
            MW_REQUEST_API_PARENTAL_RATING_THRESHOLD, (const char *)cloud_sync_state[CheckCloudSyncBit(E_NV_GSEX_CS_PARENTAL_RATING_BIT_MASK)])))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for MW_REQUEST_API_PARENTAL_RATING_THRESHOLD failed"));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK( status = VWS_Format_String_Property_To_JSON(&ctx->json_resp,
            MW_REQUEST_API_PROFILE, (const char *)cloud_sync_state[CheckCloudSyncBit(E_NV_GSEX_CS_PROFILE_BIT_MASK)])))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for MW_REQUEST_API_PROFILE failed"));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject for ProcessDeviceModeReq failed.."));
            break;
        }

        status = VWSS_API_STATUS_OK;
    }while(0);
    VWSS_LOG_FN_EXIT(status);
    return status;

}

#ifdef ENABLE_THUMBNAIL_SCRUBBING
static SYSTEM_STATUS FrameThumbnailResp(SP_MIDDLEWARE_API_CONTEXT *ctx,TNL_DECODE_RESP *decode_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    int num_entries = 0;

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("Adding start object failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp,JSON_FIELD_DECODED_FRAME_INFO)))
    {
        VWSS_LOG_ERROR(("Adding decodedFrameInfo failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartArray for decodedFrameInfo failed."));
    }
    else
    {
        for(num_entries = 0; num_entries < ctx->payload_params.thumbnail_params.segment_count; num_entries++)
        {
            if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp, NULL)))
            {
                VWSS_LOG_ERROR(("Adding empty item failed"));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp) ))
            {
                VWSS_LOG_ERROR(("VWS_JSON_StartObject for decodedFrameInfo failed.."));
            }
            else if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&ctx->json_resp, JSON_FIELD_URL, decode_resp[num_entries].frame_url)) )
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON 'url' for decodedFrameInfo failed.."));
            }
            else if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Int32_Property_To_JSON(&ctx->json_resp, JSON_FIELD_POSITION, decode_resp[num_entries].frame_pos)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON 'position' for decodedFrameInfo failed.."));
            }
            else if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Int32_Property_To_JSON(&ctx->json_resp, JSON_FIELD_INDEX, decode_resp[num_entries].frame_indx)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON 'index' for decodedFrameInfo failed.."));
            }
            else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp) ))
            {
                VWSS_LOG_ERROR(("VWS_JSON_EndObject for decodedFrameInfo failed.."));
            }
            else
            {
                /* Keep compiler happy */
            }
        }
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndArray(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndArray  failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject failed.."));
        }
    }

    if (!SYSTEM_STATUS_IS_OK(status))
    {
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else
    {
#ifdef DUMP_TNL_JSON_RESP
        int j =0;
        printf("JSON response: BEGIN\n");
        fflush(stdout);
        for(j = 0; j < 3000; j++)
        {
           printf("%c", ctx->json_resp.buffer[j]);
        }
        printf("JSON response: END\n");
        fflush(stdout);
#endif
    }

    return status;
}

static SYSTEM_STATUS ProcessGetTrickmodeDiagnosticInfoAndFrameJson(SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    /* Formulate response */
    if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_StartObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject for TNL Diagnostics failed. status: 0x%X",sys_status));
    }
    else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_AddItem(&ctx->json_resp,
                                         MW_REQUEST_API_TRICKMODE_DIAGNOSTICS)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for TNL Diagnostics failed. status: 0x%X",sys_status));
    }
    else if(!SYSTEM_STATUS_IS_OK(sys_status = AddThumbnailDiagnosticsInfoToJson(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("AddThumbnailDiagnosticsInfoToJson failed. status: 0x%X",sys_status));
    }
    else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_EndObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject for TNL Diagnostics failed. status: 0x%X",sys_status));
    }

    if(ctx->json_resp.bufSize > 0)
    {
        VWSS_LOG_INFO(("TNLDiagnosticInfo{JSONString}size:%u string:%s",ctx->json_resp.bufSize,ctx->json_resp.buffer));
    }

    VWSS_LOG_FN_EXIT();
    return sys_status;
}

static SYSTEM_STATUS AddThumbnailDiagnosticsInfoToJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_ERROR;
    STATUS tnl_diag_retrieval_status = NOT_OK;
    TNL_DIAGNOSTICS  tnl_diag = {0};
    uint32_t  tnl_iframe_init_count = 0U;

    VWSS_LOG_FN_ENTRY();

    tnl_diag_retrieval_status = AbrDiag_ReadTNLIframeInitCount(&tnl_iframe_init_count);

    if((OK == tnl_diag_retrieval_status) && (tnl_iframe_init_count > 0U))
    {
        tnl_diag.iframe_info_per_period = VWS_alloc(tnl_iframe_init_count * sizeof(TNL_IFRAME_INFO_PER_PERIOD));
        if(NULL != tnl_diag.iframe_info_per_period)
        {
            tnl_diag_retrieval_status = AbrDiag_ReadTNLDiagnostics(tnl_iframe_init_count, &tnl_diag);
        }
        else
        {
            VWSS_LOG_ERROR(("Error!!! iframe_info_per_period should NOT be NULL."));
        }
    }

    if(OK == tnl_diag_retrieval_status)
    {
        if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_StartObject(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject for AddThumbnailDiagnostics failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_TNL_TOTAL_NUM_OF_IFRAME,
                                         tnl_diag.total_num_of_iframes)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for total_num_of_iframes failed. status: 0x%X",sys_status));
        }
        else if(!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_AddItem(json_resp,
                                         JSON_STRING_TNL_IFRAME_SEGMENT_INFO_PER_PERIOD)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem for tnl_iframe_segment_info_per_period failed."));
        }
        else if(!SYSTEM_STATUS_IS_OK(sys_status = FrameThumbnailIframeSegmentInfoPerPeriodToJson(json_resp,
                                         tnl_iframe_init_count,
                                         tnl_diag.iframe_info_per_period)))
        {
            VWSS_LOG_ERROR(("FrameThumbnailInitSegmentInfoPerPeriodToJson failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Int32_Property_To_JSON(json_resp,
                                         JSON_STRING_TNL_ACTUAL_WINDOW_START_INDEX,
                                         tnl_diag.actual_segment_window.start_index)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Int32_Property_To_JSON for actual_window_start_indx failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Int32_Property_To_JSON(json_resp,
                                         JSON_STRING_TNL_ACTUAL_WINDOW_END_INDEX,
                                         tnl_diag.actual_segment_window.end_index)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Int32_Property_To_JSON for actual_window_end_indx failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Int32_Property_To_JSON(json_resp,
                                         JSON_STRING_TNL_DESIRED_WINDOW_START_INDEX,
                                         tnl_diag.desired_segment_window.start_index)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Int32_Property_To_JSON for desired_window_start_indx failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Int32_Property_To_JSON(json_resp,
                                         JSON_STRING_TNL_DESIRED_WINDOW_END_INDEX,
                                         tnl_diag.desired_segment_window.end_index)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Int32_Property_To_JSON for desired_window_end_indx failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Int32_Property_To_JSON(json_resp,
                                         JSON_STRING_TNL_DECODE_WINDOW_START_INDEX,
                                         tnl_diag.decode_segment_window.start_index)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Int32_Property_To_JSON for decode_window_start_indx failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Int32_Property_To_JSON(json_resp,
                                         JSON_STRING_TNL_DECODE_WINDOW_END_INDEX,
                                         tnl_diag.decode_segment_window.end_index)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Int32_Property_To_JSON for decode_window_end_indx failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Int32_Property_To_JSON(json_resp,
                                         JSON_STRING_TNL_LAST_DECODE_REQUEST_START_INDEX,
                                         tnl_diag.last_decode_request_from_app.start_index)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Int32_Property_To_JSON for last_decode_req_start_indx failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_TNL_LAST_DECODE_REQUEST_SEGMENT_COUNT,
                                         tnl_diag.last_decode_request_from_app.segment_count)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for last_decode_req_segment_count failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_EndObject(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject for AddThumbnailDiagnostics failed. status: 0x%X",sys_status));
        }
        else
        {
            VWSS_LOG_INFO(("Thumbnail Diagnostics Info has been added to JSON response."));
            sys_status = VWSS_API_STATUS_OK;
        }
    }

    if(NULL != tnl_diag.iframe_info_per_period)
    {
        VWS_free(tnl_diag.iframe_info_per_period);
        tnl_diag.iframe_info_per_period = NULL;
    }

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}

static SYSTEM_STATUS FrameThumbnailIframeSegmentInfoPerPeriodToJson(VWS_JSON_Context_t *json_resp, uint32_t iframe_init_count, TNL_IFRAME_INFO_PER_PERIOD *iframe_info_per_period)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_ERROR;
    uint32_t iframe_index = 0U;
    TNL_IFRAME_INFO_PER_PERIOD  *iframe_info_per_period_traverse = iframe_info_per_period;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_StartArray(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartArray for ThumbnailIframeSegmentInfo failed. status:0x%X",sys_status));
    }

    if (NULL != iframe_info_per_period_traverse)
    {
        for(iframe_index = 0U; iframe_index < iframe_init_count; ++iframe_index)
        {
            if (iframe_index && !SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_AddItem(json_resp,NULL)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_AddItem for ThumbnailIframeSegmentInfoPerPeriod failed. status:0x%X",sys_status));
            }
            else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_StartObject(json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_StartObject for ThumbnailIframeSegmentInfoPerPeriod failed. status: 0x%X",sys_status));
            }
            else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_64Bits_Property_To_JSON(json_resp,
                                         JSON_STRING_DURATION_FOR_EACH_PERIOD,
                                         (xint64_t)(iframe_info_per_period_traverse->period_duration))))
            {
                VWSS_LOG_ERROR(("VWS_Format_64Bits_Property_To_JSON for period_duration failed. status: 0x%X",sys_status));
            }
            else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_IFRAME_SEGMENT_COUNT_FOR_EACH_PERIOD,
                                         iframe_info_per_period_traverse->segment_count)))
            {
                VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for iframe_segment_count_per_period failed. status: 0x%X",sys_status));
            }
            else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_EndObject(json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_EndObject for ThumbnailIframeSegmentInfoPerPeriod failed. status: 0x%X",sys_status));
            }
            else
            {
                VWSS_LOG_INFO(("ThumbnailIframeSegmentInfoPerPeriod[%d] change info has been added to Json response.", iframe_index));
                sys_status = VWSS_API_STATUS_OK;
            }
            iframe_info_per_period_traverse = iframe_info_per_period_traverse + 1;
        }
    }

    if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_EndArray(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndArray for ThumbnailIframeSegmentInfoPerPeriod failed. status: 0x%X",sys_status));
    }

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}
#endif /* ENABLE_THUMBNAIL_SCRUBBING */

static SYSTEM_STATUS ProcessGetUheServerListReq(SP_MIDDLEWARE_API_CONTEXT *ctx, VWSC_SERVER_TYPE server_type)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    VWSC_SERVER_t *server = NULL;
    uint32_t index = 0;
    uint32_t loop_count = 0;

    do
    {
        server = VWSC_GET_UHE_SERVERS_INSTANCE_LIST(server_type);
        loop_count = VWSC_GET_UHE_SERVERS_INSTANCE_LIST_COUNT(server_type);
        if (!ctx || server == NULL || loop_count <= 0)
        {
            VWSS_LOG_ERROR(("Invalid Parameter"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("JSON Error!!!"));
            break;
        }
        for (index = 0; index < loop_count; index++)
        {
            if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem (&ctx->json_resp, NULL)))
            {
                VWSS_LOG_ERROR(("JSON Add Item Error!!!"));
                break;
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
            {
                VWSS_LOG_ERROR(("JSON Start Object Error!!!"));
                break;
            }
            else if(!SYSTEM_STATUS_IS_OK(VWS_Format_String_Property_To_JSON(&ctx->json_resp,
                                    VWSC_SERVER_CONFIG_TYPE, server[index].server_type)))
            {
                VWSS_LOG_ERROR(("JSON String Property Error!!!"));
                break;
            }
            else if(!SYSTEM_STATUS_IS_OK(VWS_Format_String_Property_To_JSON(&ctx->json_resp,
                                    VWSC_SERVER_CONFIG_SCHEME, server[index].scheme)))
            {
                VWSS_LOG_ERROR(("JSON String Property Error!!!"));
                break;
            }
            else if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&ctx->json_resp,
                                    VWSC_SERVER_CONFIG_NAME, server[index].name)))
            {
                VWSS_LOG_ERROR(("JSON String Property Error!!!"));
                break;
            }
            else if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(&ctx->json_resp,
                                    VWSC_SERVER_CONFIG_PORT_NUMBER, server[index].portnum)))
            {
                VWSS_LOG_ERROR(("JSON UINT Property Error!!!"));
                break;
            }
            else if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&ctx->json_resp,
                                    VWSC_SERVER_CONFIG_USER_INFO, server[index].userinfo)))
            {
                VWSS_LOG_ERROR(("JSON String Property Error!!!"));
                break;
            }
            else if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(&ctx->json_resp,
                                    VWSC_SERVER_CONFIG_CONNECT_TIMEOUT, server[index].connect_timeout)))
            {
                VWSS_LOG_ERROR(("JSON UINT Property Error!!!"));
                break;
            }
            else if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(&ctx->json_resp,
                                    VWSC_SERVER_CONFIG_TRANSFER_TIMEOUT, server[index].transfer_timeout)))
            {
                VWSS_LOG_ERROR(("JSON UINT Property Error!!!"));
                break;
            }
            else if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&ctx->json_resp,
                                    VWSC_SERVER_CONFIG_TIME_ZONE, server[index].timezone)))
            {
                VWSS_LOG_ERROR(("JSON String Property Error!!!"));
                break;
            }
            else if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(&ctx->json_resp,
                                    VWSC_SERVER_CONFIG_NUM_OF_RETRIES, server[index].no_of_tries)))
            {
                VWSS_LOG_ERROR(("JSON UINT Property Error!!!"));
                break;
            }
            else if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(&ctx->json_resp,
                                    VWSC_SERVER_CONFIG_ACTIVE_STATUS, server[index].active_status)))
            {
                VWSS_LOG_ERROR(("JSON BOOLEAN Property Error!!!"));
                break;
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
            {
                VWSS_LOG_ERROR(("JSON End Object Error!!!"));
                break;
            }
        }
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            VWS_JSON_EndArray(&ctx->json_resp);
            VWSS_LOG_ERROR(("JSON Error!!!"));
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndArray(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("JSON End Object Error!!!"));
            break;
        }
        status = VWSS_API_STATUS_OK;
    }while(0);
    return status;
}

SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessUheServerList(SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    VWSC_SERVER_t *server = NULL;
    uint32_t index=0;

    VWSS_LOG_FN_ENTRY();
    VWSS_LOG_INFO(("VWSS_SP_Middleware_API_ProcessUheServerList"));

    if(ctx->payload_params.server_params.use_pc_ctap == TRUE)
    {
        server = VWSC_GET_UHE_SERVER(VWSC_SERVER_PC_CTAP);

        for (index = 0; index < VWSC_GET_NUM_REST_API(); index++)
        {
            VWSC_REST_API_t *rest_api = &VWSC_GET_REST_API_Array()[index];
            if(!strncmp(rest_api->command,"^/ctap",6))
            {
                rest_api->destination = VWSC_REST_API_DESTINATION_UHE_PC_CTAP;
            }
        }
    }
    else
    {
        server = VWSC_GET_UHE_SERVER(VWSC_SERVER_CTAP);
    }

    server->portnum             = ctx->payload_params.server_params.portnum;
    server->connect_timeout     = ctx->payload_params.server_params.connect_timeout;
    server->transfer_timeout    = ctx->payload_params.server_params.transfer_timeout;
    strcpy(server->server_type, ctx->payload_params.server_params.server_type);
    strcpy(server->scheme, ctx->payload_params.server_params.scheme);
    strcpy(server->name, ctx->payload_params.server_params.name);
    strcpy(server->userinfo, ctx->payload_params.server_params.userinfo);
    strcpy(server->timezone, ctx->payload_params.server_params.timezone);

    if(!ctx->payload_params.server_params.use_pc_ctap)
    {
        status = VWSC_UpdateStoredUheServerConfiguration (server);
        if( SYSTEM_STATUS_IS_OK(status))
        {
            OSTimeDly(500);
            APIResetSTB();
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessIrKeyReq(SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    BOOLEAN ir_key_status = FALSE;
    VWSS_LOG_FN_ENTRY();

    do
    {
        if (!ctx)
        {
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }
        if (ctx->payload_params.ir_key_params.disable_all_ir_key)
        {
            ir_key_status = TRUE;
        }
        /* todo: check for block_explicit_ir_key & append ir_key_list[] to block specific keys */
        APIUpdateIRKeyPostingStatus (ir_key_status);
    } while(0);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessResetStb(SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    VWSS_LOG_FN_ENTRY();

    APIResetSTB();

    VWSS_LOG_FN_EXIT(status);
    return VWSS_API_STATUS_OK;
}

SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessTriggerSwDownload(SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    UBYTE       dld_url_optional_param[VWS_URL_MAX_LENGTH] = {0};
    IP_UNICAST_DELIVERY deliverDesc = {0};
    USHORT      version;
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    SYSTEMCONFIG_HANDLE  config_handle=SYSTEMCONFIG_HANDLE_INVALID;
    DOWNLOAD_EMM_OPERATION_PARAM    emm_param = {0};
    DLD_DIAGNOSTIC       dld_diagnostic = {0};

    VWSS_LOG_FN_ENTRY();

    if (ctx->payload_params.sw_dwld_params.use_emm_data == TRUE)
    {
        /* Trigger software download snooze timer */
        if (ctx->payload_params.sw_dwld_params.snooze_time != 0)
        {
            emm_param.emm_snooze_time = ctx->payload_params.sw_dwld_params.snooze_time;
            if (APIDownloadEMMPerformOperation(DOWNLOAD_EMM_HANDLE_SNOOZE_TIMER, &emm_param) != OK)
            {
                VWSS_LOG_ERROR(("Software download snooze timer already running"));
            }
            else
            {
                /* Notify Engine that software download popup is shown */
                ENGAPISystemSetSoftwareDownloadState(TRUE);
            }
        }
        else
        {
            if (TRUE == CLIENT_IsSwDownloadEMMFromRAMEnabled())
            {
                /* Trigger software download using current EMM info from RAM */
                if(APIGetDownloadDiagnostic(DLD_DIAG_MRS, &dld_diagnostic) == OK)
                {
                    if(APIInitiateManualDownload((const SW_DWLD_TYPE)SW_DWLD_PRIMARY,(const USHORT)dld_diagnostic.new_version) != OK)
                    {
                        VWSS_LOG_ERROR(("APIInitiateManualDownload Failed"));
                        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                    }
                }
                else
                {
                    VWSS_LOG_ERROR(("Software download info not present"));
                    status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                }
            }
            else if (TRUE == CLIENT_IsSwDownloadEMMFromPersistenceEnabled())
            {
                /* Trigger software download using persistence EMM info */
                if(APIDownloadEMMPerformOperation(DOWNLOAD_EMM_INFO_GET, &emm_param) == OK)
                {
                    if(APIInitiateDownloadFromPersistent(&emm_param.emm_info_get) != OK)
                    {
                        VWSS_LOG_ERROR(("Software download initiation failed"));
                        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                    }
                }
                else
                {
                    VWSS_LOG_ERROR(("Software download EMM info not present may be due to expiry"));
                    status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                 }
            }
            else
            {
                VWSS_LOG_ERROR(("Software download user trigger feature not enabled"));
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            }
        }
    }
    else if (ctx->payload_params.sw_dwld_params.default_params == TRUE)
    {
        /* Trigger forced software download using default info from cfg */
        CLIENT_GetUnicastDefaultSwdldVersion(&version);
        if (ENGAPIStorageGetDeploymentMode() == DEPLOYMENT_MODE_UNICAST)
        {
            /* Unicast forced download */
            CLIENT_GetUnicastDefaultSwdldCtrlFilePath(&deliverDesc.unicast_dld_url);
            sprintf(dld_url_optional_param, "version:%d&type=%d&download_mode=%d", version, SW_DWLD_PRIMARY, SW_DWLD_FORCED);
            deliverDesc.unicast_dld_url_option = dld_url_optional_param;

            VWSS_LOG_INFO(("url = %s url_option = %s", deliverDesc.unicast_dld_url, dld_url_optional_param));

            if (APISetIPDownloadURL(&deliverDesc)!= OK)
            {
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            }
        }
        else
        {
            /* DTH/Multicast forced download */
            if(APIInitiateManualDownload((const SW_DWLD_TYPE)SW_DWLD_PRIMARY,(const USHORT)version) != OK)
            {
                VWSS_LOG_ERROR(("Software download initiation failed"));
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            }
        }
    }
    else
    {
        /* Trigger software download using version info provided from params */
        if(APIInitiateManualDownload((const SW_DWLD_TYPE)ctx->payload_params.sw_dwld_params.download_type,(const USHORT)ctx->payload_params.sw_dwld_params.sw_dwld_version) != OK)
        {
            VWSS_LOG_ERROR(("Software download initiation failed"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}


SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessTriggerServiceListUpdate(SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_FORBIDDEN_NOT_SUBSCRIBED;
#if (defined ALIGN_WITH_OVP)  &&  (defined ENABLE_CLOUD_SYNC_SEK_UPDATE)
    CLSYNC_SERVICE_LIST_UPDATE_PARAMS svc_list_update_params = {FALSE, FALSE};
#endif

    VWSS_LOG_FN_ENTRY();

#if (defined ALIGN_WITH_OVP)  &&  (defined ENABLE_CLOUD_SYNC_SEK_UPDATE)
    do
    {
        if (!VWS_NWM_IsConnected(FALSE))
        {
            VWSS_LOG_INFO(("Box is in TLC Mode!!!"));
            status = VWSS_API_STATUS_FORBIDDEN_NOT_SUBSCRIBED;
            break;
        }

        svc_list_update_params.use_existing_profile_type = ctx->payload_params.svc_list_update_params.use_existing_profile_type;
        svc_list_update_params.is_adults_profile = ctx->payload_params.svc_list_update_params.is_adults_profile;

        if (!SYSTEM_STATUS_IS_OK(status = SEK_UPDATE_TriggerServiceListUpdate(svc_list_update_params)))
        {
            VWSS_LOG_ERROR(("Service List Update Request Failed!!!"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        else
        {
            VWSS_LOG_INFO(("Service List Update Request Success!!!"));
            status = VWSS_API_STATUS_OK;
        }
    }while(0);
#endif

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ProcessGetAdReportingDiagnosticInfoAndFrameJson(SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_StartObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject for VOD Diagnostics failed. status: 0x%X",sys_status));
    }
    else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_AddItem(&ctx->json_resp,
                                         MW_REQUEST_API_AD_REPORTING_XPVR_DIAGNOSTICS)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for VOD Diagnostics failed. status: 0x%X",sys_status));
    }
    else if(!SYSTEM_STATUS_IS_OK(sys_status = AddXPVRDiagsToABRDiagnosticsJson(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("AddXPVRDiagsToABRDiagnosticsJson failed. status: 0x%X",sys_status));
    }
    else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_EndObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject for adReport Diagnostics failed. status: 0x%X",sys_status));
    }

    if(ctx->json_resp.bufSize > 0)
    {
        VWSS_LOG_INFO(("AdReportingDiagnosticInfo{JSONString}size:%u string:%s",ctx->json_resp.bufSize,ctx->json_resp.buffer));
    }

    VWSS_LOG_FN_EXIT();
    return sys_status;
}

static SYSTEM_STATUS AddXPVRDiagsToABRDiagnosticsJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_ERROR;
    STATUS xpvr_diag_retrieval_status = NOT_OK;
    XPVR_AD_REPORTING_DIAGNOSTICS_LIST xpvr_abr_diag = {0};
    XPVR_AD_REPORTING_DATA *reporting_data_traverse = NULL;
    int ad_reporting_index =0;

    VWSS_LOG_FN_ENTRY();

    xpvr_diag_retrieval_status = AbrDiag_ReadXPVRADReportCount(&xpvr_abr_diag);

    if((OK == xpvr_diag_retrieval_status) && (xpvr_abr_diag.ad_report_event_count > 0))
    {
        xpvr_abr_diag.ad_reporting_diag = VWS_alloc(xpvr_abr_diag.ad_report_event_count * sizeof(XPVR_AD_REPORTING_DATA));
    }

    if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_StartArray(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartArray for Settings failed.. status:0x%X",sys_status));
    }

    if(( NULL != xpvr_abr_diag.ad_reporting_diag) && (OK == (xpvr_diag_retrieval_status = AbrDiag_ReadXPVRDiagnostics(&xpvr_abr_diag))))
    {
        reporting_data_traverse = xpvr_abr_diag.ad_reporting_diag;

        for(ad_reporting_index = 0;ad_reporting_index < xpvr_abr_diag.ad_report_event_count;ad_reporting_index++)
        {
            if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_AddItem(json_resp,NULL)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_AddItem Failed. status:0x%X",sys_status));
            }
            else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_StartObject(json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_StartObject for VOD Diagnostics failed. status: 0x%X",sys_status));
            }
            else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_XPVR_AD_START_POSITION,
                                         reporting_data_traverse->ad_start_position)))
            {
                VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for ad_start_position failed. status: 0x%X",sys_status));
            }
            else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_XPVR_REPORTING_POSITION,
                                         reporting_data_traverse->ad_event_report_position)))
            {
                VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for reporting_position failed. status: 0x%X",sys_status));
            }
            else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_String_Property_To_JSON(json_resp,
                                         JSON_STRING_XPVR_EVENT_TYPE,
                                         reporting_data_traverse->event_type)))
            {
                VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for event_type failed. status: 0x%X",sys_status));
            }
            else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_String_Property_To_JSON(json_resp,
                                         JSON_STRING_XPVR_HTTP_REQUEST_STATUS,
                                         reporting_data_traverse->http_request_status)))
            {
                VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for http_api_status failed. status: 0x%X",sys_status));
            }
            else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Int32_Property_To_JSON(json_resp,
                                         JSON_STRING_XPVR_HTTP_RESPONSE_STATUS,
                                         reporting_data_traverse->http_response_status)))
            {
                VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for http_status failed. status: 0x%X",sys_status));
            }
            else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_EndObject(json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_StartObject for VOD Diagnostics failed. status: 0x%X",sys_status));
            }
            else
            {
                VWSS_LOG_INFO(("XPVR AD reporting Diagnostics has been added to OTT Diagnostics Info."));
                sys_status = VWSS_API_STATUS_OK;
            }
            reporting_data_traverse = reporting_data_traverse + 1;
        }
    }

    if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_EndArray(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndArray for devices failed. status: 0x%X",sys_status));
    }

    if(NULL != xpvr_abr_diag.ad_reporting_diag)
    {
        VWS_free(xpvr_abr_diag.ad_reporting_diag);
        xpvr_abr_diag.ad_reporting_diag = NULL;
    }

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}

SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessAppMode(SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

#ifdef ALIGN_WITH_OVP /* cannot proceed if NWM is not available*/
    VWSS_LOG_INFO(("VWSS_SP_Middleware_API_ProcessAppMode"));
    if (!ctx)
    {
        VWSS_LOG_ERROR(("Invalid Parameter"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        if (ERR_IS_OK(strcmp_s((const char *)ctx->payload_params.app_mode_params.app_mode,  VWS_TEMP_STRING_LENGTH_16B,
                        MW_API_CONNECTION_STATE_CONNECTED, &str_operation_ret_status)) && (!str_operation_ret_status))
        {
            if(!SYSTEM_STATUS_IS_OK(status = VWS_NWM_SetAppMode(VWS_NWM_CONN_STATUS_CONNECTED)))
            {
                VWSS_LOG_ERROR(("VWS_NWM_SetAppMode failed status[0x%x]",status));
            }
            else
            {
                VWSS_LOG_INFO(("app mode Updated Successfully !!!"));
                status = VWSS_API_STATUS_OK;
            }
        }
        else
        {
            status = VWSS_API_STATUS_INVALID_PARAMETER;
        }
    }
#endif

    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessDeleteQRCode(SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    STATUS        eng_status = ERROR;
    USHORT count = 0;
    uint8_t keyword[MAX_STRING_LENG] = {0};
    USHORT qr_file_name_length = 0;
    uint8_t qr_file_name[MAX_STRING_LENG] = {0};

    VWSS_LOG_FN_ENTRY();

    if (!ctx)
    {
        VWSS_LOG_ERROR(("Invalid Parameter"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }
    /* get the file name from the requested Path */
    /* URL would be like i.e middleware/qrCode/qr_code_<x>.bmp. <x> will be the count.*/
    count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path),
                                 SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
    VWSS_LOG_INFO(("[1]keyword [%s]",keyword));
    count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                 SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
    VWSS_LOG_INFO(("[2]keyword [%s]",keyword));
    count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                 SEPERATOR_SLASH, (MAX_STRING_LENG - 1), qr_file_name);
    VWSS_LOG_INFO(("[3]qr_file_name [%s]",qr_file_name));

    qr_file_name_length =  strnlen_s(qr_file_name,MAX_STRING_LENG);

    if( qr_file_name_length > 0 )/* To be sure that file name is available */
    {
#ifdef ENABLE_GENERIC_QR_CODE_ENCODE
        if (OK == ENGAPIDeleteQRCode(qr_file_name,qr_file_name_length))
        {
            VWSS_LOG_INFO(("ENGAPIDeleteQRCode success..!"));
            status = VWSS_API_STATUS_OK;
        }
        else
        {
            VWSS_LOG_ERROR(("ENGAPIDeleteQRCode failed status[0x%x]",eng_status));
        }
#else
        {
            status = VWSS_API_STATUS_FORBIDDEN_NOT_SUPPORTED;
            VWSS_LOG_ERROR(("ENGAPIDeleteQRCode: QR COde Feature is not Enabled this API should not be called return status[0x%x]",status ));
        }
#endif /* ENABLE_GENERIC_QR_CODE_ENCODE */
    }
Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessAppDataFileStoreReq(SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    FILE* file_handle;
    size_t bytes_written = 0;
    UBYTE app_file_uri[VWS_TEMP_STRING_LENGTH_256B] = {0};

    VWSS_LOG_FN_ENTRY();

    VWSS_LOG_INFO(("VWSS_SP_Middleware_API_ProcessAppDataFileStoreReq called"));

    do
    {
        mkdir(MW_REQUEST_API_APP_DATA_FILE_DIR,0777);/* In case if folder don't exist */

        /* clear the existing file content and update it with new data */
        if( ( ctx->payload_params.app_data_file_params.app_data_file_name ) &&
            ( ctx->payload_params.app_data_file_params.app_data_file ) &&
            ( ctx->payload_params.app_data_file_params.app_data_file_length > 0 ) )/* Just to avoid any raise condition */
        {

            if(sprintf((char*)app_file_uri,"%s%s", MW_REQUEST_API_APP_DATA_FILE_DIR,
                              ctx->payload_params.app_data_file_params.app_data_file_name) <= 0 )
            {
                VWSS_LOG_ERROR(("String concat failed...!!"));
                break;
            }
            if ( ( file_handle = fopen((const char*)app_file_uri, "w")) == NULL )
            {
                VWSS_LOG_ERROR(("File [%s] open failed...!!",app_file_uri));
                break;
            }
            else if ((bytes_written = fwrite(ctx->payload_params.app_data_file_params.app_data_file,
                                              ctx->payload_params.app_data_file_params.app_data_file_length,(size_t) 1,
                                              file_handle)) != 1)
            {
                VWSS_LOG_ERROR(("file write failed APP Data file Size %d bytes_written = %d",
                    ctx->payload_params.app_data_file_params.app_data_file_length, bytes_written));
                fclose(file_handle);
                break;
            }
            else
            {
                VWSS_LOG_INFO(("file write [%s] with [%d] bytes succeeded..!!", ctx->payload_params.app_data_file_params.app_data_file_name,
                    ctx->payload_params.app_data_file_params.app_data_file_length));
                fclose(file_handle);
                status = VWSS_API_STATUS_OK;
            }
        }
        else
        {
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            VWSS_LOG_ERROR(("API should not be called with invalid parameter [0x%x]",status ));
            break;
        }
    }while(FALSE);
    VWS_free(ctx->payload_params.app_data_file_params.app_data_file_name);
    ctx->payload_params.app_data_file_params.app_data_file_name = NULL;

    VWS_free(ctx->payload_params.app_data_file_params.app_data_file);
    ctx->payload_params.app_data_file_params.app_data_file = NULL;

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/*Based on user activity in wifi screens auto switch functionality will be controlled*/
SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessUserActivityWifiSettings(SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    VWSS_LOG_FN_ENTRY();

#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
    if (!ctx)
    {
        VWSS_LOG_ERROR(("Invalid Parameter"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else
    {
        if(TRUE == ctx->payload_params.user_activity_wifi_settings.is_user_active)
        {
            if (OK != ENGAPIDisableAutoSwitch())
            {
                VWSS_LOG_ERROR(("Failed for ENGAPIDisableAutoSwitch"));
                status = VWSS_API_STATUS_ENGINE_ERROR;
            }
        }
        else
        {
            if (OK != ENGAPIEnableAutoSwitch())
            {
                VWSS_LOG_ERROR(("Failed for ENGAPIEnableAutoSwitch"));
                status = VWSS_API_STATUS_ENGINE_ERROR;
            }
        }
    }
#else
    VWSS_LOG_ERROR(("Auto switch  FEATURE NOT ENABLED "));
    status = VWSS_API_STATUS_FORBIDDEN_NOT_SUPPORTED;
#endif

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/* This will get the application file from the mentioned location */
static SYSTEM_STATUS ProcessGetAppDataFileAndFrameJson(SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    FILE* file_handle = NULL;
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_ERROR;
    UBYTE keyword[MAX_STRING_LENG] = {0};
    UBYTE app_file_uri[VWS_TEMP_STRING_LENGTH_256B] = {0};
    UBYTE app_data_file_name[MAX_STRING_LENG] = {0};
    UBYTE app_data_file_line[VWS_TEMP_STRING_LENGTH_64B] = {0};
    UBYTE app_data_param_name[VWS_TEMP_STRING_LENGTH_64B] = {0};
    size_t app_data_file_line_length = VWS_TEMP_STRING_LENGTH_64B;
    USHORT count = 0;
    USHORT line_count = 0;

    VWSS_LOG_FN_ENTRY();

    do
    {
        /* get the file name from the requested Path */
        /* URL would be like i.e middleware/files/CTA_CountData.json */
        count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path),
                                     SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
        VWSS_LOG_INFO(("[1]keyword [%s]",keyword));
        count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                     SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
        VWSS_LOG_INFO(("[2]keyword [%s]",keyword));
        count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                     SEPERATOR_SLASH, (MAX_STRING_LENG - 1), app_data_file_name);
        VWSS_LOG_INFO(("[3]qr_file_name [%s]",app_data_file_name));

        if( strnlen_s((const char *)app_data_file_name, MAX_STRING_LENG) <= 0 )
        {
            VWSS_LOG_ERROR(("missing file name...!!"));
            break;
        }
        else if(sprintf((char*)app_file_uri,"%s%s", MW_REQUEST_API_APP_DATA_FILE_DIR, app_data_file_name) <= 0 )
        {
            VWSS_LOG_ERROR(("String concat failed...!!"));
            break;
        }
        else if ( ( file_handle = fopen((const char*)app_file_uri, "r") ) == NULL )
        {
            VWSS_LOG_ERROR(("File [%s] open failed...!!",app_file_uri));
            remove((const char*)app_file_uri); /* In case of File corruption just a recovery by deleting the file */
            sys_status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
            break;
        }
        /* Update the file content in the JSON response oblect */
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_StartObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject for APP Data File failed status: 0x%X",sys_status));
            break;
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_AddItem(&ctx->json_resp, MW_REQUEST_API_APP_DATA_STRING)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem for APP Data File failed. status: 0x%X",sys_status));
            break;
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_StartObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject for APP Data File for Data failed status: 0x%X",sys_status));
            break;
        }

        while( fgets((char *)app_data_file_line, VWS_TEMP_STRING_LENGTH_64B, file_handle) != NULL )
        {
            if( ( app_data_file_line_length = strnlen_s((const char *)app_data_file_line,VWS_TEMP_STRING_LENGTH_64B) ) <= 0 )
            {
                VWSS_LOG_ERROR(("missing data file entry...!!"));
                break;
            }
            else
            {
                memset_s( (void *)app_data_param_name, VWS_TEMP_STRING_LENGTH_64B, 0, VWS_TEMP_STRING_LENGTH_64B);
                sprintf((char*)app_data_param_name,"%s%d", MW_REQUEST_API_APP_DATA_ENTRIE_NAME, line_count);
                app_data_file_line[(app_data_file_line_length-1)]='\0';/* Since fgets get newline at the end also as response */
                line_count++;
                VWSS_LOG_ERROR(("ProcessGetAppDataFileAndFrameJson String read [%s]", app_data_file_line));
                if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_String_Property_To_JSON(&ctx->json_resp,
                                             (const char *)app_data_param_name, (const char *)app_data_file_line)))
                {
                    VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for app Data String [%s] failed.status: 0x%X",app_data_param_name,sys_status));
                    break;
                }
                memset_s( (void *)app_data_file_line, VWS_TEMP_STRING_LENGTH_64B, 0, VWS_TEMP_STRING_LENGTH_64B);
            }
        }

        if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_EndObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject for app Data String failed status: 0x%X",sys_status));
            break;
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_EndObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject for app Data String failed status: 0x%X",sys_status));
            break;
        }
        if (ctx->json_resp.bufSize > 0)
        {
            sys_status = VWSS_API_STATUS_OK;
            VWSS_LOG_INFO(("ProcessGetAppDataFileAndFrameJson {JSONString}size:%u string:%s",ctx->json_resp.bufSize,ctx->json_resp.buffer));
        }
    }while (FALSE);

    if (file_handle != NULL)
    {
        fclose(file_handle); /* close the file */
    }

    VWSS_LOG_FN_EXIT();
    return sys_status;
}

static SYSTEM_STATUS ProcessGetSwDownloadAvailableStatusReq(SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS       sys_status = VWSS_API_STATUS_OK;
    STATUS              status = ERROR;
    DOWNLOAD_EMM_OPERATION_PARAM    emm_param = {0};

    do
    {
        if (!ctx)
        {
            VWSS_LOG_ERROR(("Invalid Parameter"));
            sys_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_StartObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject for ProcessGetSwDownloadAvailableStatusReq failed.."));
            break;
        }

        if (TRUE == CLIENT_IsSwDownloadEMMFromRAMEnabled())
        {
            /* Get software download EMM for MRS present in RAM */
            status = APIGetMRSDownloadAvailableStatus(&emm_param.emm_available_status);
        }
        else if (TRUE == CLIENT_IsSwDownloadEMMFromPersistenceEnabled())
        {
            /* Get software download EMM present in flash */
            status = APIDownloadEMMPerformOperation(DOWNLOAD_EMM_INFO_AVAILABLE_STATUS, &emm_param);
        }
        else
        {
            VWSS_LOG_ERROR(("Feature not enabled"));
            break;
        }

        if (OK == status)
        {
            if (TRUE == emm_param.emm_available_status)
            {
                if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Bool_Property_To_JSON(&ctx->json_resp,
                    "status", true)))
                {
                    VWSS_LOG_ERROR(("VWS_Format_Bool_Property_To_JSON for ProcessGetSwDownloadAvailableStatusReq failed"));
                    break;
                }
            }
            else
            {
                if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Bool_Property_To_JSON(&ctx->json_resp,
                    "status", false)))
                {
                    VWSS_LOG_ERROR(("VWS_Format_Bool_Property_To_JSON for ProcessGetSwDownloadAvailableStatusReq failed"));
                    break;
                }
            }
        }
        else
        {
            if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Bool_Property_To_JSON(&ctx->json_resp,
                "status", false)))
            {
                VWSS_LOG_ERROR(("VWS_Format_Bool_Property_To_JSON for ProcessGetSwDownloadAvailableStatusReq failed"));
                break;
            }
        }

        if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_EndObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject for ProcessGetSwDownloadAvailableStatusReq failed.."));
            break;
        }
    }while(0);

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}

static SYSTEM_STATUS ProcessGetCloudLoggerReq(SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS       sys_status = VWSS_API_STATUS_FORBIDDEN_NOT_SUPPORTED;
#ifdef ENABLE_CLOUD_LOGGING
    bool                is_valid   = false;
    unsigned long int time_stamp   = 0;
    CL_Client_Status cl_status     = CLOUD_LOGGER_CLIENT_STATUS_FAILED;
    uint8_t        time_str[STR_FORMATTED_DATE_TIME_STORAGE] = {0};
    uint8_t        emm_details[MW_REQUEST_API_CLOUD_LOGGER_EMM_DETAILS_MAX_LENGTH] = { 0};

    VWSS_LOG_FN_ENTRY();
    do
    {
        if (!ctx)
        {
            VWSS_LOG_ERROR(("Invalid Parameter"));
            sys_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_StartObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject for ProcessGetCloudLoggerReq failed.."));
            sys_status = VWSS_API_STATUS_ERROR;
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Bool_Property_To_JSON(&ctx->json_resp,
            (const char*)MW_REQUEST_API_CLOUD_LOGGER_IS_ENABLED, (bool)CloudloggerClient_isLoggingEnabled())))
        {
            VWSS_LOG_ERROR(("VWS_Format_Bool_Property_To_JSON for CLOUD_LOGGER_IS_ENABLED failed"));
            sys_status = VWSS_API_STATUS_ERROR;
            break;
        }

        cl_status = CloudloggerClient_GetLastEMMDetails(&is_valid, &time_stamp);

        if (CLOUD_LOGGER_CLIENT_STATUS_SUCCESS == cl_status)
        {
            sys_status = VWSS_formatUtcTime((SYSTEMTIME_TIMEDATE)time_stamp, time_str);
            if(sys_status != VWS_STATUS_OK)
            {
                VWSS_LOG_ERROR(("VWSS_formatUtcTime failed with status:%x", sys_status));
                sys_status = VWSS_API_STATUS_ERROR;
                break;
            }

            if (is_valid == true)
            {
                snprintf ((char*)emm_details, sizeof (emm_details), "%s / %s", time_str, MW_REQUEST_API_CLOUD_LOGGER_EMM_DETAILS_VALID);
            }
            else
            {
                snprintf ((char*)emm_details, sizeof (emm_details), "%s / %s", time_str, MW_REQUEST_API_CLOUD_LOGGER_EMM_DETAILS_INVALID);
            }
            emm_details [sizeof (emm_details) -1] = '\0';

            VWSS_LOG_INFO(("ProcessGetCloudLoggerReq formed emm_details:%s", emm_details));

            if(!SYSTEM_STATUS_IS_OK(VWS_Format_String_Property_To_JSON(&ctx->json_resp,
                (const char*)MW_REQUEST_API_CLOUD_LOGGER_EMM_DETAILS, (const char*)emm_details)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed on CLOUD_LOGGER_EMM_DETAILS"));
                sys_status = VWSS_API_STATUS_ERROR;
                break;
            }
        }
        else
        {
            VWSS_LOG_INFO(("CloudloggerClient_GetLastEMMDetails failed CLOUD_LOGGER_EMM_DETAILS Not Available case"));
        }

        if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_EndObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject for ProcessGetCloudLoggerReq failed.."));
            sys_status = VWSS_API_STATUS_ERROR;
            break;
        }
        VWSS_LOG_INFO(("ProcessGetCloudLoggerReq returns success"));
        sys_status = VWSS_API_STATUS_OK;
    }while(0);

#endif /* ENABLE_CLOUD_LOGGING */
    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;

}

SYSTEM_STATUS VWSS_SP_Middleware_API_ProcessTriggerBgTask(SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();
    VWSS_LOG_INFO(("VWSS_SP_Middleware_API_ProcessInitiateBgTask"));

    do
    {
        if (!ctx)
        {
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            VWSS_LOG_ERROR(("Invalid Parameter"));
            break;
        }
        if (ctx->payload_params.bg_action_params.bg_actions == BG_ACTION_UNDEF_MASK)
        {
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            VWSS_LOG_ERROR(("Invalid Parameter"));
            break;
        }
        /* Handling for TPA version retrieval */
        if (ctx->payload_params.bg_action_params.bg_actions & BG_ACTION_FETCH_TPA_VERSION_MASK)
        {
            VWSS_LOG_INFO(("VWSS_SP_Middleware_API_ProcessInitiateBgTask %s", MW_API_BG_ACTION_FETCH_TPA_VERSION));
            if(OSQEasyPost(NULL,0,APP_EV_QUEUE,OSGetTaskID(),APP_TASK,EV_VWS_CSDS_MVS_REQUEST))
            {
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                VWSS_LOG_ERROR(("Post EV_VWSS_FETCH_TPA_VERSION_REQUEST to Engine failed = [%x] ", status));
            }
            else
            {
                status = VWSS_API_STATUS_OK;
                VWSS_LOG_INFO(("post EV_VWSS_FETCH_TPA_VERSION_REQUEST to app task success"));
            }
        }
    }while (FALSE);

    VWSS_LOG_FN_EXIT();
    return status;
}

static SYSTEM_STATUS MapVSKStatusAndAddJson(VWS_JSON_Context_t    *json_resp,
                                                     VC_VSK_SESSION_STATE  vsk_status)
{
    SYSTEM_STATUS   status = VWSS_API_STATUS_ERROR;
    const char      *vsk_status_str = NULL;

    VWSS_LOG_FN_ENTRY();

    switch (vsk_status)
    {
        case VC_VSK_SESSION_STATE_OUTH_TOKEN_API_IN_PROGRESS:
            vsk_status_str = MW_REQUEST_API_VSK_STATUS_OAUTH_IN_PROGRESS;
            break;

        case VC_VSK_SESSION_STATE_OUTH_TOKEN_API_SUCCESS:
            vsk_status_str = MW_REQUEST_API_VSK_STATUS_OAUTH_SUCCESS;
            break;

        case VC_VSK_SESSION_STATE_OUTH_TOKEN_API_FAILED:
            vsk_status_str = MW_REQUEST_API_VSK_STATUS_OAUTH_FAILED;
            break;

        case VC_VSK_SESSION_STATE_ENABLESKILL_API_IN_PROGRESS:
            vsk_status_str = MW_REQUEST_API_VSK_STATUS_ENABLE_SKILL_IN_PROGRESS;
            break;

        case VC_VSK_SESSION_STATE_ENABLESKILL_API_SUCCESS:
            vsk_status_str = MW_REQUEST_API_VSK_STATUS_ENABLE_SKILL_SUCCESS;
            break;

        case VC_VSK_SESSION_STATE_ENABLESKILL_API_FAILED:
            vsk_status_str = MW_REQUEST_API_VSK_STATUS_ENABLE_SKILL_FAILED;
            break;

        case VC_VSK_SESSION_STATE_DISABLESKILL_API_IN_PROGRESS:
            vsk_status_str = MW_REQUEST_API_VSK_STATUS_DISABLE_SKILL_IN_PROGRESS;
            break;

        case VC_VSK_SESSION_STATE_DISABLESKILL_API_SUCCESS:
            vsk_status_str = MW_REQUEST_API_VSK_STATUS_DISABLE_SKILL_SUCCESS;
            break;

        case VC_VSK_SESSION_STATE_DISABLESKILL_API_FAILED:
            vsk_status_str = MW_REQUEST_API_VSK_STATUS_DISABLE_SKILL_FAILED;
            break;

        case VC_VSK_SESSION_STATE_NONE:
            vsk_status_str = MW_REQUEST_API_VSK_STATUS_NONE;
            break;

        default:
            VWSS_LOG_ERROR(("Invalid vsk_status[%d] value", vsk_status));
            break;
    }

    if ((vsk_status_str) && (SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                MW_REQUEST_API_VA_DIAGNOSTICS_VSK_STATUS, vsk_status_str))))
    {
        status = VWSS_API_STATUS_OK;
        VWSS_LOG_INFO(("MapVSKStatusAndAddJson Filled "));
    }
    else
    {
        VWSS_LOG_INFO(("MapVSKStatusAndAddJson Failed [%x] ", status));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapMqttStateAndAddJson(VWS_JSON_Context_t  *json_resp,
                                                     VC_MQTT_STATE        mqtt_state)
{
    SYSTEM_STATUS   status = VWSS_API_STATUS_ERROR;
    const char      *mqtt_state_str = NULL;

    VWSS_LOG_FN_ENTRY();

    switch (mqtt_state)
    {
        case VC_MQTT_STATE_TOPIC_LIST_READY:
            mqtt_state_str = MW_REQUEST_API_MQTT_STATE_TOPIC_LIST_READY;
            break;

        case VC_MQTT_STATE_TOPIC_LOAD_ERROR:
            mqtt_state_str = MW_REQUEST_API_MQTT_STATE_TOPIC_LOAD_ERROR;
            break;

        case VC_MQTT_STATE_CRED_DOWNLOAD_SUCCESS:
            mqtt_state_str = MW_REQUEST_API_MQTT_STATE_CRED_DOWNLOAD_SUCCESS;
            break;

        case VC_MQTT_STATE_CRED_DOWNLOAD_IN_PROGRESS:
            mqtt_state_str = MW_REQUEST_API_MQTT_STATE_CRED_DOWNLOAD_IN_PROGRESS;
            break;

        case VC_MQTT_STATE_CRED_DOWNLOAD_FAILED:
            mqtt_state_str = MW_REQUEST_API_MQTT_STATE_CRED_DOWNLOAD_FAILED;
            break;

        case VC_MQTT_STATE_CRED_MISSING:
            mqtt_state_str = MW_REQUEST_API_MQTT_STATE_CRED_MISSING;
            break;

        case VC_MQTT_STATE_INIT_ERROR:
            mqtt_state_str = MW_REQUEST_API_MQTT_STATE_INIT_ERROR;
            break;

        case VC_MQTT_STATE_NONE:
            mqtt_state_str = MW_REQUEST_API_MQTT_STATE_NONE;
            break;

        default:
            VWSS_LOG_ERROR(("Invalid mqtt_state[%d] value", mqtt_state));
            break;
    }

    if ((mqtt_state_str) && (SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                MW_REQUEST_API_VA_DIAGNOSTICS_MQTT_STATE, mqtt_state_str))))
    {
        status = VWSS_API_STATUS_OK;
        VWSS_LOG_INFO(("MapMqttStateAndAddJson Filled "));
    }
    else
    {
        VWSS_LOG_INFO(("MapMqttStateAndAddJson Failed [%x] ", status));
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapMqttConnectionStateAndAddJson(
                                                VWS_JSON_Context_t      *json_resp,
                                                VC_MQTT_CONNECT_STATE   mqtt_connect_state)
{
    SYSTEM_STATUS   status = VWSS_API_STATUS_ERROR;
    const char      *mqtt_connect_state_str = NULL;

    VWSS_LOG_FN_ENTRY();

    switch (mqtt_connect_state)
    {
        case VC_MQTT_CONNECT_STATE_CONNECTED:
            mqtt_connect_state_str = MW_REQUEST_API_MQTT_CONNECT_STATE_CONNECTED;
            break;

        case VC_MQTT_CONNECT_STATE_CONNECTED_TO_NETWORK:
            mqtt_connect_state_str = MW_REQUEST_API_MQTT_CONNECT_STATE_CONNECTED_TO_NETWORK;
            break;

        case VC_MQTT_CONNECT_STATE_IN_PROGRESS:
            mqtt_connect_state_str = MW_REQUEST_API_MQTT_CONNECT_STATE_IN_PROGRESS;
            break;

        case VC_MQTT_CONNECT_STATE_FAILED_RETRY_IN_PROGRESS:
            mqtt_connect_state_str = MW_REQUEST_API_MQTT_CONNECT_STATE_FAILED_RETRY_IN_PROGRESS;
            break;

        case VC_MQTT_CONNECT_STATE_FAILED:
            mqtt_connect_state_str = MW_REQUEST_API_MQTT_CONNECT_STATE_FAILED;
            break;

        case VC_MQTT_CONNECT_STATE_NONE:
            mqtt_connect_state_str = MW_REQUEST_API_MQTT_CONNECT_STATE_NONE;
            break;

        default:
            VWSS_LOG_ERROR(("Invalid mqtt_connect_state[%d] value", mqtt_connect_state));
            break;
    }

    if ((mqtt_connect_state_str) && (SYSTEM_STATUS_IS_OK(status =
            VWS_Format_String_Property_To_JSON(json_resp,
                MW_REQUEST_API_VA_DIAGNOSTICS_MQTT_CONNECTION_STATE, mqtt_connect_state_str))))
    {
        status = VWSS_API_STATUS_OK;
        VWSS_LOG_INFO(("MapMqttConnectionStateAndAddJson Filled "));
    }
    else
    {
        VWSS_LOG_INFO(("MapMqttConnectionStateAndAddJson Failed [%x] ", status));
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapMqttConnectionErrorAndAddJson(
                                                VWS_JSON_Context_t      *json_resp,
                                                VC_MQTT_CONNECT_ERROR   mqtt_connect_error)
{
    SYSTEM_STATUS   status = VWSS_API_STATUS_ERROR;
    const char      *mqtt_connect_error_str = NULL;

    VWSS_LOG_FN_ENTRY();

    switch (mqtt_connect_error)
    {
        case VC_MQTT_CONNECT_ERROR_NONE:
            mqtt_connect_error_str = MW_REQUEST_API_MQTT_CONNECT_ERROR_NONE;
            break;

        case VC_MQTT_CONNECT_ERROR_FAILURE:
            mqtt_connect_error_str = MW_REQUEST_API_MQTT_CONNECT_ERROR_FAILED;
            break;

        case VC_MQTT_CONNECT_ERROR_CERTIFICATE_DOWNLOAD:
            mqtt_connect_error_str = MW_REQUEST_API_MQTT_CONNECT_CERTIFICATE_DOWNLOAD;
            break;

        case VC_MQTT_CONNECT_ERROR_CERTIFICATE_REVOKED:
            mqtt_connect_error_str = MW_REQUEST_API_MQTT_CONNECT_CERTIFICATE_REVOKED;
            break;

        case VC_MQTT_CONNECT_ERROR_RETRY_IN_PROGRESS:
            mqtt_connect_error_str = MW_REQUEST_API_MQTT_CONNECT_RETRY_IN_PROGRESS;
            break;

        case VC_MQTT_CONNECT_ERROR_TOPIC_MISSING:
            mqtt_connect_error_str = MW_REQUEST_API_MQTT_CONNECT_TOPIC_MISSING;
            break;

        default:
            VWSS_LOG_ERROR(("Invalid mqtt_connect_error[%d] value", mqtt_connect_error));
            break;
    }

    if ((mqtt_connect_error_str) && (SYSTEM_STATUS_IS_OK(status =
            VWS_Format_String_Property_To_JSON(json_resp,
                MW_REQUEST_API_VA_DIAGNOSTICS_MQTT_ERROR_CODE, mqtt_connect_error_str))))
    {
        status = VWSS_API_STATUS_OK;
        VWSS_LOG_INFO(("MapMqttConnectionErrorAndAddJson Filled"));
    }
    else
    {
        VWSS_LOG_INFO(("MapMqttConnectionErrorAndAddJson Failed [%x]", status));
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS FormatVskReceivedTimeAndAddJson(
                                    VWS_JSON_Context_t  *json_resp,
                                    NDS_TIME            last_vsk_received_time)
{
    SYSTEM_STATUS   status = VWSS_API_STATUS_ERROR;
    char            vsk_time[VWS_TEMP_STRING_LENGTH_32B] = {0};
    struct tm       ts = {0};

    VWSS_LOG_FN_ENTRY();

    if (last_vsk_received_time.mjd != 0)
    {
        APIConvertNdsTimeToAnsiTime(&last_vsk_received_time, &ts);
        (void)strftime(vsk_time, (size_t)VWS_TEMP_STRING_LENGTH_32B, "%Y-%m-%dT%H:%M:%SZ", &ts);
    }
    VWSS_LOG_INFO(("FormatVskReceivedTimeAndAddJson: vsk_time[%s]", vsk_time));

    if (SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                (const char *)MW_REQUEST_API_VA_DIAGNOSTICS_VSK_RECEIVED_TIME, vsk_time)))
    {
        status = VWSS_API_STATUS_OK;
        VWSS_LOG_INFO(("FormatVskReceivedTimeAndAddJson Filled"));
    }
    else
    {
        VWSS_LOG_INFO(("FormatVskReceivedTimeAndAddJson Failed[%x]", status));
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ProcessGetVoiceAssistantDiagnosticsReq(SP_MIDDLEWARE_API_CONTEXT *ctx)
{
    SYSTEM_STATUS           sys_status = VWSS_API_STATUS_FORBIDDEN_NOT_SUPPORTED;

    VWSS_LOG_FN_ENTRY();

#ifdef ENABLE_VC_SUPPORT
    DIAGNOSTIC_PARAMETER    diagnostic_parameter = {0};

    do
    {
        if (!ctx)
        {
            VWSS_LOG_ERROR(("Invalid Parameter"));
            sys_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        if (OK != APIGetDiagnosticParameter(VOICE_ASSISTANT_DIAGNOSTICS, &diagnostic_parameter))
        {
            VWSS_LOG_ERROR(("APIGetDiagnosticParameter for VOICE_ASSISTANT_DIAGNOSTICS failed.."));
            sys_status = VWSS_API_STATUS_ERROR;
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_StartObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject for ProcessGetVoiceAssistantDiagnosticsReq failed.."));
            sys_status = VWSS_API_STATUS_ERROR;
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Bool_Property_To_JSON(
                &ctx->json_resp, (const char *)MW_REQUEST_API_VA_DIAGNOSTICS_IS_AUTHORIZED,
                diagnostic_parameter.vc_info.is_authorized)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Bool_Property_To_JSON for MW_REQUEST_API_VA_DIAGNOSTICS_IS_AUTHORIZED failed"));
            sys_status = VWSS_API_STATUS_ERROR;
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Bool_Property_To_JSON(
                &ctx->json_resp, (const char *)MW_REQUEST_API_VA_DIAGNOSTICS_IS_ENABLED,
                diagnostic_parameter.vc_info.is_enabled)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Bool_Property_To_JSON for MW_REQUEST_API_VA_DIAGNOSTICS_IS_ENABLED failed"));
            sys_status = VWSS_API_STATUS_ERROR;
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Bool_Property_To_JSON(
                &ctx->json_resp, (const char *)MW_REQUEST_API_VA_DIAGNOSTICS_IS_MQTT_CONNECTED,
                diagnostic_parameter.vc_info.is_mqtt_connected)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Bool_Property_To_JSON for MW_REQUEST_API_VA_DIAGNOSTICS_IS_MQTT_CONNECTED failed"));
            sys_status = VWSS_API_STATUS_ERROR;
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Bool_Property_To_JSON(
                &ctx->json_resp, (const char *)MW_REQUEST_API_VA_DIAGNOSTICS_IS_ACL_CONNECTED,
                diagnostic_parameter.vc_info.is_acl_connected)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Bool_Property_To_JSON for MW_REQUEST_API_VA_DIAGNOSTICS_IS_ACL_CONNECTED failed"));
            sys_status = VWSS_API_STATUS_ERROR;
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Bool_Property_To_JSON(
                &ctx->json_resp, (const char *)MW_REQUEST_API_VA_DIAGNOSTICS_IS_APPMODE_CONNECTED,
                diagnostic_parameter.vc_info.is_appmode_connected)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Bool_Property_To_JSON for MW_REQUEST_API_VA_DIAGNOSTICS_IS_APPMODE_CONNECTED failed"));
            sys_status = VWSS_API_STATUS_ERROR;
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Bool_Property_To_JSON(
                &ctx->json_resp, (const char *)MW_REQUEST_API_VA_DIAGNOSTICS_IS_AVS_ACTIVE,
                diagnostic_parameter.vc_info.is_avs_active)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Bool_Property_To_JSON for MW_REQUEST_API_VA_DIAGNOSTICS_IS_AVS_ACTIVE failed"));
            sys_status = VWSS_API_STATUS_ERROR;
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Bool_Property_To_JSON(
                &ctx->json_resp, (const char *)MW_REQUEST_API_VA_DIAGNOSTICS_IS_OTT_APP_ACTIVE,
                diagnostic_parameter.vc_info.is_ottapp_active)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Bool_Property_To_JSON for MW_REQUEST_API_VA_DIAGNOSTICS_IS_OTT_APP_ACTIVE failed"));
            sys_status = VWSS_API_STATUS_ERROR;
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Bool_Property_To_JSON(
                &ctx->json_resp, (const char *)MW_REQUEST_API_VA_DIAGNOSTICS_IS_CA_ERROR_PRESENT,
                diagnostic_parameter.vc_info.is_ca_error_present)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Bool_Property_To_JSON for MW_REQUEST_API_VA_DIAGNOSTICS_IS_CA_ERROR_PRESENT failed"));
            sys_status = VWSS_API_STATUS_ERROR;
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Bool_Property_To_JSON(
                &ctx->json_resp, (const char *)MW_REQUEST_API_VA_DIAGNOSTICS_IS_UI_READY,
                diagnostic_parameter.vc_info.is_ui_ready)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Bool_Property_To_JSON for MW_REQUEST_API_VA_DIAGNOSTICS_IS_UI_READY failed"));
            sys_status = VWSS_API_STATUS_ERROR;
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Bool_Property_To_JSON(
                &ctx->json_resp, (const char *)MW_REQUEST_API_VA_DIAGNOSTICS_IS_RESOURCE_RELEASED,
                diagnostic_parameter.vc_info.is_resource_released)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Bool_Property_To_JSON for MW_REQUEST_API_VA_DIAGNOSTICS_IS_RESOURCE_RELEASED failed"));
            sys_status = VWSS_API_STATUS_ERROR;
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Bool_Property_To_JSON(
                &ctx->json_resp, (const char *)MW_REQUEST_API_VA_DIAGNOSTICS_IS_FFV_AUDIO_PIPE_STARTED,
                diagnostic_parameter.vc_info.is_ffv_audio_pipe_started)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Bool_Property_To_JSON for MW_REQUEST_API_VA_DIAGNOSTICS_IS_FFV_AUDIO_PIPE_STARTED failed"));
            sys_status = VWSS_API_STATUS_ERROR;
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(VWS_Format_String_Property_To_JSON(
                &ctx->json_resp, (const char *)MW_REQUEST_API_VA_DIAGNOSTICS_DEVICE_ID,
                (const char *)diagnostic_parameter.vc_info.device_id)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for MW_REQUEST_API_VA_DIAGNOSTICS_DEVICE_ID failed"));
            sys_status = VWSS_API_STATUS_ERROR;
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(FormatVskReceivedTimeAndAddJson(&ctx->json_resp,
                diagnostic_parameter.vc_info.last_vsk_received_time)))
        {
            VWSS_LOG_ERROR(("FormatVskReceivedTimeAndAddJson for MW_REQUEST_API_VA_DIAGNOSTICS_VSK_RECEIVED_TIME failed"));
            sys_status = VWSS_API_STATUS_ERROR;
            break;
        }

        if (diagnostic_parameter.vc_info.last_vsk_payload &&
            !SYSTEM_STATUS_IS_OK(VWS_Format_String_Property_To_JSON(
                &ctx->json_resp, (const char *)MW_REQUEST_API_VA_DIAGNOSTICS_VSK_PAYLOAD,
                (const char *)diagnostic_parameter.vc_info.last_vsk_payload)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for MW_REQUEST_API_VA_DIAGNOSTICS_VSK_PAYLOAD failed"));
            sys_status = VWSS_API_STATUS_ERROR;
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(MapVSKStatusAndAddJson(&ctx->json_resp,
                diagnostic_parameter.vc_info.vsk_status)))
        {
            VWSS_LOG_ERROR(("MapVSKStatusAndAddJson for MW_REQUEST_API_VA_DIAGNOSTICS_VSK_STATUS failed"));
            sys_status = VWSS_API_STATUS_ERROR;
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(MapMqttStateAndAddJson(&ctx->json_resp,
                diagnostic_parameter.vc_info.mqtt_state)))
        {
            VWSS_LOG_ERROR(("MapMqttStateAndAddJson for MW_REQUEST_API_VA_DIAGNOSTICS_MQTT_STATE failed"));
            sys_status = VWSS_API_STATUS_ERROR;
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(MapMqttConnectionStateAndAddJson(&ctx->json_resp,
                diagnostic_parameter.vc_info.mqtt_connect_state)))
        {
            VWSS_LOG_ERROR(("MapMqttConnectionStateAndAddJson for MW_REQUEST_API_VA_DIAGNOSTICS_MQTT_CONNECTION_STATE failed"));
            sys_status = VWSS_API_STATUS_ERROR;
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(MapMqttConnectionErrorAndAddJson(&ctx->json_resp,
                diagnostic_parameter.vc_info.mqtt_connect_error)))
        {
            VWSS_LOG_ERROR(("MapMqttConnectionErrorAndAddJson for MW_REQUEST_API_VA_DIAGNOSTICS_MQTT_ERROR_CODE failed"));
            sys_status = VWSS_API_STATUS_ERROR;
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_EndObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject for ProcessGetVoiceAssistantDiagnosticsReq failed.."));
            sys_status = VWSS_API_STATUS_ERROR;
            break;
        }

        VWSS_LOG_INFO(("ProcessGetVoiceAssistantDiagnosticsReq returns success"));
        sys_status = VWSS_API_STATUS_OK;
    }while(0);
#endif /* ENABLE_VC_SUPPORT */

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}


