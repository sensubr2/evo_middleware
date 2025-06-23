/******************************************************************************
Copyright (c) Synamedia Limited 2019

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
Synamedia Limited and may not be used except in accordance with the terms
of the licence that you have entered into with Synamedia Limited. 
Use of this material without an express license from Synamedia Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  AMS For application Module                          *
*  File Name           :  AMSData.c                                           *
*  Author              :                                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Module to support the Creation and logging of       *
*                         payload with AMSEngine.                             *
*                      :                                                      *
*                                                                             *
*******************************************************************************
******************************************************************************/
#ifdef FEATURE_AMS

/* Std includes */
#include "string.h"

/* XTV includes */
#include "xtv1_037.h"
#include "x37_xdevman.h"

/* Core includes */
#include "type.h"
#include "device.h"
#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apidld.h"
#include "apisienq.h"
#include "apimodem.h"
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apiams.h"
#include "api_ffs.h"
#include "locator.h"
#include "apicontext.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "appmgr.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Girgit */
#include "gimtypes.h"

/* Engine Related includes */
#include "appbase.h"
#include "dvbsim.h"
#include "istorage.h"
#include "favourites.h"
#include "blocked.h"
#include "onsim.h"
#include "autofav.h"
#include "purchase.h"
#include "xtvsim.h"
#include "profile.h"
#ifdef FEATURE_SKIPPED_SERVICE
#include "skippedservice.h"
#endif /* FEATURE_SKIPPED_SERVICE */
#include "servicequery.h"
#include "amsdata.h"
#include "states.h"
#include "dvbeim.h"
#include "xtveim.h"
#include "xtvsignup.h"
#include "remotebook.h"
#include "system.h"
#include "streamstate.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "epgads.h"
#include "dlna.h"
#include "clientdef.h"

/* For Logger */
#include "applog.h"

#ifdef FEATURE_EPG_ADS
#include "dltypes.h"
#include "dynamiclite.h"
#endif

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)  EPGE_AMSDATA_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/******************Internal defines used**************************************/
#define ADD_ULONG_DATA(pl, value, index) {pl[index++] = (value >> 24) & 0x000000FFUL; \
                                          pl[index++] = (value >> 16) & 0x000000FFUL; \
                                          pl[index++] = (value >> 8) & 0x000000FFUL;  \
                                          pl[index++] = value & 0x000000FFUL;}

#define ADD_USHORT_DATA(pl, value, index) {pl[index++] = (value >> 8) & 0x000000FFUL; \
                                           pl[index++] = value & 0x000000FFUL;}

/*
 * This static variable caches the client supported data types for AMS
 * logging at the time of System initialization
 */
static ULONG f_ams_supported_data_masks = 0;
static ULONG f_ams_supported_data_ext1_masks = 0;
/* Timer to start sending satellite settings data after timeout */
static TIMEUTIL_TIMER f_ams_satellite_settings_data_timer = {0, NULL, NULL};
/******************Function Declarations**************************************/

static void ConstructEPGDataPayload(_in_ AMS_DATA_BUCKET *data,
                _out_ UBYTE *payload, _out_ UBYTE *payload_size);

static void ConstructBmailPayload(_in_ AMS_DATA_BUCKET *data,
                _out_ UBYTE *payload, _out_ UBYTE *payload_size);

static void ConstructBookingPayload(_in_ AMS_DATA_BUCKET *data,
                _out_ UBYTE *payload, _out_ UBYTE *payload_size);

static void ConstructLanguageSettingPayload(_in_ AMS_DATA_BUCKET *data,
                _out_ UBYTE *payload, _out_ UBYTE *payload_size);

static void ConstructNotificationSettingPayload(_in_ AMS_DATA_BUCKET *data,
                _out_ UBYTE *payload, _out_ UBYTE *payload_size);

static STATUS ConstructFavouritePayloadAndLog(_in_ AMS_DATA_BUCKET *data);

static void ConstructHDSettingPayload(_in_ AMS_DATA_BUCKET *data,
                _out_ UBYTE *payload, _out_ UBYTE *payload_size);

static STATUS LogAMSData(_in_ UBYTE comp_id, _in_ UBYTE data_type,
                _in_ UBYTE *payload, _in_ UBYTE payload_len);

static void ConstructPictureSettingPayloadAndLog(_in_ AMS_DATA_BUCKET *data,
                _out_ UBYTE *payload, _out_ UBYTE *payload_size);

static void ConstructSoundSettingPayloadAndLog(_in_ AMS_DATA_BUCKET *data,
                _out_ UBYTE *payload, _out_ UBYTE *payload_size);

static void ConstructDiskSpaceDeletionModePayload(_in_ AMS_DATA_BUCKET *data,
                _out_ UBYTE *payload, _out_ UBYTE *payload_size);

static void ConstructParentalRatingPayloadAndLog(_in_ AMS_DATA_BUCKET *data,
                _out_ UBYTE *payload, _out_ UBYTE *payload_size);

static void ConstructNumOfTunerSettingPayloadAndLog(_in_ AMS_DATA_BUCKET *data,
                _out_ UBYTE *payload, _out_ UBYTE *payload_size);

static void ConstructWifiActionAndLog(_in_ AMS_DATA_BUCKET *data,
               _out_ UBYTE *payload, _out_ UBYTE *payload_size);

static void ConstructLNBTypePayloadAndLog(_in_ AMS_DATA_BUCKET *data,
                _out_ UBYTE *payload, _out_ UBYTE *payload_size);

static void ConstructLNBSatelliteConfigPayload(_in_ AMS_DATA_BUCKET *data,
                _out_ UBYTE *payload, _out_ UBYTE *payload_size);

static void ConstructLiveTuneDataPayload(_in_ AMS_DATA_BUCKET *data,
                _out_ UBYTE *payload, _out_ UBYTE *payload_size);

static STATUS LogAMSDataForVodDownload(_in_ AMS_VOD_DATA *vod_data);

#ifdef FEATURE_EPG_ADS
static void ConstructEPGAdsDataPayload(_in_ AMS_DATA_BUCKET *data,
                _out_ UBYTE *payload, _out_ UBYTE *payload_size);

static BOOLEAN IsAmsEnabled(_in_ UBYTE *data);
#endif

static STATUS LogAMSDataForVodPurchase(_in_ AMS_VOD_PURCHASE_DATA *vod_data);
static STATUS LogAMSDataForVodBooking(_in_ AMS_VOD_BOOK_DATA *vod_data);
static STATUS LogAMSDataForBootUp(_in_ AMS_BOOTUP_DATA *bootup_data);

static void ConstructNwPreferenceSettingPayload(_in_ AMS_DATA_BUCKET *data,
                _out_ UBYTE *payload, _out_ UBYTE *payload_size);

static void ConstructHDMIConnectionPayload(_in_ AMS_DATA_BUCKET *data,
                _out_ UBYTE *payload, _out_ UBYTE *payload_size);

static void ConstructNetworkResetPayload(_in_ AMS_DATA_BUCKET *data,
                _out_ UBYTE *payload, _out_ UBYTE *payload_size);
static void ConstructParentalPinPayloadAndLog(_in_ AMS_DATA_BUCKET *data,
                _out_ UBYTE *payload, _out_ UBYTE *payload_size);
static void ConstructNvramClearPayloadAndLog(_in_ AMS_DATA_BUCKET *data,
                _out_ UBYTE *payload, _out_ UBYTE *payload_size);
static STATUS ConstructChannelLockPayloadAndLog(_in_ AMS_DATA_BUCKET *data);
static void ConstructSatelliteSettingsDataPayloadAndLog(_in_ AMS_DATA_BUCKET *data,
                _out_ UBYTE *payload, _out_ UBYTE *payload_size);
STATUS AMSDATA_LogChannelLockInfo(_in_ UBYTE action_id, _in_ NVRAM_BLOCKED_CHANNEL *pBlocked_channels);
STATUS AMSDATA_LogChannelLockGenreInfo(_in_ NVRAM_SERVICE_CATEGORY *blocked, _in_ USHORT blocked_index_size);
static void ConstructSearchPayloadAndLog(_in_ AMS_DATA_BUCKET *data,
                _out_ UBYTE *payload, _out_ UBYTE *payload_size);
static STATUS AMSGetHomeSatelliteType( _out_ USHORT *satellite_type);
static STATUS LogAMSDataForSatelliteSettings(_in_ AMS_ACTION_ID ams_action_ID, _in_ ULONG *time_interval);
static STATUS StartAMSSatelliteSettingsDataReportTimer(_in_ ULONG *delay);
static STATUS ProcessAMSSatelliteSettingsDataTimerCallback(TIMEUTIL_TIMER *timer);



#if (defined _DEBUG  || defined WIN32)
static void PrintLoggingPayload(_in_ AMS_COMPONENT_ID comp_id,
                _in_ AMS_DATA_TYPE data_type, _in_ UBYTE *payload,
                _in_ UBYTE payload_len);
#endif

/******************Function External to APPEngine*****************************/

STATUS ENGAPIAMSImmediateCallBack(void)
{
    STATUS status = OK;
#ifdef _DEBUG
    EPGE_ENTRY_DBG(("ENGAPIAMSImmediateCallBack"));

    status = APIAMSImmediateCallback();

    EPGE_EXIT_DBG(("ENGAPIAMSImmediateCallBack"));
#endif
    return status;
}

