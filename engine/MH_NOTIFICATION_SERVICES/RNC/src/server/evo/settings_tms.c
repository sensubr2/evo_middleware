/*
    Copyright (c) Synamedia Limited 2019


    P R O P R I E T A R Y & C O N F I D E N T I A L


    The copyright of this code and related documentation together with

    any other associated intellectual property rights are vested in

    Synamedia Limited and may not be used except in accordance with the terms

    of the licence that you have entered into with Synamedia Limited.

    Use of this material without an express license from Synamedia Limited

    shall be an infringement of copyright and any other intellectual

    property rights that may be incorporated with this material.

*/

/******************************************************************************
*  Project Name        :  EVO_CONNECT
*
*  Task/Module Name    :  RNC
*
*  File Name           :  settings_tms.c
*
*  Author Name         :  Anto Pradiph
*
*  Description         :  Interfaces to form the json data for settings and
                          notify to NSCLient
******************************************************************************/

/*****************************************************************************
 Includes
 ****************************************************************************/

/* Core specefic */
#include "type.h"
#include "hditype.h"
#include "device.h"
#include "xtv1_037.h"

#include "apitype.h"
#include "apigui.h"
#include "apidev.h"
#include "apidld.h"
#include "apidlddg.h"
#include "apisienq.h"
#include "apiinit.h"
#include "apicagen.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine Specefic */
#include "appbase.h"
#include "dvbsim.h"
#include "appevent.h"
#include "dvbsim.h"
#include "blocked.h"
#include "xtvcontrol.h"
#include "pluggabledevice.h"
#include "transportstream.h"
#include "networksearch.h"
#include "parental.h"

#include "videoguard.h"
#include "data2ird.h"
#include "system.h"
#include "storage.h"
#include "diagnostics.h"
#ifdef FEATURE_WIFI_CLIENT_SUPPORT
#include "wifi.h"
#endif

/* RNC */
#include "ip_xmpp_adpt.h"
#include "system_common.h"
#include "rnc_msg.h"
#include "asn1_enc_plugin.h"
#include "tms_msg_target_ids.h"

#include "vws_common.h"
#include "vws_json.h"
#include "vwss_sp.h"
#include "vwss_sp_common.h"
#include "systemutil_json.h"
#include "vwss_sp_ref_devices.h"
#include "vwss_sp_ref_user_profiles.h"

#include "vwss_sp_middleware_api.h"
#include "vwss_api_types.h"
#if defined(FEATURE_CLIENT_TIME_UPDATE) && defined(ENABLE_NOTIFICATION_SERVER_SUPPORT)
#include "vwss_api_types.h"
#include "vwss_private_api.h"
#endif

#ifdef ENABLE_RNC_REF_SCHEMA_SUPPORT
#include "vwss_api_types.h"
#include "ref_notifications.h"
#include "locator.h"
#include "streamstate.h"
#endif

#include "settings_tms.h"

/* SafeC includes */
#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif


/*****************************************************************************
 Defines
 ****************************************************************************/
#define SMART_CARD_ID_MAX_LENGTH        12
#define INVALID_STB_ID                  0xFF

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)        printf("[Settings TMS] : "); printf params; printf("\n")//TODO :: correct me
    #define EPGE_ENTRY_DBG(params)  printf("[Settings TMS] : "); printf params; printf(" Entry ..!!\n")//TODO :: correct me
    #define EPGE_EXIT_DBG(params)   printf("[Settings TMS] : "); printf params; printf(" Exit ..!!\n")//TODO :: correct me
    #define EPGE_ERROR_DBG(params)  printf("[Settings TMS] : ERROR - "); printf params; printf("\n")//TODO :: correct me
#else
    #define EPGE_DBG(params)
    #define EPGE_ENTRY_DBG(params)
    #define EPGE_EXIT_DBG(params)
    #define EPGE_ERROR_DBG(params)
#endif
static void VideoResolutionChanged(ULONG* video_resolution);
static void VideoRefreshRateChanged(ULONG* video_refresh_rate);
static void AudioPreferenceChanged(SETTINGS_TYPE settings_type, ULONG* audio_pref_settings);
static void BoxLanguageChanged(ISO639* payload);
static void VolumeChanged(ULONG* volume_level);
static void MuteStateChanged(ULONG* mute_state);
static void CountryCodeChanged(UBYTE* payload);
static void HDMIAudioDelayChanged(USHORT * hdmi_audio_delay_ptr);
static void SPDIFAudioDelayChanged(USHORT * spdif_audio_delay_ptr);
static void SmartCardConfigChanged(ULONG* new_card_id);
static STATUS GetFormattedVersionString(UBYTE* version_string, const UBYTE* unformatted_swversion, const UBYTE* driver_version);
static STATUS SendTMSEvent(uint16_t functionID, uint8_t* msg, uint32_t msg_size);
static void SmartCardExConfigChanged(ULONG* new_card_id);
static void HouseholdIdChanged(UBYTE* hh_id);


/*****************************************************************************
 Global static variable
 ****************************************************************************/
static SETTINGS_TMS_CONTEXT *this;

/*****************************************************************************
 Function definction
 ****************************************************************************/
#ifdef  ENABLE_LP64_SUPPORT
SYSTEM_STATUS SETTINGS_TMS_Init(SETTINGS_TMS_LISTENER handler, uintptr_t usertag)
#else
SYSTEM_STATUS SETTINGS_TMS_Init(SETTINGS_TMS_LISTENER handler, uint32_t usertag)
#endif
{
    static SETTINGS_TMS_CONTEXT settings_tms_ctx = {0};

    EPGE_ENTRY_DBG(("SETTINGS_TMS_Init..!! "));

    this = &settings_tms_ctx;

    this->listener = handler;
    this->prvdata  = usertag;

#ifdef FEATURE_REF_API_SUPPORT
    VWSS_Ref_Devices_RegisterTMSSettingsChangedCB(SETTINGS_TMS_DeviceSettingsChanged);

    VWSS_SP_Ref_User_Profile_RegisterTMSSettingsChangedCB(SETTINGS_TMS_UserProfileSettingsChanged);
#endif

    ENGAPIStorageRegisterTMSSettingsChangeHandler(SETTINGS_TMS_StorageSettingsChanged);

    ENGAPISystemRegisterTMSSettingsChangeHandler(SETTINGS_TMS_SystemSettingsChanged);

    ENGAPIVideoguardRegisterTMSSettingsChangeHandler(SETTINGS_TMS_CASettingsChanged);

    ENGAPISystemRegisterTMSHouseholdIdChangeHandler(SETTINGS_TMS_HouseholdIdChanged);

    EPGE_EXIT_DBG(("SETTINGS_TMS_Init..!! "));
    return SYSTEM_STATUS_OK;
}

