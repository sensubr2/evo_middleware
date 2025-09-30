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
*  Task/Module Name    : SP REF DEVICES
*  File Name           : vwss_sp_ref_devices_req.c
*  Author              : Devendar Rao
*  Originated          : 27-June-2016
*
*  Description         : This file provides the interfaces to interact
*                        with the REF DEVICES module
*
******************************************************************************/

#include "time.h"
#include "sqlite3.h"
#include <stdlib.h>

/* General Includes */
#include "type.h"
#include "xtv1_037.h"
#include "device.h"
#include "apitype.h"
#include "apisvm.h"
#include "apicagen.h"
#include "nvcfg_project.h"

/* HDI includes */
#include "hditype.h"
#include "hdifront.h"

/* CMCF Includes */
#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemutil_thread.h"
#include "systemutil_dlist.h"
#include "systemitc_api.h"
#include "systemtime.h"
#include "systemlang.h"
#include "dbengine_api.h"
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
#include "xtvcontrol.h"
#include "pluggabledevice.h"
#include "wifi.h"
#ifdef FEATURE_BLUETOOTH
#include "bluetooth.h"
#endif
#include "dvb.h"

#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "transportstream.h"
#include "storage.h"
#include "frontpanel.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

/* VWSS includes */
#include "vws_mem.h"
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
#include "vwss_sp_ref_devices.h"
#include "vwss_util.h"
#include "vws_ref_error.h"

#include "vws_platform.h"
#include "vwss_sp_ref_devices_play_session.h"
#include "dp_api.h"
#include "dp_db_planner.h"
#include "dpa_json_ref.h"
#include "dp_query.h"
#include "dpp_service_api.h"
#include "vws_cmn_cfg.h"
#include "vwss_transcoder.h"
#include "vwss_sp_middleware_api.h"

#define SPEED_MAX_ARRAY_SIZE            3
#define UNIVERSAL_BAND_LOW_FREQUENCY    9750    /* Local Oscillator frequency range in MHz for different LNB types */
#define UNIVERSAL_BAND_HIGH_FREQUENCY   10600
#define DUAL_BAND_HIGH_FREQUENCY        10750
#define SINGLE_BAND_HIGH_FREQUENCY      11300
#define C_BAND_LO_FREQUNECY             5150
#define HEX_PASSWORD_CHAR_SIZE          3
#define WIFI_WEP64_KEY_MAX_HEX_LENGTH   (2 * WIFI_WEP64_KEY_MAX_LENGTH)
#define WIFI_WEP128_KEY_MAX_HEX_LENGTH  (2 * WIFI_WEP128_KEY_MAX_LENGTH)

#define SECS_2MILLISECS(s)              ((s) * 1000U)
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
#define NUM_OCTETS_IN_48BIT_MAC         6
#endif

static SYSTEM_STATUS ParsePlayoutMainParam(SYSTEMUTIL_JSON_Item json_item,SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS Terminate_Ref_Devices_Context(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS InitialiseRefDevicesContext(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParsePayload (SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParsePath(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS VerifyMethodSupport(REF_DEVICES_REQUEST_TYPE request_type, uint8_t *method);
static SYSTEM_STATUS ParseSpeedValue(SYSTEMUTIL_JSON_Item json_item,SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParsePositionValue(SYSTEMUTIL_JSON_Item json_item,SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseVolumeMuteLevel(SYSTEMUTIL_JSON_Item json_item,SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseAudioTrack(SYSTEMUTIL_JSON_Item json_item,SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseTextTrack(SYSTEMUTIL_JSON_Item json_item,SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseQuery(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParsePlaySessionsQuery(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseSpecificPlaySessionQuery(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseControlkeyPayload(SYSTEMUTIL_JSON_Item json_item,SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS CalculateSpeed(char * speed_string, UBYTE speed_string_len, LONG *speed_value);
static SYSTEM_STATUS ParseVideoOutputSettingsPayload(SYSTEMUTIL_JSON_Item json_item,SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseAudioOutputSettingsPayload(SYSTEMUTIL_JSON_Item json_item,SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseLNBSettings(SYSTEMUTIL_JSON_Item json_item,SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseLNBPayload(SYSTEMUTIL_JSON_Item json_item,
                                    UBYTE lnb_id, SP_REF_LNB_SETTINGS_PARAMS *lnb_settings);
static SYSTEM_STATUS FillLnbType(LNB_CONFIG_EX *lnb_config,
                                 UBYTE *lnbType);
static SYSTEM_STATUS FillPolarisationMode(LNB_CONFIG_EX *lnb_config,
                                          UBYTE *polarisationMode);
static SYSTEM_STATUS FillWestEastFlag(LNB_CONFIG_EX *lnb_config,
                                          UBYTE *west_east_flag);
static SYSTEM_STATUS FillDiseqcPort(LNB_CONFIG_EX *lnb_config, UBYTE *diseqcPort);
static SYSTEM_STATUS Fill22khzTone(LNB_CONFIG_EX *lnb_config, UBYTE *lnb_22khz_tone);
static SYSTEM_STATUS FillFrequencyRange(LNB_CONFIG_EX *lnb_config);
static SYSTEM_STATUS ParseVideoResolution(
                            SP_REF_DEVICES_CONTEXT *ctx,
                            SP_REF_DEVICES_VIDEO_SETTINGS_PARAMS *video_settings,
                            char *key,
                            SYSTEMUTIL_JSON_Item json_array_item);
static SYSTEM_STATUS ParseVideoOutput(
                            SP_REF_DEVICES_CONTEXT *ctx,
                            SP_REF_DEVICES_VIDEO_SETTINGS_PARAMS *video_settings,
                            char *key,
                            SYSTEMUTIL_JSON_Item json_array_item);
static SYSTEM_STATUS ParseVideoAspectRatio(
                            SP_REF_DEVICES_CONTEXT *ctx,
                            SP_REF_DEVICES_VIDEO_SETTINGS_PARAMS *video_settings,
                            char *key,
                            SYSTEMUTIL_JSON_Item json_array_item);
static SYSTEM_STATUS ParseVideoTvFormat(
                            SP_REF_DEVICES_CONTEXT *ctx,
                            SP_REF_DEVICES_VIDEO_SETTINGS_PARAMS *video_settings,
                            char *key,
                            SYSTEMUTIL_JSON_Item json_array_item);


static SYSTEM_STATUS IsValidNetworkId(USHORT network_id, BOOLEAN *is_valid);
static SYSTEM_STATUS ParseTunerLockEntryPointPayload(SYSTEMUTIL_JSON_Item root,
                SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseTransportStreamType(SP_REF_DEVICES_CONTEXT *ctx,UBYTE *src_str);
static SYSTEM_STATUS ParseTransportStreamModulationType(SP_REF_DEVICES_CONTEXT *ctx,UBYTE *src_str);
static SYSTEM_STATUS ParseTransportStreamModulationSystem(SP_REF_DEVICES_CONTEXT *ctx,UBYTE *src_str);
static SYSTEM_STATUS ParseTransportStreamFrequency(SP_REF_DEVICES_CONTEXT *ctx,UBYTE *src_str);
static SYSTEM_STATUS ParseTransportStreamSymbolRate(SP_REF_DEVICES_CONTEXT *ctx,UBYTE *src_str);
static SYSTEM_STATUS ParseTransportStreamPolarisation(SP_REF_DEVICES_CONTEXT *ctx,UBYTE *src_str);
static SYSTEM_STATUS ParseTransportStreamEastWestFlag(SP_REF_DEVICES_CONTEXT *ctx,UBYTE *src_str);
static SYSTEM_STATUS ParseTransportStreamOrbitalPosition(SP_REF_DEVICES_CONTEXT *ctx,UBYTE *src_str);
static SYSTEM_STATUS ParseTransportStreamFecInnerRate(SP_REF_DEVICES_CONTEXT *ctx,UBYTE *src_str);
static SYSTEM_STATUS ParseTransportStreamRollofFactor(SP_REF_DEVICES_CONTEXT *ctx,UBYTE *src_str);
static SYSTEM_STATUS ParseDisplayNamePayload(SYSTEMUTIL_JSON_Item json_item,SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseEnableAdultFilteringPayload(SYSTEMUTIL_JSON_Item json_item,SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseDefaultGatewayPayload(SYSTEMUTIL_JSON_Item json_item,SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseEntryPointPayload(SYSTEMUTIL_JSON_Item root, SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseEntryPointFlags(SP_REF_DEVICES_CONTEXT *ctx, SYSTEMUTIL_JSON_Item root);
static SYSTEM_STATUS IsValidEntryPointId(SP_REF_DEVICES_CONTEXT *ctx, BOOLEAN *is_valid);
static SYSTEM_STATUS ParseAndGetTsDeliveryParameters(SP_REF_DEVICES_CONTEXT *ctx,
                SYSTEMUTIL_JSON_Item root);
static SYSTEM_STATUS ParseAndGetSatTsDeliveryParameters(SP_REF_DEVICES_CONTEXT *ctx,
                SYSTEMUTIL_JSON_Item root);
static SYSTEM_STATUS GetEntryPointDetails(SP_REF_DEVICES_CONTEXT *ctx);
#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
static SYSTEM_STATUS ParseWifiOperatingStatusPayload(SYSTEMUTIL_JSON_Item root,
                                               SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseAndGetWifiAPDetails(
    SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseWifiConnectionType(
    SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseWifiApId(
    SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseWifiSsid(
    SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseWifiEncryptionType(
    SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS UpdateEncryptionType(
    UBYTE pin_length, SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseWifiPin(
    SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx);
static UBYTE GetWifiMandatoryParams(UBYTE connection_type);
static SYSTEM_STATUS ParseWifiAccessPointParamsQuery(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseWifiParamsQuery(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ConvertHexToASCIIString(UBYTE *byte_array, UBYTE *pin);
static SYSTEM_STATUS ParseMeshRoamingStatusPayload(SYSTEMUTIL_JSON_Item json_item,
                                               SP_REF_DEVICES_CONTEXT *ctx);

#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
static SYSTEM_STATUS ParseWifiAutoConnectPayload (SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx);
#endif
#endif /*FEATURE_WIFI_USB_CLIENT_SUPPORT*/

#ifdef FEATURE_WIFI_AP_SUPPORT
static SYSTEM_STATUS ParseAndGetWifiGWAccessPointParams(SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseAndGetWifiGWAccessPointOpStatus(SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx);
#endif/*FEATURE_WIFI_AP_SUPPORT*/

#ifdef FEATURE_BLUETOOTH
static SYSTEM_STATUS ParseBluetoothOperatingStatusPayload(SYSTEMUTIL_JSON_Item root,
                                               SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseBluetoothSettingsPayload(SYSTEMUTIL_JSON_Item json_item,
                                               SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseBluetoothScanParamsQuery(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseBluetoothConnectParamsQuery(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS GetBluetoothDiscoveryFilter( const UBYTE *param_value, USHORT param_value_len, USHORT *scan_filter);

#endif /* FEATURE_BLUETOOTH*/
static SYSTEM_STATUS ParseAdParamsQuery(SP_REF_DEVICES_CONTEXT *ctx);

#ifdef FEATURE_HMC_NWMGR_SUPPORTED
static SYSTEM_STATUS ParseNetworkDHCPServerPayload(SYSTEMUTIL_JSON_Item root,
SP_REF_DEVICES_CONTEXT *ctx);
#endif
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
static SYSTEM_STATUS ParseAndGetNetworkPreference(SYSTEMUTIL_JSON_Item json_item,
SP_REF_DEVICES_CONTEXT *ctx);
#endif /* FEATURE_DYNAMIC_RETURNPATH */
#ifdef ENABLE_MEDIA_GATEWAY
static BOOLEAN IsValidTranscodeProfileID(ULONG program_id,SP_REF_DEVICES_PLAY_SESSIONS_POST_PARAMS *play_session_param);
#endif /*ENABLE_MEDIA_GATEWAY*/

static SYSTEM_STATUS ParseFtiSetupdone(SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseUserBandInfo(SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseSatCrDevicesInfo(SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseSatCrDevice(SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx, USHORT rf_port_index);
static SYSTEM_STATUS ParseRFPortsPayload(SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseUserBands(SP_REF_DEVICES_CONTEXT *ctx, SYSTEMUTIL_JSON_Item json_item, USHORT satcr_index, USHORT rf_port_index);
static SYSTEM_STATUS ParseDeviceMode(SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx);

static SYSTEM_STATUS ParseFPDisplay(SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseFPType(SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseFPDisplayTimeFormat(SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseFPDisplayAlignment(SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseFPDisplayType(SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseFPBlinkCount(SYSTEMUTIL_JSON_Item json_item,SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseAndGetIpDeliveryParameters(SP_REF_DEVICES_CONTEXT *ctx,SYSTEMUTIL_JSON_Item root);
static SYSTEM_STATUS ParseIpMulticastStreamType(SP_REF_DEVICES_CONTEXT *ctx, UBYTE *src_str);
static SYSTEM_STATUS ParseIpMulticastAddressType(SP_REF_DEVICES_CONTEXT *ctx, UBYTE *src_str);
static SYSTEM_STATUS ParseIpMulticastPortNumber(SP_REF_DEVICES_CONTEXT *ctx, UBYTE *src_str);
static SYSTEM_STATUS ParseIpMulticastIpAddressType(SP_REF_DEVICES_CONTEXT *ctx, UBYTE *src_str);
static SYSTEM_STATUS ParseIpMulticastAddress(SP_REF_DEVICES_CONTEXT *ctx, UBYTE *src_str);
static SYSTEM_STATUS ParseIpMulticastHostName(SP_REF_DEVICES_CONTEXT *ctx, UBYTE *src_str);

#ifdef FEATURE_BMAIL
static SYSTEM_STATUS ParseBmailPayload(SYSTEMUTIL_JSON_Item root,SP_REF_DEVICES_CONTEXT *ctx);
#endif
static SYSTEM_STATUS ParseSignalMonitor(SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx);

static SYSTEM_STATUS ParsePvrSettings(SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseStandBySettings(SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseLocalPvrSettings(SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseDeploymentModeSettings(SYSTEMUTIL_JSON_Item json_item,
                                           SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseDcssLnbSettingsPayload(SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseReminderSettings(SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseSettingsPayloadForPatch(SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseSettingsReminderPayloadForPatch(SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseUISettingsPayloadForPatch(SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseEntryPointsQuery(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseBroadcastNetworkScanPayload(SYSTEMUTIL_JSON_Item root, SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseBroadcastNetworkStorePayload(SYSTEMUTIL_JSON_Item root, SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseBroadcastNetworkStoreAction(SP_REF_DEVICES_CONTEXT *ctx,UBYTE *src_str);
static SYSTEM_STATUS ParseBroadcastNetworkScanAction(SP_REF_DEVICES_CONTEXT *ctx,UBYTE *src_str);
static SYSTEM_STATUS ParseBroadcastNetworkScanSearchType(SP_REF_DEVICES_CONTEXT *ctx,UBYTE *src_str);
static SYSTEM_STATUS ParseBroadcastNetworkScanType(SP_REF_DEVICES_CONTEXT *ctx,UBYTE *src_str);
static SYSTEM_STATUS ParseBroadcastNetworkScanSource(SP_REF_DEVICES_CONTEXT *ctx,UBYTE *src_str);
static SYSTEM_STATUS ParseBroadcastNetworkScanMode(SP_REF_DEVICES_CONTEXT *ctx,UBYTE *src_str);
static SYSTEM_STATUS ParseOttAppProvisionStartPayload(SYSTEMUTIL_JSON_Item json_item,SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseSatelliteBroadcastNetworkDeliveryParameters(SYSTEMUTIL_JSON_Item root,SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseFrontendConfiguration(SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseFrontendConfigurationParamsQuery(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseRfConnectionTypePayload(SYSTEMUTIL_JSON_Item root,SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseSatcrConfiguration(SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseLNBMode(SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ParseActiveUserProfilePayload(SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx);

static char                         f_supported_playback_speeds[VWS_CFG_MAX_STRING_LEN] = {0};
static int                          f_supported_speeds_length = 0;
static const struct vws_cfg_element f_supported_playback_speeds_cfg = {
                                                                        VWSS_SP_REF_DEVICES_PLAYBACK_CONFIG_SECTION,
                                                                        VWSS_SP_REF_DEVICES_PLAYBACK_CONFIG_NAME,
                                                                        VWS_CFG_EL_TYPE_STRING,
                                                                        f_supported_playback_speeds
                                                                      };

typedef SYSTEM_STATUS (* vwss_ref_json_payload_parse_t)(SP_REF_DEVICES_CONTEXT *ctx,
                                                                UBYTE *src_str);

typedef SYSTEM_STATUS (* vwss_ref_devices_video_payload_t)(
                             SP_REF_DEVICES_CONTEXT *ctx,
                             SP_REF_DEVICES_VIDEO_SETTINGS_PARAMS *video_settings,
                             char *key,
                             SYSTEMUTIL_JSON_Item json_array_item);

typedef struct {
    const char                    *key;                    /* JSON param key               */
    vwss_ref_json_payload_parse_t set_payload_values;      /* JSON param map function      */
} VWSS_SP_REF_DEVICE_SETTINGS_JSON_PAYLOAD_MAP;

typedef struct {
    const char                    *key;                    /* JSON param key               */
    vwss_ref_devices_video_payload_t set_payload_values;      /* JSON param map function      */
} VWSS_SP_REF_DEVICE_VIDEO_SETTINGS_JSON_PAYLOAD_MAP;

/* Parse REF Device Req Payload */
VWSS_SP_REF_DEVICE_REQ_TYPE_PAYLOAD_PARSER_MAP f_ref_handle_put_req[] = {
        { REF_DEVICES_REQ_TYPE_INVALID,                             NULL,                       NULL},
        { REF_DEVICES_REQ_TYPE_MAIN_PLAYOUT,                        ParsePlayoutMainParam,      VWSS_Ref_Devices_ProcessStartPlayoutRequest},
        { REF_DEVICES_REQ_TYPE_MAIN_SPEED,                          ParseSpeedValue,            VWSS_Ref_Devices_ProcessSetSpeedRequest},
        { REF_DEVICES_REQ_TYPE_MAIN_POSITION,                       ParsePositionValue,         VWSS_Ref_Devices_ProcessSetPositionRequest},
        { REF_DEVICES_REQ_TYPE_MAIN_VOLUME,                         ParseVolumeMuteLevel,       VWSS_Ref_Devices_ProcessSetVolumeAndMuteRequest},
        { REF_DEVICES_REQ_TYPE_MAIN_AUDIO_TRACK_CHANGE,             ParseAudioTrack,            VWSS_Ref_Devices_ProcessSetAudioTrackRequest},
        { REF_DEVICES_REQ_TYPE_MAIN_TEXT_TRACK_CHANGE,              ParseTextTrack,             VWSS_Ref_Devices_ProcessSetTextTrackRequest},
        { REF_DEVICES_REQ_TYPE_MAIN_SNAPSHOT,                       NULL,                       NULL},
        { REF_DEVICES_REQ_TYPE_UI_DIALOG,                           NULL,                       NULL},
        { REF_DEVICES_REQ_TYPE_SECONDARY_PLAYOUT,                   NULL,                       NULL},
        { REF_DEVICES_REQ_TYPE_SECONDARY_PLAYBACK,                  NULL,                       NULL},
        { REF_DEVICES_REQ_TYPE_SECONDARY_VOLUME,                    NULL,                       NULL},
        { REF_DEVICES_REQ_TYPE_CONTROL_KEY,                         ParseControlkeyPayload,     VWSS_Ref_Devices_VWSSFifoWrite},
        { REF_DEVICES_REQ_TYPE_PLATFORM_FTI_SETUP,                  NULL,                       VWSS_Ref_Devices_ProcessFtiSetup},
        { REF_DEVICES_REQ_TYPE_ALL_DEVICE_INFO,                     NULL,                       NULL},
        { REF_DEVICES_REQ_TYPE_SPECIFIC_DEVICE_INFO,                NULL,                       NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS,                            NULL,                       NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_FTI_SETUP,                  ParseFtiSetupdone,          VWSS_Ref_Devices_UpdateFtiSetupDone},
        { REF_DEVICES_REQ_TYPE_SETTINGS_VIDEO_OUTPUT_SETTINGS,      ParseVideoOutputSettingsPayload, VWSS_Ref_Devices_ProcessSetSettingsRequest},
        { REF_DEVICES_REQ_TYPE_SETTINGS_AUDIO_OUTPUT_SETTINGS,      ParseAudioOutputSettingsPayload, VWSS_Ref_Devices_ProcessSetAudioSettingsRequest},
        { REF_DEVICES_REQ_TYPE_SETTINGS_LNB_MODE,                   ParseLNBMode,               VWSS_Ref_Devices_ProcessLNBMode},
        { REF_DEVICES_REQ_TYPE_SETTINGS_LNB,                        ParseLNBSettings,           VWSS_Ref_Devices_ProcessSetLNBSettingsRequest},
        { REF_DEVICES_REQ_TYPE_SETTINGS_LNB_ID,                     ParseLNBSettings,           VWSS_Ref_Devices_ProcessSetLNBSettingsRequest},
        { REF_DEVICES_REQ_TYPE_SETTINGS_DCSS_LNB,                   NULL,                       VWSS_Ref_Devices_ProcessSetDcssLNBSettingsRequest},
        { REF_DEVICES_REQ_TYPE_SETTINGS_DISPLAY_NAME,               ParseDisplayNamePayload,    VWSS_Ref_Devices_ProcessSetDisplayNameRequest},
        { REF_DEVICES_REQ_TYPE_SETTINGS_ENABLE_ADULT_FILTERING,     ParseEnableAdultFilteringPayload, VWSS_Ref_Devices_ProcessEnableAdultFilteringRequest},
        { REF_DEVICES_REQ_TYPE_SETTINGS_BROADCAST_NETWORKS,         NULL,                       NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_ENTRY_POINTS,               NULL,                       NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_ENTRY_POINT_ID,             ParseEntryPointPayload,     VWSS_Ref_Devices_ProcessSetEntryPointRequest},
        { REF_DEVICES_REQ_TYPE_SETTINGS_TUNERS,                     NULL,                       NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_TUNER_ID,                   NULL,                       NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_TUNE_BROADCAST_ENTRYPOINT,  ParseTunerLockEntryPointPayload, VWSS_Ref_Devices_ProcessTunerLockRequest},
        { REF_DEVICES_REQ_TYPE_SETTINGS_DEFAULT_GATEWAY,            ParseDefaultGatewayPayload, VWSS_Ref_Devices_ProcessSetDefaultGatewayRequest},
#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
        { REF_DEVICES_REQ_TYPE_SETTINGS_WIFI_OPERATING_STATUS,      ParseWifiOperatingStatusPayload, VWSS_Ref_Devices_ProcessWifiPutRequest},
        { REF_DEVICES_REQ_TYPE_SETTINGS_WIFI_SCANNING,              NULL,                       NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_WIFI_CONNECT,               ParseAndGetWifiAPDetails,   VWSS_Ref_Devices_ProcessWifiPutRequest},
        { REF_DEVICES_REQ_TYPE_SETTINGS_WIFI_WPS_REGISTRATION,      NULL,                       NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_NETWORK_WIFI_ACCESS_POINTS, NULL,                       VWSS_Ref_Devices_ProcessWifiPutRequest},
        { REF_DEVICES_REQ_TYPE_SETTINGS_NETWORK_WIFI,               NULL,                       NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_ROAMING_STATUS,             ParseMeshRoamingStatusPayload, VWSS_Ref_Devices_ProcessWifiPutRequest},
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
        { REF_DEVICES_REQ_TYPE_SETTINGS_NETWORK_WIFI_ACCESS_POINT,  ParseWifiAutoConnectPayload,VWSS_Ref_Devices_ProcessWifiPutRequest},
#endif
#endif /* FEATURE_WIFI_USB_CLIENT_SUPPORT */
        { REF_DEVICES_REQ_TYPE_SETTINGS_NETWORK,                    NULL,                       NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_NETWORK_ETHERNET,           NULL,                       NULL},
#ifdef FEATURE_DYNAMIC_RETURNPATH
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
        { REF_DEVICES_REQ_TYPE_SETTINGS_NETWORK_PREFERENCE,         ParseAndGetNetworkPreference, VWSS_Ref_Devices_ProcessNetworkPreferencePutRequest},
#else
        { REF_DEVICES_REQ_TYPE_SETTINGS_NETWORK_PREFERENCE,         NULL, NULL},
#endif
#endif /* FEATURE_DYNAMIC_RETURNPATH */
        { REF_DEVICES_REQ_TYPE_SETTINGS_USERBAND,                   NULL,                       NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_USERBAND_UPDATE,            ParseUserBandInfo,          VWSS_Ref_Devices_ProcessSetUserBandInfoRequest},
        { REF_DEVICES_REQ_TYPE_SETTINGS_DEVICEMODE,                 ParseDeviceMode,            VWSS_Ref_Devices_ProcessSetDeviceMode},
        { REF_DEVICES_REQ_TYPE_SETTINGS_SIGNAL_MONITOR_START,       NULL,                       NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_SIGNAL_MONITOR_STOP,        NULL,                       NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_PVR_SETTINGS,               ParsePvrSettings,           VWSS_Ref_Devices_ProcessPvrSettingsPutRequest},
        { REF_DEVICES_REQ_TYPE_SETTINGS_LOCAL_PVR_SETTINGS,         ParseLocalPvrSettings,      VWSS_Ref_Devices_ProcessLocalPvrSettingsPutRequest},
        { REF_DEVICES_REQ_TYPE_SETTINGS_STANDBY_SETTINGS,           ParseStandBySettings,       VWSS_Ref_Devices_ProcessStandBySettingsPutRequest},

        { REF_DEVICES_REQ_TYPE_PLAY_SESSIONS,                       NULL,                       NULL},
        { REF_DEVICES_REQ_TYPE_SPECIFIC_PLAY_SESSION,               NULL,                       NULL},
        { REF_DEVICES_REQ_TYPE_PLAY_SESSION_KEEPALIVE,              NULL,                       NULL},
        { REF_DEVICES_REQ_TYPE_DEVICE_STATUS,                       NULL,                       NULL},
        { REF_DEVICES_REQ_TYPE_DEVICE_STATUS_OTT_APPS,              NULL,                       NULL},
        { REF_DEVICES_REQ_TYPE_DEVICE_STATUS_CA_DIAGNOSTICS,        NULL,                       NULL},
        { REF_DEVICES_REQ_TYPE_DEVICE_STATUS_APP_DOWNLOADED_INFO,   NULL,                       NULL},
        { REF_DEVICES_REQ_TYPE_DEVICE_STATUS_RTN_STATUS,            NULL,                       VWSS_Ref_Devices_ResetRtnStatus},
        { REF_DEVICES_REQ_TYPE_DEVICE_STATUS_REMOTE,                NULL,                       NULL},
        { REF_DEVICES_REQ_TYPE_DEVICE_STATUS_SI_DIAGNOSTICS,        NULL,                       NULL},
        { REF_DEVICES_REQ_TYPE_DEVICE_QUOTA,                        NULL,                       NULL}
#ifdef FEATURE_BMAIL
        ,
        { REF_DEVICES_REQ_TYPE_SET_BMAIL_READ,                      ParseBmailPayload,          VWSS_Ref_Devices_ProcessBmailPutRequest},
        { REF_DEVICES_REQ_TYPE_BMAIL,                               NULL,                       NULL},
        { REF_DEVICES_REQ_TYPE_BMAIL_DELETE,                        NULL,                       NULL}
#endif  /* FEATURE_BMAIL */
        ,
        { REF_DEVICES_REQ_TYPE_FRONT_PANEL,                         ParseFPDisplay,             VWSS_Ref_Devices_ProcessFPDisplay},
#ifdef FEATURE_BLUETOOTH
        { REF_DEVICES_REQ_TYPE_SETTINGS_BLUETOOTH_OPERATING_STATUS, ParseBluetoothOperatingStatusPayload, VWSS_Ref_Devices_ProcessBluetoothPutRequest},
        { REF_DEVICES_REQ_TYPE_SETTINGS_BLUETOOTH_SCANNING,         NULL,                       VWSS_Ref_Devices_ProcessBluetoothPutRequest},
        { REF_DEVICES_REQ_TYPE_SETTINGS_BLUETOOTH_DEVICES,          NULL,                       NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_BLUETOOTH_CONNECT,          NULL,                       VWSS_Ref_Devices_ProcessBluetoothPutRequest},
        { REF_DEVICES_REQ_TYPE_SETTINGS_BLUETOOTH_PAIR,             NULL,                       VWSS_Ref_Devices_ProcessBluetoothPutRequest},
        { REF_DEVICES_REQ_TYPE_SETTINGS_NETWORK_BLUETOOTH,          ParseBluetoothSettingsPayload,                       VWSS_Ref_Devices_ProcessBluetoothPutRequest},
#endif /*  FEATURE_BLUETOOTH */
        { REF_DEVICES_REQ_TYPE_SETTINGS_ABR_DIAGNOSTICS,            NULL,                       NULL},
        { REF_DEVICES_REQ_TYPE_DEVICE_STATUS_ABR_DIAGNOSTICS,       NULL,                       NULL},
#ifdef FEATURE_WIFI_AP_SUPPORT
        { REF_DEVICES_REQ_TYPE_SETTINGS_WIFI_GWACCESSPOINT_CONFIGURE,        ParseAndGetWifiGWAccessPointParams,  VWSS_Ref_Devices_ProcessWifiGWAccessPointPutRequest},
        { REF_DEVICES_REQ_TYPE_SETTINGS_WIFI_GWACCESSPOINT_OPERATING_STATUS, ParseAndGetWifiGWAccessPointOpStatus,VWSS_Ref_Devices_ProcessWifiGWAccessPointPutRequest},
#endif /* FEATURE_WIFI_AP_SUPPORT */
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
        { REF_DEVICES_REQ_TYPE_SETTINGS_DHCP_SERVER,    ParseNetworkDHCPServerPayload, VWSS_Ref_Devices_ProcessDHCPServerRequest},
#endif /* FEATURE_WIFI_AP_SUPPORT */
        { REF_DEVICES_REQ_TYPE_SETTINGS_DEPLOYMENT_MODE,    ParseDeploymentModeSettings,    VWSS_Ref_Devices_ProcessDeploymentModePutRequest},
        { REF_DEVICES_REQ_TYPE_LNB_SETTINGS_DCSS_REPROGRAM,           ParseDcssLnbSettingsPayload,    VWSS_SP_Ref_Devices_ProcessDCSSLnbReprogramming},
        { REF_DEVICES_REQ_TYPE_SETTINGS_REMINDER,    ParseReminderSettings,    VWSS_Ref_Devices_ProcessReminderPutRequest},
        { REF_DEVICES_REQ_TYPE_SETTINGS_UI_SETTINGS,    NULL,   NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_BROADCAST_NETWORK_SCAN,     ParseBroadcastNetworkScanPayload,    VWSS_SP_Ref_Devices_ProcessBroadcastNetworkScan},
        { REF_DEVICES_REQ_TYPE_SETTINGS_BROADCAST_NETWORK_STORE,    ParseBroadcastNetworkStorePayload,    VWSS_SP_Ref_Devices_ProcessBroadcastNetworkStore},
        { REF_DEVICES_REQ_TYPE_SETTINGS_OTTAPP_PROVISION_START,    ParseOttAppProvisionStartPayload,      VWSS_SP_Ref_Devices_ProcessOttAppProvsionStart},
        { REF_DEVICES_REQ_TYPE_AD_DIAGNOSTICS,                      NULL,                                 NULL},
        { REF_DEVICES_REQ_TYPE_FRONTEND_CONFIGURATION,              ParseFrontendConfiguration,           VWSS_Ref_Devices_ProcessFrontendConfiguration},
        { REF_DEVICES_REQ_TYPE_SETTINGS_RF_CONNECTION_TYPE,         ParseRfConnectionTypePayload,   VWSS_SP_Ref_Devices_ProcessRfConnectionType},
        { REF_DEVICES_REQ_TYPE_SETTINGS_SATCR_DEVICES,              NULL,                       NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_SATCR_DEVICES_UPDATE,       ParseSatCrDevicesInfo,      VWSS_Ref_Devices_ProcessSetSatCrDevicesInfoRequest},
        { REF_DEVICES_REQ_TYPE_SETTINGS_SATCR_CONFIGURATION,        ParseSatcrConfiguration,    VWSS_Ref_Devices_ProcessSatcrConfiguration},
        { REF_DEVICES_REQ_TYPE_SETTINGS_RF_PORTS,                   NULL,                       NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_RF_PORTS_UPDATE,            ParseRFPortsPayload,         VWSS_Ref_Devices_ProcessRFPortsPutRequest},
        { REF_DEVICES_REQ_TYPE_SETTINGS_ACTIVE_USER_PROFILE,        ParseActiveUserProfilePayload, VWSS_Ref_Devices_ProcessActiveUserProfile}
};

VWSS_SP_REF_DEVICE_REQ_TYPE_PAYLOAD_PARSER_MAP_PATCH f_ref_handle_patch_req[] =
    {
        { REF_DEVICES_REQ_TYPE_INVALID,                             NULL,  NULL},
        { REF_DEVICES_REQ_TYPE_MAIN_PLAYOUT,                        NULL,  NULL},
        { REF_DEVICES_REQ_TYPE_MAIN_SPEED,                          NULL,  NULL},
        { REF_DEVICES_REQ_TYPE_MAIN_POSITION,                       NULL,  NULL},
        { REF_DEVICES_REQ_TYPE_MAIN_VOLUME,                         NULL,  NULL},
        { REF_DEVICES_REQ_TYPE_MAIN_AUDIO_TRACK_CHANGE,             NULL,  NULL},
        { REF_DEVICES_REQ_TYPE_MAIN_TEXT_TRACK_CHANGE,              NULL,  NULL},
        { REF_DEVICES_REQ_TYPE_MAIN_SNAPSHOT,                       NULL,  NULL},
        { REF_DEVICES_REQ_TYPE_UI_DIALOG,                           NULL,  NULL},
        { REF_DEVICES_REQ_TYPE_SECONDARY_PLAYOUT,                   NULL,  NULL},
        { REF_DEVICES_REQ_TYPE_SECONDARY_PLAYBACK,                  NULL,  NULL},
        { REF_DEVICES_REQ_TYPE_SECONDARY_VOLUME,                    NULL,  NULL},
        { REF_DEVICES_REQ_TYPE_CONTROL_KEY,                         NULL,  NULL},
        { REF_DEVICES_REQ_TYPE_PLATFORM_FTI_SETUP,                  NULL,  NULL},
        { REF_DEVICES_REQ_TYPE_ALL_DEVICE_INFO,                     NULL,  NULL},
        { REF_DEVICES_REQ_TYPE_SPECIFIC_DEVICE_INFO,                NULL,  NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS,                            ParseSettingsPayloadForPatch, VWSS_Ref_Devices_ProcessPatchRequest},
        { REF_DEVICES_REQ_TYPE_SETTINGS_FTI_SETUP,                  NULL,  NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_VIDEO_OUTPUT_SETTINGS,      NULL,  NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_AUDIO_OUTPUT_SETTINGS,      NULL,  NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_LNB_MODE,                   NULL,  NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_LNB,                        NULL,  NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_LNB_ID,                     NULL,  NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_DCSS_LNB,                   NULL,  NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_DISPLAY_NAME,               NULL,  NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_ENABLE_ADULT_FILTERING,     NULL,  NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_BROADCAST_NETWORKS,         NULL,  NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_ENTRY_POINTS,               NULL,  NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_ENTRY_POINT_ID,             NULL,  NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_TUNERS,                     NULL,  NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_TUNER_ID,                   NULL,  NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_TUNE_BROADCAST_ENTRYPOINT,  NULL,  NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_DEFAULT_GATEWAY,            NULL,  NULL},
#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
        { REF_DEVICES_REQ_TYPE_SETTINGS_WIFI_OPERATING_STATUS,      NULL,  NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_WIFI_SCANNING,              NULL,  NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_WIFI_CONNECT,               NULL,  NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_WIFI_WPS_REGISTRATION,      NULL,  NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_NETWORK_WIFI_ACCESS_POINTS, NULL,  NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_NETWORK_WIFI,               NULL,  NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_ROAMING_STATUS,             NULL,  NULL},
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
        { REF_DEVICES_REQ_TYPE_SETTINGS_NETWORK_WIFI_ACCESS_POINT,  NULL,  NULL},
#endif
#endif /* FEATURE_WIFI_USB_CLIENT_SUPPORT */
        { REF_DEVICES_REQ_TYPE_SETTINGS_NETWORK,                    NULL,  NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_NETWORK_ETHERNET,           NULL,  NULL},
#ifdef FEATURE_DYNAMIC_RETURNPATH
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
        { REF_DEVICES_REQ_TYPE_SETTINGS_NETWORK_PREFERENCE,         NULL, NULL},
#else
        { REF_DEVICES_REQ_TYPE_SETTINGS_NETWORK_PREFERENCE,         NULL, NULL},
#endif
#endif /* FEATURE_DYNAMIC_RETURNPATH */
        { REF_DEVICES_REQ_TYPE_SETTINGS_USERBAND,                   NULL, NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_SATCR_DEVICES,              NULL, NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_RF_PORTS,                   NULL, NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_USERBAND_UPDATE,            NULL, NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_DEVICEMODE,                 NULL, NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_SATCR_DEVICES_UPDATE,       NULL, NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_RF_PORTS_UPDATE,            NULL, NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_SIGNAL_MONITOR_START,       NULL, NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_SIGNAL_MONITOR_STOP,        NULL, NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_PVR_SETTINGS,               NULL, NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_LOCAL_PVR_SETTINGS,         NULL, NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_STANDBY_SETTINGS,           NULL, NULL},

        { REF_DEVICES_REQ_TYPE_PLAY_SESSIONS,                       NULL, NULL},
        { REF_DEVICES_REQ_TYPE_SPECIFIC_PLAY_SESSION,               NULL, NULL},
        { REF_DEVICES_REQ_TYPE_PLAY_SESSION_KEEPALIVE,              NULL, NULL},
        { REF_DEVICES_REQ_TYPE_DEVICE_STATUS,                       NULL, NULL},
        { REF_DEVICES_REQ_TYPE_DEVICE_STATUS_OTT_APPS,              NULL, NULL},
        { REF_DEVICES_REQ_TYPE_DEVICE_STATUS_CA_DIAGNOSTICS,        NULL, NULL},
        { REF_DEVICES_REQ_TYPE_DEVICE_STATUS_APP_DOWNLOADED_INFO,   NULL, NULL},
        { REF_DEVICES_REQ_TYPE_DEVICE_STATUS_RTN_STATUS,            NULL, NULL},
        { REF_DEVICES_REQ_TYPE_DEVICE_STATUS_REMOTE,                NULL, NULL},
        { REF_DEVICES_REQ_TYPE_DEVICE_STATUS_SI_DIAGNOSTICS,        NULL, NULL},
        { REF_DEVICES_REQ_TYPE_DEVICE_QUOTA,                        NULL, NULL}
#ifdef FEATURE_BMAIL
        ,
        { REF_DEVICES_REQ_TYPE_SET_BMAIL_READ,                      NULL, NULL},
        { REF_DEVICES_REQ_TYPE_BMAIL,                               NULL, NULL},
        { REF_DEVICES_REQ_TYPE_BMAIL_DELETE,                        NULL, NULL}
#endif  /* FEATURE_BMAIL */
        ,
        { REF_DEVICES_REQ_TYPE_FRONT_PANEL,                         NULL, NULL},
#ifdef FEATURE_BLUETOOTH
        { REF_DEVICES_REQ_TYPE_SETTINGS_BLUETOOTH_OPERATING_STATUS, NULL, NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_BLUETOOTH_SCANNING,         NULL, NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_BLUETOOTH_DEVICES,          NULL, NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_BLUETOOTH_CONNECT,          NULL, NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_BLUETOOTH_PAIR,             NULL, NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_NETWORK_BLUETOOTH,          NULL, NULL},
#endif /*  FEATURE_BLUETOOTH */
        { REF_DEVICES_REQ_TYPE_SETTINGS_ABR_DIAGNOSTICS,            NULL, NULL},
        { REF_DEVICES_REQ_TYPE_DEVICE_STATUS_ABR_DIAGNOSTICS,       NULL, NULL},
#ifdef FEATURE_WIFI_AP_SUPPORT
        { REF_DEVICES_REQ_TYPE_SETTINGS_WIFI_GWACCESSPOINT_CONFIGURE,     NULL,  NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_WIFI_GWACCESSPOINT_OPERATING_STATUS, NULL,NULL},
#endif /* FEATURE_WIFI_AP_SUPPORT */
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
        { REF_DEVICES_REQ_TYPE_SETTINGS_DHCP_SERVER,                NULL, NULL},
#endif /* FEATURE_WIFI_AP_SUPPORT */
        { REF_DEVICES_REQ_TYPE_SETTINGS_DEPLOYMENT_MODE,            NULL,    NULL},
        { REF_DEVICES_REQ_TYPE_LNB_SETTINGS_DCSS_REPROGRAM,         NULL,    NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_REMINDER,                   ParseSettingsReminderPayloadForPatch,   VWSS_Ref_Devices_ProcessPatchRequest},
        { REF_DEVICES_REQ_TYPE_SETTINGS_UI_SETTINGS,                ParseUISettingsPayloadForPatch,         VWSS_Ref_Devices_ProcessPatchRequest},
        { REF_DEVICES_REQ_TYPE_SETTINGS_BROADCAST_NETWORK_SCAN,     NULL,   NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_BROADCAST_NETWORK_STORE,    NULL,   NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_OTTAPP_PROVISION_START,     NULL,   NULL},
        { REF_DEVICES_REQ_TYPE_FRONTEND_CONFIGURATION,              NULL,   NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_SATCR_CONFIGURATION,        NULL,   NULL},
        { REF_DEVICES_REQ_TYPE_SETTINGS_ACTIVE_USER_PROFILE,        NULL,   NULL}
};

VWSS_SP_REF_DEVICE_REQ_TYPE_PAYLOAD_PARSER_MAP f_ref_handle_post_req[] = {
        { REF_DEVICES_REQ_TYPE_SETTINGS_SIGNAL_MONITOR_START,       ParseSignalMonitor,         NULL}
};

/* Parse REF Device Video Output Settings */
static const VWSS_SP_REF_DEVICE_VIDEO_SETTINGS_JSON_PAYLOAD_MAP f_ref_parse_video_output_settings_payload[] = {
        { REF_DEVICES_SETTINGS_VIDEO_RESOLUTION,            ParseVideoResolution},
        { REF_DEVICES_SETTINGS_VIDEO_OUTPUT,                ParseVideoOutput},
        { REF_DEVICES_SETTINGS_VIDEO_ASPECT_RATIO,          ParseVideoAspectRatio},
        { REF_DEVICES_SETTINGS_VIDEO_TV_FORMAT,             ParseVideoTvFormat}
};

static const VWSS_SP_REF_DEVICE_SETTINGS_JSON_PAYLOAD_MAP f_ref_parse_ip_multicast_payload[] = {
        { JSON_REF_DEVICE_PORT_STR,                     ParseIpMulticastPortNumber},
        { JSON_REF_DEVICE_STREAM_TYPE_STR,              ParseIpMulticastStreamType},
        { JSON_REF_DEVICE_ADDRESS_TYPE_STR,             ParseIpMulticastAddressType}
};

static const VWSS_SP_REF_DEVICE_SETTINGS_JSON_PAYLOAD_MAP f_ref_parse_ip_address_payload[] = {
        { JSON_REF_DEVICE_IP_TYPE,                ParseIpMulticastIpAddressType},
        { JSON_REF_DEVICE_IP_ADDRESS,             ParseIpMulticastAddress}
};

static const VWSS_SP_REF_DEVICE_SETTINGS_JSON_PAYLOAD_MAP f_ref_parse_ip_hostname_payload[] = {
        { JSON_REF_DEVICE_HOST_NAME_STR,                ParseIpMulticastHostName}
};

static const VWSS_SP_REF_DEVICE_SETTINGS_JSON_PAYLOAD_MAP f_ref_parse_tuner_lock_set_payload[] = {
        { JSON_REF_DEVICE_MOD_TYPE,              ParseTransportStreamModulationType},
        { JSON_REF_DEVICE_MOD_SYSTEM,            ParseTransportStreamModulationSystem},
        { JSON_REF_DEVICE_FREQ,                  ParseTransportStreamFrequency},
        { JSON_REF_DEVICE_SYMBOL_RATE,           ParseTransportStreamSymbolRate},
        { JSON_REF_DEVICE_POLARISATION,          ParseTransportStreamPolarisation},
        { JSON_REF_DEVICE_WEST_EAST_FLAG,        ParseTransportStreamEastWestFlag},
        { JSON_REF_DEVICE_ORBITAL_POS,           ParseTransportStreamOrbitalPosition},
        { JSON_REF_DEVICE_ROLL_OF_FACTOR,        ParseTransportStreamRollofFactor},
        { JSON_REF_DEVICE_FEC_INNER_RATE,        ParseTransportStreamFecInnerRate}
};

static const VWSS_SP_REF_DEVICE_SETTINGS_JSON_PAYLOAD_MAP f_ref_parse_broadcast_network_scan_payload[] = {
        { JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_ACTION_STR,                ParseBroadcastNetworkScanAction},
        { JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_SEARCH_TYPE_STR,           ParseBroadcastNetworkScanSearchType},
        { JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_TYPE_STR,                  ParseBroadcastNetworkScanType},
        { JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_SOURCE_STR,                ParseBroadcastNetworkScanSource},
        { JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_MODE_STR,                  ParseBroadcastNetworkScanMode}
};

typedef struct {
    char    *key;                    /* JSON param key               */
    UBYTE value;
} VWSS_SP_REF_DEVICE_SETTINGS_KEY_VALUE_MAP;

static VWSS_SP_REF_DEVICE_SETTINGS_KEY_VALUE_MAP f_ref_transport_stream_type_map[] = {
    { TRANSPORT_STREAM_TYPE_NONE_STR, (UBYTE)-1 },
    { TRANSPORT_STREAM_TYPE_SAT_DVB_S_STR, SATELLITE_DELIVERY_TAG },
    { TRANSPORT_STREAM_TYPE_SAT_DVB_S2_STR, SATELLITE_DELIVERY_TAG },
    { TRANSPORT_STREAM_TYPE_CAB_ANNEX_A_STR, CABLE_DELIVERY_TAG },
    { TRANSPORT_STREAM_TYPE_CAB_ANNEX_B_STR, CABLE_DELIVERY_TAG },
    { TRANSPORT_STREAM_TYPE_CAB_ANNEX_C_STR, CABLE_DELIVERY_TAG },
    { TRANSPORT_STREAM_TYPE_CAB_ANNEX_D_STR, CABLE_DELIVERY_TAG },
    { TRANSPORT_STREAM_TYPE_CAB_ANALOG_STR, (UBYTE)-1 },
    { TRANSPORT_STREAM_TYPE_CAB_DVB_C2_STR, (UBYTE)-1 },
    { TRANSPORT_STREAM_TYPE_TER_DVB_T_STR, TERRESTRIAL_DELIVERY_TAG },
    { TRANSPORT_STREAM_TYPE_TER_ANALOG_STR, (UBYTE)-1 },
    { TRANSPORT_STREAM_TYPE_TER_DVB_T2_STR, T2_TERRESTRIAL_DELIVERY_TAG },
    { TRANSPORT_STREAM_TYPE_TER_ISDB_T_STR, ISDBTb_DELIVERY_TAG },
    { TRANSPORT_STREAM_TYPE_TER_ATSC_STR, ATSC_TERRESTRIAL_DELIVERY_TAG },
    { TRANSPORT_STREAM_TYPE_IP_STR, IP_DELIVERY_TAG }
};

/*
** Modulation type values defined in transportstream.h
** The modulation field which 5 bit value is divided in to
**    2 bits -Roll Off factor in case of DVB-S2 otherwise '0'.
**    1 bit  -Modulation system, 0-DVB-S and 1-DVB-S2.
**    2 bits -Modulation type, 00-Auto, 01-QPSK, 10-8PSK, 11-16QAM.
*/
static VWSS_SP_REF_DEVICE_SETTINGS_KEY_VALUE_MAP f_ref_modulation_type_map[] = {
    { VWSS_SP_REF_DEVICES_NW_MODULATION_TYPE_QPSK, QPSK },
    { VWSS_SP_REF_DEVICES_NW_MODULATION_TYPE_8PSK, MOD_8PSK }
};

static VWSS_SP_REF_DEVICE_SETTINGS_KEY_VALUE_MAP f_ref_modulation_system_map[] = {
    { VWSS_SP_REF_DEVICES_NW_MODULATION_SYSTEM_DVBS, DVB_SYSTEM_DVB_S },
    { VWSS_SP_REF_DEVICES_NW_MODULATION_SYSTEM_DVBS2, DVB_SYSTEM_DVB_S2 }
};

static VWSS_SP_REF_DEVICE_SETTINGS_KEY_VALUE_MAP f_ref_roll_off_factor_map[] = {
    { VWSS_SP_REF_DEVICES_NW_ROLLOFF_FACTOR_35, DVB_ROLL_OFF_0_35 },
    { VWSS_SP_REF_DEVICES_NW_ROLLOFF_FACTOR_25, DVB_ROLL_OFF_0_25 },
    { VWSS_SP_REF_DEVICES_NW_ROLLOFF_FACTOR_20, DVB_ROLL_OFF_0_20 },
    { VWSS_SP_REF_DEVICES_NW_ROLLOFF_FACTOR_AUTO, DVB_ROLL_OFF_AUTO }
};

static VWSS_SP_REF_DEVICE_SETTINGS_KEY_VALUE_MAP f_ref_west_east_flag_map[] = {
    { LNB_WEST_DIRECTION_STR, SATELLITE_WEST },
    { LNB_EAST_DIRECTION_STR, SATELLITE_EAST }
};

static VWSS_SP_REF_DEVICE_SETTINGS_KEY_VALUE_MAP f_ref_polarisation_map[] = {
    { POLARISATION_HORIZONTAL_STR, DVB_POLARISATION_H },
    { POLARISATION_VERTICAL_STR, DVB_POLARISATION_V },
    { POLARISATION_LHCP_STR, DVB_POLARISATION_CL },
    { POLARISATION_RHCP_STR, DVB_POLARISATION_CR }
};
static VWSS_SP_REF_DEVICE_SETTINGS_KEY_VALUE_MAP f_ref_fec_inner_rate_map[] = {
    { FEC_1_2_STR, DVB_FEC_INNER_1_2 },
    { FEC_2_3_STR, DVB_FEC_INNER_2_3 },
    { FEC_3_4_STR, DVB_FEC_INNER_3_4 },
    { FEC_5_6_STR, DVB_FEC_INNER_5_6 },
    { FEC_7_8_STR, DVB_FEC_INNER_7_8 },
    { FEC_1_3_STR, DVB_FEC_INNER_1_3 },
    { FEC_1_4_STR, DVB_FEC_INNER_1_4 },
    { FEC_2_4_STR, DVB_FEC_INNER_2_4 },
    { FEC_2_5_STR, DVB_FEC_INNER_2_5 },
    { FEC_3_5_STR, DVB_FEC_INNER_3_5 },
    { FEC_4_5_STR, DVB_FEC_INNER_4_5 },
    { FEC_8_9_STR, DVB_FEC_INNER_8_9 },
    { FEC_9_10_STR, DVB_FEC_INNER_9_10 },
    { FEC_NONE_STR, DVB_FEC_INNER_NONE },
    { FEC_AUTO_STR, DVB_FEC_INNER_AUTO }
};

#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
static VWSS_SP_REF_DEVICE_SETTINGS_KEY_VALUE_MAP f_ref_wifi_connection_type_map[] = {
    { WIFI_CONNECTION_TYPE_MANUAL_STR, WIFI_CONNECTION_TYPE_MANUAL },
    { WIFI_CONNECTION_TYPE_NETWORK_STR, WIFI_CONNECTION_TYPE_NETWORK },
    { WIFI_CONNECTION_TYPE_WPS_PIN_BASED_STR, WIFI_CONNECTION_TYPE_WPS_PIN_BASED },
    { WIFI_CONNECTION_TYPE_WPS_PUSH_BUTTON_STR, WIFI_CONNECTION_TYPE_WPS_PUSH_BUTTON }
};

static VWSS_SP_REF_DEVICE_SETTINGS_KEY_VALUE_MAP f_ref_wifi_encryption_type_map[] = {
    { WIFI_ENCRYPTION_NONE_STR, WIFI_ENCRYPTION_NONE },
    { WIFI_ENCRYPTION_WEP64_STR, WIFI_ENCRYPTION_WEP64 },
    { WIFI_ENCRYPTION_WEP128_STR, WIFI_ENCRYPTION_WEP128 },
    { WIFI_ENCRYPTION_WPA_STR, WIFI_ENCRYPTION_WPA },
    { WIFI_ENCRYPTION_WPA2_STR, WIFI_ENCRYPTION_WPA2 }
};

#endif

static VWSS_SP_REF_DEVICE_SETTINGS_KEY_VALUE_MAP f_ref_device_mode_map[] = {
    { VWSS_SP_REF_DEVICES_SETTINGS_LIVE_MODE, VWSS_SP_REF_DEVICES_SETTINGS_DISABLE_PVR },
    { VWSS_SP_REF_DEVICES_SETTINGS_PVR_MODE, VWSS_SP_REF_DEVICES_SETTINGS_ENABLE_PVR }
};

static VWSS_SP_REF_DEVICE_SETTINGS_KEY_VALUE_MAP f_ref_front_end_map[] = {
    { TUNER_TYPE_NONE_STR, INVALID_FRONTEND },
    { TUNER_TYPE_SATELLITE_STR, SATELLITE_FRONTEND },
    { TUNER_TYPE_CABLE_STR, CABLE_FRONTEND },
    { TUNER_TYPE_TERRESTRIAL_STR, TERRESTRIAL_FRONTEND }
};

static VWSS_SP_REF_DEVICE_SETTINGS_KEY_VALUE_MAP f_ref_device_fp_type_map[] = {
    { VWSS_SP_REF_DEVICES_FP_DISPLAY_TYPE_LED_SEG_STR, LED_FRONT_PANEL},
    { VWSS_SP_REF_DEVICES_FP_DISPLAY_TYPE_VFD_STR, VFD_FRONT_PANEL},
    { VWSS_SP_REF_DEVICES_FP_DISPLAY_TYPE_LED_STR, LED_FRONT_PANEL}
};

static VWSS_SP_REF_DEVICE_SETTINGS_KEY_VALUE_MAP f_ref_device_fp_display_type[] = {
    { VWSS_SP_REF_DEVICES_FP_DISPLAY_MODE_CURRENTTIME_STR, FP_STATE_CURRENT_TIME },
    { VWSS_SP_REF_DEVICES_FP_DISPLAY_MODE_ALPHANUMERIC_STR, FP_STATE_ALPHANUMERIC },
    { VWSS_SP_REF_DEVICES_FP_DISPLAY_MODE_BLANK_STR, FP_STATE_BLANK },
    { VWSS_SP_REF_DEVICES_FP_DISPLAY_MODE_PULSE_STR, FP_STATE_PULSE },
    { VWSS_SP_REF_DEVICES_FP_DISPLAY_MODE_BLINK_STR, FP_STATE_BLINK }
};

static VWSS_SP_REF_DEVICE_SETTINGS_KEY_VALUE_MAP f_ref_device_fp_time_format[] = {
    { VWSS_SP_REF_DEVICES_FP_DISPLAY_TIME_FORMAT_12_STR, HOURS_FORMAT_12},
    { VWSS_SP_REF_DEVICES_FP_DISPLAY_TIME_FORMAT_24_STR, HOURS_FORMAT_24}
};

static VWSS_SP_REF_DEVICE_SETTINGS_KEY_VALUE_MAP f_ref_device_fp_alignment[] = {
    { VWSS_SP_REF_DEVICES_FP_ALIGNMENMT_LEFT_STR, ALIGN_LEFT},
    { VWSS_SP_REF_DEVICES_FP_ALIGNMENMT_CENTRE_STR, ALIGN_CENTRE},
    { VWSS_SP_REF_DEVICES_FP_ALIGNMENMT_RIGHT_STR, ALIGN_RIGHT}
};

#ifdef FEATURE_WIFI_AP_SUPPORT
static VWSS_SP_REF_DEVICE_SETTINGS_KEY_VALUE_MAP f_ref_wifi_gw_accespoint_freq[] = {
    { WIFI_FREQ_BAND_2_4GHZ, 1},
    { WIFI_FREQ_BAND_5GHZ, 2}
};
#endif

#ifdef FEATURE_HMC_NWMGR_SUPPORTED
static VWSS_SP_REF_DEVICE_SETTINGS_KEY_VALUE_MAP f_ref_return_path[] = {
    { REF_DEVICES_SETTINGS_ETHERNET, 0},
    { REF_DEVICES_SETTINGS_WIFI, 1}
};
#endif
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
static VWSS_SP_REF_DEVICE_SETTINGS_KEY_VALUE_MAP f_ref_dhcp_server_state[] = {
    { JSON_REF_DHCP_STATE_OFF, 1},
    { JSON_REF_DHCP_STATE_ON, 2}
};
#endif

static VWSS_SP_REF_DEVICE_SETTINGS_KEY_VALUE_MAP f_ref_address_type_map[] = {
    { JSON_REF_DEVICE_HOST_NAME_STR, REF_DEVICES_ADDRESS_TYPE_HOST_NAME },
    { JSON_REF_DEVICE_IP_ADDRESS_TYPE_STR, REF_DEVICES_ADDRESS_TYPE_IP_ADDRESS }
};

static VWSS_SP_REF_DEVICE_SETTINGS_KEY_VALUE_MAP f_ref_ip_address_type_map[] = {
    { JSON_REF_IPV4_STRING, REF_DEVICES_ADDRESS_TYPE_IP_ADDRESS_IPV4 },
    { JSON_REF_IPV6_STRING, REF_DEVICES_ADDRESS_TYPE_IP_ADDRESS_IPV6 }
};

static VWSS_SP_REF_DEVICE_SETTINGS_KEY_VALUE_MAP f_ref_deployment_mode_map[] = {
    {DEPLOYMENT_MODE_DTH_STR,           REF_DEVICES_DEPLOYMENT_MODE_DTH},
    {DEPLOYMENT_MODE_IPMDU_STR,         REF_DEVICES_DEPLOYMENT_MODE_IPMDU},
    {DEPLOYMENT_MODE_IPTVUNICAST_STR,   REF_DEVICES_DEPLOYMENT_MODE_IPTV_UNICAST},
    {DEPLOYMENT_MODE_IPTVMULTICAST_STR, REF_DEVICES_DEPLOYMENT_MODE_IPTV_MULTICAST}
};

static VWSS_SP_REF_DEVICE_SETTINGS_KEY_VALUE_MAP f_ref_dcss_lnb_reprogram_action_map[] = {
    {JSON_REF_DEVICES_LNB_SETTINGS_DCSS_REPROGRAM_ACTION_START_STR, REF_DEVICES_LNB_SETTINGS_DCSS_REPROGRAM_ACTION_START},
    {JSON_REF_DEVICES_LNB_SETTINGS_DCSS_REPROGRAM_ACTION_STOP_STR, REF_DEVICES_LNB_SETTINGS_DCSS_REPROGRAM_ACTION_STOP}
};

static VWSS_SP_REF_DEVICE_SETTINGS_KEY_VALUE_MAP f_ref_broadcast_network_scan_action_map[] = {
    {JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_ACTION_START_STR,   REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_ACTION_START},
    {JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_ACTION_STOP_STR,    REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_ACTION_STOP}
};

static VWSS_SP_REF_DEVICE_SETTINGS_KEY_VALUE_MAP f_ref_broadcast_network_scan_search_type_map[] = {
    {JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_SEARCH_TYPE_HOME_STR,       REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_SEARCH_TYPE_HOME},
    {JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_SEARCH_TYPE_SERVICE_STR,    REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_SEARCH_TYPE_OTHER}
};

static VWSS_SP_REF_DEVICE_SETTINGS_KEY_VALUE_MAP f_ref_broadcast_network_scan_type_map[] = {
    {JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_TYPE_AUTO_STR,      REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_TYPE_AUTO},
    {JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_TYPE_SINGLE_STR,    REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_TYPE_SINGLE}
};

static VWSS_SP_REF_DEVICE_SETTINGS_KEY_VALUE_MAP f_ref_broadcast_network_scan_source_map[] = {
    {JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_SOURCE_NIT_STR, REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_SOURCE_NIT},
    {JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_SOURCE_APP_STR, REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_SOURCE_APP}
};

static VWSS_SP_REF_DEVICE_SETTINGS_KEY_VALUE_MAP f_ref_broadcast_network_scan_mode_map[] = {
    {JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_MODE_FTA_STR,   REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_MODE_FTA},
    {JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_MODE_CAS_STR,   REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_MODE_CAS},
    {JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_MODE_ALL_STR,   REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_MODE_ALL}
};

static VWSS_SP_REF_DEVICE_SETTINGS_KEY_VALUE_MAP f_ref_broadcast_network_store_action_map[] = {
    {JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_STORE_ACTION_ADD_STR,          REF_DEVICES_SETTINGS_BROADCAST_NETWORK_STORE_ACTION_ADD},
    {JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_STORE_ACTION_ADD_ALL_STR,      REF_DEVICES_SETTINGS_BROADCAST_NETWORK_STORE_ACTION_ADD_ALL},
    {JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_STORE_ACTION_DELETE_STR,       REF_DEVICES_SETTINGS_BROADCAST_NETWORK_STORE_ACTION_DELETE},
    {JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_STORE_ACTION_DELETE_ALL_STR,   REF_DEVICES_SETTINGS_BROADCAST_NETWORK_STORE_ACTION_DELETE_ALL}
};
static VWSS_SP_REF_DEVICE_SETTINGS_KEY_VALUE_MAP f_ref_rf_connection_lnb_type_map[] = {
    {RF_LNB_TYPE_UNIVERSAL_STR, UNIVERSAL},
    {RF_LNB_TYPE_SATCR_DEVICE_1_STR, SATCR_DEVICE_1},
    {RF_LNB_TYPE_SATCR_DEVICE_2_STR, SATCR_DEVICE_2},
    {RF_LNB_TYPE_DISEQC_STR, DISEQC, DISEQC},
    {RF_LNB_TYPE_SUPER_LNB_DEVICE_STR, SUPER_LNB_DEVICE},
    {RF_LNB_TYPE_SUPER_SATCR_DEVICE_STR, SUPER_SATCR_EN50607},
    {RF_LNB_TYPE_NOT_CONNECTED_STR, NOTCONNECTED}
};

static VWSS_SP_REF_DEVICE_SETTINGS_KEY_VALUE_MAP f_ref_lnb_mode_map[] = {
    {LNB_MODE_UNIVERSAL_STR, UNIVERSAL},
    {LNB_MODE_SATCR_DEVICE_1_STR, SATCR_DEVICE_1},
    {LNB_MODE_SATCR_DEVICE_2_STR, SATCR_DEVICE_2},
    {LNB_MODE_DISEQC_STR, DISEQC},
    {LNB_MODE_SUPER_LNB_DEVICE_STR, SUPER_LNB_DEVICE},
    {LNB_MODE_SUPER_SATCR_DEVICE_STR, SUPER_SATCR_EN50607}
};

static SYSTEM_STATUS ParseTransportStreamType(SP_REF_DEVICES_CONTEXT *ctx,UBYTE *src_str)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INVALID_PARAMETER;
    USHORT json_parse_idx = 0;
    USHORT json_parse_max = 0;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();
    //Map the string in to a int value and assign it to the ctx
    json_parse_max = NELEMENTS(f_ref_transport_stream_type_map);

    /* Fill transport stream type */
    for (json_parse_idx = 0;
        json_parse_idx < json_parse_max;
        json_parse_idx++)
    {
        if (ERR_IS_OK(strcmp_s((const char *)src_str,
            VWS_TEMP_STRING_LENGTH_32B,
            (const char *)f_ref_transport_stream_type_map[json_parse_idx].key,
            &str_operation_ret_status)) && (!str_operation_ret_status))
        {
            ctx->payload_params.settings_params.transport_stream.ts_delivery_descriptor.tag =
                f_ref_transport_stream_type_map[json_parse_idx].value;
            status = VWSS_API_STATUS_OK;
        }
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseTransportStreamModulationType(SP_REF_DEVICES_CONTEXT *ctx, UBYTE *src_str)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INVALID_PARAMETER;
    USHORT json_parse_idx = 0;
    USHORT json_parse_max = 0;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();
    //Map the string in to a int value and assign it to the ctx
    json_parse_max = NELEMENTS(f_ref_modulation_type_map);

    /* Fill modulation type */
    for (json_parse_idx = 0;
        json_parse_idx < json_parse_max;
        json_parse_idx++)
    {
        if (ERR_IS_OK(strcmp_s((const char *)src_str,
            VWS_TEMP_STRING_LENGTH_32B,
            (const char *)f_ref_modulation_type_map[json_parse_idx].key,
            &str_operation_ret_status)) && (!str_operation_ret_status))
        {
            ctx->payload_params.settings_params.transport_stream.ts_delivery_descriptor.network.satellite.modulation =
                f_ref_modulation_type_map[json_parse_idx].value;
            status = VWSS_API_STATUS_OK;
            break;
        }
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}


static SYSTEM_STATUS ParseTransportStreamModulationSystem(SP_REF_DEVICES_CONTEXT *ctx, UBYTE *src_str)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INVALID_PARAMETER;
    USHORT json_parse_idx = 0;
    USHORT json_parse_max = 0;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();
    //Map the string in to a int value and assign it to the ctx
    json_parse_max = NELEMENTS(f_ref_modulation_system_map);

    /* Fill modulation system */
    for (json_parse_idx = 0;
        json_parse_idx < json_parse_max;
        json_parse_idx++)
    {
        if (ERR_IS_OK(strcmp_s((const char *)src_str,
            VWS_TEMP_STRING_LENGTH_32B,
            (const char *)f_ref_modulation_system_map[json_parse_idx].key,
            &str_operation_ret_status)) && (!str_operation_ret_status))
        {
            ctx->payload_params.settings_params.transport_stream.ts_delivery_descriptor.network.satellite.modulation |=
                (f_ref_modulation_system_map[json_parse_idx].value << 2);
            status = VWSS_API_STATUS_OK;
            break;
        }
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}


static SYSTEM_STATUS ParseTransportStreamFrequency(SP_REF_DEVICES_CONTEXT *ctx, UBYTE *src_str)
{
    SYSTEM_STATUS parse_status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();
    ctx->payload_params.settings_params.transport_stream.ts_delivery_descriptor.network.satellite.frequency= *(ULONG*)src_str;

    VWSS_LOG_FN_EXIT(parse_status);
    return parse_status;

}

static SYSTEM_STATUS ParseTransportStreamSymbolRate(SP_REF_DEVICES_CONTEXT *ctx, UBYTE *src_str)
{
    SYSTEM_STATUS parse_status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();
    ctx->payload_params.settings_params.transport_stream.ts_delivery_descriptor.network.satellite.symbol_rate = *(ULONG*)src_str;

    VWSS_LOG_FN_EXIT(parse_status);
    return parse_status;
}
static SYSTEM_STATUS ParseTransportStreamPolarisation(SP_REF_DEVICES_CONTEXT *ctx, UBYTE *src_str)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INVALID_PARAMETER;
    USHORT json_parse_idx = 0;
    USHORT json_parse_max = 0;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();
    //Map the string in to a int value and assign it to the ctx
    json_parse_max = NELEMENTS(f_ref_polarisation_map);

    /* Fill polarisation */
    for (json_parse_idx = 0;
        json_parse_idx < json_parse_max;
        json_parse_idx++)
    {
        if (ERR_IS_OK(strcmp_s((const char *)src_str,
            VWS_TEMP_STRING_LENGTH_32B,
            (const char *)f_ref_polarisation_map[json_parse_idx].key,
            &str_operation_ret_status)) && (!str_operation_ret_status))
        {
            ctx->payload_params.settings_params.transport_stream.ts_delivery_descriptor.network.satellite.polarisation =
                f_ref_polarisation_map[json_parse_idx].value;
            status = VWSS_API_STATUS_OK;
            break;
        }
    }
    VWSS_LOG_FN_EXIT(status);
    return status;

}
static SYSTEM_STATUS ParseTransportStreamEastWestFlag(SP_REF_DEVICES_CONTEXT *ctx, UBYTE *src_str)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INVALID_PARAMETER;
    USHORT json_parse_idx = 0;
    USHORT json_parse_max = 0;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();
    //Map the string in to a int value and assign it to the ctx
    json_parse_max = NELEMENTS(f_ref_west_east_flag_map);

    /* Fill east west flag */
    for (json_parse_idx = 0;
        json_parse_idx < json_parse_max;
        json_parse_idx++)
    {
        if (ERR_IS_OK(strcmp_s((const char *)src_str,
            VWS_TEMP_STRING_LENGTH_32B,
            (const char *)f_ref_west_east_flag_map[json_parse_idx].key,
            &str_operation_ret_status)) && (!str_operation_ret_status))
        {
            ctx->payload_params.settings_params.transport_stream.ts_delivery_descriptor.network.satellite.west_east_flag =
                 f_ref_west_east_flag_map[json_parse_idx].value;
            status = VWSS_API_STATUS_OK;
            break;
        }
    }
    VWSS_LOG_FN_EXIT(status);
    return status;

 }
/*
static SYSTEM_STATUS ParseTransportStreamName(SP_REF_DEVICES_CONTEXT *ctx, UBYTE *src_str)
{
    SYSTEM_STATUS parse_status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();
    parse_status = (ERR_IS_NOTOK(strcpy_s(
                   (char *)ctx->payload_params.settings_params.transport_stream.ts_name,
                   VWS_TEMP_STRING_LENGTH_32B,
                   (char *)src_str)))?VWSS_API_STATUS_INTERNAL_SERVER_ERROR : VWSS_API_STATUS_OK;
    VWSS_LOG_FN_EXIT(parse_status);
    return parse_status;
}
*/
static SYSTEM_STATUS ParseTransportStreamOrbitalPosition(SP_REF_DEVICES_CONTEXT *ctx, UBYTE *src_str)
{
    SYSTEM_STATUS parse_status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();
    ctx->payload_params.settings_params.transport_stream.ts_delivery_descriptor.network.satellite.orbital_position = *(USHORT*) src_str;

    VWSS_LOG_FN_EXIT(parse_status);
    return parse_status;
}

static SYSTEM_STATUS ParseTransportStreamRollofFactor(SP_REF_DEVICES_CONTEXT *ctx, UBYTE *src_str)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INVALID_PARAMETER;
    USHORT json_parse_idx = 0;
    USHORT json_parse_max = 0;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();
    //Map the string in to a int value and assign it to the ctx
    json_parse_max = NELEMENTS(f_ref_roll_off_factor_map);

    /* Fill roll off factor */
    for (json_parse_idx = 0;
        json_parse_idx < json_parse_max;
        json_parse_idx++)
    {
        if (ERR_IS_OK(strcmp_s((const char *)src_str,
            VWS_TEMP_STRING_LENGTH_32B,
            (const char *)f_ref_roll_off_factor_map[json_parse_idx].key,
            &str_operation_ret_status)) && (!str_operation_ret_status))
        {
            ctx->payload_params.settings_params.transport_stream.ts_delivery_descriptor.network.satellite.modulation |=
                (f_ref_roll_off_factor_map[json_parse_idx].value << 3);
            status = VWSS_API_STATUS_OK;
            break;
        }
    }
    VWSS_LOG_FN_EXIT(status);
    return status;

}

static SYSTEM_STATUS ParseTransportStreamFecInnerRate(SP_REF_DEVICES_CONTEXT *ctx, UBYTE *src_str)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INVALID_PARAMETER;
    USHORT json_parse_idx = 0;
    USHORT json_parse_max = 0;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();
    //Map the string in to a int value and assign it to the ctx
    json_parse_max = NELEMENTS(f_ref_fec_inner_rate_map);

    /* Fill FEC inner rate */
    for (json_parse_idx = 0;
        json_parse_idx < json_parse_max;
        json_parse_idx++)
    {
        if (ERR_IS_OK(strcmp_s((const char *)src_str,
            VWS_TEMP_STRING_LENGTH_32B,
            (const char *)f_ref_fec_inner_rate_map[json_parse_idx].key,
            &str_operation_ret_status)) && (!str_operation_ret_status))
        {
            ctx->payload_params.settings_params.transport_stream.ts_delivery_descriptor.network.satellite.FEC_inner=
                 f_ref_fec_inner_rate_map[json_parse_idx].value;
            status = VWSS_API_STATUS_OK;
            break;
        }
    }
    VWSS_LOG_FN_EXIT(status);
    return status;

}

static SYSTEM_STATUS ParseTunerLockEntryPointPayload(SYSTEMUTIL_JSON_Item root,
                                    SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    char src_str[VWS_TEMP_STRING_LENGTH_32B] = {0};

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetStringValueFromJSON(root,
                        JSON_REF_DEVICE_TS_TYPE, src_str, VWS_TEMP_STRING_LENGTH_32B)))
    {
        VWSS_LOG_ERROR(("Failed for key value :[%s] status :[0x%x]", JSON_REF_DEVICE_TS_TYPE,status));
    }
    else if (!SYSTEM_STATUS_IS_OK(status =ParseTransportStreamType(ctx, (UBYTE *)src_str)))
    {
        VWSS_LOG_ERROR(("Failed to Map transport stream type [%s] status :[0x%x]", src_str, status));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = ParseAndGetTsDeliveryParameters(ctx, root)))
    {
        VWSS_LOG_ERROR(("Parsing Ts Delivery Parameters Failed"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseEntryPointPayload(SYSTEMUTIL_JSON_Item root,
                                    SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    char src_str[VWS_TEMP_STRING_LENGTH_32B] = {0};

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetStringValueFromJSON(root,
                        JSON_REF_DEVICE_TS_TYPE, src_str, VWS_TEMP_STRING_LENGTH_32B)))
    {
        VWSS_LOG_ERROR(("Failed for key value :[%s] status :[0x%x]", JSON_REF_DEVICE_TS_TYPE,status));
    }
    else if (!SYSTEM_STATUS_IS_OK(status =ParseTransportStreamType(ctx, (UBYTE *)src_str)))
    {
        VWSS_LOG_ERROR(("Failed to Map transport stream type [%s] status :[0x%x]", src_str, status));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = GetEntryPointDetails(ctx)))
    {
        VWSS_LOG_ERROR(("Failed to get entry point details failed status :[0x%x]", status));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = ParseEntryPointFlags(ctx, root)))
    {
        VWSS_LOG_ERROR(("Failed to get EntryPoint Flags :[%s] status :[0x%x]",
            JSON_REF_DEVICE_ENTRY_POINT_FLAGS, status));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = ParseAndGetTsDeliveryParameters(ctx, root)))
    {
        VWSS_LOG_ERROR(("Parsing Ts Delivery Parameters Failed"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetEntryPointDetails(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    ULONG front_end_type = 0;
    USHORT entry_point_idx = 0;

    VWSS_LOG_FN_ENTRY();

    entry_point_idx = GET_ENTRY_POINT_INDEX(
        ctx->payload_params.settings_params.entry_point_id);

    front_end_type = TRANSPORTSTREAM_GetFrontEndTypeFromEntryPointType(
        ctx->payload_params.settings_params.transport_stream.ts_delivery_descriptor.tag);

    if (TRUE != VWSS_SP_Ref_Devices_CheckFrontEndType(front_end_type))
    {
        VWSS_LOG_ERROR(("Not supported front end type"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
   else if (OK != ENGAPIStorageGetTransportStream(entry_point_idx,
        &(ctx->payload_params.settings_params.transport_stream), front_end_type))
    {
        VWSS_LOG_ERROR(("Get TS from Index failed"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseEntryPointFlags(SP_REF_DEVICES_CONTEXT *ctx,
    SYSTEMUTIL_JSON_Item root)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    SYSTEMUTIL_JSON_Item ep_flags = NULL;
    SYSTEMUTIL_JSON_Item ep_flag_array_item = NULL;
    UBYTE array_index = 0;

    VWSS_LOG_FN_ENTRY();

    if (!(ep_flags = (SYSTEMUTIL_JSON_Item)VWS_alloc(sizeof(SYSTEMUTIL_JSON_Item))))
    {
        VWSS_LOG_ERROR(("VWS_calloc failed for ep_flags Item"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetItemValueFromJSON(
            root, JSON_REF_DEVICE_ENTRY_POINT_FLAGS,
            (void *)ep_flags)))
    {
        VWSS_LOG_ERROR(("PARAM \"broadcastEntryPointFlag\" is not passed"));
        status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
    }
    else if (0 >= SYSTEMUTIL_JSON_Array_GetSize(*(SYSTEMUTIL_JSON_Item *)ep_flags))
    {
        VWSS_LOG_ERROR(("Array size <= 0"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else if (!(ep_flag_array_item = SYSTEMUTIL_JSON_Array_GetItem(
        *(SYSTEMUTIL_JSON_Item *)ep_flags, array_index)))
    {
        VWSS_LOG_ERROR(("Get Array Item Failed "));
        status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetBooleanValueFromJSON(
        ep_flag_array_item, JSON_REF_DEVICE_ENTRY_POINT_IS_DEFAULT,
        &(ctx->payload_params.settings_params.is_default_entry_point))))
    {
        VWSS_LOG_ERROR(("PARAM \"defaultEntryPoint\" is not passed"));
        status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
    }

    if (ep_flags)
    {
        VWS_free(ep_flags);
        ep_flags = NULL;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseAndGetTsDeliveryParameters(SP_REF_DEVICES_CONTEXT *ctx,
                                                    SYSTEMUTIL_JSON_Item root)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    VWSS_LOG_FN_ENTRY();

    switch (ctx->payload_params.settings_params.transport_stream.ts_delivery_descriptor.tag)
    {
        case SATELLITE_DELIVERY_TAG:
        case SC_SATELLITE_DELIVERY_TAG:
            if (!SYSTEM_STATUS_IS_OK(status = ParseAndGetSatTsDeliveryParameters(ctx, root)))
            {
                VWSS_LOG_ERROR(("Parsing Satellite Delivery Parameters failed"));
            }
            break;

        case IP_DELIVERY_TAG:
            if (!SYSTEM_STATUS_IS_OK(status = ParseAndGetIpDeliveryParameters(ctx,root)))
            {
                VWSS_LOG_ERROR(("Parsing IP Delivery Parameters failed"));
            }
            break;

        case CABLE_DELIVERY_TAG:
        case SC_CABLE_DELIVERY_TAG:
        case TERRESTRIAL_DELIVERY_TAG:
        case T2_TERRESTRIAL_DELIVERY_TAG:
        case ISDBTb_DELIVERY_TAG:
        case ATSC_TERRESTRIAL_DELIVERY_TAG:
        default:
            /* TODO: Need to be implemented for cable, terrestrial & IP delivery tags */
            VWSS_LOG_INFO(("Invalid Delivery Descriptor Tag"));
            break;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseIpMulticastPortNumber(SP_REF_DEVICES_CONTEXT *ctx, UBYTE *src_str)
{
    SYSTEM_STATUS parse_status = VWSS_API_STATUS_OK;
    VWSS_LOG_FN_ENTRY();

    ctx->payload_params.settings_params.transport_stream.ts_delivery_descriptor.network.ip.port = *(USHORT*)src_str;

    VWSS_LOG_FN_EXIT(parse_status);
    return parse_status;

}

static SYSTEM_STATUS ParseIpMulticastStreamType(SP_REF_DEVICES_CONTEXT *ctx, UBYTE *src_str)
{
    SYSTEM_STATUS parse_status = VWSS_API_STATUS_OK;
    VWSS_LOG_FN_ENTRY();

    ctx->payload_params.settings_params.transport_stream.ts_delivery_descriptor.network.ip.stream_type = *src_str;

    VWSS_LOG_FN_EXIT(parse_status);
    return parse_status;

}

static SYSTEM_STATUS ParseIpMulticastIpAddressType(SP_REF_DEVICES_CONTEXT *ctx, UBYTE *src_str)
{
    SYSTEM_STATUS parse_status = VWSS_API_STATUS_ERROR;
    USHORT json_parse_idx = 0;
    USHORT json_parse_max = 0;
    int str_operation_ret_status = EOK;
    VWSS_LOG_FN_ENTRY();

    /*Map the string in to a int value and assign it to the ctx*/
    json_parse_max = NELEMENTS(f_ref_ip_address_type_map);
    for (json_parse_idx = 0;
        json_parse_idx < json_parse_max;
        json_parse_idx++)
    {
        if (ERR_IS_OK(strcmp_s((const char *)src_str,
            VWS_TEMP_STRING_LENGTH_32B,
            (const char *)f_ref_ip_address_type_map[json_parse_idx].key,
            &str_operation_ret_status)) && (!str_operation_ret_status))
        {
            ctx->payload_params.settings_params.transport_stream.ts_delivery_descriptor.network.ip.address.ip_address.type =
                 f_ref_ip_address_type_map[json_parse_idx].value;
            parse_status = VWSS_API_STATUS_OK;
            break;
        }
    }
    VWSS_LOG_FN_EXIT(parse_status);
    return parse_status;

}

static SYSTEM_STATUS ParseIpMulticastAddress(SP_REF_DEVICES_CONTEXT *ctx, UBYTE *src_str)
{
    SYSTEM_STATUS parse_status = VWSS_API_STATUS_ERROR;
    char* pAddr = NULL;
    unsigned long value =0;
    VWSS_LOG_FN_ENTRY();

    if(ctx->payload_params.settings_params.transport_stream.ts_delivery_descriptor.network.ip.address.ip_address.type == REF_DEVICES_ADDRESS_TYPE_IP_ADDRESS_IPV4)
        {
             pAddr = (UBYTE*)src_str;
             value = inet_addr(pAddr);
             ctx->payload_params.settings_params.transport_stream.ts_delivery_descriptor.network.ip.address.ip_address.address.IPv4_Address = value;
             parse_status = VWSS_API_STATUS_OK;
        }
    else if (ctx->payload_params.settings_params.transport_stream.ts_delivery_descriptor.network.ip.address.ip_address.type == REF_DEVICES_ADDRESS_TYPE_IP_ADDRESS_IPV6)
        {
            if( ERR_IS_NOTOK(strcpy_s((char *)ctx->payload_params.settings_params.transport_stream.ts_delivery_descriptor.network.ip.address.ip_address.address.IPv6_Address, IPV6_ADDRESS_LENGTH,
            (char *)src_str)))
            {
                parse_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            }
            parse_status = VWSS_API_STATUS_OK;
        }
    VWSS_LOG_FN_EXIT(parse_status);
    return parse_status;
}

static SYSTEM_STATUS ParseIpMulticastHostName(SP_REF_DEVICES_CONTEXT *ctx, UBYTE *src_str)
{
    SYSTEM_STATUS parse_status = VWSS_API_STATUS_OK;
    VWSS_LOG_FN_ENTRY();

    if (ERR_IS_NOTOK(strcpy_s((char *)ctx->payload_params.settings_params.transport_stream.ts_delivery_descriptor.network.ip.address.host_name, MAX_IP_DELIVERY_NAME_LENGTH,
        (char *)src_str)))
    {
        parse_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    VWSS_LOG_FN_EXIT(parse_status);
    return parse_status;
}

static SYSTEM_STATUS ParseIpMulticastAddressType(SP_REF_DEVICES_CONTEXT *ctx, UBYTE *src_str)
{
    SYSTEM_STATUS parse_status = VWSS_API_STATUS_ERROR;
    USHORT json_parse_idx = 0;
    USHORT json_parse_max = 0;
    int str_operation_ret_status = EOK;
    VWSS_LOG_FN_ENTRY();

    /*Map the string in to a int value and assign it to the ctx*/
    json_parse_max = NELEMENTS(f_ref_address_type_map);
    for (json_parse_idx = 0;
        json_parse_idx < json_parse_max;
        json_parse_idx++)
    {
        if (ERR_IS_OK(strcmp_s((const char *)src_str,
            VWS_TEMP_STRING_LENGTH_32B,
            (const char *)f_ref_address_type_map[json_parse_idx].key,
            &str_operation_ret_status)) && (!str_operation_ret_status))
        {
            ctx->payload_params.settings_params.transport_stream.ts_delivery_descriptor.network.ip.address_type =
           f_ref_address_type_map[json_parse_idx].value;
            parse_status = VWSS_API_STATUS_OK;
            break;
        }
    }
    VWSS_LOG_FN_EXIT(parse_status);
    return parse_status;
}

static SYSTEM_STATUS ParseAndGetIpDeliveryParameters(SP_REF_DEVICES_CONTEXT *ctx,
                                                                SYSTEMUTIL_JSON_Item root)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    char src_str[VWS_TEMP_STRING_LENGTH_32B] = {0};
    uint32_t json_parse_idx = 0;
    uint32_t json_parse_max = 0;
    SYSTEMUTIL_JSON_Item sub_root_ip = NULL;

    VWSS_LOG_FN_ENTRY();

      /*for sub structure in payload - ip stream*/
     if (!(sub_root_ip = SYSTEMUTIL_JSON_Object_GetItem(root, JSON_REF_DEVICE_IP_DELIVERY_PARAM_STR)))
     {
        VWSS_LOG_ERROR(("Failed for key value :[%s] status :[0x%x] to get sub root", JSON_REF_DEVICE_IP_DELIVERY_PARAM_STR, status));
         status = VWSS_API_STATUS_ERROR;
         return status;
     }
     json_parse_max = NELEMENTS(f_ref_parse_ip_multicast_payload);


    for (json_parse_idx = 0; json_parse_idx < json_parse_max; json_parse_idx++)
    {
        /* param provided as part of JSON payload */
        if (NULL == f_ref_parse_ip_multicast_payload[json_parse_idx].set_payload_values)
        {
            VWSS_LOG_ERROR(("Invalid Json param map function,status :[0x%x]", status));
            break;
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetItemValueFromJSON(sub_root_ip,
                        (const char *)f_ref_parse_ip_multicast_payload[json_parse_idx].key,
                                                             (void *)src_str)))
        {
            VWSS_LOG_ERROR(("Failed for key value :[%s] status :[0x%x]",
                f_ref_parse_ip_multicast_payload[json_parse_idx].key,status));
            break;
        }
       else if (!SYSTEM_STATUS_IS_OK(status =
            f_ref_parse_ip_multicast_payload[json_parse_idx].set_payload_values(
            ctx,(UBYTE *)src_str)))
        {
            VWSS_LOG_ERROR(("Failed to parse setting key:[%s] :[0x%x]",
                f_ref_parse_ip_multicast_payload[json_parse_idx].key, status));
            break;
        }
    }

    /* for sub structure address in  payload - ip stream */
    if (ctx->payload_params.settings_params.transport_stream.ts_delivery_descriptor.network.ip.address_type == REF_DEVICES_ADDRESS_TYPE_IP_ADDRESS)
        {
           if ((sub_root_ip = SYSTEMUTIL_JSON_Object_GetItem(root, JSON_REF_DEVICE_ITEM_IP_ADDRESSES)))
            {
                json_parse_max = NELEMENTS(f_ref_parse_ip_address_payload);
                for (json_parse_idx = 0; json_parse_idx < json_parse_max; json_parse_idx++)
                {
                    if (NULL == f_ref_parse_ip_address_payload[json_parse_idx].set_payload_values)
                    {
                        VWSS_LOG_ERROR(("Invalid Json param map function,status :[0x%x]", status));
                        break;
                    }
                    else if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetItemValueFromJSON(sub_root_ip,
                                    (const char *)f_ref_parse_ip_address_payload[json_parse_idx].key,
                                                                         (void *)src_str)))
                    {
                        VWSS_LOG_ERROR(("Failed for key value :[%s] status :[0x%x]",
                            f_ref_parse_ip_address_payload[json_parse_idx].key,status));
                        break;
                    }
                   else if (!SYSTEM_STATUS_IS_OK(status =
                        f_ref_parse_ip_address_payload[json_parse_idx].set_payload_values(
                        ctx,(UBYTE *)src_str)))
                    {
                        VWSS_LOG_ERROR(("Failed to parse setting key:[%s] :[0x%x]",
                            f_ref_parse_ip_address_payload[json_parse_idx].key, status));
                        break;
                    }
                }
            }
        }
    else if (ctx->payload_params.settings_params.transport_stream.ts_delivery_descriptor.network.ip.address_type == REF_DEVICES_ADDRESS_TYPE_HOST_NAME)
        {
            if ((sub_root_ip = SYSTEMUTIL_JSON_Object_GetItem(root, JSON_REF_DEVICE_HOST_NAME_STR)))
            {
                json_parse_max = NELEMENTS(f_ref_parse_ip_hostname_payload);

                for (json_parse_idx = 0; json_parse_idx < json_parse_max; json_parse_idx++)
                 {

                    if (NULL == f_ref_parse_ip_hostname_payload[json_parse_idx].set_payload_values)
                    {
                        VWSS_LOG_ERROR(("Invalid Json param map function,status :[0x%x]", status));
                        break;
                    }
                    else if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetItemValueFromJSON(sub_root_ip,
                                    (const char *)f_ref_parse_ip_hostname_payload[json_parse_idx].key,
                                                                         (void *)src_str)))
                    {
                        VWSS_LOG_ERROR(("Failed for key value :[%s] status :[0x%x]",
                            f_ref_parse_ip_hostname_payload[json_parse_idx].key,status));
                        break;
                    }
                   else if (!SYSTEM_STATUS_IS_OK(status =
                        f_ref_parse_ip_hostname_payload[json_parse_idx].set_payload_values(
                        ctx,(UBYTE *)src_str)))
                    {
                        VWSS_LOG_ERROR(("Failed to parse setting key:[%s] :[0x%x]",
                            f_ref_parse_ip_hostname_payload[json_parse_idx].key, status));
                        break;
                    }
                }
            }
        }
    VWSS_LOG_FN_EXIT(status);
    return status;
}




static SYSTEM_STATUS ParseAndGetSatTsDeliveryParameters(SP_REF_DEVICES_CONTEXT *ctx,
                                                                SYSTEMUTIL_JSON_Item root)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    char src_str[VWS_TEMP_STRING_LENGTH_32B] = {0};
    uint32_t json_parse_idx = 0;
    uint32_t json_parse_max = 0;
    SYSTEMUTIL_JSON_Item sub_root = NULL;

    VWSS_LOG_FN_ENTRY();

         /*for sub structure in payload - transport stream*/
    if (!(sub_root = SYSTEMUTIL_JSON_Object_GetItem(root, JSON_REF_DEVICE_TS)))
    {
        VWSS_LOG_ERROR(("Failed for key value :[%s] status :[0x%x] to get sub root", JSON_REF_DEVICE_TS, status));
        status = VWSS_API_STATUS_ERROR;
    }

    json_parse_max = NELEMENTS(f_ref_parse_tuner_lock_set_payload);
    for (json_parse_idx = 0; json_parse_idx < json_parse_max; json_parse_idx++)
    {
        /* param provided as part of JSON payload */
        if (NULL == f_ref_parse_tuner_lock_set_payload[json_parse_idx].set_payload_values)
        {
            VWSS_LOG_ERROR(("Invalid Json param map function,status :[0x%x]", status));
            break;
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetItemValueFromJSON(sub_root,
                        (const char *)f_ref_parse_tuner_lock_set_payload[json_parse_idx].key,
                                                             (void *)src_str)))
        {
            VWSS_LOG_ERROR(("Failed for key value :[%s] status :[0x%x]",
                f_ref_parse_tuner_lock_set_payload[json_parse_idx].key,status));
            break;
        }
       else if (!SYSTEM_STATUS_IS_OK(status =
            f_ref_parse_tuner_lock_set_payload[json_parse_idx].set_payload_values(
            ctx,(UBYTE *)src_str)))
        {
            VWSS_LOG_ERROR(("Failed to parse setting key:[%s] :[0x%x]",
                f_ref_parse_tuner_lock_set_payload[json_parse_idx].key, status));
            break;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}


static SYSTEM_STATUS ParseVideoResolution(
                             SP_REF_DEVICES_CONTEXT *ctx,
                             SP_REF_DEVICES_VIDEO_SETTINGS_PARAMS *video_settings,
                             char *key,
                             SYSTEMUTIL_JSON_Item json_array_item)
{
    SYSTEM_STATUS parse_status = VWSS_API_STATUS_OK;
    char src_str[VWS_TEMP_STRING_LENGTH_32B] = {0};

    VWSS_LOG_FN_ENTRY();
    do{
        if (!SYSTEM_STATUS_IS_OK(parse_status = VWSS_UTIL_GetStringValueFromJSON( json_array_item,
                    (char*)key, (void *)src_str,(size_t) VWS_TEMP_STRING_LENGTH_32B)))
        {
            parse_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            VWSS_LOG_ERROR(("Failed for key value :[%s] status :[0x%x]",
                        key, parse_status));
            break;
        }
        else
        {
            if(ERR_IS_NOTOK(strcpy_s((char *)video_settings->video_resolution,(rsize_t) VWS_TEMP_STRING_LENGTH_32B,(const char *) src_str)))
            {
                parse_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
            else
            {
                /* Setting property associated bit in the property list */
                ctx->payload_params.settings_params.commit_mask |= REF_DEVICES_SETTINGS_VIDEO_RESOLUTION_MASK;
            }
        }

        /* Check and ignore if optional video refresh rate is not passed */
        if (!SYSTEM_STATUS_IS_OK(parse_status = VWSS_UTIL_GetStringValueFromJSON( json_array_item,
                    (char*)REF_DEVICES_SETTINGS_VIDEO_REFRESH_RATE, (void *)src_str,(size_t) VWS_TEMP_STRING_LENGTH_32B)))
        {
            VWSS_LOG_INFO(("video refresh rate is not passed ,ignoring since it is not mandatory param:"));
            parse_status = VWSS_API_STATUS_OK;
        }
        else
        {
            if(ERR_IS_NOTOK(strcpy_s((char *)video_settings->video_refresh_rate, (rsize_t)VWS_TEMP_STRING_LENGTH_32B,(const char *)src_str)))
            {
                parse_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
            else
            {
                /* Setting property associated bit in the property list */
                ctx->payload_params.settings_params.commit_mask |= REF_DEVICES_SETTINGS_VIDEO_REFRESH_RATE_MASK;
            }
        }
    }while(FALSE);
    VWSS_LOG_FN_EXIT(parse_status);
    return parse_status;
}

static SYSTEM_STATUS ParseVideoOutput(
                             SP_REF_DEVICES_CONTEXT *ctx,
                             SP_REF_DEVICES_VIDEO_SETTINGS_PARAMS *video_settings,
                             char *key,
                             SYSTEMUTIL_JSON_Item json_array_item)
{
    SYSTEM_STATUS parse_status = VWSS_API_STATUS_OK;
    char src_str[VWS_TEMP_STRING_LENGTH_32B] = {0};

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(parse_status = VWSS_UTIL_GetStringValueFromJSON( json_array_item,
                    (char*)key, (void *)src_str,(size_t) VWS_TEMP_STRING_LENGTH_32B)))
    {
        parse_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
        VWSS_LOG_ERROR(("Failed for key value :[%s] status :[0x%x]",
                        key, parse_status));
        return parse_status;
    }
    else
    {
        if(ERR_IS_NOTOK(strcpy_s((char *)video_settings->video_output,(rsize_t) VWS_TEMP_STRING_LENGTH_32B,(const char *)src_str)))
        {
            parse_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            return parse_status;
        }
        else
        {
            /* Setting property associated bit in the property list */
            ctx->payload_params.settings_params.commit_mask |= REF_DEVICES_SETTINGS_VIDEO_OUTPUT_MASK;
        }
    }

    VWSS_LOG_FN_EXIT(parse_status);
    return parse_status;
}

static SYSTEM_STATUS ParseVideoAspectRatio(
                            SP_REF_DEVICES_CONTEXT *ctx,
                            SP_REF_DEVICES_VIDEO_SETTINGS_PARAMS *video_settings,
                            char *key,
                            SYSTEMUTIL_JSON_Item json_array_item)
{
    SYSTEM_STATUS parse_status = VWSS_API_STATUS_OK;
    char src_str[VWS_TEMP_STRING_LENGTH_32B] = {0};

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(parse_status = VWSS_UTIL_GetStringValueFromJSON( json_array_item,
                    (char*)key, (void *)src_str,(size_t) VWS_TEMP_STRING_LENGTH_32B)))
    {
        parse_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
        VWSS_LOG_ERROR(("Failed for key value :[%s] status :[0x%x]",
                        key, parse_status));
        return parse_status;
    }
    else
    {
        if(ERR_IS_NOTOK(strcpy_s((char *)video_settings->video_aspect_ratio,(rsize_t) VWS_TEMP_STRING_LENGTH_32B, (const char *)src_str)))
        {
            parse_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            return parse_status;
        }
        else
        {
            /* Setting property associated bit in the property list */
            ctx->payload_params.settings_params.commit_mask |= REF_DEVICES_SETTINGS_VIDEO_ASPECT_RATIO_MASK;
        }
    }

    VWSS_LOG_FN_EXIT(parse_status);
    return parse_status;
}

static SYSTEM_STATUS ParseVideoTvFormat(
                            SP_REF_DEVICES_CONTEXT *ctx,
                            SP_REF_DEVICES_VIDEO_SETTINGS_PARAMS *video_settings,
                            char *key,
                            SYSTEMUTIL_JSON_Item json_array_item)

{
    SYSTEM_STATUS parse_status = VWSS_API_STATUS_OK;
    char src_str[VWS_TEMP_STRING_LENGTH_32B] = {0};

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(parse_status = VWSS_UTIL_GetStringValueFromJSON( json_array_item,
                    (char*)key, (void *)src_str,(size_t) VWS_TEMP_STRING_LENGTH_32B)))
    {
        parse_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
        VWSS_LOG_ERROR(("Failed for key value :[%s] status :[0x%x]",
                        key, parse_status));
        return parse_status;
    }
    else
    {
        if(ERR_IS_NOTOK(strcpy_s((char *)video_settings->video_tv_format,(rsize_t) VWS_TEMP_STRING_LENGTH_32B, (const char *)src_str)))
        {
            parse_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            return parse_status;
        }
        else
        {
            /* Setting property associated bit in the property list */
            ctx->payload_params.settings_params.commit_mask |= REF_DEVICES_SETTINGS_VIDEO_TV_FORMAT_MASK;
        }
    }

    VWSS_LOG_FN_EXIT(parse_status);
    return parse_status;
}

/* Enum Value Map, "LNBTYPE" enum defined in apitype.h      */
static VWSS_SP_REF_DEVICE_SETTINGS_KEY_VALUE_MAP f_ref_lnb_type_map[] = {
    { LNB_TYPE_UNIVERSAL_STR, LNB_TYPE_UNIVERSAL },
    { LNB_TYPE_NORTH_STR, LNB_TYPE_NORTH },
    { LNB_TYPE_SOUTH_STR, LNB_TYPE_SOUTH },
    { LNB_TYPE_VH_STR, LNB_TYPE_VH },
    { LNB_TYPE_C_BAND_STR, LNB_TYPE_C_BAND }
};

static VWSS_SP_REF_DEVICE_SETTINGS_KEY_VALUE_MAP f_ref_polarisation_mode_map[] = {
    { POLARISATION_VOLTAGE_STR, VOLTAGE_MODE },
    { POLARISATION_PULSE_STR, PULSE_MODE },
    { POLARISATION_CURRENT_STR, CURRENT_MODE },
    { NO_POLARISATION_CONTROL_STR, NO_POLARISATION_CONTROL }
};

static VWSS_SP_REF_DEVICE_SETTINGS_KEY_VALUE_MAP f_ref_diesqc_port_map[] = {
    { DISEQC_MODE_A_STR, DISEQC_MODE_A },
    { DISEQC_MODE_B_STR, DISEQC_MODE_B },
    { DISEQC_MODE_C_STR, DISEQC_MODE_C },
    { DISEQC_MODE_D_STR, DISEQC_MODE_D },
    { DISEQC_MODE_NONE_STR, DISEQC_MODE_NONE }
};

static VWSS_SP_REF_DEVICE_SETTINGS_KEY_VALUE_MAP f_ref_22khz_tone_map[] = {
    { LNB_22KHZ_TONE_ON_STR, LNB_22KHZ_TONE_ON },
    { LNB_22KHZ_TONE_OFF_STR, LNB_22KHZ_TONE_OFF },
    { LNB_22KHZ_TONE_INVALID_STR, LNB_22KHZ_TONE_INVALID }
};

SYSTEM_STATUS VWSS_SP_Ref_Devices_ProcessRequest(VWSS_SP_REQUEST_PARAMS *request_params)
{
    SP_REF_DEVICES_CONTEXT ctx = {request_params, {0}};
    ctx.status = VWSS_API_STATUS_ERROR;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    if (VALIDATE_IN_PARAMS(request_params))
    {
        VWSS_LOG_ERROR(("SP request_params is invalid"));
        return VWSS_API_STATUS_INVALID_PARAMETER;
    }

    VWSS_LOG_INFO(("PARAMS PathLength[%d] Path[%s]",
                    ctx.request_params->path_length, ctx.request_params->path));

    if (!SYSTEM_STATUS_IS_OK(ctx.status = InitialiseRefDevicesContext(&ctx)))
    {
        VWSS_LOG_ERROR(("InitialiseRefDevicesContext failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(ctx.status = ParsePath(&ctx)))
    {
        VWSS_LOG_ERROR(("Parsing failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(ctx.status = VerifyMethodSupport(ctx.ref_devices_req_type, ctx.request_params->method)))
    {
        VWSS_LOG_ERROR(("unsupported method [%s]",ctx.request_params->method));
    }
    else if (!SYSTEM_STATUS_IS_OK(ctx.status = ParsePayload(&ctx)))
    {
        VWSS_LOG_ERROR(("Prasing of json payload failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(ctx.status = ParseQuery(&ctx)))
    {
        VWSS_LOG_ERROR(("Parsing Query failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(ctx.status = VWSS_SP_Ref_Devices_ExecReqAndFrameJSONResp(&ctx)))
    {
        VWSS_LOG_ERROR(("VWSS_SP_REF_DEVICES_ExecReqAndFrameJSONResp failed"));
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
            ((ctx.ref_devices_req_type == REF_DEVICES_REQ_TYPE_PLAY_SESSION_KEEPALIVE)
             && ERR_IS_OK(strcmp_s((const char*)ctx.request_params->method, sizeof(ctx.request_params->method), HTTP_REQ_POST, &str_operation_ret_status))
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
    if(ctx.resp_ret_type != REF_DEVICES_RESPONSE_RETURN_TYPE_ASYNC)
    {
        if (!SYSTEM_STATUS_IS_OK(ctx.status = Terminate_Ref_Devices_Context(&ctx)))
        {
            VWSS_LOG_ERROR(("Terminate_Ref_Devices_Context failed"));
        }
    }
    VWSS_LOG_FN_EXIT(ctx.status);
    return ctx.status;
}

static SYSTEM_STATUS VerifyMethodSupport(REF_DEVICES_REQUEST_TYPE request_type, uint8_t *method)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_METHOD_NOT_ALLOWED;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    if(ERR_IS_OK(strcmp_s(HTTP_REQ_GET, sizeof(HTTP_REQ_GET), (const char*)method, &str_operation_ret_status))
        && (!str_operation_ret_status))
    {
        status = VWSS_API_STATUS_OK;

        if(REF_DEVICES_REQ_TYPE_SPECIFIC_DEVICE_INFO == request_type)
        {/*not yet implemented.*/
            status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
        }
        else if((REF_DEVICES_REQ_TYPE_PLAY_SESSIONS == request_type)
                || (REF_DEVICES_REQ_TYPE_CONTROL_KEY == request_type)
                || (REF_DEVICES_REQ_TYPE_PLAY_SESSION_KEEPALIVE == request_type)
#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
                || (REF_DEVICES_REQ_TYPE_SETTINGS_WIFI_CONNECT == request_type)
                || (REF_DEVICES_REQ_TYPE_SETTINGS_WIFI_WPS_REGISTRATION == request_type)
                || (REF_DEVICES_REQ_TYPE_SETTINGS_WIFI_OPERATING_STATUS == request_type)
                || (REF_DEVICES_REQ_TYPE_SETTINGS_ROAMING_STATUS == request_type)
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
                || (REF_DEVICES_REQ_TYPE_SETTINGS_NETWORK_WIFI_ACCESS_POINT == request_type)
#endif
                || (REF_DEVICES_REQ_TYPE_SETTINGS_WIFI_SCANNING == request_type)
#endif /* FEATURE_WIFI_USB_CLIENT_SUPPORT */
                || REF_DEVICES_REQ_TYPE_SETTINGS_DCSS_LNB == request_type
                || REF_DEVICES_REQ_TYPE_SETTINGS_USERBAND_UPDATE == request_type
                || REF_DEVICES_REQ_TYPE_SETTINGS_SATCR_DEVICES_UPDATE == request_type
                || REF_DEVICES_REQ_TYPE_SETTINGS_RF_PORTS_UPDATE == request_type
                || REF_DEVICES_REQ_TYPE_SETTINGS_DEVICEMODE == request_type
                || REF_DEVICES_REQ_TYPE_SETTINGS_SIGNAL_MONITOR_START == request_type
                || REF_DEVICES_REQ_TYPE_SETTINGS_SIGNAL_MONITOR_STOP == request_type
#ifdef FEATURE_BLUETOOTH
                || REF_DEVICES_REQ_TYPE_SETTINGS_BLUETOOTH_CONNECT == request_type
                || REF_DEVICES_REQ_TYPE_SETTINGS_BLUETOOTH_PAIR == request_type
#endif /* FEATURE_BLUETOOTH */
                )
        {
            status = VWSS_API_STATUS_METHOD_NOT_ALLOWED;
        }
    }
    else if(ERR_IS_OK(strcmp_s(HTTP_REQ_PUT, sizeof(HTTP_REQ_PUT), (const char*)method, &str_operation_ret_status))
        && (!str_operation_ret_status))
    {
        if(REF_DEVICES_REQ_TYPE_MAIN_PLAYOUT == request_type || REF_DEVICES_REQ_TYPE_MAIN_POSITION == request_type
           || REF_DEVICES_REQ_TYPE_MAIN_VOLUME == request_type || REF_DEVICES_REQ_TYPE_MAIN_SPEED == request_type
           || REF_DEVICES_REQ_TYPE_MAIN_AUDIO_TRACK_CHANGE == request_type
           || REF_DEVICES_REQ_TYPE_MAIN_TEXT_TRACK_CHANGE == request_type
           || REF_DEVICES_REQ_TYPE_SETTINGS_VIDEO_OUTPUT_SETTINGS == request_type
           || REF_DEVICES_REQ_TYPE_CONTROL_KEY == request_type || REF_DEVICES_REQ_TYPE_SETTINGS_LNB == request_type
           || REF_DEVICES_REQ_TYPE_SETTINGS_LNB_ID == request_type
           || REF_DEVICES_REQ_TYPE_SETTINGS_RF_CONNECTION_TYPE == request_type
           || REF_DEVICES_REQ_TYPE_SETTINGS_TUNE_BROADCAST_ENTRYPOINT == request_type
           || REF_DEVICES_REQ_TYPE_SETTINGS_ENTRY_POINT_ID == request_type
           || REF_DEVICES_REQ_TYPE_SETTINGS_DEFAULT_GATEWAY == request_type
           || REF_DEVICES_REQ_TYPE_SETTINGS_DISPLAY_NAME == request_type
           || REF_DEVICES_REQ_TYPE_SETTINGS_ENABLE_ADULT_FILTERING == request_type
#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
           || REF_DEVICES_REQ_TYPE_SETTINGS_WIFI_OPERATING_STATUS == request_type
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
           || REF_DEVICES_REQ_TYPE_SETTINGS_NETWORK_WIFI_ACCESS_POINT == request_type
#endif
           || REF_DEVICES_REQ_TYPE_SETTINGS_NETWORK_WIFI_ACCESS_POINTS == request_type
           || REF_DEVICES_REQ_TYPE_SETTINGS_WIFI_CONNECT == request_type
           || REF_DEVICES_REQ_TYPE_SETTINGS_ROAMING_STATUS == request_type
#endif /*FEATURE_WIFI_USB_CLIENT_SUPPORT */
           || REF_DEVICES_REQ_TYPE_SETTINGS_FTI_SETUP == request_type
           || REF_DEVICES_REQ_TYPE_FRONT_PANEL == request_type
           || REF_DEVICES_REQ_TYPE_SETTINGS_AUDIO_OUTPUT_SETTINGS == request_type
           || REF_DEVICES_REQ_TYPE_SETTINGS_DCSS_LNB == request_type
           || REF_DEVICES_REQ_TYPE_SETTINGS_USERBAND_UPDATE == request_type
           || REF_DEVICES_REQ_TYPE_SETTINGS_SATCR_DEVICES_UPDATE == request_type
           || REF_DEVICES_REQ_TYPE_SETTINGS_RF_PORTS_UPDATE == request_type
#ifdef FEATURE_BMAIL
           || REF_DEVICES_REQ_TYPE_SET_BMAIL_READ == request_type
#endif
           || REF_DEVICES_REQ_TYPE_SETTINGS_DEVICEMODE == request_type
           || REF_DEVICES_REQ_TYPE_SETTINGS_PVR_SETTINGS == request_type
           || REF_DEVICES_REQ_TYPE_SETTINGS_LOCAL_PVR_SETTINGS == request_type
           || REF_DEVICES_REQ_TYPE_SETTINGS_STANDBY_SETTINGS == request_type
#ifdef FEATURE_BLUETOOTH
           || REF_DEVICES_REQ_TYPE_SETTINGS_BLUETOOTH_CONNECT == request_type
           || REF_DEVICES_REQ_TYPE_SETTINGS_BLUETOOTH_SCANNING == request_type
           || REF_DEVICES_REQ_TYPE_SETTINGS_BLUETOOTH_PAIR == request_type
           || REF_DEVICES_REQ_TYPE_SETTINGS_BLUETOOTH_OPERATING_STATUS == request_type
           || REF_DEVICES_REQ_TYPE_SETTINGS_NETWORK_BLUETOOTH == request_type
#endif /*FEATURE_BLUETOOTH */
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
           || REF_DEVICES_REQ_TYPE_SETTINGS_DHCP_SERVER == request_type
#endif
#ifdef FEATURE_WIFI_AP_SUPPORT
           || (REF_DEVICES_REQ_TYPE_SETTINGS_WIFI_GWACCESSPOINT_CONFIGURE == request_type)
           || (REF_DEVICES_REQ_TYPE_SETTINGS_WIFI_GWACCESSPOINT_OPERATING_STATUS == request_type)
#endif /* FEATURE_WIFI_AP_SUPPORT */
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
           || (REF_DEVICES_REQ_TYPE_SETTINGS_NETWORK_PREFERENCE == request_type)
#endif /* FEATURE_DYNAMIC_RETURNPATH */
            || (REF_DEVICES_REQ_TYPE_SETTINGS_DEPLOYMENT_MODE == request_type)
            || (REF_DEVICES_REQ_TYPE_LNB_SETTINGS_DCSS_REPROGRAM== request_type)
            || (REF_DEVICES_REQ_TYPE_SETTINGS_REMINDER == request_type)
            || (REF_DEVICES_REQ_TYPE_SETTINGS_BROADCAST_NETWORK_SCAN == request_type)
            || (REF_DEVICES_REQ_TYPE_SETTINGS_BROADCAST_NETWORK_STORE == request_type)
            || (REF_DEVICES_REQ_TYPE_SETTINGS_OTTAPP_PROVISION_START == request_type)
            || (REF_DEVICES_REQ_TYPE_DEVICE_STATUS_RTN_STATUS == request_type)
            || (REF_DEVICES_REQ_TYPE_FRONTEND_CONFIGURATION == request_type)
            || (REF_DEVICES_REQ_TYPE_SETTINGS_SATCR_CONFIGURATION == request_type)
            || (REF_DEVICES_REQ_TYPE_SETTINGS_LNB_MODE == request_type)
            || (REF_DEVICES_REQ_TYPE_SETTINGS_ACTIVE_USER_PROFILE == request_type)
          )
        {
            status = VWSS_API_STATUS_OK;
        }
    }
    else if(ERR_IS_OK(strcmp_s(HTTP_REQ_POST, sizeof(HTTP_REQ_POST), (const char*)method, &str_operation_ret_status))
        && (!str_operation_ret_status))
    {
        if(REF_DEVICES_REQ_TYPE_PLAY_SESSIONS == request_type)
        {
            status = VWSS_API_STATUS_OK;
        }
        else if(REF_DEVICES_REQ_TYPE_CONTROL_KEY == request_type)
        {
            status = VWSS_API_STATUS_METHOD_NOT_ALLOWED;
        }
        /*honor the request for post on a playsession which will come for keepalive*/
        else if(REF_DEVICES_REQ_TYPE_PLAY_SESSION_KEEPALIVE == request_type)
        {
            status = VWSS_API_STATUS_OK;
        }
        else if(REF_DEVICES_REQ_TYPE_SETTINGS_SIGNAL_MONITOR_START == request_type)
        {
            status = VWSS_API_STATUS_OK;
        }
    }
    else if(ERR_IS_OK(strcmp_s(HTTP_REQ_DELETE, sizeof(HTTP_REQ_DELETE), (const char*)method, &str_operation_ret_status))
        && (!str_operation_ret_status))
    {
        if(REF_DEVICES_REQ_TYPE_SPECIFIC_PLAY_SESSION == request_type
#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
           || REF_DEVICES_REQ_TYPE_SETTINGS_WIFI_SCANNING == request_type
           || REF_DEVICES_REQ_TYPE_SETTINGS_WIFI_CONNECT == request_type
           || REF_DEVICES_REQ_TYPE_SETTINGS_WIFI_WPS_REGISTRATION == request_type
#endif /*FEATURE_WIFI_USB_CLIENT_SUPPORT */
#ifdef FEATURE_BMAIL
           || REF_DEVICES_REQ_TYPE_BMAIL_DELETE == request_type
#endif
#ifdef FEATURE_BLUETOOTH
           || REF_DEVICES_REQ_TYPE_SETTINGS_BLUETOOTH_SCANNING == request_type
           || REF_DEVICES_REQ_TYPE_SETTINGS_BLUETOOTH_CONNECT == request_type
           || REF_DEVICES_REQ_TYPE_SETTINGS_BLUETOOTH_PAIR == request_type
#endif /*  FEATURE_BLUETOOTH */

           || REF_DEVICES_REQ_TYPE_SETTINGS_SIGNAL_MONITOR_STOP == request_type
           )
        {
            status = VWSS_API_STATUS_OK;
        }
        else if(REF_DEVICES_REQ_TYPE_CONTROL_KEY == request_type)

        {
            status = VWSS_API_STATUS_METHOD_NOT_ALLOWED;
        }
    }
    else if(ERR_IS_OK(strcmp_s(HTTP_REQ_PATCH, sizeof(HTTP_REQ_PATCH), (const char*)method, &str_operation_ret_status))
        && (!str_operation_ret_status))
    {
        if ((REF_DEVICES_REQ_TYPE_SETTINGS == request_type) ||
            (REF_DEVICES_REQ_TYPE_SETTINGS_REMINDER == request_type) ||
            (REF_DEVICES_SETTINGS_UI_SETTINGS == request_type))
        {
            status = VWSS_API_STATUS_OK;
        }
    }
    else
    {
        VWSS_LOG_ERROR(("Invalid method name"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParsePath(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
    USHORT count = 0;
    uint8_t keyword[MAX_STRING_LENG] = {0};
    UBYTE device_id[CA_STB_MAX_DATA_LENGTH] = {0};
    UBYTE network_id[MAX_STRING_LENG] = {0};
    UBYTE entry_point_id[MAX_STRING_LENG] = {0};
    int str_operation_ret_status = EOK;
    OPERATING_MODES stb_mode = 0;
    BOOLEAN is_valid_nw_id = false;
    BOOLEAN is_valid_ep_id = false;
    UBYTE dummy_val = 0;
#ifdef FEATURE_BLUETOOTH
    ULONG scan_id = 0;
#endif
    VWSS_LOG_FN_ENTRY();

    ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_INVALID;

    VWSS_LOG_INFO(("ParsePath ctx->request_params->path [%s]",(ctx->request_params->path)));

    do
    {
        count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path),
                                     SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);

        VWSS_LOG_INFO(("PPKEY [1]keyword [%s]",keyword));

        if((ERR_IS_NOTOK(strcmp_s((const char*)keyword, sizeof(keyword), (const char*)REF_DEVICES, &str_operation_ret_status)))
                || str_operation_ret_status)
        {
            status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
            break;
        }

        /*get device id*/
        count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                     SEPERATOR_SLASH, (CA_STB_MAX_DATA_LENGTH - 1), (uint8_t *)ctx->device_id);

        VWSS_LOG_INFO(("PPKEY [2]ctx->device_id [%s]",ctx->device_id));

        /*zero length device_id means we have either
          "/devices/" or "/devices" request URI.
        */
        if (!strnlen_s((char *)ctx->device_id, MAX_DEVICE_LENGTH))
        {
            ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_ALL_DEVICE_INFO;
            status = VWSS_API_STATUS_OK;
            /*TODO:set defaults for offset,limit and locator*/
            memset_s((void *)keyword, sizeof(keyword), 0, sizeof(keyword));
            VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                             SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
            if(strnlen_s((char *)keyword, MAX_STRING_LENG))
            {
                status = VWSS_API_STATUS_INVALID_PARAMETER;
                ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_INVALID;
                VWSS_LOG_ERROR(("Invalid URI [%s]",ctx->request_params->path));
            }
            break;
        }
        else if(VWSS_API_STATUS_OK != VWSS_UTIL_GetDeviceId(device_id)
            || ERR_IS_NOTOK(strcmp_s((const char *)device_id, sizeof(device_id),\
            (const char*)ctx->device_id, &str_operation_ret_status)))
        {
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }
        else if(str_operation_ret_status)
        {/*device id in URI does not match this box device ID*/
            if((ERR_IS_NOTOK(strcmp_s((const char*)ctx->device_id,
                sizeof(ctx->device_id), (const char*)REF_DEVICES_ME, &str_operation_ret_status)))
                || str_operation_ret_status)
            {
                /*device id in URI does not match even "me" */
                status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                break;
            }
        }

        /*get playout || playsessions || applications || key || ui || settings */
        count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                 SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);

        VWSS_LOG_INFO(("PPKEY [3]keyword [%s]",keyword));

        /*zero length keyword means we have "/devices/{deviceId}" request URI.
          "GET is the only supported method.*/
        if(!strnlen_s((char *)keyword, MAX_STRING_LENG))
        {
            ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SPECIFIC_DEVICE_INFO;
            status = VWSS_API_STATUS_OK;
            break;
        }
#ifdef FEATURE_BMAIL
        else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_BMAIL, &str_operation_ret_status))
                    && (!str_operation_ret_status))
        {
            status = VWSS_API_STATUS_OK;
            memset_s((void *)keyword, sizeof(keyword), 0, sizeof(keyword));
            /*get displaySurface*/
            count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                            SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);

            VWSS_LOG_INFO(("PPKEY [3.1]keyword [%s]",keyword));

            if(strnlen_s((const char *)keyword, MAX_STRING_LENG) == 0)
            {
                ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_BMAIL;
            }
            else if(sscanf((const char *)keyword,"%lu%c",
                                (unsigned long *)&ctx->payload_params.bmail_params.bmail_id,(unsigned char *)&dummy_val) == 1)
            {
                if(ERR_IS_OK(strcmp_s(HTTP_REQ_DELETE, sizeof(HTTP_REQ_DELETE), (const char*)ctx->request_params->method, &str_operation_ret_status))
                    && (!str_operation_ret_status))
                {
                    ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_BMAIL_DELETE;
                 }
                 else if(ERR_IS_OK(strcmp_s(HTTP_REQ_PUT, sizeof(HTTP_REQ_PUT), (const char*)ctx->request_params->method, &str_operation_ret_status))
                    && (!str_operation_ret_status))
                {
                    ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SET_BMAIL_READ;
                }
            }
            else
            {
                status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
            }
            break;

        }
#endif
        else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_PLAYOUT, &str_operation_ret_status))
                    && (!str_operation_ret_status))
        {
            memset_s((void *)keyword, sizeof(keyword), 0, sizeof(keyword));
            /*get displaySurface*/
            count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                             SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);

            VWSS_LOG_INFO(("PPKEY [3.1]keyword [%s]",keyword));

            if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_PLAYOUT_MAIN, &str_operation_ret_status))
                    && (!str_operation_ret_status))
            {
                status = VWSS_API_STATUS_OK;
                memset_s((void *)keyword, sizeof(keyword), 0, sizeof(keyword));
                /*volume,speed or position*/
                count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                                 SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);

                VWSS_LOG_INFO(("PPKEY [3.1.1]keyword [%s]",keyword));

                if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_PLAYOUT_VOLUME, &str_operation_ret_status))
                        && (!str_operation_ret_status))
                {
                    ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_MAIN_VOLUME;
                }
                else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_PLAYOUT_POSITION, &str_operation_ret_status))
                        && (!str_operation_ret_status))
                {
                    ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_MAIN_POSITION;
                }
                else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_PLAYOUT_SPEED, &str_operation_ret_status))
                        && (!str_operation_ret_status))
                {
                    ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_MAIN_SPEED;
                }
                else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_PLAYOUT_AUDIO_TRACK_CHANGE, &str_operation_ret_status))
                        && (!str_operation_ret_status))
                {
                    ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_MAIN_AUDIO_TRACK_CHANGE;

                }
                else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_PLAYOUT_TEXT_TRACK_CHANGE, &str_operation_ret_status))
                        && (!str_operation_ret_status))
                {
                    ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_MAIN_TEXT_TRACK_CHANGE;
                }
                else if(strnlen_s((char *)keyword, MAX_STRING_LENG))
                {/*got something other than volume,speed or position*/
                    status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                }
                else
                {
                    ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_MAIN_PLAYOUT;
                }
            }
        }
        else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_APPLICATIONS, &str_operation_ret_status))
                    && (!str_operation_ret_status))
        {/*TODO: get {applicationId}*/
            memset_s((void *)keyword, sizeof(keyword), 0, sizeof(keyword));
            count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                             SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);

        }
        else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_PLAY_SESSIONS, &str_operation_ret_status))
                    && (!str_operation_ret_status))
        {
            memset_s((void *)keyword, sizeof(keyword), 0, sizeof(keyword));
            /*get {sessionID}*/
            count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                         SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);

            if(strnlen_s((const char *)keyword, MAX_STRING_LENG) == 0)
            {
                ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_PLAY_SESSIONS;
                status = VWSS_API_STATUS_OK;
            }else
            {
                sscanf((const char *)keyword,"%d", (int *)&ctx->play_session_handle);

                /*get {keepalive string}*/
                count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                 SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);

                if(strnlen_s((const char *)keyword, MAX_STRING_LENG) == 0)
                {
                    ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SPECIFIC_PLAY_SESSION;
                    status = VWSS_API_STATUS_OK;
                }
                else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_PLAYSESSION_KEEPALIVE, &str_operation_ret_status))
                    && (!str_operation_ret_status))
                {
                    ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_PLAY_SESSION_KEEPALIVE;
                    status = VWSS_API_STATUS_OK;
                }
                else
                {
                    status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                }
            }
        }
        else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_KEY, &str_operation_ret_status))
                    && (!str_operation_ret_status))
        {
            ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_CONTROL_KEY;
            memset_s((void *)keyword, sizeof(keyword), 0, sizeof(keyword));
            status = VWSS_API_STATUS_OK;
            break;
        }
        else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_UI, &str_operation_ret_status))
                    && (!str_operation_ret_status))
        {
            memset_s((void *)keyword, sizeof(keyword), 0, sizeof(keyword));
            /*get dialogue*/
            count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                             SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
            if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_UI_DIALOGUE, &str_operation_ret_status))
                        && (!str_operation_ret_status))
            {
                ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_UI_DIALOG;
                status = VWSS_API_STATUS_OK;
            }
        }
        else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS, &str_operation_ret_status))
                    && (!str_operation_ret_status))
        {
            status = VWSS_API_STATUS_OK;
            memset_s((void *)keyword, sizeof(keyword), 0, sizeof(keyword));

            count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                             SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
             VWSS_LOG_INFO(("PPKEY [setting]keyword [%s]\n",keyword));
            if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_FTI_SETUP,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
            {
                ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_FTI_SETUP;
            }
            else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_FRONTPANEL,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
            {
                ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_FRONT_PANEL;
            }
            else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_VIDEO_OUTPUT_SETTINGS,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
            {
                ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_VIDEO_OUTPUT_SETTINGS;
            }
            else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), JSON_REF_DEVICE_AUDIO_OUTPUT_SETTINGS,
                        &str_operation_ret_status)) && (!str_operation_ret_status))
            {
                ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_AUDIO_OUTPUT_SETTINGS;
            }
            else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_LNB_MODE, &str_operation_ret_status))
                    && (!str_operation_ret_status))
            {
                ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_LNB_MODE;
            }
            else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_PVR_SETTINGS, &str_operation_ret_status))
                            && (!str_operation_ret_status))
            {
                ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_PVR_SETTINGS;
            }
            else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_LOCAL_PVR_SETTINGS, &str_operation_ret_status))
                            && (!str_operation_ret_status))
            {
                ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_LOCAL_PVR_SETTINGS;
            }

            else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_STANDBY_SETTINGS, &str_operation_ret_status))
                            && (!str_operation_ret_status))
            {
                ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_STANDBY_SETTINGS;
            }
            else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_ABR_DIAGNOSTICS, &str_operation_ret_status))
                            && (!str_operation_ret_status))
            {
                ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_ABR_DIAGNOSTICS;
            }
            else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_TUNERS, &str_operation_ret_status))
                    && (!str_operation_ret_status))
            {
                status = VWSS_API_STATUS_OK;
                memset_s((void *)keyword, sizeof(keyword), 0, sizeof(keyword));

                count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                             SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
                VWSS_LOG_INFO(("PPKEY [end]keyword [%s]",keyword));

                if(strnlen_s((const char *)keyword, MAX_STRING_LENG) == 0)
                {
                    ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_TUNERS;
                }
                else if(sscanf((const char *)keyword,"tuner%lu%c",
                        (unsigned long *)&ctx->tuner_id,(unsigned char *)&dummy_val) == 1)
                {
                   ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_TUNER_ID;
                }
                else
                {
                    status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                }
            }
            else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_LNB, &str_operation_ret_status))
                    && (!str_operation_ret_status))
            {
                status = VWSS_API_STATUS_OK;
                memset_s((void *)keyword, sizeof(keyword), 0, sizeof(keyword));

                count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                             SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
                VWSS_LOG_INFO(("PPKEY [end]keyword [%s]",keyword));

                if(strnlen_s((const char *)keyword, MAX_STRING_LENG) == 0)
                {
                    ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_LNB;
                }
                else if(sscanf((const char *)keyword,"%lu%c",
                        (unsigned long *)&ctx->payload_params.settings_params.lnb_id[0],(unsigned char *)&dummy_val) == 1)
                {
                    if (ctx->payload_params.settings_params.lnb_id[0] < EPGE_NV_MAX_LNB_CONFIG)
                    {
                       ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_LNB_ID;
                    }
                    else
                    {
                        status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                    }
                }
                else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_DCSS_LNB, &str_operation_ret_status))
                    && (!str_operation_ret_status))
                {
                    ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_DCSS_LNB;
                }
                else
                {
                    status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                }
            }
            else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_RF_CONNECTION_TYPE, &str_operation_ret_status))
                && (!str_operation_ret_status))
            {
                ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_RF_CONNECTION_TYPE;
            }
            else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), JSON_REF_DEVICE_DEFAULT_GATEAWAY, &str_operation_ret_status))
                    && (!str_operation_ret_status))
            {
                ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_DEFAULT_GATEWAY;
            }
            else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_STB_DISPLAY_NAME, &str_operation_ret_status))
                    && (!str_operation_ret_status))
            {
                ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_DISPLAY_NAME;
            }
            else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_ENABLE_ADULT_FILTERING, &str_operation_ret_status))
                    && (!str_operation_ret_status))
            {
                ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_ENABLE_ADULT_FILTERING;
            }
            else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_BROADCAST_NETWORKS,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
            {
                status = VWSS_API_STATUS_OK;
                memset_s((void *)keyword, sizeof(keyword), 0, sizeof(keyword));
                /*get network id*/
                count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                         SEPERATOR_SLASH, (MAX_STRING_LENG - 1), (uint8_t *)network_id);

                if (!strnlen_s((char *)network_id, MAX_STRING_LENG))
                {
                    ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_BROADCAST_NETWORKS;
                }
                else if ((1 == sscanf((const char *)network_id, "%hu %c",
                    &ctx->payload_params.settings_params.network_id, (unsigned char *)&dummy_val))
                    && (SYSTEM_STATUS_IS_OK(status = IsValidNetworkId(
                    ctx->payload_params.settings_params.network_id,
                    &is_valid_nw_id))) && (is_valid_nw_id))
                {
                    status = VWSS_API_STATUS_OK;
                    memset_s((void *)keyword, sizeof(keyword), 0, sizeof(keyword));
                    count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                                     SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);

                    if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                        REF_DEVICES_SETTINGS_ENTRY_POINTS,
                        &str_operation_ret_status)) && (!str_operation_ret_status))
                    {
                        /*get entry point id*/
                        count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                                 SEPERATOR_SLASH, (MAX_STRING_LENG - 1), (uint8_t *)entry_point_id);

                        if (!strnlen_s((char *)entry_point_id, MAX_STRING_LENG))
                        {
                            ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_ENTRY_POINTS;
                        }
                        else if ((1 == sscanf((const char *)entry_point_id, "%lu %c",
                            &ctx->payload_params.settings_params.entry_point_id, (unsigned char *)&dummy_val))
                            && (SYSTEM_STATUS_IS_OK(status = IsValidEntryPointId(
                            ctx, &is_valid_ep_id))) && (is_valid_ep_id))
                        {
                            ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_ENTRY_POINT_ID;
                        }
                        else
                        {
                            ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_INVALID;
                            status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                        }
                    }
                    else
                    {
                        ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_INVALID;
                        status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                    }
                }
                else
                {
                    ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_INVALID;
                    status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                }
            }
            else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_TUNE_BROADCAST_ENTRYPOINT, &str_operation_ret_status))
                    && (!str_operation_ret_status))
            {
                ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_TUNE_BROADCAST_ENTRYPOINT;
            }

            else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_NETWORK,
                &str_operation_ret_status)) && (!str_operation_ret_status))
            {
                memset_s((void *)keyword, sizeof(keyword), 0, sizeof(keyword));

                count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                             SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
                VWSS_LOG_INFO(("PPKEY [end]keyword [%s]",keyword));

                if (!strnlen_s((const char *)keyword, MAX_STRING_LENG))
                {
                    VWSS_LOG_INFO(("Req type is Network "));
                    ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_NETWORK;
                    status = VWSS_API_STATUS_OK;
                }
                else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_ETHERNET, &str_operation_ret_status))
                    && (!str_operation_ret_status))
                {
                    VWSS_LOG_INFO(("Req type is Ethernet Connection Information "));
                    ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_NETWORK_ETHERNET;
                    status = VWSS_API_STATUS_OK;
                }
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
                else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_DHCP_SERVER, &str_operation_ret_status))
                    && (!str_operation_ret_status))
                {
                    VWSS_LOG_INFO(("Req type is Gateway DHCP server state"));
                    ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_DHCP_SERVER;
                    status = VWSS_API_STATUS_OK;
                }
#endif /*FEATURE_HMC_NWMGR_SUPPORTED*/
#ifdef FEATURE_DYNAMIC_RETURNPATH
                else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_PREFERENCE, &str_operation_ret_status))
                    && (!str_operation_ret_status))
                {
                    VWSS_LOG_INFO(("Req type is Network Preference "));
                    ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_NETWORK_PREFERENCE;
                    status = VWSS_API_STATUS_OK;
                }
#endif /*FEATURE_DYNAMIC_RETURNPATH */
#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
                else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_WIFI,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    status = VWSS_API_STATUS_OK;
                    memset_s((void *)keyword, sizeof(keyword), 0, sizeof(keyword));

                    count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                                 SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
                    VWSS_LOG_INFO(("PPKEY [end]keyword [%s]",keyword));

                    if (!strnlen_s((const char *)keyword, MAX_STRING_LENG))
                    {
                        ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_NETWORK_WIFI;
                    }

                    else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_WIFI_OPERATING_STATUS,
                        &str_operation_ret_status)) && (!str_operation_ret_status))
                    {
                        ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_WIFI_OPERATING_STATUS;
                    }
                    else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_ROAMING_STATUS,
                        &str_operation_ret_status)) && (!str_operation_ret_status))
                    {
                        ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_ROAMING_STATUS;
                    }
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
                    /* Parse for auto connect */
                    else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_WIFI_ACCESS_POINT,
                        &str_operation_ret_status)) && (!str_operation_ret_status))
                    {
                        ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_NETWORK_WIFI_ACCESS_POINT;
                    }
#endif
                    else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_WIFI_SCANNING,
                        &str_operation_ret_status)) && (!str_operation_ret_status))
                    {
                        ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_WIFI_SCANNING;
                    }
                    else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_WIFI_CONNECT,
                        &str_operation_ret_status)) && (!str_operation_ret_status))
                    {
                        memset_s((void *)keyword, sizeof(keyword), 0, sizeof(keyword));

                        count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
                        VWSS_LOG_INFO(("PPKEY [end]keyword [%s]",keyword));

                        if (strnlen_s((const char *)keyword, MAX_STRING_LENG))
                        {
                            if (WIFI_MAC_ADDR_MAX_LENGTH != sscanf((const char *)keyword, "%hhx:%hhx:%hhx:%hhx:%hhx:%hhx%c",
                                    &ctx->payload_params.settings_params.wifi_connection_info.wifi_ap.mac_address[0],
                                    &ctx->payload_params.settings_params.wifi_connection_info.wifi_ap.mac_address[1],
                                    &ctx->payload_params.settings_params.wifi_connection_info.wifi_ap.mac_address[2],
                                    &ctx->payload_params.settings_params.wifi_connection_info.wifi_ap.mac_address[3],
                                    &ctx->payload_params.settings_params.wifi_connection_info.wifi_ap.mac_address[4],
                                    &ctx->payload_params.settings_params.wifi_connection_info.wifi_ap.mac_address[5],
                                    &dummy_val))
                                {
                                    VWSS_LOG_ERROR(("Invalid Mac Address \"id\" is passed"));
                                    status = VWSS_API_STATUS_INVALID_PARAMETER;
                                }
                        }
                        ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_WIFI_CONNECT;
                    }
                    else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_WIFI_WPS_REGISTRATION,
                         &str_operation_ret_status)) && (!str_operation_ret_status))
                    {
                        ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_WIFI_WPS_REGISTRATION;
                    }
                    else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_NETWORK_WIFI_AP,
                             &str_operation_ret_status)) && (!str_operation_ret_status))
                    {
                          ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_NETWORK_WIFI_ACCESS_POINTS;
                    }
                    else
                    {
                        status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                    }
                }
#endif /*FEATURE_WIFI_USB_CLIENT_SUPPORT */
#ifdef FEATURE_BLUETOOTH
                else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_BLUETOOTH,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    status = VWSS_API_STATUS_OK;
                    memset_s((void *)keyword, sizeof(keyword), 0, sizeof(keyword));

                    count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                                 SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
                    VWSS_LOG_INFO(("PPKEY [end]keyword [%s]",keyword));

                    if (!strnlen_s((const char *)keyword, MAX_STRING_LENG))
                    {
                        ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_NETWORK_BLUETOOTH;
                        status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                        VWSS_LOG_INFO(("PPKEY [end]keyword [%s]",keyword));
                    }
                    else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_BLUETOOTH_OPERATING_STATUS,
                        &str_operation_ret_status)) && (!str_operation_ret_status))
                    {
                        ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_BLUETOOTH_OPERATING_STATUS;
                        VWSS_LOG_INFO(("PPKEY [end]keyword [%s]",keyword));
                    }
                    else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_BLUETOOTH_SCANNING,
                        &str_operation_ret_status)) && (!str_operation_ret_status))
                    {
                        VWSS_LOG_INFO(("PPKEY [end]keyword [%s]",keyword));
                        if((ERR_IS_OK(strcmp_s(HTTP_REQ_DELETE, sizeof(HTTP_REQ_DELETE), (const char*)ctx->request_params->method, &str_operation_ret_status))
                            && (!str_operation_ret_status)) ||
                            (ERR_IS_OK(strcmp_s(HTTP_REQ_GET, sizeof(HTTP_REQ_GET), (const char*)ctx->request_params->method, &str_operation_ret_status))
                            && (!str_operation_ret_status)))/*expecting scanid to stop the scanning*/
                        {
                            memset_s((void *)keyword, sizeof(keyword), 0, sizeof(keyword));
                            count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
                            if (!strnlen_s((const char *)keyword, MAX_STRING_LENG))
                            {
                                VWSS_LOG_ERROR((" bluetooth ScanId/devices parameter missing or invalid"));
                                status = VWSS_API_STATUS_INVALID_PARAMETER;
                            }
                            else if((1 != sscanf((const char *)keyword, "%lu %c", &scan_id, (unsigned char *)&dummy_val))
                                || (scan_id != REF_BT_SCAN_ID))
                            {
                                VWSS_LOG_ERROR((" bluetooth ScanId parameter missing or invalid"));
                                status = VWSS_API_STATUS_INVALID_PARAMETER;
                            }
                            else
                            {
                                ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_BLUETOOTH_SCANNING;
                            }
                        }
                        else if((ERR_IS_OK(strcmp_s(HTTP_REQ_PUT, sizeof(HTTP_REQ_PUT), (const char*)ctx->request_params->method, &str_operation_ret_status))
                            && (!str_operation_ret_status)))
                        {
                            ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_BLUETOOTH_SCANNING;
                        }
                    }
                    else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_BLUETOOTH_CONNECT,
                        &str_operation_ret_status)) && (!str_operation_ret_status))
                    {
                        memset_s((void *)keyword, sizeof(keyword), 0, sizeof(keyword));
                        count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
                        VWSS_LOG_INFO(("PPKEY keyword [%s]",keyword));
                        if (strnlen_s((const char *)keyword, MAX_STRING_LENG))
                        {
                            if (BLUETOOTH_MAC_ADDR_MAX_LENGTH != sscanf((const char *)keyword, "%hhx:%hhx:%hhx:%hhx:%hhx:%hhx%c",
                                    &ctx->payload_params.settings_params.remote_dev.address[0],
                                    &ctx->payload_params.settings_params.remote_dev.address[1],
                                    &ctx->payload_params.settings_params.remote_dev.address[2],
                                    &ctx->payload_params.settings_params.remote_dev.address[3],
                                    &ctx->payload_params.settings_params.remote_dev.address[4],
                                    &ctx->payload_params.settings_params.remote_dev.address[5],
                                    &dummy_val))
                                {
                                    VWSS_LOG_ERROR(("Invalid Mac Address \"id\" is passed"));
                                    status = VWSS_API_STATUS_INVALID_PARAMETER;
                                }
                        }
                        ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_BLUETOOTH_CONNECT;
                    }
                    else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_BLUETOOTH_PAIR,
                                            &str_operation_ret_status)) && (!str_operation_ret_status))
                    {
                        memset_s((void *)keyword, sizeof(keyword), 0, sizeof(keyword));

                        count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
                        VWSS_LOG_INFO(("PPKEY keyword [%s]",keyword));
                        if (strnlen_s((const char *)keyword, MAX_STRING_LENG))
                        {
                            if (BLUETOOTH_MAC_ADDR_MAX_LENGTH != sscanf((const char *)keyword, "%hhx:%hhx:%hhx:%hhx:%hhx:%hhx%c",
                                    &ctx->payload_params.settings_params.remote_dev.address[0],
                                    &ctx->payload_params.settings_params.remote_dev.address[1],
                                    &ctx->payload_params.settings_params.remote_dev.address[2],
                                    &ctx->payload_params.settings_params.remote_dev.address[3],
                                    &ctx->payload_params.settings_params.remote_dev.address[4],
                                    &ctx->payload_params.settings_params.remote_dev.address[5],
                                    &dummy_val))
                            {
                                VWSS_LOG_ERROR(("Invalid Mac Address \"id\" is passed"));
                                status = VWSS_API_STATUS_INVALID_PARAMETER;
                            }
                            ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_BLUETOOTH_PAIR;
                        }
                    }
                    else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES,
                                            &str_operation_ret_status)) && (!str_operation_ret_status))
                    {
                        VWSS_LOG_INFO(("PPKEY keyword [%s]",keyword));
                        ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_BLUETOOTH_DEVICES;
                    }
                    else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS,
                                            &str_operation_ret_status)) && (!str_operation_ret_status))
                    {
                        VWSS_LOG_INFO(("PPKEY keyword [%s]",keyword));
                        ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_NETWORK_BLUETOOTH;
                    }
                    else
                    {
                        VWSS_LOG_INFO(("PPKEY [end]keyword [%s]",keyword));
                        status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                        ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_INVALID;
                    }
                }
#endif /*FEATURE_BLUETOOTH */
#ifdef FEATURE_WIFI_AP_SUPPORT
                else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_WIFI_GWACCESSPOINT,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    status = VWSS_API_STATUS_OK;
                    memset_s((void *)keyword, sizeof(keyword), 0, sizeof(keyword));
                    count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
                    if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_WIFI_GWACCESSPOINT_CONFIGURE,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                    {
                        ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_WIFI_GWACCESSPOINT_CONFIGURE;
                    }
                else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_WIFI_GWACCESSPOINT_OPERATING_STATUS,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_WIFI_GWACCESSPOINT_OPERATING_STATUS;
                }
                else
                {
                    status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                }
                }
#endif
                else
                {
                    status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                }
            }
            else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_USERBAND, &str_operation_ret_status))
                    && (!str_operation_ret_status))
            {
                status = VWSS_API_STATUS_OK;
                memset_s((void *)keyword, sizeof(keyword), 0, sizeof(keyword));

                count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                             SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
                VWSS_LOG_INFO(("PPKEY [end]keyword [%s]",keyword));

                if(strnlen_s((const char *)keyword, MAX_STRING_LENG) == 0)
                {
                    ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_USERBAND;
                }
                else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_SATCR_DEVICES, &str_operation_ret_status))
                            && (!str_operation_ret_status))
                {
                    memset_s((void *)keyword, sizeof(keyword), 0, sizeof(keyword));

                    count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                                 SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
                    VWSS_LOG_INFO(("PPKEY [end]keyword [%s]",keyword));

                    if(strnlen_s((const char *)keyword, MAX_STRING_LENG) == 0)
                    {
                        ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_SATCR_DEVICES;
                    }
                    else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_RF_PORTS, &str_operation_ret_status))
                            && (!str_operation_ret_status))
                    {
                        ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_RF_PORTS;
                    }
                    else
                    {
                        status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                    }
                }
                else
                {
                    status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                }
            }
            else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_ABR_DIAGNOSTICS, &str_operation_ret_status))
                    && (!str_operation_ret_status))
            {
                status = VWSS_API_STATUS_OK;
                memset_s((void *)keyword, sizeof(keyword), 0, sizeof(keyword));

                count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                             SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
                VWSS_LOG_INFO(("PPKEY [end]keyword [%s]",keyword));

                if(strnlen_s((const char *)keyword, MAX_STRING_LENG) == 0)
                {
                    ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_ABR_DIAGNOSTICS;
                }
                else
                {
                    status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                }
            }
            else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_USERBAND_UPDATE, &str_operation_ret_status))
                    && (!str_operation_ret_status))
            {
                status = VWSS_API_STATUS_OK;
                memset_s((void *)keyword, sizeof(keyword), 0, sizeof(keyword));

                count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                             SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
                VWSS_LOG_INFO(("PPKEY [end]keyword [%s]",keyword));

                if(strnlen_s((const char *)keyword, MAX_STRING_LENG) == 0)
                {
                    ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_USERBAND_UPDATE;
                }
                else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_SATCR_DEVICES, &str_operation_ret_status))
                            && (!str_operation_ret_status))
                {
                    memset_s((void *)keyword, sizeof(keyword), 0, sizeof(keyword));
                    count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                                 SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
                    VWSS_LOG_INFO(("PPKEY [end]keyword [%s]",keyword));

                    if(strnlen_s((const char *)keyword, MAX_STRING_LENG) == 0)
                    {
                        ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_SATCR_DEVICES_UPDATE;
                    }
                    else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_RF_PORTS, &str_operation_ret_status))
                            && (!str_operation_ret_status))
                    {
                        ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_RF_PORTS_UPDATE;
                    }
                    else
                    {
                        status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                    }
                }
                else
                {
                    status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                }
            }
            else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_DEVICEMODE, &str_operation_ret_status))
                    && (!str_operation_ret_status))
            {
                status = VWSS_API_STATUS_OK;
                memset_s((void *)keyword, sizeof(keyword), 0, sizeof(keyword));

                count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                             SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
                VWSS_LOG_INFO(("PPKEY [end]keyword [%s]",keyword));

                if(strnlen_s((const char *)keyword, MAX_STRING_LENG) == 0)
                {
                    ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_DEVICEMODE;
                }
                else
                {
                    status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                }
            }
            else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_SIGNAL_MONITOR, &str_operation_ret_status))
                    && (!str_operation_ret_status))
            {
                status = VWSS_API_STATUS_OK;
                memset_s((void *)keyword, sizeof(keyword), 0, sizeof(keyword));

                count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                             SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
                VWSS_LOG_INFO(("PPKEY [end]keyword [%s]",keyword));

                if(strnlen_s((const char *)keyword, MAX_STRING_LENG) == 0)
                {
                    ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_SIGNAL_MONITOR_START;
                }
                else if(sscanf((const char *)keyword,"%lu%c",
                        (unsigned long *)&ctx->payload_params.settings_params.signal_monitor.tuner_number,
                        (unsigned char *)&dummy_val) == 1)
                {
                    if (ctx->payload_params.settings_params.signal_monitor.tuner_number < EPGE_MAX_NUM_TUNERS)
                    {
                       ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_SIGNAL_MONITOR_STOP;
                    }
                    else
                    {
                        status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                    }
                }
                else
                {
                    status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                }
            }
            else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_DEPLOYMENT_MODE, &str_operation_ret_status))
                    && (!str_operation_ret_status))
            {
                ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_DEPLOYMENT_MODE;
            }
            else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_REMINDER, &str_operation_ret_status))
                            && (!str_operation_ret_status))
            {
                ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_REMINDER;
            }
            else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_UI_SETTINGS, &str_operation_ret_status))
                            && (!str_operation_ret_status))
            {
                ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_UI_SETTINGS;
            }
            else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN, &str_operation_ret_status))
                            && (!str_operation_ret_status))
            {
                ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_BROADCAST_NETWORK_SCAN;
            }
            else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_BROADCAST_NETWORK_STORE, &str_operation_ret_status))
                            && (!str_operation_ret_status))
            {
                ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_BROADCAST_NETWORK_STORE;
            }
            else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_OTTAPP_PROVISION_START, &str_operation_ret_status))
                            && (!str_operation_ret_status))
            {
                VWSS_LOG_INFO(("REF_DEVICES_SETTINGS_OTTAPP_PROVISION_START"));
                ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_OTTAPP_PROVISION_START;
            }
            else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_FRONTEND_CONFIGURATION,
                &str_operation_ret_status)) && (!str_operation_ret_status))
            {
                VWSS_LOG_INFO(("REF_DEVICES_FRONTEND_CONFIGURATION"));
                ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_FRONTEND_CONFIGURATION;
            }
            else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_SATCR_CONFIGURATION,
                &str_operation_ret_status)) && (!str_operation_ret_status))
            {
                VWSS_LOG_INFO(("REF_DEVICES_SETTINGS_SATCR_CONFIGURATION"));
                ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_SATCR_CONFIGURATION;
            }
            else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_ACTIVE_USERPROFILE,
                &str_operation_ret_status)) && (!str_operation_ret_status))
            {
                VWSS_LOG_INFO(("REF_DEVICES_SETTINGS_ACTIVE_USERPROFILE"));
                if (ERR_IS_OK(strcmp_s(HTTP_REQ_GET, sizeof(HTTP_REQ_GET), (const char*)ctx->request_params->method, &str_operation_ret_status))
                            && (!str_operation_ret_status))
                {
                    ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_ACTIVE_USER_PROFILE;
                }
                else
                {
                    VWSS_LOG_ERROR(("REF_DEVICES_SETTINGS_ACTIVE_USERPROFILE not supported on method: %s",
                        ctx->request_params->method));
                }
            }
            else if(strnlen_s((char *)keyword, MAX_STRING_LENG))
            {
                status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
            }
            else
            {
                ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS;
            }
        }
        else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_ACTIVE_USERPROFILE,
            &str_operation_ret_status)) && (!str_operation_ret_status))
        {
            VWSS_LOG_INFO(("REF_DEVICES_SETTINGS_ACTIVE_USERPROFILE"));
            if (ERR_IS_OK(strcmp_s(HTTP_REQ_PUT, sizeof(HTTP_REQ_PUT), (const char*)ctx->request_params->method, &str_operation_ret_status))
                            && (!str_operation_ret_status))
            {
                ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_SETTINGS_ACTIVE_USER_PROFILE;
                status = VWSS_API_STATUS_OK;
            }
            else
            {
                VWSS_LOG_ERROR(("REF_DEVICES_SETTINGS_ACTIVE_USERPROFILE not supported on method: %s",
                    ctx->request_params->method));
            }
        }
        else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_DEVICE_STATUS, &str_operation_ret_status))
                && (!str_operation_ret_status))
        {
            VWSS_LOG_INFO((" URI requested is /deviceStatus "));
            ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_DEVICE_STATUS;
            status = VWSS_API_STATUS_OK;

            if (EOK != memset_s((void *)keyword, sizeof(keyword), 0, sizeof(keyword)))
            {
                VWSS_LOG_ERROR(("Failed to do memset for keyword"));
                status = VWSS_API_STATUS_SAFEC_ERROR;
            }
            else
            {
                /* apps */
                count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                                    SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);

                VWSS_LOG_INFO(("PPKEY [3.1]keyword [%s]", keyword));
                if(strnlen_s((const char *)keyword, (size_t)MAX_STRING_LENG) != 0)
                {
                    if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_DEVICE_STATUS_OTT_APPS, &str_operation_ret_status))
                       && (!str_operation_ret_status))
                    {
                        ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_DEVICE_STATUS_OTT_APPS;
                    }
                    else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_SETTINGS_ABR_DIAGNOSTICS, &str_operation_ret_status))
                            && (!str_operation_ret_status))
                    {
                        ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_DEVICE_STATUS_ABR_DIAGNOSTICS;
                    }
                    else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_DEVICE_STATUS_CA_DIAGNOSTICS, &str_operation_ret_status))
                            && (!str_operation_ret_status))
                    {
                        ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_DEVICE_STATUS_CA_DIAGNOSTICS;
                        VWSS_LOG_INFO((" ref_devices_req_type is REF_DEVICES_REQ_TYPE_DEVICE_STATUS_CA_DIAGNOSTICS"));
                    }
                    else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_DEVICE_STATUS_APPS_DOWNLOADED_INFO, &str_operation_ret_status))
                       && (!str_operation_ret_status))
                    {
                        ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_DEVICE_STATUS_APP_DOWNLOADED_INFO;

                    }
                    else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_DEVICE_STATUS_RTN_STATUS, &str_operation_ret_status))
                       && (!str_operation_ret_status))
                    {
                        ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_DEVICE_STATUS_RTN_STATUS;
                    }
                    else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_DEVICE_STATUS_REMOTE, &str_operation_ret_status))
                       && (!str_operation_ret_status))
                    {
                        ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_DEVICE_STATUS_REMOTE;
                    }
                    else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_DEVICE_STATUS_AD_DIAGNOSTICS, &str_operation_ret_status))
                       && (!str_operation_ret_status))
                    {
                        ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_AD_DIAGNOSTICS;
                    }
                    else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_DEVICE_STATUS_SI_DIAGNOSTICS, &str_operation_ret_status))
                       && (!str_operation_ret_status))
                    {
                        ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_DEVICE_STATUS_SI_DIAGNOSTICS;
                    }
                    else
                    {
                        /* got something other than apps */
                        status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                    }
                }
              }
        }
        else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_DEVICE_QUOTA, &str_operation_ret_status))
                && (!str_operation_ret_status))
        {
            VWSS_LOG_INFO((" URI requested is /deviceQuota "));
            ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_DEVICE_QUOTA;
            status = VWSS_API_STATUS_OK;
        }
        else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_LNB_SETTINGS, &str_operation_ret_status))
                && (!str_operation_ret_status))
        {
            VWSS_LOG_INFO((" URI requested is /lnbSettings "));
            memset_s((void *)keyword, sizeof(keyword), 0, sizeof(keyword));
            /*get dialogue*/
            count += VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                             SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
            if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword), REF_DEVICES_LNB_SETTINGS_DCSS_REPROGRAM, &str_operation_ret_status))
                        && (!str_operation_ret_status))
            {
                VWSS_LOG_INFO(("PPKEY [end]keyword [%s]",keyword));
                ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_LNB_SETTINGS_DCSS_REPROGRAM;
                status = VWSS_API_STATUS_OK;
            }
        }
        memset_s((void *)keyword, sizeof(keyword), 0, sizeof(keyword));
        VWSS_UTIL_GetTokenFromPath((ctx->request_params->path + count),
                                         SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);

        VWSS_LOG_INFO(("PPKEY [end]keyword [%s]",keyword));

        /*For the URI to be valid, make sure there is no other keyword in URI*/
        if(strnlen_s((char *)keyword, MAX_STRING_LENG))
        {
            status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
            ctx->ref_devices_req_type = REF_DEVICES_REQ_TYPE_INVALID;
            VWSS_LOG_ERROR(("Invalid URI [%s]",ctx->request_params->path));
        }
    }while(0);

    if(SYSTEM_STATUS_IS_OK(status))
    {
        /* As playout devices API are not supported in stb STAND-BY mode*/
        if(ctx->ref_devices_req_type >= REF_DEVICES_REQ_TYPE_MAIN_PLAYOUT
            && ctx->ref_devices_req_type <= REF_DEVICES_REQ_TYPE_MAIN_VOLUME)
        {
            if (OK != APIGetSTBOperatingMode(&stb_mode))
            {
                VWSS_LOG_ERROR(("APIGetSTBOperatingMode Failed "));
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            }
            else if(stb_mode == STANDBY_MODE)
            {
                /* If the STB mode is standby return "service unavailable"
                    for any device related playout request*/
                status = VWSS_API_STATUS_SERVICE_UNAVAILABLE;
            }
        }
    }

    VWSS_LOG_INFO(("ref_devices_req_type [0x%x]", ctx->ref_devices_req_type));
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParsePayload (SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_OK;
    SYSTEMUTIL_JSON_Item json_item = NULL;
    SYSTEMUTIL_CTX_Context sysutil_ctx = NULL;
    int str_operation_ret_status = EOK;
    uint32_t payload_parse_idx = 0;
    uint32_t payload_parse_max = 0;

    VWSS_LOG_FN_ENTRY();

    if ((ctx->request_params->payload) &&
        (ctx->request_params->payload_length != 0))
    {
        VWSS_LOG_INFO(("PARAMS PayloadLength[%d] Payload[%s]",
            ctx->request_params->payload_length, ctx->request_params->payload));
    }

    if(((ERR_IS_OK(strcmp_s((const char*)ctx->request_params->method, sizeof(ctx->request_params->method), HTTP_REQ_PUT, &str_operation_ret_status)))
        && !str_operation_ret_status) ||
        ((ERR_IS_OK(strcmp_s((const char*)ctx->request_params->method, sizeof(ctx->request_params->method), HTTP_REQ_POST, &str_operation_ret_status)))
        && !str_operation_ret_status) ||
        ((ERR_IS_OK(strcmp_s((const char*)ctx->request_params->method, sizeof(ctx->request_params->method), HTTP_REQ_PATCH, &str_operation_ret_status)))
        && !str_operation_ret_status))
    {
        json_item = VWSS_UTIL_InitSystemUtilJson(&sysutil_ctx, (char*)ctx->request_params->payload);
        if (json_item)
        {
            if ((ERR_IS_OK(strcmp_s((const char*)ctx->request_params->method, sizeof(ctx->request_params->method), HTTP_REQ_PUT, &str_operation_ret_status)))
            && !str_operation_ret_status)
            {
                if (f_ref_handle_put_req[ctx->ref_devices_req_type].payload_parser)
                    sys_status = f_ref_handle_put_req[ctx->ref_devices_req_type].payload_parser(json_item, ctx);
            }
            else if((ERR_IS_OK(strcmp_s((const char*)ctx->request_params->method, sizeof(ctx->request_params->method), HTTP_REQ_POST, &str_operation_ret_status)))
            && !str_operation_ret_status)
            {
                payload_parse_max = NELEMENTS(f_ref_handle_post_req);

                for (payload_parse_idx = 0;
                    payload_parse_idx < payload_parse_max;
                    payload_parse_idx++)
                {
                    if (f_ref_handle_post_req[payload_parse_idx].payload_parser &&
                        f_ref_handle_post_req[payload_parse_idx].req_type == ctx->ref_devices_req_type)
                    {
                        sys_status = f_ref_handle_post_req[payload_parse_idx].payload_parser(json_item, ctx);
                    }
                }
            }
            else if((ERR_IS_OK(strcmp_s((const char*)ctx->request_params->method, sizeof(ctx->request_params->method), HTTP_REQ_PATCH, &str_operation_ret_status)))
                && !str_operation_ret_status)
            {
                payload_parse_max = NELEMENTS(f_ref_handle_patch_req);
                for (payload_parse_idx = 0;
                    payload_parse_idx < payload_parse_max;
                    payload_parse_idx++)
                {
                    if (f_ref_handle_patch_req[payload_parse_idx].payload_parser &&
                        f_ref_handle_patch_req[payload_parse_idx].req_type == ctx->ref_devices_req_type)
                    {
                        sys_status = f_ref_handle_patch_req[payload_parse_idx].payload_parser(json_item, ctx);
                    }
                }
            }
            else
            {
                VWSS_LOG_ERROR(("Invalid Method.."));
            }
        }
        else
        {
    #ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
            if (ctx->ref_devices_req_type == REF_DEVICES_REQ_TYPE_SETTINGS_NETWORK_WIFI_ACCESS_POINTS)
            {
                sys_status =  VWSS_API_STATUS_OK;
            }
            else
    #endif
            {
                if ((ctx->ref_devices_req_type == REF_DEVICES_REQ_TYPE_SETTINGS_DCSS_LNB) ||
                    (ctx->ref_devices_req_type == REF_DEVICES_REQ_TYPE_PLAY_SESSIONS) ||
                    (ctx->ref_devices_req_type == REF_DEVICES_REQ_TYPE_SPECIFIC_PLAY_SESSION) ||
#ifdef FEATURE_BLUETOOTH
                    (ctx->ref_devices_req_type == REF_DEVICES_REQ_TYPE_SETTINGS_BLUETOOTH_SCANNING) ||
                    (ctx->ref_devices_req_type == REF_DEVICES_REQ_TYPE_SETTINGS_BLUETOOTH_PAIR) ||
                    (ctx->ref_devices_req_type == REF_DEVICES_REQ_TYPE_SETTINGS_BLUETOOTH_CONNECT) ||
#endif
                    (ctx->ref_devices_req_type == REF_DEVICES_REQ_TYPE_PLAY_SESSION_KEEPALIVE) ||
                    (ctx->ref_devices_req_type == REF_DEVICES_REQ_TYPE_DEVICE_STATUS_RTN_STATUS))
                {
                    sys_status = VWSS_API_STATUS_OK;
                }
                else
                {
                    sys_status = VWSS_API_STATUS_INVALID_PARAMETER;
                }
            }
        }
    }

Exit:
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

static SYSTEM_STATUS ParseQuery(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    switch (ctx->ref_devices_req_type)
    {
    case REF_DEVICES_REQ_TYPE_SETTINGS_ENTRY_POINTS:
        sys_status = ParseEntryPointsQuery(ctx);
        break;
    case REF_DEVICES_REQ_TYPE_PLAY_SESSIONS:
        sys_status = ParsePlaySessionsQuery(ctx);
        break;
    case REF_DEVICES_REQ_TYPE_SPECIFIC_PLAY_SESSION:
        sys_status = ParseSpecificPlaySessionQuery(ctx);
        break;
#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
    case REF_DEVICES_REQ_TYPE_SETTINGS_NETWORK_WIFI_ACCESS_POINTS:
        sys_status = ParseWifiAccessPointParamsQuery(ctx);
        break;
    case REF_DEVICES_REQ_TYPE_SETTINGS_NETWORK_WIFI:
        sys_status = ParseWifiParamsQuery(ctx);
        break;
#endif /*FEATURE_WIFI_USB_CLIENT_SUPPORT*/
#ifdef FEATURE_BLUETOOTH
    case REF_DEVICES_REQ_TYPE_SETTINGS_BLUETOOTH_SCANNING:
        sys_status = ParseBluetoothScanParamsQuery(ctx);
        break;
    case REF_DEVICES_REQ_TYPE_SETTINGS_BLUETOOTH_CONNECT:
        sys_status = ParseBluetoothConnectParamsQuery(ctx);
        break;
#endif /*FEATURE_BLUETOOTH*/
     case REF_DEVICES_REQ_TYPE_AD_DIAGNOSTICS:
        sys_status = ParseAdParamsQuery(ctx);
        break;
    case REF_DEVICES_REQ_TYPE_FRONTEND_CONFIGURATION:
        sys_status = ParseFrontendConfigurationParamsQuery(ctx);
        break;
    default:
        /* No other request type has query parameter */
        break;
    }

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}

static SYSTEM_STATUS ParseEntryPointsQuery(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_INVALID_PARAMETER;
    const UBYTE *param_name = NULL;
    const UBYTE *param_value = NULL;
    USHORT param_name_len = 0;
    USHORT param_value_len = 0;
    USHORT query_offset = 0;
    int safec_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    if(ctx->request_params->query != NULL && (ctx->request_params->query_length > 1))
    {
        VWS_UTIL_ParseRestfulQueryString(ctx->request_params->query, ctx->request_params->query_length,
                                                &query_offset,
                                                &param_name, &param_name_len,
                                                &param_value, &param_value_len);

        VWSS_LOG_INFO(("Process parameter len=%u, name=\"%s\","
                                                "value_len=%u, value=\"%s\"",
                                                param_name_len,
                                                param_name,
                                                param_value_len,
                                                param_value));

        if( param_value && param_value_len && param_name && param_name_len )
        {
            if (REF_IS_PARAM_PRESENT(param_name, REF_DEVICES_SETTINGS_ENTRY_POINTS_SOURCE,
                    param_name_len, safec_ret_status))
            {
                if (REF_IS_PARAM_PRESENT(param_value, REF_DEVICES_SETTINGS_ENTRY_POINTS_SOURCE_NIT,
                        param_value_len, safec_ret_status))
                {
                    ctx->query_params.entry_points_params.retrieval_source = REF_DEVICES_ENTRYPOINTS_SOURCE_NIT;
                    sys_status = VWSS_API_STATUS_OK;
                    VWSS_LOG_INFO(("Source NIT"));
                }
                else if (REF_IS_PARAM_PRESENT(param_value, REF_DEVICES_SETTINGS_ENTRY_POINTS_SOURCE_STORAGE,
                            param_value_len, safec_ret_status))
                {
                    ctx->query_params.entry_points_params.retrieval_source = REF_DEVICES_ENTRYPOINTS_SOURCE_STORAGE;
                    sys_status = VWSS_API_STATUS_OK;
                    VWSS_LOG_INFO(("Source STORAGE"));
                }
                else
                {
                    VWSS_LOG_ERROR(("Unsupported source [%s]", param_value));
                }
            }
            else
            {
                VWSS_LOG_WARN(("Unsupported parameter len=%d, name=\"%s\"",
                param_name_len, param_name));
            }
        }
    }
    else
    {
        VWSS_LOG_ERROR(("No query params passed. Source will default to storage"));
        ctx->query_params.entry_points_params.retrieval_source = REF_DEVICES_ENTRYPOINTS_SOURCE_STORAGE;
        sys_status = VWSS_API_STATUS_OK;
    }
    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}

static SYSTEM_STATUS ParsePlaySessionsQuery(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_OK;
    SYSTEM_STATUS dp_status = DP_API_STATUS_OK;
    BOOLEAN is_mandatory_param_present = FALSE;
    BOOLEAN is_internal_server_error = FALSE;
    const UBYTE *param_name = NULL, *param_value = NULL;
    USHORT param_name_len = 0,param_value_len = 0,query_offset = 0;
    SP_REF_DEVICES_PLAY_SESSIONS_POST_PARAMS *play_session_post_param = NULL;
    ULONG program_id = 0;
    USHORT pseudo_ch = 0;
    DBP_DB_TYPE type = PVRDB_DB_TYPE_PLANNER;

    VWSS_LOG_FN_ENTRY();

    if(ctx->request_params->query != NULL && (ctx->request_params->query_length > 1))
    {
        query_offset = 0;
        play_session_post_param = &ctx->query_params.play_session_post_param;
        do
        {
            DPA_JSON_UTIL_ParseRestfulQueryString(ctx->request_params->query, ctx->request_params->query_length,
                                                    &query_offset,
                                                    &param_name, &param_name_len,
                                                    &param_value, &param_value_len);

            VWSS_LOG_INFO(("Process parameter len=%u, name=\"%s\","
                                                    "value_len=%u, value=\"%s\"",
                                                    param_name_len,
                                                    param_name,
                                                    param_value_len,
                                                    param_value));

            if( param_value && param_value_len && param_name && param_name_len )
            {
                if ((IS_PARAM_PRESENT(param_name, REF_DEVICES_PLAY_SESSION_QUERY_PARAM_CHANNEL_ID, param_name_len)) &&
                                        (param_value_len < MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN))
                {
                    if(ERR_IS_NOTOK(strncpy_s((char *)play_session_post_param->channel_id,
                        sizeof(play_session_post_param->channel_id), (const char *)param_value, param_value_len)))
                    {
                        is_internal_server_error = true;
                        break;
                    }
                    VWSS_UTIL_UnescapeString((UBYTE *)&play_session_post_param->channel_id,&param_value_len);
                    play_session_post_param->channel_id[param_value_len] = '\0';
                    play_session_post_param->req_type = PLAY_SESSION_REQUEST_TYPE_LIVE_STREAMING;
                    is_mandatory_param_present = TRUE;
                    /*  this functionality to check if its present in DB or not */
                     if ((DP_API_STATUS_OK != DPPService_API_GetLCNByServiceID((char *)play_session_post_param->channel_id,
                        &pseudo_ch)) || (pseudo_ch == 0))
                     {
                        dp_status = DP_API_STATUS_SUCCESS_NO_DATA;
                     }
                    VWSS_LOG_INFO(("Process parameter::channelId[%s] dp_status [%d]\n",
                        play_session_post_param->channel_id, dp_status));
                }
                else if ((IS_PARAM_PRESENT(param_name, REF_DEVICES_PLAY_SESSION_QUERY_PARAM_INSTANCE_ID, param_name_len)) &&
                            (param_value_len < MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN))
                {
                    if(ERR_IS_NOTOK(strncpy_s((char *)play_session_post_param->instance_id,
                        sizeof(play_session_post_param->instance_id), (const char *)param_value, param_value_len)))
                    {
                        is_internal_server_error = true;
                        break;
                    }
                    VWSS_UTIL_UnescapeString((UBYTE *)&play_session_post_param->instance_id,&param_value_len);
                    play_session_post_param->instance_id[param_value_len] = '\0';
                    play_session_post_param->req_type = PLAY_SESSION_REQUEST_TYPE_RECORDED_CONTENT_STREAMING;
                    is_mandatory_param_present = TRUE;
                    sscanf((const char *)(&play_session_post_param->instance_id[PLAY_SESSION_RECORDED_CONTENT_STREAMING_PLAY_ID_START_INDEX]),"%lu",&program_id);

                    /* Apart from returning the DB type this function also validates instance id by checking if its present in DB or not */
                    dp_status = DPA_JSON_REF_GetDBTypeFromInstanceID(program_id, (SHORT *)&type);
                    if((dp_status == DP_API_STATUS_OK) && (type == PVRDB_DB_TYPE_TRANSCODE))
                    {
                        play_session_post_param->req_type = PLAY_SESSION_REQUEST_TYPE_TRANSFER;
                    }
                    VWSS_LOG_INFO(("Process parameter::instanceId[%s]",play_session_post_param->instance_id));
                }
                else if (IS_PARAM_PRESENT(param_name, REF_DEVICES_PLAY_SESSION_QUERY_PARAM_START_POSITION, param_name_len))
                {
                    sscanf((const char *)param_value,"%d", (int *)&play_session_post_param->start_position);
                    VWSS_LOG_INFO(("Process parameter::startingPosition[%ld]",play_session_post_param->start_position));
                }
                else if ((IS_PARAM_PRESENT(param_name, REF_DEVICES_PLAY_SESSION_QUERY_PARAM_AUDIO_LANGUAGES, param_name_len)) &&
                            (param_value_len < PLAY_SESSIONS_POST_PARAMS_MAX_AUDIO_LANGUAGES_LENGTH))
                {
                    if(ERR_IS_NOTOK(strncpy_s((char *)play_session_post_param->audio_langs,
                        sizeof(play_session_post_param->audio_langs), (const char *)param_value, param_value_len)))
                    {
                        is_internal_server_error = true;
                        break;
                    }
                    play_session_post_param->audio_langs[param_value_len] = '\0';
                    VWSS_LOG_INFO(("Process parameter::audio_lang[%s]",play_session_post_param->audio_langs));
                }
                else if ((IS_PARAM_PRESENT(param_name, REF_DEVICES_PLAY_SESSION_QUERY_PARAM_SUBTITLE_LANGUAGES, param_name_len)) &&
                            (param_value_len < PLAY_SESSIONS_POST_PARAMS_MAX_SUBTITLE_LANGUAGES_LENGTH))
                {
                    if(ERR_IS_NOTOK(strncpy_s((char *)play_session_post_param->subtitle_langs,
                        sizeof(play_session_post_param->subtitle_langs), (const char *)param_value, param_value_len)))
                    {
                        is_internal_server_error = true;
                        break;
                    }
                    play_session_post_param->subtitle_langs[param_value_len] = '\0';
                    VWSS_LOG_INFO(("Process parameter::subtitle_lang[%s]",play_session_post_param->subtitle_langs));
                }
                else if ((IS_PARAM_PRESENT(param_name, REF_DEVICES_PLAY_SESSION_QUERY_PARAM_TRANSCODE_PROFILE, param_name_len)) &&
                            (param_value_len < VWS_MAX_URI_LEN))
                {
                    if(ERR_IS_NOTOK(strncpy_s((char *)play_session_post_param->transcode_profile,
                        sizeof(play_session_post_param->transcode_profile), (const char *)param_value, param_value_len)))
                    {
                        is_internal_server_error = true;
                        break;
                    }
                    play_session_post_param->transcode_profile[param_value_len] = '\0';
                    VWSS_LOG_INFO(("Process parameter::transcode_profile[%s]",play_session_post_param->transcode_profile));
                }
                else if ((IS_PARAM_PRESENT(param_name, REF_DEVICES_PLAY_SESSION_QUERY_PARAM_NETWORK_TYPE, param_name_len)) &&
                            (param_value_len < PLAY_SESSIONS_POST_PARAMS_MAX_NETWORK_TYPE_LENGTH))
                {
                    if(ERR_IS_NOTOK(strncpy_s((char *)play_session_post_param->network_type,
                        sizeof(play_session_post_param->network_type), (const char *)param_value, param_value_len)))
                    {
                        is_internal_server_error = true;
                        break;
                    }
                    play_session_post_param->network_type[param_value_len] = '\0';
                    VWSS_LOG_INFO(("Process parameter::network_type[%s]",play_session_post_param->network_type));
                }
                else if (IS_PARAM_PRESENT(param_name, REF_DEVICES_PLAY_SESSION_QUERY_PARAM_IS_IN_HOME, param_name_len))
                {
                    sscanf((const char *)param_value,"%d", (int *)&play_session_post_param->is_in_home);
                    VWSS_LOG_INFO(("Process parameter::is_in_home[%d]",play_session_post_param->is_in_home));
                }
                else
                {
                    VWSS_LOG_WARN(("Unsupported parameter len=%d, name=\"%s\"",
                    param_name_len, param_name));
                    sys_status = VWSS_API_STATUS_INVALID_PARAMETER;
                    break;
                }
            }
            else
            {
                VWSS_LOG_WARN(("Unsupported parameters name "));
                sys_status = VWSS_API_STATUS_INVALID_PARAMETER;
                break;
            }
        }while (query_offset + 1 < ctx->request_params->query_length);

        if(is_mandatory_param_present == FALSE)
        {
            sys_status = VWSS_API_STATUS_CHANNEL_OR_INSTANCE_ID_MISSING;
        }

        if(dp_status == DP_API_STATUS_SUCCESS_NO_DATA)
        {
            sys_status = (play_session_post_param->req_type == PLAY_SESSION_REQUEST_TYPE_LIVE_STREAMING)?
                                                                    VWSS_API_STATUS_CHANNEL_ID_NOT_AVAILABLE:
                                                                    VWSS_API_STATUS_INSTANCE_ID_NOT_AVAILABLE;
        }

#ifdef ENABLE_MEDIA_GATEWAY
        if (FALSE == IsValidTranscodeProfileID(program_id, play_session_post_param))
        {
            sys_status = VWSS_API_STATUS_INVALID_TRANSCODING_PROFILE;
        }
#endif /*ENABLE_MEDIA_GATEWAY*/

        if(is_internal_server_error)
        {
            sys_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
    }
    else
    {
        VWSS_LOG_ERROR(("ParsePlaySessionsQuery failed.."));
        sys_status = VWSS_API_STATUS_INVALID_PARAMETER;
    }

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}

static SYSTEM_STATUS ParseSpecificPlaySessionQuery(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_OK;
    const UBYTE *param_name = NULL, *param_value = NULL;
    USHORT param_name_len = 0,param_value_len = 0,query_offset = 0;
    SP_REF_DEVICES_SPECIFIC_PLAY_SESSIONS_DELETE_PARAMS *play_session_delete_param = NULL;

    VWSS_LOG_FN_ENTRY();
    ctx->query_params.specific_play_session_delete_param.is_valid_play_position= FALSE;
    /* assigned to -1 so as to differentiate >= 0 if passed from CD then it has to be stored into catalog through hnsm */
    if(ctx->request_params->query != NULL && (ctx->request_params->query_length > 1))
    {
        query_offset = 0;
        play_session_delete_param = &ctx->query_params.specific_play_session_delete_param;
        do
        {
            DPA_JSON_UTIL_ParseRestfulQueryString(ctx->request_params->query, ctx->request_params->query_length,
                                                    &query_offset,
                                                    &param_name, &param_name_len,
                                                    &param_value, &param_value_len);

            VWSS_LOG_INFO(("Process parameter len=%u, name=\"%s\","
                                                    "value_len=%u, value=\"%s\"",
                                                    param_name_len,
                                                    param_name,
                                                    param_value_len,
                                                    param_value));

            if( param_value && param_value_len && param_name && param_name_len )
            {
                if (IS_PARAM_PRESENT(param_name, REF_DEVICES_PLAY_SESSION_QUERY_PARAM_LAST_PLAYED_POSITION, param_name_len))
                {
                    sscanf((const char *)param_value,"%ld", &play_session_delete_param->play_position);
                    ctx->query_params.specific_play_session_delete_param.is_valid_play_position= TRUE;
                    VWSS_LOG_INFO(("Process parameter::playPosition[%lx]secs",play_session_delete_param->play_position));
                }
                else
                {
                    VWSS_LOG_WARN(("Unsupported parameter len=%d, name=\"%s\"",
                    param_name_len, param_name));
                    sys_status = VWSS_API_STATUS_INVALID_PARAMETER;
                    break;
                }
            }
            else
            {
                VWSS_LOG_WARN(("Unsupported parameters name "));
                sys_status = VWSS_API_STATUS_INVALID_PARAMETER;
                break;
            }
        }while (query_offset + 1 < ctx->request_params->query_length);
    }
    else
    {
        VWSS_LOG_ERROR(("ParseSpecificPlaySessionsQuery didnt find any query params.."));
        sys_status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}

static SYSTEM_STATUS InitialiseRefDevicesContext(SP_REF_DEVICES_CONTEXT *ctx)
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

static SYSTEM_STATUS Terminate_Ref_Devices_Context(SP_REF_DEVICES_CONTEXT *ctx)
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

static SYSTEM_STATUS ParsePlayoutMainParam(SYSTEMUTIL_JSON_Item json_item,SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    do
    {
        sys_status = VWSS_UTIL_GetStringValueFromJSON(json_item, JSON_REF_DEVICES_PLAYOUT_MAIN_PUT_PARAMS_INSTANCEID,
                                                     (char *)&ctx->payload_params.playout_main_put_param.instance_id,
                                                     MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            VWSS_LOG_ERROR(("Failed to get instance id: %d", sys_status));
            break;
        }

        VWSS_LOG_INFO(( "instance id  %s", ctx->payload_params.playout_main_put_param.instance_id));

        sys_status = VWSS_UTIL_GetTypeSafeItemValueFromJSON(json_item, JSON_REF_DEVICES_PLAYOUT_MAIN_PUT_PARAMS_POSITION,
                                                    (UBYTE*)&ctx->payload_params.playout_main_put_param.position,
                                                    SYSTEMUTIL_JSON_ITEM_TYPE_NUMBER);

        if(VWSS_API_STATUS_MANDATORY_PARAM_MISSING == sys_status)
        {
            VWSS_LOG_WARN(("position property was not supplied, using default value"));
            ctx->payload_params.playout_main_put_param.position = 0;
            sys_status = VWSS_API_STATUS_OK;
        }
        else if(SYSTEM_STATUS_IS_OK(sys_status) && ctx->payload_params.playout_main_put_param.position < 0 )
        {
            VWSS_LOG_ERROR(("invalid 'position' value: [%ld]", ctx->payload_params.playout_main_put_param.position));
            sys_status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
        }

        VWSS_LOG_INFO(("position [%ld]",ctx->payload_params.playout_main_put_param.position));

    }while(0);

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;

}

static SYSTEM_STATUS ParseSpeedValue(SYSTEMUTIL_JSON_Item json_item,SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_OK;
    errno_t       safec_status = EOK;
    char          speed[VWS_TEMP_STRING_LENGTH_32B] = {0};/*to extract speed from payload*/
    char          speed_subStr[VWS_TEMP_STRING_LENGTH_64B] = {0};/*to search for :%s: pattern in 'allowed' and 'supported' speed strings*/
    char          *sub_string = NULL;/*required for strstr_s*/
    int           count = 0;

    VWSS_LOG_FN_ENTRY();

    do
    {
        sys_status = VWSS_UTIL_GetStringValueFromJSON(json_item, JSON_STRING_PLAYBACK_SPEED,
                     (void *)speed, VWS_TEMP_STRING_LENGTH_32B);

        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            VWSS_LOG_ERROR(("Failed to get 'playbackSpeed'status :[0x%x]", sys_status));
            break;
        }
        VWSS_LOG_INFO(("playbackSpeed:[%s]", speed));

        /*check if passed playback speed is syntactically correct and convert it to decimal value*/
        if(!strnlen_s(speed,VWS_TEMP_STRING_LENGTH_32B) || !SYSTEM_STATUS_IS_OK(sys_status = CalculateSpeed((char *)speed,
                                              strnlen_s(speed,VWS_TEMP_STRING_LENGTH_32B),
                                              &ctx->payload_params.playout_main_put_param.speed)))
        {
            VWSS_LOG_ERROR(("invalid playbackSpeed [%s], len [%d] passed by client.",speed,strnlen_s(speed,VWS_TEMP_STRING_LENGTH_32B)));
            sys_status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
        }

        if(!(count = sprintf(speed_subStr,VWSS_SPEED_SEARCH_PATTERN,speed)) || count >= VWS_TEMP_STRING_LENGTH_64B)
        {
            VWSS_LOG_ERROR(("sprintf failed.count [%d]",count));
            sys_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        /*check if playback speed is defined in specification*/
        if (EINVAL == (safec_status = strstr_s((char *)ALLOWED_PLAYBACK_SPEEDS,
                                strnlen_s(ALLOWED_PLAYBACK_SPEEDS,
                                VWS_CFG_MAX_STRING_LEN),
                                (const char *)speed_subStr,
                                VWS_TEMP_STRING_LENGTH_64B,
                                &sub_string)))
        {
            VWSS_LOG_ERROR(("strstr_s failed [%d]", safec_status));
            sys_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }
        else if(EOK != safec_status)
        {
            VWSS_LOG_ERROR(("[%s] is not allowed. Refer playerSpeed schema for allowed values", speed));
            sys_status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
        }

        /*Read and cache supported playback speeds for this target from confif file.*/
        if(!strnlen_s((const char *) f_supported_playback_speeds,VWS_CFG_MAX_STRING_LEN))
        {
            if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_CMN_ReadConfiguration(VWSS_SP_REF_DEVICES_PLAYBACK_CONFIG_FILE,
                                          &f_supported_playback_speeds_cfg,
                                          1)))
            {
                if (VWS_STATUS_SETTING_NOT_FOUND == sys_status)
                {/*No configuration supplied for this target, assuming no trick mode support.*/
                    sys_status = VWSS_API_STATUS_FORBIDDEN_NOT_SUPPORTED;
                    VWSS_LOG_ERROR(("This target does not support any trick modes."));
                }
                else
                {
                    VWSS_LOG_ERROR(("Error in reading configuration [0x%x] for [%s]",sys_status,VWSS_SP_REF_DEVICES_PLAYBACK_CONFIG_FILE));
                    sys_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                }
                break;
            }
            f_supported_speeds_length = strnlen_s((const char *) f_supported_playback_speeds,VWS_CFG_MAX_STRING_LEN);
            VWSS_LOG_INFO(("supported speeds for this target [%s] length [%d]",f_supported_playback_speeds,f_supported_speeds_length));
        }

        /*check for supported playback speeds for this target.*/
        if (EINVAL == (safec_status = strstr_s(f_supported_playback_speeds,
                                               f_supported_speeds_length,
                                               (const char *)speed_subStr,VWS_TEMP_STRING_LENGTH_64B,
                                               &sub_string)))
        {
            VWSS_LOG_ERROR(("strstr_s failed [%d]", safec_status));
            sys_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }
        else if(EOK != safec_status)
        {
            VWSS_LOG_ERROR(("[%s] is not supported by this target. If this is a supported speed, add it to [%s]",
                            speed,VWSS_SP_REF_DEVICES_PLAYBACK_CONFIG_FILE));
            sys_status = VWSS_API_STATUS_FORBIDDEN_NOT_SUPPORTED;
            break;
        }
    }while(0);

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}

static SYSTEM_STATUS ParsePositionValue(SYSTEMUTIL_JSON_Item json_item,SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    do
    {
        sys_status = VWSS_UTIL_GetTypeSafeItemValueFromJSON(json_item, JSON_STRING_POSITION,
                     (void *)&ctx->payload_params.playout_main_put_param.position, SYSTEMUTIL_JSON_ITEM_TYPE_NUMBER);

        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            VWSS_LOG_ERROR(("Failed to get 'position' status : [%d]", sys_status));
            break;
        }

        if(ctx->payload_params.playout_main_put_param.position < 0 )
        {
            VWSS_LOG_ERROR(("invalid 'position' value: [%ld]", ctx->payload_params.playout_main_put_param.position));
            sys_status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
        }

        VWSS_LOG_INFO(("position : [%ld]", ctx->payload_params.playout_main_put_param.position));

    }while(0);

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;

}

static SYSTEM_STATUS ParseVolumeMuteLevel(SYSTEMUTIL_JSON_Item json_item,SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    do
    {
        sys_status = VWSS_UTIL_GetTypeSafeItemValueFromJSON(json_item, JSON_STRING_VOLUMELEVEL,
                     (LONG*)&ctx->payload_params.playout_main_put_param.volume_level, SYSTEMUTIL_JSON_ITEM_TYPE_NUMBER);

        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            VWSS_LOG_ERROR(("Failed to get '%s' status : [%d]",JSON_STRING_VOLUMELEVEL, sys_status));
            break;
        }
        VWSS_LOG_INFO(( "'%s' : [%ld]",JSON_STRING_VOLUMELEVEL, ctx->payload_params.playout_main_put_param.volume_level));

        sys_status = VWSS_UTIL_GetBooleanValueFromJSON(json_item, JSON_STRING_MUTE, (uint8_t*)&ctx->payload_params.playout_main_put_param.mute);

        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            VWSS_LOG_ERROR(("Failed to get '%s' status: [%d]",JSON_STRING_MUTE,sys_status));
            break;
        }

        VWSS_LOG_INFO(("'%s' : [%d]",JSON_STRING_MUTE,ctx->payload_params.playout_main_put_param.mute));

    }while(0);

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;

}

static SYSTEM_STATUS ParseAudioTrack(SYSTEMUTIL_JSON_Item json_item,SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_OK;
    char          audio_track_id_buffer[VWS_TEMP_STRING_LENGTH_8B] = {0};/*to extract speed from payload*/

    VWSS_LOG_FN_ENTRY();

    do
    {
        sys_status = VWSS_UTIL_GetStringValueFromJSON(json_item, JSON_STRING_FIELD_AUDIO_ID,
                     (void *)audio_track_id_buffer, VWS_TEMP_STRING_LENGTH_8B);

        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            VWSS_LOG_ERROR(("Failed to get 'audio_track_id'status :[0x%x]", sys_status));
            break;
        }
        VWSS_LOG_INFO(("audioTrackId:[%s]", audio_track_id_buffer));

        /*check if passed playback speed is syntactically correct and convert it to decimal value*/
        if(!strnlen_s(audio_track_id_buffer,VWS_TEMP_STRING_LENGTH_8B))
        {
            VWSS_LOG_ERROR(("invalid audio_track_id [%s], len [%d] passed by client.",audio_track_id_buffer,strnlen_s(audio_track_id_buffer,VWS_TEMP_STRING_LENGTH_8B)));
            sys_status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
        }

        ENGAPIAppbaseAtoi((UBYTE *)&(audio_track_id_buffer), (ULONG *)&ctx->payload_params.playout_main_put_param.audio_track_id);

        sys_status = VWSS_UTIL_GetBooleanValueFromJSON(json_item, JSON_STRING_FIELD_AUDIO_ENABLED, (uint8_t*)&ctx->payload_params.playout_main_put_param.enabled);

        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            VWSS_LOG_ERROR(("Failed to get '%s' status: [%d]",JSON_STRING_FIELD_AUDIO_ENABLED,sys_status));
            break;
        }
        VWSS_LOG_INFO(("'%s' : [%d]",JSON_STRING_FIELD_AUDIO_ENABLED,ctx->payload_params.playout_main_put_param.enabled));
    }while(0);

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}

static SYSTEM_STATUS ParseTextTrack(SYSTEMUTIL_JSON_Item json_item,SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_OK;
    int           str_operation_ret_status = EOK;
    char          track_id_buffer[VWS_TEMP_STRING_LENGTH_8B] = {0};
    char          track_mode_buffer[VWS_TEMP_STRING_LENGTH_16B] = {0};

    VWSS_LOG_FN_ENTRY();

    do
    {
        sys_status = VWSS_UTIL_GetStringValueFromJSON(json_item, JSON_STRING_FIELD_TEXT_TRACK_MODE,
                     (void *)track_mode_buffer, VWS_TEMP_STRING_LENGTH_16B);

        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            VWSS_LOG_ERROR(("Failed to get 'text_track_id'status :[0x%x]", sys_status));
            break;
        }
        VWSS_LOG_INFO(("textTrackMode:[%s]", track_mode_buffer));

        if (ERR_IS_OK(strcmp_s(JSON_REF_DEVICE_SUBTITLE_SHOWING, sizeof(JSON_REF_DEVICE_SUBTITLE_SHOWING),
            (const char*)track_mode_buffer, &str_operation_ret_status)) && (0 == str_operation_ret_status))
        {
            ctx->payload_params.playout_main_put_param.text_track_mode = JSON_REF_DEVICE_SUBTITLE_SHOWING;

            sys_status = VWSS_UTIL_GetStringValueFromJSON(json_item, JSON_STRING_FIELD_TEXT_TRACK_ID,
                         (void *)track_id_buffer, VWS_TEMP_STRING_LENGTH_8B);

            if (!SYSTEM_STATUS_IS_OK(sys_status))
            {
                VWSS_LOG_ERROR(("Failed to get 'text_track_id'status :[0x%x]", sys_status));
                break;
            }
            VWSS_LOG_INFO(("textTrackId:[%s]", track_id_buffer));

            if(!strnlen_s(track_id_buffer,VWS_TEMP_STRING_LENGTH_8B))
            {
                VWSS_LOG_ERROR(("invalid text_track_id [%s], len [%d] passed by client.",track_id_buffer,strnlen_s(track_id_buffer,VWS_TEMP_STRING_LENGTH_8B)));
                sys_status = VWSS_API_STATUS_INVALID_PARAMETER;
                break;
            }

            ENGAPIAppbaseAtoi((UBYTE *)&(track_id_buffer), (ULONG *)&ctx->payload_params.playout_main_put_param.text_track_id);
        }
        else
        {
            ctx->payload_params.playout_main_put_param.text_track_mode = JSON_REF_DEVICE_SUBTITLE_DISABLED;
        }
    } while(0);

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}

static SYSTEM_STATUS ParseControlkeyPayload(SYSTEMUTIL_JSON_Item json_item,SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_OK;
    UBYTE key_code[10] = {0};
    VWSS_LOG_FN_ENTRY();

    do
    {
        sys_status = VWSS_UTIL_GetItemValueFromJSON(json_item, "messagetype", (UBYTE*)&ctx->payload_params.control_key.message_type);

        /*Message_type for Key event is 4*/
        if ( (sys_status != VWSS_API_STATUS_OK) || (ctx->payload_params.control_key.message_type != VWSS_KEY_MSG_TYPE) )
        {
            VWSS_LOG_ERROR(("ParseControlkeyPayload. Failed to get messagetype: %d\n", sys_status));
            sys_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            break;
        }

        VWSS_LOG_INFO(( "ParseControlkeyPayload.messagetype: %d\n", ctx->payload_params.control_key.message_type));

        sys_status = VWSS_UTIL_GetItemValueFromJSON(json_item, "down-flag", (UBYTE*)&ctx->payload_params.control_key.down_flag);

        if (sys_status != VWSS_API_STATUS_OK)
        {
            VWSS_LOG_ERROR(("ParseControlkeyPayload.messagetype. Failed to get down-flag string: %d\n", sys_status));
            sys_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            break;
        }

        VWSS_LOG_INFO(("ParseControlkeyPayload.down_flag: %d\n",ctx->payload_params.control_key.down_flag));

        sys_status = VWSS_UTIL_GetItemValueFromJSON(json_item, "key", key_code);
        sscanf((const char *)key_code, "%x",&ctx->payload_params.control_key.key_val);

        if (sys_status != VWSS_API_STATUS_OK)
        {
            VWSS_LOG_ERROR(("ParseControlkeyPayload.key  Failed to get format string: %d\n", sys_status));
            sys_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            break;
        }

        VWSS_LOG_INFO(("ParseControlkeyPayload.key: %d\n", ctx->payload_params.control_key.key_val));

    }while(0);


    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}

static SYSTEM_STATUS CalculateSpeed(char * speed_string, UBYTE speed_string_len, LONG *speed_value)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    LONG          speed = VWSS_SPEED_DECIMAL_VALUE_1X;
    LONG          speed_part = 0;
    UBYTE         count = 0;
    char          num[SPEED_MAX_ARRAY_SIZE+1] = {'\0'};
    UBYTE         num_count = 0;
    UBYTE         denominator = 0;

    VWSS_LOG_FN_ENTRY();

    do{
        if(speed_string[count] == '-' && !count)
        {/*- must be the first charecter.*/
            speed = -speed;
        }
        else if(speed_string[count] >= '0' && speed_string[count] <= '9'
                && num_count < SPEED_MAX_ARRAY_SIZE)
        {
            num[num_count]=speed_string[count];
            if(SPEED_MAX_ARRAY_SIZE -1 == num_count || speed_string_len - 1 == count)
            {
                num[num_count+1]='\0';
                speed_part = atoi(num);
                if(denominator && !speed_part)
                {
                    VWSS_LOG_ERROR(("attempting to divide by zero"));
                    status = VWSS_API_STATUS_INVALID_PARAMETER;
                }
                else if(denominator)
                {
                    speed = speed/speed_part;
                }
                else
                {
                    speed = speed * speed_part;
                }
            }
            num_count++;/*to read the next digit.*/
        }
        else if((speed_string[count] == '/'))
        {
            num_count = 0;
            if(++denominator > 1)
            {/*only one '/' charecter.allowed.*/
                status = VWSS_API_STATUS_INVALID_PARAMETER;
            }
        }
        else
        {
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            VWSS_LOG_ERROR(("invalid charecter [%c], count [%d], denominarot count [%d], num_count [%d]",
                            speed_string[count],count,denominator,num_count));
        }
    }while(SYSTEM_STATUS_IS_OK(status)
                    && count < speed_string_len
                    && speed_string[++count] != '\0');

    if(VWSS_API_STATUS_OK == status)
    {
        *speed_value = speed;
        VWSS_LOG_INFO(("speed [%ld]",speed));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}
#ifdef ENABLE_MEDIA_GATEWAY
static BOOLEAN IsValidTranscodeProfileID(ULONG instance_id , SP_REF_DEVICES_PLAY_SESSIONS_POST_PARAMS *play_session_param)
{
    BOOLEAN is_valid = FALSE;
    ULONG profile_id = 0;
    int str_operation_ret_status = EOK;
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_OK;
    UBYTE profile_name[VWSS_TRANSCODER_PROFILE_NAME_MAX_LENGTH] = {0};

    VWSS_LOG_FN_ENTRY();

    /*For Live and Content streaming Transcoding profile is manadatory*/
    if ((play_session_param->req_type == PLAY_SESSION_REQUEST_TYPE_LIVE_STREAMING) ||
        (play_session_param->req_type == PLAY_SESSION_REQUEST_TYPE_RECORDED_CONTENT_STREAMING))
    {
        is_valid = VWSS_TRANSCODE_IsValidTranscoderProfile(play_session_param->transcode_profile);
    }
    else if (play_session_param->req_type == PLAY_SESSION_REQUEST_TYPE_TRANSFER)
    {
        do
        {
            if(!SYSTEM_STATUS_IS_OK(sys_status = DPA_JSON_REF_GetTranscodeProfileFromInstanceID(instance_id, &profile_id)))
            {
                VWSS_LOG_ERROR(("Fetching profile id from program id [%lu] sys_status [%d]", instance_id, sys_status));
                break;
            }
            if(!SYSTEM_STATUS_IS_OK(sys_status = VWSS_TRANSCODE_GetTranscodeProfileName(profile_id, profile_name)))
            {
               VWSS_LOG_ERROR(("Fetching profile name sys_status [%d]", sys_status));
               break;
            }

             /*For transfer , if transcoding profile is present , validate it with profile preset in DB
              if transcoding profile is not present, take it from db and put in profile*/
            if (strnlen_s((const char *)play_session_param->transcode_profile, sizeof(play_session_param->transcode_profile)))
            {
                if (ERR_IS_OK(strcmp_s((const char *)profile_name, VWSS_TRANSCODER_PROFILE_NAME_MAX_LENGTH,
                    (const char *)play_session_param->transcode_profile, &str_operation_ret_status))
                    && (!str_operation_ret_status))
                    {
                        is_valid = TRUE;
                    }
            }
            else
            {
                if(ERR_IS_OK(strcpy_s((char *)play_session_param->transcode_profile, VWS_MAX_URI_LEN,
                    (const char *)profile_name)))
                    {
                        is_valid = TRUE;
                    }
            }
        }while(0);
    }

    VWSS_LOG_INFO(("is_valid [%s] req_type %d", (is_valid)?"TRUE":"FASLE", play_session_param->req_type));
    VWSS_LOG_FN_EXIT(is_valid);
    return is_valid;
}
#endif /*ENABLE_MEDIA_GATEWAY*/


static SYSTEM_STATUS ParseVideoOutputSettingsPayload(SYSTEMUTIL_JSON_Item json_item,
    SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEMUTIL_JSON_Item json_array_item = NULL;
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    uint32_t idx = 0;
    uint32_t max = 0;
    UBYTE output_type = 0;

    VWSS_LOG_FN_ENTRY();

    ctx->payload_params.settings_params.total_video_output = SYSTEMUTIL_JSON_Array_GetSize(json_item);

    if ((ctx->payload_params.settings_params.total_video_output > TOTAL_TV_TYPE) ||
        (0 == ctx->payload_params.settings_params.total_video_output))
    {
        VWSS_LOG_ERROR(("Invalid Total video output type[%d]",
                         ctx->payload_params.settings_params.total_video_output));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
        goto Exit;
    }

    for (output_type = 0; output_type < ctx->payload_params.settings_params.total_video_output;
         output_type++)
    {
        if (!(json_array_item = SYSTEMUTIL_JSON_Array_GetItem(
                           json_item, output_type)))
        {
            VWSS_LOG_ERROR(("JSON ITEM INDEX[%d] NOT FOUND.. ", output_type));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
        }
        max = NELEMENTS(f_ref_parse_video_output_settings_payload);
        for (idx = 0; idx < max; idx++)
        {
            /* param provided as part of JSON payload */
            if (NULL == f_ref_parse_video_output_settings_payload[idx].set_payload_values)
            {
                VWSS_LOG_ERROR(("Invalid Json param map function,status :[0x%x]", status));
                break;
            }
            else if (!SYSTEM_STATUS_IS_OK(status =
                f_ref_parse_video_output_settings_payload[idx].set_payload_values(ctx,
                    &ctx->payload_params.settings_params.video_settings[output_type],(char *)f_ref_parse_video_output_settings_payload[idx].key,json_array_item)))
            {
                status = VWSS_API_STATUS_INVALID_PARAMETER;
                VWSS_LOG_ERROR(("Failed to parse setting key:[%s] :[0x%x]",
                  f_ref_parse_video_output_settings_payload[idx].key, status));
                break;
            }
        }
    }

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseAudioOutputSettingsPayload(SYSTEMUTIL_JSON_Item json_item,
    SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    uint32_t hdmi_audio_delay = 0;
    uint32_t spdif_audio_delay = 0;
    char spdif_audio_pref_str[VWS_TEMP_STRING_LENGTH_32B] = {0};
    char hdmi_audio_pref_str[VWS_TEMP_STRING_LENGTH_32B] = {0};

    VWSS_LOG_FN_ENTRY();
        if(!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetItemValueFromJSON( json_item,
            JSON_REF_DEVICE_AUDIO_HDMI_DELAY, &hdmi_audio_delay)))
        {
            status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            VWSS_LOG_ERROR(("Failed for JSON_REF_DEVICE_AUDIO_HDMI_DELAY status :[0x%x]", status));
        }
        else
        {
           ctx->payload_params.settings_params.audio_hdmi_delay = hdmi_audio_delay;
         /* Setting property associated bit in the property list */
           ctx->payload_params.settings_params.commit_mask |= REF_DEVICES_SETTINGS_AUDIO_HDMI_DELAY_MASK;
        }
        if(!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetStringValueFromJSON(
                                                                     json_item, JSON_REF_DEVICE_AUDIO_HDMI_PREFERENCE,
                                                                    (char *)hdmi_audio_pref_str, VWS_TEMP_STRING_LENGTH_32B)))
        {
                status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
                VWSS_LOG_ERROR(("Failed for JSON_REF_DEVICE_AUDIO_HDMI_PREFERENCE status :[0x%x]", status));
        }
        else if( ERR_IS_OK(strcpy_s((char *)ctx->payload_params.settings_params.audio_hdmi_output, VWS_TEMP_STRING_LENGTH_32B,
        (char *)hdmi_audio_pref_str)))
        {
                /* Setting property associated bit in the property list */
                ctx->payload_params.settings_params.commit_mask |= REF_DEVICES_SETTINGS_AUDIO_HDMI_OUTPUT_MASK;
        }
        if(!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetItemValueFromJSON( json_item,
                                                                   JSON_REF_DEVICE_AUDIO_SPDIF_DELAY, &spdif_audio_delay)))
        {
                status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
                VWSS_LOG_ERROR(("Failed for JSON_REF_DEVICE_AUDIO_SPDIF_DELAY status :[0x%x]", status));
         }
        else
        {
               ctx->payload_params.settings_params.audio_spdif_delay = spdif_audio_delay;
               /* Setting property associated bit in the property list */
               ctx->payload_params.settings_params.commit_mask |= REF_DEVICES_SETTINGS_AUDIO_SPDIF_DELAY_MASK;
         }
        if(!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetStringValueFromJSON(
                                                                   json_item, JSON_REF_DEVICE_AUDIO_SPDIF_PREFERENCE,
                                                                   (char *)spdif_audio_pref_str, VWS_TEMP_STRING_LENGTH_32B)))
        {
               status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
               VWSS_LOG_ERROR(("Failed for JSON_REF_DEVICE_AUDIO_SPDIF_PREFERENCE status :[0x%x]", status));
        }
       else if( ERR_IS_OK(strcpy_s((char *)ctx->payload_params.settings_params.audio_spdif_output, VWS_TEMP_STRING_LENGTH_32B,
        (char *)spdif_audio_pref_str)))
       {
                /* Setting property associated bit in the property list */
               ctx->payload_params.settings_params.commit_mask |= REF_DEVICES_SETTINGS_AUDIO_SPDIF_OUTPUT_MASK;
        }

    VWSS_LOG_FN_EXIT(status);
    return status;

}

static SYSTEM_STATUS ParseLNBSettings(SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    SYSTEMUTIL_JSON_Item json_array_item = NULL;
    LONG lnb_id = 0;
    USHORT lnb_idx = 0;
    BOOLEAN array_payload = FALSE;
    NETWORK_CONFIG net_config = {{{0}}};

    VWSS_LOG_FN_ENTRY();

    if(REF_DEVICES_REQ_TYPE_SETTINGS_LNB == ctx->ref_devices_req_type)
    {
        ctx->payload_params.settings_params.lnb_count =
            SYSTEMUTIL_JSON_Array_GetSize(json_item);
        array_payload = TRUE;
    }
    else if (REF_DEVICES_REQ_TYPE_SETTINGS_LNB_ID == ctx->ref_devices_req_type)
    {
        ctx->payload_params.settings_params.lnb_count = 1;
    }

    if(EPGE_NV_MAX_LNB_CONFIG <
        ctx->payload_params.settings_params.lnb_count)
    {
        VWSS_LOG_ERROR(("LNB Array size[%d] is greater than max value[%d]",
        ctx->payload_params.settings_params.lnb_count, EPGE_NV_MAX_LNB_CONFIG));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
        goto Exit;
    }

    if (TRUE == array_payload)
    {
        for (lnb_idx = 0; lnb_idx < ctx->payload_params.settings_params.lnb_count; lnb_idx++)
        {
            if (!(json_array_item = SYSTEMUTIL_JSON_Array_GetItem(
                           json_item, lnb_idx)))
            {
                VWSS_LOG_ERROR(("JSON ITEM INDEX[%d] NOT FOUND.. ", lnb_idx));
                status = VWSS_API_STATUS_INVALID_PARAMETER;
                break;
            }
            else if(!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetItemValueFromJSON(
                    json_array_item, JSON_REF_DEVICE_SETTINGS_LNB_ID,
                    (void *)&lnb_id)))
            {
                VWSS_LOG_ERROR(("PARAM \"lnb_id\" is not passed"));
                status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
                break;
            }
            else if(lnb_id >= EPGE_NV_MAX_LNB_CONFIG)
            {
                VWSS_LOG_ERROR(("Lnb id is not supported"));
                status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
                break;
            }
            else if(!SYSTEM_STATUS_IS_OK(status = ParseLNBPayload(json_array_item,
                    (UBYTE)lnb_id, &ctx->payload_params.settings_params.lnb_settings[lnb_idx])))
            {
                VWSS_LOG_ERROR(("ParseLNBPayload failed"));
                status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
                break;
            }
            ctx->payload_params.settings_params.lnb_id[lnb_idx] = (UBYTE)lnb_id;
        }
    }
    else if(!SYSTEM_STATUS_IS_OK(status = ParseLNBPayload(json_item,
                    ctx->payload_params.settings_params.lnb_id[lnb_idx],
                    &ctx->payload_params.settings_params.lnb_settings[lnb_idx])))
    {
        VWSS_LOG_ERROR(("ParseLNBPayload failed"));
        status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
    }
    else if((ctx->payload_params.settings_params.lnb_count == 1) &&
        !SYSTEM_STATUS_IS_OK(ParseSatelliteBroadcastNetworkDeliveryParameters(json_item,ctx)))
    {
        /* In case parameters are not filled it is not a error to return copying from NVRAM*/

        VWSS_LOG_INFO(("Parsing Broadcast Network TS Delivery Parameters missing copying stored parameter"));
        lnb_id = ctx->payload_params.settings_params.lnb_id[lnb_idx];

        if (OK != ENGAPIStorageGetNetworkConfig(
                    lnb_id, &net_config))
        {
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        else if(EOK != memcpy_s((void *)&(ctx->payload_params.settings_params.transport_stream.ts_delivery_descriptor.network.satellite), sizeof(SATELLITE_DELIVERY),
                                (const void *)&(net_config.transport_stream.ts_delivery_descriptor.network.satellite), sizeof(SATELLITE_DELIVERY)))
        {
            VWSS_LOG_ERROR(("memcpy_s failed to copy SATELLITE_DELIVERY parameters"));
        }
    }


Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS FillLnbType(LNB_CONFIG_EX *lnb_config, UBYTE *lnbType)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INVALID_PARAMETER;
    USHORT json_parse_idx = 0;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    /* Fill lnbType */
    for (json_parse_idx = 0;
        json_parse_idx < NELEMENTS(f_ref_lnb_type_map);
        json_parse_idx++)
    {
        if (ERR_IS_OK(strcmp_s((const char *)lnbType,
            VWS_TEMP_STRING_LENGTH_32B,
            (const char *)f_ref_lnb_type_map[json_parse_idx].key,
            &str_operation_ret_status)) && (!str_operation_ret_status))
        {
            lnb_config->lnb_type = f_ref_lnb_type_map[json_parse_idx].value;
            status = VWSS_API_STATUS_OK;
            break;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS FillPolarisationMode(LNB_CONFIG_EX *lnb_config,
                                          UBYTE *polarisationMode)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INVALID_PARAMETER;
    USHORT json_parse_idx = 0;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    /* Fill polarisationMode */
    for (json_parse_idx = 0;
        json_parse_idx < NELEMENTS(f_ref_polarisation_mode_map);
        json_parse_idx++)
    {
        if (ERR_IS_OK(strcmp_s((const char *)polarisationMode,
            VWS_TEMP_STRING_LENGTH_32B,
            f_ref_polarisation_mode_map[json_parse_idx].key,
            &str_operation_ret_status)) && (!str_operation_ret_status))
        {
            lnb_config->polarisation_mode =
                f_ref_polarisation_mode_map[json_parse_idx].value;
            status = VWSS_API_STATUS_OK;
            break;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS FillWestEastFlag(LNB_CONFIG_EX *lnb_config,
                                          UBYTE *west_east_flag)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INVALID_PARAMETER;
    USHORT json_parse_idx = 0;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    /* Fill West East Flag */
    for (json_parse_idx = 0;
        json_parse_idx < NELEMENTS(f_ref_west_east_flag_map);
        json_parse_idx++)
    {
        if (ERR_IS_OK(strcmp_s((const char *)west_east_flag,
            VWS_TEMP_STRING_LENGTH_32B,
            f_ref_west_east_flag_map[json_parse_idx].key,
            &str_operation_ret_status)) && (!str_operation_ret_status))
        {
            lnb_config->west_east_flag =
                f_ref_west_east_flag_map[json_parse_idx].value;
            status = VWSS_API_STATUS_OK;
            break;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS FillDiseqcPort(LNB_CONFIG_EX *lnb_config,
                                    UBYTE *diseqcPort)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INVALID_PARAMETER;
    USHORT json_parse_idx = 0;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    /* Fill diseqcPort mapped */
    for (json_parse_idx = 0;
        json_parse_idx < NELEMENTS(f_ref_diesqc_port_map);
        json_parse_idx++)
    {
        if (ERR_IS_OK(strcmp_s((const char *)diseqcPort,
            VWS_TEMP_STRING_LENGTH_32B,
            f_ref_diesqc_port_map[json_parse_idx].key,
            &str_operation_ret_status))&& (!str_operation_ret_status))
        {
            lnb_config->diseqc_port_mapped =
                f_ref_diesqc_port_map[json_parse_idx].value;
            status = VWSS_API_STATUS_OK;
            break;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS Fill22khzTone(LNB_CONFIG_EX *lnb_config,
                                    UBYTE *lnb_22khz_tone)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INVALID_PARAMETER;
    USHORT json_parse_idx = 0;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    /* Fill diseqcPort mapped */
    for (json_parse_idx = 0;
        json_parse_idx < NELEMENTS(f_ref_22khz_tone_map);
        json_parse_idx++)
    {
        if (ERR_IS_OK(strcmp_s((const char *)lnb_22khz_tone,
            VWS_TEMP_STRING_LENGTH_16B,
            f_ref_22khz_tone_map[json_parse_idx].key,
            &str_operation_ret_status))&& (!str_operation_ret_status))
        {
            lnb_config->lnb_22khz_tone =
                f_ref_22khz_tone_map[json_parse_idx].value;
            status = VWSS_API_STATUS_OK;
            break;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS FillFrequencyRange(LNB_CONFIG_EX *lnb_config)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    BOOLEAN is_dual_band = FALSE;

    VWSS_LOG_FN_ENTRY();

    /* Fill Frequency Range*/
    switch(lnb_config->lnb_type)
    {
        case LNB_TYPE_UNIVERSAL:
            if((lnb_config->lnb_22khz_tone == LNB_22KHZ_TONE_ON ) || (lnb_config->lnb_22khz_tone == LNB_22KHZ_TONE_OFF))
            {
                is_dual_band = TRUE;
            }
            if (lnb_config->lo1 < UNIVERSAL_BAND_LOW_FREQUENCY
                || lnb_config->lo2 > (is_dual_band ? DUAL_BAND_HIGH_FREQUENCY : UNIVERSAL_BAND_HIGH_FREQUENCY))
            {
                VWSS_LOG_ERROR(("loFrequency or hiFrequency Not in Range"));
                status = VWSS_API_STATUS_INVALID_PARAMETER;
            }
        break;

        case LNB_TYPE_VH:
            if ((lnb_config->lo1 < UNIVERSAL_BAND_LOW_FREQUENCY
                || lnb_config->lo1 > SINGLE_BAND_HIGH_FREQUENCY)
                || ( lnb_config->lo1 !=
                    lnb_config->lo2))
            {
                VWSS_LOG_ERROR(("loFrequency or hiFrequency Not in Range"));
                status = VWSS_API_STATUS_INVALID_PARAMETER;
            }
        break;

        case LNB_TYPE_C_BAND:
            if (lnb_config->lo1 != C_BAND_LO_FREQUNECY
                || ( lnb_config->lo1 !=
                        lnb_config->lo2))
            {
                VWSS_LOG_ERROR(("loFrequency or hiFrequency Not in Range"));
                status = VWSS_API_STATUS_INVALID_PARAMETER;
            }
        break;

        case LNB_TYPE_NORTH:
        case LNB_TYPE_SOUTH:
            /*Need to check frequency range for north & south lnb type*/
        break;

        default:
            status = VWSS_API_STATUS_INVALID_PARAMETER;
        break;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}
#ifdef BUILD_UNIT_TEST

void vwss_sp_ref_devices_req_reset_Cached_playback_speeds(void)
{
    memset((void *)f_supported_playback_speeds,0, (size_t)VWS_CFG_MAX_STRING_LEN);
}

#endif

static SYSTEM_STATUS IsValidNetworkId(USHORT network_id, BOOLEAN *is_valid)
{
    NETWORK_CONFIG net_config = {{{0}}};
    ULONG front_end_type = 0;
    SYSTEM_STATUS status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
    int nw_total_cnt = 0;
    int nw_index = 0;

    VWSS_LOG_FN_ENTRY();

    if (OK != ENGAPITransportStreamGetPrimaryFrontEndType (&front_end_type))
    {
        VWSS_LOG_ERROR(("Get Front Type Failed"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else
    {
        nw_total_cnt = VWSS_SP_Ref_Devices_GetNetworkCount(front_end_type);

        for(nw_index = 0; nw_index < nw_total_cnt; nw_index++)
        {
            if (VWSS_API_STATUS_OK ==
                VWSS_SP_Ref_Devices_GetNetworkDetails(nw_index,
                front_end_type, (void *)&net_config))
            {
                if (net_config.network_id == network_id)
                {
                    VWSS_LOG_INFO(("Valid Network id %d",
                                    net_config.network_id));

                    *is_valid = TRUE;
                    status = VWSS_API_STATUS_OK;
                    break;
                }
            }
            else
            {
                VWSS_LOG_ERROR(("Get NW Details Failed"));
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}


static SYSTEM_STATUS ParseDisplayNamePayload(SYSTEMUTIL_JSON_Item json_item,SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    sys_status = VWSS_UTIL_GetStringValueFromJSON(json_item, REF_DEVICES_SETTINGS_STB_DISPLAY_NAME,
                                                 (char *)&ctx->payload_params.settings_params.stb_display_name,
                                                 EPGE_NV_MAX_FRIENDLY_NAME_SIZE);

    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
        VWSS_LOG_ERROR(("Failed to get instance id: %d", sys_status));
    }

        VWSS_LOG_INFO(( "Display name   %s", ctx->payload_params.settings_params.stb_display_name));
    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;

}

static SYSTEM_STATUS ParseEnableAdultFilteringPayload(SYSTEMUTIL_JSON_Item json_item,SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    sys_status = VWSS_UTIL_GetBooleanValueFromJSON(json_item, REF_DEVICES_SETTINGS_ENABLE_ADULT_FILTERING,
                        (uint8_t*)&ctx->payload_params.settings_params.is_adult_filtering_enabled);

    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
        VWSS_LOG_ERROR(("Failed to get instance id: %d", sys_status));
    }

    VWSS_LOG_INFO(( "is_adult_filtering_enabled = %d", ctx->payload_params.settings_params.is_adult_filtering_enabled));
    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;

}

static SYSTEM_STATUS ParseDefaultGatewayPayload(SYSTEMUTIL_JSON_Item json_item,SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(sys_status = VWSS_UTIL_GetStringValueFromJSON(json_item, JSON_REF_DEVICE_DEVICE_ID,
                                                 (char *)&ctx->payload_params.settings_params.default_gateway.id,
                                                 (size_t)MAX_DEVICE_LENGTH)))
    {
        VWSS_LOG_ERROR(("Failed to get device id: %d", sys_status));
    }
    else if (!SYSTEM_STATUS_IS_OK(sys_status= VWSS_UTIL_GetStringValueFromJSON(json_item, JSON_REF_GATEWAY_DISPLAY_NAME,
                                                 (char *)&ctx->payload_params.settings_params.default_gateway.displayName,
                                                 EPGE_NV_MAX_FRIENDLY_NAME_SIZE)))
    {
        VWSS_LOG_ERROR(("Failed to get display name : %d", sys_status));
    }
    else
    {
        VWSS_LOG_INFO(( "Display name   %s id name %s", ctx->payload_params.settings_params.default_gateway.displayName,
            ctx->payload_params.settings_params.default_gateway.id));
    }

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}

static SYSTEM_STATUS IsValidEntryPointId(SP_REF_DEVICES_CONTEXT *ctx, BOOLEAN *is_valid)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    USHORT num_transport_stream = 0;

    VWSS_LOG_FN_ENTRY();

    if (OK != ENGAPIStorageGetTotalTransportStream(&num_transport_stream))
    {
        VWSS_LOG_ERROR(("Get Total transportstream failed"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else
    {
        ctx->payload_params.settings_params.network_id = GET_NETWORK_ID(
                                            ctx->payload_params.settings_params.entry_point_id);

        *is_valid = (GET_ENTRY_POINT_INDEX(
            ctx->payload_params.settings_params.entry_point_id) <
            num_transport_stream) ? TRUE: FALSE;

        status = *is_valid ? VWSS_API_STATUS_OK : VWSS_API_STATUS_CONTENT_NOT_FOUND;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

#ifdef FEATURE_HMC_NWMGR_SUPPORTED
static SYSTEM_STATUS ParseNetworkDHCPServerPayload(SYSTEMUTIL_JSON_Item json_item,
                                               SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    UBYTE  dhcp_state[VWS_TEMP_STRING_LENGTH_8B] = {0};
    USHORT json_parse_idx = 0;
    USHORT json_parse_max = 0;
    int str_operation_ret_status = EOK;
    VWSS_LOG_FN_ENTRY();
    if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetStringValueFromJSON(json_item,
          JSON_REF_DEVICES_SETTINGS_DHCP_SERVER_STATUS, dhcp_state, VWS_TEMP_STRING_LENGTH_8B)))
    {
        VWSS_LOG_ERROR(("Failed for key value :[%s] parse_status :[0x%x]",
                                 JSON_REF_DEVICES_SETTINGS_DHCP_SERVER_STATUS, status));
    }
    else
    {
        json_parse_max = NELEMENTS(f_ref_dhcp_server_state);
         for (json_parse_idx = 0;json_parse_idx < json_parse_max;json_parse_idx++)
         {
            if (ERR_IS_OK(strcmp_s((const char *)dhcp_state,
                VWS_TEMP_STRING_LENGTH_8B,
                (const char *)f_ref_dhcp_server_state[json_parse_idx].key,
                &str_operation_ret_status)) && (!str_operation_ret_status))
            {
                ctx->payload_params.settings_params.dhcp_server_configure =
                    f_ref_dhcp_server_state[json_parse_idx].value;
                status = VWSS_API_STATUS_OK;
                break;
            }
         }
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}
#endif/* FEATURE_HMC_NWMGR_SUPPORTED  */
#ifdef FEATURE_BLUETOOTH
static SYSTEM_STATUS GetBluetoothDiscoveryFilter( const UBYTE *param_value,
                                                USHORT param_value_len, USHORT *scan_filter)

{
    /* added an new enum (DPA_REF_LIB_REMINDER_STATE) into the bookingtype filters structure */
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE param_elem[VWS_TEMP_STRING_LENGTH_256B] = {0};
    UBYTE* param_token_value = NULL;
    USHORT param_token_length = 0;
    int safec_ret_status = EOK;
    char* p2str = NULL;
    rsize_t rem_token_len = VWS_TEMP_STRING_LENGTH_256B;

    VWSS_LOG_FN_ENTRY();

    strncpy_s((char*)param_elem, VWS_TEMP_STRING_LENGTH_256B, (const char*)param_value, param_value_len);
    param_token_value = (UBYTE*)strtok_s((char*) param_elem, (rsize_t *)&rem_token_len, (const char*)COMMA,&p2str);

    while (param_token_value != NULL && rem_token_len)
    {
        param_token_length = strnlen_s((const char *)param_token_value, VWS_TEMP_STRING_LENGTH_64B);

        if(param_token_length == strnlen_s(REF_DEVICES_SETTINGS_BLUETOOTH_SCAN_FILTER_RCU, VWS_TEMP_STRING_LENGTH_64B) &&
                ERR_IS_OK(strcmp_s((const char*) REF_DEVICES_SETTINGS_BLUETOOTH_SCAN_FILTER_RCU,
                VWS_TEMP_STRING_LENGTH_64B,(const char *) param_token_value,
                (int *)&safec_ret_status)) && (!safec_ret_status))
        {
            SET_BIT(*scan_filter, BT_SCAN_FILTER_MASK_RCU - 1);
            VWSS_LOG_INFO(("scan_filter %d ", *scan_filter));
        }
        else if(param_token_length == strnlen_s(REF_DEVICES_SETTINGS_BLUETOOTH_SCAN_FILTER_HEADSET, VWS_TEMP_STRING_LENGTH_64B) &&
                ERR_IS_OK(strcmp_s((const char*) REF_DEVICES_SETTINGS_BLUETOOTH_SCAN_FILTER_HEADSET,
                VWS_TEMP_STRING_LENGTH_64B,(const char *) param_token_value,
                (int *)&safec_ret_status)) && (!safec_ret_status))
        {
            SET_BIT(*scan_filter, BT_SCAN_FILTER_MASK_HEADSET- 1);
            VWSS_LOG_INFO(("scan_filter %d ", *scan_filter));
        }
        else if(param_token_length == strnlen_s(REF_DEVICES_SETTINGS_BLUETOOTH_SCAN_FILTER_ALL, VWS_TEMP_STRING_LENGTH_64B) &&
                ERR_IS_OK(strcmp_s((const char*) REF_DEVICES_SETTINGS_BLUETOOTH_SCAN_FILTER_ALL,
                VWS_TEMP_STRING_LENGTH_64B,(const char *) param_token_value,
                (int *)&safec_ret_status)) && (!safec_ret_status))
        {
            SET_BIT(*scan_filter, BT_SCAN_FILTER_MASK_ALL - 1);
            VWSS_LOG_INFO(("scan_filter %d ", *scan_filter));
        }
        else
        {
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            VWSS_LOG_ERROR(("Invalid query Params: bluetooth scan filter"));
            break;
        }
        param_token_value = (UBYTE*)strtok_s(NULL, (rsize_t *)&rem_token_len, (const char*)COMMA,&p2str);
    }

    VWSS_LOG_INFO(("scan_filter %d ", *scan_filter));
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseBluetoothConnectParamsQuery(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_INVALID_PARAMETER;
    const UBYTE *param_name = NULL;
    const UBYTE *param_value = NULL;
    USHORT param_name_len = 0;
    USHORT param_value_len = 0;
    USHORT query_offset = 0;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    if(ctx->request_params->query != NULL && (ctx->request_params->query_length > 1))
    {
        query_offset = 0;
        do
        {
            DPA_JSON_UTIL_ParseRestfulQueryString(ctx->request_params->query, ctx->request_params->query_length,
                                                    &query_offset,
                                                    &param_name, &param_name_len,
                                                    &param_value, &param_value_len);

            VWSS_LOG_INFO(("Process parameter len=%u, name=\"%s\","
                                                    "value_len=%u, value=\"%s\"",
                                                    param_name_len,
                                                    param_name,
                                                    param_value_len,
                                                    param_value));

            if( param_value && param_value_len && param_name && param_name_len )
            {
                if (IS_PARAM_PRESENT(param_name, REF_DEVICES_SETTINGS_BLUETOOTH_FORGET_DEVICE, param_name_len))
                {
                    if((ERR_IS_OK(strcmp_s(HTTP_REQ_DELETE, sizeof(HTTP_REQ_DELETE), (const char*)ctx->request_params->method, &str_operation_ret_status))
                        && (!str_operation_ret_status)))
                    {
                        if(ERR_IS_OK(strcmp_s(REF_DEVICES_SETTINGS_PARAM_TRUE, sizeof(REF_DEVICES_SETTINGS_PARAM_TRUE),
                            (const char*)param_value, &str_operation_ret_status))
                        && (!str_operation_ret_status))
                        {
                            ctx->payload_params.settings_params.bt_forget_device = true;
                            sys_status = VWSS_API_STATUS_OK;
                        }
                        else if(ERR_IS_OK(strcmp_s(REF_DEVICES_SETTINGS_PARAM_FALSE, sizeof(REF_DEVICES_SETTINGS_PARAM_FALSE),
                            (const char*)param_value, &str_operation_ret_status))
                        && (!str_operation_ret_status))
                        {
                            ctx->payload_params.settings_params.bt_forget_device = false;
                            sys_status = VWSS_API_STATUS_OK;
                        }
                        else
                        {
                            VWSS_LOG_ERROR(("Unsupported query parameter value  len=%d, name=\"%s\"", param_value_len, param_value));
                            sys_status = VWSS_API_STATUS_INVALID_PARAMETER;
                        }
                    }
                    else
                    {
                        VWSS_LOG_ERROR(("Unsupported method len=%d, name=\"%s\"",ctx->request_params->method, param_name_len, param_name));
                        sys_status = VWSS_API_STATUS_METHOD_NOT_ALLOWED;
                    }
                }
                else
                {
                    VWSS_LOG_WARN(("Unsupported parameter len=%d, name=\"%s\"", param_name_len, param_name));
                    sys_status = VWSS_API_STATUS_INVALID_PARAMETER;
                }
            }
            else
            {
                VWSS_LOG_WARN(("Unsupported parameters name "));
                sys_status = VWSS_API_STATUS_INVALID_PARAMETER;
            }
        }while((query_offset + 1 < ctx->request_params->query_length));
    }
    else
    {
        ctx->payload_params.settings_params.bt_forget_device = false;
        VWSS_LOG_INFO(("ParseBluetoothConnectParamsQuery didnt find any query params.."));
        sys_status = VWSS_API_STATUS_OK;
    }
    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}

static SYSTEM_STATUS ParseBluetoothScanParamsQuery(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_INVALID_PARAMETER;
    const UBYTE *param_name = NULL;
    const UBYTE *param_value = NULL;
    USHORT param_name_len = 0;
    USHORT param_value_len = 0;
    USHORT query_offset = 0;
    USHORT scan_filter = BT_SCAN_FILTER_MASK_NONE;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    if(ctx->request_params->query != NULL && (ctx->request_params->query_length > 1))
    {
        query_offset = 0;
        do
        {
            DPA_JSON_UTIL_ParseRestfulQueryString(ctx->request_params->query, ctx->request_params->query_length,
                                                    &query_offset,
                                                    &param_name, &param_name_len,
                                                    &param_value, &param_value_len);

            VWSS_LOG_INFO(("Process parameter len=%u, name=\"%s\","
                                                    "value_len=%u, value=\"%s\"",
                                                    param_name_len,
                                                    param_name,
                                                    param_value_len,
                                                    param_value));

            if( param_value && param_value_len && param_name && param_name_len )
            {
                if (IS_PARAM_PRESENT(param_name, REF_DEVICES_SETTINGS_BLUETOOTH_BT_DEVICES,
                    param_name_len))
                {
                    if((ERR_IS_OK(strcmp_s(HTTP_REQ_PUT, sizeof(HTTP_REQ_PUT), (const char*)ctx->request_params->method, &str_operation_ret_status))
                        && (!str_operation_ret_status)))
                    {
                        if(SYSTEM_STATUS_IS_OK(sys_status = GetBluetoothDiscoveryFilter(param_value, param_value_len, &scan_filter)))
                        {
                            ctx->payload_params.settings_params.bt_scan_filter = scan_filter;
                            sys_status = VWSS_API_STATUS_OK;
                            VWSS_LOG_INFO(("GetBluetoothDiscoveryFilter scan_filter %d:  ", scan_filter));
                        }
                    }
                    else
                    {
                        VWSS_LOG_ERROR(("Unsupported  method %s  for query len=%d, name=\"%s\"", ctx->request_params->method,param_name_len, param_name));
                        sys_status = VWSS_API_STATUS_METHOD_NOT_ALLOWED;
                    }
                }
                else
                {
                    VWSS_LOG_ERROR(("Unsupported parameter method %s len=%d, name=\"%s\"", param_name_len, param_name));
                    sys_status = VWSS_API_STATUS_INVALID_PARAMETER;
                }
            }
            else
            {
                VWSS_LOG_ERROR(("Unsupported parameters name "));
                sys_status = VWSS_API_STATUS_INVALID_PARAMETER;
            }
        }while((query_offset + 1 < ctx->request_params->query_length));
    }
    else
    {
        SET_BIT(ctx->payload_params.settings_params.bt_scan_filter, BT_SCAN_FILTER_MASK_NONE);
        sys_status = VWSS_API_STATUS_OK;
        VWSS_LOG_INFO(("ParseBluetoothScanParamsQuery didnt find any query params.."));
    }
    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}

static SYSTEM_STATUS ParseBluetoothOperatingStatusPayload(SYSTEMUTIL_JSON_Item root,
                                               SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS parse_status = VWSS_API_STATUS_ERROR;
    char src_str[VWS_TEMP_STRING_LENGTH_16B] = {0};

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(parse_status = VWSS_UTIL_GetStringValueFromJSON(root,
          JSON_REF_DEVICES_SETTINGS_BLUETOOTH_OPERATING_STATUS, src_str, VWS_TEMP_STRING_LENGTH_16B)))
    {
        VWSS_LOG_ERROR(("Failed for key value :[%s] parse_status :[0x%x]",
                                 JSON_REF_DEVICE_WIFI_INTERFACE, parse_status));
    }
    else if (!SYSTEM_STATUS_IS_OK(parse_status = (ERR_IS_NOTOK(strcpy_s(
         (char *)ctx->payload_params.settings_params.bt_configure, VWS_TEMP_STRING_LENGTH_16B,
         (char *)src_str)))?VWSS_API_STATUS_INTERNAL_SERVER_ERROR : VWSS_API_STATUS_OK))
    {
        VWSS_LOG_ERROR(("Strcpy failed parse_status :[0x%x]", parse_status));
    }

    VWSS_LOG_FN_EXIT(parse_status);
    return parse_status;
}

static SYSTEM_STATUS ParseBluetoothSettingsPayload(SYSTEMUTIL_JSON_Item json_item,
                                               SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    sys_status = VWSS_UTIL_GetBooleanValueFromJSON(json_item, REF_DEVICES_SETTINGS_BLUETOOTH_AUTOCONNECT,
                        (uint8_t*)&ctx->payload_params.settings_params.is_auto_connect_enabled);

    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
        VWSS_LOG_ERROR(("Failed to get instance id: %d", sys_status));
    }

    VWSS_LOG_INFO(( "is_auto_connect_enabled = %d", ctx->payload_params.settings_params.is_auto_connect_enabled));

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}
#endif/* FEATURE_BLUETOOTH  */
#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
static SYSTEM_STATUS ParseWifiOperatingStatusPayload(SYSTEMUTIL_JSON_Item root,
                                               SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS parse_status = VWSS_API_STATUS_ERROR;
    char src_str[VWS_TEMP_STRING_LENGTH_16B] = {0};

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(parse_status = VWSS_UTIL_GetStringValueFromJSON(root,
          JSON_REF_DEVICE_WIFI_INTERFACE, src_str, VWS_TEMP_STRING_LENGTH_16B)))
    {
        VWSS_LOG_ERROR(("Failed for key value :[%s] parse_status :[0x%x]",
                                 JSON_REF_DEVICE_WIFI_INTERFACE, parse_status));
    }
    else if (!SYSTEM_STATUS_IS_OK(parse_status = (ERR_IS_NOTOK(strcpy_s(
         (char *)ctx->payload_params.settings_params.wifi_configure, VWS_TEMP_STRING_LENGTH_16B,
         (char *)src_str)))?VWSS_API_STATUS_INTERNAL_SERVER_ERROR : VWSS_API_STATUS_OK))
    {
        VWSS_LOG_ERROR(("Strcpy failed parse_status :[0x%x]", parse_status));
    }

    VWSS_LOG_FN_EXIT(parse_status);
    return parse_status;
}

static SYSTEM_STATUS ParseMeshRoamingStatusPayload(SYSTEMUTIL_JSON_Item json_item,
                                               SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetBooleanValueFromJSON(
        json_item, JSON_REF_DEVICE_ROAMING_ENABLED,
        &(ctx->payload_params.settings_params.is_mesh_roaming_enabled))))
    {
        status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
        VWSS_LOG_ERROR(("PARAM \"enabled\" flag is not passed:returning 0x%x",status));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
static SYSTEM_STATUS ParseWifiAutoConnectPayload (SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE id[VWS_TEMP_STRING_LENGTH_32B] = {0};
    UBYTE dummy_val = 0;

    do
    {
        if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetStringValueFromJSON(
            json_item, JSON_REF_DEVICE_WIFI_AP_ID,
            (char *)id, VWS_TEMP_STRING_LENGTH_32B)))
        {
            status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            VWSS_LOG_ERROR(("Param \"id\" is not passed"));
            break;
        }
        if (NUM_OCTETS_IN_48BIT_MAC != sscanf((const char *)id, "%hhx:%hhx:%hhx:%hhx:%hhx:%hhx%c",
            &ctx->payload_params.settings_params.wifi_auto_connect_info.mac_address[0],
            &ctx->payload_params.settings_params.wifi_auto_connect_info.mac_address[1],
            &ctx->payload_params.settings_params.wifi_auto_connect_info.mac_address[2],
            &ctx->payload_params.settings_params.wifi_auto_connect_info.mac_address[3],
            &ctx->payload_params.settings_params.wifi_auto_connect_info.mac_address[4],
            &ctx->payload_params.settings_params.wifi_auto_connect_info.mac_address[5],
            &dummy_val))
        {
            VWSS_LOG_ERROR(("Invalid Mac Address \"id\" is passed"));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetStringValueFromJSON(
            json_item, JSON_REF_DEVICE_WIFI_SSID,
                (char *)ctx->payload_params.settings_params.wifi_auto_connect_info.access_point_name,
                WIFI_ACCESS_POINT_NAME_MAX_LENGTH)))
        {
            status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            VWSS_LOG_ERROR(("Param \"ssid\" is not passed"));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetBooleanValueFromJSON(
            json_item, JSON_REF_DEVICE_WIFI_AUTO_CONNECT,
            &(ctx->payload_params.settings_params.wifi_auto_connect_info.is_auto_connect))))
        {
            status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            VWSS_LOG_ERROR(("PARAM \"isAutoConnect\" flag is not passed:returning 0x%x",status));
            break;
        }
    }while(FALSE);

    VWSS_LOG_FN_EXIT(status);
    return status;

}
#endif
static SYSTEM_STATUS ParseAndGetWifiAPDetails(
    SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE mandatory_params = 0;
    ULONG ret_val = 0;
    ULONG connection_timeout =0;

    VWSS_LOG_FN_ENTRY();
    ret_val = ENGAPIWifiGetTimeOutValues(WIFI_TIMEOUT_AP_CONNECTION);
    if (ret_val == 0)
    {
        connection_timeout = WIFI_CONNECTION_TIMEOUT_VALUE;

    }
    else
    {
        connection_timeout = ret_val;

    }

    do
    {
        if (!SYSTEM_STATUS_IS_OK(status =
            ParseWifiConnectionType(json_item, ctx)))
        {
            VWSS_LOG_ERROR(("Invalid or no param \"connectionType\" is passed"));
            break;
        }

        mandatory_params = GetWifiMandatoryParams(
            ctx->payload_params.settings_params.wifi_connection_type);

        if ((IS_BIT_SET(mandatory_params, JSON_REF_DEVICE_WIFI_PARAM_ID))
            && (!SYSTEM_STATUS_IS_OK(status = ParseWifiApId(json_item, ctx))))
        {
            VWSS_LOG_ERROR(("Invalid or no param \"id\" is passed"));
            break;
        }

        if ((IS_BIT_SET(mandatory_params, JSON_REF_DEVICE_WIFI_PARAM_SSID))
            && (!SYSTEM_STATUS_IS_OK(status = ParseWifiSsid(json_item, ctx))))
        {
            VWSS_LOG_ERROR(("Invalid or no param \"ssid\" is passed"));
            break;
        }

        if ((IS_BIT_SET(mandatory_params, JSON_REF_DEVICE_WIFI_PARAM_ENCRYPTION_TYPE))
            && (!SYSTEM_STATUS_IS_OK(status = ParseWifiEncryptionType(json_item, ctx))))
        {
            VWSS_LOG_ERROR(("Invalid or no param \"encryptionType\" is passed"));
            break;
        }

        if ((IS_BIT_SET(mandatory_params, JSON_REF_DEVICE_WIFI_PARAM_PIN))
            && (!SYSTEM_STATUS_IS_OK(status = ParseWifiPin(json_item, ctx))))
        {
            VWSS_LOG_ERROR(("Invalid or no param \"pin\" is passed"));
            break;
        }

        ctx->payload_params.settings_params.wifi_connection_info.
            time_out_value = connection_timeout;
    } while (FALSE);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseWifiConnectionType(
    SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INVALID_PARAMETER;
    UBYTE connection_type[VWS_TEMP_STRING_LENGTH_16B] = {0};
    USHORT json_parse_idx = 0;
    USHORT json_parse_max = 0;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetStringValueFromJSON(
        json_item, JSON_REF_DEVICE_WIFI_CONNECTION_TYPE,
        (char *)connection_type, VWS_TEMP_STRING_LENGTH_16B)))
    {
        VWSS_LOG_ERROR(("Param \"ConnectionType\" is not passed"));
    }
    else
    {
        //Map the string in to a int value and assign it to the ctx
        json_parse_max = NELEMENTS(f_ref_wifi_connection_type_map);

        /* Fill WiFi Connection Type */
        for (json_parse_idx = 0;
            json_parse_idx < json_parse_max;
            json_parse_idx++)
        {
            if (ERR_IS_OK(strcmp_s((const char *)connection_type,
                VWS_TEMP_STRING_LENGTH_16B,
                (const char *)f_ref_wifi_connection_type_map[json_parse_idx].key,
                &str_operation_ret_status)) && (!str_operation_ret_status))
            {
                ctx->payload_params.settings_params.wifi_connection_type =
                     f_ref_wifi_connection_type_map[json_parse_idx].value;
                status = VWSS_API_STATUS_OK;
                break;
            }
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseWifiApId(
    SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INVALID_PARAMETER;
    UBYTE id[VWS_TEMP_STRING_LENGTH_32B] = {0};
    UBYTE dummy_val = 0;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetStringValueFromJSON(
        json_item, JSON_REF_DEVICE_WIFI_AP_ID,
        (char *)id, VWS_TEMP_STRING_LENGTH_32B)))
    {
        VWSS_LOG_ERROR(("Param \"id\" is not passed"));
    }
    else if (6 != sscanf((const char *)id, "%hhx:%hhx:%hhx:%hhx:%hhx:%hhx%c",
        &ctx->payload_params.settings_params.wifi_connection_info.wifi_ap.mac_address[0],
        &ctx->payload_params.settings_params.wifi_connection_info.wifi_ap.mac_address[1],
        &ctx->payload_params.settings_params.wifi_connection_info.wifi_ap.mac_address[2],
        &ctx->payload_params.settings_params.wifi_connection_info.wifi_ap.mac_address[3],
        &ctx->payload_params.settings_params.wifi_connection_info.wifi_ap.mac_address[4],
        &ctx->payload_params.settings_params.wifi_connection_info.wifi_ap.mac_address[5],
        &dummy_val))
    {
        VWSS_LOG_ERROR(("Invalid Mac Address \"id\" is passed"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseWifiSsid(
    SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetStringValueFromJSON(
        json_item, JSON_REF_DEVICE_WIFI_SSID, (char *)ctx->payload_params.
        settings_params.wifi_connection_info.wifi_ap.access_point_name,
        WIFI_ACCESS_POINT_NAME_MAX_LENGTH)))
    {
        VWSS_LOG_ERROR(("Param \"ssid\" is not passed"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseWifiEncryptionType(
    SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INVALID_PARAMETER;
    UBYTE encrytion_type[VWS_TEMP_STRING_LENGTH_8B] = {0};
    USHORT json_parse_idx = 0;
    USHORT json_parse_max = 0;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetStringValueFromJSON(
        json_item, JSON_REF_DEVICE_WIFI_ENCRYPTION_TYPE,
        (char *)encrytion_type, VWS_TEMP_STRING_LENGTH_8B)))
    {
        VWSS_LOG_ERROR(("Param \"encryptionType\" is not passed"));
    }
    else
    {
        //Map the string in to a int value and assign it to the ctx
        json_parse_max = NELEMENTS(f_ref_wifi_encryption_type_map);

        /* Fill WiFi Encryption Type  */
        for (json_parse_idx = 0;
            json_parse_idx < json_parse_max;
            json_parse_idx++)
        {
            if (ERR_IS_OK(strcmp_s((const char *)encrytion_type,
                VWS_TEMP_STRING_LENGTH_8B,
                (const char *)f_ref_wifi_encryption_type_map[json_parse_idx].key,
                &str_operation_ret_status)) && (!str_operation_ret_status))
            {
                ctx->payload_params.settings_params.wifi_connection_info.
                    encryption_info.encryption_type =
                    f_ref_wifi_encryption_type_map[json_parse_idx].value;
                status = VWSS_API_STATUS_OK;
                break;
            }
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/* Converts byte array (eg: "167,213,207,231,176,183,235,17,229,24,23,254,180") to string "?????????" like this */
static SYSTEM_STATUS ConvertHexToASCIIString(UBYTE *byte_array, UBYTE *pin)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    uint32_t index_input_str = 0;
    UBYTE count = 0;
    UBYTE value[HEX_PASSWORD_CHAR_SIZE] = {0};
    char *hex_str = NULL;

    VWSS_LOG_FN_ENTRY();

    hex_str = (char *)byte_array;

    for(index_input_str = 0; *(byte_array+index_input_str) != '\0'; index_input_str= index_input_str+2)
    {
        sscanf((const char *)(hex_str+index_input_str), "%2c", &value);
        sscanf((const char *)value, "%x", &(*(pin+count)));
        count++;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/* This function is called to align with Evolution behavior for WEP & WPA/WPA2 Mixed encryption
type AP while connecting to wifi */
static SYSTEM_STATUS UpdateEncryptionType(
    UBYTE pin_length, SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    WIFI_AP_CONNECT_DETAILS *encryption_info =
        &(ctx->payload_params.settings_params.wifi_connection_info.encryption_info);

    VWSS_LOG_FN_ENTRY();

    switch (encryption_info->encryption_type)
    {
        case WIFI_ENCRYPTION_NONE:
        case WIFI_ENCRYPTION_UNSUPPORTED:
        case WIFI_ENCRYPTION_WPA:
        case WIFI_ENCRYPTION_WPA2:
            break;

        case WIFI_ENCRYPTION_WEP64:
        case WIFI_ENCRYPTION_WEP128:
            /* Update the encryption type based on the given pin_length by user, since some targets
            are not able to identify the actually configured WEP encryption_type (WEP64/WEP128) in
            the wifi router & AP is not getting connected */
            if (pin_length == WIFI_WEP64_KEY_MAX_LENGTH || pin_length == WIFI_WEP64_KEY_MAX_HEX_LENGTH)
            {
                ctx->payload_params.settings_params.wifi_connection_info.
                    encryption_info.encryption_type = WIFI_ENCRYPTION_WEP64;
            }
            else if (pin_length == WIFI_WEP128_KEY_MAX_LENGTH || pin_length == WIFI_WEP128_KEY_MAX_HEX_LENGTH)
            {
                ctx->payload_params.settings_params.wifi_connection_info.
                    encryption_info.encryption_type = WIFI_ENCRYPTION_WEP128;
            }
            else
            {
                VWSS_LOG_ERROR(("Invalid Pin Format"));
                status = VWSS_API_STATUS_PIN_FORMAT_ERROR;
            }
            break;

        case WIFI_ENCRYPTION_WPA2_MIXED:
            ctx->payload_params.settings_params.wifi_connection_info.
                    encryption_info.encryption_type = WIFI_ENCRYPTION_WPA2;
            break;

        default:
            VWSS_LOG_ERROR(("Invalid \"encryptionType\""));
            break;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseWifiPin(
    SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE pin[VWS_TEMP_STRING_LENGTH_256B] = {0};
    UBYTE pin_length = 0;
    WIFI_AP_CONNECT_DETAILS *encryption_info =
        &(ctx->payload_params.settings_params.wifi_connection_info.encryption_info);

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetStringValueFromJSON(
        json_item, JSON_REF_DEVICE_WIFI_PIN,
        (char *)pin, VWS_TEMP_STRING_LENGTH_256B)))
    {
        VWSS_LOG_ERROR(("Param \"pin\" is not passed"));
    }
    else
    {
        pin_length = strnlen_s(
                (const char *)pin,VWS_TEMP_STRING_LENGTH_256B);

        /* Update encryption type based on pin_length provided by user for WEP64/WEP128 APs to align
        with Evolution behavior while connecting to wifi */
        if (!SYSTEM_STATUS_IS_OK(status = UpdateEncryptionType(pin_length, ctx)))
        {
            VWSS_LOG_ERROR(("Invalid Encryption Type/Pin Format"));
        }
        else
        {
            switch (encryption_info->encryption_type)
            {
            case WIFI_ENCRYPTION_NONE:
            case WIFI_ENCRYPTION_UNSUPPORTED:
                break;

            case WIFI_ENCRYPTION_WEP64:
                encryption_info->encryption.wifi_wep64.auth_alg = WIFI_WEP_AUTH_ALG_SHARED_KEY;
                if (pin_length == WIFI_WEP64_KEY_MAX_LENGTH)
                {
                    status = (ERR_IS_NOTOK(memcpy_s(
                        (void *)encryption_info->encryption.wifi_wep64.key,
                        (rsize_t)WIFI_WEP64_KEY_MAX_LENGTH, (const void *)pin, (rsize_t)WIFI_WEP64_KEY_MAX_LENGTH))) ?
                        VWSS_API_STATUS_PIN_FORMAT_ERROR : VWSS_API_STATUS_OK;
                }
                else if (pin_length == WIFI_WEP64_KEY_MAX_HEX_LENGTH)
                {
                    /* For WEP64 encryption type AP, password can be hexadecimal password.
                    Hexadecimal password should be converted to ASCII string and use that
                    string for WIFI connection */
                    status = ConvertHexToASCIIString(pin, encryption_info->encryption.wifi_wep64.key);
                }
                else
                {
                    VWSS_LOG_ERROR(("Invalid Pin Format"));
                    status = VWSS_API_STATUS_PIN_FORMAT_ERROR;
                }
                break;

            case WIFI_ENCRYPTION_WEP128:
                encryption_info->encryption.wifi_wep128.auth_alg = WIFI_WEP_AUTH_ALG_SHARED_KEY;
                if (pin_length == WIFI_WEP128_KEY_MAX_LENGTH)
                {
                    status = (ERR_IS_NOTOK(memcpy_s(
                        (void *)encryption_info->encryption.wifi_wep128.key,
                        (rsize_t)WIFI_WEP128_KEY_MAX_LENGTH, (const void *)pin, (rsize_t)WIFI_WEP128_KEY_MAX_LENGTH))) ?
                        VWSS_API_STATUS_PIN_FORMAT_ERROR : VWSS_API_STATUS_OK;
                }
                else if (pin_length == WIFI_WEP128_KEY_MAX_HEX_LENGTH)
                {
                    /* For WEP128 encryption type AP, password can be hexadecimal password.
                    Hexadecimal password should be converted to ASCII string and use that
                    string for WIFI connection */
                    status = ConvertHexToASCIIString(pin, encryption_info->encryption.wifi_wep128.key);
                }
                else
                {
                    VWSS_LOG_ERROR(("Invalid Pin Format"));
                    status = VWSS_API_STATUS_PIN_FORMAT_ERROR;
                }
                break;

            case WIFI_ENCRYPTION_WPA:
            case WIFI_ENCRYPTION_WPA2:
                if (pin_length > 0 && pin_length < WIFI_WPA_ASCII_KEY_MAX_LENGTH)
                {
                    encryption_info->encryption.wifi_wpa.is_ascii = TRUE;
                    encryption_info->encryption.wifi_wpa.wpa_select.pass_phrase.length =
                        strnlen_s((const char *)pin,WIFI_WPA_ASCII_KEY_MAX_LENGTH);

                    status = (ERR_IS_NOTOK(strcpy_s(
                        (char *)encryption_info->encryption.wifi_wpa.wpa_select.pass_phrase.pass_phrase,
                        (rsize_t)WIFI_WPA_ASCII_KEY_MAX_LENGTH,(const char *)pin))) ?
                        VWSS_API_STATUS_PIN_FORMAT_ERROR : VWSS_API_STATUS_OK;
                }
                else if (pin_length == WIFI_WPA_ASCII_KEY_MAX_LENGTH)
                {
                    encryption_info->encryption.wifi_wpa.is_ascii = FALSE;
                    /* For WPA/WPA2 encryption type AP, password can be hexadecimal password.
                    Hexadecimal password should be converted to ASCII string and use that
                    string for WIFI connection */
                    status = ConvertHexToASCIIString(pin,
                        encryption_info->encryption.wifi_wpa.wpa_select.pre_shared_key);
                }
                else
                {
                    VWSS_LOG_ERROR(("Invalid Pin Format"));
                    status = VWSS_API_STATUS_PIN_FORMAT_ERROR;
                }
                break;

            default:
                VWSS_LOG_ERROR(("Invalid \"encryptionType\""));
                break;
            }
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static UBYTE GetWifiMandatoryParams(UBYTE connection_type)
{
    UBYTE mandatory_params = 0;

    VWSS_LOG_FN_ENTRY();

    switch (connection_type)
    {
        case WIFI_CONNECTION_TYPE_MANUAL:
        case WIFI_CONNECTION_TYPE_NETWORK:
            SET_BIT(mandatory_params, JSON_REF_DEVICE_WIFI_PARAM_SSID);
            SET_BIT(mandatory_params, JSON_REF_DEVICE_WIFI_PARAM_ENCRYPTION_TYPE);
            SET_BIT(mandatory_params, JSON_REF_DEVICE_WIFI_PARAM_PIN);
            break;

        case WIFI_CONNECTION_TYPE_WPS_PIN_BASED:
        case WIFI_CONNECTION_TYPE_WPS_PUSH_BUTTON:
            break;

        default:
            VWSS_LOG_ERROR(("Invalid \"connectionType\""));
            break;
    }

    VWSS_LOG_FN_EXIT(VWSS_API_STATUS_OK);
    return mandatory_params;
}

static SYSTEM_STATUS ParseWifiAccessPointParamsQuery(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_INVALID_PARAMETER;
    const UBYTE *param_name = NULL;
    const UBYTE *param_value = NULL;
    USHORT param_name_len = 0;
    USHORT param_value_len = 0;
    USHORT query_offset = 0;
    USHORT idx = 0;
    USHORT max_num = 0;
    int str_operation_ret_status = EOK;
    int safec_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    /* Default value is false for dupliacte SSIDs*/
    ctx->query_params.wifi_params.allow_duplicate_SSIDs = FALSE;
    /* Default Wifi Network Info source is SCAN */
    ctx->query_params.wifi_params.wifi_network_info_source = REF_DEVICES_SPECIFIC_WIFI_NETWORK_INFO_SOURCE_SCAN;

    if(ctx->request_params->query != NULL && (ctx->request_params->query_length > 1))
    {
        DPA_JSON_UTIL_ParseRestfulQueryString(ctx->request_params->query, ctx->request_params->query_length,
                                                &query_offset,
                                                &param_name, &param_name_len,
                                                &param_value, &param_value_len);

        VWSS_LOG_INFO(("Process parameter len=%u, name=\"%s\","
                                                "value_len=%u, value=\"%s\"",
                                                param_name_len,
                                                param_name,
                                                param_value_len,
                                                param_value));

        if( param_value && param_value_len && param_name && param_name_len )
        {
            if (IS_PARAM_PRESENT(param_name, REF_DEVICES_SETTINGS_WIFI_ALLOW_DUPLICATE_SSIDS,
                param_name_len))
            {
                if (ERR_IS_OK(strcmp_s((const char *)param_value, VWS_TEMP_STRING_LENGTH_8B,
                    (const char *)VWSS_SP_REF_DEVICES_ENABLE_FILTER_DUPLICATE_SSID,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    ctx->query_params.wifi_params.allow_duplicate_SSIDs = TRUE;
                    sys_status = VWSS_API_STATUS_OK;
                }
                else if (ERR_IS_OK(strcmp_s((const char *)param_value, VWS_TEMP_STRING_LENGTH_8B,
                    (const char *)VWSS_SP_REF_DEVICES_DISABLE_FILTER_DUPLICATE_SSID,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    ctx->query_params.wifi_params.allow_duplicate_SSIDs = FALSE;
                    sys_status = VWSS_API_STATUS_OK;
                }
                VWSS_LOG_INFO(("Process parameter::allow_duplicate_SSIDs %d",
                    ctx->query_params.wifi_params.allow_duplicate_SSIDs));
            }
            else if (IS_PARAM_PRESENT(param_name, REF_DEVICES_SETTINGS_WIFI_NETWORKS_INFO_SOURCE,
                param_name_len))
            {
                if( (REF_IS_PARAM_PRESENT(param_value, REF_DEVICES_SETTINGS_WIFI_NETWORKS_INFO_SOURCE_SCAN,
                        param_value_len, safec_ret_status)) && (!safec_ret_status))
                {
                    ctx->query_params.wifi_params.wifi_network_info_source = REF_DEVICES_SPECIFIC_WIFI_NETWORK_INFO_SOURCE_SCAN;
                    sys_status = VWSS_API_STATUS_OK;
                    VWSS_LOG_INFO(("WIFI network info Source SCAN"));
                }
                else if( (REF_IS_PARAM_PRESENT(param_value, REF_DEVICES_SETTINGS_WIFI_NETWORKS_INFO_SOURCE_STORAGE,
                            param_value_len, safec_ret_status)) && (!safec_ret_status))
                {
                    ctx->query_params.wifi_params.wifi_network_info_source = REF_DEVICES_SPECIFIC_WIFI_NETWORK_INFO_SOURCE_STORAGE;
                    sys_status = VWSS_API_STATUS_OK;
                    VWSS_LOG_INFO(("WIFI network info Source STORAGE"));
                }
                VWSS_LOG_INFO(("Process parameter::wifi_network_info_source %d",
                ctx->query_params.wifi_params.wifi_network_info_source));
            }
            else
            {
                VWSS_LOG_WARN(("Unsupported parameter len=%d, name=\"%s\"",
                param_name_len, param_name));
            }
        }
        else
        {
            VWSS_LOG_WARN(("Unsupported parameters name "));
        }
    }
    else
    {
        VWSS_LOG_INFO(("ParseWifiAccessPointParamsQuery didnt find any query params.."));
        sys_status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_INFO(("ParseWifiAccessPointParamsQuery::allow_duplicate_SSIDs %d",
        ctx->query_params.wifi_params.allow_duplicate_SSIDs));
    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}

static SYSTEM_STATUS ParseWifiParamsQuery(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_INVALID_PARAMETER;
    const UBYTE *param_name = NULL;
    const UBYTE *param_value = NULL;
    USHORT param_name_len = 0;
    USHORT param_value_len = 0;
    USHORT query_offset = 0;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    /* Default value is false for including wifi additional info in response */
    ctx->query_params.wifi_params.include_wifi_info = FALSE;

    if(ctx->request_params->query != NULL && (ctx->request_params->query_length > 1))
    {
        DPA_JSON_UTIL_ParseRestfulQueryString(ctx->request_params->query, ctx->request_params->query_length,
                                                &query_offset,
                                                &param_name, &param_name_len,
                                                &param_value, &param_value_len);

        VWSS_LOG_INFO(("Process parameter len=%u, name=\"%s\","
                                                "value_len=%u, value=\"%s\"",
                                                param_name_len,
                                                param_name,
                                                param_value_len,
                                                param_value));

        if( param_value && param_value_len && param_name && param_name_len )
        {
            if (IS_PARAM_PRESENT(param_name, REF_DEVICES_SETTINGS_WIFI_INCLUDE_WIFI_INFO,
                param_name_len))
            {
                if (ERR_IS_OK(strcmp_s((const char *)param_value, VWS_TEMP_STRING_LENGTH_8B,
                    (const char *)JSON_REF_DEVICE_WIFI_AP_INCLUDE_WIFI_INFO_TRUE,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    ctx->query_params.wifi_params.include_wifi_info = TRUE;
                    sys_status = VWSS_API_STATUS_OK;
                }
               else if (ERR_IS_OK(strcmp_s((const char *)param_value, VWS_TEMP_STRING_LENGTH_8B,
                    (const char *)JSON_REF_DEVICE_WIFI_AP_INCLUDE_WIFI_INFO_FALSE,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    ctx->query_params.wifi_params.include_wifi_info = FALSE;
                    sys_status = VWSS_API_STATUS_OK;
                }
                else
                {
                    VWSS_LOG_ERROR(("Unsupported parameter value name = %s, value= %s",
                    param_name, param_value));
                    sys_status = VWSS_API_STATUS_INVALID_PARAMETER;
                }
                VWSS_LOG_INFO(("Process parameter:: Include Wifi additional info %d",
                    ctx->query_params.wifi_params.include_wifi_info));
            }
            else
            {
                VWSS_LOG_ERROR(("Unsupported parameter len=%d, name=\"%s\"",
                param_name_len, param_name));
                sys_status = VWSS_API_STATUS_INVALID_PARAMETER;
            }
        }
        else
        {
            VWSS_LOG_ERROR(("Unsupported parameters name "));
            sys_status = VWSS_API_STATUS_INVALID_PARAMETER;
        }
    }
    else
    {
        VWSS_LOG_INFO(("Did not find any query params.."));
        sys_status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}

#endif /*FEATURE_WIFI_USB_CLIENT_SUPPORT*/
static SYSTEM_STATUS ParseAdParamsQuery(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_INVALID_PARAMETER;
    const UBYTE *param_name = NULL;
    const UBYTE *param_value = NULL;
    USHORT param_name_len = 0;
    USHORT param_value_len = 0;
    USHORT query_offset = 0;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();
    if(ctx->request_params->query != NULL && (ctx->request_params->query_length > 1))
    {
        DPA_JSON_UTIL_ParseRestfulQueryString(ctx->request_params->query, ctx->request_params->query_length,
                                                &query_offset,
                                                &param_name, &param_name_len,
                                                &param_value, &param_value_len);

        VWSS_LOG_INFO(("Process parameter len=%u, name=\"%s\","
                                                "value_len=%u, value=\"%s\"",
                                                param_name_len,
                                                param_name,
                                                param_value_len,
                                                param_value));

        if( param_value && param_value_len && param_name && param_name_len )
        {
            if (IS_PARAM_PRESENT(param_name, REF_DEVICES_DEVICE_STATUS_AD_DIAGNOSTICS_TYPE,
                param_name_len))
            {
                if (ERR_IS_OK(strcmp_s((const char *)param_value, VWS_TEMP_STRING_LENGTH_32B,
                    (const char *)JSON_REF_DEVICE_STATUS_AD_TYPE_ATTRIBUTE,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    ctx->query_params.ad_diag_params.type = REF_DAI_SDK_DIAGNOSTICS_TYPE_ATTRIBUTE;
                    strcpy_s((char *)ctx->query_params.ad_diag_params.type_string,(rsize_t) VWS_TEMP_STRING_LENGTH_32B, (const char *)param_value);
                    sys_status = VWSS_API_STATUS_OK;
                }
               else if (ERR_IS_OK(strcmp_s((const char *)param_value, VWS_TEMP_STRING_LENGTH_32B,
                    (const char *)JSON_REF_DEVICE_STATUS_AD_TYPE_EXPRESSION,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    ctx->query_params.ad_diag_params.type = REF_DAI_SDK_DIAGNOSTICS_TYPE_EXPRESSION;
                    strcpy_s((char *)ctx->query_params.ad_diag_params.type_string,(rsize_t) VWS_TEMP_STRING_LENGTH_32B, (const char *)param_value);
                    sys_status = VWSS_API_STATUS_OK;
                }
               else if (ERR_IS_OK(strcmp_s((const char *)param_value, VWS_TEMP_STRING_LENGTH_32B,
                    (const char *)JSON_REF_DEVICE_STATUS_AD_TYPE_CAMPAIGN,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    ctx->query_params.ad_diag_params.type = REF_DAI_SDK_DIAGNOSTICS_TYPE_CAMPAIGN;
                    strcpy_s((char *)ctx->query_params.ad_diag_params.type_string,(rsize_t) VWS_TEMP_STRING_LENGTH_32B, (const char *)param_value);
                    sys_status = VWSS_API_STATUS_OK;
                }
               else if (ERR_IS_OK(strcmp_s((const char *)param_value, VWS_TEMP_STRING_LENGTH_32B,
                    (const char *)JSON_REF_DEVICE_STATUS_AD_TYPE_TARGET_STATS,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    ctx->query_params.ad_diag_params.type = REF_DAI_SDK_DIAGNOSTICS_TYPE_TARGET_STATS;
                    strcpy_s((char *)ctx->query_params.ad_diag_params.type_string,(rsize_t) VWS_TEMP_STRING_LENGTH_32B, (const char *)param_value);
                    sys_status = VWSS_API_STATUS_OK;
                }
               else if (ERR_IS_OK(strcmp_s((const char *)param_value, VWS_TEMP_STRING_LENGTH_32B,
                    (const char *)JSON_REF_DEVICE_STATUS_AD_TYPE_ASSET_STATUS,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    ctx->query_params.ad_diag_params.type = REF_DAI_SDK_DIAGNOSTICS_TYPE_ASSET_STATUS;
                    strcpy_s((char *)ctx->query_params.ad_diag_params.type_string,(rsize_t) VWS_TEMP_STRING_LENGTH_32B, (const char *)param_value);
                    sys_status = VWSS_API_STATUS_OK;
                }
               else if (ERR_IS_OK(strcmp_s((const char *)param_value, VWS_TEMP_STRING_LENGTH_32B,
                    (const char *)JSON_REF_DEVICE_STATUS_AD_TYPE_RULE,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    ctx->query_params.ad_diag_params.type = REF_DAI_SDK_DIAGNOSTICS_TYPE_RULE;
                    strcpy_s((char *)ctx->query_params.ad_diag_params.type_string,(rsize_t) VWS_TEMP_STRING_LENGTH_32B, (const char *)param_value);
                    sys_status = VWSS_API_STATUS_OK;
                }
               else if (ERR_IS_OK(strcmp_s((const char *)param_value, VWS_TEMP_STRING_LENGTH_32B,
                    (const char *)JSON_REF_DEVICE_STATUS_AD_TYPE_SPLICE,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    ctx->query_params.ad_diag_params.type = REF_DAI_SDK_DIAGNOSTICS_TYPE_SPLICE;
                    strcpy_s((char *)ctx->query_params.ad_diag_params.type_string,(rsize_t) VWS_TEMP_STRING_LENGTH_32B, (const char *)param_value);
                    sys_status = VWSS_API_STATUS_OK;
                }
               else if (ERR_IS_OK(strcmp_s((const char *)param_value, VWS_TEMP_STRING_LENGTH_32B,
                    (const char *)JSON_REF_DEVICE_STATUS_AD_TYPE_SA_SELECTION,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    ctx->query_params.ad_diag_params.type = REF_DAI_SDK_DIAGNOSTICS_TYPE_SA_SELECTION;
                    strcpy_s((char *)ctx->query_params.ad_diag_params.type_string,(rsize_t) VWS_TEMP_STRING_LENGTH_32B, (const char *)param_value);
                    sys_status = VWSS_API_STATUS_OK;
                }
               else if (ERR_IS_OK(strcmp_s((const char *)param_value, VWS_TEMP_STRING_LENGTH_32B,
                    (const char *)JSON_REF_DEVICE_STATUS_AD_TYPE_REPORTING,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    ctx->query_params.ad_diag_params.type = REF_DAI_SDK_DIAGNOSTICS_TYPE_REPORTING;
                    strcpy_s((char *)ctx->query_params.ad_diag_params.type_string,(rsize_t) VWS_TEMP_STRING_LENGTH_32B, (const char *)param_value);
                    sys_status = VWSS_API_STATUS_OK;
                }
               else if (ERR_IS_OK(strcmp_s((const char *)param_value, VWS_TEMP_STRING_LENGTH_32B,
                    (const char *)JSON_REF_DEVICE_STATUS_AD_TYPE_THREADS,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    ctx->query_params.ad_diag_params.type = REF_DAI_SDK_DIAGNOSTICS_TYPE_THREADS;
                    strcpy_s((char *)ctx->query_params.ad_diag_params.type_string,(rsize_t) VWS_TEMP_STRING_LENGTH_32B, (const char *)param_value);
                    sys_status = VWSS_API_STATUS_OK;
                }
               else if (ERR_IS_OK(strcmp_s((const char *)param_value, VWS_TEMP_STRING_LENGTH_32B,
                    (const char *)JSON_REF_DEVICE_STATUS_AD_TYPE_MPL_PROFILE,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    ctx->query_params.ad_diag_params.type = REF_DAI_SDK_DIAGNOSTICS_TYPE_MPL_PROFILE;
                    strcpy_s((char *)ctx->query_params.ad_diag_params.type_string,(rsize_t) VWS_TEMP_STRING_LENGTH_32B, (const char *)param_value);
                    sys_status = VWSS_API_STATUS_OK;
                }
               else if (ERR_IS_OK(strcmp_s((const char *)param_value, VWS_TEMP_STRING_LENGTH_32B,
                    (const char *)JSON_REF_DEVICE_STATUS_AD_TYPE_THREADS_STACK_INFO,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    ctx->query_params.ad_diag_params.type = REF_DAI_SDK_DIAGNOSTICS_TYPE_THREADS_STACK_INFO;
                    strcpy_s((char *)ctx->query_params.ad_diag_params.type_string,(rsize_t) VWS_TEMP_STRING_LENGTH_32B, (const char *)param_value);
                    sys_status = VWSS_API_STATUS_OK;
                }
                else if (ERR_IS_OK(strcmp_s((const char *)param_value, VWS_TEMP_STRING_LENGTH_32B,
                    (const char *)JSON_REF_DEVICE_STATUS_AD_TYPE_MEMPOOL_INFO,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    ctx->query_params.ad_diag_params.type = REF_DAI_SDK_DIAGNOSTICS_TYPE_MEMPOOL_INFO;
                    strcpy_s((char *)ctx->query_params.ad_diag_params.type_string,(rsize_t) VWS_TEMP_STRING_LENGTH_32B, (const char *)param_value);
                    sys_status = VWSS_API_STATUS_OK;
                }
                else if (ERR_IS_OK(strcmp_s((const char *)param_value, VWS_TEMP_STRING_LENGTH_32B,
                    (const char *)JSON_REF_DEVICE_STATUS_AD_TYPE_PROCFS,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    ctx->query_params.ad_diag_params.type = REF_DAI_SDK_DIAGNOSTICS_TYPE_PROCFS;
                    strcpy_s((char *)ctx->query_params.ad_diag_params.type_string,(rsize_t) VWS_TEMP_STRING_LENGTH_32B, (const char *)param_value);
                    sys_status = VWSS_API_STATUS_OK;
                }
                else if (ERR_IS_OK(strcmp_s((const char *)param_value, VWS_TEMP_STRING_LENGTH_32B,
                    (const char *)JSON_REF_DEVICE_STATUS_AD_TYPE_THREAD_EVENTS,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    ctx->query_params.ad_diag_params.type = REF_DAI_SDK_DIAGNOSTICS_TYPE_THREAD_EVENTS;
                    strcpy_s((char *)ctx->query_params.ad_diag_params.type_string,(rsize_t) VWS_TEMP_STRING_LENGTH_32B, (const char *)param_value);
                    sys_status = VWSS_API_STATUS_OK;
                }
                else if (ERR_IS_OK(strcmp_s((const char *)param_value, VWS_TEMP_STRING_LENGTH_32B,
                    (const char *)JSON_REF_DEVICE_STATUS_AD_TYPE_SESSION_STATES,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    ctx->query_params.ad_diag_params.type = REF_DAI_SDK_DIAGNOSTICS_TYPE_SESSION_STATES;
                    strcpy_s((char *)ctx->query_params.ad_diag_params.type_string,(rsize_t) VWS_TEMP_STRING_LENGTH_32B, (const char *)param_value);
                    sys_status = VWSS_API_STATUS_OK;
                }
                else if (ERR_IS_OK(strcmp_s((const char *)param_value, VWS_TEMP_STRING_LENGTH_32B,
                    (const char *)JSON_REF_DEVICE_STATUS_AD_TYPE_D1_INFO,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    ctx->query_params.ad_diag_params.type = REF_DAI_SDK_DIAGNOSTICS_TYPE_D1_INFO;
                    strcpy_s((char *)ctx->query_params.ad_diag_params.type_string,(rsize_t) VWS_TEMP_STRING_LENGTH_32B, (const char *)param_value);
                    sys_status = VWSS_API_STATUS_OK;
                }
                else if (ERR_IS_OK(strcmp_s((const char *)param_value, VWS_TEMP_STRING_LENGTH_32B,
                    (const char *)JSON_REF_DEVICE_STATUS_AD_TYPE_D2_INFO,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    ctx->query_params.ad_diag_params.type = REF_DAI_SDK_DIAGNOSTICS_TYPE_D2_INFO;
                    strcpy_s((char *)ctx->query_params.ad_diag_params.type_string,(rsize_t) VWS_TEMP_STRING_LENGTH_32B, (const char *)param_value);
                    sys_status = VWSS_API_STATUS_OK;
                }
                else if (ERR_IS_OK(strcmp_s((const char *)param_value, VWS_TEMP_STRING_LENGTH_32B,
                    (const char *)JSON_REF_DEVICE_STATUS_AD_TYPE_SCD_STATS,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    ctx->query_params.ad_diag_params.type = REF_DAI_SDK_DIAGNOSTICS_TYPE_SCD_STATS;
                    strcpy_s((char *)ctx->query_params.ad_diag_params.type_string,(rsize_t) VWS_TEMP_STRING_LENGTH_32B, (const char *)param_value);
                    sys_status = VWSS_API_STATUS_OK;
                }
                else if (ERR_IS_OK(strcmp_s((const char *)param_value, VWS_TEMP_STRING_LENGTH_32B,
                    (const char *)JSON_REF_DEVICE_STATUS_AD_TYPE_PARTIAL_ASSET_STATS,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    ctx->query_params.ad_diag_params.type = REF_DAI_SDK_DIAGNOSTICS_TYPE_PARTIAL_ASSET_STATS;
                    strcpy_s((char *)ctx->query_params.ad_diag_params.type_string,(rsize_t) VWS_TEMP_STRING_LENGTH_32B, (const char *)param_value);
                    sys_status = VWSS_API_STATUS_OK;
                }
                else if (ERR_IS_OK(strcmp_s((const char *)param_value, VWS_TEMP_STRING_LENGTH_32B,
                    (const char *)JSON_REF_DEVICE_STATUS_AD_TYPE_FAILED_ASSET_STATS,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    ctx->query_params.ad_diag_params.type = REF_DAI_SDK_DIAGNOSTICS_TYPE_FAILED_ASSET_STATS;
                    strcpy_s((char *)ctx->query_params.ad_diag_params.type_string,(rsize_t) VWS_TEMP_STRING_LENGTH_32B, (const char *)param_value);
                    sys_status = VWSS_API_STATUS_OK;
                }
                else if (ERR_IS_OK(strcmp_s((const char *)param_value, VWS_TEMP_STRING_LENGTH_32B,
                    (const char *)JSON_REF_DEVICE_STATUS_AD_TYPE_PROCESS_INFO,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    ctx->query_params.ad_diag_params.type = REF_DAI_SDK_DIAGNOSTICS_TYPE_PROCESS_INFO;
                    strcpy_s((char *)ctx->query_params.ad_diag_params.type_string,(rsize_t) VWS_TEMP_STRING_LENGTH_32B, (const char *)param_value);
                    sys_status = VWSS_API_STATUS_OK;
                }
                else if (ERR_IS_OK(strcmp_s((const char *)param_value, VWS_TEMP_STRING_LENGTH_32B,
                    (const char *)JSON_REF_DEVICE_STATUS_AD_TYPE_CWT_CHANNELS,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    ctx->query_params.ad_diag_params.type = REF_DAI_SDK_DIAGNOSTICS_TYPE_CWT_CHANNEL_LIST;
                    strcpy_s((char *)ctx->query_params.ad_diag_params.type_string,(rsize_t) VWS_TEMP_STRING_LENGTH_32B, (const char *)param_value);
                    sys_status = VWSS_API_STATUS_OK;
                }
                else if (ERR_IS_OK(strcmp_s((const char *)param_value, VWS_TEMP_STRING_LENGTH_32B,
                    (const char *)JSON_REF_DEVICE_STATUS_AD_TYPE_WHITE_LIST,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    ctx->query_params.ad_diag_params.type = REF_DAI_SDK_DIAGNOSTICS_TYPE_WHITE_LIST;
                    strcpy_s((char *)ctx->query_params.ad_diag_params.type_string,(rsize_t) VWS_TEMP_STRING_LENGTH_32B, (const char *)param_value);
                    sys_status = VWSS_API_STATUS_OK;
                }
                else if (ERR_IS_OK(strcmp_s((const char *)param_value, VWS_TEMP_STRING_LENGTH_32B,
                    (const char *)JSON_REF_DEVICE_STATUS_AD_TYPE_IP_REPORTING,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    ctx->query_params.ad_diag_params.type = REF_DAI_SDK_DIAGNOSTICS_TYPE_IP_REPORTING;
                    strcpy_s((char *)ctx->query_params.ad_diag_params.type_string,(rsize_t) VWS_TEMP_STRING_LENGTH_32B, (const char *)param_value);
                    sys_status = VWSS_API_STATUS_OK;
                }
                else if (ERR_IS_OK(strcmp_s((const char *)param_value, VWS_TEMP_STRING_LENGTH_32B,
                    (const char *)JSON_REF_DEVICE_STATUS_AD_TYPE_IP_IRIS_STAT,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    ctx->query_params.ad_diag_params.type = REF_DAI_SDK_DIAGNOSTICS_TYPE_IP_IRIS_STAT;
                    strcpy_s((char *)ctx->query_params.ad_diag_params.type_string,(rsize_t) VWS_TEMP_STRING_LENGTH_32B, (const char *)param_value);
                    sys_status = VWSS_API_STATUS_OK;
                }
                else if (ERR_IS_OK(strcmp_s((const char *)param_value, VWS_TEMP_STRING_LENGTH_32B,
                    (const char *)JSON_REF_DEVICE_STATUS_AD_TYPE_IP_DISCOVERY,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    ctx->query_params.ad_diag_params.type = REF_DAI_SDK_DIAGNOSTICS_TYPE_IP_DISCOVERY;
                    strcpy_s((char *)ctx->query_params.ad_diag_params.type_string,(rsize_t) VWS_TEMP_STRING_LENGTH_32B, (const char *)param_value);
                    sys_status = VWSS_API_STATUS_OK;
                }
                else if (ERR_IS_OK(strcmp_s((const char *)param_value, VWS_TEMP_STRING_LENGTH_32B,
                    (const char *)JSON_REF_DEVICE_STATUS_AD_TYPE_IP_CHANNELS,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    ctx->query_params.ad_diag_params.type = REF_DAI_SDK_DIAGNOSTICS_TYPE_IP_CHANNELS;
                    strcpy_s((char *)ctx->query_params.ad_diag_params.type_string,(rsize_t) VWS_TEMP_STRING_LENGTH_32B, (const char *)param_value);
                    sys_status = VWSS_API_STATUS_OK;
                }
                else if (ERR_IS_OK(strcmp_s((const char *)param_value, VWS_TEMP_STRING_LENGTH_32B,
                    (const char *)JSON_REF_DEVICE_STATUS_AD_TYPE_IP_PREFETCH_LIST,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    ctx->query_params.ad_diag_params.type = REF_DAI_SDK_DIAGNOSTICS_TYPE_IP_PREFETCH_LIST;
                    strcpy_s((char *)ctx->query_params.ad_diag_params.type_string,(rsize_t) VWS_TEMP_STRING_LENGTH_32B, (const char *)param_value);
                    sys_status = VWSS_API_STATUS_OK;
                }
                else if (ERR_IS_OK(strcmp_s((const char *)param_value, VWS_TEMP_STRING_LENGTH_32B,
                    (const char *)JSON_REF_DEVICE_STATUS_AD_TYPE_IP_PREFETCH_LIST,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    ctx->query_params.ad_diag_params.type = REF_DAI_SDK_DIAGNOSTICS_TYPE_IP_PREFETCH_LIST;
                    strcpy_s((char *)ctx->query_params.ad_diag_params.type_string,(rsize_t) VWS_TEMP_STRING_LENGTH_32B, (const char *)param_value);
                    sys_status = VWSS_API_STATUS_OK;
                }
                else if (ERR_IS_OK(strcmp_s((const char *)param_value, VWS_TEMP_STRING_LENGTH_32B,
                    (const char *)JSON_REF_DEVICE_STATUS_AD_TYPE_IP_ASSET_STAT,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    ctx->query_params.ad_diag_params.type = REF_DAI_SDK_DIAGNOSTICS_TYPE_IP_ASSET_STATUS;
                    strcpy_s((char *)ctx->query_params.ad_diag_params.type_string,(rsize_t) VWS_TEMP_STRING_LENGTH_32B, (const char *)param_value);
                    sys_status = VWSS_API_STATUS_OK;
                }
                else if (ERR_IS_OK(strcmp_s((const char *)param_value, VWS_TEMP_STRING_LENGTH_32B,
                    (const char *)JSON_REF_DEVICE_STATUS_AD_TYPE_IP_SPLICE,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    ctx->query_params.ad_diag_params.type = REF_DAI_SDK_DIAGNOSTICS_TYPE_IP_SPLICE;
                    strcpy_s((char *)ctx->query_params.ad_diag_params.type_string,(rsize_t) VWS_TEMP_STRING_LENGTH_32B, (const char *)param_value);
                    sys_status = VWSS_API_STATUS_OK;
                }
                else if (ERR_IS_OK(strcmp_s((const char *)param_value, VWS_TEMP_STRING_LENGTH_32B,
                    (const char *)JSON_REF_DEVICE_STATUS_AD_TYPE_IP_DECISION,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    ctx->query_params.ad_diag_params.type = REF_DAI_SDK_DIAGNOSTICS_TYPE_IP_DECISION;
                    strcpy_s((char *)ctx->query_params.ad_diag_params.type_string,(rsize_t) VWS_TEMP_STRING_LENGTH_32B, (const char *)param_value);
                    sys_status = VWSS_API_STATUS_OK;
                }
                else if (ERR_IS_OK(strcmp_s((const char *)param_value, VWS_TEMP_STRING_LENGTH_32B,
                    (const char *)JSON_REF_DEVICE_STATUS_AD_TYPE_IP_SA_SELECTION,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    ctx->query_params.ad_diag_params.type = REF_DAI_SDK_DIAGNOSTICS_TYPE_IP_SA_SELECTION;
                    strcpy_s((char *)ctx->query_params.ad_diag_params.type_string,(rsize_t) VWS_TEMP_STRING_LENGTH_32B, (const char *)param_value);
                    sys_status = VWSS_API_STATUS_OK;
                }
                else if (ERR_IS_OK(strcmp_s((const char *)param_value, VWS_TEMP_STRING_LENGTH_32B,
                    (const char *)JSON_REF_DEVICE_STATUS_AD_TYPE_IP_NW_INFO,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    ctx->query_params.ad_diag_params.type = REF_DAI_SDK_DIAGNOSTICS_TYPE_IP_NW_TRANSACTION;
                    strcpy_s((char *)ctx->query_params.ad_diag_params.type_string,(rsize_t) VWS_TEMP_STRING_LENGTH_32B, (const char *)param_value);
                    sys_status = VWSS_API_STATUS_OK;
                }
                else if (ERR_IS_OK(strcmp_s((const char *)param_value, VWS_TEMP_STRING_LENGTH_32B,
                    (const char *)JSON_REF_DEVICE_STATUS_AD_TYPE_IP_TRACE_INFO,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    ctx->query_params.ad_diag_params.type = REF_DAI_SDK_DIAGNOSTICS_TYPE_IP_TRACE_INFO;
                    strcpy_s((char *)ctx->query_params.ad_diag_params.type_string,(rsize_t) VWS_TEMP_STRING_LENGTH_32B, (const char *)param_value);
                    sys_status = VWSS_API_STATUS_OK;
                }
                else if (ERR_IS_OK(strcmp_s((const char *)param_value, VWS_TEMP_STRING_LENGTH_32B,
                    (const char *)JSON_REF_DEVICE_STATUS_IRIS_OPMODE,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    ctx->query_params.ad_diag_params.type = REF_DAI_SDK_DIAGNOSTICS_TYPE_IRIS_OPMODE;
                    strcpy_s((char *)ctx->query_params.ad_diag_params.type_string,(rsize_t) VWS_TEMP_STRING_LENGTH_32B, (const char *)param_value);
                    sys_status = VWSS_API_STATUS_OK;
                }
                else
                {
                    VWSS_LOG_ERROR(("Unsupported parameter value name = %s, value= %s",
                    param_name, param_value));
                    sys_status = VWSS_API_STATUS_INVALID_PARAMETER;
                }
                VWSS_LOG_INFO(("Process parameter:: ad_diag_params.type %d %s ",
                    ctx->query_params.ad_diag_params.type,ctx->query_params.ad_diag_params.type_string));
            }
            else
            {
                VWSS_LOG_ERROR(("Unsupported parameter len=%d, name=\"%s\"",
                param_name_len, param_name));
                sys_status = VWSS_API_STATUS_INVALID_PARAMETER;
            }
        }
        else
        {
            VWSS_LOG_ERROR(("Unsupported parameters name "));
            sys_status = VWSS_API_STATUS_INVALID_PARAMETER;
        }
    }
    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}

#ifdef FEATURE_WIFI_AP_SUPPORT
static SYSTEM_STATUS ParseAndGetWifiGWAccessPointOpStatus(
SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetBooleanValueFromJSON(
        json_item, JSON_REF_DEVICE_WIFI_GW_ACCESSPOINT_OPERATING_STATUS,
        &(ctx->payload_params.settings_params.wifi_ap_opstatus))))
    {
        VWSS_LOG_ERROR(("PARAM \"operating Status\" is not passed"));
        status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
    }

    VWSS_LOG_FN_EXIT(status);
     return status;

}

static SYSTEM_STATUS ParseAndGetWifiGWAccessPointParams(SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INVALID_PARAMETER;
    SYSTEM_STATUS tempstatus = VWSS_API_STATUS_INVALID_PARAMETER;
    UBYTE freq_band[VWS_TEMP_STRING_LENGTH_8B] = {0};
    USHORT json_parse_idx = 0;
    USHORT json_parse_max = 0;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetStringValueFromJSON(json_item,
        JSON_REF_DEVICE_WIFI_GW_ACCESSPOINT_SSID,
        (char *)ctx->payload_params.settings_params.wifi_ap_config.ap_ssid,
        WIFI_ACCESS_POINT_NAME_MAX_LENGTH)))
    {
        VWSS_LOG_ERROR(("Param \"networkName\" is not passed"));
        goto Exit;
    }

    if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetStringValueFromJSON(
        json_item, JSON_REF_DEVICE_WIFI_GW_ACCESSPOINT_KEY,
        (char *)ctx->payload_params.settings_params.wifi_ap_config.key,WIFI_WPA_ASCII_KEY_MAX_LENGTH)))
    {
        VWSS_LOG_ERROR(("Param \"password\" is not passed"));
        goto Exit;
    }

    if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetItemValueFromJSON(json_item,
        JSON_REF_DEVICE_WIFI_GW_ACCESSPOINT_CHANNEL,
        &ctx->payload_params.settings_params.wifi_ap_config.ap_channel)))
    {
        VWSS_LOG_ERROR(("Param \"channel\" is not passed"));
        goto Exit;
    }

    if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetStringValueFromJSON(json_item,
       JSON_REF_DEVICE_WIFI_GW_ACCESSPOINT_FREQ_BAND,(char *)freq_band, VWS_TEMP_STRING_LENGTH_8B)))
    {
        VWSS_LOG_ERROR(("Param \"frequencyBand\" is not passed EXIT"));
        goto Exit;
    }
    else
    {
    /*Map the string in to a int value and assign it to the ctx*/
        json_parse_max = NELEMENTS(f_ref_wifi_gw_accespoint_freq);
        for (json_parse_idx = 0;
        json_parse_idx < json_parse_max;
        json_parse_idx++)
        {
            if (ERR_IS_OK(strcmp_s((const char *)freq_band,
            VWS_TEMP_STRING_LENGTH_8B,
            (const char *)f_ref_wifi_gw_accespoint_freq[json_parse_idx].key,
            &str_operation_ret_status)) && (!str_operation_ret_status))
            {
                ctx->payload_params.settings_params.wifi_ap_config.frequency_band =
                f_ref_wifi_gw_accespoint_freq[json_parse_idx].value;
                status = VWSS_API_STATUS_OK;
                tempstatus = VWSS_API_STATUS_OK;
                break;
            }
    }
    if(tempstatus != VWSS_API_STATUS_OK)
    {
      status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    }

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}


#endif /*FEATURE_WIFI_AP_SUPPORT*/

#ifdef FEATURE_HMC_NWMGR_SUPPORTED
static SYSTEM_STATUS ParseAndGetNetworkPreference(SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INVALID_PARAMETER;
    UBYTE returnPath[VWS_TEMP_STRING_LENGTH_16B] = {0};
    USHORT json_parse_idx = 0;
    USHORT json_parse_max = 0;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetStringValueFromJSON(json_item, REF_DEVICES_SETTINGS_NETWORK_PREFERENCE,
        (char *)returnPath, VWS_TEMP_STRING_LENGTH_16B)))
    {
        VWSS_LOG_ERROR(("PARAM \" returnPath \" is not passed"));
        status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
    }
    else
    {
        /*Map the string in to a int value and assign it to the ctx*/
        json_parse_max = NELEMENTS(f_ref_return_path);

         for (json_parse_idx = 0;
            json_parse_idx < json_parse_max;
            json_parse_idx++)
        {
            if (ERR_IS_OK(strcmp_s((const char *)returnPath,
                VWS_TEMP_STRING_LENGTH_16B,
                (const char *)f_ref_return_path[json_parse_idx].key,
                &str_operation_ret_status)) && (!str_operation_ret_status))
            {
                ctx->payload_params.settings_params.return_path.device_type =
                f_ref_return_path[json_parse_idx].value;
                status = VWSS_API_STATUS_OK;
                break;
            }
        }
        ctx->payload_params.settings_params.return_path.port_index = 0;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}
#endif


static SYSTEM_STATUS ParseLNBPayload(SYSTEMUTIL_JSON_Item json_item,
                            UBYTE lnb_id, SP_REF_LNB_SETTINGS_PARAMS *lnb_settings)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    NETWORK_CONFIG net_config = {{{0}}};
    LNB_CONFIG_EX default_lnb = {0};
    UBYTE lnbType[VWS_TEMP_STRING_LENGTH_32B] = {0};
    UBYTE polarisationMode[VWS_TEMP_STRING_LENGTH_32B] = {0};
    UBYTE westEastFlag[VWS_TEMP_STRING_LENGTH_8B] = {0};
    UBYTE diseqcPort[VWS_TEMP_STRING_LENGTH_32B] = {0};
    UBYTE lnb_22khz_tone[VWS_TEMP_STRING_LENGTH_16B] = {0};
    USHORT network_id = 0U;
    CLIENT_NETWORK_INFO client_info = {0};

    VWSS_LOG_FN_ENTRY();

    do
    {
        if (OK != ENGAPIStorageGetLNBConfig(lnb_id, &default_lnb))
        {
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }
        if (OK != ENGAPIStorageGetNetworkConfig(lnb_id, &net_config))
        {
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        /*Filling Mandatory params*/
        if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetStringValueFromJSON(
                json_item, JSON_REF_DEVICE_SETTINGS_LNB_TYPE,
                (char *)lnbType, VWS_TEMP_STRING_LENGTH_32B)))
        {
            VWSS_LOG_ERROR(("PARAM \"lnbType\" is not passed"));
            status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetStringValueFromJSON(
                json_item, JSON_REF_DEVICE_SETTINGS_LNB_POLARISATION_MODE,
                (char *)polarisationMode, VWS_TEMP_STRING_LENGTH_32B)))
        {
            VWSS_LOG_ERROR(("PARAM \"polarisationMode\" is not passed"));
            status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetItemValueFromJSON(
                json_item, JSON_REF_DEVICE_SETTINGS_LNB_LOW_FREQ,
                &lnb_settings->lnb_config.lo1)))
        {
            VWSS_LOG_ERROR(("PARAM \"loFrequency\" is not passed"));
            status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetItemValueFromJSON(
                json_item, JSON_REF_DEVICE_SETTINGS_LNB_HIGH_FREQ,
                &lnb_settings->lnb_config.lo2)))
        {
            VWSS_LOG_ERROR(("PARAM \"hiFrequency\" is not passed"));
            status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(status = FillLnbType(&lnb_settings->lnb_config, lnbType)))
        {
            VWSS_LOG_ERROR(("lnbType is invalid"));
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(status = FillFrequencyRange(&lnb_settings->lnb_config)))
        {
            VWSS_LOG_ERROR(("lo1 and/or lo2 frequency is invalid"));
            break;
        }
        if ((!SYSTEM_STATUS_IS_OK(status = FillPolarisationMode(
                &lnb_settings->lnb_config, polarisationMode))))
        {
            VWSS_LOG_ERROR(("polarisationMode is invalid"));
            break;
        }

        /*Filling Non-Mandatory params*/
        if (VWSS_API_STATUS_OK != VWSS_UTIL_GetItemValueFromJSON(
                json_item, JSON_REF_DEVICE_SETTINGS_LNB_NETWORK_ID,
                &network_id))
        {
            VWSS_LOG_WARN(("PARAM \"networkId\" is not passed"));
            /* Use the existing networkId*/
            network_id = net_config.network_id;
        }
        else if(net_config.network_id != network_id)
        {
            /* Satellite changed. Get the new satellite params*/
            if(ERROR == CLIENT_GetClientNetworkInfoByNetworkID(network_id, &client_info))
            {
                VWSS_LOG_ERROR(("networkId is invalid [%d]", network_id));
                status = VWSS_API_STATUS_INVALID_PARAMETER;
                break;
            }
            else
            {
                net_config.transport_stream.ts_delivery_descriptor = client_info.tuning_data;
            }
        }
        lnb_settings->network_id = network_id;

        if (VWSS_API_STATUS_OK != VWSS_UTIL_GetItemValueFromJSON(
                json_item, JSON_REF_DEVICE_SETTINGS_LNB_SWITCH_POINT,
                &lnb_settings->lnb_config.sw_point))
        {
            VWSS_LOG_WARN(("PARAM \"switchPoint\" is not passed"));
            lnb_settings->lnb_config.sw_point = default_lnb.sw_point;
        }

        if (VWSS_API_STATUS_OK != VWSS_UTIL_GetItemValueFromJSON(
            json_item, JSON_REF_DEVICE_SETTINGS_LNB_ORBITAL_POS,
            &lnb_settings->lnb_config.orbital_position))
        {
            VWSS_LOG_WARN(("PARAM \"orbitalPosition\" is not passed"));
            lnb_settings->lnb_config.orbital_position =
            net_config.transport_stream.ts_delivery_descriptor.network.satellite.orbital_position;
        }

        if (VWSS_API_STATUS_OK != VWSS_UTIL_GetStringValueFromJSON(
                json_item, JSON_REF_DEVICE_SETTINGS_LNB_WE_FLAG,
                (char *)westEastFlag, VWS_TEMP_STRING_LENGTH_8B))
        {
            VWSS_LOG_WARN(("PARAM \"westEastFlag\" is not passed"));
            lnb_settings->lnb_config.west_east_flag =
            net_config.transport_stream.ts_delivery_descriptor.network.satellite.west_east_flag;
        }
        else if ((!SYSTEM_STATUS_IS_OK(status = FillWestEastFlag(&lnb_settings->lnb_config,
                westEastFlag))))
        {
            VWSS_LOG_ERROR(("westEastFlag is invalid"));
            break;
        }

        if (VWSS_API_STATUS_OK != VWSS_UTIL_GetStringValueFromJSON(
                json_item, JSON_REF_DEVICE_SETTINGS_LNB_DISEQC_PORT,
                (char *)diseqcPort, VWS_TEMP_STRING_LENGTH_32B))
        {
            VWSS_LOG_WARN(("PARAM \"diSEqCPort\" is not passed"));
            lnb_settings->lnb_config.diseqc_port_mapped = default_lnb.diseqc_port_mapped;
        }
        else if ((!SYSTEM_STATUS_IS_OK(status = FillDiseqcPort(&lnb_settings->lnb_config,
                diseqcPort))))
        {
            VWSS_LOG_ERROR(("Diseqc Port is invalid"));
            break;
        }

        if (VWSS_API_STATUS_OK != VWSS_UTIL_GetItemValueFromJSON(
            json_item, JSON_REF_DEVICE_SETTINGS_LNB_SATCR_NO,
            &lnb_settings->lnb_config.diseqc_satcr_no))
        {
            VWSS_LOG_WARN(("PARAM \"satCRNumber\" is not passed"));
            lnb_settings->lnb_config.diseqc_satcr_no = default_lnb.diseqc_satcr_no;
        }

        if (VWSS_API_STATUS_OK != VWSS_UTIL_GetStringValueFromJSON(
            json_item, JSON_REF_DEVICE_SETTINGS_LNB_22KHZ_TONE,
            (char *)lnb_22khz_tone, VWS_TEMP_STRING_LENGTH_16B))
        {
            VWSS_LOG_WARN(("PARAM \"enable22KhzTone\" is not passed"));
            lnb_settings->lnb_config.lnb_22khz_tone = LNB_22KHZ_TONE_INVALID;
        }
        else if ((!SYSTEM_STATUS_IS_OK(status = Fill22khzTone(&lnb_settings->lnb_config,
            lnb_22khz_tone))))
        {
            VWSS_LOG_ERROR((" \"enable22KhzTone\" value is invalid"));
            break;
        }

    }while (FALSE);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseFtiSetupdone(SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    /*Read fti_setup_done flag from payload*/
    if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetBooleanValueFromJSON(
            json_item, JSON_REF_DEVICE_FTI_SETUP,
            &(ctx->payload_params.settings_params.fti_setup_done))))
    {
        status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
        VWSS_LOG_ERROR(("PARAM \"ftisetupdone flag\" is not passed:returning 0x%x",status));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseFPDisplay(SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    do{
        status = ParseFPType(json_item,ctx);
        if(VWSS_API_STATUS_OK != status){
            VWSS_LOG_ERROR(("Pasrsing of FP Display Type FAILED: status: 0x%x",status));
            break;
        }
        status = ParseFPDisplayAlignment(json_item,ctx);
        if(VWSS_API_STATUS_OK != status){
            VWSS_LOG_ERROR(("Pasrsing of FP Display Alignment FAILED: status: 0x%x",status));
            break;
        }
        status = ParseFPDisplayType(json_item,ctx);
        if(VWSS_API_STATUS_OK != status){
            VWSS_LOG_ERROR(("Pasrsing of FP Display Mode FAILED: status: 0x%x",status));
            break;
        }
        status = ParseFPBlinkCount(json_item, ctx);
        if(VWSS_API_STATUS_OK != status)
        {
            VWSS_LOG_ERROR(("Pasrsing of FP Display count FAILED: status: 0x%x",status));
            break;
        }
        else
        {
            if(ctx->payload_params.settings_params.frontpanel_params.fp_display_type == FP_STATE_CURRENT_TIME)
            {
                status = ParseFPDisplayTimeFormat(json_item,ctx);
                if(VWSS_API_STATUS_OK != status){
                    VWSS_LOG_ERROR(("Pasrsing of FP Display TIME FAILED: status: 0x%x",status));
                    break;
                }
            }
            else if(ctx->payload_params.settings_params.frontpanel_params.fp_display_type == FP_STATE_ALPHANUMERIC)
            {
                if (VWSS_API_STATUS_OK != VWSS_UTIL_GetStringValueFromJSON(
                json_item, JSON_REF_DEVICE_FRONTPANEL_DISPLAY_TEXT,
                &(ctx->payload_params.settings_params.frontpanel_params.fp_display_char), VWS_TEMP_STRING_LENGTH_16B))
                {
                    status = VWSS_API_STATUS_INVALID_PARAMETER;
                    VWSS_LOG_ERROR(("PARAM \"text \" is not passed:returning 0x%x",status));
                    break;
                }
            }
        }
    }
    while(FALSE);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseFPType(
    SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INVALID_PARAMETER;
    USHORT json_parse_idx = 0;
    USHORT json_parse_max = 0;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetStringValueFromJSON(
        json_item, JSON_REF_DEVICE_FRONTPANEL_DISPLAY_TYPE,
        (char *)ctx->payload_params.settings_params.frontpanel_params.fp_type_value, VWS_TEMP_STRING_LENGTH_16B)))
    {
        VWSS_LOG_ERROR(("Param \"type\" is not passed"));
    }
    else
    {
        /* Map the string in to a int value and assign it to the ctx */
        json_parse_max = NELEMENTS(f_ref_device_fp_type_map);
        ctx->payload_params.settings_params.frontpanel_params.fp_type = FP_TYPE_INVALID;

        /* Fill FP Display Type  */
        for (json_parse_idx = 0;
            json_parse_idx < json_parse_max;
            json_parse_idx++)
        {
            if (ERR_IS_OK(strcmp_s((const char *)ctx->payload_params.settings_params.frontpanel_params.fp_type_value,
                VWS_TEMP_STRING_LENGTH_16B,
                (const char *)f_ref_device_fp_type_map[json_parse_idx].key,
                &str_operation_ret_status)) && (!str_operation_ret_status))
            {
                ctx->payload_params.settings_params.frontpanel_params.fp_type =
                    f_ref_device_fp_type_map[json_parse_idx].value;
                status = VWSS_API_STATUS_OK;
                break;
            }
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseFPDisplayTimeFormat(
    SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INVALID_PARAMETER;
    UBYTE fp_time_format[VWS_TEMP_STRING_LENGTH_8B] = {0};
    USHORT json_parse_idx = 0;
    USHORT json_parse_max = 0;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetStringValueFromJSON(
        json_item, JSON_REF_DEVICE_FRONTPANEL_DISPLAY_TIME_FORMAT,
        (char *)fp_time_format, VWS_TEMP_STRING_LENGTH_8B)))
    {
        VWSS_LOG_ERROR(("Param \"timeFormat\" is not passed"));
    }
    else
    {
        /* Map the string in to a int value and assign it to the ctx */
        json_parse_max = NELEMENTS(f_ref_device_fp_time_format);

        /* Fill FP Display Time Format  */
        for (json_parse_idx = 0;
            json_parse_idx < json_parse_max;
            json_parse_idx++)
        {
            if (ERR_IS_OK(strcmp_s((const char *)fp_time_format,
                VWS_TEMP_STRING_LENGTH_8B,
                (const char *)f_ref_device_fp_time_format[json_parse_idx].key,
                &str_operation_ret_status)) && (!str_operation_ret_status))
            {
                ctx->payload_params.settings_params.frontpanel_params.fp_display_timeFormat=
                    f_ref_device_fp_time_format[json_parse_idx].value;
                status = VWSS_API_STATUS_OK;
                break;
            }
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseFPDisplayAlignment(
    SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INVALID_PARAMETER;
    UBYTE fp_alignment[VWS_TEMP_STRING_LENGTH_8B] = {0};
    USHORT json_parse_idx = 0;
    USHORT json_parse_max = 0;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetStringValueFromJSON(
        json_item, JSON_REF_DEVICE_FRONTPANEL_DISPLAY_ALIGNMENT,
        (char *)fp_alignment, VWS_TEMP_STRING_LENGTH_8B)))
    {
        VWSS_LOG_ERROR(("Param \"alignment\" is not passed - But it is an Optional Parameter,So dont throw Error"));
        status = VWSS_API_STATUS_OK;
    }
    else
    {
        /* Map the string in to a int value and assign it to the ctx */
        json_parse_max = NELEMENTS(f_ref_device_fp_alignment);

        /* Fill FP Display Alignment  */
        for (json_parse_idx = 0;
            json_parse_idx < json_parse_max;
            json_parse_idx++)
        {
            if (ERR_IS_OK(strcmp_s((const char *)fp_alignment,
                VWS_TEMP_STRING_LENGTH_8B,
                (const char *)f_ref_device_fp_alignment[json_parse_idx].key,
                &str_operation_ret_status)) && (!str_operation_ret_status))
            {
                ctx->payload_params.settings_params.frontpanel_params.alignment =
                    f_ref_device_fp_alignment[json_parse_idx].value;
                status = VWSS_API_STATUS_OK;
                break;
            }
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseFPDisplayType(
    SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INVALID_PARAMETER;
    UBYTE fp_display_type[VWS_TEMP_STRING_LENGTH_16B] = {0};
    USHORT json_parse_idx = 0;
    USHORT json_parse_max = 0;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetStringValueFromJSON(
        json_item, JSON_REF_DEVICE_FRONTPANEL_DISPLAY_MODE,
        (char *)fp_display_type, VWS_TEMP_STRING_LENGTH_16B)))
    {
        VWSS_LOG_ERROR(("Param \"displayType\" is not passed"));
    }
    else
    {
        /*Map the string in to a int value and assign it to the ctx*/
        json_parse_max = NELEMENTS(f_ref_device_fp_display_type);

        ctx->payload_params.settings_params.frontpanel_params.fp_display_type = FP_STATE_INVALID;
        /* Fill Front Panel Display Mode  */
        for (json_parse_idx = 0;
            json_parse_idx < json_parse_max;
            json_parse_idx++)
        {
            if (ERR_IS_OK(strcmp_s((const char *)fp_display_type,
                VWS_TEMP_STRING_LENGTH_16B,
                (const char *)f_ref_device_fp_display_type[json_parse_idx].key,
                &str_operation_ret_status)) && (!str_operation_ret_status))
            {
                ctx->payload_params.settings_params.frontpanel_params.fp_display_type =
                    f_ref_device_fp_display_type[json_parse_idx].value;
                status = VWSS_API_STATUS_OK;
                break;
            }
        }

        if (VWSS_API_STATUS_OK == status)
        {
            if (ERR_IS_OK(strcmp_s((const char *)ctx->payload_params.settings_params.frontpanel_params.fp_type_value,
                            VWS_TEMP_STRING_LENGTH_16B,
                            (const char *)VWSS_SP_REF_DEVICES_FP_DISPLAY_TYPE_LED_STR,
                            &str_operation_ret_status)) && (!str_operation_ret_status))
            {
                if (ctx->payload_params.settings_params.frontpanel_params.fp_display_type == FP_STATE_CURRENT_TIME ||
                    ctx->payload_params.settings_params.frontpanel_params.fp_display_type == FP_STATE_ALPHANUMERIC ||
                    ctx->payload_params.settings_params.frontpanel_params.fp_display_type == FP_STATE_TEXT_AND_CUR_TIME)
                {
                    ctx->payload_params.settings_params.frontpanel_params.fp_display_type = FP_STATE_INVALID;
                    status = VWSS_API_STATUS_INVALID_PARAMETER;
                }
            }
            else
            {
                if ((ctx->payload_params.settings_params.frontpanel_params.fp_display_type == FP_STATE_PULSE) ||
                    (ctx->payload_params.settings_params.frontpanel_params.fp_display_type == FP_STATE_BLINK))
                {
                    ctx->payload_params.settings_params.frontpanel_params.fp_display_type = FP_STATE_INVALID;
                    status = VWSS_API_STATUS_INVALID_PARAMETER;
                }
            }
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseFPBlinkCount(
    SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx)
{
    int32_t blink_count = 2; /*Default value*/

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetItemValueFromJSON(
        json_item, JSON_REF_DEVICE_FRONTPANEL_DISPLAY_COUNT,&blink_count)))
    {
        VWSS_LOG_INFO(("Param \"count\" is not passed"));
    }
    else
    {
        if (blink_count <= 0)
        {
            VWSS_LOG_ERROR(("Param \"count\" is invalid:%d", blink_count));
            VWSS_LOG_FN_EXIT(VWSS_API_STATUS_INVALID_PARAMETER);
            return VWSS_API_STATUS_INVALID_PARAMETER;
        }
    }
    ctx->payload_params.settings_params.frontpanel_params.blink_count = (UBYTE)blink_count;

    VWSS_LOG_FN_EXIT(VWSS_API_STATUS_OK);

    return VWSS_API_STATUS_OK;
}

static SYSTEM_STATUS ParseUserBandInfo(SYSTEMUTIL_JSON_Item json_item,
                                       SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    USHORT satcr_index = 0;
    USHORT rf_port_index = 0;

    VWSS_LOG_FN_ENTRY();

    ret_status = ParseUserBands(ctx, json_item, satcr_index, rf_port_index);

    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

static SYSTEM_STATUS ParseUserBands(SP_REF_DEVICES_CONTEXT *ctx, SYSTEMUTIL_JSON_Item json_item, USHORT satcr_index,
    USHORT rf_port_index)
{
    SYSTEMUTIL_JSON_Item json_array_item = NULL;
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    LONG frequency = 0;
    int str_operation_ret_status = EOK;
    char userband_id[VWS_TEMP_STRING_LENGTH_16B] = {0};
    char tuner_id[VWS_TEMP_STRING_LENGTH_8B] = {0};
    USHORT userband_number = 0;
    USHORT userband_idx = 0;
    USHORT userband_count = 0;
    UBYTE dummy_val = 0;
    UBYTE tuner_number = 0;

    VWSS_LOG_FN_ENTRY();

    userband_count = SYSTEMUTIL_JSON_Array_GetSize(json_item);

    if (userband_count != MAX_USERBAND)
    {
        VWSS_LOG_ERROR(("UserBand Array size[%d] is not equal to user band max size[%d]",
                         userband_count, MAX_USERBAND));
        ret_status = VWSS_API_STATUS_INVALID_PARAMETER;
        goto Exit;
    }

    for (userband_idx = 0; userband_idx < userband_count; userband_idx++)
    {
        if (!(json_array_item = SYSTEMUTIL_JSON_Array_GetItem(
                                    json_item, userband_idx)))
        {
            VWSS_LOG_ERROR(("JSON ITEM INDEX[%d] NOT FOUND.. ", userband_idx));
            ret_status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
        }
        else if(!SYSTEM_STATUS_IS_OK(ret_status = VWSS_UTIL_GetStringValueFromJSON(
                json_array_item, JSON_REF_DEVICE_SETTINGS_USERBAND_ID,
                (char *)userband_id, VWS_TEMP_STRING_LENGTH_16B)))
        {
            VWSS_LOG_ERROR(("PARAM \"userband_id\" is not passed"));
            ret_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            break;
        }
        else if(!SYSTEM_STATUS_IS_OK(ret_status = VWSS_UTIL_GetItemValueFromJSON(
                json_array_item, JSON_REF_DEVICE_SETTINGS_USERBAND_FREQ,
                (void *)&frequency)))
        {
            VWSS_LOG_ERROR(("PARAM \"frequency\" is not passed"));
            ret_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            break;
        }
        else if(!SYSTEM_STATUS_IS_OK(ret_status = VWSS_UTIL_GetStringValueFromJSON(
                json_array_item, JSON_REF_DEVICE_SETTINGS_USERBAND_TUNER,
                (char *)tuner_id, VWS_TEMP_STRING_LENGTH_8B)))
        {
            VWSS_LOG_ERROR(("PARAM \"tuner_id\" is not passed"));
            ret_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            break;
        }
        else
        {
            if (ERR_IS_OK(strcmp_s((const char *)tuner_id,
                VWS_TEMP_STRING_LENGTH_8B,
                TUNER_INVALID_STR,
                &str_operation_ret_status)) && (!str_operation_ret_status))
            {
                tuner_number = INVALID_TUNER_ID;
            }
            else if ((1 != sscanf((const char *)tuner_id,"%hhu%c", &tuner_number, &dummy_val))||
                EPGE_MAX_NUM_TUNERS <= tuner_number)
            {
                VWSS_LOG_ERROR(("tuner id [%d] is not valid", tuner_number));
                ret_status = VWSS_API_STATUS_INVALID_PARAMETER;
                break;
            }

            if ((1 != sscanf((const char *)userband_id,"%hu%c", &userband_number, &dummy_val))||
                MAX_USERBAND <= userband_number)
            {
                VWSS_LOG_ERROR(("userband id [%d] is not valid", userband_number));
                ret_status = VWSS_API_STATUS_INVALID_PARAMETER;
                break;
            }

            ctx->payload_params.settings_params.userband_config[rf_port_index].userbandnumber[userband_idx] = userband_number;
            ctx->payload_params.settings_params.userband_config[rf_port_index].frequency[userband_idx] = frequency;
            ctx->payload_params.settings_params.userband_config[rf_port_index].tuner_id[userband_idx] = tuner_number;
        }
    }

Exit:
    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

static SYSTEM_STATUS ParseSatCrDevicesInfo(SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    USHORT rf_port_index = 0;

    VWSS_LOG_FN_ENTRY();

    ret_status = ParseSatCrDevice(json_item, ctx, rf_port_index);

    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

static SYSTEM_STATUS ParseSatCrDevice(SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx, USHORT rf_port_index)
{
    SYSTEMUTIL_JSON_Item json_userbands_array_item = NULL;
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    USHORT satcr_index = 0;

    VWSS_LOG_FN_ENTRY();

   if(!SYSTEM_STATUS_IS_OK(ret_status = VWSS_UTIL_GetItemValueFromJSON(
        json_item, REF_DEVICES_SETTINGS_SATCR_INDEX,
        (void *)&satcr_index)))
    {
        VWSS_LOG_ERROR(("Satcr index is not present"));
        ret_status = VWSS_API_STATUS_INVALID_PARAMETER;
        goto Exit;
    }
    else if (!SYSTEM_STATUS_IS_OK(ret_status = VWSS_UTIL_GetItemValueFromJSON(json_item,
                REF_DEVICES_SETTINGS_USERBAND, (void *)&json_userbands_array_item)))
    {
        VWSS_LOG_INFO(("satcr userbands property missing param not found !!!!!"));
        goto Exit;
    }
    ret_status = ParseUserBands(ctx, json_userbands_array_item, satcr_index, rf_port_index);
    ctx->payload_params.settings_params.satcr_device_index = satcr_index;

Exit:
    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

static SYSTEM_STATUS ParseRFPortsPayload(SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    SYSTEMUTIL_JSON_Item json_rf_ports_array_item = NULL;
    SYSTEMUTIL_JSON_Item json_rf_port_obj = NULL;
    SYSTEMUTIL_JSON_Item json_satcr_device_obj = NULL;
    LONG port_number = 0;
    USHORT rf_port_idx = 0;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetItemValueFromJSON(json_item,
                REF_DEVICES_SETTINGS_RF_PORTS, (void *)&json_rf_ports_array_item)))
    {
        VWSS_LOG_INFO(("rfPorts property missing, param not found !!!!!"));fflush(stdout);
        status = VWSS_API_STATUS_INVALID_PARAMETER;
        goto Exit;
    }
    else
    {
        ctx->payload_params.settings_params.rf_port_count = SYSTEMUTIL_JSON_Array_GetSize(json_rf_ports_array_item);
    }

    if(EPGE_NV_MAX_PORT < ctx->payload_params.settings_params.rf_port_count)
    {
        VWSS_LOG_ERROR(("RF port Array size[%d] is greater than max value[%d]",
            ctx->payload_params.settings_params.rf_port_count, EPGE_NV_MAX_PORT));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
        goto Exit;
    }
    else
    {
        for (rf_port_idx = 0; rf_port_idx < ctx->payload_params.settings_params.rf_port_count; rf_port_idx++)
        {
            if (!(json_rf_port_obj = SYSTEMUTIL_JSON_Array_GetItem(json_rf_ports_array_item, rf_port_idx)))
            {
                VWSS_LOG_ERROR(("JSON ITEM RF PORT INDEX[%d] NOT FOUND.. ", rf_port_idx));
                status = VWSS_API_STATUS_INVALID_PARAMETER;
                break;
            }
            else if(!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetItemValueFromJSON(
                    json_rf_port_obj, REF_DEVICES_SETTINGS_RF_PORT_NUMBER,
                    (void *)&port_number)))
            {
                VWSS_LOG_ERROR(("PARAM \"portNumber\" is not passed"));
                status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
                break;
            }
            else if(port_number >= EPGE_NV_MAX_PORT)
            {
                VWSS_LOG_ERROR(("Port number is not supported"));
                status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
                break;
            }
            else if(!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetItemValueFromJSON(
                    json_rf_port_obj, REF_DEVICES_SETTINGS_SATCR_DEVICE,
                    (void *)&json_satcr_device_obj)))
            {
                VWSS_LOG_ERROR(("PARAM \"satcrDevice\" is not passed"));
                status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
                break;
            }
            else if(!SYSTEM_STATUS_IS_OK(status = ParseSatCrDevice(json_satcr_device_obj, ctx, rf_port_idx)))
            {
                VWSS_LOG_ERROR(("ParseSatCrDevice failed"));
                status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
                break;
            }
            else
            {
                ctx->payload_params.settings_params.rf_port_index[rf_port_idx] = port_number;
            }
        }
    }

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseDeviceMode(SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INVALID_PARAMETER;
    char src_str[VWS_TEMP_STRING_LENGTH_8B] = {0};
    USHORT json_parse_idx = 0;
    USHORT json_parse_max = 0;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    if (VWSS_API_STATUS_OK != VWSS_UTIL_GetStringValueFromJSON(
        json_item, JSON_REF_DEVICE_DEVICE_MODE,
        (char *)src_str, VWS_TEMP_STRING_LENGTH_8B))
    {
        VWSS_LOG_ERROR(("Param \"deviceMode\" is not passed"));
    }
    else
    {
        /*Map the string in to a int value and assign it to the ctx*/
        json_parse_max = NELEMENTS(f_ref_device_mode_map);

        /* Fill device mode */
        for (json_parse_idx = 0;
            json_parse_idx < json_parse_max;
            json_parse_idx++)
        {
            if (ERR_IS_OK(strcmp_s((const char *)src_str,
                VWS_TEMP_STRING_LENGTH_8B,
                (const char *)f_ref_device_mode_map[json_parse_idx].key,
                &str_operation_ret_status)) && (!str_operation_ret_status))
            {
                ctx->payload_params.settings_params.device_mode =
                    f_ref_device_mode_map[json_parse_idx].value;
                status = VWSS_API_STATUS_OK;
                break;
            }
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

#ifdef FEATURE_BMAIL
static SYSTEM_STATUS ParseBmailPayload(SYSTEMUTIL_JSON_Item root,
                                         SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_OK;
    SYSTEMUTIL_JSON_Item json_item = NULL;
    SYSTEMUTIL_JSON_Item json_array_item = NULL;
    uint32_t array_size = 0;
    uint32_t index = 0;

    VWSS_LOG_FN_ENTRY();

    if (VWSS_API_STATUS_OK != (ret_status = VWSS_UTIL_GetItemValueFromJSON(root,
                                                JSON_REF_DEVICE_BMAIL_MESSAGE_PROP, (void *)&json_item)))
    {
        VWSS_LOG_INFO(("bmailMessageProperties param not found !!!!!"));
        goto Exit;
    }

    if (!(array_size = SYSTEMUTIL_JSON_Array_GetSize(json_item)))
    {
        VWSS_LOG_INFO(("bmailMessageProperties array size is zero !!!!!"));
        goto Exit;
    }

    for (index = 0; index < array_size; index++)
    {
        json_array_item = SYSTEMUTIL_JSON_Array_GetItem(json_item, index);
        if (NULL != json_array_item)
        {
            if(!SYSTEM_STATUS_IS_OK(ret_status = VWSS_UTIL_GetBooleanValueFromJSON(json_array_item,
                            JSON_REF_DEVICE_BMAIL_IS_READ, &(ctx->payload_params.bmail_params.is_read))))
            {
                VWSS_LOG_ERROR(("PARAM \"isRead value\" is not passed"));
                ret_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
                break;
            }
        }
    }

    Exit:
    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;
}
#endif

static SYSTEM_STATUS ParsePvrSettings(SYSTEMUTIL_JSON_Item json_item,
                                           SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    SYSTEMUTIL_JSON_Item sub_root = NULL;
    ULONG start_guard_time = 0;
    ULONG end_guard_time = 0;
    VWSS_LOG_FN_ENTRY();


        /*Since all the params are not mandatory in pvrsettings payload,
          so check for atleast one item is present in payload*/
        if (!(sub_root = SYSTEMUTIL_JSON_Object_GetItem(json_item, JSON_REF_DEVICE_START_GUARD_TIME)) &&
            !(sub_root = SYSTEMUTIL_JSON_Object_GetItem(json_item, JSON_REF_DEVICE_END_GUARD_TIME)))
        {
            VWSS_LOG_ERROR(("No Json item found in PvrSettings payload "));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            return status;
        }

        /* Parse start guard time */
        if(VWSS_API_STATUS_OK != VWSS_UTIL_GetItemValueFromJSON( json_item,
                    JSON_REF_DEVICE_START_GUARD_TIME, &start_guard_time))
        {
            VWSS_LOG_ERROR(("start_guard_time param not passed "));
        }
        else
        {
            ctx->payload_params.settings_params.pvrsettings_params.start_guard_time = SECS_2MILLISECS(start_guard_time);
            /* Setting property associated bit in the property list */
            ctx->payload_params.settings_params.commit_mask |= REF_DEVICES_SETTINGS_PVR_START_GUARD_TIME_MASK;
        }

        /* Parse end guard time */
        if(VWSS_API_STATUS_OK != VWSS_UTIL_GetItemValueFromJSON( json_item,
                    JSON_REF_DEVICE_END_GUARD_TIME, &end_guard_time))
        {
            VWSS_LOG_ERROR(("end_guard_time param not passed "));
        }
        else
        {
            ctx->payload_params.settings_params.pvrsettings_params.end_guard_time = SECS_2MILLISECS(end_guard_time);
            /* Setting property associated bit in the property list */
            ctx->payload_params.settings_params.commit_mask |= REF_DEVICES_SETTINGS_PVR_END_GUARD_TIME_MASK;
        }

        /* TODO: parse reviewbufferdepth and diskmanagement mode properties */

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseSignalMonitor(SYSTEMUTIL_JSON_Item json_item,
                                       SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
    char src_str[VWS_TEMP_STRING_LENGTH_32B] = {0};
    char tuner_id[VWS_TEMP_STRING_LENGTH_8B] = {0};
    int str_operation_ret_status = EOK;
    USHORT json_parse_idx = 0;
    USHORT json_parse_max = 0;
    UBYTE tuner_number = 0;
    UBYTE dummy_val = 0;
    uint8_t is_Pluggable = 0;

    VWSS_LOG_FN_ENTRY();

    if (VWSS_API_STATUS_OK != VWSS_UTIL_GetStringValueFromJSON(
        json_item, JSON_REF_DEVICE_SIGNAL_MONITOR_TUNER_ID,
        (char *)tuner_id, VWS_TEMP_STRING_LENGTH_8B))
    {
        VWSS_LOG_ERROR(("PARAM \"tuner id\" is not passed:returning 0x%x",status));
    }
    else if ((1 != sscanf((const char *)tuner_id,"%hhu%c", &tuner_number, &dummy_val))||
                EPGE_MAX_NUM_TUNERS <= tuner_number)
    {
        VWSS_LOG_ERROR(("tuner id [%d] is not valid", tuner_number));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else if (VWSS_API_STATUS_OK != VWSS_UTIL_GetStringValueFromJSON(
            json_item, JSON_REF_DEVICE_SIGNAL_MONITOR_TUNER_TYPE,
            (char *)src_str, VWS_TEMP_STRING_LENGTH_32B))
    {
        VWSS_LOG_ERROR(("Param \"front end type\" is not passed"));
    }
    else if (VWSS_API_STATUS_OK != VWSS_UTIL_GetBooleanValueFromJSON(json_item,
            JSON_REF_DEVICE_SIGNAL_MONITOR_IS_PLUGGABLE, &is_Pluggable))
    {
        VWSS_LOG_ERROR(("Param \"isPluggable\" is not passed"));
    }
    else
    {
        ctx->payload_params.settings_params.signal_monitor.tuner_number = tuner_number;

        json_parse_max = NELEMENTS(f_ref_front_end_map);

        for (json_parse_idx = 0;
            json_parse_idx < json_parse_max;
            json_parse_idx++)
        {
            if (ERR_IS_OK(strcmp_s((const char *)src_str,
                VWS_TEMP_STRING_LENGTH_32B,
                (const char *)f_ref_front_end_map[json_parse_idx].key,
                &str_operation_ret_status)) && (!str_operation_ret_status))
            {
                ctx->payload_params.settings_params.signal_monitor.front_end_type =
                    f_ref_front_end_map[json_parse_idx].value;
                status = VWSS_API_STATUS_OK;
                break;
            }
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseStandBySettings(SYSTEMUTIL_JSON_Item json_item,
                                           SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    char start_time_str[VWS_TEMP_STRING_LENGTH_32B] = {0};
    char end_time_str[VWS_TEMP_STRING_LENGTH_32B] = {0};
    USHORT hour = 0U;
    USHORT minute = 0U;
    LONG inactive_period = 0;
    LONG warning_period = 0;

    do
    {
        status = VWSS_UTIL_GetItemValueFromJSON(json_item,
                                                JSON_REF_DEVICE_STANDBY_MODE, &ctx->payload_params.settings_params.standby_settings_params.standby_mode);

        if (status != VWSS_API_STATUS_OK)
        {
            VWSS_LOG_ERROR(("standby_mode param not passed "));
            status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            break;
        }

        VWSS_LOG_INFO(( "standby_mode: %d\n", ctx->payload_params.settings_params.standby_settings_params.standby_mode));
        /* Setting property associated bit in the property list */
        ctx->payload_params.settings_params.commit_mask |= REF_DEVICES_SETTINGS_STANDBY_MODE_MASK;

        /*Following params are optional so not returning error status.*/
        if(VWSS_API_STATUS_OK == VWSS_UTIL_GetStringValueFromJSON(json_item,
                                                JSON_REF_DEVICE_STANDBY_START_TIME, (char *)start_time_str, (size_t) VWS_TEMP_STRING_LENGTH_32B)) {
            //time will be in 'hh:mm' format. Convert it to hhmm 24hr format. Ex 23:59 => 2359.
            if(2 == sscanf(start_time_str, "%hu:%hu", &hour, &minute))
            {
                ctx->payload_params.settings_params.standby_settings_params.start_time = (USHORT) (hour * 100 + minute);
                ctx->payload_params.settings_params.commit_mask |= REF_DEVICES_SETTINGS_STANDBY_STRAT_TIME_MASK;
            }
            else
            {
                VWSS_LOG_ERROR(("PARAM \"autoStandbyStartTime\" passed with invalid format"));
                /* Input value has been received but malformed. Hence, returning Error Status to indcate the failure. */
                status = VWSS_API_STATUS_INVALID_PARAMETER;
                break;
            }
        }
        else {
            VWSS_LOG_ERROR(("PARAM \"autoStandbyStartTime\" not passed"));
        }

        if(VWSS_API_STATUS_OK == VWSS_UTIL_GetStringValueFromJSON(json_item,
                                                JSON_REF_DEVICE_STANDBY_END_TIME, (char *)end_time_str, (size_t) VWS_TEMP_STRING_LENGTH_32B)) {
            if ( 2 == sscanf(end_time_str, "%hu:%hu", &hour, &minute))
            {
                ctx->payload_params.settings_params.standby_settings_params.end_time = (USHORT) (hour * 100 + minute);
                ctx->payload_params.settings_params.commit_mask |= REF_DEVICES_SETTINGS_STANDBY_END_TIME_MASK;
            }
            else
            {
                VWSS_LOG_ERROR(("PARAM \"autoStandbyEndTime\" passed with invalid format"));
                status = VWSS_API_STATUS_INVALID_PARAMETER;
                break;
            }
        }
        else {
            VWSS_LOG_ERROR(("PARAM \"autoStandbyEndTime\" not passed"));
        }

        if (VWSS_API_STATUS_OK == VWSS_UTIL_GetItemValueFromJSON(json_item,
                                                                 JSON_REF_DEVICE_STANDBY_INACTIVE_PERIOD, &inactive_period))
        {
            ctx->payload_params.settings_params.standby_settings_params.inactive_period = (USHORT) inactive_period;
            ctx->payload_params.settings_params.commit_mask |= REF_DEVICES_SETTINGS_STANDBY_INACTIVE_PERIOD_MASK;
        }
        else {
            VWSS_LOG_ERROR(("PARAM \"autoStandbyInactivePeriod\" not passed"));
        }

        if (VWSS_API_STATUS_OK == VWSS_UTIL_GetItemValueFromJSON(json_item,
                                                                 JSON_REF_DEVICE_STANDBY_WARNING_PERIOD, &warning_period))
        {
            ctx->payload_params.settings_params.standby_settings_params.warning_period = (UBYTE) warning_period;
            ctx->payload_params.settings_params.commit_mask |= REF_DEVICES_SETTINGS_STANDBY_WARNING_PERIOD_MASK;
        }
        else {
            VWSS_LOG_ERROR(("PARAM \"autoStandbyWarningPeriod\" not passed"));
        }
    } while (0);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseLocalPvrSettings(SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    /*Read localPVREnableStatus flag from payload*/
    if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetBooleanValueFromJSON(
            json_item, JSON_REF_DEVICE_IS_LOCAL_PVR_ENABLED,
            &(ctx->payload_params.settings_params.is_local_pvr_enabled))))
    {
        status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
        VWSS_LOG_ERROR(("PARAM \"localPVREnableStatus\" flag is not passed:returning 0x%x",status));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseFrontendConfigurationParamsQuery(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_INVALID_PARAMETER;
    const UBYTE *param_name = NULL;
    const UBYTE *param_value = NULL;
    USHORT param_name_len = 0;
    USHORT param_value_len = 0;
    USHORT query_offset = 0;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();
    if(ctx->request_params->query != NULL && (ctx->request_params->query_length > 1))
    {
        DPA_JSON_UTIL_ParseRestfulQueryString(ctx->request_params->query, ctx->request_params->query_length,
                                                &query_offset,
                                                &param_name, &param_name_len,
                                                &param_value, &param_value_len);

        VWSS_LOG_INFO(("Process parameter len=%u, name=\"%s\","
                                                "value_len=%u, value=\"%s\"",
                                                param_name_len,
                                                param_name,
                                                param_value_len,
                                                param_value));

        if( param_value && param_value_len && param_name && param_name_len )
        {
            if (IS_PARAM_PRESENT(param_name, JSON_REF_DEVICE_FRONTEND_TYPE,param_name_len))
            {
                if (ERR_IS_OK(strcmp_s((const char *)param_value, VWS_TEMP_STRING_LENGTH_16B,
                    (const char *)FRONTEND_TYPE_SATELLITE_STR,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    strcpy_s((char *)ctx->query_params.frontend_type_params.frontend_type_string,
                        (rsize_t) VWS_TEMP_STRING_LENGTH_16B, (const char *)param_value);
                    sys_status = VWSS_API_STATUS_OK;
                }
               else if (ERR_IS_OK(strcmp_s((const char *)param_value, VWS_TEMP_STRING_LENGTH_16B,
                    (const char *)FRONTEND_TYPE_CABLE_STR,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    strcpy_s((char *)ctx->query_params.frontend_type_params.frontend_type_string,
                        (rsize_t) VWS_TEMP_STRING_LENGTH_16B, (const char *)param_value);
                    sys_status = VWSS_API_STATUS_OK;
                }
               else if (ERR_IS_OK(strcmp_s((const char *)param_value, VWS_TEMP_STRING_LENGTH_16B,
                    (const char *)FRONTEND_TYPE_IP_STR,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    strcpy_s((char *)ctx->query_params.frontend_type_params.frontend_type_string,
                        (rsize_t) VWS_TEMP_STRING_LENGTH_16B, (const char *)param_value);
                    sys_status = VWSS_API_STATUS_OK;
                }
               else if (ERR_IS_OK(strcmp_s((const char *)param_value, VWS_TEMP_STRING_LENGTH_16B,
                    (const char *)FRONTEND_TYPE_TERRESTRIAL_STR,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    strcpy_s((char *)ctx->query_params.frontend_type_params.frontend_type_string,
                        (rsize_t) VWS_TEMP_STRING_LENGTH_16B, (const char *)param_value);
                    sys_status = VWSS_API_STATUS_OK;
                }
               else if (ERR_IS_OK(strcmp_s((const char *)param_value, VWS_TEMP_STRING_LENGTH_16B,
                    (const char *)FRONTEND_TYPE_NWF_STR,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    strcpy_s((char *)ctx->query_params.frontend_type_params.frontend_type_string,
                        (rsize_t) VWS_TEMP_STRING_LENGTH_16B, (const char *)param_value);
                    sys_status = VWSS_API_STATUS_OK;
                }
               else if (ERR_IS_OK(strcmp_s((const char *)param_value, VWS_TEMP_STRING_LENGTH_16B,
                    (const char *)FRONTEND_TYPE_OTT_STR,
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    strcpy_s((char *)ctx->query_params.frontend_type_params.frontend_type_string,
                        (rsize_t) VWS_TEMP_STRING_LENGTH_16B, (const char *)param_value);
                    sys_status = VWSS_API_STATUS_OK;
                }
                else
                {
                    VWSS_LOG_ERROR(("Unsupported parameter value name = %s, value= %s", param_name, param_value));
                }
                VWSS_LOG_INFO(("Process parameter:: frontend_type_string %s ",
                    ctx->query_params.frontend_type_params.frontend_type_string));
            }
            else
            {
                VWSS_LOG_ERROR(("Unsupported parameter len=%d, name=\"%s\"", param_name_len, param_name));
            }
        }
        else
        {
            VWSS_LOG_ERROR(("Unsupported parameters name "));
        }
    }
    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}

static SYSTEM_STATUS ParseFrontendConfiguration(SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    LONG num_active_tuners = 0;
    LONG num_recordings = 0;
    uint8_t live_tuner_reserved = 0;

    VWSS_LOG_FN_ENTRY();

    do
    {
        if(VWSS_API_STATUS_OK == VWSS_UTIL_GetItemValueFromJSON(json_item,
            JSON_REF_DEVICE_FRONTEND_NUM_ACTIVE_TUNERS, &num_active_tuners))
        {
            ctx->payload_params.settings_params.frontend_configuration.num_active_tuners = (UBYTE)num_active_tuners;
        }
        else
        {
            status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            VWSS_LOG_ERROR(("PARAM \"num_active_tuners\" not passed"));
            break;
        }

        if(VWSS_API_STATUS_OK == VWSS_UTIL_GetItemValueFromJSON(json_item,
            JSON_REF_DEVICE_FRONTEND_NUM_RECORDINGS, &num_recordings))
        {
            ctx->payload_params.settings_params.frontend_configuration.num_recordings = (UBYTE)num_recordings;
        }
        else
        {
            status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            VWSS_LOG_ERROR(("PARAM \"num_recordings\" not passed"));
            break;
        }

        if(VWSS_API_STATUS_OK == VWSS_UTIL_GetBooleanValueFromJSON(json_item,
            JSON_REF_DEVICE_FRONTEND_LIVE_TUNER_RESERVED, &live_tuner_reserved))
        {
            ctx->payload_params.settings_params.frontend_configuration.is_live_tuner_reserved = (UBYTE)live_tuner_reserved;
        }
        else
        {
            status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            VWSS_LOG_ERROR(("PARAM \"live_tuner_reserved\" not passed"));
            break;
        }
    } while (0);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseDeploymentModeSettings(SYSTEMUTIL_JSON_Item json_item,
                                           SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEMUTIL_JSON_Item dep_mode_item = NULL;
    SYSTEM_STATUS parse_status = VWSS_API_STATUS_OK;
    uint32_t array_size = 0;
    uint32_t mode_setting_index = 0;
    SYSTEMUTIL_JSON_Item json_array_item = NULL;
    char *json_string = NULL;
    USHORT indx = 0;
    USHORT max_mode_settings = 0;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    parse_status = VWSS_UTIL_GetTypeSafeItemValueFromJSON(json_item,
                                     (const char *)JSON_REF_DEVICE_DEPLOYMENT_MODE,
                                     (void *)&dep_mode_item,SYSTEMUTIL_JSON_ITEM_TYPE_ARRAY);


    if (parse_status == VWSS_API_STATUS_OK)
    {
        array_size = SYSTEMUTIL_JSON_Array_GetSize(dep_mode_item);

        if(array_size > MAX_DEPLOYMENT_MODE_SETTINGS)
        {
            VWSS_LOG_INFO(("Max Allowed mode settings is 2"));
            parse_status = VWSS_API_STATUS_INVALID_PARAMETER;
        }
        else if(array_size <= 0)
        {
            VWSS_LOG_INFO(("Empty array"));
            parse_status = VWSS_API_STATUS_INVALID_PARAMETER;
        }
        else
        {
            for(mode_setting_index = 0; mode_setting_index < array_size; mode_setting_index++)
            {
                json_array_item = SYSTEMUTIL_JSON_Array_GetItem(dep_mode_item, mode_setting_index);

                if ((NULL != json_array_item) &&
                    (NULL != (json_string = (char *) SYSTEMUTIL_JSON_Item_GetString(json_array_item))))
                {
                    max_mode_settings = NELEMENTS(f_ref_deployment_mode_map);

                    for(indx = 0; indx < max_mode_settings; indx++)
                    {
                        if (ERR_IS_OK(strcmp_s((const char *)json_string,
                            VWS_TEMP_STRING_LENGTH_32B,
                            (const char *)f_ref_deployment_mode_map[indx].key,
                            &str_operation_ret_status)) && (!str_operation_ret_status))
                        {
                            ctx->payload_params.settings_params.deployment_mode |=
                                f_ref_deployment_mode_map[indx].value;
                            break;
                        }
                    }

                    if(indx == max_mode_settings)
                    {
                        /*reset the deployment mode*/
                        ctx->payload_params.settings_params.deployment_mode = REF_DEVICES_DEPLOYMENT_MODE_INVALID;

                        VWSS_LOG_INFO(("Deployment mode improper"));
                        parse_status = VWSS_API_STATUS_INVALID_PARAMETER;

                        break;
                    }
                }
            }
        }
    }
    else
    {
        parse_status = VWSS_API_STATUS_INVALID_PARAMETER;
        VWSS_LOG_INFO(("%s param not found !!!!!", JSON_REF_DEVICE_DEPLOYMENT_MODE));
    }

    VWSS_LOG_FN_EXIT(parse_status);
    return parse_status;
}

static SYSTEM_STATUS ParseDcssLnbSettingsPayload(SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INVALID_PARAMETER;
    UBYTE dcss_lnb_reprogram_action[VWS_TEMP_STRING_LENGTH_16B] = {0};
    USHORT json_parse_idx = 0;
    USHORT json_parse_max = 0;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetStringValueFromJSON(
        json_item, JSON_REF_DEVICES_LNB_SETTINGS_DCSS_REPROGRAM_ACTION,
        (char *)dcss_lnb_reprogram_action, VWS_TEMP_STRING_LENGTH_16B)))
    {
        VWSS_LOG_ERROR(("Param \"action\" is not passed"));
    }
    else
    {
        /* Map the string in to a int value and assign it to the ctx */
        json_parse_max = NELEMENTS(f_ref_dcss_lnb_reprogram_action_map);

        /* Fill DCSS Reprogram action requested */
        for (json_parse_idx = 0;
            json_parse_idx < json_parse_max;
            json_parse_idx++)
        {
            if (ERR_IS_OK(strcmp_s((const char *)dcss_lnb_reprogram_action,
                VWS_TEMP_STRING_LENGTH_16B,
                (const char *)f_ref_dcss_lnb_reprogram_action_map[json_parse_idx].key,
                &str_operation_ret_status)) && (!str_operation_ret_status))
            {
                ctx->payload_params.settings_params.dcss_lnb_reprogram_action =
                     f_ref_dcss_lnb_reprogram_action_map[json_parse_idx].value;
                status = VWSS_API_STATUS_OK;
                break;
            }
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseBroadcastNetworkScanAction(SP_REF_DEVICES_CONTEXT *ctx,UBYTE *src_str)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INVALID_PARAMETER;
    USHORT json_parse_idx = 0;
    USHORT json_parse_max = 0;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();
    /* Map the string in to a int value and assign it to the ctx */
    json_parse_max = NELEMENTS(f_ref_broadcast_network_scan_action_map);

    for (json_parse_idx = 0;
        json_parse_idx < json_parse_max;
        json_parse_idx++)
    {
        if (ERR_IS_OK(strcmp_s((const char *)src_str,
            VWS_TEMP_STRING_LENGTH_32B,
            (const char *)f_ref_broadcast_network_scan_action_map[json_parse_idx].key,
            &str_operation_ret_status)) && (!str_operation_ret_status))
        {
            ctx->payload_params.settings_params.broadcast_network_scan_params.scan_action =
                f_ref_broadcast_network_scan_action_map[json_parse_idx].value;
            status = VWSS_API_STATUS_OK;
            break;
        }
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseBroadcastNetworkScanSearchType(SP_REF_DEVICES_CONTEXT *ctx,UBYTE *src_str)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INVALID_PARAMETER;
    USHORT json_parse_idx = 0;
    USHORT json_parse_max = 0;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();
    /* Map the string in to a int value and assign it to the ctx */
    json_parse_max = NELEMENTS(f_ref_broadcast_network_scan_search_type_map);

    for (json_parse_idx = 0;
        json_parse_idx < json_parse_max;
        json_parse_idx++)
    {
        if (ERR_IS_OK(strcmp_s((const char *)src_str,
            VWS_TEMP_STRING_LENGTH_32B,
            (const char *)f_ref_broadcast_network_scan_search_type_map[json_parse_idx].key,
            &str_operation_ret_status)) && (!str_operation_ret_status))
        {
            ctx->payload_params.settings_params.broadcast_network_scan_params.search_type =
                f_ref_broadcast_network_scan_search_type_map[json_parse_idx].value;
            status = VWSS_API_STATUS_OK;
            break;
        }
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseBroadcastNetworkScanType(SP_REF_DEVICES_CONTEXT *ctx,UBYTE *src_str)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INVALID_PARAMETER;
    USHORT json_parse_idx = 0;
    USHORT json_parse_max = 0;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();
    /* Map the string in to a int value and assign it to the ctx */
    json_parse_max = NELEMENTS(f_ref_broadcast_network_scan_type_map);

    for (json_parse_idx = 0;
        json_parse_idx < json_parse_max;
        json_parse_idx++)
    {
        if (ERR_IS_OK(strcmp_s((const char *)src_str,
            VWS_TEMP_STRING_LENGTH_32B,
            (const char *)f_ref_broadcast_network_scan_type_map[json_parse_idx].key,
            &str_operation_ret_status)) && (!str_operation_ret_status))
        {
            ctx->payload_params.settings_params.broadcast_network_scan_params.scan_type =
                (f_ref_broadcast_network_scan_type_map[json_parse_idx].value);
            status = VWSS_API_STATUS_OK;
            break;
        }
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseBroadcastNetworkScanSource(SP_REF_DEVICES_CONTEXT *ctx,UBYTE *src_str)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INVALID_PARAMETER;
    USHORT json_parse_idx = 0;
    USHORT json_parse_max = 0;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();
    /*Map the string in to a int value and assign it to the ctx */
    json_parse_max = NELEMENTS(f_ref_broadcast_network_scan_source_map);

    for (json_parse_idx = 0;
        json_parse_idx < json_parse_max;
        json_parse_idx++)
    {
        if (ERR_IS_OK(strcmp_s((const char *)src_str,
            VWS_TEMP_STRING_LENGTH_32B,
            (const char *)f_ref_broadcast_network_scan_source_map[json_parse_idx].key,
            &str_operation_ret_status)) && (!str_operation_ret_status))
        {
            ctx->payload_params.settings_params.broadcast_network_scan_params.scan_source =
                (f_ref_broadcast_network_scan_source_map[json_parse_idx].value);
            status = VWSS_API_STATUS_OK;
            break;
        }
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseBroadcastNetworkScanMode(SP_REF_DEVICES_CONTEXT *ctx,UBYTE *src_str)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INVALID_PARAMETER;
    USHORT json_parse_idx = 0;
    USHORT json_parse_max = 0;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();
    /*Map the string in to a int value and assign it to the ctx */
    json_parse_max = NELEMENTS(f_ref_broadcast_network_scan_mode_map);

    for (json_parse_idx = 0;
        json_parse_idx < json_parse_max;
        json_parse_idx++)
    {
        if (ERR_IS_OK(strcmp_s((const char *)src_str,
            VWS_TEMP_STRING_LENGTH_32B,
            (const char *)f_ref_broadcast_network_scan_mode_map[json_parse_idx].key,
            &str_operation_ret_status)) && (!str_operation_ret_status))
        {
            ctx->payload_params.settings_params.broadcast_network_scan_params.scan_mode =
                (f_ref_broadcast_network_scan_mode_map[json_parse_idx].value);
            status = VWSS_API_STATUS_OK;
            break;
        }
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseBroadcastNetworkScanPayload(SYSTEMUTIL_JSON_Item root,
                                           SP_REF_DEVICES_CONTEXT *ctx)

{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    char src_str[VWS_TEMP_STRING_LENGTH_32B] = {0};
    uint32_t json_parse_idx = 0;
    uint32_t json_parse_max = 0;
    SYSTEMUTIL_JSON_Item sub_root = NULL;

    VWSS_LOG_FN_ENTRY();

    /*Set default values*/
    ctx->payload_params.settings_params.broadcast_network_scan_params.scan_action  = REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_ACTION_INVAILD;
    ctx->payload_params.settings_params.broadcast_network_scan_params.search_type  = REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_SEARCH_TYPE_HOME;
    ctx->payload_params.settings_params.broadcast_network_scan_params.scan_type    = REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_TYPE_AUTO;
    ctx->payload_params.settings_params.broadcast_network_scan_params.scan_source  = REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_SOURCE_NIT;
    ctx->payload_params.settings_params.broadcast_network_scan_params.scan_mode    = REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_MODE_FTA;
    ctx->payload_params.settings_params.broadcast_network_scan_params.network_id    = 1U;
    ctx->payload_params.settings_params.broadcast_network_scan_params.is_signal_monitor_required = TRUE;
    ctx->payload_params.settings_params.broadcast_network_scan_params.is_multiple_satellite_scan = FALSE;

    json_parse_max = NELEMENTS(f_ref_parse_broadcast_network_scan_payload);
    for (json_parse_idx = 0; json_parse_idx < json_parse_max; json_parse_idx++)
    {
        /* param provided as part of JSON payload */
        if (NULL == f_ref_parse_broadcast_network_scan_payload[json_parse_idx].set_payload_values)
        {
            VWSS_LOG_ERROR(("Invalid Json param map function,status :[0x%x]", status));
            break;
        }
        else if (!SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetItemValueFromJSON(root,
                        (const char *)f_ref_parse_broadcast_network_scan_payload[json_parse_idx].key,
                                                             (void *)src_str)))
        {
            VWSS_LOG_WARN(("Failed for key value :[%s] status :[0x%x]. Error in case of [%s]",
                f_ref_parse_broadcast_network_scan_payload[json_parse_idx].key,status, JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_ACTION_STR));
        }
       else if (!SYSTEM_STATUS_IS_OK(status = f_ref_parse_broadcast_network_scan_payload[json_parse_idx].set_payload_values(
            ctx,(UBYTE *)src_str)))
        {
            VWSS_LOG_ERROR(("Invalid param for key :[%s]", f_ref_parse_broadcast_network_scan_payload[json_parse_idx].key));
            break;
        }
    }

    if (!SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetBooleanValueFromJSON(
            root, JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_IS_SIGNAL_MONITORING_STR,
            &(ctx->payload_params.settings_params.broadcast_network_scan_params.is_signal_monitor_required))))
    {
        VWSS_LOG_WARN(("PARAM \"isSignalMonitorReq\" flag is not passed"));
    }
    if (!SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetBooleanValueFromJSON(
            root, JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_IS_MULTIPLE_SATELLITE_SCAN_STR,
            &(ctx->payload_params.settings_params.broadcast_network_scan_params.is_multiple_satellite_scan))))
    {
        VWSS_LOG_WARN(("PARAM \"isMultipleSatelliteScan\" flag is not passed"));
    }

    if (!SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetItemValueFromJSON(
            root, JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_NETWORK_ID_STR,
            &(ctx->payload_params.settings_params.broadcast_network_scan_params.network_id))))
    {
        VWSS_LOG_WARN(("PARAM \"networkId\" not passed"));
    }

    if(ctx->payload_params.settings_params.broadcast_network_scan_params.scan_action == REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_ACTION_INVAILD)
    {
        VWSS_LOG_ERROR(("PARAM \"action\" not passed"));
        status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
    }
    else if ((TRUE == ctx->payload_params.settings_params.broadcast_network_scan_params.is_multiple_satellite_scan)
        && (ctx->payload_params.settings_params.broadcast_network_scan_params.scan_type == REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_TYPE_SINGLE))
    {
        VWSS_LOG_ERROR(("PARAM \"scanType\" should not be \"single\"for multi satellite scan"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else if((ctx->payload_params.settings_params.broadcast_network_scan_params.scan_source == REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_SOURCE_APP) &&
            (ctx->payload_params.settings_params.broadcast_network_scan_params.scan_type != REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_TYPE_AUTO))
    {
        if (!(sub_root = SYSTEMUTIL_JSON_Object_GetItem(root, JSON_REF_DEVICES_SETTINGS_USER_BROADCAST_ENTRY_POINT)))
        {
            VWSS_LOG_ERROR(("Failed for key value :[%s] status :[0x%x] to get sub root", JSON_REF_DEVICES_SETTINGS_USER_BROADCAST_ENTRY_POINT, status));
            status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
        }
        else
        {
            if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetStringValueFromJSON(sub_root,
                        JSON_REF_DEVICE_TS_TYPE, src_str, VWS_TEMP_STRING_LENGTH_32B)))
            {
                VWSS_LOG_ERROR(("Failed for key value :[%s] status :[0x%x]", JSON_REF_DEVICE_TS_TYPE,status));
                status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            }
            else if (!SYSTEM_STATUS_IS_OK(status =ParseTransportStreamType(ctx, (UBYTE *)src_str)))
            {
                VWSS_LOG_ERROR(("Failed to Map transport stream type [%s] status :[0x%x]", src_str, status));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = ParseAndGetTsDeliveryParameters(ctx, sub_root)))
            {
                VWSS_LOG_ERROR(("Parsing Ts Delivery Parameters Failed"));
            }
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseBroadcastNetworkStoreAction(SP_REF_DEVICES_CONTEXT *ctx,UBYTE *src_str)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INVALID_PARAMETER;
    USHORT json_parse_idx = 0;
    USHORT json_parse_max = 0;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();
    /* Map the string in to a int value and assign it to the ctx */
    json_parse_max = NELEMENTS(f_ref_broadcast_network_store_action_map);

    for (json_parse_idx = 0;
        json_parse_idx < json_parse_max;
        json_parse_idx++)
    {
        if (ERR_IS_OK(strcmp_s((const char *)src_str,
            VWS_TEMP_STRING_LENGTH_32B,
            (const char *)f_ref_broadcast_network_store_action_map[json_parse_idx].key,
            &str_operation_ret_status)) && (!str_operation_ret_status))
        {
            ctx->payload_params.settings_params.broadcast_network_store_params.store_action =
                f_ref_broadcast_network_store_action_map[json_parse_idx].value;
            status = VWSS_API_STATUS_OK;
            break;
        }
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseBroadcastNetworkStorePayload(SYSTEMUTIL_JSON_Item root,
                                           SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
    UBYTE store_action[VWS_TEMP_STRING_LENGTH_16B] = {0};
    SYSTEMUTIL_JSON_Item json_array_item = NULL;
    SYSTEMUTIL_JSON_Item json_item = NULL;
    uint32_t array_size = 0;
    uint32_t index = 0;
    LOCATOR *services = NULL;
    UBYTE *service_url = NULL;

    VWSS_LOG_FN_ENTRY();

    ctx->payload_params.settings_params.broadcast_network_store_params.services = NULL;

    if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetStringValueFromJSON(
                                            root, JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_STORE_ACTION,
                                            (char *)store_action, VWS_TEMP_STRING_LENGTH_16B)))
    {
        VWSS_LOG_ERROR(("Param \"action\" is not passed"));
    }
    else if(!SYSTEM_STATUS_IS_OK(ParseBroadcastNetworkStoreAction(ctx, store_action)))
    {
        VWSS_LOG_ERROR(("Invalid \"action\" [%s]", store_action));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else if((REF_DEVICES_SETTINGS_BROADCAST_NETWORK_STORE_ACTION_ADD == ctx->payload_params.settings_params.broadcast_network_store_params.store_action)
        || (REF_DEVICES_SETTINGS_BROADCAST_NETWORK_STORE_ACTION_DELETE == ctx->payload_params.settings_params.broadcast_network_store_params.store_action))
    {
        if (VWSS_API_STATUS_OK != (VWSS_UTIL_GetItemValueFromJSON(root,
                                                    JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_STORE_CHANNELS,
                                                    (void *)&json_item)))
        {
            VWSS_LOG_ERROR(("\"channels\" not passed for add action"));
        }
        if (!(array_size = SYSTEMUTIL_JSON_Array_GetSize(json_item)))
        {
            VWSS_LOG_ERROR(("\"channels\" array size is zero"));
        }
        else
        {
            /* This will be freed in VWSS_SP_Ref_Devices_ProcessBroadcastNetworkStore()*/
            services = (LOCATOR*)VWS_alloc(array_size * sizeof(LOCATOR));
        }

        for (index = 0; index < array_size; index++)
        {
            json_array_item = SYSTEMUTIL_JSON_Array_GetItem(json_item, index);
            if (NULL != json_array_item)
            {
                if(NULL != (service_url = (unsigned char*)SYSTEMUTIL_JSON_Item_GetString(json_array_item)))
                {
                    services[index].loc_type = LOCATOR_TYPE_DVB_SERVICE;
                    services[index].extra_info.cache_info.cache_type = LOCATOR_CACHE_TYPE_DVB_FTA_SEARCH;
                    services[index].extra_info.cache_info.cache_index = 0U;
                    if(!SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetLocatorFromDVBUrl(service_url, &services[index])))
                    {
                        VWSS_LOG_ERROR(("\"channels\" is not proper "));
                    }
                }
            }
        }
        ctx->payload_params.settings_params.broadcast_network_store_params.nb_services = array_size;
        ctx->payload_params.settings_params.broadcast_network_store_params.services = services;
        status = VWSS_API_STATUS_OK;
    }
    else
    {
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;

}

static SYSTEM_STATUS ParseSatelliteBroadcastNetworkDeliveryParameters(SYSTEMUTIL_JSON_Item root,
                                                                            SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    char src_str[VWS_TEMP_STRING_LENGTH_32B] = {0};
    uint32_t json_parse_idx = 0;
    uint32_t json_parse_max = 0;
    SYSTEMUTIL_JSON_Item sub_root = NULL;

    VWSS_LOG_FN_ENTRY();

    /*for sub structure in payload - Network Config TS Parameter */
    if (!(sub_root = SYSTEMUTIL_JSON_Object_GetItem(root, JSON_REF_DEVICE_BROADCAST_NETWORK_EDITABLE_TS)))
    {
        VWSS_LOG_ERROR(("Failed for key value :[%s] status :[0x%x] to get sub root", JSON_REF_DEVICE_BROADCAST_NETWORK_EDITABLE_TS, status));
        status = VWSS_API_STATUS_ERROR;
    }
    else
    {
        json_parse_max = NELEMENTS(f_ref_parse_tuner_lock_set_payload);
        for (json_parse_idx = 0; json_parse_idx < json_parse_max; json_parse_idx++)
        {
            /* param provided as part of JSON payload */
            if (NULL == f_ref_parse_tuner_lock_set_payload[json_parse_idx].set_payload_values)
            {
                VWSS_LOG_ERROR(("Invalid Json param map function,status :[0x%x]", status));
                break;
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetItemValueFromJSON(sub_root,
                     (const char *)f_ref_parse_tuner_lock_set_payload[json_parse_idx].key,
                     (void *)src_str)))
            {
                VWSS_LOG_ERROR(("Failed for key value :[%s] status :[0x%x]",
                    f_ref_parse_tuner_lock_set_payload[json_parse_idx].key,status));
                break;
            }
           else if (!SYSTEM_STATUS_IS_OK(status =
                    f_ref_parse_tuner_lock_set_payload[json_parse_idx].set_payload_values(
                    ctx,(UBYTE *)src_str)))
            {
                VWSS_LOG_ERROR(("Failed to parse setting key:[%s] :[0x%x]",
                    f_ref_parse_tuner_lock_set_payload[json_parse_idx].key, status));
                break;
            }
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseReminderSettings(SYSTEMUTIL_JSON_Item json_item,
                                           SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    char tune_type_str[VWS_TEMP_STRING_LENGTH_16B] = {0};
    uint32_t alert_time = 0;

    VWSS_LOG_FN_ENTRY();

    if(!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetItemValueFromJSON( json_item,
                    JSON_REF_DEVICES_SETTINGS_REMINDER_ALERT_TIME, &alert_time)))
    {
        status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
        VWSS_LOG_ERROR(("Failed for JSON_REF_DEVICES_SETTINGS_REMINDER_ALERT_TIME status :[0x%x]", status));
        goto Exit;
    }
    else
    {
        ctx->payload_params.settings_params.reminder_config.alert_time = alert_time;
        /* Setting property associated bit in the property list */
        ctx->payload_params.settings_params.commit_mask |= REF_DEVICES_SETTINGS_REMINDER_ALERT_TIME_MASK;
    }


    if(!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetStringValueFromJSON(
                                                                 json_item, JSON_REF_DEVICES_SETTINGS_REMINDER_TUNE_TYPE,
                                                                (char *)tune_type_str, VWS_TEMP_STRING_LENGTH_16B)))
    {
        status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
        VWSS_LOG_ERROR(("Failed for JSON_REF_DEVICES_SETTINGS_REMINDER_TUNE_TYPE status :[0x%x]", status));
        goto Exit;
    }
    else if(ERR_IS_OK(strcpy_s((char *)ctx->payload_params.settings_params.reminder_config.auto_tune_type, VWS_TEMP_STRING_LENGTH_16B,
                            (char *)tune_type_str)))
    {
        /* Setting property associated bit in the property list */
        ctx->payload_params.settings_params.commit_mask |= REF_DEVICES_SETTINGS_REMINDER_TUNE_TYPE_MASK;
    }
    else
    {
        VWSS_LOG_ERROR(("Failed to copy the string.."));
        status = VWSS_API_STATUS_ERROR;
    }

    VWSS_LOG_INFO(("AlertTime[%d] tune_type_str[%s]", alert_time, tune_type_str));

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseSettingsPayloadForPatch(SYSTEMUTIL_JSON_Item json_item,
                                           SP_REF_DEVICES_CONTEXT *ctx)
    {
        SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
        SYSTEMUTIL_JSON_Item json_patch_item = NULL;

        VWSS_LOG_FN_ENTRY();

        if(SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetItemValueFromJSON( json_item,
                                REF_DEVICES_SETTINGS_REMINDER, &json_patch_item)))
        {
            status = ParseSettingsReminderPayloadForPatch(json_patch_item, ctx);
        }
        else if(SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetItemValueFromJSON( json_item,
                                REF_DEVICES_SETTINGS_UI_SETTINGS, &json_patch_item)))
        {
            status = ParseUISettingsPayloadForPatch(json_patch_item, ctx);
        }
        else
        {
            VWSS_LOG_ERROR(("Not a supported field for PATCH"));
        }

        VWSS_LOG_FN_EXIT(status);
        return status;
    }


static SYSTEM_STATUS ParseSettingsReminderPayloadForPatch(SYSTEMUTIL_JSON_Item json_item,
                                           SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS alert_status = VWSS_API_STATUS_ERROR;
    SYSTEM_STATUS tune_type_status = VWSS_API_STATUS_ERROR;
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
    uint32_t alert_time = 0;
    char tune_type_str[VWS_TEMP_STRING_LENGTH_16B] = {0};

    VWSS_LOG_FN_ENTRY();

    alert_status = VWSS_UTIL_GetItemValueFromJSON( json_item,
                            JSON_REF_DEVICES_SETTINGS_REMINDER_ALERT_TIME, &alert_time);
    if (alert_status == VWSS_API_STATUS_OK)
    {
        ctx->payload_params.settings_params.reminder_config.alert_time = alert_time;
        /* Setting property associated bit in the property list */
        ctx->payload_params.settings_params.commit_mask |= REF_DEVICES_SETTINGS_REMINDER_ALERT_TIME_MASK;
    }
    else
    {
        VWSS_LOG_ERROR(("Failed for JSON_REF_DEVICES_SETTINGS_REMINDER_ALERT_TIME..<may not be an error>"));
    }

    tune_type_status = VWSS_UTIL_GetStringValueFromJSON( json_item, JSON_REF_DEVICES_SETTINGS_REMINDER_TUNE_TYPE,
                                (char *)tune_type_str, VWS_TEMP_STRING_LENGTH_16B);
    if (tune_type_status == VWSS_API_STATUS_OK)
    {
        if( ERR_IS_OK(strcpy_s((char *)ctx->payload_params.settings_params.reminder_config.auto_tune_type, VWS_TEMP_STRING_LENGTH_16B,
                                    (char *)tune_type_str)))
        {
            /* Setting property associated bit in the property list */
            ctx->payload_params.settings_params.commit_mask |= REF_DEVICES_SETTINGS_REMINDER_TUNE_TYPE_MASK;
        }
        else
        {
            tune_type_status = VWSS_API_STATUS_ERROR;
            VWSS_LOG_ERROR(("Failed to copy the string.."));
        }
    }
    else
    {
        VWSS_LOG_ERROR(("Failed for JSON_REF_DEVICES_SETTINGS_REMINDER_TUNE_TYPE..<may not be an error>"));
    }

    /*Either one param should be available for Patch to succeed*/
    if ((alert_status == VWSS_API_STATUS_OK) || (tune_type_status == VWSS_API_STATUS_OK))
    {
        ret_status = VWSS_API_STATUS_OK;
    }
    else
    {
        VWSS_LOG_ERROR(("Mandatory Param Missing alert_status[0x%X] tune_type_status[0x%X] ret_status[0x%X]", alert_status, tune_type_status, ret_status));
    }

    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

static SYSTEM_STATUS ParseUISettingsPayloadForPatch(SYSTEMUTIL_JSON_Item json_item,
                                           SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS json_status = VWSS_API_STATUS_ERROR;
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
    uint32_t home_screen_timeout = 0;

    VWSS_LOG_FN_ENTRY();

    if(SYSTEM_STATUS_IS_OK(json_status = VWSS_UTIL_GetItemValueFromJSON( json_item,
                            JSON_REF_DEVICES_SETTINGS_HOME_SCREEN_TIMEOUT, &home_screen_timeout)))
    {
        ctx->payload_params.settings_params.ui_settings_params.home_screen_timeout= (USHORT)home_screen_timeout;
        /* Setting property associated bit in the property list */
        ctx->payload_params.settings_params.commit_mask = REF_DEVICES_SETTINGS_HOME_SCREEN_TIMEOUT_MASK;

        ret_status = VWSS_API_STATUS_OK;
    }
    else
    {
        VWSS_LOG_ERROR(("No fields in payload."));
    }

    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

static SYSTEM_STATUS ParseOttAppProvisionStartPayload(SYSTEMUTIL_JSON_Item json_item,
                                           SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    char app_name_str[VWS_TEMP_STRING_LENGTH_32B] = {0};

    VWSS_LOG_FN_ENTRY();

    if(!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetStringValueFromJSON(
                                                                 json_item, JSON_REF_DEVICES_SETTINGS_PROVISION_START_APP_NAME,
                                                                (char *)app_name_str, VWS_TEMP_STRING_LENGTH_32B)))
    {
        status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
        VWSS_LOG_ERROR(("Failed for JSON_REF_DEVICES_SETTINGS_PROVISION_START_APP_NAME status :[0x%x]", status));
        goto Exit;
    }
    else if(ERR_IS_OK(strcpy_s((char *)ctx->payload_params.settings_params.prov_app_info.app_name, VWS_TEMP_STRING_LENGTH_32B,
                            (char *)app_name_str)))
    {
        /* do nothing */
        VWSS_LOG_INFO(("ParseOttAppProvisionStartPayload app_name[%s]", ctx->payload_params.settings_params.prov_app_info.app_name));
    }
    else
    {
        VWSS_LOG_ERROR(("Failed to copy the string.."));
        status = VWSS_API_STATUS_ERROR;
    }

    VWSS_LOG_INFO(("ParseOttAppProvisionStartPayload app_name_str[%s]", app_name_str));

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseRfConnectionTypePayload(SYSTEMUTIL_JSON_Item root,SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    USHORT rf_idx = 0;
    USHORT lnb_map_max = 0;
    USHORT lnb_map_idx=0;
    USHORT rf_count = EPGE_NV_MAX_PORT;
    SYSTEMUTIL_JSON_Item rf_conn_types = NULL;
    SYSTEMUTIL_JSON_Item rf_conn_type_array_item = NULL;
    int str_operation_ret_status = EOK;
    char lnb_type_str[VWS_TEMP_STRING_LENGTH_32B] = {0};

    VWSS_LOG_FN_ENTRY();

    do
    {

        if (!(rf_conn_types = (SYSTEMUTIL_JSON_Item)VWS_alloc(sizeof(SYSTEMUTIL_JSON_Item))))
        {
            VWSS_LOG_ERROR(("VWS_calloc failed for rfConnectionTypes Item"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetItemValueFromJSON(
                root, RF_CONNECTION_TYPES,
                (void *)rf_conn_types)))
        {
            VWSS_LOG_ERROR(("PARAM \"rfConnectionTypes\" is not passed"));
            status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
        }
        else
        {
            for (rf_idx = 0; rf_idx < rf_count; rf_idx++)
            {
                if (!(rf_conn_type_array_item = SYSTEMUTIL_JSON_Array_GetItem(
                *(SYSTEMUTIL_JSON_Item *)rf_conn_types, rf_idx)))
                {
                    VWSS_LOG_ERROR(("Get Array Item Failed "));
                    status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
                    break;
                }
                else if(!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetItemValueFromJSON(
                        rf_conn_type_array_item, RF_CONNECTOR_ID,
                        (void *)&ctx->payload_params.settings_params.rf_settings[rf_idx].rf_connector_id)))
                {
                    VWSS_LOG_ERROR(("PARAM \"rfConnectorId\" is not passed"));
                    status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
                    break;
                }
                else if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetStringValueFromJSON(
                rf_conn_type_array_item, RF_CONNECTED_LNB_TYPE, lnb_type_str, VWS_TEMP_STRING_LENGTH_32B)))
                {
                    VWSS_LOG_ERROR(("PARAM \"lnbType\" is not passed"));
                    status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
                    break;
                }
                else {
                    status = VWSS_API_STATUS_INVALID_PARAMETER;
                    lnb_map_max = NELEMENTS(f_ref_rf_connection_lnb_type_map);

                    for (lnb_map_idx = 0; lnb_map_idx < lnb_map_max; lnb_map_idx++)
                    {
                        if (ERR_IS_OK(strcmp_s((const char *)lnb_type_str,
                            VWS_TEMP_STRING_LENGTH_32B,
                            (const char *)f_ref_rf_connection_lnb_type_map[lnb_map_idx].key,
                            &str_operation_ret_status)) && (!str_operation_ret_status))
                        {
                            ctx->payload_params.settings_params.rf_settings[rf_idx].lnb_type = f_ref_rf_connection_lnb_type_map[lnb_map_idx].value;
                            status = VWSS_API_STATUS_OK;
                            break;
                        }
                    }
                    if(status != VWSS_API_STATUS_OK)
                    {
                        VWSS_LOG_ERROR(("Invalid \"lnbType\" passed"));
                        break;
                    }
                }
            }
        }
        if (rf_conn_types)
        {
            VWS_free(rf_conn_types);
            rf_conn_types = NULL;
        }
    } while(FALSE);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseSatcrConfiguration(SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE userband_group_id = 0;

    VWSS_LOG_FN_ENTRY();

    do
    {
        if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetItemValueFromJSON(json_item,
            JSON_REF_DEVICE_SATCR_USERBAND_GROUP_ID,
            &ctx->payload_params.settings_params.satcr_configuration.userband_group_id)))
        {
            VWSS_LOG_WARN(("PARAM \"userband_group_id\" not passed"));
        }
    } while (0);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseLNBMode(SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INVALID_PARAMETER;
    char src_str[VWS_TEMP_STRING_LENGTH_16B] = {0};
    USHORT json_parse_idx = 0;
    USHORT json_parse_max = 0;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    if (VWSS_API_STATUS_OK != VWSS_UTIL_GetStringValueFromJSON(
        json_item, JSON_REF_DEVICE_SETTINGS_LNB_MODE,
        (char *)src_str, VWS_TEMP_STRING_LENGTH_16B))
    {
        VWSS_LOG_ERROR(("Param \"activeLNBMode\" is not passed"));
        status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
    }
    else
    {
        /*Map the string in to a int value and assign it to the ctx*/
        json_parse_max = NELEMENTS(f_ref_lnb_mode_map);

        /* Fill device mode */
        for (json_parse_idx = 0;
            json_parse_idx < json_parse_max;
            json_parse_idx++)
        {
            if (ERR_IS_OK(strcmp_s((const char *)src_str,
                VWS_TEMP_STRING_LENGTH_16B,
                (const char *)f_ref_lnb_mode_map[json_parse_idx].key,
                &str_operation_ret_status)) && (!str_operation_ret_status))
            {
                ctx->payload_params.settings_params.lnb_mode = f_ref_lnb_mode_map[json_parse_idx].value;
                status = VWSS_API_STATUS_OK;
                break;
            }
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseActiveUserProfilePayload(SYSTEMUTIL_JSON_Item json_item, SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INVALID_PARAMETER;
    char user_id_str[VWS_TEMP_STRING_LENGTH_32B] = {0};
    ULONG user_profile_id = 0;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetTypeSafeItemValueFromJSON(
                json_item, JSON_REF_DEVICE_USER_PROFILE_ID, (void *)user_id_str, SYSTEMUTIL_JSON_ITEM_TYPE_STRING)))
    {
        VWSS_LOG_ERROR(("Param \"activeUserProfile\" is not passed"));
    }
    else
    {
        if (OK == ENGAPIAppbaseAtoi((UBYTE *)user_id_str, &user_profile_id))
        {
            status = VWSS_API_STATUS_OK;
            ctx->payload_params.settings_params.user_profile_id = (USHORT)user_profile_id;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