STATUS ENGAPIAMSDataMakePayloadAndLog(_in_ AMS_DATA_BUCKET *ams_data)
{
    STATUS  status  = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIAMSDataMakePayloadAndLog"));

    status = AMSDATA_MakePayloadAndLog(ams_data);

    EPGE_DBG(("ENGAPIAMSDataMakePayloadAndLog: status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIAMSDataMakePayloadAndLog"));

    /* Return always OK, Since EPG doesnt handle the return status */
    return OK;
}

/******************Function Internal to APPEngine*****************************/

void AMSDATA_Init(void)
{
    STATUS          status   = ERROR;
    AMS_DATA_BUCKET ams_data = {{0}};
    UBYTE           count    = 0;
    ULONG ams_supported_data_masks[MAX_AMS_DATA_TYPE_EXT] = {0};

    EPGE_ENTRY_DBG(("AMSDATA_Init"));

    if (OK == CLIENT_GetAMSForAppSupportedDataTypes(&ams_supported_data_masks[0], sizeof(ams_supported_data_masks)/sizeof(ULONG)))
    {
        f_ams_supported_data_masks = ams_supported_data_masks[0];
        f_ams_supported_data_ext1_masks = ams_supported_data_masks[1];
    }

    for (count = 0; count < EPGE_NV_MAX_NUM_USERS; count++)
    {
        ams_data.ams_log_info.data_type = AMS_DATA_TYPE_CHANNEL_LIST;
        ams_data.ams_log_info.component_id = AMS_COMPONENT_EPG;
        ams_data.ams_log_info.action_id = AMS_ACTION_ID_LISTED;
        ams_data.data_set.list.type = AMS_LIST_TYPE_FAVOURITE;
        ams_data.data_set.list.list_data.fav.user_id = count;

        /* Logging all the favourite list with AMS Engine */
        status = AMSDATA_MakePayloadAndLog(&ams_data);
        EPGE_DBG(("AMSDATA_Init: AMSDATA_MakePayloadAndLog: status[%d]", status));
    }

    EPGE_DBG(("AMSDATA_Init:f_ams_supported_data_masks[%lu] f_ams_supported_data_ext1_masks[%lu]",
               f_ams_supported_data_masks, f_ams_supported_data_ext1_masks));
    EPGE_EXIT_DBG(("AMSDATA_Init"));
}