void  SETTINGS_TMS_NotifySettingsOnBootup(void)
{
    NVRAM_HD_SETTINGS   nvram_hd_settings = {0};
    NVRAM_DOLBY_DIGITAL_SETTINGS dolby_digital_settings = {0};
    NVRAM_GENERAL_SETTINGS gen_settings = {0};
    NVRAM_IPCONFIG_CONTROL ip_config_control = {0};
    NVRAM_REGION_INFO region_info = {0};
    NVRAM_AUDIO_CONTROL audio_delay_data = {0};
    VWS_JSON_Context_t json_data = {0};
    STATUS status = NOT_OK;
    errno_t err_status = EINVAL;
    char language[MAX_LANGUAGE_LENGTH] = {0};
    char country[MAX_COUNTRY_CODE_LENGTH] = {0};
    COUNTRY_CODE country_code = {0};
    UBYTE region_id=0;
    ULONG device_type = 0;
    USHORT volume_level = 0;
    ULONG resolution = 0;
    ULONG video_refresh_rate = 0;
    ULONG audio_out_pref = 0;
    BOOLEAN mute_state = 0;
    DIAGNOSTICS_HARDWARE stb_hw_data = {0};
    UBYTE manufacturer_id= 0;
    UBYTE model_id = 0;
    UBYTE hardware_id = 0;
    ULONG card_id = 0;
    UBYTE formatted_sw_version[VERSION_STRING_SIZE] = {0};
    DIAGNOSTICS_DRIVER driver_diagnostics = {0};
    STORAGE_UPNP_DEVICE_SETTINGS upnp_settings = {0,0,0,{0}};
    static BOOLEAN bootup_settings_notifed = FALSE;
    DIAGNOSTICS_SOFTWARE software_diagnostics = {0};
    BYTE left_level = 0;
    BYTE right_level = 0;
    UBYTE temp_str[CA_STB_MAX_DATA_LENGTH] = {0};
    UBYTE actual_card_id_str[CA_STB_MAX_DATA_LENGTH] = {0};
    UBYTE card_id_checkdigit = 0;
    UBYTE data[MAX_STB_PROP_DATA_LENGTH] = {0};
    ULONG length = 0;
    UBYTE hexa_ca_stb_id[CA_STB_MAX_DATA_LENGTH] = {0};
    UBYTE temp_ca_stb_id[CA_STB_MAX_DATA_LENGTH] = {0};
    UBYTE stb_id[VWSS_HEX_BYTE_STRING_LEN + 1]={0};
    ULONG idx = 0;

    EPGE_ENTRY_DBG(("SETTINGS_TMS_NotifySettingsOnBootup "));

    if (bootup_settings_notifed == FALSE)
    {
        bootup_settings_notifed = TRUE;
        do
        {
            if( !SYSTEM_STATUS_IS_OK(VWS_JSON_Context_Init(&json_data)))
            {
                EPGE_ERROR_DBG(("VWS_JSON_Context_Init -> Failed"));
                break;
            }
            else if( !SYSTEM_STATUS_IS_OK(VWS_JSON_StartObject(&json_data)))
            {
                EPGE_ERROR_DBG(("VWS_JSON_StartObject -> Failed"));
                break;
            }

            /* To Do: Resolution to be extracted from active mode based on RF_MODE */

            status = STORAGE_API_GetHDSettings(&nvram_hd_settings);
            if(status == OK)
            {
                resolution = (ULONG)(nvram_hd_settings.active_video_mode);
                /* Setting the value to AUTO. If it's not Auto, then parse the value using Refresh Rate Mask */
                video_refresh_rate = RF_AUTO;
                if( resolution != DR_AUTO)
                {
                    resolution = (ULONG)((resolution) >> BIT_TO_SHIFT);
                    video_refresh_rate = (ULONG)((nvram_hd_settings.active_video_mode) & REFRESH_RATE_MASK);
                }

                EPGE_DBG(("SETTINGS_TMS_NotifySettingsOnBootup active_video_mode %x, resolution %x, video_refresh_rate %x..!!",
                            nvram_hd_settings.active_video_mode, resolution, video_refresh_rate));

                if ( !SYSTEM_STATUS_IS_OK(VWS_Format_Uint32_Property_To_JSON(&json_data, TMS_TAG_DEVICE_DISPLAY_RESOLUTION,
                                                                                        (uint32_t)resolution)))
                {
                    EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON -> Failed to Add display resolution"));
                    break;
                }

                if (!SYSTEM_STATUS_IS_OK(VWS_Format_Uint32_Property_To_JSON(&json_data, TMS_TAG_VIDEO_REFRESH_RATE,
                                                                                        (uint32_t)video_refresh_rate)))
                {
                    EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON -> Failed to Add Video Refresh Rate"));
                    break;
                }
            }

            status = STORAGE_API_GetDolbyDigitalSettings(&dolby_digital_settings, (USHORT)DIGITAL_AUDIO_DEVICE_HDMI);
            if(status == OK)
            {
                audio_out_pref = dolby_digital_settings.audioOutputPreference;
                if ( !SYSTEM_STATUS_IS_OK(VWS_Format_Uint32_Property_To_JSON(&json_data, TMS_TAG_HDMI_AUDIO_PREFERENCE, (uint32_t)audio_out_pref)))
                {
                    EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON -> Failed to Add HDMI Audio Preference"));
                    break;
                }
            }

            status = STORAGE_API_GetDolbyDigitalSettings(&dolby_digital_settings, (USHORT)DIGITAL_AUDIO_DEVICE_IEC958);
            if(status == OK)
            {
                audio_out_pref = dolby_digital_settings.audioOutputPreference;
                if ( !SYSTEM_STATUS_IS_OK(VWS_Format_Uint32_Property_To_JSON(&json_data, TMS_TAG_SPDIF_AUDIO_PREFERENCE, (uint32_t)audio_out_pref)))
                {
                    EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON -> Failed to Add SPDIF Audio Preference"));
                    break;
                }
            }

            status = STORAGE_API_GetGeneralSettings(&gen_settings);
            if(status == OK)
            {
                err_status = memcpy_s((void *)language,
                                      (rsize_t)(MAX_LANGUAGE_LENGTH-1),
                                      (const void*)gen_settings.box_language.lang,
                                      (rsize_t)(MAX_LANGUAGE_LENGTH-1));

                if(EOK == err_status)
                {
                    language[MAX_LANGUAGE_LENGTH] = 0;
                    if ( !SYSTEM_STATUS_IS_OK(VWS_Format_String_Property_To_JSON(&json_data, TMS_TAG_BOX_LANGUAGE, language)))
                    {
                        EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON -> Failed to Add language"));
                        break;
                    }
                }
                else
                {
                    EPGE_ERROR_DBG(("memcpy_s failed for language"));
                }
            }

            status = ENGAPIVideoguardGetCountryAndRegion(&country_code,&region_id);
            if(status == OK)
            {
                err_status = memcpy_s((void *)country,
                                      (rsize_t)(MAX_COUNTRY_CODE_LENGTH-1),
                                      (const void*)country_code.country,
                                      (rsize_t)(MAX_COUNTRY_CODE_LENGTH-1));

                if(EOK == err_status)
                {
                    country[MAX_COUNTRY_CODE_LENGTH] = 0;
                    if ( !SYSTEM_STATUS_IS_OK(VWS_Format_String_Property_To_JSON(&json_data, TMS_TAG_COUNTRY_CODE, country)))
                    {
                        EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON -> Failed to Country Code"));
                        break;
                    }
                }
                else
                {
                    EPGE_ERROR_DBG(("memcpy_s failed for country code"));
                }
            }
            else
            {
                EPGE_ERROR_DBG(("ENGAPIVideoguardGetCountryAndRegion failed for country code status %d",status));
            }

            status = STORAGE_API_GetIPConfigControl(&ip_config_control, (USHORT)0); // To Do: repalce hardcoding with MACRO
            if(status == OK)
            {
                device_type = ip_config_control.device_type;
                if ( !SYSTEM_STATUS_IS_OK(VWS_Format_Uint32_Property_To_JSON(&json_data, TMS_TAG_NETWORK_TYPE, (uint32_t)device_type)))
                {
                    EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON -> Failed to Network Type"));
                    break;
                }
            }
            /*
             * Currenlty both left and right volume level are same so audio balance is not considered.
             * Note: If left and right volume level is different, then this logic wont work.
             * Need adaption in complete flow from MW to SystemUI
             */
            status = APIGetVolume (&left_level,&right_level);
            if(status == OK)
            {
                /* Assign volume level as average left_level and right level */
                volume_level = (left_level+right_level)/2;
                EPGE_DBG(("SETTINGS_TMS_NotifySettingsOnBootup APIGetVolume -> left_level %d , right_level %d volume_level:%d !!", left_level,right_level,volume_level));
                if ( !SYSTEM_STATUS_IS_OK(VWS_Format_Uint32_Property_To_JSON(&json_data, TMS_TAG_VOLUME_LEVEL, (uint32_t)volume_level)))
                {
                    EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON -> Failed to Volume Lvel"));
                    break;
                }
            }

            status = ENGAPISystemGetMuteState(&mute_state);
            if(status == OK)
            {
                if ( !SYSTEM_STATUS_IS_OK(VWS_Format_Uint32_Property_To_JSON(&json_data, TMS_TAG_MUTE_STATE, (uint32_t)mute_state)))
                {
                    EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON -> Failed to Mute state"));
                    break;
                }
            }

            /* Notify HDMI Audio delay */
            status = STORAGE_API_GetAudioControl(&audio_delay_data, DIGITAL_AUDIO_DEVICE_HDMI);
            if(status == OK)
            {
                audio_delay_data.audio_delay =  audio_delay_data.audio_delay * NVRAM_AUDIO_DELAY_CONVERSION_UNIT;
                if ( !SYSTEM_STATUS_IS_OK(VWS_Format_Uint32_Property_To_JSON(&json_data, TMS_TAG_HDMI_AUDIO_DELAY, (uint32_t)audio_delay_data.audio_delay)))
                {
                    EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON NVRAM_AUDIO_DELAY_CONVERSION_UNIT -> Failed to add hdmi audio delay"));
                    break;
                }
            }

            /* Notify SPDIF Audio delay */
            status = STORAGE_API_GetAudioControl(&audio_delay_data, DIGITAL_AUDIO_DEVICE_IEC958);
            if(status == OK)
            {
                audio_delay_data.audio_delay =  audio_delay_data.audio_delay * NVRAM_AUDIO_DELAY_CONVERSION_UNIT;
                if ( !SYSTEM_STATUS_IS_OK(VWS_Format_Uint32_Property_To_JSON(&json_data, TMS_TAG_SPDIF_AUDIO_DELAY, (uint32_t)audio_delay_data.audio_delay)))
                {
                    EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON NVRAM_AUDIO_DELAY_CONVERSION_UNIT -> Failed to add spdif audio delay"));
                    break;
                }
            }

            /* Notify BCA DATA */
            status = ENGAPIDiagnosticsGetHardwareDiagnostics(&stb_hw_data);
            if(status == OK)
            {
                manufacturer_id = stb_hw_data.manufacturerID;
                if ( !SYSTEM_STATUS_IS_OK(VWS_Format_Uint32_Property_To_JSON(&json_data, TMS_TAG_MANUFACTURE_ID, (uint32_t)manufacturer_id)))
                {
                    EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON -> Failed to add manufacturerID"));
                    break;
                }

                model_id= stb_hw_data.STBModel;
                if ( !SYSTEM_STATUS_IS_OK(VWS_Format_Uint32_Property_To_JSON(&json_data, TMS_TAG_MODEL_ID, (uint32_t)model_id)))
                {
                    EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON -> Failed to add STBModel"));
                    break;
                }

                hardware_id= stb_hw_data.hardwareID;
                if ( !SYSTEM_STATUS_IS_OK(VWS_Format_Uint32_Property_To_JSON(&json_data, TMS_TAG_HARDWARE_ID, (uint32_t)hardware_id)))
                {
                    EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON -> Failed to add hardwareID"));
                    break;
                }
            }

            /* Notify SmartCard Number */
            status = ENGAPIVideoguardGetSmartCardNumber(&card_id);
            if(status == OK)
            {
                if ( !SYSTEM_STATUS_IS_OK(VWS_Format_Uint32_Property_To_JSON(&json_data, TMS_TAG_SMARTCARD_NUMBER, (uint32_t)card_id)))
                {
                    EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON -> Failed to add SmartCard Id"));
                    break;
                }
            }

            status = ENGAPIStorageGetUpnpDeviceSettings(&upnp_settings);
            if(status == OK)
            {
                if ( !SYSTEM_STATUS_IS_OK(VWS_Format_String_Property_To_JSON(&json_data, TMS_TAG_FRIENDLY_NAME, upnp_settings.friendly_name)))
                {
                    EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON -> Failed to Add friendly Name"));
                    break;
                }
            }

            /* Notify SW Version along with driver version */
            status = ENGAPIDiagnosticsGetSoftwareDiagnostics(&software_diagnostics, RECVSOFTWARE);
            if(status == OK)
            {
                status = ENGAPIDiagnosticsGetDriverDiagnostics(&driver_diagnostics);
                if(status == OK)
                {
                    status = GetFormattedVersionString(formatted_sw_version,
                                                   (const UBYTE*)software_diagnostics.componentVersionByteArray,
                                                   (const UBYTE*)driver_diagnostics.driverVersionString);
                    if (status == OK)
                    {
                        if ( !SYSTEM_STATUS_IS_OK(VWS_Format_String_Property_To_JSON(&json_data, TMS_TAG_SOFTWARE_VERSION, formatted_sw_version)))
                        {
                            EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON -> Failed to Add software version string to json"));
                            break;
                        }
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("SETTINGS_TMS_NotifySettingsOnBootup: Failed to format the version strings"));
                    }
                }
                else
                {
                    EPGE_ERROR_DBG(("SETTINGS_TMS_NotifySettingsOnBootup: Failed to fetch the driver version"));
                }
            }
            else
            {
                EPGE_ERROR_DBG(("SETTINGS_TMS_NotifySettingsOnBootup: Failed to fetch the software version"));
            }
            /*Get 12 digit smart card id*/
            status = ENGAPIVideoguardGetSmartCardIDCheckDigit(&card_id_checkdigit);
            if(status == OK)
            {
                /* Appending card id with card_id_checkdigit*/
                snprintf((char *)temp_str, CA_STB_MAX_DATA_LENGTH, "%ld%d", card_id, card_id_checkdigit);

                /* Card Id must be displayed in SMART_CARD_ID_MAX_LENGTH characters, so prefixing Card Id with ZERO's */
                snprintf((char *)actual_card_id_str, CA_STB_MAX_DATA_LENGTH, "%0*d%s",
                    SMART_CARD_ID_MAX_LENGTH - strnlen_s((const char*)temp_str,CA_STB_MAX_DATA_LENGTH), 0, temp_str);
                if (!SYSTEM_STATUS_IS_OK(VWS_Format_String_Property_To_JSON(&json_data,
                                TMS_TAG_SMARTCARD_NUMBER_EX, (const char *)actual_card_id_str)))
                {
                    EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON Failed for cardId "));
                    break;
                }
            }
            else
            {
                 EPGE_ERROR_DBG(("ENGAPIVideoguardGetSmartCardIDCheckDigit Failed "));
            }

            /*Get STB serial number*/
            status = ENGAPIDiagnosticsGetSTBProperty(PROPERTY_STB_ID, (UBYTE *)&data, &length);
            if (OK == status)
            {
                /* Default stb_id string if defined */
                if ((INVALID_STB_ID == data[0]) && (OK == CLIENT_GetDefaultStbId(data, length)))
                {
                    EPGE_ERROR_DBG(("CLIENT_GetDefaultStbId: data[%s] length[%d]", data, length));
                }
                if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&json_data,
                        TMS_TAG_DEVICE_SERIAL_NUMBER, (const char *)data)))
                {
                    EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON failed for stb id !!"));
                    break;
                }
            }
            else
            {
                EPGE_ERROR_DBG(("ENGAPIDiagnosticsGetSTBProperty failed, status[%d]!!", status));
            }

            /*Get CA STB ID*/
            length = 0;
            status = ENGAPIDiagnosticsGetCaStbId(temp_ca_stb_id, &length);
            if(OK == status)
            {
                EPGE_DBG(("GetCASTBIDAndFrameJson length %d ",length));

                /* Each byte would be considered as 2 hexadecimal digits */
                length = (length < (CA_STB_MAX_DATA_LENGTH/VWSS_HEX_BYTE_STRING_LEN))?
                    length:CA_STB_MAX_DATA_LENGTH/VWSS_HEX_BYTE_STRING_LEN;

                for (idx = 0; idx < length; idx++)
                {
                     sprintf((char *)stb_id, "%02x",temp_ca_stb_id[idx]);
                     APIStrCat(hexa_ca_stb_id, stb_id);
                }

                if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&json_data,
                    TMS_TAG_CA_STB_ID, (const char *)hexa_ca_stb_id)))
                {
                    EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON Failed for CA STB ID "));
                    break;
                }
                /*Extract device ID:- 10 Digits from CA STB ID by removing first 5 digit & last one digit*/
                memset_s(temp_ca_stb_id,CA_STB_MAX_DATA_LENGTH,0,CA_STB_MAX_DATA_LENGTH);
                strcpy_s((char *)temp_ca_stb_id, (rsize_t)CA_STB_MAX_DATA_LENGTH -5, (const char *)(hexa_ca_stb_id + 5));
                temp_ca_stb_id[strnlen_s((const char*)temp_ca_stb_id,CA_STB_MAX_DATA_LENGTH) -1] = '\0';
                if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&json_data,
                    TMS_TAG_DEVICE_ID, (const char *)temp_ca_stb_id)))
                {
                    EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON Failed fordevice id"));
                    break;
                }
            }
            else
            {
                EPGE_ERROR_DBG(("ENGAPIDiagnosticsGetCaStbId failed, status[%d]!!", status));
            }

            /*Get Household id*/
            if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&json_data,
                TMS_TAG_HOUSEHOLD_ID, (const char *)HOUSEHOLD_ID_STRING_NOT_AVAILABLE)))
            {
                EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON Failed fordevice id"));
                break;
            }

            if ( !SYSTEM_STATUS_IS_OK(VWS_JSON_EndObject(&json_data)))
            {
                EPGE_ERROR_DBG(("VWS_JSON_EndObject -> Failed"));
                break;
            }

            status = SendTMSEvent((uint16_t)TMS_MSG_TARGET_ID_SETTINGS_INITIALIZED_NOTIFY_EVENT,
                        (unsigned char*)(json_data.buffer), (uint32_t)(json_data.offset) );

            EPGE_DBG(("SETTINGS_TMS_NotifySettingsOnBootup : Final settings List notified : %s ",json_data.buffer));

            if(status != OK)
            {
                EPGE_ERROR_DBG(("Failed to send the TMS Event -> TMS_MSG_TARGET_ID_SETTINGSLIST_NOTIFY_EVENT"));
            }
        }
        while(0);

        if(VWS_STATUS_OK != VWS_JSON_Context_Term(&json_data))
        {
            EPGE_ERROR_DBG(("VWS_JSON_Context_Term Failed"));
        }
    }
    EPGE_EXIT_DBG(("SETTINGS_TMS_NotifySettingsOnBootup..!! "));
}

