/******************************************************************************
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Service Provider REF DEVICES API
*  Task/Module Name    : SP DEVICES
*  File Name           : vwss_sp_ref_devices_patch_resp.c
*  Author              : REF team
*  Originated          : 26 April 2017
*
*  Description         : This file provides the remote action flavour of
*                        implementation for the REF DEVICES API
*                        where JEPG performs required actions.

*
******************************************************************************/
        /* CMCF Includes */
#include "diag_log.h"
#include "systemutil_thread.h"
#include "systemutil_dlist.h"
#include "systemitc_api.h"
#include "systemtime.h"
#include "systemlang.h"
#include "dbengine_api.h"
#include "systemutil_json.h"
#include "threadpool_api.h"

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
#include "istorage.h"
#include "vws_mem.h"
#include "dvbeim.h"
#include "purchase.h"
#include "xtveim.h"
#include "context.h"
#include "diagnostics.h"
#include "stream.h"
#include "system.h"
#include "xtvcontrol.h"
#include "autostandby.h"
#ifdef ALIGN_WITH_OVP
#include "cloud_sync.h"
#include "appevent.h"
#endif
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
#include "pluggabledevice.h"
#include "wifi.h"
#endif

    /* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

#ifdef FEATURE_BLUETOOTH
#include "bluetooth.h"
#endif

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

#include "vws_platform.h"
#include "vwss_sp_ref_devices.h"
#include "apihdtv.h"
#include "hidef.h"
#ifdef ALIGN_WITH_OVP
#include "nwm.h"
#endif


#define IS_BIT_SET(a, b)    ((a & b) == b)

extern STATUS STORAGE_SetHDValuesToCore(PERSISTENT_HD_PORT *persistent_hd_port);

/***************** Static Variables Declarations *******************/
/* Depending on properties we will get and frame the json response callbackfun function */
typedef struct _REF_DEVICES_SETTINGS_PROPERTY_
{
    ULONG mask_bit;
    SYSTEM_STATUS (*set_callbackfun)(SP_REF_DEVICES_CONTEXT *ctx);
} REF_DEVICES_SETTINGS_PROPERTY;

typedef struct _REF_DEVICES_SETTINGS_VIDEO_PROPERTY_
{
    ULONG mask_bit;
    SYSTEM_STATUS (*set_callbackfun)(SP_REF_DEVICES_CONTEXT *ctx, UBYTE output_type);
} REF_DEVICES_SETTINGS_VIDEO_PROPERTY;

typedef struct _REF_DEVICES_SETTINGS_ATTRIBUTES_
{
    NVRAM_HD_SETTINGS nvram_hd_settings;
    NVRAM_GENERAL_SETTINGS nvramData;
    USHORT group_id;
    DISPLAY_FORMAT display_format;
} REF_DEVICES_SETTINGS_ATTRIBUTES;

/***************Static functions Declarations*****************************/
static SYSTEM_STATUS MapJsonValueToResolution(UBYTE *param_value, DISPLAY_RESOLUTION *resolution);
static void FillHDPortInfoFromNVHDsettings(NVRAM_HD_SETTINGS *nvram_hd_settings,
                                           PERSISTENT_HD_PORT *hd_port);
static SYSTEM_STATUS MapJsonValueToAspectRatio(UBYTE *param_value, UBYTE *value);
static SYSTEM_STATUS MapJsonNValueToTvType(UBYTE *param_value, UBYTE *tv_type);
static SYSTEM_STATUS MapJsonValueToRefreshRate(UBYTE *param_value, UBYTE *value);
static SYSTEM_STATUS GetDisplayFormatFromJSONString(UBYTE *param_value,
                                                    UBYTE aspect_ratio,
                                                    UBYTE *nv_display_format,
                                                    DISPLAY_FORMAT *core_type);
static SYSTEM_STATUS GetGroupId(UBYTE tv_type, USHORT *group_id);