STATUS AMSDATA_MakePayloadAndLog(_in_ AMS_DATA_BUCKET *data)
{
    STATUS status = ERROR;
    UBYTE payload_len = 0;
    UBYTE payload[AMS_MAX_COMPONENT_PRIVATE_DATA_SIZE] = {0};

    EPGE_ENTRY_DBG(("AMSDATA_MakePayloadAndLog"));

    if (data == NULL)
    {
        return ERROR;
    }

    EPGE_DBG(("AMSDATA_MakePayloadAndLog: data_type[%d]",
               data->ams_log_info.data_type));

    /* Assigning the component id */
    if (data->ams_log_info.component_id == AMS_COMPONENT_NONE)
    {
        data->ams_log_info.component_id =
            (ENGAPIStatesGetApplicationType() == A_EPG) ?
                AMS_COMPONENT_EPG : AMS_COMPONENT_INTERACTIVE;
    }

    switch (data->ams_log_info.data_type)
    {
        case AMS_DATA_TYPE_SCREEN_MENU_DISPLAY:
            if (f_ams_supported_data_masks & AMS_APP_DATA_SCREEN_MENU_DISPLAY_MASK)
            {
                ConstructEPGDataPayload(data, payload, &payload_len);
                status = LogAMSData(data->ams_log_info.component_id,
                            data->ams_log_info.data_type, payload, payload_len);
            }
        break;

        case AMS_DATA_TYPE_PLANNER_ACCESS:
            if (f_ams_supported_data_masks & AMS_APP_DATA_PLANNER_ACCESS_MASK)
            {
                ConstructEPGDataPayload(data, payload, &payload_len);
                status = LogAMSData(data->ams_log_info.component_id,
                            data->ams_log_info.data_type, payload, payload_len);
            }
        break;

        case AMS_DATA_TYPE_BMAIL:
            if (f_ams_supported_data_masks & AMS_APP_DATA_BMAIL_MASK)
            {
                ConstructBmailPayload(data, payload, &payload_len);
                status = LogAMSData(data->ams_log_info.component_id,
                            data->ams_log_info.data_type, payload, payload_len);
            }
        break;

        case AMS_DATA_TYPE_REMINDER_SETTING:
            if (f_ams_supported_data_masks & AMS_APP_DATA_REMINDER_SETTING_MASK)
            {
                ConstructBookingPayload(data, payload, &payload_len);
                status = LogAMSData(data->ams_log_info.component_id,
                            data->ams_log_info.data_type, payload, payload_len);
            }
        break;

        case AMS_DATA_TYPE_RECORD_SETTING:
            if (f_ams_supported_data_masks & AMS_APP_DATA_RECORD_SETTING_MASK)
            {
                ConstructBookingPayload(data, payload, &payload_len);
                status = LogAMSData(data->ams_log_info.component_id,
                            data->ams_log_info.data_type, payload, payload_len);
            }
        break;

        case AMS_DATA_TYPE_HD_SETTING:
            if (f_ams_supported_data_masks & AMS_APP_DATA_HD_SETTING_MASK)
            {
                ConstructHDSettingPayload(data, payload, &payload_len);
                status = LogAMSData(data->ams_log_info.component_id,
                            data->ams_log_info.data_type, payload, payload_len);
            }
        break;

        case AMS_DATA_TYPE_LANGUAGE_SETTING:
            if (f_ams_supported_data_masks & AMS_APP_DATA_LANGUAGE_SETTING_MASK)
            {
                ConstructLanguageSettingPayload(data, payload, &payload_len);
                status = LogAMSData(data->ams_log_info.component_id,
                            data->ams_log_info.data_type, payload, payload_len);
            }
        break;

        case AMS_DATA_TYPE_NOTIFICATION_SETTING:
            if (f_ams_supported_data_masks & AMS_APP_DATA_NOTIFICATION_SETTING_MASK)
            {
                ConstructNotificationSettingPayload(data, payload, &payload_len);
                status = LogAMSData(data->ams_log_info.component_id,
                            data->ams_log_info.data_type, payload, payload_len);
            }
        break;

        case AMS_DATA_TYPE_CHANNEL_LIST_CHANGE:
            if (f_ams_supported_data_masks & AMS_APP_DATA_CHANNEL_LIST_CHANGE_MASK)
            {
                status = ConstructFavouritePayloadAndLog(data);
            }
        break;

        case AMS_DATA_TYPE_CHANNEL_LIST:
            if (f_ams_supported_data_masks & AMS_APP_DATA_CHANNEL_LIST_MASK)
            {
                status = ConstructFavouritePayloadAndLog(data);
            }
        break;

        case AMS_DATA_TYPE_PICTURE_SETTING:
            if (f_ams_supported_data_masks & AMS_APP_DATA_PICTURE_SETTING_MASK)
            {
                ConstructPictureSettingPayloadAndLog(data, payload, &payload_len);
                status = LogAMSData(data->ams_log_info.component_id,
                            data->ams_log_info.data_type, payload, payload_len);
            }
        break;

        case AMS_DATA_TYPE_SOUND_SETTING:
            if (f_ams_supported_data_masks & AMS_APP_DATA_SOUND_SETTING_MASK)
            {
                ConstructSoundSettingPayloadAndLog(data, payload, &payload_len);
                status = LogAMSData(data->ams_log_info.component_id,
                            data->ams_log_info.data_type, payload, payload_len);
            }
        break;

        case AMS_DATA_TYPE_PARENTAL_RATING:
            if (f_ams_supported_data_masks & AMS_APP_DATA_PARENTAL_RATING_MASK)
            {
                ConstructParentalRatingPayloadAndLog(data, payload, &payload_len);
                status = LogAMSData(data->ams_log_info.component_id,
                            data->ams_log_info.data_type, payload, payload_len);
            }
        break;

#ifdef FEATURE_EPG_ADS
        case AMS_DATA_TYPE_EPG_AD_DISPLAY:
            if ((f_ams_supported_data_masks & AMS_APP_DATA_EPG_AD_DISPLAY_MASK) && IsAmsEnabled(data->data_set.epg_data.private_data))
            {
                ConstructEPGAdsDataPayload(data, payload, &payload_len);
                status = LogAMSData(data->ams_log_info.component_id,
                            data->ams_log_info.data_type, payload, payload_len);
            }
        break;
#endif

        case AMS_DATA_TYPE_VOD_DOWNLOAD:
            if (f_ams_supported_data_masks & AMS_APP_DATA_VOD_DOWNLOAD_MASK)
            {
                status = LogAMSDataForVodDownload(&data->data_set.vod_data);
            }
        break;

        case AMS_DATA_TYPE_REPG_DATA:
            if (f_ams_supported_data_masks & AMS_APP_DATA_REPG_MASK)
            {
                ConstructEPGDataPayload(data, payload, &payload_len);
                status = LogAMSData(data->ams_log_info.component_id,
                            data->ams_log_info.data_type, payload, payload_len);
            }
        break;

        case AMS_DATA_TYPE_VOD_PURCHASE:
            if (f_ams_supported_data_masks & AMS_APP_DATA_VOD_PURCHASE_MASK)
            {
                status = LogAMSDataForVodPurchase(&data->data_set.vod_purchase_data);
            }
        break;

        case AMS_DATA_TYPE_VOD_BOOKING:
            if (f_ams_supported_data_masks & AMS_APP_DATA_VOD_BOOKING_MASK)
            {
                status = LogAMSDataForVodBooking(&data->data_set.vod_booking_data);
            }
        break;

        case AMS_DATA_TYPE_NUMBER_OF_TUNER_SETTING:
            if (f_ams_supported_data_masks & AMS_APP_DATA_NUMBER_OF_TUNER_SETTING_MASK)
            {
                ConstructNumOfTunerSettingPayloadAndLog(data, payload, &payload_len);
                status = LogAMSData(data->ams_log_info.component_id,
                            data->ams_log_info.data_type, payload, payload_len);
            }
        break;

        case AMS_DATA_TYPE_LNB_SETTING:
            if (f_ams_supported_data_masks & AMS_APP_DATA_LNB_TYPE_SETTING_MASK)
            {
                ConstructLNBTypePayloadAndLog(data, payload, &payload_len);
                status = LogAMSData(data->ams_log_info.component_id,
                            data->ams_log_info.data_type, payload, payload_len);
            }

        break;

        case AMS_DATA_TYPE_WIFI_ACTION:
            if (f_ams_supported_data_masks & AMS_APP_DATA_WIFI_ACTION_MASK)
            {
                ConstructWifiActionAndLog(data, payload, &payload_len);
                status = LogAMSData(data->ams_log_info.component_id,
                            data->ams_log_info.data_type, payload, payload_len);
            }
        break;

        case AMS_DATA_TYPE_ISU_UPGRADE_INVITE:
            if (f_ams_supported_data_masks & AMS_APP_DATA_ISU_UPGRADE_INVITE_MASK)
            {
                /*ISU AMS data is received via EPG private data*/
                ConstructEPGDataPayload(data, payload, &payload_len);
                status = LogAMSData(data->ams_log_info.component_id,
                            data->ams_log_info.data_type, payload, payload_len);
            }
        break;

        case AMS_DATA_TYPE_SATCR_UB_INFO:
            if (f_ams_supported_data_masks & AMS_APP_DATA_SATCR_UB_INFO_MASK)
            {
                /*SATCR user band AMS data is received via EPG private data*/
                ConstructEPGDataPayload(data, payload, &payload_len);
                status = LogAMSData(data->ams_log_info.component_id,
                            data->ams_log_info.data_type, payload, payload_len);
            }
        break;

        case AMS_DATA_TYPE_SUBTITLE_SETTING:
            if (f_ams_supported_data_masks & AMS_APP_DATA_SUBTITLE_ENABLE_MASK)
            {
                /*Subtitle AMS data is received via EPG private data*/
                ConstructEPGDataPayload(data, payload, &payload_len);
                status = LogAMSData(data->ams_log_info.component_id,
                            data->ams_log_info.data_type, payload, payload_len);
            }
        break;

        case AMS_DATA_TYPE_KEY_PRESS:
            if (f_ams_supported_data_masks & AMS_APP_DATA_KEY_PRESS_MASK)
            {
                /*Key Press AMS data is received via EPG private data*/
                ConstructEPGDataPayload(data, payload, &payload_len);
                status = LogAMSData(data->ams_log_info.component_id,
                            data->ams_log_info.data_type, payload, payload_len);
            }
        break;

        case AMS_DATA_TYPE_NETWORK_PREFERENCE:
            if (f_ams_supported_data_masks & AMS_APP_DATA_NETWORK_PREFERENCE_MASK)
            {
                ConstructNwPreferenceSettingPayload(data, payload, &payload_len);
                status = LogAMSData(data->ams_log_info.component_id,
                            data->ams_log_info.data_type, payload, payload_len);
            }
            break;

        case AMS_DATA_TYPE_TUNING_INITIATION:
            if (f_ams_supported_data_masks & AMS_APP_DATA_TUNING_INITIATION_MASK)
            {
                ConstructEPGDataPayload(data, payload, &payload_len);
                status = LogAMSData(data->ams_log_info.component_id,
                            data->ams_log_info.data_type, payload, payload_len);
            }
            break;

        case AMS_DATA_TYPE_SPEED_TEST:
            if (f_ams_supported_data_masks & AMS_APP_DATA_SPEED_TEST_MASK)
            {
                ConstructEPGDataPayload(data, payload, &payload_len);
                status = LogAMSData(data->ams_log_info.component_id,
                            data->ams_log_info.data_type, payload, payload_len);
            }
            break;

        case AMS_DATA_TYPE_OVERLAY_APP_STATE:
            if (f_ams_supported_data_masks & AMS_APP_DATA_OVERLAY_APP_STATE_MASK)
            {
                ConstructEPGDataPayload(data, payload, &payload_len);
                status = LogAMSData(data->ams_log_info.component_id,
                            data->ams_log_info.data_type, payload, payload_len);
            }
            break;

        case AMS_DATA_TYPE_HDMI_CONNECTION_STATUS:
            if (f_ams_supported_data_masks & AMS_APP_DATA_HDMI_CONNECTION_STATE_MASK)
            {
                ConstructHDMIConnectionPayload(data, payload, &payload_len);
                status = LogAMSData(data->ams_log_info.component_id,
                            data->ams_log_info.data_type, payload, payload_len);
            }
            break;

        case AMS_DATA_TYPE_DISK_SPACE_DELETION_MODE:
            if (f_ams_supported_data_masks & AMS_APP_DATA_DISK_SPACE_DELETION_MODE_MASK)
            {
                ConstructDiskSpaceDeletionModePayload(data, payload, &payload_len);
                status = LogAMSData(data->ams_log_info.component_id,
                            data->ams_log_info.data_type, payload, payload_len);
            }
            break;

        case AMS_DATA_TYPE_LNB_SAT_CONFIG_SETTING:
            if (f_ams_supported_data_masks & AMS_APP_DATA_LNB_SAT_CONFIG_MASK)
            {
                ConstructLNBSatelliteConfigPayload(data, payload, &payload_len);
                status = LogAMSData(data->ams_log_info.component_id,
                            data->ams_log_info.data_type, payload, payload_len);
            }
            break;

        case AMS_DATA_TYPE_LIVE_TUNE_INFO:
            if (f_ams_supported_data_ext1_masks & AMS_APP_DATA_EXT1_LIVE_TUNE_INFO_MASK)
            {
                ConstructLiveTuneDataPayload(data, payload, &payload_len);
                status = LogAMSData(data->ams_log_info.component_id,
                            data->ams_log_info.data_type, payload, payload_len);
            }
        break;

        case AMS_DATA_TYPE_NETWORK_RESET:
            if (f_ams_supported_data_ext1_masks & AMS_APP_DATA_EXT1_NETWORK_RESET_MASK)
            {
                ConstructNetworkResetPayload(data,payload,&payload_len);
                status = LogAMSData(data->ams_log_info.component_id,
                            data->ams_log_info.data_type, payload, payload_len);
            }
        break;
       case AMS_DATA_TYPE_PARENTAL_PIN:
            if (f_ams_supported_data_ext1_masks & AMS_APP_DATA_EXT1_PARENTAL_PIN_MASK)
            {
                ConstructParentalPinPayloadAndLog(data, payload, &payload_len);
                status = LogAMSData(data->ams_log_info.component_id,
                            data->ams_log_info.data_type, payload, payload_len);
            }
        break;
       case AMS_DATA_TYPE_CLEAR_NVRAM:
            if (f_ams_supported_data_ext1_masks & AMS_APP_DATA_EXT1_CLEAR_NVRAM_MASK)
            {
                ConstructNvramClearPayloadAndLog(data, payload, &payload_len);
                status = LogAMSData(data->ams_log_info.component_id,
                            data->ams_log_info.data_type, payload, payload_len);
            }
        break;
       case AMS_DATA_TYPE_SEARCH:
            if (f_ams_supported_data_ext1_masks & AMS_APP_DATA_EXT1_SEARCH_MASK)
            {
                ConstructSearchPayloadAndLog(data, payload, &payload_len);
                status = LogAMSData(data->ams_log_info.component_id,
                            data->ams_log_info.data_type, payload, payload_len);
            }
        break;

       case AMS_DATA_TYPE_CHANNEL_LOCK:
            if (f_ams_supported_data_ext1_masks & AMS_APP_DATA_EXT1_CHANNEL_LOCK_MASK)
            {
                status = ConstructChannelLockPayloadAndLog(data);
            }
        break;

        case AMS_DATA_TYPE_SATELLITE_SETTINGS_DATA:
             if (f_ams_supported_data_ext1_masks & AMS_APP_DATA_EXT1_SATELLITE_SETTINGS_MASK)
             {
                 ConstructSatelliteSettingsDataPayloadAndLog(data, payload, &payload_len);
                 status = LogAMSData(data->ams_log_info.component_id,
                             data->ams_log_info.data_type, payload, payload_len);
             }
         break;
        case AMS_DATA_TYPE_BOOTUP_DATA:
             if (f_ams_supported_data_ext1_masks & AMS_APP_DATA_EXT1_BOOTUP_MASK)
             {
                 status = LogAMSDataForBootUp(&data->data_set.bootup_data);
             }
         break;
        default:
            status = ERROR;
    }

    EPGE_DBG(("AMSDATA_MakePayloadAndLog: status[%d]", status));
    EPGE_EXIT_DBG(("AMSDATA_MakePayloadAndLog"));
    return status;
}