void SETTINGS_TMS_SystemSettingsChanged(ULONG settings_type, void* settings_payload)
{
    EPGE_ENTRY_DBG(("SETTINGS_TMS_SystemSettingsChanged"));

    if(settings_payload != NULL)
    {
        switch(settings_type)
        {
            case MUTE_STATUS :
            {
                MuteStateChanged((ULONG*)settings_payload);
            }
            break;

            default:
                EPGE_EXIT_DBG(("Settings not handled"));
                break;
        }
    }

    EPGE_EXIT_DBG(("SETTINGS_TMS_SystemSettingsChanged..!! "));
}

void SETTINGS_TMS_StorageSettingsChanged(ULONG settings_type, void* settings_payload)
{
    EPGE_ENTRY_DBG(("SETTINGS_TMS_StorageSettingsChanged"));

    if(settings_payload != NULL)
    {
        switch(settings_type)
        {
            case VOLUME_LEVEL :
            {
                VolumeChanged((ULONG*)settings_payload);
            }
            break;

            default:
                EPGE_EXIT_DBG(("Settings not handled"));
                break;
        }
    }

    EPGE_EXIT_DBG(("SETTINGS_TMS_StorageSettingsChanged..!! "));
}

void SETTINGS_TMS_UserProfileSettingsChanged(ULONG settings_type, void* settings_payload)
{
    EPGE_ENTRY_DBG(("SETTINGS_TMS_UserProfileSettingsChanged"));

    if(settings_payload != NULL)
    {
        switch(settings_type)
        {
            case BOX_LANGUAGE :
            {
                BoxLanguageChanged((ISO639*)settings_payload);
            }
            break;

            default:
                EPGE_EXIT_DBG(("Settings not handled"));
                break;
        }
    }

    EPGE_EXIT_DBG(("SETTINGS_TMS_UserProfileSettingsChanged..!! "));
}
void SETTINGS_TMS_DeviceSettingsChanged(ULONG settings_type, void* settings_payload)
{
    EPGE_ENTRY_DBG(("SETTINGS_TMS_DeviceSettingsChanged"));

    if(settings_payload != NULL)
    {
        switch(settings_type)
        {
            case HDMI_AUDIO_OUTPUT_PREFERENCE :
            case SPDIF_AUDIO_OUTPUT_PREFERENCE :
            {
                AudioPreferenceChanged(settings_type, (ULONG*)settings_payload);
            }
            break;

            case VID_RESOLUTION :
            {
                VideoResolutionChanged((ULONG*)settings_payload);
            }
            break;

            case VIDEO_REFRESH_RATE :
            {
                VideoRefreshRateChanged((ULONG*)settings_payload);
            }
            break;

            case HDMI_AUDIO_DELAY :
            {
                HDMIAudioDelayChanged((ULONG*)settings_payload);
            }
            break;

            case SPDIF_AUDIO_DELAY :
            {
                SPDIFAudioDelayChanged((ULONG*)settings_payload);
            }
            break;

            default:
                EPGE_EXIT_DBG(("Settings not handled"));
                break;
        }
    }

    EPGE_EXIT_DBG(("SETTINGS_TMS_DeviceSettingsChanged..!! "));
}