static SYSTEM_STATUS SetVideoResolution(SP_REF_DEVICES_CONTEXT *ctx, UBYTE output_type);
static SYSTEM_STATUS SetVideoAspectRatio(SP_REF_DEVICES_CONTEXT *ctx, UBYTE output_type);
static SYSTEM_STATUS SetVideoTVFormat(SP_REF_DEVICES_CONTEXT *ctx, UBYTE output_type);
static SYSTEM_STATUS GetSettingAttributesAndCache(REF_DEVICES_SETTINGS_ATTRIBUTES *settings_cache_info);
static SYSTEM_STATUS ResetSettingsAttributes(REF_DEVICES_SETTINGS_ATTRIBUTES *settings_cache_info);
static SYSTEM_STATUS MapJsonNValueToAudioPref(UBYTE *param_value, _out_ UBYTE *audio_pref);
static SYSTEM_STATUS SetAudioHDMIDelay(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS SetAudioHDMIOutput(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS SetAudioSPDIFDelay(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS SetAudioSPDIFOutput(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS SetSDVideoOutputSettings(SP_REF_DEVICES_VIDEO_SETTINGS_PARAMS *video_settings);

static SYSTEM_STATUS SetStartGuardTime(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS SetEndGuardTime(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS SetStandbyMode(SP_REF_DEVICES_CONTEXT *ctx);

static SYSTEM_STATUS SetReminderSettingsTuneType(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS SetReminderSettingsAlertTime(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS MapJsonNValueToReminderTuneType(UBYTE *param_value, UBYTE *tune_option);
static SYSTEM_STATUS SetHomeScreenTimeout(SP_REF_DEVICES_CONTEXT *ctx);
/***************** Static Variables Definitions *******************/
static REF_DEVICES_SETTINGS_VIDEO_PROPERTY f_ref_set_settings_attr[] = {
            {REF_DEVICES_SETTINGS_VIDEO_RESOLUTION_MASK,        SetVideoResolution},
            {REF_DEVICES_SETTINGS_VIDEO_OUTPUT_MASK,            NULL},
            {REF_DEVICES_SETTINGS_VIDEO_ASPECT_RATIO_MASK,      SetVideoAspectRatio},
            {REF_DEVICES_SETTINGS_VIDEO_TV_FORMAT_MASK,         SetVideoTVFormat}
        };

static REF_DEVICES_SETTINGS_PROPERTY f_ref_set_audio_settings_attr[] = {
            {REF_DEVICES_SETTINGS_AUDIO_HDMI_DELAY_MASK,          SetAudioHDMIDelay},
            {REF_DEVICES_SETTINGS_AUDIO_HDMI_OUTPUT_MASK,         SetAudioHDMIOutput},
            {REF_DEVICES_SETTINGS_AUDIO_SPDIF_DELAY_MASK,         SetAudioSPDIFDelay},
            {REF_DEVICES_SETTINGS_AUDIO_SPDIF_OUTPUT_MASK,        SetAudioSPDIFOutput}
        };

static REF_DEVICES_SETTINGS_PROPERTY f_ref_set_pvr_settings_attr[] = {
            {REF_DEVICES_SETTINGS_PVR_START_GUARD_TIME_MASK,             SetStartGuardTime},
            {REF_DEVICES_SETTINGS_PVR_END_GUARD_TIME_MASK,               SetEndGuardTime}
        };

static REF_DEVICES_SETTINGS_PROPERTY f_ref_set_standby_settings_attr[] = {
      {REF_DEVICES_SETTINGS_STANDBY_MODE_MASK, SetStandbyMode}
    };

static REF_DEVICES_SETTINGS_PROPERTY f_ref_set_reminder_settings_attr[] = {
      {REF_DEVICES_SETTINGS_REMINDER_ALERT_TIME_MASK, SetReminderSettingsAlertTime},
      {REF_DEVICES_SETTINGS_REMINDER_TUNE_TYPE_MASK, SetReminderSettingsTuneType}
    };

static REF_DEVICES_SETTINGS_PROPERTY f_ref_patch_settings_attr[] = {
      {REF_DEVICES_SETTINGS_REMINDER_ALERT_TIME_MASK, SetReminderSettingsAlertTime},
      {REF_DEVICES_SETTINGS_REMINDER_TUNE_TYPE_MASK, SetReminderSettingsTuneType},
      {REF_DEVICES_SETTINGS_HOME_SCREEN_TIMEOUT_MASK, SetHomeScreenTimeout}
    };

DeviceSettingsChangeTMSCallback f_notifyTMSDeviceSettingsChange = NULL;

SYSTEM_STATUS VWSS_Ref_Devices_ProcessSetAudioSettingsRequest(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    uint32_t setting_idx = 0;
    uint32_t setting_max = 0;

    VWSS_LOG_FN_ENTRY();

   setting_max = NELEMENTS(f_ref_set_audio_settings_attr);
    for (setting_idx = 0; setting_idx < setting_max; setting_idx++)
    {
        /* calls the appropriate function depending on given attributes to set */
        if ((NULL != f_ref_set_audio_settings_attr[setting_idx].set_callbackfun)
                        && IS_BIT_SET(ctx->payload_params.settings_params.commit_mask,
                        f_ref_set_audio_settings_attr[setting_idx].mask_bit))
        {
            if (!SYSTEM_STATUS_IS_OK(status = f_ref_set_audio_settings_attr[setting_idx].set_callbackfun(ctx)))
            {
                VWSS_LOG_ERROR(("Set Settings Failed status=0x%x", status));
                break;
            }
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}


SYSTEM_STATUS VWSS_Ref_Devices_ProcessSetSettingsRequest(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    uint32_t setting_idx = 0;
    uint32_t setting_max = 0;
    REF_DEVICES_SETTINGS_ATTRIBUTES settings_cache_info;
    UBYTE set_video_output[TOTAL_TV_TYPE] = {0};
    UBYTE output_type = 0;
    UBYTE tv_type;
    PERSISTENT_VIDEO_CONTROL video_control = {{{{0}}}};

    VWSS_LOG_FN_ENTRY();

    /* Cache current settings */
    if (!SYSTEM_STATUS_IS_OK(status = GetSettingAttributesAndCache(&settings_cache_info)))
    {
        VWSS_LOG_ERROR(("GetSettingAttributesAndCache Failed status=0x%x", status));
    }
    else
    {
        for (output_type = 0;
            (output_type < ctx->payload_params.settings_params.total_video_output) &&
            SYSTEM_STATUS_IS_OK(status); output_type++)
        {
            if (!SYSTEM_STATUS_IS_OK(status = MapJsonNValueToTvType(
                ctx->payload_params.settings_params.video_settings[output_type].video_output,
                &tv_type)))
            {
                VWSS_LOG_ERROR(("MapJSONValueToTvType Failed"));
                status = VWSS_API_STATUS_INVALID_PARAMETER;
            }
            else if (tv_type == REF_TV_TYPE_HD)
            {
                /* Set HD settings */
                if (TRUE == set_video_output[REF_TV_TYPE_HD])
                {
                    status = VWSS_API_STATUS_INVALID_PARAMETER;
                    break;
                }

                set_video_output[REF_TV_TYPE_HD] = TRUE;
                setting_max = NELEMENTS(f_ref_set_settings_attr);
                for (setting_idx = 0; setting_idx < setting_max; setting_idx++)
                {
                    /* calls the appropriate function depending on given attributes to set */
                    if ((NULL != f_ref_set_settings_attr[setting_idx].set_callbackfun)
                                    && IS_BIT_SET(ctx->payload_params.settings_params.commit_mask,
                                    f_ref_set_settings_attr[setting_idx].mask_bit))
                    {
                        if (!SYSTEM_STATUS_IS_OK(status = f_ref_set_settings_attr[setting_idx].set_callbackfun(ctx,output_type)))
                        {
                            VWSS_LOG_ERROR(("Set Settings Failed status=0x%x", status));
                            break;
                        }
                    }
                }
            }
            else if (tv_type == REF_TV_TYPE_SD)
            {
                /* Set SD settings */
                if (TRUE == set_video_output[REF_TV_TYPE_SD])
                {
                    status = VWSS_API_STATUS_INVALID_PARAMETER;
                    break;
                }

                set_video_output[REF_TV_TYPE_SD] = TRUE;
                if (!SYSTEM_STATUS_IS_OK(status = SetSDVideoOutputSettings(
                    &ctx->payload_params.settings_params.video_settings[output_type])))
                {
                    VWSS_LOG_ERROR(("SetSDVideoOutputSettings Failed status=0x%x", status));
                }
            }
        }

        /* Set TV Type in NVRAM */
        video_control.tv_type = tv_type;
        video_control.commitMask = COMMIT_TV_TYPE_MASK;
        if (OK != (ENGAPIStorageSetVideoControl(&video_control)))
        {
            VWSS_LOG_ERROR(("ENGAPIStorageSetVideoControl Failed!!"));
        }

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            /* Reset settings on failure */
            if (!SYSTEM_STATUS_IS_OK(ResetSettingsAttributes(&settings_cache_info)))
            {
                VWSS_LOG_ERROR(("ResetSettingsAttributes Failed"));
            }
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

void VWSS_Ref_Devices_RegisterTMSSettingsChangedCB(DeviceSettingsChangeTMSCallback callback)
{
    VWSS_LOG_FN_ENTRY();

    f_notifyTMSDeviceSettingsChange = callback;

    VWSS_LOG_FN_EXIT(VWSS_API_STATUS_OK);
}

static SYSTEM_STATUS GetSettingAttributesAndCache(REF_DEVICES_SETTINGS_ATTRIBUTES *settings_cache_info)
{

    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    UBYTE tv_type = REF_TV_TYPE_HD;

    VWSS_LOG_FN_ENTRY();

    /*Backup HD settings*/
    if (OK != STORAGE_API_GetHDSettings(&settings_cache_info->nvram_hd_settings))
    {
        VWSS_LOG_ERROR(("STORAGE_API_GetHDSettings Failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = GetGroupId(tv_type, &settings_cache_info->group_id)))
    {
        VWSS_LOG_ERROR((" GetGroupId FAILED"));
    }
    else if (OK != APIGetAspectRatioAndDisplayFormat(settings_cache_info->group_id,DF_TYPE_PREFERRED,
                   (TV_ASPECT_RATIOS *)&settings_cache_info->nvram_hd_settings.aspect_ratio,
                   &settings_cache_info->display_format,NULL))
    {
        VWSS_LOG_ERROR(("APIGetAspectRatioAndDisplayFormat Failed for  group_id:%d ",settings_cache_info->group_id));
    }
    else
    {
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ResetSettingsAttributes(REF_DEVICES_SETTINGS_ATTRIBUTES *settings_cache_info)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    PERSISTENT_HD_PORT hd_port = {{0}};

    VWSS_LOG_FN_ENTRY();

    /* Setting both Aspect Ratio and Display Format */
    if (OK != APISetAspectRatioAndDisplayFormat(settings_cache_info->group_id , DF_TYPE_PREFERRED,
                        (TV_ASPECT_RATIOS)settings_cache_info->nvram_hd_settings.aspect_ratio,
                            settings_cache_info->display_format,-1))
    {
        VWSS_LOG_ERROR(("APISetAspectRatioAndDisplayFormat Failed for group_id[%d]",settings_cache_info->group_id));
        goto Exit;
    }

    FillHDPortInfoFromNVHDsettings(&settings_cache_info->nvram_hd_settings, &hd_port);

    /*Takes care of setting resolution for all the active ports.*/
    if (OK != STORAGE_SetHDValuesToCore(&hd_port))
    {
        VWSS_LOG_ERROR(("STORAGE_API_PutHDSettings Failed "));
        goto Exit;
    }
    /*Set All the values to NVRAM */
    else if (OK != STORAGE_API_PutHDSettings(&settings_cache_info->nvram_hd_settings))
    {
        VWSS_LOG_ERROR(("STORAGE_API_PutHDSettings Failed "));
        goto Exit;
    }
    else
    {
        status = VWSS_API_STATUS_OK;
    }

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapJsonValueToResolution(UBYTE *param_value, _out_ DISPLAY_RESOLUTION *resolution)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    if (ERR_IS_OK(strcmp_s(JSON_REF_DEVICE_VIDEO_RESOLUTION_2160P, sizeof(JSON_REF_DEVICE_VIDEO_RESOLUTION_2160P),
                                  (const char*)param_value, &str_operation_ret_status)) && (!str_operation_ret_status))
    {
        *resolution = DR_3840X2160P;
    }
    else if (ERR_IS_OK(strcmp_s(JSON_REF_DEVICE_VIDEO_RESOLUTION_1080P, sizeof(JSON_REF_DEVICE_VIDEO_RESOLUTION_1080P),
                                  (const char*)param_value, &str_operation_ret_status)) && (!str_operation_ret_status))
    {
        *resolution = DR_1920X1080P;
    }
    else if (ERR_IS_OK(strcmp_s(JSON_REF_DEVICE_VIDEO_RESOLUTION_1080I, sizeof(JSON_REF_DEVICE_VIDEO_RESOLUTION_1080I),
                              (const char*)param_value, &str_operation_ret_status)) && (!str_operation_ret_status))
    {
        *resolution = DR_1920X1080I;
    }
    else if (ERR_IS_OK(strcmp_s(JSON_REF_DEVICE_VIDEO_RESOLUTION_720P, sizeof(JSON_REF_DEVICE_VIDEO_RESOLUTION_720P),
                              (const char*)param_value, &str_operation_ret_status)) && (!str_operation_ret_status))
    {
        *resolution = DR_1280X720P;
    }
    else if (ERR_IS_OK(strcmp_s(JSON_REF_DEVICE_VIDEO_RESOLUTION_576P, sizeof(JSON_REF_DEVICE_VIDEO_RESOLUTION_576P),
                              (const char*)param_value, &str_operation_ret_status)) && (!str_operation_ret_status))
    {
        *resolution = DR_720X576P;
    }
    else if (ERR_IS_OK(strcmp_s(JSON_REF_DEVICE_VIDEO_RESOLUTION_576I, sizeof(JSON_REF_DEVICE_VIDEO_RESOLUTION_576I),
                              (const char*)param_value, &str_operation_ret_status)) && (!str_operation_ret_status))
    {
       /* Below value is not there in spec. But video resolution 576i is seen on box */
        *resolution = DR_720X576I;
    }
    else if (ERR_IS_OK(strcmp_s(JSON_REF_DEVICE_VIDEO_RESOLUTION_480P, sizeof(JSON_REF_DEVICE_VIDEO_RESOLUTION_480P),
                              (const char*)param_value, &str_operation_ret_status)) && (!str_operation_ret_status))
    {
        *resolution = DR_720X480P;
    }
    else if (ERR_IS_OK(strcmp_s(JSON_REF_DEVICE_VIDEO_RESOLUTION_480I, sizeof(JSON_REF_DEVICE_VIDEO_RESOLUTION_480I),
                              (const char*)param_value, &str_operation_ret_status)) && (!str_operation_ret_status))
    {
        *resolution = DR_720X480I;
    }
    else if (ERR_IS_OK(strcmp_s(JSON_REF_DEVICE_VIDEO_RESOLUTION_AUTO, sizeof(JSON_REF_DEVICE_VIDEO_RESOLUTION_AUTO),
                          (const char*)param_value, &str_operation_ret_status)) && (!str_operation_ret_status))
    {
        *resolution = DR_AUTO;
    }
    else if (ERR_IS_OK(strcmp_s(JSON_REF_DEVICE_VIDEO_RESOLUTION_TV_PREFERRED, sizeof(JSON_REF_DEVICE_VIDEO_RESOLUTION_TV_PREFERRED),
                          (const char*)param_value, &str_operation_ret_status)) && (!str_operation_ret_status))
    {
        *resolution = DR_PASS_THROUGH;
    }
    else
    {
        VWSS_LOG_ERROR(("videoResolution invalid paramter"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapJsonNValueToTvType(UBYTE *param_value, _out_ UBYTE *tv_type)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    if (ERR_IS_OK(strcmp_s(JSON_REF_DEVICE_VIDEO_OUTPUT_HDMI, sizeof(JSON_REF_DEVICE_VIDEO_OUTPUT_HDMI),
                (const char*)param_value, &str_operation_ret_status)) && (!str_operation_ret_status))
    {
        *tv_type = REF_TV_TYPE_HD;
    }
    else if (ERR_IS_OK(strcmp_s(JSON_REF_DEVICE_VIDEO_OUTPUT_COMPOSITE, sizeof(JSON_REF_DEVICE_VIDEO_OUTPUT_COMPOSITE),
                (const char*)param_value, &str_operation_ret_status)) && (!str_operation_ret_status))
    {
        *tv_type = REF_TV_TYPE_SD;
    }
    else if (ERR_IS_OK(strcmp_s(JSON_REF_DEVICE_VIDEO_OUTPUT_AUTO, sizeof(JSON_REF_DEVICE_VIDEO_OUTPUT_AUTO),
                (const char*)param_value, &str_operation_ret_status)) && (!str_operation_ret_status))
    {
        /*do nothing for auto*/
    }
    else
    {
        VWSS_LOG_ERROR(("Invalid TV type"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapJsonValueToAspectRatio(UBYTE *param_value, _out_ UBYTE *value)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    if (ERR_IS_OK(strcmp_s(JSON_REF_DEVICE_VIDEO_ASPECT_RATIO_16X9, sizeof(JSON_REF_DEVICE_VIDEO_ASPECT_RATIO_16X9),
                (const char*)param_value, &str_operation_ret_status)) && (!str_operation_ret_status))
    {
        *value = TV_16_9;
    }
    else if (ERR_IS_OK(strcmp_s(JSON_REF_DEVICE_VIDEO_ASPECT_RATIO_4X3, sizeof(JSON_REF_DEVICE_VIDEO_ASPECT_RATIO_4X3),
                (const char*)param_value, &str_operation_ret_status)) && (!str_operation_ret_status))
    {
        *value = TV_4_3;
    }
    else
    {
        VWSS_LOG_ERROR(("videoAspectRatio invalid paramter"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapJsonValueToRefreshRate(UBYTE *param_value, _out_ UBYTE *value)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    if (ERR_IS_OK(strcmp_s(JSON_REF_DEVICE_VIDEO_REFRESH_RATE_AUTO, sizeof(JSON_REF_DEVICE_VIDEO_REFRESH_RATE_AUTO),
                (const char*)param_value, &str_operation_ret_status)) && (!str_operation_ret_status))
    {
        *value = RF_AUTO;
    }
    else if (ERR_IS_OK(strcmp_s(JSON_REF_DEVICE_VIDEO_REFRESH_RATE_23_976HZ, sizeof(JSON_REF_DEVICE_VIDEO_REFRESH_RATE_23_976HZ),
                (const char*)param_value, &str_operation_ret_status)) && (!str_operation_ret_status))
    {
        *value = RF_23_976HZ;
    }
    else if (ERR_IS_OK(strcmp_s(JSON_REF_DEVICE_VIDEO_REFRESH_RATE_24HZ, sizeof(JSON_REF_DEVICE_VIDEO_REFRESH_RATE_24HZ),
                (const char*)param_value, &str_operation_ret_status)) && (!str_operation_ret_status))
    {
        *value = RF_24HZ;
    }
    else if (ERR_IS_OK(strcmp_s(JSON_REF_DEVICE_VIDEO_REFRESH_RATE_25HZ, sizeof(JSON_REF_DEVICE_VIDEO_REFRESH_RATE_25HZ),
                (const char*)param_value, &str_operation_ret_status)) && (!str_operation_ret_status))
    {
        *value = RF_25HZ;
    }
    else if (ERR_IS_OK(strcmp_s(JSON_REF_DEVICE_VIDEO_REFRESH_RATE_29_97HZ, sizeof(JSON_REF_DEVICE_VIDEO_REFRESH_RATE_29_97HZ),
                (const char*)param_value, &str_operation_ret_status)) && (!str_operation_ret_status))
    {
        *value = RF_29_97HZ;
    }
    else if (ERR_IS_OK(strcmp_s(JSON_REF_DEVICE_VIDEO_REFRESH_RATE_30HZ, sizeof(JSON_REF_DEVICE_VIDEO_REFRESH_RATE_30HZ),
                (const char*)param_value, &str_operation_ret_status)) && (!str_operation_ret_status))
    {
        *value = RF_30HZ;
    }
    else if (ERR_IS_OK(strcmp_s(JSON_REF_DEVICE_VIDEO_REFRESH_RATE_50HZ, sizeof(JSON_REF_DEVICE_VIDEO_REFRESH_RATE_50HZ),
                (const char*)param_value, &str_operation_ret_status)) && (!str_operation_ret_status))
    {
        *value = RF_50HZ;
    }
    else if (ERR_IS_OK(strcmp_s(JSON_REF_DEVICE_VIDEO_REFRESH_RATE_59_9HZ, sizeof(JSON_REF_DEVICE_VIDEO_REFRESH_RATE_59_9HZ),
                (const char*)param_value, &str_operation_ret_status)) && (!str_operation_ret_status))
    {
        *value = RF_59_94HZ;
    }
    else if (ERR_IS_OK(strcmp_s(JSON_REF_DEVICE_VIDEO_REFRESH_RATE_60HZ, sizeof(JSON_REF_DEVICE_VIDEO_REFRESH_RATE_60HZ),
                (const char*)param_value, &str_operation_ret_status)) && (!str_operation_ret_status))
    {
        *value = RF_60HZ;
    }
    else
    {
        VWSS_LOG_ERROR(("videoRefreshRate invalid paramter"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}


static SYSTEM_STATUS GetDisplayFormatFromJSONString(UBYTE *param_value,
                                                    UBYTE aspect_ratio,
                                                    _out_ UBYTE *nv_display_format,
                                                    _out_ DISPLAY_FORMAT *core_type)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    switch (aspect_ratio)
    {
        case TV_4_3:
            if (ERR_IS_OK(strcmp_s(JSON_REF_DEVICE_VIDEO_TV_FORMAT_LETTER_BOX, sizeof(JSON_REF_DEVICE_VIDEO_TV_FORMAT_LETTER_BOX),
                        (const char*)param_value, &str_operation_ret_status)) && (!str_operation_ret_status))
            {
                *core_type = DF_LETTER_BOX;
                *nv_display_format = DISPLAY_MODE_LETTERBOX;
            }
            else if (ERR_IS_OK(strcmp_s(JSON_REF_DEVICE_VIDEO_TV_FORMAT_PAN_SCAN, sizeof(JSON_REF_DEVICE_VIDEO_TV_FORMAT_PAN_SCAN),
                            (const char*)param_value, &str_operation_ret_status)) && (!str_operation_ret_status))
            {
                *core_type = DF_CENTER_CUT_12_5_PERCENT;
                *nv_display_format = DISPLAY_MODE_HORIZ_PAN_SCAN;
            }
            else if (ERR_IS_OK(strcmp_s(JSON_REF_DEVICE_VIDEO_TV_FORMAT_FULL_SCREEN, sizeof(JSON_REF_DEVICE_VIDEO_TV_FORMAT_FULL_SCREEN),
                            (const char*)param_value, &str_operation_ret_status)) && (!str_operation_ret_status))
            {
                *core_type = DF_FIT_TO_SCREEN;
                *nv_display_format = DISPLAY_MODE_HORIZ_COMPRESSION;
            }
            else
            {
                VWSS_LOG_ERROR(("videotvFormat invalid paramter"));
                status = VWSS_API_STATUS_INVALID_PARAMETER;
            }
            break;
        case TV_16_9:
            if (ERR_IS_OK(strcmp_s(JSON_REF_DEVICE_VIDEO_TV_FORMAT_PILLAR_BOX, sizeof(JSON_REF_DEVICE_VIDEO_TV_FORMAT_PILLAR_BOX),
                        (const char*)param_value, &str_operation_ret_status)) && (!str_operation_ret_status))
            {
                *core_type = DF_PILLAR_BOX;
                *nv_display_format = DISPLAY_MODE_PILLARBOX;
            }
            else if (ERR_IS_OK(strcmp_s(JSON_REF_DEVICE_VIDEO_TV_FORMAT_CUT_TOP_AND_BOTTOM, sizeof(JSON_REF_DEVICE_VIDEO_TV_FORMAT_CUT_TOP_AND_BOTTOM),
                        (const char*)param_value, &str_operation_ret_status)) && (!str_operation_ret_status))
            {
                *core_type = DF_CENTER_CUT_12_5_PERCENT;
                *nv_display_format = DISPLAY_MODE_VERT_PAN_SCAN;
            }
            else if (ERR_IS_OK(strcmp_s(JSON_REF_DEVICE_VIDEO_TV_FORMAT_FULL_SCREEN, sizeof(JSON_REF_DEVICE_VIDEO_TV_FORMAT_FULL_SCREEN),
                        (const char*)param_value, &str_operation_ret_status)) && (!str_operation_ret_status))
            {
                *core_type = DF_FIT_TO_SCREEN;
                *nv_display_format = DISPLAY_MODE_HORIZ_EXPANSION;
            }
            else
            {
                VWSS_LOG_ERROR(("videotvFormat invalid paramter"));
                status = VWSS_API_STATUS_INVALID_PARAMETER;
            }
            break;
        default :
            VWSS_LOG_ERROR(("Invalid aspect Ratio"));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static void FillHDPortInfoFromNVHDsettings(NVRAM_HD_SETTINGS *nvram_hd_settings,
                                           _out_ PERSISTENT_HD_PORT *hd_port)
{
    hd_port->port_type         = nvram_hd_settings->port_type;
    hd_port->aspect_ratio       = nvram_hd_settings->aspect_ratio;
    hd_port->display_format     = nvram_hd_settings->display_format;
    hd_port->active_video_mode  = nvram_hd_settings->active_video_mode;
    memcpy_s(hd_port->pref_res, sizeof(hd_port->pref_res), nvram_hd_settings->pref_res,sizeof(nvram_hd_settings->pref_res));
}

static SYSTEM_STATUS SetVideoResolution(SP_REF_DEVICES_CONTEXT *ctx, UBYTE output_type)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    VIDEO_MODE mode = {0};
    NVRAM_HD_SETTINGS   nvram_hd_settings = {0};
    PERSISTENT_HD_PORT hd_port = {{0}};
    UBYTE active_vmode = 0;
    UBYTE resolution = 0;
    UBYTE port = HDMI_AV_PORT;
    BOOLEAN connected = FALSE;

    VWSS_LOG_FN_ENTRY();

    /* Map optional refresh rate param if field present in payload */
    if (IS_BIT_SET(ctx->payload_params.settings_params.commit_mask,REF_DEVICES_SETTINGS_VIDEO_REFRESH_RATE_MASK))
    {
        if (!SYSTEM_STATUS_IS_OK(status = MapJsonValueToRefreshRate(
            ctx->payload_params.settings_params.video_settings[output_type].video_refresh_rate,
            &mode.refresh_rate)))
        {
            VWSS_LOG_ERROR(("MapJsonValueToRefreshRate Failed for REF_HD_VIDEO_OUTPUT_GROUP_ID"));
            goto Exit;
        }
    }
    else
    {
        mode.refresh_rate = RF_50HZ;
    }
    if (!SYSTEM_STATUS_IS_OK(status = MapJsonValueToResolution(
        ctx->payload_params.settings_params.video_settings[output_type].video_resolution,
        &mode.resolution)))
    {
        VWSS_LOG_ERROR(("MapJsonValueToResolution Failed for REF_HD_VIDEO_OUTPUT_GROUP_ID"));
        goto Exit;
    }
    else if (OK != STORAGE_API_GetHDSettings(&nvram_hd_settings))
    {
        VWSS_LOG_ERROR(("STORAGE_API_GetHDSettings Failed "));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    if(DR_AUTO != mode.resolution)
    {
        active_vmode = (mode.resolution << BIT_TO_SHIFT) | mode.refresh_rate;
        resolution = ( active_vmode >> BIT_TO_SHIFT );
    }
    else
    {
        mode.refresh_rate = RF_AUTO;
        active_vmode =  mode.resolution;
        resolution = active_vmode;
    }

    if (nvram_hd_settings.active_video_mode == active_vmode)
    {
        VWSS_LOG_INFO(("Same Video resolution setting received"));
        goto Exit;
    }

    /* Notify the resolution change to TMS */
    if(f_notifyTMSDeviceSettingsChange != NULL)
    {
        f_notifyTMSDeviceSettingsChange(VID_RESOLUTION, &resolution);
        f_notifyTMSDeviceSettingsChange((ULONG)VIDEO_REFRESH_RATE, &mode.refresh_rate);
    }

    nvram_hd_settings.active_video_mode = active_vmode;
    FillHDPortInfoFromNVHDsettings(&nvram_hd_settings, &hd_port);

    /*Check the HDMI Cable connected status*/
    if (OK != ENGAPIHIDEFIsDeviceConnected(port, &connected))
    {
        VWSS_LOG_ERROR(("ENGAPIHIDEFIsDeviceConnected Failed "));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }
    if (TRUE == connected)
    {
       /*Takes care of setting resolution for all the active ports.*/
        if (OK != STORAGE_SetHDValuesToCore(&hd_port))
        {
            VWSS_LOG_ERROR(("STORAGE_SetHDValuesToCore Failed "));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            goto Exit;
        }
    }
    if (OK != STORAGE_API_PutHDSettings(&nvram_hd_settings))
    {
        VWSS_LOG_ERROR(("STORAGE_API_PutHDSettings Failed "));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetGroupId(UBYTE tv_type, _out_ USHORT *group_id)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    /* TV type HD by default sets all the videos in 16 : 9 format.
    There is no effect observed when 4:3 aspect ratio is set in TV type HD*/
    if (tv_type == REF_TV_TYPE_HD)
    {
        *group_id = REF_HD_VIDEO_OUTPUT_GROUP_ID;
    }
    else if (tv_type == REF_TV_TYPE_SD)
    {
        *group_id = REF_SD_VIDEO_OUTPUT_GROUP_ID;
    }
    else
    {
        VWSS_LOG_ERROR(("TV type is not supported"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS SetAspectRatioToCore(USHORT group_id, TV_ASPECT_RATIOS value)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    DISPLAY_FORMAT display_format = DF_INVALID_FORMAT;
    TV_ASPECT_RATIOS aspect_ratio = -1;

    VWSS_LOG_FN_ENTRY();

    if (OK != APIGetAspectRatioAndDisplayFormat(group_id,DF_TYPE_PREFERRED,
                                                    &aspect_ratio,&display_format,NULL))
    {
       VWSS_LOG_ERROR(("APIGetAspectRatioAndDisplayFormat Failed for  group_id:%d ",group_id));
    }
    else if (OK != APISetAspectRatioAndDisplayFormat(group_id, DF_TYPE_PREFERRED,
                            value,display_format,-1))
    {
        VWSS_LOG_ERROR(("APISetAspectRatioAndDisplayFormat Failed for  group_id:%d",group_id));
    }
    else
    {
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS SetVideoAspectRatio(SP_REF_DEVICES_CONTEXT *ctx, UBYTE output_type)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    NVRAM_HD_SETTINGS   nvram_hd_settings = {0};
    USHORT group_id = 0;
    UBYTE aspect_ratio = 0;
    UBYTE tv_type = REF_TV_TYPE_HD;

    VWSS_LOG_FN_ENTRY();

    if (OK != STORAGE_API_GetHDSettings(&nvram_hd_settings))
    {
        VWSS_LOG_ERROR(("STORAGE_API_GetHDSettings Failed \n"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }
    else if (!SYSTEM_STATUS_IS_OK(status = MapJsonValueToAspectRatio(
                ctx->payload_params.settings_params.video_settings[output_type].video_aspect_ratio,
            &aspect_ratio)))
    {
        VWSS_LOG_ERROR((" MapJsonValueToAspectRatio FAILED"));
        goto Exit;
    }
    else if (nvram_hd_settings.aspect_ratio == aspect_ratio)
    {
        VWSS_LOG_INFO(("Same Video aspect ratio setting received"));
        goto Exit;
    }
    nvram_hd_settings.aspect_ratio = aspect_ratio;
    if (!SYSTEM_STATUS_IS_OK(status = GetGroupId(tv_type, &group_id)))
    {
        VWSS_LOG_ERROR((" GetGroupId FAILED"));
        goto Exit;
    }
    else if (!SYSTEM_STATUS_IS_OK(status = SetAspectRatioToCore(group_id, nvram_hd_settings.aspect_ratio)))
    {
        VWSS_LOG_ERROR(("SetAspectRatioToCore Failed for group_id[%d]\n",group_id));
        goto Exit;
    }
    else if (OK != STORAGE_API_PutHDSettings(&nvram_hd_settings))
    {
        VWSS_LOG_ERROR(("STORAGE_API_PutHDSettings Failed\n "));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS SetVideoTVFormat(SP_REF_DEVICES_CONTEXT *ctx, UBYTE output_type)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    NVRAM_HD_SETTINGS nvram_hd_settings = {0};
    DISPLAY_FORMAT current_core_type = DF_INVALID_FORMAT;
    DISPLAY_FORMAT core_type = DF_INVALID_FORMAT;
    USHORT group_id = 0;
    TV_ASPECT_RATIOS aspect_ratio = TV_4_3;
    UBYTE tv_type = REF_TV_TYPE_HD;

    VWSS_LOG_FN_ENTRY();
    if (OK != STORAGE_API_GetHDSettings(&nvram_hd_settings))
    {
        VWSS_LOG_ERROR(("STORAGE_API_GetHDSettings Failed "));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }
    else if (!SYSTEM_STATUS_IS_OK(status = GetDisplayFormatFromJSONString(
                ctx->payload_params.settings_params.video_settings[output_type].video_tv_format,
            nvram_hd_settings.aspect_ratio, &nvram_hd_settings.display_format,
            &core_type)))
    {
        VWSS_LOG_ERROR(("GetDisplayFormatFromJSONString Failed "));
        goto Exit;
    }
    else if (!SYSTEM_STATUS_IS_OK(status = GetGroupId(tv_type, &group_id)))
    {
        VWSS_LOG_ERROR((" GetGroupId FAILED"));
        goto Exit;
    }
    else if (OK != APIGetAspectRatioAndDisplayFormat(group_id,DF_TYPE_PREFERRED,
                                                    (TV_ASPECT_RATIOS *)&aspect_ratio,
                                                    &current_core_type,NULL))
    {
       VWSS_LOG_ERROR(("APIGetAspectRatioAndDisplayFormat Failed for  group_id:%d ",group_id));
       goto Exit;
    }
    else if (current_core_type == core_type)
    {
        VWSS_LOG_INFO(("Same Video tv format setting received"));
        goto Exit;
    }
    else if (OK != APISetAspectRatioAndDisplayFormat(group_id , DF_TYPE_PREFERRED,
                                        (TV_ASPECT_RATIOS)nvram_hd_settings.aspect_ratio,core_type,-1))
    {
        VWSS_LOG_ERROR(("APISetAspectRatioAndDisplayFormat Failed for REF_HD_VIDEO_OUTPUT_GROUP_ID"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }
    else if (OK != STORAGE_API_PutHDSettings(&nvram_hd_settings))
    {
        VWSS_LOG_ERROR(("STORAGE_API_PutHDSettings Failed "));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapJsonNValueToAudioPref(UBYTE *param_value, _out_ UBYTE *audio_pref)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();
    if (ERR_IS_OK(strcmp_s(JSON_REF_DEVICE_AUDIO_PREFERENCE_PCM, sizeof(JSON_REF_DEVICE_AUDIO_PREFERENCE_PCM),
                                  (const char*)param_value, &str_operation_ret_status)) && (!str_operation_ret_status))
    {
        *audio_pref = DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF;
    }
    else if (ERR_IS_OK(strcmp_s(JSON_REF_DEVICE_AUDIO_DOLBY, sizeof(JSON_REF_DEVICE_AUDIO_DOLBY),
                              (const char*)param_value, &str_operation_ret_status)) && (!str_operation_ret_status))
    {
        *audio_pref = DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PREF;
    }
    else if (ERR_IS_OK(strcmp_s(JSON_REF_DEVICE_AUDIO_DOLBY_PLUS, sizeof(JSON_REF_DEVICE_AUDIO_DOLBY_PLUS),
                              (const char*)param_value, &str_operation_ret_status)) && (!str_operation_ret_status))
    {
        *audio_pref = DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PLUS_PREF;
    }
    else if (ERR_IS_OK(strcmp_s(JSON_REF_DEVICE_AUDIO_PREFERNECE_AUTO, sizeof(JSON_REF_DEVICE_AUDIO_PREFERNECE_AUTO),
                              (const char*)param_value, &str_operation_ret_status)) && (!str_operation_ret_status))
    {
        *audio_pref = DIGITAL_AUDIO_FORMAT_AUTO;
    }
    else
    {
        VWSS_LOG_ERROR(("Audio Preference invalid paramter"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}


static SYSTEM_STATUS SetAudioHDMIDelay(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    NVRAM_AUDIO_CONTROL nvramdata = {0};
    USHORT audio_delay= ctx->payload_params.settings_params.audio_hdmi_delay;

    VWSS_LOG_FN_ENTRY();
    if(OK != STORAGE_API_GetAudioControl(&nvramdata,DIGITAL_AUDIO_DEVICE_HDMI))
    {
        VWSS_LOG_ERROR(("STORAGE_API_GetAudioControl Failed "));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }
    if (((nvramdata.audio_delay*NVRAM_AUDIO_DELAY_CONVERSION_UNIT) == audio_delay) || (audio_delay == (UBYTE)-1))
    {
        VWSS_LOG_INFO(("Same audio output setting received or auto received"));
        goto Exit;
    }
    if (OK != STORAGE_API_SetAudioOutputDelay(DIGITAL_AUDIO_DEVICE_HDMI,audio_delay))
    {
        VWSS_LOG_ERROR(("STORAGE_API_SetAudioOutputDelay Failed "));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
     }
    nvramdata.audio_delay = audio_delay / NVRAM_AUDIO_DELAY_CONVERSION_UNIT;
    if (OK != STORAGE_API_SetAudioControl(&nvramdata,DIGITAL_AUDIO_DEVICE_HDMI))
    {
        VWSS_LOG_ERROR(("STORAGE_API_SetAudioControl Failed "));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    if (f_notifyTMSDeviceSettingsChange != NULL)
    {
        f_notifyTMSDeviceSettingsChange(HDMI_AUDIO_DELAY, &audio_delay);
    }

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS SetAudioHDMIOutput(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE hdmi_audio_pref= 0;
    NVRAM_DOLBY_DIGITAL_SETTINGS dolby_digital_settings = {0};
    NVRAM_DOLBY_DIGITAL_SETTINGS dolby_digital_settings_spdif = {0};
    ULONG audio_pref = 0;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = MapJsonNValueToAudioPref(
                  ctx->payload_params.settings_params.audio_hdmi_output,
                  &hdmi_audio_pref)))
    {
        VWSS_LOG_ERROR(("MapJsonNValueToAudioPref Failed"));
        goto Exit;
    }
    if(OK != STORAGE_API_GetDolbyDigitalSettings(&dolby_digital_settings, DIGITAL_AUDIO_DEVICE_HDMI))
    {
        VWSS_LOG_ERROR(("STORAGE_API_GetDolbyDigitalSettings Failed "));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }
    if (dolby_digital_settings.audioOutputPreference == (DIGITAL_AUDIO_FORMAT_PREFERNCE)hdmi_audio_pref)
    {
        VWSS_LOG_INFO(("Same audio output setting received"));
        goto Exit;
    }
    if (OK !=ENGAPIStorageSetAudioDeviceOutputPref(DIGITAL_AUDIO_DEVICE_HDMI ,(DIGITAL_AUDIO_FORMAT_PREFERNCE) hdmi_audio_pref))
    {
        VWSS_LOG_ERROR(("ENGAPIStorageSetAudioDeviceOutputPref Failed "));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }
    else
    {
        /*Set the above stored audio pref to avoid overwriting of the old value*/
        dolby_digital_settings.audioOutputPreference = (DIGITAL_AUDIO_FORMAT_PREFERNCE)hdmi_audio_pref;
        if ((DIGITAL_AUDIO_FORMAT_PREFERNCE)hdmi_audio_pref == DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF)
        {
            dolby_digital_settings.dolbyDigitalEnableStatus = DD_NOT_PREFERRED;
        }
        else
        {
            dolby_digital_settings.dolbyDigitalEnableStatus = DD_PREFERRED;
        }
        /*Set the dd enable status if the output pref is set and if the output pref is PCM set DD_NOT_PREFERRED else DD_PREFERRED*/
        if(OK != APISetDolbyDigitalEnableStatus(dolby_digital_settings.dolbyDigitalEnableStatus))
        {
            VWSS_LOG_ERROR(("APISetDolbyDigitalEnableStatus Failed"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            goto Exit;
        }
        if(OK != STORAGE_API_PutDolbyDigitalSettings(&dolby_digital_settings,DIGITAL_AUDIO_DEVICE_HDMI))
        {
            VWSS_LOG_ERROR(("STORAGE_API_PutDolbyDigitalSettings Failed"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            goto Exit;
        }

        /* Notify the HDMI Audio Preference change to TMS */
        audio_pref = dolby_digital_settings.audioOutputPreference;
        if(f_notifyTMSDeviceSettingsChange != NULL)
        {
            f_notifyTMSDeviceSettingsChange(HDMI_AUDIO_OUTPUT_PREFERENCE, &audio_pref);
        }

        /*Set the  latest dd status in spdif dd enable status of nvram as well which can be used on next bootup*/
        if(OK != STORAGE_API_GetDolbyDigitalSettings(&dolby_digital_settings_spdif, DIGITAL_AUDIO_DEVICE_IEC958))
        {
            VWSS_LOG_ERROR(("STORAGE_API_GetDolbyDigitalSettings SPDIF Failed "));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            goto Exit;
        }
        else
        {
            dolby_digital_settings_spdif.dolbyDigitalEnableStatus = dolby_digital_settings.dolbyDigitalEnableStatus;
        }
        if(OK != STORAGE_API_PutDolbyDigitalSettings(&dolby_digital_settings_spdif,DIGITAL_AUDIO_DEVICE_IEC958))
        {
            VWSS_LOG_ERROR(("STORAGE_API_PutDolbyDigitalSettings  SPDIF Failed"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            goto Exit;
        }
    }

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}


static SYSTEM_STATUS SetAudioSPDIFDelay(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    NVRAM_AUDIO_CONTROL nvramdata = {0};
    USHORT audio_delay= ctx->payload_params.settings_params.audio_spdif_delay;

    VWSS_LOG_FN_ENTRY();
    if(OK != STORAGE_API_GetAudioControl(&nvramdata,DIGITAL_AUDIO_DEVICE_IEC958))
    {
        VWSS_LOG_ERROR(("STORAGE_API_GetAudioControl Failed "));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }
    if (((nvramdata.audio_delay*NVRAM_AUDIO_DELAY_CONVERSION_UNIT) == audio_delay) || (audio_delay == (UBYTE)-1))
    {
        VWSS_LOG_INFO(("Same audio output setting received or auto received"));
        goto Exit;
    }
    if (OK != STORAGE_API_SetAudioOutputDelay(DIGITAL_AUDIO_DEVICE_IEC958,audio_delay))
    {
        VWSS_LOG_ERROR(("STORAGE_API_SetAudioOutputDelay Failed "));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }
    nvramdata.audio_delay = audio_delay / NVRAM_AUDIO_DELAY_CONVERSION_UNIT;
    if (OK != STORAGE_API_SetAudioControl(&nvramdata,DIGITAL_AUDIO_DEVICE_IEC958))
    {
        VWSS_LOG_ERROR(("STORAGE_API_SetAudioControl Failed "));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    if (f_notifyTMSDeviceSettingsChange != NULL)
    {
        f_notifyTMSDeviceSettingsChange(SPDIF_AUDIO_DELAY, &audio_delay);
    }

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}


static SYSTEM_STATUS SetAudioSPDIFOutput(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE spdif_audio_pref= 0;
    NVRAM_DOLBY_DIGITAL_SETTINGS dolby_digital_settings = {0};
    NVRAM_DOLBY_DIGITAL_SETTINGS dolby_digital_settings_hdmi = {0};
    ULONG audio_pref = 0;

    VWSS_LOG_FN_ENTRY();

    if(!SYSTEM_STATUS_IS_OK(status = MapJsonNValueToAudioPref(
                  ctx->payload_params.settings_params.audio_spdif_output,
                  &spdif_audio_pref)))
    {
        VWSS_LOG_ERROR(("MapJsonNValueToAudioPref Failed"));
        goto Exit;
    }
    if(OK != STORAGE_API_GetDolbyDigitalSettings(&dolby_digital_settings, DIGITAL_AUDIO_DEVICE_IEC958))
    {
        VWSS_LOG_ERROR(("STORAGE_API_GetDolbyDigitalSettings Failed "));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }
    if (dolby_digital_settings.audioOutputPreference == (DIGITAL_AUDIO_FORMAT_PREFERNCE)spdif_audio_pref)
    {
        VWSS_LOG_INFO(( "audio output setting received"));
        goto Exit;
    }
    if(OK != ENGAPIStorageSetAudioDeviceOutputPref(DIGITAL_AUDIO_DEVICE_IEC958 ,(DIGITAL_AUDIO_FORMAT_PREFERNCE) spdif_audio_pref))
    {
        VWSS_LOG_ERROR(("APISetIEC958OutputPreference Failed "));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }
    else
    {
        /*Set the above stored audio pref to avoid overwriting of the old value*/
        dolby_digital_settings.audioOutputPreference = (DIGITAL_AUDIO_FORMAT_PREFERNCE)spdif_audio_pref;
        if ((DIGITAL_AUDIO_FORMAT_PREFERNCE)spdif_audio_pref == DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF)
        {
            dolby_digital_settings.dolbyDigitalEnableStatus = DD_NOT_PREFERRED;
        }
        else
        {
            dolby_digital_settings.dolbyDigitalEnableStatus = DD_PREFERRED;
        }
        /*Set the dd enable status if the output pref is set and if the output pref is PCM set DD_NOT_PREFERRED else DD_PREFERRED*/
        if(OK != APISetDolbyDigitalEnableStatus(dolby_digital_settings.dolbyDigitalEnableStatus))
        {
            VWSS_LOG_ERROR(("APISetDolbyDigitalEnableStatus Failed"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            goto Exit;
        }
        if(OK != STORAGE_API_PutDolbyDigitalSettings(&dolby_digital_settings,DIGITAL_AUDIO_DEVICE_IEC958))
        {
            VWSS_LOG_ERROR(("STORAGE_API_PutDolbyDigitalSettings Failed"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            goto Exit;
        }

        /* Notify the SPDIF Audio Preference change to TMS */
        audio_pref = dolby_digital_settings.audioOutputPreference;
        if(f_notifyTMSDeviceSettingsChange != NULL)
        {
            f_notifyTMSDeviceSettingsChange(SPDIF_AUDIO_OUTPUT_PREFERENCE, &audio_pref);
        }

        /*Set the  latest dd status in HDMI dd enable status of nvram as well which can be used on next bootup*/
        if(OK != STORAGE_API_GetDolbyDigitalSettings(&dolby_digital_settings_hdmi, DIGITAL_AUDIO_DEVICE_HDMI))
        {
            VWSS_LOG_ERROR(("STORAGE_API_GetDolbyDigitalSettings HDMI Failed "));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            goto Exit;
        }
        else
        {
            dolby_digital_settings_hdmi.dolbyDigitalEnableStatus = dolby_digital_settings.dolbyDigitalEnableStatus;
        }
        if(OK != STORAGE_API_PutDolbyDigitalSettings(&dolby_digital_settings_hdmi,DIGITAL_AUDIO_DEVICE_HDMI))
        {
            VWSS_LOG_ERROR(("STORAGE_API_PutDolbyDigitalSettings  HDMI Failed"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            goto Exit;
        }
    }

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS SetSDVideoOutputSettings(SP_REF_DEVICES_VIDEO_SETTINGS_PARAMS *video_settings)
{
    PERSISTENT_VIDEO_OUTPUT_GROUP_SETTINGS new_video_output_settings = {0};
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    VIDEO_OUTPUT_TYPE video_output_type = STANDARD_DEFINITION;
    DISPLAY_FORMAT core_type = DF_INVALID_FORMAT;
    UBYTE aspect_ratio = 0;
    USHORT group_id = 0;
    UBYTE tv_type = REF_TV_TYPE_SD;
    UBYTE display_format = 0;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = MapJsonValueToAspectRatio(
            video_settings->video_aspect_ratio, &aspect_ratio)))
    {
        VWSS_LOG_ERROR((" MapJsonValueToAspectRatio Failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = GetDisplayFormatFromJSONString(
            video_settings->video_tv_format,
            aspect_ratio, &display_format, &core_type)))
    {
        VWSS_LOG_ERROR(("GetDisplayFormatFromJSONString Failed "));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = GetGroupId(tv_type, &group_id)))
    {
        VWSS_LOG_ERROR((" GetGroupId Failed"));
    }
    else
    {
        new_video_output_settings.aspect_ratio = (USHORT) aspect_ratio;
        new_video_output_settings.display_format = (int) display_format;

        if (OK != APISetAspectRatioAndDisplayFormat(group_id, DF_TYPE_PREFERRED,
            (TV_ASPECT_RATIOS)aspect_ratio, core_type, -1))
        {
            VWSS_LOG_ERROR(("APISetAspectRatioAndDisplayFormat Failed"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        else if (OK != ENGAPIStorageSetVideoOutputGroupSettings(video_output_type,
                 new_video_output_settings))
        {
            VWSS_LOG_ERROR(("ENGAPIStorageSetVideoOutputGroupSettings Failed "));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        else
        {
            VWSS_LOG_INFO(("Video O/P Settings updated successfully"));
            status = VWSS_API_STATUS_OK;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_Ref_Devices_ProcessPvrSettingsPutRequest(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    uint32_t setting_idx = 0;
    uint32_t setting_max = 0;
    VWSS_LOG_FN_ENTRY();

    setting_max = NELEMENTS(f_ref_set_pvr_settings_attr);
    for (setting_idx = 0; setting_idx < setting_max; setting_idx++)
    {
        /* calls the appropriate function depending on given attributes to set */
        if ((NULL != f_ref_set_pvr_settings_attr[setting_idx].set_callbackfun)
                         && IS_BIT_SET(ctx->payload_params.settings_params.commit_mask,
                         f_ref_set_pvr_settings_attr[setting_idx].mask_bit))
        {
            if (!SYSTEM_STATUS_IS_OK(status = f_ref_set_pvr_settings_attr[setting_idx].set_callbackfun(ctx)))
            {
                VWSS_LOG_ERROR(("Set Settings Failed status=0x%x", status));
                break;
            }
        }
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS SetStartGuardTime(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    NVRAM_XTV_GENERAL_SETTINGS      nvram_data   = {0};
    VWSS_LOG_FN_ENTRY();

    if(OK == STORAGE_API_GetXtvGeneralSettings (&nvram_data))
    {
        nvram_data.start_guard_time = (LONG) ctx->payload_params.settings_params.pvrsettings_params.start_guard_time;
        if(OK == XTVCONTROL_SetRecordGuardTime(START_EXTENSION,(XULONG) nvram_data.start_guard_time))
        {
            if(OK == STORAGE_API_PutXtvGeneralSettings (&nvram_data))
            {
                VWSS_LOG_INFO(("STORAGE_API_PutXtvGeneralSettings set start_guard_time to %ld successfully",nvram_data.start_guard_time));
                status = VWSS_API_STATUS_OK;
            }
            else
            {
                VWSS_LOG_ERROR((" FAILED IN STORAGE_API_PutXtvGeneralSettings for START_EXTENSION"));
            }
        }
        else
        {
            VWSS_LOG_ERROR((" FAILED IN XTVCONTROL_SetRecordGuardTime"));
        }
    }
    else
    {
        VWSS_LOG_ERROR((" FAILED IN STORAGE_API_GetXtvGeneralSettings"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS SetEndGuardTime(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    NVRAM_XTV_GENERAL_SETTINGS      nvram_data   = {0};
    VWSS_LOG_FN_ENTRY();

    if(OK == STORAGE_API_GetXtvGeneralSettings (&nvram_data))
    {
        nvram_data.end_guard_time = (LONG) ctx->payload_params.settings_params.pvrsettings_params.end_guard_time;
        if(OK == XTVCONTROL_SetRecordGuardTime(END_EXTENSION,(XULONG) nvram_data.end_guard_time))
        {
            if(OK == STORAGE_API_PutXtvGeneralSettings (&nvram_data))
            {
                VWSS_LOG_INFO(("STORAGE_API_PutXtvGeneralSettings set end_guard_time to %l successfully",nvram_data.end_guard_time));
                status = VWSS_API_STATUS_OK;
            }
            else
            {
                    VWSS_LOG_ERROR((" FAILED IN STORAGE_API_PutXtvGeneralSettings for END_EXTENSION"));
            }
        }
        else
        {
            VWSS_LOG_ERROR((" FAILED IN XTVCONTROL_SetRecordGuardTime"));
        }
    }
    else
    {
        VWSS_LOG_ERROR((" FAILED IN STORAGE_API_GetXtvGeneralSettings"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_Ref_Devices_ProcessStandBySettingsPutRequest(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    uint32_t setting_idx = 0;
    uint32_t setting_max = 0;

    VWSS_LOG_FN_ENTRY();

    setting_max = NELEMENTS(f_ref_set_standby_settings_attr);
    for (setting_idx = 0; setting_idx < setting_max; setting_idx++)
    {
        /* calls the appropriate function depending on given attributes to set */
        if ((NULL != f_ref_set_standby_settings_attr[setting_idx].set_callbackfun)
                         && IS_BIT_SET(ctx->payload_params.settings_params.commit_mask,
                         f_ref_set_standby_settings_attr[setting_idx].mask_bit))
        {
            if (!SYSTEM_STATUS_IS_OK(status = f_ref_set_standby_settings_attr[setting_idx].set_callbackfun(ctx)))
            {
                VWSS_LOG_ERROR(("Set Settings Failed status=0x%x", status));
                break;
            }
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS SetStandbyMode(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
#ifdef FEATURE_AUTO_STANDBY
    PERSISTENT_AUTO_STANDBY_CONTROL auto_standby_control = {0};
#endif /* FEATURE_AUTO_STANDBY */

    VWSS_LOG_FN_ENTRY();

#ifdef FEATURE_AUTO_STANDBY
    if(OK == ENGAPIAutoStandbyGetAutoStandbyControl(&auto_standby_control))
    {
        auto_standby_control.autoStandbyMode =
                    ctx->payload_params.settings_params.standby_settings_params.standby_mode;
        if (ctx->payload_params.settings_params.commit_mask & REF_DEVICES_SETTINGS_STANDBY_STRAT_TIME_MASK)
        {
            auto_standby_control.operatingStartTime =
                ctx->payload_params.settings_params.standby_settings_params.start_time;
        }
        if (ctx->payload_params.settings_params.commit_mask & REF_DEVICES_SETTINGS_STANDBY_END_TIME_MASK)
        {
            auto_standby_control.operatingEndTime =
                ctx->payload_params.settings_params.standby_settings_params.end_time;
        }
        if (ctx->payload_params.settings_params.commit_mask & REF_DEVICES_SETTINGS_STANDBY_INACTIVE_PERIOD_MASK)
        {
            auto_standby_control.inactivePeriod =
                ctx->payload_params.settings_params.standby_settings_params.inactive_period;
        }
        if (ctx->payload_params.settings_params.commit_mask & REF_DEVICES_SETTINGS_STANDBY_WARNING_PERIOD_MASK)
        {
            auto_standby_control.warningPeriod =
                ctx->payload_params.settings_params.standby_settings_params.warning_period;
        }

        status = ENGAPIAutoStandbySetAutoStandbyControl(&auto_standby_control);
        if(OK == status)
        {
            VWSS_LOG_INFO(("set auto_standby_mode to %d successfully",
                  auto_standby_control.autoStandbyMode));
            status = VWSS_API_STATUS_OK;
        }
        else
        {
            VWSS_LOG_ERROR((" FAILED IN ENGAPIStorageSetAutoStandbyControl. status = %d", status));

            switch (status)
            {
                case AUTOSTANDBY_INVALID_MODE:
                    status = VWSS_API_STATUS_STANDBY_INVALID_MODE;
                    break;
                case AUTOSTANDBY_INVALID_START_TIME:
                    status = VWSS_API_STATUS_STANDBY_INVALID_START_TIME;
                    break;
                case AUTOSTANDBY_INVALID_END_TIME:
                    status = VWSS_API_STATUS_STANDBY_INVALID_END_TIME;
                    break;
                case AUTOSTANDBY_INVALID_WARNING_PERIOD:
                    status = VWSS_API_STATUS_STANDBY_INVALID_WARNING_PERIOD;
                    break;
                case AUTOSTANDBY_INVALID_INACTIVE_PERIOD:
                    status = VWSS_API_STATUS_STANDBY_INVALID_INACTIVE_PERIOD;
                    break;
                case AUTOSTANDBY_EQUAL_START_END_TIME:
                    status = VWSS_API_STATUS_STANDBY_EQUAL_START_END_TIME;
                    break;
                case AUTOSTANDBY_OPERATING_AND_INACTIVITY_PERIOD_CONFLICT:
                    status = VWSS_API_STATUS_STANDBY_OPERATING_INACTIVE_PERIOD_CONFLICT;
                    break;
                case AUTOSTANDBY_INACTIVITY_AND_WARNING_PERIOD_CONFLICT:
                    status = VWSS_API_STATUS_STANDBY_INACTIVITY_WARNING_PERIOD_CONFLICT;
                    break;
                default:
                    status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                    break;
            }
        }
    }
    else
    {
        VWSS_LOG_ERROR((" FAILED IN ENGAPIStorageGetAutoStandbyControl"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
#else
    VWSS_LOG_ERROR(("FEATURE_AUTO_STANDBY is disabled"));
    status = VWSS_API_STATUS_FORBIDDEN_NOT_SUPPORTED;
#endif

    VWSS_LOG_FN_EXIT(status);
    return status;
}



SYSTEM_STATUS VWSS_Ref_Devices_ProcessDeploymentModePutRequest(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    ULONG front_end_types[MAX_SUPPORTED_FRONT_ENDS] = {0};
    USHORT front_end_indx = 0;
#ifdef ALIGN_WITH_OVP
    USHORT cloud_sync_flag = CLIENT_GetDefaultCloudSyncFlag();
#endif /* ALIGN_WITH_OVP */

    VWSS_LOG_FN_ENTRY();

    if(ctx == NULL)
    {
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else
    {
        if(ctx->payload_params.settings_params.deployment_mode & REF_DEVICES_DEPLOYMENT_MODE_IPTV_UNICAST)
        {
          front_end_types[front_end_indx] = OTT_FRONTEND;
          front_end_indx++;
        }
        else if(ctx->payload_params.settings_params.deployment_mode & REF_DEVICES_DEPLOYMENT_MODE_IPTV_MULTICAST)
        {
            /*IPTV unicast setting not yet supported; return error*/
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        else if(ctx->payload_params.settings_params.deployment_mode & REF_DEVICES_DEPLOYMENT_MODE_DTH)
        {
            front_end_types[front_end_indx] = SATELLITE_FRONTEND;
            front_end_indx++;
        }
        else if(ctx->payload_params.settings_params.deployment_mode & REF_DEVICES_DEPLOYMENT_MODE_IPMDU)
        {
            front_end_types[front_end_indx] = IP_FRONTEND;
            front_end_indx++;
        }

        if(status == VWSS_API_STATUS_OK)
        {
            if (OK != ENGAPIStorageSetFrontEndTypes(front_end_types, front_end_indx))
            {
                VWSS_LOG_ERROR(("ENGAPIStorageSetFrontEndTypes Failed "));
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            }
#ifdef ALIGN_WITH_OVP
            else
            {
                /*
                 * Update UPM the chosen deployment mode.  So that in case of iptvUnicast, we get the proper
                 * mpd URL to do ABR Live playback.  Remember there is no SI in Unicast so the STB is dependent on
                 * CTAP to return the proper play URL.
                 * It was decided that the MW will do the cloud update (unlike the ui language and other UPM properties),
                 * So as to have the error code captured and displayed in diagnostics screen (in case of failure).
                 */
                if(!VWS_NWM_IsConnected(FALSE))
                {
                    /* update cloud sync dirty flag for deployment mode */
                    if (((cloud_sync_flag & E_NV_GSEX_CS_DEPLOYMENTMODE_BIT_MASK) > 0) &&
                        ( OK !=STORAGE_API_UpdateGeneralSettingsExSyncFlag(E_NV_GSEX_CS_DEPLOYMENTMODE_BIT_MASK, FALSE)))
                    {
                        VWSS_LOG_ERROR(("in TLC mode, failed to set dirty bit for deployment mode."));
                    }
                }
                else
                {
                    /* Request the update of deployment mode to UPM */
                    if (CloudSync_Perform_Sync(AP_EV_MISC_CLOUDSYNC_SYNC_DEPLOYMENT_MODE) != 0)
                    {
                        VWSS_LOG_ERROR(("Failed to update the depmode!!!"));
                    }
                }
            }
#endif
        }
        else
        {
            VWSS_LOG_ERROR(("status = 0x%x", status));
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_Ref_Devices_ProcessPatchRequest(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    uint32_t idx = 0;

    VWSS_LOG_FN_ENTRY();

    if(ctx == NULL)
    {
        VWSS_LOG_ERROR(("NULL Context"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else
    {
        for (idx = 0; idx < NELEMENTS(f_ref_patch_settings_attr); idx++)
        {
            /* calls the appropriate function depending on given attributes to set */
            if ((NULL != f_ref_patch_settings_attr[idx].set_callbackfun)
                             && IS_BIT_SET(ctx->payload_params.settings_params.commit_mask,
                             f_ref_patch_settings_attr[idx].mask_bit))
            {
                if (!SYSTEM_STATUS_IS_OK(status = f_ref_patch_settings_attr[idx].set_callbackfun(ctx)))
                {
                    VWSS_LOG_ERROR(("Set Settings Failed status=0x%x", status));
                    break;
                }
            }
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}
SYSTEM_STATUS VWSS_Ref_Devices_ProcessReminderPutRequest(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    uint32_t idx = 0;

    VWSS_LOG_FN_ENTRY();

    if(ctx == NULL)
    {
        VWSS_LOG_ERROR(("NULL Context"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else
    {
        for (idx = 0; idx < NELEMENTS(f_ref_set_reminder_settings_attr); idx++)
        {
            /* calls the appropriate function depending on given attributes to set */
            if ((NULL != f_ref_set_reminder_settings_attr[idx].set_callbackfun)
                             && IS_BIT_SET(ctx->payload_params.settings_params.commit_mask,
                             f_ref_set_reminder_settings_attr[idx].mask_bit))
            {
                if (!SYSTEM_STATUS_IS_OK(status = f_ref_set_reminder_settings_attr[idx].set_callbackfun(ctx)))
                {
                    VWSS_LOG_ERROR(("Set Settings Failed status=0x%x", status));
                    break;
                }
            }
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS SetReminderSettingsAlertTime(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    USHORT alert_time = ctx->payload_params.settings_params.reminder_config.alert_time;
    USHORT nvram_alert_time = 0;

    VWSS_LOG_FN_ENTRY();

    if(OK != ENGAPIStorageGetBookedProgramAlertTime(&nvram_alert_time))
    {
        VWSS_LOG_ERROR(("ENGAPIStorageGetBookedProgramAlertTime Failed "));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    alert_time *= SECONDS_PER_MINUTE;

    if (nvram_alert_time == alert_time)
    {
        VWSS_LOG_INFO(("Same reminder settings"));
        goto Exit;
    }

    if (OK != ENGAPIStorageSetBookedProgramAlertTime(alert_time))
    {
        VWSS_LOG_ERROR(("ENGAPIStorageSetBookedProgramAlertTime Failed "));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

Exit:
    VWSS_LOG_INFO(("nvram_alert_time[%d] alert_time[%d]", nvram_alert_time, alert_time));

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS SetReminderSettingsTuneType(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE tune_option = REMIND;
    NVRAM_GENERAL_SETTINGS nvram_data = {0};

    VWSS_LOG_FN_ENTRY();

    if(!SYSTEM_STATUS_IS_OK(status = MapJsonNValueToReminderTuneType(
                  ctx->payload_params.settings_params.reminder_config.auto_tune_type,
                  &tune_option)))
    {
        VWSS_LOG_ERROR(("MapJsonNValueToReminderTuneType Failed"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }
    else if (OK != STORAGE_API_GetGeneralSettings(&nvram_data))
    {
        VWSS_LOG_ERROR(("STORAGE_API_GetGeneralSettings Failed "));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }
    else if (nvram_data.auto_tune_option == tune_option)
    {
        VWSS_LOG_INFO(( "Same reminder auto tune option received"));
        goto Exit;
    }
    nvram_data.auto_tune_option = tune_option;

    if (OK != STORAGE_API_PutGeneralSettings(&nvram_data))
    {
        VWSS_LOG_INFO(("STORAGE_API_PutGeneralSettings Failed"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

Exit:
    VWSS_LOG_INFO(("nvram_tune_option[%d] tune_option[%d]", nvram_data.auto_tune_option, tune_option));

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapJsonNValueToReminderTuneType(UBYTE *param_value, _out_ UBYTE *tune_option)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    if (ERR_IS_OK(strcmp_s(JSON_REF_DEVICES_SETTINGS_REMINDER_TUNE_TYPE_REMIND_STR, sizeof(JSON_REF_DEVICES_SETTINGS_REMINDER_TUNE_TYPE_REMIND_STR),
                                  (const char*)param_value, &str_operation_ret_status)) && (!str_operation_ret_status))
    {
        *tune_option = REMIND;
    }
    else if (ERR_IS_OK(strcmp_s(JSON_REF_DEVICES_SETTINGS_REMINDER_TUNE_TYPE_AUTO_STR, sizeof(JSON_REF_DEVICES_SETTINGS_REMINDER_TUNE_TYPE_AUTO_STR),
                              (const char*)param_value, &str_operation_ret_status)) && (!str_operation_ret_status))
    {
        *tune_option = AUTO_TUNE;
    }
    else if (ERR_IS_OK(strcmp_s(JSON_REF_DEVICES_SETTINGS_REMINDER_TUNE_TYPE_WAKEUP_STR, sizeof(JSON_REF_DEVICES_SETTINGS_REMINDER_TUNE_TYPE_WAKEUP_STR),
                              (const char*)param_value, &str_operation_ret_status)) && (!str_operation_ret_status))
    {
        *tune_option = WAKEUP;
    }
    else
    {
        VWSS_LOG_ERROR(("Reminder Tune type: invalid paramter"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    VWSS_LOG_INFO(("param_value[%s] tune_option[%d]", param_value, *tune_option));

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS SetHomeScreenTimeout(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    USHORT timeout = ctx->payload_params.settings_params.ui_settings_params.home_screen_timeout;
    NVRAM_GENERAL_SETTINGS_EX general_settings = {0};

    VWSS_LOG_FN_ENTRY();

    if (OK != STORAGE_API_GetGeneralSettingsEx(&general_settings))
    {
        VWSS_LOG_ERROR(("STORAGE_API_GetGeneralSettingsEx failed."));
    }
    else
    {
        general_settings.home_screen_timeout = timeout;
        if(OK != STORAGE_API_PutGeneralSettingsEx(&general_settings))
        {
            VWSS_LOG_ERROR(("STORAGE_API_PutGeneralSettingsEx failed."));
        }
        else
        {
            status = VWSS_API_STATUS_OK;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