void AMSDATA_LogFavouriteListOnBoot(void)
{
    STATUS          status   = ERROR;
    AMS_DATA_BUCKET ams_data = {{0}};
    UBYTE           count    = 0;

    EPGE_ENTRY_DBG(("AMSDATA_LogFavouriteListOnBoot"));

    for (count = 0; count < EPGE_NV_MAX_NUM_USERS; count++)
    {
        ams_data.ams_log_info.data_type = AMS_DATA_TYPE_CHANNEL_LIST;
        ams_data.ams_log_info.component_id = AMS_COMPONENT_EPG;
        ams_data.ams_log_info.action_id = AMS_ACTION_ID_LISTED;
        ams_data.data_set.list.type = AMS_LIST_TYPE_FAVOURITE;
        ams_data.data_set.list.list_data.fav.user_id = count;

        /* Logging all the favourite list with AMS Engine */
        status = AMSDATA_MakePayloadAndLog(&ams_data);
        EPGE_DBG(("AMSDATA_LogFavouriteListOnBoot: AMSDATA_MakePayloadAndLog: status[%d]", status));
    }

    EPGE_EXIT_DBG(("AMSDATA_LogFavouriteListOnBoot"));
}

void AMSDATA_PostLiveTuneData(_in_ SERVICE_REF *ams_srv_ref,_in_ DELIVERY_DESC *ams_del_desc)
{
    AMS_DATA_BUCKET ams_data        = {{0}};
    STATUS          status          = ERROR;

    ams_data.ams_log_info.data_type = AMS_DATA_TYPE_LIVE_TUNE_INFO;
    ams_data.ams_log_info.component_id = AMS_COMPONENT_EPG;
    ams_data.ams_log_info.action_id = AMS_ACTION_ID_VIEWED;

    ams_data.data_set.live_tune_data.fe_type_tag = ams_del_desc->tag;

    memcpy(&ams_data.data_set.live_tune_data.svc_ref, ams_srv_ref, sizeof(SERVICE_REF));

    ams_data.data_set.live_tune_data.delivery_system.satellite.frequency = ams_del_desc->network.satellite.frequency;
    ams_data.data_set.live_tune_data.delivery_system.satellite.symbol_rate = ams_del_desc->network.satellite.symbol_rate;
    ams_data.data_set.live_tune_data.delivery_system.satellite.orbital_position = ams_del_desc->network.satellite.orbital_position;
    ams_data.data_set.live_tune_data.delivery_system.satellite.west_east_flag = ams_del_desc->network.satellite.west_east_flag;
    ams_data.data_set.live_tune_data.delivery_system.satellite.modulation = ams_del_desc->network.satellite.modulation;
    ams_data.data_set.live_tune_data.delivery_system.satellite.FEC_inner = ams_del_desc->network.satellite.FEC_inner;
    ams_data.data_set.live_tune_data.delivery_system.satellite.polarisation = ams_del_desc->network.satellite.polarisation;

    status = AMSDATA_MakePayloadAndLog(&ams_data);
}

/******************Function Internal to AMSDATA.C*****************************/

static STATUS LogAMSDataForVodPurchase(_in_ AMS_VOD_PURCHASE_DATA *vod_data)
{
    STATUS status = ERROR;
    AMS_LOG_DATA ams_log_data = {0};
    AMS_PURCHASE_EVENT_DATA vod_purchase_data = {0};

    EPGE_ENTRY_DBG(("LogAMSDataForVodPurchase"));

    vod_purchase_data.offer_id = vod_data->offer_id;
    vod_purchase_data.purchase_status = vod_data->purchase_status;
    ams_log_data.purchase_event_data = &vod_purchase_data;

    status = APILogAMSData(AMS_EVENT_VOD_PURCHASE, &ams_log_data);
    EPGE_DBG(("LogAMSDataForVodPurchase:APILogAMSData status[%d]", status));
    EPGE_EXIT_DBG(("LogAMSDataForVodPurchase"));

    return status;
}

static STATUS LogAMSDataForVodBooking(_in_ AMS_VOD_BOOK_DATA *vod_data)
{
    STATUS status = ERROR;
    AMS_LOG_DATA ams_log_data = {0};
    AMS_VOD_BOOKING_DATA vod_booking_data = {0};

    EPGE_ENTRY_DBG(("LogAMSDataForVodBooking"));

    vod_booking_data.xtv_program_id = vod_data->xtv_program_id;
    vod_booking_data.classification_id = vod_data->classification_id;
    vod_booking_data.offer_id = vod_data->offer_id;
    ams_log_data.vod_booking_data = &vod_booking_data;

    status = APILogAMSData(AMS_EVENT_VOD_BOOKING, &ams_log_data);
    EPGE_DBG(("LogAMSDataForVodBooking:APILogAMSData status[%d]", status));
    EPGE_EXIT_DBG(("LogAMSDataForVodBooking"));

    return status;
}

static STATUS LogAMSDataForVodDownload(_in_ AMS_VOD_DATA *vod_data)
{
    STATUS status = ERROR;
    AMS_LOG_DATA ams_log_data = {0};
    AMS_VOD_DOWNLOAD_DATA vod_download_data = {0};

    EPGE_ENTRY_DBG(("LogAMSDataForVodDownload"));

    vod_download_data.xtv_program_id = vod_data->xtv_program_id;
    vod_download_data.download_status = vod_data->download_status;
    vod_download_data.completion_status = vod_data->completion_status;
    vod_download_data.stop_reason = vod_data->stop_reason;
    ams_log_data.vod_download_data = &vod_download_data;

    status = APILogAMSData(AMS_EVENT_VOD_DOWNLOAD, &ams_log_data);
    EPGE_DBG(("LogAMSDataForVodDownload:APILogAMSData status[%d]", status));
    EPGE_EXIT_DBG(("LogAMSDataForVodDownload"));

    return status;
}

static STATUS LogAMSData(_in_ UBYTE comp_id, _in_ UBYTE data_type,
                _in_ UBYTE *payload, _in_ UBYTE payload_len)
{
    STATUS status = ERROR;
    AMS_LOG_DATA ams_log_data = {0};
    AMS_COMPONENT_PRIVATE_DATA private_data = {0};

    EPGE_ENTRY_DBG(("LogAMSData"));
#if (defined _DEBUG  || defined WIN32)
    PrintLoggingPayload(comp_id, data_type, payload, payload_len);
#endif
    private_data.component_id = comp_id;
    private_data.data_usage_type = data_type;
    private_data.data_size = payload_len;
    private_data.data = payload;
    ams_log_data.component_private_data = &private_data;
    status = APILogAMSData(AMS_EVENT_COMPONENT_PRIVATE_DATA, &ams_log_data);

    EPGE_DBG(("LogAMSData: status[%d]", status));
    EPGE_EXIT_DBG(("LogAMSData"));
    return status;
}

static STATUS LogAMSDataForBootUp(_in_ AMS_BOOTUP_DATA *bootup_data)
{
    STATUS status = ERROR;
    AMS_LOG_DATA ams_log_data = {0};
    AMS_BOOTUP_EVENT_DATA bootup_event_data = {0};

    EPGE_ENTRY_DBG(("LogAMSDataForBootUp"));

    bootup_event_data.reboot_reason = bootup_data->reboot_reason;
    ams_log_data.bootup_event_data = &bootup_event_data;

    status = APILogAMSData(AMS_EVENT_BOOTUP, &ams_log_data);

    EPGE_DBG(("LogAMSDataForBootUp: status[%d]", status));
    EPGE_EXIT_DBG(("LogAMSDataForBootUp"));
    return status;
}

static void ConstructEPGDataPayload(_in_ AMS_DATA_BUCKET *data,
                _out_ UBYTE *payload, _out_ UBYTE *payload_size)
{
    UBYTE payload_len = 0;

    payload[payload_len++] = data->ams_log_info.action_id;
    memcpy(&payload[payload_len], data->data_set.epg_data.private_data,
                                    data->data_set.epg_data.length);
    *payload_size = payload_len + data->data_set.epg_data.length;
}

#ifdef FEATURE_EPG_ADS
static void ConstructEPGAdsDataPayload(_in_ AMS_DATA_BUCKET *data,
                _out_ UBYTE *payload, _out_ UBYTE *payload_size)
{
    UBYTE payload_len = 0;
    STATUS status = XSTATUS_ERROR;
    LOCATOR  current_locator  = {0};

    payload[payload_len++] = data->ams_log_info.action_id;
    memcpy(&payload[payload_len], data->data_set.epg_data.private_data,
                                    data->data_set.epg_data.length);

    status = STREAMSTATE_GetCurrentDecoderServiceLocator(&current_locator);
    EPGE_DBG(("ConstructEPGAdsDataPayload  GetCurrentDecoderLocator: status[%d]", status));

/* Here not checking for (status == ok) because need to fill the payload data even if Service ref is not available
    In the error case will be filling payload data with Zero's*/
        payload_len +=  data->data_set.epg_data.length;
        ADD_USHORT_DATA(payload,current_locator.loc.srv_ref.service_id,payload_len);
        ADD_USHORT_DATA(payload,current_locator.loc.srv_ref.transport_stream_id,payload_len);
        ADD_USHORT_DATA(payload,current_locator.loc.srv_ref.original_network_id,payload_len);
        *payload_size = payload_len;

}