void SETTINGS_TMS_CASettingsChanged(ULONG settings_type, void* settings_payload)
{
    EPGE_ENTRY_DBG(("SETTINGS_TMS_CASettingsChanged"));

    if(settings_payload != NULL)
    {
        switch(settings_type)
        {
            case COUNTRY_CODE_CA :
            {
                CountryCodeChanged((ULONG*)settings_payload);
            }
            break;

            case SMARTCARD_NUMBER :
            {
                SmartCardConfigChanged((ULONG*)settings_payload);
            }
            break;

            default:
                EPGE_EXIT_DBG(("Settings not handled"));
                break;
        }
    }

    EPGE_EXIT_DBG(("SETTINGS_TMS_CASettingsChanged..!! "));
}

void SETTINGS_TMS_HouseholdIdChanged(void* household_payload)
{
    EPGE_ENTRY_DBG(("SETTINGS_TMS_HouseholdIdChanged"));

    if(household_payload != NULL)
    {
        HouseholdIdChanged((UBYTE*) household_payload);
    }
    EPGE_EXIT_DBG(("SETTINGS_TMS_HouseholdIdChanged..!! "));
}

SYSTEM_STATUS SETTINGS_TMS_Term(void)
{
    EPGE_ENTRY_DBG(("SETTINGS_TMS_Term"));

    EPGE_EXIT_DBG(("SETTINGS_TMS_Term"));
    return SYSTEM_STATUS_OK;
}

static void VideoResolutionChanged(ULONG* video_resolution)
{
    SYSTEM_STATUS status = VWS_STATUS_OK;
    VWS_JSON_Context_t json_data = {0};
    ULONG display_resolution = 0;

    EPGE_ENTRY_DBG(("VideoResolutionChanged "));

    do
    {
        if( !SYSTEM_STATUS_IS_OK(status = VWS_JSON_Context_Init(&json_data)))
        {
            EPGE_ERROR_DBG(("VWS_JSON_Context_Init -> Failed"));
            break;
        }
        else if( !SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&json_data)))
        {
            EPGE_ERROR_DBG(("VWS_JSON_StartObject -> Failed"));
            break;
        }

        display_resolution = *video_resolution;

        if ( !SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(&json_data, TMS_TAG_DEVICE_DISPLAY_RESOLUTION,
                                                                                (uint32_t)display_resolution)))
        {
            EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON -> Failed to Add deviceState"));
            break;
        }

        if ( !SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&json_data)))
        {
            EPGE_ERROR_DBG(("VWS_JSON_EndObject -> Failed"));
            break;
        }

        status = (SYSTEM_STATUS)SendTMSEvent(TMS_MSG_TARGET_ID_SETTINGS_CHANGED_EVENT,
                    (uint8_t *)json_data.buffer, json_data.offset );

        if(status != OK)
        {
            EPGE_ERROR_DBG(("Failed to send the TMS Event - TMS_MSG_TARGET_ID_SETTINGS_CHANGED_EVENT"));
        }
    }
    while(0);

    if(VWS_STATUS_OK != VWS_JSON_Context_Term(&json_data))
    {
        EPGE_ERROR_DBG(("VWS_JSON_Context_Term Failed"));
    }

    EPGE_EXIT_DBG(("VideoResolutionChanged..!! "));
}


