/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  EPG Engine Storage module                           *
*  File Name           :  Storage.c                                           *
*  Author              :  Nitin Soni                                          *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with NVRAM                        *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:      $$Author:                     $$Date:                      *
*                                                                             *
******************************************************************************/
/* System includes */
#include <string.h>
#include <stdlib.h>
#include <time.h>
/* Core Includes */
#include "type.h"
#include "hditype.h"
#include "hdifront.h"
#include "device.h"
#include "xtv1_037.h"
#include "apitype.h"
#include "apievent.h"
#include "apiinit.h"
#include "apigui.h"
#include "apisienq.h"
#include "apiofs.h"
#include "apisvm.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apirtc.h"
#include "apimodem.h"
#include "apihdtv.h"
#include "apidbm.h"
#include "appmgr.h"
#include "apiusrio.h"
#include "api_ffs.h"
#include "apidlddg.h"
#include "apidld.h"
#include "api_upnp.h"
#include "apiprov.h"
#include "apicontext.h"
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
#include "netutils.h"
#include "apihmcnwmgr.h"
#endif
#include "apirtc.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "locator.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Girgit */
#include "gimtypes.h"

/* AppEngine includes */
#include "cfg.h"
#include "appbase.h"
#include "appevent.h"
#include "transportstream.h"
#include "networksearch.h"
#include "dvbsim.h"
#include "istorage.h"
#include "stream.h"
#include "hidef.h"
#include "states.h"
#include "purchase.h"
#include "dvbeim.h"
#include "xtvsim.h"
#include "xtveim.h"
#include "xtvcontrol.h"
#include "xtvmanrec.h"
#include "cablescan.h"
#include "onsim.h"
#include "blocked.h"
#include "favourites.h"
#include "profile.h"
#include "simonitoring.h"
#include "system.h"
#include "housekeeping.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"

#ifdef FEATURE_USB_XTVLITE
#include "apidev.h"
#include "pluggabledevice.h"
#endif

#ifdef FEATURE_AUTO_STANDBY
#include "autostandby.h"
#endif

#include "parental.h"
#include "videoguard.h"
#include "corestubs.h"
#include "diagnostics.h"
#include "usermonitoring.h"
#include "eitschscanstore.h"
#ifdef FEATURE_IP_SUPPORT
#include "apierror.h"
#include "apioig.h"
#include "appip.h"
#include "ip.h"
#endif
#include "api_dvci.h"
#include "data2ird.h"
#ifdef FEATURE_EPG_ADS
#include "dltypes.h"
#include "dynamiclite.h"
#endif
#ifdef FEATURE_AMS
#include "amsdata.h"
#endif
#include "timebasedblock.h"
#include "remotercsaction.h"
#ifdef FEATURE_GPRS_PROXIMITY
#include "gprs.h"
#endif
#ifdef FEATURE_EPGE_UPNP_DEVICE_SETTINGS
#include "systemlocator.h"
#include "systemstring.h"
#include "cmc_util.h"
#endif
/*LPS*/
#include "lpsapi_util.h"
#include "lpsapi_remotebook.h"

#include "context.h"
#include "storageutilinit.h"
#include "pinman.h"
#include "clientdef.h"
#ifdef ENABLE_UPNP_CLIENT
#include "upnpclient.h"
#endif
/* For Logger */
#include "applog.h"
#include "apidev.h"
#include "pluggabledevice.h"
#include "wifi.h"

#ifdef FEATURE_ONEWAY_RECOMMENDATIONS
#include "recommendations.h"
#endif

/* MHC_SDLM_CLIENT include */
#ifdef FEATURE_CMAF_2_0
#include "apisdlm.h"
#endif

#ifdef ENABLE_CLOUD_SYNC
#include "cloudsync.h"
#endif /* ENABLE_CLOUD_SYNC */

#include "systemui_native.h"
#include "systemui_if.h"

#ifdef FEATURE_DCSS_REPROGRAMMING
#include "dcssprgm.h"
#endif/*DCSS reprogramming*/
/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"
#endif /* SAFEC_LIB_SUPPORT */

/* Logger Macro */
#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_PERSISTENTSTORE_DBG(params)
#else
    #define EPGE_DBG(params)
#endif
typedef enum _SUBSTR_LENGTH
{
    SUBSTR_TRAILING_FOUR_DIGITS    = (-4),
    SUBSTR_FULL_LENGTH             = (0),
    SUBSTR_LEADING_FOUR_DIGITS     = (4)
}SUBSTR_LENGTH;

#ifdef FEATURE_MRDVR_SRS_CLIENT
#define IS_MEDIASERVER_DEVICE_TYPE_VALID(type) ((UNKNOWN_SERVER < type) && \
                                                (MEDIA_SERVER_MAX > type))? TRUE : FALSE
#endif /* FEATURE_MRDVR_SRS_CLIENT */

#define IS_EQUAL_SVC_REF(svc1, svc2)    (((svc1).service_id == (svc2)->service_id) && \
    ((svc1).transport_stream_id == (svc2)->transport_stream_id) && \
    ((svc1).original_network_id == (svc2)->original_network_id))? TRUE : FALSE

/*Macro to return maximum of two numbers*/
#define MAX(a, b)  (((a) > (b)) ? (a) : (b))

/*Macro to return minimum of two numbers*/
#define MIN(a, b)  (((a) < (b)) ? (a) : (b))

/*Macro for Video Control Setting */
#define COMMIT_VIDEO_CONTROL_IN_GENERAL_SETTINGS_MASK   (COMMIT_AUTO_TUNE_BOOKED_PROGRAM_MASK | \
                                                         COMMIT_SUBTITLE_ON_SAME_INPUT_ENABLE_MASK | \
                                                         COMMIT_URGENT_MAIL_ENABLE_MASK | \
                                                         COMMIT_DISPLAY_MODE_TYPE_MASK | \
                                                         COMMIT_TV_ASPECT_RATIO_MASK | \
                                                         COMMIT_TV_TYPE_MASK)

/* List of size value for user profile properties in Bytes*/
#define USER_PROFILE_SURF_MODE_SZ                  (1)
#define USER_PROFILE_PARENTAL_RATING_SZ            (1)
#define USER_PROFILE_VIEWING_START_TIME_SZ         (2)
#define USER_PROFILE_VIEWING_DURATION_SZ           (2)
#define USER_PROFILE_HOH_SUBTITLE_FLAG_SZ          (1)
#define USER_PROFILE_SUBTITLE_LANG_SZ              (3)
#define USER_PROFILE_SUBTITLE_DISPLAY_FLAG_SZ      (1)
#define USER_PROFILE_BANNER_DISPLAY_TIMEOUT_SZ     (2)
#define USER_PROFILE_REMINDER_NOTIFICATION_TIME_SZ (2)
#define USER_PROFILE_TRICKMODE_JUMP_DURATION_SZ    (2)


#define HEX_BYTE_STRING_LEN    (2)
#define MAX_PORT_NUMBER_LENGTH (20)
#define MAX_MODEL_IDENTITY_LENGTH (20)
#define SATCR_INDEX(lnb_mode) (lnb_mode-2)
#define LNB_MODE(nv_mode) (nv_mode+1)

/* Invalid EULA settings Index */
#define CLIENT_EULA_INDEX_INVALID  (0xFF)

#define IS_SINGLE_IF_SUPPORTED (EPGE_NV_IP_CONFIG == 1)

#define ON_SCREEN_LANG_ENABLE_NIT_LINKAGE_LEN (1)
#ifndef SAFEC_LIB_SUPPORT
#define strncpy_s(dest, dmax, src, n) strncpy(dest, src, n)
#define memcpy_s(dest, dmax, src, n) memcpy(dest, src, n)
#define memset_s(s, smax, c, n) memset(s, c, n)
#define rsize_t size_t
#endif /* SAFEC_LIB_SUPPORT */

/* Masks for setting the Storage related structures for SCART control.*/
typedef enum _SCART_CONTROL_COMMIT_MASK
{
    COMMIT_MASK_NONE          = 0x0000,
    COMMIT_SCREEN_FORMAT_MASK = 0x0001,
    COMMIT_VIDEO_FORMAT_MASK  = 0x0002
}SCART_CONTROL_COMMIT_MASK;

typedef enum _HDPORT_COMMIT_MASK
{
    COMMIT_NO_MASK = 0x0000,
    COMMIT_PREF_VIDEO_MODE_MASK  = 0x0001,
    COMMIT_ACTIVE_VIDEO_MODE_MASK = 0x0002,
    COMMIT_DISPLAY_FORMAT_MASK = 0x0004,
    COMMIT_ASPECT_RATIO_MASK = 0x0008,
    COMMIT_ENABLE_MASK = 0x0010,
    COMMIT_PORT_TYPE_MASK = 0x0020
}HDPORT_COMMIT_MASK;

#define ARE_BOTH_LANGUAGES_SAME(lang1, lang2) (lang1[0] == lang2[0] && lang1[1] == lang2[1] && \
                                                    lang1[2] == lang2[2])

#define BYTE_UPPER_NIBBLE (0xF0)
#define BYTE_LOWER_NIBBLE (0x0F)

#define MODEL_DESC_TEMP_SUFFIX_LENGTH       (30)

typedef struct _STARTUP_SERVICE_PAYLOAD
{
    UBYTE action_type;
    UBYTE length;
    SERVICE_CHANNEL_NUM pseudo_channel_num;
} STARTUP_SERVICE_PAYLOAD;

typedef enum _AMS_LNB_TYPE
{
    AMS_LNB_TYPE_NONE,
    AMS_LNB_TYPE_SINGLE_BAND,
    AMS_LNB_TYPE_C_BAND,
    AMS_LNB_TYPE_UNIVERSAL_BAND,
    AMS_LNB_TYPE_SATCR,
    AMS_LNB_TYPE_SUPER_SATCR_EN50607
}AMS_LNB_TYPE;

typedef struct _AMS_SATCR_UB_INFO
{
    UBYTE   tuner_id[MAX_USERBAND];
    USHORT  user_band[MAX_USERBAND];
} AMS_SATCR_UB_INFO;
typedef struct _STARTUP_SERVICE_OVERRIDE_PAYLOAD
{
    UBYTE action_type;
    UBYTE length;
    UBYTE is_startup_serv_ref_enabled;
} STARTUP_SERVICE_OVERRIDE_PAYLOAD;

/* previous nvram version info , which is to be provided for Jepg on request */
static NVRAM_VERSION f_prev_nvram_version = {0};

static StorageSettingsChangeTMSCallback f_notifyTMSStorageSettingsChange = NULL;
static SystemUINativeVolumeCallback f_notifyVolumeSystemUIHandler = NULL;

/* To avoid the frequent hardware call of DD */
 BOOLEAN f_isDolbyDecoderPresent = FALSE;
 DIGITAL_AUDIO_OUTPUT_FORMAT f_iec958Support = DIGITAL_AUDIO_FORMAT_NO_SUPPORT;
 DIGITAL_AUDIO_OUTPUT_FORMAT f_hdmiSupport = DIGITAL_AUDIO_FORMAT_NO_SUPPORT;
 OPMODE_SUPPORT f_opModeSwitching = OPMODE_SWITCHABLE_NONE;

/* last tuned channel */
SERVICE_CHANNEL_NUM f_last_tuned_channel = ILLEGAL_CHANNEL_NUMBER;
SERVICE_CHANNEL_NUM f_last_tuned_broadcaster_network_channel = ILLEGAL_CHANNEL_NUMBER;
USER_PROFILE_INFO f_user_profile_info = {NULL, FALSE, 0, {0}};

#ifdef FEATURE_ANALYTICS_LOGGER
static StorageSettingsDepModeCallback f_ivp_logger_dep_mode_callback = NULL;
#endif /* FEATURE_ANALYTICS_LOGGER */

#ifdef FEATURE_MRDVR_SRS_CLIENT
/*Maximum UPNP_DEVICES allowed to stored for booking*/
#define MAX_UPNP_DEVICES    8
#endif

static BOOLEAN f_update_nvram_corruption_date = FALSE;

/*Timer to store current Volume in Core NVRAM after timeout*/
static TIMEUTIL_TIMER f_volume_persist_timer = {0, NULL, NULL};
/* calculates the spending limit from string */
static STATUS CalculateMantissaExponentFromString(_in_  UBYTE* value,
    _in_ ULONG *mantissa, _in_  BYTE *exponent);

/* static function that sets the region ID */
static STATUS SetRegionIDWithMiddleWare(void);

/* Sets the Alternate Language Code With Core */
static void SetAlternateLanguageCodes(void);

/*  Initialise the general settings (which is volatile) in Core upon
    every box restart */
static void InitGeneralSettingsInCore(void) ;

static void InitSATCRConfig(void);

#ifdef FEATURE_HDSUPPORT
static void InitHDSettings(void);

static void FillHDPortFromNVHDsettings(_out_ PERSISTENT_HD_PORT *hd_port,
    _in_ NVRAM_HD_SETTINGS *nvram_hd_settings);

static STATUS SetSDValuesToCore(void);
#endif

/* Initialize the Dolby settings */
static STATUS InitDolbySettings(DIGITAL_AUDIO_DEVICE audioDeviceType);

static void InitAudioControl(DIGITAL_AUDIO_DEVICE audioDeviceType);

/* Initialize the LNB extended values to CORE on every boot up */
static void InitLNBConfigSettings(void);

#ifdef FEATURE_DUAL_SATCR
static USHORT GetLNBConfigPortNumber(_in_ USHORT nvram_index );
#endif

#ifdef COEXIST_SATCR4UB_AND_SATCR24UB
static USHORT GetPortNumberBasedOnSatCRMode();
#endif

/* Initialise the tuner loop through status in Core*/
static void InitTunerLoopThroughStatusInCore(void);

/* IP Configuration */
#ifdef FEATURE_IP_SUPPORT
static void InitOCTServerInfo(void);
#endif

#ifdef FEATURE_AUTO_STANDBY
static STATUS InitAutoStandbySettings(void);
#endif

static STATUS InitUserMonitoringSettings(void);

#ifdef FEATURE_PSTN_CALLBACK
/*Adjust the prefix passed by application to Core parameter*/
static void AdjustModemControlPrefixToCoreParam(_out_ TELEPHONE_NUMBERS *modemPrefix,
    _in_ PERSISTENT_MODEM_CONTROL *modemControl);

/*Adjust the prefix passed to application from Core parameter*/
static void AdjustModemControlPrefixFromCoreParam(_in_ TELEPHONE_NUMBERS *modemPrefix,
    _out_ PERSISTENT_MODEM_CONTROL *modemControl);
#endif /* FEATURE_PSTN_CALLBACK */

#ifdef FEATURE_IP_SUPPORT
/*  Convert the UBYTE array to string and set it to CORE */
static STATUS
    SetNetworkParameters(_in_ PERSISTENT_IPCONFIG_CONTROL* ip_config_control);
#ifdef FEATURE_MULTI_IF_COEXISTENCE_SUPPORT
static STATUS
    SetNetworkParametersEx(_in_ PERSISTENT_IPCONFIG_CONTROL* ip_config_control, NW_DEV_TYPE nw_dev_type);
#endif
#endif /* FEATURE_IP_SUPPORT */

/* Sets the CA language with CORE */
static STATUS SetCALanguage(_in_ ISO639 ca_language);

/* Sets the box language */
static void SetBoxLanguage (_in_ ISO639 box_language);

static void InitPinControl(void);

/*Below static function will use to calculate the audio percenatge based on audio values and audio limits.*/
static void ConvertAudioValueToAudioPercentage(_in_ BYTE leftLevel,_in_ BYTE rightLevel,
    _in_ BYTE minLevel, _in_ BYTE maxLevel, _out_ BYTE* percentage_level);

static STATUS GetUserProfileSetting (_in_ USHORT nvram_index, _out_ USER* user);
static STATUS SetUserProfileSetting (_in_ USHORT nvram_index, _out_ USER* user);

static void ParseStartUpServicePayload(STARTUP_SERVICE_PAYLOAD *startup_service_payload,
    UBYTE *payload);
static void ParseStartUpServiceOverridePayload(STARTUP_SERVICE_OVERRIDE_PAYLOAD *startup_service_override_payload,
	UBYTE *payload);
/*Method returns TRUE if the requested front end type is suppored currently else FALSE*/
static BOOLEAN CheckFrontEndType(_in_ ULONG front_end_type);

/* Sets the audio output level to CORE  */
static STATUS SetAudioVolumeToCore(_in_ BYTE  left_level, _in_ BYTE  right_level);

/* Callback to persist the current volume */
static STATUS PersistVolumeLevelTimerCallback(TIMEUTIL_TIMER *timer);

/* Start the volume level timer to persist the volume */
static STATUS StartVolumeLevelControlTimer(_in_ USHORT time_duration);

/*for volume level and step count calculation*/
static UBYTE GetCurrentStepCountFromVolLevel(_in_ BYTE vol_level,
            _in_ BYTE min_level, _in_ BYTE max_level, _in_ UBYTE total_step);
static BYTE GetVolLevelFromCurrentStepCount(_in_ UBYTE current_step_count,
            _in_ BYTE min_level, _in_ BYTE max_level, _in_ UBYTE total_step);
static BYTE GetNextStepVolumeLevel(_in_ BYTE vol_level,_in_ BYTE min_level,
        _in_ BYTE max_level,_in_ UBYTE total_step, _in_ APP_KEY_STATE key_state);

static void InitFrontEndType(void);

#ifdef FEATURE_UNIFIED_PROFILE_SUPPORT
static void InitInstallationMode(void);
static void SetDHCPVendorClassId(USHORT installation_mode);
static void UpdateNetworkIdForInstalledMode(USHORT installation_mode);
static void FindInstallationModebasedonDelTagAndFEtype(void);
#endif/*FEATURE_UNIFIED_PROFILE_SUPPORT*/

/*Method to store front end types in NVRAM*/
static STATUS StoreFrontEndTypes(_in_ ULONG *front_end_types,
    _in_ USHORT num_of_front_end);

static BOOLEAN IsValidUserProfileProperty(_in_ USER_PROPERTY_ID property_id);

static STATUS InitialiseUserProfileConfig(void);

#ifdef FEATURE_AMS
static void LogOSDControlChange(_in_ AMS_ACTION_ID ams_action_ID, _in_ NVRAM_GENERAL_SETTINGS *nvram_data,
    _in_ PERSISTENT_OSD_CONTROL* osd_control);

static void LogCustomOSDLanguageChange(_in_ AMS_ACTION_ID ams_action_ID, _in_ NVRAM_CUSTOM_OSD_SETTINGS *nvram_custom_data,
    _in_ PERSISTENT_OSD_CONTROL* osd_control);

static void LogPreferenceChange(_in_ AMS_ACTION_ID ams_action_ID, _in_ LANG_TYPE langType,_in_ LANG_PREF lang_pref, _in_ ISO639 old_lang,
    _in_ ISO639 new_lang);

static void LogVideoSettingChange(_in_ PERSISTENT_VIDEO_CONTROL* old_value,
                        _in_ PERSISTENT_VIDEO_CONTROL* new_value);

static void LogSoundSettingChange(_in_ PERSISTENT_AUDIO_CONTROL* data1,
                        _in_ PERSISTENT_AUDIO_CONTROL* data2);

static void LogNumOfTunerSettingChange(_in_ AMS_ACTION_ID ams_action_ID, _in_ UBYTE old_value,
                        _in_ UBYTE new_value);

static void AMSGetLNBTypeBasedOnLOFreq(_in_ USHORT lo1, _in_ USHORT lo2, _out_ AMS_LNB_TYPE* ams_lnb_type);

#endif

#ifdef FEATURE_HDSUPPORT
static void Reset_HDSettings(ULONG field_reset_mask);
#endif

static STATUS InitialiseNvramItemsAfterStorageUtilReset(void);
/* Convert ULONG address (IPv4) to IP Address (byte array) */
#ifdef FEATURE_IP_SUPPORT
static void ConvertIPv4AddrToByteArray(_in_ ULONG address, _out_ UBYTE* byte_array);
static void ConvertIPv6AddrToByteArray(_in_ const UBYTE* ubyte_array_address,_out_ UBYTE* byte_array);
static void ConvertIPv4AddrToString(_in_ UBYTE *ip_addr, _out_ UBYTE *ip_str);
#endif

static STATUS Reset_UserProfile(UBYTE user_index, ULONG field_reset_mask);
static void StorageUtilInit(void);

static void InitSystemSettingsWithCore(void);

static STATUS InitVolume(_in_ BYTE percentage_volume_level);

static void InitLineStdSettings(void);
/* Method to validate the user profile commit masks */
static BOOLEAN IsValidUserProfileCommitMask(_in_ ULONG commit_mask);

static STATUS SetSDOSDSafeArea(_in_ STORAGE_SD_OSD_SAFE_AREA *osd_area);

static void InitSDOSDSafeArea(void);

#ifdef FEATURE_GPRS_PROXIMITY
static void InitGPRSServerInfo(void);
#endif /* FEATURE_GPRS_PROXIMITY */

#ifdef ENABLE_VWS_SUPPORT
static STATUS GetSTBId(_out_ UBYTE* stb_id,_out_ ULONG* number_of_valid_bytes);
#endif

static void InitBoxPurchaseModeInCore(void);

#ifdef FEATURE_WIFI_AP_SUPPORT
static STATUS GetDefaultWifiAPFriendlyName(_out_ STORAGE_WIFI_AP_CONFIG_PARAMS *wifi_ap_settings);
#endif

static STATUS GetDefaultFriendlyName(_out_ STORAGE_UPNP_DEVICE_SETTINGS *upnp_settings);
static STATUS UpdateCAStbIdStringToFriendlyName(_in_ STB_FRIENDLY_NAME_TYPE friendly_name_type,
    _in_ UBYTE * friendly_name_str, _in_ UBYTE hardware_id, _in_ SHORT display_format,
    _out_ STORAGE_UPNP_DEVICE_SETTINGS *upnp_settings);
static void UpdateCAStbChipIdStringToFriendlyName(_in_ UBYTE * friendly_name_str,
    _in_ SHORT display_format,
    _out_ STORAGE_UPNP_DEVICE_SETTINGS *upnp_settings);

#ifdef FEATURE_TIME_BASED_BLOCK
static void HandleTimeBasedBlockConfigChange(_in_ UBYTE block_mode);
static void HandleTimeBasedBlockConfigLogging(_in_ STORAGE_TIME_BASED_BLOCK_CONFIG *old_time_based_block_config,
                                                            _in_ STORAGE_TIME_BASED_BLOCK_CONFIG *new_time_based_block_config,
                                                            _in_ UBYTE block_mode);
#endif
static void getSubstringBounds(USHORT length, SHORT format, USHORT *start_index, USHORT *end_index);

static BOOLEAN IsSuperLNBModeActive(void);

/******************************************************************************/
/****************** APIs Exposed to Other Componenet START **********************/
/******************************************************************************/

#ifdef FEATURE_ANALYTICS_LOGGER
STATUS ENGAPIStorageSettingsRegisterDepModeHandler(_in_ StorageSettingsDepModeCallback callback)
{
    STATUS status = OK;

    EPGE_ENTRY_DBG(("ENGAPIStorageSettingsRegisterDepModeHandler"));

    f_ivp_logger_dep_mode_callback = callback;

    EPGE_EXIT_DBG(("ENGAPIStorageSettingsRegisterDepModeHandler"));
    return (status);
}

#endif /* FEATURE_ANALYTICS_LOGGER */

/* Gets the setup status of the EPG */
BOOLEAN ENGAPIStorageIsSetupDone(void)
{
    STATUS status = ERROR;
    BOOLEAN setup_done  = FALSE;

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_HEADER_INFO nv_hdr = {0};
#else
    NVRAM_VERSION   nv_hdr     = {0};
#endif

    EPGE_ENTRY_DBG(("ENGAPIStorageIsSetupDone "));
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    status =  STORAGE_API_GetNvHeaderInfo(&nv_hdr);
#else
    status =  STORAGE_API_GetVersion(&nv_hdr);
#endif

    if ((status == OK) && (nv_hdr.setup_done))
    {
        setup_done = TRUE;
    }

    EPGE_DBG(("ENGAPIStorageIsSetupDone setup_done[%d]", setup_done ));
    EPGE_EXIT_DBG(("ENGAPIStorageIsSetupDone "));
    return setup_done;
}

/* Sets the setup status of the EPG to completed mode */
STATUS ENGAPIStorageSetupDone(_in_ BOOLEAN update_setup)
{
    STATUS status  = ERROR;

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_HEADER_INFO nv_hdr = {0};
#else
    NVRAM_VERSION   nv_hdr = {0};
#endif

#ifdef FEATURE_HDSUPPORT
    BOOLEAN is_enable_hdmi_service = TRUE;
#endif
    EPGE_ENTRY_DBG(("ENGAPIStorageSetupDone "));

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    status =  STORAGE_API_GetNvHeaderInfo(&nv_hdr);
#else
    status =  STORAGE_API_GetVersion(&nv_hdr);
#endif

    EPGE_DBG((" STORAGE_API_GetVersion Version = %d , Status = %d update_setup =%d",
        nv_hdr.format_version, status, update_setup));
    if (status == OK)
    {
        nv_hdr.setup_done = (UBYTE) update_setup;

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
        status =  STORAGE_API_PutNvHeaderInfo(&nv_hdr);
#else
        status =  STORAGE_API_PutVersion(&nv_hdr);
#endif

#ifdef FEATURE_HDSUPPORT
        if (TRUE == update_setup)
        {
#ifdef FEATURE_HDMI_ENABLER
            is_enable_hdmi_service = VIDEOGUARD_IsEnableHDMIService();
#endif
            if (FALSE == is_enable_hdmi_service)
            {
                status = ENGAPIHIDEFSetEnable(HDMI_AV_PORT, FALSE);
            }
        }
#endif
    }
    /* Initialize CACallback on FTI setup completed for unicast mode and notify sdlm services about Mode*/
    if (update_setup == TRUE)
    {
#ifdef FEATURE_CMAF_2_0
        EPGE_DBG(("ENGAPIStorageSetupDone update SDLM Deployment Mode:: All modes"));
        SDLM_API_Update_Deployment_Mode(ENGAPIStorageGetDeploymentMode());
#endif
        if (ENGAPIStorageGetDeploymentMode() == DEPLOYMENT_MODE_UNICAST)
        {
            APICaDoCaCallBack(CA_CALLBACK_TYPE,0,NULL);
        }
    }

#ifdef ENABLE_CLOUD_SYNC
    if (update_setup == TRUE) {
        EPGE_DBG(("ENGAPIStorageSetupDone -> CLOUD_SYNC_NotifyFTIDone() "));
        CLOUD_SYNC_NotifyFTIDone();
    }
#endif /* ENABLE_CLOUD_SYNC */

    EPGE_DBG(("ENGAPIStorageSetupDone status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetupDone "));

    return status;
}

STATUS ENGAPIStorageGetNvramVersionInfo(_out_ NVRAM_HEADER_INFO *prev_nv_hdr,
    _out_ NVRAM_HEADER_INFO *current_nv_hdr)
{
    STATUS status = ERROR;

#ifndef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_VERSION current_nvram_version;
#endif

    if (!prev_nv_hdr || !current_nv_hdr)
        return status;

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    status =  STORAGE_API_GetNvHeaderInfo(current_nv_hdr);

    /*TODO: Please fill proper data */
    *prev_nv_hdr= *current_nv_hdr;
#else

    status =  STORAGE_API_GetVersion(&current_nvram_version);

    current_nv_hdr->format_version = current_nvram_version.format_version;
    current_nv_hdr->update_version = current_nvram_version.update_version;

    prev_nv_hdr->format_version = f_prev_nvram_version.format_version;
    prev_nv_hdr->update_version = f_prev_nvram_version.update_version;
#endif

    EPGE_DBG((" ENGAPIStorageGetNvramVersionInfo prev_fv[%d] prev_up[%d] "
        "curfp[%d] cur_up[%d] status = %d ", prev_nv_hdr->format_version,
        prev_nv_hdr->update_version, current_nv_hdr->format_version,
        current_nv_hdr->update_version, status));

    return status;
}

STATUS ENGAPIStorageResetSettingsAsync()
{
    STATUS status = ERROR;
    ULONG payload = E_NV_ALL_USER_SETTINGS;

    if(OK == APISendSelfEvent(AP_EV_MISC_FACTORY_RESET, &payload,
            sizeof(ULONG)))
        status = OK;
    return status;
}
/* Resets the settings based on the input nv items array */
STATUS ENGAPIStorageResetSettings(_in_ NVRAM_RESET_SETTINGS *reset_item_list)
{
    STATUS status = ERROR;

#ifdef FEATURE_AMS
        STATUS          ams_status = ERROR;
        AMS_DATA_BUCKET data       = {{0}};
#endif

    EPGE_ENTRY_DBG(("ENGAPIStorageResetSettings"));

    if (!reset_item_list)
    {
        EPGE_DBG(("ENGAPIStorageResetSettings input is NULL"));
        return ERROR;
    }

    status =  STORAGE_API_ResetSettings(reset_item_list);

#ifdef FEATURE_AMS
    if (status == OK && reset_item_list[0]. reset_item_id == E_NV_ALL_USER_SETTINGS)
    {
       data.ams_log_info.data_type = AMS_DATA_TYPE_CLEAR_NVRAM;
       data.ams_log_info.action_id = AMS_ACTION_ID_DELETED;
       ams_status = AMSDATA_MakePayloadAndLog(&data);
       EPGE_DBG(("ENGAPIStorageResetSettings: AMSDATA_MakePayloadAndLog:status[%d]",
                  ams_status));
    }
#endif

    /* Few nvram reset items are processed in storage module as they are
    appengine resposibility to handle it */
    InitialiseNvramItemsAfterStorageUtilReset();

    EPGE_EXIT_DBG(("ENGAPIStorageResetSettings"));
    return status;
}

/*  Gets list of Recovered Data from the Disaster Recovery list */
STATUS ENGAPIStorageGetDisasterRecoveryItemList(_out_ LONG* recovery_item ,_in_ USHORT length)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIStorageGetDisasterRecoveryItemList"));

    if (recovery_item != NULL)
    {
        status =  STORAGE_API_GetDisasterRecoveryItemList(recovery_item, length);
    }

    EPGE_EXIT_DBG(("ENGAPIStorageGetDisasterRecoveryItemList status[%d]", status));
    return status;
}

/*  Gets the saved startup entry point index    */
STATUS ENGAPIStorageGetStartupEntryPointIndex (
    _in_ USHORT* entry_point_index, _in_ ULONG front_end_type)
{
    STATUS status = ERROR;
    NVRAM_GENERAL_SETTINGS nvram_data = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageGetStartupEntryPointIndex "));

    if (!entry_point_index)
    {
        EPGE_DBG(("ENGAPIStorageGetStartupEntryPointIndex index is NULL"));
        return ERROR;
    }

#if (defined FEATURE_HYBRID_SERVICE_LIST || defined FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST)
    if (front_end_type == IP_FRONTEND)
    {
        /*Current box type is hybrid (IP & SAT) and entry point index is query for IP_FRONTEND*/
        *entry_point_index = 0;
        status = OK;
    }
    else
#endif /*FEATURE_HYBRID_SERVICE_LIST*/
    {
        status =  STORAGE_API_GetGeneralSettings(&nvram_data);
        if (status == OK)
        {
            *entry_point_index = nvram_data.startup_entry_point_index;
        }
        else
        {
            status = PERSISTENTSTORE_DATA_NOT_AVAILABLE;
            EPGE_ERROR_DBG((" STORAGE_API_GetGeneralSettings: NVRAM read failed"));
        }
    }

    EPGE_DBG(("ENGAPIStorageGetStartupEntryPointIndex: status = [%d] ", status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetStartupEntryPointIndex "));
    return status;
}

/*  Sets the startup entry point index  */
STATUS ENGAPIStorageSetStartupEntryPointIndex(
    _in_ USHORT entry_point_index, _in_ ULONG front_end_type)
{
    STATUS status = ERROR;
    NVRAM_GENERAL_SETTINGS nvram_data = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageSetStartupEntryPointIndex "));
    status =  STORAGE_API_GetGeneralSettings(&nvram_data);
    if (status == OK)
    {
        nvram_data.startup_entry_point_index = entry_point_index;
        status =  STORAGE_API_PutGeneralSettings (&nvram_data);
    }
    if (status != OK)
    {
        EPGE_ERROR_DBG((" ENTRY POINT INDEX NOT SET"));
        status = ERROR;
    }

    EPGE_DBG(("ENGAPIStorageSetStartupEntryPointIndex status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetStartupEntryPointIndex "));

    return status;
}

/*  Get the Locale Control from NVRAM   */
STATUS ENGAPIStorageGetLocaleControl (_out_ PERSISTENT_LOCALE_CONTROL* localeControl)
{
    STATUS status = ERROR;
    NVRAM_GENERAL_SETTINGS  nvramData   = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageGetLocaleControl "));
    if (localeControl != NULL)
    {
        status =  STORAGE_API_GetGeneralSettings(&nvramData);
        if (status == OK)
        {
            localeControl->regionID         =   nvramData.region_id;
            localeControl->timeZoneOffset   =   nvramData.local_time_offset;
            if (nvramData.box_language.lang != NULL)
            {
                memcpy (&localeControl->boxLanguage, nvramData.box_language.lang, sizeof(ISO639));
            }
        }
    }

    EPGE_DBG(("ENGAPIStorageGetLocaleControl status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetLocaleControl "));
    return status;
}

/*  Set the Locale Control to NVRAM */
STATUS ENGAPIStorageSetLocaleControl (_in_ PERSISTENT_LOCALE_CONTROL* localeControl)
{
    STATUS status = ERROR;
    NVRAM_GENERAL_SETTINGS  nvramData   = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageSetLocaleControl "));
    if (localeControl != NULL)
    {
        status =  STORAGE_API_GetGeneralSettings(&nvramData);
        if (status == OK)
        {
            if (nvramData.region_id != localeControl->regionID)
            {
                nvramData.region_id = localeControl->regionID;
                status = APIRegisterRegion(nvramData.region_id);
            }

            if (nvramData.local_time_offset != localeControl->timeZoneOffset)
            {
                nvramData.local_time_offset = localeControl->timeZoneOffset;
                APISetLocalTimeOffsetSeconds((LONG)(nvramData.local_time_offset) * SECONDS_PER_MINUTE);
            }

            if (&localeControl->boxLanguage != NULL)
            {
                memcpy (nvramData.box_language.lang, &localeControl->boxLanguage,
                        sizeof(ISO639));
            }
            status |=  STORAGE_API_PutGeneralSettings (&nvramData);
        }
    }

    EPGE_DBG(("ENGAPIStorageSetLocaleControl status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetLocaleControl "));
    return status;
}

/*  Gets the OSD Control from NVRAM     */
STATUS ENGAPIStorageGetOSDControl (_out_ PERSISTENT_OSD_CONTROL* osd_control)
{
    STATUS                  status      =   ERROR;
    NVRAM_GENERAL_SETTINGS  nvramData   =   {0};
    ISO639                  lang_ca     =   {{0}};
    NVRAM_CUSTOM_OSD_SETTINGS osd_settings = {0};
    STORAGE_EPG_PREF_LANG_SETTINGS epg_pref_lang_settings = {0};
#ifdef ENABLE_VWS_SUPPORT
    USHORT user_id = 0;
    USER active_user = {0};
    UPM_PROFILE_PREF prof_pref = {0};
#endif
    EPGE_ENTRY_DBG(("ENGAPIStorageGetOSDControl "));
    if (osd_control != NULL)
    {
        status =  STORAGE_API_GetGeneralSettings(&nvramData);
        if (status == OK)
        {
            /* Get channel banner time */
            osd_control->channelBannerTimeSecs      =   nvramData.banner_timeout;
            /* Get event remainder notification time */
            osd_control->eventReminderNotificationTimeSecs   =   nvramData.booked_program_alert_time;

#ifdef ENABLE_VWS_SUPPORT
            if( CLIENT_IsUserProfileEnabled() == TRUE )
            {
                status = ENGAPIStorageGetActiveUser(&user_id);
                if (status == OK)
                {
                    active_user.prof_pref = &prof_pref;
                    status = ENGAPIStorageGetUser(user_id, &active_user);
                    if (status == OK)
                    {
                        if(ENGAPIStorageIsValidUserProfileProperty(COMMIT_BANNER_DISPLAY_TIMEOUT_MASK) == TRUE)
                        {
                             /* Get channel banner time */
                             osd_control->channelBannerTimeSecs = prof_pref.banner_display_Timeout;
                        }

                        if(ENGAPIStorageIsValidUserProfileProperty(COMMIT_REMINDER_NOTIFICATION_TIME_MASK) == TRUE)
                        {
                          /* Get event remainder notification time */
                             osd_control->eventReminderNotificationTimeSecs = prof_pref.reminder_notification_time;
                        }
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("STORAGE_API_GetEPGPrefLangSettings failed to get active user"));
                        return ERROR;
                    }
                }
                else
                {
                    EPGE_ERROR_DBG(("STORAGE_API_GetEPGPrefLangSettings failed to get User ID of active user"));
                    return ERROR;
                }
            }
#endif

            /* Get the display language */
            if ( nvramData.box_language.lang != NULL)
            {
                memcpy (&osd_control->displayLanguage, nvramData.box_language.lang, sizeof(ISO639));
            }
            /*Set the CA language*/
            if (APICaLanguageGetCurrent((CA_ISO639*)&lang_ca) == GCA_OK)
            {
                memcpy (&osd_control->caLanguage, lang_ca.lang, sizeof(ISO639));
            }
        }

        if (OK == STORAGE_API_GetEPGPrefLangSettings(&epg_pref_lang_settings))
        {
            memcpy(osd_control->preferredDisplayLanguage, epg_pref_lang_settings.epg_pref_language, sizeof(osd_control->preferredDisplayLanguage));
        }
        else
        {
            EPGE_ERROR_DBG(("STORAGE_API_GetEPGPrefLangSettings failed"));
        }

        if (OK == STORAGE_API_GetCustomOSDSettings(&osd_settings))
        {
            osd_control->customOSDLanguage = osd_settings.lang;
        }
        if (STORAGE_API_GetSDOSDSafeArea(&(osd_control->osd_area)) != OK)
        {
            EPGE_ERROR_DBG(("STORAGE_API_GetSDOSDSafeArea failed"));
        }
        STORAGE_API_GetOnScreenLangEnable(&(osd_control->onScreenLanguages));
    }

    EPGE_DBG(("ENGAPIStorageGetOSDControl status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetOSDControl "));
    return status;
}

/*  Sets the OSD Control into NVRAM */
STATUS ENGAPIStorageSetOSDControl (_in_ PERSISTENT_OSD_CONTROL* osd_control)
{
    STATUS status = ERROR;
    NVRAM_GENERAL_SETTINGS nvramData = {0};
    NVRAM_CUSTOM_OSD_SETTINGS osd_settings = {0};
#ifdef FEATURE_AMS
    NVRAM_GENERAL_SETTINGS prev_nvram_data = {0};
    NVRAM_CUSTOM_OSD_SETTINGS prev_osd_settings = {0};
#endif
    STORAGE_EPG_PREF_LANG_SETTINGS epg_pref_lang_settings = { 0 };
#ifdef ENABLE_VWS_SUPPORT
    USHORT user_id = 0;
    USER active_user = {0};
    UPM_PROFILE_PREF prof_pref = {0};
    active_user.prof_pref = &prof_pref;
#endif


    EPGE_ENTRY_DBG(("ENGAPIStorageSetOSDControl"));

    if (osd_control != NULL)
    {
        /* Masking mechanism implemented to remove the redundant NVRAM/CORE calls */
        if ((COMMIT_CHANNEL_BANNER_TIME_MASK & osd_control->commitMask) ||
            (COMMIT_DISPLAY_LANGUAGE_MASK & osd_control->commitMask) ||
            (COMMIT_EVENT_REMINDER_NOTIFICATION_TIME_MASK & osd_control->commitMask))
        {
            status =  STORAGE_API_GetGeneralSettings(&nvramData);

#ifdef FEATURE_AMS
            prev_nvram_data = nvramData;
#endif

            if (status == OK)
            {
                if ( COMMIT_CHANNEL_BANNER_TIME_MASK & osd_control->commitMask)
                {
#ifdef ENABLE_VWS_SUPPORT
                    if( CLIENT_IsUserProfileEnabled() == TRUE && ( ENGAPIStorageIsValidUserProfileProperty(COMMIT_BANNER_DISPLAY_TIMEOUT_MASK) == TRUE ) )
                    {

                        status = ENGAPIStorageGetActiveUser(&user_id);
                        if (status == OK)
                        {
                            prof_pref.banner_display_Timeout = osd_control->channelBannerTimeSecs;
                            active_user.commit_mask = COMMIT_BANNER_DISPLAY_TIMEOUT_MASK;
                        }
                        else
                        {
                            EPGE_ERROR_DBG(("ENGAPIStorageSetOSDControl failed to get User ID of active user"));
                            return ERROR;
                        }

                    }
#endif
                    nvramData.banner_timeout = osd_control->channelBannerTimeSecs;

                }
                if ( COMMIT_EVENT_REMINDER_NOTIFICATION_TIME_MASK & osd_control->commitMask)
                {
                    if (OK == XTVCONTROL_SetEventReminderNotificationTime(
                        osd_control->eventReminderNotificationTimeSecs))
                    {
#ifdef ENABLE_VWS_SUPPORT
                        if( CLIENT_IsUserProfileEnabled() == TRUE && ( ENGAPIStorageIsValidUserProfileProperty(COMMIT_REMINDER_NOTIFICATION_TIME_MASK) == TRUE ))
                        {

                            status = ENGAPIStorageGetActiveUser(&user_id);
                            if (status == OK)
                            {
                                prof_pref.reminder_notification_time = osd_control->eventReminderNotificationTimeSecs;
                                active_user.commit_mask = COMMIT_REMINDER_NOTIFICATION_TIME_MASK;
                            }
                            else
                            {
                                EPGE_ERROR_DBG(("ENGAPIStorageSetOSDControl failed to get User ID of active user"));
                                return ERROR;
                            }

                        }
#endif
                        nvramData.booked_program_alert_time = osd_control->eventReminderNotificationTimeSecs;

                    }
                }

                if ( COMMIT_DISPLAY_LANGUAGE_MASK & osd_control->commitMask)
                {
                    SetBoxLanguage(osd_control->displayLanguage);

                    nvramData.box_language.lang[0] = osd_control->displayLanguage.lang[0];
                    nvramData.box_language.lang[1] = osd_control->displayLanguage.lang[1];
                    nvramData.box_language.lang[2] = osd_control->displayLanguage.lang[2];
                }

#ifdef ENABLE_VWS_SUPPORT
                if( CLIENT_IsUserProfileEnabled() == TRUE && ( (ENGAPIStorageIsValidUserProfileProperty(COMMIT_BANNER_DISPLAY_TIMEOUT_MASK) == TRUE) ||
                        (ENGAPIStorageIsValidUserProfileProperty(COMMIT_REMINDER_NOTIFICATION_TIME_MASK) == TRUE) ))
                {
                    if (active_user.commit_mask & (COMMIT_BANNER_DISPLAY_TIMEOUT_MASK | COMMIT_REMINDER_NOTIFICATION_TIME_MASK))
                    {
                        status |= SetUserProfileSetting(user_id, &active_user);
                    }
                }
#endif
                status = STORAGE_API_PutGeneralSettings(&nvramData);

#ifdef FEATURE_AMS
                if (status == OK)
                {
                    LogOSDControlChange(AMS_ACTION_ID_CHANGED, &prev_nvram_data, osd_control);
                }
#endif
            }
        }

        if (COMMIT_CA_LANGUAGE_MASK & osd_control->commitMask)
        {
            status = SetCALanguage(osd_control->caLanguage);
        }

        if (COMMIT_PREFERRED_DISPLAY_LANGUAGE_MASK & osd_control->commitMask)
        {
            memcpy(epg_pref_lang_settings.epg_pref_language,osd_control->preferredDisplayLanguage, sizeof(epg_pref_lang_settings));
            status = STORAGE_API_PutEPGPrefLangSettings(&epg_pref_lang_settings);
        }

        if (COMMIT_CUSTOM_OSD_LANGUAGE_MASK & osd_control->commitMask)
        {
            if (OK == STORAGE_API_GetCustomOSDSettings(&osd_settings))
            {
#ifdef FEATURE_AMS
                prev_osd_settings = osd_settings;
#endif
                osd_settings.lang = osd_control->customOSDLanguage;
                status = STORAGE_API_PutCustomOSDSettings(&osd_settings);
#ifdef FEATURE_AMS
                if (status == OK)
                {
                    LogCustomOSDLanguageChange(AMS_ACTION_ID_CHANGED, &prev_osd_settings, osd_control);
                }
#endif
            }
        }
        if (COMMIT_SD_OSD_SAFE_AREA_MASK & osd_control->commitMask)
        {
            status = SetSDOSDSafeArea(&(osd_control->osd_area));
        }
    }

    EPGE_DBG(("ENGAPIStorageSetOSDControl status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetOSDControl "));

    return status;
}

/* Get Network ID from NVRAM */
STATUS ENGAPIStorageGetNetworkId(_out_ USHORT *broadcaster_network_id)
{
    STATUS                  status      =   ERROR;
    NVRAM_GENERAL_SETTINGS  nvram_data  =   {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageGetNetworkId"));

    if (broadcaster_network_id != NULL)
    {
        status =  STORAGE_API_GetGeneralSettings(&nvram_data);
        if (status == OK)
        {
            *broadcaster_network_id = nvram_data.broadcaster_network_id;
        }
        else
        {
            *broadcaster_network_id = CLIENT_GetPrimaryBroadcasterNetworkId();
            status = OK;
        }
    }
    EPGE_DBG((" ENGAPIStorageGetNetworkId  broadcaster_network_id = %d, status = %d",
        *broadcaster_network_id,status));

    EPGE_EXIT_DBG(("ENGAPIStorageGetNetworkId"));
    return status;
}

/* Set Network ID to NVRAM */
STATUS ENGAPIStorageSetNetworkId(_in_ USHORT broadcaster_network_id)
{
    STATUS                  status      =   ERROR;
#ifdef FEATURE_UNIFIED_PROFILE_SUPPORT
    USHORT installation_mode = INVALID_MODE;
#endif
    EPGE_ENTRY_DBG(("ENGAPIStorageSetNetworkId"));

#ifdef FEATURE_UNIFIED_PROFILE_SUPPORT
    status = APIGetInstallationMode(&installation_mode);
    if((OK == status) && (INVALID_MODE != installation_mode))
    {
#endif
    status = APISetNetworkId(broadcaster_network_id);
    if (status == OK)
    {
       status = STORAGE_SetBroadcasterNetworkID(broadcaster_network_id);
    }
#ifdef FEATURE_UNIFIED_PROFILE_SUPPORT
    }
#endif
    EPGE_DBG((" ENGAPIStorageSetNetworkId status = %d",status));

    EPGE_EXIT_DBG(("ENGAPIStorageSetNetworkId"));
    return status;
}

/* Get the ServiceListMode from NVRAM */
STATUS
    ENGAPIStorageGetServiceListMode(_out_ UBYTE *service_list_mode)
    {
        STATUS status = ERROR;
        NVRAM_GENERAL_SETTINGS nvram_data = {0};

        EPGE_ENTRY_DBG(("ENGAPIStorageGetServiceListMode"));
        if (service_list_mode != NULL)
        {
        status =  STORAGE_API_GetGeneralSettings(&nvram_data);
            if (status == OK)
            {
                *service_list_mode = nvram_data.svc_list_mode;
            }
            EPGE_DBG(("ENGAPIPersistentStoreGetServiceListMode : ServiceListMode = %d ",*service_list_mode));
        }

        EPGE_DBG(("ENGAPIStorageGetServiceListMode : status = %d",status));
        EPGE_EXIT_DBG(("ENGAPIStorageGetServiceListMode"));
        return status;
    }

/* Set ServiceListMode to NVRAM */
STATUS
    ENGAPIStorageSetServiceListMode(_in_ UBYTE service_list_mode)
    {
        STATUS status = ERROR;
        NVRAM_GENERAL_SETTINGS nvram_data = {0};

        EPGE_ENTRY_DBG(("ENGAPIStorageSetServiceListMode"));

    status =  STORAGE_API_GetGeneralSettings (&nvram_data);
        if (status == OK)
        {
            nvram_data.svc_list_mode = service_list_mode;
        status =  STORAGE_API_PutGeneralSettings(&nvram_data);
        }

        EPGE_DBG(("ENGAPIStorageSetServiceListMode : status = %d",status));
        EPGE_EXIT_DBG((" ENGAPIStorageSetServiceListMode"));
        return status;
    }


/*  Gets the VideoControl from NVRAM    */
STATUS ENGAPIStorageGetVideoControl(_out_ PERSISTENT_VIDEO_CONTROL* video_control)
{
    STATUS                  status      =   ERROR;
    NVRAM_GENERAL_SETTINGS  nvramData   =   {0};
    DEF_LINE_STD            line_standard   =   (DEF_LINE_STD)0;


    EPGE_ENTRY_DBG(("ENGAPIStorageGetVideoControl "));
    if (video_control != NULL)
    {
        /* Read the structure from Engines NVRAM */
        status =  STORAGE_API_GetGeneralSettings(&nvramData);
        video_control->autoTuneBookedProgram = (AUTO_TUNE_OPTION)nvramData.auto_tune_option;
        video_control->subtitleOnSameInputEnable = (BOOLEAN)nvramData.no_subtitles_on_same_audio;
        video_control->urgentMailEnable = nvramData.urgent_mail_on;
        video_control->tv_type = nvramData.tv_type;

        if (status == OK)
        {
            status = STORAGE_GetCompositeVideoOutput(&(video_control->compositeVideoChannelMode),
                                                &(video_control->compositeVideoChannelNumber));

            status |= STORAGE_SetCompositeVideoOutput(video_control->compositeVideoChannelMode,
                                                 video_control->compositeVideoChannelNumber);

            /* Only if the Get as well as the Set of Composite Video Output happens
                succesfully, the composite Video is supported else it is not */
            if (status == OK)
            {
                video_control->compositeVideoSupported  = TRUE;
            }
            else
            {
                video_control->compositeVideoSupported  = FALSE;
            }

            STORAGE_GetPreferenceLanguage(LANG_TYPE_SUBTITLE, PREF1_LANG,
                    &(video_control->subtitleLang[0]));
            STORAGE_GetPreferenceLanguage(LANG_TYPE_SUBTITLE, PREF2_LANG,
                    &(video_control->subtitleLang[1]));
            STORAGE_GetPreferenceLanguage(LANG_TYPE_SUBTITLE, PREF3_LANG,
                    &(video_control->subtitleLang[2]));
        }
        line_standard = CLIENT_DefaultLineStd();

        status = STORAGE_GetLineCompStd(&video_control->videoStandardType);
    }

    EPGE_DBG(("ENGAPIStorageGetVideoControl status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetVideoControl "));

    return status;
}

/* Sets the VideoControl to NVRAM */
STATUS ENGAPIStorageSetVideoControl(_in_ PERSISTENT_VIDEO_CONTROL* video_control)
{
    STATUS status = ERROR;
    DEF_LINE_STD line_standard = (DEF_LINE_STD)0;
    NVRAM_GENERAL_SETTINGS nvramData = {0};
#ifdef FEATURE_AMS
    PERSISTENT_VIDEO_CONTROL old_video_control = {{{{0}}}};
#endif

    EPGE_ENTRY_DBG(("ENGAPIStorageSetVideoControl "));
    if (video_control != NULL)
    {
        if (COMMIT_VIDEO_CONTROL_IN_GENERAL_SETTINGS_MASK & video_control->commitMask)
        {
            /* Read the structure from Engines NVRAM */
            status =  STORAGE_API_GetGeneralSettings(&nvramData);

            if ((status == OK) && (COMMIT_AUTO_TUNE_BOOKED_PROGRAM_MASK & video_control->commitMask))
            {
#ifdef FEATURE_AMS
                old_video_control.autoTuneBookedProgram = nvramData.auto_tune_option;
#endif
                nvramData.auto_tune_option = video_control->autoTuneBookedProgram;
            }

            if ((status == OK) && (COMMIT_SUBTITLE_ON_SAME_INPUT_ENABLE_MASK & video_control->commitMask))
            {
                nvramData.no_subtitles_on_same_audio = video_control->subtitleOnSameInputEnable;
            }

            if ((status == OK) && (COMMIT_URGENT_MAIL_ENABLE_MASK & video_control->commitMask))
            {
                nvramData.urgent_mail_on = video_control->urgentMailEnable;
            }

            if ((status == OK) && (COMMIT_TV_TYPE_MASK & video_control->commitMask))
            {
#ifdef FEATURE_AMS
                old_video_control.tv_type = nvramData.tv_type;
#endif
                nvramData.tv_type = video_control->tv_type;
            }

            status =  STORAGE_API_PutGeneralSettings(&nvramData);
         }

#ifdef FEATURE_AMS
    if (status == OK)
    {
        LogVideoSettingChange(&old_video_control, video_control);
    }
#endif

         if (COMMIT_SUBTITLE_LANG_MASK & video_control->commitMask)
         {
            STORAGE_SetPreferenceLanguage(LANG_TYPE_SUBTITLE, PREF1_LANG,
                    &(video_control->subtitleLang[0]));
            STORAGE_SetPreferenceLanguage(LANG_TYPE_SUBTITLE, PREF2_LANG,
                    &(video_control->subtitleLang[1]));
            STORAGE_SetPreferenceLanguage(LANG_TYPE_SUBTITLE, PREF3_LANG,
                    &(video_control->subtitleLang[2]));
            status = OK;
         }

         if (COMMIT_VIDEO_STANDARD_TYPE_MASK & video_control->commitMask)
         {
            line_standard = CLIENT_DefaultLineStd();

            status = STORAGE_SetLineCompStd(video_control->videoStandardType, line_standard);
         }

        if ((COMMIT_COMPOSITE_VIDEO_CHANNEL_MODE_MASK & video_control->commitMask) ||
            (COMMIT_COMPOSITE_VIDEO_CHANNEL_NUMBER_MASK & video_control->commitMask))
        {
             if (video_control->compositeVideoSupported == TRUE)
             {
                status = STORAGE_SetCompositeVideoOutput(video_control->compositeVideoChannelMode,
                                           video_control->compositeVideoChannelNumber);
             }
        }
    }
    EPGE_DBG(("ENGAPIStorageSetVideoControl status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetVideoControl "));

    return status;
}

STATUS ENGAPIStorageGetVideoOutputGroupSettings(_in_ VIDEO_OUTPUT_TYPE video_output_type,
    _out_ PERSISTENT_VIDEO_OUTPUT_GROUP_SETTINGS *pvideo_output_group_settings)
{
    NVRAM_GENERAL_SETTINGS  nvramData   =   {0};
#ifdef FEATURE_HDSUPPORT
    NVRAM_HD_SETTINGS   nvram_hd_settings   = {0};
#endif
    DisplayFormatType disp_format_type;
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIStorageGetVideoOutputGroupSettings "));

    if (pvideo_output_group_settings != NULL)
    {
        switch(video_output_type)
        {
        case STANDARD_DEFINITION:
            status =  STORAGE_API_GetGeneralSettings(&nvramData);
            if (status == OK)
            {
                pvideo_output_group_settings->aspect_ratio = (nvramData.display_type >> ASPECT_RATIO_SHIFT);

                if ((nvramData.display_type & DISPLAY_FORMAT_MASK) < DISPLAY_MODE_LAST_VALUE )
                {
                    status = SYSTEM_MapDisplayModeTypeToDisplayFormatType((DisplayModeType)(nvramData.display_type & DISPLAY_FORMAT_MASK)
                        ,&disp_format_type);
                }
                else
                {
                    disp_format_type = (DisplayFormatType)(nvramData.display_type & DISPLAY_FORMAT_MASK);
                }

                if (status == OK)
                {
                    pvideo_output_group_settings->display_format = disp_format_type;
                }
                else
                {
                    EPGE_ERROR_DBG(("ENGAPIStorageGetVideoOutputGroupSettings: SYSTEM_MapDisplayModeTypeToDisplayFormatType failed status = %u", status));
                }

            }
            else
            {
                EPGE_ERROR_DBG(("ENGAPIStorageGetVideoOutputGroupSettings:  STORAGE_API_GetGeneralSettings failed status = %u", status));
            }

            break;

            case HIGH_DEFINITION:
                #ifdef FEATURE_HDSUPPORT
            status =  STORAGE_API_GetHDSettings(&nvram_hd_settings);
                if (status == OK)
                {
                    pvideo_output_group_settings->aspect_ratio = nvram_hd_settings.aspect_ratio;

                    if (nvram_hd_settings.display_format < DISPLAY_MODE_LAST_VALUE )
                    {
                        status = SYSTEM_MapDisplayModeTypeToDisplayFormatType((DisplayModeType)(nvram_hd_settings.display_format)
                            ,&disp_format_type);

                    }
                    else
                    {
                        disp_format_type = (DisplayFormatType)nvram_hd_settings.display_format;
                    }

                    if (status == OK)
                    {
                        pvideo_output_group_settings->display_format = disp_format_type;
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("ENGAPIStorageGetVideoOutputGroupSettings: SYSTEM_MapDisplayModeTypeToDisplayFormatType failed status = %u", status));
                    }

                }
                #else
                     status = ERROR;
                    EPGE_ERROR_DBG(("ENGAPIStorageGetVideoOutputGroupSettings: HIGH_DEFINITION video_output_type not supported"));
                #endif

            break;

            default:
                 status = ERROR;
                EPGE_ERROR_DBG(("ENGAPIStorageGetVideoOutputGroupSettings: invalid video_output_type"));
            break;
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIStorageGetVideoOutputGroupSettings: pvideo_output_group_settings is NULL"));
    }

    EPGE_EXIT_DBG(("ENGAPIStorageGetVideoOutputGroupSettings: Return Status = %u",status));
    return status;
}

STATUS ENGAPIStorageSetVideoOutputGroupSettings(_in_ VIDEO_OUTPUT_TYPE video_output_type,
    _in_ PERSISTENT_VIDEO_OUTPUT_GROUP_SETTINGS video_output_group_settings)
{
    NVRAM_GENERAL_SETTINGS  nvramData   =   {0};
#ifdef FEATURE_HDSUPPORT
    NVRAM_HD_SETTINGS   nvram_hd_settings   = {0};
#endif
    STATUS status = ERROR;
#ifdef FEATURE_AMS
    PERSISTENT_VIDEO_CONTROL old_data = {{{{0}}}};
    PERSISTENT_VIDEO_CONTROL new_data = {{{{0}}}};
#endif

    EPGE_ENTRY_DBG(("ENGAPIStorageSetVideoOutputGroupSettings "));

    switch(video_output_type)
    {
    case STANDARD_DEFINITION:
        status =  STORAGE_API_GetGeneralSettings(&nvramData);
        if (status == OK)
        {
#ifdef FEATURE_AMS
            old_data.displayModeType = nvramData.display_type;
            old_data.tvAspectRatio = (nvramData.display_type & (~DISPLAY_FORMAT_MASK)) >> ASPECT_RATIO_SHIFT;
            new_data.displayModeType = video_output_group_settings.display_format;
            new_data.tvAspectRatio = (video_output_group_settings.aspect_ratio & 0x03);
            new_data.commitMask = COMMIT_DISPLAY_MODE_TYPE_MASK | COMMIT_TV_ASPECT_RATIO_MASK;
#endif
            nvramData.display_type = 0;
            /* video_output_group_settings.aspect_ratio & 0x03 , since aspect ratio occupies 2 bits , we need to extract only 2 bits*/
            nvramData.display_type |= ((video_output_group_settings.aspect_ratio & 0x03) << ASPECT_RATIO_SHIFT);
            nvramData.display_type |= (video_output_group_settings.display_format & DISPLAY_FORMAT_MASK);
            status =  STORAGE_API_PutGeneralSettings(&nvramData);
            if (status != OK)
            {
                EPGE_ERROR_DBG(("ENGAPIStorageSetVideoOutputGroupSettings:  STORAGE_API_PutGeneralSettings failed status = %u", status));
            }

        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIStorageSetVideoOutputGroupSettings:  STORAGE_API_GetGeneralSettings failed status = %u", status));
        }

    break;

    case HIGH_DEFINITION:
        #ifdef FEATURE_HDSUPPORT
        status =  STORAGE_API_GetHDSettings(&nvram_hd_settings);
        if (status == OK)
        {
#ifdef FEATURE_AMS
            old_data.displayModeType = nvram_hd_settings.display_format;
            old_data.tvAspectRatio = nvram_hd_settings.aspect_ratio;
            new_data.displayModeType = video_output_group_settings.display_format;
            new_data.tvAspectRatio = video_output_group_settings.aspect_ratio;
            new_data.commitMask = COMMIT_DISPLAY_MODE_TYPE_MASK | COMMIT_TV_ASPECT_RATIO_MASK;
#endif
            nvram_hd_settings.aspect_ratio = (UBYTE)video_output_group_settings.aspect_ratio;
            nvram_hd_settings.display_format = (UBYTE)video_output_group_settings.display_format;
            status =  STORAGE_API_PutHDSettings(&nvram_hd_settings);
            if (status != OK)
            {
                EPGE_ERROR_DBG(("ENGAPIStorageSetVideoOutputGroupSettings:  STORAGE_API_PutHDSettings failed status = %u", status));
            }

        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIStorageSetVideoOutputGroupSettings:  STORAGE_API_GetHDSettings failed status = %u", status));
        }
        #else
            status = ERROR;
            EPGE_ERROR_DBG(("ENGAPIStorageSetVideoOutputGroupSettings: HIGH_DEFINITION video_output_type not supported"));
        #endif
    break;

    default:
         status = ERROR;
        EPGE_ERROR_DBG(("ENGAPIStorageSetVideoOutputGroupSettings: invalid video_output_type"));
    break;
    }

#ifdef FEATURE_AMS
    if (status == OK)
    {
        LogVideoSettingChange(&old_data, &new_data);
    }
#endif

    EPGE_EXIT_DBG(("ENGAPIStorageSetVideoOutputGroupSettings: Return Status = %u",status));
    return status;
}

/*  Gets the videoGuardControl object from NVRAM    */
STATUS ENGAPIStorageGetVideoGuardControl (_out_ PERSISTENT_VIDEOGUARD_CONTROL* video_guard_control)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIStorageGetVideoGuardControl "));
    if (video_guard_control != NULL)
    {
        status &= STORAGE_GetSpendingLimit(&(video_guard_control->spendingLimit[INDIVIDUAL]),INDIVIDUAL,NULL,0);

        status &= STORAGE_GetSpendingLimit(&(video_guard_control->spendingLimit[CUMULATIVE]),CUMULATIVE,NULL,0);

        status &= STORAGE_GetParentalRating (CA_SUPER_USER_ID,(UBYTE*) &(video_guard_control->parentalRating));

        status &= STORAGE_GetPasswordStatus((UBYTE*)&(video_guard_control->passwordStatus));

#ifdef FEATURE_TIME_BASED_BLOCK
        status &= ENGAPIStorageGetTimeBasedBlockConfig(&(video_guard_control->time_based_block_config),TIME_BASED_BLOCKED_MODE_MASTER_LOCK);
#endif
    }

    EPGE_DBG(("ENGAPIStorageGetVideoGuardControl status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetVideoGuardControl "));
    return status;
}

/*  Sets the videoGuardControl object to NVRAM  */
STATUS ENGAPIStorageSetVideoGuardControl(_in_ PERSISTENT_VIDEOGUARD_CONTROL* video_guard_control)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIStorageSetVideoGuardControl"));

    if (video_guard_control != NULL)
    {
        status = OK;
        if (COMMIT_SPENDING_LIMIT_MASK & video_guard_control->commitMask)
        {
            status &= STORAGE_SetSpendingLimit(&(video_guard_control->spendingLimit[INDIVIDUAL]),INDIVIDUAL,NULL,0);
        }

        if (COMMIT_CUMULATIVE_SPENDING_LIMIT_MASK & video_guard_control->commitMask)
        {
            status &= STORAGE_SetSpendingLimit(&(video_guard_control->spendingLimit[CUMULATIVE]),CUMULATIVE,NULL,0);
        }

        if (COMMIT_PARENTAL_RATING_MASK & video_guard_control->commitMask)
        {
            status &= STORAGE_SetParentalRating (CA_SUPER_USER_ID, (UBYTE) video_guard_control->parentalRating);

            if (status == OK)
            {
                /*  Enable restrictions only if parental rating is changed */
                status = VIDEOGUARD_HandleParentalRatingChange(video_guard_control->parentalRating);
            }
        }

        if (COMMIT_PASSWORD_STATUS_MASK & video_guard_control->commitMask)
        {
            status &= STORAGE_SetPasswordStatus((UBYTE) video_guard_control->passwordStatus);
        }

#ifdef FEATURE_TIME_BASED_BLOCK
        if (COMMIT_TIME_BASED_BLOCK_MASK & video_guard_control->commitMask)
        {
           status &= ENGAPIStorageSetTimeBasedBlockConfig(&video_guard_control->time_based_block_config,TIME_BASED_BLOCKED_MODE_MASTER_LOCK);
        }
#endif
    }

    EPGE_DBG(("ENGAPIStorageSetVideoGuardControl status[%d] ", status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetVideoGuardControl "));
    return status;
}

/*  Gets the LNBModeType from NVRAM */
STATUS ENGAPIStorageGetLNBMode(_out_ UBYTE* lnb_mode)
{
    STATUS status = ERROR;
    NVRAM_GENERAL_SETTINGS nvramData = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageGetLNBMode"));

    if (lnb_mode != NULL)
    {
        status =  STORAGE_API_GetGeneralSettings(&nvramData);
        if (status == OK)
        {
            *lnb_mode = nvramData.satcr_mode & 0X0F;
            (*lnb_mode)++; /* LNB mode saved in NVRAM will be a value decremented by 1 */
        }
    }
    EPGE_DBG(("ENGAPIStorageGetLNBMode lnb_mode[%02x]", *lnb_mode));

    EPGE_DBG(("ENGAPIStorageGetLNBMode status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetLNBMode "));
    return status;
}

/*  Sets the LNBModeType into NVRAM */
STATUS ENGAPIStorageSetLNBMode(_in_ UBYTE lnb_mode)
{
    STATUS status = ERROR;
    NVRAM_GENERAL_SETTINGS nvramData = {0};
    UBYTE device_id = 0;
    UBYTE satcr_index = 0;
    BOOLEAN is_satcr = FALSE;
    TABLE_TYPE_PID table_typepid = {0};
    USHORT pid_index = 0;
    NVRAM_RESET_SETTINGS nvram_settings[E_NV_MAX_ITEM] = {{0}};
    BOOLEAN is_same = FALSE;
    UBYTE curr_mode;
    UBYTE new_lnb_mode = 0;
    UBYTE prev_lnb_mode = 0;
    USHORT nit_pid = 0;

    EPGE_ENTRY_DBG(("ENGAPIStorageSetLNBMode"));

    status =  STORAGE_API_GetGeneralSettings(&nvramData);

    if ((status == OK) && (ENGAPIStorageGetDeviceAndSATCRIdFromLNBMode(lnb_mode,
                            &device_id, &satcr_index, &is_satcr) == OK))
    {
        curr_mode = nvramData.satcr_mode;

        if ((lnb_mode == SATCR_DEVICE_1) || (lnb_mode == SATCR_DEVICE_2))
        {
            APISetDiSEqCSwitchMode(SWITCH_MODE_SATCR);
            /* Upper nibble will be having the information of which satcr's
               user band frequencies are saved in NVRAM */
            nvramData.satcr_mode = ((satcr_index << 4) & BYTE_UPPER_NIBBLE) |
                                    (device_id & BYTE_LOWER_NIBBLE);
        }
#ifdef FEATURE_SWM_SUPPORT
        else if (lnb_mode == SWM)
        {
            APISetDiSEqCSwitchMode(SWITCH_MODE_FTM);
            nvramData.satcr_mode = (nvramData.satcr_mode & BYTE_UPPER_NIBBLE) |
                                    (device_id & BYTE_LOWER_NIBBLE);
        }
#endif /* FEATURE_SWM_SUPPORT */
        else if (lnb_mode == SUPER_SATCR_EN50607)
        {
            APISetDiSEqCSwitchMode(SWITCH_MODE_EN50607);
            nvramData.satcr_mode = ((satcr_index << 4) & BYTE_UPPER_NIBBLE) |
                                    (device_id & BYTE_LOWER_NIBBLE);
        }
        else
        {
            if (nvramData.num_of_lnb_config > 1)
            {
                APISetDiSEqCSwitchMode(SWITCH_MODE_DISEQC);
            }
            else
            {
                APISetDiSEqCSwitchMode(SWITCH_MODE_NONE);
            }
            nvramData.satcr_mode = (nvramData.satcr_mode & BYTE_UPPER_NIBBLE) |
                                    (device_id & BYTE_LOWER_NIBBLE);
        }
        if(curr_mode == nvramData.satcr_mode)
        {
            is_same = TRUE;
        }
        status = STORAGE_API_PutGeneralSettings (&nvramData);
        if(OK == status)
        {
            new_lnb_mode = (nvramData.satcr_mode & BYTE_LOWER_NIBBLE) + 1;
            prev_lnb_mode = (curr_mode & BYTE_LOWER_NIBBLE) + 1;
            POST_AMS_LNB_TYPE_DATA(FALSE, FALSE, prev_lnb_mode, new_lnb_mode, 0, 0, 0, 0);

            if(is_same == FALSE && CLIENT_ResetTuningParamsOnLNBChange() == TRUE)
            {
                nvram_settings[0].reset_item_id = E_NV_ENTRY_POINT;
                nvram_settings[0].field_reset_mask = E_NV_ALL_FIELD_MASK;
                nvram_settings[1].reset_item_id = E_NV_GENERAL_SETTINGS;
                nvram_settings[1].field_reset_mask = E_NV_GS_ENTRY_POINT_FIELD_MASK;
                ENGAPIStorageResetSettings(nvram_settings);
            }

            InitLNBConfigSettings();

            if (TRUE == CLIENT_EnableChannelStackingLNBFSupport())
            {
                if ((SUPER_LNB_DEVICE == lnb_mode) && (TRUE == CLIENT_EnableNonStdTablePID()))
                {
                    for(pid_index = 0; pid_index < CLIENT_GetMaxTablePidInfo(); pid_index++)
                    {
                       status = CLIENT_GetTablePidData(pid_index, &table_typepid);
                       if(status == OK)
                       {
                           if ((NIT == table_typepid.table_type))
                           {
                                /*If DCSS NIT PID is persisted use that value*/
                                if (OK == ENGAPIStorageGetDCSSNITPID(&nit_pid))
                                {
                                    table_typepid.pid = nit_pid;
                                }
                                status = APISetTablePID(table_typepid.table_type, table_typepid.pid);
                                EPGE_DBG(("ENGAPIStorageSetLNBMode: APISetTablePID for : %d %d \n",table_typepid.table_type,table_typepid.pid));
                                break;
                            }
                        }
                    }
                }
                else
                {
                    status = APISetTablePID(NIT, PID_NIT);
                }
            }
            else
            {
#ifdef FEATURE_DCSS_REPROGRAMMING
                if(SUPER_LNB_DEVICE == lnb_mode)
                {
                    status = DCSSReprogram_SetNITPIDForLastReprogStage();
                }
                else
                {
                    /*If the LNB is other than DCSS, then reset the NIT
                      PID to UNIVERSAL (0x10).*/
                    status = APISetTablePID(NIT, PID_NIT);
                }
#endif
            }
        }
    }
    EPGE_DBG(("ENGAPIStorageSetLNBMode status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetLNBMode "));
    return status;
}

/* Sets the satcr_ub_config_set into NVRAM */
STATUS ENGAPIStorageSetSatCrUBConfigSet(_in_ UBYTE satcr_ub_config_set)
{
    STATUS status = ERROR;
    STORAGE_SATCR_EXTENDED_SETTINGS nv_satcr_extended_settings = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageSetSatCrUBConfigSet"));

    status =  STORAGE_API_GetSatCRExtendedSettings(&nv_satcr_extended_settings);

    if((status == OK) && (nv_satcr_extended_settings.satcr_ub_config_set != satcr_ub_config_set))
    {
        /* satcr_ub_config_set stored to NVRAM */
        nv_satcr_extended_settings.satcr_ub_config_set = satcr_ub_config_set;
        status =  STORAGE_API_PutSATCRExtendedSettings(&nv_satcr_extended_settings);
        if(status == OK)
        {
            status = APISetSatCRUserBandConfigType(((ULONG)satcr_ub_config_set));
        }
    }
    EPGE_DBG(("ENGAPIStorageSetSatCrUBConfigSet status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetSatCrUBConfigSet "));

    return status;
}

/*  Gets the satcr_ub_config_set from NVRAM */

STATUS ENGAPIStorageGetSatCrUBConfigSet(_out_ UBYTE* satcr_ub_config_set)
{
    STATUS status = ERROR;
    STORAGE_SATCR_EXTENDED_SETTINGS nv_satcr_extended_settings = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageGetSatCrUBConfigSet"));

    if (satcr_ub_config_set != NULL)
    {
        status =  STORAGE_API_GetSatCRExtendedSettings(&nv_satcr_extended_settings);
        if (status == OK)
        {
            *satcr_ub_config_set= nv_satcr_extended_settings.satcr_ub_config_set;

        }
    }
    EPGE_DBG(("ENGAPIStorageGetSatCrUBConfigSet status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetSatCrUBConfigSet "));
    return status;
}

STATUS ENGAPIStorageGetSwitchModes(_out_ USHORT* switch_mode)
{
    STATUS status = ERROR;
    UBYTE nv_mode = 0;
    USHORT idx = 0;
    USHORT nw_idx = 0;
    UBYTE mode = 0;
    USHORT max_port = EPGE_NV_MAX_PORT;
    USHORT max_path = EPGE_NV_MAX_NETWORK_CONNECTION_PATH;
    STORAGE_NETWORK_CONNECTION_PATH nw_path[EPGE_NV_MAX_NETWORK_CONNECTION_PATH] ;

    EPGE_ENTRY_DBG(("ENGAPIStorageGetSwitchModes"));

    if (switch_mode != NULL)
    {
        if (max_path != 0)
        {
            memset(nw_path, 0, (sizeof(STORAGE_NETWORK_CONNECTION_PATH)*EPGE_NV_MAX_NETWORK_CONNECTION_PATH));
        }
        for(idx = 0; ((idx < max_port) && (idx < max_path)); idx++)
        {
            nw_idx = idx;
            status =  STORAGE_GetNetworkConnectionPath(&nw_path[nw_idx], idx);
            nv_mode = nw_path[nw_idx].port_info[idx].connection_type;

            EPGE_DBG(("ENGAPIStorageGetSwitchModes current nvram mode[%u]", nv_mode));
            if (status == OK)
            {
                mode = nv_mode & 0X0F;

                switch_mode[idx] = LNB_MODE(mode);
                EPGE_DBG(("ENGAPIStorageGetSwitchModes lnb_mode[%u], switch_mode[idx] = %u",mode, switch_mode[idx]));
            }
        }
    }
    EPGE_DBG(("ENGAPIStorageGetSwitchModes status[%d]", status));

    EPGE_EXIT_DBG(("ENGAPIStorageGetSwitchModes "));
    return status;
}

/*  Sets the LNBModeType into NVRAM */
STATUS ENGAPIStorageSetSwitchModes(_in_ USHORT *switch_mode)
{
    STATUS status = ERROR;
    UBYTE device_id = 0;
    UBYTE satcr_index = 0;
    BOOLEAN is_satcr = FALSE;
    UBYTE mode = 0;
    UBYTE nv_mode = 0;
    USHORT idx = 0;
    USHORT nw_idx = 0;
    USHORT max_port = EPGE_NV_MAX_PORT;
    USHORT max_path = EPGE_NV_MAX_NETWORK_CONNECTION_PATH;
    STORAGE_NETWORK_CONNECTION_PATH nw_path[EPGE_NV_MAX_NETWORK_CONNECTION_PATH];

    EPGE_ENTRY_DBG(("ENGAPIStorageSetSwitchModes"));
    EPGE_DBG(("ENGAPIStorageSetSwitchModes "));

    if(NULL != switch_mode)
    {
        if (max_path != 0)
        {
            memset(nw_path, 0, (sizeof(STORAGE_NETWORK_CONNECTION_PATH)*EPGE_NV_MAX_NETWORK_CONNECTION_PATH));
        }
        for(idx = 0; ((idx < max_port) && (idx < max_path)); idx++)
        {
            nw_idx = idx ;
            status =  STORAGE_GetNetworkConnectionPath(&nw_path[nw_idx], idx);

            nv_mode = nw_path[nw_idx].port_info[idx].connection_type;

            EPGE_DBG(("ENGAPIStorageSetSwitchModes current nvram mode = %u", nv_mode));

            if ((status == OK) && (ENGAPIStorageGetDeviceAndSATCRIdFromLNBMode(switch_mode[idx],
                                    &device_id, &satcr_index, &is_satcr) == OK))
            {
                if (is_satcr == TRUE)
                {
                    /* Upper nibble will be having the information of which satcr's
                    user band frequencies are saved in NVRAM */
                    mode = ((satcr_index << 4) & BYTE_UPPER_NIBBLE) |
                    (device_id & BYTE_LOWER_NIBBLE);
                    EPGE_DBG(("ENGAPIStorageSetSwitchModes SATCR mode = %u", mode));
                }
                else
                {
                    mode = (nv_mode & BYTE_UPPER_NIBBLE) |
                    (device_id & BYTE_LOWER_NIBBLE);

                    EPGE_DBG(("ENGAPIStorageSetSwitchModes NON SATCR mode = %u", mode));
                }
            }

            nw_path[nw_idx].port_info[idx].connection_type = mode;
            EPGE_DBG(("ENGAPIStorageSetSwitchModes %d connection_type = %u", idx, nw_path[idx].port_info[idx].connection_type));

            status =  STORAGE_SetNetworkConnectionPath(&nw_path[nw_idx], idx);
        }
    }

    EPGE_DBG(("ENGAPIStorageSetSwitchModes status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetSwitchModes "));

    return status;
}

STATUS ENGAPIStorageGetActiveNumOfLNBConfig(_out_ USHORT *num_of_lnb_config)
{
    STATUS status = ERROR;
    NVRAM_GENERAL_SETTINGS  nvram_general_settings = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageGetActiveNumOfLNBConfig"));
    status =  STORAGE_API_GetGeneralSettings(&nvram_general_settings);
    if (status == OK)
    {
        *num_of_lnb_config = nvram_general_settings.num_of_lnb_config;
    }

    EPGE_DBG(("ENGAPIStorageGetActiveNumOfLNBConfig status = %d, num = %d",
        status,nvram_general_settings.num_of_lnb_config));

    EPGE_EXIT_DBG(("ENGAPIStorageGetActiveNumOfLNBConfig "));
    return status;
}

STATUS ENGAPIStorageSetActiveNumOfLNBConfig(_in_ USHORT num_of_lnb_config)
{
    STATUS                  status                  = ERROR ;
    USHORT                  nvram_index                 = 0     ;
    USHORT              max_lnb_config      = EPGE_NV_MAX_LNB_CONFIG;
    NVRAM_GENERAL_SETTINGS  nvram_general_settings  = {0}   ;
    LNB_CONFIG_EX           lnb_config_extended = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageSetActiveNumOfLNBConfig"));

    /*why do they need to set the total lnb from api, can be configured from client.c*/
    if (num_of_lnb_config <= max_lnb_config)
    {
        status =  STORAGE_API_GetGeneralSettings(&nvram_general_settings);
        if (status == OK)
        {
            nvram_general_settings.num_of_lnb_config = (UBYTE)num_of_lnb_config;
            status =  STORAGE_API_PutGeneralSettings(&nvram_general_settings);
            lnb_config_extended.diseqc_port_mapped = DISEQC_MODE_NONE;
            for(nvram_index = num_of_lnb_config; nvram_index < max_lnb_config; nvram_index++)
            {
                status = APISetConfigLNBEx(nvram_index, lnb_config_extended);
                EPGE_DBG(("ENGAPIStorageSetActiveNumOfLNBConfig APISetConfigLNBEx status = %d ",status));
            }
        }

        if (!(nvram_general_settings.satcr_mode & BYTE_LOWER_NIBBLE))
        {
            if (num_of_lnb_config == 1)
            {
                APISetDiSEqCSwitchMode(SWITCH_MODE_NONE);
            }
            else
            {
                APISetDiSEqCSwitchMode(SWITCH_MODE_DISEQC);
            }
        }
    }

    EPGE_DBG(("ENGAPIStorageSetActiveNumOfLNBConfig status[%d]", status));

    EPGE_EXIT_DBG(("ENGAPIStorageSetActiveNumOfLNBConfig "));
    return status;
}

STATUS ENGAPIStorageGetODUReprogramInfo(_out_ STORAGE_ODU_REPROGRAM_INFO *odu_reprogram_info)
{
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("ENGAPIStorageGetODUReprogramInfo"));

    if(!odu_reprogram_info)
    {
        EPGE_DBG(("ENGAPIStorageGetODUReprogramInfo odu_reprogram_info value is invalid"));
    }
    else
    {
       status = STORAGE_API_GetODUReprogramInfo(odu_reprogram_info);
       if(status == ERROR)
       {
           EPGE_DBG(("ENGAPIStorageGetODUReprogramInfo STORAGE_API_GetODUReprogramInfo Failed"));
       }

    }
    EPGE_DBG(("ENGAPIStorageGetODUReprogramInfo status = %d, version = %d, lnb_type = %d",
            status,odu_reprogram_info->dcss_data_version, odu_reprogram_info->odu_vendor_type));

    EPGE_EXIT_DBG(("ENGAPIStorageGetODUReprogramInfo "));
    return status;
}

STATUS ENGAPIStorageSetODUReprogramInfo(_in_ STORAGE_ODU_REPROGRAM_INFO *odu_reprogram_info)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIStorageSetODUReprogramInfo"));

    if(!odu_reprogram_info)
    {
        EPGE_DBG(("ENGAPIStorageSetODUReprogramInfo odu_reprogram_info value is invalid"));
    }
    else
    {
       status = STORAGE_API_PutODUReprogramInfo(odu_reprogram_info);
       if(status == ERROR)
       {
           EPGE_DBG(("ENGAPIStorageSetODUReprogramInfo STORAGE_API_PutODUReprogramInfo Failed"));
        }
        else
        {
#ifdef FEATURE_DCSS_REPROGRAMMING
            DCSSReprogram_SetNITPIDForLastReprogStage();
#endif
        }
    }
    EPGE_DBG(("ENGAPIStorageSetODUReprogramInfo status = %d",status));

    EPGE_EXIT_DBG(("ENGAPIStorageSetODUReprogramInfo"));
    return status;

}

STATUS ENGAPIStorageGetActiveIRUnitProtocol(_out_ UBYTE *ir_unit)
{
    STATUS                  status                  = ERROR ;
    NVRAM_GENERAL_SETTINGS  nvram_general_settings  = {0}   ;

    EPGE_ENTRY_DBG(("ENGAPIStorageGetActiveIRUnitProtocol"));

    status =  STORAGE_API_GetGeneralSettings(&nvram_general_settings);
    if (status == OK)
    {
        *ir_unit = nvram_general_settings.active_ir_unit;
    }
    EPGE_DBG((" ENGAPIStorageGetActiveIRUnitProtocol status = %d ", status));

    EPGE_EXIT_DBG(("ENGAPIStorageGetActiveIRUnitProtocol"));
    return status;
}

STATUS ENGAPIStorageSetActiveIRUnitProtocol(_in_ UBYTE ir_unit)
{
    STATUS status = ERROR;
    NVRAM_GENERAL_SETTINGS nvram_general_settings = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageSetActiveIRUnitProtocol"));

    status =  STORAGE_API_GetGeneralSettings(&nvram_general_settings);
    if (status == OK)
    {
        nvram_general_settings.active_ir_unit = ir_unit;
        status = APISetActiveIRUnit (ir_unit);
        if ( status == OK)
        {
            status =  STORAGE_API_PutGeneralSettings(&nvram_general_settings);
        }
    }
    EPGE_DBG((" ENGAPIStorageSetActiveIRUnitProtocol status = %d ",status));

    EPGE_EXIT_DBG(("ENGAPIStorageSetActiveIRUnitProtocol"));
    return status;
}

STATUS ENGAPIStorageIsRemoteTVControlEnabled(_out_ BOOLEAN *remote_tv_control)
{
    STATUS status = ERROR;
    NVRAM_GENERAL_SETTINGS nvram_data = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageIsRemoteTVControlEnabled"));

    if (remote_tv_control != NULL)
    {
        status =  STORAGE_API_GetGeneralSettings(&nvram_data);
        if (status == OK)
        {
            *remote_tv_control = (BOOLEAN)nvram_data.remote_tv_enabled;
        }
    }
    EPGE_DBG((" ENGAPIStorageIsRemoteTVControlEnabled = %d,  status = %d",
        *remote_tv_control,status));

    EPGE_EXIT_DBG(("ENGAPIStorageIsRemoteTVControlEnabled"));
    return status;
}

/* Remote TV */
STATUS ENGAPIStorageEnableRemoteTVControl(_in_ BOOLEAN enabled)
{
    STATUS                  status              =  ERROR;
    NVRAM_GENERAL_SETTINGS  nvram_data          =   {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageEnableRemoteTVControl"));

    status =  STORAGE_API_GetGeneralSettings(&nvram_data);
    if (status == OK)
    {
        status = APIEnableIRReceiverPower(enabled);
        if (status == OK)
        {
            nvram_data.remote_tv_enabled = (UBYTE)enabled;
            status =  STORAGE_API_PutGeneralSettings(&nvram_data);
        }
    }
    EPGE_DBG((" ENGAPIStorageEnableRemoteTVControl status = %d", status));

    EPGE_EXIT_DBG(("ENGAPIStorageEnableRemoteTVControl"));
    return status;
}

STATUS ENGAPIStorageGetAudioRouting(_out_ UBYTE *routing_value)
{
    STATUS status = ERROR;
    AUDIO_ROUTING audio_routing = AUDIO_NORMAL;

    EPGE_ENTRY_DBG(("ENGAPIStorageGetAudioRouting"));

    if (routing_value != NULL)
    {
        status = APIGetAudioRouting(&audio_routing);
        if (status == OK)
        {
            *routing_value = (UBYTE)audio_routing;
        }
    }
    EPGE_DBG(("ENGAPIStorageGetAudioRouting status = %d", status));

    EPGE_EXIT_DBG(("ENGAPIStorageGetAudioRouting"));
    return status;
}

STATUS ENGAPIStorageSetAudioRouting(_in_ UBYTE routing_value)
{
    STATUS status = ERROR;
    NVRAM_GENERAL_SETTINGS nvram_general_settings  = {0};
#ifdef FEATURE_AMS
    STATUS ams_status = ERROR;
    PERSISTENT_AUDIO_CONTROL old_audio_control = {{{{0}}}};
    PERSISTENT_AUDIO_CONTROL new_audio_control = {{{{0}}}};
    AUDIO_ROUTING old_audio_routing = AUDIO_NORMAL;

    ams_status = APIGetAudioRouting(&old_audio_routing);
    old_audio_control.audioRouting = old_audio_routing;

#endif

    EPGE_ENTRY_DBG(("ENGAPIStorageSetAudioRouting"));

    status = APISetAudioRouting(routing_value);
    if ((status == OK)&&(CLIENT_GetDefaultAudioRouting() != 0xff))
    {
        status =  STORAGE_API_GetGeneralSettings(&nvram_general_settings);
        if (status == OK)
        {
            nvram_general_settings.audio_routing = routing_value;
            status =  STORAGE_API_PutGeneralSettings(&nvram_general_settings);
        }
    }
#ifdef FEATURE_AMS
    if (ams_status == OK)
    {
        new_audio_control.audioRouting = routing_value;
        old_audio_control.commitMask = COMMIT_AUDIO_ROUTING_MASK;
        LogSoundSettingChange(&old_audio_control, &new_audio_control);
    }

#endif

    EPGE_DBG(("ENGAPIStorageSetAudioRouting status = %d", status));

    EPGE_EXIT_DBG(("ENGAPIStorageSetAudioRouting"));
    return status;
}

/* Gets the active user */
STATUS ENGAPIStorageGetActiveUser (_out_ USHORT* userID)
{
    STATUS status = ERROR;
    NVRAM_ACTIVE_USER activeUser = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageGetActiveUser "));

    if (userID != NULL)
    {
        status =  STORAGE_API_GetActiveUser(&activeUser);
        if (status == OK)
        {
            *userID = activeUser.user_id;
        }
    }
    EPGE_DBG(("ENGAPIStorageGetActiveUser status[%d]", status));

    EPGE_EXIT_DBG(("ENGAPIStorageGetActiveUser "));
    return status;
}

/* Sets the active user */
STATUS ENGAPIStorageSetActiveUser (_in_ USHORT user_id)
{
    STATUS status = ERROR;
    USHORT size = 0;
    NVRAM_ACTIVE_USER active_user = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageSetActiveUser "));

    size = ENGAPIFavouritesMaxNumOfUsers();
    if (user_id < size)
    {
        active_user.user_id  =   user_id;
        status =  STORAGE_API_PutActiveUser(&active_user);
        if (status == OK)
        {
            PROFILE_UpdateSettings();

#ifdef FEATURE_AUTO_FAVOURITES
            AUTOFAVOURITES_HandleProfileChange(user_id);
#endif
        }
    }
    EPGE_DBG(("ENGAPIStorageSetActiveUser userID = %d, status[%d]", user_id, status));

    EPGE_EXIT_DBG(("ENGAPIStorageSetActiveUser "));
    return status;
}

/*  Gets the XTV Control from NVRAM/CORE */
STATUS ENGAPIStorageGetXTVControl(_out_ PERSISTENT_XTV_CONTROL *xtv_control)
{
    STATUS  status      =   ERROR;
    XSTATUS xstatus     =   XSTATUS_ERROR;
    LONG    lTempBuf    =   0;
    ULONG   ulTempBuf   =   0;
    USHORT  usTempBuf   =   0;
    XBOOL   ccEnabled   =   XFALSE;

    EPGE_ENTRY_DBG(("ENGAPIStorageGetXTVControl "));

    if (!xtv_control)
    {
        EPGE_ERROR_DBG(("ENGAPIStorageGetXTVControl: NULL Input Paramter."));
        EPGE_EXIT_DBG(("ENGAPIStorageGetXTVControl "));
        return status;
    }

    do
    {
        /*Get RB duration */
        xstatus = XTVCONTROL_GetReviewBufferDuration((XLONG*)&lTempBuf);
        if (xstatus != XSTATUS_OK)
        {
            break;
        }
        xtv_control->rbDuration = lTempBuf;

        /*Get RB defer start time   */
        xstatus = XTVCONTROL_GetRBRecordStartTime(&usTempBuf);
        if (xstatus != XSTATUS_OK)
        {
            break;
        }
        xtv_control->rbStartTime = usTempBuf;

        /*  Get CA_HOLE_SKIP_LENGTH - TODO*/
        /* Get LED_MODE */
        xstatus = XTVCONTROL_GetLEDMode((XLED_MODE*)&ulTempBuf);
        if (xstatus != XSTATUS_OK)
        {
            break;
        }
        xtv_control->ledMode = (USHORT)ulTempBuf;

        /*  Get default average bit rate   */
        xstatus = XTVCONTROL_GetDefaultAverageBitrate((XULONG *)&ulTempBuf);
        if (xstatus != XSTATUS_OK)
        {
            break;
        }
        xtv_control->pvrAvgBitRate = ulTempBuf;

        /*  Get closed caption enabled */
        xstatus = XTVCONTROL_GetClosedCaptionsState(&ccEnabled);
        if (xstatus != XSTATUS_OK)
        {
            break;
        }
        if (ccEnabled == TRUE)
        {
            xtv_control->pvrCcEnabled = 1;
        }
        else
        {
            xtv_control->pvrCcEnabled = 0;
        }

        /*  Get number of tuners  */
        xstatus = XTVCONTROL_GetNumTuners((XULONG *)&ulTempBuf);
        if (xstatus != XSTATUS_OK)
        {
            break;
        }
        xtv_control->numTuners = ulTempBuf;

        /*  Get allowed latency */
        xstatus = XTVCONTROL_GetAllowedLatency((XLONG*)&ulTempBuf);
        if (xstatus != XSTATUS_OK)
        {
            break;
        }
        xtv_control->pvrAllowedLatency = ulTempBuf;

        /*  Get start record guard time   */
        xstatus = XTVCONTROL_GetRecordGuardTime(START_EXTENSION,(XLONG*)&ulTempBuf);
        if (xstatus != XSTATUS_OK)
        {
            break;
        }
        xtv_control->pvrStartRecordGuardTime = ulTempBuf;

        /*  Get end record guard time   */
        xstatus = XTVCONTROL_GetRecordGuardTime(END_EXTENSION,(XLONG*)&ulTempBuf);
        if (xstatus != XSTATUS_OK)
        {
            break;
        }
        xtv_control->pvrEndRecordGuardTime = ulTempBuf;

        /*  Get subtitle languages   */
        xstatus = XTVCONTROL_GetFavSubtitleLanguage((ISO639*)&xtv_control->pvrSubtitleLangs,
            (USHORT*)&xtv_control->audioLangsLength);
        if (xstatus != XSTATUS_OK)
        {
            break;
        }

        /*  Get Audio languages   */
        xstatus = XTVCONTROL_GetFavAudioLanguage((ISO639*)&xtv_control->pvrAudioLangs,
            (USHORT*)&xtv_control->subtiltleLangsLength);
        if (xstatus != XSTATUS_OK)
        {
            break;
        }
    } while(FALSE);

    if (xstatus == XSTATUS_OK)
    {
        status = OK;
    }
    else
    {
        status = ERROR;
    }
    EPGE_DBG(("ENGAPIStorageGetXTVControl: status:%d", status));

    EPGE_EXIT_DBG(("ENGAPIStorageGetXTVControl "));
    return status;
}

/*  Sets the XTV Control with NVRAM/CORE */
STATUS ENGAPIStorageSetXTVControl(_in_ PERSISTENT_XTV_CONTROL *xtv_control)
{
    STATUS                      status      =   OK;
    XSTATUS                     xstatus     =   XSTATUS_OK;
    ULONG                       ulTempBuf   =   0;
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
    BOOLEAN                     rbUpdateNow =   FALSE;
    LONG                         fixed_rb_depth = 0;
    BOOLEAN                   update_rb_depth = TRUE;
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */
    NVRAM_XTV_GENERAL_SETTINGS  nvramData   =   {0};


    EPGE_EXIT_DBG(("ENGAPIStorageSetXTVControl "));

    if (!xtv_control)
    {
        EPGE_ERROR_DBG(("ENGAPIStorageSetXTVControl: NULL input parameter"));
        EPGE_EXIT_DBG(("ENGAPIStorageSetXTVControl "));
        return ERROR;
    }

    if ((COMMIT_RB_DURATION_MASK & xtv_control->commitMask) ||
        (COMMIT_PVR_START_RECORD_GUARD_TIME_MASK & xtv_control->commitMask) ||
        (COMMIT_RB_START_TIME_MASK & xtv_control->commitMask) ||
        (COMMIT_PVR_END_RECORD_GUARD_TIME_MASK & xtv_control->commitMask)||
        (COMMIT_PVR_ALLOWED_LATENCY_MASK & xtv_control->commitMask))
    {
        /* Read the structure from Engines NVRAM */
        status =  STORAGE_API_GetXtvGeneralSettings(&nvramData);

        if (status == OK)
        {
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
            /* Read the mask values and store them appropriately */
            if (COMMIT_RB_DURATION_MASK & xtv_control->commitMask)
            {
                if (OK == CLIENT_GetFixedRBDepth(&fixed_rb_depth))
                {
#ifdef FEATURE_USB_XTVLITE
                    if (TRUE == PLUGGABLEDEVICE_IsCurrentPVRDeviceFixedRB ( ))
                    {
                        update_rb_depth = FALSE;
                    }
#else
                    update_rb_depth = FALSE;
#endif
                }
                if (TRUE == update_rb_depth)
                {
                    xstatus = ENGAPIXTVReviewBufferGetRBUpdateMode(&rbUpdateNow);
                    xstatus |=  XTVCONTROL_SetReviewBufferDuration(xtv_control->rbDuration);
                }
                else
                {
                    xstatus = XSTATUS_ERROR;
                }

                if (xstatus == XSTATUS_OK)
                {
                    nvramData.review_buffer_duration = xtv_control->rbDuration;
                    if (rbUpdateNow)
                    {
                        ENGAPIXTVReviewBufferReStartReviewBuffer();
                    }
                }
            }
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */

            if (COMMIT_RB_START_TIME_MASK & xtv_control->commitMask)
            {
                /* Set RB start time into NVRAM */
                nvramData.rb_start_time = xtv_control->rbStartTime;
            }

            if (COMMIT_PVR_START_RECORD_GUARD_TIME_MASK & xtv_control->commitMask)
            {
                xstatus    =  XTVCONTROL_SetRecordGuardTime(START_EXTENSION, xtv_control->pvrStartRecordGuardTime);
                if (xstatus == XSTATUS_OK)
                {
                    /* Set start record guard time into NVRAM */
                    nvramData.start_guard_time = xtv_control->pvrStartRecordGuardTime;
                }
            }

            if (COMMIT_PVR_END_RECORD_GUARD_TIME_MASK & xtv_control->commitMask)
            {
                xstatus     =  XTVCONTROL_SetRecordGuardTime(END_EXTENSION, xtv_control->pvrEndRecordGuardTime);
                if (xstatus == XSTATUS_OK)
                {
                    /* Set end record guard time into NVRAM */
                    nvramData.end_guard_time = xtv_control->pvrEndRecordGuardTime;
                }
            }

            if (COMMIT_PVR_ALLOWED_LATENCY_MASK & xtv_control->commitMask)
            {
                xstatus =  XTVCONTROL_SetAllowedLatency(xtv_control->pvrAllowedLatency);
                if (xstatus == XSTATUS_OK)
                {
                    /* Set Allowed latency into NVRAM */
                    nvramData.record_latency_duration = xtv_control->pvrAllowedLatency;
                }
            }
            status =  STORAGE_API_PutXtvGeneralSettings (&nvramData);
        }
    }

    if (COMMIT_LED_MODE_MASK & xtv_control->commitMask)
    {
        /* Set LED_MODE */
        ulTempBuf   =   xtv_control->ledMode;
        xstatus =  XTVCONTROL_SetLEDMode((XLED_MODE)ulTempBuf);
    }

    if (COMMIT_PVR_AVG_BIT_RATE_MASK & xtv_control->commitMask)
    {
        /*  Set default average bit rate   */
        ulTempBuf    =  xtv_control->pvrAvgBitRate;
        xstatus = XTVCONTROL_SetDefaultAverageBitrate(ulTempBuf);
    }

    if (COMMIT_PVR_CLOSED_CAPTION_ENABLED_MASK & xtv_control->commitMask)
    {
        /*  Set closed caption enabled */
        xstatus = XTVCONTROL_SetClosedCaptionsState(xtv_control->pvrCcEnabled);
    }

    if (COMMIT_PVR_NUM_TUNERS_MASK & xtv_control->commitMask)
    {
        /*  Get number of tuners  */
        ulTempBuf   =   xtv_control->numTuners;
        xstatus     =  XTVCONTROL_SetNumTuners(ulTempBuf);
    }

    if (COMMIT_PVR_SUBTITLE_LANG_MASK & xtv_control->commitMask)
    {
        xstatus = XTVCONTROL_SetFavSubtitleLanguage((ISO639*)&xtv_control->pvrSubtitleLangs, sizeof(xtv_control->pvrSubtitleLangs));
    }

    /* Set the Audio Fav Languages */
    if (COMMIT_PVR_AUDIO_LANG_MASK & xtv_control->commitMask)
    {
        xstatus = XTVCONTROL_SetFavAudioLanguage((ISO639*)&xtv_control->pvrAudioLangs, sizeof(xtv_control->pvrAudioLangs));
    }

    if ((status== OK) && (xstatus == XSTATUS_OK))
    {
        status = OK;
    }
    else
    {
        status =ERROR;
    }

    EPGE_DBG(("ENGAPIStorageSetXTVControl: status:%d", status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetXTVControl "));
    return status;
}

/*  Gets the XTV Disk Control from NVRAM/CORE */
STATUS ENGAPIStorageGetXTVDiskControl(_out_ PERSISTENT_XTV_DISK_CONTROL *xtv_disk_control)
{
    STATUS          status          =   ERROR;
    XDEL_MODE       diskDelMode     =   E_XDEL_MODE_AUTO;
    XLONG           diskDuration    =   0;

    EPGE_ENTRY_DBG(("ENGAPIStorageGetXTVDiskControl "));
    if (xtv_disk_control != NULL)
    {
        /* Get disk deletion mode type */
        status = XTVCONTROL_GetDeletionMode(&diskDelMode);
        xtv_disk_control->diskDelMode= diskDelMode;

        /* Get event remainder notification time */
        status |= XTVCONTROL_GetDiskEventConflictNotifyTime(&diskDuration);
        xtv_disk_control->diskEventConflictNotifyTime = (USHORT)diskDuration;
    }

    EPGE_DBG(("ENGAPIStorageGetXTVDiskControl status[%d]", status));

    EPGE_EXIT_DBG(("ENGAPIStorageGetXTVDiskControl "));
    return status;
}

/*  Sets the XTV Disk Control with NVRAM/CORE */
STATUS ENGAPIStorageSetXTVDiskControl(_in_ PERSISTENT_XTV_DISK_CONTROL *xtv_disk_control)
{
    STATUS          status      = ERROR;
    XDEL_MODE       diskDelMode = E_XDEL_MODE_AUTO;

    EPGE_ENTRY_DBG(("ENGAPIStorageSetXTVDiskControl"));

    if (xtv_disk_control != NULL)
    {
        /* Masking mechanism implemented to remove the redundant NVRAM/CORE calls */
        if (COMMIT_DISK_DEL_MODE_MASK & xtv_disk_control->commitMask)
        {
            diskDelMode = xtv_disk_control->diskDelMode;
            status = XTVCONTROL_SetDeletionMode(diskDelMode);
        }

        if ( COMMIT_DISK_EVENT_CONFLICT_NOTIFY_TIME_MASK & xtv_disk_control->commitMask)
        {
            status = XTVCONTROL_SetDiskEventConflictNotifyTime(xtv_disk_control->diskEventConflictNotifyTime);
        }
    }

    EPGE_DBG(("ENGAPIStorageSetXTVDiskControl status[%d]", status));

    EPGE_EXIT_DBG(("ENGAPIStorageSetXTVDiskControl "));
    return status;
}

/*  Gets the Playback Control from NVRAM */
STATUS ENGAPIStorageGetPlaybackControl(_out_ PERSISTENT_PLAYBACK_CONTROL* playback_control)
{
    STATUS status = ERROR;
    NVRAM_PLAYBACK_CONTROL_SETTINGS playback_control_settings = {0};
#ifdef ENABLE_VWS_SUPPORT
    USHORT user_id = 0;
    USER active_user = {0};
    UPM_PROFILE_PREF prof_pref = {0};
#endif

    EPGE_ENTRY_DBG(("ENGAPIStorageGetPlaybackControl "));
    if (playback_control != NULL)
    {
        status = STORAGE_API_GetPlaybackControlSettings(&playback_control_settings);
        EPGE_DBG(("STORAGE_API_GetPlaybackControlSettings Status = %d ", status));
        if (status == OK)
        {
            playback_control->jump_offset_duration = playback_control_settings.jump_offset_duration;
#ifdef ENABLE_VWS_SUPPORT
            if( CLIENT_IsUserProfileEnabled() == TRUE && (ENGAPIStorageIsValidUserProfileProperty(COMMIT_JUMP_OFFSET_DURATION_MASK) == TRUE) )
            {
                status = ENGAPIStorageGetActiveUser(&user_id);
                if (status == OK)
                {
                    active_user.prof_pref = &prof_pref;
                    status = ENGAPIStorageGetUser(user_id, &active_user);
                    if (status == OK)
                    {
                        /* Get Trickmode Jump Time */
                        playback_control->jump_offset_duration = prof_pref.trick_mode_jump_time;
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("ENGAPIStorageGetPlaybackControl failed to get active user"));
                        return ERROR;
                    }
                }
                else
                {
                    EPGE_ERROR_DBG(("ENGAPIStorageGetPlaybackControl failed to get User ID of active user"));
                    return ERROR;
                }

            }
#endif
            playback_control->trickplay_banner_timeout= playback_control_settings.trickplay_banner_timeout;
        }
    }
    EPGE_DBG(("ENGAPIStorageGetPlaybackControl status[%d] jump_offset = [%d] trickplay_banner_timeout = [%d]",
        status,playback_control->jump_offset_duration,playback_control->trickplay_banner_timeout));
    EPGE_EXIT_DBG(("ENGAPIStorageGetPlaybackControl "));
    return status;
}

/* Stores the Playback Control settings in NVRAM */
STATUS ENGAPIStorageSetPlaybackControl(_in_ PERSISTENT_PLAYBACK_CONTROL *playback_control)
{
    STATUS status = ERROR;
    NVRAM_PLAYBACK_CONTROL_SETTINGS playback_control_settings = {0};
#ifdef ENABLE_VWS_SUPPORT
    USHORT user_id = 0;
    USER active_user = {0};
    UPM_PROFILE_PREF prof_pref = {0};
#endif

    EPGE_ENTRY_DBG(("ENGAPIStorageSetPlaybackControl "));
    if(playback_control != NULL)
    {
        status = STORAGE_API_GetPlaybackControlSettings(&playback_control_settings);
        if (status == OK)
        {
            if (COMMIT_JUMP_OFFSET_DURATION_MASK & playback_control->commitMask)
            {
#ifdef ENABLE_VWS_SUPPORT
                if( CLIENT_IsUserProfileEnabled() == TRUE && (ENGAPIStorageIsValidUserProfileProperty(COMMIT_JUMP_OFFSET_DURATION_MASK) == TRUE)  )
                {
                    status = ENGAPIStorageGetActiveUser(&user_id);
                    if (status == OK)
                    {
                        active_user.prof_pref = &prof_pref;
                        prof_pref.trick_mode_jump_time = playback_control->jump_offset_duration;
                        active_user.commit_mask = COMMIT_TRICKMODE_JUMP_DURATION_MASK;
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("ENGAPIStorageSetPlaybackControl failed to get User ID of active user"));
                        return ERROR;
                    }

                }
#endif
                playback_control_settings.jump_offset_duration = playback_control->jump_offset_duration;

            }

            if (COMMIT_TRICKPLAY_BANNER_TIMEOUT_MASK & playback_control->commitMask)
            {
                playback_control_settings.trickplay_banner_timeout= playback_control->trickplay_banner_timeout;
            }

#ifdef ENABLE_VWS_SUPPORT
            if( CLIENT_IsUserProfileEnabled() == TRUE && (ENGAPIStorageIsValidUserProfileProperty(COMMIT_JUMP_OFFSET_DURATION_MASK) == TRUE) )
            {
                if (COMMIT_JUMP_OFFSET_DURATION_MASK & playback_control->commitMask)
                {
                    status = SetUserProfileSetting(user_id, &active_user);
                }
            }
#endif
            status |= STORAGE_API_PutPlaybackControlSettings(&playback_control_settings);
        }
    }
    EPGE_DBG(("ENGAPIStorageSetPlaybackControl status[%d]", status));

    EPGE_EXIT_DBG(("ENGAPIStorageSetPlaybackControl "));
    return status;
}

STATUS ENGAPIStorageGetDolbyEnableStatus(_out_ DOLBYDIGITAL_STATUS* dolbyStatus)
{
    STATUS  status  =   ERROR;
    NVRAM_DOLBY_DIGITAL_SETTINGS dolby_digital_settings;

    EPGE_ENTRY_DBG(("ENGAPIStorageGetDolbyEnableStatus "));
    if (dolbyStatus != NULL)
    {
        status =  STORAGE_API_GetDolbyDigitalSettings(&dolby_digital_settings,(USHORT)DIGITAL_AUDIO_DEVICE_IEC958);
        if (status == OK)
        {
            *dolbyStatus = (DOLBYDIGITAL_STATUS)dolby_digital_settings.dolbyDigitalEnableStatus;
        }
        if (CLIENT_GetDolbyDigitalEnableStatusFromMW() == TRUE)
        {
            APIGetDolbyDigitalEnableStatus(dolbyStatus);
        }
    }
    EPGE_DBG(("ENGAPIStorageGetDolbyEnableStatus status[%d] dolbyStatus = %d",
        status,*dolbyStatus));

    EPGE_EXIT_DBG(("ENGAPIStorageGetDolbyEnableStatus "));
    return status;
}

/* Sets the dolby audio stream selection method */
STATUS ENGAPIStorageSetDolbyEnableStatus(_in_ DOLBYDIGITAL_STATUS dolbyStatus)
{
    STATUS  status ;
    NVRAM_DOLBY_DIGITAL_SETTINGS dolby_digital_settings;

    EPGE_ENTRY_DBG(("ENGAPIStorageSetDolbyEnableStatus "));

    status =  STORAGE_API_GetDolbyDigitalSettings(&dolby_digital_settings,
        (USHORT)DIGITAL_AUDIO_DEVICE_IEC958);
    if (status == OK)
    {
        status = APISetDolbyDigitalEnableStatus(dolbyStatus);
        if (status == OK)
        {
            dolby_digital_settings.dolbyDigitalEnableStatus = dolbyStatus;
            status =  STORAGE_API_PutDolbyDigitalSettings(&dolby_digital_settings,(USHORT)DIGITAL_AUDIO_DEVICE_IEC958);
        }
    }
    EPGE_DBG(("ENGAPIStorageSetDolbyEnableStatus status[%d]", status));

    EPGE_EXIT_DBG(("ENGAPIStorageSetDolbyEnableStatus "));
    return status;
}

/* Gets the audio preference */
STATUS ENGAPIStorageGetAudioPreference(_out_ AUDIO_PREFERENCE *audio_preference)
{
    STATUS status = ERROR;
    NVRAM_SYSTEM_SETTINGS system_settings;

    EPGE_ENTRY_DBG(("ENGAPIStorageGetAudioPreference "));

    if (audio_preference != NULL)
        {
         status =  STORAGE_API_GetSystemSettings(&system_settings);
         if (status == OK)
         {
             *audio_preference = (AUDIO_PREFERENCE)system_settings.audio_preference;
         }
    }

    EPGE_DBG(("ENGAPIStorageGetAudioPreference status[%d] audio_preference = %d",
         status,*audio_preference));

    EPGE_EXIT_DBG(("ENGAPIStorageGetAudioPreference "));
    return status;
}

/* Sets the audio preference */
STATUS ENGAPIStorageSetAudioPreference(_in_ AUDIO_PREFERENCE audio_preference)
{
    STATUS  status = ERROR;
    NVRAM_SYSTEM_SETTINGS system_settings;
    EPGE_ENTRY_DBG(("ENGAPIStorageSetAudioPreference "));

    status =  STORAGE_API_GetSystemSettings(&system_settings);
    if (status == OK)
    {
        status = APISetAudioPreference(audio_preference);
        if (status == OK)
        {
            system_settings.audio_preference = audio_preference;
            status =  STORAGE_API_PutSystemSettings(&system_settings);
        }
    }
    EPGE_DBG(("ENGAPIStorageSetAudioPreference status[%d]", status));

    EPGE_EXIT_DBG(("ENGAPIStorageSetAudioPreference "));

    return status;
}

/* Gets the Dolby Digital operational mode */
STATUS ENGAPIStorageGetDolbyOpMode(_out_ DOLBYDIGITAL_OPMODE *dolbyOpMode)
{
    STATUS  status  =   ERROR;
    NVRAM_DOLBY_DIGITAL_SETTINGS dolby_digital_settings;

    EPGE_ENTRY_DBG(("ENGAPIStorageGetDolbyOpMode"));

    if (dolbyOpMode != NULL)
    {
        status =  STORAGE_API_GetDolbyDigitalSettings(&dolby_digital_settings,(USHORT)DIGITAL_AUDIO_DEVICE_IEC958);
       if (status == OK)
       {
            *dolbyOpMode = (DOLBYDIGITAL_OPMODE)dolby_digital_settings.dolbyDigitalOperationalMode;
       }
    }
    EPGE_DBG(("ENGAPIStorageGetDolbyOpMode status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetDolbyOpMode "));
    return status;
}

/* Sets the Dolby Digital operational mode */
STATUS ENGAPIStorageSetDolbyOpMode(_in_ DOLBYDIGITAL_OPMODE dolbyOpMode)
{
    STATUS  status = ERROR;
    NVRAM_DOLBY_DIGITAL_SETTINGS dolby_digital_settings;
#ifdef FEATURE_AMS
    STATUS  ams_status = ERROR;
    DOLBYDIGITAL_OPMODE op_mode = OPMODE_LINE_MONO;
    AMS_DATA_BUCKET data = {{0}};
#endif

    EPGE_ENTRY_DBG(("ENGAPIStorageSetDolbyOpMode"));


    if (f_isDolbyDecoderPresent == TRUE)
    {
        status =  STORAGE_API_GetDolbyDigitalSettings(&dolby_digital_settings,
            (USHORT)DIGITAL_AUDIO_DEVICE_IEC958);
#ifdef FEATURE_AMS
        ams_status = APIGetDolbyDigitalOperationalMode(&op_mode);
        data.data_set.setting_data_change.old_data.value = op_mode;
#endif

        status |= APISetDolbyDigitalOperationalMode(dolbyOpMode);

        if (status == OK)
        {
#ifdef FEATURE_AMS
            data.data_set.setting_data_change.new_data.value = dolbyOpMode;
#endif
            dolby_digital_settings.dolbyDigitalOperationalMode = dolbyOpMode;
            status =  STORAGE_API_PutDolbyDigitalSettings(&dolby_digital_settings,
                (USHORT)DIGITAL_AUDIO_DEVICE_IEC958);
        }
    }
    EPGE_DBG(("ENGAPIStorageSetDolbyOpMode status[%d]", status));

#ifdef FEATURE_AMS
    data.ams_log_info.data_type = AMS_DATA_TYPE_SOUND_SETTING;
    data.ams_log_info.action_id = AMS_ACTION_ID_CHANGED;
    data.data_set.setting_data_change.setting_type = AUDIO_MODE;

    if (ams_status == OK)
    {
        ams_status = AMSDATA_MakePayloadAndLog(&data);
        EPGE_DBG(("ENGAPIStorageSetDolbyOpMode: AMSDATA_MakePayloadAndLog:status[%d]",
            ams_status));
    }
#endif

    EPGE_EXIT_DBG(("ENGAPIStorageSetDolbyOpMode "));
    return status;
}

/* Gets the audio output preference */
STATUS ENGAPIStorageGetAudioDeviceOutputPref(_in_ DIGITAL_AUDIO_DEVICE audioDeviceType,
    _out_ DIGITAL_AUDIO_FORMAT_PREFERNCE* audioFormatPref)
{
    STATUS  status  =   ERROR;
    NVRAM_DOLBY_DIGITAL_SETTINGS dolby_digital_settings;

    EPGE_ENTRY_DBG(("ENGAPIStorageGetAudioDeviceOutputPref"));

    if (audioFormatPref != NULL)
    {
        status =  STORAGE_API_GetDolbyDigitalSettings(&dolby_digital_settings,(USHORT)audioDeviceType);
        if (status == OK)
        {
            *audioFormatPref = (DIGITAL_AUDIO_FORMAT_PREFERNCE)dolby_digital_settings.audioOutputPreference;
        }
    }
    EPGE_DBG(("ENGAPIStorageGetAudioDeviceOutputPref status[%d]", status));

    EPGE_EXIT_DBG(("ENGAPIStorageGetAudioDeviceOutputPref "));
    return status;
}

/* Sets the audio output preference */
STATUS ENGAPIStorageSetAudioDeviceOutputPref(_in_ DIGITAL_AUDIO_DEVICE audioDeviceType,
    _in_ DIGITAL_AUDIO_FORMAT_PREFERNCE audioFormatPref)
{
    STATUS  status = ERROR;
    NVRAM_DOLBY_DIGITAL_SETTINGS dolby_digital_settings;
    DIGITAL_AUDIO_OUTPUT_FORMAT audioDeviceSupport = DIGITAL_AUDIO_FORMAT_NO_SUPPORT;
#ifdef FEATURE_AMS
    DIGITAL_AUDIO_FORMAT_PREFERNCE old_val = DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF;
    AMS_DATA_BUCKET data = {{0}};
    STATUS ams_status = ERROR;
#endif

    EPGE_ENTRY_DBG(("ENGAPIStorageSetAudioDeviceOutputPref"));
    EPGE_DBG(("StoreSetAudioDeviceOutputPref audioDeviceType [%d] audioFormatPref [%d]",
        audioDeviceType, audioFormatPref));

    if (audioDeviceType == DIGITAL_AUDIO_DEVICE_IEC958)
    {
        audioDeviceSupport = f_iec958Support;
    }
    else if (audioDeviceType == DIGITAL_AUDIO_DEVICE_HDMI)
    {
        audioDeviceSupport = f_hdmiSupport;
    }

    if (audioDeviceSupport != DIGITAL_AUDIO_FORMAT_NO_SUPPORT)
    {
        if ((audioFormatPref == DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF && f_isDolbyDecoderPresent) ||
            (audioFormatPref == DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PREF) ||
            (audioFormatPref == DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PLUS_PREF)||
            (audioFormatPref == DIGITAL_AUDIO_FORMAT_AUTO))
        {
            status =  STORAGE_API_GetDolbyDigitalSettings(&dolby_digital_settings, (USHORT)audioDeviceType);
            status |=  STORAGE_API_SetAudioOutputPreference(audioDeviceType, (UBYTE)audioFormatPref);

            if (status == OK)
            {
#ifdef FEATURE_AMS
                old_val = dolby_digital_settings.audioOutputPreference;
#endif
                dolby_digital_settings.audioOutputPreference = audioFormatPref;
                status =  STORAGE_API_PutDolbyDigitalSettings(&dolby_digital_settings,(USHORT)audioDeviceType);
            }
        }
    }
    EPGE_DBG(("ENGAPIStorageSetAudioDeviceOutputPref  status[%d]", status));

#ifdef FEATURE_AMS
    if (status == OK)
    {
        data.ams_log_info.data_type = AMS_DATA_TYPE_SOUND_SETTING;
        data.ams_log_info.action_id = AMS_ACTION_ID_CHANGED;
        if (audioDeviceType == DIGITAL_AUDIO_DEVICE_IEC958)
        {
            data.data_set.setting_data_change.setting_type = PREF_AUDIO_FOR_SPDIF;
        }
        else if (audioDeviceType == DIGITAL_AUDIO_DEVICE_HDMI)
        {
            data.data_set.setting_data_change.setting_type = PREF_AUDIO_FOR_HDMI;
        }
        data.data_set.setting_data_change.old_data.value = old_val;
        data.data_set.setting_data_change.new_data.value = audioFormatPref;

        ams_status = AMSDATA_MakePayloadAndLog(&data);
        EPGE_DBG(("ENGAPIStorageSetAudioDeviceOutputPref: AMSDATA_MakePayloadAndLog:status[%d]",
            ams_status));
    }
#endif

    EPGE_EXIT_DBG(("ENGAPIStorageSetAudioDeviceOutputPref "));
    return status;
}

/* Get the audio decoder capabilities */
STATUS ENGAPIStorageGetDolbySupportInfo(_out_ BOOLEAN *isDolbyDecoderPresent,
    _out_ DIGITAL_AUDIO_OUTPUT_FORMAT *iec958Support,
    _out_ DIGITAL_AUDIO_OUTPUT_FORMAT *hdmiSupport,
    _out_ OPMODE_SUPPORT *opModeSwitching)
{
    EPGE_ENTRY_DBG(("ENGAPIStorageGetDolbySupportInfo"));

    if (isDolbyDecoderPresent != NULL)
    {
        *isDolbyDecoderPresent = f_isDolbyDecoderPresent;
    }
    if (iec958Support != NULL)
    {
        *iec958Support = f_iec958Support;
    }
    if (hdmiSupport != NULL)
    {
        *hdmiSupport = f_hdmiSupport;
    }
    if (opModeSwitching != NULL)
    {
        *opModeSwitching = f_opModeSwitching;
    }

    EPGE_EXIT_DBG(("ENGAPIStorageGetDolbySupportInfo "));

    return OK;
}

/* Get the Last tuned service channel number */
STATUS ENGAPIStorageGetLastTunedChannel(_out_ SERVICE_CHANNEL_NUM *last_tuned_channel)
{
    STATUS status = OK;
    NVRAM_LAST_TUNED_CHANNEL nvram_data = {0};
#ifdef FEATURE_OPEN_APP_SUPPORT
    SERVICE_CHANNEL_NUM startup_channel_number = 0;
#endif

    EPGE_ENTRY_DBG(("ENGAPIStorageGetLastTunedChannel"));
    if (last_tuned_channel != NULL)
    {
#ifdef FEATURE_OPEN_APP_SUPPORT
        /*This is to avoid unnecessary nvram writes and thus reducing nvram write cycle.
                    Don't store last tuned channel info in startup channel is already set.*/
        if ( (CLIENT_IsLastViewedChannelStoredInNVRAM())
            && (OK == ENGAPIStorageGetStartupService(&startup_channel_number))
            && (startup_channel_number == CLIENT_GetDefaultStartupService()) )
#else
        if (CLIENT_IsLastViewedChannelStoredInNVRAM())
#endif /* FEATURE_OPEN_APP_SUPPORT */
        {
            status =  STORAGE_API_GetLastTunedChannel(&nvram_data);
            if (status == OK)
            {
                if (nvram_data.last_tuned_ch != 0xFFFF)
                {
                    *last_tuned_channel = nvram_data.last_tuned_ch;
                }
            }
        }
        else
        {
            *last_tuned_channel = f_last_tuned_channel;
        }

    }
    EPGE_DBG(("ENGAPIStorageGetLastTunedChannel status[%d]", status));

    EPGE_EXIT_DBG(("ENGAPIStorageGetLastTunedChannel"));
    return status;
}

/* Set the Last tuned channel number */
STATUS ENGAPIStorageSetLastTunedChannel(_in_ SERVICE_CHANNEL_NUM last_tuned_channel)
{
    STATUS status = OK;
    NVRAM_LAST_TUNED_CHANNEL nvram_data = {0};
#ifdef FEATURE_OPEN_APP_SUPPORT
    SERVICE_CHANNEL_NUM startup_channel_number = 0;
#endif

    EPGE_ENTRY_DBG(("ENGAPIStorageSetLastTunedChannel"));

#ifdef FEATURE_OPEN_APP_SUPPORT
    /*This is to avoid unnecessary nvram writes and thus reducing nvram write cycle.
                Don't store last tuned channel info in startup channel is already set.*/
    if ( (CLIENT_IsLastViewedChannelStoredInNVRAM())
        && (OK == ENGAPIStorageGetStartupService(&startup_channel_number))
        && (startup_channel_number == CLIENT_GetDefaultStartupService()) )
#else
    if (CLIENT_IsLastViewedChannelStoredInNVRAM())
#endif /* FEATURE_OPEN_APP_SUPPORT */
    {
        status =  STORAGE_API_GetLastTunedChannel(&nvram_data);
        if (status == OK)
        {
            nvram_data.last_tuned_ch = last_tuned_channel;
            status =  STORAGE_API_PutLastTunedChannel(&nvram_data);
        }
    }
    else
    {
        f_last_tuned_channel = last_tuned_channel;
    }
    EPGE_DBG(("ENGAPIStorageSetLastTunedChannel status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetLastTunedChannel "));

    return status;
}

/* Get the Last tuned broadcaster service channel number */
STATUS ENGAPIStorageGetLastTunedBroadcasterNetworkChannel(
    _out_ SERVICE_CHANNEL_NUM *last_tuned_channel)
{
    STATUS                      status      = OK ;
    NVRAM_LAST_TUNED_CHANNEL    nvram_data  = {0}   ;

    EPGE_ENTRY_DBG(("ENGAPIStorageGetLastTunedBroadcasterNetworkChannel"));
    if (last_tuned_channel != NULL)
    {
        if (CLIENT_IsLastViewedChannelStoredInNVRAM())
        {
            status =  STORAGE_API_GetLastTunedChannel(&nvram_data);
            if (status == OK)
            {
                if (nvram_data.last_tuned_broadcaster_network_ch != 0xFFFF)
                {
                    *last_tuned_channel = nvram_data.last_tuned_broadcaster_network_ch;
                }
            }
        }
        else
        {
            *last_tuned_channel = f_last_tuned_broadcaster_network_channel;
        }
    }
    EPGE_DBG(("ENGAPIStorageGetLastTunedBroadcasterNetworkChannel status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetLastTunedBroadcasterNetworkChannel "));

    return status;
}

/* Set the Last tuned broadcaster channel number */
STATUS ENGAPIStorageSetLastTunedBroadcasterNetworkChannel(
        _in_ SERVICE_CHANNEL_NUM last_tuned_channel)
{
    STATUS                      status      = OK ;
    NVRAM_LAST_TUNED_CHANNEL    nvram_data  = {0}   ;

    EPGE_ENTRY_DBG(("ENGAPIStorageSetLastTunedBroadcasterNetworkChannel"));

    if (CLIENT_IsLastViewedChannelStoredInNVRAM())
    {
        status =  STORAGE_API_GetLastTunedChannel(&nvram_data);
        if (status == OK)
        {
            nvram_data.last_tuned_broadcaster_network_ch = last_tuned_channel;
            status =  STORAGE_API_PutLastTunedChannel(&nvram_data);
        }
    }
    else
    {
        f_last_tuned_broadcaster_network_channel = last_tuned_channel;
    }
    EPGE_DBG(("ENGAPIStorageSetLastTunedBroadcasterNetworkChannel status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetLastTunedBroadcasterNetworkChannel "));

    return status;
}

/* Gets the TransportStream details from NVRAM */
STATUS ENGAPIStorageGetTransportStream (_in_ USHORT nvram_index,
    _out_ TRANSPORT_STREAM* transport_stream, _in_ ULONG front_end_type)
{
    STATUS              status      =   ERROR;
    NVRAM_ENTRY_POINT   entry_point =   {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageGetTransportStream "));
    if (transport_stream != NULL)
    {
    if (front_end_type == IP_FRONTEND)
        {
        entry_point.tuning_data.tag = IP_DELIVERY_TAG;
            status = CLIENT_getDefaultTuningData(nvram_index, &(entry_point.tuning_data));
            memcpy((char*)entry_point.satellite_name,
                   (char*)CLIENT_DefaultEntryPointName(nvram_index),
                   EPGE_NV_MAX_SATELLITE_NAME);
        }
        else
        {
            status =  STORAGE_API_GetEntryPoint (&entry_point, nvram_index);
        }

        if (status == OK)
        {
            transport_stream->ts_delivery_descriptor = entry_point.tuning_data;
            memcpy((char*)transport_stream->ts_name,
                   (char*)entry_point.satellite_name,
                   EPGE_NV_MAX_SATELLITE_NAME);
        }
    }

    EPGE_DBG(("ENGAPIStorageGetTransportStream status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetTransportStream "));
    return status;
}

/* Saves the TransportStream details onto NVRAM */
STATUS ENGAPIStorageSetTransportStream (_in_ USHORT nvram_index, _in_ TRANSPORT_STREAM* transport_stream)
{
    STATUS              status              =   ERROR;
    NVRAM_ENTRY_POINT   entry_point         =    {0};
    BOOLEAN             set_entry_point     =   TRUE;

    EPGE_ENTRY_DBG(("ENGAPIStorageSetTransportStream "));

    if (transport_stream != NULL && transport_stream->ts_delivery_descriptor.tag != IP_DELIVERY_TAG)
    {
        entry_point.tuning_data = transport_stream->ts_delivery_descriptor;
        memcpy((char*)entry_point.satellite_name,
               (char*)transport_stream->ts_name,
               EPGE_NV_MAX_SATELLITE_NAME);
        /*currently supporting Auto FEC only for satellite box.*/
        /*Driver should support the auto FEC*/
        /*core need the auto fec not be allowed to set from EPG if client flag is not enabled */
        /*It should not be store in the Nvram also */
        /*Core should have this check inside there api*/
        if ( CLIENT_IsAutoFECEnabled() == FALSE )
        {
            switch(transport_stream->ts_delivery_descriptor.tag)
            {
                case SATELLITE_DELIVERY_TAG:    /* SATELLITE_DELIVERY */
                case SC_SATELLITE_DELIVERY_TAG: /* SATELLITE CABLE DELIVERY  (DVB_SC)*/
                    if (transport_stream->ts_delivery_descriptor.network.satellite.FEC_inner == DVB_FEC_INNER_AUTO)
                    {
                        set_entry_point = FALSE;
                    }
                    break;

                case CABLE_DELIVERY_TAG:    /*CABLE_DELIVERY */
                case SC_CABLE_DELIVERY_TAG: /* SATELLITE CABLE DELIVERY  (DVB_SC)*/
                    if (transport_stream->ts_delivery_descriptor.network.cable.FEC_inner == DVB_FEC_INNER_AUTO)
                    {
                        set_entry_point = FALSE;
                    }
                    break;

                default:
                    break;
            }
        }
        /*dont set the auto fec if customer doesnt require*/
        if ( set_entry_point == TRUE )
        {
            status =  STORAGE_API_PutEntryPoint (&entry_point, nvram_index);
        }
    }

    EPGE_DBG(("ENGAPIStorageSetTransportStream status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetTransportStream "));
    return status;
}

STATUS ENGAPIStorageGetTotalTransportStream(_out_ USHORT *num_transport_stream)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIStorageGetTotalTransportStream "));
    if (num_transport_stream != NULL)
    {
        /* TODO Write it in the NVRAM */
        *num_transport_stream = EPGE_NV_MAX_ENTRY_POINTS;
        status = OK;
    }

    EPGE_DBG(("ENGAPIStorageGetTotalTransportStream status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetTotalTransportStream "));
    return status;
}

/*  Read Delivery-descriptor of given index from NVRAM  */
STATUS ENGAPIStorageGetDeliveryDescriptor(_in_ USHORT nvram_index,
    _out_ DELIVERY_DESC *delivery_descriptor, _in_ ULONG front_end_type)
{
    STATUS              status      =   ERROR;
    NVRAM_ENTRY_POINT   entry_point =   {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageGetDeliveryDescriptor "));

    if (delivery_descriptor != NULL)
    {
        if (front_end_type == IP_FRONTEND)
        {
            entry_point.tuning_data.tag = (USHORT)IP_DELIVERY_TAG;
            status = CLIENT_getDefaultTuningData(nvram_index, &(entry_point.tuning_data));
        }
        else
        {
            status =  STORAGE_API_GetEntryPoint (&entry_point, nvram_index);
        }

        if (status == OK)
        {
            *delivery_descriptor = entry_point.tuning_data;
        }
    }

    EPGE_DBG(("ENGAPIStorageGetDeliveryDescriptor status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetDeliveryDescriptor "));

    return status;
}

/*  Remove a channel from the Favourite channel's list at the index specified    */
STATUS ENGAPIStorageRemoveUser(_in_ USHORT nvram_index, _in_ USHORT userID)
{
    STATUS  status  =   ERROR;
    NVRAM_USER user = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageRemoveUser "));
    /*  Proceed only if the value of index is in valid range    */
    if ( userID < EPGE_NV_MAX_NUM_USERS)
    {
        status = STORAGE_API_GetUser (&user, nvram_index);

        /* Remove the entry from the favourites users list */
        memset (user.user_name, 0x00, EPGE_NV_MAX_USER_NAME);
        if (EPGE_NV_MAX_CLOUD_PROFILE_ID_SIZE > 0)
        {
            memset_s(user.cloud_profile_id,
                (rsize_t)EPGE_NV_MAX_CLOUD_PROFILE_ID_SIZE, 0x00, (rsize_t)EPGE_NV_MAX_CLOUD_PROFILE_ID_SIZE);
        }
        if ((EPGE_NV_MAX_AVATAR_FILE_NAME > 0) && (user.avatar_file_name[0] != '\0'))
        {
            (void)PROFILE_DeleteAvatarImage(user.avatar_file_name);
            memset_s(user.avatar_file_name,
                (rsize_t)EPGE_NV_MAX_AVATAR_FILE_NAME, 0x00, (rsize_t)EPGE_NV_MAX_AVATAR_FILE_NAME);
        }
        if ((EPGE_NV_MAX_AVATAR_ID > 0) && (user.avatar_id[0] != '\0'))
        {
            memset_s(user.avatar_id,
                (rsize_t)EPGE_NV_MAX_AVATAR_ID, 0x00, (rsize_t)EPGE_NV_MAX_AVATAR_ID);
        }
        STORAGE_API_PutUser(&user, nvram_index );

        status = FAVOURITES_RemoveUser (userID);
    }

    EPGE_DBG(("ENGAPIStorageRemoveUser status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageRemoveUser "));
    return status;
}

/* Gets the favourite user at the given index */
STATUS ENGAPIStorageGetUser (_in_ USHORT nvram_index, _out_ USER* user)
{
    NVRAM_USER nvram_user = {0};
    STATUS status = ERROR;
    USHORT size = EPGE_NV_MAX_NUM_USERS;

    EPGE_ENTRY_DBG(("ENGAPIStorageGetUser "));
    EPGE_DBG(("ENGAPIStorageGetUser ::nvram_index[%d]", nvram_index));

    if ((nvram_index < size) && (user != NULL))
    {
        status =  STORAGE_API_GetUser ((NVRAM_USER* )&nvram_user, nvram_index);
        if ((CLIENT_IsUserProfileEnabled()== TRUE) && (f_user_profile_info.settings_updated == TRUE))
        {
            status |= GetUserProfileSetting(nvram_index, user);
        }
        if (status == OK )
        {
            user->userID = nvram_index;
            strncpy_s((char *)user->userName, (rsize_t)(EPGE_NV_MAX_USER_NAME + 1),
                (const char *) nvram_user.user_name, (rsize_t)EPGE_NV_MAX_USER_NAME);
            if (EPGE_NV_MAX_CLOUD_PROFILE_ID_SIZE > 0)
            {
                strncpy_s((char *)user->cloud_profile_id,
                    (rsize_t)EPGE_NV_MAX_CLOUD_PROFILE_ID_SIZE,
                    (const char *) nvram_user.cloud_profile_id,
                    strnlen_s((const char *) nvram_user.cloud_profile_id, (rsize_t)EPGE_NV_MAX_CLOUD_PROFILE_ID_SIZE));
            }
            if ((EPGE_NV_MAX_AVATAR_FILE_NAME > 0) && (nvram_user.avatar_file_name[0] != '\0'))
            {
                snprintf((char *)user->avatar_url,
                        MAX_AVATAR_MEDIA_URI_LEN,
                        "%s%s%s",
                        AVATAR_MEDIA_URI_BASE_PATH,
                        AVATAR_MEDIA_URI_FOLDER_PATH,
                        nvram_user.avatar_file_name);
            }
            if (EPGE_NV_MAX_AVATAR_ID > 0)
            {
                strncpy_s((char *)user->avatar_id,
                    (rsize_t)EPGE_NV_MAX_AVATAR_ID,
                    (const char *) nvram_user.avatar_id,
                    strnlen_s((const char *) nvram_user.avatar_id, (rsize_t)EPGE_NV_MAX_AVATAR_ID));
            }
        }
        status = OK;
    }

    EPGE_DBG(("ENGAPIStorageGetUser status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetUser "));
    return status;

}

/* Sets the favourite user in NVRAM at the given index */
STATUS ENGAPIStorageSetUser (_in_ USHORT nvram_index, _in_ USER* user)
{
    STATUS status = ERROR;
    NVRAM_USER nvram_user = {0};
    USHORT size = EPGE_NV_MAX_NUM_USERS;

    EPGE_ENTRY_DBG(("ENGAPIStorageSetUser "));
    if (user != NULL)
    {
        if ((nvram_index < size) &&  (user != NULL))
        {
            /* Gets the user data to NVRAM */
            status =  STORAGE_API_GetUser ((NVRAM_USER* )&nvram_user, nvram_index);
            EPGE_DBG(("ENGAPIStorageSetUser:: STORAGE_API_GetUser nvram_index[%d] status[%d]",
                nvram_index,status));
            if (status == OK)
            {
                if ((user->commit_mask & COMMIT_USER_DATA_MASK)== COMMIT_USER_DATA_MASK)
                {
                    /* Copy user_name to NVRAM. Null bytes not considered for storing in NVRAM */
                    memcpy_s((char *)nvram_user.user_name,
                        (rsize_t)EPGE_NV_MAX_USER_NAME,
                        (const char *)user->userName,
                        (rsize_t)EPGE_NV_MAX_USER_NAME);
                    if (EPGE_NV_MAX_CLOUD_PROFILE_ID_SIZE > 0)
                    {
                        strncpy_s((char *)nvram_user.cloud_profile_id,
                            (rsize_t)EPGE_NV_MAX_CLOUD_PROFILE_ID_SIZE,
                            (const char *)user->cloud_profile_id,
                            strnlen_s((const char *)user->cloud_profile_id, (rsize_t)EPGE_NV_MAX_CLOUD_PROFILE_ID_SIZE));
                    }
                    if (EPGE_NV_MAX_AVATAR_ID > 0)
                    {
                        strncpy_s((char *)nvram_user.avatar_id,
                            (rsize_t)EPGE_NV_MAX_AVATAR_ID,
                            (const char *)user->avatar_id,
                            strnlen_s((const char *)user->avatar_id, (rsize_t)EPGE_NV_MAX_AVATAR_ID));
                    }
                    if (EPGE_NV_MAX_AVATAR_FILE_NAME > 0)
                    {
                        strncpy_s((char *)nvram_user.avatar_file_name,
                            (rsize_t)EPGE_NV_MAX_AVATAR_FILE_NAME,
                            (const char *)user->avatar_url,
                            strnlen_s((const char *)user->avatar_url, (rsize_t)EPGE_NV_MAX_AVATAR_FILE_NAME));
                    }
                    /* Puts the user data to NVRAM */
                    status |=  STORAGE_API_PutUser (&nvram_user, nvram_index);
                    EPGE_DBG(("ENGAPIStorageSetUser:: STORAGE_API_PutUser User_name[%s],status[%d]",
                        nvram_user.user_name,status));
                }
                else if ((user->commit_mask & COMMIT_USER_DATA_RESET_MASK)== COMMIT_USER_DATA_RESET_MASK)
                {
                    status = STORAGECONFIG_GetUserConfig(nvram_index, &nvram_user);
                    if (status == OK)
                    {
                        /* Copy user_name to NVRAM. Null bytes not considered for storing in NVRAM */
                        memcpy_s((char *)nvram_user.user_name,
                            (rsize_t)EPGE_NV_MAX_USER_NAME,
                            (const char *)user->userName,
                            (rsize_t)EPGE_NV_MAX_USER_NAME);
                        if (EPGE_NV_MAX_CLOUD_PROFILE_ID_SIZE > 0)
                        {
                            memset_s(nvram_user.cloud_profile_id,
                                (rsize_t)EPGE_NV_MAX_CLOUD_PROFILE_ID_SIZE, 0x00, (rsize_t)EPGE_NV_MAX_CLOUD_PROFILE_ID_SIZE);
                        }
                        if (EPGE_NV_MAX_AVATAR_ID > 0)
                        {
                            memset_s(nvram_user.avatar_id,
                                (rsize_t)EPGE_NV_MAX_AVATAR_ID, 0x00, (rsize_t)EPGE_NV_MAX_AVATAR_ID);
                        }
                        if ((EPGE_NV_MAX_AVATAR_FILE_NAME > 0) && (nvram_user.avatar_file_name[0] != '\0'))
                        {
                            (void)PROFILE_DeleteAvatarImage(nvram_user.avatar_file_name);
                            memset_s(nvram_user.avatar_file_name,
                                (rsize_t)EPGE_NV_MAX_AVATAR_FILE_NAME, 0x00, (rsize_t)EPGE_NV_MAX_AVATAR_FILE_NAME);
                        }
                        /* Puts the user data to NVRAM */
                         status |=  STORAGE_API_PutUser (&nvram_user, nvram_index);
                    }
                    EPGE_DBG(("ENGAPIStorageSetUser:: STORAGE_API_PutUser User_name[%s],status[%d]",
                        nvram_user.user_name,status));
                }
            }
            EPGE_DBG(("ENGAPIStorageSetUser::SetUserProfileSetting commit_mask[0X%x]",user->commit_mask));

            /* Userprofile data is stored in nvram if the featute is supported and if it is valid profile commit
            mask, if any other property needs be added as a part of user profile, the below validation should be taken
            care*/
            if ((CLIENT_IsUserProfileEnabled() == TRUE) && (IsValidUserProfileCommitMask(user->commit_mask) == TRUE))
            {
                status |= SetUserProfileSetting(nvram_index, user);
            }
            EPGE_DBG(("ENGAPIStorageSetUser::SetUserProfileSetting surf_mode[%d],status[%d]",
                user->surf_mode,status));
        }
    }
    EPGE_DBG(("ENGAPIStorageSetUser status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetUser "));
    return status;

}

/* Get the EPG Buffer */
STATUS ENGAPIStorageGetEpgBuffer(_out_ UBYTE *epg_buffer, _in_ USHORT start_index,
    _in_ USHORT length)
{
    STATUS status = ERROR;
    USHORT end_index = 0;
    USHORT epg_buffer_index = 0;
    NVRAM_EPG_BUFFER nv_epg_buffer = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageGetEpgBuffer"));
    if (epg_buffer != NULL && EPGE_NV_MAX_EPG_BUFFER_SIZE >= length)
    {
        end_index = start_index + length;

        while (start_index < end_index)
        {
            status =  STORAGE_API_GetEPGBuffer((NVRAM_EPG_BUFFER*)&nv_epg_buffer, start_index);
            if (status==OK)
            {
                epg_buffer[epg_buffer_index++] = nv_epg_buffer.epg_buff;
                EPGE_DBG(("ENGAPIStorageGetEpgBuffer Buff[%d]:[0X%x]", epg_buffer_index-1,
                    epg_buffer[epg_buffer_index-1]));
            }
            start_index++;
        }
    }
    EPGE_DBG(("ENGAPIStorageGetEpgBuffer status[%d]", status));

    EPGE_EXIT_DBG(("ENGAPIStorageGetEpgBuffer "));
    return status;
}

/* Set the EPG Buffer */
STATUS ENGAPIStorageSetEpgBuffer(_in_ UBYTE *epg_buffer, _in_ USHORT start_index,
    _in_ USHORT buffer_length)
{
    STATUS status = ERROR;
    USHORT end_index = 0;
    USHORT epg_buffer_index = 0;
    NVRAM_EPG_BUFFER nv_epg_buffer = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageSetEpgBuffer"));
    if (epg_buffer != NULL && EPGE_NV_MAX_EPG_BUFFER_SIZE >= buffer_length)
    {
            end_index = start_index + buffer_length;

            while(start_index < end_index)
            {
                nv_epg_buffer.epg_buff = epg_buffer[epg_buffer_index++];
            status =  STORAGE_API_PutEPGBuffer(&nv_epg_buffer, start_index);
                start_index++;

                EPGE_DBG(("ENGAPIStorageSetEpgBuffer Buff[%d]:[0X%x]", epg_buffer_index-1,
                    nv_epg_buffer.epg_buff));
            }
    }
    EPGE_DBG(("ENGAPIStorageSetEpgBuffer status[%d]", status));

    EPGE_EXIT_DBG(("ENGAPIStorageSetEpgBuffer "));
    return status;
}

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
/*  Gets the lnb configuration from NVRAM */
STATUS ENGAPIStorageGetLNBConfig(_in_ USHORT nvram_index, _out_ LNB_CONFIG_EX *lnb_config)
{
    STATUS status = ERROR;
    NVRAM_LNB_CONFIG config = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageGetLNBConfig"));

    if (!lnb_config)
    {
        EPGE_ERROR_DBG(("ENGAPIStorageGetLNBConfig: NULL parameters passed."));
        EPGE_EXIT_DBG(("ENGAPIStorageGetLNBConfig"));
        return status;
    }

    status =  STORAGE_API_GetLNBConfig(&config, nvram_index);
    if (status == OK)
    {
        lnb_config->lo1 = config.lo1;
        lnb_config->lo2 = config.lo2;
        if(EPGE_NV_LNB_CONFIG_SIZE >= 3)
        {
            memcpy((const void *)&(lnb_config->lo3),(void *)&config.extended_info[1],sizeof(USHORT));
        }
        lnb_config->lnb_type  = config.extended_info[0];
        lnb_config->sw_point = config.sw_point;
        lnb_config->polarisation_mode = (POLARISATION_MODES)((config.flag &
            NV_FPROP_POLARISATION_MASK) >> NV_POLARISATION_BIT_POS);
        lnb_config->invert = (config.flag & NV_FLAG_INVERT_MASK) ? TRUE : FALSE;
        lnb_config->lnb_22khz_tone = config.lnb_22khz_tone;
    }

    EPGE_DBG(("ENGAPIStorageGetLNBConfig status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetLNBConfig "));

    return status;
}

/*  Sets the lnb config to the NVRAM */
STATUS ENGAPIStorageSetLNBConfig(_in_ USHORT nvram_index, _in_ LNB_CONFIG_EX *lnb_config)
{
    STATUS status = ERROR;
    NVRAM_LNB_CONFIG config = {0};
    NVRAM_RESET_SETTINGS nvram_settings[E_NV_MAX_ITEM] = {{0}};
    BOOLEAN is_same = FALSE;

    EPGE_ENTRY_DBG(("ENGAPIStorageSetLNBConfig"));

    if (!lnb_config)
    {
        EPGE_ERROR_DBG(("ENGAPIStorageSetLNBConfig: NULL parameters passed."));
        EPGE_EXIT_DBG(("ENGAPIStorageSetLNBConfig"));
        return status;
    }

    STORAGE_API_GetLNBConfig(&config, nvram_index);
    if(config.extended_info[0] == lnb_config->lnb_type)
    {
       is_same = TRUE;
    }

    POST_AMS_LNB_TYPE_DATA( FALSE, TRUE, 0, 0, config.lo1, config.lo2, lnb_config->lo1, lnb_config->lo2);

    config.lo1 = lnb_config->lo1;
    config.lo2 = lnb_config->lo2;

    if(EPGE_NV_LNB_CONFIG_SIZE >= 3)
    {
        memcpy((const void *)&config.extended_info[1],(void *)&(lnb_config->lo3),sizeof(USHORT));
    }
    config.extended_info[0] = lnb_config->lnb_type;
    config.sw_point = lnb_config->sw_point;

    config.flag = (lnb_config->polarisation_mode << NV_POLARISATION_BIT_POS)
        & NV_FPROP_POLARISATION_MASK;
    if (lnb_config->invert)
    {
        config.flag |= NV_FLAG_INVERT_MASK;
    }

    config.lnb_22khz_tone = lnb_config->lnb_22khz_tone;

    status =  STORAGE_API_PutLNBConfig(&config, nvram_index);
    if(status == OK && is_same == FALSE && CLIENT_ResetTuningParamsOnLNBChange() == TRUE)
    {
         nvram_settings[0].reset_item_id = E_NV_ENTRY_POINT;
         nvram_settings[0].field_reset_mask = E_NV_ALL_FIELD_MASK;
         nvram_settings[1].reset_item_id = E_NV_GENERAL_SETTINGS;
         nvram_settings[1].field_reset_mask = E_NV_GS_ENTRY_POINT_FIELD_MASK;
         ENGAPIStorageResetSettings(nvram_settings);
    }

    EPGE_DBG(("ENGAPIStorageSetLNBConfig status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetLNBConfig "));
    return status;
}

#else
/*  Gets the lnb configuration from NVRAM */
STATUS ENGAPIStorageGetLNBConfig(_in_ USHORT nvram_index, _out_ LNB_CONFIG_EX* lnb_config_ex)
{
    NVRAM_LNB_CONFIG    config          =   {0};
    STATUS              status          =   ERROR;

    EPGE_ENTRY_DBG(("ENGAPIStorageGetLNBConfig"));

    if(lnb_config_ex != NULL)
    {
        status =  STORAGE_API_GetLNBConfig(&config, nvram_index);
        if(status == OK)
        {
            lnb_config_ex->invert = config.lnb.invert;
            lnb_config_ex->lo1 = config.lnb.lo1;
            lnb_config_ex->polarisation_mode = config.lnb.polarisation_mode;
            lnb_config_ex->lo2 = config.lnb.lo2;
            lnb_config_ex->sw_point = config.lnb.sw_point;
        }
    }

    EPGE_DBG(("ENGAPIStorageGetLNBConfig status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetLNBConfig "));

    return status;
}

/*  Sets the lnb config to the NVRAM */
STATUS ENGAPIStorageSetLNBConfig(_in_ USHORT nvram_index, _in_ LNB_CONFIG_EX* lnb_config_ex)
{
    NVRAM_LNB_CONFIG    config          = {0};
    STATUS              status          = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIStorageSetLNBConfig"));

    if (lnb_config_ex != NULL)
    {
        config.lnb.invert = lnb_config_ex->invert;
        config.lnb.lo1 = lnb_config_ex->lo1;
        config.lnb.polarisation_mode=lnb_config_ex->polarisation_mode;
        config.lnb.lo2 = lnb_config_ex->lo2;
        config.lnb.sw_point =  lnb_config_ex->sw_point;
        status =  STORAGE_API_PutLNBConfig(&config, nvram_index);
    }

    EPGE_DBG(("ENGAPIStorageSetLNBConfig status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetLNBConfig "));
    return status;
}
#endif

STATUS ENGAPIStorageGetLNBConnectionConfig(_out_ STORAGE_LNB_CONNECTION_CONFIG_INFO* lnb_connection_config)
{
    STATUS status = ERROR;
    NVRAM_LNB_CONNECTION_CONFIG nv_connection_config = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageGetLNBConnectionConfig"));

    if(NULL != lnb_connection_config)
    {
        status = STORAGE_API_GetLNBConnectionConfig(&nv_connection_config);
        if (OK == status)
        {
            lnb_connection_config->connection_type = nv_connection_config.lnb_connection_type;
            lnb_connection_config->are_tuners_looped = nv_connection_config.are_tuners_looped;
            EPGE_DBG(("ENGAPIStorageGetLNBConnectionConfig:LNB Connection Type = %d, Are tuners Looped? = %d ",lnb_connection_config->connection_type,lnb_connection_config->are_tuners_looped));
        }
    }

    EPGE_DBG(("ENGAPIStorageGetLNBConnectionConfig status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetLNBConnectionConfig"));
    return status;
}

STATUS ENGAPIStorageSetLNBConnectionConfig(_in_ STORAGE_LNB_CONNECTION_CONFIG_INFO* lnb_connection_config)
{
    STATUS status = ERROR;
    NVRAM_LNB_CONNECTION_CONFIG nv_connection_config = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageSetLNBConnectionConfig"));

    if (NULL != lnb_connection_config)
    {
        nv_connection_config.lnb_connection_type = lnb_connection_config->connection_type;
        nv_connection_config.are_tuners_looped = lnb_connection_config->are_tuners_looped;
        APISetCoreConfigParam(TUNER_LOOP_THROUGH_STATUS,(TAG)((ULONG)nv_connection_config.are_tuners_looped));
        status = STORAGE_API_PutLNBConnectionConfig(&nv_connection_config);
    }

    EPGE_DBG(("ENGAPIStorageSetLNBConnectionConfig status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetLNBConnectionConfig"));
    return status;
}

/*  Gets the total number of lnb configuration stored in the NVRAM */
STATUS ENGAPIStorageGetTotalLNBConfig(_out_ USHORT *num_of_lnb_config)
{
    STATUS              status = OK ;

    EPGE_ENTRY_DBG(("ENGAPIStorageGetTotalLNBConfig "));

    *num_of_lnb_config = EPGE_NV_MAX_LNB_CONFIG;

    EPGE_DBG(("ENGAPIStorageSetActiveNumOfLNBConfig TotalLNBConfig[%d]",
        *num_of_lnb_config));

    EPGE_EXIT_DBG(("ENGAPIStorageGetTotalLNBConfig "));
    return status;
}

/*  Gets the Network configuration from NVRAM */
STATUS ENGAPIStorageGetNetworkConfig(_in_ USHORT nvram_index,
    _out_ NETWORK_CONFIG* net_config)
{
    STATUS status = ERROR;
    NVRAM_NETWORK_CONFIG config = {0};
    CLIENT_NETWORK_INFO client_net_info = {{0}};

    EPGE_ENTRY_DBG(("ENGAPIStorageGetNetworkConfig"));

    if (!net_config)
    {
        EPGE_ERROR_DBG(("ENGAPIStorageGetNetworkConfig: NULL Input Parameter"));
        EPGE_EXIT_DBG(("ENGAPIStorageGetNetworkConfig "));
        return status;
    }

    status =  STORAGE_API_GetNetworkConfig(&config, nvram_index);
    if (status == OK)
    {
        net_config->network_id = config.network_id;
        net_config->transport_stream.ts_delivery_descriptor = config.tuning_data;
        if (TRANSPORTSTREAM_GetEntryPointType() != IP_DELIVERY_TAG)
        {
            status = CLIENT_GetClientNetworkInfo(config.network_id, &client_net_info);
            if (status == OK)
            {
                net_config->num_network_ts = client_net_info.num_transponder;
                APIStrnCpy(net_config->network_name, client_net_info.network_name, EPGE_NV_MAX_SATELLITE_NAME);
                net_config->is_home_nw = ONSIM_IsHomeSatelliteNetwork(net_config->network_id);
            }
        }
    }

    EPGE_DBG(("ENGAPIStorageGetNetworkConfig status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetNetworkConfig "));
    return status;
}

/*  Sets the Network config to the NVRAM */
STATUS ENGAPIStorageSetNetworkConfig(_in_ USHORT nvram_index,
    _in_ NETWORK_CONFIG *net_config)
{
    STATUS status = ERROR;
    NVRAM_NETWORK_CONFIG config = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageSetNetworkConfig"));

    if (net_config != NULL)
    {
        config.network_id = net_config->network_id;
        config.tuning_data = net_config->transport_stream.ts_delivery_descriptor;

        status =  STORAGE_API_PutNetworkConfig(&config, nvram_index);
    }

    EPGE_DBG(("ENGAPIStorageSetNetworkConfig status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetNetworkConfig "));
    return status;
}

/*  Gets the Network Info from NVRAM */
STATUS ENGAPIStorageGetNetworkInfo(_in_ USHORT nvram_index, _out_ NETWORK_INFO* net_info)
{
    NVRAM_NETWORK_INFO      info            =   {0};
    CLIENT_NETWORK_INFO     info_cable      =   {{0}};
    STATUS                  status          =   ERROR;

    EPGE_ENTRY_DBG(("ENGAPIStorageGetNetworkInfo"));

    if (net_info != NULL)
    {
        switch (net_info->network_info_type)
        {
            case NETWORK_TYPE_SATELLITE:
            {
                status = STORAGE_API_GetNetworkInfo(&info, nvram_index);
                if (status == OK)
                {
                    net_info->network.satellite_network_info.diseqc_mode = info.diseqc_mode;
                    net_info->network.satellite_network_info.network_config.network_id = info.network_id;
                    ENGAPIStorageGetNetworkConfig(info.index,
                            &(net_info->network.satellite_network_info.network_config));
                    ENGAPIStorageGetLNBConfig(info.index,
                            &(net_info->network.satellite_network_info.lnb_config));
                    net_info->network.satellite_network_info.info_index = nvram_index;
                }
                break;
            }
            case NETWORK_TYPE_PRESET_CABLE:
            {
                status = CLIENT_GetClientNetworkInfoByIndex(nvram_index, &info_cable);
                if (status == OK)
                {
                    net_info->network.preset_cable_network_info.network_config.network_id = info_cable.network_id;
                    net_info->network.preset_cable_network_info.network_config.transport_stream.ts_delivery_descriptor =
                        info_cable.tuning_data;
                    net_info->network.preset_cable_network_info.network_config.num_network_ts = info_cable.num_transponder;
                    APIStrnCpy(net_info->network.preset_cable_network_info.network_config.network_name, info_cable.network_name, EPGE_NV_MAX_SATELLITE_NAME);
                }
                break;
            }

            case NETWORK_TYPE_TERRESTRIAL:
            case NETWORK_TYPE_ISDB_TERRESTRIAL:
#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
            case NETWORK_TYPE_ATSC_TERRESTRIAL:
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */
            {
                status = CLIENT_GetNetworkSearchInfo(net_info->network_info_type, nvram_index, net_info);
                break;
            }

            default:
                break;
        }
    }

    EPGE_DBG(("ENGAPIStorageGetNetworkInfo status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetNetworkInfo "));
    return status;
}

/*  Sets the Network Info to the NVRAM */
STATUS ENGAPIStorageSetNetworkInfo(_in_ USHORT nvram_index, _in_ NETWORK_INFO* net_info)
{
    NVRAM_NETWORK_INFO      info            = {0};
    STATUS                  status          = ERROR;
    USHORT                  port_no        = 0;
#ifdef FEATURE_AMS
    NETWORK_CONFIG          ams_config      = {{{0}}};
    AMS_DATA_BUCKET         ams_data        = {{0}};
    STATUS                  ams_status      = ERROR;
#endif

    EPGE_ENTRY_DBG(("ENGAPIStorageSetNetworkInfo"));

    if (net_info != NULL)
    {
        if (net_info->network_info_type == NETWORK_TYPE_SATELLITE)
        {
#ifdef FEATURE_DUAL_SATCR
            port_no = GetLNBConfigPortNumber(nvram_index);
#elif COEXIST_SATCR4UB_AND_SATCR24UB
            port_no = GetPortNumberBasedOnSatCRMode();
#endif
            EPGE_DBG(("ENGAPIStorageSetNetworkInfo: PORT_NUMBER = %u",port_no));
            status =  STORAGE_API_SetLNBConfigEx(nvram_index, &(net_info->network.satellite_network_info.lnb_config),
                net_info->network.satellite_network_info.network_config.transport_stream.ts_delivery_descriptor.network.satellite.orbital_position,
                net_info->network.satellite_network_info.network_config.transport_stream.ts_delivery_descriptor.network.satellite.west_east_flag,
            net_info->network.satellite_network_info.diseqc_mode,port_no);

            if (status == OK)
            {
#ifdef FEATURE_AMS
                ams_status = ENGAPIStorageGetNetworkConfig(nvram_index, &ams_config);
                ams_status |= STORAGE_API_GetNetworkInfo(&info, nvram_index);

                if (OK == ams_status)
                {
                    ams_data.data_set.satellite_lnb_data.prev_orbital_position = ams_config.transport_stream.ts_delivery_descriptor.network.satellite.orbital_position;
                    ams_data.data_set.satellite_lnb_data.prev_west_east_flag   = ams_config.transport_stream.ts_delivery_descriptor.network.satellite.west_east_flag;
                    ams_data.data_set.satellite_lnb_data.prev_diseqc_mode      = info.diseqc_mode;
                }
#endif

                info.diseqc_mode = net_info->network.satellite_network_info.diseqc_mode;
                info.network_id = net_info->network.satellite_network_info.network_config.network_id;
                info.index = nvram_index;

                status = ENGAPIStorageSetNetworkConfig(nvram_index, &(net_info->network.satellite_network_info.network_config));
                status |= ENGAPIStorageSetLNBConfig(nvram_index, &(net_info->network.satellite_network_info.lnb_config));
                status |=  STORAGE_API_PutNetworkInfo(&info, nvram_index);
#ifdef FEATURE_AMS
                if ((OK == status) && (OK == ams_status))
                {
                    ams_data.ams_log_info.data_type = AMS_DATA_TYPE_LNB_SAT_CONFIG_SETTING;
                    ams_data.ams_log_info.action_id = AMS_ACTION_ID_CHANGED;
                    ams_data.data_set.satellite_lnb_data.curr_orbital_position = net_info->network.satellite_network_info.network_config.transport_stream.ts_delivery_descriptor.network.satellite.orbital_position;
                    ams_data.data_set.satellite_lnb_data.curr_west_east_flag   = net_info->network.satellite_network_info.network_config.transport_stream.ts_delivery_descriptor.network.satellite.west_east_flag;
                    ams_data.data_set.satellite_lnb_data.curr_diseqc_mode      = net_info->network.satellite_network_info.diseqc_mode;
                    ams_status = AMSDATA_MakePayloadAndLog(&ams_data);
                    EPGE_DBG(("ENGAPIStorageSetNetworkInfo: AMSDATA_MakePayloadAndLog:status[%d]", ams_status));
                }
#endif

            }
            else
            {
                switch  (status)
                {
                    case NOT_OK:
                    case PARAMETER_ERROR :
                    case UNSUPPORTED_MODE :
                    case INVALID_PARAMETER :
                    case FEATURE_NOT_SUPPORTED :
                    case HARDWARE_RESTRICTION :

                        status =  ILLEGAL_PARAMETER;
                        break;

                    default:
                        break;

                }
            }
        }
    }

    EPGE_DBG(("ENGAPIStorageSetNetworkInfo status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetNetworkInfo "));
    return status;
}

/*  Gets the total number of Network Info stored in the NVRAM */
STATUS ENGAPIStorageGetTotalNetworkInfo(_out_ USHORT *num_of_network_info,
    _in_ USHORT nw_info_type)
{
    STATUS              status      = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIStorageGetTotalNetworkInfo"));

    if (num_of_network_info != NULL)
    {
        status = OK;
        switch(nw_info_type)
        {
            case NETWORK_TYPE_SATELLITE:
            case NETWORK_TYPE_PRESET_CABLE:
        *num_of_network_info = EPGE_NV_MAX_NETWORK_INFO;
                break;
            case NETWORK_TYPE_CABLE:
                status = ERROR;
                break;

            case NETWORK_TYPE_TERRESTRIAL:
            case NETWORK_TYPE_ISDB_TERRESTRIAL:
#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
            case NETWORK_TYPE_ATSC_TERRESTRIAL:
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */
            {
                status = CLIENT_GetNetworkSearchInfoCount(nw_info_type, num_of_network_info);
                break;
            }
        }
    }
    EPGE_DBG(("ENGAPIStorageGetTotalNetworkInfo status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetTotalNetworkInfo "));

    return status;
}

STATUS ENGAPIStorageGetScartControl(_out_ PERSISTENT_SCART_CONTROL *scart_control)
{
    STATUS              status              = ERROR;
    NVRAM_SCART_SETTINGS   nvram_scart_settings   = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageGetScartControl"));
    if (scart_control != NULL)
    {
        status =  STORAGE_API_GetScartSettings(&nvram_scart_settings);

        EPGE_DBG((" STORAGE_API_GetScartSettings Status = %d ", status));

        if (status == OK)
        {
            scart_control->vcr_screen_format = nvram_scart_settings.vcr_pin8_level;
            scart_control->tv_screen_format = nvram_scart_settings.tv_pin8_level;
            scart_control->vcr_video_format = nvram_scart_settings.vcr_video_format;
            scart_control->tv_video_format = nvram_scart_settings.tv_video_format;

            EPGE_DBG(("ENGAPIStorageGetScartControl vcr_screen_format [%d] "
                "tv_screen_format [%d] vcr_video_format[%d] tv_video_format[%d]",
                scart_control->vcr_screen_format,scart_control->tv_screen_format,
                scart_control->vcr_video_format,scart_control->tv_video_format));
        }
    }

    EPGE_DBG(("ENGAPIStorageGetScartControl status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetScartControl "));

    return status;
}

STATUS ENGAPIStorageSetScartControl(_in_ PERSISTENT_SCART_CONTROL *scart_control)
{
    STATUS status = ERROR;
    BOOLEAN update_nvram = FALSE;
    NVRAM_SCART_SETTINGS nvram_scart_settings = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageSetScartControl"));

    status =  STORAGE_API_GetScartSettings(&nvram_scart_settings);
    EPGE_DBG((" STORAGE_API_GetScartSettings Status = %d ", status));

    if ((scart_control != NULL) && (status == OK))
    {
        EPGE_DBG(("ENGAPIStorageSetScartControl commit_mask [0x%x]",
            scart_control->commit_mask));

        if (COMMIT_SCREEN_FORMAT_MASK & scart_control->commit_mask)
        {
            EPGE_DBG(("ENGAPIStorageSetScartControl vcr_screen_format "
                "[%d] tv_screen_format [%d] ", scart_control->vcr_screen_format,
                scart_control->tv_screen_format));

            status = APISetScartPin8((SCART_PIN8_LEVELS)scart_control->vcr_screen_format,
                (SCART_PIN8_LEVELS)scart_control->tv_screen_format);
            EPGE_DBG(("ENGAPIStorageSetScartControl APISetScartPin8 status [%d]", status));

            if (status == OK)
            {
                nvram_scart_settings.vcr_pin8_level = scart_control->vcr_screen_format;
                nvram_scart_settings.tv_pin8_level  = scart_control->tv_screen_format;
                update_nvram = TRUE;
            }
        }

        if ((status == OK) && (COMMIT_VIDEO_FORMAT_MASK & scart_control->commit_mask))
        {
            EPGE_DBG(("ENGAPIStorageSetScartControl  vcr_video_format[%d] tv_video_format[%d]",
                scart_control->vcr_video_format,scart_control->tv_video_format));

            status = APISetScartVideoFormat((SCART_VIDEO_FORMATS)scart_control->vcr_video_format,
                (SCART_VIDEO_FORMATS)scart_control->tv_video_format);
            EPGE_DBG(("ENGAPIStorageSetScartControl APISetScartVideoFormat status [%d]", status));

            if (status == OK)
            {
                nvram_scart_settings.vcr_video_format = scart_control->vcr_video_format;
                nvram_scart_settings.tv_video_format  = scart_control->tv_video_format;
                update_nvram = TRUE;
            }
        }

        if (update_nvram)
        {
            status =  STORAGE_API_PutScartSettings(&nvram_scart_settings);
            EPGE_DBG((" STORAGE_API_PutScartSettings Status = %d ", status));
        }
    }

    EPGE_DBG(("ENGAPIStorageSetScartControl status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetScartControl"));
    return status;
}

STATUS ENGAPIStorageGetScartScreenFormat(_in_  USHORT device_type,
    _out_ SCART_PIN8_LEVELS* screen_format)
{
    STATUS                  status          = ERROR;
    NVRAM_SCART_SETTINGS    scart_settings  = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageGetScartScreenFormat "));

    if (screen_format != NULL)
    {
        status =  STORAGE_API_GetScartSettings(&scart_settings);

        if (status == OK)
        {
            switch(device_type)
            {
                case SCART_DEVICE_TYPE_VCR:
                    *screen_format  = (SCART_PIN8_LEVELS)scart_settings.vcr_pin8_level;
                    break;

                case SCART_DEVICE_TYPE_TV:
                    *screen_format  = (SCART_PIN8_LEVELS)scart_settings.tv_pin8_level;
                    break;

                default:
                    status = ERROR;
               break;
            }
        }
    }
    EPGE_DBG((" ENGAPIStorageGetScartScreenFormat status = %d", status));

    EPGE_EXIT_DBG(("ENGAPIStorageGetScartScreenFormat "));
    return status;
}

STATUS ENGAPIStorageSetScartScreenFormat(_in_ USHORT device_type,
    _in_ SCART_PIN8_LEVELS screen_format)
{
    STATUS                  status          = ERROR;
    NVRAM_SCART_SETTINGS    scart_settings  = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageSetScartScreenFormat "));

    status =  STORAGE_API_GetScartSettings(&scart_settings);

    if (status == OK)
    {
        switch(device_type)
        {
            case SCART_DEVICE_TYPE_VCR:
                scart_settings.vcr_pin8_level   = screen_format;
                break;

            case SCART_DEVICE_TYPE_TV:
                scart_settings.tv_pin8_level    = screen_format;
                break;
        }

        status = APISetScartPin8 ((SCART_PIN8_LEVELS)scart_settings.vcr_pin8_level,
            (SCART_PIN8_LEVELS)scart_settings.tv_pin8_level);

        if (status== OK)
        {
            status =  STORAGE_API_PutScartSettings(&scart_settings);
        }
    }
    EPGE_DBG((" ENGAPIStorageSetScartScreenFormat status = %d", status));

    EPGE_EXIT_DBG(("ENGAPIStorageSetScartScreenFormat "));
    return status;
}

STATUS ENGAPIStorageGetScartVideoFormat(_in_   USHORT device_type,
    _out_ SCART_VIDEO_FORMATS* video_format)
{
    STATUS                  status  =   ERROR;
    NVRAM_SCART_SETTINGS    scart_settings = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageGetScartVideoFormat "));

    if (video_format != NULL)
    {
        status =  STORAGE_API_GetScartSettings(&scart_settings);

        if (status == OK)
        {
            switch(device_type)
            {
                case SCART_DEVICE_TYPE_VCR:
                    *video_format  = (SCART_VIDEO_FORMATS)scart_settings.vcr_video_format;
                    break;

                case SCART_DEVICE_TYPE_TV:
                    *video_format  = (SCART_VIDEO_FORMATS)scart_settings.tv_video_format;
                    break;

                default:
                    status = ERROR;
            }
        }
    }
    EPGE_DBG((" ENGAPIStorageGetScartVideoFormat status = %d", status));

    EPGE_EXIT_DBG(("ENGAPIStorageGetScartVideoFormat "));
    return status;
}

STATUS ENGAPIStorageSetScartVideoFormat(_in_ USHORT device_type,
    _in_ SCART_VIDEO_FORMATS video_format)
{
    STATUS                  status          = ERROR;
    NVRAM_SCART_SETTINGS    scart_settings  = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageSetScartVideoFormat "));

    status =  STORAGE_API_GetScartSettings(&scart_settings);

    if (status == OK)
    {
        switch(device_type)
        {
            case SCART_DEVICE_TYPE_VCR:
                scart_settings.vcr_video_format = video_format;
                break;

            case SCART_DEVICE_TYPE_TV:
                scart_settings.tv_video_format  = video_format;
                break;
        }

        status = APISetScartVideoFormat((SCART_VIDEO_FORMATS)scart_settings.vcr_video_format,
            (SCART_VIDEO_FORMATS)scart_settings.tv_video_format);

        if (status == OK)
        {
            status =  STORAGE_API_PutScartSettings(&scart_settings);
        }
    }
    EPGE_DBG((" ENGAPIStorageSetScartVideoFormat status = %d",status));

    EPGE_EXIT_DBG(("ENGAPIStorageSetScartVideoFormat "));
    return status;
}

#ifdef FEATURE_HDSUPPORT
STATUS ENGAPIStorageGetHDControl(_out_ PERSISTENT_HD_CONTROL *hd_control)
{
    STATUS              status              = ERROR;
    NVRAM_HD_SETTINGS   nvram_hd_settings   = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageGetHDControl"));

    if (hd_control != NULL)
    {
        status =  STORAGE_API_GetHDSettings(&nvram_hd_settings);

        if (status == OK)
        {
            hd_control->screen_horizontal_offset = nvram_hd_settings.screen_horizontal_offset;
            hd_control->screen_vertical_offset   = nvram_hd_settings.screen_vertical_offset  ;

        }
    }
    EPGE_DBG(("ENGAPIStorageGetHDControl status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetHDControl "));

    return status;
}

STATUS ENGAPIStorageSetHDControl(_in_ PERSISTENT_HD_CONTROL *persistent_hd_control)
{
    STATUS              status              = ERROR;
    NVRAM_HD_SETTINGS   nvram_hd_settings   = {0};
    EPGE_ENTRY_DBG(("ENGAPIStorageSetHDControl"));

    if (persistent_hd_control != NULL)
    {
        /* We have to keep all other properties of HD settings, other than HD control, intact */
        status =  STORAGE_API_GetHDSettings(&nvram_hd_settings);
        if (status == OK)
        {
            status = HIDEF_SetHDControlPropertiesWithCore(persistent_hd_control);
            if (status == OK)
            {
                nvram_hd_settings.screen_horizontal_offset  = persistent_hd_control->screen_horizontal_offset;
                nvram_hd_settings.screen_vertical_offset    = persistent_hd_control->screen_vertical_offset  ;
                status =  STORAGE_API_PutHDSettings(&nvram_hd_settings);
            }
        }
    }

    EPGE_DBG(("ENGAPIStorageSetHDPort status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetHDControl "));

    return status;
}

STATUS ENAPIStoragePutPbitDCVideoMode(_in_ UBYTE video_mode)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENAPIStoragePutPbitDCVideoMode"));

    status = STORAGE_API_PutPbitDCVideoMode(video_mode);

    EPGE_DBG(("ENAPIStoragePutPbitDCVideoMode status[%d]", status));
    EPGE_EXIT_DBG(("ENAPIStoragePutPbitDCVideoMode "));

    return status;
}

STATUS ENAPIStorageGetPbitDCVideoMode(_out_ UBYTE *video_mode)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENAPIStorageGetPbitDCVideoMode"));

    status = STORAGE_API_GetPbitDCVideoMode(video_mode);

    EPGE_DBG(("ENAPIStorageGetPbitDCVideoMode status[%d]", status));
    EPGE_EXIT_DBG(("ENAPIStorageGetPbitDCVideoMode "));

    return status;
}

STATUS ENGAPIStorageGetHDPort(_out_ PERSISTENT_HD_PORT *hd_port)
{
    STATUS              status              = ERROR;
    NVRAM_HD_SETTINGS   nvram_hd_settings   = {0};
    BOOLEAN             enabled             = FALSE;
    UBYTE  port_type = 0;

    EPGE_ENTRY_DBG(("ENGAPIStorageGetHDPort"));
    if (hd_port != NULL)
    {
        status =  STORAGE_API_GetHDSettings(&nvram_hd_settings);
        EPGE_DBG((" STORAGE_API_GetHDSettings Status = %d ", status));

        if (status == OK)
        {
            status = APIGetAVOutputPortStatus(hd_port->port_type, &enabled);
            hd_port->enabled            = enabled;
            port_type = hd_port->port_type;
            FillHDPortFromNVHDsettings(hd_port, &nvram_hd_settings);
            hd_port->port_type = port_type;
         }
    }

    EPGE_DBG(("ENGAPIStorageGetHDPort status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetHDPort "));

    return status;
}

STATUS ENGAPIStorageSetHDPort(_in_ PERSISTENT_HD_PORT *hd_port)
{
    STATUS              status              = ERROR;
    NVRAM_HD_SETTINGS   nvram_hd_settings   = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageSetHDPort"));

    if (hd_port != NULL)
    {
        /* We have to keep all other properties of HD settings, other than HD port, intact */
        status =  STORAGE_API_GetHDSettings(&nvram_hd_settings);
        if (status == OK)
        {
            if (hd_port->commit_mask & COMMIT_PORT_TYPE_MASK)
            {
                nvram_hd_settings.port_type         = hd_port->port_type;
            }
            if (hd_port->commit_mask & COMMIT_ACTIVE_VIDEO_MODE_MASK)
            {
                nvram_hd_settings.active_video_mode = hd_port->active_video_mode;
            }
            if (hd_port->commit_mask & COMMIT_PREF_VIDEO_MODE_MASK)
            {
                memcpy(nvram_hd_settings.pref_res, hd_port->pref_res, EPGE_NV_MAX_USER_VIDEO_MODES);
            }

            status =  STORAGE_API_PutHDSettings(&nvram_hd_settings);
        }
    }
    EPGE_DBG(("ENGAPIStorageSetHDPort status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetHDPort "));

    return status;
}

STATUS ENGAPIStorageSetActiveVideoOutputPorts(USHORT video_port_mask)
{
    STATUS status = ERROR;
    NVRAM_ACTIVE_VIDEO_OUTPUT_PORT nv_video_ports = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageSetActiveVideoOutputPorts"));

    status = STORAGE_API_GetActiveVideoOutputPorts(&nv_video_ports);
    if (OK == status)
    {
        nv_video_ports.port_mask = video_port_mask;
        status = STORAGE_API_SetActiveVideoOutputPorts(&nv_video_ports);
        if (OK == status)
        {
            status = STORAGE_SetPortProperties();
        }
    }

    EPGE_DBG(("ENGAPIStorageSetActiveVideoOutputPorts: status= %d",status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetActiveVideoOutputPorts"));

    return status;
}

STATUS ENGAPIStorageGetActiveVideoOutputPorts(USHORT *video_port_mask)
{
    STATUS status = ERROR;
    NVRAM_ACTIVE_VIDEO_OUTPUT_PORT nv_video_ports = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageGetActiveVideoOutputPorts"));

    status = STORAGE_API_GetActiveVideoOutputPorts(&nv_video_ports);
    *video_port_mask = nv_video_ports.port_mask;

    EPGE_DBG(("ENGAPIStorageGetActiveVideoOutputPorts: video_port_mask = %x, status= %d",*video_port_mask,status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetActiveVideoOutputPorts"));
    return status;

}
#endif /* FEATURE_HDSUPPORT */

/* Gets the UserBandConfigList on to NVRAM */
STATUS ENGAPIStorageGetUserbandConfigList(_in_ SATCR_CONFIG* userband_config,
                                          _in_ UBYTE lnb_mode, _in_ USHORT satcr_idx)
{
    NVRAM_SATCR_CONFIG  satcr_config        = {0};
    STATUS              status              = ERROR;
    STATUS              actualUBStatus      = ERROR;
    USHORT              idx             = 0;
    USHORT              idy             = 0;
    NVRAM_GENERAL_SETTINGS general_settings     = {0};
    SATCR_DEVICE_INFO   *satcr_info    = NULL;
    USHORT              no_of_device   = 0;
    UBYTE               device_id   = 0;
    UBYTE               satcr_index    = 0;
    BOOLEAN             is_satcr        = FALSE;
    ULONG               frequency = 0;
    ULONG               actual_Userband_sequence[MAX_USERBAND] = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageGetUserbandConfigList"));
    EPGE_DBG(("ENGAPIStorageGetUserbandConfigList: satcr_idx = %u, lnb_mode = %u",satcr_idx,lnb_mode));
    if ((userband_config != NULL) && (ENGAPIStorageGetDeviceAndSATCRIdFromLNBMode(lnb_mode,
                            &device_id, &satcr_index, &is_satcr) == OK) && (is_satcr == TRUE))
    {
        status =  STORAGE_API_GetGeneralSettings(&general_settings);

        EPGE_DBG(("ENGAPIStorageGetUserbandConfigList status[%d] satcr_mode[%d]\
                    satcr_device[%d]", status, (general_settings.satcr_mode & 0xF0), satcr_index));

        /* Check if the queried SATCR's userband list is in NVRAM, if yes get it
           from NVRAM else get it from client.h */
        if ((status == OK) && (((general_settings.satcr_mode & 0xF0) >> 4) == satcr_index))
        {
            status =  STORAGE_API_GetSATCRConfig(&satcr_config, satcr_idx);
            EPGE_DBG(("ENGAPIStorageGetUserbandConfigList: status = %u",status));

            if (status == OK)
            {
                for(idx = 0; idx < MAX_USERBAND; ++idx)
                {
                    userband_config->frequency[idx]      = satcr_config.frequency[idx];
                    userband_config->userbandnumber[idx] = satcr_config.user_band[idx];
                    userband_config->tuner_id[idx]       = satcr_config.tuner_id[idx];
                    EPGE_DBG(("ENGAPIStorageGetUserbandConfigList: idx = %u, "
                        "frequency = %lu, userbandnumber = %u, tuner_id = %u",idx,userband_config->frequency[idx],userband_config->userbandnumber[idx],userband_config->tuner_id[idx]));
                }
            }
        }
        else
        {
            status = CLIENT_GetSATCRDevicesInfo(&satcr_info, &no_of_device);
            if ((status == OK) && (satcr_info != NULL) && (no_of_device != 0))
            {
                /* Order varies on project. Choose the order */
                STORAGE_GetSATCRIndexbyDeviceId((device_id + 1), &satcr_index);

                for (idx = 0; idx < MAX_USERBAND; idx++)
                {
                    userband_config->frequency[idx] =
                            (satcr_info + satcr_index)->user_band_freq[idx];
                    userband_config->tuner_id[idx] =
                            (satcr_info + satcr_index)->freq_to_tuner_map[idx];
                    userband_config->userbandnumber[idx] = idx;
                }
            }

            if ((device_id + 1) == SUPER_SATCR_EN50607)
            {
                /*
                * the below implementatioin of converting OSD display order to device order
                * required only if the project having requirment to display the SATCR UB frequency
                * values in different order than the device order. otherwise not required.
                */
                actualUBStatus = CLIENT_GetSATCRActualUserBandSequence(actual_Userband_sequence);
                if((actualUBStatus == OK) && (actual_Userband_sequence[0] != 0))
                {
                    for (idx = 0; idx < MAX_USERBAND; idx++)
                    {
                        frequency = userband_config->frequency[idx];
                        for(idy = 0; idy < MAX_USERBAND; idy++)
                        {
                            if(frequency == actual_Userband_sequence[idy])
                            {
                                userband_config->userbandnumber[idx] = idy;
                                break;
                            }
                        }
                    }
                }
            }
        }
    }
    else
    {
       /* do nothing or error */
       status = ERROR;
    }
    EPGE_DBG(("ENGAPIStorageGetUserbandConfigList status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetUserbandConfigList "));
    return status;
}


/* Stores the UserBandConfigList on to NVRAM */
STATUS ENGAPIStorageSetUserbandConfigList(_in_ SATCR_CONFIG* userband_config,
                                                        _in_ USHORT satcr_idx)
{
    STATUS              status          = ERROR;
    USHORT              nvram_index         = 0;
    NVRAM_SATCR_CONFIG  satcr_config    = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageSetUserbandConfigList"));

    if (userband_config != NULL)
    {
        status =  STORAGE_API_GetSATCRConfig(&satcr_config, satcr_idx);
        EPGE_DBG(("ENGAPIStorageSetUserbandConfigList: status = %u",status));

        if (status == OK)
        {
            for(nvram_index = 0; nvram_index < MAX_USERBAND; ++nvram_index)
            {
                satcr_config.user_band[nvram_index]  = userband_config->userbandnumber[nvram_index];
                satcr_config.frequency[nvram_index]  = userband_config->frequency[nvram_index];
                EPGE_DBG(("ENGAPIStorageSetUserbandConfigList: nvram_index = %u,tuner id[%u] userbandnumber = %u, frequency = %lu",nvram_index,satcr_config.tuner_id[nvram_index],satcr_config.user_band[nvram_index],satcr_config.frequency[nvram_index]));
            }
            status =  STORAGE_API_PutSATCRConfig(&satcr_config, satcr_idx);
            EPGE_DBG(("ENGAPIStorageSetUserbandConfigList: status = %u",status));
        }
    }
    EPGE_DBG(("ENGAPIStorageSetUserbandConfigList status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetUserbandConfigList "));

    return status;
}

/* Gets the ActiveUserbandInfo which is set */
STATUS ENGAPIStorageGetActiveUserbandInfo(_in_ UBYTE tuner_id,
                    _in_ USERBAND_CONFIG* userband_config, _in_ USHORT satcr_idx)
{
    USHORT                  nvram_index         = 0;
    STATUS                  status          = ERROR;
    NVRAM_SATCR_CONFIG      satcr_config    = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageGetActiveUserbandInfo"));
    status = STORAGE_API_GetSATCRConfig(&satcr_config, satcr_idx);
    EPGE_DBG(("ENGAPIStorageGetActiveUserbandInfo status[%d]", status));
    if ( status == OK)
    {
       status = ERROR;
        for(nvram_index = 0; nvram_index < MAX_USERBAND; ++nvram_index)
        {
            if (satcr_config.tuner_id[nvram_index] == (tuner_id + 1))
            {
                userband_config->frequency        = satcr_config.frequency[nvram_index];
                userband_config->userbandnumber   = satcr_config.user_band[nvram_index];
                status = OK;
                EPGE_DBG(("ENGAPIStorageGetActiveUserbandInfo nvram_index[%d], "
                    "frequency = %lu,userbandnumber = %u", nvram_index,userband_config->frequency,userband_config->userbandnumber));
                break;
            }
        }
    }
    EPGE_DBG(("ENGAPIStorageGetActiveUserbandInfo status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetActiveUserbandInfo "));
    return status;
}

STATUS ENGAPIStorageSetSatCrConfig(_in_ USHORT nv_index, _in_ NETWORK_CONFIG *config)
{
    STATUS                  status              = ERROR;

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_SATCR_CONFIG      satcr_config        = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageSetSatCrConfig"));

    if((NULL != config) && (nv_index < EPGE_NV_SATCR_CONFIG) &&
        (OK == STORAGE_API_GetSATCRConfig(&satcr_config, nv_index)))
    {
        satcr_config.client_network_index = (config->network_id - 1);
        status = STORAGE_API_PutSATCRConfig(&satcr_config, nv_index) ;
    }

    EPGE_DBG(("ENGAPIStorageSetSatCrConfig status[%d], nv_index =%u,"
        "satcr_config.client_network_index = %u", status,nv_index,satcr_config.client_network_index));
    EPGE_EXIT_DBG(("ENGAPIStorageSetSatCrConfig "));
#endif

    return status;
}


STATUS ENGAPIStorageGetSatCrConfig(_in_ USHORT nv_index, _out_ NETWORK_CONFIG *config)
{
    STATUS                  status              = ERROR;

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_SATCR_CONFIG      satcr_config        = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageGetSatCrConfig"));

    if ((NULL != config) && (nv_index < EPGE_NV_SATCR_CONFIG)
        && (OK == STORAGE_API_GetSATCRConfig(&satcr_config, nv_index)))
    {
        status = ENGAPIOnSimGetClientNetworkConfigByIndex(satcr_config.client_network_index, config);
    }
    EPGE_DBG(("ENGAPIStorageGetSatCrConfig status[%d], nv_index = %u, "
        "satcr_config.client_network_index = %u", status, nv_index, satcr_config.client_network_index));
    EPGE_EXIT_DBG(("ENGAPIStorageGetSatCrConfig "));
#endif

    return status;
}

/* Sets the ActiveUserbandInfo which is set */
STATUS ENGAPIStorageSetActiveUserbandConfigList(_in_ UBYTE tuner_id,
    _in_ USERBAND_CONFIG* userband_config, _in_ USHORT satcr_idx)
{
    STATUS                  status          = ERROR;
    STATUS                  actualUBStatus  = ERROR;
    NVRAM_SATCR_CONFIG      satcr_config    = {0};
    USERBAND_CONFIG         curr_active_userband = {0};
    USHORT                  nvram_index         = 0;
    ULONG               actual_Userband_sequence[MAX_USERBAND] = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageSetActiveUserbandConfigList"));
    actualUBStatus = CLIENT_GetSATCRActualUserBandSequence(actual_Userband_sequence);
    status = STORAGE_SetSatCRUserBandInfo(tuner_id, userband_config, satcr_idx);
    if (status == OK)
    {
        status =  STORAGE_API_GetSATCRConfig(&satcr_config, satcr_idx);
        EPGE_DBG(("ENGAPIStorageSetActiveUserbandConfigList status[%d], "
           "tuner_id = %u, satcr_idx = %u", status, tuner_id, satcr_idx));

        if (status == OK)
        {
            status = ENGAPIStorageGetActiveUserbandInfo(tuner_id, &curr_active_userband, satcr_idx);
            if (status == OK)
            {
               if(actualUBStatus == OK)
               {
                   for(nvram_index = 0; nvram_index < MAX_USERBAND; ++nvram_index)
                   {
                       if(satcr_config.tuner_id[nvram_index] == (tuner_id + 1))
                       {
                           satcr_config.tuner_id[nvram_index] = 0 ;
                           break;
                       }
                   }
               }
               else
               {
                   satcr_config.tuner_id[curr_active_userband.userbandnumber] = 0 ;
               }
            }
            if(actualUBStatus == OK)
            {
                for(nvram_index = 0; nvram_index < MAX_USERBAND; ++nvram_index)
                {
                   if(satcr_config.frequency[nvram_index] == userband_config->frequency)
                   {
                       satcr_config.tuner_id[nvram_index] = tuner_id + 1;
                       break;
                    }
                }
            }
            else
            {
                satcr_config.tuner_id[userband_config->userbandnumber] = tuner_id + 1;
            }
            status =  STORAGE_API_PutSATCRConfig(&satcr_config, satcr_idx);
            EPGE_DBG(("ENGAPIStorageSetActiveUserbandConfigList status[%d]", status));
        }
    }
    EPGE_DBG(("ENGAPIStorageSetActiveUserbandConfigList status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetActiveUserbandConfigList "));
    return status;
}

/*  Gets the Audio Control values from Middleware which are stored in RAM/NVRAM */
STATUS ENGAPIStorageGetAudioControl(_out_ PERSISTENT_AUDIO_CONTROL *audio_control)
{
    STATUS status =   ERROR;
    BOOLEAN mute =   FALSE;
    NVRAM_AUDIO_CONTROL nvramdata ={0};
    AUDIO_PREFERENCE input_audio_preference = AUDIO_LANGUAGE_PREFERRED_OVER_TYPE;

    EPGE_ENTRY_DBG(("ENGAPIStorageGetAudioControl"));

    if (!audio_control)
    {
        EPGE_ERROR_DBG(("ENGAPIStorageGetAudioControl NULL Input Parameter"));
        EPGE_EXIT_DBG(("ENGAPIStorageGetAudioControl"));
        return status;
    }

    /* Get audio volume level from Middleware which is stored in RAM */
    status = ENGAPIStorageGetAudioVolume ((USHORT* )&(audio_control->volumeLevel));

    /* Get the default audio volume level from Middleware which is stored in CORE Nvram */
    status |= STORAGE_GetDefaultAudioVolume ((USHORT* )&(audio_control->defaultVolumeLevel));

    if (status == OK)
    {
        /* Get all three preferred langauges */
        STORAGE_GetPreferenceLanguage(LANG_TYPE_AUDIO, PREF1_LANG,
                &audio_control->prefAudioLang[0]);
        STORAGE_GetPreferenceLanguage(LANG_TYPE_AUDIO, PREF2_LANG,
                &audio_control->prefAudioLang[1]);
        STORAGE_GetPreferenceLanguage(LANG_TYPE_AUDIO, PREF3_LANG,
                &audio_control->prefAudioLang[2]);

        /* Get mute enabled/disabled status */
        status = ENGAPISystemGetMuteState(&mute);
        EPGE_DBG(("ENGAPIStorageGetAudioControl mute[%d]", mute));
    }

    if (status == OK)
    {
        if (mute == TRUE)
        {
            audio_control->muteEnabled = (UBYTE)1;
        }
        else
        {
            audio_control->muteEnabled = (UBYTE)0;
        }
    }

    if ( status == OK)
    {
        /*Check for Audio_Control support in NVRAM*/
        if (CLIENT_Audio_Control_Supported() == TRUE)
        {
            /* Get default Delay */
            status =  STORAGE_API_GetAudioControl(&nvramdata,(USHORT)audio_control->audioDeviceType);
            if (status == OK )
            {
                audio_control->defaultDelay = (nvramdata.audio_delay) * NVRAM_AUDIO_DELAY_CONVERSION_UNIT;
            }
        }
    }
    if (status == OK)
    {
        status = ENGAPIStorageGetAudioRouting((UBYTE* )&(audio_control->audioRouting));
    }

    if (status == OK)
    {
        status = ENGAPIStorageGetAudioPreference(&input_audio_preference);
        audio_control->inputAudioPreference = (UBYTE)input_audio_preference;
    }


    EPGE_DBG(("ENGAPIStorageGetAudioControl status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetAudioControl "));
    return status;
}

/*  Sets the Audio Control values in Middleware which will store in RAM/NVRAM */
STATUS ENGAPIStorageSetAudioControl(_in_ PERSISTENT_AUDIO_CONTROL* audio_control)
{
    STATUS status =   ERROR;
    NVRAM_AUDIO_CONTROL nvram_audio_control ={0};
#ifdef FEATURE_AMS
    STATUS ams_status = ERROR;
    PERSISTENT_AUDIO_CONTROL old_audio_control = {{{{0}}}};
    USHORT volume_level = 0;
#endif

    EPGE_ENTRY_DBG(("ENGAPIStorageSetAudioControl"));

    if (!audio_control)
    {
        EPGE_ERROR_DBG(("ENGAPIStorageSetAudioControl NULL Input Parameter"));
        EPGE_EXIT_DBG(("ENGAPIStorageSetAudioControl"));
        return status;
    }

    if ((COMMIT_VOLUME_MASK & audio_control->commitMask) ||
        (COMMIT_DEFAULT_VOLUME_MASK & audio_control->commitMask))
    {
#ifdef FEATURE_AMS
        ams_status = ENGAPIStorageGetAudioVolume(&(old_audio_control.volumeLevel));
        if ((ams_status == OK) && (audio_control->commitMask == COMMIT_VOLUME_MASK))
        {
            old_audio_control.commitMask |= COMMIT_VOLUME_MASK;
        }
#endif
       /* Set audio volume level to Middleware in RAM and
          unmute the volume if its in mute state */
        status = ENGAPIStorageSetAudioVolume(audio_control->volumeLevel, TRUE);
    }

    if (COMMIT_DEFAULT_VOLUME_MASK & audio_control->commitMask)
    {
#ifdef FEATURE_AMS
        ams_status = STORAGE_GetDefaultAudioVolume(&volume_level);
        if (ams_status == OK)
        {
            old_audio_control.defaultVolumeLevel = volume_level;
            old_audio_control.commitMask |= COMMIT_DEFAULT_VOLUME_MASK;
        }
#endif
        /* Set audio volume level to Middleware in NVRAM */
        status = STORAGE_SetDefaultAudioVolume(audio_control->defaultVolumeLevel);
    }

    if (COMMIT_PREF_AUDIO_LANG_MASK & audio_control->commitMask)
    {
        /* Set all three preferred langauges */
        STORAGE_SetPreferenceLanguage(LANG_TYPE_AUDIO, PREF1_LANG,
                &audio_control->prefAudioLang[0]);
        STORAGE_SetPreferenceLanguage(LANG_TYPE_AUDIO, PREF2_LANG,
                &audio_control->prefAudioLang[1]);
        STORAGE_SetPreferenceLanguage(LANG_TYPE_AUDIO, PREF3_LANG,
                &audio_control->prefAudioLang[2]);
        status = OK;
    }

    /* Read the mask values and store them appropriately */
    if ((COMMIT_MUTE_ENABLED_MASK & audio_control->commitMask ) ||
        (COMMIT_DEFAULT_VOLUME_MASK & audio_control->commitMask))
    {
        status = APISetMuteStatus(audio_control->muteEnabled);
    }

    if (COMMIT_DEFAULT_DELAY_MASK & audio_control->commitMask)
    {
#ifdef FEATURE_AMS
        ams_status =  STORAGE_API_GetAudioControl(&nvram_audio_control, (USHORT)audio_control->audioDeviceType);
        if (ams_status == OK)
        {
            old_audio_control.defaultDelay = nvram_audio_control.audio_delay;
            old_audio_control.commitMask |= COMMIT_DEFAULT_DELAY_MASK;
        }

#endif
        /*Check for Audio_Control support in NVRAM*/
        if (CLIENT_Audio_Control_Supported() == TRUE)
        {
            /* Set default Audio Delay */
            status =  STORAGE_API_SetAudioOutputDelay((
                STORAGE_DIGITAL_AUDIO_DEVICE)audio_control->audioDeviceType,
                audio_control->defaultDelay);

            if ( status == OK )
            {
                nvram_audio_control.audio_delay = (audio_control->defaultDelay)/
                    NVRAM_AUDIO_DELAY_CONVERSION_UNIT;
                status =  STORAGE_API_SetAudioControl(&nvram_audio_control,
                    (USHORT)audio_control->audioDeviceType);
            }
            else if (status == FEATURE_NOT_SUPPORTED)
            {
                status = OK;
            }
        }
    }

    if (COMMIT_AUDIO_ROUTING_MASK & audio_control->commitMask)
    {
        status = ENGAPIStorageSetAudioRouting(audio_control->audioRouting);
    }

    if (COMMIT_INPUT_AUDIO_PREFERENCE_MASK & audio_control->commitMask)
    {
        status = ENGAPIStorageSetAudioPreference((AUDIO_PREFERENCE)audio_control->inputAudioPreference);
    }

#ifdef FEATURE_AMS
    if (status == OK)
    {
        LogSoundSettingChange(&old_audio_control, audio_control);
    }
#endif

    EPGE_DBG(("ENGAPIStorageSetAudioControl status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetAudioControl"));

    return status;
}

#ifdef FEATURE_IP_SUPPORT

/*  Get the IPConfig Control from NVRAM */
STATUS ENGAPIStorageGetIPConfigControl (_out_ PERSISTENT_IPCONFIG_CONTROL* ip_config_control)
{
    USHORT nv_idx = 0;
    STATUS                  status      =   ERROR;
    NVRAM_IPCONFIG_CONTROL  nvram_ip    =   {0};
    BOOLEAN dev_type_match = FALSE; /* Set to true if the stored device_type matches to requested device_type */

    if (TRUE == CLIENT_IsIPConfigSupportEnabled())
    {
        if (ip_config_control != NULL)
        {
            while((nv_idx < EPGE_NV_IP_CONFIG) && (dev_type_match !=TRUE ))
            {
                /*the number of records(nv_idx) for IP config Control are increased to 2 for MULTI_IF_COEXISTENCE_SUPPORT.
                For projects which uses more than one interface, the Ex function shall be used. For other projects the
                default value nv_idx =0 is used.*/
                status =  STORAGE_API_GetIPConfigControl (&nvram_ip,nv_idx);
                if (status == OK)
                {
                    if((nvram_ip.device_type == ip_config_control->device_type) ||
                       IS_SINGLE_IF_SUPPORTED)
                    {
                        dev_type_match = TRUE;
                        ip_config_control->source = nvram_ip.source;

                        switch(ip_config_control->source)
                        {
                        case IP_SOURCE_DHCP:
                            /* All IP Parameters will be obtained through separete call
                               Because DHCP server can be up/down at any time, so
                               query the parameters when required */
                            break;

                        case IP_SOURCE_USER:
                            /* Get all the parameters from the NVRAM */
                            ip_config_control->version = nvram_ip.version;
                            memcpy(ip_config_control->ip_address, nvram_ip.ip_address, MAX_IP_ADDR_LEN);
                            memcpy(ip_config_control->subnet,  nvram_ip.subnet,  MAX_IP_ADDR_LEN);
                            memcpy(ip_config_control->gateway, nvram_ip.gateway, MAX_IP_ADDR_LEN);
                            memcpy(ip_config_control->pri_dns, nvram_ip.pri_dns, MAX_IP_ADDR_LEN);
                            memcpy(ip_config_control->sec_dns, nvram_ip.sec_dns, MAX_IP_ADDR_LEN);
                            break;

                        default:
                            EPGE_ERROR_DBG(("ENGAPIStorageGetIPConfigControl:Invalid IP Source"));
                            break;
                        }
                    }
                }
                nv_idx++;
            }
        }
    }
    else
    {
        status = ILLEGAL_FEATURE;
        EPGE_DBG((" ENGAPIStorageGetIPConfigControl:: CLIENT_IsIPConfigSupportEnabled returned False"));
    }

    if(dev_type_match !=TRUE)
    {
        status = ERROR;
        EPGE_ERROR_DBG((" ENGAPIStorageGetIPConfigControl:: The requested device type does not match with NVRAM stored data. "));
    }
    EPGE_DBG(("ENGAPIStorageGetIPConfigControl  status = %d", status));
    return status;
}

/*  Set the IPConfig Control to NVRAM     */
STATUS ENGAPIStorageSetIPConfigControl (_in_ PERSISTENT_IPCONFIG_CONTROL* ip_config_control)
{
    STATUS status = ERROR;
    NVRAM_IPCONFIG_CONTROL nvram_ip = {0};
    USHORT nv_idx = 0;
    BOOLEAN dev_type_match = FALSE; /* Set to true if the stored device_type matches to requested device_type */

    if (ip_config_control != NULL)
    {
        /*In case INVALID_DEV type is being sent from client, set the current network device
                type to avoid issue in IP config setting.*/
        if(IS_SINGLE_IF_SUPPORTED && (ip_config_control->device_type == INVALID_DEV))
        {
            ip_config_control->device_type = APIGetNWDevType();
        }

        while((nv_idx < EPGE_NV_IP_CONFIG) && (dev_type_match !=TRUE ))
        {
            status =  STORAGE_API_GetIPConfigControl (&nvram_ip,nv_idx);
            if (status == OK)
            {
                if((nvram_ip.device_type == ip_config_control->device_type) ||
                    IS_SINGLE_IF_SUPPORTED)
                {
                    dev_type_match = TRUE;
                    switch (ip_config_control->source)
                    {
                    case IP_SOURCE_DHCP:
                        status = APIDHCPControlEnable(TRUE);

                        if (status == OK)
                        {
                            /* Need to update only source value. So get the values  from NVRAM
                                and change source alone and set it to NVRAM */
                            nvram_ip.source = IP_SOURCE_DHCP;
                        }
                        break;

                    case IP_SOURCE_USER:
                        status = SetNetworkParameters(ip_config_control);
                        if (status == OK)
                        {
                            status = APIDHCPControlEnable(FALSE);

                            if (status == OK)
                            {
                                nvram_ip.source = IP_SOURCE_USER;
                                nvram_ip.version = ip_config_control->version;
                                memcpy(nvram_ip.ip_address, ip_config_control->ip_address, MAX_IP_ADDR_LEN);
                                memcpy(nvram_ip.subnet,  ip_config_control->subnet,  MAX_IP_ADDR_LEN);
                                memcpy(nvram_ip.gateway, ip_config_control->gateway, MAX_IP_ADDR_LEN);
                                memcpy(nvram_ip.pri_dns, ip_config_control->pri_dns, MAX_IP_ADDR_LEN);
                                memcpy(nvram_ip.sec_dns, ip_config_control->sec_dns, MAX_IP_ADDR_LEN);
                                nvram_ip.device_type = ip_config_control->device_type;
                            }
                        }
                        break;

                    default:
                        EPGE_ERROR_DBG((" ENGAPIStorageSetIPConfigControl Invalid IP Source"));
                        break;
                    }
                }

                if (status == OK)
                {
                    /*the number of records(nv_idx) for IP config Control are increased to 2 for MULTI_IF_COEXISTENCE_SUPPORT.
                    For projects which uses more than one interface, the Ex function shall be used. For other projects the
                    default value nv_idx =0 is used.*/
                    status =  STORAGE_API_PutIPConfigControl(&nvram_ip,nv_idx);
                }
            }
            nv_idx++;
        }
    }
    EPGE_DBG(("ENGAPIStorageSetIPConfigControl status = %d", status));
    return status;
}

#ifdef FEATURE_MULTI_IF_COEXISTENCE_SUPPORT
/*  Get the IPConfig Control from NVRAM based on device_type*/
STATUS ENGAPIStorageGetIPConfigControlEx (_in_out_ PERSISTENT_IPCONFIG_CONTROL* ip_config_control)
{
    STATUS                  status      =   ERROR;
    NVRAM_IPCONFIG_CONTROL  nvram_ip    =   {0};
    USHORT nv_idx = 0;
    BOOLEAN dev_type_match = FALSE; /* Set to true if the stored device_type matches to requested device_type */

    if (TRUE == CLIENT_IsIPConfigSupportEnabled())
    {

        if (ip_config_control != NULL)
        {
            while((nv_idx < EPGE_NV_IP_CONFIG) && (dev_type_match !=TRUE ))
            {
                status =  STORAGE_API_GetIPConfigControl (&nvram_ip,nv_idx);
                if (status == OK)
                {
                /* For multi interface we need to find the matching device type and get Ip config data at the matched index*/
                    if(nvram_ip.device_type == ip_config_control->device_type)
                    {
                        dev_type_match = TRUE;
                        ip_config_control->source = nvram_ip.source;

                        switch(ip_config_control->source)
                        {
                            case IP_SOURCE_DHCP:
                                /* All IP Parameters will be obtained through separete call
                                Because DHCP server can be up/down at any time, so
                                query the parameters when required */

                            break;

                            case IP_SOURCE_USER:
                                /* Get all the parameters from the NVRAM */
                                ip_config_control->version = nvram_ip.version;
                                memcpy(ip_config_control->ip_address, nvram_ip.ip_address, MAX_IP_ADDR_LEN);
                                memcpy(ip_config_control->subnet,  nvram_ip.subnet,  MAX_IP_ADDR_LEN);
                                memcpy(ip_config_control->gateway, nvram_ip.gateway, MAX_IP_ADDR_LEN);
                                memcpy(ip_config_control->pri_dns, nvram_ip.pri_dns, MAX_IP_ADDR_LEN);
                                memcpy(ip_config_control->sec_dns, nvram_ip.sec_dns, MAX_IP_ADDR_LEN);
                            break;

                            default:
                                EPGE_ERROR_DBG((" ENGAPIStorageGetIPConfigControlEx:  Invalid IP Source"));
                            break;
                        }
                    }
                }
                nv_idx++;
            }
        }
    }
    else
    {
        status = ILLEGAL_FEATURE;
        EPGE_DBG((" ENGAPIStorageGetIPConfigControlEx:: CLIENT_IsIPConfigSupportEnabled returned False"));
    }
    if(dev_type_match !=TRUE)
    {
        status = ERROR;
        EPGE_ERROR_DBG((" ENGAPIStorageGetIPConfigControlEx:: The requested device type does not match with NVRAM stored data. "));
    }
    EPGE_DBG((" ENGAPIStorageGetIPConfigControlEx  status = %d", status));
    return status;
}

/*  Set the IPConfig Control to NVRAM at matched index based on  device_type   */
STATUS ENGAPIStorageSetIPConfigControlEx (_in_ PERSISTENT_IPCONFIG_CONTROL* ip_config_control)
{
    STATUS status = ERROR;
    NVRAM_IPCONFIG_CONTROL nvram_ip = {0};
    USHORT nv_idx = 0;
    BOOLEAN dev_type_match = FALSE; /* Set to true if the stored device_type matches to requested device_type */

    if (ip_config_control != NULL)
    {
        while((nv_idx < EPGE_NV_IP_CONFIG) && (dev_type_match !=TRUE ))
        {
            status =  STORAGE_API_GetIPConfigControl (&nvram_ip,nv_idx);
            if (status == OK)
            {
                /* For multi interface we need to find the matching device type and write Ip config data at the matched index*/
                if(nvram_ip.device_type == ip_config_control->device_type)
                {
                    dev_type_match = TRUE;
                    switch (ip_config_control->source)
                    {
                        case IP_SOURCE_DHCP:
                            status = APIDHCPControlEnableEx(TRUE,(ULONG) ip_config_control->device_type);
                            if (status == OK)
                            {
                                /* Need to update only source value. So get the values  from NVRAM
                                    and change source alone and set it to NVRAM */
                                nvram_ip.source = IP_SOURCE_DHCP;
                            }
                        break;
                        case IP_SOURCE_USER:
                            status = SetNetworkParametersEx(ip_config_control, ip_config_control->device_type);
                            if (status == OK)
                            {
                                status = APIDHCPControlEnableEx(FALSE,(ULONG)ip_config_control->device_type);
                                if (status == OK)
                                {
                                    nvram_ip.source = IP_SOURCE_USER;
                                    nvram_ip.version = ip_config_control->version;
                                    memcpy(nvram_ip.ip_address, ip_config_control->ip_address, MAX_IP_ADDR_LEN);
                                    memcpy(nvram_ip.subnet,  ip_config_control->subnet,  MAX_IP_ADDR_LEN);
                                    memcpy(nvram_ip.gateway, ip_config_control->gateway, MAX_IP_ADDR_LEN);
                                    memcpy(nvram_ip.pri_dns, ip_config_control->pri_dns, MAX_IP_ADDR_LEN);
                                    memcpy(nvram_ip.sec_dns, ip_config_control->sec_dns, MAX_IP_ADDR_LEN);
                                    nvram_ip.device_type = ip_config_control->device_type;
                                }
                            }
                        break;

                        default:
                            EPGE_ERROR_DBG((" ENGAPIStorageSetIPConfigControlEx Invalid IP Source"));
                        break;
                    }
                    if (status == OK)
                    {
                        status =  STORAGE_API_PutIPConfigControl(&nvram_ip,nv_idx);
                    }
                }
            }
            nv_idx++;
        }
    }

    EPGE_DBG((" ENGAPIStorageSetIPConfigControlEx status = %d", status));
    return status;
}

#endif
/*  Get the required IP Parameter from CORE    */
STATUS ENGAPIStorageGetIPParameter (_in_ IP_PARAMETER ip_parameter,
    _out_ UBYTE* address, _out_ IP_VERSION* ip_version)
{
    STATUS               status         =   ERROR;
    DIAGNOSTIC_PARAMETER diagnostics    =   {{0}};

    if ((address != NULL) && (ip_version != NULL))
    {
        /* Update it from the DIAGNOSTIC_PARAMETER after IPv6 implementation
           in CORE is completed */
        *ip_version = IP_VERSION_IPV4;

        switch (ip_parameter)
        {
        case IP_PARAMETER_ADDRESS:
            status = APIGetDiagnosticParameter(STB_NI_IP_ADDRESS, &diagnostics);
            if (status == OK)
            {
                if (diagnostics.ip_address.type == IPV4_ADDRESS_TYPE)
                {
                    ConvertIPv4AddrToByteArray(diagnostics.ip_address.address.IPv4_Address,
                        address);
                }
                else if (diagnostics.ip_address.type == IPV6_ADDRESS_TYPE)
                {
                    ConvertIPv6AddrToByteArray(&diagnostics.ip_address.address.IPv6_Address[0],
                        address);
                }
            }
            break;

        case IP_PARAMETER_SUBNET_MASK:
            status = APIGetDiagnosticParameter(STB_NI_SUB_NET_MASK, &diagnostics);
            if (status == OK)
            {
                if (diagnostics.ip_address.type == IPV4_ADDRESS_TYPE)
                {
                    ConvertIPv4AddrToByteArray(diagnostics.ip_address.address.IPv4_Address,
                        address);
                }
                else if (diagnostics.ip_address.type == IPV6_ADDRESS_TYPE)
                {
                    ConvertIPv6AddrToByteArray(&diagnostics.ip_address.address.IPv6_Address[0],
                        address);
                }
            }
            break;

        case IP_PARAMETER_DEFAULT_GATEWAY:
            status = APIGetDiagnosticParameter(STB_NI_DEFAULT_GATEWAY, &diagnostics);
            if (status == OK)
            {
                if (diagnostics.ip_address.type == IPV4_ADDRESS_TYPE)
                {
                    ConvertIPv4AddrToByteArray(diagnostics.ip_address.address.IPv4_Address,
                        address);
                }
                else if (diagnostics.ip_address.type == IPV6_ADDRESS_TYPE)
                {
                    ConvertIPv6AddrToByteArray(&diagnostics.ip_address.address.IPv6_Address[0],
                        address);
                }
            }
            break;

        case IP_PARAMETER_PRI_DNS_SERVER:
            diagnostics.ipTable.instance = 0;
            status = APIGetDiagnosticParameter(STB_NI_DNS_SERVER_TABLE, &diagnostics);
            if (status == OK)
            {
                if (diagnostics.ipTable.ip_address.type == IPV4_ADDRESS_TYPE)
                {
                    ConvertIPv4AddrToByteArray(diagnostics.ipTable.ip_address.address.IPv4_Address,
                        address);
                }
                else if (diagnostics.ipTable.ip_address.type == IPV6_ADDRESS_TYPE)
                {
                    ConvertIPv6AddrToByteArray(&diagnostics.ipTable.ip_address.address.IPv6_Address[0],
                        address);
                }
            }
            break;

        case IP_PARAMETER_SEC_DNS_SERVER:
            diagnostics.ipTable.instance = 1;
            status = APIGetDiagnosticParameter(STB_NI_DNS_SERVER_TABLE, &diagnostics);
            if (status == OK)
            {
                if (diagnostics.ipTable.ip_address.type == IPV4_ADDRESS_TYPE)
                {
                    ConvertIPv4AddrToByteArray(diagnostics.ipTable.ip_address.address.IPv4_Address,
                        address);
                }
                else if (diagnostics.ipTable.ip_address.type == IPV6_ADDRESS_TYPE)
                {
                    ConvertIPv6AddrToByteArray(&diagnostics.ipTable.ip_address.address.IPv6_Address[0],
                        address);
                }
            }
            break;

        default:
            EPGE_ERROR_DBG(("ENGAPIStorageGetIPParameter Invalid IP Parameter"));
            break;
        }
    }
    EPGE_DBG((" ENGAPIStorageGetIPParameter status = %d",status));
    return status;
}
#endif /* FEATURE_IP_SUPPORT */

#ifdef FEATURE_AUTO_STANDBY
/*  Gets the Auto standby Control from NVRAM    */
STATUS ENGAPIStorageGetAutoStandbyControl(_out_ PERSISTENT_AUTO_STANDBY_CONTROL*   auto_standby_control)
{
    STATUS      status  =   ERROR;
    NVRAM_AUTO_STANDBY_SETTINGS nvramData   = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageGetAutoStandbyControl"));

    if (auto_standby_control != NULL)
    {
        status =  STORAGE_API_GetAutoStandbySettings(&nvramData);
        if (status == OK)
        {
            auto_standby_control->autoStandbyMode       =
                                    nvramData.auto_standby_mode;
            auto_standby_control->inactivePeriod            =
                                    nvramData.auto_standby_inactivity_period;
            auto_standby_control->operatingEndTime      =
                                    nvramData.operating_period_end_time;
            auto_standby_control->operatingStartTime        =
                                    nvramData.operating_period_start_time;
            auto_standby_control->warningPeriod         =
                                    nvramData.auto_standby_warning_period;
        }
    }

    EPGE_DBG(("ENGAPIStorageGetAutoStandbyControl status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetAutoStandbyControl"));

    return status;
}

/*  Saves Auto standby in NVRAM */
STATUS ENGAPIStorageSetAutoStandbyControl (_in_ PERSISTENT_AUTO_STANDBY_CONTROL*   auto_standby_control)
{
    STATUS      status  =   ERROR;
    NVRAM_AUTO_STANDBY_SETTINGS nvramData ={0};

    EPGE_ENTRY_DBG(("ENGAPIStorageSetAutoStandbyControl"));

    if (auto_standby_control != NULL)
    {
        nvramData.auto_standby_mode             =
                        auto_standby_control->autoStandbyMode;
        nvramData.auto_standby_inactivity_period        =
                        auto_standby_control->inactivePeriod;
        nvramData.auto_standby_warning_period       =
                        auto_standby_control->warningPeriod;
        nvramData.operating_period_end_time     =
                        auto_standby_control->operatingEndTime;
        nvramData.operating_period_start_time       =
                        auto_standby_control->operatingStartTime;

        status =  STORAGE_API_PutAutoStandbySettings(&nvramData);
        if (status == OK)
        {
            ENGAPIAutoStandbyUpdateSettings(auto_standby_control);
        }
    }

    EPGE_DBG(("ENGAPIStorageSetAutoStandbyControl status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetAutoStandbyControl"));

    return status;
}
#endif /*FEATURE_AUTO_STANDBY*/

/* Gets the Pin control from NVRAM or CORE  */
STATUS ENGAPIStorageGetPinControl(_in_ PIN_CONTROL_TYPE pin_type, _out_ PIN_CONTROL* pin_control)
{
    STATUS                  status          = ERROR;
    GCA_STATUS              gca_status      = GCA_NOT_SUPPORTED;
    NVRAM_PIN_CONTROL       nvram_pin_control  = {0};
    USHORT nv_index = 0;


    EPGE_ENTRY_DBG(("ENGAPIStorageGetPinControl"));

    status = CLIENT_GetDefaultPinControl(&(pin_control->default_tries_left),
        &(pin_control->default_time_left));

    if (status == OK)
    {
        status =  STORAGE_API_GetPinControlNvIndex(pin_type, &nv_index);
        EPGE_DBG((" STORAGE_API_GetPinControlNvIndex:: status [%d], type[%d], index [%d]",
            status, pin_type, nv_index));
        if (status == OK)
        {
            status =  STORAGE_API_GetPinControl(nv_index, &nvram_pin_control);
            if (status == OK)
            {
                pin_control->timeleft  = nvram_pin_control.num_time_left ;
                pin_control->triesleft = nvram_pin_control.num_tries_left ;
            }
            else
            {
                EPGE_DBG(("ENGAPIStorageGetPinControl::  STORAGE_API_GetPinControl returned ERROR"));
            }
        }
        else
        {
            if (pin_type == PIN_TYPE_CARD)
            {
                pin_control->timeleft = pin_control->default_time_left;
                gca_status = APICaGetNumPinTriesLeft(&(pin_control->triesleft));
                if (gca_status == GCA_OK)
                {
                    status = OK;
                }
                else
                {
                    status = ERROR;
                }
                EPGE_DBG(("ENGAPIStorageGetPinControl:: APICaGetNumPinTriesLeft() "
                    "triesleft[%d] gca_status[%d]", pin_control->triesleft,gca_status));
            }
            else
            {
                EPGE_DBG(("ENGAPIStorageGetPinControl:: GetPinControlNvIndex() "
                    "returned ERROR for ADULT"));
            }
        }
    }
    else
    {
        EPGE_DBG(("ENGAPIStorageGetPinControl CLIENT_GetDefaultPinControl() status is FALSE"));
    }

    EPGE_DBG(("ENGAPIStorageGetPinControl status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetPinControl "));

    return status;
}

/* Sets the Pin control to NVRAM and CORE  */
STATUS ENGAPIStorageSetPinControl(_in_ PIN_CONTROL_TYPE pin_type, _in_ PIN_CONTROL* pin_control)
{
    STATUS                  status          = ERROR;
    GCA_STATUS              gca_status      = GCA_NOT_SUPPORTED;
    NVRAM_PIN_CONTROL       nvram_pin_control  = {0};
    USHORT nv_index = 0;

    EPGE_ENTRY_DBG(("ENGAPIStorageSetPinControl"));

    status =  STORAGE_API_GetPinControlNvIndex(pin_type, &nv_index);
    EPGE_DBG(("ENGAPIStorageSetPinControl:: status [%d], type[%d], index [%d]", status,
        pin_type, nv_index));
    if (status == OK)
    {
        status =  STORAGE_API_GetPinControl(nv_index, &nvram_pin_control);
        if (status == OK)
        {
            EPGE_DBG(("ENGAPIStorageSetPinControl: pin_control->commit[%d]", pin_control->commit));

            if (pin_control->commit & COMMIT_TRIES_LEFT_MASK)
            {
                nvram_pin_control.num_tries_left = pin_control->triesleft;
            }
            if (pin_control->commit & COMMIT_TIME_LEFT_MASK)
            {
                nvram_pin_control.num_time_left  = pin_control->timeleft;
            }
            status =  STORAGE_API_PutPinControl(nv_index, &nvram_pin_control);
        }
        else
        {
            EPGE_DBG(("ENGAPIStorageSetPinControl:  STORAGE_API_GetPinControl() return status[%d]",
                status));
        }
    }
    else
    {
        EPGE_DBG(("ENGAPIStorageSetPinControl: GetPinControlNvIndex() returned ERROR"));
    }

    if ((status == OK) && (pin_type == PIN_TYPE_CARD))
    {
        EPGE_DBG(("ENGAPIStorageSetPinControl: Before APICaSetSafetyPreferences()::triesleft[%d] "
            "timeleft[%d]", pin_control->triesleft, pin_control->timeleft));
        gca_status = APICaSetSafetyPreferences((USHORT)CA_SAFETY_PREFERENCE_FLAG,
            nvram_pin_control.num_tries_left, (nvram_pin_control.num_time_left * SECONDS_PER_MINUTE));
        if (gca_status == GCA_OK)
        {
            status = OK;
        }
        else
        {
            status = ERROR;
        }

        EPGE_DBG(("ENGAPIStorageSetPinControl: APICaSetSafetyPreferences() return gca_status[%d]",
            gca_status));
    }

    EPGE_DBG(("ENGAPIStorageSetPinControl status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStoragePinControl"));

    return status;
}

STATUS ENGAPIStorageCheckSecondaryPinControlStatus(
    _in_ PIN_CONTROL_ITEM_ID pin_item_id)
{
    STATUS status = ERROR;
    USHORT nv_index = 0;

    EPGE_ENTRY_DBG(("ENGAPIStorageCheckSecodaryPinControlStatus()"));
    status =  STORAGE_API_GetSecondaryPinControlNvIndex(pin_item_id, &nv_index);
    EPGE_DBG(("ENGAPIStorageCheckSecodaryPinControlStatus status[%d] Index[%d]",
        status,
        nv_index));
    EPGE_EXIT_DBG(("ENGAPIStorageCheckSecodaryPinControlStatus()"));

    return status;
}

STATUS ENGAPIStorageGetSecondaryPinControlState(
    _in_ PIN_CONTROL_ITEM_ID pin_item_id, _out_ UBYTE *pin_control_state)
{
    STATUS status = ERROR;
    USHORT nv_index = 0;
    NVRAM_SECONDARY_PIN_CONTROL nv_pin_config = {0, 0, {0},{0}};

    EPGE_ENTRY_DBG(("ENGAPIStorageGetSecondaryPinControlState()"));

    EPGE_DBG(("ENGAPIStorageGetSecondaryPinControlState id[%d]",
        pin_item_id));

    if (!pin_control_state)
        return ERROR;

    status =  STORAGE_API_GetSecondaryPinControlNvIndex(pin_item_id, &nv_index);

    EPGE_DBG(("ENGAPIStorageGetSecondaryPinControlState status[%d]Index[%d]",
        status,
        nv_index));
    if (status == OK)
    {
        status =  STORAGE_API_GetSecondaryPinControl(&nv_pin_config, nv_index);
        *pin_control_state = nv_pin_config.pin_control_state;

        EPGE_DBG(("ENGAPIStorageGetSecondaryPinControlState [Nv_Get] state[%d] status[%d]",
            nv_pin_config.pin_control_state,
            status));
    }

    EPGE_EXIT_DBG(("ENGAPIStorageGetSecondaryPinControlState()"));
    return status;
}

STATUS ENGAPIStorageSetSecondaryPinControlState(
    _in_ PIN_CONTROL_ITEM_ID pin_item_id, _in_ UBYTE state )
{
    STATUS status = ERROR;
    USHORT nv_index = 0;
    NVRAM_SECONDARY_PIN_CONTROL nv_pin_config = {0, 0, {0},{0}};

    EPGE_ENTRY_DBG(("ENGAPIStorageSetSecondaryPinControlState()"));

    EPGE_DBG(("ENGAPIStorageSetSecondaryPinControlState id[%d] state[%d]",
        pin_item_id,
        state));

    status =  STORAGE_API_GetSecondaryPinControlNvIndex(pin_item_id, &nv_index);

    if (status == OK)
    {
        status |=  STORAGE_API_GetSecondaryPinControl(&nv_pin_config, nv_index);
        EPGE_DBG(("ENGAPIStorageSetSecondaryPinControlState [Nv_Get] state[%d] status[%d]",
            nv_pin_config.pin_control_state,
            status ));
        nv_pin_config.pin_control_state = state;
        status |=  STORAGE_API_PutSecondaryPinControl(&nv_pin_config, nv_index);

        EPGE_DBG(("ENGAPIStorageSetSecondaryPinControlState [Nv_Put] state[%d] status[%d]",
            nv_pin_config.pin_control_state,
            status ));
    }

    EPGE_DBG(("ENGAPIStorageSetSecondaryPinControlState status[%d]Index[%d]",
        status,
        nv_index));

    EPGE_EXIT_DBG(("ENGAPIStorageSetSecondaryPinControlState()"));
    return status;
}

STATUS ENGAPIStorageSetSecondaryPassword(
    _in_ PIN_CONTROL_ITEM_ID pin_item_id, _in_ UBYTE *password,
    _in_ UBYTE password_len)
{
    STATUS status = ERROR;
    USHORT nv_index = 0;
    PINCODEOVERLAY pincode = {0};
    NVRAM_SECONDARY_PIN_CONTROL nv_pin_config = {0, 0, {0},{0}};

    EPGE_ENTRY_DBG(("ENGAPIStorageSetSecondaryPassword()"));

    if (NULL == password || password_len != NVRAM_MAX_PIN_LENGTH)
        return ERROR;

    status =  STORAGE_API_GetSecondaryPinControlNvIndex(pin_item_id, &nv_index);

    EPGE_DBG(("ENGAPIStorageSetSecondaryPassword status[%d] Index[%d]",
        status,
        nv_index));

    if (status == OK)
    {
        status =  STORAGE_API_GetSecondaryPinControl(&nv_pin_config, nv_index);

        EPGE_DBG(("ENGAPIStorageSetSecondaryPassword [Nv_Get] Pin[%d:%d:%d:%d] state[%d]",
            nv_pin_config.password[0],
            nv_pin_config.password[1],
            nv_pin_config.password[2],
            nv_pin_config.password[3],
            nv_pin_config.pin_control_state));

        pincode.pincode_as_ulong =
            (ULONG)atol((const char*)password);
        pincode.pincode_as_ulong =
            (ULONG)GET_32BIGEND((UBYTE *)pincode.pincode_as_byte_array);

        memcpy((void*)nv_pin_config.password,
            (void*)pincode.pincode_as_byte_array, NVRAM_MAX_PIN_LENGTH);

        EPGE_DBG(("ENGAPIStorageSetSecondaryPassword [Nv_Put] Pin[%d:%d:%d:%d] state[%d]",
            nv_pin_config.password[0],
            nv_pin_config.password[1],
            nv_pin_config.password[2],
            nv_pin_config.password[3],
            nv_pin_config.pin_control_state));

        status |=  STORAGE_API_PutSecondaryPinControl(&nv_pin_config, nv_index);
    }

    EPGE_EXIT_DBG(("ENGAPIStorageSetSecondaryPassword()"));
    return status;
}


#ifdef FEATURE_IP_SUPPORT
STATUS ENGAPIStorageGetOCTServerInfo(OCT_SERVER_TYPE serverType,OCT_SERVER_INFO *oct_server_info)
{
    STATUS status = ERROR;
    UBYTE client_server_index = 0;
    NVRAM_OCT_SERVER_INFO nv_oct_server_information = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageGetOCTServerInfo()"));

    if (oct_server_info != NULL)
    {
        status = CLIENT_GetOCTServerClientIndex((LONG)serverType, &client_server_index);
        EPGE_DBG(("ENGAPIStorageGetOCTServerInfo(): client_server_index = %d", client_server_index));

        if (status == OK)
        {
            status =  STORAGE_API_GetOCTserverInfo(&nv_oct_server_information,client_server_index);

            if (status == OK)
            {
                APIStrCpy(oct_server_info->serverName, (const UBYTE *)(&nv_oct_server_information.server_address));
                EPGE_DBG(("ENGAPIStorageGetOCTServerInfo(): serverName = %s", oct_server_info->serverName));
                APIStrCpy(oct_server_info->portNumber, (const UBYTE *)(&nv_oct_server_information.port_number));
                EPGE_DBG(("ENGAPIStorageGetOCTServerInfo(): portNumber = %s", oct_server_info->portNumber));
            }
        }
    }

    EPGE_EXIT_DBG(("ENGAPIStorageGetOCTServerInfo()"));
    return status;
}
#endif /* FEATURE_IP_SUPPORT */


#if ((defined FEATURE_GIRGIT_1_0) || (defined FEATURE_GIRGIT_MANAGER))

STATUS ENGAPIStorageSetThemeInfo(NVRAM_THEME_INFO *theme_info)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIStorageSetThemeInfo"));
    if (NULL != theme_info)
    {
        EPGE_DBG((" ENGAPIStorageSetThemeInfo theme_id %ld\n", theme_info->theme_id));

        status =  STORAGE_API_PutThemeInfo(theme_info);
    }
    EPGE_DBG((" ENGAPIStorageSetThemeInfo status %d\n", status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetThemeInfo"));
    return status;
}

STATUS ENGAPIStorageGetThemeInfo(NVRAM_THEME_INFO *theme_info)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIStorageGetThemeInfo"));
    if (NULL != theme_info)
    {
        status =  STORAGE_API_GetThemeInfo(theme_info);
        EPGE_DBG((" ENGAPIStorageGetThemeInfo theme_id %ld\n", theme_info->theme_id));
    }
    EPGE_DBG((" ENGAPIStorageGetThemeInfo status %d\n", status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetThemeInfo"));
    return status;
}
#endif

/*  Gets the Screen Saver settings from NVRAM. */
STATUS ENGAPIStorageGetScreenSaverSettings(_out_ APPMGR_SCREENSAVER_SETTINGS *screensaver_settings)
{
    STATUS                      status         = ERROR;
    NVRAM_SCREENSAVER_SETTINGS  nv_ss_settings = {0};


    EPGE_ENTRY_DBG(("ENGAPIStorageGetScreenSaverControl "));
    if (screensaver_settings != NULL)
    {
        status =  STORAGE_API_GetScreenSaverSettings(&nv_ss_settings);
        EPGE_DBG(("ENGAPIStorageGetScreenSaverControl:  STORAGE_API_GetScreenSaverSettings() "
            "returned status[%d]", status));
        if (status == OK)
        {
            /* Fill Screensaver settings. */
            screensaver_settings->is_enabled = nv_ss_settings.is_enabled;
            screensaver_settings->time_out = nv_ss_settings.time_out;
            screensaver_settings->screensaver_type = nv_ss_settings.screensaver_type;
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIStorageGetScreenSaverSettings: Invalid Parameter."));
    }

    EPGE_DBG(("ENGAPIStorageGetScreenSaverControl status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetScreenSaverControl "));
    return status;
}

/*  Sets the Screen Saver settings to NVRAM. */
STATUS ENGAPIStorageSetScreenSaverSettings(_in_ APPMGR_SCREENSAVER_SETTINGS *screensaver_settings)
{
    STATUS                      status         = ERROR;
    NVRAM_SCREENSAVER_SETTINGS  nv_ss_settings = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageSetScreenSaverSettings "));

    if (screensaver_settings != NULL)
    {
        status =  STORAGE_API_GetScreenSaverSettings(&nv_ss_settings);

        if (status == OK)
        {
            /* Fill Screensaver settings. */
            if (screensaver_settings->commit_mask & COMMIT_SCREENSAVER_ENABLE_MASK)
            {
                nv_ss_settings.is_enabled = screensaver_settings->is_enabled;
            }
            if (screensaver_settings->commit_mask & COMMIT_TIMEOUT_MASK)
            {
                nv_ss_settings.time_out = screensaver_settings->time_out;
            }
            if (screensaver_settings->commit_mask & COMMIT_SCREENSAVER_TYPE_MASK)
            {
                nv_ss_settings.screensaver_type = screensaver_settings->screensaver_type;
            }

            status =  STORAGE_API_PutScreenSaverSettings(&nv_ss_settings);
            EPGE_DBG(("ENGAPIStorageSetScreenSaverSettings:  STORAGE_API_PutScreenSaverSettings() "
                "returned status [%d]", status));
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIStorageSetScreenSaverSettings:  STORAGE_API_GetScreenSaverSettings() "
                "returned status [%d]", status));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIStorageSetScreenSaverSettings: Invalid Parameter."));
    }


    EPGE_DBG(("ENGAPIStorageSetScreenSaverSettings exits with status [%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetScreenSaverSettings "));

    return status;
}

DEPLOYMENT_MODE ENGAPIStorageGetDeploymentMode(void)
{
    STATUS status = ERROR;
    ULONG front_end_types[MAX_SUPPORTED_FRONT_ENDS] = {0};
    USHORT  num_of_front_end = 0;
    DEPLOYMENT_MODE deployment_mode = DEPLOYMENT_MODE_INVALID;

    status = ENGAPIStorageGetFrontEndTypes(front_end_types, &num_of_front_end);
    if(status == OK)
    {
        if(num_of_front_end > MAX_SUPPORTED_FRONT_ENDS)
        {
            EPGE_ERROR_DBG((" FAILED IN ENGAPIStorageGetFrontEndTypes; num_of_front_end > MAX_SUPPORTED_FRONT_ENDS"));
        }
        else
        {
            if (front_end_types[0] == SATELLITE_FRONTEND)
            {
                deployment_mode = DEPLOYMENT_MODE_DTH;
            }
            else if (front_end_types[0] == OTT_FRONTEND)
            {
                deployment_mode = DEPLOYMENT_MODE_UNICAST;
            }
            else if (front_end_types[0] == IP_FRONTEND)
            {
                deployment_mode = DEPLOYMENT_MODE_IPMDU;
            }
            else
            {
                EPGE_ERROR_DBG(("FAILED couldn't determine the deployment mode"));
            }
        }
    }

    return deployment_mode;
}

STATUS ENGAPIStorageGetFrontEndTypes(_out_ ULONG *front_end_types,
    _out_ USHORT *num_of_front_end)
{
    STATUS status = ERROR;
    NVRAM_FRONT_END_TYPE nv_front_end_type = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageGetFrontEndTypes"));

    if (!front_end_types || !num_of_front_end)
    {
        EPGE_ERROR_DBG(("ENGAPIStorageGetFrontEndTypes: Input Parameter is NULL"));
        EPGE_EXIT_DBG((" ENGAPIStorageGetFrontEndTypes"));
        return status;
    }

    status =  STORAGE_API_GetFrontEndType(&nv_front_end_type);
    if (OK == status)
    {
        status = STORAGE_API_NvFETypesToFEArray(nv_front_end_type,
            front_end_types, num_of_front_end);
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIStorageGetFrontEndTypes: NVRAM read failed"));
    }

    EPGE_DBG(("ENGAPIStorageGetFrontEndTypes: returned : num_of_front_end[%d] status = [%d] ",
        *num_of_front_end, status));

    EPGE_EXIT_DBG((" ENGAPIStorageGetFrontEndTypes "));
    return status;
}

STATUS ENGAPIStorageSetFrontEndTypes(_in_ ULONG *front_end_types,
    _in_ USHORT num_of_front_end)
{
    STATUS status = ERROR;
    ULONG front_end_type = INVALID_FRONTEND;
    USHORT source = 0;
    USHORT ep_index = 0;
    TRANSPORT_STREAM transport_stream = {{0}};
#ifdef FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST
    USHORT card_bouquet_id = 0;
#endif /* FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST */

    EPGE_ENTRY_DBG(("ENGAPIStorageSetFrontEndTypes"));
    if (!front_end_types)
    {
        EPGE_ERROR_DBG(("ENGAPIStorageSetFrontEndTypes: NULL Input Parameter"));
        EPGE_EXIT_DBG(("ENGAPIStorageSetFrontEndTypes"));
        return status;
    }

    status = ENGAPITransportStreamSetFrontEndTypes(front_end_types, num_of_front_end);
    if (status == OK)
    {
        status = StoreFrontEndTypes(front_end_types, num_of_front_end);

        if(status == OK)
        {
#ifdef FEATURE_ANALYTICS_LOGGER
            if (NULL != f_ivp_logger_dep_mode_callback)
            {
                /* Note: Currently hybrid mode setting is not supported. In future
                 * this implementation can be changed based on the deployment
                 * mode Enum modification. */
                f_ivp_logger_dep_mode_callback(front_end_types[0]);
            }
#endif /* FEATURE_ANALYTICS_LOGGER */

#ifdef FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST
            /* Need to validate if bouquet id set for acquistion of BAT
            1. Incase of hybrid mode, need to add offset to the smart card bouquet value
            2. Incase of SAT/IP mode, need set the same value what is set in Smart card*/
            (void)ENGAPIVideoguardGetSiFilteringId(&card_bouquet_id);
            status = VIDEOGUARD_EnableBouquetID(card_bouquet_id);

            EPGE_DBG(("ENGAPIStorageSetFrontEndTypes: VIDEOGUARD_EnableBouquetID card_bouquet: 0x%x status = [%d] ",
                card_bouquet_id,status));
#endif /* FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST */

                /* EPGE will update FDCA using middleware API with tuning data(delivery desc) by default or if the client switch
                CLIENT_UPDATE_DELIVERY_TYPE_IN_FDCA is enabled with TRUE. EPGE will not update the FDCA if client switch
                CLIENT_UPDATE_DELIVERY_TYPE_IN_FDCA is not defined and FEATURE_HYBRID_SERVICE_LIST is enabled.
                This is applicable for all for hybrid box with hybrid loaders.*/
            if (TRUE == CLIENT_IsFDCADeliveryUpdateRequired())
            {
                status = ENGAPITransportStreamGetPrimaryFrontEndType(&front_end_type);
                EPGE_DBG(("ENGAPIStorageSetFrontEndTypes: ENGAPITransportStreamGetPrimaryFrontEndType status = [%d] ",
                    status));
                if (OK == status)
                {
                    if (IP_FRONTEND == front_end_type)
                    {
                        transport_stream.ts_delivery_descriptor.tag = IP_DELIVERY_TAG;
                        status = CLIENT_GetDownloadTuningData(0, &transport_stream.ts_delivery_descriptor);
                    }
                    else if (OTT_FRONTEND == front_end_type)
                    {
                        transport_stream.ts_delivery_descriptor.tag = IP_UNICAST_DELIVERY_TAG;
                        transport_stream.ts_delivery_descriptor.network.ip_unicast_delivery.unicast_dld_url_option = NULL;
                        CLIENT_GetUnicastDefaultSwdldCtrlFilePath(&transport_stream.ts_delivery_descriptor.network.ip_unicast_delivery.unicast_dld_url);

                        EPGE_DBG(("default URL is %s", \
                            transport_stream.ts_delivery_descriptor.network.ip_unicast_delivery.unicast_dld_url));
                    }
                    else
                    {
                        status =  ENGAPITransportStreamGetStartupEntryPointInfo(front_end_type, &source, &ep_index);
                        EPGE_DBG(("ENGAPIStorageSetFrontEndTypes: ENGAPITransportStreamGetStartupEntryPointInfo status = [%d] ",
                            status));
                        if (OK == status)
                        {
                            status =  ENGAPITransportStreamGetTSFromIndexSrc(ep_index, source, front_end_type, &transport_stream);
                            EPGE_DBG(("ENGAPIStorageSetFrontEndTypes: ENGAPITransportStreamGetTSFromIndexSrc status = [%d] ",
                                status));
                        }
                    }
                    if (OK == status)
                    {
                        status = APISetDeliveryType(&(transport_stream.ts_delivery_descriptor), (void *)NULL);
                        EPGE_DBG(("ENGAPIStorageSetFrontEndTypes: APISetDeliveryType status = [%d] ",
                            status));
                    }
                }
            }

            /*update deployment mode to casm */
            APICaSetDeploymentMode(ENGAPIStorageGetDeploymentMode());
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIStorageSetFrontEndTypes:"
                "ENGAPITransportStreamSetFrontEndTypes failed"));
    }

    EPGE_DBG(("ENGAPIStorageSetFrontEndTypes: status = [%d] ", status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetFrontEndTypes"));
    return status;
}

STATUS ENGAPIStorageSetInstallationMode(_in_ USHORT installation_mode )
{
    STATUS status = ERROR;
    NVRAM_INSTALLATION_MODE  nv_mode_installed = {0};

#ifdef FEATURE_UNIFIED_PROFILE_SUPPORT
    PERSISTENT_IPCONFIG_CONTROL ip_config_control =   {0};
#endif/*FEATURE_UNIFIED_PROFILE_SUPPORT*/


    EPGE_ENTRY_DBG(("ENGAPIStorageSetInstallationMode"));

    nv_mode_installed.installation_mode = installation_mode;
    status = STORAGE_API_PutInstallationMode(&nv_mode_installed);

    if ( OK == status)
    {
        EPGE_DBG(("ENGAPIStorageSetInstallationMode: installation_mode = [%d] ", nv_mode_installed.installation_mode));

#ifdef FEATURE_UNIFIED_PROFILE_SUPPORT
        InitInstallationMode();

        ip_config_control.source       = IP_SOURCE_DHCP;
        ip_config_control.device_type  = ETHERNET_DEV;
        ENGAPIStorageSetIPConfigControlEx(&ip_config_control);
#endif/*FEATURE_UNIFIED_PROFILE_SUPPORT*/

    }

    EPGE_DBG(("ENGAPIStorageSetInstallationMode: status = [%d] ", status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetInstallationMode"));

    return status;
}

STATUS ENGAPIStorageGetInstallationMode(_out_ USHORT *installation_mode )
{
    STATUS status = ERROR;
    NVRAM_INSTALLATION_MODE  nv_mode_installed = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageGetInstallationMode"));

    if ( NULL != installation_mode)
    {
        status = STORAGE_API_GetInstallationMode(&nv_mode_installed);

        if ( OK == status )
        {
            *installation_mode = nv_mode_installed.installation_mode;

        }
    }

    EPGE_DBG(("ENGAPIStorageGetInstallationMode: status = [%d] ", status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetInstallationMode"));

    return status;
}


#ifdef FEATURE_PASSIVE_STANDBY
/* Gets the passive standby control settings from NVRAM */
STATUS ENGAPIStorageGetPassiveStandbyControl(_out_ PERSISTENT_PSB_CONTROL *psb_control)
{
    STATUS status = ERROR;
    NVRAM_PSB_SETTINGS psb_settings = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageGetPassiveStandbyControl"));

    if (psb_control != NULL)
    {
        status =  STORAGE_API_GetPassiveStandbySettings(&psb_settings);
        if (status == OK)
        {
            psb_control->psb_enabled = psb_settings.psb_enabled;
            psb_control->active_to_passive_stdby_dur = psb_settings.active_to_passive_stdby_dur;

            EPGE_DBG(("ENGAPIStorageGetPassiveStandbyControl psb_enabled[%d] active_to_passive_stdby_dur[%d]",
            psb_control->psb_enabled, psb_control->active_to_passive_stdby_dur));
        }
    }
    EPGE_DBG(("ENGAPIStorageGetPassiveStandbyControl status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetPassiveStandbyControl"));

    return status;
}

/* Sets the passive standby control settings in NVRAM */
STATUS ENGAPIStorageSetPassiveStandbyControl (_in_ PERSISTENT_PSB_CONTROL *psb_control)
{
    STATUS status = ERROR;
    NVRAM_PSB_SETTINGS psb_settings = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageSetPassiveStandbyControl"));

    if (psb_control != NULL)
    {
        psb_settings.psb_enabled = psb_control->psb_enabled;
        psb_settings.active_to_passive_stdby_dur = psb_control->active_to_passive_stdby_dur;

        EPGE_DBG(("ENGAPIStorageSetPassiveStandbyControl psb_enabled[%d] active_to_passive_stdby_dur[%d]",
        psb_settings.psb_enabled, psb_settings.active_to_passive_stdby_dur));
        status =  STORAGE_API_PutPassiveStandbySettings(&psb_settings);
    }
    EPGE_DBG(("ENGAPIStorageSetPassiveStandbyControl status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetPassiveStandbyControl"));

    return status;
}
#endif /*FEATURE_PASSIVE_STANDBY*/

#if defined(FEATURE_SELECT_NETWORK_INTERFACE) || defined(FEATURE_DYNAMIC_RETURNPATH)  || defined(FEATURE_NW_USER_PREF_WITHOUT_REBOOT)
STATUS ENGAPIStorageGetReturnPathConfiguration(_out_ PERSISTENT_RETURNPATH_CONFIG *retpath_config)
{
    STATUS status = ERROR;
#if defined(FEATURE_SELECT_NETWORK_INTERFACE)  || defined(FEATURE_NW_USER_PREF_WITHOUT_REBOOT)
    NVRAM_RETURNPATH_CONFIG nvram_rpath_config = {0};
#elif defined (FEATURE_DYNAMIC_RETURNPATH)
    NW_DEV_TYPE nw_device_type = INVALID_DEV;
    IP_IF_TYPE active_iface_type = IP_IF_INVALID;
#endif

    EPGE_ENTRY_DBG(("ENGAPIStorageGetReturnPathConfiguration()"));

    if (retpath_config != NULL)
    {
#if defined(FEATURE_SELECT_NETWORK_INTERFACE)  || defined(FEATURE_NW_USER_PREF_WITHOUT_REBOOT)
        status =  STORAGE_API_GetReturnPathConfiguration(&nvram_rpath_config);
        if (status == OK)
        {
            retpath_config->port_index  = nvram_rpath_config.port_index;
            retpath_config->device_type = nvram_rpath_config.device_type;
        }
        else
        {
            EPGE_ERROR_DBG((" STORAGE_API_GetReturnPathConfiguration status = 0x%x",status));
        }
#elif defined (FEATURE_DYNAMIC_RETURNPATH)
        /* as of now only network device type is filled */
        status = APIGetActiveIfaceAndNWDevType(&active_iface_type, &nw_device_type);
        if (status == OK)
        {
            retpath_config->device_type = nw_device_type;
            retpath_config->port_index   = 0;
        }

#endif
    }

    EPGE_DBG((" ENGAPIStorageGetReturnPathConfiguration  status = %d",status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetReturnPathConfiguration"));
    return status;
}
#endif /* defined(FEATURE_SELECT_NETWORK_INTERFACE) || defined(FEATURE_DYNAMIC_RETURNPATH) */

#if defined(FEATURE_SELECT_NETWORK_INTERFACE)  || defined(FEATURE_NW_USER_PREF_WITHOUT_REBOOT)
STATUS ENGAPIStorageSetReturnPathConfiguration(_in_ PERSISTENT_RETURNPATH_CONFIG* retpath_config)
{
    STATUS status = ERROR;
    NVRAM_RETURNPATH_CONFIG  nvram_rpath_config = {0};
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
    HMC_NWMGR_IFACE_OPERATIONAL_STATUS operation_status;
#endif
    EPGE_ENTRY_DBG(("ENGAPIPersistentStoreSetReturnPathConfiguration()"));

    if (retpath_config != NULL)
    {
        /* Configure the return path configuration */
        EPGE_DBG((" ENGAPIStorageSetReturnPathConfiguration I/P device_type = %d PortIndex = %d",
            retpath_config->device_type,retpath_config->port_index));
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
        status =  STORAGE_API_GetReturnPathConfiguration(&nvram_rpath_config);
        if((nvram_rpath_config.device_type == retpath_config->device_type) &&
            (nvram_rpath_config.port_index  == retpath_config->port_index))
        {
            return OK;
        }
        if (HMC_NWMGR_STATE_ONLINE == API_HMC_NWMGR_GetState())
        {
            /* Check the interface status when the box is in online mode */
            if (OK != (status = API_HMC_NWMGR_GetIfaceOpStatus(retpath_config->device_type, &operation_status)))
            {
                EPGE_DBG((" API_HMC_NWMGR_GetIfaceOpStatus Failed status = %d",status));
            }
            else if (HMC_NW_MGR_IFACE_ON != operation_status)
            {
                EPGE_DBG((" iface_op_status is not online = %d", operation_status));
            }
            else
            {
                status = OK;
            }
        }
        else
        {
            status = OK;
        }

        if (OK == status)
        {
#endif
            if (OK == (status = APIOfsSelectNwDevAndPort(retpath_config->device_type, retpath_config->port_index)))
            {
                nvram_rpath_config.device_type = retpath_config->device_type;
                nvram_rpath_config.port_index  = retpath_config->port_index;
                status =  STORAGE_API_PutReturnPathConfiguration(&nvram_rpath_config);
                EPGE_DBG(("  STORAGE_API_PutReturnPathConfiguration status = %d",status));
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
                if(retpath_config->device_type == ETHERNET_DEV)
                {
                    SYSTEM_ToggleFrontPanelLED(FEATURE_ID_WI_FI, WIFI_STATE_IDLE);
                }
                else if(retpath_config->device_type == WIFI_DEV)
                {
                    if(TRUE == ENGAPIWifiIsConnected())
                    {
                        SYSTEM_ToggleFrontPanelLED(FEATURE_ID_WI_FI, WIFI_STATE_CONNECTED);
                    }
                    else
                    {
                        SYSTEM_ToggleFrontPanelLED(FEATURE_ID_WI_FI, WIFI_STATE_CONNECTION_DROP);
                    }
                }
#endif
            }
#ifdef FEATURE_HMC_NWMGR_SUPPORTED

        }
        else
        {
            EPGE_ERROR_DBG(("APIOfsSelectNwDevAndPort status NOT OK"));
        }
#endif
    }
    EPGE_DBG((" ENGAPIStorageSetReturnPathConfiguration status = %d",status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetReturnPathConfiguration"));
    return status;
}
#endif /* FEATURE_SELECT_NETWORK_INTERFACE */

STATUS ENGAPIStorageGetStartupService(_out_ SERVICE_CHANNEL_NUM *channel_num)
{
    STATUS status = ERROR;
    NVRAM_STARTUP_SERVICE nv_startup_srv = {0};
    SERVICE_REF startup_serv = {0};
    LOCATOR  serv_loc = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageGetStartupService"));

    if(channel_num != NULL)
    {

        if(TRUE == CLIENT_IsStartupServStoredAsTriplet())
        {
            status = STORAGE_API_GetStartUpServiceRef(&startup_serv);
            EPGE_DBG(("ENGAPIStorageGetStartupService:  STORAGE_API_GetStartUpServiceRef: status = %d", status));
            if(status == OK)
            {
                serv_loc.loc.srv_ref.service_id = startup_serv.service_id;
                serv_loc.loc.srv_ref.transport_stream_id = startup_serv.transport_stream_id;
                serv_loc.loc.srv_ref.original_network_id = startup_serv.original_network_id ;
                serv_loc.loc_type = LOCATOR_TYPE_DVB_SERVICE;
                status = DVBSIM_GetPseudoChannelNumber(&serv_loc,channel_num);

                EPGE_DBG(("ENGAPIStorageGetStartupService: channel_num = [%d]", *channel_num));
            }

        }
        else
        {
            status =  STORAGE_API_GetStartUpService(&nv_startup_srv);
            EPGE_DBG(("ENGAPIStorageGetStartupService:  STORAGE_API_GetStartUpService: status = %d", status));
            if (status == OK )
            {
                *channel_num = nv_startup_srv.pseudo_channel_num;
                EPGE_DBG(("ENGAPIStorageGetStartupService: channel_num = [%d]", *channel_num));
            }
        }
    }

    EPGE_EXIT_DBG(("ENGAPIStorageGetStartupService"));

    return status;
}

STATUS ENGAPIStorageGetMediaControl(_out_ PERSISTENT_MEDIA_CONTROL *media_control)
{
    STATUS status = ERROR;
    NVRAM_MEDIA_CONTROL nv_media_control = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageGetMediaControl "));

    status =  STORAGE_API_GetMediaControl(&nv_media_control);
    EPGE_DBG(("ENGAPIStorageGetMediaControl:  STORAGE_API_GetMediaControl:"
        " returned status[%d]", status));
    if (status == OK)
    {
        media_control->slideshow_delay = nv_media_control.slideshow_delay;
    }

    EPGE_DBG(("ENGAPIStorageGetMediaControl status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetMediaControl "));
    return status;
}

STATUS ENGAPIStorageSetMediaControl(_in_ PERSISTENT_MEDIA_CONTROL *media_control)
{
    STATUS status = ERROR;
    NVRAM_MEDIA_CONTROL nv_media_control = {0};

    EPGE_ENTRY_DBG((" ENGAPIStorageSetMediaControl"));

    status =  STORAGE_API_GetMediaControl(&nv_media_control);

    if (status == OK)
    {
        if (media_control->commit_mask & COMMIT_SLIDE_SHOW_DELAY)
        {
            nv_media_control.slideshow_delay = media_control->slideshow_delay;
            status =  STORAGE_API_PutMediaControl(&nv_media_control);
            EPGE_DBG(("ENGAPIStorageSetMediaControl:  STORAGE_API_PutMediaControl()"
                " returned status [%d]", status));
        }
    }

    EPGE_DBG(("ENGAPIStorageSetMediaControl: status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetMediaControl "));
    return status;
}

STATUS ENGAPIStorageGetEPGServiceListInfo
    (_in_ UBYTE list_index, _out_ EPG_SERVICE_LIST_INFO* list_info)
{
    STATUS                      status = ERROR;
    NVRAM_EPG_SERVICE_LIST_INFO data   = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageGetEPGServiceListInfo"));

    if (list_info != NULL)
    {
        status =  STORAGE_API_GetEPGServiceListInfo(&data, list_index);
        if (status == OK)
        {
            /*First Nibble is sort type*/
            list_info->sort_type = data.sort_criteria & 0x0F;
            /*Second nibble is sort order*/
            list_info->sort_order = (data.sort_criteria & 0xF0) >> 4;
            list_info->surf_mode = data.surf_mode;
        }
    }

    EPGE_DBG(("ENGAPIStorageGetEPGServiceListInfo list_index = %d "
        "list_info->sort_type = 0x%x order = 0x%x data.sort_criteria  = 0x%x",
        list_index, list_info->sort_type, list_info->sort_order, data.sort_criteria));

    EPGE_DBG(("ENGAPIStorageGetEPGServiceListInfo status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetEPGServiceListInfo "));

    return status;
}

STATUS ENGAPIStorageSetEPGServiceListInfo
    (_in_ UBYTE list_index, _in_ EPG_SERVICE_LIST_INFO* list_info)
{
    STATUS                      status = ERROR;
    NVRAM_EPG_SERVICE_LIST_INFO data   = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageSetEPGServiceListInfo"));

    if (list_info != NULL)
    {
        /*First LSB Nibble is sort type*/
        data.sort_criteria = (list_info->sort_type) & 0x0F;
        /*Second MSB nibble is sort order*/
        data.sort_criteria |= ((list_info->sort_order) << 4 ) & 0xF0;
        data.surf_mode =  list_info->surf_mode;

        status =  STORAGE_API_PutEPGServiceListInfo(&data, list_index);
    }

    EPGE_DBG(("ENGAPIStorageSetEPGServiceListInfo list_index = %d "
        "list_info->sort_type = 0x%x order = 0x%x data.sort_criteria  = 0x%x",
        list_index,list_info->sort_type, list_info->sort_order, data.sort_criteria));

    EPGE_DBG(("ENGAPIStorageSetEPGServiceListInfo status[%d]", status));

    EPGE_EXIT_DBG(("ENGAPIStorageSetEPGServiceListInfo "));
    return status;
}

/*  Gets the saved "Spending Limit" from the CASM in the form of a string */
STATUS ENGAPIStorageGetSpendingLimitString(_out_ UBYTE* spending_limit)
{
    GCA_STATUS gca_status  = GCA_NOT_SUPPORTED;
    STATUS status = ERROR;
    CA_DATA individual = {0};
    UBYTE buffer[EPGE_MAX_PRICE_STRING_LENGTH] = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageGetSpendingLimitString "));
    if (spending_limit != NULL)
    {
        individual.buffer = buffer;
        individual.buffer_length = EPGE_MAX_PRICE_STRING_LENGTH;

        gca_status = APICaUserGetIndividualSpendingLimit(CA_SUPER_USER_ID, &individual);
        if (gca_status == GCA_OK)
        {
            memcpy((UBYTE*)spending_limit, (const UBYTE*)buffer, (size_t)individual.buffer_length);
            status = OK;
        }
    }

    EPGE_DBG(("ENGAPIStorageGetSpendingLimitString spending limit = %s,  status[%d]", spending_limit, status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetSpendingLimitString "));
    return status;
}

/*  Saves "Spending Limit string" in the CASM.  */
STATUS ENGAPIStorageSetSpendingLimitString(_in_ UBYTE* spending_limit)
{
    GCA_STATUS  gca_status  = GCA_NOT_SUPPORTED;
    STATUS      status      = ERROR;
    CA_PRICE    individual  = {0};
    ULONG       spendingLimitMantissa = 0;
    BYTE        spendingLimitExponent = 0;

    EPGE_ENTRY_DBG(("ENGAPIStorageSetSpendingLimitString "));

    if (spending_limit != NULL)
    {
        CalculateMantissaExponentFromString(spending_limit, &spendingLimitMantissa,
            &spendingLimitExponent);
        individual.mantissa = spendingLimitMantissa;
        individual.exponent = spendingLimitExponent;

        gca_status = APICaUserSetIndividualSpendingLimit(CA_SUPER_USER_ID, &individual);
        if (gca_status == GCA_OK)
        {
            status = OK;
        }
        else
        {
            status = ERROR;
        }
    }
    EPGE_DBG(("ENGAPIStorageSetSpendingLimitString spending limit = %s, status[%d]", spending_limit,status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetSpendingLimitString "));
    return status;
}


/*  Saves "password" in the VERIFIER.   */
STATUS ENGAPIStorageSetPassword(_in_ UBYTE user_id, _in_ UBYTE *password, _in_ UBYTE password_length)
{
    GCA_STATUS gca_status  = GCA_NOT_SUPPORTED;
    STATUS status = ERROR;
    PINCODEOVERLAY pincode = {0};

#ifdef FEATURE_AMS
    STATUS          ams_status  = ERROR;
    AMS_DATA_BUCKET data        = {{0}};
#endif

    EPGE_ENTRY_DBG(("ENGAPIStorageSetPassword "));
    if (CLIENT_AreUserRestrictionsManagedByMW() == FALSE)
    {
        pincode.pincode_as_ulong = (ULONG)atol((const char*)password);
        pincode.pincode_as_ulong = (ULONG)GET_32BIGEND((UBYTE *)pincode.pincode_as_byte_array);

        gca_status = APICaUserSetPassword(user_id, pincode.pincode_as_byte_array, (UBYTE)4);
    }
    else
    {
        if (OK == PINMAN_SetSecondaryPassword(GENERIC_PIN_TYPE_NV_1, password, password_length))
        {
            gca_status = GCA_OK;
        }
    }

    EPGE_DBG(("ENGAPIStorageSetPassword password set = %s, gca_status = [%d]", pincode.pincode_as_byte_array, gca_status));
    if (gca_status == GCA_OK)
    {
        status = OK;
#ifdef FEATURE_AMS
     if (gca_status == GCA_OK)
     {
         data.ams_log_info.data_type = AMS_DATA_TYPE_PARENTAL_PIN;
         data.ams_log_info.action_id = AMS_ACTION_ID_CHANGED;
         ams_status = AMSDATA_MakePayloadAndLog(&data);
         EPGE_DBG(("ENGAPIStorageSetPassword: AMSDATA_MakePayloadAndLog:status[%d]",
                    ams_status));
     }
#endif
    }

    EPGE_DBG(("ENGAPIStorageSetPassword status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetPassword "));
    return status;
}

/*  Saves "password" in the VERIFIER.   */
STATUS ENGAPIStorageSetPasswordWithMasterPin(_in_ UBYTE user_id, _in_ UBYTE *password, _in_ UBYTE password_length)
{
    GCA_STATUS gca_status  = GCA_NOT_SUPPORTED;
    STATUS status = ERROR;
    PINCODEOVERLAY pincode = {0};
    UBYTE *magic_pin = NULL;
    UBYTE pin_len = 0;

    EPGE_ENTRY_DBG(("ENGAPIStorageSetPasswordWithMasterPin "));
    if((status = CLIENT_GetMagicPINCode(&magic_pin, &pin_len)) == ERROR)
    {
        /*failed to fetch magic pin from client.h */
        EPGE_DBG(("ENGAPIStorageSetPasswordWithMasterPin: CLIENT_GetMagicPINCode failed"));
    }
    else if (CLIENT_AreUserRestrictionsManagedByMW() == FALSE)
    {
        pincode.pincode_as_ulong = (ULONG)atol((const char*)password);
        pincode.pincode_as_ulong = (ULONG)GET_32BIGEND((UBYTE *)pincode.pincode_as_byte_array);

        gca_status = APICaUserSetPasswordWithMasterPin(user_id, pincode.pincode_as_byte_array, (UBYTE)4,magic_pin,pin_len);
    }
    else
    {
        if (OK == PINMAN_SetSecondaryPassword(GENERIC_PIN_TYPE_NV_1, password, password_length))
        {
            gca_status = GCA_OK;
        }
    }

    EPGE_DBG(("ENGAPIStorageSetPasswordWithMasterPin password set = %s, gca_status = [%d]", pincode.pincode_as_byte_array, gca_status));
    if (gca_status == GCA_OK)
    {
        status = OK;
    }

    EPGE_DBG(("ENGAPIStorageSetPasswordWithMasterPin status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetPasswordWithMasterPin "));
    return status;
}

/*  Gets the audio volume level in percentage from NvRAM */
STATUS ENGAPIStorageGetAudioVolume(_out_ USHORT *percentage_level)
{
    STATUS status = ERROR;
    BOOLEAN balance = FALSE;
    BYTE right_level  = 0;
    BYTE left_level = 0;
    BYTE min_level = 0;
    BYTE max_level = 0;
    SHORT x = 0;
    BYTE y = 0;

    status = APIEnquireAudioLimits(&min_level, &max_level, &balance);

    if (status == OK)
    {
        status = APIGetVolume(&left_level, &right_level);
    }

    if (status == OK)
    {
        x = (SHORT)((((left_level + right_level) / 2) - min_level) * 100);
        y = max_level - min_level;

        if (0 != y)
        {
            *percentage_level = x / y;

            if ((2 * (x % y)) >= y)
            {
                (*percentage_level)++;
            }
        }
        else
        {
            *percentage_level = 0;
        }
    }
    return status;
}

/* Sets the audio output level in RAM and starts a timer based on client requirement
   to store audio volume with Middleware in NVRAM. If force_unmute->TRUE volume
   will be unmute if in mute state, else mute state is not affected */
STATUS ENGAPIStorageSetAudioVolume(_in_ USHORT  value,
    _in_ BOOLEAN force_unmute)
{
    STATUS  status      = ERROR;
    BOOLEAN balance     = FALSE;
    BYTE    set_level    = 0;
    BYTE    min_level   = 0;
    BYTE    max_level   = 0;
    SHORT   x           = 0;
    BOOLEAN mutestatus  = FALSE;
    BYTE    get_level   = 0;
    ULONG volume_level = 0;
    EPGE_ENTRY_DBG(("ENGAPIStorageSetAudioVolume"));

    if (value <= 100)
    {
        status = APIEnquireAudioLimits(&min_level, &max_level, &balance);
    }
    if (status == OK)
    {
        x = (SHORT)((max_level - min_level) * value);
        set_level = (UBYTE)(x / 100);

        if ((x % 100) >= 50)
        {
            set_level++;
        }

        set_level += min_level;
        status = STORAGE_SetAudioVolumeToCore(set_level, force_unmute);
    }
    EPGE_EXIT_DBG(("ENGAPIStorageSetAudioVolume "));
    return status;

}

/* Sets the audio output level in RAM based on the current volume level and
   starts a timer based on client requirement to store audio volume with
   Middleware in NVRAM. If force_unmute->TRUE volume
   will be unmute if in mute state, else mute state is not affected */
STATUS ENGAPIStorageSetAudVolBasedOnCurrentVol(_in_ USHORT  value,
    _in_ BOOLEAN force_unmute)
{
    STATUS  status      = ERROR;
    BYTE    setLevel    = 0;
    SHORT   volume_level = 0;
    BOOLEAN mutestatus  = FALSE;
    BYTE    get_level   = 0;

    EPGE_ENTRY_DBG(("ENGAPIStorageSetAudVolBasedOnCurrentVol"));
    status = APIGetVolume(&get_level,&get_level);
    if(status == OK)
    {
        volume_level = (SHORT)(((get_level + get_level) / 2) * value);
        setLevel = (UBYTE)(volume_level / 100);
        if (get_level != setLevel)
        {
            if (force_unmute == TRUE)
            {
                ENGAPISystemGetMuteState(&mutestatus);
                /*If muted, unmute it before changing the volume*/
                if (mutestatus == TRUE)
                {
                    ENGAPISystemSetMuteState(FALSE, FALSE);
                }
            }
            status = SetAudioVolumeToCore(setLevel, setLevel);
        }
    }
    EPGE_EXIT_DBG(("ENGAPIStorageSetAudVolBasedOnCurrentVol "));
    return status;

}


#ifdef FEATURE_PSTN_CALLBACK
/*  Get the Modem Control from CORE NVRAM   */
STATUS ENGAPIStorageGetModemControl(_out_ PERSISTENT_MODEM_CONTROL *modem_ctrl)
{
    STATUS              status      =   ERROR;
    MODEM_PARAMS        modemConfig =   {0};
    TELEPHONE_NUMBERS   modemPrefix = {{0}};

    EPGE_ENTRY_DBG(("ENGAPIStorageGetModemControl "));
    if (modem_ctrl != NULL)
    {
        status  =   APIGetCaModemConfigure (&modemConfig, &modemPrefix);
        if (status == OK)
        {
            modem_ctrl->modemSupported = TRUE;
            modem_ctrl->dialToneMode = modemConfig.dialling_mode;
            /* los Time */
            modem_ctrl->lossTime = modemConfig.carrier_loss_time;
            /* Prefix adjustment */
            AdjustModemControlPrefixFromCoreParam(&modemPrefix, modem_ctrl);
            /* Detect Time */
            modem_ctrl->detectTime = modemConfig.carrier_detect_time;
            /* Wait Time */
            modem_ctrl->waitTime = modemConfig.carrier_wait;
            memcpy(&modem_ctrl->telephoneNumber,&modemPrefix.dial_number,(TELEPHONE_NUMBER_SIZE));
        }
        else
        {
            EPGE_DBG((" MODEM NOT SUPPORTED"));
            modem_ctrl->modemSupported = FALSE;
        }
    }

    EPGE_DBG(("ENGAPIStorageGetModemControl status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetModemControl "));
    return status;
}

/*  Set the Modem Control to CORE NVRAM   */
STATUS ENGAPIStorageSetModemControl(_in_ PERSISTENT_MODEM_CONTROL *modem_ctrl)
{
    STATUS              status      =   ERROR;
    MODEM_PARAMS        modemConfig =   {0};
    TELEPHONE_NUMBERS   modemPrefix = {{0}};

    EPGE_ENTRY_DBG(("ENGAPIStorageSetModemControl "));
    if (modem_ctrl != NULL)
    {
        status  =   APIGetCaModemConfigure (&modemConfig, &modemPrefix);
        if (status == OK)
        {
            modemConfig.dialling_mode       =   (DIAL_MODE)modem_ctrl->dialToneMode ;
            /* Wait Time */
            modemConfig.carrier_wait        =   modem_ctrl->waitTime;
            /*Prefix adjustment */
            AdjustModemControlPrefixToCoreParam(&modemPrefix, modem_ctrl);
            memcpy(&modemPrefix.dial_number, &modem_ctrl->telephoneNumber,(TELEPHONE_NUMBER_SIZE));
            /* Detect Time */
            modemConfig.carrier_detect_time  =  modem_ctrl->detectTime;
            /* loss Time */
            modemConfig.carrier_loss_time    =  modem_ctrl->lossTime;
            /* update all fields */
            modemConfig.update_mask          =    0xFFFF;

            status = APISetCaModemConfigure (&modemConfig, &modemPrefix);
        }
    }

    EPGE_DBG(("ENGAPIStorageSetModemControl status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetModemControl "));
    return status;
}
#endif /* FEATURE_PSTN_CALLBACK */

/* Function to check vailid User profile property */
BOOLEAN ENGAPIStorageIsValidUserProfileProperty(_in_ ULONG commit_mask)
{
    BOOLEAN is_valid_prop = FALSE;

    EPGE_ENTRY_DBG(("ENGAPIStorageIsValidUserProfileProperty "));

    if (f_user_profile_info.settings_updated == TRUE)
    {
        switch (commit_mask)
        {
        case COMMIT_PROFILE_SURFMODE_MASK:
            is_valid_prop = IsValidUserProfileProperty(PROPERTY_ID_SURF_MODE);
            break;

        case COMMIT_BANNER_DISPLAY_TIMEOUT_MASK:
            is_valid_prop = IsValidUserProfileProperty(PROPERTY_ID_BANNER_DISPLAY_TIMEOUT);
            break;

        case COMMIT_REMINDER_NOTIFICATION_TIME_MASK:
            is_valid_prop = IsValidUserProfileProperty(PROPERTY_ID_REMINDER_NOTIFICATION_TIME);
            break;

        case COMMIT_JUMP_OFFSET_DURATION_MASK:
            is_valid_prop = IsValidUserProfileProperty(PROPERTY_ID_TRICK_MODE_JUMP_DURATION);
            break;

        case COMMIT_SUBTITLE_LANGUAGE_MASK:
            is_valid_prop = IsValidUserProfileProperty(PROPERTY_ID_SUBTITLE_LANG);
            break;

        case COMMIT_PROFILE_PARENTAL_RATING_MASK:
            is_valid_prop = IsValidUserProfileProperty(PROPERTY_ID_PARENTAL_RATING);
            break;

        case COMMIT_PROFILE_VIEWING_TIME_MASK:
            is_valid_prop = IsValidUserProfileProperty(PROPERTY_ID_VIEWING_START_TIME);
            is_valid_prop &= IsValidUserProfileProperty(PROPERTY_ID_VIEWING_DURATION);
            break;

        default:
            EPGE_DBG(("ENGAPIStorageIsValidUserProfileProperty default"));
            break;
        }
    }

    EPGE_DBG(("ENGAPIStorageIsValidUserProfileProperty is_valid_prop[%d]",
        is_valid_prop));
    EPGE_EXIT_DBG(("ENGAPIStorageIsValidUserProfileProperty "));
    return is_valid_prop;
}

void ENGAPIStorageRegisterTMSSettingsChangeHandler(_in_ StorageSettingsChangeTMSCallback callback)
{
    EPGE_ENTRY_DBG(("ENGAPIStorageRegisterTMSSettingsChangeHandler "));

    f_notifyTMSStorageSettingsChange = callback;

    EPGE_EXIT_DBG(("ENGAPIStorageRegisterTMSSettingsChangeHandler "));
}

/* length      - length of the string
 * format      - zero means start from idx=0 to num_valid_bytes
 *               positive value means leading chars Left-to-Right
 *               negative value means trailing chars Left-to-Right
 * start_index - start_index of formatted sub-string
 * end_index   - end_index of formatted sub-string
 * */
static void getSubstringBounds(_in_ USHORT length, _in_ SHORT format,
                                _out_ USHORT *start_index,
                                _out_ USHORT *end_index)
{
    int inner_bound = 0;
    int outer_bound = 0;
    /* length of zero size is not expected, as it will crash at the division below.
     * But, it is called with zero length from STORAGE_INIT() before CA_EV_MODULE_CONFIG.
     * So, returning without action
     * */
    if (length == 0)
    {
        EPGE_ERROR_DBG(("Input string length cannot be zero. Do nothing and abort"));
        return;
    }

    /* limit format boundary to length of text */
    if (format == 0 || format < -length || format > length)
    {
        EPGE_DBG(("format = %d is beyond length = %d\n",format,length));
        format = length;
    }
    /*
     * ob = outer_bound
     * ib = inner_bound
     *
     * format = 4:      ib=4;ob=0 (swap to arrange)
     * |####>|-------------------------------------------|
     * ib    ob                                          n
     *
     * format = -4:     ib=n-4;ib=n
     * |-------------------------------------------|<####|
     *                                             ib    ob
     *
     * format = 0:      ib=0;ob=n
     * |#################################################|
     * ib                                                ob
     *
     * */
    inner_bound = (length + format)%length;/*inward boundary of substring*/
    outer_bound = abs(inner_bound - format);/*outward boundary of substring*/
    /*swap the indices if they are out of order*/
    if (inner_bound > outer_bound)
    {
        inner_bound^=outer_bound;
        outer_bound = inner_bound^outer_bound;
        inner_bound^=outer_bound;
        EPGE_DBG(("swapped\n"));
    }
    EPGE_DBG(("start:%d ;outer_bound:%d\n",inner_bound, outer_bound));
    *start_index = inner_bound;
    *end_index = outer_bound;
}

static STATUS UpdateCAStbIdStringToFriendlyName(_in_ STB_FRIENDLY_NAME_TYPE friendly_name_type,
    _in_ UBYTE * friendly_name_str, _in_ UBYTE hardware_id, _in_ SHORT display_format,
    _out_ STORAGE_UPNP_DEVICE_SETTINGS *upnp_settings)
{
    STATUS status = ERROR;
    USHORT idx = 0;
    USHORT start_index = 0;
    USHORT end_index = 0;
    UBYTE stb_id[HEX_BYTE_STRING_LEN + 1]={0};
    UBYTE *ca_stb_id_str = NULL;
    UBYTE ca_stb_id[CA_STB_MAX_DATA_LENGTH] = {0};
    ULONG num_valid_bytes = 0;

    if ((friendly_name_str != NULL) && (upnp_settings != NULL))
    {
        status = ENGAPIDiagnosticsGetCaStbId(ca_stb_id, &num_valid_bytes);
        EPGE_DBG(("UpdateCAStbIdStringToFriendlyName:ENGAPIDiagnosticsGetCaStbId: status[%d] num_valid_bytes[%d]",
            status, num_valid_bytes));

        if (OK == status)
        {
            ca_stb_id_str = (UBYTE *)APIMalloc((num_valid_bytes * HEX_BYTE_STRING_LEN)+1);
            if (ca_stb_id_str != NULL)
            {
                memset (ca_stb_id_str, 0x00, ((num_valid_bytes * HEX_BYTE_STRING_LEN)+1));
                getSubstringBounds(num_valid_bytes, display_format/HEX_BYTE_STRING_LEN, &start_index, &end_index);
                EPGE_DBG(("start_index = %d; end_index = %d\n",start_index, end_index));
                for (idx = start_index; idx < end_index; idx++)
                {
                    sprintf((char *)stb_id, "%02x",ca_stb_id[idx]);
                    APIStrCat(ca_stb_id_str, stb_id);
                }
                EPGE_DBG(("SUBSTR:%s\n",ca_stb_id_str));
                if (friendly_name_type == STB_FRIENDLY_NAME_TYPE_HW_ID_STB_CA_LABEL)
                {
                    snprintf((char *)upnp_settings->friendly_name,
                        (EPGE_NV_MAX_FRIENDLY_NAME_SIZE - 1),
                        "%s0x%x-%s",(char *)friendly_name_str,hardware_id,ca_stb_id_str);
                }
                else
                {
                    snprintf((char *)upnp_settings->friendly_name,
                        (EPGE_NV_MAX_FRIENDLY_NAME_SIZE - 1),
                        "%s%s",(char *)friendly_name_str,ca_stb_id_str);
                }
                EPGE_DBG(("UpdateCAStbIdStringToFriendlyName:ca_stb_id_str[%s]",ca_stb_id_str));
            }

            if(ca_stb_id_str != NULL)
            {
                APIFree(ca_stb_id_str);
            }
        }
    }
    EPGE_DBG(("UpdateCAStbIdStringToFriendlyName: status[%d] friendly_name[%s]",
        status, upnp_settings->friendly_name));

    return status;
}

static void UpdateCAStbChipIdStringToFriendlyName(_in_ UBYTE * friendly_name_str,
     _in_ SHORT display_format,
     _out_ STORAGE_UPNP_DEVICE_SETTINGS *upnp_settings)
{
    STATUS status = ERROR;
    USHORT idx = 0;
    USHORT start_index = 0;
    USHORT end_index = 0;
    UBYTE chip_id[HEX_BYTE_STRING_LEN + 1]={0};
    UBYTE *ca_stb_chip_id_str = NULL;
    UBYTE ca_stb_chip_id[CA_STB_MAX_DATA_LENGTH] = {0};
    ULONG num_valid_bytes = 0;

    if ((friendly_name_str != NULL) && (upnp_settings != NULL))
    {
        status = ENGAPIDiagnosticsGetCaChipId(ca_stb_chip_id, &num_valid_bytes);
        EPGE_DBG(("UpdateCAStbChipIdStringToFriendlyName:ENGAPIDiagnosticsGetCaChipId: status[%d] num_valid_bytes[%d]",
            status, num_valid_bytes));

        if (OK == status)
        {
            ca_stb_chip_id_str = (UBYTE *)APIMalloc((num_valid_bytes * HEX_BYTE_STRING_LEN)+1);
            if (ca_stb_chip_id_str != NULL)
            {
                memset (ca_stb_chip_id_str, 0x00, ((num_valid_bytes * HEX_BYTE_STRING_LEN)+1));
                getSubstringBounds(num_valid_bytes, display_format/HEX_BYTE_STRING_LEN, &start_index, &end_index);
                EPGE_DBG(("start_index = %d; end_index = %d\n",start_index, end_index));
                for (idx = start_index; idx < end_index; idx++)
                {
                    sprintf((char *)chip_id, "%02x",ca_stb_chip_id[idx]);
                    APIStrCat(ca_stb_chip_id_str, chip_id);
                }
                snprintf((char *)upnp_settings->friendly_name, (EPGE_NV_MAX_FRIENDLY_NAME_SIZE - 1),
                        "%s%s",(char *)friendly_name_str,ca_stb_chip_id_str);
                EPGE_DBG(("UpdateCAStbLabelIdStringToFriendlyName:ca_stb_chip_id_str[%s]",ca_stb_chip_id_str));
                APIFree(ca_stb_chip_id_str);
            }
            else
            {
                status = ERROR;
            }
        }
        if (status != OK)
        {
            snprintf((char *)upnp_settings->friendly_name, (EPGE_NV_MAX_FRIENDLY_NAME_SIZE - 1),"%s",(char *)friendly_name_str);
        }
        EPGE_DBG(("UpdateCAStbLabelIdStringToFriendlyName: status[%d] friendly_name[%s]", status, upnp_settings->friendly_name));
    }
}

static STATUS GetDefaultFriendlyName(_out_ STORAGE_UPNP_DEVICE_SETTINGS *upnp_settings)
{
    STATUS status = ERROR;
    ULONG card_id = 0;
    UBYTE card_id_checkdigit = 0;
    DIAGNOSTICS_HARDWARE stb_info = {0};
    STB_FRIENDLY_NAME_INFO friendly_name = {0};
    UBYTE *friendly_name_str = (UBYTE *)"";

    status = CLIENT_GetSTBFriendlyName(&friendly_name);
    EPGE_DBG(("ENGAPIStorageGetUpnpDeviceSettings: CLIENT_GetSTBFriendlyName status[%d]", status));

    if (OK == status)
    {
        /* Updating the friendly name string, if string is not NULL, otherwise empty string is set */
        if (NULL != friendly_name.str)
        {
            friendly_name_str = friendly_name.str;
            EPGE_DBG(("ENGAPIStorageGetUpnpDeviceSettings: CLIENT_GetSTBFriendlyName friendly_name_str[%s]",
                friendly_name_str));
        }

        ENGAPIDiagnosticsGetHardwareDiagnostics(&stb_info);

        switch(friendly_name.friendly_name_type)
        {
            case STB_FRIENDLY_NAME_TYPE_STB_ID:
                EPGE_DBG(("Case: STB_FRIENDLY_NAME_TYPE_STB_ID"));
                snprintf((char *)upnp_settings->friendly_name,
                    (EPGE_NV_MAX_FRIENDLY_NAME_SIZE - 1),
                    "%s0x%x-%lu", (char *)friendly_name_str,
                    stb_info.hardwareID,
                    stb_info.serialNumber);
                break;

            case STB_FRIENDLY_NAME_TYPE_SC_ID:
                EPGE_DBG(("Case: STB_FRIENDLY_NAME_TYPE_SC_ID"));
                VIDEOGUARD_GetSmartCardID(&card_id);
                /*1937885: Setting the smart card ID according to the Viasat requirement.
                           If a different format is required by some other project,
                           we would need a configuration*/
                VIDEOGUARD_GetSmartCardIDCheckDigit(&card_id_checkdigit);
                if (card_id != 0)
                {
                    snprintf((char *)upnp_settings->friendly_name,
                        (EPGE_NV_MAX_FRIENDLY_NAME_SIZE - 1), "%s0%ld%d",
                        (char *)friendly_name_str, card_id,card_id_checkdigit);
                }
                break;

            case STB_FRIENDLY_NAME_TYPE_STRING_SERIAL_NUM:
                EPGE_DBG(("Case: STB_FRIENDLY_NAME_TYPE_STRING_SERIAL_NUM"));
                snprintf((char *)upnp_settings->friendly_name,
                    (EPGE_NV_MAX_FRIENDLY_NAME_SIZE - 1),
                    "%s%lu",(char *)friendly_name_str,stb_info.serialNumber);
                break;

            case STB_FRIENDLY_NAME_TYPE_HW_ID_STB_CA_LABEL:
            case STB_FRIENDLY_NAME_TYPE_STB_CA_LABEL:
                EPGE_DBG(("Case: STB_FRIENDLY_NAME_TYPE_STB_CA_LABEL and STB_FRIENDLY_NAME_TYPE_HW_ID_STB_CA_LABEL"));
                UpdateCAStbIdStringToFriendlyName(friendly_name.friendly_name_type, friendly_name_str,
                    stb_info.hardwareID, SUBSTR_FULL_LENGTH, upnp_settings);
                break;
            case STB_FRIENDLY_NAME_TYPE_STB_CA_LABEL_TRAILING_DIGITS:
                EPGE_DBG(("Case: STB_FRIENDLY_NAME_TYPE_STB_CA_LABEL_TRAILING_DIGITS"));
                UpdateCAStbIdStringToFriendlyName(friendly_name.friendly_name_type, friendly_name_str,
                    stb_info.hardwareID, SUBSTR_TRAILING_FOUR_DIGITS, upnp_settings);
                break;
            case STB_FRIENDLY_NAME_TYPE_STB_CA_LABEL_LEADING_DIGITS:
                EPGE_DBG(("Case: STB_FRIENDLY_NAME_TYPE_STB_CA_LABEL_LEADING_DIGITS"));
                UpdateCAStbIdStringToFriendlyName(friendly_name.friendly_name_type, friendly_name_str,
                    stb_info.hardwareID, SUBSTR_LEADING_FOUR_DIGITS, upnp_settings);
                break;
            case STB_FRIENDLY_NAME_TYPE_CA_STB_ID_ONLY_LABEL:
                EPGE_DBG(("Case: STB_FRIENDLY_NAME_TYPE_CA_STB_ID_ONLY_LABEL"));
                UpdateCAStbChipIdStringToFriendlyName(friendly_name_str, SUBSTR_FULL_LENGTH, upnp_settings);
                break;
            case STB_FRIENDLY_NAME_TYPE_CA_STB_ID_ONLY_LABEL_TRAILING_DIGITS:
                EPGE_DBG(("Case: STB_FRIENDLY_NAME_TYPE_CA_STB_ID_ONLY_LABEL_TRAILING_DIGITS"));
                UpdateCAStbChipIdStringToFriendlyName(friendly_name_str, SUBSTR_TRAILING_FOUR_DIGITS, upnp_settings);
                break;
            case STB_FRIENDLY_NAME_TYPE_CA_STB_ID_ONLY_LABEL_LEADING_DIGITS:
                EPGE_DBG(("Case: STB_FRIENDLY_NAME_TYPE_CA_STB_ID_ONLY_LABEL_LEADING_DIGITS"));
                UpdateCAStbChipIdStringToFriendlyName(friendly_name_str, SUBSTR_LEADING_FOUR_DIGITS, upnp_settings);
                break;
            default:
                status = ERROR;
                break;
        }
    }
    upnp_settings->is_user_set_friendly_name = FALSE;

    return status;
}



/*
 * ENGAPIStorageGetUpnpDeviceSettings
 * This function is intentionally brought outside FEATURE_EPGE_UPNP_DEVICE_SETTINGS,
 * as it helps in avoiding duplication of code for DIAL.
 * DIAL shares the same friendly name as UPNP
 * Keep this function independent of it, as it is used by non-UPNP features as well
 * */
STATUS ENGAPIStorageGetUpnpDeviceSettings(_out_ STORAGE_UPNP_DEVICE_SETTINGS *upnp_settings)
{
    STATUS status = ERROR;
    NVRAM_UPNP_DEVICE_SETTINGS nv_upnp_settings = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageGetUpnpDeviceSettings "));

    if (NULL != upnp_settings)
    {
        status =  STORAGE_API_GetUpnpDeviceSetings(&nv_upnp_settings);
        EPGE_DBG(("ENGAPIStorageGetUpnpDeviceSettings:  STORAGE_API_GetUpnpDeviceSetings:"
            " returned status[%d]", status));
        if (status == OK)
        {
            upnp_settings->enabled_services =
                nv_upnp_settings.enabled_services;

            EPGE_DBG(("ENGAPIStorageGetUpnpDeviceSettings: Nvram Friendly"
                " name:[%s]", nv_upnp_settings.friendly_name));

            if(nv_upnp_settings.friendly_name[0] != '\0')
            {
                memcpy((char *)upnp_settings->friendly_name,
                    (const char *)nv_upnp_settings.friendly_name,
                    EPGE_NV_MAX_FRIENDLY_NAME_SIZE);
                upnp_settings->is_user_set_friendly_name = TRUE;
            }
            else
            {
                status = GetDefaultFriendlyName(upnp_settings);
                EPGE_DBG(("ENGAPIStorageGetUpnpDeviceSettings: GetDefaultFriendlyName: status[%d]", status));
            }

            upnp_settings->friendly_name[EPGE_NV_MAX_FRIENDLY_NAME_SIZE - 1] =
                '\0';

            EPGE_DBG(("ENGAPIStorageGetUpnpDeviceSettings: Actual Friendly "
                " name:[%s], is_user_set:[%d]", upnp_settings->friendly_name,
                upnp_settings->is_user_set_friendly_name));
        }
    }

    EPGE_DBG(("ENGAPIStorageGetUpnpDeviceSettings status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetUpnpDeviceSettings "));
    return status;
}

#ifdef FEATURE_EPGE_UPNP_DEVICE_SETTINGS
STATUS ENGAPIStorageSetUpnpDeviceSettings(
    _in_ STORAGE_UPNP_DEVICE_SETTINGS *upnp_settings)
{
    NVRAM_UPNP_DEVICE_SETTINGS nv_upnp_settings = {0};
    STATUS status = ERROR;
    BOOLEAN is_commit = FALSE;

    EPGE_ENTRY_DBG((" ENGAPIStorageSetUpnpDeviceSettings"));

    if (COMMIT_NONE == upnp_settings->commit_mask)
    {
        return status;
    }

    if (upnp_settings->commit_mask & COMMIT_FRIENDLY_NAME)
    {
        status = UPNPCLIENT_SetDeviceProperty(upnp_settings->friendly_name,
            UPNP_DEVICE_PROPERTY_FRIENDLY_NAME);

        EPGE_DBG((" ENGAPIStorageSetUpnpDeviceSettings: "
            "APISetUpnpDeviceProperties status %d", status));

        /* Once the friendly name changes, UMS will do advertisement again
         * So that all services disabled first then started again
        */
        if (OK == status)
        {
            memcpy((char *)nv_upnp_settings.friendly_name,
                (const char *)upnp_settings->friendly_name,
                EPGE_NV_MAX_FRIENDLY_NAME_SIZE);

            APIControlUPnPServices(
                UPNP_SERVICES_ALL_SERVICES, FALSE);

            upnp_settings->commit_mask = COMMIT_ENABLED_SERVICES;
        }
    }

    if (upnp_settings->commit_mask & COMMIT_ENABLED_SERVICES)
    {
        is_commit = TRUE;
        nv_upnp_settings.enabled_services = upnp_settings->enabled_services;
        memcpy((char *)nv_upnp_settings.friendly_name,
            (const char *)upnp_settings->friendly_name,
            EPGE_NV_MAX_FRIENDLY_NAME_SIZE);
    }

    if (TRUE == is_commit)
    {
        status =  STORAGE_API_PutUpnpDeviceSetings(&nv_upnp_settings);
#ifdef FEATURE_EPGE_UPNP_DEVICE_SETTINGS
        UPNPCLIENT_ControlServices();
#endif
    }

    EPGE_DBG(("ENGAPIStorageSetUpnpDeviceSettings: status[%d]", status));

    EPGE_EXIT_DBG(("ENGAPIStorageSetUpnpDeviceSettings "));

    return status;
}
#endif /* FEATURE_EPGE_UPNP_DEVICE_SETTINGS */

#ifdef FEATURE_WIFI_AP_SUPPORT
static STATUS GetDefaultWifiAPFriendlyName(_out_ STORAGE_WIFI_AP_CONFIG_PARAMS *wifi_ap_settings)
{
    STATUS status = ERROR;
    DIAGNOSTICS_HARDWARE stb_info = {0};
    WIFI_AP_FRIENDLY_NAME_INFO friendly_name = {0};
    UBYTE *friendly_name_str = (UBYTE *)"";

    status = CLIENT_GetWifiAPFriendlyName(&friendly_name);
    EPGE_DBG(("GetDefaultWifiAPFriendlyName: CLIENT_GetWifiAPFriendlyName status[%d]", status));

    if (OK == status)
    {
        /* Updating the friendly name string, if string is not NULL, otherwise empty string is set */
        if (NULL != friendly_name.str)
        {
            friendly_name_str = friendly_name.str;
            EPGE_DBG(("GetDefaultWifiAPFriendlyName: CLIENT_GetWifiAPFriendlyName friendly_name_str[%s]",
                friendly_name_str));
        }

        if (OK == ENGAPIDiagnosticsGetHardwareDiagnostics(&stb_info))
        {
            if(friendly_name.friendly_name_type == WIFI_AP_FRIENDLY_NAME_TYPE_STB_ID)
            {
                snprintf((char *)wifi_ap_settings->apSSID,
                       (EPGE_NV_MAX_WIFI_AP_SSID_SIZE - 1),
                       "%s0x%x-%lu", (char *)friendly_name_str,
                       stb_info.hardwareID,
                       stb_info.serialNumber);
            }
            else
            {
                EPGE_DBG(("GetDefaultWifiAPFriendlyName: Undefined friendly name type status[%d]", status));
                status = ERROR;
            }
        }
    }

    return status;
}

STATUS ENGAPIStorageGetWifiAPPowerStatus(_out_ UBYTE *wifi_ap_power)
{
    STATUS status = ERROR;
    STORAGE_WIFI_ACCESS_POINT_PARAMS wifi_ap_config_params = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageGetWifiAPPowerStatus "));

    if(wifi_ap_power != NULL)
    {
        status =  STORAGE_API_GetWifiAPConfigParams(&wifi_ap_config_params);
        if (status == OK)
        {
            *wifi_ap_power = (wifi_ap_config_params.ap_interface & BYTE_UPPER_NIBBLE) >> SHIFT_BY_4;
        }
    }
    EPGE_DBG(("ENGAPIStorageGetWifiAPPowerStatus status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetWifiAPPowerStatus "));

    return status;
}

STATUS ENGAPIStorageSetWifiAPPowerStatus(_in_ UBYTE *wifi_ap_power)
{
    STATUS status = ERROR;
    STORAGE_WIFI_ACCESS_POINT_PARAMS wifi_ap_config_params = {0};

    EPGE_ENTRY_DBG((" ENGAPIStorageSetWifiAPPowerStatus"));

    if(wifi_ap_power != NULL)
    {
        status =  STORAGE_API_GetWifiAPConfigParams(&wifi_ap_config_params);
        if (status == OK)
        {
            wifi_ap_config_params.ap_interface =
                (wifi_ap_config_params.ap_interface & BYTE_LOWER_NIBBLE) | (*wifi_ap_power<< SHIFT_BY_4);
            status = STORAGE_API_PutWifiAPConfigParams(&wifi_ap_config_params);
        }
    }
    EPGE_DBG(("ENGAPIStorageSetWifiAPPowerStatus: status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetWifiAPPowerStatus "));
    return status;
}

STATUS ENGAPIStorageGetWifiAPPreference(_out_ UBYTE *wifi_ap_pref)
{
    STATUS status = ERROR;
    STORAGE_WIFI_ACCESS_POINT_PARAMS wifi_ap_config_params = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageGetWifiAPPreference "));

    if(wifi_ap_pref != NULL)
    {
        status =  STORAGE_API_GetWifiAPConfigParams(&wifi_ap_config_params);
        if (status == OK)
        {
            *wifi_ap_pref = wifi_ap_config_params.ap_interface & BYTE_LOWER_NIBBLE;
        }
    }
    EPGE_DBG(("ENGAPIStorageGetWifiAPPreference status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetWifiAPPreference "));
    return status;
}

STATUS ENGAPIStorageSetWifiAPPreference(_in_ UBYTE *wifi_ap_pref)
{
    STATUS status = ERROR;
    STORAGE_WIFI_ACCESS_POINT_PARAMS wifi_ap_config_params = {0};

    EPGE_ENTRY_DBG((" ENGAPIStorageSetWifiAPPreference"));

    if(wifi_ap_pref != NULL)
    {
        status =  STORAGE_API_GetWifiAPConfigParams(&wifi_ap_config_params);
        if (status == OK)
        {
            wifi_ap_config_params.ap_interface
                = (wifi_ap_config_params.ap_interface & BYTE_UPPER_NIBBLE) | (*wifi_ap_pref);
            status = STORAGE_API_PutWifiAPConfigParams(&wifi_ap_config_params);
        }
    }
    EPGE_DBG(("ENGAPIStorageSetWifiAPPreference: status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetWifiAPPreference "));
    return status;
}

STATUS ENGAPIStorageGetWifiAPConfigParams(_out_ STORAGE_WIFI_AP_CONFIG_PARAMS *wifi_ap_config_params)
{
    STATUS status = ERROR;
    STORAGE_WIFI_ACCESS_POINT_PARAMS st_wifi_ap_config_params = {0};
    CLIENT_WIFI_AP_CONFIG_PARAMS client_wifi_ap_config_params = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageGetWifiAPConfigParams "));

    if(wifi_ap_config_params != NULL)
    {
        status =  CLIENT_GetWifiAPConfigParams(&client_wifi_ap_config_params);
        if (status == OK)
        {
            wifi_ap_config_params->apStandard = client_wifi_ap_config_params.apStandard;
            wifi_ap_config_params->apBroadcastSSID
                = client_wifi_ap_config_params.apBroadcastSSID;
            wifi_ap_config_params->apEncryption.encryptionType
                = client_wifi_ap_config_params.apEncryption.encryptionType;
            wifi_ap_config_params->apEncryption.groupCiphers
                = client_wifi_ap_config_params.apEncryption.groupCiphers;
            wifi_ap_config_params->apEncryption.pairwiseCiphers
                = client_wifi_ap_config_params.apEncryption.pairwiseCiphers;
            wifi_ap_config_params->apEncryption.authenticationSuite
                = client_wifi_ap_config_params.apEncryption.authenticationSuite;
            wifi_ap_config_params->apConnectionKey.encryptionType
                = client_wifi_ap_config_params.apConnectionKey.encryptionType;
            wifi_ap_config_params->apConnectionKey.u.WPA.isAscii
                = client_wifi_ap_config_params.apConnectionKey.u.WPA.isAscii;
            wifi_ap_config_params->apWPSConfig.wpsConfigMethods
                = client_wifi_ap_config_params.apWPSConfig.wpsConfigMethods;
            wifi_ap_config_params->apWPSConfig.wpsState
                = client_wifi_ap_config_params.apWPSConfig.wpsState;
            wifi_ap_config_params->apWPSConfig.isAPLocked
                = client_wifi_ap_config_params.apWPSConfig.isAPLocked;
            memcpy(wifi_ap_config_params->apWPSConfig.UUID,
                client_wifi_ap_config_params.apWPSConfig.UUID,STORAGE_WIFI_UUID_LENGTH);
            memcpy(wifi_ap_config_params->apWPSConfig.deviceName,
                client_wifi_ap_config_params.apWPSConfig.deviceName,STORAGE_WIFI_AP_DEVICE_NAME_LENGHT);
            memcpy(wifi_ap_config_params->apWPSConfig.apPin,
                client_wifi_ap_config_params.apWPSConfig.apPin,STORAGE_WIFI_WPS_MAX_DEVICE_PWD_LENGTH);
            wifi_ap_config_params->apWPSConfig.apPinLength
                =  client_wifi_ap_config_params.apWPSConfig.apPinLength;
            status =  STORAGE_API_GetWifiAPConfigParams(&st_wifi_ap_config_params);
        }
        EPGE_DBG((" st_wifi_ap_config_params.ap_channel  = %d\n", st_wifi_ap_config_params.ap_channel));
        EPGE_DBG((" st_wifi_ap_config_params.pwd  = %s\n", st_wifi_ap_config_params.pwd ));
        EPGE_DBG((" st_wifi_ap_config_params.ssid  = %s\n", st_wifi_ap_config_params.ssid));
        EPGE_DBG((" st_wifi_ap_config_params.ap_interface  = %d\n", st_wifi_ap_config_params.ap_interface));
        if (status == OK)
        {
            wifi_ap_config_params->apChannel = st_wifi_ap_config_params.ap_channel;
            memcpy(wifi_ap_config_params->apConnectionKey.u.WPA.u.passphrase.key,
                st_wifi_ap_config_params.pwd,STORAGE_WIFI_WPA_ASCII_KEY_LENGTH);

            if(st_wifi_ap_config_params.ssid[0] != '\0')
            {
                 memcpy(wifi_ap_config_params->apSSID,st_wifi_ap_config_params.ssid,
                        STORAGE_WIFI_MAX_SSID_LENGTH);
            }
            else
            {
                status = GetDefaultWifiAPFriendlyName(wifi_ap_config_params);
                EPGE_DBG(("ENGAPIStorageGetWifiAPConfigParams : GetDefaultWifiAPFriendlyName: status[%d]", status));
            }
            wifi_ap_config_params->apSSID[STORAGE_WIFI_MAX_SSID_LENGTH - 1] = '\0';
        }
    }
    EPGE_DBG(("ENGAPIStorageGetWifiAPConfigParams status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetWifiAPConfigParams "));
    return status;
}

STATUS ENGAPIStorageSetWifiAPConfigParams(_in_ STORAGE_WIFI_AP_CONFIG_PARAMS *wifi_ap_config_params)
{
    STATUS status = ERROR;
    STORAGE_WIFI_ACCESS_POINT_PARAMS st_wifi_ap_config_params = {0};

    EPGE_ENTRY_DBG((" ENGAPIStorageSetWifiAPConfigParams"));

    /*
      * Only the values that are mandatory  and required to stored in NVRAM is expected to be set by the UI
      * Retain the old value for the AP Interface value fetched from Get AP Config
      */
    status =  STORAGE_API_GetWifiAPConfigParams(&st_wifi_ap_config_params);
    if (status == OK)
   {
        EPGE_DBG((" wifi_ap_config_params.ap_channel  = %d\n", st_wifi_ap_config_params.ap_channel));
        EPGE_DBG((" wifi_ap_config_params.pwd  = %s\n", st_wifi_ap_config_params.pwd ));
        EPGE_DBG((" wifi_ap_config_params.ssid  = %s\n", st_wifi_ap_config_params.ssid));
        EPGE_DBG((" wifi_ap_config_params.ap_interface  = %d\n", st_wifi_ap_config_params.ap_interface));
        st_wifi_ap_config_params.ap_channel = (UBYTE)wifi_ap_config_params->apChannel;
        memcpy((char *)st_wifi_ap_config_params.pwd,
            (char *)wifi_ap_config_params->apConnectionKey.u.WPA.u.passphrase.key,STORAGE_WIFI_WPA_ASCII_KEY_LENGTH);
        memcpy((char *)st_wifi_ap_config_params.ssid,
            (char *)wifi_ap_config_params->apSSID,STORAGE_WIFI_MAX_SSID_LENGTH);
        status = STORAGE_API_PutWifiAPConfigParams(&st_wifi_ap_config_params);
    }
    EPGE_DBG(("ENGAPIStorageSetWifiAPConfigParams: status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetWifiAPConfigParams "));
    return status;
}
#endif /*FEATURE_WIFI_AP_SUPPORT */

#ifdef FEATURE_BLUETOOTH
STATUS ENGAPIStorageGetBTAdapterDeviceSettings(_out_ STORAGE_BT_ADAPTER_DEVICE_SETTINGS *bt_adapter_device_settings)
{
    STATUS status = ERROR;
    NVRAM_BT_ADAPTER_DEVICE_SETTINGS nv_bt_adapter_device_settings = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageGetBTAdapterDeviceSettings "));

    if (NULL != bt_adapter_device_settings)
    {
        status =  STORAGE_API_GetBTAdapterDeviceSettings(&nv_bt_adapter_device_settings);
        EPGE_DBG(("ENGAPIStorageGetBTAdapterDeviceSettings:  STORAGE_API_GetBTAdapterDeviceSettings:"
            " returned status[%d]", status));
        if (status == OK)
        {
            EPGE_DBG(("ENGAPIStorageGetBTAdapterDeviceSettings: Nvram auto_connect:[%d] friendly"
                " name:[%s] address:[%s]", nv_bt_adapter_device_settings.auto_connect, nv_bt_adapter_device_settings.friendly_name, nv_bt_adapter_device_settings.address));

            bt_adapter_device_settings->auto_connect = nv_bt_adapter_device_settings.auto_connect;

            memcpy((char *)bt_adapter_device_settings->friendly_name,
                (const char *)nv_bt_adapter_device_settings.friendly_name, EPGE_NV_MAX_FRIENDLY_NAME_SIZE);

            bt_adapter_device_settings->friendly_name[EPGE_NV_MAX_FRIENDLY_NAME_SIZE - 1] = '\0';

            memcpy((char *)bt_adapter_device_settings->address,
                (const char *)nv_bt_adapter_device_settings.address, EPGE_NV_BT_ADAPTER_DEVICE_ADDRESS_LENGTH);

            bt_adapter_device_settings->address[EPGE_NV_BT_ADAPTER_DEVICE_ADDRESS_LENGTH - 1] = '\0';
        }
    }

    EPGE_DBG(("ENGAPIStorageGetBTAdapterDeviceSettings status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetBTAdapterDeviceSettings "));
    return status;
}

STATUS ENGAPIStorageSetBTAdapterDeviceSettings(
    _in_ STORAGE_BT_ADAPTER_DEVICE_SETTINGS *bt_adapter_device_settings)
{
    NVRAM_BT_ADAPTER_DEVICE_SETTINGS nv_bt_adapter_device_settings = {0};
    STATUS status = ERROR;
    BOOLEAN is_commit = FALSE;

    EPGE_ENTRY_DBG((" ENGAPIStorageSetBTAdapterDeviceSettings"));

    if (COMMIT_BT_ADAPTER_NONE == bt_adapter_device_settings->commit_mask)
    {
        return status;
    }

    if (bt_adapter_device_settings->commit_mask & COMMIT_BT_ADAPTER_AUTO_CONNECT)
    {
        nv_bt_adapter_device_settings.auto_connect = bt_adapter_device_settings->auto_connect;
        is_commit = TRUE;
    }

    if (bt_adapter_device_settings->commit_mask & COMMIT_BT_ADAPTER_FRIENDLY_NAME)
    {
        memcpy((char *)nv_bt_adapter_device_settings.friendly_name,
            (const char *)bt_adapter_device_settings->friendly_name, EPGE_NV_MAX_FRIENDLY_NAME_SIZE);
        is_commit = TRUE;
    }

    if (bt_adapter_device_settings->commit_mask & COMMIT_BT_ADAPTER_ADDRESS)
    {
        memcpy((char *)nv_bt_adapter_device_settings.address,
            (const char *)bt_adapter_device_settings->address, EPGE_NV_BT_ADAPTER_DEVICE_ADDRESS_LENGTH);
        is_commit = TRUE;
    }

    if(is_commit)
    {
        status =  STORAGE_API_PutBTAdapterDeviceSettings(&nv_bt_adapter_device_settings);
    }

    EPGE_DBG(("ENGAPIStorageSetBTAdapterDeviceSettings: status[%d]", status));

    EPGE_EXIT_DBG(("ENGAPIStorageSetBTAdapterDeviceSettings "));

    return status;
}
#endif /* FEATURE_BLUETOOTH */


STATUS ENGAPIStorageGetNvramCorruptionInfo(NVRAM_CORRUPTION_INFO *corruption_info)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIPersistentStoreGetNvramCorruptionInfo"));

    if (corruption_info != NULL)
    {
        status =  STORAGE_API_GetCorruptionInfo(corruption_info);
    }

    EPGE_DBG(("ENGAPIPersistentStoreGetNvramCorruptionInfo: status = %d",status));

    EPGE_EXIT_DBG(("ENGAPIPersistentStoreGetNvramCorruptionDate"));
    return status;
}

STATUS ENGAPIStorageGetCUGGroupInfo(_out_ UBYTE *buffer)
{
    STATUS status = ERROR;
    NVRAM_CUG_EPG_INFO nv_cug_epg_info = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageGetCUGGroupId"));

    if ((NULL != buffer) && (0 < EPGE_NV_MAX_CUG_INFO_LENGTH))
    {
        status =  STORAGE_API_GetCUGGroupInfo(&nv_cug_epg_info);
        if (OK == status)
        {
            memcpy(buffer, nv_cug_epg_info.cug_epg_info, EPGE_NV_MAX_CUG_INFO_LENGTH);
            buffer[EPGE_NV_MAX_CUG_INFO_LENGTH] = '\0';
        }
    }

    EPGE_DBG(("ENGAPIStorageGetCUGGroupId status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetCUGGroupId"));
    return status;
}

STATUS ENGAPIStorageGetDefaultLineStandard(_out_ DEF_LINE_STD *line_standard)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIStorageGetDefaultLineStandard"));

    if (line_standard == NULL)
    {
        EPGE_EXIT_DBG(("ENGAPIStorageGetDefaultLineStandard"));
        return status;
    }
    status = STORAGE_GetDefaultLineStandard(line_standard);

    EPGE_EXIT_DBG(("ENGAPIStorageGetDefaultLineStandard"));

    return status;
}

#ifdef FEATURE_EPG_ADS
/* Gets the EPG ads Config*/
STATUS ENGAPIStorageGetEpgAdsConfig(_out_ STORAGE_EPG_ADS_CONFIG *epg_ads_config)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIStorageGetEpgAdsConfig"));

    if (epg_ads_config !=NULL)
    {
        status = STORAGE_API_GetEpgAdsConfig(epg_ads_config);
    }

    EPGE_DBG(("ENGAPIStorageGetEpgAdsConfig status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetEpgAdsConfig "));
    return status;
}

/*Set the EPG Ads Config */
STATUS ENGAPIStorageSetEpgAdsConfig(_in_ STORAGE_EPG_ADS_CONFIG *epg_ads_config)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIStorageSetEpgAdsConfig"));

    if (epg_ads_config !=NULL)
    {
        status = STORAGE_API_PutEpgAdsConfig(epg_ads_config);
    }

    EPGE_DBG(("ENGAPIStorageSetEpgAdsConfig status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetEpgAdsConfig "));
    return status;
}
#endif

#ifdef ENABLE_ADV_REMIND_SUPPORT
STATUS ENGAPIStorageGetReminderAttributes(
                _out_ STORAGE_NVRAM_REMINDER_ATTRIBUTES *rem_attributes)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIStorageGetReminderAttributes "));

    status =  STORAGE_API_GetReminderAttributes(rem_attributes);

    EPGE_DBG(("ENGAPIStorageGetReminderAttributes status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetReminderAttributes "));
    return status;
}

STATUS ENGAPIStorageSetReminderAttributes(
                _in_ STORAGE_NVRAM_REMINDER_ATTRIBUTES *rem_attributes)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG((" ENGAPIStorageSetReminderAttributes"));

    status =  STORAGE_API_PutReminderAttributes(rem_attributes);

    if ((status == OK) && (rem_attributes->consider_conflict_interval != 0))
    {
        XTVCONTROL_SetConflictIntervalTime(rem_attributes->conflict_interval);
        EPGE_DBG(("ENGAPIStorageSetReminderAttributes: Set Conflict Interval with XTV "));
    }

    EPGE_DBG(("ENGAPIStorageSetReminderAttributes: status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetReminderAttributes "));
    return status;
}
#endif /* ENABLE_ADV_REMIND_SUPPORT */

/******************************************************************************/
/****************** Flash APIs Exposed to Other Componenet Start **********************/
/******************************************************************************/

/* Deletes a FFS file identified by file_id */
FFS_ERROR ENGAPIStorageDeleteFile(_in_ UBYTE* file_name)
    {
        FFS_ERROR   status = FFS_ERR_PARAMETER;

    EPGE_ENTRY_DBG(("ENGAPIStorageDeleteFile"));

        if(file_name != NULL)
        {
        EPGE_DBG(("ENGAPIStorageDeleteFile : fileName [%s]",file_name));
        status =  STORAGE_API_DeleteFile(file_name);
        EPGE_DBG(("ENGAPIStorageDeleteFile :  STORAGE_API_DeleteFile status [%d]",status));
        }
        else
        {
        EPGE_ERROR_DBG(("ENGAPIStorageDeleteFile : <Invalid parameter> file_name is NULL... status [%d]",status));
        }

    EPGE_EXIT_DBG(("ENGAPIStorageDeleteFile"));
        return status;
    }

/* Get the size of an FFS file identified by file_id    */
FFS_ERROR ENGAPIStorageGetFileSize(_in_ ULONG file_id, _out_ ULONG* file_size)
    {
        FFS_ERROR   status = FFS_ERR_PARAMETER;

    EPGE_ENTRY_DBG(("ENGAPIStorageGetFileSize"));

        if(file_size != NULL)
        {
        EPGE_DBG(("ENGAPIStorageGetFileSize : file_id [%ld]",file_id));
        status =  STORAGE_API_GetFileSize(file_id, file_size);
        EPGE_DBG(("ENGAPIStorageGetFileSize :  STORAGE_API_GetFileSize status [%d] file_size [0x%x]",status,file_size));
        }
        else
        {
        EPGE_ERROR_DBG(("ENGAPIStorageGetFileSize : <Invalid parameter> file_size is NULL... status [%d] file_id [%ld]",
                                                                                        status,file_id));
        }

    EPGE_EXIT_DBG(("ENGAPIStorageGetFileSize"));
        return status;
    }

/* Gets the info of an already opened file, (file Id and file Size) of an FFS file identified by file_name    */
FFS_ERROR ENGAPIStorageGetFileInfo(_in_ UBYTE *file_name, _out_ ULONG *file_id,
                                 _out_ ULONG *file_size)
    {
        FFS_ERROR   status = FFS_ERR_PARAMETER;

    EPGE_ENTRY_DBG(("ENGAPIStorageGetFileInfo"));

        if(file_name != NULL && file_size != NULL && file_id != NULL)
        {
        EPGE_DBG(("ENGAPIStorageGetFileInfo : file_name [%s]",file_name));
        status =  STORAGE_API_GetFileInfo(file_name, file_id,
                                 file_size);
        EPGE_DBG(("ENGAPIStorageGetFileInfo :  STORAGE_API_GetFileInfo status [%d] file_id [0x%x] file_size [0x%x]",
                                                                                            status,file_id,file_size));
        }
        else
        {
        EPGE_ERROR_DBG(("ENGAPIStorageGetFileInfo : <Invalid parameter> file_name [0x%x] file_size[0x%x] file_id[0x%x] status [%d]",
                                                                                            file_name,file_size,file_id,status));
        }
    EPGE_EXIT_DBG(("ENGAPIStorageGetFileInfo"));
        return status;
    }

/* Reads the FFS file identified by file_id, from "offset" bytes upto "size" bytes into "data"  */
FFS_ERROR ENGAPIStorageReadFile(_in_ ULONG file_id, _in_ ULONG offset, _out_ UBYTE *data, _in_ ULONG* size)
    {
        FFS_ERROR   status = FFS_ERR_PARAMETER;

    EPGE_ENTRY_DBG(("ENGAPIStorageReadFile"));

        if(data != NULL && size != NULL)
        {
        EPGE_DBG(("ENGAPIStorageReadFile : file_id [%ld] offset [%d] BytestoRead [%d]",file_id,offset,*size));
        status =  STORAGE_API_ReadFile(file_id, offset, data, size);
        EPGE_DBG(("ENGAPIStorageReadFile :  STORAGE_API_ReadFile status [%d] data [0x%x] BytesRead [%d] ",status,data,*size));
        }
        else
        {
        EPGE_ERROR_DBG(("ENGAPIStorageReadFile : <Invalid parameter> data [0x%x] size[0x%x] status [%d]",data,size,status));
        }

    EPGE_EXIT_DBG(("ENGAPIStorageReadFile"));
        return status;
    }

/* Write "data" to an FFS file identified by file_id, starting from "offset" bytes upto "size" */
FFS_ERROR ENGAPIStorageWriteFile(_in_ ULONG file_id, _in_ ULONG offset, _in_ UBYTE *data, _in_ ULONG size)
    {
        FFS_ERROR   status = FFS_ERR_PARAMETER;

    EPGE_ENTRY_DBG(("ENGAPIStorageWriteFile"));

        if(data != NULL && size > 0)
        {
        EPGE_DBG(("ENGAPIStorageWriteFile :file_id [%ld] offset [%d] size [%d] data [0x%x]",status,file_id,offset,size,data));
        status =  STORAGE_API_WriteFile(file_id, offset, data, size);
        EPGE_DBG(("ENGAPIStorageWriteFile :  STORAGE_API_WriteFile status [%d]",status));
        }
        else
        {
        EPGE_ERROR_DBG(("ENGAPIStorageWriteFile : <Invalid parameter> data [0x%x] size[%d] status [%d]",data,size,status));
        }

    EPGE_EXIT_DBG(("ENGAPIStorageWriteFile"));
        return status;
    }

/* Opens the file with the given file name.
    - If create is TRUE then a new file is created and the existing file is deleted.
    - If create is FALSE, then the existing file is opened and no new file is created. If the file does not
    exist then an ERROR is returned. */
FFS_ERROR ENGAPIStorageGetFile(_in_ UBYTE *file_name, _in_ OPEN_MODE file_open_mode, _in_ ULONG file_size,
        _in_ BOOLEAN create, _out_ ULONG* file_id)
    {
        FFS_ERROR status = FFS_ERR_PARAMETER;

    EPGE_ENTRY_DBG(("ENGAPIStorageGetFile"));

        if(file_name != NULL && file_id != NULL)
        {
        EPGE_DBG(("ENGAPIStorageGetFile : file_name [%s] file_open_mode [%d] file_size [%ld] create [%d]",
                file_name,file_open_mode,file_size,create));

        status =  STORAGE_API_GetFile (file_name, file_open_mode, file_size, create, file_id);

        EPGE_DBG(("ENGAPIStorageGetFile :  STORAGE_API_Open status [%d] file_id [%ld]",status, file_id));
        }
        else
        {
        EPGE_ERROR_DBG(("ENGAPIStorageGetFile : <Invalid parameter> file_name [0x%x] file_id[0x%x] status [%d]",file_name,file_id,status));
        }

    EPGE_EXIT_DBG(("ENGAPIStorageWriteFile"));
        return status;
    }

/*Get the contents of a file identified by file_name. This function allocates memory for file data and
    returns the pointer to it.*/
UBYTE* ENGAPIStorageGetFileData(_in_ UBYTE *file_name, _out_ ULONG* size)
    {
        FFS_ERROR   status      = FFS_ERR_PARAMETER;
        UBYTE*      data        = NULL;

    EPGE_ENTRY_DBG(("ENGAPIStorageGetFileData"));

        if(file_name != NULL && size != NULL)
        {
        EPGE_DBG(("ENGAPIStorageGetFileData : file_name [%s]",file_name));

        status =  STORAGE_API_GetFileData(file_name, size ,&data);

        EPGE_DBG(("ENGAPIStorageGetFileData : status [%s]",status));
        }
        else
        {
        EPGE_ERROR_DBG(("ENGAPIStorageGetFileData : <Invalid parameter> file_name [0x%x] size[0x%x]",file_name,size));
        }

    EPGE_EXIT_DBG(("ENGAPIStorageGetFileData"));
        return data;
    }

/* Closes the file with the given file ID */
FFS_ERROR ENGAPIStorageCloseFile(_in_ ULONG file_id)
    {
        FFS_ERROR   status  = FFS_ERR_PARAMETER;

    EPGE_ENTRY_DBG(("ENGAPIStorageCloseFile"));

    status =  STORAGE_API_CloseFile(file_id);
    EPGE_DBG(("ENGAPIStorageCloseFile :  STORAGE_API_Close status [%d] file_id [%ld]",status,file_id));

    EPGE_EXIT_DBG(("ENGAPIStorageCloseFile"));
        return status;
    }

FFS_ERROR ENGAPIStorageCreateDirectory(_in_ UBYTE *directory_name)
{
    FFS_ERROR   status  = FFS_ERR_PARAMETER;

    EPGE_ENTRY_DBG(("ENGAPIStorageCreateDirectory"));
    if (directory_name != NULL)
    {
        status =  STORAGE_API_CreateDirectory(directory_name);
        EPGE_DBG(("ENGAPIStorageCreateDirectory :  STORAGE_API_CreateDirectory"
        "status [%d] directory_name [%s]",status,directory_name));

        EPGE_EXIT_DBG(("ENGAPIStorageCreateDirectory"));
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIStorageCreateDirectory : Invalid directory_name"));
    }
    return status;
}

FFS_ERROR ENGAPIStorageDeleteDirectory(_in_ UBYTE *directory_name)
{
    FFS_ERROR   status  = FFS_ERR_PARAMETER;

    EPGE_ENTRY_DBG(("ENGAPIStorageDeleteDirectory"));
    if (directory_name != NULL)
    {
        status =  STORAGE_API_DeleteDirectory(directory_name);
        EPGE_DBG(("ENGAPIStorageDeleteDirectory :  STORAGE_API_DeleteDirectory"
        "status [%d] directory_name [%s]",status,directory_name));
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIStorageDeleteDirectory : Invalid directory_name"));
    }
    EPGE_EXIT_DBG(("ENGAPIStorageDeleteDirectory"));
    return status;
}

ULONG ENGAPIStorageGetNumOfFiles(_in_ UBYTE *directory_name)
{
    ULONG no_files = 0;

    EPGE_ENTRY_DBG(("ENGAPIStorageGetNumOfFiles"));
    if (directory_name != NULL)
    {
        no_files =  STORAGE_API_GetNumOfFiles(directory_name);
        EPGE_DBG(("ENGAPIStorageGetNumOfFiles :  STORAGE_API_GetNumOfFiles"
        "no_files [%d] directory_name [%s]",no_files,directory_name));
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIStorageGetNumOfFiles : Invalid directory_name"));
    }
    EPGE_EXIT_DBG(("ENGAPIStorageGetNumOfFiles"));
    return no_files;
}

FFS_ERROR ENGAPIStorageGetFileNames(_in_ UBYTE *directory_name,
                                    _in_out_ FFS_ACTIVE_FILES_INFO *active_file_info)
{
    FFS_ERROR   status  = FFS_ERR_PARAMETER;

    EPGE_ENTRY_DBG(("ENGAPIStorageGetFileNames"));
    if ((directory_name != NULL) && (active_file_info!= NULL))
    {
        status =  STORAGE_API_GetFileNames(directory_name, active_file_info);
            EPGE_DBG(("ENGAPIStorageGetFileNames :  STORAGE_API_GetFileNames status [%d] ",status));
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIStorageGetFileNames : Invalid directory_name"));
    }
    EPGE_EXIT_DBG(("ENGAPIStorageGetFileNames"));
    return status;
}

STATUS ENGAPIStorageSetCustomService(_in_ STORAGE_CUSTOM_SERVICE *storage_custom_serv)
{
    STATUS status = ERROR;
    CUSTOM_SERVICE custom_serv[SAFE_ARRAY_SIZE(EPGE_NV_MAX_CUSTOM_SERVICES)] = {{0}};
    UBYTE indx = 0;
    UBYTE max_custom_serv = EPGE_NV_MAX_CUSTOM_SERVICES;

    EPGE_ENTRY_DBG(("ENGAPIStorageSetCustomService"));

    status = STORAGE_API_GetCustomServiceList(custom_serv);
    EPGE_DBG(("STORAGE_API_GetCustomService: status %d ",status));

    if ((OK == status) && (NULL != storage_custom_serv))
    {
        for (indx = 0; indx < max_custom_serv; indx++)
        {
            if (custom_serv[indx].purpose == storage_custom_serv->purpose)
            {
                custom_serv[indx].id_type = storage_custom_serv->id_type;
                if (storage_custom_serv->id_type == IDENTIFIER_TYPE_SERVICE_ID)
                {
                    custom_serv[indx].service_identifier = storage_custom_serv->service_identifier.service_id;
                }
                else if (storage_custom_serv->id_type == IDENTIFIER_TYPE_PSEUDO_CH_NUM)
                {
                    custom_serv[indx].service_identifier = storage_custom_serv->service_identifier.pseudo_ch_num;
                }
                break;
            }
        }
        status = STORAGE_API_PutCustomServiceList(custom_serv);
    }
    EPGE_EXIT_DBG(("ENGAPIStorageSetCustomService"));
    return status;
}

STATUS ENGAPIStorageGetCustomService(_in_ UBYTE purpose, _out_ STORAGE_CUSTOM_SERVICE *storage_custom_serv)
{
    STATUS status = ERROR;
    UBYTE indx = 0;
    CUSTOM_SERVICE custom_serv[SAFE_ARRAY_SIZE(EPGE_NV_MAX_CUSTOM_SERVICES)] = {{0}};
    UBYTE max_custom_serv = EPGE_NV_MAX_CUSTOM_SERVICES;

    EPGE_ENTRY_DBG(("ENGAPIStorageGetCustomService"));

    status = STORAGE_API_GetCustomServiceList(custom_serv);
    EPGE_DBG(("STORAGE_API_GetCustomService: status %d ",status));
    if (OK == status)
    {
        for (indx = 0; indx < max_custom_serv; indx++)
        {
            if (custom_serv[indx].purpose == purpose)
            {
                storage_custom_serv->purpose = custom_serv[indx].purpose;
                storage_custom_serv->id_type = custom_serv[indx].id_type;
                if (storage_custom_serv->id_type == IDENTIFIER_TYPE_SERVICE_ID)
                {
                    storage_custom_serv->service_identifier.service_id = custom_serv[indx].service_identifier;
                }
                else if (storage_custom_serv->id_type == IDENTIFIER_TYPE_PSEUDO_CH_NUM)
                {
                    storage_custom_serv->service_identifier.pseudo_ch_num = custom_serv[indx].service_identifier;
                }
                break;
            }
        }
        /* If there is no custom service with the purpose mentioned, return status ERROR */
        if (indx == EPGE_NV_MAX_CUSTOM_SERVICES)
        {
            status = ERROR;
        }
    }

    EPGE_DBG(("ENGAPIStorageGetCustomService status %d",status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetCustomService"));
    return status;
}

STATUS ENGAPIStorageSetBoxPurchaseMode(_in_ UBYTE purchase_mode)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIStorageSetBoxPurchaseMode"));

    if (purchase_mode == THIRD_PARTY_PURCHASE_MODE)
    {
        /*Set CoreConfig Param*/
        APISetCoreConfigParam(THIRD_PARTY_PURCHASE_BIT_STATUS,(TAG)TRUE);
    }
    else
    {
        APISetCoreConfigParam(THIRD_PARTY_PURCHASE_BIT_STATUS,(TAG)FALSE);
    }

    status = STORAGE_API_PutBoxPurchaseMode(purchase_mode);

    EPGE_DBG(("ENGAPIStorageSetBoxPurchaseMode status %d",status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetBoxPurchaseMode"));
    return status;
}

STATUS ENGAPIStorageGetBoxPurchaseMode(_out_ UBYTE* purchase_mode)
{
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("ENGAPIStorageGetBoxPurchaseMode"));

    if (purchase_mode != NULL)
    {
        status = STORAGE_API_GetBoxPurchaseMode(purchase_mode);
    }

    EPGE_DBG(("ENGAPIStorageGetBoxPurchaseMode status %d",status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetBoxPurchaseMode"));
    return status;
}

STATUS ENGAPIStorageGetBookedProgramAlertTime( _out_ USHORT* booked_program_alert_time)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIStorageGetBookedProgramAlertTime"));

    if (booked_program_alert_time != NULL)
    {
        status = STORAGE_GetBookedProgramAlertTime(booked_program_alert_time);
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIStorageGetBookedProgramAlertTime[NULL Pointer Passed] "));
    }
    EPGE_EXIT_DBG(("ENGAPIStorageGetBookedProgramAlertTime"));
    return status;
}

STATUS ENGAPIStorageSetBookedProgramAlertTime( _in_ USHORT booked_program_alert_time)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIStorageSetBookedProgramAlertTime"));

    if (OK == XTVCONTROL_SetEventReminderNotificationTime(booked_program_alert_time))
    {
        status = STORAGE_SetBookedProgramAlertTime(booked_program_alert_time);
    }

    EPGE_EXIT_DBG(("ENGAPIStorageSetBookedProgramAlertTime"));
    return status;
}

STATUS ENGAPIStorageSetMediaServerSettings(_in_ MEDIASERVER_SETTINGS *media_server_settings)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIStorageSetMediaServerSettings"));

#if defined (FEATURE_MEDIA_GATEWAY_CLIENT) || defined (FEATURE_MRDVR_SRS_CLIENT)
    if( NULL != media_server_settings)
    {
        status = STORAGE_API_PutMediaServerSettings(media_server_settings);

    }
#endif

    EPGE_EXIT_DBG(("ENGAPIStorageSetMediaServerSettings"));
    return status;


}

STATUS ENGAPIStorageGetMediaServerSettings(_out_ MEDIASERVER_SETTINGS *media_server_settings)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIStorageGetMediaServerSettings"));

#if defined (FEATURE_MEDIA_GATEWAY_CLIENT) || defined (FEATURE_MRDVR_SRS_CLIENT)
    if( NULL != media_server_settings)
    {
        status = STORAGE_API_GetMediaServerSettings(media_server_settings);

    }
#endif

    EPGE_EXIT_DBG(("ENGAPIStorageGetMediaServerSettings"));
    return status;

}


STATUS ENGAPIStorageSetRecommendationSettings(_in_ STORAGE_RECOMMENDATION_SETTINGS *recommendation_settings)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIStorageSetRecommendationSettings"));

    if (NULL != recommendation_settings)
    {
        status = STORAGE_API_PutRecommendationSettings(recommendation_settings);

    }

    EPGE_EXIT_DBG(("ENGAPIStorageSetRecommendationSettings"));
    return status;
}

STATUS ENGAPIStorageGetRecommendationSettings(_out_ STORAGE_RECOMMENDATION_SETTINGS *recommendation_settings)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIStorageGetRecommendationSettings"));

    if (NULL != recommendation_settings)
    {
        status = STORAGE_API_GetRecommendationSettings(recommendation_settings);
    }

    EPGE_EXIT_DBG(("ENGAPIStorageGetRecommendationSettings"));
    return status;
}

STATUS ENGAPIStorageSetEULASettings(_in_ STORAGE_EULA_SETTINGS *eula_settings)
{
    STATUS status = ERROR;
    USHORT client_eula_index = CLIENT_EULA_INDEX_INVALID;

    EPGE_ENTRY_DBG(("ENGAPIStorageSetEULASettings"));

    if (NULL != eula_settings)
    {
        status = CLIENT_GetEULASettingsIndex(eula_settings->eula_type, &client_eula_index);
        EPGE_DBG(("ENGAPIStorageSetEULASettings(): client_eula_index = %d", client_eula_index));

        if (status == OK)
        {
            status = STORAGE_API_PutEULASettings(client_eula_index, eula_settings);
            EPGE_DBG(("ENGAPIStorageSetEULASettings(): status = %d", status));
        }
    }

    EPGE_EXIT_DBG(("ENGAPIStorageSetEULASettings"));
    return status;
}

STATUS ENGAPIStorageGetEULASettings(_in_out_ STORAGE_EULA_SETTINGS *eula_settings)
{
    STATUS status = ERROR;
    USHORT client_eula_index = CLIENT_EULA_INDEX_INVALID;

    EPGE_ENTRY_DBG(("ENGAPIStorageGetEULASettings"));

    if (NULL != eula_settings)
    {
        status = CLIENT_GetEULASettingsIndex(eula_settings->eula_type, &client_eula_index);
        EPGE_DBG(("ENGAPIStorageGetEULASettings(): client_eula_index = %d", client_eula_index));

        if (status == OK)
        {
            status = STORAGE_API_GetEULASettings(client_eula_index, eula_settings);
            EPGE_DBG(("ENGAPIStorageGetEULASettings(): status = %d  eula_status = %d", status, eula_settings->eula_status));
        }
    }

    EPGE_EXIT_DBG(("ENGAPIStorageGetEULASettings"));
    return status;
}

STATUS ENGAPIStorageSetStartupServEnableStatus(UBYTE enable_status)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIStorageSetStartupServEnableStatus"));

    status = STORAGE_API_PutStartUpServRefEnableStatus(enable_status);

    EPGE_EXIT_DBG(("ENGAPIStorageSetStartupServEnableStatus"));
    return status;
}

STATUS ENGAPIStorageGetStartupServEnableStatus(UBYTE* enable_status)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIStorageGetStartupServEnableStatus"));

    if (NULL != enable_status)
    {
        status = STORAGE_API_GetStartUpServRefEnableStatus(enable_status);
    }

    EPGE_EXIT_DBG(("ENGAPIStorageGetStartupServEnableStatus"));
    return status;
}

STATUS ENGAPIStorageSetPrimeTimeFeatureStatus(_in_ UBYTE enable_status)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIStorageSetPrimeTimeFeatureStatus"));

    status = STORAGE_API_PutPrimeTimeFeatureStatus(enable_status);

    if ((OK == status) && (FALSE == enable_status))
    {
        /* Delete the prime time collections from Disk on disabling the feature. */
        XTVMANREC_OrganizePrimeTimeBookings();
    }

    EPGE_DBG(("ENGAPIStorageSetPrimeTimeFeatureStatus status %d",status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetPrimeTimeFeatureStatus"));
    return status;
}

STATUS ENGAPIStorageSetPIPAutoLaunchStatus(_in_ UBYTE enable_status)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIStorageSetPIPAutoLaunchStatus"));

    status = STORAGE_API_PutPIPAutoLaunchStatus(enable_status);

    EPGE_DBG(("ENGAPIStorageSetPIPAutoLaunchStatus %d",status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetPIPAutoLaunchStatus"));
    return status;
}


STATUS ENGAPIStorageGetPIPAutoLaunchStatus(_out_ UBYTE* enable_status)
{
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("ENGAPIStorageGetPIPAutoLaunchStatus"));

    if (enable_status != NULL)
    {
        status = STORAGE_API_GetPIPAutoLaunchStatus(enable_status);
    }

    EPGE_DBG(("ENGAPIStorageGetPIPAutoLaunchStatus: status %d",status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetPIPAutoLaunchStatus"));
    return status;
}


STATUS ENGAPIStorageGetPrimeTimeFeatureStatus(_out_ UBYTE* enable_status)
{
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("ENGAPIStorageGetPrimeTimeFeatureStatus"));

    if (enable_status != NULL)
    {
        status = STORAGE_API_GetPrimeTimeFeatureStatus(enable_status);
    }

    EPGE_DBG(("ENGAPIStorageGetPrimeTimeFeatureStatus status %d",status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetPrimeTimeFeatureStatus"));
    return status;
}

STATUS ENGAPIStorageGetCountryCode(_out_ COUNTRY_CODE *country_code)
{
    STATUS status = ERROR;
    NVRAM_REGION_INFO region_info = {0,0,{{0}}};

    EPGE_ENTRY_DBG(("ENGAPIStorageGetCountryCode: Entry"));
    if (country_code != NULL)
    {
        /*Getting Region Data from NVRAM.*/
        status = STORAGE_GetRegionInfo(&region_info);
        EPGE_DBG(("ENGAPIStorageGetCountryCode: STORAGE_GetRegionInfo status = %d",status));
        if (status == OK)
        {
            *country_code = region_info.country_code;
        }
    }
    else
    {
       EPGE_ERROR_DBG(("ENGAPIStorageGetCountryCode: NULL input pointer parameter"));
    }
    EPGE_ENTRY_DBG(("ENGAPIStorageGetCountryCode: Exit"));
    return status;
}

STATUS ENGAPIStorageSetEDIDConfig(_in_ UBYTE mode)
{
    STATUS status = ERROR;
    STORAGE_EDID_CONFIG  nvram_edid_config = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageSetEDIDConfig"));
#ifdef FEATURE_HDSUPPORT
    nvram_edid_config.mode = mode;
    status = STORAGE_API_PutEEDIDConfig(&nvram_edid_config);

    if(OK == status)
    {
        status = APISetEEDIDPreference(mode);
    }

#endif
    EPGE_EXIT_DBG(("ENGAPIStorageSetEDIDConfig"));
    return status;


}

STATUS ENGAPIStorageGetEDIDConfig(_out_ UBYTE *mode)
{
    STATUS status = ERROR;

    STORAGE_EDID_CONFIG  nvram_edid_config = {0};


    EPGE_ENTRY_DBG(("ENGAPIStorageGetEDIDConfig"));

    if( NULL != mode)
    {
        status = STORAGE_API_GetEEDIDConfig(&nvram_edid_config);
        *mode = nvram_edid_config.mode;

    }


    EPGE_EXIT_DBG(("ENGAPIStorageGetEDIDConfig"));
    return status;

}

STATUS ENGAPIStorageGetVRAppInfoSettings(_out_ STORAGE_NUANCE_SETTINGS *nuance_settings)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIStorageGetNUANCESettings"));

    if (NULL != nuance_settings)
    {
        status = STORAGE_API_GetNUANCESettings(nuance_settings);
    }

    EPGE_EXIT_DBG(("ENGAPIStorageGetNUANCESettings"));
    return status;
}

#ifdef FEATURE_TIME_BASED_BLOCK
STATUS STORAGE_GetTimeBasedBlockConfig(STORAGE_TIME_BASED_BLOCK_CONFIG *time_based_block_config, UBYTE block_mode)
{
    STATUS status = ERROR;
    STATUS nv_status = ERROR;
    USHORT slot_index = 0;


    if (NULL != time_based_block_config)
    {
        for(slot_index = 0; slot_index < EPGE_NV_NUM_TIME_BASED_BLOCK_CONFIG;slot_index++)
        {
            nv_status = STORAGE_API_GetTimeBasedBlockConfig(time_based_block_config,slot_index);
            if(nv_status == OK)
            {
                if(time_based_block_config->block_mode == block_mode)
                {
                   status =OK;
                   break;
                }
            }
        }
    }
    return status;
}
STATUS ENGAPIStorageGetTimeBasedBlockConfig(_out_ STORAGE_TIME_BASED_BLOCK_CONFIG *time_based_block_config, UBYTE block_mode)
{
    STATUS status = ERROR;
    NDS_TIME start_time = { 0 };
    NDS_TIME end_time = { 0 };
    ULONG curr_time_long = 0;

    EPGE_ENTRY_DBG(("ENGAPIStorageGetTimeBasedBlockConfig"));

    status = STORAGE_GetTimeBasedBlockConfig(time_based_block_config,block_mode);

    if(status == OK && time_based_block_config->recurrence_mode==TIME_BASED_RECURRENCE_MODE_ONCE)
    {
      APIAnsiTimeTypeToNdsTime(&time_based_block_config->start_time,&start_time);/*converting ulong value to time in seconds and updating to time_based_block_config structure*/
      APIAnsiTimeTypeToNdsTime(&time_based_block_config->end_time,&end_time);
     if(TRUE == APPBASE_IsSystemTimeAvailable())
        {
                 ENGAPIAppBaseGetCurrentLocalTimeAsLong(&curr_time_long);
               if(curr_time_long >= time_based_block_config->end_time)
             {
                  time_based_block_config->enabled=FALSE;/*End time is already elapsed so making enabled as FALSE*/

             }
        }
      time_based_block_config->start_time=start_time.mutc;//so we always return time_based_block_config start and end time in seconds per day value*/
      time_based_block_config->end_time=end_time.mutc;
    }

    EPGE_EXIT_DBG(("ENGAPIStorageGetTimeBasedBlockConfig"));
    return status;
}


STATUS ENGAPIStorageSetTimeBasedBlockConfig(_in_ STORAGE_TIME_BASED_BLOCK_CONFIG *time_based_block_config, UBYTE block_mode)
{
    STATUS status = ERROR;
    STATUS nv_status = ERROR;
    USHORT slot_index = 0;
    NDS_TIME current_time = { 0 };
    NDS_TIME start_time = { 0 };
    NDS_TIME end_time = { 0 };
    STORAGE_TIME_BASED_BLOCK_CONFIG nv_time_based_lock = {0};
    EPGE_ENTRY_DBG(("ENGAPIStorageSetTimeBasedBlockConfig"));

    if (NULL != time_based_block_config)
    {
        for(slot_index = 0; slot_index < EPGE_NV_NUM_TIME_BASED_BLOCK_CONFIG;slot_index++)
        {
            nv_status = STORAGE_API_GetTimeBasedBlockConfig(&nv_time_based_lock,slot_index);
            if(nv_status == OK)
            {

                if((nv_time_based_lock.block_mode == block_mode) ||
                    (nv_time_based_lock.block_mode == TIME_BASED_BLOCKED_MODE_INVALID))
                {

                   status = OK;
                  if(time_based_block_config->recurrence_mode==TIME_BASED_RECURRENCE_MODE_ONCE)
                  {
                     if(TRUE == APPBASE_IsSystemTimeAvailable())
                   {
                     APIGetLocalNdsCurrentTime(&current_time);
                     start_time.mutc=time_based_block_config->start_time;
                     end_time.mutc=time_based_block_config->end_time;
                     if(start_time.mutc<end_time.mutc)/* checking whether start and end time falls in same day or different day */
                      {
                        if(current_time.mutc<end_time.mutc)/*start and end time is in same day i.e today itself*/
                        {
                          start_time.mjd=end_time.mjd=current_time.mjd;
                        }
                        else
                        {
                          start_time.mjd=end_time.mjd=current_time.mjd+1;/*start and end time is in same day i.e tomorrow*/
                        }
                      }
                      else
                      {
                        start_time.mjd=current_time.mjd;/* start time is for today and end time is on tomorrow*/
                        end_time.mjd=current_time.mjd+1;
                      }
                       APINdsTimeToAnsiTimeType(&start_time,&time_based_block_config->start_time);/* converting time in seconds to ulong value before storing into nvram */
                       APINdsTimeToAnsiTimeType(&end_time,&time_based_block_config->end_time);

                   }
                   else
                   {
                      status=ERROR;
                   }
                  }
                  if(status == OK)
                  {
                    status = STORAGE_API_PutTimeBasedBlockConfig(time_based_block_config,slot_index);
                    if(status == OK)
                    {
                        HandleTimeBasedBlockConfigChange(block_mode);
#ifdef FEATURE_AMS
                        HandleTimeBasedBlockConfigLogging(&nv_time_based_lock,time_based_block_config,block_mode);
#endif
                    }
                   }
                   break;
                }
            }
        }
    }

    EPGE_EXIT_DBG(("ENGAPIStorageSetTimeBasedBlockConfig"));
    return status;
}
#endif

STATUS ENGAPIStorageGetHouseholdInfo(_out_ STORAGE_HOUSEHOLD_INFO *hh_info)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIStorageGetHouseholdInfo"));

    if (NULL != hh_info)
    {
        status = STORAGE_API_GetHouseholdInfo(hh_info);
    }
    EPGE_DBG(("ENGAPIStorageGetHouseholdInfo: status = %d",status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetHouseholdInfo"));

    return status;
}

STATUS ENGAPIStorageGetDCSSNITPID(_out_ USHORT *nit_pid)
{
    STATUS status = ERROR;
    STORAGE_DCSS_LNB_INFO dcss_info = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageGetDCSSNITPID "));

    if (NULL != nit_pid)
    {
        status = STORAGE_API_GetDCSSStatusInfo(&dcss_info);
        if (OK == status)
        {
            *nit_pid = dcss_info.nit_pid;
        }
        EPGE_DBG(("ENGAPIStorageGetDCSSNITPID status = %d",status));
    }

    EPGE_EXIT_DBG(("ENGAPIStorageGetDCSSNITPID "));
    return status;
}

STATUS ENGAPIStoragePutDCSSNITPID(_in_ USHORT nit_pid)
{
    STATUS status = ERROR;
    STORAGE_DCSS_LNB_INFO dcss_info = {0};

    EPGE_ENTRY_DBG(("ENGAPIStoragePutDCSSNITPID "));

    if (OK == STORAGE_API_GetDCSSStatusInfo(&dcss_info))
    {
        dcss_info.nit_pid = nit_pid;
        status = STORAGE_API_PutDCSSStatusInfo(&dcss_info);
    }
    EPGE_DBG(("ENGAPIStoragePutDCSSNITPID: status = %d",status));

    EPGE_EXIT_DBG(("ENGAPIStoragePutDCSSNITPID "));
    return status;
}

STATUS ENGAPIStorageGetDCSSMigrationId(_out_ UBYTE *migration_id)
{
    STATUS status = ERROR;
    STORAGE_DCSS_LNB_INFO dcss_info = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageGetDCSSMigrationId "));

    if (NULL != migration_id)
    {
        status = STORAGE_API_GetDCSSStatusInfo(&dcss_info);
        if (OK == status)
        {
            *migration_id = dcss_info.migration_id;
        }
    }

    EPGE_EXIT_DBG(("ENGAPIStorageGetDCSSMigrationId "));
    return status;
}

STATUS ENGAPIStoragePutDCSSMigrationId(_in_ USHORT migration_id)
{
    STATUS status = ERROR;
    STORAGE_DCSS_LNB_INFO dcss_info = {0};

    EPGE_ENTRY_DBG(("ENGAPIStoragePutDCSSNITPID "));

    if (OK == STORAGE_API_GetDCSSStatusInfo(&dcss_info))
    {
        dcss_info.migration_id = migration_id;
        status = STORAGE_API_PutDCSSStatusInfo(&dcss_info);
    }
    EPGE_DBG(("ENGAPIStoragePutDCSSNITPID: status = %d",status));

    EPGE_EXIT_DBG(("ENGAPIStoragePutDCSSNITPID "));
    return status;
}

#ifdef FEATURE_PERIODIC_REBOOT
STATUS ENGAPIStorageSetPeriodicRebootFeatureStatus(_in_ UBYTE feature_status)
{
    STATUS status = ERROR;
    STORAGE_PERIODIC_REBOOT_INFO periodic_reboot_info = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageSetPeriodicRebootFeatureStatus "));

    if (OK == STORAGE_API_GetPeriodicRebootInfo(&periodic_reboot_info))
    {
        periodic_reboot_info.feature_status = feature_status;

        status = STORAGE_API_PutPeriodicRebootInfo(&periodic_reboot_info);
    }

    EPGE_DBG(("ENGAPIStorageSetPeriodicRebootFeatureStatus: status = %d",status));

    EPGE_EXIT_DBG(("ENGAPIStorageSetPeriodicRebootFeatureStatus "));
    return status;
}


STATUS ENGAPIStorageGetPeriodicRebootFeatureInfo(_out_ STORAGE_PERIODIC_REBOOT_INFO *periodic_reboot_info)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIStorageGetPeriodicRebootFeatureInfo"));

    if (NULL != periodic_reboot_info)
    {
        status = STORAGE_API_GetPeriodicRebootInfo(periodic_reboot_info);

        /* Update periodic reboot reason from Cache */
        periodic_reboot_info->reboot_reason = PeriodicReboot_GetCachedRebootReason();
    }

    EPGE_DBG(("ENGAPIStorageGetPeriodicRebootFeatureInfo: status = %d",status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetPeriodicRebootFeatureInfo"));

    return status;
}
#endif
/******************************************************************************/
/****************** APIs Exposed to Other Componenet END **********************/
/******************************************************************************/


/******************************************************************************/
/****************** Internal APIs to AppEngine START **************************/
/******************************************************************************/

#ifndef FEATURE_EPGE_NVRAM_TLV_FORMAT
STATUS STORAGE_ApplicationNVRAMRequest(void)
{
    return STORAGE_API_ApplicationNVRAMRequest();
}
#endif

void STORAGE_InitGlobal(void)
{
    STORAGE_API_InitGlobal();
}
/*  Should be called during bootup. Sets all required user settings
held in NVRAM with the core. */
void STORAGE_Init(void)
{
    StorageUtilInit();

#ifdef FEATURE_UNIFIED_PROFILE_SUPPORT
    FindInstallationModebasedonDelTagAndFEtype();
    InitInstallationMode();
#endif /* FEATURE_UNIFIED_PROFILE_SUPPORT */
    InitFrontEndType();

    /* Initialise the values that are volatile in Core and PSC*/
    InitGeneralSettingsInCore();
    InitDolbySettings(DIGITAL_AUDIO_DEVICE_IEC958);

#ifndef FEATURE_XTV_TWO_STEP_INIT
    STORAGE_InitXtvSettingsInPSC();
#endif /* FEATURE_XTV_TWO_STEP_INIT */
    STORAGE_InitScartSetting();

#ifdef FEATURE_HDSUPPORT
    InitHDSettings();
    /* ULive01462083: Blocking of output port */
    if (EPGE_NV_ENABLE_ACTIVE_AV_OUTPUT_PORT)
    {
        SetSDValuesToCore();
    }
#endif /* FEATURE_HDSUPPORT */
    InitSATCRConfig();

    InitAudioControl(DIGITAL_AUDIO_DEVICE_IEC958);

    InitLNBConfigSettings();

    InitTunerLoopThroughStatusInCore();

#ifdef FEATURE_IP_SUPPORT
    STORAGE_InitIPParameters();
#endif /* FEATURE_IP_SUPPORT */

#ifdef FEATURE_AUTO_STANDBY
    InitAutoStandbySettings();
#endif /* FEATURE_AUTO_STANDBY */

    InitUserMonitoringSettings();

    InitialiseUserProfileConfig();

    PROFILE_UpdateSettings();

#ifdef FEATURE_REMOTE_BOOKING
    LPS_API_REMOTEBOOK_InitCmdId();
#endif

    if (CLIENT_Multi_Digital_Audio_Ports_Supported() == TRUE)
    {
        InitDolbySettings(DIGITAL_AUDIO_DEVICE_HDMI);
        InitAudioControl(DIGITAL_AUDIO_DEVICE_HDMI);
    }

    InitPinControl();
#ifdef FEATURE_IP_SUPPORT
    InitOCTServerInfo();
#endif /* FEATURE_IP_SUPPORT */

#if defined(FEATURE_SELECT_NETWORK_INTERFACE)  || defined(FEATURE_NW_USER_PREF_WITHOUT_REBOOT)
    STORAGE_API_InitReturnPathConfiguration();
#endif /* FEATURE_SELECT_NETWORK_INTERFACE*/

#ifdef FEATURE_EPGE_UPNP_DEVICE_SETTINGS
    STORAGE_InitUpnpDeviceSettings();
#endif /* FEATURE_EPGE_UPNP_DEVICE_SETTINGS */
    InitLineStdSettings();

#ifdef FEATURE_MRDVR_SRS_CLIENT
    STORAGE_InitBookingServerSettings();
#endif

#ifdef FEATURE_GPRS_PROXIMITY
        InitGPRSServerInfo();
#endif /* FEATURE_GPRS_PROXIMITY */

    InitBoxPurchaseModeInCore();

    InitSDOSDSafeArea();

    /*update deployment mode to casm */
    APICaSetDeploymentMode(ENGAPIStorageGetDeploymentMode());

    EPGE_EXIT_DBG(("STORAGE_Init()"));
}

STATUS STORAGE_GetNvHeaderInfo(_in_ NVRAM_HEADER_INFO *hdr)
{
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    return  STORAGE_API_GetNvHeaderInfo(hdr);
#else
    return ERROR;
#endif
}

#ifndef FEATURE_EPGE_NVRAM_TLV_FORMAT
STATUS STORAGE_GetVersion(_out_ NVRAM_VERSION* version)
{
    return  STORAGE_API_GetVersion(version);
}

STATUS STORAGE_PutVersion(_in_ NVRAM_VERSION* version)
{
    return  STORAGE_API_PutVersion(version);
}
#endif
void STORAGE_HandleFactoryReset(_in_ void *payload)
{
    STATUS status = OK;
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_RESET_SETTINGS nvram_settings[E_NV_MAX_ITEM] = {{0}};
#else
    NVRAM_RESET_SETTINGS nvram_settings[NV_MAX_ITEM] = {{0}};
#endif

    if(payload != NULL)
    {
        nvram_settings[0].reset_item_id = *(ULONG *) payload;
        nvram_settings[0].field_reset_mask = E_NV_ALL_FIELD_MASK;
        status = ENGAPIStorageResetSettings(nvram_settings);
#ifdef ENABLE_REF_API_SUPPORT
        if(status != OK)
        {
            VWSS_API_Disable_RequestsBlock();
        }
#endif
        APIResetSTB();
    }
}

STATUS STORAGE_IsBoxSetupDone(BOOLEAN *is_setup_done)
{
    STATUS status = ERROR;
#ifndef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_VERSION version = {0};
#else
    NVRAM_HEADER_INFO nv_hdr= {0};
#endif

#ifndef FEATURE_EPGE_NVRAM_TLV_FORMAT
    status = STORAGE_GetVersion (&version);
    EPGE_DBG((" isBoxSetupDone : STORAGE_GetVersion status = %d", status));
    EPGE_DBG(("isBoxSetupDone : STORAGE_GetVersion format_version = %d,"
        "update_version = %d,setup_done = %d, ", version.format_version,
        version.update_version,version.setup_done));
    if (status == OK)
    {
        *is_setup_done = version.setup_done;
    }
    else
    {
        EPGE_ERROR_DBG(("isBoxSetupDone: Unable to retrieve NVRAM version status[%d]",
            status));
    }
#else
    status = STORAGE_GetNvHeaderInfo(&nv_hdr);
    if (status == OK)
    {
        *is_setup_done = nv_hdr.setup_done;
    }
    else
    {
        EPGE_ERROR_DBG(("isBoxSetupDone: Unable to retrieve NVRAM header - status = [%d]", status));
    }
#endif
    EPGE_DBG(("isBoxSetupDone : is_setup_done = %d",*is_setup_done));
    return status;
}

STATUS STORAGE_GetGeneralSettings(_out_ NVRAM_GENERAL_SETTINGS* general_settings)
{
    return  STORAGE_API_GetGeneralSettings(general_settings);
}

STATUS STORAGE_PutGeneralSettings(_in_ NVRAM_GENERAL_SETTINGS* general_settings)
{
    return  STORAGE_API_PutGeneralSettings(general_settings);
}

STATUS STORAGE_GetGeneralSettingsEx(_out_ NVRAM_GENERAL_SETTINGS_EX* general_settings)
{
    return  STORAGE_API_GetGeneralSettingsEx(general_settings);
}

STATUS STORAGE_PutGeneralSettingsEx(_in_ NVRAM_GENERAL_SETTINGS_EX* general_settings)
{
    return  STORAGE_API_PutGeneralSettingsEx(general_settings);
}

STATUS STORAGE_GetEPGPrefLangSettings(_out_ STORAGE_EPG_PREF_LANG_SETTINGS* epg_pref_lang_settings)
{
    return  STORAGE_API_GetEPGPrefLangSettings(epg_pref_lang_settings);
}

STATUS STORAGE_PutEPGPrefLangSettings(_in_ STORAGE_EPG_PREF_LANG_SETTINGS* epg_pref_lang_settings)
{
    return  STORAGE_API_PutEPGPrefLangSettings(epg_pref_lang_settings);
}

/*  Gets the saved local time offset in minutes */
STATUS STORAGE_GetLocalTimeOffset ( _out_ SHORT* offset_minutes)
{
    NVRAM_GENERAL_SETTINGS  nvramData   = {0};
    STATUS                  status      = ERROR;

    status =  STORAGE_API_GetGeneralSettings(&nvramData);

    if (status == OK)
    {
        *offset_minutes = nvramData.local_time_offset;
    }
    else
    {
        EPGE_ERROR_DBG((" STORAGE_GetLocalTimeOffset   STORAGE_API_GetGeneralSettings Failed "));
        status = PERSISTENTSTORE_DATA_NOT_AVAILABLE;
    }
    EPGE_DBG((" STORAGE_GetLocalTimeOffset status = %d",status));
    return status;
}

/*PDL DST impl*/
/*  Sets the saved local time offset in minutes */
STATUS STORAGE_SetLocalTimeOffset ( _in_ SHORT offset_minutes)
{
    NVRAM_GENERAL_SETTINGS  nvramData   = {0};
    STATUS                  status      = ERROR;

    status =  STORAGE_API_GetGeneralSettings(&nvramData);

    if (status == OK)
    {
        if (nvramData.local_time_offset != offset_minutes)
        {
            nvramData.local_time_offset = offset_minutes;
            status =  STORAGE_API_PutGeneralSettings (&nvramData);
        }
    }
    EPGE_DBG((" STORAGE_GetLocalTimeOffset status = %d",status));
    return status;
}
/*END PDL DST impl*/


/*  Gets the saved booked program alert time    */
STATUS STORAGE_GetBookedProgramAlertTime ( _in_ USHORT* booked_program_alert_time)
{
    NVRAM_GENERAL_SETTINGS  nvramData   = {0};
    STATUS                  status      = ERROR;

#ifdef ENABLE_VWS_SUPPORT
    USHORT user_id = 0;
    USER active_user = {0};
    UPM_PROFILE_PREF prof_pref = {0};
#endif

    status =  STORAGE_API_GetGeneralSettings(&nvramData);
    if (status == OK)
    {
        *booked_program_alert_time = nvramData.booked_program_alert_time;

#ifdef ENABLE_VWS_SUPPORT
    if( CLIENT_IsUserProfileEnabled() == TRUE && (ENGAPIStorageIsValidUserProfileProperty(COMMIT_REMINDER_NOTIFICATION_TIME_MASK) == TRUE) )
    {
            status = ENGAPIStorageGetActiveUser(&user_id);
            if (status == OK)
            {
                active_user.prof_pref = &prof_pref;
                status = ENGAPIStorageGetUser(user_id, &active_user);
                if (status == OK)
                {
                    *booked_program_alert_time = prof_pref.reminder_notification_time;
                }
                else
                {
                    EPGE_ERROR_DBG(("STORAGE_GetBookedProgramAlertTime failed to get active user"));
                }
            }
            else
            {
                EPGE_ERROR_DBG(("STORAGE_GetBookedProgramAlertTime failed to get User ID of active user"));
            }

    }
#endif
    }


    if (status != OK)
    {
        EPGE_ERROR_DBG((" STORAGE_GetBookedProgramAlertTime  PERSISTENTSTORE_DATA_NOT_AVAILABLE"));
        status = PERSISTENTSTORE_DATA_NOT_AVAILABLE;
    }
    EPGE_DBG((" STORAGE_GetBookedProgramAlertTime status = %d",status));
    return status;
}


/*  Sets the booked program alert time  */
STATUS STORAGE_SetBookedProgramAlertTime ( _in_ USHORT booked_program_alert_time)
{
    NVRAM_GENERAL_SETTINGS  nvramData   = {0};
    STATUS                  status      = ERROR;
#ifdef ENABLE_VWS_SUPPORT
    USHORT user_id = 0;
    USER user = {0};
    UPM_PROFILE_PREF prof_pref = {0};

    if( CLIENT_IsUserProfileEnabled() == TRUE && (ENGAPIStorageIsValidUserProfileProperty(COMMIT_REMINDER_NOTIFICATION_TIME_MASK) == TRUE) )
    {
        status = ENGAPIStorageGetActiveUser(&user_id);
        if (status == OK)
        {
            user.prof_pref = &prof_pref;
            prof_pref.reminder_notification_time = booked_program_alert_time;
            user.commit_mask = COMMIT_REMINDER_NOTIFICATION_TIME_MASK;
            status = SetUserProfileSetting(user_id, &user);
        }
        else
        {
            EPGE_ERROR_DBG(("STORAGE_SetBookedProgramAlertTime failed to get User ID of active user"));
        }

    }
#endif
    status =  STORAGE_API_GetGeneralSettings(&nvramData);

    if (status == OK)
    {
        nvramData.booked_program_alert_time = booked_program_alert_time;

        status =  STORAGE_API_PutGeneralSettings (&nvramData);

    }

    if (status != OK)
    {
        EPGE_ERROR_DBG((" STORAGE_SetBookedProgramAlertTime   STORAGE_API_PutGeneralSettings Failed "));
        status = ERROR;
    }
    EPGE_DBG((" STORAGE_SetBookedProgramAlertTime status = %d",status));
    return status;
}


/*  Gets the saved auto tune option */
STATUS STORAGE_GetAutoTuneOption (_out_ AUTO_TUNE_OPTION* auto_tune_option)
{
    NVRAM_GENERAL_SETTINGS  nvramData   = {0};
    STATUS                  status      = ERROR;

    status =  STORAGE_API_GetGeneralSettings(&nvramData);
    if (status == OK)
    {
        *auto_tune_option = (AUTO_TUNE_OPTION)nvramData.auto_tune_option;
    }
    else
    {
        EPGE_ERROR_DBG((" STORAGE_GetAutoTuneOption   STORAGE_API_GetGeneralSettings Failed "));
        status = PERSISTENTSTORE_DATA_NOT_AVAILABLE;
    }

    return status;
}

/*  Sets the auto tune option      */
STATUS STORAGE_SetAutoTuneOption (_in_ AUTO_TUNE_OPTION auto_tune_option)
{
    STATUS status = ERROR;
    NVRAM_GENERAL_SETTINGS nvramData = {0};
#ifdef FEATURE_AMS
    PERSISTENT_VIDEO_CONTROL old_val = {{{{0}}}};
    PERSISTENT_VIDEO_CONTROL new_val = {{{{0}}}};
#endif

    status =  STORAGE_API_GetGeneralSettings(&nvramData);

    if (status == OK)
    {
#ifdef FEATURE_AMS
        old_val.autoTuneBookedProgram = nvramData.auto_tune_option;
        new_val.autoTuneBookedProgram = auto_tune_option;
#endif
        nvramData.auto_tune_option = (UBYTE)auto_tune_option;
        status =  STORAGE_API_PutGeneralSettings(&nvramData);
#ifdef FEATURE_AMS
        if (status == OK)
        {
            new_val.commitMask = COMMIT_AUTO_TUNE_BOOKED_PROGRAM_MASK;
            LogVideoSettingChange(&old_val, &old_val);
        }
#endif
    }

    if (status != OK)
    {
        EPGE_ERROR_DBG((" STORAGE_SetAutoTuneOption   STORAGE_API_PutGeneralSettings Failed "));
        status = ERROR;
    }
    return status;
}

/*  Gets the saved "region id" from the NVRAM,  */
STATUS STORAGE_GetRegionId (_out_ USHORT* region_id)
{
    NVRAM_GENERAL_SETTINGS  nvramData   = {0};
    STATUS                  status      = ERROR;

    status =  STORAGE_API_GetGeneralSettings(&nvramData);

    if (status == OK)
    {
        *region_id = nvramData.region_id;
    }
    else
    {
        EPGE_ERROR_DBG((" STORAGE_GetRegionId   STORAGE_API_GetGeneralSettings Failed "));
        status = PERSISTENTSTORE_DATA_NOT_AVAILABLE;
    }

    return status;
}


/*  Sets the saved "region id" in the NVRAM     */
STATUS STORAGE_SetRegionId (_in_ USHORT region_id)
{
    NVRAM_GENERAL_SETTINGS  nvramData   = {0};
    STATUS                  status      = ERROR;

    status =  STORAGE_API_GetGeneralSettings(&nvramData);

    if (status == OK)
    {
        nvramData.region_id = region_id;
        status =  STORAGE_API_PutGeneralSettings(&nvramData);
    }
    if (status == OK)
    {
        APIRegisterRegion(region_id);
    }
    else
    {
        EPGE_ERROR_DBG((" STORAGE_SetRegionId   STORAGE_API_PutGeneralSettings Failed "));
        status = ERROR;
    }
    return status;
}

STATUS STORAGE_GetBroadcasterNetworkID(_out_ USHORT *broadcaster_network_id)
{
    STATUS status = ERROR;
    NVRAM_GENERAL_SETTINGS nvram_data = {0};

    status =  STORAGE_API_GetGeneralSettings (&nvram_data);

    if(status == OK)
    {
        *broadcaster_network_id = nvram_data.broadcaster_network_id;
    }
    else
    {
        EPGE_ERROR_DBG((" STORAGE_GetBroadcasterNetworkID   STORAGE_API_GetGeneralSettings Failed "));
        status = PERSISTENTSTORE_DATA_NOT_AVAILABLE;
    }

    EPGE_DBG((" STORAGE_GetBroadcasterNetworkID : returned : "
        "broadcaster_network_id = %d status = %d",*broadcaster_network_id, status));

    return status;
}

STATUS STORAGE_SetBroadcasterNetworkID(_in_ USHORT broadcaster_network_id)
{
    STATUS                  status      =   ERROR;
    NVRAM_GENERAL_SETTINGS  nvram_data  =   {0};

    status =  STORAGE_API_GetGeneralSettings(&nvram_data);

    if (status == OK)
    {
        /* To avoid unnecessary NVRAM update, allow PutGeneralSettings only
         * if there is any change in broadcaster network id.
         */
        if (nvram_data.broadcaster_network_id != broadcaster_network_id)
        {
            nvram_data.broadcaster_network_id = broadcaster_network_id;
            status =  STORAGE_API_PutGeneralSettings (&nvram_data);
        }
    }

    EPGE_DBG((" STORAGE_SetBroadcasterNetworkID status = %d",status));
    return status;
}

/*  Gets the saved "PPV password" from the CASM,    */
STATUS STORAGE_GetPasswordStatus(_out_ UBYTE *PPV_password_on)
{
    NVRAM_GENERAL_SETTINGS  nvramData   = {0};
    STATUS                  status      = ERROR;

    status =  STORAGE_API_GetGeneralSettings(&nvramData);
    if (status == OK)
    {
        *PPV_password_on = nvramData.PPV_password_on;
    }

    return status;
}

/*  Saves "PPV password" in the CASM.   */
STATUS STORAGE_SetPasswordStatus(_in_ UBYTE PPV_password_on)
{
    NVRAM_GENERAL_SETTINGS  nvramData   = {0};
    STATUS                  status      = ERROR;

    status =  STORAGE_API_GetGeneralSettings(&nvramData);
    if (status == OK)
    {
        nvramData.PPV_password_on = PPV_password_on;
        status =  STORAGE_API_PutGeneralSettings (&nvramData);
    }
    return status;
}

/*  Gets the Pin status of the use case from NVRAM.   */
STATUS STORAGE_GetPinStatus(_out_ UBYTE *pin_status, _in_ ULONG use_case_type)
{
    STATUS status = ERROR;
    NVRAM_GENERAL_SETTINGS nvram_data = {0};

    /* Getting the mask values form use case type*/
    use_case_type = 0x1 << use_case_type;

    status =  STORAGE_API_GetGeneralSettings(&nvram_data);
    EPGE_DBG(("STORAGE_GetPinStatus status byte=%d ", nvram_data.pin_status));

    if (status == OK)
    {
        *pin_status = ((((UBYTE)use_case_type) & nvram_data.pin_status) > 0)?(1):(0);
    }

    return status;
}

/*  Saves Pin status of the use case in the NVRAM.   */
STATUS STORAGE_SetPinStatus(_in_ UBYTE pin_status, _in_ ULONG use_case_type)
{
    STATUS status = ERROR;
    NVRAM_GENERAL_SETTINGS nvram_data = {0};

    /* Getting the mask values form use case type */
    use_case_type = 0x1 << use_case_type;

    status =  STORAGE_API_GetGeneralSettings(&nvram_data);
    EPGE_DBG((" STORAGE_SetPinStatus status byte before=%d", nvram_data.pin_status));

    if (status == OK)
    {
        if(pin_status > 0)
        {
            nvram_data.pin_status |= (UBYTE)use_case_type;
        }
        else
        {
            nvram_data.pin_status &= (UBYTE)(~use_case_type);
        }
        EPGE_DBG(("STORAGE_SetPinStatus status byte after =%d",
            nvram_data.pin_status));

        status =  STORAGE_API_PutGeneralSettings (&nvram_data);
        EPGE_DBG(("STORAGE_SetPinStatus status =%d",status));
    }

    return status;
}


#ifndef FEATURE_XTV_TWO_STEP_INIT
/*  Initialise the xtv settings (which is volatile) in PSC upon
    every box restart */
 void STORAGE_InitXtvSettingsInPSC()
{
    STATUS                      status          = OK;
    NVRAM_XTV_GENERAL_SETTINGS  xtv_general     = {0};
    NVRAM_GENERAL_SETTINGS      general_settings = {0};
    LONG                        bit_rate        = 0;
    LONG                        service_mask    = 0;
    USHORT                      skip_length     = 0;
    USHORT                      num_bookings    = 0;
    ISO639                      lang_pref[MAX_AUDIO_PREF_LANG]      = {{{0}}};
    ISO639                      sub_lang_pref[MAX_SUBTITLE_PREF_LANG]   = {{{0}}};
    LONG                         fixed_rb_depth = 0;
#ifdef ENABLE_ADV_REMIND_SUPPORT
    STORAGE_NVRAM_REMINDER_ATTRIBUTES reminder_attributes = {0};
#endif /* ENABLE_ADV_REMIND_SUPPORT */
#ifdef ENABLE_VWS_SUPPORT
    USHORT user_id = 0;
    USER active_user = {0};
    UPM_PROFILE_PREF prof_pref = {0};
#endif

    /* Get the XTV properties from the NVRAM & store them in the PSC */
    status =  STORAGE_API_GetXtvGeneralSettings(&xtv_general);
    if (status == OK)
    {
        /* User configurable settings have to set to the PSC directly */
        XSETUP_SetDeletionMode((XDEL_MODE)xtv_general.disk_event_deletion_mode);
        if (OK == CLIENT_GetFixedRBDepth(&fixed_rb_depth))
        {
            xtv_general.review_buffer_duration = fixed_rb_depth;
        }
        XSETUP_SetReviewBufferDuration(xtv_general.review_buffer_duration);
        XSETUP_SetStartRecordGuardTime (xtv_general.start_guard_time);
        XSETUP_SetEndRecordGuardTime (xtv_general.end_guard_time);
        XSETUP_SetAllowedLatency (xtv_general.record_latency_duration);

        /* The following settings are not user configurable */
        bit_rate = CLIENT_GetDefaultAverageBitRate();
        XTVCONTROL_SetDefaultAverageBitrate (bit_rate);

        skip_length = CLIENT_GetCaHoleSkipLength();
        XTVCONTROL_SetCAHoleSkipLength (skip_length);

        service_mask = CLIENT_GetRBAllowedServiceTypes ();
        XTVCONTROL_SetRBAllowedServiceTypes(service_mask);
    }

    /*Handle not XTV initializations separately*/
    status =  STORAGE_API_GetGeneralSettings(&general_settings);
    if (status == OK)
    {
#ifdef ENABLE_VWS_SUPPORT
    if( CLIENT_IsUserProfileEnabled() == TRUE && (ENGAPIStorageIsValidUserProfileProperty(COMMIT_REMINDER_NOTIFICATION_TIME_MASK) == TRUE) )
    {
        status = ENGAPIStorageGetActiveUser(&user_id);
        if (status == OK)
        {
            active_user.prof_pref = &prof_pref;
            status = ENGAPIStorageGetUser(user_id, &active_user);
            if (status == OK)
            {
                XSETUP_SetTimeBeforeReminder((prof_pref.reminder_notification_time)*1000);
            }
            else
            {
                EPGE_ERROR_DBG(("STORAGE_InitXtvSettingsInPSC failed to get active user"));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("STORAGE_InitXtvSettingsInPSC failed to get User ID of active user"));
        }
     }
     else
     {
         XSETUP_SetTimeBeforeReminder((XDURATION)general_settings.booked_program_alert_time*1000);
     }

#else
        XSETUP_SetTimeBeforeReminder((XDURATION)general_settings.booked_program_alert_time*1000);
#endif
        num_bookings = EPGE_NV_NUM_ALLOWED_BOOKINGS;
        XTVCONTROL_SetNumberOfAllowedBookings(num_bookings);

        CLIENT_getDefaultAudioPrefLang ((ISO639*) &lang_pref);
        XTVCONTROL_SetFavAudioLanguage(&lang_pref[0], LANG_CODE_STR_LEN);

        CLIENT_getDefaultSubtitlePrefLang ((ISO639*) &sub_lang_pref );
        XTVCONTROL_SetFavSubtitleLanguage(&sub_lang_pref[0], LANG_CODE_STR_LEN);
    }

#ifdef ENABLE_ADV_REMIND_SUPPORT
    status = STORAGE_API_GetReminderAttributes(&reminder_attributes);
    if ((status == OK) && (reminder_attributes.consider_conflict_interval != 0))
    {
        XTVCONTROL_SetConflictIntervalTime(reminder_attributes.conflict_interval);
    }
#endif/* ENABLE_ADV_REMIND_SUPPORT */
        /*setting pretune time before record */
    status = XSETUP_SetTimeBeforeRecord(CLIENT_PreTuneConfigurationTime());
    EPGE_DBG(("STORAGE_InitXtvSettingsInPSC: XSETUP_SetTimeBeforeRecord: status[%d] ",status));
}
#endif /* FEATURE_XTV_TWO_STEP_INIT */

/*  Sets the disk event deletion mode to NVRAM  */
STATUS STORAGE_SetDeletionMode (_in_ LONG disk_mode)
{
    NVRAM_XTV_GENERAL_SETTINGS      nvramData   = {0};
    STATUS                          status      = ERROR;
#ifdef FEATURE_AMS
    STATUS          ams_status  = ERROR;
    AMS_DATA_BUCKET data        = {{0}};
#endif

    status =  STORAGE_API_GetXtvGeneralSettings (&nvramData);

    if (status == OK)
    {
#ifdef FEATURE_AMS
        data.ams_log_info.data_type = AMS_DATA_TYPE_DISK_SPACE_DELETION_MODE;
        data.ams_log_info.action_id = AMS_ACTION_ID_CHANGED;
        data.data_set.setting_data_change.new_data.value = disk_mode;
        data.data_set.setting_data_change.old_data.value = nvramData.disk_event_deletion_mode;
#endif
        nvramData.disk_event_deletion_mode = disk_mode;

        status =  STORAGE_API_PutXtvGeneralSettings (&nvramData);
    }

    if (status != OK)
    {
        EPGE_ERROR_DBG((" STORAGE_SetDeletionMode :::  STORAGE_API_PutXtvGeneralSettings Failed"));
        status = ERROR;
    }
#ifdef FEATURE_AMS
    else
    {
        ams_status = AMSDATA_MakePayloadAndLog(&data);
        EPGE_DBG(("STORAGE_SetDeletionMode: ams_data_type[%d], ams_action_ID[%d], old_value[%d] new_value[%d] ams_status[%d]",
            data.ams_log_info.data_type, data.ams_log_info.action_id, data.data_set.setting_data_change.old_data.value, disk_mode, ams_status));
    }
#endif

    return status;
}


/* Get the review buffer default recording start time */
STATUS STORAGE_GetRBRecordStartTime(_out_ USHORT *start_time)
{
    NVRAM_XTV_GENERAL_SETTINGS  nvramData   = {0};
    STATUS                      status      = ERROR;

    if (start_time != NULL)
    {
        status =  STORAGE_API_GetXtvGeneralSettings (&nvramData);

        if (status == OK)
        {
            *start_time = nvramData.rb_start_time;
        }
    }
    EPGE_DBG((" STORAGE_GetRBRecordStartTime status = %d",status));
    return status;
}


STATUS STORAGE_GetEntryPoint(NVRAM_ENTRY_POINT* entry, USHORT nvram_index)
{
    return  STORAGE_API_GetEntryPoint(entry, nvram_index);
}

/*transponderlist update feature can update the startup entry point.
So on next reboot if auto scan is not enable the signal will not lock.
For transponder list update the auto scan on reboot should be enable*/
void STORAGE_UpdateEntryPoint( USHORT network_id )
{
    STATUS              status                                  =ERROR;
    DELIVERY_DESC       *delivery_desc                          = NULL;
    UBYTE               num_of_delivery_desc                    = 0;
    UBYTE               client_num_constant_entry_point         = 0;
    USHORT               entrypoint_index                        = 0;
    NVRAM_ENTRY_POINT   entry_point                             = {0};
    USHORT              entry_point_type                        = 0 ;
    USHORT               startup_entry_point                     = 0;
    BOOLEAN             ts_updated                              = FALSE;
    BOOLEAN             is_desc_equal                           = FALSE;
    FRONTEND_TYPE front_end_type = INVALID_FRONTEND;

    EPGE_ENTRY_DBG(("STORAGE_UpdateEntryPoint()"));

    if (CLIENT_EnableTransponderlistUpdate() == TRUE )
    {
        EPGE_DBG((" STORAGE_UpdateEntryPoint:Transponder List Update Enabled"));
        entry_point_type = CLIENT_EntryPointType();
        client_num_constant_entry_point =(UBYTE)CLIENT_NumConstantEntryPoints();
        delivery_desc = (DELIVERY_DESC*)APIMalloc((size_t)(sizeof(DELIVERY_DESC)*
            client_num_constant_entry_point));

        if (delivery_desc != NULL)
        {
            for (entrypoint_index = 0; entrypoint_index < client_num_constant_entry_point;
                entrypoint_index++)
            {
                delivery_desc[entrypoint_index].tag = entry_point_type;
            }
            num_of_delivery_desc = client_num_constant_entry_point;
            status = APIGetDeliveryDescriptors(network_id,delivery_desc, &num_of_delivery_desc);
        }
        else
        {
            EPGE_ERROR_DBG(("STORAGE_UpdateEntryPoint: APIMalloc failed "));
            status = ERROR;
        }

        if (status == OK)
        {
            front_end_type = TRANSPORTSTREAM_GetFrontEndTypeFromEntryPointType(entry_point_type);
            ENGAPIStorageGetStartupEntryPointIndex(&startup_entry_point,
                front_end_type);

            for (entrypoint_index = 0; (entrypoint_index < num_of_delivery_desc); entrypoint_index++)
            {
                status =  STORAGE_API_GetEntryPoint(&entry_point, entrypoint_index);
                status |= TRANSPORTSTREAM_CompareDeliveryDescriptor(&(entry_point.tuning_data),
                    &(delivery_desc[entrypoint_index]), &is_desc_equal);
                if ((is_desc_equal == FALSE) && (status == OK))
                {
                    memcpy(&(entry_point.tuning_data), &(delivery_desc[entrypoint_index]),
                        sizeof(DELIVERY_DESC));
                    status =  STORAGE_API_PutEntryPoint(&entry_point, entrypoint_index);
                    /* If there is an update in user configured startup entry point, startup entry point index
                        will be reset to 0.
                    */
                    if (entrypoint_index == startup_entry_point  && status == OK)
                    {
                        ts_updated = TRUE;
                    }
                    else if (status != OK)
                    {
                        break;
                    }
                }
            }
            EPGE_DBG(("STORAGE_UpdateEntryPoint: Transponder List updated in nvram, status = %d", status));
            /*If core returned delivery descriptor points are less than the maximum NVRAM stored entry-points,
              then the remaining NVRAM delivery descriptor slots need to be filled with zero.
            */
            for (; (status == OK) && (entrypoint_index < client_num_constant_entry_point);
                entrypoint_index++)
            {
                status =  STORAGE_API_GetEntryPoint (&entry_point, entrypoint_index);
                memset(&(entry_point.tuning_data), 0, sizeof(DELIVERY_DESC));
                entry_point.tuning_data.tag = (UBYTE)entry_point_type;
                status =  STORAGE_API_PutEntryPoint(&entry_point, entrypoint_index);
                if( entrypoint_index == startup_entry_point  && status == OK)
                {
                    ts_updated = TRUE;
                }
            }
            if (ts_updated == TRUE)
            {
                ENGAPIStorageSetStartupEntryPointIndex(0, front_end_type);
            }
        }
        else
        {
            EPGE_ERROR_DBG((" STORAGE_UpdateEntryPoint:APIGetDeliveryDescriptors failed status =%d ",
                status));
        }

        if (NULL != delivery_desc)
        {
            APIFree((void *)delivery_desc);
        }
    }
    EPGE_DBG(("STORAGE_UpdateEntryPoint: Transponder List update return status = %d",
        status));
    EPGE_EXIT_DBG(("STORAGE_UpdateEntryPoint()"));
}

/*  Set Delivery-descriptor of given index to NVRAM */
STATUS STORAGE_SetDeliveryDescriptor(_in_ USHORT nvram_index,
    _in_ const DELIVERY_DESC *deliveryDescriptor)
{
    STATUS              status              =   ERROR;
    NVRAM_ENTRY_POINT   entry_point         =   {0};
    BOOLEAN             set_entry_point     = TRUE;

    if (deliveryDescriptor != NULL && deliveryDescriptor->tag != IP_DELIVERY_TAG)
    {
        status =  STORAGE_API_GetEntryPoint (&entry_point, nvram_index);
        if (status == OK)
        {
            entry_point.tuning_data = *deliveryDescriptor;
            /*currently supporting Auto FEC only for satellite box.*/
            /*Driver should support the auto FEC*/
            /*core need the auto fec not be allowed to set from EPG if client flag is not enabled */
            /*It should not be store in the Nvram also */
            /*Core should have this check inside there api*/
            if ( CLIENT_IsAutoFECEnabled()== FALSE )
            {
                switch(deliveryDescriptor->tag)
                {
                    case SATELLITE_DELIVERY_TAG:    /* SATELLITE_DELIVERY */
                    case SC_SATELLITE_DELIVERY_TAG: /* SATELLITE CABLE DELIVERY  (DVB_SC)*/
                     if (deliveryDescriptor->network.satellite.FEC_inner == DVB_FEC_INNER_AUTO)
                     {
                        set_entry_point = FALSE;
                     }
                     break;

                    case CABLE_DELIVERY_TAG:    /*CABLE_DELIVERY */
                    case SC_CABLE_DELIVERY_TAG: /* SATELLITE CABLE DELIVERY  (DVB_SC)*/
                    if (deliveryDescriptor->network.cable.FEC_inner == DVB_FEC_INNER_AUTO)
                    {
                        set_entry_point = FALSE;
                    }
                    break;

                    default:
                        break;

                }
            }
            /*dont set the auto fec if customer doesnt require*/
            if ( set_entry_point == TRUE )
            {
                status =  STORAGE_API_PutEntryPoint (&entry_point, nvram_index);
            }
        }
    }
    return status;
}

STATUS STORAGE_GetBlockedChannelList(_out_ NVRAM_BLOCKED_CHANNEL * blocked)
{
    return  STORAGE_API_GetBlockedChannelList(blocked);
}

STATUS STORAGE_PutBlockedChannelList(_in_ NVRAM_BLOCKED_CHANNEL * blocked)
{
    return  STORAGE_API_PutBlockedChannelList(blocked);
}

STATUS STORAGE_GetFavoriteList(_out_ NVRAM_FAVORITE_CHANNEL *fav_chanl)
{
    return  STORAGE_API_GetFavoriteList(fav_chanl);
}

STATUS STORAGE_PutFavoriteList(_in_ NVRAM_FAVORITE_CHANNEL *fav_chanl)
{
    return  STORAGE_API_PutFavoriteList(fav_chanl);
}

STATUS STORAGE_PutUser(_in_ NVRAM_USER *user, _in_ USHORT user_idx)
{
    return  STORAGE_API_PutUser(user, user_idx);
}

#ifdef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
STATUS STORAGE_PutBookedProgram(NVRAM_BOOKED_PROGRAM *booked, USHORT nv_idx)
{
    return  STORAGE_API_PutBookedProgram(booked, nv_idx);
}

STATUS STORAGE_GetBookedProgram(NVRAM_BOOKED_PROGRAM *booked, USHORT nv_idx)
{
    return  STORAGE_API_GetBookedProgram(booked, nv_idx);
}
#endif

STATUS STORAGE_GetCurrencyFormat(_out_ NVRAM_CURRENCY_FORMAT *currency_format, _in_ UBYTE nv_idx)
{
    return  STORAGE_API_GetCurrencyFormat(currency_format, nv_idx);
}

STATUS STORAGE_PutCurrencyFormat( _in_ NVRAM_CURRENCY_FORMAT *currency_format, _in_ UBYTE nv_idx)
{
    return  STORAGE_API_PutCurrencyFormat(currency_format, nv_idx);

}

STATUS STORAGE_GetNetworkInfo(_out_ NVRAM_NETWORK_INFO* entry, USHORT nvram_index)
{
    return  STORAGE_API_GetNetworkInfo(entry, nvram_index);
}

STATUS STORAGE_GetOtherNetworkServiceInfo(_out_ NVRAM_OTHER_NETWORK_SERVICE_INFO* serv_info)
{
    return  STORAGE_API_GetOtherNetworkServiceInfo(serv_info);
}

STATUS STORAGE_PutOtherNetworkServiceInfo(_in_ NVRAM_OTHER_NETWORK_SERVICE_INFO* serv_info)
{
    return  STORAGE_API_PutOtherNetworkServiceInfo(serv_info);
}

void STORAGE_ResetFavouritesToDefault(void)
{
    STORAGE_API_ResetFavouritesToDefault();
}

void STORAGE_ResetBlockedToDefault(void)
{
    STORAGE_API_ResetBlockedToDefault();
}

/*  Compute a 7 bit checksum */
UBYTE STORAGE_CheckSum(_in_ const void *data, _in_ USHORT len)
{
    UBYTE sum = 0xCA;
    BYTE  *data_local;

    data_local =(BYTE *)data;

    /* Don't include the checksum in the checksum */
    len--;
    data_local++;

    for( ; len > 0; len--)
    {
        sum +=(UBYTE)*(data_local++);
    }

    /* keep only last 7 bits as checksum */
    sum &= 0x7f;

    return(sum);
}

void STORAGE_ResetOtherNetworkSettings(void)
{
    /* Reset Other Network Service information to Zero.*/
    ENGAPIOnSimResetOtherNetworkServices();

    /* Write the Other Network Service data to persistent storage. */
    ENGAPIOnSimCommitOtherNetworkServiceList();
#ifdef FEATURE_EIT_CACHE_IN_FLASH
        EITSCHSCANSTORE_DeleteFromFlash();
#endif
}

void STORAGE_InitScartSetting()
{
    STATUS                  status = ERROR;
    NVRAM_SCART_SETTINGS    scart_setting = {0};

    status =  STORAGE_API_GetScartSettings(&scart_setting);

    if (status == OK)
    {
        APISetScartPin8 ((SCART_PIN8_LEVELS)scart_setting.vcr_pin8_level,
            (SCART_PIN8_LEVELS)scart_setting.tv_pin8_level);
        APISetScartVideoFormat((SCART_VIDEO_FORMATS)scart_setting.vcr_video_format,
            (SCART_VIDEO_FORMATS)scart_setting.tv_video_format);
    }
}

#ifdef FEATURE_HDSUPPORT
STATUS STORAGE_GetHDSettings(_out_ NVRAM_HD_SETTINGS *nvram_hd_settings)
{
    return  STORAGE_API_GetHDSettings(nvram_hd_settings);
}
#endif

#ifdef FEATURE_IP_SUPPORT
/* Configures the IP Parameters (DHCP or static, in case of static the STB
   nework parameters */
STATUS STORAGE_InitIPParameters(void)
{
    STATUS                      status            = ERROR;
    PERSISTENT_IPCONFIG_CONTROL ip_config_control = {0};
    NVRAM_IPCONFIG_CONTROL      nvram_data        = {0};
    OOB_CONFIG_PARAM            oob_config        = {0};
    USHORT nv_idx = 0;

    for (nv_idx = 0; nv_idx < EPGE_NV_IP_CONFIG; nv_idx++)
    {
        status =  STORAGE_API_GetIPConfigControl (&nvram_data,nv_idx);
        if (status == OK)
        {
            switch (nvram_data.source)
            {
                case IP_SOURCE_DHCP:
                {
                    /* Enable DHCP */
#ifdef FEATURE_MULTI_IF_COEXISTENCE_SUPPORT
                    if( nvram_data.device_type == ETHERNET_DEV)
                    {
                        oob_config.dhcp_enable[ETHERNET_DEV] = TRUE;
                    }
                    else if( nvram_data.device_type == WIFI_DEV)
                    {
                        oob_config.dhcp_enable[WIFI_DEV] = TRUE;
                    }
                    else
                    {
                        EPGE_ERROR_DBG((" STORAGE_InitIPParameters Invalid NW Device Type"));
                        status = NOT_OK;
                    }
#else
                        oob_config.dhcp_enable = TRUE;
#endif
                    break;
                }

                case IP_SOURCE_USER:
                {
                    /* Set all the required network parameters before disabling DHCP */
                    ip_config_control.source = nvram_data.source;
                    ip_config_control.version = nvram_data.version;
                    memcpy(ip_config_control.ip_address, nvram_data.ip_address, MAX_IP_ADDR_LEN);
                    memcpy(ip_config_control.subnet,  nvram_data.subnet,  MAX_IP_ADDR_LEN);
                    memcpy(ip_config_control.gateway, nvram_data.gateway, MAX_IP_ADDR_LEN);
                    memcpy(ip_config_control.pri_dns, nvram_data.pri_dns, MAX_IP_ADDR_LEN);
                    memcpy(ip_config_control.sec_dns, nvram_data.sec_dns, MAX_IP_ADDR_LEN);
                    ip_config_control.device_type = nvram_data.device_type;
#ifdef FEATURE_MULTI_IF_COEXISTENCE_SUPPORT
                    status = SetNetworkParametersEx(&ip_config_control,ip_config_control.device_type);
#else
                    status = SetNetworkParameters(&ip_config_control);
#endif

                    if (status == OK)
                    {
                        /* Disable DHCP which will internally configure static IP */
#ifdef FEATURE_MULTI_IF_COEXISTENCE_SUPPORT
                        if( nvram_data.device_type == ETHERNET_DEV)
                        {
                            oob_config.dhcp_enable[ETHERNET_DEV] = FALSE;
                        }
                        else if( nvram_data.device_type == WIFI_DEV)
                        {
                            oob_config.dhcp_enable[WIFI_DEV] = FALSE;
                        }
                        else
                        {
                            EPGE_ERROR_DBG((" STORAGE_InitIPParameters Invalid NW Device Type"));
                            status = NOT_OK;
                        }
#else
                            oob_config.dhcp_enable = FALSE;
#endif
                    }
                    break;
                }

                default:
                    EPGE_ERROR_DBG((" STORAGE_InitIPParameters Invalid IP Source"));
                break;
            }
        }

        if (status == OK)
        {
            /* Configure the DHCP before configuring the return path */
            status = APISetCoreConfigParam(OCT_SATELLITE, &oob_config);
        }

    }

    EPGE_DBG((" STORAGE_InitIPParameters status = %d",status));
    return status;
}
#endif /* FEATURE_IP_SUPPORT */

STATUS STORAGE_GetRemoteBookConfigList(_out_ NVRAM_REMOTE_BOOK_CONFIG *nv_remote_config)
{
    STATUS status = ERROR;

#ifdef FEATURE_REMOTE_BOOKING
    status =  STORAGE_API_GetRemoteBookConfigList(nv_remote_config);
#endif

    return status;
}

STATUS STORAGE_PutRemoteBookConfigList(_in_ NVRAM_REMOTE_BOOK_CONFIG *nv_remote_config)
{
        STATUS status = ERROR;

#ifdef FEATURE_REMOTE_BOOKING
    status =  STORAGE_API_PutRemoteBookConfigList(nv_remote_config);
#endif

    return status;
}

STATUS STORAGE_GetPPCConfigParams(_out_ NVRAM_PPCCONFIG_PARAMS *cfg_params)
{
    return  STORAGE_API_GetPPCConfigParams(cfg_params);
}

STATUS STORAGE_PutPPCConfigParams(_in_ NVRAM_PPCCONFIG_PARAMS *cfg_params)
{
    return  STORAGE_API_PutPPCConfigParams(cfg_params);
}

STATUS STORAGE_GetBookedProgramHistory(NVRAM_BOOKED_PROGRAM_HISTORY *booked,
    USHORT ppv_history_index)
{
    return  STORAGE_API_GetBookedProgramHistory(booked, ppv_history_index);
}

STATUS STORAGE_PutBookedProgramHistory(NVRAM_BOOKED_PROGRAM_HISTORY *booked,
    USHORT ppv_history_index, _in_ LOCATOR *dvb_event_locator)
{
    return  STORAGE_API_PutBookedProgramHistory(booked, ppv_history_index, &(dvb_event_locator->loc.evt_ref));
}

STATUS STORAGE_GetBissConfigList(_out_ NVRAM_BISS_CONFIG *biss_cfg)
{
    return  STORAGE_API_GetBissConfigList(biss_cfg);
}

STATUS STORAGE_PutBissConfigList(_in_ NVRAM_BISS_CONFIG *biss_cfg)
{
    return  STORAGE_API_PutBissConfigList(biss_cfg);
}

#if ((defined FEATURE_GIRGIT_1_0) && (defined FEATURE_DU_TARGETING))

STATUS STORAGE_GetDUCfg(_out_ NVRAM_DU_CFG *nvram_du_cfg)
{
    return  STORAGE_API_GetDUCfg(nvram_du_cfg);
}

STATUS STORAGE_PutDUCfg(_in_ NVRAM_DU_CFG *nvram_du_cfg)
{
    return  STORAGE_API_PutDUCfg(nvram_du_cfg);
}

STATUS STORAGE_GetDUDiagnostics(_out_ NVRAM_DU_DIAGNOSTICS *nvram_du_diag)
{
    return  STORAGE_API_GetDUDiagnostics(nvram_du_diag);
}

STATUS STORAGE_PutDUDiagnostics(_in_ NVRAM_DU_DIAGNOSTICS *nvram_du_diag)
{
    return  STORAGE_API_PutDUDiagnostics(nvram_du_diag);
}

#endif

STATUS STORAGE_GetCardPPVData(_out_ NVRAM_CARD_SLOT_PPVDATA *nvram_card_slot_ppvdata,
    _in_ USHORT slot_index)
{
    return  STORAGE_API_GetCardPPVData(nvram_card_slot_ppvdata, slot_index);
}

STATUS STORAGE_PutCardPPVData(_in_ NVRAM_CARD_SLOT_PPVDATA * nvram_card_slot_ppvdata,
    _in_ USHORT slot_index)
{
    return  STORAGE_API_PutCardPPVData(nvram_card_slot_ppvdata, slot_index);
}

#if defined (FEATURE_ENABLE_GROUP_HISTORY) || defined (FEATURE_ENABLE_SUBSCRIPTION_HISTORY)
STATUS STORAGE_PutUnifiedContentIdentifier(_in_ NVRAM_UNIFIED_CONTENT_IDENTIFIER * nv_content_id,
    _in_ USHORT slot_index)
{
    return  STORAGE_API_PutUnifiedContentIdentifier(nv_content_id, slot_index);
}

STATUS STORAGE_GetUnifiedContentIdentifier(_out_ NVRAM_UNIFIED_CONTENT_IDENTIFIER * nv_content_id,
    _in_ USHORT slot_index)
{
    return  STORAGE_API_GetUnifiedContentIdentifier(nv_content_id, slot_index);
}
#endif /* defined (FEATURE_ENABLE_GROUP_HISTORY) || defined (FEATURE_ENABLE_SUBSCRIPTION_HISTORY */

/* Resets the UserMonitoring setting values in NVRAM.*/
STATUS STORAGE_ResetUserMonitoring(void)
{
    STATUS status = ERROR;

    status =  STORAGE_API_ResetUserMonitoring();
    EPGE_DBG((" STORAGE_API_ResetUserMonitoring status[%d]", status));

    return status;
}

/* Gets the UserMonitoring setting values from NVRAM */
STATUS STORAGE_GetUserMonitoringSettings(_out_ NVRAM_USER_MONITORING_DATA* user_monitoring)
{
    STATUS status = ERROR;

    if ( user_monitoring != NULL)
    {
        status =  STORAGE_API_GetUserMonitoring(user_monitoring);
    }
    EPGE_DBG(("STORAGE_GetUserMonitoringSettings status[%d]", status));
    return status;
}

/* Puts the UserMonitoring setting values into NVRAM */
STATUS STORAGE_PutUserMonitoringSettings(_in_ NVRAM_USER_MONITORING_DATA* user_monitoring)
{
    STATUS status = ERROR;

    if ( user_monitoring != NULL )
    {
        status =  STORAGE_API_PutUserMonitoring(user_monitoring);
    }
    EPGE_DBG(("STORAGE_PutUserMonitoringSettings status[%d]", status));
    return status;
}

STATUS STORAGE_GetHomeTSRef(_out_ NVRAM_HOME_TS_REF  *home_ts_ref, _in_ USHORT nvram_index)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("STORAGE_GetHomeTSRef"));
    if (home_ts_ref != NULL)
    {
        status =  STORAGE_API_GetHomeTSRef(home_ts_ref, nvram_index);
    }

    EPGE_DBG((" STORAGE_GetHomeTSRef status %d\n", status));
    EPGE_EXIT_DBG(("STORAGE_GetHomeTSRef"));
    return status;
}


STATUS STORAGE_SetHomeTSRef(_in_ NVRAM_HOME_TS_REF *home_ts_ref, _in_ USHORT nvram_index)
{
    STATUS  status = ERROR;

    EPGE_ENTRY_DBG(("STORAGE_HomeTSRef"));

    if (home_ts_ref !=  NULL)
    {
        status =  STORAGE_API_PutHomeTSRef(home_ts_ref, nvram_index);
    }

    EPGE_EXIT_DBG(("STORAGE_SetHomeTSRef status[%d]", status));
    return status;
}

STATUS STORAGE_GetPinControl(_in_ USHORT nv_index, _out_ NVRAM_PIN_CONTROL* entry)
{
    return  STORAGE_API_GetPinControl(nv_index, entry);
}

STATUS STORAGE_PutPinControl(_in_ USHORT nv_index, _in_ NVRAM_PIN_CONTROL* entry)
{
    return  STORAGE_API_PutPinControl(nv_index, entry);
}

STATUS STORAGE_GetSecondaryPinControl(_out_ NVRAM_SECONDARY_PIN_CONTROL *nv_secondary_pin_control,
    _in_ USHORT nvram_index)
{
    return  STORAGE_API_GetSecondaryPinControl(nv_secondary_pin_control, nvram_index);
}

STATUS STORAGE_GetSecondaryPinControlNvIndex(_in_ PIN_CONTROL_ITEM_ID pin_item_id,
    _out_ USHORT *nv_index)
{
    return  STORAGE_API_GetSecondaryPinControlNvIndex(pin_item_id, nv_index);
}

#ifdef FEATURE_IP_SUPPORT
STATUS STORAGE_GetOCTServerInfo(_out_ NVRAM_OCT_SERVER_INFO *server_info, _in_ USHORT nvram_index)
{
    return  STORAGE_API_GetOCTserverInfo(server_info, nvram_index);
}

STATUS STORAGE_PutOCTServerInfo(_in_ NVRAM_OCT_SERVER_INFO *server_info, _in_ USHORT nvram_index)
{
    return  STORAGE_API_PutOCTserverInfo(server_info, nvram_index);
}
#endif

#ifdef FEATURE_PLUGGABLE_DEVICE

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT

STATUS STORAGE_GetStorageDeviceList(_out_ NVRAM_STORAGE_DEVICE *nv_storage_device_list)
{
    return  STORAGE_API_GetStorageDeviceList((void*)nv_storage_device_list);
}

STATUS STORAGE_SetStorageDeviceList(_in_ NVRAM_STORAGE_DEVICE *nv_storage_device_list)
{
    return  STORAGE_API_SetStorageDeviceList((void*)nv_storage_device_list);
}

#else

STATUS STORAGE_GetStorageDeviceList(_out_ NVRAM_STORAGE_DEVICE_LIST *nv_storage_device_list)
{
    return  STORAGE_API_GetStorageDeviceList((void*)nv_storage_device_list);
}

STATUS STORAGE_SetStorageDeviceList(_in_ NVRAM_STORAGE_DEVICE_LIST *nv_storage_device_list)
{
    return  STORAGE_API_SetStorageDeviceList((void*)nv_storage_device_list);
}
#endif

STATUS STORAGE_GetStorageDeviceControl(_out_ NVRAM_STORAGE_DEVICE_CONTROL *nv_storage_dev_ctrl)
{
    return  STORAGE_API_GetStorageDeviceControl(nv_storage_dev_ctrl);
}

STATUS STORAGE_PutStorageDeviceControl(_in_ NVRAM_STORAGE_DEVICE_CONTROL *nv_storage_dev_ctrl)
{
    return  STORAGE_API_PutStorageDeviceControl(nv_storage_dev_ctrl);
}
#endif

#ifdef FEATURE_PASSIVE_STANDBY
STATUS STORAGE_GetPassiveStandbySettings(_out_ NVRAM_PSB_SETTINGS *psb_settings)
{
    return  STORAGE_API_GetPassiveStandbySettings(psb_settings);
}
#endif

STATUS STORAGE_GetNITPassphrase(_out_ NVRAM_PASSPHRASE* nit_passphrase, _in_ USHORT nvram_index)
{
    return  STORAGE_API_GetNITPassphrase(nit_passphrase, nvram_index);
}

STATUS STORAGE_PutNITPassphrase(NVRAM_PASSPHRASE* nit_passphrase, _in_ USHORT nvram_index)
{
    return  STORAGE_API_PutNITPassphrase(nit_passphrase, nvram_index);
}

STATUS STORAGE_GetBATPassphrase(_out_ NVRAM_PASSPHRASE* bat_passphrase, _in_ USHORT nvram_index)
{
    return  STORAGE_API_GetBATPassphrase(bat_passphrase, nvram_index);
}

STATUS STORAGE_PutBATPassphrase(NVRAM_PASSPHRASE* bat_passphrase, _in_ USHORT nvram_index)
{
    return  STORAGE_API_PutBATPassphrase(bat_passphrase, nvram_index);
}

#ifdef FEATURE_AUTO_FAVOURITES
STATUS STORAGE_GetAutoFavServiceSuppressionListSize(_out_ USHORT *size)
{
    STATUS status = ERROR;
    USHORT svc_index = 0;
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_AUTO_FAV_SUPPRESED_SERVICE list[SAFE_ARRAY_SIZE(EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_SERVICES)] = {{0}};
#else
    NVRAM_AUTO_FAV_SVC_SUPPRESSION_LIST list = {0, {{0}}};
#endif
    SERVICE_REF invalid_ser_ref = {0};

    EPGE_ENTRY_DBG((" STORAGE_GetAutoFavServiceSuppressionListSize "));

    if (size == NULL)
    {
        EPGE_ERROR_DBG(("STORAGE_GetAutoFavServiceSuppressionListSize: NULL Input Parameter"));
        EPGE_EXIT_DBG(("STORAGE_GetAutoFavServiceSuppressionListSize: status [%d]", status));
        return status;
    }

   *size = 0;

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    status =  STORAGE_API_GetAutoFavServiceSuppressionList(list);
#else
    status =  STORAGE_API_GetAutoFavServiceSuppressionList(&list);
#endif
    EPGE_DBG((" STORAGE_API_GetAutoFavServiceSuppressionList() returned status [%d]", status));

    if (status == OK)
    {
        for(svc_index = 0; svc_index < EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_SERVICES; svc_index++)
        {
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
            if (IS_EQUAL_SVC_REF(list[svc_index], &invalid_ser_ref))
#else
            if( IS_EQUAL_SVC_REF(list.svc_list[svc_index], &invalid_ser_ref))
#endif
            {
                break;
            }
        }
        *size = svc_index;
    }

    EPGE_EXIT_DBG((" STORAGE_GetAutoFavServiceSuppressionListSize: status [%d],"
        " autofav_suppressed_svc_list_size [%d]", status, *size));
    return status;
}

STATUS STORAGE_GetAutoFavServiceSuppressionList(_out_ AUTO_FAVOURITE_SUPPRESSED_SERVICES *srvs)
{
    STATUS status = ERROR;
    USHORT svc_index = 0;
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_AUTO_FAV_SUPPRESED_SERVICE list[SAFE_ARRAY_SIZE(EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_SERVICES)] = {{0}};
#else
    NVRAM_AUTO_FAV_SVC_SUPPRESSION_LIST list = {0, {{0}}};
#endif
    SERVICE_REF invalid_ser_ref = {0};

    EPGE_ENTRY_DBG((" STORAGE_GetAutoFavServiceSuppressionList "));

    if (srvs == NULL)
    {
        EPGE_ERROR_DBG(("STORAGE_GetAutoFavServiceSuppressionList: NULL Input Parameter"));
        EPGE_EXIT_DBG(("STORAGE_GetAutoFavServiceSuppressionList: status [%d] ", status));
        return status;
    }

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    status =  STORAGE_API_GetAutoFavServiceSuppressionList(list);
#else
    status =  STORAGE_API_GetAutoFavServiceSuppressionList(&list);
#endif

    EPGE_DBG((" STORAGE_API_GetAutoFavServiceSuppressionList() returned status [%d]", status));

    if (status == OK)
    {
        for (svc_index = 0; svc_index < EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_SERVICES; svc_index++)
        {
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
            if (IS_EQUAL_SVC_REF(list[svc_index], &invalid_ser_ref))
#else
            if( IS_EQUAL_SVC_REF(list.svc_list[svc_index], &invalid_ser_ref))
#endif
            {
                break;
            }
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT

            srvs->svc_list[svc_index].service_id = list[svc_index].service_id;
            srvs->svc_list[svc_index].transport_stream_id = list[svc_index].transport_stream_id;
            srvs->svc_list[svc_index].original_network_id = list[svc_index].original_network_id;
#else
            srvs->svc_list[svc_index] = list.svc_list[svc_index];
#endif
        }
        srvs->size = svc_index;
    }
    else
    {
        srvs->size= 0;
    }

    EPGE_EXIT_DBG((" STORAGE_GetAutoFavServiceSuppressionList: status [%d]", status));
    return status;
}

STATUS STORAGE_SetAutoFavServiceSuppressionList(_in_ AUTO_FAVOURITE_SUPPRESSED_SERVICES *srvs)
{
    STATUS status = ERROR;
    USHORT svc_index = 0;
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_AUTO_FAV_SUPPRESED_SERVICE list [SAFE_ARRAY_SIZE(EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_SERVICES)] = {{0}};
#else
    NVRAM_AUTO_FAV_SVC_SUPPRESSION_LIST  list = {0, {{0}}};
#endif
    SERVICE_REF invalid_ser_ref = {0};

    EPGE_ENTRY_DBG(("STORAGE_SetAutoFavServiceSuppressionList "));
    if (srvs == NULL)
    {
        EPGE_ERROR_DBG(("STORAGE_SetAutoFavServiceSuppressionList: NULL Input Parameter"));
        EPGE_EXIT_DBG(("STORAGE_SetAutoFavServiceSuppressionList: status [%d] ", status));
        return status;
    }

    if (srvs->size > EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_SERVICES)
    {
        srvs->size = EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_SERVICES;
    }

    EPGE_DBG(("STORAGE_SetAutoFavServiceSuppressionList: "
        "autofav_suppressed_svcs->size [%d] ", srvs->size));

    for(svc_index = 0; svc_index < srvs->size; svc_index++)
    {
        EPGE_DBG(("Suppressed Service %d: Svc_ref [%d, %d, %d] ",svc_index,
        srvs->svc_list[svc_index].service_id,
        srvs->svc_list[svc_index].transport_stream_id,
        srvs->svc_list[svc_index].original_network_id));

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
        list[svc_index].service_id = srvs->svc_list[svc_index].service_id;
        list[svc_index].transport_stream_id = srvs->svc_list[svc_index].transport_stream_id;
        list[svc_index].original_network_id = srvs->svc_list[svc_index].original_network_id;
#else
        list.svc_list[svc_index] = srvs->svc_list[svc_index];
#endif
    }

    for(; svc_index < EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_SERVICES; svc_index++)
    {
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
        list[svc_index].service_id = invalid_ser_ref.service_id;
        list[svc_index].transport_stream_id = invalid_ser_ref.transport_stream_id;
        list[svc_index].original_network_id = invalid_ser_ref.original_network_id;
#else
        list.svc_list[svc_index] = invalid_ser_ref;
#endif
    }

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    status =  STORAGE_API_PutAutoFavServiceSuppressionList(list);
#else
    status =  STORAGE_API_PutAutoFavServiceSuppressionList(&list);
#endif

    EPGE_DBG(("STORAGE_SetAutoFavServiceSuppressionList: "
        " STORAGE_API_PutAutoFavServiceSuppressionList() returned status [%d]",status));

    EPGE_EXIT_DBG(("STORAGE_SetAutoFavServiceSuppressionList: status [%d] ", status));

    return status;
}

STATUS STORAGE_GetAutoFavGenreSuppressionList(_out_ AUTO_FAVOURITE_SUPPRESSED_GENRES *genres)
{
    STATUS status = ERROR;
    USHORT genre_index = 0;
    NVRAM_AUTO_FAV_GENRE_SUPPRESSION_LIST list = {0, 0, {0}};

    EPGE_ENTRY_DBG((" STORAGE_GetAutoFavGenreSuppressionList "));

    if (genres == NULL)
    {
        EPGE_ERROR_DBG(("STORAGE_GetAutoFavGenreSuppressionList: NULL Input Parameter"));
        EPGE_EXIT_DBG(("STORAGE_GetAutoFavGenreSuppressionList: status [%d]", status));
        return status;
    }

    status =  STORAGE_API_GetAutoFavGenreSuppressionList(&list);

    if (status == OK)
    {
        for (genre_index = 0; genre_index < list.suppressed_genre_count; genre_index++)
        {
            genres->genre_list[genre_index] = list.genre_list[genre_index];
        }
        genres->size = list.suppressed_genre_count;
    }

    EPGE_EXIT_DBG((" STORAGE_GetAutoFavGenreSuppressionList: status [%d]", status));
    return status;
}

STATUS STORAGE_SetAutoFavGenreSuppressionList(_in_ AUTO_FAVOURITE_SUPPRESSED_GENRES *genres)
{
    STATUS status = ERROR;
    USHORT genre_index = 0;
    NVRAM_AUTO_FAV_GENRE_SUPPRESSION_LIST list = {0, 0, {0}};

    EPGE_ENTRY_DBG(("STORAGE_SetAutoFavGenreSuppressionList "));

    if (genres == NULL)
    {
        EPGE_ERROR_DBG(("STORAGE_SetAutoFavGenreSuppressionList: NULL Input Parameter"));
        EPGE_EXIT_DBG(("STORAGE_SetAutoFavGenreSuppressionList: status [%d]", status));
        return status;
    }

    if (genres->size > EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_GENRES)
    {
        genres->size = EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_GENRES;
    }

    EPGE_DBG(("autofav_suppressed_genres->size [%d] ", genres->size));

    list.suppressed_genre_count = genres->size;
    for (genre_index = 0; genre_index < genres->size; genre_index++)
    {
        EPGE_DBG(("Suppressed Genre %d: [%d] ",genre_index, genres->genre_list[genre_index]));
        list.genre_list[genre_index] = genres->genre_list[genre_index];
    }

    status =  STORAGE_API_PutAutoFavGenreSuppressionList(&list);

    EPGE_EXIT_DBG(("STORAGE_SetAutoFavGenreSuppressionList: status [%d] ", status));
    return status;
}
#endif /* FEATURE_AUTO_FAVOURITES */

STATUS STORAGE_GetRegionInfo(_out_ NVRAM_REGION_INFO *region_info)
{
    return  STORAGE_API_GetRegionInfo(region_info);
}

STATUS STORAGE_PutRegionInfo(_in_ NVRAM_REGION_INFO *region_info)
{
    return  STORAGE_API_PutRegionInfo(region_info);
}


USER_PROFILE_INFO* STORAGE_GetUserProfileInfo()
{
    return (&f_user_profile_info);
}

STATUS STORAGE_SetStartupService(_in_ void *payload)
{
    STATUS status = ERROR;
    STARTUP_SERVICE_PAYLOAD startup_service_payload = {0};
    NVRAM_STARTUP_SERVICE nv_startup_srv = {0};
    STORAGE_STARTUP_SERVICE_EX startup_srv_ex = {0};
    LOCATOR  serv_loc = {0};
    SERVICE_REF default_service = {0};
    ParseStartUpServicePayload(&startup_service_payload, (UBYTE *)payload);


    EPGE_DBG(("STORAGE_SetStartupService new channel num = [%d]",
        startup_service_payload.pseudo_channel_num));
    /* Update the is_updated_via_emm flag when EMM sets the start up
     * channel number to 0xFFFF. Added for Bharti requirement.
     */
    if (TRUE == CLIENT_IsStartupServStoredAsTriplet())
    {
        status = DVBSIM_GetServiceLocatorFromActualChannelNumber(startup_service_payload.pseudo_channel_num ,&serv_loc,FALSE);
        if (status == OK)
     {
            default_service.service_id = serv_loc.loc.srv_ref.service_id;
            default_service.transport_stream_id = serv_loc.loc.srv_ref.transport_stream_id;
            default_service.original_network_id = serv_loc.loc.srv_ref.original_network_id;
            status = STORAGE_API_PutStartUpServiceRef(& default_service);
            EPGE_DBG(("STORAGE_SetStartupService:  STORAGE_API_PutStartUpServiceRef: status = %d", status));
        }
    }
    else
    {
        status =  STORAGE_API_GetStartUpService(&nv_startup_srv);
        EPGE_DBG(("STORAGE_SetStartupService:  STORAGE_API_GetStartUpService: status = %d", status));

        EPGE_DBG(("STORAGE_SetStartupService: persisted channel num = [%d]",
               nv_startup_srv.pseudo_channel_num));
        if ((status == OK) && (startup_service_payload.pseudo_channel_num == 0xFFFF))
        {
            if ((OK == STORAGE_API_GetStartUpServiceEx(&startup_srv_ex)) &&
                (FALSE == startup_srv_ex.is_updated_via_emm))
            {
                startup_srv_ex.is_updated_via_emm = TRUE;
                status = STORAGE_API_PutStartUpServiceEx(&startup_srv_ex);
                EPGE_DBG(("STORAGE_SetStartupService: STORAGE_API_PutStartUpServiceEx: status = %d", status));
            }
        }

        if ((status == OK) &&
            (nv_startup_srv.pseudo_channel_num != startup_service_payload.pseudo_channel_num))
        {
            nv_startup_srv.pseudo_channel_num = startup_service_payload.pseudo_channel_num;
            status =  STORAGE_API_PutStartUpService(&nv_startup_srv);
            EPGE_DBG(("STORAGE_SetStartupService:  STORAGE_API_PutStartUpService: status = %d", status));
        }
        else
        {
            EPGE_DBG(("STORAGE_SetStartupService: Didn't persist startup service"));
        }
    }
    return status;
}

STATUS STORAGE_SetStartupServiceOverride(_in_ void *payload)
{
    STATUS status = ERROR;
    STARTUP_SERVICE_OVERRIDE_PAYLOAD startup_service_override_payload = {0};
    ParseStartUpServiceOverridePayload(&startup_service_override_payload, (UBYTE *)payload);
    EPGE_DBG(("STORAGE_SetStartupServiceOverride is_startup_serv_ref_enabled = [%d]",
        startup_service_override_payload.is_startup_serv_ref_enabled));
    status = STORAGE_API_PutStartUpServRefEnableStatus(startup_service_override_payload.is_startup_serv_ref_enabled);
    EPGE_DBG(("STORAGE_SetStartupServiceOverride:  STORAGE_API_PutStartUpServRefEnableStatus: status = %d", status));
    return status;
}
STATUS STORAGE_GetSubscriptionExpirationInfo(_out_ NVRAM_SUBSCRIPTION_EXPIRATION_INFO *expiration_info)
{
    return  STORAGE_API_GetSubscriptionExpirationInfo(expiration_info);
}

STATUS STORAGE_PutSubscriptionExpirationInfo(_in_ NVRAM_SUBSCRIPTION_EXPIRATION_INFO *expiration_info)
{
    return  STORAGE_API_PutSubscriptionExpirationInfo(expiration_info);
}

#ifdef FEATURE_ACCOUNT_BALANCE
#if EPGE_NV_ENABLE_ACCOUNT_BALANCE_EX
STATUS STORAGE_GetAccountBalanceInfoEx(_out_ STORAGE_ACCOUNT_BALANCE_INFO_EX *balance_info)
{
    /*
    The nvram macro can be define as zero but SAFE_ARRAY_SIZE
    will declare the array of size 1 byte. memcmp of the structure
    will return invalid information if memset to 0xff(default nvram value)
    is not done.
    */
    memset(balance_info,0xff,sizeof(STORAGE_ACCOUNT_BALANCE_INFO_EX));
    return  STORAGE_API_GetAccountBalanceInfoEx(balance_info);
}
STATUS STORAGE_PutAccountBalanceInfoEx(_in_ STORAGE_ACCOUNT_BALANCE_INFO_EX *balance_info)
{
    return  STORAGE_API_PutAccountBalanceInfoEx(balance_info);
}
#endif /*EPGE_NV_ENABLE_ACCOUNT_BALANCE_EX*/
STATUS STORAGE_GetAccountBalanceInfo(_out_ NVRAM_ACCOUNT_BALANCE_INFO *balance_info)
{
    return  STORAGE_API_GetAccountBalanceInfo(balance_info);
}

STATUS STORAGE_PutAccountBalanceInfo(_in_ NVRAM_ACCOUNT_BALANCE_INFO *balance_info)
{
    return  STORAGE_API_PutAccountBalanceInfo(balance_info);
}

#endif /* FEATURE_ACCOUNT_BALANCE */

STATUS STORAGE_GetLowBalanceInfo(_out_ NVRAM_LOW_BALANCE_INFO *low_balance_info)
{
    return STORAGE_API_GetLowBalanceInfo(low_balance_info);
}

STATUS STORAGE_PutLowBalanceInfo(_in_ NVRAM_LOW_BALANCE_INFO *low_balance_info)
{
    return  STORAGE_API_PutLowBalanceInfo(low_balance_info);
}

STATUS STORAGE_GetPrepaidServiceExpirationInfo(_out_ NVRAM_PREPAID_SERVICE_EXPIRATION *expiration_info)
{
    return  STORAGE_API_GetPrepaidServiceExpirationInfo(expiration_info);
}

STATUS STORAGE_PutPrepaidServiceExpirationInfo(_in_ NVRAM_PREPAID_SERVICE_EXPIRATION *expiration_info)
{
    return  STORAGE_API_PutPrepaidServiceExpirationInfo(expiration_info);
}

STATUS STORAGE_GetGirgitEMM(_out_ NVRAM_GIRGIT_EMM *girgit_emm, _in_ USHORT nv_idx)
{
    return  STORAGE_API_GetGirgitEMM(girgit_emm, nv_idx);
}

STATUS STORAGE_PutGirgitEMM(_in_ NVRAM_GIRGIT_EMM *girgit_emm, _in_ USHORT nv_idx)
{
    return  STORAGE_API_PutGirgitEMM(girgit_emm, nv_idx);
}

STATUS STORAGE_GetProfileServiceList(_out_ NVRAM_PROFILE_SERVICE_LIST *profile_service_list,
    _in_ USHORT nvram_index)
{
    return  STORAGE_API_GetProfileServiceList(profile_service_list, nvram_index);
}

STATUS STORAGE_PutProfileServiceList(_in_ NVRAM_PROFILE_SERVICE_LIST *profile_service_list,
    _in_ USHORT nvram_index)
{
    return  STORAGE_API_PutProfileServiceList(profile_service_list, nvram_index);
}

STATUS STORAGE_GetWifiInformation(_out_ NVRAM_WIFI_INFO *wifi_info, _in_ USHORT nv_idx)
{
    return  STORAGE_API_GetWifiInformation(wifi_info,nv_idx);
}

STATUS STORAGE_PutWifiInformation(_in_ NVRAM_WIFI_INFO *wifi_info, _in_ USHORT nv_idx)
{
    return  STORAGE_API_PutWifiInformation(wifi_info,nv_idx);
}

#ifdef FEATURE_GLOBAL_SEARCH
STATUS STORAGE_GetSearchHistory(_out_ NVRAM_SEARCH_HISTORY* search_history, _in_ USHORT nv_idx)
{
    return  STORAGE_API_GetSearchHistory(search_history, nv_idx);
}

STATUS STORAGE_PutSearchHistory(_in_ NVRAM_SEARCH_HISTORY* search_history, _in_ USHORT nv_idx)
{
    return  STORAGE_API_PutSearchHistory(search_history, nv_idx);
}
#endif

STATUS STORAGE_GetPPVConfiguration(_out_ STORAGE_PPV_CONFIGURATION *ppv_config)
{
    return  STORAGE_API_GetPPVConfiguration(ppv_config);
}

STATUS STORAGE_PutPPVConfiguration(_in_ STORAGE_PPV_CONFIGURATION *ppv_config)
{
    return  STORAGE_API_SetPPVConfiguration(ppv_config);
}

STATUS STORAGE_GetWishList(_out_ NVRAM_WISH_LIST_ITEM *wish_list_item)
{
    STATUS status = ERROR;

    if (wish_list_item == NULL)
    {
        EPGE_ERROR_DBG(("STORAGE_GetWishList: NULL Input Parameter"));
        EPGE_EXIT_DBG(("STORAGE_GetWishList: status [%d]", status));
        return status;
    }

    status = STORAGE_API_GetWishList(wish_list_item);
    EPGE_DBG(("STORAGE_API_GetWishList() returned status [%d]", status));

    return status;
}

STATUS STORAGE_PutWishList(_in_ NVRAM_WISH_LIST_ITEM *wish_list_item)
{
    STATUS status = ERROR;

    if (wish_list_item == NULL)
    {
        EPGE_ERROR_DBG(("STORAGE_PutWishList: NULL Input Parameter"));
        EPGE_EXIT_DBG(("STORAGE_PutWishList: status [%d]", status));
        return status;
    }

    status = STORAGE_API_PutWishList(wish_list_item);
    EPGE_DBG(("STORAGE_API_PutWishList() returned status [%d]", status));

    return status;
}

/* Resets the saved "Cumulative Spending Balance" from the CASM Reset will fail
if currency table is not acquired  */
STATUS ENGAPIStorageResetCSB(void)
{
    STATUS status = ERROR;
    SPENDING_LIMIT spending_limit = {{0}};
    UBYTE *magic_pin = NULL;
    UBYTE pin_len = 0;

    status = CLIENT_GetMagicPINCode(&magic_pin, &pin_len);
    EPGE_DBG(("ENGAPIStorageResetCSB CLIENT_GetMagicPINCode status %d",status));

    if (status == OK)
    {
        /*When ever a CSL is set with APICaUserGetCumulativeSpendingLimit(), CSB will be
        reset by verifier. So for resetting EPGE need to get the current CSL and set it again*/

        status = STORAGE_GetSpendingLimit(&spending_limit, CUMULATIVE,magic_pin,pin_len);
        if (status == OK)
        {
            status = STORAGE_SetSpendingLimit(&spending_limit, CUMULATIVE,magic_pin,pin_len);
        }
    }

    EPGE_DBG(("ENGAPIStorageResetCSB: status: %d ", status));

    return status;
}


STATUS STORAGE_PutWishListItem(_in_ NVRAM_WISH_LIST_ITEM* wish_list_item, _in_ USHORT nv_idx)
{
    STATUS status = ERROR;

    if (NULL != wish_list_item)
    {
        status = STORAGE_API_PutWishListItem(wish_list_item, nv_idx);
    }
    else
    {
        EPGE_ERROR_DBG(("STORAGE_PutWishListItem: NULL Input Parameter"));
    }
    EPGE_DBG(("STORAGE_PutWishListItem : status [0x%x]", status));
    return status;
}

/* Changes the the current mute state */
STATUS STORAGE_VolumeMute(void)
{
    BOOLEAN muted = FALSE;

    ENGAPISystemGetMuteState(&muted);
    if (muted == FALSE)
    {
        muted = TRUE;
    }
    else
    {
        muted = FALSE;
    }
    ENGAPISystemSetMuteState(muted, FALSE);
    ENGAPISystemStoreAudioMuteStatus();
    EPGE_DBG(("STORAGE_VolumeMute: muted = [%d]",muted));
    return (OK);
}

/*Increases/decreases the volume level based on the current audio
  step defined in client.h and key state passed*/
STATUS STORAGE_VolumeChange(_in_ APP_KEY_STATE  key_state)
{
    BOOLEAN muted;
    BYTE   left =0;
    BYTE right = 0;
    BOOLEAN balance;
    BYTE min_level=0;
    BYTE max_level = 0;
    UBYTE total_step = 0;
    UBYTE step_level = 0;
    BOOLEAN is_step_count_defined = FALSE;

    EPGE_ENTRY_DBG(("STORAGE_VolumeChange"));

    APIGetVolume(&left, &right);
    APIEnquireAudioLimits(&min_level, &max_level, &balance);
    total_step = CLIENT_GetAudioStepCount(&is_step_count_defined);

    if (is_step_count_defined == TRUE && total_step > 0)
    {
       EPGE_DBG(("STORAGE_VolumeChange: total_step = %d ", total_step));
       right = GetNextStepVolumeLevel(right, min_level, max_level, total_step, key_state);
       EPGE_DBG(("STORAGE_VolumeChange: right volume level to set = %d ",right));
       if (balance)
       {
           left = GetNextStepVolumeLevel(left, min_level, max_level, total_step, key_state);
       }
       else
       {
           left = right;
       }
    }
    else
    {
       /*step count is not defined in client.h*/
       EPGE_DBG(("STORAGE_VolumeChange: CLIENT_AUDIO_STEP_COUNT is not defined \
                 in client.h, it is recommended to define this macro."));
       step_level = total_step;
       EPGE_DBG(("STORAGE_VolumeChange: step_level = %d", step_level));

        if (key_state == APP_KEY_UP)
        {
            left = MIN((left + step_level), max_level);
            right = MIN((right + step_level), max_level);
        }
        else
        {
            left = MAX((left - step_level), min_level);
            right = MAX((right - step_level), min_level);
        }
    }
    EPGE_DBG(("STORAGE_VolumeChange: left volume level to set = %d ", left));

    ENGAPISystemGetMuteState(&muted);
    if (muted)
    {
        ENGAPISystemSetMuteState(FALSE, FALSE);
        ENGAPISystemStoreAudioMuteStatus();
    }
    SetAudioVolumeToCore(left, right);

    EPGE_EXIT_DBG(("STORAGE_VolumeChange"));
    return (OK);
}

STATUS STORAGE_GetVolumeInPercentage(_in_ UBYTE volume_in_db, _out_ UBYTE *percentage_level)
{
    STATUS status = ERROR;
    BYTE min_level = 0;
    BYTE max_level = 0;
    BOOLEAN balance = 0;

    if (NULL != percentage_level)
    {
        status = APIEnquireAudioLimits(&min_level, &max_level, &balance);

        if (OK == status)
        {
            ConvertAudioValueToAudioPercentage(
                volume_in_db, volume_in_db, min_level, max_level, (BYTE *)percentage_level);
        }
    }

    return status;
}

/*  Saves "sound volume percentage" in the Core.        */
STATUS STORAGE_SetSoundEffectVolumePercentage(_in_ BYTE volume_percentage)
{
    STATUS status = ERROR;
    NVRAM_SYSTEM_SETTINGS nvram_system_settings = {0};

    status = STORAGE_API_GetSystemSettings(&nvram_system_settings);

    if (status == OK)
    {
        nvram_system_settings.volume_level = volume_percentage;

        status = STORAGE_API_PutSystemSettings(&nvram_system_settings);

    /* ULive00290940 Left level MSB bit need to update to indicate volume to
       percentage change logic has been executed */
        status |= APISetDefaultVolume ((volume_percentage|0x80),volume_percentage);
    }

    EPGE_DBG(("audio percentage STORAGE_SetSoundEffectVolumePercentage=%d ",status));

    return status;
}

/*  Gets the saved "Spending Limit" from the CASM,     */
STATUS STORAGE_GetSpendingLimit(_out_ SPENDING_LIMIT *spending_limit,_in_ UBYTE spending_limit_type,
                                            _in_ UBYTE *magic_pin, _in_ UBYTE pin_len)
{
    CA_DATA         spendingLimit   = {0};
    GCA_STATUS  gca_status  = GCA_NOT_SUPPORTED;
    STATUS      status      = ERROR;

    UBYTE       buffer[EPGE_MAX_PRICE_STRING_LENGTH] =  {0};

    spendingLimit.buffer = buffer;
    spendingLimit.buffer_length = EPGE_MAX_PRICE_STRING_LENGTH;

    if (spending_limit_type == INDIVIDUAL)
    {
        gca_status = APICaUserGetIndividualSpendingLimit(CA_SUPER_USER_ID, &spendingLimit);
    }
    else if (spending_limit_type == CUMULATIVE)
    {
        gca_status = APICaUserGetCumulativeSpendingLimit(CA_SUPER_USER_ID, &spendingLimit,magic_pin, pin_len);
    }

    if (gca_status == GCA_OK)
    {
    /* TODO_Ramaraj :: check the APICaUserGetIndividualSpendingLimit,
    * whether it will return the currency type in first place of the buffer
        */
    /*CQ#170453 fixed by saravanaa*/
        memcpy((UBYTE*)(spending_limit->spendingLimitstring), (const UBYTE*)buffer,
            (size_t)spendingLimit.buffer_length);
        CalculateMantissaExponentFromString(&buffer[0], &(spending_limit->spendingLimitMantissa),
            &(spending_limit->spendingLimitExponent));
        status = OK;
    }
    return status;
}

/*  Saves "Spending Limit" in the CASM. */
STATUS STORAGE_SetSpendingLimit(_in_ SPENDING_LIMIT *spending_limit,_in_ UBYTE spending_limit_type,
                                            _in_ UBYTE *magic_pin, _in_ UBYTE pin_len)
{
    GCA_STATUS  gca_status  = GCA_NOT_SUPPORTED;
    STATUS      status      = ERROR;
    CA_PRICE    spendingLimit   = {0};

    spendingLimit.mantissa = spending_limit->spendingLimitMantissa;
    spendingLimit.exponent = spending_limit->spendingLimitExponent;

    if (spending_limit_type == INDIVIDUAL)
    {
        gca_status = APICaUserSetIndividualSpendingLimit(CA_SUPER_USER_ID, &spendingLimit);
    }
    else if (spending_limit_type == CUMULATIVE)
    {
        gca_status = APICaUserSetCumulativeSpendingLimit(CA_SUPER_USER_ID, &spendingLimit,magic_pin, pin_len);
    }

    if (gca_status == GCA_OK)
    {
        status = OK;
    }
    else
    {
        EPGE_ERROR_DBG((" STORAGE_SetSpendingLimit ::: APICaUserSetIndividualSpendingLimit Failed"));
        status = ERROR;
    }
    return status;
}

/*  Gets the audio volume level in percentage from Core NVRAM */
STATUS STORAGE_GetDefaultAudioVolume(_out_ USHORT* percentage_level)
{
    STATUS  status      = ERROR;
    NVRAM_SYSTEM_SETTINGS nvram_system_settings = {0};

    status = STORAGE_API_GetSystemSettings(&nvram_system_settings);

    *percentage_level = (status == OK) ? nvram_system_settings.volume_level : 0;

    return status;
}

/* Sets the audio output level in Core NVRAM */
STATUS STORAGE_SetDefaultAudioVolume(_in_ USHORT value)
{
    STATUS  status      = ERROR;
    BOOLEAN mutestatus  = FALSE;

    if (value <= 100)
    {
        ENGAPISystemGetMuteState(&mutestatus);
        /*If muted, unmute it before changing the volume*/
        if (mutestatus == TRUE)
        {
            ENGAPISystemSetMuteState(FALSE, FALSE);
        }
        STORAGE_SetSoundEffectVolumePercentage((BYTE )value);
    }
    return status;
}


/*  Gets the saved "Parental rating" from the CASM  */
STATUS STORAGE_GetParentalRating(_in_ UBYTE user_id, _out_ UBYTE *param_value)
{
    STATUS      status      = ERROR;
    UBYTE       max_rating  = CLIENT_GetMaxParentalRatingValue();
    GCA_STATUS  gca_status  = GCA_NOT_SUPPORTED;
    STORAGE_PARENTAL_SETTINGS parental_settings = {0};

    if (CLIENT_AreUserRestrictionsManagedByMW() == TRUE)
    {
        status =  STORAGE_API_GetParentalSettings(&parental_settings);
        if (status == OK)
        {
            *param_value = parental_settings.parental_rating;
        }
    }
    else
    {
    gca_status = APICaUserGetParentalRating(user_id, param_value);
    }

    if (*param_value > max_rating)
    {
        *param_value = max_rating;
    }

    if (gca_status == GCA_OK)
    {
        status = OK;
    }

    EPGE_DBG(("STORAGE_GetParentalRating param_value = %d status %d ", *param_value,status));
    return status;
}

/*  Saves "Parental rating" in the CASM.    */
STATUS STORAGE_SetParentalRating(_in_ UBYTE user_id, _in_ UBYTE param_value)
{
    GCA_STATUS  gca_status  = GCA_OK;
    STATUS status = OK;
    STORAGE_PARENTAL_SETTINGS parental_settings = {0};

#ifdef FEATURE_AMS
    STATUS          ams_status  = ERROR;
    AMS_DATA_BUCKET data        = {{0}};

    APICaUserGetParentalRating(user_id, &(data.data_set.setting_data_change.old_data.value));
#endif

    if (CLIENT_AreUserRestrictionsManagedByMW() == TRUE)
    {
       status =  STORAGE_API_GetParentalSettings(&parental_settings);
        if (status == OK)
        {
             parental_settings.parental_rating = param_value;
             if (OK == STORAGE_API_PutParentalSettings(&parental_settings))
              gca_status = GCA_OK;
        }
    }
    else
    {
        gca_status = APICaUserSetParentalRating(user_id, param_value);
    }

    if (gca_status == GCA_OK)
    {
        status = OK;
#ifdef FEATURE_AMS
        if (gca_status == GCA_OK)
        {
            data.ams_log_info.data_type = AMS_DATA_TYPE_PARENTAL_RATING;
            data.ams_log_info.action_id = AMS_ACTION_ID_CHANGED;
            data.data_set.setting_data_change.new_data.value = param_value;
            data.data_set.setting_data_change.extra_data = &user_id;

            ams_status = AMSDATA_MakePayloadAndLog(&data);
            EPGE_DBG(("STORAGE_SetParentalRating: AMSDATA_MakePayloadAndLog:status[%d]",
                ams_status));
        }
#endif
    }
    return status;
}

#ifdef FEATURE_HDSUPPORT

STATUS STORAGE_GetActiveVideoOutputPorts(_out_ NVRAM_ACTIVE_VIDEO_OUTPUT_PORT *video_output_port)
{
    return STORAGE_API_GetActiveVideoOutputPorts(video_output_port);
}

STATUS STORAGE_SetPortProperties(void)
{
    STATUS status = ERROR;
    NVRAM_HD_SETTINGS nvram_hd_settings = {0};
    PERSISTENT_HD_PORT hd_port = {{0}};

    status = STORAGE_API_GetHDSettings(&nvram_hd_settings);
    if (OK == status)
    {
        FillHDPortFromNVHDsettings(&hd_port, &nvram_hd_settings);
        STORAGE_SetHDValuesToCore(&hd_port);
        status = SetSDValuesToCore();
    }
    EPGE_DBG(("STORAGE_SetPortProperties: status = %d",status));

    return status;
}

STATUS STORAGE_SetHDValuesToCore(PERSISTENT_HD_PORT *persistent_hd_port)
{
    STATUS status       = ERROR ;
    UBYTE portmask      = 0 ;
    USHORT port_list    = 0;

   status = APIGetAVOutputPorts(&port_list);

    for (portmask = DVI_PORT_BITMASK; portmask <= YPrPb_PORT_BITMASK; portmask <<= 1)
    {
        if ((port_list & portmask) != 0x00)
        {
            switch (portmask)
            {
            case DVI_PORT_BITMASK:

                persistent_hd_port->port_type = DVI_AV_PORT;
                status |=  HIDEF_SetHDPortPropertiesWithCore(persistent_hd_port);
                break;
            case HDMI_PORT_BITMASK:

                persistent_hd_port->port_type = HDMI_AV_PORT;
                status |=  HIDEF_SetHDPortPropertiesWithCore(persistent_hd_port);
                break;
            case RGBHV_PORT_BITMASK:

                persistent_hd_port->port_type = RGBHV_AV_PORT;
                status |=  HIDEF_SetHDPortPropertiesWithCore(persistent_hd_port);
                break;
            case YPrPb_PORT_BITMASK:

                persistent_hd_port->port_type = YPrPb_AV_PORT;
                status |=  HIDEF_SetHDPortPropertiesWithCore(persistent_hd_port);
                break;
            default:
                EPGE_ERROR_DBG((" Invalid Port Type"));
                break ;
            }
        }
    }
    EPGE_DBG((" STORAGE_SetHDValuesToCore status = %d ",status));
    return status;
}
#endif /* FEATURE_HDSUPPORT */


/*Sets the active UserBandInfo */
STATUS STORAGE_SetSatCRUserBandInfo( UBYTE tuner_device_id,
                    USERBAND_CONFIG* userband_config, _in_ USHORT satcr_idx)
{
    STATUS  status = ERROR;
    SATCR_USERBAND_INFO satcr_info = {0};
    USHORT network_id = INVALID_NETWORK_ID;
#ifdef FEATURE_DUAL_SATCR
    CLIENT_NETWORK_INFO info = {{0}};
    NVRAM_SATCR_CONFIG config = {0};
#endif
    EPGE_DBG(("STORAGE_SetSatCRUserBandInfo: satcr_idx = %u\n",satcr_idx));

    if (userband_config != NULL)
    {
#ifdef FEATURE_DUAL_SATCR
        if( OK == STORAGE_API_GetSATCRConfig(&config, satcr_idx))
        {
            EPGE_DBG(("STORAGE_SetSatCRUserBandInfo: config->network_id = %u\n",config.client_network_index));

            if(OK == CLIENT_GetClientNetworkInfoByIndex(config.client_network_index, &info))
            {
                network_id = info.network_id;
                if( TRUE == ONSIM_IsHomeSatelliteNetwork(info.network_id))
                {
                    /*Home network id is required in case of dualsatcr for FDCA UB update*/
                    network_id = CLIENT_GetPrimaryBroadcasterNetworkId();
                    EPGE_DBG(("STORAGE_SetSatCRUserBandInfo: HOME Network: network_id = %u",network_id));
                }
            }
            EPGE_DBG(("STORAGE_SetSatCRUserBandInfo: network_id = %u\n",network_id));
        }
#endif
        satcr_info.user_band_freq = (userband_config->frequency) * 1000;
        satcr_info.tuner_device_id = tuner_device_id;
        satcr_info.user_band = (USHORT)userband_config->userbandnumber;
        satcr_info.satcr_no = satcr_idx;

        EPGE_DBG(("STORAGE_SetSatCRUserBandInfo: satcr_info.user_band_freq = %lu",satcr_info.user_band_freq));
        EPGE_DBG(("STORAGE_SetSatCRUserBandInfo: satcr_info.tuner_device_id = %u",satcr_info.tuner_device_id));
        EPGE_DBG(("STORAGE_SetSatCRUserBandInfo: satcr_info.user_band = %u",satcr_info.user_band));
        EPGE_DBG(("STORAGE_SetSatCRUserBandInfo: satcr_info.satcr_no = %u",satcr_info.satcr_no));

        status = APISetSatCRUserBandInfoEx(&satcr_info, network_id);
        EPGE_DBG(("STORAGE_SetSatCRUserBandInfo: APISetSatCRUserBandInfoEx:status = %u",status));
    }
    EPGE_DBG((" STORAGE_SetSatCRUserBandInfo status = %d", status));

    return status;
}


STATUS STORAGE_SetLNBConfigEx(_in_ USHORT lnb_index, _in_ LNB_CONFIG *lnb,
    _in_ USHORT orbital_position,_in_ UBYTE west_east_flag,_in_ UBYTE diseqc_port_mapped,_in_ USHORT port_no)
{
    STATUS status = ERROR;
    status =  STORAGE_API_SetLNBConfigEx(lnb_index, lnb, orbital_position,
        west_east_flag, diseqc_port_mapped, port_no);

    EPGE_DBG((" STORAGE_SetLNBConfigEx status = %d ",status));
    return status ;
}
void STORAGE_CorruptionDateUpdateRequired(BOOLEAN flag)
{
    f_update_nvram_corruption_date = flag;
}

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
/* Update corruption date on new TDT or TOT notification if NVRAM is corrupted*/
void STORAGE_HandleTDTAndTOTNotification(void)
{
    STATUS status = ERROR;
    NDS_TIME ncurrent_time = {0};
    NVRAM_CORRUPTION_INFO corruption_info = {0};

    EPGE_ENTRY_DBG(("STORAGE_HandleTDTTOTNotification"));

    if ((EPGE_NV_NUM_DATA_CORRUPTION > 0) && (TRUE == f_update_nvram_corruption_date))
    {
        TIMEUTIL_GetUtcNdsCurrentTime(&ncurrent_time);
        status =  STORAGE_API_GetCorruptionInfo(&corruption_info);

        if (OK == status)
        {
            corruption_info.date = ncurrent_time.mjd;
            status =  STORAGE_API_PutCorruptionInfo(&corruption_info);
        }
        STORAGE_CorruptionDateUpdateRequired(FALSE);
    }

    EPGE_DBG(("STORAGE_HandleTDTTOTNotification: status = %d",status));
}
#endif

STATUS STORAGE_SetCUGGroupInfo(UBYTE *buffer)
{
    STATUS status = ERROR;
    NVRAM_CUG_EPG_INFO nv_cug_epg_info = {0};

    EPGE_ENTRY_DBG(("STORAGE_SetCUGGroupInfo"));

    /* Length check is added to avoid warning*/
    if ((NULL != buffer) && (0 < EPGE_NV_MAX_CUG_INFO_LENGTH))
    {
        if (OK ==  STORAGE_API_GetCUGGroupInfo(&nv_cug_epg_info))
        {
            memcpy(nv_cug_epg_info.cug_epg_info, buffer, EPGE_NV_MAX_CUG_INFO_LENGTH);
            status =  STORAGE_API_PutCUGGroupInfo(&nv_cug_epg_info);
        }
    }

    EPGE_DBG(("STORAGE_SetCUGGroupInfo status[%d]", status));
    EPGE_EXIT_DBG(("STORAGE_SetCUGGroupInfo"));
    return status;
}

STATUS STORAGE_GetNetworkConnectionPath(_out_ STORAGE_NETWORK_CONNECTION_PATH *nv_config, _in_ USHORT nv_idx)
{
    STATUS status = ERROR;

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    USHORT idx = 0;
    USHORT max_port = EPGE_NV_MAX_PORT;
    NVRAM_NETWORK_CONNECTION_PATH nv_path = {0};

    EPGE_DBG(("STORAGE_GetNetworkConnectionPath", "Entry"));

    if (nv_config != NULL)
    {
        status = STORAGE_API_GetNetworkConnectionPath(&nv_path, nv_idx);
        if(OK == status)
        {
            for(idx = 0; idx < max_port; idx++)
        {
                nv_config->port_info[idx].connection_type = nv_path.connection_type[idx];
            }
        }
    }

    EPGE_DBG(("STORAGE_GetNetworkConnectionPath status = %u",status));
    EPGE_DBG(("STORAGE_GetNetworkConnectionPath", "Exit"));
#endif

    return status;
}

STATUS STORAGE_SetNetworkConnectionPath(_in_ STORAGE_NETWORK_CONNECTION_PATH *nv_config, _in_ USHORT nv_idx)
{
    STATUS status = ERROR;

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    USHORT idx = 0;
    USHORT max_port = EPGE_NV_MAX_PORT;
    NVRAM_NETWORK_CONNECTION_PATH nv_path = {0};

    EPGE_DBG(("STORAGE_SetNetworkConnectionPath", "Entry"));

    if (nv_config != NULL)
    {
        status = STORAGE_API_GetNetworkConnectionPath(&nv_path, nv_idx);
        if(OK == status)
        {
            for(idx = 0; idx < max_port; idx++)
        {
                nv_path.connection_type[idx]= nv_config->port_info[idx].connection_type;
                status = STORAGE_API_SetNetworkConnectionPath(&nv_path, nv_idx);
        }
    }
    }
    EPGE_DBG(("STORAGE_SetNetworkConnectionPath status = %u",status));
     EPGE_DBG(("STORAGE_SetNetworkConnectionPath", "Exit"));
#endif

    return status;
}



STATUS STORAGE_GetFrontEndConfiguration( _in_out_ NVRAM_FRONTEND_CONFIGURATION *nv_config )
{
    STATUS status = ERROR;

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    FRONTEND_TYPE frontend_type = INVALID_FRONTEND ;
    USHORT frontend_config_type = EPGE_NV_FRONTEND_CONFIG_TYPE;
    USHORT count = 0;

    EPGE_ENTRY_DBG(("STORAGE_GetFrontEndConfiguration"));

    if (nv_config != NULL)
    {
        frontend_type = nv_config->frontend_type ;
        for(count = 0; count < frontend_config_type ; count++)
        {
            status = STORAGE_API_GetFrontEndConfiguration(count, nv_config);

            if ((status == OK) && (nv_config->frontend_type == frontend_type))
            {
                break ;
            }
            /*Reset the old data before reading the next structure*/
            memset (nv_config, 0, sizeof( nv_config ) );
            /*if the config for given front end type is not found, then error status needs to be set.*/
            status = ERROR ;
        }
    }
#endif
    EPGE_DBG(("STORAGE_GetFrontEndConfiguration: status = %d",status));

    EPGE_EXIT_DBG(("STORAGE_GetFrontEndConfiguration"));
    return status;
}

STATUS STORAGE_SetFrontEndConfiguration(_in_ NVRAM_FRONTEND_CONFIGURATION *nv_config)
{
    STATUS status = ERROR;

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_FRONTEND_CONFIGURATION nv_frontend_config = { 0 } ;
    USHORT frontend_config_type = EPGE_NV_FRONTEND_CONFIG_TYPE;
    USHORT count = 0;

    EPGE_ENTRY_DBG(("STORAGE_SetFrontEndConfiguration"));

    if (nv_config != NULL)
    {
        for(count = 0; count < frontend_config_type; count++)
        {
            status = STORAGE_API_GetFrontEndConfiguration(count, &nv_frontend_config);
            /*Find out the matching front end type structure and update it in NVRAM*/
            if ((status == OK) && (nv_config->frontend_type == nv_frontend_config.frontend_type))
            {
                status = STORAGE_API_SetFrontEndConfiguration(count, nv_config);
                break ;
            }
            /*if the config for given front end type is not found, then error status needs to be set.*/
            status = ERROR ;
        }
    }
#endif

#ifdef FEATURE_AMS
    if ((OK == status)&&(nv_config->num_active_tuners != nv_frontend_config.num_active_tuners ))
    {
        LogNumOfTunerSettingChange(AMS_ACTION_ID_CHANGED, nv_frontend_config.num_active_tuners, nv_config->num_active_tuners);
    }
#endif /*FEATURE_AMS*/

    EPGE_DBG(("STORAGE_SetFrontEndConfiguration: status = %d",status));
    EPGE_EXIT_DBG(("STORAGE_SetFrontEndConfiguration"));
    return status;

}

STATUS ENGAPIStorageGetPreferenceLanguage(_in_ LANG_TYPE langType, _in_ LANG_PREF lang_pref, _out_ ISO639* lang)
{
    return STORAGE_GetPreferenceLanguage(langType, lang_pref, lang);
}

STATUS ENGAPIStorageSetPreferenceLanguage(_in_ LANG_TYPE langType,
                                    _in_ LANG_PREF lang_pref, _out_ ISO639* lang)
{
    return STORAGE_SetPreferenceLanguage(langType, lang_pref, lang);
}

STATUS ENGAPIStorageGetAdultFilterSetting(_out_ STORAGE_ADULT_FILTER_SETTINGS *settings)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIStorageGetAdultFilterSetting"));

    if (settings != NULL)
    {
        status = STORAGE_API_GetAdultFilterSettings(settings);
    }
    EPGE_DBG(("ENGAPIStorageGetAdultFilterSetting status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetAdultFilterSetting"));
    return status;
}


STATUS ENGAPIStorageSetAdultFilterSetting(_in_ STORAGE_ADULT_FILTER_SETTINGS *settings)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIStorageSetAdultFilterSetting"));

    if (settings != NULL)
    {
        status = STORAGE_API_PutAdultFilterSettings(settings);
    }

    EPGE_DBG(("ENGAPIStorageSetAdultFilterSetting status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetAdultFilterSetting"));
    return status;
}

STATUS ENGAPIStorageGetSubtitlePreference(_out_ SUBTITLE_USER_PREF *subt_pref)
{
    STATUS status = ERROR;
    NVRAM_GENERAL_SETTINGS_EX general_settings = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageGetSubtitlePreference"));

    if (subt_pref != NULL)
    {
        status =  STORAGE_API_GetGeneralSettingsEx(&general_settings);
        if (status == OK)
        {
            *subt_pref = (SUBTITLE_USER_PREF)general_settings.subtitle_preference;
            EPGE_DBG(("ENGAPIStorageGetSubtitlePreference: *subt_pref[%d]", *subt_pref));
        }
    }
    EPGE_DBG(("ENGAPIStorageGetSubtitlePreference status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetSubtitlePreference"));
    return status;
}

STATUS ENGAPIStorageSetSubtitlePreference(_in_ SUBTITLE_USER_PREF subt_pref)
{
    STATUS status = ERROR;
    NVRAM_GENERAL_SETTINGS_EX general_settings = {0};
    XCONNECTION xconnection = XCONNECTION_INVALID;
    STREAM_TYPE stream_type = STREAM_TYPE_NONE;

    EPGE_ENTRY_DBG(("ENGAPIStorageSetSubtitlePreference"));
    EPGE_DBG(("ENGAPIStorageSetSubtitlePreference: subt_pref[%d]", subt_pref));

    status = ENGAPIStreamStateGetCurrentDecoderInfo (&xconnection, &stream_type);
    EPGE_DBG(("ENGAPIStorageSetSubtitlePreference: ENGAPIStreamStateGetCurrentDecoderInfo: status = %d xconnection = %d",
            status, xconnection));

    status = APISetSubtitleUserPref(subt_pref, xconnection);
    EPGE_DBG(("ENGAPIStorageSetSubtitlePreference: APISetSubtitleUserPref status[%d]", status));

    /*ULive01298656 : Not doing  any status validation for above core API as the subtitle preference
    will be updated irrespective of above status*/

    status =  STORAGE_API_GetGeneralSettingsEx(&general_settings);

    if (status == OK)
    {
        general_settings.subtitle_preference = subt_pref;
        status =  STORAGE_API_PutGeneralSettingsEx(&general_settings);
    }
    EPGE_DBG(("ENGAPIStorageSetSubtitlePreference: status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetSubtitlePreference"));
    return status;
}

STATUS ENGAPIStorageGetSubtitleTypePreference(_out_ SUBTITLE_TYPE_PREF *subt_type_pref)
{
    STATUS status = ERROR;
    NVRAM_GENERAL_SETTINGS_EX general_settings = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageGetSubtitleTypePreference"));

    if (subt_type_pref != NULL)
    {
        status =  STORAGE_API_GetGeneralSettingsEx(&general_settings);
        if (status == OK)
        {
            *subt_type_pref = (SUBTITLE_TYPE_PREF)general_settings.subtitle_type_preference;
        }
    }
    EPGE_DBG(("ENGAPIStorageGetSubtitleTypePreference status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetSubtitleTypePreference"));
    return status;
}

STATUS ENGAPIStorageSetSubtitleTypePreference(_in_ SUBTITLE_TYPE_PREF subt_type_pref)
{
    STATUS status = ERROR;
    NVRAM_GENERAL_SETTINGS_EX general_settings = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageSetSubtitleTypePreference"));

    status = APISetSubtitleTypePreference(subt_type_pref);
    EPGE_DBG(("ENGAPIStorageSetSubtitleTypePreference: APISetSubtitleTypePreference status[%d]", status));

    status |= STORAGE_API_GetGeneralSettingsEx(&general_settings);

    if (status == OK)
    {
        general_settings.subtitle_type_preference = subt_type_pref;
        status = STORAGE_API_PutGeneralSettingsEx(&general_settings);
    }
    EPGE_DBG(("ENGAPIStorageSetSubtitleTypePreference status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetSubtitleTypePreference"));
    return status;
}

STATUS ENGAPIStorageSetServerURL(_in_ STORAGE_SERVER_TYPE server_type, _in_ UBYTE *url)
{
    STATUS status = ERROR;
    NVRAM_SERVER_URL_INFO nv_url_info = {0};
    USHORT client_index = 0;

    EPGE_ENTRY_DBG(("ENGAPIStorageSetServerURL"));
    EPGE_DBG(("ENGAPIStorageSetServerURL url[%s]", url));
    if ((server_type < SERVER_TYPE_INVALID_SERVER) && (url != NULL) &&
        (0 < EPGE_MAX_SERVER_URL_LEN))
    {
        memcpy(nv_url_info.url, url, EPGE_MAX_SERVER_URL_LEN);
        status = STORAGE_GetServerURLClientIndex(server_type,&client_index);
        if (status == OK)
        {
            status = STORAGE_API_PutServerURL(&nv_url_info,client_index);
        }
    }

    EPGE_DBG(("ENGAPIStorageSetServerURL status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetServerURL"));
    return status;
}


STATUS ENGAPIStorageGetServerURL(_in_ STORAGE_SERVER_TYPE server_type, _out_ UBYTE * url)
{
    STATUS status = ERROR;
    NVRAM_SERVER_URL_INFO nv_url_info = {0};
    USHORT client_index = 0;
    USHORT url_len = EPGE_MAX_SERVER_URL_LEN;

    EPGE_ENTRY_DBG(("ENGAPIStorageGetServerURL"));
    if ((server_type < SERVER_TYPE_INVALID_SERVER) && (url != NULL))
    {
        status = STORAGE_GetServerURLClientIndex(server_type,&client_index);
        if (status == OK)
        {
            status = STORAGE_API_GetServerURL(&nv_url_info,client_index);
            if (status == OK)
            {
                memcpy(url,nv_url_info.url,url_len);
                EPGE_DBG(("ENGAPIStorageGetServerURL url[%s]", url));
            }
        }
    }

    EPGE_DBG(("ENGAPIStorageGetServerURL status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetServerURL"));
    return status;

}

#ifdef FEATURE_GENERIC_QR_CODE_SUPPORT
STATUS ENGAPIStorageSetQrcodeURL(_in_ UBYTE *url)
{
    STATUS status = ERROR;
    NVRAM_QRCODE_URL_INFO nv_url_info = {0};

    EPGE_ENTRY_DBG(("ENGAPIStorageSetQrcodeURL"));

    if ((url != NULL) &&
        (0 < EPGE_MAX_QRCODE_URL_LEN))
    {
        EPGE_DBG(("ENGAPIStorageSetQrcodeURL url[%s]", url));
        memcpy(nv_url_info.url, url, EPGE_MAX_QRCODE_URL_LEN);
        status = STORAGE_API_PutQrcodeURL(&nv_url_info);
    }

    EPGE_DBG(("ENGAPIStorageSetQrcodeURL status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageSetQrcodeURL"));

    return status;
}

STATUS ENGAPIStorageGetQrcodeURL(_out_ UBYTE * url)
{
    STATUS status = ERROR;
    NVRAM_QRCODE_URL_INFO nv_url_info = {0};
    USHORT url_len = EPGE_MAX_QRCODE_URL_LEN;

    EPGE_ENTRY_DBG(("ENGAPIStorageGetQrcodeURL"));
    if (url != NULL)
    {
        status = STORAGE_API_GetQrcodeURL(&nv_url_info);
        if (status == OK)
        {
            memcpy(url,nv_url_info.url,url_len);
            url[EPGE_MAX_QRCODE_URL_LEN - 1] = '\0';
            EPGE_DBG(("ENGAPIStorageGetQrcodeURL url[%s]", url));
        }
    }
    EPGE_DBG(("ENGAPIStorageGetQrcodeURL status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetQrcodeURL"));
    return status;

}

#endif

STATUS ENGAPIStorageGetAppMenuConfigInfo(APP_MENU_BLOCK_CONFIG *config_info)
{
    STATUS status = ERROR;
    APP_MENU_BLOCK_DEFAULT_CONFIG default_config = {0};
    NVRAM_APP_MENU_BLOCK_CONFIG nv_config = {0};
    UBYTE def_count = 0;
    UBYTE nv_count = 0;

    EPGE_ENTRY_DBG(("ENGAPIStorageGetAppMenuConfigInfo"));
    status = CLIENT_GetApplicationMenuConfig(&default_config);
    status |= STORAGE_API_GetAppMenuBlockConfig(&nv_config);
    if (OK == status)
    {
        config_info->block_menu_item_count = default_config.block_menu_item_count +
            nv_config.block_menu_item_count;
        EPGE_DBG(("ENGAPIStorageGetAppMenuConfigInfo: total_item_count = %d, static_item_count = %d,"
            "dynamic_item_count = %d",config_info->block_menu_item_count, default_config.block_menu_item_count,
            nv_config.block_menu_item_count));
        if (config_info->block_menu_item_count > 0)
        {
            /* copy item ids available in client.h(static IDs) */
            while (def_count < default_config.block_menu_item_count)
            {
               config_info->block_menu_item_id[def_count] = default_config.block_menu_item_id[def_count];
               def_count++;
            }
            /* copy item ids available in NVRAM(Dynamic IDs via EMM) */
            while (nv_count < nv_config.block_menu_item_count)
            {
                config_info->block_menu_item_id[def_count + nv_count] = nv_config.block_menu_item_id[nv_count];
                nv_count++;
            }
        }
    }
    EPGE_DBG(("ENGAPIStorageGetAppMenuConfigInfo: status = %d",status));
    EPGE_EXIT_DBG(("ENGAPIStorageGetAppMenuConfigInfo"));

    return status;
}

STATUS STORAGE_GetAppMenuBlockConfig(_out_ NVRAM_APP_MENU_BLOCK_CONFIG *block_config)
{
    return STORAGE_API_GetAppMenuBlockConfig(block_config);
}

STATUS STORAGE_PutAppMenuBlockConfig(_in_ NVRAM_APP_MENU_BLOCK_CONFIG *block_config)
{
    return STORAGE_API_PutAppMenuBlockConfig(block_config);
}

STATUS STORAGE_SetAppMenuBlockState(_in_ UBYTE block_state)
{
    STATUS status = ERROR;
    NVRAM_APP_MENU_BLOCK_CONFIG block_config = {0};

    status = STORAGE_API_GetAppMenuBlockConfig(&block_config);
    EPGE_DBG(("STORAGE_SetAppMenuBlockState: STORAGE_API_GetAppMenuBlockConfig: status = %d",status));
    if (OK == status)
    {
        block_config.block_state = block_state;
        status = STORAGE_API_PutAppMenuBlockConfig(&block_config);
        EPGE_DBG(("STORAGE_SetAppMenuBlockState: STORAGE_API_PutAppMenuBlockConfig: status = %d",status));
    }

    return status;
}

STATUS STORAGE_SetDefaultFreezeFrameMode(_in_ VIDEO_STOP_MODES video_stop_mode)
{
    STATUS  status = ERROR;
    NVRAM_SYSTEM_SETTINGS nvram_system_settings = {0};

    EPGE_ENTRY_DBG(("STORAGE_SetDefaultFreezeFrameMode"));

    if (video_stop_mode > FZ_DEFAULT)
    {
        EPGE_EXIT_DBG(("STORAGE_SetDefaultFreezeFrameMode"));
        return status;
    }

    status = STORAGE_API_GetSystemSettings(&nvram_system_settings);

    if (status == OK)
    {
        nvram_system_settings.video_stop_mode = video_stop_mode;

        status = STORAGE_API_PutSystemSettings(&nvram_system_settings);
        status |= APISetDefaultFreezeFrameMode(video_stop_mode);
    }

    EPGE_EXIT_DBG(("STORAGE_SetDefaultFreezeFrameMode"));

    return status;
}

STATUS STORAGE_GetDefaultFreezeFrameMode(_out_ VIDEO_STOP_MODES *video_stop_mode)
{
    STATUS  status = ERROR;
    NVRAM_SYSTEM_SETTINGS nvram_system_settings = {0};

    EPGE_ENTRY_DBG(("STORAGE_GetDefaultFreezeFrameMode"));

    if (video_stop_mode == NULL)
    {
        EPGE_EXIT_DBG(("STORAGE_GetDefaultFreezeFrameMode"));

        return ERROR;
    }

    status = STORAGE_API_GetSystemSettings(&nvram_system_settings);

    if (status == OK)
    {
        *video_stop_mode = nvram_system_settings.video_stop_mode;
    }

    EPGE_EXIT_DBG(("STORAGE_GetDefaultFreezeFrameMode"));

    return status;
}

STATUS STORAGE_SetDefaultLineStandard (_in_ DEF_LINE_STD line_standard)
{
    STATUS  status = ERROR;
    NVRAM_SYSTEM_SETTINGS nvram_system_settings = {0};

    EPGE_ENTRY_DBG(("STORAGE_SetDefaultLineStandard"));

    if (line_standard > dls_625_line)
    {
        EPGE_EXIT_DBG(("STORAGE_SetDefaultLineStandard"));

        return status;
    }
    status = STORAGE_API_GetSystemSettings(&nvram_system_settings);

    if (status == OK)
    {
        if(line_standard == dls_525_line) /* if we're changing to 525 line */
        {
            nvram_system_settings.line_standard = nvram_system_settings.line_standard | 0x01;            /* set the bottom bit in the mask */
        }
        else
        {
            nvram_system_settings.line_standard = nvram_system_settings.line_standard & 0xfe;            /* otherwise clear the bottom bit */
        }
    }

    status = STORAGE_API_PutSystemSettings(&nvram_system_settings);

    status |= APISetDefLineStandard(line_standard);

    EPGE_EXIT_DBG(("STORAGE_SetDefaultLineStandard"));

    return status;
}

STATUS STORAGE_GetDefaultLineStandard (_out_ DEF_LINE_STD *line_standard)
{
    STATUS status = ERROR;
    NVRAM_SYSTEM_SETTINGS nvram_system_settings = {0};

    EPGE_ENTRY_DBG(("STORAGE_GetDefaultLineStandard"));

    if (line_standard == NULL)
    {
        EPGE_EXIT_DBG(("STORAGE_GetDefaultLineStandard"));

        return ERROR;
    }

    status = STORAGE_API_GetSystemSettings(&nvram_system_settings);

    if (status == OK)
    {
        if ((nvram_system_settings.line_standard & 0x01) == 0x01)
            *line_standard = dls_525_line;
        else
            *line_standard = dls_625_line;
    }

    EPGE_EXIT_DBG(("STORAGE_GetDefaultLineStandard"));

    return status;
}

STATUS STORAGE_GetLineStandard (_out_ BOOLEAN *allowed_625, _out_ BOOLEAN *allowed_525)
{
    STATUS status = ERROR;
    NVRAM_SYSTEM_SETTINGS nvram_system_settings = {0};

    EPGE_ENTRY_DBG(("STORAGE_GetLineStandard"));

    if (allowed_625 == NULL || allowed_525 == NULL)
    {
        EPGE_EXIT_DBG(("STORAGE_GetLineStandard"));

        return ERROR;
    }

    status = STORAGE_API_GetSystemSettings(&nvram_system_settings);

    if (status == OK)
    {
        if( (nvram_system_settings.line_standard & 0x02) == 0x02 ) /* is bit 2 set? */
        {
            *allowed_625 = TRUE;
        }
        else
        {
            *allowed_625 = FALSE;
        }

        if( (nvram_system_settings.line_standard & 0x04) == 0x04 ) /* is bit 3 set? */
        {
            *allowed_525 = TRUE;
        }
        else
        {
            *allowed_525 = FALSE;
        }
    }

    EPGE_EXIT_DBG(("STORAGE_GetLineStandard"));

    return status;
}

STATUS STORAGE_SetLineStandard (_in_ BOOLEAN allowed_625, _in_ BOOLEAN allowed_525)
{
    STATUS status = ERROR;
    NVRAM_SYSTEM_SETTINGS nvram_system_settings = {0};

    EPGE_ENTRY_DBG(("STORAGE_SetLineStandard"));

    status = STORAGE_API_GetSystemSettings(&nvram_system_settings);

    if (status == OK)
    {
        if( allowed_625 == TRUE )
        {
            nvram_system_settings.line_standard = nvram_system_settings.line_standard | 0x02; /* 0000 0010 - set bit 1 */
        }
        else
        {
            nvram_system_settings.line_standard = nvram_system_settings.line_standard & 0xfd; /* 1111 1101 - clear bit 1 */
        }

        if( allowed_525 == TRUE )
        {
            nvram_system_settings.line_standard = nvram_system_settings.line_standard | 0x04; /* 0000 0100 - set bit 2 */
        }
        else
        {
            nvram_system_settings.line_standard = nvram_system_settings.line_standard & 0xfb; /* 1111 1011 - clear bit 2 */
        }

        status = STORAGE_API_PutSystemSettings(&nvram_system_settings);
        status |= APISetLineStandard (allowed_625, allowed_525);
    }

    EPGE_EXIT_DBG(("STORAGE_SetLineStandard"));

    return status;
}

STATUS STORAGE_SetLineCompStd(_in_ VIDEO_STANDARDS video_standard_type,
    _in_ DEF_LINE_STD line_standard)
{
    STATUS status = ERROR;
    NVRAM_SYSTEM_SETTINGS nvram_system_settings = {0};

    EPGE_ENTRY_DBG(("STORAGE_SetLineCompStd"));

    if ((video_standard_type > CS_SECAM_DK) || (line_standard > dls_625_line))
    {
        EPGE_EXIT_DBG(("STORAGE_SetLineCompStd"));
        return status;
    }
    status = STORAGE_API_GetSystemSettings(&nvram_system_settings);

    if (status == OK)
    {
        nvram_system_settings.video_standard = video_standard_type;

        status = STORAGE_API_PutSystemSettings(&nvram_system_settings);

        if (dls_625_line == line_standard)
            status |= APISet625LineCompStd (video_standard_type);

        else if (dls_525_line == line_standard)
            status |= APISet525LineCompStd (video_standard_type);
    }

    EPGE_EXIT_DBG(("STORAGE_SetLineCompStd"));

    return status;
}

STATUS STORAGE_GetLineCompStd(_out_ VIDEO_STANDARDS *video_standard_type)
{
    STATUS status = ERROR;
    NVRAM_SYSTEM_SETTINGS nvram_system_settings = {0};

    EPGE_ENTRY_DBG(("STORAGE_GetLineCompStd"));

    if (video_standard_type == NULL)
    {
        EPGE_EXIT_DBG(("STORAGE_VolumeChange"));

        return status;
    }

    status = STORAGE_API_GetSystemSettings(&nvram_system_settings);

    if (status == OK)
    {
        *video_standard_type = nvram_system_settings.video_standard;
    }

    EPGE_EXIT_DBG(("STORAGE_GetLineCompStd"));

    return status;
}

STATUS STORAGE_GetCompositeVideoOutput(_out_ CHANNEL_MODE *comp_video_channel_mode,
    _out_ UBYTE *comp_video_channel_num)
{
    STATUS  status = ERROR;
    NVRAM_SYSTEM_SETTINGS nvram_system_settings = {0};

    EPGE_ENTRY_DBG(("STORAGE_GetCompositeVideoOutput"));

    if (comp_video_channel_mode == NULL || comp_video_channel_num == NULL)
    {
        EPGE_EXIT_DBG(("STORAGE_GetCompositeVideoOutput"));

        return ERROR;
    }

    status = STORAGE_API_GetSystemSettings(&nvram_system_settings);

    if (status == OK)
    {
        *comp_video_channel_mode = nvram_system_settings.channel_mode;
        *comp_video_channel_num = nvram_system_settings.channel_number;
    }

    EPGE_EXIT_DBG(("STORAGE_GetCompositeVideoOutput"));

    return status;
}

STATUS STORAGE_SetCompositeVideoOutput(_in_ CHANNEL_MODE comp_video_channel_mode,
    _in_ UBYTE comp_video_channel_num)
{
    STATUS  status = ERROR;
    NVRAM_SYSTEM_SETTINGS nvram_system_settings = {0};

    EPGE_ENTRY_DBG(("STORAGE_SetCompositeVideoOutput"));

    if (comp_video_channel_mode > WEU_VHF)
    {
        EPGE_EXIT_DBG(("STORAGE_SetCompositeVideoOutput"));
        return status;
    }

    status = STORAGE_API_GetSystemSettings(&nvram_system_settings);

    if (status == OK)
    {
        /* To avoid unnecessary NVRAM update, allow PutSystemSettings only
         * if there is any change in channel mode or channel number.
         */
        if ((nvram_system_settings.channel_mode != comp_video_channel_mode) ||
           (nvram_system_settings.channel_number != comp_video_channel_num))
        {
            nvram_system_settings.channel_mode = comp_video_channel_mode;
            nvram_system_settings.channel_number = comp_video_channel_num;

            status = STORAGE_API_PutSystemSettings(&nvram_system_settings);
        }

        status |= APISetCompositeVideoOutput(comp_video_channel_mode, comp_video_channel_num);
    }

    EPGE_EXIT_DBG(("STORAGE_SetCompositeVideoOutput"));

    return status;
}

 STATUS STORAGE_GetServerURLClientIndex(_in_ STORAGE_SERVER_TYPE server_type, _out_ USHORT *client_index)
{
    STATUS status = ERROR;
    SERVER_URL_INFO * server_url_config = NULL;
    USHORT config_size = 0;
    USHORT server_index = 0;

    status = CLIENT_GetDefaultServerURLConfig((void**)&server_url_config,&config_size);
    if (status == OK)
    {
        for (server_index=0; server_index< config_size; server_index++)
        {
            if (server_url_config[server_index].server_type == server_type)
            {
                *client_index = server_index;
                status = OK;
                break;
            }
        }
        EPGE_DBG(("STORAGE_GetServerURLClientIndex client_index[%d]", *client_index));
    }
    EPGE_DBG(("STORAGE_GetServerURLClientIndex return status [%d]", status));
    return status;
}

STATUS STORAGE_IsSuperLNBModeActive(_out_ BOOLEAN *is_super_lnb_active)
{
    STATUS status = OK;
    NVRAM_GENERAL_SETTINGS nvram_data = {0};
    UBYTE lnb_mode = 0;

    if (TRUE == CLIENT_EnableChannelStackingLNBFSupport())
    {
        status |= STORAGE_API_GetGeneralSettings(&nvram_data);
        lnb_mode = (nvram_data.satcr_mode & 0X0F) + 1;

        if ((OK == status) && (SUPER_LNB_DEVICE == lnb_mode))
        {
            *is_super_lnb_active = TRUE;
        }
    }
    return status;
}

#ifdef FEATURE_EPGE_UPNP_DEVICE_SETTINGS
/*  Append the suffix value indicated by the suffix type in 'model_desc_suffix' to the existing
    model description string*/
static STATUS AppendSuffixToDeviceModelDesc(UBYTE *model_desc,UBYTE model_desc_len,
                                            CLIENT_UPNP_DEVICE_MODEL_DESC_SUFFIX_TYPE model_desc_suffix)
{
    UBYTE check_digit = 0;
    STB_IDENTITY bca_stb_identity = {0};
    GCA_STATUS status = GCA_OK;
    UBYTE *suffix_string = NULL;
    UBYTE digits_to_write = 0;
    UBYTE temp_suffix[MODEL_DESC_TEMP_SUFFIX_LENGTH] = {0};
    CA_STB_IDENTITY_EX stb_identity = {{0}};

/*    This flow is to Read the STBID to be suffixed to the device descriptor from
         the BCA area Product Backlog user story for VIASAT REPG :: CQULive02401334    */
    if (TRUE == CLIENT_GetIsReadDeviceDescSuffixFromBCA())
    {
        status = APIEnquireSTBIdentity(&bca_stb_identity);
        if(status == OK)
        {
            /*Perform the LUHN algorithm to add the check digit*/
            check_digit = CalculateCheckDigit(bca_stb_identity.serial_no);
            if(model_desc_suffix == UPNP_DEVICE_MODEL_DESC_SUFFIX_STB_ID)
            {
                model_desc_len += snprintf((char *)model_desc + model_desc_len,MAX_UPNP_DEVICE_MODEL_DESC_SIZE - model_desc_len,
                                                                         " STBID:%X%X%X%lu%d",
                                                                         bca_stb_identity.hardware_id,
                                                                         bca_stb_identity.manufacturer_id,
                                                                         bca_stb_identity.model_id,
                                                                         bca_stb_identity.serial_no,check_digit);
                if(model_desc_len >= MAX_UPNP_DEVICE_MODEL_DESC_SIZE)
                {
                    status = ERROR;
                }
            }
            else if(model_desc_suffix == UPNP_DEVICE_MODEL_DESC_SUFFIX_STB_SERIAL_NUMBER)
            {
                model_desc_len += snprintf((char *)model_desc + model_desc_len,MAX_UPNP_DEVICE_MODEL_DESC_SIZE - model_desc_len,
                                                                               " STBID:%lu%d",bca_stb_identity.serial_no,check_digit);
                if(model_desc_len >= MAX_UPNP_DEVICE_MODEL_DESC_SIZE)
                {
                    status = ERROR;
                }
            }
        }
        else
        {
            EPGE_ERROR_DBG(("AppendSuffixToDeviceModelDesc Suffix addition failed. Status: %d",status));
        }
    }
/*     This flow is to Read the STBID to be suffixed
         to the device descriptor from the Verifier area           */
    else
    {
        memset(&stb_identity,0x0,sizeof(stb_identity));
        status = APICaGetCaSTBIDEx(&stb_identity);
        if(status == GCA_OK)
        {
            if(model_desc_suffix == UPNP_DEVICE_MODEL_DESC_SUFFIX_STB_ID)
            {
                suffix_string = stb_identity.ca_stb_id;
                digits_to_write = stb_identity.num_stb_digits;
            }
            else if(model_desc_suffix == UPNP_DEVICE_MODEL_DESC_SUFFIX_STB_SERIAL_NUMBER)
            {
                suffix_string = stb_identity.ca_chip_id;
                digits_to_write = stb_identity.num_chip_digits;
            }
            if((suffix_string)&&(digits_to_write < MODEL_DESC_TEMP_SUFFIX_LENGTH))
            {
                for(;digits_to_write;digits_to_write -= 2,suffix_string++)
                {
                    if(digits_to_write == 1)
                    {
                        sprintf((char *)temp_suffix,"%s%X",temp_suffix,suffix_string[0] >> 4);
                        break;
                    }
                    else
                    {
                        sprintf((char *)temp_suffix,"%s%02X",temp_suffix,suffix_string[0]);
                    }
                }
                model_desc_len += snprintf((char *)model_desc + model_desc_len,MAX_UPNP_DEVICE_MODEL_DESC_SIZE - model_desc_len,
                                                                      " STBID:%s",temp_suffix);
                if(model_desc_len >= MAX_UPNP_DEVICE_MODEL_DESC_SIZE)
                {
                    status = ERROR;
                }
            }
            else
            {
                EPGE_ERROR_DBG(("AppendSuffixToDeviceModelDesc Suffix addition failed. Digits to write to temp buffer: %d",digits_to_write));
            }
        }
    }
    return status;
}

void STORAGE_InitUpnpDeviceSettings(void)
{
    STATUS status = ERROR;
    STATUS cfg_status = ERROR;
    CLIENT_UPNP_MEDIASERVER_PROPERTIES props_data = {0};
    STORAGE_UPNP_DEVICE_SETTINGS upnp_settings = {0};
    CLIENT_UPNP_DEVICE_MODEL_DESC_SUFFIX_TYPE model_desc_suffix;
    UBYTE suffixed_model_desc[MAX_UPNP_DEVICE_MODEL_DESC_SIZE] = {0};
    UBYTE model_desc_len = 0;
    UBYTE model_identity[MAX_MODEL_IDENTITY_LENGTH] = {0};
    UBYTE *stb_feature_list = NULL;
    ULONG card_id = 0;
    UBYTE client_id_str[CLIENT_ID_LENGTH] = {0};
    UBYTE check_digit = 0;

    DIAGNOSTICS_HARDWARE hardware_diagnostics = {0};
#ifdef FEATURE_SECURE_HOME_NETWORK_SUPPORT
    USHORT port_num = 0;
    UBYTE port_nubmer_string[MAX_PORT_NUMBER_LENGTH] = {0};
#endif
#ifdef ENABLE_VWS_SUPPORT
    UBYTE ca_stb_id[CA_STB_MAX_DATA_LENGTH]={0};
    ULONG  num_valid_bytes; /* number of digits with valid data in ca_stb_id[] */
    UBYTE *ca_stb_id_str = NULL;
    UBYTE stb_id[HEX_BYTE_STRING_LEN + 1]={0};
    int idx;
#endif
#ifdef FEATURE_HOUSEHOLD_ID_FROM_UPM_SUPPORT
    STORAGE_HOUSEHOLD_INFO hh_info = {0};
#endif

    status =  ENGAPIStorageGetUpnpDeviceSettings(&upnp_settings);

    EPGE_DBG(("STORAGE_InitUpnpDeviceSettings : friendly_name[%s] status[%d]",upnp_settings.friendly_name, status));

    if ((OK == status) && (upnp_settings.friendly_name[0] != '\0'))
    {
        status = UPNPCLIENT_SetDeviceProperty(upnp_settings.friendly_name,
            UPNP_DEVICE_PROPERTY_FRIENDLY_NAME);

        EPGE_DBG(("STORAGE_InitUpnpDeviceSettings: Friendly name setting status[%d]", status));

    }
    else
    {
        EPGE_ERROR_DBG(("STORAGE_InitUpnpDeviceSettings: NVRAM Get Failed/Friendly name is NULL"));
    }

    status = CLIENT_GetUpnpMediaServerConfigInfo(&props_data);

    if (OK == status)
    {
        if (NULL != props_data.manufacturer_name)
        {
            status |= UPNPCLIENT_SetDeviceProperty(props_data.manufacturer_name,
                UPNP_DEVICE_PROPERTY_MANUFACTURER);

            EPGE_DBG(("STORAGE_InitUpnpDeviceSettings: Manufacturer name %s :",
                props_data.manufacturer_name));
        }

        if (NULL != props_data.model_desc)
        {
            /*Add a suffix to model description only if the client config is defined*/
            cfg_status = CLIENT_GetUpnpDeviceModelDescSuffix(&model_desc_suffix);
            if(cfg_status == OK)
            {
                model_desc_len = strlen((char *)props_data.model_desc);
                if(model_desc_len < MAX_UPNP_DEVICE_MODEL_DESC_SIZE)
                {
                    strcpy((char *)suffixed_model_desc,(char *)props_data.model_desc);
                    cfg_status = AppendSuffixToDeviceModelDesc(suffixed_model_desc,model_desc_len,model_desc_suffix);
                    if(cfg_status != OK)
                    {
                        status = ERROR;
                    }
                    else
                    {
                        props_data.model_desc = suffixed_model_desc;
                    }
                }
            }
            status |= UPNPCLIENT_SetDeviceProperty(props_data.model_desc,
                UPNP_DEVICE_PROPERTY_MODELDESC);

            EPGE_DBG(("STORAGE_InitUpnpDeviceSettings: Model desc %s :",
                props_data.model_desc));
        }

        if (NULL != props_data.model_name)
        {
            status |= UPNPCLIENT_SetDeviceProperty(props_data.model_name,
                UPNP_DEVICE_PROPERTY_MODELNAME);

            EPGE_DBG(("STORAGE_InitUpnpDeviceSettings: Model Name %s :",
                props_data.model_name));
        }

        if (NULL != props_data.model_number)
        {
            status |= UPNPCLIENT_SetDeviceProperty(props_data.model_number,
                UPNP_DEVICE_PROPERTY_MODEL_NUMBER);

            EPGE_DBG(("STORAGE_InitUpnpDeviceSettings: Model Number %s :",
                props_data.model_number));
        }

        status = CLIENT_GetMRDVRDeviceSTBFeatureList(&stb_feature_list);
        if((status == OK) && (stb_feature_list != NULL))
        {
            status |=  UPNPCLIENT_SetDeviceProperty(stb_feature_list,UPNP_DEVICE_PROPERTY_STB_FEATURE_LIST);
            EPGE_DBG(("STORAGE_InitUpnpDeviceSettings: Feature List %s :",
                stb_feature_list));
        }

        /* Getting the smart card id and check digit */
        status = VIDEOGUARD_GetSmartCardID(&card_id);
        status |= VIDEOGUARD_GetSmartCardIDCheckDigit(&check_digit);
        if ((status == OK) && (card_id != 0))
        {
            snprintf((char *)client_id_str,
                      CLIENT_ID_LENGTH,
                      "%ld%d",
                      card_id,
                      check_digit);
            status |= UPNPCLIENT_SetDeviceProperty(&client_id_str, UPNP_DEVICE_PROPERTY_SC_ID);
            EPGE_DBG(("STORAGE_InitUpnpDeviceSettings: Card ID:%s", client_id_str));
        }

#ifdef FEATURE_SECURE_HOME_NETWORK_SUPPORT
        if (OK == CLIENT_GetDRMASAC4ListenerPortNumber(&port_num))
        {
            sprintf((char *)port_nubmer_string, "%d", port_num);
            status |= UPNPCLIENT_SetDeviceProperty(port_nubmer_string,
                UPNP_DEVICE_PROPERTY_PORT_NUMBER);
            EPGE_DBG(("STORAGE_InitUpnpDeviceSettings: port_nubmer_string: %s", port_nubmer_string));
        }
#endif

#if (defined FEATURE_HOUSEHOLD_FILTER_ENABLED && defined FEATURE_EPGE_UPNP_DEVICE_SETTINGS)
        status |= SYSTEM_UpdateUpnpDrmDomainId();
#endif /* FEATURE_HOUSEHOLD_FILTER_ENABLED && FEATURE_EPGE_UPNP_DEVICE_SETTINGS */

        /* Model Identity is set with upnp property*/
        if (OK == ENGAPIDiagnosticsGetHardwareDiagnostics(&hardware_diagnostics))
        {
            sprintf((char *)model_identity,"%x%x%x",
                      hardware_diagnostics.manufacturerID,
                      hardware_diagnostics.STBModel,
                      hardware_diagnostics.hardwareID);
            status |= UPNPCLIENT_SetDeviceProperty(model_identity,
                UPNP_DEVICE_PROPERTY_MODEL_IDENTITY);
            EPGE_DBG(("SYSTEM_SetUPNPDeviceProperty status[%d],model_identity[%s]",
                status, model_identity));
        }
#ifdef ENABLE_VWS_SUPPORT
            status |= GetSTBId(ca_stb_id,&num_valid_bytes);
            ca_stb_id_str = (UBYTE *)APIMalloc((num_valid_bytes * HEX_BYTE_STRING_LEN)+1);
            if (ca_stb_id_str != NULL)
            {
                memset (ca_stb_id_str, 0x00, ((num_valid_bytes * HEX_BYTE_STRING_LEN)+1));
                for (idx = 0; idx < num_valid_bytes; idx++)
                {
                    sprintf((char *)stb_id, "%02x",ca_stb_id[idx]);
                    APIStrCat(ca_stb_id_str, stb_id);
                }
            }
            status |= UPNPCLIENT_SetDeviceProperty(ca_stb_id_str, UPNP_DEVICE_PROPERTY_CISCO_DEVICE_ID);
            if(ca_stb_id_str != NULL)
            {
                APIFree(ca_stb_id_str);
            }
#endif
#ifdef FEATURE_HOUSEHOLD_ID_FROM_UPM_SUPPORT
        if (OK == ENGAPIStorageGetHouseholdInfo(&hh_info))
        {
            if (0 != strnlen(hh_info.household_id, sizeof(hh_info.household_id)))
            {
                status |= UPNPCLIENT_SetDeviceProperty(hh_info.household_id, UPNP_DEVICE_PROPERTY_HOUSEHOLD_ID);
            }
            else
            {
                /*If household id is not available set empty string*/
                status |= UPNPCLIENT_SetDeviceProperty(" ", UPNP_DEVICE_PROPERTY_HOUSEHOLD_ID);
            }
        }
#endif /* FEATURE_HOUSEHOLD_ID_FROM_UPM_SUPPORT */
        status |= UPNPCLIENT_SetServerProperties(&props_data);
    }

    EPGE_DBG(("STORAGE_InitUpnpDeviceSettings: status[%d]", status));
}
#endif /* FEATURE_EPGE_UPNP_DEVICE_SETTINGS */



#ifdef ENABLE_VWS_SUPPORT

static STATUS GetSTBId(_out_ UBYTE* stb_id,_out_ ULONG* number_of_valid_bytes)
{
    STATUS status = ERROR;

    *number_of_valid_bytes = 0;

    status = ENGAPIDiagnosticsGetCaChipId(stb_id,number_of_valid_bytes);
    *number_of_valid_bytes = (*number_of_valid_bytes > 1)?(*number_of_valid_bytes-1):*number_of_valid_bytes;

    return status;
}
#endif

#ifdef FEATURE_MRDVR_SRS_CLIENT

STATUS ENGAPIStorageGetUpnpBookingServerSettings(_out_ MEDIASERVER_SETTINGS *booking_server_settings)
{
    STATUS                              status = ERROR;
    MEDIASERVER_SETTINGS                nv_booking_server_settings = {0};
    UBYTE                               device_index = 0;

    EPGE_ENTRY_DBG(("ENGAPIStorageGetUpnpBookingServerSettings "));

    if (NULL != booking_server_settings)
    {

        status =  STORAGE_API_GetMediaServerSettings(&nv_booking_server_settings);

        if (status == OK)
        {
            if (nv_booking_server_settings.device_udn[0] == '\0')
            {
                EPGE_DBG(("ENGAPIStorageGetUpnpBookingServerSettings NVRAM device udn is NULL"));
                status = ERROR;
            }
            else
            {

                memcpy((char *)booking_server_settings->device_udn,
                (const char *)nv_booking_server_settings.device_udn,
                EPGE_NV_MAX_UDN_SIZE);

                if(nv_booking_server_settings.friendly_name[0] != '\0')
                {
                    memcpy((char *)booking_server_settings->friendly_name,
                    (const char *)nv_booking_server_settings.friendly_name,
                    EPGE_NV_MAX_FRIENDLY_NAME_SIZE);
                    booking_server_settings->device_type=nv_booking_server_settings.device_type;
                }
            }
        }

        EPGE_DBG(("ENGAPIStorageGetUpnpBookingServerSettings NVRAM friendly_name[%s]", nv_booking_server_settings.friendly_name));
        EPGE_DBG(("ENGAPIStorageGetUpnpBookingServerSettings NVRAM UDN[%s]", nv_booking_server_settings.device_udn));

        EPGE_DBG(("ENGAPIStorageGetUpnpBookingServerSettings Booking Server  device_type: [%d]", booking_server_settings->device_type));
        EPGE_DBG(("ENGAPIStorageGetUpnpBookingServerSettings Booking Server  friendly_name[%s]", booking_server_settings->friendly_name));
        EPGE_DBG(("ENGAPIStorageGetUpnpBookingServerSettings Booking Server  UDN[%s]", booking_server_settings->device_udn));

    }
    else
    {
        EPGE_DBG(("ENGAPIStorageGetUpnpBookingServerSettings: "
                        " STORAGE_API_GetMediaServerSettings returned status[%d]", status));
    }

    EPGE_DBG(("ENGAPIStorageGetUpnpBookingServerSettings status[%d]", status));

    EPGE_EXIT_DBG(("ENGAPIStorageGetUpnpBookingServerSettings "));
    return status;
}


STATUS ENGAPIStorageSetUpnpBookingServerSettings(_in_ MEDIASERVER_SETTINGS *upnp_settings,BOOLEAN called_from_epg)
{
    MEDIASERVER_SETTINGS      nv_booking_server_settings = {0};
    STATUS                    status = ERROR;
    MEDIASERVER_SETTINGS      temp_booking_server_settings = {0};

    EPGE_ENTRY_DBG((" ENGAPIStorageSetUpnpBookingServerSettings"));

    status = ENGAPIStorageGetUpnpBookingServerSettings(&temp_booking_server_settings);

    if(upnp_settings->device_udn[0]!='\0')
    {
        /* ENGAPIStorageGetUpnpBookingServerSettings will return status error if NVRAM does not have UDN.
           It's not relevant when this loop is entered as we are trying to populate NVRAM */
        status = OK;

        EPGE_DBG(("ENGAPIStorageSetUpnpBookingServerSettings : NVRAM friendly_name[%s]",temp_booking_server_settings.friendly_name));
        EPGE_DBG(("ENGAPIStorageSetUpnpBookingServerSettings : NVRAM UDN[%s]",temp_booking_server_settings.device_udn));

        EPGE_DBG(("ENGAPIStorageSetUpnpBookingServerSettings : Selected server friendly_name[%s]",upnp_settings->friendly_name));
        EPGE_DBG(("ENGAPIStorageSetUpnpBookingServerSettings : Selected server UDN[%s]",upnp_settings->device_udn));

        /*The server is set/updated in NVRAM in the following case:
        1)Server is set through EPG
        2)NVRAM is Empty.
        3)Server Friendly name is updated*/

        if((called_from_epg == TRUE)||
           ((called_from_epg == FALSE)&&((!IS_MEDIASERVER_DEVICE_TYPE_VALID(temp_booking_server_settings.device_type))|| (temp_booking_server_settings.device_udn[0] == '\0')))||
            ((called_from_epg == FALSE)&&(memcmp(temp_booking_server_settings.friendly_name,(const char *)upnp_settings->friendly_name,
                    EPGE_NV_MAX_FRIENDLY_NAME_SIZE) != 0)&&(memcmp(temp_booking_server_settings.device_udn,(const char *)upnp_settings->device_udn,
                    EPGE_NV_MAX_UDN_SIZE)==0)))
        {
            nv_booking_server_settings.device_type=MRDVR_SERVER;
            memcpy((char *)nv_booking_server_settings.device_udn, (const char *)upnp_settings->device_udn, EPGE_NV_MAX_UDN_SIZE);
            memcpy((char *)nv_booking_server_settings.friendly_name, (const char *)upnp_settings->friendly_name, EPGE_NV_MAX_FRIENDLY_NAME_SIZE);

            status = STORAGE_API_PutMediaServerSettings(&nv_booking_server_settings);

            if(status != OK)
            {
                EPGE_DBG(("STORAGE_API_PutMediaServerSettings returned status[%d]", status));
            }

        }
    }
    else
    {
        EPGE_DBG(("ENGAPIStoragePutUpnpBookingServerSettings"
                            " returned status[%d]", status));
    }

    /* Updated friendly name has been set in ENGAPIStorageGetUpnpBookingServerSettings() */
    if(status == OK)
    {
        SYSTEM_SetBookingServer(upnp_settings,called_from_epg);
    }

    EPGE_DBG(("ENGAPIStorageSetUpnpBookingServerSettings: status[%d]", status));

    EPGE_EXIT_DBG(("ENGAPIStorageSetUpnpBookingServerSettings "));

    return status;
}

void STORAGE_InitBookingServerSettings(void)
{
    STATUS status = ERROR;
    MEDIASERVER_SETTINGS booking_server_settings = {0};

    EPGE_ENTRY_DBG(("STORAGE_InitBookingServerSettings"));

    status =  ENGAPIStorageGetUpnpBookingServerSettings(&booking_server_settings);

    EPGE_DBG(("STORAGE_InitBookingServerSettings : friendly_name[%s]",booking_server_settings.friendly_name));
    EPGE_DBG(("STORAGE_InitBookingServerSettings : UDN[%s]",booking_server_settings.device_udn));

   if((OK == status) &&
      (IS_MEDIASERVER_DEVICE_TYPE_VALID(booking_server_settings.device_type)) &&
      (booking_server_settings.device_udn[0] != '\0'))
    {
        SYSTEM_SetBookingServer(&booking_server_settings,TRUE);
    }
    else
    {
        EPGE_DBG(("STORAGE_InitBookingServerSettings: NVRAM Get Failed/UDN is NULL"));
    }

    EPGE_DBG(("STORAGE_InitBookingServerSettings: status[%d]", status));
}

#endif  /* FEATURE_MRDVR_SRS_CLIENT */

static STATUS SetSDOSDSafeArea(_in_ STORAGE_SD_OSD_SAFE_AREA *osd_area)
{
    STATUS status = ERROR;

    if (ERR_DAVINCI_OK == APIDavinci_SetSDOutputArea(osd_area->x_co_ordinate, osd_area->y_co_ordinate,
        osd_area->width, osd_area->height))
    {
        status = STORAGE_API_PutSDOSDSafeArea(osd_area);
    }
    else
    {
        EPGE_ERROR_DBG(("APIDavinci_SetSDOutputArea failed"));
    }

    EPGE_DBG(("SetSDOSDSafeArea::status is 0x%x", status));
    return status;
}

/****************** Internal APIs to AppEngine END ****************************/

/**************************** STATIC Functions *************************************/

/*------------------------------------------------------------------------------
* StorageUtilInit: Initilaise the storageutil component and NVRAM area EPG_AREA_NVRAM.
*
* The old algorithm: All NVRAM realted functionalities are handled in Appengine
* module,such as NVRAM TLV and Non TLV format support,NVRAM configuration,NVRAM
* initialization NVRAM read & write functionality,NVRAM Mapper,NVRAM disaster
* recovery and Reset functionality.
*
* The new algorithm: NVRAM functionality is decoupled from appengine as new utility
* component to make it available for multiple components(such as appengine,companion
* device plugin,psclite,etc).
* NVRAM reset functionality has a dependency with appengine module to resolve this
* issue it has been splitted into two parts.
* 1) All nvram related nvram item id are moved to new storage-util
* 2) some of the nvram item ids which has a dependancy with appengine is located
*    in appengine module itself.
* [Imp Note: if any nvram item id is added which has a dependancy with appengine reset
* has to be added in appregine itself.(InitialiseNvramItemsAfterStorageUtilReset)]
*/
static void StorageUtilInit(void)
{
    STATUS status = ERROR;

    /* Initilate Nvram init - it will compare the nvram versions and run mapper if required*/
    status |=  STORAGE_API_Init(&f_prev_nvram_version);
    /* Reset Items which have dependency on  APPEngine */
    status |= InitialiseNvramItemsAfterStorageUtilReset();
    /* Initilate Nvram recover - check for checksum errors and make sure NVRAM is in proper state
    Also some NVRAM items will be reset here*/
    STORAGE_API_Recover();
    /* Reset Items which have dependency on  APPEngine */
    status |= InitialiseNvramItemsAfterStorageUtilReset();
    /* Complete the nvram bootup process and update nvram*/
    STORAGE_API_CompleteNvramBootupProcess();

    EPGE_DBG(("StorageUtilInit status[%d]", status));
}

/*  Initialise the general settings (which is volatile) in Core upon
    every box restart */
static void InitGeneralSettingsInCore()
{
    ISO639                  lang_pref       = {{0}};
    CA_ISO639               lang_ca         = {{0}};
    USHORT                  offset_minutes  = 0;
    STATUS                  status          = ERROR;
    BOOLEAN                 enable_subtitle = TRUE;
    BOOLEAN                 enable_ttext    = FALSE;
    BOOLEAN                 enable_ttml_subt = FALSE;
    NVRAM_GENERAL_SETTINGS  nvramData       = {0};
    USHORT                  second_nw_id = 0;
    ISO639                  default_si_lang = {{0}};
    AVAILABLE_VIDEO_OUTPUT_GROUPS video_output_groups;
    int i=0;
    BOOLEAN               is_setup_done               = FALSE;
    DisplayFormatType disp_format_type;
    UBYTE                  aspect_ratio;
#ifndef FEATURE_UNIFIED_PROFILE_SUPPORT
    USHORT                 *nw_ids = NULL;
    UBYTE                  no_of_nw_ids = 0;
    UBYTE                  count = 0;
#endif
    NVRAM_GENERAL_SETTINGS_EX nvram_data_ex = {0};
    UBYTE lnb_mode = DEVICE_NONE;
    STORAGE_EDID_CONFIG edid_settings = {0};
    UBYTE satcr_ub_config_set = 0;

    status  = ENGAPISystemAPIGetVideoOutputGroups(&video_output_groups);
    is_setup_done = ENGAPIStorageIsSetupDone();


#ifdef FEATURE_DVB_TELETEXT_ENABLED
    enable_ttext = TRUE;
#endif

#ifdef FEATURE_TTML_SUBTITLES
    enable_ttml_subt = TRUE;
#endif

    CLIENT_IsSubtitleEnabledStatus(&enable_subtitle);
    APISetCoreConfigParam(ENABLE_DVB_SUBTITLE, (TAG)enable_subtitle);
    APISetCoreConfigParam(ENABLE_TELETEXT_SUBTITLE, (TAG)enable_ttext);
    APISetCoreConfigParam(ENABLE_TTML_SUBTITLE,(TAG)enable_ttml_subt);

    /*f_multipleLnbSupported = (EPGE_NV_MAX_LNB_CONFIG > 1);*/

    /* Set the region ID with the core  */
    SetRegionIDWithMiddleWare();

    /* Sets the Alternate Language Code With Core */
    SetAlternateLanguageCodes();

    /*As per the Spec, it is required to set Mute status to FALSE and Restore Flag to FALSE */
    ENGAPISystemSetMuteState(FALSE, FALSE);

    InitSystemSettingsWithCore();

    /*Set the CA language*/
    if (APICaLanguageGetCurrent(&lang_ca) == GCA_OK)
    {
        APICaLanguageSetCurrent(&lang_ca);
    }

#ifdef FEATURE_HDSUPPORT
    status = STORAGE_API_GetEEDIDConfig(&edid_settings);
    if (status == OK)
    {
        for (i=0; i<video_output_groups.num_video_out_groups; i++)
        {
            if (video_output_groups.video_out_group[i].video_out_group_type == HIGH_DEFINITION)
            {
                status =  APISetEEDIDPreference(edid_settings.mode);
                break;
            }
        }
    }
#endif

    /*  Set the broadcaster's network id, Language, time offset and
        active IR unit protocol with core */
    status =  STORAGE_API_GetGeneralSettings(&nvramData);

    if (status == OK)
    {
        /* set the SI & OSD language to the box language */
        memcpy (&lang_pref.lang, nvramData.box_language.lang, sizeof(ISO639));
        APISetOSDLanguage (&lang_pref );
        if ( CLIENT_IsSingleSILanguageSupported() == TRUE)
        {
            CLIENT_GetDefaultSiLanguagePref(&default_si_lang);
            APISetSiLang(default_si_lang);
        }
        else
        {
            APISetSiLang(lang_pref);
        }
        APPMGRSetISO639Language (&lang_pref);

        /*Set the audio routing */
        if (CLIENT_GetDefaultAudioRouting() != 0xff)
            APISetAudioRouting(nvramData.audio_routing);

        /* set the offset with core */
        offset_minutes = nvramData.local_time_offset;
        APISetLocalTimeOffsetSeconds(((LONG)offset_minutes*60));

#ifndef FEATURE_UNIFIED_PROFILE_SUPPORT
        /* In case of unified profile support, setting of netowrk id should be done
           only after the installation mode (Hybrid / pure-IP / IPMC) is selected*/
        if (nvramData.broadcaster_network_id != 0)
        {
            APISetNetworkId(nvramData.broadcaster_network_id);
        }
        status = CLIENT_GetTestNetworkId(&second_nw_id);

        if (status == OK)
        {
            if (nvramData.broadcaster_network_id != second_nw_id)
            {
                status = APISetNetworkId(second_nw_id);
                EPGE_DBG(("InitGeneralSettingsInCore[APISetNetworkId status=%d] ",status));
            }
        }
        status = CLIENT_GetBroadcasterNetworkIdList(&nw_ids, &no_of_nw_ids);
        if (status == OK)
        {
            for(count = 0; count < no_of_nw_ids; count++)
            {
                EPGE_DBG(("InitGeneralSettingsInCore : nw_ids=%d",nw_ids[count]));
                if (nvramData.broadcaster_network_id != nw_ids[count])
                {
                    /* Currently APISetNetworkId() is supports for 2 n/w id. Even if 3 n/w ids are registered
                    it will work as expected but 3rd id will be ignored.*/
                    status = APISetNetworkId(nw_ids[count]);
                    EPGE_DBG(("InitGeneralSettingsInCore[APISetNetworkId status=%d] ",status));
                }
            }
        }
#endif

        if (CheckFrontEndType(SATELLITE_FRONTEND) == TRUE)
        {
            /* lnb mode equal to device id + 1*/
            lnb_mode = (nvramData.satcr_mode & BYTE_LOWER_NIBBLE) + 1;
            if (SATCR_DEVICE_1 == lnb_mode || SATCR_DEVICE_2 == lnb_mode)
            {
                APISetDiSEqCSwitchMode(SWITCH_MODE_SATCR);
            }
#ifdef FEATURE_SWM_SUPPORT
            else if (SWM == lnb_mode)
            {
                APISetDiSEqCSwitchMode(SWITCH_MODE_FTM);
            }
#endif /* FEATURE_SWM_SUPPORT */
            else if (lnb_mode == SUPER_SATCR_EN50607)
            {
                APISetDiSEqCSwitchMode(SWITCH_MODE_EN50607);

                status = ENGAPIStorageGetSatCrUBConfigSet(&satcr_ub_config_set);
                if((status == OK) && (0 != satcr_ub_config_set))
                {
                    status = APISetSatCRUserBandConfigType(((ULONG)satcr_ub_config_set));
                }
            }
            else
            {
                if (nvramData.num_of_lnb_config == 1)
                {
                    APISetDiSEqCSwitchMode(SWITCH_MODE_NONE);
                }
                else
                {
                    APISetDiSEqCSwitchMode(SWITCH_MODE_DISEQC);
                }
            }
        }

        /* Set the Active IR unit protocol with core */
        APISetActiveIRUnit(nvramData.active_ir_unit);
        /* Enable the TV Remote control */
        APIEnableIRReceiverPower(nvramData.remote_tv_enabled);


        if (is_setup_done)
        {
            aspect_ratio = nvramData.display_type>>ASPECT_RATIO_SHIFT;

            if ( (nvramData.display_type & DISPLAY_FORMAT_MASK) < DISPLAY_MODE_LAST_VALUE )
            {
                status = SYSTEM_MapDisplayModeTypeToDisplayFormatType((DisplayModeType)
                    (nvramData.display_type & DISPLAY_FORMAT_MASK), &disp_format_type);
            }
            else
            {
                disp_format_type = (DisplayFormatType)(nvramData.display_type & DISPLAY_FORMAT_MASK);
                status = OK;
            }
        }
        else
        {
            DisplayModeType display_mode_type;

            aspect_ratio = CLIENT_DefaultAspectRatio();
            display_mode_type = (DisplayModeType) CLIENT_GetDefaultVideoDisplayMode();

            if (display_mode_type < DISPLAY_MODE_LAST_VALUE )
            {
                status = SYSTEM_MapDisplayModeTypeToDisplayFormatType(display_mode_type,&disp_format_type);
            }
            else
            {
                disp_format_type = (DisplayFormatType)display_mode_type;
                status =OK;
            }
        }

        if (status == OK)
        {
            for (i=0; i<video_output_groups.num_video_out_groups; i++)
            {
                if (video_output_groups.video_out_group[i].video_out_group_type == STANDARD_DEFINITION)
                {
                    status =  ENGAPISystemSetAspectRatioDisplayFormat(video_output_groups.video_out_group[i].video_out_group_id,
                        aspect_ratio,disp_format_type);
                    break;
                }
            }
        }

        status =  STORAGE_API_GetGeneralSettingsEx(&nvram_data_ex);

        if (status == OK)
        {
            status |= APISetSubtitleUserPref(nvram_data_ex.subtitle_preference, XCONNECTION_INVALID);

            /* Updating the subtitle type preference */
            status |= APISetSubtitleTypePreference(nvram_data_ex.subtitle_type_preference);
        }
        else
        {
            /* Setting the default values when NVRAM item general settings ex not present */

            /* Initialize with enable subtitle at bootup */
            status = APISetSubtitleUserPref(PREF_ENABLE_SUBTITLE, XCONNECTION_INVALID);

            /* Updating the default subtitle type preference */
            status = APISetSubtitleTypePreference(CLIENT_GetSubtitleTypePreference());
        }
    }
    else
    {
        status = PERSISTENTSTORE_DATA_NOT_AVAILABLE;
    }
}

#ifdef FEATURE_HDSUPPORT
static void InitHDSettings()
{
    STATUS              status              = ERROR ;
    NVRAM_HD_SETTINGS   nvram_hd_settings   = {0}   ;

    PERSISTENT_HD_CONTROL persistent_hd_control = {0};
    PERSISTENT_HD_PORT    persistent_hd_port    = {{0}};
    BOOLEAN               is_setup_done               = FALSE;
    BOOLEAN               is_enable_hdmi_service      = TRUE;
    BOOLEAN               is_hdmi_hot_plug            = TRUE;
    UBYTE aspect_ratio;
    UBYTE display_format;

#ifdef FEATURE_HDMI_ENABLER
    BOOLEAN               hdmi_service_authorized_bit = FALSE;
#endif /* FEATURE_HDMI_ENABLER */
    is_setup_done = ENGAPIStorageIsSetupDone();

#ifdef FEATURE_HDMI_ENABLER
    is_hdmi_hot_plug = VIDEOGUARD_IsHDMIHotPlug();
    hdmi_service_authorized_bit = VIDEOGUARD_ReadHDMIServiceAuthorizedBit();
    VIDEOGUARD_UpdateHDMIServiceAuthorizedStatus(hdmi_service_authorized_bit);
    is_enable_hdmi_service = VIDEOGUARD_IsEnableHDMIService();
#endif /* FEATURE_HDMI_ENABLER */

    if (((FALSE == is_setup_done) && (TRUE == is_hdmi_hot_plug)) ||
        ((TRUE == is_setup_done) && (TRUE == is_enable_hdmi_service)))
    {
        status =  STORAGE_API_GetHDSettings(&nvram_hd_settings);
        if (OK == status)
        {
            FillHDPortFromNVHDsettings(&persistent_hd_port, &nvram_hd_settings);

            STORAGE_SetHDValuesToCore(&persistent_hd_port);

            persistent_hd_control.screen_horizontal_offset = nvram_hd_settings.screen_horizontal_offset;
            persistent_hd_control.screen_vertical_offset   = nvram_hd_settings.screen_vertical_offset;

            status |= HIDEF_SetHDControlPropertiesWithCore(&persistent_hd_control);
        }
    }
    else
    {
        EPGE_DBG(("HDMI Not Enabled"));
    }

    if (is_setup_done)
    {
        aspect_ratio = nvram_hd_settings.aspect_ratio;
        display_format = nvram_hd_settings.display_format;
    }
    else
    {
        aspect_ratio = CLIENT_GetHdAspectRatio();
        display_format = CLIENT_GetHdDisplayFormat();
    }
    status |= ENGAPIHIDEFSetAspectRatioDisplayFormat(aspect_ratio,display_format);
    status |= HIDEF_SetConstrainImageSizePortWithCore();
    EPGE_DBG(("InitHDSettings::HIDEF_SetConstrainImageSizePortWithCore status[%d]",status));
    EPGE_DBG(("InitHDSettings status[%d]",status));
}

static void FillHDPortFromNVHDsettings(_out_ PERSISTENT_HD_PORT *hd_port,
    _in_ NVRAM_HD_SETTINGS *nvram_hd_settings)
{
    hd_port->port_type         = nvram_hd_settings->port_type;
    hd_port->aspect_ratio       = nvram_hd_settings->aspect_ratio  ;
    hd_port->display_format     = nvram_hd_settings->display_format;
    hd_port->active_video_mode  = nvram_hd_settings->active_video_mode;
    memcpy(hd_port->pref_res, nvram_hd_settings->pref_res, EPGE_NV_MAX_USER_VIDEO_MODES);
}

static STATUS SetSDValuesToCore(void)
{
    STATUS status = ERROR;
    BOOLEAN enable = FALSE;
    USHORT port_list = 0;
    NVRAM_ACTIVE_VIDEO_OUTPUT_PORT av_output_port = {0};

    status = APIGetAVOutputPorts(&port_list);

    if (OK == status)
    {
        if (port_list & SD_PORT_BITMASK)
        {
            status = STORAGE_API_GetActiveVideoOutputPorts(&av_output_port);
            if (OK == status)
            {
                enable = (av_output_port.port_mask & SD_PORT_BITMASK) ? TRUE : FALSE;
                status = APIEnableAVOutputPort(SD_AV_PORT, enable);
            }
            EPGE_DBG(("SetSDValuesToCore:APIEnableAVOutputPort: status = %d",status));
        }
    }
    EPGE_DBG(("SetSDValuesToCore: status = %d",status));
    return status;
}

#endif /* FEATURE_HDSUPPORT */

static void InitSATCRConfig()
{
    STATUS status = ERROR;
    USHORT idx = 0;
    USHORT nvram_index = 0;
    USERBAND_CONFIG userband_config = {0};

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    for(idx = 0; idx < EPGE_NV_SATCR_CONFIG ; idx ++)
#endif
    {
    for(nvram_index = 0; nvram_index < EPGE_MAX_NUM_TUNERS; nvram_index++)
    {
        /* Get the ActiveUserband for tuner 1 */
            status = ENGAPIStorageGetActiveUserbandInfo(nvram_index, &userband_config, idx);
            if (status == OK)
            {
                STORAGE_SetSatCRUserBandInfo (nvram_index, &userband_config, idx);
            }
        }
    }
}

/*  Initialise the AUDIO CONTROL [AUDIO DELAY] when every box restart */
static void InitAudioControl(DIGITAL_AUDIO_DEVICE audioDeviceType)
{
    STATUS status = ERROR;
    NVRAM_AUDIO_CONTROL nvram_audio_control = {0};

    status =  STORAGE_API_GetAudioControl(&nvram_audio_control,(USHORT)audioDeviceType);
    if (status == OK)
    {
        status =  STORAGE_API_SetAudioOutputDelay(audioDeviceType,
            (nvram_audio_control.audio_delay) * NVRAM_AUDIO_DELAY_CONVERSION_UNIT);
    }
}

#ifdef FEATURE_DUAL_SATCR
/* Get the port number to configure LNBs . Currently, only in case of SATCRs each LNB will
have different port numbers. In others case, its always Zeroth port number*/
static USHORT GetLNBConfigPortNumber(_in_ USHORT nvram_index )
{
    STATUS status = ERROR;
    USHORT idx = 0;
    USHORT port_no = 0;
    USHORT max_port = EPGE_NV_MAX_PORT;
    STORAGE_NETWORK_CONNECTION_PATH nv_config ;

    memset(&nv_config, 0, (sizeof(STORAGE_NETWORK_CONNECTION_PATH)));

    EPGE_DBG(("GetLNBConfigPortNumber(): nvram_index = %u",nvram_index));

    status = STORAGE_GetNetworkConnectionPath(&nv_config, nvram_index);

    /*If status is ERROR, it means : project does not required to save port information in NvRAM. So by default port zero will be returned.*/
    EPGE_DBG(("GetLNBConfigPortNumber: status = %u",status));

    if(OK == status)
    {
        for(idx = 0; idx < max_port; idx++)
        {
            /*In case of SATCR, port and LNB has to be mapped. Lnb index is the port number*/
            EPGE_DBG(("GetLNBConfigPortNumber: switch_mode = %u, LNB_MODE = %u ",nv_config.port_info[idx].connection_type,LNB_MODE(nv_config.port_info[idx].connection_type)));

            if((LNB_MODE(nv_config.port_info[idx].connection_type) == SATCR_DEVICE_1)
                || (LNB_MODE(nv_config.port_info[idx].connection_type) == SATCR_DEVICE_2))
            {
                /* Set the port to which LNB is being configured. lnb index is the port number*/
                port_no = idx;
                break;
            }
         }
    }

    EPGE_DBG(("GetLNBConfigPortNumber: port_no = %u",port_no));
    return port_no ;
}
#endif

/* Initialize the LNB extended values to Core on every boot up if project has multiple LNB supported */
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT

static void InitLNBConfigSettings()
{
    USHORT nvram_index = 0;
    STATUS status = ERROR ;
    USHORT max_num = 0;
    NVRAM_NETWORK_INFO nv_network_info = {0};
    NVRAM_NETWORK_CONFIG nv_network_config = {0};
    NVRAM_LNB_CONFIG nv_lnb_config = {0} ;
    LNB_CONFIG_EX lnb_config       = {0};
    USHORT port_no = 0;
#ifdef FEATURE_DUAL_SATCR
    NETWORK_CONFIG config = {0};
#endif
    BOOLEAN is_super_lnb_mode = FALSE;
    STATUS temp_status = ERROR;
    LNB_CONFIG_EX def_lnb_config = {0};
    ULONG sw_point = 0;

    EPGE_DBG(("InitLNBConfigSettings()"));

    /* Check if its a satellite box, then perform the default LNB config */
    max_num = EPGE_NV_MAX_NETWORK_INFO;

    if (CheckFrontEndType(SATELLITE_FRONTEND) == TRUE)
    {
        temp_status = STORAGE_IsSuperLNBModeActive(&is_super_lnb_mode);

        for (nvram_index=0; nvram_index < max_num ; nvram_index++)
        {
            status =  STORAGE_API_GetNetworkConfig(&nv_network_config, nvram_index);

            status |=  STORAGE_API_GetLNBConfig(&nv_lnb_config, nvram_index);

            status |=  STORAGE_API_GetNetworkInfo(&nv_network_info, nvram_index);

            if (status == OK)
            {
                if ((OK == temp_status) && (TRUE == is_super_lnb_mode))
                {
                    temp_status = CLIENT_GetClientLnbConfigByIndex(nvram_index, &def_lnb_config);

                    if (OK == temp_status)
                    {
                        lnb_config.lo1 = def_lnb_config.lo1;

                        sw_point = CLIENT_GetUserDefinedDcssSwitchPoint();

                        if( sw_point != 0 )
                        {
                            lnb_config.lo2 = def_lnb_config.lo1;
                            lnb_config.sw_point = sw_point;
                        }
                        else
                        {
                            lnb_config.lo2 = def_lnb_config.lo2;
                            lnb_config.sw_point = def_lnb_config.sw_point;
                        }

                        lnb_config.lo3 = def_lnb_config.lo3;
                        lnb_config.invert = def_lnb_config.invert;
                        lnb_config.polarisation_mode = def_lnb_config.polarisation_mode;
                        lnb_config.lnb_type = LNB_TYPE_UNIVERSAL;
                        lnb_config.lnb_22khz_tone = def_lnb_config.lnb_22khz_tone;
                    }
                }
                else
                {
                    lnb_config.lo1 = nv_lnb_config.lo1;
                    lnb_config.lo2 = nv_lnb_config.lo2;
                    if(EPGE_NV_LNB_CONFIG_SIZE >= 3)
                    {
                    memcpy((const void *)&(lnb_config.lo3),(void *)&nv_lnb_config.extended_info[1],sizeof(USHORT));
                    }
                    lnb_config.lnb_type= nv_lnb_config.extended_info[0];
                    lnb_config.sw_point = nv_lnb_config.sw_point;
                    lnb_config.invert = (nv_lnb_config.flag & NV_FLAG_INVERT_MASK) ? TRUE : FALSE;
                    lnb_config.polarisation_mode = (POLARISATION_MODES)((nv_lnb_config.flag
                        & NV_FPROP_POLARISATION_MASK) >> NV_POLARISATION_BIT_POS);
                    lnb_config.lnb_22khz_tone = nv_lnb_config.lnb_22khz_tone;
                }

#ifdef FEATURE_DUAL_SATCR
                port_no = GetLNBConfigPortNumber(nvram_index);
#elif COEXIST_SATCR4UB_AND_SATCR24UB
                port_no = GetPortNumberBasedOnSatCRMode();
#endif
                EPGE_DBG(("InitLNBConfigSettings: PORT_NUMBER = %u",port_no));
                if(FALSE == CLIENT_IsLnb22KHzToneEnabled() ||
                   ((TRUE == IsSuperLNBModeActive()) && (SUPER_LNB_DEVICE == CLIENT_GetLnbDeviceToDisable22KHzTone())))
                {
                    APISet22KHzTone(FALSE);
                }
                else
                {
                    /*Set 22KHz tone value to TRUE which is core default value, when LNB mode is other than SUPER_LNB_DEVICE.
                     It is done because in above if case in case of SUPER_LNB_DEVICE, 22Khz tone value was
                     changed to FALSE */
                    APISet22KHzTone(TRUE);
                }
 
                status =  STORAGE_API_SetLNBConfigEx(nvram_index, &lnb_config,
                    nv_network_config.tuning_data.network.satellite.orbital_position,
                    nv_network_config.tuning_data.network.satellite.west_east_flag,
                    nv_network_info.diseqc_mode,port_no);

                EPGE_DBG(("InitLNBConfigSettings: STORAGE_API_SetLNBConfigEx : nvram_index = %u, lol = %u, lo2 = %u,lo3 = %u,lnb_type = %u, sw_point = %u, invert = %u, pol = %u, Orb = ox%x, WE = %u, Diseq = %u, satcr_no = %u, 22khz_tone = %u",nvram_index,
                    lnb_config.lo1,
                    lnb_config.lo2,
                    lnb_config.lo3,
                    lnb_config.lnb_type,
                    lnb_config.sw_point,
                    lnb_config.invert,
                    lnb_config.polarisation_mode,
                    nv_network_config.tuning_data.network.satellite.orbital_position,
                    nv_network_config.tuning_data.network.satellite.west_east_flag,
                    nv_network_info.diseqc_mode,
                    port_no,
                    lnb_config.lnb_22khz_tone));

                port_no = 0;

                EPGE_DBG(("InitLNBConfigSettings: STORAGE_API_SetLNBConfigEx status = %d ",
                    status));
            }
        }
        STORAGE_API_ResetNonActiveConfigLNBExToNoneWithCore();
    }
}

#else

static void InitLNBConfigSettings()
{
    USHORT                  nvram_index         = 0;
    STATUS                  status              = ERROR;
    USHORT                  max_num             = 0;
    NVRAM_NETWORK_INFO      nv_network_info     = {0};
    NVRAM_NETWORK_CONFIG    nv_network_config   = {0};
    NVRAM_LNB_CONFIG        nv_lnb_config       = {0};
    USHORT                  port_no             = 0;
    LNB_CONFIG_EX           lnb_config          = {0};
    BOOLEAN                 is_super_lnb_mode   = FALSE;
    STATUS                  temp_status         = ERROR;
    LNB_CONFIG_EX           def_lnb_config      = {0};
    ULONG   sw_point = 0;

    EPGE_DBG(("InitLNBConfigSettings()"));

    /* Check if its a satellite box, then perform the default LNB config */
    max_num = EPGE_NV_MAX_NETWORK_INFO;

    if (CheckFrontEndType(SATELLITE_FRONTEND) == TRUE)
    {
        temp_status = STORAGE_IsSuperLNBModeActive(&is_super_lnb_mode);

        for (nvram_index=0; nvram_index < max_num ; nvram_index++)
        {

            status =  STORAGE_API_GetNetworkConfig(&nv_network_config, nvram_index);
            status |=  STORAGE_API_GetLNBConfig(&nv_lnb_config, nvram_index);
            status |=  STORAGE_API_GetNetworkInfo(&nv_network_info, nvram_index);

            if(status == OK)
            {
                if ((OK == temp_status) && (TRUE == is_super_lnb_mode))
                {
                    temp_status = CLIENT_GetClientLnbConfigByIndex(nvram_index, &def_lnb_config);

                    if (OK == temp_status)
                    {
                        lnb_config.lo1 = def_lnb_config.lo1;

                        sw_point = CLIENT_GetUserDefinedDcssSwitchPoint();

                        if( sw_point != 0 )
                        {
                            lnb_config.lo2 = def_lnb_config.lo1;
                            lnb_config.sw_point = sw_point;
                        }
                        else
                        {
                            lnb_config.lo2 = def_lnb_config.lo2;
                            lnb_config.sw_point = def_lnb_config.sw_point;
                        }

                        lnb_config.invert = def_lnb_config.invert;
                        lnb_config.polarisation_mode = def_lnb_config.polarisation_mode;
                        lnb_config.lnb_type = LNB_TYPE_UNIVERSAL;
                    }
                }
                else
                {
                    lnb_config.lo1 = nv_lnb_config.lnb.lo1;
                    lnb_config.lo2 = nv_lnb_config.lnb.lo2;
                    lnb_config.sw_point = nv_lnb_config.lnb.sw_point;
                    lnb_config.invert = nv_lnb_config.lnb.invert;
                    lnb_config.polarisation_mode = nv_lnb_config.lnb.polarisation_mode;
                }
                status =  STORAGE_API_SetLNBConfigEx(nvram_index, &lnb_config,
                    nv_network_config.tuning_data.network.satellite.orbital_position,
                    nv_network_config.tuning_data.network.satellite.west_east_flag,
                    nv_network_info.diseqc_mode, port_no);

                EPGE_DBG(("InitLNBConfigSettings: STORAGE_API_SetLNBConfigEx status = %d ", status));
            }

        }
        STORAGE_API_ResetNonActiveConfigLNBExToNoneWithCore();
    }
}
#endif

static void InitTunerLoopThroughStatusInCore()
{
    STATUS status =  ERROR;
    NVRAM_LNB_CONNECTION_CONFIG nv_lnb_connection_config = {0};

    /* Tuner loop through status is maintained as a LNB Connection Config. Extract it from Nvram
        and set it with Core on every boot up*/
    status = STORAGE_API_GetLNBConnectionConfig(&nv_lnb_connection_config);
    if (OK == status)
    {
        APISetCoreConfigParam(TUNER_LOOP_THROUGH_STATUS,(TAG)((ULONG)nv_lnb_connection_config.are_tuners_looped));
    }
}
static STATUS InitDolbySettings(DIGITAL_AUDIO_DEVICE audioDeviceType)
{
    STATUS status = ERROR;
    NVRAM_DOLBY_DIGITAL_SETTINGS dolby_digital_settings_curr = {0};
    NVRAM_DOLBY_DIGITAL_SETTINGS dolby_digital_settings_prev = {0};
    DIGITAL_AUDIO_OUTPUT_FORMAT audioDeviceSupport = DIGITAL_AUDIO_FORMAT_NO_SUPPORT;

    status =  STORAGE_API_GetDolbyDecoderSupport(audioDeviceType,
        &f_isDolbyDecoderPresent,
        &audioDeviceSupport, &f_opModeSwitching);

    if (audioDeviceType == DIGITAL_AUDIO_DEVICE_IEC958)
    {
        f_iec958Support = audioDeviceSupport;
    }
    else if (audioDeviceType == DIGITAL_AUDIO_DEVICE_HDMI)
    {
        f_hdmiSupport = audioDeviceSupport;
    }

    if (status == OK)
    {
        status =  STORAGE_API_GetDolbyDigitalSettings(&dolby_digital_settings_prev,
            (USHORT)audioDeviceType);

        if (!f_isDolbyDecoderPresent && audioDeviceSupport == DIGITAL_AUDIO_FORMAT_NO_SUPPORT)
        {
            dolby_digital_settings_curr.dolbyDigitalEnableStatus = DD_NEVER;
        }
        else
        {
            dolby_digital_settings_curr._inuse_and_checksum = dolby_digital_settings_prev._inuse_and_checksum;
            dolby_digital_settings_curr.dolbyDigitalEnableStatus = dolby_digital_settings_prev.dolbyDigitalEnableStatus;
            dolby_digital_settings_curr.dolbyDigitalOperationalMode = dolby_digital_settings_prev.dolbyDigitalOperationalMode;
            dolby_digital_settings_curr.audioOutputPreference = dolby_digital_settings_prev.audioOutputPreference;

            /* CQ ULive01130557- dolbyDigitalOperationalMode of Dolby Settings in box,
               to be set with core only for the dolby settings of IEC958.
               This is because in NVRAM, the Dolby settings of IEC958 are stored */

            if (audioDeviceType == DIGITAL_AUDIO_DEVICE_IEC958)
            {
                if (!f_isDolbyDecoderPresent || f_opModeSwitching == OPMODE_SWITCHABLE_NONE)
                {
                    dolby_digital_settings_curr.dolbyDigitalOperationalMode = OPMODE_SWITCHABLE_NONE;
                }

                status |= APISetDolbyDigitalOperationalMode(
                    (DOLBYDIGITAL_OPMODE)dolby_digital_settings_curr.dolbyDigitalOperationalMode);
            }
        }

        if (audioDeviceSupport != DIGITAL_AUDIO_FORMAT_NO_SUPPORT)
        {
            status |=  STORAGE_API_SetAudioOutputPreference(audioDeviceType,
                dolby_digital_settings_curr.audioOutputPreference);
        }

        /* CQ ULive01130557- dolbyDigitalEnableStatus of Dolby Settings in box,
           to be set with core only for the dolby settings of IEC958.
           This is because in NVRAM, the Dolby settings of IEC958 are stored */
        if (audioDeviceType == DIGITAL_AUDIO_DEVICE_IEC958)
        {
            status |=  APISetDolbyDigitalEnableStatus((DOLBYDIGITAL_STATUS)dolby_digital_settings_curr.dolbyDigitalEnableStatus);
        }

        if ((dolby_digital_settings_prev.dolbyDigitalEnableStatus != dolby_digital_settings_curr.dolbyDigitalEnableStatus) ||
           (dolby_digital_settings_prev.dolbyDigitalOperationalMode != dolby_digital_settings_curr.dolbyDigitalOperationalMode) ||
           (dolby_digital_settings_prev.audioOutputPreference != dolby_digital_settings_curr.audioOutputPreference))
        {
            status =  STORAGE_API_PutDolbyDigitalSettings(&dolby_digital_settings_curr,(USHORT)audioDeviceType);
        }
    }

    return status;
}

/*  Initialise the UserMonitoringSettings on every box restart */
static STATUS InitUserMonitoringSettings(void)
{
    STATUS status = ERROR;

    status = USERMONITORING_UpdateUserMonitoringControl();
    if (status != OK)
    {
        EPGE_ERROR_DBG((" InitUserMonitoringSettings failed status[%d]", status));
    }
    return status;
}


#ifdef FEATURE_IP_SUPPORT
/* During bootup set the PAS ans SNTP server infromation (server name and port number)
 * with MSP and core respectively. The server information will available in NVRAM
 */
static void InitOCTServerInfo(void)
{
    STATUS status = ERROR;
#ifdef FEATURE_IP_PDL
    status = ENGAPIIPSetPASServerInformation();
    EPGE_DBG(("InitOCTServerInfo : ENGAPIIPSetPASServerInformation status = 0x%x ", status));
    status = ENGAPIIPSetSNTPServerInformation();
    EPGE_DBG(("InitOCTServerInfo : ENGAPIIPSetSNTPServerInformation status = 0x%x  ", status));
#endif
    status = ENGAPIIPSetSCGWServerInformation();
    EPGE_DBG(("InitOCTServerInfo : ENGAPIIPSetSCGWServerInformation status = 0x%x  ", status));
#ifdef FEATURE_REMOTEDIAG_PANORAMA
    status = ENGAPIIPSetRemoteDiagServersInfo();
    EPGE_DBG(("InitOCTServerInfo : ENGAPIIPSetRemoteDiagServersInfo status = 0x%x  ", status));
#endif

#ifdef FEATURE_VOICE_COMMAND
    status = ENGAPIIPSetVCPWSServerInformation();
    EPGE_DBG(("InitOCTServerInfo : ENGAPIIPSetVCPWSServerInformation status = 0x%x  ", status));
#endif /*FEATURE_VOICE_COMMAND*/

#ifdef FEATURE_DUPM_SUPPORT
    UPM_SetServerInformation();
    EPGE_DBG(("InitOCTServerInfo: Called UPM_SetServerInformation"));
#endif /* FEATURE_DUPM_SUPPORT */

#ifdef FEATURE_ENABLE_ABR_SESSION_MANAGEMENT
    IP_PRMSetServerInformation();
    EPGE_DBG(("InitOCTServerInfo: Called IP_PRMSetServerInformation."));
#endif
#ifdef FEATURE_MULTIDRM_SUPPORT
    IP_MDRMSetServerInformation();
    EPGE_DBG(("Called IP_MDRMSetServerInformation."));
#endif
#ifdef FEATURE_SYSTEM_HEALTH_REPORT
    status = ENGAPIIPSetOCTServerInformationEx(SERVER_TYPE_CSR);
#endif /* FEATURE_SYSTEM_HEALTH_REPORT */
}

#endif /*FEATURE_IP_SUPPORT*/

/* Initializes the Pin Control values to Core on boot up */
static void InitPinControl(void)
{
    STATUS            status        = ERROR;
    GCA_STATUS        gca_status    = ERROR;
    NVRAM_PIN_CONTROL pin_control   = {0};
    USHORT nv_index = 0;

    status =  STORAGE_API_GetPinControlNvIndex(PIN_TYPE_CARD, &nv_index);
    EPGE_DBG(("InitPinControl: After GetPinControlNvIndex():: status[%d]", status));
    if (status == OK)
    {
        status =  STORAGE_API_GetPinControl(nv_index, &pin_control);
    }
    else
    {
        status = CLIENT_GetDefaultPinControl(&(pin_control.num_tries_left), &(pin_control.num_time_left));
    }

    if (status == OK)
    {
        EPGE_DBG(("InitPinControl: Before APICaSetSafetyPreferences()::num_tries_left[%d] "
            "num_time_left[%d]", pin_control.num_tries_left, pin_control.num_time_left));
        gca_status = APICaSetSafetyPreferences((USHORT)CA_SAFETY_PREFERENCE_FLAG,
            pin_control.num_tries_left, (pin_control.num_time_left * SECONDS_PER_MINUTE));

        EPGE_DBG(("InitPinControl: After APICaSetSafetyPreferences():: status[%d]", gca_status));
    }
    else
    {
        EPGE_DBG(("InitPinControl:: Inititialization failed !!!"));
    }
}

/*Method initialize the front end type value and also sets the same values with CORE. If NVRAM
structure is used by project then it initializes the value in NVRAM else it reads the entry point type
value from client configuration and set the corresponding front end type with CORE. */
static void InitFrontEndType(void)
{
    STATUS status = ERROR;
    USHORT num_of_front_end = 0;
    ULONG front_end_types[MAX_SUPPORTED_FRONT_ENDS] = {0};

    if (EPGE_NV_ENABLE_FRONT_END_TYPE > 0)
    {
        status = ENGAPIStorageGetFrontEndTypes(front_end_types, &num_of_front_end);
    }
    else
    {
        front_end_types[0] = TRANSPORTSTREAM_GetFrontEndTypeFromEntryPointType(
            CLIENT_EntryPointType());
        num_of_front_end = 1;
    }

    status = APISetFrontEndTypes((FRONTEND_TYPE *)front_end_types, (UBYTE)num_of_front_end);
    EPGE_DBG(("InitFrontEndType status = %d", status));
}

#ifdef FEATURE_UNIFIED_PROFILE_SUPPORT
static void InitInstallationMode(void)
{
    USHORT installation_mode = INVALID_MODE;

    if ( OK == ENGAPIStorageGetInstallationMode(&installation_mode) )
    {
        if(installation_mode != INVALID_MODE)
        {
            APISetInstallationMode(installation_mode);
            UpdateNetworkIdForInstalledMode(installation_mode);
            SetDHCPVendorClassId(installation_mode);
            APISetHybridFdcaCombination(installation_mode);
        }
    }
}

static void SetDHCPVendorClassId(USHORT installation_mode)
{
    DHCP_VENDOR_CLASS_ID_INFO dhcp_Vendor_Class = {{0}};

    CLIENT_GetDhcpVendorClassId(&dhcp_Vendor_Class,installation_mode);
    SetConfig_DhcpOption60InReqBasedOnIfaceName(dhcp_Vendor_Class.dhcp_Vendor_class_id, dhcp_Vendor_Class.nw_iface_name);
}

static void UpdateNetworkIdForInstalledMode (USHORT installation_mode)
{
    STATUS status = ERROR;
    USHORT *nw_ids = NULL;
    UBYTE  no_of_nw_ids = 0;
    UBYTE  count = 0;
    NVRAM_GENERAL_SETTINGS  nvramData       = {0};

    if(IPMC_OTT_MODE == installation_mode)
    {
        status =  STORAGE_API_GetGeneralSettings(&nvramData);
        EPGE_DBG(("UpdateNetworkIdForInstalledMode : STORAGE_API_GetGeneralSettings status =%d",status));
        if(status == OK)
        {
            /* For multicast profile (IPMC), broadcaster_network_id should be set to 0 */
            /* For multicast profile (IPMC), APISetNetworkId is not needed as this is applicable
               only for SAT and FTA services that are not relevant for IPMC profile */
            if(nvramData.broadcaster_network_id != 0)
            {
                nvramData.broadcaster_network_id = 0;
                status =  STORAGE_API_PutGeneralSettings (&nvramData);
                EPGE_DBG(("UpdateNetworkIdForInstalledMode : STORAGE_API_PutGeneralSettings status =%d",status));
            }
        }
    }
    else
    {
        /* Broadcaster_network_id for SAT is already set in NVRAM for by default (NvReset_GeneralSettings) and
           so no overriding is required here (overriding in NVRAM is needed only for IPMC FTI case).
           For non-IPMC case, it is enough just to set the proper Network Ids */
        status = CLIENT_GetBroadcasterNetworkIdList(&nw_ids, &no_of_nw_ids);
        if (status == OK)
        {
            for(count = 0; count < no_of_nw_ids; count++)
            {
                EPGE_DBG(("UpdateNetworkIdForInstalledMode : nw_ids=%d",nw_ids[count]));
                /* Currently APISetNetworkId() is supports for 2 n/w id. Even if 3 n/w ids are registered
                it will work as expected but 3rd id will be ignored.*/
                status = APISetNetworkId(nw_ids[count]);
                EPGE_DBG(("UpdateNetworkIdForInstalledMode[APISetNetworkId status=%d] ",status));
            }
        }
    }
}

static void FindInstallationModebasedonDelTagAndFEtype(void)
{
    USHORT installation_mode_based_on_FE_Deltag = INVALID_MODE;
    DLD_FDCA_INFO fdca_info = {0};
    USHORT num_of_front_end = 0;
    ULONG front_end_types[MAX_SUPPORTED_FRONT_ENDS] = {0};
    NVRAM_INSTALLATION_MODE  nv_mode_installed = {0};
    STATUS nv_status = ERROR;

    /* This is applicable only for roll forward scenarios and not FTI scenario */
    if(ENGAPIStorageIsSetupDone() == TRUE)
    {
        nv_status = STORAGE_API_GetInstallationMode(&nv_mode_installed);

        if (OK != nv_status)
        {
            EPGE_ERROR_DBG(("FindInstallationModebasedonDelTagAndFEtype failed to read the installation mode"));
        }

        /* If the installation mode is INVALID, then detect the mode and write in NVRAM */
        if((OK == nv_status) && (INVALID_MODE == nv_mode_installed.installation_mode))
        {
            /*In Roll forward scenario, we need to know in which mode STB was running before so, to identify the STB mode,
              we use front end type set in NVRAM & delivery tag set in FDCA */
            ENGAPIStorageGetFrontEndTypes(front_end_types, &num_of_front_end);
            ENGAPIDiagnosticsGetLoaderDeliveryDescriptor(FDCA_INFO_FROM_NVRAM, &fdca_info);

            if ( 0x02 == num_of_front_end)
            {
                if ((SATELLITE_FRONTEND == front_end_types[1] && IP_FRONTEND == front_end_types[0]) && (SATELLITE_DELIVERY_TAG == fdca_info.fdca.delivery_desc.tag))
                {
                    installation_mode_based_on_FE_Deltag =  SAT_OTT_MODE;
                }
            }
            else
            {
                if ((IP_FRONTEND == front_end_types[0]) && (IP_DELIVERY_TAG == fdca_info.fdca.delivery_desc.tag))
                {
                    installation_mode_based_on_FE_Deltag = IPMC_OTT_MODE;
                }
                else if ((IP_FRONTEND == front_end_types[0]) && (SATELLITE_DELIVERY_TAG == fdca_info.fdca.delivery_desc.tag))
                {
                    installation_mode_based_on_FE_Deltag = IP_MODE;
                }
            }

            if ( installation_mode_based_on_FE_Deltag != nv_mode_installed.installation_mode)
            {
                nv_mode_installed.installation_mode = installation_mode_based_on_FE_Deltag;
                nv_status = STORAGE_API_PutInstallationMode(&nv_mode_installed);

                if (OK != nv_status)
                {
                    EPGE_ERROR_DBG(("FindInstallationModebasedonDelTagAndFEtype failed to write the installation mode"));
                }
            }
        }
    }
}

#endif /* FEATURE_UNIFIED_PROFILE_SUPPORT */

#ifdef FEATURE_AUTO_STANDBY
/*  Initialise the AUTO STANDBY SETTINGS when every box restart */
static STATUS InitAutoStandbySettings()
{
    STATUS                          status  = ERROR ;
    PERSISTENT_AUTO_STANDBY_CONTROL persistent_auto_standby_settings = {0};

    status = ENGAPIStorageGetAutoStandbyControl(&persistent_auto_standby_settings);

    if (status == OK)
    {
        status = ENGAPIAutoStandbyUpdateSettings(&persistent_auto_standby_settings);
    }

    return status;
}
#endif

static STATUS InitialiseUserProfileConfig(void)
{
    STATUS status = ERROR;
    UBYTE offset = 0;
    UBYTE num_elements = 0;
    USHORT property_index = 0;
    PROFILE_PROPERTY_INFO* property_list = NULL;

    if (CLIENT_IsUserProfileEnabled() == TRUE)
    {
        if (f_user_profile_info.settings_updated == FALSE)
        {
            /* Gets the property list from client and updates the mapping table */
            status = CLIENT_GetUserPropertyList(&num_elements,(void**)&property_list);
            if ((status == OK ) && (num_elements != 0) && (property_list != NULL) )
            {
                f_user_profile_info.property_info = property_list;
                f_user_profile_info.num_elements  = num_elements;
                for (property_index = 0 ; property_index < num_elements; property_index++)
                {
                    /* updates the offset and size of profile property in the mapping table */
                    switch (property_list[property_index].property_id)
                    {
                    case PROPERTY_ID_SURF_MODE:
                        f_user_profile_info.offset[property_index]= offset;
                        offset += USER_PROFILE_SURF_MODE_SZ;
                        EPGE_DBG(("InitialiseUserProfileConfig offset: [%d]",
                            f_user_profile_info.offset[property_index]));
                        break;

                    case PROPERTY_ID_PARENTAL_RATING:
                        f_user_profile_info.offset[property_index]= offset;
                        offset += USER_PROFILE_PARENTAL_RATING_SZ;
                        EPGE_DBG(("InitialiseUserProfileConfig offset: [%d]",
                            f_user_profile_info.offset[property_index]));
                        break;

                    case PROPERTY_ID_VIEWING_START_TIME:
                        f_user_profile_info.offset[property_index]= offset;
                        offset += USER_PROFILE_VIEWING_START_TIME_SZ;
                        EPGE_DBG(("InitialiseUserProfileConfig offset: [%d]",
                            f_user_profile_info.offset[property_index]));
                        break;

                    case PROPERTY_ID_VIEWING_DURATION:
                        f_user_profile_info.offset[property_index]= offset;
                        offset += USER_PROFILE_VIEWING_DURATION_SZ;
                        EPGE_DBG(("InitialiseUserProfileConfig offset: [%d]",
                            f_user_profile_info.offset[property_index]));
                        break;

                    case PROPERTY_ID_HOH_SUBTITLE_FLAG:
                        f_user_profile_info.offset[property_index]= offset;
                        offset += USER_PROFILE_HOH_SUBTITLE_FLAG_SZ;
                        EPGE_DBG(("InitialiseUserProfileConfig offset: [%d]",
                            f_user_profile_info.offset[property_index]));
                        break;

                    case PROPERTY_ID_SUBTITLE_LANG:
                        f_user_profile_info.offset[property_index]= offset;
                        offset += USER_PROFILE_SUBTITLE_LANG_SZ;
                        EPGE_DBG(("InitialiseUserProfileConfig offset: [%d]",
                            f_user_profile_info.offset[property_index]));
                        break;

                    case PROPERTY_ID_SUBTITLE_DISPLAY_FLAG:
                        f_user_profile_info.offset[property_index]= offset;
                        offset += USER_PROFILE_SUBTITLE_DISPLAY_FLAG_SZ;
                        EPGE_DBG(("InitialiseUserProfileConfig offset: [%d]",
                            f_user_profile_info.offset[property_index]));
                        break;

                    case PROPERTY_ID_BANNER_DISPLAY_TIMEOUT:
                        f_user_profile_info.offset[property_index]= offset;
                        offset += USER_PROFILE_BANNER_DISPLAY_TIMEOUT_SZ;
                        EPGE_DBG(("InitialiseUserProfileConfig offset: [%d]",
                            f_user_profile_info.offset[property_index]));
                        break;

                    case PROPERTY_ID_REMINDER_NOTIFICATION_TIME:
                        f_user_profile_info.offset[property_index]= offset;
                        offset += USER_PROFILE_REMINDER_NOTIFICATION_TIME_SZ;
                        EPGE_DBG(("InitialiseUserProfileConfig offset: [%d]",
                            f_user_profile_info.offset[property_index]));
                        break;

                    case PROPERTY_ID_TRICK_MODE_JUMP_DURATION:
                        f_user_profile_info.offset[property_index]= offset;
                        offset += USER_PROFILE_TRICKMODE_JUMP_DURATION_SZ;
                        EPGE_DBG(("InitialiseUserProfileConfig offset: [%d]",
                            f_user_profile_info.offset[property_index]));
                        break;

                    /* New profile property has to be added here based on customer requirement
                       in addition offset has to be incremented and assign the property value to mapping table
                    */

                    default:
                        EPGE_DBG(("InitialiseUserProfileConfig default"));
                        break;
                    }

                }
                if ((offset != 0) && (offset <= EPGE_NV_MAX_PROFILE_CONFIG_BYTES))
                {
                    f_user_profile_info.settings_updated = TRUE;
                    status = OK;
                    EPGE_DBG(("InitialiseUserProfileConfig settings_updated: [%d]",
                        f_user_profile_info.settings_updated));
                }
                else
                {
                    /*Mapping table is reset since invalid user configuartion*/
                    memset((void*)&f_user_profile_info, 0x00, sizeof(USER_PROFILE_INFO));
                    EPGE_ERROR_DBG(("InitialiseUserProfileConfig mapping table is reset "));
                }
            }
            else
            {
                EPGE_ERROR_DBG(("InitialiseUserProfileConfig:Invalid user profile configuration"));
            }
        }
        else
        {
            status = OK;
            EPGE_DBG(("InitialiseUserProfileConfig settings updated already done: [%d]",
                f_user_profile_info.settings_updated));
        }
    }
    else
    {
        EPGE_DBG(("InitialiseUserProfileConfig:UserProfile is not enabled"));
    }
    EPGE_DBG(("InitialiseUserProfileConfig status: [%d]",status));
    return status;
}

/* Gets the preference language for the given component */
STATUS STORAGE_GetPreferenceLanguage(_in_ LANG_TYPE langType,
            _in_ LANG_PREF lang_pref, _out_ ISO639* lang)
{
    STATUS  status = ERROR;
    NVRAM_SYSTEM_SETTINGS nvram_system_settings = {0};
#ifdef ENABLE_VWS_SUPPORT
    USHORT user_id = 0;
    USER active_user = {0};
    UPM_PROFILE_PREF prof_pref = {0};
#endif

    if ((lang_pref >= PREF1_LANG) && (lang_pref <= PREF3_LANG) && (lang != NULL))
    {
        status = STORAGE_API_GetSystemSettings(&nvram_system_settings);

        if (status == OK)
        {
            switch (langType)
            {
                case LANG_TYPE_AUDIO:
                    if (lang_pref == PREF1_LANG)
                    {
                        *lang = nvram_system_settings.audio_language_1;
                    }
                    else if (lang_pref == PREF2_LANG)
                    {
                        *lang = nvram_system_settings.audio_language_2;
                    }
                    else if (lang_pref == PREF3_LANG)
                    {
                        *lang = nvram_system_settings.audio_language_3;
                    }
                    break;

                case LANG_TYPE_SUBTITLE:
                    if (lang_pref == PREF1_LANG)
                    {

                        *lang = nvram_system_settings.subtitle_language_1;
#ifdef ENABLE_VWS_SUPPORT
                        if( CLIENT_IsUserProfileEnabled() == TRUE && (ENGAPIStorageIsValidUserProfileProperty(COMMIT_SUBTITLE_LANGUAGE_MASK) == TRUE) )
                        {

                            status = ENGAPIStorageGetActiveUser(&user_id);
                            if (status == OK)
                            {
                                active_user.prof_pref = &prof_pref;
                                status = ENGAPIStorageGetUser(user_id, &active_user);
                                if (status == OK)
                                {
                                    *lang = prof_pref.subtitle_lang;
                                }
                                else
                                {
                                    EPGE_ERROR_DBG(("STORAGE_GetPreferenceLanguage failed to get active user"));
                                }
                            }
                            else
                            {
                                EPGE_ERROR_DBG(("STORAGE_GetPreferenceLanguage failed to get User ID of active user"));
                            }
                        }
#endif
                    }
                    else if (lang_pref == PREF2_LANG)
                    {
                        *lang = nvram_system_settings.subtitle_language_2;
                    }
                    else if (lang_pref == PREF3_LANG)
                    {
                        *lang = nvram_system_settings.subtitle_language_3;
                    }
                    break;

                default:
                    EPGE_ERROR_DBG((" Invalid Language Type"));
                    break;
            }
        }
    }
    EPGE_DBG(("STORAGE_GetPreferenceLanguage status = %d", status));
    return status;
}

/* Set the preference language for the given component */
STATUS STORAGE_SetPreferenceLanguage(_in_ LANG_TYPE langType,
            _in_ LANG_PREF lang_pref, _in_ ISO639* lang)
{
    STATUS status = ERROR;
    SUBTITLE_INFO subt_info = {0};
    NVRAM_SYSTEM_SETTINGS nvram_system_settings = {0};

#ifdef FEATURE_AMS
    ISO639 old_lang = {{0}};
#endif
#ifdef ENABLE_VWS_SUPPORT
    USHORT user_id = 0;
    USER active_user = {0};
    UPM_PROFILE_PREF prof_pref = {0};
#endif

    if ((lang_pref >= PREF1_LANG) && (lang_pref <= PREF3_LANG) && (lang != NULL))
    {
        status = STORAGE_API_GetSystemSettings(&nvram_system_settings);

        if (status == OK)
        {
            switch (langType)
            {
            case LANG_TYPE_AUDIO:
#ifdef FEATURE_AMS
                if (lang_pref == PREF1_LANG)
                {
                    old_lang = nvram_system_settings.audio_language_1;
                }
                else if (lang_pref == PREF2_LANG)
                {
                    old_lang = nvram_system_settings.audio_language_2;
                }
                else if (lang_pref == PREF3_LANG)
                {
                    old_lang = nvram_system_settings.audio_language_3;
                }
#endif
                if (lang_pref == PREF1_LANG)
                {
                    nvram_system_settings.audio_language_1 = *lang;
                }
                else if (lang_pref == PREF2_LANG)
                {
                    nvram_system_settings.audio_language_2 = *lang;
                }
                else if (lang_pref == PREF3_LANG)
                {
                    nvram_system_settings.audio_language_3 = *lang;
                }

                status = APISetAudioPreferenceLanguage(lang_pref, lang);
                break;

            case LANG_TYPE_SUBTITLE:
#ifdef FEATURE_AMS
                if (lang_pref == PREF1_LANG)
                {
                    old_lang = nvram_system_settings.subtitle_language_1;
                }
                else if (lang_pref == PREF2_LANG)
                {
                    old_lang = nvram_system_settings.subtitle_language_2;
                }
                else if (lang_pref == PREF3_LANG)
                {
                    old_lang = nvram_system_settings.subtitle_language_3;
                }
#endif
                if (lang_pref == PREF1_LANG)
                {
#ifdef ENABLE_VWS_SUPPORT
                    if( CLIENT_IsUserProfileEnabled() == TRUE && (ENGAPIStorageIsValidUserProfileProperty(COMMIT_SUBTITLE_LANGUAGE_MASK) == TRUE) )
                    {
                        status = ENGAPIStorageGetActiveUser(&user_id);
                        if (status == OK)
                        {
                            active_user.prof_pref = &prof_pref;
                            prof_pref.subtitle_lang = *lang;
                            active_user.commit_mask = COMMIT_SUBTITLE_LANGUAGE_MASK;
                        }
                        else
                        {
                            EPGE_ERROR_DBG(("STORAGE_SetPreferenceLanguage failed to get User ID of active user"));
                        }

                    }
#endif
                    nvram_system_settings.subtitle_language_1 = *lang;
                }
                else if (lang_pref == PREF2_LANG)
                {
                    nvram_system_settings.subtitle_language_2 = *lang;
                }
                else if (lang_pref == PREF3_LANG)
                {
                    nvram_system_settings.subtitle_language_3 = *lang;
                }


                status = APISetSubtitlePreferenceLanguageEx(lang_pref, lang,
                        XCONNECTION_INVALID, &subt_info);
            break;

        default:
                status = ERROR;
            EPGE_ERROR_DBG((" Invalid Language Type"));
            break;
        }
        }

        if (status == OK)
        {
#ifdef ENABLE_VWS_SUPPORT
            if ((langType == LANG_TYPE_SUBTITLE) && (lang_pref == PREF1_LANG))
            {
                    if( CLIENT_IsUserProfileEnabled() == TRUE && (ENGAPIStorageIsValidUserProfileProperty(COMMIT_SUBTITLE_LANGUAGE_MASK) == TRUE) )
                    {
                        status = SetUserProfileSetting(user_id, &active_user);
                     }
            }
#endif
                status = STORAGE_API_PutSystemSettings(&nvram_system_settings);

        }
#ifdef FEATURE_AMS
        if ((status == OK) && ((lang_pref == PREF1_LANG)
            || ((PREF2_LANG == lang_pref) && (TRUE == CLIENT_EnableAMSForPref2Languages()))))
        {
            LogPreferenceChange(AMS_ACTION_ID_CHANGED, langType, lang_pref, old_lang, *lang);
        }
#endif
    }
    EPGE_DBG(("STORAGE_SetPreferenceLanguage status = %d", status));
    return status;
}

#ifdef FEATURE_PSTN_CALLBACK
/*  Adjusts the modem prefix value */
static void AdjustModemControlPrefixToCoreParam(_out_ TELEPHONE_NUMBERS *modemPrefix,
    _in_ PERSISTENT_MODEM_CONTROL *modemControl)
{
    if ((modemControl->prefix[0] == 0) && (modemControl->prefix[1] == 0))
    {
        modemPrefix->prefix_number[0] = 0;
        modemPrefix->prefix_number[1] = 0;
    }
    else if (modemControl->prefix[1] != 0 && modemControl->prefix[0] == 0)
    {
        modemPrefix->prefix_number[0] = (char)modemControl->prefix[1] ;
        modemPrefix->prefix_number[1] = ',' ;
    }
    else
    {
        modemPrefix->prefix_number[0] = modemControl->prefix[0] ;
        modemPrefix->prefix_number[1] = modemControl->prefix[1] ;
    }
}

/*  Adjusts the modem prefix value */
static void AdjustModemControlPrefixFromCoreParam(_in_ TELEPHONE_NUMBERS *modemPrefix,
    _out_ PERSISTENT_MODEM_CONTROL *modemControl)
{
    if ((modemPrefix->prefix_number[0] == 0) && (modemPrefix->prefix_number[1] == 0))
    {
        /* There is NO prefix */
        modemControl->prefix[0]= 0x00;
        modemControl->prefix[1]= 0x00;
    }
    else if ( (modemPrefix->prefix_number[1] == 0) /* convert a single digit to a digit + comma */
    ||(modemPrefix->prefix_number[1] == ',') ) /* do not display comma on screen */
    {
        modemControl->prefix[0] = 0x00;
        modemControl->prefix[1] = (UBYTE) modemPrefix->prefix_number[0] ;
    }
    else /* its a 2 digit prefix */
    {
        modemControl->prefix[0] = (UBYTE) modemPrefix->prefix_number[0] ;
        modemControl->prefix[1] = (UBYTE) modemPrefix->prefix_number[1] ;
    }
}
#endif  /* FEATURE_PSTN_CALLBACK */


#ifdef FEATURE_CALLER_ID_SUPPORT
STATUS ENGAPIStorageGetCallerIDDuration(_out_ UBYTE *caller_id_duration)
{
    STATUS status = ERROR;
    NVRAM_CALLER_ID_SETTINGS nvram_data = {0};

    if (caller_id_duration != NULL)
    {
        status =  STORAGE_API_GetCallerIDSettings (&nvram_data);
        if (status == OK)
        {
            *caller_id_duration = nvram_data.display_duration;
        }

    }
     EPGE_DBG((" ENGAPIStorageGetCallerIDDuration  caller_id_duration = %d, status = %d",
        *caller_id_duration,status));
    return status;
}

STATUS ENGAPIStorageSetCallerIDDuration(_in_ UBYTE caller_id_duration)
{
    STATUS status = ERROR;
    NVRAM_CALLER_ID_SETTINGS nvram_data = {0};

    status =  STORAGE_API_GetCallerIDSettings (&nvram_data);

    if (status == OK)
    {
        nvram_data.display_duration = caller_id_duration;
        status =  STORAGE_API_PutCallerIDSettings (&nvram_data);
    }
    EPGE_DBG((" ENGAPIStorageSetCallerIDDuration status = %d", status));
    return status;
}
#endif /* FEATURE_CALLER_ID_SUPPORT */

#ifdef FEATURE_IP_SUPPORT
/*  Convert the UBYTE array to string and set it to CORE */
static STATUS SetNetworkParameters(_in_ PERSISTENT_IPCONFIG_CONTROL* ip_config_control)
{
    STATUS status                =   ERROR;
    NETWORK_PARAMETERS net_param =   {{0}};

    /*  NOTE:
        CORE needs the input in the form of string
        Which will be stored as UBYTE array in NVRAM because of memory
        Need to convert UBYTE array {255, 255, 255, 255} to string "255.255.255.255"
        CORE doesn't support IPv6 format in the NETWORK_PARAMETERS structure
    */

    if (ip_config_control->version == IP_VERSION_IPV4)
    {
        ConvertIPv4AddrToString(ip_config_control->ip_address,  net_param.stb_ip_address);
        ConvertIPv4AddrToString(ip_config_control->subnet,   net_param.stb_subnet_mask);
        ConvertIPv4AddrToString(ip_config_control->gateway,  net_param.stb_gateway_address);
        ConvertIPv4AddrToString(ip_config_control->pri_dns,  net_param.stb_dns_server1);
        ConvertIPv4AddrToString(ip_config_control->sec_dns,  net_param.stb_dns_server2);
        net_param.device_type = ip_config_control->device_type;
        /* This API is implemented as pass by value */
        status = APISetNetworkParameters(net_param, IF_ETHERNET);
    }
    else if (ip_config_control->version == IP_VERSION_IPV6)
    {
        /* Implement once CORE API's are exposed for IPv6 */
    }
    return status;
}
#ifdef FEATURE_MULTI_IF_COEXISTENCE_SUPPORT
/*  Convert the UBYTE array to string and set it to CORE */
static STATUS SetNetworkParametersEx(_in_ PERSISTENT_IPCONFIG_CONTROL* ip_config_control,  NW_DEV_TYPE nw_dev_type)
{
    STATUS status                =   ERROR;
    NETWORK_PARAMETERS net_param =   {{0}};

    /*  NOTE:
        CORE needs the input in the form of string
        Which will be stored as UBYTE array in NVRAM because of memory
        Need to convert UBYTE array {255, 255, 255, 255} to string "255.255.255.255"
        CORE doesn't support IPv6 format in the NETWORK_PARAMETERS structure
    */
    if (ip_config_control->version == IP_VERSION_IPV4)
    {
        ConvertIPv4AddrToString(ip_config_control->ip_address,  net_param.stb_ip_address);
        ConvertIPv4AddrToString(ip_config_control->subnet,   net_param.stb_subnet_mask);
        ConvertIPv4AddrToString(ip_config_control->gateway,  net_param.stb_gateway_address);
        ConvertIPv4AddrToString(ip_config_control->pri_dns,  net_param.stb_dns_server1);
        ConvertIPv4AddrToString(ip_config_control->sec_dns,  net_param.stb_dns_server2);

        /* This API is implemented as pass by value */
        status = APISetNetworkParametersEx(net_param, IF_ETHERNET,(ULONG) nw_dev_type);
    }
    else if (ip_config_control->version == IP_VERSION_IPV6)
    {
        /* Implement once CORE API's are exposed for IPv6 */
    }

    return status;
}
#endif
#endif /* FEATURE_IP_SUPPORT */

/* calculates the spending limit from string */
static STATUS CalculateMantissaExponentFromString(_in_  UBYTE* value,
    _in_ ULONG *mantissa, _in_  BYTE *exponent)
{
    USHORT  value_length                = 0;
    UBYTE*  current                     = NULL;
    SHORT   i                           = 0;
    BYTE    exp                         = 0;
    BYTE    counter                     = 0;
    CA_PRICE_DISPLAY price_format = {{0}};

    if (value != NULL)
    {
        APICaUserGetPriceDisplayFormat(&price_format);
        value_length = strlen((const char*)value);

        for (i = value_length-1; i >= 0; i--)
        {
            if ( (value[i]<'0') || (value[i]>'9') ) /* IGNORE ALL non digit characters  */
            {
                /* Remove the decimal char, and use it's position for exp value */
                if (value[i] == price_format.decimal_char ||  value[i] == '.')
                {
                    /* assign value to exponent, since we have reached the '.' char */
                    exp = counter;
                }

                current  = &value[i];
                /* Divide the string into two parts, one on either side of non-digit char */
                *current = '\0';
                /* merge the two parts thus created, hence removing the non-digit char  */
                strcat((char *)value, (const char*)(current+1));
            }
            else
            {
                /* keep track of digit (0-9) characters. This will be used to compute the exponent. */
                counter++;
            }

        }

        *exponent = exp;
        *mantissa = (ULONG)atol((const char*)value);

    }

    return OK;
}

/* static function that sets the region ID */
static STATUS SetRegionIDWithMiddleWare(void)
{
    STATUS status    = ERROR;
    USHORT region_id = 0;

    /* set the region ID with core */
    status = STORAGE_GetRegionId (&region_id);
    /*0xff = invalid region Id*/
    if (status == OK && region_id != 0xff)
    {
        status = APIRegisterRegion(region_id);
    }
    EPGE_DBG((" SetRegionIDWithMiddleWare status = %d",status));
    return status;
}

/* Sets the Alternate Language Code With Core */
static void SetAlternateLanguageCodes(void)
{
    STATUS status = ERROR;
    UBYTE no_of_lang_codes = 0;
    ISO639 *actual_lang_code=NULL;
    ISO639 *alternate_lang_code=NULL;
    ALTERNATE_LANG_CODES alternate_lang_codes = {NULL, NULL, 0, 0};

    status = CLIENT_GetNumOfAlternateLanguageCodes(&no_of_lang_codes);
    if (OK == status)
    {
        actual_lang_code = (ISO639 *)APIMalloc((sizeof(ISO639)*no_of_lang_codes));
        alternate_lang_code = (ISO639 *)APIMalloc((sizeof(ISO639)*no_of_lang_codes));

        alternate_lang_codes.actual_lang_code = (ISO639 *)actual_lang_code;
        alternate_lang_codes.alter_lang_code = (ISO639 *)alternate_lang_code;
        alternate_lang_codes.no_of_lang_codes = no_of_lang_codes;

        status = CLIENT_GetAlternateLanguageCodes(&alternate_lang_codes);
        if (OK == status)
        {
            status = APISetAlternateLangCode(&alternate_lang_codes);
            EPGE_DBG(("SetAlternateLanguageCodes:APISetAlternateLangCode:status=%d",
                                 status));
        }
        APIFree((void *)actual_lang_code);
        APIFree((void *)alternate_lang_code);
    }
    else
    {
        EPGE_DBG(("CLIENT_GetNumOfAlternateLanguageCodes status = ERROR"));
    }
}

/* Sets the CA language with CORE */
static STATUS SetCALanguage(_in_ ISO639 ca_language)
{
    STATUS status = ERROR ;

    if (APICaLanguageSetCurrent((CA_ISO639*)&ca_language) == GCA_OK)
    {
        status = OK;
    }
    return status;
}

/*  Sets the box language */
static void SetBoxLanguage ( _in_ ISO639 box_language)
{
    STATUS status = ERROR;
    EIT_SOURCE source = CLIENT_GetEITSource();

    if (CLIENT_IsSingleSILanguageSupported() == FALSE)
    {
        if ((source & EIT_SOURCE_BAT) == EIT_SOURCE_BAT)
        {
            EPGE_DBG(("Source is BAT disabling BAT EIT "));
            DVBSIM_DisableAllEITScheduleInfo();
        }

        if ((source & EIT_SOURCE_FLASH) == EIT_SOURCE_FLASH)
        {
            EPGE_DBG (("Source is FLASH disabling FLASH EIT "));
            ENGAPIOnSimDisableAllEITSchedule();
        }

        status = APISetSiLang(box_language);
        EPGE_DBG(("SetBoxLanguage [Other Netrowk service APISetSiLang status =%d]",status));

        if ((source & EIT_SOURCE_FLASH) == EIT_SOURCE_FLASH)
        {
        EPGE_DBG (("Source is FLASH enabling FLASH EIT "));
        ENGAPIOnSimEnableAllEITSchedule();
        }

        if ((source & EIT_SOURCE_BAT) == EIT_SOURCE_BAT)
        {
        EPGE_DBG(("Source is BAT enabling BAT EIT "));
        DVBSIM_EnableAllScheduleInfo();
        }
    }

    status = APISetOSDLanguage(&box_language);
    EPGE_DBG(("SetBoxLanguage [APISetOSDLanguage status =%d]",status));
#ifdef FEATURE_EPG_ADS
    DLAPISetEPGLangauge(&box_language);
#endif
#ifdef FEATURE_ONEWAY_RECOMMENDATIONS

    OWRSetEPGLangauge(&box_language);
#endif

    status = APPMGRSetISO639Language(&box_language);
    EPGE_DBG(("SetBoxLanguage [APPMGRSetISO639Language status =%d]",status));
    DVBSIM_ResetServiceExtendedLocatorInfo ();
    DVBEIM_ResetEventLocatorInfo ();
    XTVEIM_ResetEventLocatorInfo();
}

/*Below static function will use to calculate the audio percenatge based on audio values and audio limits.*/
/*  Gets the audio volume from Core NVRAM value and convert it to percentage */
static void ConvertAudioValueToAudioPercentage(_in_ BYTE leftLevel,_in_ BYTE rightLevel,
    _in_ BYTE minLevel, _in_ BYTE maxLevel, _out_ BYTE* percentage_level)
{
    SHORT   x       = 0;
    BYTE    y       = 0;

    x = (SHORT)((((leftLevel + rightLevel) / 2) - minLevel) * 100);
    y = maxLevel - minLevel;

    if (0 != y)
    {
        *percentage_level = x / y;
        if ((2 * (x % y)) >= y)
        {
            (*percentage_level)++;
        }
    }
    else
    {
        *percentage_level = 0;
    }
}

#ifdef FEATURE_SELECT_NETWORK_INTERFACE
/* Get the ReturnPath configuration data from NVRAM */

#if 0

STATUS ENGAPIPersistentStoreGetReturnPathConfiguration (_out_ PERSISTENT_RETURNPATH_CONFIG* retpath_config)
{
    STATUS status = ERROR;
    NVRAM_RETURNPATH_CONFIG nvram_rpath_config = {0};

    EPGE_ENTRY_DBG(("ENGAPIPersistentStoreGetReturnPathConfiguration()"));

    if (retpath_config != NULL)
    {
        status = NVRAM_GetReturnPathConfiguration(&nvram_rpath_config);
        EPGE_DBG(("NVRAM_GetReturnPathConfiguration port_index = %d device type = %d",
            nvram_rpath_config.port_index,nvram_rpath_config.device_type));
        if (status == OK)
        {
            retpath_config->port_index  = nvram_rpath_config.port_index;
            retpath_config->device_type = nvram_rpath_config.device_type;
        }
        else
        {
            EPGE_ERROR_DBG(("NVRAM_GetReturnPathConfiguration status = 0x%x",status));
        }
    }

    EPGE_DBG((" ENGAPIPersistentStoreGetReturnPathConfiguration  status = %d",status));
    EPGE_EXIT_DBG(("ENGAPIPersistentStoreGetReturnPathConfiguration"));
    return status;
}

/*  Set the ReturnPath configuration data to NVRAM     */
STATUS ENGAPIPersistentStoreSetReturnPathConfiguration(_in_ PERSISTENT_RETURNPATH_CONFIG* retpath_config)
{
    STATUS status = ERROR;
    NVRAM_RETURNPATH_CONFIG  nvram_rpath_config = {0};

    EPGE_ENTRY_DBG(("ENGAPIPersistentStoreSetReturnPathConfiguration()"));

    if (retpath_config != NULL)
    {
        /* Configure the return path configuration */
        EPGE_DBG((" ENGAPIPersistentStoreSetReturnPathConfiguration I/P device_type = %d PortIndex = %d",
            retpath_config->device_type,retpath_config->port_index));
        status = APIOfsSelectNwDevAndPort(retpath_config->device_type, retpath_config->port_index);
        EPGE_DBG((" APIOfsSelectNwDevAndPort status = %d",status));
    }
    if (status == OK)
    {
        nvram_rpath_config.device_type = retpath_config->device_type;
        nvram_rpath_config.port_index  = retpath_config->port_index;
        status = NVRAM_PutReturnPathConfiguration(&nvram_rpath_config);
        EPGE_DBG((" NVRAM_PutReturnPathConfiguration status = %d",status));
    }
    else
    {
        EPGE_ERROR_DBG(("APIOfsSelectNwDevAndPort status NOT OK"));
    }
    EPGE_DBG((" ENGAPIPersistentStoreSetReturnPathConfiguration status = %d",status));
    EPGE_EXIT_DBG(("ENGAPIPersistentStoreSetReturnPathConfiguration"));
    return status;
}

#endif

#endif /* FEATURE_SELECT_NETWORK_INTERFACE */

static void ParseStartUpServicePayload(STARTUP_SERVICE_PAYLOAD *startup_service_payload,UBYTE *payload)
{
    USHORT payload_offset = 0;

    PAYLOAD_COPY(&(startup_service_payload->action_type), (payload + payload_offset),
        payload_offset, (sizeof(UBYTE)));
    PAYLOAD_COPY(&(startup_service_payload->length), (payload + payload_offset),
        payload_offset, (sizeof(UBYTE)));
    PAYLOAD_COPY(&(startup_service_payload->pseudo_channel_num), (payload + payload_offset),
        payload_offset, (sizeof(USHORT)));
    APPBASE_ChangeEndianShort(&(startup_service_payload->pseudo_channel_num));
}

static void ParseStartUpServiceOverridePayload(STARTUP_SERVICE_OVERRIDE_PAYLOAD *startup_service_override_payload,UBYTE *payload)
{
    USHORT payload_offset = 0;
    PAYLOAD_COPY(&(startup_service_override_payload->action_type), (payload + payload_offset),
        payload_offset, (sizeof(UBYTE)));
    PAYLOAD_COPY(&(startup_service_override_payload->length), (payload + payload_offset),
        payload_offset, (sizeof(UBYTE)));
    PAYLOAD_COPY(&(startup_service_override_payload->is_startup_serv_ref_enabled), (payload + payload_offset),
        payload_offset, (sizeof(UBYTE)));
}
/*Method returns TRUE if the requested front end type is suppored currently else FALSE*/
static BOOLEAN CheckFrontEndType(_in_ ULONG front_end_type)
{
    UBYTE count = 0;
    USHORT  num_of_front_end = 0;
    BOOLEAN front_end_type_supported = FALSE;
    ULONG front_end_types[MAX_SUPPORTED_FRONT_ENDS] = {0};

    EPGE_DBG(("CheckFrontEndType : Input : front_end_type[%u] \n", front_end_type));

    ENGAPITransportStreamGetFrontEndTypes (front_end_types, &num_of_front_end);
    for(count = 0; count < num_of_front_end; count++)
    {
        if (front_end_types[count] == front_end_type)
        {
            front_end_type_supported = TRUE;
            break;
        }
    }

    EPGE_DBG(("CheckFrontEndType : returned : front_end_type_supported[%d]", front_end_type_supported));
    return front_end_type_supported;
}

/*
 * Sets the audio output level to CORE RAM and starts volume level control timer
 * if CLIENT time out for volume level persistence is defined.
 */
static STATUS SetAudioVolumeToCore(_in_ BYTE  left_level, _in_ BYTE  right_level)
{
    STATUS            status = ERROR;
    USHORT           time_out = 0;

    status = APISetVolume(left_level, right_level);
    if (OK == status)
    {
#ifdef FEATURE_UPNP_MEDIARENDERER
        REMOTERCSACTION_NotifyVolumeChange(left_level, right_level);
#endif /* FEATURE_UPNP_MEDIARENDERER */

        if (OK == CLIENT_GetTimeoutForVolumeLevelPersistence(&time_out))
        {
            StartVolumeLevelControlTimer(time_out);
        }
        else
        {
            EPGE_DBG(("SetAudioVolumeToCore:Volume level will not be persistent"));
        }
    }
    EPGE_DBG(("SetAudioVolumeToCore:: status = [%d]", status));
    return status;
}

/*
 * This callback function sets the  current volume level as default volume level
 * which is persistent with Middleware
 */
static STATUS PersistVolumeLevelTimerCallback(TIMEUTIL_TIMER *timer)
{
    STATUS status = ERROR;
    USHORT curr_volume_level = 0;
    USHORT def_volume_level = 0;
    EPGE_DBG(("PersistVolumeLevelTimerCallback"));

    status = ENGAPIStorageGetAudioVolume(&curr_volume_level);
    if (OK == status)
    {
        status = STORAGE_GetDefaultAudioVolume(&def_volume_level);
        if (OK == status)
        {
            if (curr_volume_level != def_volume_level)
            {
                status = STORAGE_SetSoundEffectVolumePercentage(curr_volume_level);
                EPGE_DBG((" PersistVolumeLevelTimerCallback : default_volume_level=[%d]"
                    "current_volume_level = [%d]",def_volume_level, curr_volume_level));
            }
            else
            {
                EPGE_DBG(("PersistVolumeLevelTimerCallback: set and current"
                        "volume level are same "));
            }
        }
        else
        {
            EPGE_DBG(("PersistVolumeLevelTimerCallback:STORAGE_GetDefaultAudioVolume"
                    "return error status = [%d]", status));
        }
    }
    else
    {
        EPGE_DBG(("PersistVolumeLevelTimerCallback: ENGAPIStorageGetAudioVolume"
                "return error status = [%d]", status));
    }
    EPGE_DBG(("PersistVolumeLevelTimerCallback: Return status = %d",status));
    return status;
}

/*
 * starts the Volume level control timer. It also stops the previous timer before
 * starting the new one.
 */
static STATUS StartVolumeLevelControlTimer(_in_ USHORT time_duration)
{
    STATUS status = ERROR;

    EPGE_DBG(("StartVolumeLevelControlTimer: time_duration: %u", time_duration));
    /*Stop the timer if its active*/
    TIMEUTIL_ClearTimer(&f_volume_persist_timer);

    f_volume_persist_timer.delay = time_duration;
    f_volume_persist_timer.timer_proc = PersistVolumeLevelTimerCallback;
    f_volume_persist_timer.userdata = NULL;

    status = TIMEUTIL_SetTimer(&f_volume_persist_timer);

    EPGE_DBG(("StartVolumeLevelControlTimer: Return status: %u", status));
    return status;
}


/*****************************************************************************
*
* Function Name :   GetCurrentStepCountFromVolLevel
* Description       This function will return the bar count for the
*                   current volume level.
* Parameters       :BYTE vol_level -- Current Volume Level
*                   BYTE min_level -- Minimum Vol Level
*                   BYTE max_level -- Maximum Vol Level
*                   BYTE total_step -- Num of bars to be shown on screen
*
* Returns           BYTE current_step_count -- bar count for current vol level.
*
*****************************************************************************/
static UBYTE GetCurrentStepCountFromVolLevel(BYTE vol_level, BYTE min_level,
    BYTE max_level, UBYTE total_step)
{
    LONG step_value = 0;
    UBYTE current_step_count = 0;

    if (total_step > 0)
    {
        /*to set level WRT 0*/
        vol_level -= min_level;

        /*round the step_value and vol_level to nearest Integer */
        step_value = ((100 * (max_level - min_level))/total_step);

        if (step_value > 0)
        {
            current_step_count = (((100 * (vol_level))+50)/step_value);
        }
    }
    return current_step_count;
}

/*****************************************************************************
*
* Function Name :   GetVolLevelFromcurrentStepCount
* Description       :
* Parameters       :BYTE vol_level -- Current Volume Level
*                   BYTE min_level -- Minimum Vol Level
*                   BYTE total_step -- Num of bars to be shown on screen
*
* Returns           BYTE vol_level -- vol_level for current_step_count

*
*****************************************************************************/
static BYTE GetVolLevelFromCurrentStepCount(UBYTE current_step_count,
    BYTE min_level, BYTE max_level, UBYTE total_step)
{
    BYTE vol_level = 0;
    LONG step_value = 0;

    if (total_step > 0)
    {

        /*round the step_value and vol_level to nearest Integer */
        step_value = ((100 * (max_level - min_level))/total_step);
        vol_level = (((current_step_count * step_value)+50)/100);

        /*calculated volume level is WRT 0, add min level to get WRT min level*/
        vol_level += min_level;
    }
    return vol_level;
}

/*****************************************************************************
*
* Function Name :   GetNextStepVolumeLevel
* Description       :Function to get the next step volume level
* Parameters       :BYTE vol_level -- Current Volume Level
*                   BYTE min_level -- Minimum Vol Level
*                   BYTE max_level -- Maximum Vol Level
*                   BYTE total_step -- Num of bars to be shown on screen
*                   APP_KEY_STATE key_state -- APP_KEY_UP or APP_KEY_DOWN
*
* Returns           BYTE vol_level -- next step volume level
*
*****************************************************************************/
static BYTE GetNextStepVolumeLevel(_in_ BYTE vol_level,_in_ BYTE min_level,
        _in_ BYTE max_level,_in_ UBYTE total_step, _in_ APP_KEY_STATE key_state)
{
    UBYTE current_step_count = 0;

    current_step_count = GetCurrentStepCountFromVolLevel(vol_level,
        min_level, max_level, total_step);

    EPGE_DBG(("GetNextStepVolumeLevel: current_step_count volume = %d  key_state = %d",
            current_step_count, key_state));

    (key_state == APP_KEY_UP) ? current_step_count++ : current_step_count--;

    if (current_step_count <= total_step)
    {
        vol_level = GetVolLevelFromCurrentStepCount(current_step_count,
            min_level, max_level, total_step);

        vol_level = (key_state == APP_KEY_UP) ? MIN(vol_level, max_level) :
                                        MAX(vol_level, min_level);
    }
    EPGE_DBG(("GetNextStepVolumeLevel : Changed volume level = %d", vol_level));
    return vol_level;
}

/*Method to store front end types in NVRAM*/
static STATUS StoreFrontEndTypes(_in_ ULONG *front_end_types,
    _in_ USHORT num_of_front_end)
{
    STATUS status = ERROR;
    UBYTE count = 0;
    NVRAM_FRONT_END_TYPE nv_front_end_type = {0};

    status =  STORAGE_API_GetFrontEndType(&nv_front_end_type);
    if (OK == status)
    {
        /*Sets the nv_front_end_type.front_end_type by 0xFFFFFFFF*/
        nv_front_end_type.front_end_type = FRONT_END_TYPE_UNKNOWN;
        for (count = 0; count < num_of_front_end && count < MAX_SUPPORTED_FRONT_ENDS; count++)
        {
            /*Right shift by one nibble to first set the value 0 on the position where the front end
            type has to be stored and then OR operation with front_end_types(input param)*/
            nv_front_end_type.front_end_type = nv_front_end_type.front_end_type << NV_SHIFT_ONE_NIBBLE;
            nv_front_end_type.front_end_type = nv_front_end_type.front_end_type | front_end_types[count];
        }

        status =  STORAGE_API_PutFrontEndType(&nv_front_end_type);
        if(status != OK)
        {
            EPGE_ERROR_DBG(("StoreFrontEndTypes NVRAM write fails"));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("StoreFrontEndTypes: NVRAM read failed"));
    }
    return status;
}

/* Gets the user profile info at the given index */
static STATUS GetUserProfileSetting (_in_ USHORT nvram_index, _out_ USER* user)
{
    STATUS status = ERROR;
    USHORT property_index = 0;
    USHORT offset = 0;
    NVRAM_USER_PROFILE nvram_user_profile  = {0};
    PROFILE_PROPERTY_INFO* property_info = NULL;

    if ((nvram_index >= EPGE_NV_MAX_NUM_USERS) && (user == NULL))
    {
        EPGE_ERROR_DBG(("Invalid input for UserProfileSetting:nvram_index=%d,user_profile=%d",
            nvram_index, user));
        return status;
    }

    if (f_user_profile_info.settings_updated == TRUE)
    {
        property_info = f_user_profile_info.property_info;
        status =  STORAGE_API_GetUserProfileSetting(&nvram_user_profile,nvram_index);
        if (status == OK)
        {
            for (property_index = 0; property_index < f_user_profile_info.num_elements;
                property_index++)
            {
                offset = f_user_profile_info.offset[property_index];
                switch(property_info[property_index].property_id)
                {
                case PROPERTY_ID_SURF_MODE:
                    user->surf_mode = (SURF_MODE)nvram_user_profile.user_config[offset];
                    break;

                case PROPERTY_ID_PARENTAL_RATING:
                    user->parental_rating = (UBYTE) nvram_user_profile.user_config[offset];
                    break;

                case PROPERTY_ID_VIEWING_START_TIME:
                    user->viewing_time_info.start_time =
                        CONVERT_UBYTE_TO_USHORT(nvram_user_profile.user_config[offset],
                        nvram_user_profile.user_config[offset+1]);
                    break;

                case PROPERTY_ID_VIEWING_DURATION:
                    user->viewing_time_info.duration =
                        CONVERT_UBYTE_TO_USHORT(nvram_user_profile.user_config[offset],
                        nvram_user_profile.user_config[offset+1]);
                    break;

                case PROPERTY_ID_HOH_SUBTITLE_FLAG:
                    user->prof_pref->hoh_subtitle_flag = nvram_user_profile.user_config[offset];
                    break;

                case PROPERTY_ID_SUBTITLE_LANG:
                    user->prof_pref->subtitle_lang.lang[0] = nvram_user_profile.user_config[offset];
                    user->prof_pref->subtitle_lang.lang[1] = nvram_user_profile.user_config[offset+1];
                    user->prof_pref->subtitle_lang.lang[2] = nvram_user_profile.user_config[offset+2];
                    break;

                case PROPERTY_ID_SUBTITLE_DISPLAY_FLAG:
                    user->prof_pref->subtitle_display_flag = nvram_user_profile.user_config[offset];
                    break;

                case PROPERTY_ID_BANNER_DISPLAY_TIMEOUT:
                    user->prof_pref->banner_display_Timeout =
                        CONVERT_UBYTE_TO_USHORT(nvram_user_profile.user_config[offset],
                        nvram_user_profile.user_config[offset+1]);
                    break;

                case PROPERTY_ID_REMINDER_NOTIFICATION_TIME:
                    user->prof_pref->reminder_notification_time =
                        CONVERT_UBYTE_TO_USHORT(nvram_user_profile.user_config[offset],
                        nvram_user_profile.user_config[offset+1]);
                    break;

                case PROPERTY_ID_TRICK_MODE_JUMP_DURATION:
                    user->prof_pref->trick_mode_jump_time =
                        CONVERT_UBYTE_TO_USHORT(nvram_user_profile.user_config[offset],
                        nvram_user_profile.user_config[offset+1]);
                    break;

                /*New profile property has to be added here based on requirement*/

                default:
                    EPGE_DBG(("GetUserProfileSetting default"));
                    break;
                }
            }
        }
    }
    else
    {
        EPGE_ERROR_DBG(("Invalid UserProfile Setting "));
    }

    EPGE_DBG(("GetUserProfileSetting status =[%d]", status));
    return status;
}

/* Sets the user profile info at the given index */
static STATUS SetUserProfileSetting(_in_ USHORT nvram_index, _out_ USER* user)
{
    STATUS status = ERROR;
    USHORT offset = 0;
    USHORT list_index  = 0;
    NVRAM_USER_PROFILE nvram_user_profile = {0};
    PROFILE_PROPERTY_INFO* property_info = NULL;

    if ((nvram_index >= EPGE_NV_MAX_NUM_USERS) || (user == NULL))
    {
        EPGE_DBG(("Invalid input for UserProfileSetting :nvram_index=%d,user_profile=%d",
            nvram_index, user));
        return status;
    }

    if (f_user_profile_info.settings_updated == TRUE)
    {
        property_info = f_user_profile_info.property_info;
        status =  STORAGE_API_GetUserProfileSetting(&nvram_user_profile, nvram_index);
        for (list_index = 0; list_index < f_user_profile_info.num_elements; list_index++)
        {
            EPGE_DBG(("SetUserProfileSetting list_index =[%d]", list_index));
            offset = f_user_profile_info.offset[list_index];

            switch (property_info[list_index].property_id)
            {
            case PROPERTY_ID_SURF_MODE:
                if ((user->commit_mask & COMMIT_PROFILE_SURFMODE_MASK) ==
                    COMMIT_PROFILE_SURFMODE_MASK)
                {
                    nvram_user_profile.user_config[offset] = (UBYTE)user->surf_mode;
                }
                break;

            case PROPERTY_ID_PARENTAL_RATING:
                    if ((user->commit_mask & COMMIT_PROFILE_PARENTAL_RATING_MASK) ==
                        COMMIT_PROFILE_PARENTAL_RATING_MASK)
                    {
                        nvram_user_profile.user_config[offset] = (UBYTE) user->parental_rating;
                    }
                    break;

            case PROPERTY_ID_VIEWING_START_TIME:
                if ((user->commit_mask & COMMIT_PROFILE_VIEWING_TIME_MASK) ==
                    COMMIT_PROFILE_VIEWING_TIME_MASK)
                {
                    nvram_user_profile.user_config[offset] =
                        GET_BYTE(user->viewing_time_info.start_time, 1);
                    nvram_user_profile.user_config[offset+1] =
                        GET_BYTE(user->viewing_time_info.start_time, 0);
                }
                break;

            case PROPERTY_ID_VIEWING_DURATION:
                if ((user->commit_mask & COMMIT_PROFILE_VIEWING_TIME_MASK) ==
                    COMMIT_PROFILE_VIEWING_TIME_MASK)
                {
                    nvram_user_profile.user_config[offset]   =
                        GET_BYTE(user->viewing_time_info.duration, 1);
                    nvram_user_profile.user_config[offset+1] =
                        GET_BYTE(user->viewing_time_info.duration, 0);
                }
                break;

            case PROPERTY_ID_HOH_SUBTITLE_FLAG:
                if ((user->commit_mask & COMMIT_HOH_SUBTITLE_FLAG_MASK) ==
                    COMMIT_HOH_SUBTITLE_FLAG_MASK)
                {
                    nvram_user_profile.user_config[offset] = user->prof_pref->hoh_subtitle_flag;
                }
                break;

            case PROPERTY_ID_SUBTITLE_LANG:
                if ((user->commit_mask & COMMIT_SUBTITLE_LANGUAGE_MASK) ==
                    COMMIT_SUBTITLE_LANGUAGE_MASK)
                {
                    nvram_user_profile.user_config[offset]   = user->prof_pref->subtitle_lang.lang[0];
                    nvram_user_profile.user_config[offset+1] = user->prof_pref->subtitle_lang.lang[1];
                    nvram_user_profile.user_config[offset+2] = user->prof_pref->subtitle_lang.lang[2];

                }
                break;

            case PROPERTY_ID_SUBTITLE_DISPLAY_FLAG:
                if ((user->commit_mask & COMMIT_SUBTITLE_DISPLAY_FLAG_MASK) ==
                    COMMIT_SUBTITLE_DISPLAY_FLAG_MASK)
                {
                    nvram_user_profile.user_config[offset] = user->prof_pref->subtitle_display_flag;
                }
                break;

            case PROPERTY_ID_BANNER_DISPLAY_TIMEOUT:
                if ((user->commit_mask & COMMIT_BANNER_DISPLAY_TIMEOUT_MASK) ==
                    COMMIT_BANNER_DISPLAY_TIMEOUT_MASK)
                {
                    nvram_user_profile.user_config[offset]   =
                        GET_BYTE(user->prof_pref->banner_display_Timeout, 1);
                    nvram_user_profile.user_config[offset+1] =
                        GET_BYTE(user->prof_pref->banner_display_Timeout, 0);

                }
                break;

            case PROPERTY_ID_REMINDER_NOTIFICATION_TIME:
                if ((user->commit_mask & COMMIT_REMINDER_NOTIFICATION_TIME_MASK) ==
                    COMMIT_REMINDER_NOTIFICATION_TIME_MASK)
                {
                    nvram_user_profile.user_config[offset]   =
                        GET_BYTE(user->prof_pref->reminder_notification_time, 1);
                    nvram_user_profile.user_config[offset+1] =
                        GET_BYTE(user->prof_pref->reminder_notification_time, 0);

                }
                break;

            case PROPERTY_ID_TRICK_MODE_JUMP_DURATION:
                if ((user->commit_mask & COMMIT_TRICKMODE_JUMP_DURATION_MASK) ==
                    COMMIT_TRICKMODE_JUMP_DURATION_MASK)
                {
                    nvram_user_profile.user_config[offset]   =
                        GET_BYTE(user->prof_pref->trick_mode_jump_time, 1);
                    nvram_user_profile.user_config[offset+1] =
                        GET_BYTE(user->prof_pref->trick_mode_jump_time, 0);

                }
                break;

            /* New profile property has to be added here based on requirement
            in addition value of the property has to be committed into NVRAM
            based on commit mask
            */

            default:
                EPGE_DBG(("SetUserProfileSetting default"));
                break;
            }
        }
        if (status == OK)
        {
            status =  STORAGE_API_PutUserProfileSetting(&nvram_user_profile,nvram_index);
        }
    }
    else
    {
        EPGE_ERROR_DBG(("Invalid user property list"));
    }

    EPGE_DBG(("SetUserProfileSetting :nvram_index=%d,status=%d",nvram_index,status));
    return status;
}

static BOOLEAN IsValidUserProfileProperty(_in_ USER_PROPERTY_ID property_id)
{

    USHORT property_index  = 0;
    BOOLEAN is_valid_prop = FALSE;

    for (property_index = 0; property_index < f_user_profile_info.num_elements; property_index++)
    {
        if (f_user_profile_info.property_info[property_index].property_id == property_id)
        {
            is_valid_prop = TRUE;
            break;
        }
    }
    return is_valid_prop;
}

#ifdef FEATURE_AMS
static void LogOSDControlChange(_in_ AMS_ACTION_ID ams_action_ID, _in_ NVRAM_GENERAL_SETTINGS *nvram_data,
    _in_ PERSISTENT_OSD_CONTROL* osd_control)
{
    STATUS  status = ERROR;
    AMS_DATA_BUCKET data = {{0}};

    data.ams_log_info.action_id = (UBYTE)ams_action_ID;

    if (COMMIT_CHANNEL_BANNER_TIME_MASK & osd_control->commitMask)
    {
        data.ams_log_info.data_type = AMS_DATA_TYPE_NOTIFICATION_SETTING;
        data.data_set.setting_data_change.setting_type = AMS_NOTIFICATION_SETTING_BANNER_DURATION;
        data.data_set.setting_data_change.old_data.value = nvram_data->banner_timeout;
        data.data_set.setting_data_change.new_data.value = osd_control->channelBannerTimeSecs;

        EPGE_DBG(("LogOSDControlChange:[Banner duration] old_lang[%d] new_lang[%d]",
                   data.data_set.setting_data_change.old_data.value,
                   data.data_set.setting_data_change.new_data.value));

        status = AMSDATA_MakePayloadAndLog(&data);
        EPGE_DBG(("LogOSDControlChange :AMSDATA_MakePayloadAndLog:status[%d]",
                   status));
    }

    if (COMMIT_EVENT_REMINDER_NOTIFICATION_TIME_MASK & osd_control->commitMask)
    {
        data.ams_log_info.data_type = AMS_DATA_TYPE_NOTIFICATION_SETTING;
        data.data_set.setting_data_change.setting_type = AMS_NOTIFICATION_SETTING_REMINDER_NOTIFICATION_TIME;
        data.data_set.setting_data_change.old_data.value =
            nvram_data->booked_program_alert_time/SECONDS_PER_MINUTE;
        data.data_set.setting_data_change.new_data.value =
            osd_control->eventReminderNotificationTimeSecs/SECONDS_PER_MINUTE;

        EPGE_DBG(("LogOSDControlChange:[Reminder notify Time] old_lang[%d] new_lang[%d]",
                   data.data_set.setting_data_change.old_data.value,
                   data.data_set.setting_data_change.new_data.value));

        status = AMSDATA_MakePayloadAndLog(&data);
        EPGE_DBG(("LogOSDControlChange :AMSDATA_MakePayloadAndLog:status[%d]",
                   status));
    }

    if (COMMIT_DISPLAY_LANGUAGE_MASK & osd_control->commitMask)
    {
        data.ams_log_info.data_type = AMS_DATA_TYPE_LANGUAGE_SETTING;
        data.data_set.setting_data_change.setting_type = AMS_LANGUAGE_SETTING_EPG;

        if (!ARE_BOTH_LANGUAGES_SAME(nvram_data->box_language.lang,
                osd_control->displayLanguage.lang))
        {
            memcpy((void*)data.data_set.setting_data_change.old_data.lang.lang,
                    nvram_data->box_language.lang, sizeof(ISO639));
            memcpy((void*)data.data_set.setting_data_change.new_data.lang.lang,
                    osd_control->displayLanguage.lang, sizeof(ISO639));

            EPGE_DBG(("LogOSDControlChange:[Language] old_lang[%c%c%c] new_lang[%c%c%c]",
                       data.data_set.setting_data_change.old_data.lang.lang[0],
                       data.data_set.setting_data_change.old_data.lang.lang[1],
                       data.data_set.setting_data_change.old_data.lang.lang[2],
                       data.data_set.setting_data_change.new_data.lang.lang[0],
                       data.data_set.setting_data_change.new_data.lang.lang[1],
                       data.data_set.setting_data_change.new_data.lang.lang[2]));

            status = AMSDATA_MakePayloadAndLog(&data);
            EPGE_DBG(("LogOSDControlChange :AMSDATA_MakePayloadAndLog:status[%d]",
                       status));
        }
    }
}

static void LogCustomOSDLanguageChange(_in_ AMS_ACTION_ID ams_action_ID, _in_ NVRAM_CUSTOM_OSD_SETTINGS *nvram_custom_data,
    _in_ PERSISTENT_OSD_CONTROL* osd_control)
{
    STATUS  status = ERROR;
    AMS_DATA_BUCKET data = {{0}};

    data.ams_log_info.action_id = (UBYTE)ams_action_ID;

    if (COMMIT_CUSTOM_OSD_LANGUAGE_MASK & osd_control->commitMask)
    {
        data.ams_log_info.data_type = AMS_DATA_TYPE_LANGUAGE_SETTING;
        data.data_set.setting_data_change.setting_type = AMS_LANGUAGE_SETTING_MENU;

        if (!ARE_BOTH_LANGUAGES_SAME(nvram_custom_data->lang.lang,
                osd_control->customOSDLanguage.lang))
        {
            memcpy((void*)data.data_set.setting_data_change.old_data.lang.lang,
                    nvram_custom_data->lang.lang, sizeof(ISO639));
            memcpy((void*)data.data_set.setting_data_change.new_data.lang.lang,
                    osd_control->customOSDLanguage.lang, sizeof(ISO639));

            EPGE_DBG(("LogCustomOSDLanguageChange:[CustomLanguage] old_lang[%c%c%c] new_lang[%c%c%c]",
                       data.data_set.setting_data_change.old_data.lang.lang[0],
                       data.data_set.setting_data_change.old_data.lang.lang[1],
                       data.data_set.setting_data_change.old_data.lang.lang[2],
                       data.data_set.setting_data_change.new_data.lang.lang[0],
                       data.data_set.setting_data_change.new_data.lang.lang[1],
                       data.data_set.setting_data_change.new_data.lang.lang[2]));

            status = AMSDATA_MakePayloadAndLog(&data);
            EPGE_DBG(("LogCustomOSDLanguageChange :AMSDATA_MakePayloadAndLog:status[%d]",
                       status));
        }
    }
}

static void LogPreferenceChange(_in_ AMS_ACTION_ID ams_action_ID, _in_ LANG_TYPE langType,_in_ LANG_PREF lang_pref, _in_ ISO639 old_lang,
    _in_ ISO639 new_lang)
{
    STATUS  status = ERROR;
    AMS_DATA_BUCKET data = {{0}};
    BOOLEAN ams_for_pref2 = FALSE;

    data.ams_log_info.action_id = (UBYTE)ams_action_ID;
    data.ams_log_info.data_type = AMS_DATA_TYPE_LANGUAGE_SETTING;

    ams_for_pref2 = CLIENT_EnableAMSForPref2Languages();

    if (langType == LANG_TYPE_AUDIO)
    {
        if ((TRUE == ams_for_pref2) && (PREF2_LANG == lang_pref))
        {
            data.data_set.setting_data_change.setting_type = AMS_LANGUAGE_SETTING_AUDIO_PREF2;
        }
        else
        {
            data.data_set.setting_data_change.setting_type = AMS_LANGUAGE_SETTING_AUDIO;
        }
    }
    else if (langType == LANG_TYPE_SUBTITLE)
    {
        if ((TRUE == ams_for_pref2) && (PREF2_LANG == lang_pref))
        {
            data.data_set.setting_data_change.setting_type = AMS_LANGUAGE_SETTING_SUBTITLE_PREF2;
        }
        else
        {
            data.data_set.setting_data_change.setting_type = AMS_LANGUAGE_SETTING_SUBTITLE;
        }
    }
    else
    {
        EPGE_DBG(("Language type[%d] not handled", langType));
    }
    if (!ARE_BOTH_LANGUAGES_SAME(old_lang.lang, new_lang.lang))
    {
        memcpy((void*)data.data_set.setting_data_change.old_data.lang.lang,
                old_lang.lang, sizeof(ISO639));
        memcpy((void*)data.data_set.setting_data_change.new_data.lang.lang,
                new_lang.lang, sizeof(ISO639));

        EPGE_DBG(("LogPreferenceChange: setting[%d] old_lang[%c%c%c] new_lang[%c%c%c]",
            data.data_set.setting_data_change.setting_type,
            data.data_set.setting_data_change.old_data.lang.lang[0],
            data.data_set.setting_data_change.old_data.lang.lang[1],
            data.data_set.setting_data_change.old_data.lang.lang[2],
            data.data_set.setting_data_change.new_data.lang.lang[0],
            data.data_set.setting_data_change.new_data.lang.lang[1],
            data.data_set.setting_data_change.new_data.lang.lang[2]));
        status = AMSDATA_MakePayloadAndLog(&data);
        EPGE_DBG(("LogPreferenceChange: AMSDATA_MakePayloadAndLog:status[%d]",
            status));
    }
}

static void LogVideoSettingChange(_in_ PERSISTENT_VIDEO_CONTROL* old_value,
                                        _in_ PERSISTENT_VIDEO_CONTROL* new_value)
{
    STATUS  status = ERROR;
    AMS_DATA_BUCKET data = {{0}};

    data.ams_log_info.action_id = AMS_ACTION_ID_CHANGED;

    if ((new_value->commitMask & COMMIT_AUTO_TUNE_BOOKED_PROGRAM_MASK) == COMMIT_AUTO_TUNE_BOOKED_PROGRAM_MASK)
    {
        data.ams_log_info.data_type = AMS_DATA_TYPE_NOTIFICATION_SETTING;
        data.data_set.setting_data_change.setting_type = AMS_NOTIFICATION_SETTING_REMINDER_AUTO_TUNE;
        data.data_set.setting_data_change.old_data.value = old_value->autoTuneBookedProgram;
        data.data_set.setting_data_change.new_data.value = new_value->autoTuneBookedProgram;

        status = AMSDATA_MakePayloadAndLog(&data);
        EPGE_DBG(("LogVideoSettingChange: AMSDATA_MakePayloadAndLog:status[%d]",
            status));
    }

    /* All the following data will be logged with the data type as sound setting change */
    data.ams_log_info.data_type = AMS_DATA_TYPE_PICTURE_SETTING;
    if (((new_value->commitMask & COMMIT_DISPLAY_MODE_TYPE_MASK) == COMMIT_DISPLAY_MODE_TYPE_MASK) &&
        ((old_value->displayModeType & DISPLAY_FORMAT_MASK) != (new_value->displayModeType & DISPLAY_FORMAT_MASK)))
    {
        data.data_set.setting_data_change.setting_type = DISP_FORMAT;
        data.data_set.setting_data_change.old_data.value = old_value->displayModeType & DISPLAY_FORMAT_MASK;
        data.data_set.setting_data_change.new_data.value = new_value->displayModeType & DISPLAY_FORMAT_MASK;

        status = AMSDATA_MakePayloadAndLog(&data);
        EPGE_DBG(("LogVideoSettingChange: AMSDATA_MakePayloadAndLog:status[%d]",
            status));
    }
    if (((new_value->commitMask & COMMIT_TV_ASPECT_RATIO_MASK) == COMMIT_TV_ASPECT_RATIO_MASK) &&
        ((old_value->tvAspectRatio & 0x03) != (new_value->tvAspectRatio & 0x03)))
    {
        data.data_set.setting_data_change.setting_type = ASPECT_RATIO;
        data.data_set.setting_data_change.old_data.value = old_value->tvAspectRatio & 0x03;
        data.data_set.setting_data_change.new_data.value = new_value->tvAspectRatio & 0x03;

        status = AMSDATA_MakePayloadAndLog(&data);
        EPGE_DBG(("LogVideoSettingChange: AMSDATA_MakePayloadAndLog:status[%d]",
            status));
    }
    if ((new_value->commitMask & COMMIT_TV_TYPE_MASK) == COMMIT_TV_TYPE_MASK)
    {
        data.data_set.setting_data_change.setting_type = TV_TYPE;
        data.data_set.setting_data_change.old_data.value = old_value->tv_type;
        data.data_set.setting_data_change.new_data.value = new_value->tv_type;

        status = AMSDATA_MakePayloadAndLog(&data);
        EPGE_DBG(("LogVideoSettingChange: AMSDATA_MakePayloadAndLog:status[%d]",
            status));
    }
}

static void LogSoundSettingChange(_in_ PERSISTENT_AUDIO_CONTROL* old_data,
                        _in_ PERSISTENT_AUDIO_CONTROL* new_data)
{
    STATUS  status = ERROR;
    AMS_DATA_BUCKET data = {{0}};

    data.ams_log_info.data_type = AMS_DATA_TYPE_SOUND_SETTING;
    data.ams_log_info.action_id = AMS_ACTION_ID_CHANGED;

    if ((old_data->commitMask & COMMIT_VOLUME_MASK) == COMMIT_VOLUME_MASK)
    {
        data.data_set.setting_data_change.setting_type = VOLUME;
        data.data_set.setting_data_change.old_data.value = old_data->volumeLevel;
        data.data_set.setting_data_change.new_data.value = new_data->volumeLevel;

        status = AMSDATA_MakePayloadAndLog(&data);
        EPGE_DBG(("LogSoundSettingChange: AMSDATA_MakePayloadAndLog:status[%d]",
            status));
    }
    if ((old_data->commitMask & COMMIT_DEFAULT_VOLUME_MASK) == COMMIT_DEFAULT_VOLUME_MASK)
    {
        data.data_set.setting_data_change.setting_type = DEFAULT_VOLUME;
        data.data_set.setting_data_change.old_data.value = old_data->defaultVolumeLevel;
        data.data_set.setting_data_change.new_data.value = new_data->defaultVolumeLevel;
        status = AMSDATA_MakePayloadAndLog(&data);

        EPGE_DBG(("LogSoundSettingChange: AMSDATA_MakePayloadAndLog:status[%d]",
            status));
    }
    if ((old_data->commitMask & COMMIT_DEFAULT_DELAY_MASK) == COMMIT_DEFAULT_DELAY_MASK)
    {
        data.data_set.setting_data_change.setting_type = AUDIO_DELAY;
        data.data_set.setting_data_change.old_data.value =
            (old_data->defaultDelay) * NVRAM_AUDIO_DELAY_CONVERSION_UNIT;
        data.data_set.setting_data_change.new_data.value = new_data->defaultDelay;

        status = AMSDATA_MakePayloadAndLog(&data);
        EPGE_DBG(("LogSoundSettingChange: AMSDATA_MakePayloadAndLog:status[%d]",
            status));
    }
    if ((old_data->commitMask & COMMIT_AUDIO_ROUTING_MASK) == COMMIT_AUDIO_ROUTING_MASK)
    {
        data.data_set.setting_data_change.setting_type = AUDIO_MODE;
        data.data_set.setting_data_change.old_data.value = old_data->audioRouting;
        data.data_set.setting_data_change.new_data.value = new_data->audioRouting;

        status = AMSDATA_MakePayloadAndLog(&data);
        EPGE_DBG(("LogSoundSettingChange: AMSDATA_MakePayloadAndLog:status[%d]",
            status));
    }
}

static void LogNumOfTunerSettingChange(_in_ AMS_ACTION_ID ams_action_ID, _in_ UBYTE old_value,
                        _in_ UBYTE new_value)
{
    STATUS  status = ERROR;
    AMS_DATA_BUCKET data = {{0}};

    data.ams_log_info.data_type = AMS_DATA_TYPE_NUMBER_OF_TUNER_SETTING;
    data.ams_log_info.action_id = ams_action_ID;

    data.data_set.num_tuners_data.old_num_of_tuners = old_value;
    data.data_set.num_tuners_data.new_num_of_tuners = new_value;

    status = AMSDATA_MakePayloadAndLog(&data);
    EPGE_DBG(("LogNumOfTunerSettingChange: AMSDATA_MakePayloadAndLog:status[%d]",status));
}

#endif /* FEATURE_AMS */

STATUS ENGAPIStorageGetDeviceAndSATCRIdFromLNBMode(_in_ UBYTE lnb_mode,
_out_ UBYTE *device_id, _out_ UBYTE *satcr_index, _out_ BOOLEAN *is_satcr)
{
    STATUS status = ERROR;

    *is_satcr = FALSE;

    EPGE_DBG(("ENGAPIStorageGetDeviceAndSATCRIdFromLNBMode: lnb_mode = %u",lnb_mode));

    if ((lnb_mode >= UNIVERSAL) && (lnb_mode < DEVICE_NONE))
    {
        *device_id = DEVICE_ID(lnb_mode);

        if (OK == STORAGE_GetSATCRIndexbyDeviceId(lnb_mode, satcr_index))
        {
            *is_satcr = TRUE;
        }
        status = OK;
    }

    EPGE_DBG(("ENGAPIStorageGetDeviceAndSATCRIdFromLNBMode: status = %u, *device_id = %u, *is_satcr = %u",status, *device_id, *is_satcr));

    return status;
}

STATUS ENGAPIStorageGetDeliveryTagAtIndex(_in_ USHORT nvram_index, _out_ UBYTE* entry_point_tag)
{
    STATUS             status      = ERROR;
    NVRAM_ENTRY_POINT  entry_point = {0};

    status =  STORAGE_API_GetEntryPoint(&entry_point, nvram_index);
    if(status == OK)
    {
        *entry_point_tag = entry_point.tuning_data.tag;
    }
    return status;
}

STATUS InitialiseNvramItemsAfterStorageUtilReset(void)
{
    STATUS status = ERROR;
    LONG recovery_item = {0};
    USHORT user_index  = 0;
    USHORT length = 1;
    APPLICATION_NV_RESET_LIST *nv_reset_list = NULL;

#ifdef FEATURE_MOCA_SUPPORT
    BOOLEAN reset_moca_settings = FALSE;
#endif

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    USHORT max_user_profile = EPGE_NV_NUM_USER_PROFILE;
#else
    USHORT max_user_profile = EPGE_NV_MAX_NUM_USERS;
#endif

    status =  STORAGE_API_GetResetItemList(&nv_reset_list);

    if ((status == OK) && (nv_reset_list != NULL) && (nv_reset_list->max_reset_items != 0))
            {

        if (nv_reset_list->nv_reset_item[E_NV_GENERAL_SETTINGS].reset_item_id == E_NV_GENERAL_SETTINGS )
        {
            EPGE_DBG(("ResetSettings NV_GENERAL_SETTINGS fieldmask[%ld]",
                nv_reset_list->nv_reset_item[E_NV_GENERAL_SETTINGS].field_reset_mask));
#ifdef FEATURE_ALL_SUBTITLING_SERVICES
            status |= ENGAPIStreamDisplaySubtitles(TRUE);
#endif /* FEATURE_ALL_SUBTITLING_SERVICES */

        }

        if (nv_reset_list->nv_reset_item[E_NV_XTV_GENERAL_SETTINGS].reset_item_id == E_NV_XTV_GENERAL_SETTINGS )
        {
#ifndef FEATURE_XTV_TWO_STEP_INIT
            /* Initialise the values that are volatile in PSC */
            STORAGE_InitXtvSettingsInPSC();
            EPGE_DBG(("ResetSettings NV_XTV_GENERAL_SETTINGS fieldmask[%ld]\n",
            nv_reset_list->nv_reset_item[E_NV_XTV_GENERAL_SETTINGS].field_reset_mask));
#endif /* FEATURE_XTV_TWO_STEP_INIT */
        }

        if (nv_reset_list->nv_reset_item[E_NV_BOOKED_PROGRAM].reset_item_id == E_NV_BOOKED_PROGRAM )
        {
            EPGE_DBG(("ResetSettings NV_BOOKED_PROGRAM fieldmask[%ld]\n",
                nv_reset_list->nv_reset_item[E_NV_BOOKED_PROGRAM].field_reset_mask));
            XTVEIM_ResetAllBookedProgram();
        }

        if (nv_reset_list->nv_reset_item[E_NV_BOOKED_PROGRAM_HISTORY].reset_item_id == E_NV_BOOKED_PROGRAM_HISTORY )
        {
            EPGE_DBG(("ResetSettings NV_BOOKED_PROGRAM_HISTORY fieldmask[%ld]\n",
                nv_reset_list->nv_reset_item[E_NV_BOOKED_PROGRAM_HISTORY].field_reset_mask));
            XTVEIM_ResetAllBookedProgramHistory();

        }

        if (nv_reset_list->nv_reset_item[E_NV_OTHER_NETWORK_SERVICE_INFO].reset_item_id == E_NV_OTHER_NETWORK_SERVICE_INFO )
        {
            EPGE_DBG(("ResetSettings NV_OTHER_NETWORK_SERVICE_INFO fieldmask[%ld]\n",
                nv_reset_list->nv_reset_item[E_NV_OTHER_NETWORK_SERVICE_INFO].field_reset_mask));
            STORAGE_ResetOtherNetworkSettings();
        }

        if (nv_reset_list->nv_reset_item[E_NV_HD_SETTINGS].reset_item_id == E_NV_HD_SETTINGS )
        {
            EPGE_DBG(("ResetSettings NV_HD_SETTINGS fieldmask[%ld]\n",
                nv_reset_list->nv_reset_item[E_NV_HD_SETTINGS].field_reset_mask));
#ifdef FEATURE_HDSUPPORT
            Reset_HDSettings(nv_reset_list->nv_reset_item[E_NV_HD_SETTINGS].field_reset_mask);
#endif
        }

        if (nv_reset_list->nv_reset_item[E_NV_USER_PROFILE].reset_item_id == E_NV_USER_PROFILE )
        {
            EPGE_DBG(("ResetSettings NV_USER_PROFILE fieldmask[%ld]\n",
                nv_reset_list->nv_reset_item[E_NV_USER_PROFILE].field_reset_mask));

            status = InitialiseUserProfileConfig();

            for (user_index = 0;(user_index < max_user_profile &&
                 (nv_reset_list->reset_profile_list.user_profile_ID[user_index] == TRUE));
                 user_index++)
            {
                Reset_UserProfile(user_index,
                    nv_reset_list->nv_reset_item[E_NV_USER_PROFILE].field_reset_mask);
            }

            }

        if (nv_reset_list->nv_reset_item[E_NV_DATA_CORRUPTION].reset_item_id == E_NV_DATA_CORRUPTION )
        {
            EPGE_DBG(("ResetSettings E_NV_DATA_CORRUPTION \n"));
            STORAGE_CorruptionDateUpdateRequired(TRUE);
        }

        if (nv_reset_list->nv_reset_item[E_NV_PROFILE_SERVICE_LIST].reset_item_id == E_NV_PROFILE_SERVICE_LIST )
        {
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
            EPGE_DBG(("ResetSettings NV_PROFILE_SERVICE_LIST fieldmask[%ld]\n",
                nv_reset_list->nv_reset_item[E_NV_PROFILE_SERVICE_LIST].field_reset_mask));
            PROFILE_ResetProfileServiceListToDefault();
#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */
        }

        if (nv_reset_list->nv_reset_item[E_NV_IPCONFIG_CONTROL].reset_item_id == E_NV_IPCONFIG_CONTROL )
        {
#ifdef FEATURE_IP_SUPPORT
            EPGE_DBG(("ResetSettings NV_IPCONFIG_CONTROL fieldmask[%ld]\n",
                nv_reset_list->nv_reset_item[E_NV_IPCONFIG_CONTROL].field_reset_mask));
           status |= STORAGE_InitIPParameters();
#endif /* FEATURE_IP_SUPPORT */
        }

#ifdef FEATURE_HDSUPPORT
        if (nv_reset_list->nv_reset_item[E_NV_ACTIVE_VIDEO_OUTPUT_PORT].reset_item_id == E_NV_ACTIVE_VIDEO_OUTPUT_PORT)
        {
            STORAGE_SetPortProperties();
        }
#endif
#ifdef FEATURE_MOCA_SUPPORT
        if (nv_reset_list->nv_reset_item[E_NV_MOCA_SETTINGS].reset_item_id == E_NV_MOCA_SETTINGS)
        {
            reset_moca_settings = TRUE;
        }
#endif
        /* This call resets the application reset list from storageutil module */
        STORAGE_API_ClearApplicationResetList();

        /* Error logging for time date settings corruption*/
        STORAGE_API_GetDisasterRecoveryItemList(&recovery_item,length);
        if (recovery_item != 0)
        {
            STORAGE_CorruptionDateUpdateRequired(TRUE);
        }
    }
#ifdef FEATURE_MOCA_SUPPORT
    if((reset_moca_settings == TRUE) || (STORAGE_API_IsItemMarkedForRecovery(E_NV_MOCA_SETTINGS) == TRUE))
    {
        status |= MoCA_ResetSettings();
    }
#endif
    EPGE_DBG(("InitialiseNvramItemsAfterStorageUtilReset status[%ld]",status));
    return status;
}

#ifdef FEATURE_HDSUPPORT

static void Reset_HDSettings(ULONG field_reset_mask)
{
    STATUS status = ERROR ;
    NVRAM_HD_SETTINGS nvram_hd_settings = {0} ;
    PERSISTENT_HD_CONTROL persistent_hd_control = {0};
    PERSISTENT_HD_PORT persistent_hd_port = {{0}} ;

    STORAGE_API_GetHDSettings(&nvram_hd_settings);

    persistent_hd_control.screen_horizontal_offset  = nvram_hd_settings.screen_horizontal_offset;
    persistent_hd_control.screen_vertical_offset    = nvram_hd_settings.screen_vertical_offset  ;
    persistent_hd_port.display_format               = nvram_hd_settings.display_format          ;
    persistent_hd_port.aspect_ratio                 = nvram_hd_settings.aspect_ratio            ;
    persistent_hd_port.port_type                    = nvram_hd_settings.port_type               ;
    persistent_hd_port.active_video_mode            = nvram_hd_settings.active_video_mode       ;


    /* Initialize core with the client default HD values */
    status =  HIDEF_SetHDControlPropertiesWithCore(&persistent_hd_control);
    EPGE_DBG((" Updating the HD parameters failed: status = %d",status));
    status |= STORAGE_SetHDValuesToCore(&persistent_hd_port);
    EPGE_DBG((" Updating the HD parameters failed: status = %d",status));
    status |= ENGAPIHIDEFSetAspectRatioDisplayFormat(nvram_hd_settings.aspect_ratio, nvram_hd_settings.display_format);
    EPGE_DBG((" Updating the HD parameters failed: status = %d",status));

}

#endif /* FEATURE_HDSUPPORT */

#ifdef FEATURE_IP_SUPPORT
/* Convert ULONG address (IPv4) to IP Address (byte array) */
static void ConvertIPv4AddrToByteArray(_in_ ULONG address, _out_ UBYTE* byte_array)
{
    /* Get the diagnostic parameters from CORE if source is DHCP
       CHECK: A.B.C.D => in ULONG => DCBA --- MSB = D (lower address) */
    byte_array[3] = (UBYTE)((address >> 24) & 0xff);
    byte_array[2] = (UBYTE)((address >> 16) & 0xff);
    byte_array[1] = (UBYTE)((address >> 8) & 0xff);
    byte_array[0] = (UBYTE) (address & 0xff);

    EPGE_DBG((" IP Params = %d.%d.%d.%d ", byte_array[0], byte_array[1] ,
        byte_array[2], byte_array[3]));
}

/* Convert ULONG address (IPv6) to IP Address (byte array) */
static void ConvertIPv6AddrToByteArray(_in_ const UBYTE* ubyte_array_address,
    _out_ UBYTE* byte_array)
{
    /* Sample IPV4 address
    ----- 3ffe:1900:4545:3:200:f8ff:fe21:67cf ------
    */

    int var_i = 0;

    if (ubyte_array_address != NULL)
    {
        memcpy(byte_array, ubyte_array_address, IPV6_ADDRESS_LENGTH);
    }

    for (var_i = 0; var_i < IPV6_ADDRESS_LENGTH; var_i++)
    {
        EPGE_DBG(("ConvertIPv6AddrToByteArray: IP6 Params IPv6[%d]=  %x ",
            var_i, byte_array[var_i]));
    }

}

/* Convert UBYTE array to IPv4 string based on the version */
static void ConvertIPv4AddrToString(_in_ UBYTE *ip_addr, _out_ UBYTE *ip_str)
{
    APISprintf(0, ip_str, (UBYTE*)"%d.%d.%d.%d", ip_addr[0],
        ip_addr[1], ip_addr[2], ip_addr[3]);

    EPGE_DBG(("ConvertIPv4AddrToString str = %s ", ip_str));
}
#endif

static STATUS Reset_UserProfile(UBYTE user_index, ULONG field_reset_mask)
{
    USHORT list_index = 0;
    USHORT offset = 0;
    STATUS status = ERROR;
    NVRAM_USER_PROFILE nvram_user_profile = {0};
    USER_PROFILE_INFO* user_profile = STORAGE_GetUserProfileInfo();
    PROFILE_PROPERTY_INFO* property_info = user_profile->property_info;

    for (list_index = 0; list_index < user_profile->num_elements; list_index++)
    {
        offset = user_profile->offset[list_index];
        switch (property_info[list_index].property_id)
        {
            case PROPERTY_ID_SURF_MODE:
                if ((field_reset_mask & E_NV_USER_PROFILE_SURFMODE_MASK) == E_NV_USER_PROFILE_SURFMODE_MASK)
                {
                    nvram_user_profile.user_config[offset] = (UBYTE) property_info[list_index].default_value[user_index];
                }
                break;

            case PROPERTY_ID_PARENTAL_RATING:
                if ((field_reset_mask & E_NV_USER_PROFILE_PARENTAL_RATING_MASK) == E_NV_USER_PROFILE_PARENTAL_RATING_MASK)
                {
                    nvram_user_profile.user_config[offset] = (UBYTE) property_info[list_index].default_value[user_index];
                    EPGE_DBG((" NvReset_UserProfile:PROPERTY_ID_PARENTAL_RATING: data [%d]",
                        nvram_user_profile.user_config[offset]));
                }
                break;

            case PROPERTY_ID_VIEWING_START_TIME:
                if ((field_reset_mask & E_NV_USER_PROFILE_VIEWING_START_TIME_MASK) == E_NV_USER_PROFILE_VIEWING_START_TIME_MASK)
                {
                    nvram_user_profile.user_config[offset]   = GET_BYTE((USHORT)property_info[list_index].default_value[user_index], 1);
                    nvram_user_profile.user_config[offset+1] = GET_BYTE((USHORT)property_info[list_index].default_value[user_index], 2);

                    EPGE_DBG((" NvReset_UserProfile:start_time [%d]",
                        property_info[list_index].default_value[user_index]));
                    EPGE_DBG(("NvReset_UserProfile nvram_user_profile.user_config[offset]=[%02x]",
                        nvram_user_profile.user_config[offset]));
                    EPGE_DBG(("NvReset_UserProfile nvram_user_profile.user_config[offset+1] =[%02x]",
                        nvram_user_profile.user_config[offset+1]));
                }
                break;

            case PROPERTY_ID_VIEWING_DURATION:
                if ((field_reset_mask & E_NV_USER_PROFILE_VIEWING_DURATION_MASK) == E_NV_USER_PROFILE_VIEWING_DURATION_MASK)
                {
                      nvram_user_profile.user_config[offset]   = GET_BYTE((USHORT)property_info[list_index].default_value[user_index], 1);
                      nvram_user_profile.user_config[offset+1] = GET_BYTE((USHORT)property_info[list_index].default_value[user_index], 2);

                    EPGE_DBG(("NvReset_UserProfile:duration [%d]",
                        property_info[list_index].default_value[user_index]));
                    EPGE_DBG(("NvReset_UserProfile nvram_user_profile.user_config[offset] =[%02x]",
                        nvram_user_profile.user_config[offset]));
                    EPGE_DBG(("NvReset_UserProfile nvram_user_profile.user_config[offset+1] =[%02x]",
                        nvram_user_profile.user_config[offset+1]));
                }
                break;

        /* New profile property has to be added here, in addition value of the property has to be reset based
           on commit mask */

            default:
                EPGE_DBG(("NvReset_UserProfile default"));
                break;
        }
    }
    status =  STORAGE_API_PutUserProfileSetting(&nvram_user_profile, user_index);

    EPGE_DBG(("NvReset_UserProfile  STORAGE_API_PutUserProfileSetting user_index=[%d],status=[%d]",
        user_index, status));
    return status;
}

static void InitSystemSettingsWithCore(void)
{
    STATUS status = ERROR;
    NVRAM_SYSTEM_SETTINGS nvram_system_settings = {0};
    SUBTITLE_INFO subt_info = {0};
    DEF_LINE_STD def_line_std = dls_525_line;
#ifdef ENABLE_VWS_SUPPORT
    USHORT user_id = 0;
    USER active_user = {0};
    UPM_PROFILE_PREF prof_pref = {0};
#endif

    EPGE_DBG(("InitSystemSettingsWithCore"));

    status = STORAGE_API_GetSystemSettings(&nvram_system_settings);
    EPGE_DBG(("InitSystemSettingsWithCore: STORAGE_API_GetSystemSettings: status[%d]",
        status));

    if (status == OK)
    {
        status = InitVolume(nvram_system_settings.volume_level);

        status |= APISetAudioPreferenceLanguage(PREF1_LANG,
            &nvram_system_settings.audio_language_1);
        status |= APISetAudioPreferenceLanguage(PREF2_LANG,
            &nvram_system_settings.audio_language_2);
        status |= APISetAudioPreferenceLanguage(PREF3_LANG,
            &nvram_system_settings.audio_language_3);

        EPGE_DBG(("InitSystemSettingsWithCore: Audio Pref status[%d] [%c%c%c %c%c%c %c%c%c]",
            status, nvram_system_settings.audio_language_1.lang[0],
            nvram_system_settings.audio_language_1.lang[1],
            nvram_system_settings.audio_language_1.lang[2],
            nvram_system_settings.audio_language_2.lang[0],
            nvram_system_settings.audio_language_2.lang[1],
            nvram_system_settings.audio_language_2.lang[2],
            nvram_system_settings.audio_language_3.lang[0],
            nvram_system_settings.audio_language_3.lang[1],
            nvram_system_settings.audio_language_3.lang[2]));

#ifdef ENABLE_VWS_SUPPORT
        if( CLIENT_IsUserProfileEnabled() == TRUE && (ENGAPIStorageIsValidUserProfileProperty(COMMIT_SUBTITLE_LANGUAGE_MASK) == TRUE))
        {
            status = ENGAPIStorageGetActiveUser(&user_id);
            if (status == OK)
            {
                active_user.prof_pref = &prof_pref;
                status = ENGAPIStorageGetUser(user_id, &active_user);
                if (status == OK)
                {
                    status = APISetSubtitlePreferenceLanguageEx(PREF1_LANG,
                        &prof_pref.subtitle_lang, XCONNECTION_INVALID, &subt_info);
                }
                else
                {
                    EPGE_ERROR_DBG(("InitSystemSettingsWithCore failed to get active user"));
                }
            }
            else
            {
                EPGE_ERROR_DBG(("InitSystemSettingsWithCore failed to get User ID of active user"));
            }

        }
        else
        {
               status = APISetSubtitlePreferenceLanguageEx(PREF1_LANG,
            &nvram_system_settings.subtitle_language_1, XCONNECTION_INVALID, &subt_info);
        }
#else
        status = APISetSubtitlePreferenceLanguageEx(PREF1_LANG,
            &nvram_system_settings.subtitle_language_1, XCONNECTION_INVALID, &subt_info);
#endif
        status |= APISetSubtitlePreferenceLanguageEx(PREF2_LANG,
            &nvram_system_settings.subtitle_language_2, XCONNECTION_INVALID, &subt_info);
        status |= APISetSubtitlePreferenceLanguageEx(PREF3_LANG,
            &nvram_system_settings.subtitle_language_3, XCONNECTION_INVALID, &subt_info);

        EPGE_DBG(("InitSystemSettingsWithCore: Subtitle Pref status[%d] [%c%c%c %c%c%c %c%c%c]",
            status, nvram_system_settings.subtitle_language_1.lang[0],
            nvram_system_settings.subtitle_language_1.lang[1],
            nvram_system_settings.subtitle_language_1.lang[2],
            nvram_system_settings.subtitle_language_2.lang[0],
            nvram_system_settings.subtitle_language_2.lang[1],
            nvram_system_settings.subtitle_language_2.lang[2],
            nvram_system_settings.subtitle_language_3.lang[0],
            nvram_system_settings.subtitle_language_3.lang[1],
            nvram_system_settings.subtitle_language_3.lang[2]));

        status = APISetCompositeVideoOutput(nvram_system_settings.channel_mode,
            nvram_system_settings.channel_number);
        EPGE_DBG(("InitSystemSettingsWithCore: APISetCompositeVideoOutput: status[%d] mode[%d] ch.no[%d]",
            status, nvram_system_settings.channel_mode, nvram_system_settings.channel_number));

        def_line_std = ((nvram_system_settings.line_standard & 0x01) == 0x01) ? dls_525_line : dls_625_line;
        status = APISetDefLineStandard(def_line_std);
        EPGE_DBG(("InitSystemSettingsWithCore: APISetDefLineStandard: status[%d] line_std[%d]",
            status, nvram_system_settings.line_standard));

        if ((nvram_system_settings.line_standard & 0x02) == 0x02)
        {
            APISetLineStandard (TRUE, FALSE);
        }
        if ((nvram_system_settings.line_standard & 0x04) == 0x04)
        {
            APISetLineStandard (FALSE, TRUE);
        }

        if (status == OK)
        {
            if (def_line_std == dls_625_line)
            {
                status = APISet625LineCompStd(nvram_system_settings.video_standard);
                EPGE_DBG(("InitSystemSettingsWithCore: APISet625LineCompStd: status[%d] video_std[%d]",
                    status, nvram_system_settings.video_standard));
            }
            else
            {
                status = APISet525LineCompStd(nvram_system_settings.video_standard);
                EPGE_DBG(("InitSystemSettingsWithCore: APISet525LineCompStd: status[%d] video_std[%d]",
                    status, nvram_system_settings.video_standard));
            }
        }

        status = APISetDefaultFreezeFrameMode(nvram_system_settings.video_stop_mode);
        EPGE_DBG(("InitSystemSettingsWithCore: APISetDefaultFreezeFrameMode: status[%d] video_stop_mode[%d]",
            status, nvram_system_settings.video_stop_mode));

        status = APISetCoreConfigParam(SELECT_AUDIO_PREFERENCE, (TAG)((ULONG)nvram_system_settings.audio_preference));
        EPGE_DBG(("InitSystemSettingsWithCore: APISetCoreConfigParam: status[%d] audio_preference[%d]",
            status, nvram_system_settings.audio_preference));
    }
}

static STATUS InitVolume(_in_ BYTE percentage_volume_level)
{
    STATUS status = ERROR;
    USHORT def_vol_level = 0;
    BYTE min_level = 0;
    BYTE max_level = 0;
    BYTE volume = 0;
    BOOLEAN balance = FALSE;

    status = APISetDefaultVolume(percentage_volume_level | 0x80, percentage_volume_level);
    /* Enquire the audio limit */
    status |= APIEnquireAudioLimits(&min_level, &max_level, &balance);

    /* calculating exact volume w.r.t. min & max volume by volume_level as
     * Nvram audio percentage  is varied between 0-100 */
    def_vol_level = (max_level - min_level) * percentage_volume_level;
    volume = (BYTE)(min_level + (def_vol_level / 100));

    if ((def_vol_level % 100) >= 50)
    {
        volume++;
    }

    status |= APISetVolume(volume, volume);
    EPGE_DBG(("InitVolume: APISetVolume volume[%d]", volume));

    return status;
}

static void InitLineStdSettings(void)
{
    DEF_LINE_STD dlsDefLineStandard = dls_625_line;
    BOOLEAN line_std_625_allowed = FALSE;
    BOOLEAN line_std_525_allowed = FALSE;
    BOOLEAN lines_625=TRUE;
    STATUS status = ERROR;

    dlsDefLineStandard = CLIENT_DefaultLineStd();

    lines_625=(dlsDefLineStandard == dls_625_line ? TRUE : FALSE);

    STORAGE_SetDefaultLineStandard(dlsDefLineStandard);

    status = STORAGE_GetLineStandard(&line_std_625_allowed, &line_std_525_allowed);

    /*ULive01146908*/
    if ((status!=OK) || ((status==OK) && (line_std_625_allowed == line_std_525_allowed)))
    {
        if (lines_625)
        {
            STORAGE_SetLineStandard(TRUE, FALSE);
        }
        else
        {
            STORAGE_SetLineStandard(FALSE, TRUE);
        }
    }
}

static BOOLEAN IsValidUserProfileCommitMask(_in_ ULONG commit_mask)
{
    BOOLEAN is_valid_commit_mask = FALSE;

    if((commit_mask & COMMIT_USER_DATA_MASK) == COMMIT_USER_DATA_MASK ||
       (commit_mask & COMMIT_PROFILE_SURFMODE_MASK) == COMMIT_PROFILE_SURFMODE_MASK ||
       (commit_mask & COMMIT_HOH_SUBTITLE_FLAG_MASK) == COMMIT_HOH_SUBTITLE_FLAG_MASK ||
       (commit_mask & COMMIT_SUBTITLE_LANGUAGE_MASK) == COMMIT_SUBTITLE_LANGUAGE_MASK ||
       (commit_mask & COMMIT_SUBTITLE_DISPLAY_FLAG_MASK) == COMMIT_SUBTITLE_DISPLAY_FLAG_MASK ||
       (commit_mask & COMMIT_BANNER_DISPLAY_TIMEOUT_MASK) == COMMIT_BANNER_DISPLAY_TIMEOUT_MASK ||
       (commit_mask & COMMIT_REMINDER_NOTIFICATION_TIME_MASK) == COMMIT_REMINDER_NOTIFICATION_TIME_MASK ||
       (commit_mask & COMMIT_TRICKMODE_JUMP_DURATION_MASK) == COMMIT_TRICKMODE_JUMP_DURATION_MASK)
    {
        is_valid_commit_mask= TRUE;
    }
    return is_valid_commit_mask;
}

#ifdef FEATURE_TIME_BASED_BLOCK
static void HandleTimeBasedBlockConfigChange(_in_ UBYTE block_mode)
{
    if (block_mode == TIME_BASED_BLOCKED_MODE_MASTER_LOCK)
    {
        TIMEBASEDBLOCK_EventHandler(TIME_BASED_BLOCK_EV_CONFIG_CHANGE);
    }
	else if(block_mode == TIME_BASED_BLOCKED_MODE_SERVICE_LOCK)
	{
		BLOCKED_ProcessTimeBasedBlock();
	}
	EPGE_DBG(("SetTimeBasedBlockConfig"));
}
#endif

#ifdef FEATURE_TIME_BASED_BLOCK
#ifdef FEATURE_AMS
static void HandleTimeBasedBlockConfigLogging(_in_ STORAGE_TIME_BASED_BLOCK_CONFIG *old_time_based_block_config,
                                                            _in_ STORAGE_TIME_BASED_BLOCK_CONFIG *new_time_based_block_config,
                                                            _in_ UBYTE block_mode)
{
    STATUS          ams_status = ERROR;
    AMS_DATA_BUCKET data       = {{0}};

    data.ams_log_info.data_type = AMS_DATA_TYPE_CHANNEL_LOCK;
    data.ams_log_info.action_id = AMS_ACTION_ID_CHANGED;

    if (block_mode == TIME_BASED_BLOCKED_MODE_MASTER_LOCK)
    {
        data.data_set.channel_lock.channel_lock_type = MASTER_LOCK;
        data.data_set.channel_lock.setting.master_lock_info.old_value = old_time_based_block_config->enabled;
        data.data_set.channel_lock.setting.master_lock_info.new_value = new_time_based_block_config->enabled;
        ams_status = AMSDATA_MakePayloadAndLog(&data);
        EPGE_DBG(("HandleTimeBasedBlockConfigLogging: AMSDATA_MakePayloadAndLog:status[%d]",
                   ams_status));
    }
    else if(block_mode == TIME_BASED_BLOCKED_MODE_SERVICE_LOCK)
    {
        data.data_set.channel_lock.channel_lock_type = TIME_LOCK;
        data.data_set.channel_lock.setting.time_lock_info.old_start_time = (old_time_based_block_config->start_time) % SECONDS_PER_DAY;
        data.data_set.channel_lock.setting.time_lock_info.old_end_time = (old_time_based_block_config->end_time) % SECONDS_PER_DAY;
        data.data_set.channel_lock.setting.time_lock_info.old_repeat_days = old_time_based_block_config->repeat_days;
        data.data_set.channel_lock.setting.time_lock_info.old_recurrence_mode = old_time_based_block_config->recurrence_mode;

        data.data_set.channel_lock.setting.time_lock_info.new_start_time = (new_time_based_block_config->start_time) % SECONDS_PER_DAY;
        data.data_set.channel_lock.setting.time_lock_info.new_end_time = (new_time_based_block_config->end_time) % SECONDS_PER_DAY;
        data.data_set.channel_lock.setting.time_lock_info.new_repeat_days = new_time_based_block_config->repeat_days;
        data.data_set.channel_lock.setting.time_lock_info.new_recurrence_mode = new_time_based_block_config->recurrence_mode;

        ams_status = AMSDATA_MakePayloadAndLog(&data);
        EPGE_DBG(("HandleTimeBasedBlockConfigLogging: AMSDATA_MakePayloadAndLog:status[%d]",
                   ams_status));
    }
    EPGE_DBG(("HandleTimeBasedBlockConfigLogging"));
}
#endif
#endif


#ifdef FEATURE_GPRS_PROXIMITY
static void InitGPRSServerInfo(void)
{
    STATUS status = ERROR;

    status = GPRS_ConfigureServerInfoOnBootup();

    if (status != OK)
    {
        EPGE_DBG(("InitGPRSServerInfo:: Inititialization failed !!!"));
    }
}
#endif /* FEATURE_GPRS_PROXIMITY */

static void InitBoxPurchaseModeInCore(void)
{
    UBYTE purchase_mode = 0;

    if (OK == STORAGE_API_GetBoxPurchaseMode(&purchase_mode))
    {
        if (purchase_mode == THIRD_PARTY_PURCHASE_MODE)
        {
            APISetCoreConfigParam(THIRD_PARTY_PURCHASE_BIT_STATUS,(TAG)TRUE);
        }
        else
        {
            APISetCoreConfigParam(THIRD_PARTY_PURCHASE_BIT_STATUS,(TAG)FALSE);
        }
    }
}

/* This function is to resize OSD screen size at Boot up. It will take last stored safe area value
    from NVRAM and update Graphics to resize the OSD plane. */
static void InitSDOSDSafeArea(void)
{
    STATUS status = ERROR;
    STORAGE_SD_OSD_SAFE_AREA osd_area = {0};

    status = STORAGE_API_GetSDOSDSafeArea(&osd_area);
    if (OK == status)
    {
        status = APIDavinci_SetSDOutputArea(osd_area.x_co_ordinate, osd_area.y_co_ordinate,osd_area.width, osd_area.height);
        EPGE_DBG(("InitSDOSDSafeArea: APIDavinci_SetSDOutputArea status[%d]", status));
    }
    else
    {
        EPGE_DBG(("InitSDOSDSafeArea: STORAGE_API_GetSDOSDSafeArea status[%d]", status));
    }
}

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
static STATUS DeriveLNBConfigFromNetworkConfig(_in_ USHORT nv_index,
                                                _in_ NETWORK_CONFIG *config)
{
    STATUS status = OK;
    NVRAM_NETWORK_INFO nv_network_info = {0} ;
    NVRAM_NETWORK_CONFIG nv_network_config = {0} ;
    NVRAM_LNB_CONFIG nv_lnb_config = {0} ;
    CLIENT_NETWORK_INFO info = {0};
    LNB_CONFIG lnb = {0};
    USHORT satcr_no = 0;

    EPGE_DBG(("GetLNBConfigFromNetworkConfig: config->network_id = %u, nv_index = %u",config->network_id,nv_index));

    if((config->network_id != 0) && (nv_index < EPGE_NV_MAX_NETWORK_INFO))
    {
        if(OK == CLIENT_GetClientNetworkInfoByIndex((config->network_id-1),&info))
        {
            status |= STORAGE_API_GetNetworkConfig(&nv_network_config, nv_index);
            status |= STORAGE_API_GetLNBConfig(&nv_lnb_config, nv_index);
            status |= STORAGE_API_GetNetworkInfo(&nv_network_info, nv_index);
            EPGE_DBG(("GetLNBConfigFromNetworkConfig: status = %u",status));

            /*nv_network_config*/
            nv_network_config.network_id = info.network_id;
            nv_network_config.tuning_data = info.tuning_data;

            /*nv_lnb_config*/
            nv_lnb_config.nw_id      = nv_network_info.network_id;
            nv_lnb_config.diseqc_port_mapped = DISEQC_MODE_A;

            /*nv_network_info*/
            nv_network_info.diseqc_mode = nv_lnb_config.diseqc_port_mapped;
            nv_network_info.index = nv_index;
            nv_network_info.network_id = nv_network_config.network_id;

            /*Core params*/
            lnb.lo1 = nv_lnb_config.lo1;
            lnb.lo2 = nv_lnb_config.lo2;
            lnb.sw_point = nv_lnb_config.sw_point;
            lnb.invert = (nv_lnb_config.flag & NV_FLAG_INVERT_MASK) ? TRUE : FALSE;
            lnb.polarisation_mode = (POLARISATION_MODES)((nv_lnb_config.flag
                & NV_FPROP_POLARISATION_MASK) >> NV_POLARISATION_BIT_POS);
            satcr_no = nv_index ;
            EPGE_DBG(("GetLNBConfigFromNetworkConfig: lnb.satcr_no = %u",satcr_no));

            if(OK == STORAGE_SetLNBConfigEx(nv_index, &lnb, nv_network_config.tuning_data.network.satellite.orbital_position,
                nv_network_config.tuning_data.network.satellite.west_east_flag,nv_lnb_config.diseqc_port_mapped, satcr_no))
            {
                status |= STORAGE_API_PutNetworkConfig(&nv_network_config, nv_index);
                EPGE_DBG(("GetLNBConfigFromNetworkConfig: NVRAM_PutNetworkConfig: status =%u,network_id = %u, frq = %lu, sy = %lu, Orb = %u, mod = %u, FEC = %u, WE = %u, Pol = %u",status,nv_network_config.network_id,
                    nv_network_config.tuning_data.network.satellite.frequency,
                    nv_network_config.tuning_data.network.satellite.symbol_rate,
                    nv_network_config.tuning_data.network.satellite.orbital_position,
                    nv_network_config.tuning_data.network.satellite.modulation,
                    nv_network_config.tuning_data.network.satellite.FEC_inner,
                    nv_network_config.tuning_data.network.satellite.west_east_flag,
                    nv_network_config.tuning_data.network.satellite.polarisation));

                status |= STORAGE_API_PutLNBConfig(&nv_lnb_config, nv_index);
                EPGE_DBG(("GetLNBConfigFromNetworkConfig: NVRAM_PutLNBConfig: status =%u",status));

                status |= STORAGE_API_PutNetworkInfo(&nv_network_info, nv_index);
                EPGE_DBG(("GetLNBConfigFromNetworkConfig:NVRAM_PutNetworkInfo:  nv_network_info.diseqc_mode = %u, nv_network_info.index = %u, nv_network_info.network_id = %u",nv_network_info.diseqc_mode,nv_network_info.index,nv_network_info.network_id));
                EPGE_DBG(("GetLNBConfigFromNetworkConfig: NVRAM_PutNetworkInfo: status = %u",status));
            }
        }
    }

    EPGE_DBG(("GetLNBConfigFromNetworkConfig: status = %u",status));
    return status;

}
#endif

STATUS STORAGE_GetCustomOSDSettings(_out_ NVRAM_CUSTOM_OSD_SETTINGS* osd_settings)
{
    return  STORAGE_API_GetCustomOSDSettings(osd_settings);
}

#ifdef FEATURE_AMS
void Storage_PostAMSLNBTypeData(_in_ BOOLEAN is_boot,_in_ BOOLEAN is_lnb_config_change,_in_ UBYTE prev_lnb_mode,
                    _in_ UBYTE new_lnb_mode,_in_ USHORT prev_lo1,_in_ USHORT prev_lo2,_in_ USHORT new_lo1,_in_ USHORT new_lo2)
{
    STATUS status = OK;
    NVRAM_LNB_CONFIG lnb_config = {0};
    NVRAM_GENERAL_SETTINGS nvramData = {0};
    AMS_DATA_BUCKET data = {{0}};
    AMS_LNB_TYPE prev_lnb_type;
    AMS_LNB_TYPE new_lnb_type;
    UBYTE lnb_mode = 0;

    data.ams_log_info.data_type = AMS_DATA_TYPE_LNB_SETTING;

    status = STORAGE_API_GetGeneralSettings(&nvramData);
    if (OK == status)
    {
        lnb_mode = (nvramData.satcr_mode & BYTE_LOWER_NIBBLE) + 1;
        if (SATCR_DEVICE_1 == lnb_mode || SUPER_SATCR_EN50607 == lnb_mode || UNIVERSAL == lnb_mode) /*Handling only required LNB modes*/
        {
            if (TRUE == is_boot)
            {
                data.ams_log_info.action_id = AMS_ACTION_ID_NONE;
                if (UNIVERSAL == lnb_mode)
                {
                    status = STORAGE_API_GetLNBConfig(&lnb_config, 0);
                    if (OK == status)
                    {
                        AMSGetLNBTypeBasedOnLOFreq(lnb_config.lo1, lnb_config.lo2, &new_lnb_type);
                    }
                }
                else /*SATCR mode*/
                {
                    new_lnb_type = (lnb_mode == SATCR_DEVICE_1) ? AMS_LNB_TYPE_SATCR: AMS_LNB_TYPE_SUPER_SATCR_EN50607;
                }
                prev_lnb_type = new_lnb_type;
            }
            else
            {
                data.ams_log_info.action_id = AMS_ACTION_ID_CHANGED;
                if (TRUE == is_lnb_config_change) /*Change within LNB Universal settings*/
                {
                    AMSGetLNBTypeBasedOnLOFreq(prev_lo1, prev_lo2, &prev_lnb_type);
                    AMSGetLNBTypeBasedOnLOFreq(new_lo1, new_lo2, &new_lnb_type);
                }
                else
                {
                    if((prev_lnb_mode > UNIVERSAL) && (new_lnb_mode > UNIVERSAL)) /*Change within SATCR settings*/
                    {
                        prev_lnb_type = (prev_lnb_mode == SATCR_DEVICE_1) ? AMS_LNB_TYPE_SATCR: AMS_LNB_TYPE_SUPER_SATCR_EN50607;
                        new_lnb_type = (new_lnb_mode == SATCR_DEVICE_1) ? AMS_LNB_TYPE_SATCR: AMS_LNB_TYPE_SUPER_SATCR_EN50607;
                    }
                    else /*Change from LNB to SATCR settings or vice versa*/
                    {
                        status = STORAGE_API_GetLNBConfig(&lnb_config, 0);
                        if (OK == status)
                        {
                            if (UNIVERSAL == prev_lnb_mode)
                            {
                                AMSGetLNBTypeBasedOnLOFreq(lnb_config.lo1, lnb_config.lo2, &prev_lnb_type);
                                new_lnb_type = (new_lnb_mode == SATCR_DEVICE_1) ? AMS_LNB_TYPE_SATCR: AMS_LNB_TYPE_SUPER_SATCR_EN50607;
                            }
                            else
                            {
                                prev_lnb_type = (prev_lnb_mode == SATCR_DEVICE_1) ? AMS_LNB_TYPE_SATCR: AMS_LNB_TYPE_SUPER_SATCR_EN50607;
                                AMSGetLNBTypeBasedOnLOFreq(lnb_config.lo1, lnb_config.lo2, &new_lnb_type);
                            }
                        }
                    }
                }
            }

            /* Same LNB types will be logged again when switched from LNB mode to SATCR mode,
                 so avoiding this unecessary AMS logging during LNB mode setting changes*/
            if ((OK == status) && ((prev_lnb_type != new_lnb_type) || (TRUE == is_boot)))
            {
                data.data_set.lnb_setting.old_lnb_type = prev_lnb_type;
                data.data_set.lnb_setting.new_lnb_type = new_lnb_type;
                status = AMSDATA_MakePayloadAndLog(&data);
                EPGE_DBG(("PostAMSLNBTypeData:status[%d]",status));
            }
        }
        else
        {
            EPGE_DBG(("Not logging AMS for this LNB mode %d",lnb_mode));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("Failed to get NVRAM general settings : status[%d]",status));
    }
}

/*This is similar logic used in EPG to derive LNB type using LO frequencies*/
static void AMSGetLNBTypeBasedOnLOFreq(_in_ USHORT lo1, _in_ USHORT lo2, _out_ AMS_LNB_TYPE* ams_lnb_type)
{
    if (lo1 == lo2 || lo1 == 0 || lo2 == 0)
    {
        *ams_lnb_type = AMS_LNB_TYPE_SINGLE_BAND;
        if (lo1 == 5150)
        {
            *ams_lnb_type = AMS_LNB_TYPE_C_BAND;
        }
    }
    else
    {
        *ams_lnb_type = AMS_LNB_TYPE_UNIVERSAL_BAND;
    }
}

STATUS STORAGE_LogAMSBootupNumberOfTunerSettings()
{
    STATUS status = OK;
    NVRAM_FRONTEND_CONFIGURATION nv_config = {0} ;

    nv_config.frontend_type = SATELLITE_FRONTEND;
    status = STORAGE_GetFrontEndConfiguration( &nv_config );
    if ( OK == status )
    {
        LogNumOfTunerSettingChange(AMS_ACTION_ID_NONE, nv_config.num_active_tuners, nv_config.num_active_tuners);
    }
    return status;
}
STATUS STORAGE_LogAMSBootupSystemLanguage()
{
    STATUS status = OK;

    PERSISTENT_OSD_CONTROL bootup_sysLang_settings = {0};
    NVRAM_CUSTOM_OSD_SETTINGS default_customosd_settings = {0};
    NVRAM_GENERAL_SETTINGS default_osd_settings = {0};
    NVRAM_SYSTEM_SETTINGS current_system_settings = {0};
    ISO639 default_lang = {0};

    ENGAPIStatesSetApplicationType(A_EPG);

    /* Logging Menu Language into AMS Engine */
    status = STORAGE_GetCustomOSDSettings(&default_customosd_settings);
    if (status == OK)
    {
        memcpy((void*)bootup_sysLang_settings.customOSDLanguage.lang,
            (const void *)default_customosd_settings.lang.lang, sizeof(ISO639));

        memset((void *)default_customosd_settings.lang.lang, 0, sizeof(ISO639));

        bootup_sysLang_settings.commitMask = COMMIT_CUSTOM_OSD_LANGUAGE_MASK;

        LogCustomOSDLanguageChange(AMS_ACTION_ID_OPENED, &default_customosd_settings, &bootup_sysLang_settings);
    }

    /* Logging Info Language into AMS Engine */
    status = STORAGE_GetGeneralSettings(&default_osd_settings);
    if (status == OK)
    {
        memcpy((void*)bootup_sysLang_settings.displayLanguage.lang,
            (const void *)default_osd_settings.box_language.lang, sizeof(ISO639));

        memset((void *)default_osd_settings.box_language.lang, 0, sizeof(ISO639));

        bootup_sysLang_settings.commitMask = COMMIT_DISPLAY_LANGUAGE_MASK;

        LogOSDControlChange(AMS_ACTION_ID_OPENED, &default_osd_settings, &bootup_sysLang_settings);

    }

    /* Logging Audio and Subtitle Language into AMS Engine */
    status = STORAGE_API_GetSystemSettings(&current_system_settings);
    if (status == OK)
    {
        LogPreferenceChange(AMS_ACTION_ID_OPENED, LANG_TYPE_AUDIO, PREF1_LANG, default_lang, current_system_settings.audio_language_1);
        LogPreferenceChange(AMS_ACTION_ID_OPENED, LANG_TYPE_SUBTITLE, PREF1_LANG, default_lang, current_system_settings.subtitle_language_1);
        if (TRUE == CLIENT_EnableAMSForPref2Languages())
        {
            LogPreferenceChange(AMS_ACTION_ID_OPENED, LANG_TYPE_AUDIO, PREF2_LANG, default_lang, current_system_settings.audio_language_2);
            LogPreferenceChange(AMS_ACTION_ID_OPENED, LANG_TYPE_SUBTITLE, PREF2_LANG, default_lang, current_system_settings.subtitle_language_2);
        }
    }

    EPGE_DBG(("STORAGE_LogAMSBootupSystemLanguage: status = %u",status));
    return status;
}

void STORAGE_LogAMSBootupParentalRating(void)
{
    STATUS              status                  = ERROR;
    STATUS              ams_status              = ERROR;
    AMS_DATA_BUCKET     data                    = {{0}};
    UBYTE               current_parental_rating = 0;
    UBYTE               user_id                 = CA_SUPER_USER_ID; /*Single user ID for parental rating*/

    status = STORAGE_GetParentalRating(user_id, &current_parental_rating);

    if (status == OK)
    {
        data.ams_log_info.data_type = AMS_DATA_TYPE_PARENTAL_RATING;
        data.ams_log_info.action_id = AMS_ACTION_ID_NONE;
        data.data_set.setting_data_change.old_data.value = current_parental_rating;
        data.data_set.setting_data_change.new_data.value = current_parental_rating;
        data.data_set.setting_data_change.extra_data = &user_id;
        ams_status = AMSDATA_MakePayloadAndLog(&data);
    }
    EPGE_DBG(("STORAGE_LogAMSBootupParentalRating: status[%d]",status));
}

void STORAGE_LogAMSBootupSatCRUserBandInfo(void)
{
    USHORT                      nvram_index                 = 0;
    STATUS                      ams_status                  = ERROR;
    STATUS                      status                      = ERROR;
    UBYTE                       ams_tuner_count             = 0;
    UBYTE                       idx                         = 0;
    USHORT                      satcr_idx                   = 0; /*Single SATCR index*/
    NVRAM_SATCR_CONFIG          satcr_config                = {0};
    AMS_DATA_BUCKET             data                        = {{0}};
    AMS_SATCR_UB_INFO           ams_user_band_info          = {0};
    UBYTE                       ams_data_index              = 0;
    NVRAM_GENERAL_SETTINGS      nvramData                   = {0};
    UBYTE                       lnb_mode                    = 0;

    status = STORAGE_API_GetGeneralSettings(&nvramData);
    if (OK == status)
    {
        /* lnb mode equal to device id + 1*/
        lnb_mode = (nvramData.satcr_mode & BYTE_LOWER_NIBBLE) + 1;
        if (SATCR_DEVICE_1 == lnb_mode || SUPER_SATCR_EN50607 == lnb_mode) /*Checking for SATCR Modes*/
        {
            status = STORAGE_API_GetSATCRConfig(&satcr_config, satcr_idx);
            if ( status == OK)
            {
                /*This loop gets number of tuners for which user band number is associated*/
                for(nvram_index = 0; nvram_index < MAX_USERBAND; ++nvram_index)
                {
                    /*Tuner ID with assigned user band will be non-zero in NVRAM*/
                    if (satcr_config.tuner_id[nvram_index] != 0)
                    {
                        ams_user_band_info.tuner_id[ams_tuner_count] = satcr_config.tuner_id[nvram_index];
                        ams_user_band_info.user_band[ams_tuner_count] = satcr_config.user_band[nvram_index];
                        ams_tuner_count++;
                    }
                }

                data.ams_log_info.data_type = AMS_DATA_TYPE_SATCR_UB_INFO;
                data.ams_log_info.action_id = AMS_ACTION_ID_NONE;
                /*One extra byte to specify number of active userbands*/
                data.data_set.epg_data.length = ams_tuner_count + 1;
                data.data_set.epg_data.private_data[ams_data_index] = ams_tuner_count;
                ams_data_index++;

                /*For some scenarios, the tuner ID's are not in order, so reordering
                        and getting the user band number in order of tuner IDs T1, T2,... */

                for(idx = 1; idx <= ams_tuner_count; ++idx)
                {
                    for(nvram_index = 0; nvram_index < MAX_USERBAND; ++nvram_index)
                    {
                        if (ams_user_band_info.tuner_id[nvram_index] == idx)
                        {
                            data.data_set.epg_data.private_data[ams_data_index] = ams_user_band_info.user_band[nvram_index];
                            ams_data_index++;
                        }
                    }
                }
                ams_status = AMSDATA_MakePayloadAndLog(&data);
            }
        }
        else
        {
            EPGE_DBG(("Not in SATCR mode, so not logging user band info"));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("Failed to get NVRAM general settings : status[%d]",status));
    }
}

#if defined(FEATURE_SELECT_NETWORK_INTERFACE)  || defined(FEATURE_NW_USER_PREF_WITHOUT_REBOOT)
void STORAGE_LogAMSBootupNetworkPreference(void)
{
    PERSISTENT_RETURNPATH_CONFIG ret_path_config = {0};
    STATUS  status = ERROR;
    AMS_DATA_BUCKET data = {{0}};

    if (OK == ENGAPIStorageGetReturnPathConfiguration(&ret_path_config))
    {
        data.ams_log_info.data_type = AMS_DATA_TYPE_NETWORK_PREFERENCE;
        data.ams_log_info.action_id = AMS_ACTION_ID_NONE;

        data.data_set.setting_data_change.new_data.value = ret_path_config.device_type;

        status = AMSDATA_MakePayloadAndLog(&data);
        EPGE_DBG(("STORAGE_LogAMSBootupNetworkPreference: ams_data_type[%d], ams_action_ID[%d], old_value[%d] status[%d]",
            AMS_DATA_TYPE_NETWORK_PREFERENCE, AMS_ACTION_ID_NONE, ret_path_config.device_type, status));
    }
}
#endif

void STORAGE_LogAMSBootupDiskSpaceDeletionMode(void)
{
    STATUS  status = ERROR;
    AMS_DATA_BUCKET data = {{0}};
    NVRAM_XTV_GENERAL_SETTINGS nvramData = {0};

    status = STORAGE_API_GetXtvGeneralSettings (&nvramData);

    if (OK == status)
    {
        data.ams_log_info.data_type = AMS_DATA_TYPE_DISK_SPACE_DELETION_MODE;
        data.ams_log_info.action_id = AMS_ACTION_ID_NONE;

        data.data_set.setting_data_change.new_data.value = nvramData.disk_event_deletion_mode;
        data.data_set.setting_data_change.old_data.value = nvramData.disk_event_deletion_mode;

        status = AMSDATA_MakePayloadAndLog(&data);
        EPGE_DBG(("STORAGE_LogAMSBootupDiskSpaceDeletionMode: ams_data_type[%d], ams_action_ID[%d], old_value[%d] status[%d]",
            data.ams_log_info.data_type, data.ams_log_info.action_id, nvramData.disk_event_deletion_mode, status));
    }
}

void STORAGE_LogAMSBootupLNBSatelliteConfig(void)
{
    NVRAM_NETWORK_INFO      info            = {0};
    NETWORK_CONFIG          config          = {{{0}}};
    AMS_DATA_BUCKET         data            = {{0}};
    STATUS                  ams_status      = ERROR;
    USHORT                  nvram_index     = 0;

    data.ams_log_info.data_type = AMS_DATA_TYPE_LNB_SAT_CONFIG_SETTING;
    data.ams_log_info.action_id = AMS_ACTION_ID_NONE;

    for (nvram_index = 0; nvram_index < EPGE_NV_MAX_NETWORK_INFO; nvram_index++)
    {
        ams_status = ENGAPIStorageGetNetworkConfig(nvram_index, &config);
        ams_status |= STORAGE_API_GetNetworkInfo(&info, nvram_index);

        if (OK == ams_status)
        {
            data.data_set.satellite_lnb_data.prev_orbital_position = config.transport_stream.ts_delivery_descriptor.network.satellite.orbital_position;
            data.data_set.satellite_lnb_data.prev_west_east_flag   = config.transport_stream.ts_delivery_descriptor.network.satellite.west_east_flag;
            data.data_set.satellite_lnb_data.prev_diseqc_mode      = info.diseqc_mode;
            data.data_set.satellite_lnb_data.curr_orbital_position = config.transport_stream.ts_delivery_descriptor.network.satellite.orbital_position;
            data.data_set.satellite_lnb_data.curr_west_east_flag   = config.transport_stream.ts_delivery_descriptor.network.satellite.west_east_flag;
            data.data_set.satellite_lnb_data.curr_diseqc_mode      = info.diseqc_mode;

            ams_status = AMSDATA_MakePayloadAndLog(&data);
            EPGE_DBG(("STORAGE_LogAMSBootupLNBSatelliteConfig: AMSDATA_MakePayloadAndLog:status[%d]", ams_status));
        }
    }
}
#endif /*FEATURE_AMS*/

#ifdef COEXIST_SATCR4UB_AND_SATCR24UB
/*******************************************************************************
*  Function Name : GetPortNumberBasedOnSatCRMode
*  Description   : Based on satcr lnb mode in the nvram, retrieve port no.
*
*  Parameters    : NO
*  Returns       : satcr_port_no
********************************************************************************/

static USHORT GetPortNumberBasedOnSatCRMode()
{
    STATUS  status = ERROR;
    USHORT satcr_port_no = 0;
    USHORT current_satcr_mode = 0;
    NVRAM_GENERAL_SETTINGS nvramData = {0};
    status =  STORAGE_API_GetGeneralSettings(&nvramData);
    if (status == OK)
    {
        current_satcr_mode = nvramData.satcr_mode & BYTE_LOWER_NIBBLE;
        ++current_satcr_mode; /* LNB mode saved in NVRAM will be a value decremented by 1 */
        status = Client_GetDefaultSATCRDeviceInfo(current_satcr_mode, &satcr_port_no);
        if (status != OK)
        {
            EPGE_DBG(("GetPortNumberBasedOnSatCRMode fetching Client_GetDefaultSATCRDeviceInfo is failed : status[%d]",status));
        }
    }
    return satcr_port_no;
}
#endif /* COEXIST_SATCR4UB_AND_SATCR24UB */

STATUS STORAGE_HandleIPRenewal(void)
{
    STATUS status = ERROR;
#ifdef FEATURE_IP_SUPPORT
    PERSISTENT_IPCONFIG_CONTROL ip_config_control =   {0};
    ip_config_control.device_type = APIGetNWDevType();
    if(INVALID_DEV != ip_config_control.device_type)
    {
#ifdef FEATURE_MULTI_IF_COEXISTENCE_SUPPORT
         /* Get IPConfig settings */
        /*TODO: device_type 0 passed always considering eth0 only
          multiple interface reset need to implemented.*/
         status = ENGAPIStorageGetIPConfigControlEx(&ip_config_control);
#else
         /* Get IPConfig settings */
         status = ENGAPIStorageGetIPConfigControl(&ip_config_control);
#endif/*FEATURE_MULTI_IF_COEXISTENCE_SUPPORT*/
        if (status == OK)
        {
            /* Set IPConfig settings */
#ifdef FEATURE_MULTI_IF_COEXISTENCE_SUPPORT
            status = ENGAPIStorageSetIPConfigControlEx(&ip_config_control);
#else
            status = ENGAPIStorageSetIPConfigControl(&ip_config_control);
#endif/*FEATURE_MULTI_IF_COEXISTENCE_SUPPORT*/
        }
    }
#endif /*FEATURE_IP_SUPPORT*/
    EPGE_DBG(("STORAGE_InitIPRenew: status = %u",status));
    return status;
}

STATUS ENGAPIStorageGetEPGTransparencyLevel(_out_ EPG_TRANSPARENCY_LEVEL *epg_transp_level)
{
    STATUS status = ERROR;
    NVRAM_GENERAL_SETTINGS_EX general_settings_ex = {0};

    status = STORAGE_GetGeneralSettingsEx(&general_settings_ex);
    if (OK == status)
    {
        *epg_transp_level = general_settings_ex.epg_transparency_level;
    }

    return status;
}

STATUS ENGAPIStorageSetEPGTransparencyLevel(_in_ EPG_TRANSPARENCY_LEVEL epg_transp_level)
{
    STATUS status = ERROR;
    NVRAM_GENERAL_SETTINGS_EX general_settings_ex = {0};

    status = STORAGE_GetGeneralSettingsEx(&general_settings_ex);
    if (OK == status)
    {
        general_settings_ex.epg_transparency_level = epg_transp_level;
        status = STORAGE_PutGeneralSettingsEx(&general_settings_ex);
    }
    return status;
}

void SYSTEM_RegisterSystemUIHandlerVolume(_in_ SystemUINativeVolumeCallback callback)
{
    EPGE_ENTRY_DBG(("SYSTEM_RegisterSystemUIHandlerVolume"));

    f_notifyVolumeSystemUIHandler = callback;

    EPGE_EXIT_DBG(("SYSTEM_RegisterSystemUIHandlerVolume"));
}

STATUS STORAGE_SetAudioVolumeToCore(_in_ BYTE  set_level,_in_ BOOLEAN force_unmute)
{
    STATUS status = ERROR;
    SHORT   volume_level = 0;
    BOOLEAN mute_status  = FALSE;
    BYTE    get_level   = 0;

    EPGE_DBG(("STORAGE_SetAudioVolumeToCore set_level = [%d] force_unmute= [%d]", set_level, force_unmute));
    status = APIGetVolume(&get_level,&get_level);
    EPGE_DBG(("STORAGE_SetAudioVolumeToCore get_level = [%d]", get_level));
    if ((get_level != set_level) || ((get_level == set_level) && (force_unmute == TRUE)))
    {
        if (force_unmute == TRUE)
        {
            status = APIGetMuteStatus(&mute_status);
            EPGE_DBG(("STORAGE_SetAudioVolumeToCore mute_status = [%d]", mute_status));
            /*If muted, unmute it before changing the volume*/
            if (mute_status == TRUE)
            {
                ENGAPISystemSetMuteState(FALSE, FALSE);
            }
        }
        if(get_level != set_level)
        {
            status = SetAudioVolumeToCore(set_level, set_level);
            EPGE_DBG(("STORAGE_SetAudioVolumeToCore set_level = [%d] status = [%d]", set_level, status));

            /* Notify the volumelevel change to TMS */
            if(f_notifyTMSStorageSettingsChange != NULL)
            {
                volume_level = set_level;
                f_notifyTMSStorageSettingsChange(VOLUME_LEVEL, &volume_level);
            }
        }

        /*Even the display should shown if volume reaches the max value*/
        if (f_notifyVolumeSystemUIHandler != NULL)
        {
            ENGAPIStorageGetAudioVolume(&volume_level);
            f_notifyVolumeSystemUIHandler((USHORT)volume_level);
        }
    }
    return status;
}

STATUS STORAGE_GetSATCRIndexbyDeviceId(_in_ UBYTE satcr_device,_in_ UBYTE *satcr_index)
{
    ULONG dev_id_list[DEVICE_NONE] = {0};
    STATUS status = ERROR;
    UBYTE count = 0;

    if ((NULL != satcr_index) && (OK == ENGAPISystemGetSupportedSATCRDevices(dev_id_list)))
    {
        for(count = 0; count < DEVICE_NONE; count++)
        {
            if (satcr_device == dev_id_list[count])
            {
                *satcr_index = count;
                status = OK;
                break;
            }
        }
    }

    return status;
}

void STORAGE_HandleNewNit(void)
{
    STATUS status = NOT_OK;
    UBYTE linkage_type = 0;
    TABLE_TYPE_LINKAGE_DESC table_type = TABLE_TYPE_NIT;
    UBYTE lang_enable = 0;
    LOCATOR serv_locator = {0};
    UBYTE buffer[ON_SCREEN_LANG_ENABLE_NIT_LINKAGE_LEN] = {0};
    USHORT length = ON_SCREEN_LANG_ENABLE_NIT_LINKAGE_LEN;

    if (EPGE_NV_MAX_ON_SCREEN_LANG > 0)
    {
        if (OK == CLIENT_GetLinkageTypePerFeature(table_type, LINKAGE_DESC_DATA_ON_SCREEN_LANGUAGE_ENABLE, &linkage_type))
        {
            status = ENGAPIDvbSimGetLinkageService(TABLE_TYPE_NIT, linkage_type, buffer, &length, &serv_locator);
        }
        if (OK == status)
        {
            lang_enable = *buffer; /* copy one byte lang signled */
            status = STORAGE_API_PutOnScreenLangEnable(lang_enable);
        }
    }
}

static BOOLEAN IsSuperLNBModeActive(void)
{
    STATUS status = NOT_OK;
    BOOLEAN is_super_lnb_active = FALSE;

    status = STORAGE_IsSuperLNBModeActive(&is_super_lnb_active);

    return is_super_lnb_active;
}

#ifdef FEATURE_HDMI_CEC_SUPPORT
STATUS ENGAPIStorageGetHDMICECSettings(
    _out_ STORAGE_NVRAM_HDMI_CEC_SETTINGS *cec_settings)
{
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("ENGAPIStorageGetHDMICECSettings"));
    status = STORAGE_API_GetHDMICECSettings(cec_settings);
    EPGE_EXIT_DBG(("ENGAPIStorageGetHDMICECSettings status[%d]", status));
    return status;
}

STATUS ENGAPIStorageSetHDMICECSettings(
    _in_ const STORAGE_NVRAM_HDMI_CEC_SETTINGS *cec_settings)
{
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("ENGAPIStorageSetHDMICECSettings"));
    status = STORAGE_API_PutHDMICECSettings(cec_settings);
    EPGE_EXIT_DBG(("ENGAPIStorageSetHDMICECSettings status[%d]", status));
    return status;
}
#endif /* FEATURE_HDMI_CEC_SUPPORT */