static BOOLEAN IsAmsEnabled(_in_ UBYTE *data)
{
    ULONG campaign_id = 0;
    ULONG zone_id = 0;
    BOOLEAN is_ams_enabled = FALSE;

    memcpy(&campaign_id,data,sizeof(ULONG));
    APPBASE_ChangeEndianLong(&campaign_id,sizeof(ULONG));

    memcpy(&zone_id,data+8,sizeof(ULONG));
    APPBASE_ChangeEndianLong(&zone_id,sizeof(ULONG));

    if (zone_id == CLIENT_GetBootUpAdIframeZoneID())
    {
        is_ams_enabled = TRUE;
    }
    else
    {
        is_ams_enabled = DLAPIIsAmsEnabled(campaign_id);
    }

    EPGE_DBG(("IsAmsEnabled: is_ams_enabled[%d]", is_ams_enabled));
    return is_ams_enabled;
}
#endif

static void ConstructBookingPayload(_in_ AMS_DATA_BUCKET *data,
                _out_ UBYTE *payload, _out_ UBYTE *payload_size)
{
    UBYTE payload_len = 0;

    payload[payload_len++] = data->ams_log_info.action_id;

    ADD_ULONG_DATA(payload, (data->data_set).booking.prog_id, payload_len);

    if (!(data->ams_log_info.data_type == AMS_DATA_TYPE_REMINDER_SETTING))
    {
        payload[payload_len++] = data->data_set.booking.booking_type;
    }

    if (!(data->data_set.booking.booking_type == AMS_EVENT_BOOKING_TYPE_SERIES))
    {
        ADD_USHORT_DATA(payload, data->data_set.booking.channel_no, payload_len);
    }

    *payload_size = payload_len;
}

static void ConstructHDSettingPayload(_in_ AMS_DATA_BUCKET *data,
                _out_ UBYTE *payload, _out_ UBYTE *payload_size)
{
    UBYTE payload_len = 0;

    payload[payload_len++] = data->ams_log_info.action_id;
    payload[payload_len++] = data->data_set.setting_data_change.old_data.value;
    payload[payload_len++] = data->data_set.setting_data_change.new_data.value;

    *payload_size = payload_len;
}

static void ConstructLanguageSettingPayload(_in_ AMS_DATA_BUCKET *data,
                _out_ UBYTE *payload, _out_ UBYTE *payload_size)
{
    UBYTE payload_len = 0;

    payload[payload_len++] = data->ams_log_info.action_id;
    payload[payload_len++] = data->data_set.setting_data_change.setting_type;

    memcpy(&payload[payload_len],
           &(data->data_set.setting_data_change.old_data.lang), sizeof(ISO639));
    payload_len += sizeof(ISO639);

    memcpy(&payload[payload_len],
           &(data->data_set.setting_data_change.new_data.lang), sizeof(ISO639));
    *payload_size = payload_len + sizeof(ISO639);
}

static void ConstructNotificationSettingPayload(_in_ AMS_DATA_BUCKET *data,
                _out_ UBYTE *payload, _out_ UBYTE *payload_size)
{
    UBYTE payload_len = 0;

    payload[payload_len++] = data->ams_log_info.action_id;
    payload[payload_len++] = data->data_set.setting_data_change.setting_type;
    payload[payload_len++] = data->data_set.setting_data_change.old_data.value;
    payload[payload_len++] = data->data_set.setting_data_change.new_data.value;
    *payload_size = payload_len;
}

static STATUS ConstructFavouritePayloadAndLog(_in_ AMS_DATA_BUCKET *data)
{
    STATUS  status                                                      = ERROR;
    UBYTE   payload_len                                                 = 0;
    USHORT  fav_list[EPGE_NV_MAX_FAV_SERVICES/EPGE_NV_MAX_NUM_USERS]    = {0};
    USHORT  fav_list_size                                               = 0;
    UBYTE   payload[AMS_MAX_COMPONENT_PRIVATE_DATA_SIZE]                = {0};
    UBYTE   count                                                       = 0;
    UBYTE   payload_ch_no_start                                         = 0;

    if (data->ams_log_info.data_type == AMS_DATA_TYPE_CHANNEL_LIST_CHANGE)
    {
        EPGE_DBG(("ConstructFavouritePayloadAndLog: This logging is for one channel modified"));
        payload[payload_len++] = data->ams_log_info.action_id;

        /* adding the Channel number */
        ADD_USHORT_DATA(payload,
            data->data_set.list.list_data.fav.ch_num, payload_len);

        payload[payload_len++] = data->data_set.list.type;
        payload[payload_len++] = data->data_set.list.list_data.fav.user_id;

        status = LogAMSData(data->ams_log_info.component_id,
                    AMS_DATA_TYPE_CHANNEL_LIST_CHANGE, payload, payload_len);
        EPGE_DBG(("ConstructFavouritePayloadAndLog: LogAMSData status[%d]",
                   status));
    }
    else
    {
        EPGE_DBG(("ConstructFavouritePayloadAndLog: This is for logging more"
                    "than 1 channel modified or for whole list"));
        FAVOURITE_GetBATFavouriteList(
            data->data_set.list.list_data.fav.user_id, fav_list, &fav_list_size);

        EPGE_DBG(("ConstructFavouritePayloadAndLog: FAVOURITE_GetBATFavouriteList fav_list_size[%d]",
                   fav_list_size));

        /* Total number of packets/services to be logged */
        payload[payload_len++] = (fav_list_size == 0) ? 1 :
            (fav_list_size / MAX_NUM_SERVICES_PER_PAYLOAD +
                ((fav_list_size % MAX_NUM_SERVICES_PER_PAYLOAD) > 0));

        payload[payload_len++] = 1; /* First packet */
        payload[payload_len++] = data->ams_log_info.action_id;
        payload[payload_len++] = data->data_set.list.type;
        payload[payload_len++] = data->data_set.list.list_data.fav.user_id;
        payload[payload_len++] = fav_list_size;

        payload_ch_no_start = payload_len;

        if (fav_list_size > 0)
        {
            for (count = 0; count < fav_list_size; count++)
            {
                ADD_USHORT_DATA(payload, fav_list[count], payload_len);

                /*
                 * If the payload reached its maximum size or if all favourites
                 * are copied to the payload, then same should be logged now
                 */
                if (((count + 1) % MAX_NUM_SERVICES_PER_PAYLOAD == 0) ||
                        ((count + 1) == fav_list_size))
                {
                    status = LogAMSData(data->ams_log_info.component_id,
                        AMS_DATA_TYPE_CHANNEL_LIST, payload, payload_len);
                    EPGE_DBG(("ConstructFavouritePayloadAndLog: LogAMSData status[%d]",
                               status));

                    /* More favourites needs to be logged */
                    if ((count + 1) < fav_list_size)
                    {
                        /* Increment the packet number which is there in 1st byte.*/
                        payload[1]++;

                        /* Start from the channel number start index */
                        payload_len = payload_ch_no_start;
                    }
                }
            }
        }
        else
        {
            status = LogAMSData(data->ams_log_info.component_id,
                AMS_DATA_TYPE_CHANNEL_LIST, payload, payload_len);
            EPGE_DBG(("ConstructFavouritePayloadAndLog: LogAMSData status[%d]",
                       status));
        }
    }

    return status;
}

static void ConstructPictureSettingPayloadAndLog(_in_ AMS_DATA_BUCKET *data,
                _out_ UBYTE *payload, _out_ UBYTE *payload_size)
{
    UBYTE payload_len = 0;

    payload[payload_len++] = data->ams_log_info.action_id;

    payload[payload_len++] = data->data_set.setting_data_change.setting_type;
    payload[payload_len++] = data->data_set.setting_data_change.old_data.value;
    payload[payload_len++] = data->data_set.setting_data_change.new_data.value;

    *payload_size = payload_len;
}

static void ConstructSoundSettingPayloadAndLog(_in_ AMS_DATA_BUCKET *data,
                _out_ UBYTE *payload, _out_ UBYTE *payload_size)
{
    UBYTE payload_len = 0;
    payload[payload_len++] = data->ams_log_info.action_id;

    payload[payload_len++] = data->data_set.setting_data_change.setting_type;
    payload[payload_len++] = data->data_set.setting_data_change.old_data.value;
    payload[payload_len++] = data->data_set.setting_data_change.new_data.value;

    *payload_size = payload_len;
}

static void ConstructDiskSpaceDeletionModePayload(_in_ AMS_DATA_BUCKET *data,
                _out_ UBYTE *payload, _out_ UBYTE *payload_size)
{
    UBYTE payload_len = 0;
    payload[payload_len++] = data->ams_log_info.action_id;

    payload[payload_len++] = data->data_set.setting_data_change.old_data.value;
    payload[payload_len++] = data->data_set.setting_data_change.new_data.value;

    *payload_size = payload_len;
}