/******************************************************************************
 * Description      :   This function notifies Video Refresh Rate Settings via
 *                      Settings TMS Event in JSON Format.
 * Input Parameter  :   Video Refresh Rate
 * Output Parameter :   None
 * Return Value:    :   None
 *****************************************************************************/
static void VideoRefreshRateChanged(ULONG* video_refresh_rate)
{
    SYSTEM_STATUS status = VWS_STATUS_OK;
    VWS_JSON_Context_t json_data = {0};
    ULONG refresh_rate = 0;

    EPGE_ENTRY_DBG(("VideoRefreshRateChanged"));

    do
    {
        if (NULL == video_refresh_rate)
        {
            EPGE_ERROR_DBG(("NULL Input Parameter --> Video Refresh Rate"));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_Context_Init(&json_data)))
        {
            EPGE_ERROR_DBG(("VWS_JSON_Context_Init -> Failed"));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&json_data)))
        {
            EPGE_ERROR_DBG(("VWS_JSON_StartObject -> Failed"));
            break;
        }

        refresh_rate = *video_refresh_rate;

        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(&json_data, TMS_TAG_VIDEO_REFRESH_RATE,
                                                                            (uint32_t)refresh_rate)))
        {
            EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON -> Failed to Add Video Refresh Rate"));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&json_data)))
        {
            EPGE_ERROR_DBG(("VWS_JSON_EndObject -> Failed"));
            break;
        }

        status = (SYSTEM_STATUS)SendTMSEvent(TMS_MSG_TARGET_ID_SETTINGS_CHANGED_EVENT,
                 (uint8_t *)json_data.buffer, json_data.offset);

        if (OK != status)
        {
            EPGE_ERROR_DBG(("Failed to send the TMS Event - TMS_MSG_TARGET_ID_SETTINGS_CHANGED_EVENT"));
        }
    } while(0);

    if (VWS_STATUS_OK != VWS_JSON_Context_Term(&json_data))
    {
        EPGE_ERROR_DBG(("VWS_JSON_Context_Term Failed"));
    }

    EPGE_EXIT_DBG(("VideoRefreshRateChanged..!! "));
}


static void AudioPreferenceChanged(SETTINGS_TYPE settings_type, ULONG* audio_pref_settings)
{
    SYSTEM_STATUS status = VWS_STATUS_OK;
    VWS_JSON_Context_t json_data = {0};
    ULONG audio_output_preference = 0;

    EPGE_ENTRY_DBG(("AudioPreferenceChanged"));

    do
    {
        if( !SYSTEM_STATUS_IS_OK(status = VWS_JSON_Context_Init(&json_data)))
        {
            EPGE_ERROR_DBG(("VWS_JSON_Context_Init -> Failed"));
            break;
        }
        else if( !SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&json_data)))
        {
            EPGE_ERROR_DBG(("VWS_JSON_StartObject -> Failed"));
            break;
        }

        audio_output_preference = *audio_pref_settings;
        EPGE_DBG(("AudioPreferenceChanged : %d",audio_output_preference));

        if(settings_type == HDMI_AUDIO_OUTPUT_PREFERENCE) /* HDMI Device */
        {
            if ( !SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(&json_data, TMS_TAG_HDMI_AUDIO_PREFERENCE,
                                                                                    (uint32_t)audio_output_preference)))
            {
                EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON -> Failed to Add audio preference"));
            }
        }
        else if(settings_type == SPDIF_AUDIO_OUTPUT_PREFERENCE) /* SPDIF Device */
        {
            if ( !SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(&json_data, TMS_TAG_SPDIF_AUDIO_PREFERENCE,
                                                                                    (uint32_t)audio_output_preference)))
            {
                EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON -> Failed to Add audio preference"));
                break;
            }
        }

        if ( !SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&json_data)))
        {
            EPGE_ERROR_DBG(("VWS_JSON_EndObject -> Failed"));
            break;
        }

        status = (SYSTEM_STATUS)SendTMSEvent(TMS_MSG_TARGET_ID_SETTINGS_CHANGED_EVENT,
                    (uint8_t *)json_data.buffer, json_data.offset );

        if(status != OK)
        {
            EPGE_ERROR_DBG(("Failed to send the TMS Event - TMS_MSG_TARGET_ID_SETTINGS_CHANGED_EVENT"));
        }

    }
    while(0);

    if(VWS_STATUS_OK != VWS_JSON_Context_Term(&json_data))
    {
        EPGE_ERROR_DBG(("VWS_JSON_Context_Term Failed"));
    }

    EPGE_EXIT_DBG(("AudioPreferenceChanged..!! "));

}

static void HDMIAudioDelayChanged(USHORT * hdmi_audio_delay_ptr)
{
    SYSTEM_STATUS status = VWS_STATUS_OK;
    VWS_JSON_Context_t json_data = {0};
    ULONG hdmi_audio_delay = 0;

    EPGE_ENTRY_DBG(("HDMIAudioDelayChanged "));

    do
    {
        if( !SYSTEM_STATUS_IS_OK(status = VWS_JSON_Context_Init(&json_data)))
        {
            EPGE_ERROR_DBG(("VWS_JSON_Context_Init -> Failed"));
            break;
        }

        if( !SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&json_data)))
        {
            EPGE_ERROR_DBG(("VWS_JSON_StartObject -> Failed"));
            break;
        }

        hdmi_audio_delay = *hdmi_audio_delay_ptr;

        if ( !SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(&json_data, TMS_TAG_HDMI_AUDIO_DELAY,
                                                                                (uint32_t)hdmi_audio_delay)))
        {
            EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON -> Failed to Add hdmi audio delay"));
            break;
        }

        if ( !SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&json_data)))
        {
            EPGE_ERROR_DBG(("VWS_JSON_EndObject -> Failed"));
            break;
        }

        status = (SYSTEM_STATUS)SendTMSEvent(TMS_MSG_TARGET_ID_SETTINGS_CHANGED_EVENT,
                    (uint8_t *)json_data.buffer, json_data.offset );

        if(status != OK)
        {
            EPGE_ERROR_DBG(("Failed to send the TMS Event - TMS_MSG_TARGET_ID_SETTINGS_CHANGED_EVENT"));
        }
    }
    while(0);

    if(VWS_STATUS_OK != VWS_JSON_Context_Term(&json_data))
    {
        EPGE_ERROR_DBG(("VWS_JSON_Context_Term Failed"));
    }

    EPGE_EXIT_DBG(("HDMIAudioDelayChanged..!! "));
}


static void SPDIFAudioDelayChanged(USHORT * spdif_audio_delay_ptr)
{
    SYSTEM_STATUS status = VWS_STATUS_OK;
    VWS_JSON_Context_t json_data = {0};
    ULONG spdif_audio_delay = 0;

    EPGE_ENTRY_DBG(("SPDIFAudioDelayChanged "));

    do
    {
        if( !SYSTEM_STATUS_IS_OK(status = VWS_JSON_Context_Init(&json_data)))
        {
            EPGE_ERROR_DBG(("VWS_JSON_Context_Init -> Failed"));
            break;
        }

        if( !SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&json_data)))
        {
            EPGE_ERROR_DBG(("VWS_JSON_StartObject -> Failed"));
            break;
        }

        spdif_audio_delay = *spdif_audio_delay_ptr;

        if ( !SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(&json_data, TMS_TAG_SPDIF_AUDIO_DELAY,
                                                                                (uint32_t)spdif_audio_delay)))
        {
            EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON -> Failed to Add spdif audio delay"));
            break;
        }

        if ( !SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&json_data)))
        {
            EPGE_ERROR_DBG(("VWS_JSON_EndObject -> Failed"));
            break;
        }

        status = (SYSTEM_STATUS)SendTMSEvent(TMS_MSG_TARGET_ID_SETTINGS_CHANGED_EVENT,
                    (uint8_t *)json_data.buffer, json_data.offset );

        if(status != OK)
        {
            EPGE_ERROR_DBG(("Failed to send the TMS Event - TMS_MSG_TARGET_ID_SETTINGS_CHANGED_EVENT"));
        }
    }
    while(0);

    if(VWS_STATUS_OK != VWS_JSON_Context_Term(&json_data))
    {
        EPGE_ERROR_DBG(("VWS_JSON_Context_Term Failed"));
    }

    EPGE_EXIT_DBG(("SPDIFAudioDelayChanged..!! "));
}

static void BoxLanguageChanged(ISO639* payload)
{
    VWS_JSON_Context_t json_data = {0};
    SYSTEM_STATUS status = VWS_STATUS_OK;
    UBYTE  box_language[MAX_LANGUAGE_LENGTH] = {0} ;
    errno_t err_status = EINVAL;

    EPGE_ENTRY_DBG(("BoxLanguageChanged "));

    do
    {
        if( !SYSTEM_STATUS_IS_OK(status = VWS_JSON_Context_Init(&json_data)))
        {
            EPGE_ERROR_DBG(("VWS_JSON_Context_Init -> Failed"));
            break;
        }
        else if( !SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&json_data)))
        {
            EPGE_ERROR_DBG(("VWS_JSON_StartObject -> Failed"));
            break;
        }

        err_status = memcpy_s((void*)box_language,
                              (rsize_t)(MAX_COUNTRY_CODE_LENGTH-1),
                              (const void*)payload->lang,
                              (rsize_t)sizeof(payload->lang));
        if(EOK == err_status)
        {
            if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&json_data, TMS_TAG_BOX_LANGUAGE,
                                                                                    (const char *)box_language)))
            {
                EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON -> Failed to Add audio preference"));
                break;
            }

            if ( !SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&json_data)))
            {
                EPGE_ERROR_DBG(("VWS_JSON_EndObject -> Failed"));
                break;
            }

            status = (SYSTEM_STATUS)SendTMSEvent(TMS_MSG_TARGET_ID_SETTINGS_CHANGED_EVENT,
                        (uint8_t *)json_data.buffer, json_data.offset );
        }
        else
        {
            EPGE_ERROR_DBG(("memcpy_s failed for box_language"));
        }

        if(status != OK)
        {
            EPGE_ERROR_DBG(("Failed to send the TMS Event - TMS_MSG_TARGET_ID_SETTINGS_CHANGED_EVENT"));
        }
    }
    while(0);

    if(VWS_STATUS_OK != VWS_JSON_Context_Term(&json_data))
    {
        EPGE_ERROR_DBG(("VWS_JSON_Context_Term Failed"));
    }
    EPGE_EXIT_DBG(("BoxLanguageChanged..!! "));

}

static void VolumeChanged(ULONG* volume_level)
{
    VWS_JSON_Context_t json_data = {0};
    SYSTEM_STATUS status = VWS_STATUS_OK;

    EPGE_ENTRY_DBG(("VolumeChanged "));

    do
    {
        if( !SYSTEM_STATUS_IS_OK(status = VWS_JSON_Context_Init(&json_data)))
        {
            EPGE_ERROR_DBG(("VWS_JSON_Context_Init -> Failed"));
            break;
        }
        else if( !SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&json_data)))
        {
            EPGE_ERROR_DBG(("VWS_JSON_StartObject -> Failed"));
            break;
        }

        if ( !SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(&json_data, TMS_TAG_VOLUME_LEVEL,
                                                                                (uint32_t)*volume_level)))
        {
            EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON -> Failed to Add audio preference"));
            break;
        }

        if ( !SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&json_data)))
        {
            EPGE_ERROR_DBG(("VWS_JSON_EndObject -> Failed"));
            break;
        }

        status = (SYSTEM_STATUS)SendTMSEvent(TMS_MSG_TARGET_ID_SETTINGS_CHANGED_EVENT,
                    (uint8_t *)json_data.buffer, json_data.offset );

        if(status != OK)
        {
            EPGE_ERROR_DBG(("Failed to send the TMS Event - TMS_MSG_TARGET_ID_SETTINGS_CHANGED_EVENT"));
        }
    }
    while(0);

    if(VWS_STATUS_OK != VWS_JSON_Context_Term(&json_data))
    {
        EPGE_ERROR_DBG(("VWS_JSON_Context_Term Failed"));
    }

    EPGE_EXIT_DBG(("VolumeChanged..!! "));
}


static void MuteStateChanged(ULONG* mute_state)
{
    VWS_JSON_Context_t json_data = {0};
    SYSTEM_STATUS status = VWS_STATUS_OK;

    EPGE_ENTRY_DBG(("MuteStateChanged "));

    do
    {
        if( !SYSTEM_STATUS_IS_OK(status = VWS_JSON_Context_Init(&json_data)))
        {
            EPGE_ERROR_DBG(("VWS_JSON_Context_Init -> Failed"));
            break;
        }
        else if( !SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&json_data)))
        {
            EPGE_ERROR_DBG(("VWS_JSON_StartObject -> Failed"));
            break;
        }

        if ( !SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(&json_data, TMS_TAG_MUTE_STATE,
                                                                                (uint32_t)*mute_state)))
        {
            EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON -> Failed to Add audio preference"));
            break;
        }

        if ( !SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&json_data)))
        {
            EPGE_ERROR_DBG(("VWS_JSON_EndObject -> Failed"));
            break;
        }

        status = (SYSTEM_STATUS)SendTMSEvent(TMS_MSG_TARGET_ID_SETTINGS_CHANGED_EVENT,
                    (uint8_t *)json_data.buffer, json_data.offset );

        if(status != OK)
        {
            EPGE_ERROR_DBG(("Failed to send the TMS Event TMS_MSG_TARGET_ID_SETTINGS_CHANGED_EVENT"));
        }
    }
    while(0);

    if(VWS_STATUS_OK != VWS_JSON_Context_Term(&json_data))
    {
        EPGE_ERROR_DBG(("VWS_JSON_Context_Term Failed"));
    }

    EPGE_EXIT_DBG(("MuteStateChanged..!! "));
}

static void CountryCodeChanged(UBYTE* payload)
{
    VWS_JSON_Context_t json_data = {0};
    SYSTEM_STATUS status = VWS_STATUS_OK;
    UBYTE  country_code[MAX_COUNTRY_CODE_LENGTH] = {0} ;
    errno_t err_status = EINVAL;

    EPGE_ENTRY_DBG(("CountryCodeChanged "));

    do
    {
        if( !SYSTEM_STATUS_IS_OK(status = VWS_JSON_Context_Init(&json_data)))
        {
            EPGE_ERROR_DBG(("VWS_JSON_Context_Init -> Failed"));
            break;
        }
        else if( !SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&json_data)))
        {
            EPGE_ERROR_DBG(("VWS_JSON_StartObject -> Failed"));
            break;
        }

        err_status = memcpy_s((void*)country_code,
                              (rsize_t)(MAX_COUNTRY_CODE_LENGTH-1),
                              (const void*)payload,
                              (rsize_t)(MAX_COUNTRY_CODE_LENGTH-1));

        if(EOK == err_status)
        {
            if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&json_data, TMS_TAG_COUNTRY_CODE,
                                                                                    (const char *)country_code)))
            {
                EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON -> Failed to Add country code"));
                break;
            }

            if ( !SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&json_data)))
            {
                EPGE_ERROR_DBG(("VWS_JSON_EndObject -> Failed"));
                break;
            }

            status = (SYSTEM_STATUS)SendTMSEvent(TMS_MSG_TARGET_ID_SETTINGS_CHANGED_EVENT,
                        (uint8_t *)json_data.buffer, json_data.offset );
        }
        else
        {
            EPGE_ERROR_DBG(("memcpy_s failed for country code"));
        }

        if(status != OK)
        {
            EPGE_ERROR_DBG(("Failed to send the TMS Event - TMS_MSG_TARGET_ID_SETTINGS_CHANGED_EVENT"));
        }
    }
    while(0);

    if(VWS_STATUS_OK != VWS_JSON_Context_Term(&json_data))
    {
        EPGE_ERROR_DBG(("VWS_JSON_Context_Term Failed"));
    }

    EPGE_EXIT_DBG(("CountryCodeChanged..!! "));
}