static void ConstructParentalRatingPayloadAndLog(_in_ AMS_DATA_BUCKET *data,
                _out_ UBYTE *payload, _out_ UBYTE *payload_size)
{
    UBYTE payload_len = 0;

    payload[payload_len++] = data->ams_log_info.action_id;
    payload[payload_len++] = *((UBYTE*)(data->data_set.setting_data_change.extra_data));
    payload[payload_len++] = data->data_set.setting_data_change.old_data.value;
    payload[payload_len++] = data->data_set.setting_data_change.new_data.value;

    *payload_size = payload_len;
}

static void ConstructNumOfTunerSettingPayloadAndLog(_in_ AMS_DATA_BUCKET *data,
                _out_ UBYTE *payload, _out_ UBYTE *payload_size)
{
    UBYTE payload_len = 0;

    payload[payload_len++] = data->ams_log_info.action_id;
    payload[payload_len++] = data->data_set.num_tuners_data.old_num_of_tuners;
    payload[payload_len++] = data->data_set.num_tuners_data.new_num_of_tuners;

    *payload_size = payload_len;
}

static void ConstructWifiActionAndLog(_in_ AMS_DATA_BUCKET *data,
    _out_ UBYTE *payload, _out_ UBYTE *payload_size)
{
    UBYTE payload_len = 0;

    payload[payload_len++] = data->ams_log_info.action_id;
    payload[payload_len++] = data->data_set.wifi_action_data.wifi_action_type;

    *payload_size = payload_len;
}

static void ConstructLNBTypePayloadAndLog(_in_ AMS_DATA_BUCKET *data,
                _out_ UBYTE *payload, _out_ UBYTE *payload_size)
{
    UBYTE payload_len = 0;

    payload[payload_len++] = data->ams_log_info.action_id;
    payload[payload_len++] = data->data_set.lnb_setting.old_lnb_type;
    payload[payload_len++] = data->data_set.lnb_setting.new_lnb_type;

    *payload_size = payload_len;
}

static void ConstructBmailPayload(_in_ AMS_DATA_BUCKET *data,
                _out_ UBYTE *payload, _out_ UBYTE *payload_size)
{
    UBYTE payload_len = 0;

    payload[payload_len++] = data->ams_log_info.action_id;
    ADD_USHORT_DATA(payload, data->data_set.bmail_data.bmail_id, payload_len);
    payload[payload_len++] = data->data_set.bmail_data.bmail_type;
    payload[payload_len++] = data->data_set.bmail_data.destination_1;
    payload[payload_len++] = data->data_set.bmail_data.destination_2;

    *payload_size = payload_len;
}

static void ConstructNwPreferenceSettingPayload(_in_ AMS_DATA_BUCKET *data,
                _out_ UBYTE *payload, _out_ UBYTE *payload_size)
{
    UBYTE payload_len = 0;

    payload[payload_len++] = data->ams_log_info.action_id;
    payload[payload_len++] = data->data_set.setting_data_change.new_data.value;
    *payload_size = payload_len;
}

static void ConstructHDMIConnectionPayload(_in_ AMS_DATA_BUCKET *data,
                _out_ UBYTE *payload, _out_ UBYTE *payload_size)
{
    UBYTE payload_len = 0;

    payload[payload_len++] = data->ams_log_info.action_id;
    payload[payload_len++] = data->data_set.hdmi_connection_data.ams_hdmi_hot_plug_connection_status;
    *payload_size = payload_len;
}

static void ConstructLNBSatelliteConfigPayload(_in_ AMS_DATA_BUCKET *data,
                _out_ UBYTE *payload, _out_ UBYTE *payload_size)
{
    UBYTE payload_len = 0;
    payload[payload_len++] = data->ams_log_info.action_id;

    ADD_USHORT_DATA(payload, data->data_set.satellite_lnb_data.prev_orbital_position, payload_len);
    payload[payload_len++] = data->data_set.satellite_lnb_data.prev_west_east_flag;
    payload[payload_len++] = data->data_set.satellite_lnb_data.prev_diseqc_mode;
    ADD_USHORT_DATA(payload, data->data_set.satellite_lnb_data.curr_orbital_position, payload_len);
    payload[payload_len++] = data->data_set.satellite_lnb_data.curr_west_east_flag;
    payload[payload_len++] = data->data_set.satellite_lnb_data.curr_diseqc_mode;

    *payload_size = payload_len;
}

static void ConstructLiveTuneDataPayload(_in_ AMS_DATA_BUCKET *data,
                _out_ UBYTE *payload, _out_ UBYTE *payload_size)
{
    UBYTE payload_len = 0;

    payload[payload_len++] = data->ams_log_info.action_id;

    ADD_USHORT_DATA(payload, data->data_set.live_tune_data.svc_ref.service_id, payload_len);
    ADD_USHORT_DATA(payload, data->data_set.live_tune_data.svc_ref.transport_stream_id, payload_len);
    ADD_USHORT_DATA(payload, data->data_set.live_tune_data.svc_ref.original_network_id, payload_len);

    payload[payload_len++] = data->data_set.live_tune_data.fe_type_tag;

    ADD_ULONG_DATA(payload,data->data_set.live_tune_data.delivery_system.satellite.frequency,payload_len);
    ADD_ULONG_DATA(payload,data->data_set.live_tune_data.delivery_system.satellite.symbol_rate,payload_len);
    ADD_USHORT_DATA(payload, data->data_set.live_tune_data.delivery_system.satellite.orbital_position, payload_len);
    payload[payload_len++] = data->data_set.live_tune_data.delivery_system.satellite.west_east_flag;
    payload[payload_len++] = data->data_set.live_tune_data.delivery_system.satellite.modulation;
    payload[payload_len++] = data->data_set.live_tune_data.delivery_system.satellite.FEC_inner;
    payload[payload_len++] = data->data_set.live_tune_data.delivery_system.satellite.polarisation;

    *payload_size = payload_len;
}

static void ConstructNetworkResetPayload(_in_ AMS_DATA_BUCKET *data,
                _out_ UBYTE *payload, _out_ UBYTE *payload_size)
{
    UBYTE payload_len = 0;

    payload[payload_len++] = data->ams_log_info.action_id;
    payload[payload_len++] = data->data_set.network_reset.interface_number;
    payload[payload_len++] = data->data_set.network_reset.status;
    *payload_size = payload_len;
}

static void ConstructParentalPinPayloadAndLog(_in_ AMS_DATA_BUCKET *data,
                _out_ UBYTE *payload, _out_ UBYTE *payload_size)
{
    UBYTE payload_len = 0;

    payload[payload_len++] = data->ams_log_info.action_id;
    *payload_size = payload_len;
}

static void ConstructNvramClearPayloadAndLog(_in_ AMS_DATA_BUCKET *data,
                _out_ UBYTE *payload, _out_ UBYTE *payload_size)
{
    UBYTE payload_len = 0;

    payload[payload_len++] = data->ams_log_info.action_id;
    *payload_size = payload_len;
}

static void ConstructSearchPayloadAndLog(_in_ AMS_DATA_BUCKET *data,
                _out_ UBYTE *payload, _out_ UBYTE *payload_size)
{
    UBYTE payload_len = 0;

    payload[payload_len++] = data->ams_log_info.action_id;
    memcpy(&payload[payload_len], data->data_set.epg_data.private_data,
                                    data->data_set.epg_data.length);
    *payload_size = payload_len + data->data_set.epg_data.length;
}