static void SmartCardConfigChanged(ULONG* new_card_id)
{
    SYSTEM_STATUS status = VWS_STATUS_OK;
    VWS_JSON_Context_t json_data = {0};
    ULONG card_id = 0;

    EPGE_ENTRY_DBG(("SmartCardConfigChanged "));

    do
    {
        if( !SYSTEM_STATUS_IS_OK(status = VWS_JSON_Context_Init(&json_data)))
        {
            EPGE_ERROR_DBG(("VWS_JSON_Context_Init -> Failed"));
            break;
        }
        else if( !SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&json_data)))
        {
            EPGE_ERROR_DBG(("VWS_JSON_StartObject -> Failed"));
            break;
        }

        card_id = *new_card_id;

        if ( !SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(&json_data, TMS_TAG_SMARTCARD_NUMBER,
                                                                                (uint32_t)card_id)))
        {
            EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON -> Failed to Add deviceState"));
            break;
        }

        if ( !SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&json_data)))
        {
            EPGE_ERROR_DBG(("VWS_JSON_EndObject -> Failed"));
            break;
        }

        status = (SYSTEM_STATUS)SendTMSEvent(TMS_MSG_TARGET_ID_SETTINGS_CHANGED_EVENT,
                    (uint8_t *)json_data.buffer, json_data.offset );

        if(status != OK)
        {
            EPGE_ERROR_DBG(("Failed to send the TMS Event - TMS_MSG_TARGET_ID_SETTINGS_CHANGED_EVENT"));
        }
    }
    while(0);

    if(VWS_STATUS_OK != VWS_JSON_Context_Term(&json_data))
    {
        EPGE_ERROR_DBG(("VWS_JSON_Context_Term Failed"));
    }
    /* This is to update the 12 digit smart card number in settings file*/
    SmartCardExConfigChanged(new_card_id);

    EPGE_EXIT_DBG(("SmartCardConfigChanged..!! "));
}

/******************************************************************************
 * Description      :   This function Converts Unformatted Software Version
 *                      to desired format
 *
 * Input Parameter  :   Unformatted SW version & driver version string
 * Output Parameter :   Formatted consolidated version_string
 * Return Value:    :   OK    - If Formatted softwareVersion is Successfully obtained
 *                      ERROR - If it fails to get the Formatted softwareVersion
 *****************************************************************************/
static STATUS GetFormattedVersionString(UBYTE* version_string,
                                                   const UBYTE* unformatted_swversion,
                                                   const UBYTE* driver_version)
{
    UBYTE temp_string[VERSION_STRING_SIZE] = {0};
    UBYTE* sw_ver_string = NULL;
    UBYTE* sw_release_type = NULL;
    UBYTE* ptr_token = NULL;
    UBYTE* ptr_ver_str = NULL;
    UBYTE* ptr_tmp = NULL;
    STATUS status = OK;
    errno_t err_status = EINVAL;
    rsize_t version_length = VERSION_STRING_SIZE;

    EPGE_ENTRY_DBG(("GetFormattedVersionString"));

/******************************************************************************************************************************
    Full Version string      : @@ReceiverSw@ObjectVer@21.2.5(PFH2)#21.2.5.50.CTAP.21.2.6.29#PRODUCTION@BCM72180@PRODUCT@Nov 12 2021@
    Component name           : ReceiverSw
    Object name              : ObjectVer
    Full SW Version          : 21.2.5(PFH2)#21.2.5.50.CTAP.21.2.6.29#PRODUCTION
    Stripped SW version      : 21.2.5.50.CTAP.21.2.6.29
    SW Release Type          : PRODUCTION
    Driver Version           : 72180_Netflix_0112_LPP_ON
    Composite version string : Stripped SW Version.SW Release Type_Driver Version
                               ie) 21.2.5.50.CTAP.21.2.6.29.PRODUCTION_72180_Netflix_0112_LPP_ON
******************************************************************************************************************************/

    do
    {
        EPGE_DBG(("GetFormattedVersionString Unformatted Version %s", unformatted_swversion));

        err_status = memset_s((void *)temp_string,
                              (rsize_t)VERSION_STRING_SIZE,
                              0,
                              (rsize_t)VERSION_STRING_SIZE);
        if(EOK != err_status)
        {
            EPGE_ERROR_DBG(("Failed to do Memset for temp_string"));
            status = ERROR;
            break;
        }

        err_status = strncpy_s((char *)temp_string,
                               (rsize_t)VERSION_STRING_SIZE,
                               (const char*)unformatted_swversion,
                               (rsize_t)(VERSION_STRING_SIZE - 1));
        if(EOK != err_status)
        {
            EPGE_ERROR_DBG(("Failed to do Strncpy for temp_string"));
            status = ERROR;
            break;
        }

        /* Component Name - Ignore*/
        ptr_token = (UBYTE *)strtok_s((char *)temp_string,
                                      &version_length,
                                      (const char *)SOFTWARE_VERSION_DELIMITOR,
                                      &ptr_tmp);
        if (NULL == ptr_token)
        {
            EPGE_ERROR_DBG(("GetFormattedVersionString: Failed to skip component name, Wrong Version string"));
            status = ERROR;
            break;
        }


        /* Object Name - Ignore */
        ptr_token = (UBYTE *)strtok_s(NULL,
                                      &version_length,
                                      (const char *)SOFTWARE_VERSION_DELIMITOR,
                                      &ptr_tmp);
        if (NULL == ptr_token)
        {
            EPGE_ERROR_DBG(("GetFormattedVersionString: Failed to skip the object name, Wrong version string"));
            status = ERROR;
            break;
        }

        /* Get full Version string */
        ptr_ver_str = (UBYTE *)strtok_s(NULL,
                                        &version_length,
                                        (const char *)SOFTWARE_VERSION_DELIMITOR,
                                        &ptr_tmp);
        if (NULL == ptr_ver_str)
        {
            EPGE_ERROR_DBG(("GetFormattedVersionString: Failed to get full Version string, Wrong version string"));

            snprintf(version_string,VERSION_STRING_SIZE,
                                    "%s",
                                    VERSION_STRING_NOT_AVAILABLE);
            break;
        }
        else
        {
            snprintf(version_string,VERSION_STRING_SIZE,
                                    "%s%s%s",
                                    ptr_ver_str,
                                    VERSION_STRING_SEPERATOR_UNDERSCORE,
                                    driver_version);
        }
        /* Substring to be tokenized. Reset the length.
           Otherwise the version length which is reduced
           in the previous parsing process will be used
           and one of the further strtok_s will fail  */
        version_length = VERSION_STRING_SIZE;
        /* Skip first part of version string */
        ptr_token = (UBYTE *)strtok_s(ptr_ver_str,
                                      &version_length,
                                      (const char *)SOFTWARE_INTERNAL_DELIMITOR,
                                      &ptr_tmp);
        if (NULL == ptr_token)
        {
            EPGE_ERROR_DBG(("GetFormattedVersionString: Failed to skip first part of version string, Wrong version string"));
            break;
        }

        /* Get actual SW version */
        sw_ver_string = (UBYTE *)strtok_s(NULL,
                                          &version_length,
                                          (const char *)SOFTWARE_INTERNAL_DELIMITOR,
                                          &ptr_tmp);
        if (NULL == sw_ver_string)
        {
            EPGE_ERROR_DBG(("GetFormattedVersionString: Failed to get actual SW version, Wrong version string"));
            break;
        }

        /* Get SW Release type */
        sw_release_type = (UBYTE *)strtok_s(NULL,
                                            &version_length,
                                            (const char *)SOFTWARE_INTERNAL_DELIMITOR,
                                            &ptr_tmp);
        if (NULL == sw_release_type)
        {
            EPGE_ERROR_DBG(("GetFormattedVersionString: Failed to get SW Release type, Wrong version string"));
            break;
        }

        /* Append the required version strings in order */

        snprintf(version_string,VERSION_STRING_SIZE,
                                "%s%s%s%s%s",
                                sw_ver_string,
                                VERSION_STRING_SEPERATOR_DOT,
                                sw_release_type,
                                VERSION_STRING_SEPERATOR_UNDERSCORE,
                                driver_version);

        EPGE_DBG(("GetFormattedVersionString Final Version String %s", version_string));

    }while(false);

    EPGE_EXIT_DBG(("GetFormattedVersionString"));
    return status;
}