static STATUS ConstructChannelLockPayloadAndLog(_in_ AMS_DATA_BUCKET *data)
{
    UBYTE payload[AMS_MAX_COMPONENT_PRIVATE_DATA_SIZE] = {0};
    UBYTE payload_len = 0;
    UBYTE genre_count = 0;
    AMS_TIME_LOCK_DATA_CHANGE temp_time_lock_info = {0};
    STATUS status;
    UBYTE payload_ch_no_start = 0;
    UBYTE count = 0;

    if (data->data_set.channel_lock.channel_lock_type == TIME_LOCK)
    {
        payload[payload_len++] = data->ams_log_info.action_id;
        payload[payload_len++] = data->data_set.channel_lock.channel_lock_type;

        memcpy( &temp_time_lock_info, &(data->data_set.channel_lock.setting.time_lock_info),
                                        sizeof(AMS_TIME_LOCK_DATA_CHANGE));
        ADD_ULONG_DATA(payload, temp_time_lock_info.old_start_time, payload_len);
        ADD_ULONG_DATA(payload, temp_time_lock_info.old_end_time, payload_len);
        payload[payload_len++] = temp_time_lock_info.old_repeat_days;
        payload[payload_len++] = temp_time_lock_info.old_recurrence_mode;

        ADD_ULONG_DATA(payload, temp_time_lock_info.new_start_time, payload_len);
        ADD_ULONG_DATA(payload, temp_time_lock_info.new_end_time, payload_len);
        payload[payload_len++] = temp_time_lock_info.new_repeat_days;
        payload[payload_len++] = temp_time_lock_info.new_recurrence_mode;
        status = LogAMSData(data->ams_log_info.component_id,
            AMS_DATA_TYPE_CHANNEL_LOCK, payload, payload_len);
}
    else if (data->data_set.channel_lock.channel_lock_type == MASTER_LOCK)
    {
        payload[payload_len++] = data->ams_log_info.action_id;
        payload[payload_len++] = data->data_set.channel_lock.channel_lock_type;

        payload[payload_len++] = data->data_set.channel_lock.setting.master_lock_info.old_value;
        payload[payload_len++] = data->data_set.channel_lock.setting.master_lock_info.new_value;
        status = LogAMSData(data->ams_log_info.component_id,
            AMS_DATA_TYPE_CHANNEL_LOCK, payload, payload_len);
    }
    else if (data->data_set.channel_lock.channel_lock_type == CHANNEL_LOCK)
    {

        EPGE_DBG(("ConstructChannelLockPayloadAndLog: This is for logging more"
                    "than 1 channel modified or for whole list"));

        payload[payload_len++] = data->ams_log_info.action_id;
        payload[payload_len++] = data->data_set.channel_lock.channel_lock_type;

        /* Total number of packets/services to be logged */
        payload[payload_len++] = (data->data_set.channel_lock.num_blocked_channels == 0) ? 1 :
            (data->data_set.channel_lock.num_blocked_channels / MAX_NUM_SERVICES_PER_PAYLOAD +
                ((data->data_set.channel_lock.num_blocked_channels % MAX_NUM_SERVICES_PER_PAYLOAD) > 0));

        payload[payload_len++] = 1; /* First packet */
        payload[payload_len++] = data->data_set.channel_lock.num_blocked_channels;

        payload_ch_no_start = payload_len;

        if (data->data_set.channel_lock.num_blocked_channels > 0)
        {
            for (count = 0; count < data->data_set.channel_lock.num_blocked_channels; count++)
            {
                ADD_USHORT_DATA(payload, data->data_set.channel_lock.setting.blocked_channels[count], payload_len);
                EPGE_DBG(("ConstructChannelLockPayloadAndLog: payload blocked_ch[%X]",data->data_set.channel_lock.setting.blocked_channels[count]));

                /*
                 * If the payload reached its maximum size or if all favourites
                 * are copied to the payload, then same should be logged now
                 */
                if (((count + 1) % MAX_NUM_SERVICES_PER_PAYLOAD == 0) ||
                        ((count + 1) == data->data_set.channel_lock.num_blocked_channels))
                {
                    status = LogAMSData(data->ams_log_info.component_id,
                        AMS_DATA_TYPE_CHANNEL_LOCK, payload, payload_len);
                    EPGE_DBG(("ConstructChannelLockPayloadAndLog: LogAMSData status[%d]",
                               status));

                    /* More channels needs to be logged */
                    if ((count + 1) < data->data_set.channel_lock.num_blocked_channels)
                    {
                        /* Increment the packet number which is there in 1st byte.*/
                        payload[1]++;

                        /* Start from the channel number start index */
                        payload_len = payload_ch_no_start;
                    }
                }
            }
        }
        else
        {
            status = LogAMSData(data->ams_log_info.component_id,
                AMS_DATA_TYPE_CHANNEL_LOCK, payload, payload_len);
        }
    }
    else if (data->data_set.channel_lock.channel_lock_type == GENRE_LOCK)
    {
        /* Only one packet enough to log single byte of genres list */
        payload[payload_len++] = data->ams_log_info.action_id;
        payload[payload_len++] = data->data_set.channel_lock.channel_lock_type;
        payload[payload_len++] = 1 ;
        payload[payload_len++] = 1; /* First packet */
        payload[payload_len++] = data->data_set.channel_lock.genre_list_size;

        for (genre_count=0; genre_count < data->data_set.channel_lock.genre_list_size; genre_count++)
        {
            payload[payload_len++] = data->data_set.channel_lock.setting.genre_list[genre_count];
        }
        status = LogAMSData(data->ams_log_info.component_id,
            AMS_DATA_TYPE_CHANNEL_LOCK, payload, payload_len);
    }

    EPGE_DBG(("ConstructChannelLockPayloadAndLog: LogAMSData status[%d]",
               status));
    return status;
}

static void ConstructSatelliteSettingsDataPayloadAndLog(_in_ AMS_DATA_BUCKET *data,
                _out_ UBYTE *payload, _out_ UBYTE *payload_size)
{
    UBYTE payload_len = 0;
    UBYTE port_index = 0;
    UBYTE network_index = 0;

    payload[payload_len++] = data->ams_log_info.action_id;
    ADD_USHORT_DATA(payload, data->data_set.satellite_settings_data.satellite_type, payload_len);
    ADD_USHORT_DATA(payload, data->data_set.satellite_settings_data.max_port, payload_len);
    for (port_index = 0; port_index < EPGE_NV_MAX_PORT; port_index++)
    {
        payload[payload_len++] = data->data_set.satellite_settings_data.lnb_mode[port_index];
        payload[payload_len++] = data->data_set.satellite_settings_data.network_list_length[port_index];
        if (SATCR_DEVICE_1 == data->data_set.satellite_settings_data.lnb_mode[port_index])
        {
            ADD_USHORT_DATA(payload, data->data_set.satellite_settings_data.network_list.satcr_network_list[port_index], payload_len);
        }
        else if (DISEQC == data->data_set.satellite_settings_data.lnb_mode[port_index])
        {
            for (network_index = 0; network_index < EPGE_NV_MAX_NETWORK_INFO; network_index++)
            {
                ADD_USHORT_DATA(payload, data->data_set.satellite_settings_data.network_list.diseqc_network_list[port_index].network_id[network_index], payload_len);
            }
        }
    }

    *payload_size = payload_len;
}

STATUS AMSDATA_LogChannelLockInfo(_in_ UBYTE action_id, _in_ NVRAM_BLOCKED_CHANNEL *pBlocked_channels)
{
    AMS_DATA_BUCKET ams_data = {{0}};
    STATUS          status   = ERROR;
    USHORT ser_index = 0;
    USHORT loop_idx = 0;
    USHORT count = 0;

    EPGE_ENTRY_DBG(("AMSDATA_LogChannelLockInfo"));
    ams_data.ams_log_info.data_type = AMS_DATA_TYPE_CHANNEL_LOCK;
    ams_data.ams_log_info.action_id = action_id;

    ams_data.data_set.channel_lock.channel_lock_type = CHANNEL_LOCK;
    for (loop_idx = 0; loop_idx < EPGE_NV_MAX_BLOCKED_SERVICES; loop_idx++)
    {
        if (ILLEGAL_CHANNEL_NUMBER != pBlocked_channels[loop_idx].pseudo_channel)
        {
            ams_data.data_set.channel_lock.setting.blocked_channels[count] = pBlocked_channels[loop_idx].pseudo_channel;
            EPGE_DBG(("AMSDATA_LogChannelLockInfo: channel_no[%X]", pBlocked_channels[loop_idx].pseudo_channel));
            count++;
        }
    }
    ams_data.data_set.channel_lock.num_blocked_channels = count;

    status = AMSDATA_MakePayloadAndLog(&ams_data);

    EPGE_DBG(("AMSDATA_LogChannelLockInfo: AMSDATA_MakePayloadAndLog:status[%d]",status));

    EPGE_EXIT_DBG(("AMSDATA_LogChannelLockInfo"));
    return status;
}

STATUS AMSDATA_LogChannelLockGenreInfo(_in_ NVRAM_SERVICE_CATEGORY *blocked, _in_ USHORT blocked_index_size)
{
    AMS_DATA_BUCKET ams_data = {{0}};
    STATUS          status   = ERROR;
    UBYTE blocked_index = 0;

    EPGE_ENTRY_DBG(("AMSDATA_LogChannelLockGenreInfo"));
    ams_data.ams_log_info.data_type = AMS_DATA_TYPE_CHANNEL_LOCK;
    ams_data.ams_log_info.action_id = AMS_ACTION_ID_CHANGED;

    ams_data.data_set.channel_lock.channel_lock_type = GENRE_LOCK;
    ams_data.data_set.channel_lock.genre_list_size = blocked_index_size;

    for (blocked_index=0; blocked_index < blocked_index_size; blocked_index++)
    {
        ams_data.data_set.channel_lock.setting.genre_list[blocked_index] = blocked[blocked_index].genre_list[0];
    }
    status = AMSDATA_MakePayloadAndLog(&ams_data);

    EPGE_EXIT_DBG(("AMSDATA_LogChannelLockGenreInfo"));
    return status;
}

/*
 * This callback function gets time interval and logs satellite settings data
 */
static STATUS ProcessAMSSatelliteSettingsDataTimerCallback(TIMEUTIL_TIMER *timer)
{
    STATUS  status   = ERROR;
    ULONG time_interval = 0;

    /* Get periodic time interval */
    if (OK == CLIENT_GetPeriodicTimeIntervalForSatelliteSettingsAMSLogging(&time_interval))
    {
        /* Log satellite settings data */
        status = LogAMSDataForSatelliteSettings(AMS_ACTION_ID_NONE, &time_interval);
    }

    EPGE_DBG(("ProcessAMSSatelliteSettingsDataTimerCallback: Return status[%u]", status));
    return status;
}

/*
 * starts the satellite settings data control timer. It also stops the previous timer before
 * starting the new one.
 */