static STATUS SendTMSEvent(uint16_t functionID, uint8_t *msg, uint32_t msg_size)
{
    STATUS ret_status = OK;
    RNC_MSG_STAT rnc_status = RNC_MSG_STATUS_FAILURE;
    RNC_ASN1_ENC_PLUGIN asn1_enc_plugin = {0};

    EPGE_ENTRY_DBG(("SendTMSEvent"));

    rnc_status = RNC_ASN1_PLUGIN_Encode( &asn1_enc_plugin,
                        functionID, (ULONG)0, msg, msg_size );

    if( rnc_status == RNC_MSG_STATUS_OK )
    {
        EPGE_DBG(("SendTMSEvent : Msg Encoding Success...Send the event to RNC: functionID:0x%X",functionID));
        if(this && this->listener)
            this->listener(asn1_enc_plugin.buffer,(size_t)asn1_enc_plugin.size, this->prvdata);
        RNC_ASN1_PLUGIN_Encode_Free(&asn1_enc_plugin);
    }
    else
    {
        EPGE_ERROR_DBG(("SendTMSEvent : Msg Encoding Failed"));
        ret_status = NOT_OK;
    }

    EPGE_EXIT_DBG(("SendTMSEvent..!! "));
    return ret_status;
}

static void SmartCardExConfigChanged(ULONG* new_card_id)
{
    SYSTEM_STATUS status = VWS_STATUS_OK;
    VWS_JSON_Context_t json_data = {0};
    ULONG card_id = 0;
    UBYTE card_id_checkdigit = 0;
    UBYTE temp_str[CA_STB_MAX_DATA_LENGTH] = {0};
    UBYTE actual_card_id_str[CA_STB_MAX_DATA_LENGTH] = {0};

    EPGE_ENTRY_DBG(("SmartCardExConfigChanged "));
    do
    {
        if( !SYSTEM_STATUS_IS_OK(status = VWS_JSON_Context_Init(&json_data)))
        {
            EPGE_ERROR_DBG(("VWS_JSON_Context_Init -> Failed"));
            break;
        }
        else if( !SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&json_data)))
        {
            EPGE_ERROR_DBG(("VWS_JSON_StartObject -> Failed"));
            break;
        }
        card_id = *new_card_id;

        /*Get 12 digit smart card id*/
        status = ENGAPIVideoguardGetSmartCardIDCheckDigit(&card_id_checkdigit);
        if(status == OK)
        {
            /* Appending card id with card_id_checkdigit*/
            snprintf((char *)temp_str, CA_STB_MAX_DATA_LENGTH, "%ld%d", card_id, card_id_checkdigit);
            /* Card Id must be displayed in SMART_CARD_ID_MAX_LENGTH characters, so prefixing Card Id with ZERO's */
            snprintf((char *)actual_card_id_str, CA_STB_MAX_DATA_LENGTH, "%0*d%s",
                SMART_CARD_ID_MAX_LENGTH - strnlen_s((const char*)temp_str,CA_STB_MAX_DATA_LENGTH), 0, temp_str);
            if (!SYSTEM_STATUS_IS_OK(VWS_Format_String_Property_To_JSON(&json_data,
                            TMS_TAG_SMARTCARD_NUMBER_EX, (const char *)actual_card_id_str)))
            {
                EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON Failed for cardId "));
                break;
            }
        }
        else
        {
             EPGE_ERROR_DBG(("ENGAPIVideoguardGetSmartCardIDCheckDigit Failed "));
        }

        if ( !SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&json_data)))
        {
            EPGE_ERROR_DBG(("VWS_JSON_EndObject -> Failed"));
            break;
        }

        status = (SYSTEM_STATUS)SendTMSEvent(TMS_MSG_TARGET_ID_SETTINGS_CHANGED_EVENT,
                    (uint8_t *)json_data.buffer, json_data.offset );

        if(status != OK)
        {
            EPGE_ERROR_DBG(("Failed to send the TMS Event - TMS_MSG_TARGET_ID_SETTINGS_CHANGED_EVENT"));
        }
    }
    while(0);

    if(VWS_STATUS_OK != VWS_JSON_Context_Term(&json_data))
    {
        EPGE_ERROR_DBG(("VWS_JSON_Context_Term Failed"));
    }

    EPGE_EXIT_DBG(("SmartCardExConfigChanged..!! "));
}

/******************************************************************************
 * Description      :   This function handles the change in  household info
 *                      via Settings TMS Event in JSON Format
 *
 * Input Parameter  :   houlseholdId string
 * Output Parameter :   none
 * Return Value:    :   void
 *****************************************************************************/
static void HouseholdIdChanged(UBYTE* hh_id)
{
    VWS_JSON_Context_t json_data = {0};
    errno_t err_status = EINVAL;
    SYSTEM_STATUS status = OK;
    UBYTE householdId[ENG_HOUSEHOLD_ID_MAXSIZE] = {0};

    EPGE_ENTRY_DBG(("HouseholdIdChanged "));

    do
    {
        if( !SYSTEM_STATUS_IS_OK(status = VWS_JSON_Context_Init(&json_data)))
        {
            EPGE_ERROR_DBG(("VWS_JSON_Context_Init -> Failed"));
            break;
        }
        else if( !SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&json_data)))
        {
            EPGE_ERROR_DBG(("VWS_JSON_StartObject -> Failed"));
            break;
        }

        /*Get Household id*/
        err_status = strncpy_s((char *)householdId,
                       (rsize_t)ENG_HOUSEHOLD_ID_MAXSIZE,
                       (const char*)hh_id,
                       (rsize_t)(ENG_HOUSEHOLD_ID_MAXSIZE - 1));
        if(EOK != err_status)
        {
            EPGE_ERROR_DBG(("Failed to do Strncpy for temp_string"));
            status = NOT_OK;
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&json_data,
            TMS_TAG_HOUSEHOLD_ID, (const char *)householdId)))
        {
            EPGE_ERROR_DBG(("VWS_Format_String_Property_To_JSON Failed for HHID"));
            break;
        }

        if ( !SYSTEM_STATUS_IS_OK(VWS_JSON_EndObject(&json_data)))
        {
            EPGE_ERROR_DBG(("VWS_JSON_EndObject -> Failed"));
            break;
        }
        status = (SYSTEM_STATUS)SendTMSEvent(TMS_MSG_TARGET_ID_SETTINGS_CHANGED_EVENT,
                    (uint8_t *)json_data.buffer, json_data.offset );
        if(status != OK)
        {
            EPGE_ERROR_DBG(("Failed to send the TMS Event - TMS_MSG_TARGET_ID_SETTINGS_CHANGED_EVENT"));
        }
    }
    while(0);

    if(VWS_STATUS_OK != VWS_JSON_Context_Term(&json_data))
    {
        EPGE_ERROR_DBG(("VWS_JSON_Context_Term Failed"));
    }
    if(OK != status)
    {
        EPGE_ERROR_DBG(("HouseholdIdChanged Failed"));
    }

    EPGE_EXIT_DBG(("HouseholdIdChanged..!! "));
}