static STATUS StartAMSSatelliteSettingsDataReportTimer(_in_ ULONG *delay)
{
    STATUS status       = ERROR;

    EPGE_DBG(("StartAMSSatelliteSettingsDataReportTimer: time_duration: [%u]", *delay));
    /* Stop the timer if its active */
    TIMEUTIL_ClearTimer(&f_ams_satellite_settings_data_timer);

    f_ams_satellite_settings_data_timer.delay = *delay;
    f_ams_satellite_settings_data_timer.timer_proc = ProcessAMSSatelliteSettingsDataTimerCallback;
    f_ams_satellite_settings_data_timer.userdata = NULL;

    status = TIMEUTIL_SetTimer(&f_ams_satellite_settings_data_timer);

    EPGE_DBG(("StartAMSSatelliteSettingsDataReportTimer: Return status[%u]", status));
    return status;
}

/* Gets the satellite type */
static STATUS AMSGetHomeSatelliteType( _out_ USHORT *satellite_type)
{
    STATUS               status                  = ERROR;
    TRANSPORT_STREAM     home_trns_stream        = {{0}};
    ULONG                front_end_type          = INVALID_FRONTEND;
    USHORT               entry_point_index       = 0;
    USHORT               network_config_index    = 0;
    CLIENT_NETWORK_INFO  *client_network_info    = NULL;
    USHORT               max_network_info_points = 0;

    status = ENGAPITransportStreamGetPrimaryFrontEndType(&front_end_type);
    if ((OK == status) && (SATELLITE_FRONTEND == front_end_type))
    {
        status = ENGAPIStorageGetStartupEntryPointIndex(&entry_point_index, front_end_type);
        if (OK == status)
        {
            status = ENGAPIStorageGetTransportStream (entry_point_index,(TRANSPORT_STREAM*) &home_trns_stream, front_end_type);
            if (OK == status)
            {
                status = CLIENT_GetNetworkInfoConfig(&client_network_info, &max_network_info_points);
                if ((OK == status) && (max_network_info_points > 0))
                {
                    for (network_config_index = 0; network_config_index < max_network_info_points; network_config_index++)
                    {
                        if ((home_trns_stream.ts_delivery_descriptor.network.satellite.orbital_position ==
                             client_network_info[network_config_index].tuning_data.network.satellite.orbital_position) &&
                             (home_trns_stream.ts_delivery_descriptor.network.satellite.west_east_flag ==
                             client_network_info[network_config_index].tuning_data.network.satellite.west_east_flag))
                        {
                            *satellite_type = client_network_info[network_config_index].network_id;
                            break;
                        }
                    }
                }
                else
                {
                    status = ERROR;
                    EPGE_ERROR_DBG(("ERROR: AMSGetHomeSatelliteType CLIENT_GetNetworkInfoConfig: Failed"));
                }
            }
            else
            {
                EPGE_ERROR_DBG(("ERROR: AMSGetHomeSatelliteType ENGAPIStorageGetTransportStream: Failed"));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ERROR: AMSGetHomeSatelliteType : ENGAPIStorageGetStartupEntryPointIndex: Failed"));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ERROR: AMSGetHomeSatelliteType : ENGAPITransportStreamGetPrimaryFrontEndType: Failed"));
    }

    EPGE_DBG(("AMSGetHomeSatelliteType: Return status[%u]", status));
    return status;
}

/* Log satellite settings data */
static STATUS LogAMSDataForSatelliteSettings(_in_ AMS_ACTION_ID ams_action_ID, _in_ ULONG *time_interval)
{
    STATUS             status                      = ERROR;
    AMS_DATA_BUCKET    ams_data                    = {{0}};
    USHORT             lnb_mode[EPGE_NV_MAX_PORT]  = {0};
    UBYTE              idx                         = 0;
    NETWORK_CONFIG     network_config              = {{{0}}};
    UBYTE              network_info_index          = 0;

    /* Get Satellite type */
    status = AMSGetHomeSatelliteType(&ams_data.data_set.satellite_settings_data.satellite_type);

    if (OK == status)
    {
        /* Initialize max port */
        ams_data.data_set.satellite_settings_data.max_port = EPGE_NV_MAX_PORT;
        /* Get LNB modes */
        status = ENGAPIStorageGetSwitchModes(lnb_mode);
        if (OK == status)
        {
            for (idx = 0; idx < EPGE_NV_MAX_PORT; idx++)
            {
                /* Fill LNB mode */
                ams_data.data_set.satellite_settings_data.lnb_mode[idx] = lnb_mode[idx];
                if (SATCR_DEVICE_1 == lnb_mode[idx])
                {
                    /* Index zero network ID is sam as startup entry point network ID
                       Initializing network ID with satellite type */
                    if(idx == 0)
                    {
                        ams_data.data_set.satellite_settings_data.network_list.satcr_network_list[idx] = ams_data.data_set.satellite_settings_data.satellite_type;
                        ams_data.data_set.satellite_settings_data.network_list_length[idx] += sizeof(ams_data.data_set.satellite_settings_data.network_list.satcr_network_list[idx]);
                    }
                    else
                    {
                        status = ENGAPIStorageGetNetworkConfig(idx, &network_config);
                        if(OK == status)
                        {
                            ams_data.data_set.satellite_settings_data.network_list.satcr_network_list[idx] =  network_config.network_id;
                            ams_data.data_set.satellite_settings_data.network_list_length[idx] += sizeof(ams_data.data_set.satellite_settings_data.network_list.satcr_network_list[idx]);
                        }
                    }
                }
                else if (DISEQC == lnb_mode[idx])
                {
                    /*This loop gets DISEQC Network configuration from NVRAM*/
                    for (network_info_index = 0; network_info_index < EPGE_NV_MAX_NETWORK_INFO; network_info_index++)
                    {
                        if(network_info_index == 0)
                        {
                            ams_data.data_set.satellite_settings_data.network_list.diseqc_network_list[idx].network_id[network_info_index] = ams_data.data_set.satellite_settings_data.satellite_type;
                            ams_data.data_set.satellite_settings_data.network_list_length[idx] += sizeof(ams_data.data_set.satellite_settings_data.network_list.diseqc_network_list[idx].network_id[network_info_index]);
                        }
                        else
                        {
                            status |= ENGAPIStorageGetNetworkConfig(network_info_index, &network_config);
                            if (OK == status)
                            {
                                ams_data.data_set.satellite_settings_data.network_list.diseqc_network_list[idx].network_id[network_info_index] = network_config.network_id;
                                ams_data.data_set.satellite_settings_data.network_list_length[idx] += sizeof(ams_data.data_set.satellite_settings_data.network_list.diseqc_network_list[idx].network_id[network_info_index]);
                            }
                        }
                    }
                }
            }

            if (OK == status)
            {
                ams_data.ams_log_info.data_type = AMS_DATA_TYPE_SATELLITE_SETTINGS_DATA;
                ams_data.ams_log_info.action_id = ams_action_ID;
                ams_data.ams_log_info.component_id = AMS_COMPONENT_EPG;
                /* Logging satellite settings data with AMS Engine */
                status = AMSDATA_MakePayloadAndLog(&ams_data);
                EPGE_DBG(("LogAMSDataForSatelliteSettings: AMSDATA_MakePayloadAndLog: status[%d]", status));
            }
        }
    }

    /* start timer for sending satellite settings data */
    status = StartAMSSatelliteSettingsDataReportTimer(time_interval);

    EPGE_DBG(("LogAMSDataForSatelliteSettings: Return status[%u]",status));
    return status;
}

STATUS AMSDATA_LogSatelliteSettingsData(_in_ ULONG *time_interval)
{
    STATUS status   = ERROR;

    /* Log satellite settings data */
    status = LogAMSDataForSatelliteSettings(AMS_ACTION_ID_NONE, time_interval);
    EPGE_DBG(("AMSDATA_LogSatelliteSettingsData: Return status[%u]",status));
    return status;
}

STATUS AMSDATA_PostBootUpData(_in_ AMS_BOOTUP_DATA *bootup_data)
{
    STATUS          status   = ERROR;
    AMS_DATA_BUCKET ams_data = {{0}};

    EPGE_ENTRY_DBG(("AMSDATA_PostBootUpData"));

    ams_data.data_set.bootup_data.reboot_reason = bootup_data->reboot_reason;
    ams_data.ams_log_info.data_type = AMS_DATA_TYPE_BOOTUP_DATA;
    ams_data.ams_log_info.action_id = AMS_ACTION_ID_NONE;
    ams_data.ams_log_info.component_id = AMS_COMPONENT_EPG;

    /* post bootup data with AMS Engine */
    status = AMSDATA_MakePayloadAndLog(&ams_data);
    EPGE_DBG(("AMSDATA_PostBootUpData: AMSDATA_MakePayloadAndLog: status[%d]", status));

    EPGE_EXIT_DBG(("AMSDATA_PostBootUpData"));
    return status;
}

#if (defined _DEBUG  || defined WIN32)
static void PrintLoggingPayload(_in_ AMS_COMPONENT_ID comp_id,
                _in_ AMS_DATA_TYPE data_type, _in_ UBYTE *payload,
                _in_ UBYTE payload_len)
{
    UBYTE count = 0;

    EPGE_DBG(("******AMS LOG DATA START********"));
    EPGE_DBG(("comp_id[%d], data_type[%d], length[%d]",
               comp_id, data_type, payload_len));
    for (count = 0; count < payload_len; count++)
    {
        EPGE_DBG(("%d",payload[count]));
    }
    EPGE_DBG(("******AMS LOG DATA END**********"));
}
#endif

#endif /* FEATURE_AMS */
