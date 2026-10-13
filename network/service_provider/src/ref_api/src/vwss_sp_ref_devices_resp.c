/******************************************************************************
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Service Provider REF DEVICES API
*  Task/Module Name    : SP REF DEVICES
*  File Name           : vwss_sp_ref_devices_resp.c
*  Author              : Devendra Rao, Anil Chatty
*  Originated          : 28-June-2016
*
*  Description         : This file provides the interfaces to interact
*                        with the REF DEVICES API module
*
******************************************************************************/
    /* standard library includes */
#include "sqlite3.h"
#include "unistd.h"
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
#include "dbengine_api.h"
#include "systemutil_json.h"
#include "threadpool_api.h"

#include "device.h"
#include "xtv1_037.h"
#include "suppress.h"
#include "abrdiagnostics.h"

#include "apisdlm.h"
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
#include "apihdtv.h"
#include "content_util.h"
#include "xtvcontrol.h"
#include "pluggabledevice.h"
#include "wifi.h"
#ifdef FEATURE_WIFI_AP_SUPPORT
#include "wifi_accesspoint.h"
#endif
#ifdef FEATURE_BLUETOOTH
#include "bluetooth.h"
#endif
#include "dvb.h"

#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "service_common.h"
#include "apidlddg.h"
#include "apioig.h"
#include "apierror.h"
/* APP ENGINE INCLUDES */
#include "appbase.h"
#include "streamstate.h"
#include "parental.h"
#include "remoteaction.h"
#include "transportstream.h"
#include "videoguard.h"
#include "dvbsim.h"
#include "hidef.h"
#include "storage.h"
#include "vws_mem.h"
#include "dvbeim.h"
#include "purchase.h"
#include "xtveim.h"
#include "storage.h"
#include "storage_api.h"
#include "context.h"
#include "diagnostics.h"
#include "stream.h"
#include "system.h"
#include "xtvcontrol.h"
#include "diagnostics.h"
#include "appip.h"
#include "ip.h"
#include "frontpanel.h"
#include "autostandby.h"
#include "dcssprgm.h"

/* PURPOSE: To fetch IRIS related Diagnostics information from Appengine */
#if defined(FEATURE_IRIS_CLIENT) || defined(FEATURE_DAI_SDK)
#include "adssubst.h"
#endif

#ifdef FEATURE_BMAIL
#include "bmail.h"
#endif

#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
#include "mgwclient.h"
#endif

/* HDI includes */
#include "hditype.h"
#include "hdishim_transcoder.h"
#include "transcoder.h"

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
#include "vwss_conv.h"
#include "vwss_util.h"
#include "vwss_sp.h"
#include "vwss_sp_util.h"
#include "vwss_sp_common.h"

#include "vws_platform.h"
#include "vwss_sp_ref_devices.h"
#include "vwss_sp_ref_devices_play_session.h"

#ifdef ENABLE_RCE_SUPPORT
#include "ceb_api.h"
#include "uplayer.h"
#endif


#if defined(ENABLE_REF_API_SUPPORT) && defined(ENABLE_CMAF_2_0)
#include "cmaf_ref_plugin.h"
#endif

#include "vws_cmn_cfg.h"
#include "lpsapi_common.h"
#include "dpp_pvr_api.h"
#include "vwss_ctx_cache.h"
#ifdef ENABLE_SYNC_AND_GO
#include "vwss_transcoder.h"
#endif /* ENABLE_SYNC_AND_GO */
#include "vwss_sp_ref_app_srv.h"

/* DataProvider Includes*/
#include "dpa_json.h"
#include "dpa_json_db.h"
#include "dpa_json_cmdc.h"
#include "dpa_json_common.h"
#include "dpp_service_api.h"
#include "dpp_event_api.h"

#include "dp_db_planner.h"
#include "dpa_json_ref.h"
#include "dpa_json_ref_content_instances.h"

#include "dpa_json_ref_common.h"
#include "x37_deviceman.h"

#include "netutils.h"
#ifdef ALIGN_WITH_OVP
#include "nwm.h"
#endif /*ALIGN_WITH_OVP*/
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
#include "apihmcnwmgr.h"
#include "apphmc_nwmgr.h"
#endif
#ifdef ENABLE_DRM_SUPPORT
#include "vgc_dsam.h"

#ifdef ENABLE_SECURE_HOME_NETWORK_SUPPORT
#include "vgc_drm.h"
#include "sac_support.h"
#endif
#endif
#ifdef FEATURE_MEDIA_GATEWAY
#include "uplayer.h"
#include "systemutil_xml.h"
#include "ssm_upnp_device.h"
#include "hnsm_api.h"
#include "hnsm_common.h"
#include "hnsm_internal.h"
#include "hnsm_xml.h"
#include "hnsm_srv.h"
#include "hnsm_srv_session.h"
#endif

#ifdef ENABLE_MOCA_SUPPORT
#include "moca_api.h"
#include "xmoca.h"
#include "moca.h"
#endif /* ENABLE_MOCA_SUPPORT */
#ifdef ENABLE_WIFI_SUPPORT
#include "trwifidev.h"
#endif /*ENABLE_WIFI_SUPPORT*/
#include "vwsc_common.h"

#include "favourites.h"
#include "blocked.h"
#include "autofav.h"
#ifdef FEATURE_SKIPPED_SERVICE
#include "skippedservice.h"
#endif /* FEATURE_SKIPPED_SERVICE */
#include "profile.h"
#include "onsim.h"
#include "servicequery.h"
#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
#include "preintottapp.h"
#endif /* FEATURE_PRE_INTEGRATED_OTT_APPS */
#ifdef FEATURE_REPORT_STB_PUBLIC_IP
#include "subscribermanagement.h"
#endif

/***************Static Macros*****************************************/
#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
#define OTTAPPS_METADATA_DEFAULT_VALUE      "Not Available"
#endif /* FEATURE_PRE_INTEGRATED_OTT_APPS */

#define IS_REF_DEVICES_REQ_TYPE_MAIN(req) (req == REF_DEVICES_REQ_TYPE_MAIN_PLAYOUT)
#define IS_REF_DEVICES_REQ_TYPE_MAIN_OR_SPEED(req) (req == REF_DEVICES_REQ_TYPE_MAIN_PLAYOUT || req == REF_DEVICES_REQ_TYPE_MAIN_SPEED )
#define IS_REF_DEVICES_REQ_TYPE_MAIN_OR_POS(req) (req == REF_DEVICES_REQ_TYPE_MAIN_PLAYOUT || req == REF_DEVICES_REQ_TYPE_MAIN_POSITION )
#define IS_REF_DEVICES_REQ_TYPE_UI_DIALOG(req) (req == REF_DEVICES_REQ_TYPE_UI_DIALOG)
#ifdef ENABLE_RCE_SUPPORT
#define IS_REF_DEVICES_REQ_TYPE_SNAPSHOT(req) (req == REF_DEVICES_REQ_TYPE_MAIN_SNAPSHOT)
#define REF_DEVICES_IMAGE_FORMAT_BMP      "bmp"
#endif
#define IS_REF_DEVICES_REQ_TYPE_MAIN_OR_VOLUME(req) (req == REF_DEVICES_REQ_TYPE_MAIN_PLAYOUT || req == REF_DEVICES_REQ_TYPE_MAIN_VOLUME)
#define IS_REF_DEVICES_REQ_TYPE_ALL_DEVICE_INFO(req) (req == REF_DEVICES_REQ_TYPE_ALL_DEVICE_INFO)
#define IS_REF_DEVICES_REQ_TYPE_PLAY_SESSIONS(req) (req == REF_DEVICES_REQ_TYPE_PLAY_SESSIONS)
#define IS_REF_DEVICES_REQ_TYPE_SPECIFIC_PLAY_SESSION(req) (req == REF_DEVICES_REQ_TYPE_SPECIFIC_PLAY_SESSION)
#define IS_REF_DEVICES_REQ_TYPE_SPEED(req) (req == REF_DEVICES_REQ_TYPE_MAIN_SPEED)
#define IS_REF_DEVICES_REQ_TYPE_POS(req) (req == REF_DEVICES_REQ_TYPE_MAIN_POSITION)

#define VWSS_QUERY_CURRENT_ENTRY_POINT_INFO (1)
#define VWSS_QUERY_ALL_ENTRY_POINTS_INFO (2)

#define TICKS_PER_SECOND                100
#define SMART_CARD_ID_MAX_LENGTH        12

#define SECONDS_SINCE_1970_TO_1997 852076800

#define INVALID_STB_ID                            0xFF
#define BMAIL_TABLE_END_CHAR 0xFF
#define BMAIL_TABLE_END_REPLACE_CHAR 0x90

#define STRING_TO_ULONG(s,p,base)               strtoul(s,p,base)
#define HEX_BASE                                (16)

#define CA_DIAGNOSTICS_DATA_DELIMITER           (0x0D) /* \r - carrage return */
#ifdef ENABLE_IBSI_SUPPORT
#define MAX_MHSI_DIAGNOSTICS_BUFFER_SIZE        (5 * 1024)
#else
#define MAX_MHSI_DIAGNOSTICS_BUFFER_SIZE        (2 * 1024)
#endif

#define DEVICE_STATUS_CA_DIAGNOSTICS_MAX_SERVICE_BLOCK_SLOTS        (4)
#define DEVICE_STATUS_CA_DIAGNOSTICS_MAX_OPPV_TABLE_SLOTS           (16)
#define DEVICE_STATUS_CA_DIAGNOSTICS_MAX_PPV_SERVICE_SLOTS          (4)
#define DEVICE_STATUS_CA_DIAGNOSTICS_MAX_SMARTCARD_AREA_SLOTS       (3)
#define DEVICE_STATUS_CA_DIAGNOSTICS_SERVICE_BLOCK_INDICATOR        (1)
#define DEVICE_STATUS_CA_DIAGNOSTICS_OPPV_TABLE_INDICATOR           (2)
#define DEVICE_STATUS_CA_DIAGNOSTICS_PPV_SERVICE_INDICATOR          (3)
#define DEVICE_STATUS_CA_DIAGNOSTICS_AREA_ABC_INDICATOR             (4)
#define BLOCK_START_INDICATOR                                       ')'
#define EMPTY_SPACE                                                 ' '
#define NO_OF_ENTRIES_IN_ONE_ROW                                    15
#define FOUR_TIMES                                                  4

/* VGV Diagnostic CallBack Data Aray parsing substrings */
#define VGV_CALLBACK_SUBSTR                    "CB:"
#define VGV_CB_CONNECT_STATUS_SUBSTR           "C:"
#define VGV_CB_UTC_TIME_SUBSTR                 " T:"
/* UTC Time Format returned by VGV
 * example 2020-11-26T18:06:35Z */
#define VGV_CB_UTC_DATE_TIME_LEN                (21)

#define INVALID_ABR_SEGMENT    (0xFFFFFFFF)

/* RNC_XMPP_ADPT_Publishnode is declared in ip_xmpp_adpt.h, but not adding this file
   here as it has dependency on too many RNC include files. Could not locate include
   file sysinit_api.h required by rnc.h */
extern SYSTEM_STATUS RNC_XMPP_ADPT_Publishnode(const char *nodeName, const char *nsName,
                const char *nsURL, const char *payloadTitle, const char *messagePayload);

/* ENGAPIContextGetPrimaryContextID is declared in context.h of AppEngine, but core also
   has an include file with same name which gets included for Service Provider. Make file
   of SP takes core includes first, so context.h of appengine is not taken */
extern STATUS ENGAPIContextGetPrimaryContextID(_out_ CONTEXT_ID *context_id);

typedef struct _ENTRY_POINT_INFO_
{
    DELIVERY_DESC delivery ;
    UBYTE modulation_type[MODULATION_TYPE_STRING_SIZE];
    UBYTE modulation_system[MODULATION_SYSTEM_STRING_SIZE];
    UBYTE west_east_flag[WEST_EAST_STRING_MAX_LEN];
    UBYTE polarisation[POLARISATION_TYPE_STRING_MAX_LEN];
    UBYTE fec_inner[FEC_INNER_RATE_STRING_MAX_LEN];
    UBYTE roll_off_factor[ROLLOFF_FACTOR_STRING_SIZE];
    UBYTE transport_stream_type[VWS_TEMP_STRING_LENGTH_32B];
} ENTRY_POINT_INFO;

#define CURRENT_PERIOD   (0)
#define NEW_PERIOD       (1)

typedef enum _STREAM_TYPE_INFO_
{
    STREAM_AUDIO,
    STREAM_VIDEO,
    STREAM_SUBTITLE
} STREAM_TYPE_INFO;

/***************Static functions Declarations*****************************/

static SYSTEM_STATUS FramePlayoutMainJSONResponse(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS FrameInstanceJsonObjectForNotification(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS FramePlayoutObjectsJSONResponse(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS FramePlayoutVolumeJSONResponse(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS AddPlayoutObjectsInfoToJson(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS AddVolumeInfoToJson(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS GetCommonInfo(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ProcessSatCrDeviceInfo(SP_REF_DEVICES_CONTEXT *ctx, BOOLEAN multiple_stcr_devices, USHORT rf_port_index);
#ifdef ENABLE_RCE_SUPPORT
static SYSTEM_STATUS ProcessSnapShotRequestAndFrameJSONResponse(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ConvertImageFormatToCebImageEncodingType(char *format ,
                                                             CEB_IMAGE_ENCODING_TYPE *encoding_type);
#endif
static SYSTEM_STATUS ProcessRefDevicesPostRequest(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ProcessRefDevicesDeleteRequest(SP_REF_DEVICES_CONTEXT *ctx);

static SYSTEM_STATUS AddPlayerStateItemType(STREAM_TYPE streamtype,SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS AddPlayBackEOFAndErrorStateObject(STREAM_TYPE stream_type,STREAM_STATE StreamState,SP_REF_DEVICES_CONTEXT *ctx,LONG speed);
static SYSTEM_STATUS AddInstanceToPlayOutMain(SP_REF_DEVICES_CONTEXT *ctx,LOCATOR *locator);
static SYSTEM_STATUS AddInstanceChannelToPlayOutMain(SP_REF_DEVICES_CONTEXT *ctx,LOCATOR *locator);
static SYSTEM_STATUS AddIDAndLinksForPlayoutMain(SP_REF_DEVICES_CONTEXT *ctx,
    UBYTE *content_identifier, BOOLEAN is_content_instance);
static SYSTEM_STATUS AddInstanceObject(SP_REF_DEVICES_CONTEXT *ctx,LOCATOR *locator);
static SYSTEM_STATUS GetErrorState(SP_REF_DEVICES_CONTEXT *ctx,STREAM_TYPE stream_type,char* error_code,BOOLEAN *error_status,char* msg,BOOLEAN *input_object);
static SYSTEM_STATUS GetCAErrorState(SP_REF_DEVICES_CONTEXT *ctx, STREAM_TYPE stream_type, char* error_code, BOOLEAN *error_status, char* msg,BOOLEAN *input_object);
static SYSTEM_STATUS GetTunerErrorState(SP_REF_DEVICES_CONTEXT *ctx, STREAM_TYPE stream_type, char* error_code, BOOLEAN *error_status, char* msg,BOOLEAN *input_object);
static SYSTEM_STATUS AddPlayBackStateObject(BOOLEAN error_status,STREAM_TYPE stream_type,STREAM_STATE stream,LONG speed,SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS AddEOFBOFObjectToPlayerState(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS AddErrorObjectToPlayerState(SP_REF_DEVICES_CONTEXT *ctx,char *error_code,char *osd_msg);

static SYSTEM_STATUS MapAudioTypeToString(AUDIO_COMPONENT_TYPE type, AUDIO_COMPONENT_CONTENT_TYPE content_type, _out_ UBYTE *audio_content_string);
static SYSTEM_STATUS AddAudioTracksInfo(SP_REF_DEVICES_CONTEXT *ctx,XCONNECTION xconn);
static void GetTunerErrorSignalLoss(char* error_code, char* msg);
static void GetTunerErrorSignalError(char* error_code, char* msg);
static void GetTunerErrorNoPlayOut(char* error_code, char* msg);
static void GetTunerErrorTunerNonExistent(char* error_code, char* msg);
static SYSTEM_STATUS InitialiseSPNotificationContext(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ProcessAllDevicesRequestAndFrameJSONResponse(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS GetDeviceIDAndFrameJson(VWS_JSON_Context_t *json_resp, UBYTE* device_id);
static SYSTEM_STATUS GetStbDisplayNameAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetAdultFilteringSettingsAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetDeviceSettingsAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetDeviceQuotaAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetDeviceQuotaAvalible(uint32_t *percentage_available, uint32_t *percentage_used);
static SYSTEM_STATUS GetDRMInfoAndFrameJson(VWS_JSON_Context_t *json_resp);
#ifdef ENABLE_DRM_SUPPORT
static SYSTEM_STATUS GetDRMTypeAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetDRMActivationStatusAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetDRMDeviceIDAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetDRMDomainIDAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetSACStatusAndFrameJson(VWS_JSON_Context_t *json_resp);
#if defined(ENABLE_SECURE_HOME_NETWORK_SUPPORT) && defined(ENABLE_MEDIA_GATEWAY_CLIENT)
static SYSTEM_STATUS GetDRMProximityInfoAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS MapDRMRttStatusAndFrameJson(VWS_JSON_Context_t *json_resp, RTT_STATUS rtt_status, ULONG last_rtt);
static SYSTEM_STATUS MapDRMLastTryTimeAndFrameJson(VWS_JSON_Context_t *json_resp, ULONG last_try_time);
#endif /* defined(ENABLE_SECURE_HOME_NETWORK_SUPPORT) && defined(ENABLE_MEDIA_GATEWAY_CLIENT) */
#endif /* ENABLE_DRM_SUPPORT */
static SYSTEM_STATUS GetCsdsUrlDAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetConnectivityRequestStatusAndFrameJson(VWS_JSON_Context_t *json_resp);
#ifdef ENABLE_SYNC_AND_GO
static SYSTEM_STATUS GetEachTranscodeProfilePropertiesAndFrameJson(
                                VWS_JSON_Context_t *json_resp,
                                UBYTE transcode_profile_index,
                                const TRANSCODER_PROFILEPROBPRINTER transcode_property_get_methods[]);
static SYSTEM_STATUS GetDeviceTranscodeProfilesAndFrameJson(VWS_JSON_Context_t *json_resp);
#endif /* ENABLE_SYNC_AND_GO */
static SYSTEM_STATUS GetDeviceActiveUserProfileIdAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetLastTunedChannelAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetStbTypeAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS FormSelfLinksAndFrameJson(VWS_JSON_Context_t *json_resp,
                                UBYTE* self_uri_path, UBYTE* self_uri_query, UBYTE *device_id);
static SYSTEM_STATUS GetAudioLanguageAndFrameJson(VWS_JSON_Context_t* json_resp);
static SYSTEM_STATUS GetSubtitleLanguageAndFrameJson(VWS_JSON_Context_t* json_resp);
static SYSTEM_STATUS GetManufactureNameAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetStbIdAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetModelNameAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetOSNameVersionAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetAppVersionAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetBoxIpAddressAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS AddPlayPosition(SP_REF_DEVICES_CONTEXT *ctx, STREAM_TYPE stream_type, XCONNECTION xconnection);
static SYSTEM_STATUS AddPlaySpeed(SP_REF_DEVICES_CONTEXT *ctx, STREAM_TYPE stream_type, XCONNECTION xconnection, LONG *speedValue);
static SYSTEM_STATUS ProcessRefDevicesGetRequest(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS GetCurrentTime(ULONG *current_time);

#ifdef FEATURE_ALL_SUBTITLING_SERVICES
static SYSTEM_STATUS AddSubTitleTracksInfo(SP_REF_DEVICES_CONTEXT *ctx,XCONNECTION xconn);
#endif /* FEATURE_ALL_SUBTITLING_SERVICES */

static SYSTEM_STATUS ProcessDevicesReqAndFrameJSONResp(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ProcessDevSettingsReqAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetFtiSetupDoneAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetLNBModeAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS MapLnbMode(LNB_DEVICE lnb_mode, UBYTE* lnb_mode_string);
static SYSTEM_STATUS GetLNBSettingsAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetLNBSettingsArray(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS FillLNBConfigDetails(UBYTE lnb_index,
                                   VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS MapLnbType(LNBTYPE lnb_type, UBYTE* lnb_type_string);
static SYSTEM_STATUS MapLnbPolarisationMode(
                                POLARISATION_MODES polarisation_mode,
                                UBYTE* polarisation_mode_str);
static SYSTEM_STATUS MapLnbWestEastFlag(
                                    SATELLITE_WEST_EAST_FLAG west_east_flag,
                                    UBYTE* lnb_direction);
static SYSTEM_STATUS MapLnbDiseqcPort(DISEQC_MODE diseqc_port,
                                      UBYTE* diseqc_port_str);
static SYSTEM_STATUS MapLnb22KHzTone(LNB_22KHZ_TONE lnb_22khz_tone,
                                      UBYTE* lnb_22khz_tone_str);
static SYSTEM_STATUS GetRfConnectionTypesAndFrameJson(VWS_JSON_Context_t *json_resp);
static void GetSatelliteNameAtIndex(_in_ USHORT nvram_index, _in_ UBYTE separator, _out_ UBYTE* satellite_name, _out_ int* offset);
static STATUS FillSatelliteDetails(VWS_JSON_Context_t *json_resp, LNB_DEVICE mode, USHORT rf_index);
static SYSTEM_STATUS FillRfConfigDetails(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS MapRfLnbType(LNB_DEVICE lnb_mode, UBYTE* lnb_mode_string);

static SYSTEM_STATUS GetVideoOutputSettingsAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetVideoOutputSettings(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetVideoResolution(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetVideoOutput(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetVideoAspectRatio(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetVideoTvFormat(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS MapVideoResolutionToString(VIDEO_MODE video_mode,
                                             _out_ UBYTE *video_resolution_str);
static SYSTEM_STATUS MapVideoRefreshRateToString(VIDEO_MODE video_mode,
                                             _out_ UBYTE *video_refreshrate_str);
static SYSTEM_STATUS MapTVtypeToVideoOutputString(UBYTE tv_type, _out_ UBYTE *video_output_str);
static SYSTEM_STATUS MapAspectRatioToString(UBYTE aspect_ratio, _out_ UBYTE *video_aspect_ratio_str);
static void MapDisplayModeTypeToDisplayFormatType(DisplayModeType  disp_mode_type,
                                         DisplayFormatType *pdisp_format_type);
static SYSTEM_STATUS MapDisplayFormatToVideoTvFormatStr(UBYTE display_format, UBYTE aspect_ratio, _out_ UBYTE *video_tv_format_str);

static SYSTEM_STATUS MapAudioOutputPrefToString(UBYTE audio_pref,_out_ UBYTE *audio_json_output_pref_str);
static SYSTEM_STATUS GetAudioOutputSettingsAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetAudioOutputSettings(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetAudioHdmiDelay(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetAudioHdmiOutput(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetAudioSpdifDelay(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetAudioSpdifOutput(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetTunerSettingsAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS FillTunerObject(DEVICE_NO tuner_index, VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS MapTunerType(ULONG front_end_type, UBYTE* tuner_type_str);
static SYSTEM_STATUS GetTunerStatus(DEVICE_NO tuner_index, ULONG front_end_type,
                            TUNING_STATUS *tuning_stat, UBYTE* tuning_stat_str);
static SYSTEM_STATUS MapTunerStatus(TUNING_STATUS *tuning_stat, UBYTE* tuning_stat_str);
static SYSTEM_STATUS GetBroadcastNetworkInfoAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetNetworkArray(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS FillNetworkDetails(UBYTE nw_index, ULONG front_end_type,
                                        VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetEntryPointsInfoAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx,
                                    UBYTE query_type);
static SYSTEM_STATUS FillEntryPointInfo(SP_REF_DEVICES_CONTEXT *ctx,
                                        ULONG front_end_type, UBYTE query_type);
static SYSTEM_STATUS GetSatEntryPointInfoAndFrameJson(
                                SP_REF_DEVICES_CONTEXT *ctx,
                                ULONG front_end_type, UBYTE query_type);
static SYSTEM_STATUS FillSatEntryPointDetails(SP_REF_DEVICES_CONTEXT *ctx,
                                            USHORT ep_index,
                                            ULONG front_end_type,
                                            TRANSPORT_STREAM *transport_stream, UBYTE query_type);
static SYSTEM_STATUS MapModulationType(UBYTE modulation,
                                UBYTE *modulation_type);
static SYSTEM_STATUS MapModulationSystem(UBYTE modulation,
                                UBYTE *modulation_system);
static SYSTEM_STATUS MapPolarisation(UBYTE polarisation_type,
                                    UBYTE* polarisation);
static SYSTEM_STATUS MapFecInnerRate(UBYTE fec_inner_rate,
                                    UBYTE* fec);
static SYSTEM_STATUS MapRollOffFactor(UBYTE modulation,
                                    UBYTE *roll_off_factor);
static SYSTEM_STATUS FindTransportStreamType(DELIVERY_DESC *delivery_descriptor,
                                         UBYTE *transport_stream_type);
static SYSTEM_STATUS GetEntryPointFlagsAndFrameJson(
                                    VWS_JSON_Context_t *json_resp,
                                    USHORT ep_index,
                                    ULONG front_end_type);
static SYSTEM_STATUS UpdateEntryPoint(SP_REF_DEVICES_CONTEXT *ctx);

static SYSTEM_STATUS GetDeviceStatusInfoAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx);

static SYSTEM_STATUS GetDeviceStatusCaDiagnosticsAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS SrvBlkOppvTblPpvSrvAreaABCFrameJson(VWS_JSON_Context_t *json_resp,
                                                                        ULONG in_buffer_size,
                                                                        ULONG num_blocks,
                                                                        const char *prop_name,
                                                                        ULONG request_type);
static SYSTEM_STATUS EmmEcmLkctProcessDataAndFrameJson(VWS_JSON_Context_t *json_resp,
                                                                    ULONG in_buffer_size,
                                                                    const char *prop_name,
                                                                    EXT_DIAG_PARAMETER_TYPE diag_param_type);
static SYSTEM_STATUS GetAreaABCDataAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetZipCodeDataAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetBATIDAndFrameJson(VWS_JSON_Context_t *json_resp);

static void Convert_Bytetoa(UBYTE number, UBYTE *buf, UBYTE base);



static SYSTEM_STATUS GetDeviceStatusOTTAppsInfoAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS GetDeviceStatusSDLMPackageInfoAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx);


#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
static SYSTEM_STATUS FrameDeviceStatusOTTAppInfoJson(VWS_JSON_Context_t *json_resp,
                                                    PREINTOTTAPPS_DIAG_INFO ottapp_diag_info, UBYTE *ottapp_prov_info);
static SYSTEM_STATUS FrameOTTAppAuxInfoObject(VWS_JSON_Context_t *json_resp, UBYTE* item_name, UBYTE *item_value);
static SYSTEM_STATUS FrameOTTAppAuxInfoItems(VWS_JSON_Context_t *json_resp, PREINTOTTAPPS_DIAG_INFO ottapp_diag_info, UBYTE *ottapp_prov_info);
#endif

static SYSTEM_STATUS FrameDeviceStatusDownloadedPkgInfoJson(VWS_JSON_Context_t *json_resp,
                                                    SDLM_PACKAGE_INFO *packageinfo);

static SYSTEM_STATUS GetManagedDeviceInfo(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetDevicePropAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetCASTBIDAndFrameJson(VWS_JSON_Context_t *json_resp, const char *prop_name);
static SYSTEM_STATUS GetStbInfoAndFrameJson(VWS_JSON_Context_t *json_resp);
static void GetBouquetIDAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetSoftwareDwnldStatusAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetSoftwareVersionsAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetDriverVersion(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetBootloaderVersion(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetLoaderconfigVersionAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetBootloader3VersionAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetVerifierVersionAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetVgvVersionAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetDRMAVersionAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetCURLAndSSLVersionAndFrameJson(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetSoftwareStackVersion(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS MapSWDwnldStatusToVWSDwnldStatus(USHORT dwnld_status, UBYTE *vws_dwnld_status);
static SYSTEM_STATUS MapCardStatusToVWSCardStatus(USHORT card_status, UBYTE *vws_card_status);
static SYSTEM_STATUS FormNWInterfaceLinkAndFrameJson(VWS_JSON_Context_t *json_resp, UBYTE *interface_name);
static void ConvertIPv4AddrToByteArray(_in_ ULONG address, _out_ UBYTE* byte_array);
static SYSTEM_STATUS GetDeviceMode(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetCountryCode(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetEthernetConnectionInfoAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS MapEthernetConnectionStatus(COMM_LINK_STATE link_state, UBYTE *connection_state_str);
#ifdef FEATURE_DYNAMIC_RETURNPATH
static SYSTEM_STATUS GetNetworkPreferenceAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS MapNetworkPreference(NW_DEV_TYPE device_type, UBYTE *device_type_str);
#endif /* FEATURE_HMC_NWMGR_SUPPORTED */
static SYSTEM_STATUS GetNetworkInfoAndFrameJson(VWS_JSON_Context_t *json_resp);
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
static SYSTEM_STATUS GetDHCPServerInfoAndFrameJson(VWS_JSON_Context_t *json_resp);
#endif /*FEATURE_HMC_NWMGR_SUPPORTED*/
static SYSTEM_STATUS getCAErrorStatus(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetPvrAuthorizedStatusAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetSmartCardAuthorizationFlagsAndFrameJson(VWS_JSON_Context_t *json_resp);
#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
static SYSTEM_STATUS GetDevDefaultgatewaySettingAndFrameJson(VWS_JSON_Context_t *json_resp);
#endif

static SYSTEM_STATUS GetAbrDiagnosticsAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetAbrDiagnosticInfoAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS AddAVCUDiagsToABRDiagnosticsJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS MapAVCUContentTypeAndFrameJson(VWS_JSON_Context_t *json_resp, AVCU_ABR_DIAG_CONTENT_TYPE content_type);
static SYSTEM_STATUS MapAVCUContentHLSTypeAndFrameJson(VWS_JSON_Context_t *json_resp, AVCU_ABR_DIAG_OTT_HLS_TYPE hls_type);
static SYSTEM_STATUS MapAVCUContentDRMTypeAndFrameJson(VWS_JSON_Context_t *json_resp, AVCU_ABR_DIAG_OTT_DRM_TYPE drm_type);
static SYSTEM_STATUS AddMSDiagsToABRDiagnosticsJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS MapABRAssetTypeAndFrameJson(VWS_JSON_Context_t *json_resp, const char *prop_name, CORE_ABR_ASSET_TYPE abr_asset_type);
static SYSTEM_STATUS MapMSBufferPumpStateAndFrameJson(VWS_JSON_Context_t *json_resp, const char *prop_name, ABR_DIAG_MS_BUFFER_PUMP_STATE buffer_pump_state);
static SYSTEM_STATUS MapMSBufferBufferingStateAndFrameJson(VWS_JSON_Context_t *json_resp, const char *prop_name, ABR_DIAG_MS_BUFFER_BUFFERING_STATE buffer_buffering_state);

static SYSTEM_STATUS GetAdDiagnosticsAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx);

static SYSTEM_STATUS FrameAdaptationSetChangeInfoToJson(VWS_JSON_Context_t *json_resp, AVCU_STREAM_CHANGE_INFO_BETWEEN_PERIOD *adaptation_set_change_info);
static SYSTEM_STATUS AddVideoChangeInfoPerAdaptationsetToJson(VWS_JSON_Context_t *json_resp, AVCU_VIDEO_STREAM_INFO *video_change_info_per_adaptation_set);
static SYSTEM_STATUS AddAudioChangeInfoPerAdaptationsetToJson(VWS_JSON_Context_t *json_resp, AVCU_AUDIO_STREAM_INFO *audio_change_info_per_adaptation_set);
static SYSTEM_STATUS AddSubtitleChangeInfoPerAdaptationsetToJson(VWS_JSON_Context_t *json_resp, AVCU_SUBTITLE_STREAM_INFO *subtitle_change_info_per_adaptation_set);

#ifdef FEATURE_BMAIL
static SYSTEM_STATUS GetBmailsAndFrameJSONResponse(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS FillBmailObject(USHORT bmail_index,VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS DeleteBmail(SP_REF_DEVICES_CONTEXT *ctx);
static void ProcessNonUnicodeEmphisesChar(UBYTE* in_data, ULONG string_length);

#endif

#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
static SYSTEM_STATUS ConfigureWifiInterface(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS StartWifiScan(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS AbortWifiScan(void);
static SYSTEM_STATUS GetWifiPowerModeAndDeviceHandle(UBYTE *wifi_power_mode,
                                                     UBYTE *wifi_device_handle);
static SYSTEM_STATUS FrameWifiJSONResponse(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS AddLinksToWifiJSONResponse(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ConnectToWifiAccessPoint(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS InitiateWPSRegistration(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS GetWifiOperationType(
    SP_REF_DEVICES_CONTEXT *ctx, UBYTE *operation_type);
static SYSTEM_STATUS GetWifiDeleteLinkURI(
    SP_REF_DEVICES_CONTEXT *ctx, UBYTE *uri, UBYTE *operation_type);
static SYSTEM_STATUS DisconnectFromWifiAccessPoint(void);
static SYSTEM_STATUS CancelWPSRegistration(void);
static SYSTEM_STATUS GetWifiNetworkInfoAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS GetWifiNetworkInfoFromNVRAMAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetWifiNetworkAPInfoAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS GetWifiAPArrayAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS PopulateAcessPointInfo(WIFI_AP_SCAN_INFO_EX *total_ap_info_list,
    UBYTE wifi_device_hndl, BOOLEAN duplicate_filtering_allowed,ULONG *scan_result_count);
static SYSTEM_STATUS HandleMeshRoamingStatus(SP_REF_DEVICES_CONTEXT *ctx);

#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
static SYSTEM_STATUS FillWifiAccessPointDetails(WIFI_AP_SCAN_INFO_EX *wifi_ap_scan_info,
                        BOOLEAN is_active_wifi_ap, BOOLEAN is_stored_wifi_ap,
                        BOOLEAN is_auto_connect_ap, UBYTE *wifi_pin, VWS_JSON_Context_t *json_resp);
#else
static SYSTEM_STATUS FillWifiAccessPointDetails(WIFI_AP_SCAN_INFO_EX *wifi_ap_scan_info,
                        BOOLEAN is_active_wifi_ap, BOOLEAN is_stored_wifi_ap,
                        UBYTE *wifi_pin, VWS_JSON_Context_t *json_resp);
#endif
static SYSTEM_STATUS FormWifiAPPasswordProtected(UBYTE encryption, bool *need_password);
static SYSTEM_STATUS FormWifiAPStandardSupported(USHORT standard, UBYTE *wifi_standards);
static SYSTEM_STATUS WifiAccessPointId(UBYTE *mac_addr, UBYTE *str_mac);
static SYSTEM_STATUS MapWifiAPEncryptionType(UBYTE encryption, UBYTE *encryption_type);
static SYSTEM_STATUS MapWifiAPConnectionType(UBYTE connection_type, UBYTE *connection_type_str);
static SYSTEM_STATUS ResetWifiPersistentAccesspoint(UBYTE *accesspoint_mac);
static SYSTEM_STATUS GetPersistentWifiInfoListAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS MacCompare(const UBYTE *mac1, const UBYTE *mac2);
static SYSTEM_STATUS ConvertASCIItoString(UBYTE *pin, UBYTE *byte_array, UBYTE input_size);
static SYSTEM_STATUS PopulateWifiAPAdditionalInfo(UBYTE wifi_device_hndl, UBYTE* mac_addr, VWS_JSON_Context_t *json_resp, UBYTE *rf_band);
static SYSTEM_STATUS GetWifiPin(WIFI_PERSISTENT_INFO *wifi_info,UBYTE *wifi_pin);
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
static SYSTEM_STATUS StoreWifiAPSettings(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS MapWifiAccessPointNetworkBandInfo (UBYTE persistent_rf_band,UBYTE* rf_band);
#endif

#endif /*FEATURE_WIFI_USB_CLIENT_SUPPORT */

#ifdef FEATURE_WIFI_AP_SUPPORT
static SYSTEM_STATUS GetWifiGWAccessPointParamsAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetWifiGWAccessPointOperatingStatusAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS ConfigureWifiGWAccessPointParams(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ConfigureWifiGWAccessPointOperatingStatus(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS MapWifiAPFreqBand(UBYTE freq, UBYTE *freq_band);
#endif

#ifdef FEATURE_HMC_NWMGR_SUPPORTED
static SYSTEM_STATUS MapDHCPServerStatus(HMC_NWMGR_STATE dhcp_state, UBYTE *dhcp_state_format_str);
#endif
static SYSTEM_STATUS GetUserBandSettingsAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS GetSatCrDevicesSettingsAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS GetRFPortsSettingsAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS FillUserBandConfigDetails(VWS_JSON_Context_t *json_resp,
                                                uint32_t *total_userband);
static SYSTEM_STATUS FillSatCrDevicesConfigDetails(VWS_JSON_Context_t *json_resp, UBYTE rf_index);
static SYSTEM_STATUS FillRFPortsConfigDetails(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetHardDiskStatusAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetStorageDeviceStatusAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetHDDWhiteListedEnabledStatusAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS MapDeviceStorageStatus( STORAGE_DEVICE_STATUS device_status,
                                    UBYTE* device_status_str);
#ifdef FEATURE_MEDIA_GATEWAY
static SYSTEM_STATUS GetHDDFormatStatusAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetNVResetStatusAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetMaxNoOfCDAllowedAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetNoOfCDConnectedAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetNoOfIPClientConnectedAndFrameJson(VWS_JSON_Context_t *json_resp);
#endif /*FEATURE_MEDIA_GATEWAY*/
static SYSTEM_STATUS GetSTBUpTimeAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetBouquetVersionAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetHdmiStatusAndFrameJson(VWS_JSON_Context_t *json_resp);

#ifdef FEATURE_IVG
static SYSTEM_STATUS GetCustomerInfoAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetCustomerInfoRtnStatus(VWS_JSON_Context_t *json_resp, UBYTE *rtn_string);
#endif /*FEATURE_IVG*/

#ifdef FEATURE_ACCOUNT_BALANCE
static void GetAccountBalanceBitSetInfo(BOOLEAN *is_display_bit_set,
    BOOLEAN *is_calculate_bit_set);
static SYSTEM_STATUS GetAccountInfoAndFrameJson(VWS_JSON_Context_t *json_resp);
#endif /* FEATURE_ACCOUNT_BALANCE */

static SYSTEM_STATUS GetSubscriptionInfo(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS MapThresholdType(UBYTE threshold_type, _out_ UBYTE *threshold_type_str);
static SYSTEM_STATUS GetHDMIInfo(VWS_JSON_Context_t *json_resp);
#ifdef FEATURE_HDSUPPORT
static SYSTEM_STATUS GetPreferredHDResolution(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetSupportedResolutionandFrameJson(VWS_JSON_Context_t *json_resp);
#endif /* FEATURE_HDSUPPORT */
static SYSTEM_STATUS GetHDCPState(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS MapHDMIConnectionState(DIAGNOSTIC_PARAMETER diag_param,
                                            UBYTE *hdmi_connection_state_str);
static SYSTEM_STATUS MapHdcpStatus(DIAGNOSTIC_PARAMETER  diag_param, UBYTE *hdcp_state_str);
static SYSTEM_STATUS GetBootLoaderInfoAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetBootLoaderEntryPointFlagsAndFrameJson(
                                    VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS MapEntryPointInfo(ENTRY_POINT_INFO *entry_point_info);
static SYSTEM_STATUS FrameTransportDeliveryInfoJson(ENTRY_POINT_INFO *entry_point_info,
                                    VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS SatelliteBroadcastNetworkDeliveryInfoFrameJson(VWS_JSON_Context_t *json_resp,
                                            SATELLITE_DELIVERY *satellite_delivery_descriptor);
static SYSTEM_STATUS GetAllVideoOutputSettings(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetHDVideoOutputSettings(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetSDVideoOutputSettings(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS MapDisplayFormatToString(UBYTE display_format,
                    UBYTE aspect_ratio, _out_ UBYTE *video_tv_format_str);
static SYSTEM_STATUS FormSignalMonitorLinksAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx,
                                                        UBYTE *tuner_id);
static BOOLEAN IsNetworkConnected(BOOLEAN allow_requests_during_sync);

static SYSTEM_STATUS GetPvrSettingsInfoAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetStartGuardTime(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetEndGuardTime(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetStandbySettingsInfoAndFrameJson(VWS_JSON_Context_t *json_resp);
#ifdef FEATURE_BLUETOOTH
static SYSTEM_STATUS GetBluetoothOperatingStatusAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ConfigurebluetoothInterface(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS GetBluetoothDevicesAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS AddConnectLinksToBluetoothJSONResponse(SP_REF_DEVICES_CONTEXT *ctx, UBYTE *str_mac, BLUETOOTH_SCANNED_DEVICE *scanned_dev);
static SYSTEM_STATUS ManageBluetoothScan(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ManageBluetoothPairDevice(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ManageBluetoothRemoteDevice(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS ProcessBluetoothDeleteRequest(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS GetBluetoothScanStatusAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS GetBluetoothAutoConnect(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS ConfigureBluetoothSettings(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS GetBluetoothSettingsAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx);
#endif/* FEATURE_BLUETOOTH */

#ifdef FEATURE_OPEN_APP_SUPPORT
/*method to set default front en type and delivery type to FDCA on FTI*/
static void UpdateFrontEndDeliveryTypeInFDCA(void);
#endif
static SYSTEM_STATUS ConvertTimeToStringAndFrameJson(VWS_JSON_Context_t *json_resp, const char *prop_name, ULONG time);
#ifdef ENABLE_MOCA_SUPPORT
static SYSTEM_STATUS GetMocaDiagnosticAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetMocaDeviceInfoAndFrameJson(VWS_JSON_Context_t *json_resp, ULONG  *link_status);
static SYSTEM_STATUS GetMocaInterfaceInfoAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetMocaNetworkInfoAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS MapMocaInterfaceStateAndFrameJson(VWS_JSON_Context_t *json_resp, ULONG  link_status);
static SYSTEM_STATUS MapMocaVersionAndFrameJson(VWS_JSON_Context_t *json_resp, MOCA_SPEC_VERSION  moca_supported_version);
#endif /* ENABLE_MOCA_SUPPORT */
static SYSTEM_STATUS GetCpuAndHddTempAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetLocalPvrSettingsInfoAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetDeploymentModeInfoAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetReminderSettingsInfoAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetReminderTuneType(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetReminderAlertTime(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS ProcessRefDevicesPatchRequest(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS MapReminderAutoTuneType(_in_ UBYTE auto_tune_option, _out_ UBYTE *str_tune);
static SYSTEM_STATUS GetIpEntryPointInfoAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx,ULONG front_end_type );
static SYSTEM_STATUS AddDeploymentModeStrings(ULONG* front_end_types, USHORT  num_of_front_end, VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS MapAddressType(  UBYTE type,  UBYTE *address_type);
static SYSTEM_STATUS MapIPType(UBYTE type,  UBYTE *ip_type);
static SYSTEM_STATUS FillHostNameInfo(SP_REF_DEVICES_CONTEXT *ctx,TRANSPORT_STREAM  transport_stream);
static SYSTEM_STATUS FillIPAddressInfo(SP_REF_DEVICES_CONTEXT *ctx,TRANSPORT_STREAM  transport_stream);
static void ConvertIPv6AddrToByteArray(_in_ const UBYTE* ubyte_array_address, _out_ UBYTE* byte_array);
static SYSTEM_STATUS GetMulticastStatusAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetNetworkInfoForMulticastAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetDcssReprogramInfoAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS AddDcssReprogramStatusStrings(DCSS_REPROGRAMMING_STATUS reprogramming_status, VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetHomeScreenTimeout(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetScreenTimeoutSettingsInfoAndFrameJson(VWS_JSON_Context_t *json_resp);
static void FormBroadcastNetworkScanLinksAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS GetEmmCallbackDataAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS ParseVGVExtDiagCallBackInfo(ULONG vgv_info_str_len,UBYTE *vgv_callback_info,UBYTE *time_str,UBYTE *status_info);
static SYSTEM_STATUS GetStbDiagnosticsInfo(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetCaDiagnosticsInfo(VWS_JSON_Context_t *json_resp);
#ifdef FEATURE_REPORT_STB_PUBLIC_IP
static SYSTEM_STATUS GetReportNetworkStatusAndFrameJson(VWS_JSON_Context_t *json_resp);
static int32_t MapReportNetworkDiagStatusToInt(SBS_STATUS status);
static SYSTEM_STATUS FormatReportNetworkTimeAndFrameJson(VWS_JSON_Context_t *json_resp, ULONG epoch_timestamp);
#endif /* FEATURE_REPORT_STB_PUBLIC_IP */
static SYSTEM_STATUS GetCaDiagnosticsDataModel(DIAGNOSTICS_CA  *ca_diag);

static SYSTEM_STATUS GetDeviceStatusRemoteInfoAndFrameJson(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetCaPersonalBitsInfo(
                        VWS_JSON_Context_t *json_resp, SYSTEM_STATUS *api_status);
static SYSTEM_STATUS GetCommercialInfo(UBYTE *commercial_data);
static SYSTEM_STATUS ProcessMultiBroadcastNetworkScan(SP_REF_DEVICES_CONTEXT *ctx);

static SYSTEM_STATUS GetPartialDisconnectInfo(UBYTE *partial_disconnect_data);
static SYSTEM_STATUS MapFrontendType(ULONG frontend_type, UBYTE* frontend_type_str);
static SYSTEM_STATUS MapJsonValueToFrontendType(UBYTE *param_value, _out_ UBYTE *value);
static SYSTEM_STATUS GetFrontendConfigurationAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetSatcrConfigurationAndFrameJson(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetDeviceStatusSiDiagnostics(VWS_JSON_Context_t *json_resp);

static UBYTE *system_state[] = { "NONE", "LIVE", "PVR" };
static APP_CA_MSG_PRIORITY_AND_TEXT f_err_no[VWSS_TOTAL_ERROR_NUM] = VWSS_ERROR_TABLE;
static APP_CA_MSG_PRIORITY_AND_TEXT f_ca_err_no[] = APP_CA_MSG_MAP_TABLE_VALUE;
static const char f_vwss_config_filename[] = "vwss.cfg";
static UBYTE f_wifi_connection_type = WIFI_CONNECTION_TYPE_INVALID;
static BOOLEAN f_is_wifi_callback_registered = FALSE;
static UBYTE *f_vgv_cb_status[] =
{
    "ok",
    "failed",
    "carrierDropedWithoutData",
    "carrierDroped",
    "timeOutExceeded",
    "framingError",
    "invalidPacket",
    "invalidLRC",
    "insufficientPackets",
    "accBufferOverflow",
    "modemAccessError",
    "modemResetError"
    "modemNoCarrier",
    "modemNoDialTone"
    "modemBusy",
    "modemNoAnswer",
    "modemDialError",
    "loginFail"
    "sendDataFailure"
    "generalError"
    "invalidHandle"
    "invalidProtocol"
    "linkInvalid"
    "linkInUse"
    "linkUnregistered"
    "linkDown"
    "security"
    "protocolError"
    "hwFailure"
    "socketInvalid"
    "socketInUse"
    "socketConnectFail"
    "wrongState"
    "receiveDataFailure"
    "phoneLineNotConnected"
} ;

typedef struct _REF_DEVICES_TUNER_ERROR_STATUS
{
    STREAM_TYPE stream_type;
    TUNING_STATUS tuning_status;
    void (*get_tuning_error_state_func)(char* error_code, char* msg);
} REF_DEVICES_TUNER_ERROR_STATUS;

typedef struct {
    UBYTE tv_type; /* Video output type */
    /* Function pointer for getting HD/SD video output settings */
    SYSTEM_STATUS (*get_video_output_settings)(VWS_JSON_Context_t *json_resp);
}VWSS_REF_GET_VIDEO_OUTPUT_SETTINGS;

/******************************************************************************
 *  Function Name : VWSS_SP_REF_DEVICES_ExecReqAndFrameJSONResp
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
SYSTEM_STATUS VWSS_SP_Ref_Devices_ExecReqAndFrameJSONResp(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();
    if (!ctx)
    {
        VWSS_LOG_ERROR(("VWSS_SP_Ref_Devices_ExecReqAndFrameJSONResp Invalid parameters failed.."));
        return status;
    }
    /*Add PUT method response*/
    if (ERR_IS_OK(strcmp_s(HTTP_REQ_PUT, sizeof(HTTP_REQ_PUT), (const char*)ctx->request_params->method, &str_operation_ret_status))
        && (!str_operation_ret_status))
    {
        if (f_ref_handle_put_req[ctx->ref_devices_req_type].req_handler)
        {
            status = f_ref_handle_put_req[ctx->ref_devices_req_type].req_handler(ctx);
        }
        VWSS_LOG_INFO(("ProcessRefDevicesPutRequest  status[0x%x]",status));
    }
    else if (ERR_IS_OK(strcmp_s(HTTP_REQ_GET, sizeof(HTTP_REQ_GET), (const char*)ctx->request_params->method, &str_operation_ret_status))
        && (!str_operation_ret_status))
    {
        status = ProcessRefDevicesGetRequest(ctx);
        VWSS_LOG_INFO(("ProcessRefDevicesGetRequest  status[0x%x]",status));
    }
    else if (ERR_IS_OK(strcmp_s(HTTP_REQ_POST, sizeof(HTTP_REQ_POST), (const char*)ctx->request_params->method, &str_operation_ret_status))
        && (!str_operation_ret_status))
    {
        status = ProcessRefDevicesPostRequest(ctx);
        VWSS_LOG_INFO(("ProcessRefDevicesPostRequest  =%x",status));
    }
    else if (ERR_IS_OK(strcmp_s(HTTP_REQ_DELETE, sizeof(HTTP_REQ_DELETE), (const char*)ctx->request_params->method, &str_operation_ret_status))
        && (!str_operation_ret_status))
    {
        status = ProcessRefDevicesDeleteRequest(ctx);
        VWSS_LOG_INFO(("ProcessRefDevicesDeleteRequest  =%x",status));
    }
    else if (ERR_IS_OK(strcmp_s(HTTP_REQ_PATCH, sizeof(HTTP_REQ_PATCH), (const char*)ctx->request_params->method, &str_operation_ret_status))
        && (!str_operation_ret_status))
    {
        status = ProcessRefDevicesPatchRequest(ctx);
        VWSS_LOG_INFO(("ProcessRefDevicesPatchRequest status=%x",status));
    }
    else
    {
        VWSS_LOG_ERROR(("Unsupported Method.."));
        status = VWSS_API_STATUS_SERVICE_UNAVAILABLE;
    }

   VWSS_LOG_FN_EXIT(status);
   return status;
}

SYSTEM_STATUS VWSS_SP_Ref_Devices_FrameNotificationJSONResp(SP_REF_DEVICES_PLAYOUT_MAIN_NOTIFICATION_PARAMS *notification)
{

    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    SP_REF_DEVICES_CONTEXT ctx = {0};
    VWSS_SP_REQUEST_PARAMS request_params={{0},NULL,0,NULL,0,NULL,0,NULL,NULL};
    UBYTE uri[VWSS_MAX_URI_LENGHT]={0};

    VWSS_LOG_FN_ENTRY();
    VWSS_LOG_INFO(("\n speed %ld pos %ld stream_type %ld ,notification %ld, viewing_problem =%ld,pin_status=%ld event_type=%s tuning_status=%d \n",
                                                            notification->speed,notification->position,notification->stream_type,
                                        notification->notification,notification->viewing_problem,notification->pin_status,notification->event_type,notification->tuning_status));
    do
    {
        ctx.request_params=&request_params;
        request_params.path=uri;
        memcpy(&ctx.payload_params.ref_devices_notifcation_params,notification,sizeof(SP_REF_DEVICES_PLAYOUT_MAIN_NOTIFICATION_PARAMS));
        if (!SYSTEM_STATUS_IS_OK(status = InitialiseSPNotificationContext(&ctx)))
        {
            status = VWSS_API_STATUS_ERROR;
            VWSS_LOG_ERROR(("InitJsonContext failed.."));
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx.json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject failed.."));
            status = VWSS_API_STATUS_ERROR;
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&ctx.json_resp,JSON_STRING_EVENTTYPE,(const char*)notification->event_type)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON."));
            status = VWSS_API_STATUS_ERROR;
        }
        if (!SYSTEM_STATUS_IS_OK(status = GetCommonInfo(&ctx)))
        {
            VWSS_LOG_ERROR(("GetCommonInfo failed.."));
            status = VWSS_API_STATUS_ERROR;
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(status = FrameInstanceJsonObjectForNotification(&ctx)))
        {
            VWSS_LOG_ERROR(("FrameInstanceJsonObjectForNotification failed.."));
            status = VWSS_API_STATUS_ERROR;
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(status = FramePlayoutObjectsJSONResponse(&ctx)))
        {
            VWSS_LOG_ERROR(("FramePlayoutObjectsJSONResponse failed.."));
            status = VWSS_API_STATUS_ERROR;
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx.json_resp)))
        {
             VWSS_LOG_ERROR(("VWS_JSON_EndObject failed.."));
             status = VWSS_API_STATUS_ERROR;
             break;
        }
#ifdef ENABLE_NOTIFICATION_SERVER_SUPPORT
        /* Call RNC function with JSON string ,size and eventType */
        RNC_XMPP_ADPT_Publishnode(VWSS_REF_DEVICES_NODE_NAME, VWSS_REF_DEVICES_NAMESPACE, VWSS_REF_DEVICES_NAMESPACE_URL, (const char *)notification->event_type, ctx.json_resp.buffer);
#endif
    }while (0);

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_Context_Term(&ctx.json_resp)))
    {
        VWSS_LOG_ERROR(("TermJsonContext failed"));
        status = VWSS_API_STATUS_ERROR;
    }

    if (!SYSTEM_STATUS_IS_OK(VWS_free(notification)))
    {
         VWSS_LOG_ERROR(("VWS_free failed 0x%x", status));
    }
    else
    {
        notification = NULL;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}
SYSTEM_STATUS VWSS_Ref_Devices_ProcessTunerLockRequest(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    USHORT tuner_id = 0;
    TRANSPORT_STREAM transport_stream;

    VWSS_LOG_FN_ENTRY();

    if (!ctx)
    {
        VWSS_LOG_ERROR(("Invalid Parameter"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    memcpy(&transport_stream, (TRANSPORT_STREAM*) &ctx->payload_params.settings_params.transport_stream, sizeof(TRANSPORT_STREAM));
    if (OK !=ENGAPITransportStreamTuneToTransportStream (tuner_id, &transport_stream))
    {
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_Ref_Devices_ProcessSetLNBSettingsRequest(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    STATUS storage_status = ERROR;
    NETWORK_CONFIG net_config = {{{0}}};
    NVRAM_NETWORK_INFO info = {0};
    LNB_CONFIG_EX *lnb_config = NULL;
    USHORT lnb_index = 0;
    USHORT port_no = 0;
    UBYTE lnb_id = 0;
    PERSISTENT_LOCALE_CONTROL localeControl = {0};
    CLIENT_NETWORK_INFO client_info = {0};
    USHORT network_id = 0U;

    VWSS_LOG_FN_ENTRY();

    if (!ctx)
    {
        VWSS_LOG_ERROR(("Invalid Parameter"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    for (lnb_index = 0;
         lnb_index < ctx->payload_params.settings_params.lnb_count;
         lnb_index++)
    {
        lnb_id = ctx->payload_params.settings_params.lnb_id[lnb_index];
        lnb_config = &(ctx->payload_params.settings_params.lnb_settings[lnb_index].lnb_config);
        network_id = ctx->payload_params.settings_params.lnb_settings[lnb_index].network_id;
#ifdef FEATURE_DUAL_SATCR
        port_no = lnb_config->diseqc_satcr_no;
#endif

        if (OK != ENGAPIStorageGetNetworkConfig(
                    lnb_id, &net_config))
        {
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        else
        {
            if(network_id != net_config.network_id)
            {
                if(ERROR == CLIENT_GetClientNetworkInfoByNetworkID(network_id, &client_info))
                {
                    VWSS_LOG_ERROR(("CLIENT_GetClientNetworkInfoByNetworkID() failed"));
                    status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                }
                else
                {
                    net_config.transport_stream.ts_delivery_descriptor = client_info.tuning_data;
                    net_config.num_network_ts = client_info.num_transponder;
                    net_config.network_id = network_id;
                }
            }

            if (ERROR == (storage_status = STORAGE_API_SetLNBConfigEx(
                                            lnb_id,
                                            lnb_config,
                                            lnb_config->orbital_position,
                                            lnb_config->west_east_flag,
                                            lnb_config->diseqc_port_mapped,
                                            port_no)))
            {
                VWSS_LOG_ERROR(("LNB Configuration failed"));
                status = VWSS_API_STATUS_INVALID_PARAMETER;
            }
            else
            {
                if( (ctx->payload_params.settings_params.lnb_count == 1) &&
                    (EOK != memcpy_s((void *)&(net_config.transport_stream.ts_delivery_descriptor.network.satellite), sizeof(SATELLITE_DELIVERY),
                    (const void *)&(ctx->payload_params.settings_params.transport_stream.ts_delivery_descriptor.network.satellite), sizeof(SATELLITE_DELIVERY))) )
                {
                    VWSS_LOG_ERROR(("memcpy_s failed to copy SATELLITE_DELIVERY parameters"));
                }

                net_config.transport_stream.ts_delivery_descriptor.network.satellite.orbital_position =
                lnb_config->orbital_position;

                net_config.transport_stream.ts_delivery_descriptor.network.satellite.west_east_flag =
                lnb_config->west_east_flag;

                storage_status =  ENGAPIStorageSetNetworkConfig(
                                  lnb_id, &net_config);

                storage_status |= ENGAPIStorageSetLNBConfig(
                                  lnb_id, lnb_config);

                info.diseqc_mode = lnb_config->diseqc_port_mapped;
                info.network_id = net_config.network_id;
                info.index = lnb_id;

                storage_status |=  STORAGE_API_PutNetworkInfo(&info,
                                   lnb_id);

                if (storage_status != OK)
                {
                    VWSS_LOG_ERROR(("Storing LNB details to NVRAM failed "));
                    status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                }
            }
        }
    }
    /* Note:- Earlier we were setting the LNB mode here [ENGAPIStorageSetLNBMode(UNIVERSAL)], but this has been removed
    now as the same will be taken care from dCTAP now by using the new ref for setting mode [settings/activeLNBMode].
    dCTAP PR :- https://github-chf01.synamedia.com/IH/ctap/pull/14712 */
#ifdef FEATURE_OPEN_APP_SUPPORT
    if (OK != ENGAPIStorageGetLocaleControl(&localeControl))
    {
        VWSS_LOG_ERROR(("ENGAPIStorageGetLocaleControl failed"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else
    {
        localeControl.regionID = CLIENT_GetDefaultDeliveryRegionId(UNIVERSAL);
        if (OK != ENGAPIStorageSetLocaleControl(&localeControl))
        {
            VWSS_LOG_ERROR(("ENGAPIStorageSetLocaleControl failed"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
    }
#endif

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS  VWSS_Ref_Devices_ProcessSetDcssLNBSettingsRequest(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    PERSISTENT_LOCALE_CONTROL localeControl = {0};
    VWSS_LOG_FN_ENTRY();

#ifdef FEATURE_OPEN_APP_SUPPORT
    if (OK != ENGAPIStorageGetLocaleControl(&localeControl))
    {
        VWSS_LOG_ERROR(("ENGAPIStorageGetLocaleControl failed"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else
    {
        localeControl.regionID = CLIENT_GetDefaultDeliveryRegionId(SUPER_LNB_DEVICE);
        if (OK != ENGAPIStorageSetLocaleControl(&localeControl))
        {
            VWSS_LOG_ERROR(("ENGAPIStorageSetLocaleControl failed"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
    }
#endif

    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_Ref_Devices_ProcessSetDisplayNameRequest(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
#ifdef FEATURE_EPGE_UPNP_DEVICE_SETTINGS
    STORAGE_UPNP_DEVICE_SETTINGS upnp_device_settings = {0};
#endif

    VWSS_LOG_FN_ENTRY();

    if (!ctx)
    {
        VWSS_LOG_ERROR(("Invalid Parameter"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    VWSS_LOG_INFO(("VWSS_Ref_Devices_ProcessSetDisplayNameRequest  %s \n  ",
        ctx->payload_params.settings_params.stb_display_name));

#ifdef FEATURE_EPGE_UPNP_DEVICE_SETTINGS
    if (OK != ENGAPIStorageGetUpnpDeviceSettings(&upnp_device_settings))
    {
        VWSS_LOG_ERROR(("ENGAPIStorageGetUpnpDeviceSettings failed.."));
    }
    else
    {
        VWSS_LOG_INFO((" epg_friendly_name[%s] my_friendly_name[%s] \n",
            upnp_device_settings.friendly_name,
            ctx->payload_params.settings_params.stb_display_name));

        if (ERR_IS_OK(strcpy_s((char*)upnp_device_settings.friendly_name, EPGE_NV_MAX_FRIENDLY_NAME_SIZE,
            (const char*)ctx->payload_params.settings_params.stb_display_name)))
           {
                upnp_device_settings.commit_mask = COMMIT_FRIENDLY_NAME;
                if (OK == ENGAPIStorageSetUpnpDeviceSettings(&upnp_device_settings))
                {
                    VWSS_LOG_INFO(("ENGAPIStorageSetUpnpDeviceSettings done.."));
                    status = VWSS_API_STATUS_OK;
                }
           }
    }
#else
    {
        VWSS_LOG_ERROR(("Feature not supported"));
        status = VWSS_API_STATUS_FORBIDDEN_NOT_SUPPORTED;
    }
#endif

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_Ref_Devices_ProcessSetDefaultGatewayRequest(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
    MGW_DEVICE_INFO mgw_device_info = {0};
#endif

    VWSS_LOG_FN_ENTRY();

    if (!ctx)
    {
        VWSS_LOG_ERROR(("Invalid Parameter"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
    status = (ERR_IS_NOTOK(strcpy_s((char *)mgw_device_info.device_udn,
    EPGE_NV_MAX_UDN_SIZE, (const char *)ctx->payload_params.settings_params.default_gateway.id)))?
    VWSS_API_STATUS_ERROR : VWSS_API_STATUS_OK;

    status |= (ERR_IS_NOTOK(strcpy_s((char *)mgw_device_info.friendly_name,
    EPGE_NV_MAX_FRIENDLY_NAME_SIZE, (const char *)ctx->payload_params.settings_params.default_gateway.displayName)))?
    VWSS_API_STATUS_ERROR : VWSS_API_STATUS_OK;

    if (status == VWSS_API_STATUS_OK)
    {
        status = VWSS_API_STATUS_ERROR;
        if (OK == ENGAPIMGWClientConnectToGateway(&mgw_device_info))
        {
            VWSS_LOG_INFO(("Connect is succesful"));
            status = VWSS_API_STATUS_OK;
        }
    }
#else
    VWSS_LOG_ERROR(("Feature not supported"));
    status = VWSS_API_STATUS_FORBIDDEN_NOT_SUPPORTED;
#endif

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_Ref_Devices_ProcessEnableAdultFilteringRequest(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    STORAGE_ADULT_FILTER_SETTINGS adult_filter_settings = {0};
#ifdef ALIGN_WITH_OVP
    USHORT cloud_sync_flag = CLIENT_GetDefaultCloudSyncFlag();
#endif /* ALIGN_WITH_OVP */

    VWSS_LOG_FN_ENTRY();

    if (!ctx)
    {
        VWSS_LOG_ERROR(("Invalid Parameter"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    adult_filter_settings.is_adult_filter_enabled = ctx->payload_params.settings_params.is_adult_filtering_enabled;
    if (OK == STORAGE_API_PutAdultFilterSettings(&adult_filter_settings))
    {
        VWSS_LOG_INFO(("adult filter settings set successfully"));
        status = VWSS_API_STATUS_OK;
#ifdef ALIGN_WITH_OVP
        if(!VWS_NWM_IsConnected(FALSE) &&
            ((cloud_sync_flag & E_NV_GSEX_CS_ADULT_FILTER_BIT_MASK) > 0) &&
            OK != STORAGE_API_UpdateGeneralSettingsExSyncFlag(E_NV_GSEX_CS_ADULT_FILTER_BIT_MASK,FALSE))
        {
            VWSS_LOG_ERROR(("in TLC mode, failed to set dirty bit for parental rating "));
        }
#endif
    }
Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_Ref_Devices_ProcessSetEntryPointRequest(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if (!ctx)
    {
        VWSS_LOG_ERROR(("Invalid Parameter"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    if (!SYSTEM_STATUS_IS_OK(status = UpdateEntryPoint(ctx)))
    {
        VWSS_LOG_ERROR(("Updating Entry Point Failed"));
    }

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_Ref_Devices_VWSSFifoWrite(SP_REF_DEVICES_CONTEXT *ctx)
{
     SYSTEM_STATUS status = VWSS_API_STATUS_OK;
     uint32_t    key_to_write = 0;
     int VWSS_fifo_WriteFD=-1;

     VWSS_LOG_FN_ENTRY();

    if (ctx->payload_params.control_key.down_flag)
    {
        key_to_write |= KEY_DOWN_BIT_SET;
    }
    key_to_write |= ctx->payload_params.control_key.key_val;

    VWSS_SP_GetFifoconfiguration(&VWSS_fifo_WriteFD);

    if ((uint32_t)write((int)VWSS_fifo_WriteFD, (char*)&key_to_write,sizeof(key_to_write)) != sizeof(key_to_write))
    {
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            VWSS_LOG_ERROR(("Error writing to fifo fd "));
    }

    VWSS_LOG_INFO(("VWSS_FifoWrite -- Exit  STATUS[0x%x]", status));
    return status;
}

SYSTEM_STATUS VWSS_Ref_Devices_ProcessFtiSetup(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    if (TRUE == ENGAPIStorageIsSetupDone())
    {
        VWSS_LOG_ERROR(("FTI is laready done.."));
    }
    else if (OK != ENGAPIStorageSetupDone(TRUE))
    {
        VWSS_LOG_ERROR(("Failed for ENGAPIStorageSetupDone"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else
    {
#ifdef FEATURE_OPEN_APP_SUPPORT
        /*For JEPG, this API is called by EPG*/
        /*Update the delivery type at FDCA in FTI*/
        UpdateFrontEndDeliveryTypeInFDCA();
#endif
        TRANSPORTSTREAM_Init();
        status = VWSS_API_STATUS_OK;
    }
    VWSS_LOG_FN_EXIT(status);

    return status;
}

SYSTEM_STATUS VWSS_Ref_Devices_UpdateFtiSetupDone(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    if (!ctx)
    {
        VWSS_LOG_ERROR(("Invalid Parameter"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    /*Update FTI setup done in NVRAM*/
    if(ctx->payload_params.settings_params.fti_setup_done!= ENGAPIStorageIsSetupDone())
    {
        if (OK != ENGAPIStorageSetupDone(ctx->payload_params.settings_params.fti_setup_done))
        {
            VWSS_LOG_ERROR(("Failed for ENGAPIStorageSetupDone"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        else
        {
#ifdef FEATURE_OPEN_APP_SUPPORT
            /*Update the delivery type at FDCA in FTI*/
            UpdateFrontEndDeliveryTypeInFDCA();
#endif
            status = VWSS_API_STATUS_OK;
        }
    }

Exit:
    VWSS_LOG_FN_EXIT(status);

    return status;
}

SYSTEM_STATUS VWSS_Ref_Devices_ProcessLocalPvrSettingsPutRequest(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE is_local_pvr_enabled = FALSE;

    VWSS_LOG_FN_ENTRY();

    if (!ctx)
    {
        VWSS_LOG_ERROR(("Invalid Parameter"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    if (OK != STORAGE_API_GetLocalPVRInfo(&is_local_pvr_enabled))
    {
        VWSS_LOG_ERROR(("Failed for STORAGE_API_GetLocalPVRInfo"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else if(ctx->payload_params.settings_params.is_local_pvr_enabled != is_local_pvr_enabled)
    {
        if (OK != STORAGE_API_PutLocalPVRInfo(ctx->payload_params.settings_params.is_local_pvr_enabled))
        {
            VWSS_LOG_ERROR(("Failed for STORAGE_API_PutLocalPVRInfo"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        else
        {
            /* Reboot the STB after changing preferred booking target */
            ENGAPISystemResetSTB();
        }
    }

Exit:
    VWSS_LOG_FN_EXIT(status);

    return status;
}

SYSTEM_STATUS VWSS_SP_Ref_Devices_ProcessDCSSLnbReprogramming(SP_REF_DEVICES_CONTEXT *ctx)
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
        switch (ctx->payload_params.settings_params.dcss_lnb_reprogram_action)
        {
#ifdef FEATURE_DCSS_REPROGRAMMING
        case REF_DEVICES_LNB_SETTINGS_DCSS_REPROGRAM_ACTION_START:
            if (OK != ENGAPIDCSSStartReProgramming())
            {
                VWSS_LOG_ERROR(("Failed for ENGAPIDCSSStartReProgramming"));
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            }
            break;

        case REF_DEVICES_LNB_SETTINGS_DCSS_REPROGRAM_ACTION_STOP:
            if (OK != ENGAPIDCSSStopReProgramming())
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

#ifdef FEATURE_HMC_NWMGR_SUPPORTED
SYSTEM_STATUS VWSS_Ref_Devices_ProcessDHCPServerRequest(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    VWSS_LOG_FN_ENTRY();
    if (!ctx)
    {
        VWSS_LOG_ERROR(("Invalid Parameter"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }
    else
    {
       if(OK != ENGAPIHmcNwmgrChangeState(ctx->payload_params.settings_params.dhcp_server_configure))
        {
          status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
          VWSS_LOG_ERROR(("API_HMC_NWMGR_ChangeState  failed..status[0x%x]",status));
        }
    }
Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}
#endif /*FEATURE_HMC_NWMGR_SUPPORTED*/

SYSTEM_STATUS VWSS_Ref_Devices_ProcessFPDisplay(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    BOOLEAN is_tdt_loaded = FALSE;
#ifdef FP_LED_BREATH_SUPPORT
    int str_operation_ret_status = EOK;
#endif

    VWSS_LOG_FN_ENTRY();

    if (!ctx)
    {
        VWSS_LOG_ERROR(("Invalid Parameter"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    if (ctx->payload_params.settings_params.frontpanel_params.alignment)
    {
        if (OK != ENGAPIFrontPanel_SetAlignment(ctx->payload_params.settings_params.frontpanel_params.fp_type,
                                                ctx->payload_params.settings_params.frontpanel_params.alignment))
        {
            VWSS_LOG_ERROR(("Failed for ENGAPIFrontPanel_SetAlignment"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
    }

    if (status == VWSS_API_STATUS_OK)
    {
        switch (ctx->payload_params.settings_params.frontpanel_params.fp_display_type)
        {
        case FP_STATE_ALPHANUMERIC:
            if (OK != ENGAPIFrontPanel_DisplayAlphaNumericString(ctx->payload_params.settings_params.frontpanel_params.fp_type,
                                                                 ctx->payload_params.settings_params.frontpanel_params.fp_display_char,
                                                                 strlen(ctx->payload_params.settings_params.frontpanel_params.fp_display_char)))
            {
                VWSS_LOG_ERROR(("Failed for ENGAPIFrontPanel_DisplayAlphaNumericString"));
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            }
            break;

        case FP_STATE_CURRENT_TIME:
            if (OK != ENGAPIDvbSimGetSITableLoadStatus(TDT_TABLE_ID, &is_tdt_loaded))
            {
                VWSS_LOG_ERROR(("Failed for ENGAPIDvbSimGetSITableLoadStatus"));
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            }
            else if (!is_tdt_loaded)
            {
                VWSS_LOG_ERROR(("Failed for ENGAPIFrontPanel_DisplayCurrentTime"));
                status = VWSS_API_STATUS_SYSTEM_TIME_NOT_AVAILABLE;
            }
            else if (OK != ENGAPIFrontPanel_DisplayCurrentTime(ctx->payload_params.settings_params.frontpanel_params.fp_type,
                                                          ctx->payload_params.settings_params.frontpanel_params.fp_display_timeFormat))
            {
                VWSS_LOG_ERROR(("Failed for ENGAPIFrontPanel_DisplayCurrentTime"));
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            }
            break;

        case FP_STATE_BLANK:
#ifdef FP_LED_BREATH_SUPPORT
            if ((ERR_IS_OK(strcmp_s((const char *)ctx->payload_params.settings_params.frontpanel_params.fp_type_value,
                            VWS_TEMP_STRING_LENGTH_16B, (const char *)VWSS_SP_REF_DEVICES_FP_DISPLAY_TYPE_LED_STR,
                            &str_operation_ret_status)) && (!str_operation_ret_status))
                            && (OK != APISetFrontPanelBreathIndicator(INDICATOR_POWERUP, FALSE)))
            {
                VWSS_LOG_ERROR(("Failed for APISetFrontPanelBreathIndicator"));
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            }
            else
#endif
            if (OK != ENGAPIFrontPanel_DisplayBlank(ctx->payload_params.settings_params.frontpanel_params.fp_type))
            {
                VWSS_LOG_ERROR(("Failed for ENGAPIFrontPanel_DisplayBlank"));
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            }
            break;
#ifdef ENABLE_FP_LED_MULTIBLINK
        case FP_STATE_BLINK:
            if (OK != APISetMultiBlinkFPIndicator(INDICATOR_COMMAND,
                ctx->payload_params.settings_params.frontpanel_params.blink_count))
            {
               VWSS_LOG_ERROR(("Failed for APISetMultiBlinkFPIndicator"));
               status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            }
            break;
#endif /*ENABLE_FP_LED_MULTIBLINK*/
#ifdef FP_LED_BREATH_SUPPORT
        case FP_STATE_PULSE:
            if (OK != APISetFrontPanelBreathIndicator(INDICATOR_POWERUP, TRUE))
            {
              VWSS_LOG_ERROR(("Failed for APISetFrontPanelBreathIndicator"));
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
#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
SYSTEM_STATUS VWSS_Ref_Devices_ProcessWifiPutRequest(
        SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if (!ctx)
    {
        VWSS_LOG_ERROR(("Invalid Parameter"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    switch (ctx->ref_devices_req_type)
    {
    case REF_DEVICES_REQ_TYPE_SETTINGS_WIFI_OPERATING_STATUS:
        status = ConfigureWifiInterface(ctx);
        break;

    case REF_DEVICES_REQ_TYPE_SETTINGS_NETWORK_WIFI_ACCESS_POINTS:
        status = StartWifiScan(ctx);
        break;

    case REF_DEVICES_REQ_TYPE_SETTINGS_WIFI_CONNECT:
        status = ConnectToWifiAccessPoint(ctx);
        break;

#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
    case REF_DEVICES_REQ_TYPE_SETTINGS_NETWORK_WIFI_ACCESS_POINT:
        status = StoreWifiAPSettings(ctx);
        break;
#endif

    case REF_DEVICES_REQ_TYPE_SETTINGS_ROAMING_STATUS:
            status = HandleMeshRoamingStatus(ctx);
            break;

    default:
        status = VWSS_API_STATUS_INVALID_PARAMETER;
        break;
    }

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_Ref_Devices_ProcessWifiDeleteRequest(
        SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if (!ctx)
    {
        VWSS_LOG_ERROR(("Invalid Parameter"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    switch (ctx->ref_devices_req_type)
    {
    case REF_DEVICES_REQ_TYPE_SETTINGS_WIFI_SCANNING:
        status = AbortWifiScan();
        break;

    case REF_DEVICES_REQ_TYPE_SETTINGS_WIFI_CONNECT:
        status = ResetWifiPersistentAccesspoint(
             ctx->payload_params.settings_params.wifi_connection_info.wifi_ap.mac_address);
        break;

    case REF_DEVICES_REQ_TYPE_SETTINGS_WIFI_WPS_REGISTRATION:
        status = CancelWPSRegistration();
        break;

    default:
        status = VWSS_API_STATUS_INVALID_PARAMETER;
        break;
    }

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}

void VWSS_Ref_Devices_WifiStatusHandler(_in_ ULONG device_handle, _in_ ULONG event_type,
    _in_ ULONG event_status, _in_ WIFI_AP wifi_ap)
{
    WIFI_AP_CREDENTIALS wps_ap_credentials ={{{0}}};
    WIFI_CONNECTION_INFO wifi_connection_info = {{{0}}};
    ULONG ret_val = 0;
    ULONG connection_timeout = 0;

    VWSS_LOG_FN_ENTRY();

    VWSS_LOG_INFO(("NotifyWifiStatus: Input event_type [%d]  event_status [%d] device handle =%d",
              event_type, event_status, device_handle));
    ret_val = ENGAPIWifiGetTimeOutValues(WIFI_TIMEOUT_AP_CONNECTION);
    if (ret_val == 0)
    {
        connection_timeout = WIFI_CONNECTION_TIMEOUT_VALUE;
    }
    else
    {
        connection_timeout = ret_val;
    }

    switch (event_type)
    {
        case WIFI_EV_WPS_REGISTRATION:
            if (WIFI_EVENT_DESC_WPS_REGISTRATION_SUCCESS != event_status)
            {
                VWSS_LOG_ERROR(("WPS Registration Failed"));
            }
            else if (OK != ENGAPIWifiGetWpsAPCredentials(device_handle, &wps_ap_credentials))
            {
                VWSS_LOG_ERROR(("ENGAPIWifiGetWpsAPCredentials failed"));
            }
            else if (WIFI_POWER_MODE_ON != ENGAPIWifiGetPowerMode())
            {
                VWSS_LOG_ERROR(("ENGAPIWifiGetWpsAPCredentials failed"));
            }
            else
            {
                if (ERR_IS_NOTOK(memcpy_s(
                    (void *)&wifi_connection_info,
                    sizeof(WIFI_CONNECTION_INFO), (void *)&wps_ap_credentials,
                    sizeof(WIFI_AP_CREDENTIALS))))
                {
                    VWSS_LOG_ERROR(("memcpy_s failed"));
                }
                else
                {
                    wifi_connection_info.time_out_value = connection_timeout;
                    if (OK != ENGAPIWifiConnectToAccessPoint(
                        device_handle, &wifi_connection_info, f_wifi_connection_type))
                    {
                        VWSS_LOG_ERROR(("ENGAPIWifiConnectToAccessPoint failed"));
                    }
                }
            }
            f_wifi_connection_type = WIFI_CONNECTION_TYPE_INVALID;
            break;

        default:
            VWSS_LOG_INFO(("Not Handled Event Type"));
            break;
    }

    VWSS_LOG_FN_EXIT(VWSS_API_STATUS_OK);
}
#endif /*FEATURE_WIFI_USB_CLIENT_SUPPORT */

#ifdef FEATURE_WIFI_AP_SUPPORT
SYSTEM_STATUS VWSS_Ref_Devices_ProcessWifiGWAccessPointPutRequest(
        SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if (!ctx)
    {
        VWSS_LOG_ERROR(("Invalid Parameter"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    switch (ctx->ref_devices_req_type)
    {
    case REF_DEVICES_REQ_TYPE_SETTINGS_WIFI_GWACCESSPOINT_CONFIGURE:
        status = ConfigureWifiGWAccessPointParams(ctx);
        break;

    case REF_DEVICES_REQ_TYPE_SETTINGS_WIFI_GWACCESSPOINT_OPERATING_STATUS:
        status = ConfigureWifiGWAccessPointOperatingStatus(ctx);
        break;

    default:
        status = VWSS_API_STATUS_INVALID_PARAMETER;
        break;
    }

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}

#endif

#ifdef FEATURE_BMAIL

SYSTEM_STATUS VWSS_Ref_Devices_ProcessBmailPutRequest(
        SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    BMAIL bmail = {0};

    VWSS_LOG_FN_ENTRY();

    if (!ctx)
    {
        VWSS_LOG_ERROR(("Invalid Parameter"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    bmail.bmail_id = ctx->payload_params.bmail_params.bmail_id;
    if (OK != ENGAPIBmailGetBmail(&bmail))
    {
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else if(!bmail.is_read)
    {
        if (OK != ENGAPIBmailMarkBmailAsRead(ctx->payload_params.bmail_params.bmail_id,TRUE))
        {
            VWSS_LOG_ERROR(("ENGAPIBmailMarkBmailAsRead  failed !!"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
    }
    else
    {
        status = VWSS_API_STATUS_FORBIDDEN;
    }

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}
#endif
#ifdef FEATURE_BLUETOOTH
SYSTEM_STATUS VWSS_Ref_Devices_ProcessBluetoothPutRequest(
        SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();
    if (!ctx)
    {
        VWSS_LOG_ERROR(("Invalid Parameter"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    switch (ctx->ref_devices_req_type)
    {
    case REF_DEVICES_REQ_TYPE_SETTINGS_BLUETOOTH_OPERATING_STATUS:
        status = ConfigurebluetoothInterface(ctx);
        break;
    case REF_DEVICES_REQ_TYPE_SETTINGS_BLUETOOTH_SCANNING:
        status = ManageBluetoothScan(ctx);
        break;
    case REF_DEVICES_REQ_TYPE_SETTINGS_BLUETOOTH_CONNECT:
        status = ManageBluetoothRemoteDevice(ctx);
        break;
    case REF_DEVICES_REQ_TYPE_SETTINGS_BLUETOOTH_PAIR:
        status = ManageBluetoothPairDevice(ctx);
        break;
    case REF_DEVICES_REQ_TYPE_SETTINGS_NETWORK_BLUETOOTH:
        status = ConfigureBluetoothSettings(ctx);
        break;
    default:
        status = VWSS_API_STATUS_INVALID_PARAMETER;
        break;
    }

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}

#endif /*FEATURE_BLUETOOTH */

SYSTEM_STATUS VWSS_SP_Ref_Devices_GetBroadcastNetworksAndTSCount(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    NETWORK_INFO network_info[SAFE_ARRAY_SIZE(EPGE_NV_MAX_NETWORK_INFO)] = {0};
    USHORT num_of_network_info = 0U;
    USHORT network_indx = 0U;
    USHORT total_num_of_ts = 0U;

    VWSS_LOG_FN_ENTRY();

    if (!ctx)
    {
        VWSS_LOG_ERROR(("Invalid Parameter"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else
    {
        if (OK != ENGAPIStorageGetTotalNetworkInfo(&num_of_network_info, NETWORK_TYPE_SATELLITE))
        {
            VWSS_LOG_ERROR(("ENGAPIStorageGetTotalNetworkInfo Failed!!!"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        else if (num_of_network_info > EPGE_NV_MAX_NETWORK_INFO)
        {
           VWSS_LOG_ERROR(("ENGAPIStorageGetTotalNetworkInfo num_of_network_info > EPGE_NV_MAX_NETWORK_INFO,\
                wherein num_of_network_info = %d and EPGE_NV_MAX_NETWORK_INFO = %d!!!",
                num_of_network_info  , EPGE_NV_MAX_NETWORK_INFO ));
           status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        else
        {
            for (network_indx = 0; network_indx < num_of_network_info; network_indx++)
            {
                if (OK == ENGAPIStorageGetNetworkInfo(network_indx,&network_info[network_indx]))
                {
                    total_num_of_ts += network_info[network_indx].network.satellite_network_info.network_config.num_network_ts;
                }
                else
                {
                    VWSS_LOG_ERROR(("ENGAPIStorageGetNetworkInfo Failed for network index: [%d]!!!", network_indx));
                    status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                    break;
                }
            }
        }

        if (VWSS_API_STATUS_OK == status)
        {
            if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(&ctx->json_resp,
                JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_COUNT, num_of_network_info)))
            {
                VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for totalNetworkCount failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(&ctx->json_resp,
                JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_TS_COUNT, total_num_of_ts)))
            {
                VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for totalTSCount failed.."));
            }
            else
            {
                VWSS_LOG_INFO(("Get totalNetworkCount and totalTSCount completed successfully"));
            }
        }
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_SP_Ref_Devices_ProcessBroadcastNetworkScan(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    NETWORK_SEARCH_PARAM nw_search_param ={0};
    UBYTE indx = 0U;
    SP_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_PARAMS *scan_params = NULL;
    NETWORK_INFO network_info = {0};
    CLIENT_NETWORK_INFO nw_data = {0};

    VWSS_LOG_FN_ENTRY();

    if (!ctx)
    {
        VWSS_LOG_ERROR(("Invalid Parameter"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else
    {
        scan_params = &ctx->payload_params.settings_params.broadcast_network_scan_params;
        switch (scan_params->scan_action)
        {
            case REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_ACTION_START:
                if (TRUE == scan_params->is_multiple_satellite_scan)
                {
                    status = ProcessMultiBroadcastNetworkScan(ctx);
                }
                else
                {
                    nw_search_param.search_type     = (scan_params->search_type == REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_SEARCH_TYPE_OTHER) ? NETWORK_SEARCH_TYPE_OTHER : NETWORK_SEARCH_TYPE_HOME;
                    nw_search_param.scan_type       = (scan_params->scan_type == REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_TYPE_SINGLE) ? NETWORK_SEARCH_SCAN_TYPE_SINGLE : NETWORK_SEARCH_SCAN_TYPE_AUTO;
                    nw_search_param.search_source   = (scan_params->scan_source == REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_SOURCE_APP) ? NETWORK_SEARCH_SOURCE_APP : NETWORK_SEARCH_SOURCE_NIT;
                    nw_search_param.isSignalMonitorReq = scan_params->is_signal_monitor_required;
                    nw_search_param.is_primary = TRUE;

                    if(scan_params->scan_mode == REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_MODE_ALL)
                    {
                        nw_search_param.scan_mode = NETWORK_SEARCH_SCAN_MODE_ALL;
                    }
                    else if(scan_params->scan_mode == REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_MODE_CAS)
                    {
                        nw_search_param.scan_mode = NETWORK_SEARCH_SCAN_MODE_CAS;
                    }
                    else
                    {
                        nw_search_param.scan_mode = NETWORK_SEARCH_SCAN_MODE_FTA;
                    }

                    for(indx = 0; indx < TS_SOURCE_MAX; indx++)
                    {
                        nw_search_param.ts_sources[indx] = TS_SOURCE_INVALID;
                    }

                    if(OK == CLIENT_GetClientNetworkInfoByNetworkID(scan_params->network_id,&nw_data))
                    {
                        if(nw_search_param.search_source == NETWORK_SEARCH_SOURCE_NIT)
                        {
                            nw_search_param.ts_sources[0] = TS_SOURCE_NIT;
                        }
                        else if(nw_search_param.search_source == NETWORK_SEARCH_SOURCE_APP)
                        {
                            nw_search_param.delivery_descriptor_list    = &ctx->payload_params.settings_params.transport_stream.ts_delivery_descriptor;
                            nw_search_param.ts_sources[0]               = TS_SOURCE_APPLICATION;

                            nw_search_param.start_ts_index = 0U;

                        if(nw_search_param.scan_type == NETWORK_SEARCH_SCAN_TYPE_AUTO)
                        {
                            nw_search_param.delivery_desc_num = nw_data.num_transponder;
                            network_info.network.satellite_network_info.network_config.num_network_ts = nw_data.num_transponder;
                        }
                        else
                        {
                            nw_search_param.delivery_desc_num = 1U;
                            nw_search_param.start_ts_index = nw_data.num_transponder-1;
                            VWSS_LOG_INFO(("start_ts_index[%d]", nw_search_param.start_ts_index));
                        }
                    }
                }
                else
                {
                    VWSS_LOG_ERROR(("CLIENT_GetClientNetworkInfoByNetworkID() FAILED."));
                    status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                }

                    if((nw_search_param.scan_type == NETWORK_SEARCH_SCAN_TYPE_SINGLE) &&
                        (nw_search_param.isSignalMonitorReq == FALSE))
                    {
                        nw_search_param.stop_scan_on_ts_found = TRUE;
                    }

                    if(nw_search_param.search_type == NETWORK_SEARCH_TYPE_OTHER)
                    {
                        if(ctx->payload_params.settings_params.transport_stream.ts_delivery_descriptor.tag == SATELLITE_DELIVERY_TAG)
                        {
                            network_info.network_info_type = NETWORK_TYPE_SATELLITE;
                            network_info.network.satellite_network_info.network_config.network_id = scan_params->network_id;
                            network_info.network.satellite_network_info.network_config.transport_stream.ts_delivery_descriptor = ctx->payload_params.settings_params.transport_stream.ts_delivery_descriptor;
                        }
                        else
                        {
                            VWSS_LOG_ERROR(("Only SATELLITE scan supported."));
                            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                        }
                    }

                    if(status == VWSS_API_STATUS_OK)
                    {
                        /* Start scan everytime post flushing previous scan results by setting flush as TRUE */
                        if (OK != ENGAPINetworkSearchStartScan(&nw_search_param, &network_info, TRUE, 0))
                        {
                            VWSS_LOG_ERROR(("ENGAPINetworkSearchStartScan() FAILED"));
                            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                        }
                    }
                }
                break;

            case REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_ACTION_STOP:
                if (OK != ENGAPINetworkSearchStopSearch())
                {
                    VWSS_LOG_ERROR(("ENGAPINetworkSearchStopSearch() FAILED"));
                    status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                }
                break;

            default:
                status = VWSS_API_STATUS_INVALID_PARAMETER;
                break;
        }
    }

    if(status == VWSS_API_STATUS_OK)
    {
        FormBroadcastNetworkScanLinksAndFrameJson(ctx);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}


SYSTEM_STATUS VWSS_SP_Ref_Devices_ProcessBroadcastNetworkStore(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    EPG_SERVICE_LIST service_list = {0};
    LIST_SORT_CRITERIA sort_criteria={0};
    EPG_SERVICE_INFO serv_info = {{0}};
    EPG_SERVICE_LIST_STATUS list_status;
    USHORT indx = 0U;
    USHORT service_idx = 0U;

    VWSS_LOG_FN_ENTRY();

    switch(ctx->payload_params.settings_params.broadcast_network_store_params.store_action)
    {
        case REF_DEVICES_SETTINGS_BROADCAST_NETWORK_STORE_ACTION_ADD:
        {
            service_list.service_filter[0].net_type = NETWORK_TYPE_MASK_OTHER;
            service_list.service_filter[0].other_nw_source_mask = OTHER_NETWORK_SERVICE_LIST_SOURCE_STORED;
            service_list.service_filter[0].filter_mask = DVB_SERVICE_FILTER_MASK_LIST_TYPE;
            service_list.service_filter[0].list_type = EPG_SERVICE_LIST_TYPE_AUTO;
            service_list.filter_count = 1;

            if(OK != ENGAPIServiceQueryGetEPGServiceList(&service_list,&list_status,&sort_criteria))
            {
                VWSS_LOG_ERROR(("ENGAPIServiceQueryGetEPGServiceList() FAILED"));
            }
            else
            {
                for(indx = 0U; indx < ctx->payload_params.settings_params.broadcast_network_store_params.nb_services; indx++)
                {
                    if(OK != ENGAPIServiceQueryAddService(service_list.list_id, service_list.list_size + indx, &ctx->payload_params.settings_params.broadcast_network_store_params.services[indx], ILLEGAL_CHANNEL_NUMBER))
                    {
                        VWSS_LOG_ERROR(("ENGAPIServiceQueryAddService() FAILED"));
                    }
                }

                if(OK != ENGAPIServiceQueryCommitEPGServiceList(EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_STORED,0))
                {
                    VWSS_LOG_ERROR(("ENGAPIServiceQueryCommitEPGServiceList() FAILED"));
                }
                else if(OK != ENGAPIServiceQueryDestroyEPGServiceList(service_list.list_id))
                {
                    VWSS_LOG_ERROR(("ENGAPIServiceQueryDestroyEPGServiceList() FAILED"));
                }
                else
                {
                    status = VWSS_API_STATUS_OK;
                }
            }
        }
        break;

        case REF_DEVICES_SETTINGS_BROADCAST_NETWORK_STORE_ACTION_ADD_ALL:
        {
            service_list.service_filter[0].net_type = NETWORK_TYPE_MASK_OTHER;
            service_list.service_filter[0].other_nw_source_mask = OTHER_NETWORK_SERVICE_LIST_SOURCE_STORED;
            service_list.service_filter[0].filter_mask = DVB_SERVICE_FILTER_MASK_LIST_TYPE;
            service_list.service_filter[0].list_type = EPG_SERVICE_LIST_TYPE_AUTO;
            service_list.filter_count = 1;

            if(OK != ENGAPIServiceQueryGetEPGServiceList(&service_list,&list_status,&sort_criteria))
            {
                VWSS_LOG_ERROR(("ENGAPIServiceQueryGetEPGServiceList() FAILED"));
            }
            else if(OK != ENGAPIServiceQueryAddAllService(service_list.list_id))
            {
                VWSS_LOG_ERROR(("ENGAPIServiceQueryAddAllService() FAILED"));
            }
            else if(OK != ENGAPIServiceQueryCommitEPGServiceList(EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_STORED,0))
            {
                VWSS_LOG_ERROR(("ENGAPIServiceQueryCommitEPGServiceList() FAILED"));
            }
            else if(OK != ENGAPIServiceQueryDestroyEPGServiceList(service_list.list_id))
            {
                VWSS_LOG_ERROR(("ENGAPIServiceQueryDestroyEPGServiceList() FAILED"));
            }
            else
            {
                status = VWSS_API_STATUS_OK;
            }
        }
        break;

        case REF_DEVICES_SETTINGS_BROADCAST_NETWORK_STORE_ACTION_DELETE:
        {
            service_list.service_filter[0].net_type = NETWORK_TYPE_MASK_OTHER;
            service_list.service_filter[0].other_nw_source_mask = OTHER_NETWORK_SERVICE_LIST_SOURCE_STORED;
            service_list.service_filter[0].filter_mask = DVB_SERVICE_FILTER_MASK_LIST_TYPE;
            service_list.service_filter[0].list_type = EPG_SERVICE_LIST_TYPE_AUTO;
            service_list.filter_count = 1;

            if(OK != ENGAPIServiceQueryGetEPGServiceList(&service_list,&list_status,&sort_criteria))
            {
                VWSS_LOG_ERROR(("ENGAPIServiceQueryGetEPGServiceList() FAILED"));
            }
            else
            {
                for(indx = 0U; indx < ctx->payload_params.settings_params.broadcast_network_store_params.nb_services; indx++)
                {
                    if(TRUE == ENGAPIServiceQueryFindService(ctx->payload_params.settings_params.broadcast_network_store_params.services[indx], service_list.list_id, &service_idx))
                    {
                        VWSS_LOG_INFO(("ENGAPIServiceQueryFindService returns service_idx: %d for the indx: %d", service_idx, indx));
                        if(OK != ENGAPIServiceQueryRemoveServiceAtIndex(service_list.list_id, service_idx, &serv_info))
                        {
                            VWSS_LOG_ERROR(("ENGAPIServiceQueryRemoveServiceAtIndex() FAILED"));
                        }
                    }
                    else
                    {
                        VWSS_LOG_ERROR(("idx[%d] => Service [%d.%d.%d] NOT Found in the list", indx,
                            ctx->payload_params.settings_params.broadcast_network_store_params.services[indx].loc.srv_ref.original_network_id,
                            ctx->payload_params.settings_params.broadcast_network_store_params.services[indx].loc.srv_ref.transport_stream_id,
                            ctx->payload_params.settings_params.broadcast_network_store_params.services[indx].loc.srv_ref.service_id));
                    }
                }

                if(OK != ENGAPIServiceQueryCommitEPGServiceList(EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_STORED,0))
                {
                    VWSS_LOG_ERROR(("ENGAPIServiceQueryCommitEPGServiceList() FAILED"));
                }
                else if(OK != ENGAPIServiceQueryDestroyEPGServiceList(service_list.list_id))
                {
                    VWSS_LOG_ERROR(("ENGAPIServiceQueryDestroyEPGServiceList() FAILED"));
                }
                else
                {
                    status = VWSS_API_STATUS_OK;
                }
            }
        }
        break;

        case REF_DEVICES_SETTINGS_BROADCAST_NETWORK_STORE_ACTION_DELETE_ALL:
        {
            service_list.service_filter[0].net_type = NETWORK_TYPE_MASK_OTHER;
            service_list.service_filter[0].other_nw_source_mask = OTHER_NETWORK_SERVICE_LIST_SOURCE_STORED;
            service_list.service_filter[0].filter_mask = DVB_SERVICE_FILTER_MASK_LIST_TYPE;
            service_list.service_filter[0].list_type = EPG_SERVICE_LIST_TYPE_AUTO;
            service_list.filter_count = 1;

            if(OK != ENGAPIServiceQueryGetEPGServiceList(&service_list,&list_status,&sort_criteria))
            {
                VWSS_LOG_ERROR(("ENGAPIServiceQueryGetEPGServiceList() FAILED"));
            }
            else if(OK != ENGAPIServiceQueryRemoveAllService(service_list.list_id))
            {
                VWSS_LOG_ERROR(("ENGAPIServiceQueryRemoveAllService() FAILED"));
            }
            else if(OK != ENGAPIServiceQueryCommitEPGServiceList(EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_STORED,0))
            {
                VWSS_LOG_ERROR(("ENGAPIServiceQueryCommitEPGServiceList() FAILED"));
            }
            else if(OK != ENGAPIServiceQueryDestroyEPGServiceList(service_list.list_id))
            {
                VWSS_LOG_ERROR(("ENGAPIServiceQueryDestroyEPGServiceList() FAILED"));
            }
            else
            {
                status = VWSS_API_STATUS_OK;
            }
        }
        break;

        default:
            VWSS_LOG_ERROR(("Invalid action [%d]", ctx->payload_params.settings_params.broadcast_network_store_params.store_action));
            break;
    }

    if(ctx->payload_params.settings_params.broadcast_network_store_params.services != NULL)
    {
        VWS_free(ctx->payload_params.settings_params.broadcast_network_store_params.services);
        ctx->payload_params.settings_params.broadcast_network_store_params.services = NULL;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_SP_Ref_Devices_ProcessOttAppProvsionStart(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
    if (!ctx)
    {
        VWSS_LOG_ERROR(("Invalid Parameter"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else
    {
        VWSS_LOG_INFO(("VWSS_SP_Ref_Devices_ProcessOttAppProvsionStart app_name[%s]", ctx->payload_params.settings_params.prov_app_info.app_name));

        if(OK != ENGAPIPREINTOTTAPPStartProvision(ctx->payload_params.settings_params.prov_app_info.app_name))
        {
            VWSS_LOG_ERROR(("VWSS_SP_Ref_Devices_ProcessOttAppProvsionStart Failed "));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        else
        {
            if(ctx->payload_params.settings_params.prov_app_info.app_name[0] != '\0')
            {
                ctx->payload_params.settings_params.prov_app_info.app_name[0] = '\0';
            }
            status = VWSS_API_STATUS_OK;
        }
    }
#else
    VWSS_LOG_ERROR(("FEATURE_PRE_INTEGRATED_OTT_APPS is disabled"));
    status = VWSS_API_STATUS_FORBIDDEN_NOT_SUPPORTED;
#endif

    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_Ref_Devices_GetCaPersonalBitsInfo(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS   eng_status      = ERROR;
    SYSTEM_STATUS   status          = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    if(!(json_resp && json_resp->buffer))
    {
        VWSS_LOG_ERROR((" VWSS_Ref_Devices_GetCaPersonalBitsInfo failed : Invalid Params "));
    }
    else
    {
        status = GetCaPersonalBitsInfo(json_resp, &eng_status);
        VWSS_LOG_INFO((" GetCaPersonalBitsInfo returned status[0x%x] eng_status[0x%x]",
                        status, eng_status));
        if(!SYSTEM_STATUS_IS_OK(status) || !SYSTEM_STATUS_IS_OK(eng_status))
        {
            status = VWSS_API_STATUS_ERROR;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_Ref_Devices_ProcessFrontendConfiguration(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    STATUS eng_status = ERROR;
    FRONTEND_CONFIGURATION frontend_config = {0};
    FRONTEND_CONFIG_STATUS error_status = 0;

    VWSS_LOG_FN_ENTRY();

    if (!ctx)
    {
        VWSS_LOG_ERROR(("Invalid Parameter"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else
    {
        VWSS_LOG_INFO(("VWSS_Ref_Devices_ProcessFrontendConfiguration frontend_type[%s]",
            ctx->query_params.frontend_type_params.frontend_type_string));

        if (SYSTEM_STATUS_IS_OK(status = MapJsonValueToFrontendType(
                ctx->query_params.frontend_type_params.frontend_type_string, &frontend_config.tuner_info.frontend_type)))
        {
            frontend_config.num_active_tuners =
                ctx->payload_params.settings_params.frontend_configuration.num_active_tuners;
            frontend_config.num_recordings =
                ctx->payload_params.settings_params.frontend_configuration.num_recordings;
            frontend_config.is_live_tuner_reserved =
                ctx->payload_params.settings_params.frontend_configuration.is_live_tuner_reserved;

            eng_status = ENGAPISystemSetFrontEndConfiguration(&frontend_config, &error_status);
            if(OK == eng_status)
            {
                VWSS_LOG_INFO(("Frontend configuration is set successfully"));
                status = VWSS_API_STATUS_OK;
            }
            else
            {
                VWSS_LOG_ERROR((" FAILED IN ENGAPISystemSetFrontEndConfiguration status = %d", status));
                switch (error_status)
                {
                    case STATUS_EXCEEDS_ACTIVE_TUNER_AVAILABILITY:
                        status = VWSS_API_STATUS_EXCEEDS_ACTIVE_TUNER_AVAILABILITY;
                        break;
                    case STATUS_EXCEEDS_MAXIMUM_RECORDINGS_SUPPORT:
                        status = VWSS_API_STATUS_EXCEEDS_MAXIMUM_RECORDINGS_SUPPORT;
                        break;
                    case STATUS_FRONTEND_CONFIG_FAILED:
                        status = VWSS_API_STATUS_FRONTEND_CONFIG_FAILED;
                        break;
                    default:
                        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                        break;
                }
            }
        }
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_Ref_Devices_ProcessSatcrConfiguration(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    if (!ctx)
    {
        VWSS_LOG_ERROR(("Invalid Parameter"));
    }
    else if(OK == ENGAPIStorageSetSatCrUBConfigSet(ctx->payload_params.settings_params.satcr_configuration.userband_group_id))
    {
        status = VWSS_API_STATUS_OK;
    }
    else
    {
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        VWSS_LOG_ERROR(("ENGAPIStorageSetSatCrUBConfigSet: FAILED"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_Ref_Devices_ProcessLNBMode(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    if (!ctx)
    {
        VWSS_LOG_ERROR(("Invalid Parameter"));
    }
    else if(OK == ENGAPIStorageSetLNBMode(ctx->payload_params.settings_params.lnb_mode))
    {
        VWSS_LOG_INFO(("LNB Mode set to %d successfully", ctx->payload_params.settings_params.lnb_mode));
        status = VWSS_API_STATUS_OK;
    }
    else
    {
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        VWSS_LOG_ERROR(("ENGAPIStorageSetLNBMode: FAILED"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/*************************Static Functions Definitions **************************/

static void FormBroadcastNetworkScanLinksAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx)
{
    UBYTE scan_id[VWS_TEMP_STRING_LENGTH_8B] = {0};
    UBYTE *scan_uri = ctx->request_params->path;
    SP_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_ACTION action = ctx->payload_params.settings_params.broadcast_network_scan_params.scan_action;

    if (!SYSTEM_STATUS_IS_OK(VWS_JSON_StartObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObjectfailed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(VWS_Format_String_Property_To_JSON(&ctx->json_resp,
            JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_ID, (const char *)scan_id)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed for id"));
    }
    /* scanStatus is hardcoded to scanning as of now.*/
    else if(!SYSTEM_STATUS_IS_OK(VWS_Format_String_Property_To_JSON(&ctx->json_resp,
            JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_STATUS,
            (action == REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_ACTION_START)?JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_STATUS_SCANNING : JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_STATUS_SCAN_FINISHED)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed for networkScanStatus"));
    }
    else if (!SYSTEM_STATUS_IS_OK(VWS_JSON_AddItem(&ctx->json_resp, JSON_FIELD_LINKS)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for links failed."));
    }
    else if (!SYSTEM_STATUS_IS_OK(VWS_JSON_StartObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject for links failed."));
    }
    else if (!SYSTEM_STATUS_IS_OK(VWS_Format_Link_To_JSON(&ctx->json_resp, JSON_FIELD_LINK_SELF,
                (const char *)scan_uri, HTTP_REQ_PUT, FALSE)))
    {
        VWSS_LOG_ERROR(("VWS_Format_Link_To_JSON for self failed."));
    }
    else if (!SYSTEM_STATUS_IS_OK(VWS_Format_Link_To_JSON(&ctx->json_resp, JSON_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_STOP_SCAN,
                (const char *)scan_uri, HTTP_REQ_PUT, FALSE)))
    {
        VWSS_LOG_ERROR(("VWS_Format_Link_To_JSON for stopScan failed."));
    }
    else if (!SYSTEM_STATUS_IS_OK(VWS_JSON_EndObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject for links failed."));
    }
    else if (!SYSTEM_STATUS_IS_OK(VWS_JSON_EndObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject failed."));
    }
    else
    {
        /*Empty block*/
    }
}

static SYSTEM_STATUS ProcessRefDevicesGetRequest(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = ProcessDevicesReqAndFrameJSONResp(ctx)))
    {
        VWSS_LOG_ERROR(("ProcessDevicesReqAndFrameJSONResp failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject failed.."));
    }
    else
    {
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ProcessRefDevicesPostRequest(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_METHOD_NOT_ALLOWED;

    VWSS_LOG_FN_ENTRY();

    if (ctx->ref_devices_req_type == REF_DEVICES_REQ_TYPE_PLAY_SESSIONS)
    {
#ifdef ENABLE_MEDIA_GATEWAY
        if (!SYSTEM_STATUS_IS_OK(status = VWSS_SP_Ref_Play_Session_ProcessPlaySessionsPostRequest(ctx)))
        {
            VWSS_LOG_ERROR(("VWSS_SP_Ref_Play_Session_ProcessPlaySessionsPostRequest failed.."));
        }
#endif /* ENABLE_MEDIA_GATEWAY */
    }
    else if (ctx->ref_devices_req_type == REF_DEVICES_REQ_TYPE_PLAY_SESSION_KEEPALIVE)
    {
#ifdef ENABLE_MEDIA_GATEWAY
        if (!SYSTEM_STATUS_IS_OK(status = VWSS_SP_Ref_Play_Session_ProcessSpecificPlaySessionKeepAlivePostRequest(ctx)))
        {
            VWSS_LOG_ERROR(("VWSS_SP_Ref_Play_Session_ProcessSpecificPlaySessionKeepAlivePostRequest failed.."));
        }
#endif /* ENABLE_MEDIA_GATEWAY */
    }
    else if (ctx->ref_devices_req_type == REF_DEVICES_REQ_TYPE_SETTINGS_SIGNAL_MONITOR_START)
    {
        if (!SYSTEM_STATUS_IS_OK(status = VWSS_Ref_Devices_ProcessStartSignalMonitorRequest(ctx)))
        {
            VWSS_LOG_ERROR(("VWSS_Ref_Devices_ProcessStartSignalMonitorRequest failed.."));
        }
    }
    else
    {
        VWSS_LOG_ERROR(("ProcessRefDevicesPostRequest:: VWSS_API_STATUS_METHOD_NOT_ALLOWED.."));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ProcessRefDevicesDeleteRequest(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_METHOD_NOT_ALLOWED;

    VWSS_LOG_FN_ENTRY();

    if (ctx->ref_devices_req_type == REF_DEVICES_REQ_TYPE_SPECIFIC_PLAY_SESSION)
    {
#ifdef ENABLE_MEDIA_GATEWAY
        if (!SYSTEM_STATUS_IS_OK(status = VWSS_SP_Ref_Play_Session_ProcessSpecificPlaySessionDeleteRequest(ctx)))
        {
            VWSS_LOG_ERROR(("VWSS_SP_Ref_Play_Session_ProcessSpecificPlaySessionDeleteRequest failed.."));
        }
#endif /* ENABLE_MEDIA_GATEWAY */
    }
#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
    else if (ctx->ref_devices_req_type == REF_DEVICES_REQ_TYPE_SETTINGS_WIFI_SCANNING
        || ctx->ref_devices_req_type == REF_DEVICES_REQ_TYPE_SETTINGS_WIFI_CONNECT
        || ctx->ref_devices_req_type == REF_DEVICES_REQ_TYPE_SETTINGS_WIFI_WPS_REGISTRATION)
    {
        if (!SYSTEM_STATUS_IS_OK(status = VWSS_Ref_Devices_ProcessWifiDeleteRequest(ctx)))
        {
            VWSS_LOG_ERROR(("VWSS_Ref_Devices_ProcessWifiDeleteRequest failed.."));
        }
    }
#endif /*FEATURE_WIFI_USB_CLIENT_SUPPORT */
#ifdef FEATURE_BMAIL
    else if(ctx->ref_devices_req_type == REF_DEVICES_REQ_TYPE_BMAIL_DELETE)
    {
        if (!SYSTEM_STATUS_IS_OK(status = DeleteBmail(ctx)))
        {
            VWSS_LOG_ERROR(("DeleteBmail failed.."));
        }
    }
#endif
#ifdef FEATURE_BLUETOOTH
    else if (ctx->ref_devices_req_type == REF_DEVICES_REQ_TYPE_SETTINGS_BLUETOOTH_CONNECT
        || ctx->ref_devices_req_type == REF_DEVICES_REQ_TYPE_SETTINGS_BLUETOOTH_SCANNING
        ||ctx->ref_devices_req_type == REF_DEVICES_REQ_TYPE_SETTINGS_BLUETOOTH_PAIR)
    {
        if (!SYSTEM_STATUS_IS_OK(status = ProcessBluetoothDeleteRequest(ctx)))
        {
            VWSS_LOG_ERROR(("ProcessBluetoothDeleteRequest failed.."));
        }
    }
#endif
    else if (ctx->ref_devices_req_type == REF_DEVICES_REQ_TYPE_SETTINGS_SIGNAL_MONITOR_STOP)
    {
        if (!SYSTEM_STATUS_IS_OK(status = VWSS_Ref_Devices_ProcessStopSignalMonitorRequest(ctx)))
        {
            VWSS_LOG_ERROR(("VWSS_Ref_Devices_ProcessStopSignalMonitorRequest failed.."));
        }
    }
    else
    {
        VWSS_LOG_ERROR(("ProcessRefDevicesDeleteRequest:: VWSS_API_STATUS_METHOD_NOT_ALLOWED.."));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ProcessRefDevicesPatchRequest(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_METHOD_NOT_ALLOWED;

    VWSS_LOG_FN_ENTRY();

    if (f_ref_handle_patch_req[ctx->ref_devices_req_type].req_handler)
    {
        status = f_ref_handle_patch_req[ctx->ref_devices_req_type].req_handler(ctx);
    }
    VWSS_LOG_INFO(("ProcessRefDevicesPatchRequest  status[0x%x]",status));

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS FrameInstanceJsonObjectForNotification(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    LOCATOR locator      = {0};

    VWSS_LOG_FN_ENTRY();

    if (ctx->payload_params.ref_devices_notifcation_params.notification)
    {
        memcpy_s((void *)&locator, sizeof(LOCATOR), (void *)&(ctx->payload_params.ref_devices_notifcation_params.locator),sizeof(LOCATOR));
        status =AddInstanceObject(ctx, &locator);
    }
    else
    {
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        VWSS_LOG_ERROR(("FrameInstanceJsonObjectForNotification failed"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS AddInstanceObject(SP_REF_DEVICES_CONTEXT *ctx,LOCATOR *locator)
{
    REF_CONTENT_INSTANCE_REQ_PARAMS    ci_request_params = {0};
    SYSTEM_STATUS                      status = VWSS_API_STATUS_ERROR;
    uint32_t                           old_saved_offset = 0;
    bool                               old_firstItem = false;
    uint32_t                           old_depth = 0;
    int                                char_count = 0;
    BOOLEAN                            is_loc_type_supported = FALSE;

    VWSS_LOG_FN_ENTRY();

    ci_request_params.content_instance_identifier = locator->content_identifier;
    ci_request_params.json_resp = &ctx->json_resp;

    if (LOCATOR_TYPE_DVB_EVENT == locator->loc_type)
    {
        is_loc_type_supported = TRUE;
        char_count = snprintf((char *)locator->content_identifier,
                             EPGE_MAX_LOCATOR_URI_LENGTH,
                             "dvb://%hx.%hx.%hx;%hx",
                             locator->loc.evt_ref.original_network_id,
                             locator->loc.evt_ref.transport_stream_id,
                             locator->loc.evt_ref.service_id,
                             locator->loc.evt_ref.event_id);

        if (!char_count || char_count >= EPGE_MAX_LOCATOR_URI_LENGTH)
        {
            VWSS_LOG_ERROR(("error forming dvb url"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
    }
    else if (LOCATOR_TYPE_XTV_EVENT == locator->loc_type)
    {
        is_loc_type_supported = TRUE;
        if ( OK != CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL, CU_CONTENT_TYPE_PVR,
           &locator->loc.xtv_prog_id ,_out_ (unsigned char *)locator->content_identifier,
           EPGE_MAX_LOCATOR_URI_LENGTH))
        {
            VWSS_LOG_ERROR(("error forming pvr url"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
    }

    if (!is_loc_type_supported)
    {
        VWSS_LOG_ERROR(("currently [%lu] type locator not supported.",locator->loc_type));
        status = VWSS_API_STATUS_OK;
    }
    else
    {
        old_saved_offset = ci_request_params.json_resp->offset;
        old_firstItem = ci_request_params.json_resp->firstItem;
        old_depth = ci_request_params.json_resp->depth;
        if (!SYSTEM_STATUS_IS_OK(status =
            VWS_JSON_AddItem(ci_request_params.json_resp, JSON_REF_DEVICE_INSTANCE)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem for playoutInstance failed."));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        else
        {
            if (!SYSTEM_STATUS_IS_OK(status = DPA_JSON_REF_GetContentInstancesEx(&ci_request_params)))
            {
                /* Map the return status to service provider status.*/
                status = VWSS_UTIL_MapDpToVwsApiStatus(status);
                if (VWSS_API_STATUS_CONTENT_NOT_FOUND == status)
                {
                    /* Did not find any info in data base, setting status to OK
                    as player instance is not a mandatory response payload property */
                    status = VWSS_API_STATUS_OK;

                    if (!SYSTEM_STATUS_IS_OK(VWS_JSON_ClearJsonBufferFromOffset
                    (ci_request_params.json_resp, old_saved_offset, old_firstItem,old_depth)))
                    {
                        VWSS_LOG_ERROR(("VWS_JSON_ClearJsonBufferFromOffset for Playout failed.."));
                        status = VWSS_API_STATUS_ERROR;
                    }
                }
                else
                {
                    VWSS_LOG_ERROR(("DPA_JSON_REF_GetContentInstancesEx failed."));
                }
            }
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS FramePlayoutMainJSONResponse(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS       status = VWSS_API_STATUS_OK;
    LOCATOR             locator = {0};
    int                 char_count = 0;
    BOOLEAN             is_loc_type_supported = FALSE;

    VWSS_LOG_FN_ENTRY();

        /* In case of error while getting decoder locator, stream might not
           be running(for example : bootup scenario), so not returning error*/
    if (XSTATUS_OK == ENGAPIStreamStateGetCurrentDecoderLocatorEx(ctx->context_id, &locator))
    {
        if (locator.loc_type == LOCATOR_TYPE_DVB_SERVICE
        || locator.loc_type == LOCATOR_TYPE_DVB_REF_SERVICE
        ||locator.loc_type == LOCATOR_TYPE_DVB_TS_SERVICE)
        {
            is_loc_type_supported = TRUE;
            char_count = snprintf((char *)locator.content_identifier,
                                  EPGE_MAX_LOCATOR_URI_LENGTH,
                                  "dvb://%hx.%hx.%hx",
                                  locator.loc.srv_ref.original_network_id,
                                  locator.loc.srv_ref.transport_stream_id,
                                  locator.loc.srv_ref.service_id);

            if (!char_count|| char_count >= EPGE_MAX_LOCATOR_URI_LENGTH)
            {
                VWSS_LOG_ERROR(("error forming dvb url."));
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            }
        }
        else if (LOCATOR_TYPE_XTV_EVENT == locator.loc_type)
        {
            is_loc_type_supported = TRUE;
            if (OK != CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL, CU_CONTENT_TYPE_PVR,
                                       &locator.loc.xtv_prog_id ,_out_ (unsigned char *)locator.content_identifier,
                                       EPGE_MAX_LOCATOR_URI_LENGTH))
            {
                VWSS_LOG_ERROR(("error forming dvb url."));
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            }
        }

        VWSS_LOG_INFO(("locator type[0x%x], is_content_identifier_formed [%d]",
            locator.loc_type,is_loc_type_supported));

        if (SYSTEM_STATUS_IS_OK(status) && is_loc_type_supported
           && !SYSTEM_STATUS_IS_OK(status =AddInstanceToPlayOutMain(ctx, &locator)))
        {
            VWSS_LOG_ERROR(("AddInstanceToPlayOutMain failed"));
        }
    }


    VWSS_LOG_FN_EXIT(status);
    return status;
}


static SYSTEM_STATUS AddInstanceToPlayOutMain(SP_REF_DEVICES_CONTEXT *ctx,LOCATOR *locator)
{
    REF_CONTENT_INSTANCE_REQ_PARAMS    ci_request_params = {0};
    SYSTEM_STATUS                      status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    uint32_t                           offset_playout = 0,offset_content = 0;
    bool                               firstItem_playout = false,firstItem_content = false;
    uint32_t                           depth_playout = 0,depth_content = 0;
    BOOLEAN                            is_content_instance = FALSE;

    VWSS_LOG_FN_ENTRY();

    ci_request_params.content_instance_identifier = locator->content_identifier;
    ci_request_params.json_resp = &ctx->json_resp;

    VWSS_LOG_INFO(("contant_instance[%s]",locator->content_identifier));

    offset_playout = ctx->json_resp.offset;
    firstItem_playout = ctx->json_resp.firstItem;
    depth_playout = ctx->json_resp.depth;

    VWSS_LOG_INFO(("saving json state before adding playout instance, offset[%d], firstItem[%d], depth[%d]",
                offset_playout,firstItem_playout,depth_playout));

    do
    {
        if (!SYSTEM_STATUS_IS_OK(status = GetCurrentTime(&ci_request_params.start_date_time)))
        {
            VWSS_LOG_ERROR(("GetCurrentTime failed. status [0x%x]",status));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status =
                VWS_JSON_AddItem(&ctx->json_resp, JSON_REF_DEVICE_PLAYOUT_INSTANCE)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem for playoutInstance failed."));
            break;
        }

        /* Opening the player instance object */
        if (!SYSTEM_STATUS_IS_OK(status =
                VWS_JSON_StartObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject for Instance Id failed."));
            break;
        }

        offset_content = ctx->json_resp.offset;
        firstItem_content = ctx->json_resp.firstItem;
        depth_content = ctx->json_resp.depth;
        VWSS_LOG_INFO(("saving json state bfore adding content instance, offset[%d], firstItem[%d], depth[%d]",
                    offset_content,firstItem_content,depth_content));

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(
            &ctx->json_resp, REF_JSON_VALUE_CONTENTINSTANCE)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem for Instance Id failed."));
            break;
        }

        is_content_instance = TRUE;
        if (!SYSTEM_STATUS_IS_OK(status = DPA_JSON_REF_GetContentInstancesEx(&ci_request_params)))
        {
            /* Map the return status to service provider status.*/
            status = VWSS_UTIL_MapDpToVwsApiStatus(status);
            if (VWSS_API_STATUS_CONTENT_NOT_FOUND == status)
            {
                if (LOCATOR_TYPE_XTV_EVENT == locator->loc_type)
                {
                    if (!SYSTEM_STATUS_IS_OK(VWS_JSON_ClearJsonBufferFromOffset
                            (&ctx->json_resp, offset_playout,firstItem_playout,depth_playout)))
                    {
                        VWSS_LOG_ERROR(
                            ("VWS_JSON_ClearJsonBufferFromOffset for XTV event failed"));
                        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                        break;
                    }
                }
                else
                {
                    is_content_instance = FALSE;
                    if (!SYSTEM_STATUS_IS_OK(VWS_JSON_ClearJsonBufferFromOffset
                                (&ctx->json_resp, offset_content,firstItem_content,depth_content)))
                    {
                        VWSS_LOG_ERROR(
                            ("VWS_JSON_ClearJsonBufferFromOffset upto content object for live event failed."));
                        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                        break;
                    }
                    if (VWSS_API_STATUS_CONTENT_NOT_FOUND == (status = AddInstanceChannelToPlayOutMain(ctx,locator)))
                    {
                        if (!SYSTEM_STATUS_IS_OK(VWS_JSON_ClearJsonBufferFromOffset
                                    (&ctx->json_resp, offset_playout, firstItem_playout,depth_playout)))
                        {
                            VWSS_LOG_ERROR(
                                ("VWS_JSON_ClearJsonBufferFromOffset upto playout object for live event failed."));
                            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                        }
                        VWSS_LOG_ERROR(("AddInstanceChannelToPlayOutMain failed. [0x%x]",status));
                        break;
                    }
                    else if (SYSTEM_STATUS_IS_OK(status))
                    {
                        /*Closing the player instance object */
                        status = VWS_JSON_EndObject(&ctx->json_resp);
                    }
                }
            }
            else
            {
                VWSS_LOG_ERROR(("DPA_JSON_REF_GetContentInstancesEx failed."));
                break;
            }
        }
        else
        {
            /*Closing the player instance object */
            status = VWS_JSON_EndObject(&ctx->json_resp);
        }

        if (!SYSTEM_STATUS_IS_OK(status = AddIDAndLinksForPlayoutMain(ctx,
            ci_request_params.content_instance_identifier,is_content_instance)))
        {
            VWSS_LOG_ERROR(("AddIDAndLinksForPlayoutMain failed."));
            break;
        }

    }while (0);
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS AddIDAndLinksForPlayoutMain(SP_REF_DEVICES_CONTEXT *ctx,
    UBYTE *content_identifier, BOOLEAN is_content_instance)
{
    UBYTE           encoded_str[EPGE_MAX_LOCATOR_URI_LENGTH] = {0};
    SYSTEM_STATUS   status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    UBYTE           temp_str[VWS_TEMP_STRING_LENGTH_128B] = {0};

    VWSS_LOG_FN_ENTRY();

    do {
        if (!SYSTEM_STATUS_IS_OK(status =
            VWS_Format_String_Property_To_JSON(&ctx->json_resp, JSON_FIELD_ID, (char*)content_identifier)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for Instance Id failed."));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_URI_Encode((char*)content_identifier,
                    EPGE_MAX_LOCATOR_URI_LENGTH, (char *)encoded_str)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_URI_Encode for Instance Id failed."));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp, JSON_FIELD_LINKS)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem for channel links failed."));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject for channel links failed."));
            break;
        }

        if (is_content_instance)
        {
            FORM_CONTENT_INSTANCE_ID_URL(temp_str,encoded_str);
            status = VWS_Format_Link_To_JSON (&ctx->json_resp, REF_JSON_VALUE_CONTENTINSTANCE,
                                     (const char*) temp_str, (const char *)HTTP_REQ_GET, is_content_instance);
        }
        else
        {
            FORM_CHANNEL_ID_URL(temp_str,encoded_str);
            status = VWS_Format_Link_To_JSON (&ctx->json_resp, JSON_FIELD_LINK_CHANNEL,
                                     (const char*) temp_str, (const char *)HTTP_REQ_GET, is_content_instance);
        }

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            VWSS_LOG_ERROR(("VWS_Format_Link_To_JSON for contentinstances link failed."));
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(VWS_JSON_EndObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject for channel link failed."));
            break;
        }
        status = VWSS_API_STATUS_OK;

    }while (0);

    VWSS_LOG_FN_EXIT(status);
    return status;

}
static SYSTEM_STATUS AddInstanceChannelToPlayOutMain(SP_REF_DEVICES_CONTEXT *ctx,LOCATOR *locator)
{
    DPA_JSON_REF_SERVICE_INFO service_info = {0};
    unsigned long long  triplet = 0;
    SYSTEM_STATUS       status = VWSS_API_STATUS_OK;
    USHORT              onid = 0;
    USHORT              tsid = 0;
    USHORT              sid = 0;

    VWSS_LOG_FN_ENTRY();
    onid = locator->loc.srv_ref.original_network_id;
    tsid = locator->loc.srv_ref.transport_stream_id;
    sid = locator->loc.srv_ref.service_id;
    triplet = FORM_TRIPLET(onid, tsid, sid);
    service_info.triplet = triplet;
    service_info.json_resp = &ctx->json_resp;

    /* Form PlayoutInstance with Channel Object */

    if (SYSTEM_STATUS_IS_OK(status = DPA_JSON_REF_ServiceGetInfo(&service_info)))
    {
        /* No need of mapping incase of success */
        status = VWSS_API_STATUS_OK;
    }
    else
    {
        /* Map the return status to service provider status.*/
        status = VWSS_UTIL_MapDpToVwsApiStatus(status);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetCurrentTime(ULONG *current_time)
{
    NDS_TIME      nds_curr_time = {0U,0U};
    ULONG      ansi_curr_time = 0U;
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    if (OK != APIGetUtcNdsCurrentTime(&nds_curr_time))
    {
        VWSS_LOG_ERROR(("APIGetUtcNdsCurrentTime failed"));
    }
    else if (OK != APINdsTimeToAnsiTimeType(&nds_curr_time,&ansi_curr_time))
    {
        VWSS_LOG_ERROR(("APINdsTimeToAnsiTimeType failed"));
    }
    else
    {
        status = VWSS_API_STATUS_OK;
        *current_time = ansi_curr_time;
        VWSS_LOG_ERROR(("GetCurrentTime [%lu]",*current_time));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS FramePlayoutObjectsJSONResponse(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status =
            VWS_JSON_AddItem(&ctx->json_resp, JSON_STRING_PLAYERSTATE)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem failed."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject failed."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = AddPlayoutObjectsInfoToJson(ctx)))
    {
        VWSS_LOG_ERROR(("AddPlayoutObjectsInfoToJson failed."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject failed."));
    }

    VWSS_LOG_INFO(("FramePlayoutObjectsJSONResponse -- Exit  STATUS[0x%x]", status));
    return status;
}

static SYSTEM_STATUS FramePlayoutVolumeJSONResponse(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status  = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp, JSON_STRING_VOLUMESTATE)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem failed."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject failed."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = AddVolumeInfoToJson(ctx)))
    {
        VWSS_LOG_ERROR(("AddVolumeInfoToJson failed."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject failed."));
    }

    VWSS_LOG_INFO(("FramePlayoutVolumeJSONResponse -- Exit  STATUS[0x%x]", status));
    return status;
}

static SYSTEM_STATUS AddPlayoutObjectsInfoToJson(SP_REF_DEVICES_CONTEXT *ctx)
{

    XCONNECTION     xconnection = XCONNECTION_INVALID;
    STREAM_TYPE     stream_type = STREAM_TYPE_NONE;
    STREAM_STATE    current_stream_state = STREAM_STATE_NONE;
    SYSTEM_STATUS   status = VWSS_API_STATUS_OK;
    LONG            speed = (LONG)0;

    VWSS_LOG_FN_ENTRY();

    if (ctx->payload_params.ref_devices_notifcation_params.notification)
    {
        status = ENGAPIStreamStateGetCurrentDecoderInfoEx(ctx->context_id, &xconnection, &stream_type);
        stream_type = ctx->payload_params.ref_devices_notifcation_params.stream_type;
        VWSS_LOG_INFO(("notification, updating stream_type[%d]",stream_type));
    }
    else if (XSTATUS_ERROR == ENGAPIStreamStateGetCurrentDecoderInfoEx(
                ctx->context_id, &xconnection, &stream_type))
    {
                /* In case of error, stream is not running, hence not returning error.
                     But instead returning player state as none at the end */
                VWSS_LOG_ERROR(("STREAM_GetStreamType failed."));
                stream_type = STREAM_TYPE_NONE;
    }

    VWSS_LOG_INFO(("status[0x%x], stream_type [%d]",status,stream_type));

    if (IS_REF_DEVICES_REQ_TYPE_MAIN(ctx->ref_devices_req_type)
        && !SYSTEM_STATUS_IS_OK(status = AddPlayerStateItemType(stream_type, ctx)))
    {
        VWSS_LOG_ERROR(("AddPlayerStateItemType failed."));
    }
    else if (STREAM_TYPE_NONE != stream_type
        && IS_REF_DEVICES_REQ_TYPE_MAIN_OR_POS(ctx->ref_devices_req_type)
        && !SYSTEM_STATUS_IS_OK(status = AddPlayPosition(ctx,stream_type,xconnection)))
    {
        VWSS_LOG_ERROR(("AddPlayPosition failed."));
    }
    else if (STREAM_TYPE_NONE != stream_type
        && IS_REF_DEVICES_REQ_TYPE_MAIN_OR_SPEED(ctx->ref_devices_req_type)
        && !SYSTEM_STATUS_IS_OK(status = AddPlaySpeed(ctx,stream_type,xconnection,&speed)))
    {
        VWSS_LOG_ERROR(("AddPlaySpeed failed."));
    }
    else if (IS_REF_DEVICES_REQ_TYPE_MAIN(ctx->ref_devices_req_type))
    {

        if ((ctx->payload_params.ref_devices_notifcation_params.notification == E_XPVR_NOTIFY_STOP_PLAY)
            ||(ctx->payload_params.ref_devices_notifcation_params.notification == E_XPVR_NOTIFY_STOP_LIVE))
        {
                current_stream_state=STREAM_STATE_STOPPED;
        }
        else if ((ctx->payload_params.ref_devices_notifcation_params.notification == E_XPVR_NOTIFY_START_PLAY)
            ||(ctx->payload_params.ref_devices_notifcation_params.notification == E_XPVR_NOTIFY_START_LIVE))
        {
                current_stream_state=STREAM_STATE_STARTED;
        }
         else
        {
            if ( XSTATUS_OK != ENGAPIStreamStateGetCurrentDecoderStreamState(ctx->context_id, &current_stream_state))
            {
                    VWSS_LOG_ERROR(("ENGAPIStreamStateGetCurrentDecoderStreamState failed."));
                    status= VWSS_API_STATUS_INTERNAL_SERVER_ERROR;

            }
        }

        if (SYSTEM_STATUS_IS_OK(status))
        {
            if (!SYSTEM_STATUS_IS_OK(status = AddPlayBackEOFAndErrorStateObject(stream_type, current_stream_state, ctx, speed)))
            {
                VWSS_LOG_ERROR(("AddPlayBackEOFAndErrorStateObject failed."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = AddAudioTracksInfo(ctx, xconnection)))
            {
                VWSS_LOG_ERROR(("AddAudioTracksInfo failed."));
            }
#ifdef FEATURE_ALL_SUBTITLING_SERVICES
            else if (!SYSTEM_STATUS_IS_OK(status = AddSubTitleTracksInfo(ctx, xconnection)))
            {
                VWSS_LOG_ERROR(("AddSubTitleTracksInfo failed."));
            }
#endif /* FEATURE_ALL_SUBTITLING_SERVICES */
        }

    }

     VWSS_LOG_FN_EXIT(status);
     return status;
}

static SYSTEM_STATUS AddPlayPosition(SP_REF_DEVICES_CONTEXT *ctx, STREAM_TYPE stream_type, XCONNECTION xconnection)
{
    LONG position = 0;
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if (ctx->payload_params.ref_devices_notifcation_params.notification == E_XPVR_NOTIFY_OFFSET)
    {
            position=ctx->payload_params.ref_devices_notifcation_params.position;
            VWSS_LOG_INFO(("using notification position position[%ld]",position));
    }
    else if (STREAM_TYPE_NONE == stream_type
            && XSTATUS_OK != ENGAPIStreamStateGetCurrentDecoderInfoEx(
                    ctx->context_id, &xconnection, &stream_type))
    {
        VWSS_LOG_ERROR(("ENGAPIStreamStateGetCurrentDecoderInfoEx failed. xconnection[%lu], stream_type[%d]",xconnection,stream_type));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else if (XSTATUS_OK != ENGAPIStreamStateGetPlayPosition(xconnection, &position))
    {
        VWSS_LOG_ERROR(("ENGAPIStreamGetPlayPosition failed."));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
         /*position is in second from start time  as per VDSCP API 09 doc*/
          status = VWS_Format_Uint32_Property_To_JSON(&ctx->json_resp, JSON_STRING_POSITION, position/1000);
          VWSS_LOG_INFO(("status[0x%x], position/1000 [%ld]",status,position/1000));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS AddPlaySpeed(SP_REF_DEVICES_CONTEXT *ctx, STREAM_TYPE stream_type, XCONNECTION xconnection, LONG *speedValue)
{
    LONG speed = 0;
    char speed_str[VWSS_SPEED_STRING_LENGTH]={0};
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if (ctx->payload_params.ref_devices_notifcation_params.notification == E_XPVR_NOTIFY_SPEED)
    {
        speed= ctx->payload_params.ref_devices_notifcation_params.speed;
        VWSS_LOG_INFO(("using notification speed speed[%ld]",speed));
    }
    else if (STREAM_TYPE_NONE == stream_type
            && XSTATUS_OK != ENGAPIStreamStateGetCurrentDecoderInfoEx(
                    ctx->context_id, &xconnection, &stream_type))
    {
        VWSS_LOG_ERROR(("ENGAPIStreamStateGetCurrentDecoderInfoEx failed. xconnection[%lu], stream_type[%d]",xconnection,stream_type));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else if (XSTATUS_OK != ENGAPIStreamStateGetSpeed(xconnection, &speed))   /*Without HDD this call may return error*/
    {
        VWSS_LOG_WARN(("ENGAPIStreamStateGetSpeed failed "));
        /* Setting Normal speed 1000 for Stream Type LIVE */
        if (stream_type == STREAM_TYPE_LIVE)
        {
            speed = 1000;
            VWSS_LOG_WARN(("using default speed value [%ld]",speed));
        }
        else
        {
            VWSS_LOG_ERROR(("ENGAPIStreamStateGetSpeed failed. xconnection[%lu], stream_type[%d]",xconnection,stream_type));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        if (speed >=1000 || speed<=-1000 || speed==0)
        {
            speed=speed/1000;
            sprintf(speed_str, "%ld",speed);
        }
        else
        {
            speed=1000/speed;
            if (speed < 0)
            {
                sprintf(speed_str, "-1/%d",abs(speed));
            }
            else
            {
               sprintf(speed_str, "1/%d",abs(speed));
            }
        }

        if (speedValue)
        {
            *speedValue = speed;
        }
        status = VWS_Format_String_Property_To_JSON(&ctx->json_resp,JSON_STRING_PLAYBACK_SPEED, speed_str);
        VWSS_LOG_INFO(("status[0x%x], speed_str[%s]",status,speed_str));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapAudioTypeToString(AUDIO_COMPONENT_TYPE type, AUDIO_COMPONENT_CONTENT_TYPE content_type, _out_ UBYTE *audio_content_string)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    VWSS_LOG_FN_ENTRY();

    switch (type)
    {
        case AC3_AUDIO:
            status = (ERR_IS_NOTOK(strcpy_s((char *)audio_content_string, VWS_MAX_AUDIO_CONTENT_LENGTH, JSON_REF_DEVICE_AUDIO_DOLBY)))?
                    VWSS_API_STATUS_INTERNAL_SERVER_ERROR : VWSS_API_STATUS_OK;
            break;
        case AC3_PLUS_AUDIO:
            status = (ERR_IS_NOTOK(strcpy_s((char *)audio_content_string, VWS_MAX_AUDIO_CONTENT_LENGTH, JSON_REF_DEVICE_AUDIO_DOLBY_PLUS)))?
                        VWSS_API_STATUS_INTERNAL_SERVER_ERROR : VWSS_API_STATUS_OK;
            break;
        case MPEG_TWO_AAC_AUDIO:
            status = (ERR_IS_NOTOK(strcpy_s((char *)audio_content_string, VWS_MAX_AUDIO_CONTENT_LENGTH, JSON_REF_DEVICE_AUDIO_AAC)))?
                        VWSS_API_STATUS_INTERNAL_SERVER_ERROR : VWSS_API_STATUS_OK;
            break;
        case MPEG_FOUR_AAC_AUDIO:
            status = (ERR_IS_NOTOK(strcpy_s((char *)audio_content_string, VWS_MAX_AUDIO_CONTENT_LENGTH, JSON_REF_DEVICE_AUDIO_HE_AAC)))?
                        VWSS_API_STATUS_INTERNAL_SERVER_ERROR : VWSS_API_STATUS_OK;
            break;
        case MPEG_ONE_AUDIO:
        case MPEG_TWO_AUDIO:
        case MPEG_FOUR_AUDIO:
        /* Mostly code wouldnt land over here, because in NO AUDIO case no of audio tracks would be zero */
        case NO_AUDIO:
        default:
            status = (ERR_IS_NOTOK(strcpy_s((char *)audio_content_string, VWS_MAX_AUDIO_CONTENT_LENGTH, JSON_REF_DEVICE_AUDIO_MPEG)))?
                    VWSS_API_STATUS_INTERNAL_SERVER_ERROR : VWSS_API_STATUS_OK;
            break;
    }

    VWSS_LOG_INFO(("MapAudioTypeToString  -type[%d] content_type[%d]- audio_content_string[%s]",
        type, content_type, audio_content_string));
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS AddAudioTracksInfo(SP_REF_DEVICES_CONTEXT *ctx,XCONNECTION xconn)
{
    ENGINE_AUDIO_DESC engine_audio_desc = {0};
    UBYTE audio_content_buf[VWS_TEMP_STRING_LENGTH_32B]={0};
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    XSTATUS xstatus = XSTATUS_ERROR;
    USHORT audio_tracks_count = 0;
    USHORT active_idx = 0;
    USHORT idx= 0;
    BOOLEAN is_audio_active = TRUE;

    VWSS_LOG_FN_ENTRY();

    xstatus = ENGAPIStreamGetAudioTrackCount(&audio_tracks_count, xconn);
    if ((xstatus == XSTATUS_OK) && (audio_tracks_count > 0))
    {
        if (XSTATUS_OK != (ENGAPIStreamGetActiveAudioTrack(&active_idx, xconn)))
        {
            is_audio_active = FALSE;
            VWSS_LOG_WARN(("ENGAPIStreamGetActiveAudioTrack failed,may be audio is disbaled "));
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp, JSON_REF_DEVICE_AUDIO_TRACKS)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem failed."));
            status = VWSS_API_STATUS_ERROR;
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartArray failed."));
            status = VWSS_API_STATUS_ERROR;
        }
        else
        {
            if(EPGE_MAX_NUM_AUDIO_LANGUGES_PER_SERVICE < audio_tracks_count )
            {
                audio_tracks_count = EPGE_MAX_NUM_AUDIO_LANGUGES_PER_SERVICE;
            }

            for (idx=0; idx < audio_tracks_count; idx++)
            {
                if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp, NULL)))
                {
                    VWSS_LOG_ERROR(("VWS_JSON_AddItem failed."));
                }
                else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
                {
                    VWSS_LOG_ERROR(("VWS_JSON_StartObject failed."));
                }
                else if (XSTATUS_OK == (xstatus = ENGAPIStreamGetAudioTrackDesc(idx, &engine_audio_desc, xconn)))
                {
                    APPBASE_Itoa(idx, (UBYTE *)&(audio_content_buf), DECIMAL_BASE);

                    if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON
                        (&ctx->json_resp, JSON_FIELD_ID, (const char*)audio_content_buf)))
                    {
                        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed."));
                    }
                    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON
                        (&ctx->json_resp, JSON_REF_DEVICE_ITEM_KIND, JSON_REF_DEVICE_AUDIO_MAIN)))
                    {
                        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed."));
                    }
                    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON
                        (&ctx->json_resp, JSON_REF_DEVICE_ITEM_LANGUAGE, (const char*)engine_audio_desc.lang.lang)))
                    {
                        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed."));
                    }
                    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Bool_Property_To_JSON
                        (&ctx->json_resp, JSON_REF_DEVICE_ITEM_ENABLED, (((is_audio_active) && (idx == active_idx))?TRUE:FALSE))))
                    {
                        VWSS_LOG_ERROR(("VWS_Format_Bool_Property_To_JSON failed."));
                    }
                    else if (!SYSTEM_STATUS_IS_OK(status = MapAudioTypeToString
                        (engine_audio_desc.type, engine_audio_desc.content_type, audio_content_buf)))
                    {
                        VWSS_LOG_ERROR(("MapAudioTypeToString failed."));
                    }
                    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON
                        (&ctx->json_resp, JSON_RESULT_FIELD_AUDIO_TYPE, (const char*)audio_content_buf)))
                    {
                        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed."));
                    }
                    else if (SYSTEM_STATUS_IS_OK(VWSS_UTIL_MapLangCodeToLanguageName
                        (engine_audio_desc.lang.lang, audio_content_buf)))
                    {
                        status = VWS_Format_String_Property_To_JSON
                            (&ctx->json_resp, JSON_REF_DEVICE_ITEM_LABEL, (const char*)audio_content_buf);
                    }

                }
                if ((SYSTEM_STATUS_IS_OK(status)) && (xstatus == XSTATUS_OK))
                {
                    status = VWS_JSON_EndObject(&ctx->json_resp);
                }
                else
                {
                    VWSS_LOG_ERROR(("Error occured during JSON frame or ENGAPIStreamGetAudioTrackDesc failed "));
                    status = VWSS_API_STATUS_ERROR;
                    break;
                }
            }
        }
        if (SYSTEM_STATUS_IS_OK(status))
        {
            status = VWS_JSON_EndArray(&ctx->json_resp);
        }
    }
    else if (xstatus != XSTATUS_OK)
    {
        VWSS_LOG_ERROR(("ENGAPIStreamGetAudioTrackCount failed."));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/*PLAYBACK STATE as per VDSCP API09

STOPPED
TRANSITIONING
PLAYING (playbackSpeed provides the real speed)
PAUSED
ERROR

*/
static SYSTEM_STATUS AddPlayBackEOFAndErrorStateObject(STREAM_TYPE stream_type,STREAM_STATE stream,SP_REF_DEVICES_CONTEXT *ctx,LONG speed)
{
    SYSTEM_STATUS status  = VWSS_API_STATUS_OK;
    char error_code[VWSS_MAX_PLAYERSTATE_ITEM_LENGHT]={0};
    BOOLEAN error_status=false,input_object=false;
    char osd_msg[VWSS_MAX_PLAYERSTATE_ERROR_STRING_LENGHT]={0};

    VWSS_LOG_FN_ENTRY();

    status = GetErrorState(ctx,stream_type,error_code,&error_status,osd_msg,&input_object);
    if (status == VWSS_API_STATUS_OK)
    {
        status=AddPlayBackStateObject(error_status,stream_type,stream,speed,ctx);
    }
    if (status == VWSS_API_STATUS_OK)
    {
        status=AddEOFBOFObjectToPlayerState(ctx);
    }
    if ((error_status == true) && (status == VWSS_API_STATUS_OK))
    {
        status = AddErrorObjectToPlayerState(ctx,error_code,osd_msg);
    }

    VWSS_LOG_INFO(("AddPlayBackEOFAndErrorStateObject -- Exit  STATUS[0x%x]", status));
    return status;
}

static SYSTEM_STATUS AddErrorObjectToPlayerState(SP_REF_DEVICES_CONTEXT *ctx,char *error_code,char *osd_msg)
{
    SYSTEM_STATUS status=VWSS_API_STATUS_OK;
    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp, JSON_STRING_ERROR)))        /*error : */
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem failed."));
        status = VWSS_API_STATUS_ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))                  /*  { */
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject failed."));
        status = VWSS_API_STATUS_ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(status =  VWS_Format_String_Property_To_JSON(&ctx->json_resp,JSON_STRING_CODE,error_code)))   /*"code" : "ERROR_CA"*/
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON."));
        status = VWSS_API_STATUS_ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_DvbString_Property_To_JSON(&ctx->json_resp,JSON_STRING_MESSAGE,osd_msg)))   /*osd message"*/
    {
        VWSS_LOG_ERROR(("VWS_Format_DvbString_Property_To_JSON."));
        status = VWSS_API_STATUS_ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))                        /* } End of error */
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject failed."));
        status = VWSS_API_STATUS_ERROR;
    }
    else
    {
        status=VWSS_API_STATUS_OK;
    }
    VWSS_LOG_INFO(("AddErrorObjectToPlayerState  -- Exit  STATUS[0x%x]", status));
    return status;
}

static SYSTEM_STATUS AddEOFBOFObjectToPlayerState(SP_REF_DEVICES_CONTEXT *ctx)
{
        SYSTEM_STATUS status=VWSS_API_STATUS_OK;
        PLAYBACK_POSITION reason = STREAM_PLAYBACK_NONE;
        XSTATUS   xstatus = XSTATUS_OK;

        VWSS_LOG_FN_ENTRY();

        if (ctx->payload_params.ref_devices_notifcation_params.notification == E_XPVR_NOTIFY_REACHED_END)
        {
            reason = STREAM_PLAYBACK_EOF;
        }
        if (ctx->payload_params.ref_devices_notifcation_params.notification == E_XPVR_NOTIFY_REACHED_BEGIN)
        {
            reason = STREAM_PLAYBACK_BOF;
        }

        if (reason == STREAM_PLAYBACK_NONE)
        {
            xstatus = ENGAPIStreamStateGetPausedReason(ctx->context_id,&reason);
        }

        if (xstatus != XSTATUS_ERROR )
        {

            if (reason == STREAM_PLAYBACK_BOF )
            {
                if (!SYSTEM_STATUS_IS_OK(status =VWS_Format_Bool_Property_To_JSON(&ctx->json_resp, JSON_STRING_BOF,true) )) /*.beginOfFileReached. : false*/
                {
                    VWSS_LOG_ERROR(("VWS_Format_Bool_Property_To_JSON."));
                    status = VWSS_API_STATUS_ERROR;
                }
            }
            if (reason == STREAM_PLAYBACK_EOF )
            {
                if (!SYSTEM_STATUS_IS_OK(status =VWS_Format_Bool_Property_To_JSON(&ctx->json_resp, JSON_STRING_EOF,true) )) /*.endOfFileReached. : false */
                {
                    VWSS_LOG_ERROR(("VWS_Format_Bool_Property_To_JSON."));
                    status = VWSS_API_STATUS_ERROR;
                }
            }

        }

        VWSS_LOG_INFO(("AddEOFBOFObjectToPlayerState  Exit  STATUS[0x%x]", status));
        return status;
}

static SYSTEM_STATUS AddPlayBackStateObject(BOOLEAN error_status,STREAM_TYPE stream_type,STREAM_STATE stream,LONG speed,SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status=VWSS_API_STATUS_OK;
    char stream_state[VWSS_MAX_PLAYERSTATE_ITEM_LENGHT]={0};
        VWSS_LOG_FN_ENTRY();
    strcpy(stream_state,"ERROR");
      /*Determine state if it not error state as stream state from Engine doesnot give error state for  CA/DRM/signal error*/
    if (error_status == false)
    {
        switch (stream)
        {
            case STREAM_STATE_STARTED:
                    if ((speed == 0) && (stream_type != STREAM_TYPE_LIVE))
                {
                    strcpy(stream_state,"PAUSED");
                }
                else
                {
                    strcpy(stream_state,"PLAYING");
                }
            break;
            case STREAM_STATE_STOPPED:
                strcpy(stream_state,"STOPPED");
            break;
            case STREAM_STATE_START_FAILED:
            case STREAM_STATE_STOP_FAILED:
            case STREAM_STATE_NONE:
                strcpy(stream_state,"ERROR");
            break;
            case STREAM_STATE_STARTING:
            case STREAM_STATE_STOPPING:
            case STREAM_STATE_CREATED:
                strcpy(stream_state,"TRANSITIONING");
            break;
            default:
                status=VWSS_API_STATUS_ERROR;
            break;
        }
    }

    if (status == VWSS_API_STATUS_OK)
    {
        if (!SYSTEM_STATUS_IS_OK(status =VWS_Format_String_Property_To_JSON(&ctx->json_resp,JSON_STRING_PLAYBACK_STATE, (const char*)stream_state) ))
            {
            VWSS_LOG_ERROR(("VWS_Format_string_Property_To_JSON."));
                    status = VWSS_API_STATUS_ERROR;
            }
        else
        {
            status = VWSS_API_STATUS_OK;
        }
    }
    VWSS_LOG_INFO(("AddPlayBackStateObject-- Exit  STATUS[0x%x]", status));
    return status;
}

static SYSTEM_STATUS GetErrorState(SP_REF_DEVICES_CONTEXT *ctx,STREAM_TYPE stream_type,char* error_code,BOOLEAN *error_status,char* msg,BOOLEAN *input_object)
{
    SYSTEM_STATUS status=VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = GetCAErrorState(ctx, stream_type, error_code, error_status,
                                                                            msg, input_object)))
    {
        VWSS_LOG_ERROR(("GetCAErrorState Falied"));
    }
        /*Tuner status will have higher priotity as CA will be authorized again after signal restore*/
    else if (!SYSTEM_STATUS_IS_OK(status = GetTunerErrorState(ctx, stream_type, error_code, error_status,
                                                                            msg, input_object)))
    {
        VWSS_LOG_ERROR(("GetTunerErrorState Falied"));
    }

    VWSS_LOG_INFO(("GetErrorState -- Exit  STATUS[0x%x]", status));
    return status;
}

static SYSTEM_STATUS GetCAErrorState(SP_REF_DEVICES_CONTEXT *ctx, STREAM_TYPE stream_type,
                                        char* error_code, BOOLEAN *error_status,
                                        char* msg,BOOLEAN *input_object)
{
    SYSTEM_STATUS status=VWSS_API_STATUS_OK;
    VIDEOGUARD_CA_STATUS  ca_status={0};
    int i=0;
    int msg_len=VWSS_MAX_PLAYERSTATE_ERROR_STRING_LENGHT;

    VWSS_LOG_FN_ENTRY();

    if (OK !=ENGAPIVideoguardGetCAStatus (ctx->context_id,&ca_status))
    {
        VWSS_LOG_ERROR(("ENGAPIVideoguardGetCAStatus failed."));
        status = VWSS_API_STATUS_ERROR;
    }
    else
    {
        for (i=0;i<VWSS_CA_TOTAL_ERROR_NUM; ++i)
        {
            if (f_err_no[i].msg_number == ca_status.msg_number)
            {
                if ((ca_status.msg_number == APP_CA_MSG_PARENTAL_RATING_EXCEEDED) ||    /*These CA error will be come under input required object not error object*/
                        (ca_status.msg_number == APP_CA_MSG_SPENDING_LIMIT_EXCEEDED) ||
                         (ca_status.msg_number == APP_CA_MSG_CHANNEL_BLOCKED) ||
                         (ca_status.msg_number == APP_CA_MSG_CUM_SPENDING_LIMIT_EXCEEDED))
                {
                    *input_object=true;
                    strcpy(error_code,VWSS_REF_DEVICES_INPUT_OBJECT_NUMENTRY);
                }
                else
                {
                    *error_status=true;
                    strcpy(error_code,VWSS_REF_DEVICES_ERROR_OBJECT_CA);
                }
                if (msg_len>strlen((const char*)f_err_no[i].msg_text))
                {
                    msg_len=strlen((const char*)f_err_no[i].msg_text);
                }
                memcpy(msg,f_err_no[i].msg_text,msg_len);
            }
        }
    }

    VWSS_LOG_INFO(("GetCAErrorState -- Exit  STATUS[0x%x]", status));
    return status;
}

static SYSTEM_STATUS GetTunerErrorState(SP_REF_DEVICES_CONTEXT *ctx, STREAM_TYPE stream_type,
                                            char* error_code, BOOLEAN *error_status,
                                            char* msg,BOOLEAN *input_object)
{
    SYSTEM_STATUS status=VWSS_API_STATUS_OK;
    TUNING_STATUS tuning_status=TUNING_STATUS_LOCKED;
    TUNING_STATUS l_index = 0;
    REF_DEVICES_TUNER_ERROR_STATUS tuner_error_status[] = {
                                        {STREAM_TYPE_LIVE, TUNING_STATUS_NOT_LOCKED, GetTunerErrorSignalLoss},
                                        {STREAM_TYPE_LIVE, TUNING_STATUS_SERVICE_UNAVAILABLE, GetTunerErrorSignalLoss},
                                        {STREAM_TYPE_LIVE, TUNING_STATUS_NOT_AVAILABLE, GetTunerErrorSignalLoss},
                                        {STREAM_TYPE_NONE, TUNING_STATUS_NOT_LOCKED, GetTunerErrorSignalLoss},
                                        {STREAM_TYPE_NONE, TUNING_STATUS_SERVICE_UNAVAILABLE, GetTunerErrorSignalLoss},
                                        {STREAM_TYPE_NONE, TUNING_STATUS_NOT_AVAILABLE, GetTunerErrorSignalError},
                                        {STREAM_TYPE_NONE, TUNING_STATUS_LOCKED, GetTunerErrorNoPlayOut},
                                        {STREAM_TYPE_NONE, TUNING_STATUS_SERVICE_RUNNING, GetTunerErrorNoPlayOut},
                                        {STREAM_TYPE_NONE, TUNING_STATUS_TS_ID_MISMATCH, GetTunerErrorNoPlayOut},
                                        {STREAM_TYPE_NONE, TUNING_STATUS_TUNING_ALT_FREQ, GetTunerErrorNoPlayOut},
                                        {STREAM_TYPE_NONE, TUNING_STATUS_DELIVERY_NOT_FOUNT_IN_NIT, GetTunerErrorNoPlayOut},
                                        {STREAM_TYPE_NONE, TUNING_STATUS_PMT_PID_UNAVAILABLE, GetTunerErrorNoPlayOut},
                                        {STREAM_TYPE_NONE, TUNING_STATUS_TUNER_NON_EXISTENT, GetTunerErrorTunerNonExistent}
                                                };

    VWSS_LOG_FN_ENTRY();

    if (OK != ENGAPITransportStreamGetContextTuningStatus(ctx->context_id, &tuning_status))
    {
         VWSS_LOG_ERROR(("ENGAPITransportStreamGetContextTuningStatus."));
                         status = VWSS_API_STATUS_ERROR;
    }
    else if (stream_type == STREAM_TYPE_NONE || stream_type == STREAM_TYPE_LIVE)
    {
        for (l_index = 0; l_index < NELEMENTS(tuner_error_status); l_index++)
        {
            if (tuner_error_status[l_index].stream_type == stream_type &&
                tuner_error_status[l_index].tuning_status == tuning_status)
            {
                *input_object=false;
                *error_status=true;
                /*Reset as there could be CA error also along with signal loss but signal loss has priority*/
                memset_s((void *)error_code, VWSS_MAX_PLAYERSTATE_ITEM_LENGHT, 0, VWSS_MAX_PLAYERSTATE_ITEM_LENGHT);
                memset_s((void *)msg, VWSS_MAX_PLAYERSTATE_ERROR_STRING_LENGHT, 0, VWSS_MAX_PLAYERSTATE_ERROR_STRING_LENGHT);
                tuner_error_status[l_index].get_tuning_error_state_func(error_code, msg);
                status = VWSS_API_STATUS_OK;
                break;
            }
        }
    }

    VWSS_LOG_INFO(("GetTunerErrorState -- Exit  STATUS[0x%x]", status));
    return status;
}

static void GetTunerErrorSignalLoss(char* error_code, char* msg)
{
    strcpy(error_code, VWSS_REF_DEVICES_ERROR_OBJECT_SIGNAL_LOSS);
    memcpy(msg,f_err_no[VWSS_SIGNAL_LOSS_ERROR_INDEX].msg_text, strlen((const char*)f_err_no[VWSS_SIGNAL_LOSS_ERROR_INDEX].msg_text));
}

static void GetTunerErrorSignalError(char* error_code, char* msg)
{
    strcpy(error_code, VWSS_REF_DEVICES_ERROR_OBJECT_SIGNAL);
    memcpy(msg,f_err_no[VWSS_SIGNAL_ERROR_INDEX].msg_text, strlen((const char*)f_err_no[VWSS_SIGNAL_ERROR_INDEX].msg_text));
}

static void GetTunerErrorNoPlayOut(char* error_code, char* msg)
{
    strcpy(error_code, VWSS_REF_DEVICES_ERROR_OBJECT_NO_PLAYOUT);
    memcpy(msg,f_err_no[VWSS_NO_PLAYOUT_ERROR_INDEX].msg_text, strlen((const char*)f_err_no[VWSS_NO_PLAYOUT_ERROR_INDEX].msg_text));
}

static void GetTunerErrorTunerNonExistent(char* error_code, char* msg)
{
    /* Currently nothing has been defined */
}

/*Itemtype as per VSDCP API 09 doc

LINEARTV  -> Broadcast content
RECORDING -> Recorded content (could be local or cDVR)
DOWNLOADEDVOD -> Downloaded content (local)
LINEAROTT -> Linear OTT from head end
VODOTT -> VOD from head end
REVIEWBUFFER -> Review buffer is being played.
CATCHUP -> Catchup content
RESTART -> Restart TV
TIMESHIFT -> Time shift TV

*/
static SYSTEM_STATUS AddPlayerStateItemType(STREAM_TYPE stream,SP_REF_DEVICES_CONTEXT *ctx)
{
     SYSTEM_STATUS status = VWSS_API_STATUS_OK;
     char stream_type[VWSS_MAX_PLAYERSTATE_ITEM_LENGHT] = {0};
     LOCATOR locator = {0};
     BOOLEAN is_download = FALSE;

    VWSS_LOG_FN_ENTRY();
    switch (stream)
    {
        case STREAM_TYPE_LIVE:
            strcpy(stream_type,"LINEARTV");
            break;
        case STREAM_TYPE_PLAYBACK:
            if (ctx->payload_params.ref_devices_notifcation_params.notification)
            {
                memcpy(&locator,&(ctx->payload_params.ref_devices_notifcation_params.locator),sizeof(LOCATOR));
            }
            else
            {
                if (OK != ENGAPIStreamStateGetCurrentDecoderLocatorEx(ctx->context_id, &locator))
                {
                    VWSS_LOG_ERROR((" AddPlayerStateItemType, ENGAPIStreamStateGetCurrentDecoderLocator failed.."));
                    status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                }
            }
            if (status == VWSS_API_STATUS_OK)
            {
                if (XSTATUS_OK != ENGAPIXtvEimIsDownloadEvent(&locator,&is_download))                 /*Verify if it is PDL event or not */
                {
                    VWSS_LOG_ERROR((" AddPlayerStateItemType, ENGAPIXtvEimIsDownloadEvent"));
                    status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                }
                else if (is_download)
                {
                    strcpy(stream_type,"DOWNLOADEDVOD");
                }
                else
                {
                    strcpy(stream_type,"RECORDING");
                }
            }
            break;
        case STREAM_TYPE_REVIEWBUFFER_PLAYBACK:
            strcpy(stream_type,"REVIEWBUFFER");
            break;
        case STREAM_TYPE_NONE :
            strcpy(stream_type, "NONE");
            break;
        default:
        status=VWSS_API_STATUS_ERROR;
        break;
    }

    if (status == VWSS_API_STATUS_OK)
    {
       status = VWS_Format_String_Property_To_JSON(&ctx->json_resp,JSON_REF_DEVICE_ITEM_TYPE, (char*)stream_type);
    }
    VWSS_LOG_INFO(("AddPlayerStateItemType -- Exit  STATUS[0x%x]", status));
     return status;
}

static SYSTEM_STATUS AddVolumeInfoToJson(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status  = VWSS_API_STATUS_ERROR;
    USHORT audio_percentage_level = 0;
    BOOLEAN is_mute = FALSE;

    VWSS_LOG_FN_ENTRY();

    if (OK == ENGAPISystemGetMuteState(&is_mute))
    {
        status = VWS_Format_Bool_Property_To_JSON(&ctx->json_resp, JSON_STRING_MUTE, is_mute);
    }

    if (SYSTEM_STATUS_IS_OK(status) && (OK == ENGAPIStorageGetAudioVolume(&audio_percentage_level)))
    {
        status = VWS_Format_Uint32_Property_To_JSON(&ctx->json_resp, JSON_STRING_VOLUMELEVEL, audio_percentage_level);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetCommonInfo(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if (IsRefDeviceRequestTypePrimary(ctx->ref_devices_req_type))
    {
        if (OK != ENGAPIContextGetPrimaryContextID(&ctx->context_id))
        {
            VWSS_LOG_ERROR(("ENGAPIContextGetPrimaryContextID failed."));
            status = VWSS_API_STATUS_ERROR;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_Ref_Devices_ProcessPlayoutMainEventNotification(void *input)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
#ifdef THREAD_POOL_ENABLE
    THREADPOOL_API_JOB_HANDLE job_handle=0;
#endif

VWSS_LOG_FN_ENTRY();

#ifdef THREAD_POOL_ENABLE
    (void) THREADPOOL_API_AddJob(VWSS_SP_GetThreadPoolHandle(),
                                                   THREADPOOL_HIGH_PRIORITY,
                                                   (THREADPOOL_JOB_FUNC)VWSS_SP_Ref_Devices_FrameNotificationJSONResp,
                                                   (void *)input,
                                                   NULL,
                                                   &job_handle);
#else
    status=VWSS_SP_Ref_Devices_FrameNotificationJSONResp((void *)input);
#endif

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS InitialiseSPNotificationContext(SP_REF_DEVICES_CONTEXT *ctx)
{

    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE uri[VWSS_MAX_URI_LENGHT]={0};
    UBYTE ChipsetId[CA_STB_MAX_DATA_LENGTH] = {0};

    VWSS_LOG_FN_ENTRY();

    do
    {
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_Context_Init(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("InitialiseJSONContext failed.."));
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetDeviceId(ChipsetId )))
        {
            VWSS_LOG_ERROR(("VWSS_UTIL_GetDeviceId failed.."));
            break;
        }
        else
        {
            sprintf((char*)uri,"http:/%s/%s/%s/%s",REF_DEVICES,ChipsetId,REF_DEVICES_PLAYOUT,REF_DEVICES_PLAYOUT_MAIN);
            ctx->json_resp.respCb = NULL;
            ctx->json_resp.userData = NULL;
            ctx->ref_devices_req_type=REF_DEVICES_REQ_TYPE_MAIN_PLAYOUT;
            memcpy(ctx->request_params->path,uri,sizeof(uri));
        }
    }while (0);

    VWSS_LOG_FN_EXIT(status);
    return status;
}



#ifdef ENABLE_RCE_SUPPORT
static SYSTEM_STATUS ProcessSnapShotRequestAndFrameJSONResponse(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    STATUS player_status = PLAYER_STATUS_ERROR;
    CEB_API_STATUS ceb_status = CEB_API_STATUS_ERROR;
    CEB_IN_PARAM in_params = {0};
    CEB_IN_PARAM_SNAPSHOT snapshot = {0};
    char local_uri[CEB_MAX_SNAPSHOT_URI_LEN] = {0};
    char remote_uri[CEB_MAX_SNAPSHOT_URI_LEN] = {0};
    UBYTE uri_len = CEB_MAX_SNAPSHOT_URI_LEN;
    CEB_PLAYER_SESSION_HANDLE player_handle = 0;

    VWSS_LOG_FN_ENTRY();

    do
    {
        in_params.param_type = CEB_IN_PARAM_TYPE_SNAPSHOT;
        snapshot.resolution.width = ctx->payload_params.snapshot.width;
        snapshot.resolution.height = ctx->payload_params.snapshot.height;

        status = ConvertImageFormatToCebImageEncodingType(ctx->payload_params.snapshot.format, &snapshot.format);

        if (status != VWSS_API_STATUS_OK)
        {
            VWSS_LOG_ERROR(("ConvertImageFormatToCebImageEncodingType failed with status = %d",status));
            break;
        }

        player_status = PLAYER_GetSessionHandle(ctx->context_id, (PLAYER_SESSION_HANDLE*)&player_handle);

        if (player_status != PLAYER_STATUS_OK)
        {
            status = VWSS_API_STATUS_ERROR;
            VWSS_LOG_ERROR(("PLAYER_GetSessionHandle failed with player_status = %d",player_status));
            break;
        }

        in_params.param.p_snapshot = &snapshot;

        ceb_status = CEB_API_CreateSnapshot(player_handle,
                                            &in_params,
                                            1,
                                            (uint8_t*)local_uri,
                                            (uint8_t*)&uri_len);

        if ( ceb_status != CEB_API_STATUS_OK)
        {
            status = VWSS_API_STATUS_ERROR;
            VWSS_LOG_ERROR(("CEB_API_CreateSnapshot failed with ceb_status = %d",ceb_status));
            break;
        }

        uri_len = CEB_MAX_SNAPSHOT_URI_LEN;

        ceb_status =  CEB_API_GenerateRemoteUri((uint8_t*)local_uri,
                                                 CEB_REMOTE_URI_TYPE_SNAPSHOT,
                                                 (uint8_t*)remote_uri,
                                                 (uint8_t*)&uri_len);

        if ( ceb_status != CEB_API_STATUS_OK)
        {
            status = VWSS_API_STATUS_ERROR;
            VWSS_LOG_ERROR(("CEB_API_GenerateRemoteUri failed with ceb_status = %d",ceb_status));
            break;
        }

        status = VWS_Format_String_Property_To_JSON(&ctx->json_resp,
                                            JSON_STRING_URI, (char*)remote_uri);

       if (!SYSTEM_STATUS_IS_OK(status))
       {
           status = VWSS_API_STATUS_ERROR;
           VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed to add uri"));
           break;
       }

       status = VWS_Format_String_Property_To_JSON(&ctx->json_resp,
                                            JSON_STRING_MEDIA_FORMAT,
                                            (char*)ctx->payload_params.snapshot.format);

       if (!SYSTEM_STATUS_IS_OK(status))
       {
           status = VWSS_API_STATUS_ERROR;
           VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed to add format"));
           break;
       }

       sprintf(ctx->json_resp.additional_header, "Location: %s\r\n",
                 (char*)remote_uri);

       VWS_JSON_Set_Http_Status(&ctx->json_resp, VWSS_SP_HTTP_CODE_201);

       status = VWSS_API_STATUS_OK;

    }while (0);

    if (status != VWSS_API_STATUS_OK)
    {
        if (strlen(local_uri) != 0)
        {
              (void)CEB_API_DeleteSnapshot((uint8_t*)local_uri);
        }

    }

    VWSS_LOG_INFO(("ProcessSnapShotRequestAndFrameJSONResponse -- Exit STATUS[0x%x]", status));
    return status;
}

static SYSTEM_STATUS ConvertImageFormatToCebImageEncodingType(char *format , CEB_IMAGE_ENCODING_TYPE *encoding_type)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INVALID_PARAMETER;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    if (format != NULL)
    {
        if (ERR_IS_OK(strcmp_s(REF_DEVICES_IMAGE_FORMAT_BMP, sizeof(REF_DEVICES_IMAGE_FORMAT_BMP), (const char*)format, &str_operation_ret_status))
                && (!str_operation_ret_status))
        {
            *encoding_type = CEB_IMAGE_ENCODING_TYPE_BMP;
            status = VWSS_API_STATUS_OK;
        }
        else
        {
            VWSS_LOG_ERROR(("Unsupported Image format for creating snapshot"));
        }
    }

    return status;
}
#endif

static SYSTEM_STATUS GetCpuAndHddTempAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    STATUS eng_status = ERROR ;
    ULONG cpu_temperature=0;
    ULONG hdd_temperature=0;

    VWSS_LOG_FN_ENTRY();

    if (OK != (eng_status =  ENGAPISystemGetDeviceTemperature(DEVICE_BOARD,E_DEVICEMAN_DEVICE_DISK1,&cpu_temperature)))
    {
        if (eng_status == ILLEGAL_FEATURE)
        {
            status = VWSS_API_STATUS_OK ; /* returning OK because FEATURE is not enabled */
        }
        VWSS_LOG_ERROR(("ENGAPISystemGetDeviceTemperature failed to get CPU tempearture."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_64Bits_Property_To_JSON(json_resp,
                                         JSON_REF_DEVICE_CPU_TEMPERATURE,
                                         (xint64_t) cpu_temperature)))
    {
        VWSS_LOG_ERROR(("VWS_Format_64Bits_Property_To_JSON failed.."));
    }
   else  if ( OK != ENGAPISystemGetDeviceTemperature(DEVICE_HARD_DISK_DRIVE,E_DEVICEMAN_DEVICE_DISK1,&hdd_temperature))
    {
        VWSS_LOG_ERROR(("ENGAPISystemGetDeviceTemperature failed to get the HDD temperature."));
        status = VWSS_API_STATUS_OK ; /* returning OK because zapper box dont have HDD*/
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_64Bits_Property_To_JSON(json_resp,
                                         JSON_REF_DEVICE_HDD_TEMPERATURE,
                                         (xint64_t) hdd_temperature)))
    {
        VWSS_LOG_ERROR(("VWS_Format_64Bits_Property_To_JSON failed.."));
    }
    else
    {
        VWSS_LOG_INFO(("GetCPUandHDDTempAndFrameJson cpu=%d hdd=%d ",cpu_temperature,hdd_temperature));
        status = VWSS_API_STATUS_OK ;
    }

   VWSS_LOG_FN_EXIT(status);
    return status;
}
static SYSTEM_STATUS ProcessDevicesReqAndFrameJSONResp(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = GetCommonInfo(ctx)))
    {
        VWSS_LOG_ERROR(("GetCommonInfo failed.."));
    }
    else
    {
        switch (ctx->ref_devices_req_type)
        {
#ifdef FEATURE_BMAIL
        case REF_DEVICES_REQ_TYPE_BMAIL:
            status = GetBmailsAndFrameJSONResponse(&ctx->json_resp);
            break;
#endif
        case REF_DEVICES_REQ_TYPE_MAIN_PLAYOUT:
            /*This Adds URI and instance to playout/main response*/
            if (!SYSTEM_STATUS_IS_OK(status = FramePlayoutMainJSONResponse(ctx)))
            {
                VWSS_LOG_ERROR(("FramePlayoutMainJSONResponse failed"));
            }
            /*This add all the playerstate objects like speed,position and other optional objects*/
            else if (!SYSTEM_STATUS_IS_OK(status = FramePlayoutObjectsJSONResponse(ctx)))
            {
                VWSS_LOG_ERROR(("FramePlayoutObjectsJSONResponse failed"));
            }
            /*This add the volumeState object to playout/main response*/
            else if (!SYSTEM_STATUS_IS_OK(status = FramePlayoutVolumeJSONResponse(ctx)))
            {
                VWSS_LOG_ERROR(("FramePlayoutVolumeJSONResponse failed"));
            }
            break;

        case REF_DEVICES_REQ_TYPE_MAIN_SPEED:
            status = AddPlaySpeed(ctx,STREAM_TYPE_NONE,(XCONNECTION)0, NULL);
            break;

        case REF_DEVICES_REQ_TYPE_MAIN_POSITION:
            status = AddPlayPosition(ctx,STREAM_TYPE_NONE,(XCONNECTION)0);
            break;

        case REF_DEVICES_REQ_TYPE_MAIN_VOLUME:
            status = AddVolumeInfoToJson(ctx);
            break;

#ifdef ENABLE_RCE_SUPPORT
        case REF_DEVICES_REQ_TYPE_MAIN_SNAPSHOT:
            status = ProcessSnapShotRequestAndFrameJSONResponse(ctx);
            break;
#endif

        case REF_DEVICES_REQ_TYPE_UI_DIALOG:
            status = VWSS_SP_Ref_Devices_FrameInputObjectJSONResponse(ctx);
            break;

        case REF_DEVICES_REQ_TYPE_ALL_DEVICE_INFO:
            status = ProcessAllDevicesRequestAndFrameJSONResponse(ctx);
            break;

        case REF_DEVICES_REQ_TYPE_SETTINGS:
            status = ProcessDevSettingsReqAndFrameJson(&ctx->json_resp);
            break;

        case REF_DEVICES_REQ_TYPE_SETTINGS_FTI_SETUP:
            status = GetFtiSetupDoneAndFrameJson(&ctx->json_resp);
            break;

        case REF_DEVICES_REQ_TYPE_SETTINGS_VIDEO_OUTPUT_SETTINGS:
            status = GetAllVideoOutputSettings(&ctx->json_resp);
            break;

        case REF_DEVICES_REQ_TYPE_SETTINGS_AUDIO_OUTPUT_SETTINGS:
            status = GetAudioOutputSettings(&ctx->json_resp);
           break;

        case REF_DEVICES_REQ_TYPE_SETTINGS_TUNERS:
            status = GetTunerSettingsAndFrameJson(&ctx->json_resp);
            break;

        case REF_DEVICES_REQ_TYPE_SETTINGS_TUNER_ID:
            status = FillTunerObject(ctx->tuner_id, &ctx->json_resp);
            break;

        case REF_DEVICES_REQ_TYPE_SETTINGS_LNB_MODE:
            status = GetLNBModeAndFrameJson(&ctx->json_resp);
            break;

        case REF_DEVICES_REQ_TYPE_SETTINGS_LNB:
            status = GetLNBSettingsAndFrameJson(&ctx->json_resp);
            break;

        case REF_DEVICES_REQ_TYPE_SETTINGS_RF_CONNECTION_TYPE:
            status = GetRfConnectionTypesAndFrameJson(&ctx->json_resp);
            break;

        case REF_DEVICES_REQ_TYPE_SETTINGS_DISPLAY_NAME:
            status = GetStbDisplayNameAndFrameJson(&ctx->json_resp);
            break;

        case REF_DEVICES_REQ_TYPE_SETTINGS_ENABLE_ADULT_FILTERING:
            status = GetAdultFilteringSettingsAndFrameJson(&ctx->json_resp);
            break;

        case REF_DEVICES_REQ_TYPE_SETTINGS_BROADCAST_NETWORKS:
            status = GetBroadcastNetworkInfoAndFrameJson(&ctx->json_resp);
            break;
#if !defined(ENABLE_IP_CLIENT_ONEWAY)
        case REF_DEVICES_REQ_TYPE_SETTINGS_ENTRY_POINTS:
            status = GetEntryPointsInfoAndFrameJson(ctx,
                            VWSS_QUERY_ALL_ENTRY_POINTS_INFO);
            break;
#endif/*!ENABLE_IP_CLIENT_ONEWAY*/
#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
        case REF_DEVICES_REQ_TYPE_SETTINGS_DEFAULT_GATEWAY:
            status = GetDevDefaultgatewaySettingAndFrameJson(&ctx->json_resp);
            break;
#endif

#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
        case REF_DEVICES_REQ_TYPE_SETTINGS_NETWORK_WIFI_ACCESS_POINTS:
            status = GetWifiNetworkAPInfoAndFrameJson(ctx);
            break;

        case REF_DEVICES_REQ_TYPE_SETTINGS_NETWORK_WIFI:
            status = GetWifiNetworkInfoAndFrameJson(ctx);
            break;

#endif /*FEATURE_WIFI_USB_CLIENT_SUPPORT */
        case REF_DEVICES_REQ_TYPE_SETTINGS_NETWORK:
            status = GetNetworkInfoAndFrameJson(&ctx->json_resp);
            break;

#ifdef ENABLE_MEDIA_GATEWAY
        case REF_DEVICES_REQ_TYPE_SPECIFIC_PLAY_SESSION:
            status = VWSS_SP_Ref_Play_Session_ProcessSpecificPlaySessionGetRequest(ctx);
            break;
#endif /* ENABLE_MEDIA_GATEWAY */
        case REF_DEVICES_REQ_TYPE_SETTINGS_NETWORK_ETHERNET:
            status = GetEthernetConnectionInfoAndFrameJson(&ctx->json_resp);
            break;

#ifdef FEATURE_DYNAMIC_RETURNPATH
        case REF_DEVICES_REQ_TYPE_SETTINGS_NETWORK_PREFERENCE:
            status = GetNetworkPreferenceAndFrameJson(&ctx->json_resp);
            break;
#endif /* FEATURE_DYNAMIC_RETURNPATH */

        case REF_DEVICES_REQ_TYPE_DEVICE_STATUS:
            status = GetDeviceStatusInfoAndFrameJson(ctx);
            break;

#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
        case REF_DEVICES_REQ_TYPE_DEVICE_STATUS_OTT_APPS:
            status = GetDeviceStatusOTTAppsInfoAndFrameJson(ctx);
            break;
#endif
        case REF_DEVICES_REQ_TYPE_DEVICE_STATUS_CA_DIAGNOSTICS:
            VWSS_LOG_INFO(("ctx->ref_devices_req_type= REF_DEVICES_REQ_TYPE_DEVICE_STATUS_CA_DIAGNOSTICS"));
            status = GetDeviceStatusCaDiagnosticsAndFrameJson(ctx);
            break;

        case REF_DEVICES_REQ_TYPE_DEVICE_STATUS_APP_DOWNLOADED_INFO:
            VWSS_LOG_INFO(("GetDeviceStatusSDLMPackageInfoAndFrameJson .."));
            status = GetDeviceStatusSDLMPackageInfoAndFrameJson(ctx);
            break;
        case REF_DEVICES_REQ_TYPE_AD_DIAGNOSTICS:
            status = GetAdDiagnosticsAndFrameJson(ctx);
            break;

        case REF_DEVICES_REQ_TYPE_DEVICE_QUOTA:
            status = GetDeviceQuotaAndFrameJson(&ctx->json_resp);
            break;

        case REF_DEVICES_REQ_TYPE_SETTINGS_USERBAND:
            status = GetUserBandSettingsAndFrameJson(ctx);
            break;
        case REF_DEVICES_REQ_TYPE_SETTINGS_SATCR_DEVICES:
            status = GetSatCrDevicesSettingsAndFrameJson(ctx);
            break;
        case REF_DEVICES_REQ_TYPE_SETTINGS_RF_PORTS:
            status = GetRFPortsSettingsAndFrameJson(ctx);
            break;
        case REF_DEVICES_REQ_TYPE_SETTINGS_PVR_SETTINGS:
            status = GetPvrSettingsInfoAndFrameJson(&ctx->json_resp);
            break;
        case REF_DEVICES_REQ_TYPE_SETTINGS_LOCAL_PVR_SETTINGS:
            status = GetLocalPvrSettingsInfoAndFrameJson(&ctx->json_resp);
            break;
        case REF_DEVICES_REQ_TYPE_SETTINGS_STANDBY_SETTINGS:
        status = GetStandbySettingsInfoAndFrameJson(&ctx->json_resp);
        break;

        case REF_DEVICES_REQ_TYPE_SETTINGS_ABR_DIAGNOSTICS:
            status = GetAbrDiagnosticsAndFrameJson(&ctx->json_resp);
            break;
        case REF_DEVICES_REQ_TYPE_DEVICE_STATUS_ABR_DIAGNOSTICS:
            status = GetAbrDiagnosticInfoAndFrameJson(&ctx->json_resp);
            break;
#ifdef FEATURE_WIFI_AP_SUPPORT
        case REF_DEVICES_REQ_TYPE_SETTINGS_WIFI_GWACCESSPOINT_CONFIGURE:
        status = GetWifiGWAccessPointParamsAndFrameJson(&ctx->json_resp);
        break;

        case REF_DEVICES_REQ_TYPE_SETTINGS_WIFI_GWACCESSPOINT_OPERATING_STATUS:
        status = GetWifiGWAccessPointOperatingStatusAndFrameJson(&ctx->json_resp);
        break;
#endif /*FEATURE_WIFI_AP_SUPPORT */
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
        case REF_DEVICES_REQ_TYPE_SETTINGS_DHCP_SERVER:
        status = GetDHCPServerInfoAndFrameJson(&ctx->json_resp);
        break;
#endif
#ifdef FEATURE_BLUETOOTH
        case REF_DEVICES_REQ_TYPE_SETTINGS_BLUETOOTH_DEVICES:
            status = GetBluetoothDevicesAndFrameJson(ctx);
            break;

        case REF_DEVICES_REQ_TYPE_SETTINGS_BLUETOOTH_SCANNING:
            status = GetBluetoothScanStatusAndFrameJson(ctx);
            break;

        case REF_DEVICES_REQ_TYPE_SETTINGS_NETWORK_BLUETOOTH:
            status = GetBluetoothSettingsAndFrameJson(ctx);
            break;
#endif /*FEATURE_BLUETOOTH */
        case REF_DEVICES_REQ_TYPE_SETTINGS_DEPLOYMENT_MODE:
            status = GetDeploymentModeInfoAndFrameJson(&ctx->json_resp);
            break;

        case REF_DEVICES_REQ_TYPE_LNB_SETTINGS_DCSS_REPROGRAM:
            status = GetDcssReprogramInfoAndFrameJson(&ctx->json_resp);
            break;

        case REF_DEVICES_REQ_TYPE_SETTINGS_REMINDER:
            status = GetReminderSettingsInfoAndFrameJson(&ctx->json_resp);
            break;

        case REF_DEVICES_REQ_TYPE_DEVICE_STATUS_REMOTE:
            status = GetDeviceStatusRemoteInfoAndFrameJson(&ctx->json_resp);
            break;

        case REF_DEVICES_REQ_TYPE_SETTINGS_BROADCAST_NETWORK_SCAN:
            status = VWSS_SP_Ref_Devices_GetBroadcastNetworksAndTSCount(ctx);
            break;

        case REF_DEVICES_REQ_TYPE_FRONTEND_CONFIGURATION:
            status = GetFrontendConfigurationAndFrameJson(&ctx->json_resp);
            break;

        case REF_DEVICES_REQ_TYPE_SETTINGS_SATCR_CONFIGURATION:
            status = GetSatcrConfigurationAndFrameJson(&ctx->json_resp);
            break;

        case REF_DEVICES_REQ_TYPE_DEVICE_STATUS_SI_DIAGNOSTICS:
            status = GetDeviceStatusSiDiagnostics(&ctx->json_resp);
            break;

        case REF_DEVICES_REQ_TYPE_SETTINGS_ACTIVE_USER_PROFILE:
            status = GetDeviceActiveUserProfileIdAndFrameJson(&ctx->json_resp);
            break;

        default:
            status = VWSS_API_STATUS_FORBIDDEN;
            VWSS_LOG_INFO(("No matching device request type"));
            break;

        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ProcessAllDevicesRequestAndFrameJSONResponse(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    UBYTE device_id[CA_STB_MAX_DATA_LENGTH] = {0};

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp,
                                         JSON_REF_DEVICE_DEVICES)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for Devices failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartArray for Settings failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject for Settings failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = GetDeviceIDAndFrameJson(&ctx->json_resp, device_id)))
    {
        VWSS_LOG_ERROR(("GetDeviceIDAndFrameJson failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = GetStbTypeAndFrameJson(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("GetStbTypeAndFrameJson failed.."));
    }
    /*Settings resp in device query resp is optional so don't throw error when settings resp failed*/
    else if (VWSS_API_STATUS_OK != GetDeviceSettingsAndFrameJson(&ctx->json_resp))
    {
        VWSS_LOG_WARN(("GetDeviceSettingsAndFrameJson failed.."));
    }
#if !defined(ENABLE_IP_CLIENT_ONEWAY)
    if (!SYSTEM_STATUS_IS_OK(status = GetDeviceQuotaAndFrameJson(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("GetDeviceQuotaAndFrameJson failed.."));
    }
#endif /*!ENABLE_IP_CLIENT_ONEWAY*/
    if (!SYSTEM_STATUS_IS_OK(status = GetDRMInfoAndFrameJson(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("GetDRMInfoAndFrameJson failed.."));
    }
#if !defined(ENABLE_IP_CLIENT_ONEWAY)
#ifdef ENABLE_SYNC_AND_GO
    else if (!SYSTEM_STATUS_IS_OK(status = GetDeviceTranscodeProfilesAndFrameJson(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("GetDeviceTranscodeProfileAndFrameJson failed.."));
    }
#endif /* ENABLE_SYNC_AND_GO */
#endif /*!ENABLE_IP_CLIENT_ONEWAY*/
    /* Active user profile ID */
    else if (!SYSTEM_STATUS_IS_OK(status = GetDeviceActiveUserProfileIdAndFrameJson(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("GetDeviceActiveUserProfileIdAndFrameJson failed.."));
    }
    /* Passing Query received from input, but path will be device specific */
    else if (!SYSTEM_STATUS_IS_OK(status = FormSelfLinksAndFrameJson(&ctx->json_resp,
        (UBYTE*)REF_REQ_PATH_DEVICES, ctx->request_params->query, device_id)))
    {
        VWSS_LOG_ERROR(("FormSelfLinksAndFrameJson internal failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject for devices failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndArray(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndArray for devices failed.."));
    }
    /* Passing Path and Query received from input */
    else if (!SYSTEM_STATUS_IS_OK(status = FormSelfLinksAndFrameJson(&ctx->json_resp,
        ctx->request_params->path, ctx->request_params->query, NULL)))
    {
        VWSS_LOG_ERROR(("FormSelfLinksAndFrameJson external failed.."));
    }
    else
    {
     /* Do Nothing */
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetDeviceIDAndFrameJson(VWS_JSON_Context_t *json_resp, UBYTE *device_id)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetDeviceId(device_id)))
    {
        VWSS_LOG_ERROR(("VWSS_UTIL_GetDeviceId failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                                         JSON_FIELD_ID,
                                         (const char *)device_id)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for id failed.."));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetStbDisplayNameAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    STORAGE_UPNP_DEVICE_SETTINGS upnp_device_settings = {0};

    VWSS_LOG_FN_ENTRY();

    if (OK != ENGAPIStorageGetUpnpDeviceSettings(&upnp_device_settings))
    {
        VWSS_LOG_ERROR(("ENGAPIStorageGetUpnpDeviceSettings failed.."));
        if (0 > sprintf((char *)upnp_device_settings.friendly_name,"%s",""))
        {
            VWSS_LOG_ERROR(("writing default friendly name failed."));
        }
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                                         JSON_REF_DEVICE_DISPLAY_NAME,
                                         (const char *)upnp_device_settings.friendly_name)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for display name failed.."));
    }
    else
    {
        /* Nothing */
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetAdultFilteringSettingsAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK; /* since this setting is optional we are not returning error */
    STORAGE_ADULT_FILTER_SETTINGS adult_filter_settings = {0};
    BOOLEAN is_adult_filtering_enabled = false;

    VWSS_LOG_FN_ENTRY();

    if(OK == STORAGE_API_GetAdultFilterSettings(&adult_filter_settings))
    {
        VWSS_LOG_INFO(("is_adult_filtering_enabled = %d",adult_filter_settings.is_adult_filter_enabled));
        if(adult_filter_settings.is_adult_filter_enabled)
        {
            is_adult_filtering_enabled = true;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Bool_Property_To_JSON(json_resp,
                                         JSON_REF_DEVICE_IS_ADULT_FILTERING_ENABLED, is_adult_filtering_enabled)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Bool_Property_To_JSON for adultFilteringEnabled failed.."));
        }
        else
        {
            /* Do Nothing */
        }
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetDeviceSettingsAndFrameJson(VWS_JSON_Context_t *json_resp)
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
    else if (!SYSTEM_STATUS_IS_OK(status = ProcessDevSettingsReqAndFrameJson(json_resp)))
    {
        VWSS_LOG_ERROR(("ProcessDevSettingsReqAndFrameJson for Settings failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject for Settings failed.."));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetDeviceQuotaAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    uint32_t percentage_available = 0;
    uint32_t percentage_used = 0;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = GetDeviceQuotaAvalible(&percentage_available,
                                         &percentage_used)))
    {
        VWSS_LOG_ERROR(("GetDeviceQuotaAvalible ENGAPI failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp,
                                         JSON_REF_DEVICE_QUOTA_INFO)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for Settings failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject for Settings failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(json_resp,
        JSON_REF_DEVICE_QUOTA_PERCENTAGE_AVAILABLE,
        percentage_available)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed for percentageAvailable !!"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(json_resp,
        JSON_REF_DEVICE_QUOTA_PERCENTAGE_USED,
        percentage_used)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed for percentageUsed !!"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject for Settings failed.."));
    }
    else
    {
        VWSS_LOG_INFO(("GetDeviceQuotaAndFrameJson completed"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetDeviceQuotaAvalible(uint32_t *percentage_available, uint32_t *percentage_used)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    ULONG full_size = 0;
    ULONG free_size = 0;
    ULONG used_size = 0;
    STORAGE_DEVICE_STATUS device_status = STORAGE_DEVICE_EVENT_UNDEF;
    ULONG current_status = E_DEVICEMAN_POWER_STATE_UNDEF;

    VWSS_LOG_FN_ENTRY();

    /* ENGAPIPluggableDeviceGetMassStorageDeviceStatus is called to get the mass
       storage device status */
    if (OK != ENGAPIPluggableDeviceGetMassStorageDeviceStatus(&device_status))
    {
        status = VWSS_API_STATUS_ERROR;
        VWSS_LOG_ERROR(("ENGAPIPluggableDeviceGetMassStorageDeviceStatus failed "));

        /* ENGAPIPluggableDeviceGetMassStorageDeviceStatus API is failing for
           internal hard disk cases, so, if the above engine API fails, get HDD
           status using ENGAPISystemGetDeviceStatus API and update the HDD
           connection status */
        if (OK != ENGAPISystemGetDeviceStatus(DEVICE_TYPE_HDD,
            E_DEVICEMAN_DEVICE_DISK1, DEVICE_STATUS_MODE_POWER_STATE,
            &current_status))
        {
            VWSS_LOG_INFO(("ENGAPISystemGetDeviceStatus failed "));
        }
        else
        {
            status = VWSS_API_STATUS_OK;
            device_status = (E_DEVICEMAN_POWER_STATE_ON == current_status) ?
                        STORAGE_DEVICE_ACTIVATED : STORAGE_DEVICE_MOUNTING_FAIL;
        }
    }
    if (STORAGE_DEVICE_ACTIVATED == device_status)
    {
        if (OK != ENGAPIXtvControlGetDiskSize(USER_PARTITION,XTV_DISK_FULL,&full_size))
        {
            VWSS_LOG_ERROR(("ENGAPIXtvControlGetDiskSize failed to get HDD full size.."));
        }
        else if (OK != ENGAPIXtvControlGetDiskSize(USER_PARTITION,XTV_DISK_FREE,&free_size))
        {
            VWSS_LOG_ERROR(("ENGAPIXtvControlGetDiskSize failed to get HDD free size.."));
        }
        else if (OK != ENGAPIXtvControlGetDiskSize(USER_PARTITION,XTV_DISK_USED,&used_size))
        {
            VWSS_LOG_ERROR(("ENGAPIXtvControlGetDiskSize failed to get HDD used size.."));
        }
        else
        {
            if(full_size != 0)
            {
              *percentage_available = (((free_size/1024) * 100)/(full_size/1024));
              *percentage_used = (((used_size/1024) * 100)/(full_size/1024));
            }
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetDRMInfoAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    const char *empty_string = "";

    VWSS_LOG_FN_ENTRY();

    /* TODO : DRM Type is HARD-CODED and DRM Properties is Empty JSON Object now. Has to be implemented in future */
    if (!SYSTEM_STATUS_IS_OK(status =
        VWS_Format_String_Property_To_JSON(json_resp, JSON_REF_DEVICE_DRM_TYPE, (const char*)empty_string)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for drm type failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp,
                                         JSON_REF_DEVICE_DRM_PROPERTIES)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for DRM failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject for DRM failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject for DRM failed.."));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

#ifdef ENABLE_SYNC_AND_GO
static SYSTEM_STATUS GetDeviceTranscodeProfilesAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    UBYTE profile_count_index = 0 ;
    UBYTE transcode_profile_count = 0;
    VWSS_TRANSCODER_CONFIG *transcoder_config = NULL;

    const TRANSCODER_PROFILEPROBPRINTER transcode_property_get_methods [] =
    {
        TRANSCODER_PrintVideoEncodingFormat,
        TRANSCODER_PrintVideoEncodingProfile,
        TRANSCODER_PrintVideoEncodingProfileLevel,
        TRANSCODER_PrintAudioEncodingFormat,
        TRANSCODER_PrintAudioEncodingProfile,
        TRANSCODER_PrintAudioEncodingProfileLevel,
        TRANSCODER_PrintVideoEncodingResolution,
        TRANSCODER_PrintVideoEncodingFrameRate,
        TRANSCODER_PrintVideoEncodingAspectRatio,
        TRANSCODER_PrintMuxerBitRate,
        NULL
    };

    VWSS_LOG_FN_ENTRY();

    if (NULL == (transcoder_config = VWSS_TRANSCODE_GetTranscoderConfig()))
    {
        VWSS_LOG_ERROR(("VWSS_TRANSCODE_GetTranscoderConfig for transcode failed.."));
    }
    else if ( transcoder_config->num_profiles )
    {
        transcode_profile_count = transcoder_config->num_profiles;

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp,
                                             JSON_REF_DEVICE_TRANSCODE_PROFILES)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem for transcode profiles failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartArray for transcode profiles failed.."));
        }
        else
        {
            for (profile_count_index = 0; profile_count_index < transcode_profile_count; profile_count_index++)
            {
                if ( profile_count_index )
                {
                    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, NULL)))
                    {
                        VWSS_LOG_ERROR(("VWS_JSON_AddItem for transcode profiles loop failed.."));
                        break;
                    }
                }

                if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
                {
                    VWSS_LOG_ERROR(("VWS_JSON_StartObject for transcode profiles loop failed.."));
                    break;
                }
                else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                    JSON_FIELD_ID, (const char *)transcoder_config->profiles[profile_count_index].profile_name)))
                {
                    VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for transcode profiles name failed.."));
                    break;
                }
                else if (!SYSTEM_STATUS_IS_OK(status = GetEachTranscodeProfilePropertiesAndFrameJson
                    (json_resp, profile_count_index, transcode_property_get_methods)))
                {
                    VWSS_LOG_ERROR(("GetEachTranscodeProfilePropertiesAndFrameJson for transcode profiles loop failed.."));
                    break;
                }
                else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
                {
                    VWSS_LOG_ERROR(("VWS_JSON_EndObject for transcode profiles loop failed.."));
                    break;
                }
            }

            if (SYSTEM_STATUS_IS_OK(status))
            {
                status = VWS_JSON_EndArray(json_resp);
            }
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetEachTranscodeProfilePropertiesAndFrameJson(
                        VWS_JSON_Context_t *json_resp,
                        UBYTE transcode_profile_index,
                        const TRANSCODER_PROFILEPROBPRINTER transcode_property_get_methods[])
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    UBYTE loop_index = 0;
    char keyword[MAX_STRING_LENG] = {0};
    int keyword_length = 0;

    const char *profile_json_items[MAX_ITEMS_IN_TRANSCODE_PROFILE] =
    {
         JSON_REF_DEVICE_TRANSCODE_VIDEO_FORMAT,
         JSON_REF_DEVICE_TRANSCODE_VIDEO_ENCODE_PROFILE,
         JSON_REF_DEVICE_TRANSCODE_VIDEO_ENCODE_LEVEL,
         JSON_REF_DEVICE_TRANSCODE_AUDIO_FORMAT,
         JSON_REF_DEVICE_TRANSCODE_AUDIO_ENCODE_PROFILE,
         JSON_REF_DEVICE_TRANSCODE_AUDIO_ENCODE_LEVEL,
         JSON_REF_DEVICE_TRANSCODE_RESOLUTION,
         JSON_REF_DEVICE_TRANSCODE_FRAME_RATE,
         JSON_REF_DEVICE_TRANSCODE_ASPECT_RATIO,
         JSON_REF_DEVICE_TRANSCODE_BIT_RATE
    };

/* As per defined spec : Transcode Profile Name Format
 * "Profile_VideoFormat_VideoEncodeProfile_VideoEncodeProfileLevel_AudioFormat_AudioEncodeProfile_AudioEncodeProfileLevel_Resolution_FrameRate_AspectRatio"
 *
 * Example : "Profile_AVC_BP_L4_AAC_ADTS_HE_1280x720_25FPS_16X9_2048Kbps"
 *
 * Profile_VideoFormat[AVC]
 * VideoEncodeProfile[BP]
 * VideoEncodeProfileLevel[L4]
 * AudioFormat[AAC_ADTS]
 * AudioEncodeProfile[HE]
 * AudioEncodeProfileLevel["not supported for now"]
 * Resolution[1280x720]
 * FrameRate[25FPS]
 * AspectRatio[16X9]
 * BitRate[2048Kbps]
 *
 * Calling appropiate Core Transcode functiona to get the value of each transcode properties
*/

    VWSS_LOG_FN_ENTRY();

    for (loop_index = 0; loop_index < MAX_ITEMS_IN_TRANSCODE_PROFILE; loop_index++)
    {
        memset_s((void *)keyword, MAX_STRING_LENG, 0, MAX_STRING_LENG);
        keyword_length = 0;

        status = transcode_property_get_methods[loop_index](
                                transcode_profile_index,
                                keyword,
                                &keyword_length);
        if ( keyword_length )
        {
            keyword[keyword_length] = '\0';
            if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp, profile_json_items[loop_index], (const char *)keyword)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed for Profile properties"));
                break;
            }
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}
#endif /* ENABLE_SYNC_AND_GO*/

static SYSTEM_STATUS GetDeviceActiveUserProfileIdAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    char user_id_str[VWS_TEMP_STRING_LENGTH_32B] = {0};
    NVRAM_ACTIVE_USER active_user = {0};
    USHORT user_id = 0;

    VWSS_LOG_FN_ENTRY();

    if (CLIENT_IsUserProfileEnabled() == TRUE)
    {
        if (STORAGE_API_GetActiveUser(&active_user) == OK)
        {
            user_id = active_user.user_id;
        }
        else
        {
            VWSS_LOG_ERROR(("STORAGE_API_GetActiveUser failed.."));
        }
    }
    else
    {
        user_id = DEFAULT_USER_ID;
    }

    snprintf((char *)user_id_str, VWS_TEMP_STRING_LENGTH_32B, "%d", user_id);

    if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                                         JSON_REF_DEVICE_USER_PROFILE_ID, user_id_str)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for user profile id failed.."));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetLastTunedChannelAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    SERVICE_CHANNEL_NUM last_tuned_channel = 0;
    UBYTE service_id[MAX_SERVICE_IDS_LENGTH] = {0};

    VWSS_LOG_FN_ENTRY();

    if (OK != ENGAPIStorageGetLastTunedChannel(&last_tuned_channel))
    {
        VWSS_LOG_ERROR(("ENGAPIStorageGetLastTunedChannel Failed for lastChannel"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status =
        DPPService_API_GetServiceIDByLCN(last_tuned_channel, (char *)service_id)))
    {
        VWSS_LOG_ERROR(("DPPService_API_GetServiceIDByLCN Failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status =
        VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_LAST_CHANNEL, (const char *)service_id)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed for lastChannel"));
    }
    else
    {
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetStbTypeAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    UBYTE device_type[MAX_STRING_LENG] = {0};

    VWSS_LOG_FN_ENTRY();

#ifdef ENABLE_SYNC_AND_GO
    if (ERR_IS_OK(strncpy_s((char *)device_type, sizeof(device_type), "STB-GW", strlen("STB-GW"))))
#else
    if (ERR_IS_OK(strncpy_s((char *)device_type, sizeof(device_type), "PVR", strlen("PVR"))))
#endif
    {
        if (!SYSTEM_STATUS_IS_OK(status =
            VWS_Format_String_Property_To_JSON(json_resp,
                JSON_REF_DEVICE_TYPE, (const char *)device_type)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed for device type"));
        }
        else
        {
            status = VWSS_API_STATUS_OK;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS FormSelfLinksAndFrameJson(VWS_JSON_Context_t *json_resp,
                                UBYTE* self_uri_path, UBYTE* self_uri_query, UBYTE *device_id)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE self_ref[VWS_TEMP_STRING_LENGTH_128B] = { '\0' };

    VWSS_LOG_FN_ENTRY();

    if (self_uri_path && device_id && self_uri_query)
    {
        /* Expected format : Device_Path / Device_Id ? Device_Query */
        sprintf((char *)self_ref, "%s/%s?%s", self_uri_path, device_id, self_uri_query);
    }
    else if (self_uri_path && device_id )
    {
        /* Expected format : Device_Path / Device_Id */
        sprintf((char *)self_ref, "%s/%s", self_uri_path, device_id);
    }
    else if (self_uri_path)
    {
        /* Expected format : Device_Path */
        sprintf((char *)self_ref, "%s", self_uri_path);
    }
    else
    {
        VWSS_LOG_ERROR(("Basic data passed as NULL.....so failed.."));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, JSON_FIELD_LINKS)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem for links failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject for links failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Link_To_JSON(json_resp, JSON_FIELD_LINK_SELF,
                    (const char *)self_ref, HTTP_REQ_GET, FALSE)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Link_To_JSON for links failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject for links failed.."));
        }
        else
        {
            /* Do Nothing */
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetAudioLanguageAndFrameJson(VWS_JSON_Context_t* json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    NVRAM_SYSTEM_SETTINGS nvram_system_settings = {0};
    UBYTE audio_lang[LANG_CODE_STR_LEN+1] = {0};

    VWSS_LOG_FN_ENTRY();

    if (OK == STORAGE_API_GetSystemSettings(&nvram_system_settings))
    {
        VWSS_LOG_INFO((" STORAGE_API_GetSystemSettings nvram_system_settings.audio_language_1.lang[%c%c%c]",
                                                nvram_system_settings.audio_language_1.lang[0],
                                                nvram_system_settings.audio_language_1.lang[1],
                                                nvram_system_settings.audio_language_1.lang[2]));
        if (ERR_IS_OK(strncpy_s((char *)audio_lang, sizeof(LANG_CODE_STR_LEN+1),
            (const char *)nvram_system_settings.audio_language_1.lang, sizeof(nvram_system_settings.audio_language_1.lang))))
        {
            status = VWS_Format_String_Property_To_JSON(json_resp, JSON_REF_DEVICE_AUDIO_LANGUAGE, (const char *)audio_lang);
        }
        else
        {
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}


static SYSTEM_STATUS GetSubtitleLanguageAndFrameJson(VWS_JSON_Context_t* json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    NVRAM_SYSTEM_SETTINGS nvram_system_settings = {0};
    UBYTE subt_lang[LANG_CODE_STR_LEN+1] = {0};

    VWSS_LOG_FN_ENTRY();

    if (OK == STORAGE_API_GetSystemSettings(&nvram_system_settings))
    {
        VWSS_LOG_INFO((" STORAGE_API_GetSystemSettings nvram_system_settings.subtitle_language_1.lang[%c%c%c]",
                                                nvram_system_settings.subtitle_language_1.lang[0],
                                                nvram_system_settings.subtitle_language_1.lang[1],
                                                nvram_system_settings.subtitle_language_1.lang[2]));
        if (ERR_IS_OK(strncpy_s((char *)subt_lang, sizeof(LANG_CODE_STR_LEN+1),
            (const char *)nvram_system_settings.subtitle_language_1.lang, sizeof(nvram_system_settings.subtitle_language_1.lang))))
        {
            status = VWS_Format_String_Property_To_JSON(json_resp, JSON_REF_DEVICE_SUBTITLE_LANGUAGE, (const char *)subt_lang);
        }
        else
        {
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}


static SYSTEM_STATUS GetBootloader3VersionAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;  /* Failure to fetch BL3/BL2 IP version shall be ignored */
    UBYTE data[MAX_STB_PROP_DATA_LENGTH] = {0};
    ULONG length = 0;
    USHORT bl3_version = 0;

    VWSS_LOG_FN_ENTRY();

    if (OK != ENGAPIDiagnosticsGetSTBProperty(PROPERTY_BSL3_SW_VER, (UBYTE *)&data, &length))
    {
        VWSS_LOG_ERROR(("ENGAPIDiagnosticsGetSTBProperty failed !!"));
    }
    else
    {
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, NULL)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem failed."));
        }
        else
        {
            bl3_version = (USHORT)STRING_TO_ULONG((const char*)data,NULL,HEX_BASE);

            if (OK != APPBASE_Itoa(bl3_version, data, DECIMAL_BASE))
            {
                VWSS_LOG_ERROR(("APPBASE_Itoa failed !!"));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
            {
               VWSS_LOG_ERROR(("VWS_JSON_StartObject for GetBootloader3VersionAndFrameJson failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
               JSON_REF_DEVICE_SW_COMPO, (const char *)JSON_REF_DEVICE_SW_COMPO_BOOTLOADER3)))
            {
               VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for GetBootloader3VersionAndFrameJson failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                    JSON_REF_DEVICE_SW_COMPO_VERSION, (const char *)data)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed for manufacture name !!"));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
            {
               VWSS_LOG_ERROR(("VWS_JSON_EndObject failed."));
            }
            else
            {
                status = VWSS_API_STATUS_OK;
            }
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}


static SYSTEM_STATUS GetLoaderconfigVersionAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;  /* Failure to fetch LC version shall be ignored */
    UBYTE data[MAX_STB_PROP_DATA_LENGTH] = {0};
    ULONG length = 0;
    USHORT bl2cfg_version = 0;

    VWSS_LOG_FN_ENTRY();

    if (OK != ENGAPIDiagnosticsGetSTBProperty(PROPERTY_BSL2_CONFIG_SW_VER, (UBYTE *)&data, &length))
    {
        VWSS_LOG_ERROR(("ENGAPIDiagnosticsGetSTBProperty failed !!"));
    }
    else
    {
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, NULL)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem failed."));
        }
        else
        {
            bl2cfg_version = (USHORT)STRING_TO_ULONG((const char*)data,NULL,HEX_BASE);

            if (OK != APPBASE_Itoa(bl2cfg_version, data, DECIMAL_BASE))
            {
                VWSS_LOG_ERROR(("APPBASE_Itoa failed !!"));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
            {
               VWSS_LOG_ERROR(("VWS_JSON_StartObject for GetLoaderconfigVersionAndFrameJson failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
               JSON_REF_DEVICE_SW_COMPO, (const char *)JSON_REF_DEVICE_SW_COMPO_LOADERCONFIG)))
            {
               VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for GetLoaderconfigVersionAndFrameJson failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                    JSON_REF_DEVICE_SW_COMPO_VERSION, (const char *)data)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed for manufacture name !!"));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
            {
               VWSS_LOG_ERROR(("VWS_JSON_EndObject failed."));
            }
            else
            {
                status = VWSS_API_STATUS_OK;
            }
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetVerifierVersionAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;  /* Failure to fetch verifier version shall be ignored */
    DIAGNOSTICS_CA ca_data = {0};

    VWSS_LOG_FN_ENTRY();

    if (OK != GetCaDiagnosticsDataModel(&ca_data))
    {
        VWSS_LOG_ERROR(("Get verifier failed!"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, NULL)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem failed."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject for GetVerifierVersionAndFrameJson failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
        JSON_REF_DEVICE_SW_COMPO, (const char *)JSON_REF_DEVICE_SW_COMPO_VERIFIER)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for GetVerifierVersionAndFrameJson failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_SW_COMPO_VERSION, (const char *)ca_data.CAVersionString)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed for CaDiagnostics version !!"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject failed."));
    }
    else
    {
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetVgvVersionAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;  /* Failure to fetch VGV IP version shall be ignored */
    DIAGNOSTICS_CA ca_data = {0};

    VWSS_LOG_FN_ENTRY();

    if (OK != GetCaDiagnosticsDataModel(&ca_data))
    {
        VWSS_LOG_ERROR(("Get CaDiagnostics failed!"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, NULL)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem failed."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject for GetVgvVersionAndFrameJson failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
        JSON_REF_DEVICE_SW_COMPO, (const char *)JSON_REF_DEVICE_SW_COMPO_VGV)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for GetVgvVersionAndFrameJson failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_SW_COMPO_VERSION, (const char *)ca_data.vgvVersion)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed for VGV version !!"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject failed."));
    }
    else
    {
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);

    return status;
}

static SYSTEM_STATUS GetDRMAVersionAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;  /* Failure to fetch DRMA version shall be ignored */
    DIAGNOSTICS_DRMA drma_data = {0};

    VWSS_LOG_FN_ENTRY();

    if(OK != ENGAPIDiagnosticsGetDRMADiagnostics(&drma_data))
    {
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        VWSS_LOG_ERROR(("ENGAPIDiagnosticsGetDRMADiagnostics failed !!"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, NULL)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem failed."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject for GetDRMAVersionAndFrameJson failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                                                                              JSON_REF_DEVICE_SW_COMPO, (const char *)JSON_REF_DEVICE_SW_COMPO_DRMA)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for GetDRMAVersionAndFrameJson failed.."));
    }
    else if (FALSE == VWSS_UTIL_IsAscii(drma_data.DRMAVersionString, sizeof(DIAGNOSTICS_DRMA)))
    {
         VWSS_LOG_INFO(("VWSS_UTIL_IsAscii failed for DRM version string, using default value"));
         memset_s(drma_data.DRMAVersionString, sizeof(DIAGNOSTICS_DRMA), 0, sizeof(DIAGNOSTICS_DRMA));
         strncpy_s((void *)drma_data.DRMAVersionString, sizeof(DIAGNOSTICS_DRMA),
                   (const void *)STRING_INFORMATION_NOT_AVAILABLE, strnlen_s(STRING_INFORMATION_NOT_AVAILABLE, sizeof(DIAGNOSTICS_DRMA)));
    }

    if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                                                                              JSON_REF_DEVICE_SW_COMPO_VERSION, (const char*)drma_data.DRMAVersionString)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed for DRMA version !!"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject failed."));
    }
    else
    {
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetCURLAndSSLVersionAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;  /* Failure to fetch SSL version shall be ignored */
    DIAGNOSTICS_CURL_DATA curl_data = {0};

    VWSS_LOG_FN_ENTRY();

    /* Get CURL from API
     * If Success add it into Json response
     */
    if (OK == ENGAPIDiagnosticsGetCURLData(&curl_data))
    {
        /* CURL Version framing */
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, NULL)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem failed."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject for GetCURLAndSSLVersionAndFrameJson failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_SW_COMPO, (const char *)JSON_REF_DEVICE_SW_COMPO_CURL)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for GetCURLAndSSLVersionAndFrameJson failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                JSON_REF_DEVICE_SW_COMPO_VERSION, (const char *)curl_data.curl_version_string)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed for CURL version !!"));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject failed."));
        }
        else
        {
            status = VWSS_API_STATUS_OK;
        }

        /* SSL Version framing */
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, NULL)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem failed."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject for GetCURLAndSSLVersionAndFrameJson failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_SW_COMPO, (const char *)JSON_REF_DEVICE_SW_COMPO_SSL)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for GetCURLAndSSLVersionAndFrameJson failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                JSON_REF_DEVICE_SW_COMPO_VERSION, (const char *)curl_data.ssl_version_string)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed for SSL version !!"));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject failed."));
        }
        else
        {
            status = VWSS_API_STATUS_OK;
        }
    }
    else
    {
        VWSS_LOG_ERROR(("ENGAPIDiagnosticsGetCURLData for GetCURLAndSSLVersionAndFrameJson failed.."));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetManufactureNameAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    UBYTE data[MAX_STB_PROP_DATA_LENGTH] = {0};
    ULONG length = 0;

    VWSS_LOG_FN_ENTRY();

    if (OK != ENGAPIDiagnosticsGetSTBProperty(PROPERTY_MANUFACTURER_NAME, (UBYTE *)&data, &length))
    {
        VWSS_LOG_ERROR(("ENGAPIDiagnosticsGetSTBProperty failed !!"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_MANUFACTURER_NAME, (const char *)data)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed for manufacture name !!"));
    }
    else
    {
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}
static SYSTEM_STATUS GetStbIdAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    STATUS temp_status = ERROR;
    UBYTE data[MAX_STB_PROP_DATA_LENGTH] = {0};
    ULONG length = 0;

    VWSS_LOG_FN_ENTRY();

    temp_status = ENGAPIDiagnosticsGetSTBProperty(PROPERTY_STB_ID, (UBYTE *)&data, &length);
    if (OK == temp_status)
    {
        /* Default stb_id string if defined */
        if ((INVALID_STB_ID == data[0]) && (OK == CLIENT_GetDefaultStbId(data, length)))
        {
            VWSS_LOG_INFO(("CLIENT_GetDefaultStbId: data[%s] length[%d]", data, length));
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                JSON_REF_DEVICE_STB_SERIAL_NUM, (const char *)data)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed for stb id !!"));
        }
        else
        {
            status = VWSS_API_STATUS_OK;
        }
    }
    else
    {
        VWSS_LOG_ERROR(("ENGAPIDiagnosticsGetSTBProperty failed, status[%d]!!", temp_status));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}
static SYSTEM_STATUS GetModelNameAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    UBYTE data[MAX_STB_PROP_DATA_LENGTH] = {0};
    ULONG length = 0;

    VWSS_LOG_FN_ENTRY();

    if (OK != ENGAPIDiagnosticsGetSTBProperty(PROPERTY_MODEL_NAME, (UBYTE *)&data, &length))
    {
        VWSS_LOG_ERROR(("ENGAPIDiagnosticsGetSTBProperty failed !!"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
        JSON_REF_DEVICE_MODEL_NAME, (const char *)data)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed for model !!"));
    }
    else
    {
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetOSNameVersionAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    const char *OS_Name = {"IB"};
    const char *OS_Version = {"10"};

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
        JSON_REF_DEVICE_OS_NAME, OS_Name)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed for OS Name !!"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
        JSON_REF_DEVICE_OS_VERSION, OS_Version)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed for OS Version !!"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetAppVersionAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    ULONG releaseNum = 0;
    UBYTE num_as_str[MAX_STRING_LENG] = {0};

    VWSS_LOG_FN_ENTRY();

    if (OK == ENGAPIDiagnosticsGetOriginalReleaseNumber(&releaseNum))
    {
        LONG_INT_TO_STRING(num_as_str,releaseNum);
        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_APP_VERSION, (const char *)&num_as_str)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed for APP Version !!"));
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetBoxIpAddressAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    UBYTE ip_type[MAX_STRING_LENG] = {0};
    UBYTE ip_address[MAX_IP_ADDR_LEN] = {'\0'};
    UBYTE temp_ip_address[MAX_IP_ADDR_LEN] = {'\0'};
    IP_VERSION version = 0;

    VWSS_LOG_FN_ENTRY();

    if (OK == ENGAPIStorageGetIPParameter(IP_PARAMETER_ADDRESS, temp_ip_address, &version))
    {
        if (version == IP_VERSION_IPV4 &&
            ERR_IS_OK(strncpy_s((char *)ip_type, MAX_STRING_LENG, "IPv4", strlen("IPv4"))))
        {
            sprintf((char *)ip_address, "%d.%d.%d.%d", temp_ip_address[0],temp_ip_address[1],temp_ip_address[2],temp_ip_address[3]);
            status = VWSS_API_STATUS_OK;
        }
        else if (version == IP_VERSION_IPV6 &&
            ERR_IS_OK(strncpy_s((char *)ip_type, MAX_STRING_LENG, "IPv6", strlen("IPv6"))))
        {
            status = VWSS_API_STATUS_OK;
        }

        if (VWSS_API_STATUS_OK == status)
        {
            if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp,
                                                 JSON_REF_DEVICE_ITEM_IP_ADDRESSES)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_AddItem for IP address failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_StartArray for IP address failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_StartObject for IP address failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                JSON_REF_DEVICE_IP_ADDRESS, (const char *)&ip_address)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for IP address failed !!"));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                JSON_REF_DEVICE_IP_TYPE, (const char *)&ip_type)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for IP address failed !!"));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_EndObject for IP address failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndArray(json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_EndArray for IP address failed.."));
            }
            else
            {
                status = VWSS_API_STATUS_OK;
            }
        }
    }
    else
    {
        /* /devices query can be served without networkInfo also.*/
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

#ifdef FEATURE_ALL_SUBTITLING_SERVICES
static SYSTEM_STATUS AddSubTitleTracksInfo(SP_REF_DEVICES_CONTEXT *ctx, XCONNECTION xconn)
{
    ENGINE_SUBTITLE_PROPERTIES engine_subtitle_prop = {{{0}},{0}};
    NVRAM_GENERAL_SETTINGS_EX general_settings = {0};
    UBYTE subtitle_buf[VWS_TEMP_STRING_LENGTH_32B] = {0};
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    XSTATUS xstatus = XSTATUS_ERROR;
    USHORT subtitle_count = 0;
    USHORT active_idx = 0;
    USHORT idx = 0;
    SUBTITLE_USER_PREF subt_pref = PREF_ENABLE_NONE;
    BOOLEAN subtitle_display_state = 0;
    BOOLEAN is_subtitle_active = TRUE;

    VWSS_LOG_FN_ENTRY();

    if (OK !=  STORAGE_API_GetGeneralSettingsEx(&general_settings))
    {
        VWSS_LOG_ERROR(("STORAGE_API_GetGeneralSettingsEx failed."));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else
    {
        subt_pref = (SUBTITLE_USER_PREF)general_settings.subtitle_preference;
        VWSS_LOG_INFO(("STORAGE_API_GetGeneralSettingsEx: subt_pref[%d]", subt_pref));

        xstatus = ENGAPIStreamGetSubtitleTrackCount(&subtitle_count, xconn);

        if ((xstatus == XSTATUS_OK) && (subtitle_count > 0))
        {
            if ((subt_pref != PREF_ENABLE_NONE) &&
                (XSTATUS_OK != (ENGAPIStreamGetActiveSubtitleTrack(&active_idx, xconn))))
            {
                is_subtitle_active = FALSE;
                VWSS_LOG_WARN(("ENGAPIStreamGetActiveSubtitleTrack failed, may be subtitle is disabled"));
            }

            if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp, JSON_REF_DEVICE_SUBTITLE_TRACKS)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_AddItem failed."));
                status = VWSS_API_STATUS_ERROR;
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(&ctx->json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_StartArray failed."));
                status = VWSS_API_STATUS_ERROR;
            }
            else
            {
                for (idx=0; idx < subtitle_count; idx++)
                {
                    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp, NULL)))
                    {
                        VWSS_LOG_ERROR(("VWS_JSON_AddItem failed."));
                    }
                    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
                    {
                        VWSS_LOG_ERROR(("VWS_JSON_StartObject failed."));
                    }
                    else if (XSTATUS_OK == (xstatus = ENGAPIStreamGetSubtitleTrackProperties(idx, xconn, &engine_subtitle_prop)))
                    {
                        APPBASE_Itoa(idx, (UBYTE *)&(subtitle_buf), DECIMAL_BASE);

                        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON
                            (&ctx->json_resp, JSON_FIELD_ID, (const char*)subtitle_buf)))
                        {
                            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed."));
                        }
                        /* Text Track kind, for now only SUB-TITLES are supported.
                        TODO : In Future, if other kinds like CLOSED CAPTIONS,
                         METADATA, etc are supported code has to be changed.*/
                        else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON
                            (&ctx->json_resp, JSON_REF_DEVICE_ITEM_KIND, (const char*)JSON_REF_DEVICE_TEXT_SUBTITLES)))
                        {
                            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed."));
                        }
                        else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON
                            (&ctx->json_resp, JSON_REF_DEVICE_ITEM_LANGUAGE, (const char*)engine_subtitle_prop.iso_lang.lang)))
                        {
                            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed."));
                        }
                        /* if user subtitle preference is NONE , no need to consider active index status */
                        else if ((subt_pref != PREF_ENABLE_NONE) && (is_subtitle_active) && (idx == active_idx))
                        {
                            ENGAPISystemGetSubtitleDisplayState(&subtitle_display_state);
                            status = VWS_Format_String_Property_To_JSON(&ctx->json_resp, JSON_REF_DEVICE_ITEM_MODE,
                                (subtitle_display_state)?(JSON_REF_DEVICE_SUBTITLE_SHOWING):(JSON_REF_DEVICE_SUBTITLE_HIDDEN));
                            status |= VWS_Format_String_Property_To_JSON(&ctx->json_resp,
                                JSON_REF_DEVICE_SUBTITLE_READINESS_STATE, JSON_REF_DEVICE_SUBTITLE_LOADED);
                        }
                        else
                        {
                            status = VWS_Format_String_Property_To_JSON(&ctx->json_resp,
                                JSON_REF_DEVICE_ITEM_MODE, JSON_REF_DEVICE_SUBTITLE_DISABLED);
                            status |= VWS_Format_String_Property_To_JSON(&ctx->json_resp,
                                JSON_REF_DEVICE_SUBTITLE_READINESS_STATE, JSON_REF_DEVICE_SUBTITLE_NOT_LOADED);
                        }

                        if (SYSTEM_STATUS_IS_OK(status))
                        {
                            if (SYSTEM_STATUS_IS_OK(VWSS_UTIL_MapLangCodeToLanguageName
                                (engine_subtitle_prop.iso_lang.lang, subtitle_buf)))
                            {
                                 status = VWS_Format_String_Property_To_JSON
                                (&ctx->json_resp, JSON_REF_DEVICE_ITEM_LABEL, (const char*)subtitle_buf);
                            }
                        }
                    }

                    if ((SYSTEM_STATUS_IS_OK(status)) && (xstatus == XSTATUS_OK))
                    {
                        status = VWS_JSON_EndObject(&ctx->json_resp);
                    }
                    else
                    {
                        VWSS_LOG_ERROR(("Error while framing JSON or ENGAPIStreamGetSubtitleTrackProperties failed "));
                        status = VWSS_API_STATUS_ERROR;
                        break;
                    }
                }
                if (SYSTEM_STATUS_IS_OK(status))
                {
                    status = VWS_JSON_EndArray(&ctx->json_resp);
                }
            }
        }
        else if (xstatus != XSTATUS_OK)
        {
            VWSS_LOG_ERROR(("ENGAPIStreamGetSubtitleTrackCount failed."));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}
#endif /* FEATURE_ALL_SUBTITLING_SERVICES */

static SYSTEM_STATUS ProcessDevSettingsReqAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    uint32_t total_userband = 0;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = GetStbDisplayNameAndFrameJson(json_resp)))
    {
        VWSS_LOG_ERROR(("GetStbDisplayNameAndFrameJson failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = GetLastTunedChannelAndFrameJson(json_resp)))
    {
        VWSS_LOG_ERROR(("GetLastTunedChannelAndFrameJson failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = GetAudioLanguageAndFrameJson(json_resp)))
    {
        VWSS_LOG_ERROR(("GetAudioLanguageAndFrameJson failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = GetSubtitleLanguageAndFrameJson(json_resp)))
    {
        VWSS_LOG_ERROR(("GetSubtitleLanguageAndFrameJson failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = GetManufactureNameAndFrameJson(json_resp)))
    {
        VWSS_LOG_ERROR(("GetManufactureNameAndFrameJson failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = GetModelNameAndFrameJson(json_resp)))
    {
        VWSS_LOG_ERROR(("GetModelNameAndFrameJson failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = GetOSNameVersionAndFrameJson(json_resp)))
    {
        VWSS_LOG_ERROR(("GetOSNameVersionAndFrameJson failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = GetAppVersionAndFrameJson(json_resp)))
    {
        VWSS_LOG_ERROR(("GetAppVersionAndFrameJson failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = GetBoxIpAddressAndFrameJson(json_resp)))
    {
        VWSS_LOG_ERROR(("GetBoxIpAddressAndFrameJson failed.."));
    }
#if !defined(ENABLE_IP_CLIENT_ONEWAY) /*IPC ONEWAY box does not have these devices, should be handled genericly later*/
    else if ((TRUE == VWSS_SP_Ref_Devices_CheckFrontEndType(SATELLITE_FRONTEND)) && !SYSTEM_STATUS_IS_OK(status = GetTunerSettingsAndFrameJson(json_resp)))
    {
        VWSS_LOG_ERROR(("GetTunerSettingsAndFrameJson failed.."));
    }
    else if ((TRUE == VWSS_SP_Ref_Devices_CheckFrontEndType(SATELLITE_FRONTEND)) && (!SYSTEM_STATUS_IS_OK(status = GetLNBSettingsAndFrameJson(json_resp))))
    {
        VWSS_LOG_ERROR(("GetLNBSettingsAndFrameJson failed.."));
    }
    else if ((TRUE == VWSS_SP_Ref_Devices_CheckFrontEndType(SATELLITE_FRONTEND)) && (!SYSTEM_STATUS_IS_OK(status = GetLNBModeAndFrameJson(json_resp))))
    {
        VWSS_LOG_ERROR(("GetLNBModeAndFrameJson failed.."));
    }
#endif/*!ENABLE_IP_CLIENT_ONEWAY*/
    else if (!SYSTEM_STATUS_IS_OK(status = GetFtiSetupDoneAndFrameJson(json_resp)))
    {
        VWSS_LOG_ERROR(("GetFtiSetupDoneAndFrameJson failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = GetAdultFilteringSettingsAndFrameJson(json_resp)))
    {
        VWSS_LOG_ERROR(("GetAdultFilteringSettingsAndFrameJson failed.."));
    }
#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
    else if (!SYSTEM_STATUS_IS_OK(status = GetDevDefaultgatewaySettingAndFrameJson(json_resp)))
    {
        VWSS_LOG_ERROR(("GetDevDefaultgatewaySettingAndFrameJson failed.."));
    }
#endif
    /* standby settings */
    else if (!SYSTEM_STATUS_IS_OK(status = GetStandbySettingsInfoAndFrameJson(json_resp)))
    {
        VWSS_LOG_WARN(("GetStandbySettingsInfoAndFrameJson failed..."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = GetVideoOutputSettingsAndFrameJson(json_resp)))
    {
        VWSS_LOG_ERROR(("GetVideoOutputSettingsAndFrameJson failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = GetAudioOutputSettingsAndFrameJson(json_resp)))
    {
        VWSS_LOG_ERROR(("GetAudioOutputSettingsAndFrameJson failed.."));
    }
#if !defined(ENABLE_IP_CLIENT_ONEWAY)
    else if (!SYSTEM_STATUS_IS_OK(status = GetAbrDiagnosticsAndFrameJson(json_resp)))
    {
        VWSS_LOG_ERROR(("GetAbrDiagnosticsAndFrameJson failed.."));
    }
#endif/*!ENABLE_IP_CLIENT_ONEWAY*/
   /*userBand resp in settings query resp is optional so don't throw error when userBand resp failed*/
#if !defined(ENABLE_IP_CLIENT_ONEWAY)
    if (VWSS_API_STATUS_OK != FillUserBandConfigDetails(json_resp, &total_userband))
    {
        VWSS_LOG_WARN(("FillUserBandConfigDetails failed.."));
    }
#endif/*!ENABLE_IP_CLIENT_ONEWAY*/

    /* localPVREnableStatus resp in settings query resp is optional, so don't throw error */
    if (!SYSTEM_STATUS_IS_OK(GetLocalPvrSettingsInfoAndFrameJson(json_resp)))
    {
        VWSS_LOG_ERROR(("GetLocalPvrSettingsInfoAndFrameJson failed.."));
    }

    if (!SYSTEM_STATUS_IS_OK(GetDeploymentModeInfoAndFrameJson(json_resp)))
    {
        VWSS_LOG_ERROR(("GetDeploymentModeInfoAndFrameJson failed..."));
    }

    if (!SYSTEM_STATUS_IS_OK(GetReminderSettingsInfoAndFrameJson(json_resp)))
    {
        VWSS_LOG_ERROR(("GetReminderSettingsInfoAndFrameJson failed..."));
    }
    if (!SYSTEM_STATUS_IS_OK(GetScreenTimeoutSettingsInfoAndFrameJson(json_resp)))
    {
        VWSS_LOG_ERROR(("GetScreenTimeoutSettingsInfoAndFrameJson failed..."));
    }
    if (!SYSTEM_STATUS_IS_OK(GetFrontendConfigurationAndFrameJson(json_resp)))
    {
        VWSS_LOG_ERROR(("GetFrontendConfigurationAndFrameJson failed..."));
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapVideoResolutionToString(VIDEO_MODE video_mode,
                                             _out_ UBYTE *video_resolution_str)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    const char* temp_string = NULL;

    VWSS_LOG_FN_ENTRY();

    switch (video_mode.resolution)
    {
    case DR_PASS_THROUGH:
        temp_string = JSON_REF_DEVICE_VIDEO_RESOLUTION_TV_PREFERRED;
        break;

    case DR_640X480P:
        temp_string = JSON_REF_DEVICE_VIDEO_RESOLUTION_640X480P;
        break;

    case DR_720X480I:
        temp_string = JSON_REF_DEVICE_VIDEO_RESOLUTION_480I;
        break;

    case DR_720X480P:
        temp_string = JSON_REF_DEVICE_VIDEO_RESOLUTION_480P;
        break;

    case DR_720X576I:
        temp_string = JSON_REF_DEVICE_VIDEO_RESOLUTION_576I;
        break;

    case DR_720X576P:
        temp_string = JSON_REF_DEVICE_VIDEO_RESOLUTION_576P;
        break;

    case DR_1280X720P:
        temp_string = JSON_REF_DEVICE_VIDEO_RESOLUTION_720P;
        break;

    case DR_1920X1080I:
        temp_string = JSON_REF_DEVICE_VIDEO_RESOLUTION_1080I;
        break;

    case DR_1920X1080P:
        temp_string = JSON_REF_DEVICE_VIDEO_RESOLUTION_1080P;
        break;

    case DR_3840X2160P:
        temp_string = JSON_REF_DEVICE_VIDEO_RESOLUTION_2160P;
        break;

    case DR_AUTO:
        temp_string = JSON_REF_DEVICE_VIDEO_RESOLUTION_AUTO;
        break;

    default :
        status = VWSS_API_STATUS_INVALID_PARAMETER;
        VWSS_LOG_ERROR(("Invalid Resolution type :[%d]",video_mode.resolution));
        break;
    }

    if (SYSTEM_STATUS_IS_OK(status) && (temp_string))
    {
        status = (ERR_IS_NOTOK(strcpy_s((char *)video_resolution_str,
                 VWS_TEMP_STRING_LENGTH_32B, temp_string)))?
                 VWSS_API_STATUS_INTERNAL_SERVER_ERROR : VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapVideoRefreshRateToString(VIDEO_MODE video_mode,
                                             _out_ UBYTE *video_refreshrate_str)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    const char* temp_string = NULL;

    VWSS_LOG_FN_ENTRY();

    switch (video_mode.refresh_rate)
    {
    case RF_PASS_THROUGH:
        temp_string = JSON_REF_DEVICE_VIDEO_REFRESH_RATE_TV_PREFERRED;
        break;

    case RF_AUTO:
        temp_string = JSON_REF_DEVICE_VIDEO_REFRESH_RATE_AUTO;
        break;

    case RF_23_976HZ:
        temp_string = JSON_REF_DEVICE_VIDEO_REFRESH_RATE_23_976HZ;
        break;

    case RF_24HZ:
        temp_string = JSON_REF_DEVICE_VIDEO_REFRESH_RATE_24HZ;
        break;

    case RF_25HZ:
        temp_string = JSON_REF_DEVICE_VIDEO_REFRESH_RATE_25HZ;
        break;

    case RF_29_97HZ:
        temp_string = JSON_REF_DEVICE_VIDEO_REFRESH_RATE_29_97HZ;
        break;

    case RF_30HZ:
        temp_string = JSON_REF_DEVICE_VIDEO_REFRESH_RATE_30HZ;
        break;

    case RF_50HZ:
        temp_string = JSON_REF_DEVICE_VIDEO_REFRESH_RATE_50HZ;
        break;

    case RF_59_94HZ:
        temp_string = JSON_REF_DEVICE_VIDEO_REFRESH_RATE_59_9HZ;
        break;

    case RF_60HZ:
        temp_string = JSON_REF_DEVICE_VIDEO_REFRESH_RATE_60HZ;
        break;

    default :
        status = VWSS_API_STATUS_INVALID_PARAMETER;
        VWSS_LOG_ERROR(("Invalid Refresh rate type :[%d]",video_mode.refresh_rate));
        break;
    }

    if (SYSTEM_STATUS_IS_OK(status) && (temp_string))
    {
        status = (ERR_IS_NOTOK(strcpy_s((char *)video_refreshrate_str,
                (rsize_t) VWS_TEMP_STRING_LENGTH_32B, temp_string)))?
                 VWSS_API_STATUS_INTERNAL_SERVER_ERROR : VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapTVtypeToVideoOutputString(UBYTE tv_type, _out_ UBYTE *video_output_str)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    const char* temp_string = NULL;

    VWSS_LOG_FN_ENTRY();

    switch (tv_type)
    {
    case REF_TV_TYPE_HD:
        temp_string = JSON_REF_DEVICE_VIDEO_OUTPUT_HDMI;
        break;

    case REF_TV_TYPE_SD:
        temp_string = JSON_REF_DEVICE_VIDEO_OUTPUT_COMPOSITE;
        break;

    default :
        status = VWSS_API_STATUS_INVALID_PARAMETER;
        VWSS_LOG_ERROR((" Invalid TV type :[%d]",tv_type));
    }

    if (SYSTEM_STATUS_IS_OK(status) && (temp_string))
    {
        status = (ERR_IS_NOTOK(strcpy_s((char *)video_output_str,
                 VWS_TEMP_STRING_LENGTH_32B, temp_string)))?
                 VWSS_API_STATUS_INTERNAL_SERVER_ERROR : VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapAspectRatioToString(UBYTE aspect_ratio, _out_ UBYTE *video_aspect_ratio_str)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    const char* temp_string = NULL;

    VWSS_LOG_FN_ENTRY();

    switch (aspect_ratio)
    {
    case TV_4_3:
        temp_string = JSON_REF_DEVICE_VIDEO_ASPECT_RATIO_4X3;
        break;

    case TV_16_9:
        temp_string = JSON_REF_DEVICE_VIDEO_ASPECT_RATIO_16X9;
        break;

    case TV_ALL_RATIOS:
        temp_string = JSON_REF_DEVICE_VIDEO_ASPECT_RATIO_ALL;
        break;

    default :
        status = VWSS_API_STATUS_INVALID_PARAMETER;
        VWSS_LOG_ERROR((" Invalid Aspect ratio :[%d]",aspect_ratio));
    }

    if (SYSTEM_STATUS_IS_OK(status) && (temp_string))
    {
        status = (ERR_IS_NOTOK(strcpy_s((char *)video_aspect_ratio_str,
                 VWS_TEMP_STRING_LENGTH_32B, temp_string)))?
                 VWSS_API_STATUS_INTERNAL_SERVER_ERROR : VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static void MapDisplayModeTypeToDisplayFormatType(DisplayModeType  disp_mode_type,
                                     _out_ DisplayFormatType *pdisp_format_type)
{
    VWSS_LOG_FN_ENTRY();

    switch (disp_mode_type)
    {
    case DISPLAY_MODE_HORIZ_EXPANSION:
        *pdisp_format_type = DISPLAY_FORMAT_FIT_TO_SCREEN;
        break;

    case DISPLAY_MODE_PILLARBOX:
        *pdisp_format_type = DISPLAY_FORMAT_PILLAR_BOX;
        break;

    case DISPLAY_MODE_VERT_PAN_SCAN:
        *pdisp_format_type = DISPLAY_FORMAT_CENTER_CUT_12_5_PERCENT;
        break;

    case DISPLAY_MODE_HORIZ_COMPRESSION:
        *pdisp_format_type = DISPLAY_FORMAT_FIT_TO_SCREEN;
        break;

    case DISPLAY_MODE_LETTERBOX:
        *pdisp_format_type = DISPLAY_FORMAT_LETTER_BOX;
        break;

    case DISPLAY_MODE_HORIZ_PAN_SCAN:
        *pdisp_format_type = DISPLAY_FORMAT_CENTER_CUT_12_5_PERCENT;
        break;

    case DISPLAY_MODE_PILLAR_BOX:
        *pdisp_format_type = DISPLAY_FORMAT_PILLAR_BOX;
        break;

    case DISPLAY_MODE_LETTER_BOX:
        *pdisp_format_type = DISPLAY_FORMAT_LETTER_BOX;
        break;

    case DISPLAY_MODE_CENTER_CUT:
        *pdisp_format_type = DISPLAY_FORMAT_CENTER_CUT_12_5_PERCENT;
        break;

    case DISPLAY_MODE_FIT_TO_SCREEN:
        *pdisp_format_type = DISPLAY_FORMAT_FIT_TO_SCREEN;
        break;

    default :
        VWSS_LOG_ERROR((" Invalid Display Mode Type"));
    }

}

static SYSTEM_STATUS MapDisplayFormatToVideoTvFormatStr(UBYTE display_format, UBYTE aspect_ratio, _out_ UBYTE *video_tv_format_str)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    DisplayFormatType disp_format_type;
    const char* temp_string = NULL;

    VWSS_LOG_FN_ENTRY();

    if (display_format < DISPLAY_MODE_LAST_VALUE)
    {
        MapDisplayModeTypeToDisplayFormatType((DisplayModeType)display_format,
                                                             &disp_format_type);
    }
    else
    {
        disp_format_type = (DisplayModeType)display_format;
    }

    if (!SYSTEM_STATUS_IS_OK(status = MapDisplayFormatToString(
          disp_format_type, aspect_ratio, video_tv_format_str)))
    {
        VWSS_LOG_ERROR(("MapDisplayFormatToString Failed!!"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetFtiSetupDoneAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    BOOLEAN is_setup_done = false;

    VWSS_LOG_FN_ENTRY();

    if (TRUE == ENGAPIStorageIsSetupDone())
    {
        is_setup_done = true;
    }
    status = VWS_Format_Bool_Property_To_JSON(json_resp,
                                     JSON_REF_DEVICE_FTI_SETUP, is_setup_done);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

#ifdef FEATURE_BMAIL
static SYSTEM_STATUS GetBmailsAndFrameJSONResponse(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    USHORT idx = 0;
    USHORT no_of_items_in_result = 0;
    BMAIL_STATUS_IMPL bmail_status = {0}   ;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, REF_DEVICES_BMAIL)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for bmail failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartArray for bmail failed.."));
    }
    else
    {
        if (OK != ENGAPIBmailGetCurrentBmailStatus(&bmail_status))
        {
            VWSS_LOG_ERROR(("ENGAPIBmailGetCurrentBmailStatus failed  !!"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        else
        {
            for(idx=0; idx<bmail_status.Total_Num_Bmails; idx++)
            {
                if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, NULL)))
                {
                    VWSS_LOG_ERROR(("VWS_JSON_AddItem for bmail loop failed.."));
                    break;
                }
                else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
                {
                    VWSS_LOG_ERROR(("VWS_JSON_StartObject for bmail loop failed.."));
                    break;
                }
                else if (!SYSTEM_STATUS_IS_OK(status = FillBmailObject(idx, json_resp)))
                {
                    VWSS_LOG_ERROR(("FillBmailObject failed.."));
                    break;
                }
                else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
                {
                    VWSS_LOG_ERROR(("VWS_JSON_EndObject for bmail loop failed.."));
                    break;
                }

                no_of_items_in_result++;
            }

            if (SYSTEM_STATUS_IS_OK(status))
            {
                if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndArray(json_resp)))
                {
                    VWSS_LOG_ERROR(("VWS_JSON_EndArray for bmail failed.."));
                }

                /* Append count & total at the end of response */
                VWS_Format_Int32_Property_To_JSON(json_resp, JSON_FIELD_REF_COUNT, no_of_items_in_result);
                VWS_Format_Int32_Property_To_JSON(json_resp, JSON_FIELD_REF_TOTAL,no_of_items_in_result);
            }
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static void ProcessNonUnicodeEmphisesChar(UBYTE* in_data, ULONG string_length)
{
  ULONG idx  = 0;

  for(idx = 0; idx < string_length; idx++)
  {
      if(in_data[idx] == BMAIL_TABLE_END_CHAR)
      {
          in_data[idx] = BMAIL_TABLE_END_REPLACE_CHAR;
      }
  }
}

static SYSTEM_STATUS FillBmailObject(USHORT bmail_index,
                                     VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE bmail_id_str[VWS_TEMP_STRING_LENGTH_8B] = {0};
    UBYTE bmail_dest_1[VWS_TEMP_STRING_LENGTH_8B] = {0};
    UBYTE bmail_dest_2[VWS_TEMP_STRING_LENGTH_8B] = {0};

    APPLICATION_BMAIL_MSG_TEXT bmail_info = {0};
    BMAIL bmail = {0};
    ULONG string_length = 0;
    UBYTE *bmail_header = NULL;
    UBYTE *bmail_body = NULL;
    VWSS_LOG_FN_ENTRY();

    if (OK != ENGAPIBmailGetBmailData(bmail_index, &bmail, &bmail_info))
    {
       VWSS_LOG_ERROR(("ENGAPIBmailGetBmailData failed  !!"));
       status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else
    {
        /* In case of the Non Unicode bmail Character for the Bmail Table End 0xFF does not pass Unicode standard
        ** Thus it is required to replace this charcter to another reserved charcter 0x90
        */
        if(bmail.is_unicode == 0)
        {
           APIStrLen((const char *)bmail_info.bmail_body, &string_length);
           bmail_body = VWS_alloc(string_length);
           if( bmail_body != NULL)
           {
              if (ERR_IS_OK(memcpy_s(bmail_body, string_length, bmail_info.bmail_body, string_length)))
              {
                ProcessNonUnicodeEmphisesChar(bmail_body, string_length);
                bmail_info.bmail_body = bmail_body;
              }
              else
              {
                 VWSS_LOG_ERROR(("FillBmailObject memset_s failed for bmail body"));
              }
           }

           /* For header */
           APIStrLen((const char *)bmail_info.bmail_header, &string_length);
           bmail_header = VWS_alloc(string_length);
           if( bmail_header != NULL)
           {
              if (ERR_IS_OK(memcpy_s(bmail_header, string_length, bmail_info.bmail_header, string_length)))
              {
                 ProcessNonUnicodeEmphisesChar(bmail_header, string_length);
                bmail_info.bmail_header = bmail_header;
              }
              else
              {
                 VWSS_LOG_ERROR(("FillBmailObject memset_s failed for bmail header"));
              }
           }
        }
        snprintf((char *)bmail_id_str, VWS_TEMP_STRING_LENGTH_8B, "%u", bmail.bmail_id);
        snprintf((char *)bmail_dest_1, VWS_TEMP_STRING_LENGTH_8B, "%u", bmail.destination1);
        snprintf((char *)bmail_dest_2, VWS_TEMP_STRING_LENGTH_8B, "%u", bmail.destination2);

        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                            JSON_REF_DEVICE_BMAIL_ID, (const char*) bmail_id_str)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed for bmail id !!"));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_DvbString_Property_To_JSON_Ex(json_resp,
                                                                                        JSON_REF_DEVICE_BMAIL_HEADER, bmail_info.bmail_header)))
        {
            VWSS_LOG_ERROR(("VWS_Format_DvbString_Property_To_JSON failed for bmail header !!"));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_DvbString_Property_To_JSON_Ex(json_resp,
                                                                                        JSON_REF_DEVICE_BMAIL_BODY, bmail_info.bmail_body)))
        {
            VWSS_LOG_ERROR(("VWS_Format_DvbString_Property_To_JSON for bmail body !!"));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Bool_Property_To_JSON(json_resp,
                            JSON_REF_DEVICE_BMAIL_IS_READ, (uint32_t) bmail.is_read)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed for bmail isread !!"));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Bool_Property_To_JSON(json_resp,
                            JSON_REF_DEVICE_BMAIL_IS_DELETABLE, (uint32_t) bmail.is_deleteable)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed for bmail bmail_deletable_str !!"));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Bool_Property_To_JSON(json_resp,
                            JSON_REF_DEVICE_BMAIL_IS_UNICODE, (uint32_t) bmail.is_unicode)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed for bmail bmail_unicode_str !!"));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Bool_Property_To_JSON(json_resp,
                            JSON_REF_DEVICE_BMAIL_IS_URGENT, (uint32_t) bmail.is_urgent)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed for bmail bmail_urgent_str !!"));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, JSON_REF_DEVICE_BMAIL_DESTINATIONS)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem for bmail destinations failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartArray for bmail destinations failed.."));
        }
        else
        {
            if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                                NULL, (const char*) bmail_dest_1)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed for bmail destination_1 !!"));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                                NULL, (const char*) bmail_dest_2)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed for bmail destination_2 !!"));
            }
            if (SYSTEM_STATUS_IS_OK(status))
            {
                if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndArray(json_resp)))
                {
                    VWSS_LOG_ERROR(("VWS_JSON_EndArray for bmail destinations failed.."));
                }
            }
        }
    }

    if (bmail_header)
    {
        VWS_free(bmail_header);
        bmail_header = NULL;
    }
    if (bmail_body)
    {
        VWS_free(bmail_body);
        bmail_body = NULL;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS DeleteBmail(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if (!ctx)
    {
        VWSS_LOG_ERROR(("Invalid Parameter"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    if (OK != ENGAPIBmailDeleteBmail(ctx->payload_params.bmail_params.bmail_id,TRUE))
    {
       VWSS_LOG_ERROR(("ENGAPIBmailDeleteBmail failed  !!"));
       status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}
#endif

static SYSTEM_STATUS GetTunerSettingsAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    DEVICE_NO tuner_index = 0;
    USHORT no_of_tuners  = EPGE_MAX_NUM_TUNERS;
    ULONG front_end_type = INVALID_FRONTEND;
    NVRAM_FRONTEND_CONFIGURATION nv_config = { 0 };

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, REF_DEVICES_SETTINGS_TUNERS)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for tuner failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartArray for tuner failed.."));
    }
    else
    {
        if (OK != ENGAPITransportStreamGetPrimaryFrontEndType(&front_end_type))
        {
            VWSS_LOG_WARN(("ENGAPITransportStreamGetPrimaryFrontEndType failed"));
        }
        else
        {
            nv_config.frontend_type = front_end_type;

            if (OK == STORAGE_GetFrontEndConfiguration(&nv_config))
            {
                no_of_tuners = nv_config.num_active_tuners;
            }
            else
            {
                VWSS_LOG_WARN(("STORAGE_GetFrontEndConfiguration failed"));
            }
        }
        for (tuner_index = 0; tuner_index < no_of_tuners; tuner_index++)
        {
            if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, NULL)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_AddItem for tuner loop failed.."));
                break;
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_StartObject for tuner loop failed.."));
                break;
            }
            else if (!SYSTEM_STATUS_IS_OK(status = FillTunerObject(tuner_index,
                                                             json_resp)))
            {
                VWSS_LOG_ERROR(("FillTunerObject failed.."));
                break;
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_EndObject for tuner loop failed.."));
                break;
            }
        }

        if (SYSTEM_STATUS_IS_OK(status))
        {
            if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndArray(json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_EndArray for tuner failed.."));
            }
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS FillTunerObject(DEVICE_NO tuner_index,
                                     VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    ULONG front_end_type = INVALID_FRONTEND;
    TUNING_STATUS tuning_stat = TUNING_STATUS_NOT_AVAILABLE;
    UBYTE tuner_type_str[VWS_TEMP_STRING_LENGTH_32B] = {0};
    UBYTE tuning_stat_str[VWS_TEMP_STRING_LENGTH_32B] = {0};
    UBYTE tuner_id_str[VWS_TEMP_STRING_LENGTH_8B] = {0};
    ULONG bit_err_rate = 0;
    UBYTE sig_strength= 0;
    UBYTE sig_margin = 0;

    VWSS_LOG_FN_ENTRY();

    if (EPGE_MAX_NUM_TUNERS <= tuner_index)
    {
        status = VWSS_API_STATUS_INVALID_PARAMETER;
        VWSS_LOG_ERROR(("Invalid param tuner id:[%lu] ",tuner_index));
        goto Exit;
    }
    /* Get front end type and map tuner type */
    if (OK != ENGAPITransportStreamGetPrimaryFrontEndType(&front_end_type))
    {
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        VWSS_LOG_ERROR(("ENGAPITransportStreamGetPrimaryFrontEndType failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = MapTunerType(front_end_type, tuner_type_str)))
    {
        VWSS_LOG_ERROR(("Invalid front end type"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = GetTunerStatus(tuner_index,
                                                   front_end_type, &tuning_stat,
                                                            tuning_stat_str)))
    {
        VWSS_LOG_ERROR(("Invalid tuning lock status"));
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        /* Tuner Id */
        snprintf((char *)tuner_id_str, VWS_TEMP_STRING_LENGTH_8B, "%lu", tuner_index);
        VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_SETTINGS_TUNER_ID,
            (const char*) tuner_id_str);

        /* Type of the tuner */
        VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_SETTINGS_TUNER_TYPE,
            (const char*) tuner_type_str);

        /* Tuner lock status */
        VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_SETTINGS_TUNER_LOCK_STATUS,
            (const char*) tuning_stat_str);

        /* IVP target is not using Signal strength & quality values in any of the places and also these params
        are non required parameters in the REF Schema. So, these params are not fetched for IVP projects */
#ifndef ALIGN_WITH_OVP
        /* Fill signal status object if tuner locked only */
        if (TUNING_STATUS_LOCKED == tuning_stat)
        {
            if(OK != ENGAPIDiagnosticsGetTunerSignalQuality(front_end_type,
                       tuner_index, &sig_strength, &sig_margin, &bit_err_rate))
            {
                VWSS_LOG_ERROR(("ENGAPIDiagnosticsGetTunerSignalQuality failed tuning_stat = %d", tuning_stat));
            }
            else
            {
                VWS_JSON_AddItem(json_resp, REF_DEVICES_SETTINGS_TUNER_SIGNAL_STATUS);
                VWS_JSON_StartObject(json_resp);

                /* Tuner bit error rate */
                VWS_Format_Uint32_Property_To_JSON(json_resp,
                    JSON_REF_DEVICE_SETTINGS_TUNER_BIT_ERROR_RATE,
                    (uint32_t) bit_err_rate);

                /* Tuner signal strength */
                VWS_Format_Uint32_Property_To_JSON(json_resp,
                    JSON_REF_DEVICE_SETTINGS_TUNER_SIGNAL_STRENGTH,
                    (uint32_t) sig_strength);

                /* Tuner signal quality */
                VWS_Format_Uint32_Property_To_JSON(json_resp,
                    JSON_REF_DEVICE_SETTINGS_TUNER_SIGNAL_QUALITY,
                    (uint32_t) sig_margin);

                VWS_JSON_EndObject(json_resp);
            }
        }
#endif /* ALIGN_WITH_OVP */
    }

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapTunerType(ULONG front_end_type, UBYTE* tuner_type_str)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    const char* temp_string = NULL;

    VWSS_LOG_FN_ENTRY();
    switch (front_end_type)
    {
        case SATELLITE_FRONTEND:
            temp_string = TUNER_TYPE_SATELLITE_STR;
            break;

        case CABLE_FRONTEND:
            temp_string = TUNER_TYPE_CABLE_STR;
            break;

        case IP_FRONTEND:
        case NWF_FRONTEND: /* NWF front end also considered as IP front end */
            temp_string = TUNER_TYPE_IP_STR;
            break;

        case TERRESTRIAL_FRONTEND:
            temp_string = TUNER_TYPE_TERRESTRIAL_STR;
            break;

        case INVALID_FRONTEND:
            temp_string = TUNER_TYPE_NONE_STR;
            break;

        default:
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            VWSS_LOG_ERROR(("Invalid front end tyep status %ld", front_end_type));
            break;
    }

    if (SYSTEM_STATUS_IS_OK(status) && (temp_string))
    {
        status = (ERR_IS_NOTOK(strcpy_s((char *)tuner_type_str,
                 VWS_TEMP_STRING_LENGTH_32B, temp_string)))?
                 VWSS_API_STATUS_INTERNAL_SERVER_ERROR : VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetTunerStatus(DEVICE_NO tuner_index, ULONG front_end_type,
                         TUNING_STATUS *tuning_stat, UBYTE* tuning_stat_str)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    if (OK != ENGAPIDiagnosticsGetTuningStatus(front_end_type, tuner_index, tuning_stat))
    {
        VWSS_LOG_ERROR(("ENGAPIDiagnosticsGetTuningStatus Failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = MapTunerStatus(tuning_stat, tuning_stat_str)))
    {
         VWSS_LOG_ERROR(("MapTunerStatus failed"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapTunerStatus(TUNING_STATUS *tuning_stat, UBYTE* tuning_stat_str)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    const char* temp_string = NULL;

    VWSS_LOG_FN_ENTRY();
    switch (*tuning_stat)
    {
        case TUNING_STATUS_LOCKED:
            temp_string = TUNER_LOCKED_STR;
            break;

        case TUNING_STATUS_NOT_LOCKED:
            temp_string = TUNER_NOT_LOCKED_STR;
            break;

        case TUNING_STATUS_SERVICE_UNAVAILABLE:
            temp_string = TUNER_SERVICE_UNAVAILABLE_STR;
            break;

        case TUNING_STATUS_SERVICE_RUNNING:
            temp_string = TUNER_SERVICE_RUNNING_STR;
            break;

        case TUNING_STATUS_NOT_AVAILABLE:
            temp_string = TUNER_NOT_CONFIGURED_STR;
            break;

        case TUNING_STATUS_TS_ID_MISMATCH:
            temp_string = TUNER_TS_ID_MISMATCH_STR;
            break;

        case TUNING_STATUS_TUNING_ALT_FREQ:
            temp_string = TUNER_TUNING_ALT_FREQ_STR;
            break;

        case TUNING_STATUS_DELIVERY_NOT_FOUNT_IN_NIT:
            temp_string = TUNER_DELIVERY_NOT_FOUND_IN_NIT_STR;
            break;

        case TUNING_STATUS_PMT_PID_UNAVAILABLE:
            temp_string = TUNER_PMT_PID_UNAVAILABLE_STR;
            break;

        case TUNING_STATUS_TUNER_NON_EXISTENT:
            temp_string = TUNER_NON_EXISTENT_STR;
            break;

        default:
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            VWSS_LOG_ERROR(("Invalid tuning lock status %d", *tuning_stat));
            break;
    }

    if (SYSTEM_STATUS_IS_OK(status) && (temp_string))
    {
        status = (ERR_IS_NOTOK(strcpy_s((char *)tuning_stat_str,
                 VWS_TEMP_STRING_LENGTH_32B, temp_string)))?
                 VWSS_API_STATUS_INTERNAL_SERVER_ERROR : VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetLNBModeAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE lnb_mode = 0;
    UBYTE lnb_mode_string[VWS_TEMP_STRING_LENGTH_16B] = {0};

    VWSS_LOG_FN_ENTRY();

    if (OK != ENGAPIStorageGetLNBMode(&lnb_mode))
    {
        VWSS_LOG_ERROR(("ENGAPIStorageGetLNBMode failed"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else if(!SYSTEM_STATUS_IS_OK(status = MapLnbMode(
                  (LNB_DEVICE)lnb_mode, lnb_mode_string)))
    {
        VWSS_LOG_ERROR(("MapLnbMode failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(
                json_resp,
                JSON_REF_DEVICE_SETTINGS_LNB_MODE,
                (const char*) lnb_mode_string)))
    {
        VWSS_LOG_ERROR(("Framing JSON Response failed.."));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapLnbMode(LNB_DEVICE lnb_mode, UBYTE* lnb_mode_string)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    const char* temp_string = NULL;

    VWSS_LOG_FN_ENTRY();

    switch (lnb_mode)
    {
        case UNIVERSAL:
            temp_string = LNB_MODE_UNIVERSAL_STR;
            break;

        case SATCR_DEVICE_1:
            temp_string = LNB_MODE_SATCR_DEVICE_1_STR;
            break;

        case SATCR_DEVICE_2:
            temp_string = LNB_MODE_SATCR_DEVICE_2_STR;
            break;

        case DISEQC:
            temp_string = LNB_MODE_DISEQC_STR;
            break;

        case SUPER_LNB_DEVICE:
            temp_string = LNB_MODE_SUPER_LNB_DEVICE_STR;
            break;

        case SUPER_SATCR_EN50607:
            temp_string = LNB_MODE_SUPER_SATCR_DEVICE_STR;
            break;

        case DEVICE_NONE:
            temp_string = LNB_MODE_NODE_STR;
            break;

        default:
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            VWSS_LOG_ERROR(("lnb mode %d", lnb_mode));
            break;
    }

    if (temp_string)
    {
        status = (ERR_IS_NOTOK(strcpy_s((char *)lnb_mode_string,
                 VWS_TEMP_STRING_LENGTH_16B, temp_string)))?
                 VWSS_API_STATUS_INTERNAL_SERVER_ERROR : VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetLNBSettingsAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, REF_DEVICES_SETTINGS_LNB)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for LNB failed.."));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = GetLNBSettingsArray(json_resp)))
    {
        VWSS_LOG_ERROR(("GetLNBSettingsArray for LNB failed.."));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetLNBSettingsArray(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE lnb_index = 0;
    UBYTE lnb_total_cnt = EPGE_NV_MAX_LNB_CONFIG;

    VWSS_LOG_FN_ENTRY();

    if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartArray for LNB failed.."));
    }
    else
    {
        for(lnb_index = 0; lnb_index < lnb_total_cnt; lnb_index++)
        {
            if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, NULL)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_AddItem for LNB loop failed.."));
                break;
            }
            else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_StartObject for LNB loop failed.."));
                break;
            }
            else if(!SYSTEM_STATUS_IS_OK(status = FillLNBConfigDetails(
                    lnb_index, json_resp)))
            {
                VWSS_LOG_ERROR(("FillLNBConfigDetails failed.."));
                break;
            }
            else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_EndObject for LNB loop failed.."));
                break;
            }
        }

        if(SYSTEM_STATUS_IS_OK(status))
        {
            if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndArray(json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_EndArray for LNB failed.."));
            }
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetRfConnectionTypesAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE home_satellite[EPGE_NV_MAX_SATELLITE_NAME] = {0};

    VWSS_LOG_FN_ENTRY();

    /* home satellite is not mandatory, even if there is a failure ignore error */
    if (OK == ENGAPITransportStreamGetPreviousLockedSatelliteName(home_satellite))
    {
         if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp, RF_CONNECTION_HOME_SATELLITE,
                    (const char*) home_satellite)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for homeSatellite failed.."));
        }
    }
    else
    {
        VWSS_LOG_ERROR(("ENGAPITransportStreamGetPreviousLockedSatelliteName failed.."));
    }

    if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, RF_CONNECTION_TYPES)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for rfConnectionTypes loop failed.."));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartArray for rfConnectionTypes failed.."));
    }
    else
    {
        if(!SYSTEM_STATUS_IS_OK(status = FillRfConfigDetails(json_resp)))
        {
            VWSS_LOG_ERROR(("FillLNBConfigDetails failed.."));
        }
        else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndArray(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndArray for RF failed.."));
        }
        else
        {
            VWSS_LOG_INFO(("RfConnectionType JSON successfully formed."));
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static void GetSatelliteNameAtIndex(_in_ USHORT nvram_index, _in_ UBYTE separator, _out_ UBYTE* satellite_name, _out_ int* offset)
{
    NETWORK_CONFIG network_config = {};
    int sat_str_len = *offset;    /* for reability */

    if (OK != ENGAPIStorageGetNetworkConfig(nvram_index, &network_config))
    {
        VWSS_LOG_ERROR(("ENGAPIStorageGetNetworkConfig failed"));
        return;
    }

    if (separator)
    {
        *satellite_name = separator;
        satellite_name++;
        *satellite_name = ' '; /* space character */
        satellite_name++;
        sat_str_len += 2;
    }

    sat_str_len += snprintf((char *)satellite_name, (size_t)EPGE_NV_MAX_SATELLITE_NAME, "%s", network_config.network_name);
    *offset = sat_str_len;
}

// Satellite name is not mandatory, status returned will always be OK
static STATUS FillSatelliteDetails(VWS_JSON_Context_t *json_resp, LNB_DEVICE mode, USHORT rf_index)
{
    STATUS status = OK;
    int offset = 0;
    USHORT lnb_index = 0;
    /* sample satellite_name string "Es'haiil, Nielsat, Arabsat, others " */
    /* max satellite name size * num statellite(s) + 8 bytes for saperator (',' & ' ') */
    UBYTE satellite_name[(EPGE_NV_MAX_SATELLITE_NAME * EPGE_NV_MAX_LNB_CONFIG) + (EPGE_NV_MAX_LNB_CONFIG * 2)] = { 0 };
    UBYTE separator = '\0';

    VWSS_LOG_FN_ENTRY();

    switch (mode)
    {
        case UNIVERSAL:
            ENGAPITransportStreamGetPreviousLockedSatelliteName(satellite_name);
            offset = (int) strnlen_s((const char *)satellite_name, (size_t)EPGE_NV_MAX_SATELLITE_NAME);
            break;
        /* from storage lnb mode (E_NV_NETWORK_CONNECTION_PATH) is reported as SATCR_DEVICE_1 for both RF1 and RF2 */
        case SATCR_DEVICE_1:
        case SATCR_DEVICE_2:
            GetSatelliteNameAtIndex(rf_index, separator, satellite_name, &offset);
            break;
        case DISEQC:
            for (lnb_index = 0; lnb_index < EPGE_NV_MAX_LNB_CONFIG; lnb_index++)
            {
                separator = lnb_index == 0 ? '\0' : ',';
                GetSatelliteNameAtIndex(lnb_index, separator, satellite_name + offset, &offset);
            }
            break;
        case SWM:                 // FTM mode, same as dcss
        case NOTCONNECTED:        // RF not connected
        case SUPER_LNB_DEVICE:    // dcss
        case SUPER_SATCR_EN50607: // dcss
            /* not expecting satellite names to be populated in these cases*/
            status = OK;
            break;
        case DEVICE_NONE:
            break;
        }

    VWSS_LOG_INFO(("satellite name = %s, name_len = %d, status = %d, mode = %d\n", satellite_name, offset, status, mode));

    /* if satellite name is populated */
    if (offset > 0)
    {
        VWS_Format_String_Property_To_JSON(json_resp, RF_CONNECTION_SATELLITE_NAME, (const char*) satellite_name);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS FillRfConfigDetails(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    USHORT mode[EPGE_NV_MAX_PORT] = {0};
    UBYTE lnb_mode_string[VWS_TEMP_STRING_LENGTH_32B] = {0};
    UBYTE rf_index =0;
    UBYTE rf_max_count = EPGE_NV_MAX_PORT;

    VWSS_LOG_FN_ENTRY();

    if (OK != ENGAPIStorageGetSwitchModes(mode))
    {
        VWSS_LOG_ERROR(("ENGAPIStorageGetSwitchModes failed.."));
    }
    else
    {
        for(rf_index = 0; rf_index < rf_max_count; rf_index++)
        {
            if(!SYSTEM_STATUS_IS_OK(status = MapRfLnbType((LNB_DEVICE)mode[rf_index], lnb_mode_string)))
            {
                VWSS_LOG_ERROR(("MapLnbMode failed.."));
            }
            else
            {
                if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, NULL)))
                {
                    VWSS_LOG_ERROR(("VWS_JSON_AddItem for RF loop failed.."));
                }
                else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
                {
                    VWSS_LOG_ERROR(("VWS_JSON_StartObject for RF loop failed.."));
                    break;
                }
                else if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                    RF_CONNECTOR_ID,
                    (uint32_t) rf_index+1)))
                {
                    VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for RF_CONNECTOR_ID failed.."));
                    break;
                }
                else if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                    RF_CONNECTED_LNB_TYPE,
                    (const char*) lnb_mode_string)))
                {
                    VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for RF_CONNECTED_LNB_TYPES failed.."));
                    break;
                }
                else if (OK != FillSatelliteDetails(json_resp, mode[rf_index], (USHORT)rf_index))
                {
                    VWSS_LOG_ERROR(("FillSatelliteDetails for lnb mode %s failed", lnb_mode_string));
                    break;
                }
                else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
                {
                    VWSS_LOG_ERROR(("VWS_JSON_EndObject for RF loop failed.."));
                    break;
                }
                else
                {
                    status = VWSS_API_STATUS_OK;
                }
            }
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapRfLnbType(LNB_DEVICE lnb_mode, UBYTE* lnb_mode_string)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    const char* temp_string = NULL;

    VWSS_LOG_FN_ENTRY();

    switch (lnb_mode)
    {
        case UNIVERSAL:
            temp_string = RF_LNB_TYPE_UNIVERSAL_STR;
            break;

        case SATCR_DEVICE_1:
            temp_string = RF_LNB_TYPE_SATCR_DEVICE_1_STR;
            break;

        case SATCR_DEVICE_2:
            temp_string = RF_LNB_TYPE_SATCR_DEVICE_2_STR;
            break;

        case DISEQC:
            temp_string = RF_LNB_TYPE_DISEQC_STR;
            break;

        case SUPER_LNB_DEVICE:
            temp_string = RF_LNB_TYPE_SUPER_LNB_DEVICE_STR;
            break;

        case SUPER_SATCR_EN50607:
            temp_string = RF_LNB_TYPE_SUPER_SATCR_DEVICE_STR;
            break;

        case NOTCONNECTED:
            temp_string = RF_LNB_TYPE_NOT_CONNECTED_STR;
            break;

        default:
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            VWSS_LOG_ERROR(("lnb mode %d", lnb_mode));
            break;
    }

    if (temp_string)
    {
        status = (ERR_IS_NOTOK(strcpy_s((char *)lnb_mode_string,
                 VWS_TEMP_STRING_LENGTH_32B, temp_string)))?
                 VWSS_API_STATUS_INTERNAL_SERVER_ERROR : VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS FillLNBConfigDetails(UBYTE lnb_index,
                                   VWS_JSON_Context_t *json_resp)
{
    NETWORK_INFO network_info = {0};
    LNB_CONFIG_EX *lnb_config = NULL;
    NETWORK_CONFIG *net_config = NULL;
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    UBYTE lnb_type[LNB_TYPE_STRING_MAX_LEN] = {0};
    UBYTE polarisation_mode[POLARISATION_STRING_MAX_LEN] = {0};
    UBYTE west_east_flag[WEST_EAST_STRING_MAX_LEN] = {0};
    UBYTE diseqc_mode[DISEQC_STRING_MAX_LEN] = {0};
    UBYTE lnb_22khz_tone[VWS_TEMP_STRING_LENGTH_16B] = {0};
    UBYTE satcr_no = 0;

    VWSS_LOG_FN_ENTRY();

    if ((EPGE_NV_MAX_LNB_CONFIG < lnb_index) ||
        (FALSE == VWSS_SP_Ref_Devices_CheckFrontEndType(SATELLITE_FRONTEND)))
    {
        VWSS_LOG_ERROR(("Invalid lnb index or front end type"));
        goto Exit;
    }

    network_info.network_info_type = NETWORK_TYPE_SATELLITE;

    if (OK == ENGAPIStorageGetNetworkInfo(lnb_index, &network_info))
    {
        lnb_config = &network_info.network.satellite_network_info.lnb_config;
        net_config = &network_info.network.satellite_network_info.network_config;

#ifdef FEATURE_DUAL_SATCR
        /* TODO: Implementation need to be added for SATCR to get port_no*/
#endif
        if(!SYSTEM_STATUS_IS_OK(status = MapLnbType(
            (LNBTYPE)lnb_config->lnb_type,
            lnb_type)))
        {
            VWSS_LOG_ERROR(("Invalid lnb type"));
        }
        else if(!SYSTEM_STATUS_IS_OK(status = MapLnbPolarisationMode(
                (POLARISATION_MODES)lnb_config->polarisation_mode,
                polarisation_mode)))
        {
            VWSS_LOG_ERROR(("Invalid polarisation mode"));
        }
        else if(!SYSTEM_STATUS_IS_OK(status = MapLnbWestEastFlag(
                (SATELLITE_WEST_EAST_FLAG)
                net_config->transport_stream.ts_delivery_descriptor.network.satellite.west_east_flag,
                west_east_flag)))
        {
            VWSS_LOG_ERROR(("Invalid west east flag"));
        }
        else if(!SYSTEM_STATUS_IS_OK(status = MapLnbDiseqcPort(
                (DISEQC_MODE)network_info.network.satellite_network_info.diseqc_mode,
                diseqc_mode)))
        {
            VWSS_LOG_ERROR(("Invalid Diseqc mode"));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = MapLnb22KHzTone(
            (LNB_22KHZ_TONE)lnb_config->lnb_22khz_tone,
            lnb_22khz_tone)))
        {
            VWSS_LOG_ERROR(("Invalid 22KHz Tone"));
        }
        else
        {
            VWS_Format_Uint32_Property_To_JSON(json_resp,
                JSON_REF_DEVICE_SETTINGS_LNB_ID,
                (uint32_t) lnb_index);

            VWS_Format_String_Property_To_JSON(json_resp,
                JSON_REF_DEVICE_SETTINGS_LNB_TYPE,
                (const char*) lnb_type);

            VWS_Format_String_Property_To_JSON(json_resp,
                JSON_REF_DEVICE_SETTINGS_LNB_POLARISATION_MODE,
                (const char*) polarisation_mode);

            VWS_Format_Uint32_Property_To_JSON(json_resp,
                JSON_REF_DEVICE_SETTINGS_LNB_LOW_FREQ,
                (uint32_t) lnb_config->lo1);

            VWS_Format_Uint32_Property_To_JSON(json_resp,
                JSON_REF_DEVICE_SETTINGS_LNB_HIGH_FREQ,
                (uint32_t) lnb_config->lo2);

            VWS_Format_Uint32_Property_To_JSON(json_resp,
                JSON_REF_DEVICE_SETTINGS_LNB_SWITCH_POINT,
                (uint32_t) lnb_config->sw_point);

            VWS_Format_Bool_Property_To_JSON(json_resp,
                JSON_REF_DEVICE_SETTINGS_LNB_INVERT,
                (uint32_t) lnb_config->invert);

            VWS_Format_Uint32_Property_To_JSON(json_resp,
                JSON_REF_DEVICE_SETTINGS_LNB_ORBITAL_POS,
                (uint32_t) net_config->transport_stream.ts_delivery_descriptor.network.satellite.orbital_position);

            VWS_Format_String_Property_To_JSON(json_resp,
                JSON_REF_DEVICE_SETTINGS_LNB_WE_FLAG,
                (const char*) west_east_flag);

            VWS_Format_String_Property_To_JSON(json_resp,
                JSON_REF_DEVICE_SETTINGS_LNB_DISEQC_PORT,
                (const char*) diseqc_mode);

            VWS_Format_Uint32_Property_To_JSON(json_resp,
                JSON_REF_DEVICE_SETTINGS_LNB_SATCR_NO,
                (uint32_t) satcr_no);

            VWS_Format_Uint32_Property_To_JSON(json_resp,
                JSON_REF_DEVICE_SETTINGS_LNB_NETWORK_ID,
                (uint32_t) net_config->network_id);

            if (lnb_config->lnb_22khz_tone != LNB_22KHZ_TONE_INVALID)
            {
                VWS_Format_String_Property_To_JSON(json_resp,
                    JSON_REF_DEVICE_SETTINGS_LNB_22KHZ_TONE,
                    (const char*) lnb_22khz_tone);
            }
            if(!SYSTEM_STATUS_IS_OK(status = SatelliteBroadcastNetworkDeliveryInfoFrameJson
                (json_resp,&(net_config->transport_stream.ts_delivery_descriptor.network.satellite))))
            {
                VWSS_LOG_ERROR(("SatelliteBroadcastNetworkDeliveryInfoFrameJson failed"));
            }
            else
            {
                status = VWSS_API_STATUS_OK;
            }
        }
    }

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapLnbType(LNBTYPE lnb_type, UBYTE* lnb_type_string)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    const char* temp_string = NULL;

    VWSS_LOG_FN_ENTRY();

    switch (lnb_type)
    {
        case LNB_TYPE_UNIVERSAL:
        case LNB_TYPE_UNKNOWN: /*From core getting unknown lnb type for universal*/
            temp_string = LNB_TYPE_UNIVERSAL_STR;
            break;

        case LNB_TYPE_NORTH:
            temp_string = LNB_TYPE_NORTH_STR;
            break;

        case LNB_TYPE_SOUTH:
            temp_string = LNB_TYPE_SOUTH_STR;
            break;

        case LNB_TYPE_VH:
            temp_string = LNB_TYPE_VH_STR;
            break;

        case LNB_TYPE_C_BAND:
            temp_string = LNB_TYPE_C_BAND_STR;
            break;

        default:
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            VWSS_LOG_ERROR(("lnb type %d", lnb_type));
            break;
    }

    if (temp_string)
    {
        status = (ERR_IS_NOTOK(strcpy_s((char *)lnb_type_string,
                 LNB_TYPE_STRING_MAX_LEN, temp_string)))?
                 VWSS_API_STATUS_INTERNAL_SERVER_ERROR : VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapLnbPolarisationMode(
                                POLARISATION_MODES polarisation_mode,
                                UBYTE* polarisation_mode_str)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    const char* temp_string = NULL;

    VWSS_LOG_FN_ENTRY();

    switch (polarisation_mode)
    {
        case VOLTAGE_MODE:
            temp_string = POLARISATION_VOLTAGE_STR;
            break;

        case PULSE_MODE:
            temp_string = POLARISATION_PULSE_STR;
            break;

        case CURRENT_MODE:
            temp_string = POLARISATION_CURRENT_STR;
            break;

        case NO_POLARISATION_CONTROL:
            temp_string = NO_POLARISATION_CONTROL_STR;
            break;

        default:
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            VWSS_LOG_ERROR(("polarisation mode %d", polarisation_mode));
            break;
    }

    if (temp_string)
    {
        status = (ERR_IS_NOTOK(strcpy_s((char *)polarisation_mode_str,
                 POLARISATION_STRING_MAX_LEN, temp_string)))?
                 VWSS_API_STATUS_INTERNAL_SERVER_ERROR : VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapLnbWestEastFlag(
                                    SATELLITE_WEST_EAST_FLAG west_east_flag,
                                    UBYTE* lnb_direction)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    const char* temp_string = NULL;

    VWSS_LOG_FN_ENTRY();

    switch (west_east_flag)
    {
        case SATELLITE_WEST:
            temp_string = LNB_WEST_DIRECTION_STR;
            break;

        case SATELLITE_EAST:
            temp_string = LNB_EAST_DIRECTION_STR;
            break;

        default:
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            VWSS_LOG_ERROR(("lnb direction %d", lnb_direction));
            break;
    }

    if (temp_string)
    {
        status = (ERR_IS_NOTOK(strcpy_s((char *)lnb_direction,
                 WEST_EAST_STRING_MAX_LEN, temp_string)))?
                 VWSS_API_STATUS_INTERNAL_SERVER_ERROR : VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapLnbDiseqcPort(DISEQC_MODE diseqc_port,
                                      UBYTE* diseqc_port_str)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    const char* temp_string = NULL;

    VWSS_LOG_FN_ENTRY();

    switch (diseqc_port)
    {
        case DISEQC_MODE_A:
            temp_string = DISEQC_MODE_A_STR;
            break;

        case DISEQC_MODE_B:
            temp_string = DISEQC_MODE_B_STR;
            break;

        case DISEQC_MODE_C:
            temp_string = DISEQC_MODE_C_STR;
            break;

        case DISEQC_MODE_D:
            temp_string = DISEQC_MODE_D_STR;
            break;

        case DISEQC_MODE_NONE:
            temp_string = DISEQC_MODE_NONE_STR;
            break;

        default:
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            VWSS_LOG_ERROR(("diseqc port %d", diseqc_port));
            break;
    }

    if (temp_string)
    {
        status = (ERR_IS_NOTOK(strcpy_s((char *)diseqc_port_str,
                 DISEQC_STRING_MAX_LEN, temp_string)))?
                 VWSS_API_STATUS_INTERNAL_SERVER_ERROR : VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapLnb22KHzTone(LNB_22KHZ_TONE lnb_22khz_tone,
                                      UBYTE* lnb_22khz_tone_str)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    const char* temp_string = NULL;

    VWSS_LOG_FN_ENTRY();

    switch (lnb_22khz_tone)
    {
        case LNB_22KHZ_TONE_OFF:
            temp_string = LNB_22KHZ_TONE_OFF_STR;
            break;

        case LNB_22KHZ_TONE_ON:
            temp_string = LNB_22KHZ_TONE_ON_STR;
            break;

        case LNB_22KHZ_TONE_INVALID:
            temp_string = LNB_22KHZ_TONE_INVALID_STR;
            break;

        default:
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            VWSS_LOG_ERROR(("lnb_22khz_tone: %d", lnb_22khz_tone));
            break;
    }

    if (temp_string)
    {
        status = (ERR_IS_NOTOK(strcpy_s((char *)lnb_22khz_tone_str,
                 VWS_TEMP_STRING_LENGTH_16B, temp_string)))?
                 VWSS_API_STATUS_INTERNAL_SERVER_ERROR : VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

BOOLEAN VWSS_SP_Ref_Devices_CheckFrontEndType(_in_ ULONG front_end_type)
{
    UBYTE count = 0;
    USHORT  num_of_front_end = 0;
    BOOLEAN front_end_type_supported = FALSE;
    ULONG front_end_types[MAX_SUPPORTED_FRONT_ENDS] = {0};

    VWSS_LOG_FN_ENTRY();

    VWSS_LOG_INFO(("CheckFrontEndType : Input : front_end_type[%lu] \n",
                     front_end_type));

    ENGAPITransportStreamGetFrontEndTypes (front_end_types, &num_of_front_end);
    for(count = 0; count < num_of_front_end; count++)
    {
        if (front_end_types[count] == front_end_type)
        {
            front_end_type_supported = TRUE;
            break;
        }
    }

    VWSS_LOG_INFO(("CheckFrontEndType : returned : front_end_type_supported[%d]",
                    front_end_type_supported));

    VWSS_LOG_FN_EXIT(front_end_type_supported);
    return front_end_type_supported;
}

static SYSTEM_STATUS GetVideoOutputSettingsAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;

    VWSS_LOG_FN_ENTRY();

    if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(
        json_resp, JSON_REF_DEVICE_VIDEO_OUTPUT_SETTINGS)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for video output settings failed.."));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject for video output settings failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = GetVideoOutputSettings(json_resp)))
    {
        VWSS_LOG_ERROR(("GetVideoOutputSettings Failed!!"));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject for video output settings failed.."));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetVideoOutputSettings(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = GetVideoResolution(json_resp)))
    {
        VWSS_LOG_ERROR(("GetVideoResolution Failed!!"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = GetVideoOutput(json_resp)))
    {
        VWSS_LOG_ERROR(("GetVideoOutput Failed!!"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = GetVideoAspectRatio(json_resp)))
    {
        VWSS_LOG_ERROR(("GetVideoAspectRatio Failed!!"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = GetVideoTvFormat(json_resp)))
    {
        VWSS_LOG_ERROR(("GetVideoTvFormat Failed!!"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetVideoResolution(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    NVRAM_HD_SETTINGS   nvram_hd_settings = {0};
    VIDEO_MODE video_mode = {0};
    UBYTE video_resolution_buf[VWS_TEMP_STRING_LENGTH_32B] = {0};
    UBYTE video_refreshrate_buf[VWS_TEMP_STRING_LENGTH_32B] = {0};

    VWSS_LOG_FN_ENTRY();

    if (OK != STORAGE_API_GetHDSettings(&nvram_hd_settings))
    {
        VWSS_LOG_ERROR(("STORAGE_API_GetHDSettings Failed!!"));
        return status;
    }

    if(DR_AUTO != nvram_hd_settings.active_video_mode)
    {
        video_mode.resolution = (nvram_hd_settings.active_video_mode & RESOLUTION_MASK) >> BIT_TO_SHIFT;
        video_mode.refresh_rate = (nvram_hd_settings.active_video_mode & REFRESH_RATE_MASK);
        VWSS_LOG_ERROR(("resolution:%d, refresh_rate= %d ,active_video_mode:%d",video_mode.resolution,video_mode.refresh_rate,nvram_hd_settings.active_video_mode));
    }
    else
    {
        video_mode.resolution = nvram_hd_settings.active_video_mode;
        video_mode.refresh_rate = RF_AUTO;
        VWSS_LOG_INFO(("resolution:%d, refresh_rate= %d ,active_video_mode:%d",video_mode.resolution,video_mode.refresh_rate,nvram_hd_settings.active_video_mode));
    }

    if (!SYSTEM_STATUS_IS_OK(status = MapVideoResolutionToString(video_mode,
                                                         video_resolution_buf)))
    {
        VWSS_LOG_ERROR(("MapVideoResolutionToString Failed!!"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                                               JSON_REF_DEVICE_VIDEO_RESOLUTION,
                                            (const char*)video_resolution_buf)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed."));
    }
    VWSS_LOG_INFO(("video_resolution_buf:%s",video_resolution_buf));

    if (!SYSTEM_STATUS_IS_OK(status = MapVideoRefreshRateToString(video_mode,
                                                         video_refreshrate_buf)))
    {
        VWSS_LOG_ERROR(("MapVideoRefreshRateToString Failed!!"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                                               JSON_REF_DEVICE_VIDEO_REFRESH_RATE,
                                            (const char*)video_refreshrate_buf)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed."));
    }
    VWSS_LOG_INFO(("video_refreshrate_buf:%s",video_refreshrate_buf));


    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetVideoOutput(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    UBYTE video_output_buf[VWS_TEMP_STRING_LENGTH_32B] = {0};
    UBYTE tv_type = REF_TV_TYPE_HD;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = MapTVtypeToVideoOutputString(tv_type,
                                                        video_output_buf)))
    {
        VWSS_LOG_ERROR(("MapTVtypeToVideoOutputString Failed!!"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                                                   JSON_REF_DEVICE_VIDEO_OUTPUT,
                                                (const char*)video_output_buf)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed."));
    }
    VWSS_LOG_INFO(("tv_type:[%d],video_output_buf:[%s]",tv_type,video_output_buf));

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetVideoAspectRatio(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    NVRAM_HD_SETTINGS   nvram_hd_settings = {0};
    UBYTE video_aspect_ratio_buf[VWS_TEMP_STRING_LENGTH_32B]={0};

    VWSS_LOG_FN_ENTRY();

    if (OK != STORAGE_API_GetHDSettings(&nvram_hd_settings))
    {
        VWSS_LOG_ERROR(("STORAGE_API_GetHDSettings Failed!!"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = MapAspectRatioToString(
                                                 nvram_hd_settings.aspect_ratio,
                                                       video_aspect_ratio_buf)))
    {
        VWSS_LOG_ERROR(("MapAspectRatioToString Failed!!"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                                             JSON_REF_DEVICE_VIDEO_ASPECT_RATIO,
                                          (const char*)video_aspect_ratio_buf)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed."));
    }
    VWSS_LOG_INFO(("video_aspect_ratio_buf:%s",video_aspect_ratio_buf));

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetVideoTvFormat(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    NVRAM_HD_SETTINGS   nvram_hd_settings = {0};
    UBYTE video_tv_format_buf[VWS_TEMP_STRING_LENGTH_32B]={0};

    VWSS_LOG_FN_ENTRY();

    if (OK != STORAGE_API_GetHDSettings(&nvram_hd_settings))
    {
        VWSS_LOG_ERROR(("STORAGE_API_GetHDSettings Failed!!"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = MapDisplayFormatToVideoTvFormatStr(
                                               nvram_hd_settings.display_format,
                          nvram_hd_settings.aspect_ratio,video_tv_format_buf)))
    {
        VWSS_LOG_ERROR(("MapDisplayFormatToVideoTvFormatStr Failed!!"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status =VWS_Format_String_Property_To_JSON(json_resp,
                                                JSON_REF_DEVICE_VIDEO_TV_FORMAT,
                                             (const char*)video_tv_format_buf)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed."));
    }
    VWSS_LOG_INFO(("video_tv_format_buf:%s",video_tv_format_buf));

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapAudioOutputPrefToString(UBYTE audio_pref,_out_ UBYTE *audio_json_output_pref_str)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    const char* temp_string = NULL;

    VWSS_LOG_FN_ENTRY();

    switch (audio_pref)
    {
    case DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF:
        temp_string = JSON_REF_DEVICE_AUDIO_PREFERENCE_PCM;
        break;

    case DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PREF:
        temp_string = JSON_REF_DEVICE_AUDIO_DOLBY;
        break;

    case DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PLUS_PREF:
        temp_string = JSON_REF_DEVICE_AUDIO_DOLBY_PLUS;
        break;

    case DIGITAL_AUDIO_FORMAT_AUTO:
        temp_string = JSON_REF_DEVICE_AUDIO_PREFERNECE_AUTO;
        break;
    default :
        status = VWSS_API_STATUS_INVALID_PARAMETER;
        VWSS_LOG_ERROR((" Invalid Audio Output Pref :[%d]",audio_pref));
    }

    if (SYSTEM_STATUS_IS_OK(status) && (temp_string))
    {
        status = (ERR_IS_NOTOK(strcpy_s((char *)audio_json_output_pref_str,
                 VWS_TEMP_STRING_LENGTH_32B, temp_string)))?
                 VWSS_API_STATUS_INTERNAL_SERVER_ERROR : VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetAudioOutputSettingsAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;

    VWSS_LOG_FN_ENTRY();

    if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(
        json_resp, JSON_REF_DEVICE_AUDIO_OUTPUT_SETTINGS)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for Audio output settings failed.."));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject for Audio output settings failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = GetAudioOutputSettings(json_resp)))
    {
        VWSS_LOG_ERROR(("GetAudioOutputSettings Failed!!"));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject for Audio output settings failed.."));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetAudioOutputSettings(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = GetAudioHdmiDelay(json_resp)))
    {
        VWSS_LOG_ERROR(("GetAudioHdmiDelay Failed!!"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = GetAudioHdmiOutput(json_resp)))
    {
        VWSS_LOG_ERROR(("GetAudioHdmiOutput Failed!!"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = GetAudioSpdifDelay(json_resp)))
    {
        VWSS_LOG_ERROR(("GetAudioSpdifDelay Failed!!"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = GetAudioSpdifOutput(json_resp)))
    {
        VWSS_LOG_ERROR(("GetAudioSpdifOutput Failed!!"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetAudioHdmiDelay(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    NVRAM_AUDIO_CONTROL nvramdata ={0};

    VWSS_LOG_FN_ENTRY();

    if(OK != STORAGE_API_GetAudioControl(&nvramdata,DIGITAL_AUDIO_DEVICE_HDMI))
    {
        VWSS_LOG_ERROR(("STORAGE_API_GetAudioControl Failed!!"));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                             JSON_REF_DEVICE_AUDIO_HDMI_DELAY,
                                          (uint32_t) nvramdata.audio_delay*NVRAM_AUDIO_DELAY_CONVERSION_UNIT)))
    {
        VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON failed."));
    }
    VWSS_LOG_INFO(("nvramdata hdmi audio delay:%d",nvramdata.audio_delay));

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetAudioHdmiOutput(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    DIGITAL_AUDIO_FORMAT_PREFERNCE   audioFormatPref ;
    UBYTE audio_output_pref_buf[VWS_TEMP_STRING_LENGTH_32B]={0};

    VWSS_LOG_FN_ENTRY();

    if(OK != ENGAPIStorageGetAudioDeviceOutputPref(DIGITAL_AUDIO_DEVICE_HDMI,&audioFormatPref))
    {
        VWSS_LOG_ERROR(("ENGAPIStorageGetAudioDeviceOutputPref Failed!!"));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = MapAudioOutputPrefToString(audioFormatPref,audio_output_pref_buf)))
    {
        VWSS_LOG_ERROR(("MapAudioOutputPrefToString Failed!!"));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                                             JSON_REF_DEVICE_AUDIO_HDMI_PREFERENCE,
                                          (const char*)audio_output_pref_buf)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed."));
    }
    VWSS_LOG_INFO(("audio_output_pref_buf:%s",audio_output_pref_buf));

    VWSS_LOG_FN_EXIT(status);
    return status;
}


static SYSTEM_STATUS GetAudioSpdifDelay(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    NVRAM_AUDIO_CONTROL nvramdata ={0};

    VWSS_LOG_FN_ENTRY();

    if(OK != STORAGE_API_GetAudioControl(&nvramdata,DIGITAL_AUDIO_DEVICE_IEC958))
    {
        VWSS_LOG_ERROR(("STORAGE_API_GetAudioControl Failed!!"));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                             JSON_REF_DEVICE_AUDIO_SPDIF_DELAY,
                                          (uint32_t) nvramdata.audio_delay*NVRAM_AUDIO_DELAY_CONVERSION_UNIT)))
    {
        VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON failed."));
    }
    VWSS_LOG_INFO(("nvramdata spdif audio delay:%d",nvramdata.audio_delay));

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetAudioSpdifOutput(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    DIGITAL_AUDIO_FORMAT_PREFERNCE   audioFormatPref ;
    UBYTE audio_output_pref_buf[VWS_TEMP_STRING_LENGTH_32B]={0};

    VWSS_LOG_FN_ENTRY();

    if(OK != ENGAPIStorageGetAudioDeviceOutputPref(DIGITAL_AUDIO_DEVICE_IEC958,&audioFormatPref))
    {
        VWSS_LOG_ERROR(("ENGAPIStorageGetAudioDeviceOutputPref Failed!!"));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = MapAudioOutputPrefToString(audioFormatPref,audio_output_pref_buf)))
    {
        VWSS_LOG_ERROR(("MapAudioOutputPrefToString Failed!!"));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                                             JSON_REF_DEVICE_AUDIO_SPDIF_PREFERENCE,
                                          (const char*)audio_output_pref_buf)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed."));
    }
    VWSS_LOG_INFO(("audio_output_pref_buf:%s",audio_output_pref_buf));

    VWSS_LOG_FN_EXIT(status);
    return status;
}


static SYSTEM_STATUS GetBroadcastNetworkInfoAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp,
                                    REF_DEVICES_SETTINGS_BROADCAST_NETWORKS)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for NW failed.."));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = GetNetworkArray(json_resp)))
    {
        VWSS_LOG_ERROR(("GetNetworkArray for NW failed.."));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT

static SYSTEM_STATUS GetWifiNetworkInfoAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE wifi_powermode = 0; /* wifi feature enabled or disabled */
    UBYTE wifi_isconnected = 0;
    UBYTE wifi_device_hndl = INVALID_WIFI_DEVICE_HANDLE;
    bool need_password = FALSE;
    WIFI_PERSISTENT_INFO wifi_persistent_info = {{ 0 }};
    UBYTE str_mac[VWS_TEMP_STRING_LENGTH_32B] = {0};
    UBYTE encryption_type[VWS_TEMP_STRING_LENGTH_64B] = {0};
    UBYTE connection_type[VWS_TEMP_STRING_LENGTH_64B] = {0};
    UBYTE wifi_interface_id[MAX_IFACE_NAME_LENGTH] = {0};
    UBYTE self_ref[VWS_TEMP_STRING_LENGTH_256B] = { '\0' };
    UBYTE device_id[VWS_TEMP_STRING_LENGTH_128B] = {0};
    UBYTE mac_address[MAX_IP_ADDR_LEN]= {'\0'};
    UBYTE wifi_ifname[MAX_IFACE_NAME_LENGTH] = {0};
    DIAGNOSTIC_PARAMETER ip_diag_info = {{0}};
    UBYTE wifi_state[VWS_TEMP_STRING_LENGTH_64B] = {0};
    VWS_JSON_Context_t *json_resp = &ctx->json_resp;
    UBYTE rf_band[VWS_TEMP_STRING_LENGTH_8B] = {0};
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
    bool is_auto_connect_ap = FALSE;
#endif
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
    HMC_NWMGR_IFACE_OPERATIONAL_STATUS link_state = HMC_NW_MGR_IFACE_UNKNOWN;
#endif
    BOOLEAN is_stored_wifi_ap = FALSE;
    BOOLEAN is_roaming = FALSE;

    VWSS_LOG_FN_ENTRY();

/* gather relavent details */
    wifi_powermode = ENGAPIWifiGetPowerMode();
    wifi_isconnected = ENGAPIWifiIsConnected();
    if(WIFI_INTERFACE_CONFIG_TYPE_ROAMING== ENGAPIWifiGetMeshRoamingStatus())
    {
        is_roaming = TRUE;
    }

    if (wifi_isconnected)
    {

#ifdef FEATURE_HMC_NWMGR_SUPPORTED
        if (OK != ENGAPIHmcNwmgrGetIfaceCarrierStatus(WIFI_DEV,&link_state))
        {
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            VWSS_LOG_ERROR(("ENGAPIHmcNwmgrGetIfaceCarrierStatus failed.."));
        }
#endif
        if (INVALID_WIFI_DEVICE_HANDLE == (wifi_device_hndl = ENGAPIWifiGetWifiDeviceHandle()))
        {
            status = VWSS_API_STATUS_SERVICE_UNAVAILABLE;
            VWSS_LOG_ERROR(("Get Wifi device Handle Failed"));
            goto Exit;
        }
        sprintf((char *)wifi_interface_id, "%d", wifi_device_hndl);

        if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetDeviceId(device_id)))
        {
            VWSS_LOG_ERROR(("VWSS_UTIL_GetDeviceId failed.."));
        }

        if (OK == ENGAPIGetActiveWifiInfo(&wifi_persistent_info))
        {
            is_stored_wifi_ap = TRUE;
            if (!SYSTEM_STATUS_IS_OK(status = WifiAccessPointId(wifi_persistent_info.mac_address, str_mac)))
            {
                VWSS_LOG_ERROR(("Failed to retrive WIFI AP Mac ID"));
            }

            /* connection type */
            if (!SYSTEM_STATUS_IS_OK(status = MapWifiAPConnectionType(
                                            wifi_persistent_info.connection_type,
                                            connection_type)))
            {
                VWSS_LOG_ERROR(("Failed to map the connection type of AP"));
            }

            /* encryption type */
            if (!SYSTEM_STATUS_IS_OK(status = MapWifiAPEncryptionType(
                                                wifi_persistent_info.encryption_type,
                                                encryption_type)))
            {
                VWSS_LOG_ERROR(("Failed to retrive WIFI AP encryption type"));
            }

            /* pwd */
            if (!SYSTEM_STATUS_IS_OK(status = FormWifiAPPasswordProtected(
                                                wifi_persistent_info.encryption_type,
                                                &need_password)))
            {
                VWSS_LOG_ERROR(("Failed to retrive WIFI AP password protected details"));
            }
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
            if (!SYSTEM_STATUS_IS_OK(status = MapWifiAccessPointNetworkBandInfo(
                                                wifi_persistent_info.rf_band,
                                                rf_band)))
            {
                VWSS_LOG_ERROR(("Failed to retrive WIFI AP RF Band details"));
            }
            /*User preference of Auto connect */
            if(TRUE == wifi_persistent_info.auto_connect_enabled)
            {
                is_auto_connect_ap = TRUE;
            }
#endif

        }

        if(!wifi_isconnected)
        {
            strcpy_s((char *)wifi_state,VWS_TEMP_STRING_LENGTH_64B,JSON_REF_DEVICE_NETWORK_DISCONNECTED);
        }
        else
        {
#ifndef FEATURE_HMC_NWMGR_SUPPORTED
            strcpy_s((char *)wifi_state,VWS_TEMP_STRING_LENGTH_64B,JSON_REF_DEVICE_NETWORK_CONNECTED);
#else
            if(link_state == HMC_NW_MGR_IFACE_ON)
            {
                strcpy_s((char *)wifi_state,VWS_TEMP_STRING_LENGTH_64B,JSON_REF_DEVICE_NETWORK_CONNECTED);
            }
            else
            {
                strcpy_s((char *)wifi_state,VWS_TEMP_STRING_LENGTH_64B,JSON_REF_DEVICE_ACQUIRING_IP);
            }
#endif
        }

        /* form Json response */
        VWS_Format_String_Property_To_JSON(json_resp,
                JSON_REF_DEVICE_NETWORK_ID,
                (const char *)wifi_interface_id);

        VWS_Format_String_Property_To_JSON(json_resp,
                JSON_REF_DEVICE_WIFI_INTERFACE,
                ((wifi_powermode == WIFI_POWER_MODE_ON) ? JSON_REF_DEVICE_WIFI_INTERFACE_ENABLED : JSON_REF_DEVICE_WIFI_INTERFACE_DISABLED));

        VWS_Format_String_Property_To_JSON(json_resp,
                JSON_REF_DEVICE_NETWORK_CONNECTION_STATE,(char *)wifi_state);

        VWS_Format_Bool_Property_To_JSON(json_resp,
                JSON_REF_DEVICE_MESH_ROAMING_STATUS,
                (bool)is_roaming);

        WifiGetActiveWiFiDeviceName(wifi_ifname);

        strcpy_s((char*)ip_diag_info.network_iface_name,MAX_IFACE_NAME_LENGTH,(char *)wifi_ifname);
        if (OK != ENGAPIIPGetIPDiagnostics(STB_INTERFACE_MAC_ADDRESS,&ip_diag_info,INVALID_DEV))
        {
            VWSS_LOG_ERROR(("Get WIFI MAC Address failed."));
        }
        else
        {
            sprintf((char *)mac_address,"%x:%x:%x:%x:%x:%x",ip_diag_info.mac_address[0],ip_diag_info.mac_address[1],
                ip_diag_info.mac_address[2],ip_diag_info.mac_address[3],ip_diag_info.mac_address[4],
                ip_diag_info.mac_address[5]);

            if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_NETWORK_MAC_ADDRESS, (const char *)mac_address)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed for WIFI MAC Address"));
            }
        }

        VWS_Format_String_Property_To_JSON(json_resp,
                JSON_REF_DEVICE_WIFI_CONNECTION_TYPE,
                (const char *)connection_type);

        VWS_JSON_AddItem(json_resp, REF_DEVICES_SETTINGS_WIFI_CONNECTED_ACCESS_POINT);

        VWS_JSON_StartObject(json_resp);
        VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_WIFI_AP_ID,
            (const char*) str_mac);

        VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_WIFI_AP_SSID,
            (const char*) wifi_persistent_info.access_point_name);

        VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_WIFI_AP_ENCRYPTION_TYPE,
            (const char*) encryption_type);

        VWS_Format_Bool_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_WIFI_AP_PASSWORD_PROTECTED,
            need_password);

        VWS_Format_Bool_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_WIFI_AP_IS_PERSISTED,
            is_stored_wifi_ap);

        /* Include the Wifi AP specification info if requested */
        if( (ctx->query_params.wifi_params.include_wifi_info == TRUE) &&
            (!SYSTEM_STATUS_IS_OK(status = PopulateWifiAPAdditionalInfo(wifi_device_hndl,
                wifi_persistent_info.mac_address, json_resp, rf_band))))
        {
            VWSS_LOG_ERROR(("Populate WiFi AP additional Info Failed"));
        }

#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
         VWS_Format_Bool_Property_To_JSON(json_resp,
                    JSON_REF_DEVICE_WIFI_AUTO_CONNECT,
                    is_auto_connect_ap);

         VWS_Format_String_Property_To_JSON(json_resp,
                    JSONR_REF_DEVICE_WIFI_NETWORK_BAND,
                    (const char*) rf_band);
#endif

        FORM_NETWORK_WIFI_URL(self_ref, device_id);
        VWS_JSON_AddItem(json_resp, JSON_FIELD_LINKS);
        VWS_JSON_StartObject(json_resp);
        VWS_Format_Link_To_JSON(json_resp, JSON_FIELD_LINK_SELF,
                            (const char *)self_ref, HTTP_REQ_GET, TRUE);
        VWS_JSON_EndObject(json_resp);
        VWS_JSON_EndObject(json_resp);
    }
    else
    {
        status = GetWifiNetworkInfoFromNVRAMAndFrameJson(json_resp);
    }

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS PopulateWifiAPAdditionalInfo(UBYTE wifi_device_hndl,
    UBYTE* mac_addr, VWS_JSON_Context_t *json_resp, UBYTE *rf_band)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    WIFI_GET_AP_INFO_EX   wifi_ap_info = {{ 0 }};
    UBYTE wifi_standards[VWS_TEMP_STRING_LENGTH_256B] = {0};

    VWSS_LOG_FN_ENTRY();

    if (EOK != memcpy_s((UBYTE *)wifi_ap_info.mac_addr,WIFI_MAC_ADDR_MAX_LENGTH,
             mac_addr, WIFI_MAC_ADDR_MAX_LENGTH))
    {
        VWSS_LOG_ERROR(("PopulateWifiAPAdditionalInfo memcpy_s failed "));
    }
    else if (OK != ENGAPIWifiGetAccessPointInfo(wifi_device_hndl, &wifi_ap_info))
    {
        VWSS_LOG_ERROR(("ENGAPIWifiGetAccessPointInfo call failed"));
    }
    else
    {
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
        if (Client_GetWifiAPInfoWithoutMacDependency() == TRUE)
        {
            if (WIFI_FREQUENCY_BAND_5GHZ == wifi_ap_info.ap_info_ex.frequency_band)
            {
                status = (ERR_IS_NOTOK(strcpy_s((char *)rf_band,
                         VWS_TEMP_STRING_LENGTH_8B, WIFI_RF_BAND_5GHZ_STR)))?
                         VWSS_API_STATUS_INTERNAL_SERVER_ERROR : VWSS_API_STATUS_OK;
            }
            else if (WIFI_FREQUENCY_BAND_2_4GHZ == wifi_ap_info.ap_info_ex.frequency_band)
            {
                status = (ERR_IS_NOTOK(strcpy_s((char *)rf_band,
                         VWS_TEMP_STRING_LENGTH_8B, WIFI_RF_BAND_2_4GHZ_STR)))?
                         VWSS_API_STATUS_INTERNAL_SERVER_ERROR : VWSS_API_STATUS_OK;
            }
            else
            {
                VWSS_LOG_ERROR(("ENGAPIWifiGetAccessPointInfo returned unknown frequency_band[%d]", wifi_ap_info.ap_info_ex.frequency_band));
            }
        }
#endif /* FEATURE_WIFI_AUTO_SWITCH_SUPPORT */
        /* standard */
        if (!SYSTEM_STATUS_IS_OK(status = FormWifiAPStandardSupported(
            wifi_ap_info.ap_info_ex.standards,wifi_standards)))
        {
            VWSS_LOG_ERROR(("Failed to retrive supported wifi standards"));
        }
        else if(!SYSTEM_STATUS_IS_OK(status =VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_WIFI_AP_STANDARD,wifi_standards)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for wifi standard failed."));
        }
        else if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_WIFI_AP_SIGNAL_STRENGTH,(int32_t) wifi_ap_info.ap_info_ex.rx_signal_strength)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for signal strength failed."));
        }
        else
        {
            status = VWSS_API_STATUS_OK;
            VWSS_LOG_INFO(("PopulateWifiAPAdditionalInfo update completed.."));
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetWifiNetworkInfoFromNVRAMAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE wifi_powermode = 0; /* wifi feature enabled or disabled */
    UBYTE wifi_isconnected = 0;
    UBYTE wifi_device_hndl = INVALID_WIFI_DEVICE_HANDLE;
    bool need_password = FALSE;
    WIFI_PERSISTENT_INFO wifi_persistent_info = {{ 0 }};
    UBYTE str_mac[VWS_TEMP_STRING_LENGTH_32B] = {0};
    UBYTE encryption_type[VWS_TEMP_STRING_LENGTH_64B] = {0};
    UBYTE connection_type[VWS_TEMP_STRING_LENGTH_64B] = {0};
    UBYTE wifi_interface_id[MAX_IFACE_NAME_LENGTH] = {0};
    UBYTE self_ref[VWS_TEMP_STRING_LENGTH_256B] = { '\0' };
    UBYTE device_id[VWS_TEMP_STRING_LENGTH_128B] = {0};
    UBYTE mac_address[MAX_IP_ADDR_LEN]= {'\0'};
    UBYTE wifi_ifname[MAX_IFACE_NAME_LENGTH] = {0};
    UBYTE wifi_state[VWS_TEMP_STRING_LENGTH_64B] = {0};
    DIAGNOSTIC_PARAMETER ip_diag_info = {{0}};
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
    HMC_NWMGR_IFACE_OPERATIONAL_STATUS link_state = HMC_NW_MGR_IFACE_UNKNOWN;
#endif
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
    bool is_auto_connect_ap = FALSE;
    UBYTE rf_band[VWS_TEMP_STRING_LENGTH_8B] = {0};
#endif
    BOOLEAN is_stored_wifi_ap = FALSE;
    BOOLEAN is_roaming = FALSE;


    VWSS_LOG_FN_ENTRY();

    /* gather relavent details */
    wifi_powermode = ENGAPIWifiGetPowerMode();
    wifi_isconnected = ENGAPIWifiIsConnected();
    if(WIFI_INTERFACE_CONFIG_TYPE_ROAMING == ENGAPIWifiGetMeshRoamingStatus())
    {
        is_roaming = TRUE;
    }

#ifdef FEATURE_HMC_NWMGR_SUPPORTED
    if (OK != ENGAPIHmcNwmgrGetIfaceCarrierStatus(WIFI_DEV,&link_state))
    {
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        VWSS_LOG_ERROR(("ENGAPIHmcNwmgrGetIfaceCarrierStatus failed.."));
    }
#endif

    if (INVALID_WIFI_DEVICE_HANDLE == (wifi_device_hndl = ENGAPIWifiGetWifiDeviceHandle()))
    {
        status = VWSS_API_STATUS_SERVICE_UNAVAILABLE;
        VWSS_LOG_ERROR(("Get Wifi device Handle Failed"));
        goto Exit;
    }
    sprintf((char *)wifi_interface_id, "%d", wifi_device_hndl);

    if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetDeviceId(device_id)))
    {
        VWSS_LOG_ERROR(("VWSS_UTIL_GetDeviceId failed.."));
    }

    if (OK == ENGAPIGetActiveWifiInfo(&wifi_persistent_info))
    {
        is_stored_wifi_ap = TRUE;
        /* Connection Type */
        if (!SYSTEM_STATUS_IS_OK(status = MapWifiAPConnectionType(
                                        wifi_persistent_info.connection_type,
                                        connection_type)))
        {
            VWSS_LOG_ERROR(("Failed to map the connection type of AP"));
        }

        /* mac id */
        if (!SYSTEM_STATUS_IS_OK(status = WifiAccessPointId(wifi_persistent_info.mac_address, str_mac)))
        {
            VWSS_LOG_ERROR(("Failed to retrive WIFI AP Mac ID"));
        }

        /* encryption type */
        if (!SYSTEM_STATUS_IS_OK(status = MapWifiAPEncryptionType(
                                            wifi_persistent_info.encryption_type,
                                             encryption_type)))
        {
            VWSS_LOG_ERROR(("Failed to map the encryption type of AP"));
        }

        /* Pwd Protected */
        if (!SYSTEM_STATUS_IS_OK(status = FormWifiAPPasswordProtected(
                                         wifi_persistent_info.encryption_type,
                                         &need_password)))
        {
            VWSS_LOG_ERROR(("Failed to retrive WIFI AP password protected details"));
        }
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
        if (!SYSTEM_STATUS_IS_OK(status = MapWifiAccessPointNetworkBandInfo(
                                            wifi_persistent_info.rf_band,
                                            rf_band)))
        {
            VWSS_LOG_ERROR(("Failed to retrive WIFI AP RF Band details"));
        }
        /*User preference of Auto connect */
        if(TRUE == wifi_persistent_info.auto_connect_enabled)
        {
            is_auto_connect_ap = TRUE;
        }
#endif

    }

    if(!wifi_isconnected)
    {
        strcpy_s((char *)wifi_state,VWS_TEMP_STRING_LENGTH_64B,JSON_REF_DEVICE_NETWORK_DISCONNECTED);
    }
    else
    {
#ifndef FEATURE_HMC_NWMGR_SUPPORTED
        strcpy_s((char *)wifi_state,VWS_TEMP_STRING_LENGTH_64B,JSON_REF_DEVICE_NETWORK_CONNECTED);
#else
        if(link_state == HMC_NW_MGR_IFACE_ON)
        {
            strcpy_s((char *)wifi_state,VWS_TEMP_STRING_LENGTH_64B,JSON_REF_DEVICE_NETWORK_CONNECTED);
        }
        else
        {
            strcpy_s((char *)wifi_state,VWS_TEMP_STRING_LENGTH_64B,JSON_REF_DEVICE_ACQUIRING_IP);
        }
#endif
    }

    /* form Json response */
    VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_NETWORK_ID,
            (const char *)wifi_interface_id);

    VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_WIFI_INTERFACE,
            ((wifi_powermode == WIFI_POWER_MODE_ON) ? JSON_REF_DEVICE_WIFI_INTERFACE_ENABLED : JSON_REF_DEVICE_WIFI_INTERFACE_DISABLED));

    VWS_Format_Bool_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_MESH_ROAMING_STATUS,
            (bool)is_roaming);

    VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_NETWORK_CONNECTION_STATE,(char *)wifi_state);

    WifiGetActiveWiFiDeviceName(wifi_ifname);

    strcpy_s((char*)ip_diag_info.network_iface_name,MAX_IFACE_NAME_LENGTH,(char *)wifi_ifname);
    if (OK != ENGAPIIPGetIPDiagnostics(STB_INTERFACE_MAC_ADDRESS,&ip_diag_info,INVALID_DEV))
    {
        VWSS_LOG_ERROR(("Get WIFI MAC Address failed."));
    }
    else
    {
        sprintf((char *)mac_address,"%x:%x:%x:%x:%x:%x",ip_diag_info.mac_address[0],ip_diag_info.mac_address[1],
            ip_diag_info.mac_address[2],ip_diag_info.mac_address[3],ip_diag_info.mac_address[4],
            ip_diag_info.mac_address[5]);

        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
        JSON_REF_NETWORK_MAC_ADDRESS, (const char *)mac_address)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed for WIFI MAC Address"));
        }
    }

    VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_WIFI_CONNECTION_TYPE,
            (const char *)connection_type);

    VWS_JSON_AddItem(json_resp, REF_DEVICES_SETTINGS_WIFI_CONNECTED_ACCESS_POINT);

    VWS_JSON_StartObject(json_resp);

    VWS_Format_String_Property_To_JSON(json_resp,
        JSON_REF_DEVICE_WIFI_AP_ID,
        (const char*) str_mac);

    VWS_Format_String_Property_To_JSON(json_resp,
        JSON_REF_DEVICE_WIFI_AP_SSID,
        (const char*) wifi_persistent_info.access_point_name);

    VWS_Format_String_Property_To_JSON(json_resp,
        JSON_REF_DEVICE_WIFI_AP_ENCRYPTION_TYPE,
        (const char*) encryption_type);

    VWS_Format_Bool_Property_To_JSON(json_resp,
        JSON_REF_DEVICE_WIFI_AP_PASSWORD_PROTECTED,
        need_password);

    VWS_Format_Bool_Property_To_JSON(json_resp,
        JSON_REF_DEVICE_WIFI_AP_IS_PERSISTED,
        is_stored_wifi_ap);

#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
     VWS_Format_Bool_Property_To_JSON(json_resp,
                JSON_REF_DEVICE_WIFI_AUTO_CONNECT,
                is_auto_connect_ap);

     VWS_Format_String_Property_To_JSON(json_resp,
                JSONR_REF_DEVICE_WIFI_NETWORK_BAND,
                (const char*) rf_band);
#endif

    FORM_NETWORK_WIFI_URL(self_ref, device_id);
    VWS_JSON_AddItem(json_resp, JSON_FIELD_LINKS);
    VWS_JSON_StartObject(json_resp);
    VWS_Format_Link_To_JSON(json_resp, JSON_FIELD_LINK_SELF,
                        (const char *)self_ref, HTTP_REQ_GET, TRUE);
    VWS_JSON_EndObject(json_resp);
    VWS_JSON_EndObject(json_resp);

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetWifiNetworkAPInfoAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();
    do
    {
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp,
                                        REF_DEVICES_SETTINGS_WIFI_ACCESS_POINTS)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem for Wifi AP failed.."));
            break;
        }
        if(ctx->query_params.wifi_params.wifi_network_info_source == REF_DEVICES_SPECIFIC_WIFI_NETWORK_INFO_SOURCE_STORAGE)
        {
            if (!SYSTEM_STATUS_IS_OK(status = GetPersistentWifiInfoListAndFrameJson(ctx)))
            {
                VWSS_LOG_ERROR(("GetPersistentWifiInfoListAndFrameJson failed.."));
                break;
            }
        }
        else if(ctx->query_params.wifi_params.wifi_network_info_source == REF_DEVICES_SPECIFIC_WIFI_NETWORK_INFO_SOURCE_SCAN)
        {
            if (!SYSTEM_STATUS_IS_OK(status = GetWifiAPArrayAndFrameJson(ctx)))
            {
                VWSS_LOG_ERROR(("GetWifiAPArray for NW wifi failed.."));
                break;
            }
        }
        else
        {
            VWSS_LOG_ERROR(("Unknown network Info source"));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
        }
    }while(0);
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetPersistentWifiInfoListAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE connection_type[VWS_TEMP_STRING_LENGTH_64B] = {0};
    UBYTE str_mac[VWS_TEMP_STRING_LENGTH_32B] = {0};
    UBYTE encryption_type[VWS_TEMP_STRING_LENGTH_64B] = {0};
    UBYTE device_id[VWS_TEMP_STRING_LENGTH_128B] = {0};
    UBYTE self_ref[VWS_TEMP_STRING_LENGTH_256B] = { '\0' };
    bool need_password = FALSE;
    UBYTE wifi_state[VWS_TEMP_STRING_LENGTH_64B] = {0};
    UBYTE wifi_isconnected = 0;
    USHORT idx = 0;
    ULONG ap_cnt = 0;
    WIFI_PERSISTENT_INFO wifi_persistent_info = {{0}};
    VWS_JSON_Context_t *json_resp = &ctx->json_resp;
    STATUS  status_wifi = ERROR;
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
    bool is_auto_connect_ap = FALSE;
    UBYTE rf_band[VWS_TEMP_STRING_LENGTH_8B] = {0};
#endif

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetDeviceId(device_id)))
    {
        VWSS_LOG_ERROR(("VWSS_UTIL_GetDeviceId failed.."));
        goto Exit;
    }

    /* to update the connected state for the active wifi access point */
    wifi_isconnected = ENGAPIWifiIsConnected();
    if(!wifi_isconnected)
    {
        strcpy_s((char *)wifi_state,VWS_TEMP_STRING_LENGTH_64B,JSON_REF_DEVICE_NETWORK_DISCONNECTED);
    }
    else
    {
        strcpy_s((char *)wifi_state,VWS_TEMP_STRING_LENGTH_64B,JSON_REF_DEVICE_NETWORK_CONNECTED);
    }

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartArray for wifi info failed.."));
        goto Exit;
    }

    for (idx = 0; idx < EPGE_NV_WIFI_INFO_COUNT; idx++)
    {
        if(EOK != memset_s(&wifi_persistent_info,sizeof(WIFI_PERSISTENT_INFO),0,sizeof(WIFI_PERSISTENT_INFO)))
        {
            VWSS_LOG_ERROR(("GetPersistentWifiInfoListAndFrameJson : memset_s failure.."));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        if (ERROR == (status_wifi = ENGAPIWifiGetPersistentInfo(&wifi_persistent_info,idx)))
        {
            VWSS_LOG_ERROR(("ENGAPIWifiGetPersistentInfo Persistent value retrival Failed.."));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        if( (status_wifi == OK) &&
            (wifi_persistent_info.access_point_name[0] != '\0') )
        {
            /* Connection Type */
            if (!SYSTEM_STATUS_IS_OK(status = MapWifiAPConnectionType(
                                            wifi_persistent_info.connection_type,
                                            connection_type)))
            {
                VWSS_LOG_ERROR(("Failed to map the connection type of AP"));
            }

            /* mac id */
            if (!SYSTEM_STATUS_IS_OK(status = WifiAccessPointId(wifi_persistent_info.mac_address, str_mac)))
            {
                VWSS_LOG_ERROR(("Failed to retrive WIFI AP Mac ID"));
            }

            /* encryption type */
            if (!SYSTEM_STATUS_IS_OK(status = MapWifiAPEncryptionType(
                                                wifi_persistent_info.encryption_type,
                                                 encryption_type)))
            {
                VWSS_LOG_ERROR(("Failed to map the encryption type of AP"));
            }

            /* Pwd Protected */
            if (!SYSTEM_STATUS_IS_OK(status = FormWifiAPPasswordProtected(
                                             wifi_persistent_info.encryption_type,
                                             &need_password)))
            {
                VWSS_LOG_ERROR(("Failed to retrive WIFI AP password protected details"));
            }
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
            if (!SYSTEM_STATUS_IS_OK(status = MapWifiAccessPointNetworkBandInfo
                                                (wifi_persistent_info.rf_band,
                                                rf_band)))
            {
                VWSS_LOG_ERROR(("Failed to retrive WIFI AP password protected details"));
            }
            /*User preference of Auto connect */
            if(TRUE == wifi_persistent_info.auto_connect_enabled)
            {
                is_auto_connect_ap = TRUE;
            }
            else
            {
                is_auto_connect_ap = FALSE;
            }
#endif
            if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp,
                NULL)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_AddItem for Wifi AP loop failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_StartObject for Wifi AP loop failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                    JSON_REF_DEVICE_WIFI_AP_ID,
                    (const char*) str_mac)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed for wifi AP ID MAC"));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                    JSON_REF_DEVICE_WIFI_AP_SSID,
                    (const char*) wifi_persistent_info.access_point_name)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed for wifi acces point name"));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                    JSON_REF_DEVICE_WIFI_CONNECTION_TYPE,
                    (const char *)connection_type)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed for wifi connction type"));
            }
            else if ( (wifi_persistent_info.is_active == TRUE) &&
                    !SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                    JSON_REF_DEVICE_NETWORK_CONNECTION_STATE,(char *)wifi_state)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed for wifi connection state"));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                    JSON_REF_DEVICE_WIFI_AP_ENCRYPTION_TYPE,
                    (const char*) encryption_type)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed for wifi encrypion type"));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Bool_Property_To_JSON(json_resp,
                    JSON_REF_DEVICE_WIFI_AP_PASSWORD_PROTECTED,
                    need_password)))
            {
                VWSS_LOG_ERROR(("VWS_Format_Bool_Property_To_JSON Failed for wifi password protected"));
                break;
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Bool_Property_To_JSON(json_resp,
                    JSON_REF_DEVICE_WIFI_AP_IS_PERSISTED,
                    TRUE)))
            {
                VWSS_LOG_ERROR(("VWS_Format_Bool_Property_To_JSON Failed for isPersisted"));
                break;
            }
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Bool_Property_To_JSON(json_resp,
                    JSON_REF_DEVICE_WIFI_AUTO_CONNECT,
                    is_auto_connect_ap)))
            {
                VWSS_LOG_ERROR(("VWS_Format_Bool_Property_To_JSON Failed for auto connect"));
                break;
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                    JSONR_REF_DEVICE_WIFI_NETWORK_BAND,
                    (const char*) rf_band)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed for AP RF band"));
            }
#endif
            else
            {
                FORM_WIFI_ACCESSPOINTS_URL(self_ref, device_id, str_mac);

                if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp,
                    JSON_FIELD_LINKS)))
                {
                    VWSS_LOG_ERROR(("VWS_JSON_AddItem for Wifi links failed.."));
                    break;
                }
                else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
                {
                    VWSS_LOG_ERROR(("VWS_JSON_StartObject for Wifi links failed.."));
                    break;
                }
                else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Link_To_JSON(json_resp, JSON_FIELD_LINK_SELF,
                            (const char *)self_ref, HTTP_REQ_GET, TRUE)))
                {
                    VWSS_LOG_ERROR(("VWS_Format_Link_To_JSON for links failed.."));
                    break;
                }
                else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
                {
                    VWSS_LOG_ERROR(("VWS_JSON_EndObject for links failed.."));
                    break;
                }
                else
                {
                    ap_cnt++;
                }
            }
            if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_EndObject for Wifi info loop failed.."));
                break;
            }
        }
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndArray(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndArray for wifi info list failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                  JSON_REF_DEVICE_SETTINGS_COUNT,(uint32_t) ap_cnt)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for wifi stored count failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                  JSON_REF_DEVICE_SETTINGS_TOTAL_COUNT,(uint32_t) EPGE_NV_WIFI_INFO_COUNT)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for total wifi info count failed.."));
        }
        else
        {
            VWSS_LOG_INFO(("Stored Wifi Info update is successful"));
        }
    }

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetWifiAPArrayAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE wifi_device_hndl = 0;
    STATUS  status_wifi = 0;
    ULONG scan_result_count = 0;
    USHORT idx = 0;
    ULONG ap_cnt = 0;
    USHORT nv_idx = 0;
    int str_operation_ret_status = EOK;
    BOOLEAN is_stored_wifi_ap = FALSE;
    BOOLEAN is_active_wifi_ap = FALSE;
    WIFI_AP_SCAN_INFO_EX *wifi_ap_info_list = NULL;
    VWS_JSON_Context_t *json_resp = &ctx->json_resp;
    WIFI_PERSISTENT_INFO wifi_persistent_info = {{0}};
    UBYTE wifi_pin[WIFI_WPA_ASCII_KEY_MAX_LENGTH] = {0};
    int diff = -1;
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
    BOOLEAN is_auto_connect_ap = 0;
#endif

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartArray for NW failed.."));
        goto Exit;
    }

    do
    {
        /*Marking status as Internal server error*/
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        if (INVALID_WIFI_DEVICE_HANDLE == (wifi_device_hndl = ENGAPIWifiGetWifiDeviceHandle()))
        {
            VWSS_LOG_ERROR(("Get Wifi device Handle Failed"));
            break;
        }

        if (ERROR == (status_wifi = ENGAPIWifiGetScanResultCount(wifi_device_hndl, &scan_result_count)))
        {
            VWSS_LOG_ERROR(("Get Scan result Count failed"));
            break;
        }

        if (scan_result_count == 0)
        {
            status = VWSS_API_STATUS_OK_BUT_NO_CONTENT;
            VWSS_LOG_ERROR(("Scan result Count = %d\n", scan_result_count));
            break;
        }

        if (NULL == (wifi_ap_info_list = (WIFI_AP_SCAN_INFO_EX *)VWS_alloc( scan_result_count * sizeof(WIFI_AP_SCAN_INFO_EX))))
        {
            VWSS_LOG_ERROR(("VWS_alloc failed"));
            break;
        }
        else if (!SYSTEM_STATUS_IS_OK(status = PopulateAcessPointInfo(wifi_ap_info_list, wifi_device_hndl,
            ctx->query_params.wifi_params.allow_duplicate_SSIDs, &scan_result_count)))
        {
            VWSS_LOG_ERROR(("Get Wifi device Handle Failed"));
            break;
        }
    }while(0);

/* Populate NVRAM Stored Access Points which are part of scan result in the top of the response */
    for (nv_idx = 0; nv_idx < EPGE_NV_WIFI_INFO_COUNT; nv_idx++)
    {
        if(EOK != memset_s(&wifi_persistent_info,sizeof(WIFI_PERSISTENT_INFO),0,sizeof(WIFI_PERSISTENT_INFO)))
        {
            VWSS_LOG_ERROR(("GetPersistentWifiInfoListAndFrameJson : memset_s failure.."));
            status = VWSS_API_STATUS_ERROR;
            break;
        }
        is_active_wifi_ap = FALSE;
        is_stored_wifi_ap = FALSE;
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
        is_auto_connect_ap = FALSE;
#endif
        if (OK != ENGAPIWifiGetPersistentInfo(&wifi_persistent_info,nv_idx))
        {
            VWSS_LOG_INFO(("ENGAPIWifiGetPersistentInfo Persistent value retrival complete.."));
            break;
        }

        if(wifi_persistent_info.access_point_name[0] != '\0')
        {
            if(wifi_persistent_info.is_active == TRUE)
            {
                is_active_wifi_ap = TRUE;
            }
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
            if(wifi_persistent_info.auto_connect_enabled == TRUE)
            {
                is_auto_connect_ap = TRUE;
            }
#endif
            for (idx = 0; idx < scan_result_count; idx++)
            {
                if(wifi_ap_info_list[idx].ap.access_point_name[0] != '\0')
                {
                    /*The below condition checks for the Mac Address , if it is not matching then the wifi SSID in wifi_ap_info_list and nvram  is checked ,if matched and In case of roaming enabled , it checks it the current connected AP is active and updates the list accordingly.*/
                    if((MacCompare(wifi_ap_info_list[idx].ap.mac_address,wifi_persistent_info.mac_address) ==  VWSS_API_STATUS_OK)||(
                            (strncmp_s(wifi_ap_info_list[idx].ap.access_point_name,
                            sizeof(wifi_ap_info_list[idx].ap.access_point_name),
                            wifi_persistent_info.access_point_name,
                            strnlen_s(wifi_persistent_info.access_point_name, WIFI_ACCESS_POINT_NAME_MAX_LENGTH),
                            &diff) == EOK) &&(diff == 0)
                     && (wifi_persistent_info.mesh_roaming_enabled == 1) && (wifi_persistent_info.is_active == TRUE)))
                    {
                        is_stored_wifi_ap = TRUE;
                        if(GetWifiPin(&wifi_persistent_info,wifi_pin) != VWSS_API_STATUS_ERROR)
                        {
                            VWSS_LOG_INFO(("GetWifiPin No PIN set.."));
                        }
                        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp,
                                                        NULL)))
                        {
                            VWSS_LOG_ERROR(("VWS_JSON_AddItem for Wifi AP loop failed.."));
                            break;
                        }
                        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
                        {
                            VWSS_LOG_ERROR(("VWS_JSON_StartObject for Wifi AP loop failed.."));
                            break;
                        }
    #ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
                        else if (!SYSTEM_STATUS_IS_OK(status = FillWifiAccessPointDetails(&wifi_ap_info_list[idx],
                            is_active_wifi_ap, is_stored_wifi_ap, is_auto_connect_ap, wifi_pin, json_resp)))
    #else
                        else if (!SYSTEM_STATUS_IS_OK(status = FillWifiAccessPointDetails(&wifi_ap_info_list[idx],
                            is_active_wifi_ap, is_stored_wifi_ap, wifi_pin, json_resp)))
    #endif
                        {
                            VWSS_LOG_ERROR(("FillWifiAccessPointDetails failed.."));
                            break;
                        }
                        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
                        {
                            VWSS_LOG_ERROR(("VWS_JSON_EndObject for Wifi AP loop failed.."));
                            break;
                        }
                        else
                        {
                            ap_cnt++;
                        }
                        /* Reset the name so that it is not coppied again to response list*/
                        memset_s(wifi_ap_info_list[idx].ap.access_point_name, WIFI_ACCESS_POINT_NAME_MAX_LENGTH, 0, WIFI_ACCESS_POINT_NAME_MAX_LENGTH);
                        memset_s(wifi_pin, WIFI_WPA_ASCII_KEY_MAX_LENGTH, 0, WIFI_WPA_ASCII_KEY_MAX_LENGTH);
                    }
                }
            }
        }
    }

   is_active_wifi_ap = FALSE;
   is_stored_wifi_ap = FALSE;
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
   is_auto_connect_ap = FALSE;
#endif

   for (idx = 0; idx < scan_result_count; idx++)
    {
        if(wifi_ap_info_list[idx].ap.access_point_name[0] != '\0')
        {
            /* Exclude null SSID's from scan results */
            if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp,
                                            NULL)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_AddItem for Wifi AP loop failed.."));
                break;
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_StartObject for Wifi AP loop failed.."));
                break;
            }
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
            else if (!SYSTEM_STATUS_IS_OK(status = FillWifiAccessPointDetails(&wifi_ap_info_list[idx],
                is_active_wifi_ap, is_stored_wifi_ap, is_auto_connect_ap, wifi_pin, json_resp)))
#else
            else if (!SYSTEM_STATUS_IS_OK(status = FillWifiAccessPointDetails(&wifi_ap_info_list[idx],
                is_active_wifi_ap, is_stored_wifi_ap, wifi_pin, json_resp)))
#endif
            {
                VWSS_LOG_ERROR(("FillWifiAccessPointDetails failed.."));
                break;
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_EndObject for Wifi AP loop failed.."));
                break;
            }
            else
            {
                ap_cnt++;
            }
        }
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndArray(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndArray for NW failed.."));
        }
        else
        {
            VWS_Format_Uint32_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_SETTINGS_COUNT,
            (uint32_t) ap_cnt);

            VWS_Format_Uint32_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_SETTINGS_TOTAL_COUNT,
            (uint32_t) scan_result_count);
        }
    }

    if (wifi_ap_info_list)
    {
        VWS_free(wifi_ap_info_list);
        wifi_ap_info_list = NULL;
    }

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS PopulateAcessPointInfo(WIFI_AP_SCAN_INFO_EX *total_ap_info_list,
    UBYTE wifi_device_hndl, BOOLEAN allow_duplicate_SSIDs,ULONG *scan_result_count)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    USHORT idx = 0;
    ULONG ap_cnt = 0;
    ULONG new_list_index ;
    ULONG new_list_size = 0;
    WIFI_SCAN_INFO_EX wifi_scan_info = {0,0,NULL};
    WIFI_AP_SCAN_INFO_EX ap_scan_info = {{{0}}};
    BOOLEAN duplicate_entry = FALSE;
    int str_operation_ret_status = EOK;
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
    USHORT nv_idx = 0;
    WIFI_PERSISTENT_INFO wifi_persistent_info = {{0}};
    STATUS wifi_status = 0;
    BOOLEAN ap_stored_in_nvram = FALSE;
    BOOLEAN list_already_updated_with_stored_ap = FALSE;
    int32_t mem_diff = 0;
#endif
    VWSS_LOG_FN_ENTRY();

   for (idx = 0; idx < *scan_result_count; idx++)
    {
        wifi_scan_info.num_scan_results = 1;
        wifi_scan_info.start_index = idx;
        wifi_scan_info.scan_informations_ex = &ap_scan_info;

        /*reset the duplicate flag and */
        duplicate_entry = FALSE;
        memset_s(&ap_scan_info, sizeof(WIFI_AP_SCAN_INFO_EX), 0, sizeof(WIFI_AP_SCAN_INFO_EX));

        if (!SYSTEM_STATUS_IS_OK(status = ENGAPIWifiGetScanResult(wifi_device_hndl, &wifi_scan_info)))
        {
            VWSS_LOG_ERROR(("ENGAPIWifiGetScanResult failed.."));
            break;
        }

        if (allow_duplicate_SSIDs == FALSE)
        {
            for (new_list_index = 0; new_list_index < new_list_size; new_list_index++)
            {

                /*Comparing duplicate SSIDs and encryption types.In case of duplicates occured,
                  SSID containing max signal strength will be given preference*/
                   if ((ERR_IS_OK(strcmp_s((const char *)wifi_scan_info.scan_informations_ex->ap.access_point_name,
                        WIFI_ACCESS_POINT_NAME_MAX_LENGTH,
                        (const char*)total_ap_info_list[new_list_index].ap.access_point_name, &str_operation_ret_status)) &&
                        (!str_operation_ret_status)) &&
                        (wifi_scan_info.scan_informations_ex->ap_info_ex.encryptions[0].encryption == total_ap_info_list[new_list_index].ap_info_ex.encryptions[0].encryption))
                {
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
                    /*
                    ** In the event of duplicate SSIDs the below code gives first
                    ** preference to the access points which are stored in NVRAM.
                    ** Then signal strength is considered further to select the access point.
                    */
                    /*
                    ** The function has two list
                    ** input list - wifi_scan_info : wifi scan list from ENGAPIWifiGetScanResult
                    ** Output list - total_ap_info_list: It takes wifi_scan_info and removes the duplicate SSIDs
                    **                                   and populate total_ap_info_list
                    ** i/p list is parsed and o/p list is updated, till we find any duplicates.
                    ** once we come across two duplicate SSIDs we compare both these SSIDs to check their presence in NVRAM.
                    ** IF both these SSIDs are present in NVRAM  or if none of them is present in NVRAM
                    ** then we compare their signal strength and keep higher signal strength in output.
                    ** If only one of them is present in NVRAM then we update the output list accordingly.
                    */
                    ap_stored_in_nvram = FALSE;
                    list_already_updated_with_stored_ap = FALSE;

                    for (nv_idx = 0; nv_idx < EPGE_NV_WIFI_INFO_COUNT; nv_idx++)
                    {
                        if(OK != memset_s(&wifi_persistent_info,sizeof(WIFI_PERSISTENT_INFO),0,sizeof(WIFI_PERSISTENT_INFO)))
                        {
                            VWSS_LOG_ERROR(("GetPersistentWifiInfoListAndFrameJson : memset_s failure.."));
                            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                        }

                        if (ERROR == (wifi_status = ENGAPIWifiGetPersistentInfo(&wifi_persistent_info,nv_idx)))
                        {
                            VWSS_LOG_ERROR(("ENGAPIWifiGetPersistentInfo Persistent value retrival Failed.."));
                            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                        }

                        if (wifi_status == OK)
                        {
                            if ((EOK == memcmp_s((void*)wifi_persistent_info.mac_address, WIFI_MAC_ADDR_MAX_LENGTH,
                                (void*) total_ap_info_list[new_list_index].ap.mac_address,WIFI_MAC_ADDR_MAX_LENGTH,&mem_diff)) && (mem_diff == 0))
                            {
                                /* Check to see if the list has been already updated with a SSID
                                ** stored in NVRAM in previous iterations. In this case list shall not be changed */
                                list_already_updated_with_stored_ap = TRUE;
                            }
                            else if((EOK == memcmp_s((void*)wifi_persistent_info.mac_address, WIFI_MAC_ADDR_MAX_LENGTH,
                                (void*) wifi_scan_info.scan_informations_ex->ap.mac_address,WIFI_MAC_ADDR_MAX_LENGTH,&mem_diff)) && (mem_diff == 0))
                            {
                                /*If the SSID encountered in current iteration is present in NVRAM*/
                                ap_stored_in_nvram = TRUE;
                            }
                        }
                    }
                    if(list_already_updated_with_stored_ap == ap_stored_in_nvram)
                    {
                        /* This is the case where both the APs having same SSID, are either stored in NVRAM or both are not stored.
                        ** In either case we need to keep the AP having greater signal strength in our output list */
#endif
                        if(wifi_scan_info.scan_informations_ex->ap_info_ex.rx_signal_strength > total_ap_info_list[new_list_index].ap_info_ex.rx_signal_strength)
                        {
                            /*Override the structure with the updated information*/
                            memcpy_s((void *)&total_ap_info_list[new_list_index], sizeof(WIFI_AP_SCAN_INFO_EX),
                                (const void *) wifi_scan_info.scan_informations_ex, sizeof(WIFI_AP_SCAN_INFO_EX));
                        }
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
                    }
                    else if(TRUE == ap_stored_in_nvram)
                    {
                        /*This handles the case when only one among the two duplicate SSIDs is stored in NVRAM*/
                        memcpy_s((void *)&total_ap_info_list[new_list_index], sizeof(WIFI_AP_SCAN_INFO_EX),
                                (const void *) wifi_scan_info.scan_informations_ex, sizeof(WIFI_AP_SCAN_INFO_EX));
                    }
                    else
                    {
                        VWSS_LOG_INFO(("List already updated .."));
                    }
#endif
                    duplicate_entry = TRUE;
                    break;
                }
            }
        }

        if (!duplicate_entry)
        {
            memcpy_s((void *)&total_ap_info_list[new_list_size], sizeof(WIFI_AP_SCAN_INFO_EX),
               (const void *) wifi_scan_info.scan_informations_ex, sizeof(WIFI_AP_SCAN_INFO_EX));
            new_list_size++;
        }
    }
   *scan_result_count = new_list_size;

    VWSS_LOG_FN_EXIT(status);
    return status;
}
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
static SYSTEM_STATUS FillWifiAccessPointDetails(WIFI_AP_SCAN_INFO_EX *wifi_ap_scan_info, BOOLEAN is_active_wifi_ap, BOOLEAN is_stored_wifi_ap, BOOLEAN is_auto_connect_ap, UBYTE *wifi_pin, VWS_JSON_Context_t *json_resp)
#else
static SYSTEM_STATUS FillWifiAccessPointDetails(WIFI_AP_SCAN_INFO_EX *wifi_ap_scan_info, BOOLEAN is_active_wifi_ap, BOOLEAN is_stored_wifi_ap, UBYTE *wifi_pin, VWS_JSON_Context_t *json_resp)
#endif
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    bool need_password = FALSE;
    UBYTE device_id[VWS_TEMP_STRING_LENGTH_128B] = {0};
    UBYTE str_mac[VWS_TEMP_STRING_LENGTH_32B] = {0};
    UBYTE encryption_type[VWS_TEMP_STRING_LENGTH_64B] = {0};
    UBYTE wifi_standards[VWS_TEMP_STRING_LENGTH_256B] = {0};
    UBYTE self_ref[VWS_TEMP_STRING_LENGTH_256B] = { '\0' };
    UBYTE pin_length = 0;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetDeviceId(device_id)))
    {
        VWSS_LOG_ERROR(("VWSS_UTIL_GetDeviceId failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = WifiAccessPointId(
                                        wifi_ap_scan_info->ap.mac_address,
                                        str_mac)))
    {
        VWSS_LOG_ERROR(("Failed to retrive the mac address"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = MapWifiAPEncryptionType(
                                        wifi_ap_scan_info->ap_info_ex.encryptions[0].encryption,
                                         encryption_type)))
    {
        VWSS_LOG_ERROR(("Failed to map the encryption type of AP"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = FormWifiAPPasswordProtected(
                                         wifi_ap_scan_info->ap_info_ex.encryptions[0].encryption,
                                         &need_password)))
    {
        VWSS_LOG_ERROR(("Failed to map the encryption type of AP"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = FormWifiAPStandardSupported(
                                             wifi_ap_scan_info->ap_info_ex.standards,
                                             wifi_standards)))
    {
        VWSS_LOG_ERROR(("Failed to map the supported standards of Wifi AP"));
    }
    else
    {
        VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_WIFI_AP_ID,
            (const char*) str_mac);

        VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_WIFI_AP_SSID,
            (const char*) wifi_ap_scan_info->ap.access_point_name);

        VWS_Format_Uint32_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_WIFI_AP_SIGNAL_STRENGTH,
            (int32_t) wifi_ap_scan_info->ap_info_ex.rx_signal_strength);

        VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_WIFI_AP_ENCRYPTION_TYPE,
            (const char*) encryption_type);

        VWS_Format_Bool_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_WIFI_AP_PASSWORD_PROTECTED,
            need_password);

        VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_WIFI_AP_STANDARD,
            wifi_standards);

        VWS_Format_Bool_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_WIFI_AP_IS_PERSISTED,
            is_stored_wifi_ap);
        if(is_stored_wifi_ap == TRUE)
        {
            pin_length = strnlen_s(
                    (const char *)wifi_pin,WIFI_WPA_ASCII_KEY_MAX_LENGTH);
            VWSS_LOG_INFO(("FillWifiAccessPointDetails pin length{%d}..", pin_length));
            if(pin_length > 0)
            {
                VWS_Format_String_Property_To_JSON(json_resp,
                    JSON_REF_DEVICE_WIFI_PIN,
                    wifi_pin);
            }
            VWS_Format_Bool_Property_To_JSON(json_resp,
                JSON_REF_DEVICE_WIFI_AP_IS_ACTIVE,
                is_active_wifi_ap);
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
            VWS_Format_Bool_Property_To_JSON(json_resp,
                JSON_REF_DEVICE_WIFI_AUTO_CONNECT,
                is_auto_connect_ap);
#endif
        }
        FORM_WIFI_ACCESSPOINTS_URL(self_ref, device_id, str_mac);
        VWS_JSON_AddItem(json_resp, JSON_FIELD_LINKS);
        VWS_JSON_StartObject(json_resp);
        VWS_Format_Link_To_JSON(json_resp, JSON_FIELD_LINK_SELF,
                            (const char *)self_ref, HTTP_REQ_GET, TRUE);
        VWS_JSON_EndObject(json_resp);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS FormWifiAPPasswordProtected(UBYTE encryption, bool *need_password)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    switch (encryption)
    {
    case WIFI_ENCRYPTION_WEP64:
    case WIFI_ENCRYPTION_WEP128:
    case WIFI_ENCRYPTION_WPA:
    case WIFI_ENCRYPTION_WPA2:
    case WIFI_ENCRYPTION_WPA2_MIXED:
        *need_password = TRUE;
        break;
    case WIFI_ENCRYPTION_UNDEF:
    case WIFI_ENCRYPTION_NONE:
    case WIFI_ENCRYPTION_UNSUPPORTED:
    default:
        *need_password = FALSE;
        break;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS FormWifiAPStandardSupported(USHORT standard, UBYTE *wifi_standards)
{

    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE value[VWS_TEMP_STRING_LENGTH_16B] = {0};

    VWSS_LOG_FN_ENTRY();

    if (0 == standard)
    {
        status = VWSS_API_STATUS_ERROR;
        goto Exit;
    }

    if (standard & WIFI_STANDARD_802_11_A)
    {
        strcpy_s((char*) value, VWS_TEMP_STRING_LENGTH_16B, VWSS_SP_REF_WIFI_STANDARD_802_11_A);
        FORM_COMMA_SEPERATED_WIFI_STANDARDS(wifi_standards, value);
    }

    if ((standard & WIFI_STANDARD_802_11_B) >> 1)
    {
        strcpy_s((char*) value, VWS_TEMP_STRING_LENGTH_16B, VWSS_SP_REF_WIFI_STANDARD_802_11_B);
        FORM_COMMA_SEPERATED_WIFI_STANDARDS(wifi_standards, value);
    }

    if ((standard & WIFI_STANDARD_802_11_G) >> 2)
    {
        strcpy_s((char*) value, VWS_TEMP_STRING_LENGTH_16B, VWSS_SP_REF_WIFI_STANDARD_802_11_G);
        FORM_COMMA_SEPERATED_WIFI_STANDARDS(wifi_standards, value);
    }

    if ((standard & WIFI_STANDARD_802_11_N) >> 3)
    {
        strcpy_s((char*) value, VWS_TEMP_STRING_LENGTH_16B, VWSS_SP_REF_WIFI_STANDARD_802_11_N);
        FORM_COMMA_SEPERATED_WIFI_STANDARDS(wifi_standards, value);
    }

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;

}

SYSTEM_STATUS WifiAccessPointId(UBYTE *mac_addr, UBYTE *str_mac)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if (NULL != mac_addr)
    {
        sprintf((char *)str_mac, "%02x:%02x:%02x:%02x:%02x:%02x", mac_addr[0],
                mac_addr[1], mac_addr[2], mac_addr[3], mac_addr[4], mac_addr[5]);
    }
    else
    {
        status = VWSS_API_STATUS_ERROR;
        VWSS_LOG_ERROR(("WifiAccessPointId: Mac address retrived is NULL"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS MapWifiAPEncryptionType(UBYTE encryption, UBYTE *encryption_type)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    const char *temp_string = NULL;

    VWSS_LOG_FN_ENTRY();

    switch (encryption)
    {
    case WIFI_ENCRYPTION_WEP64:
        temp_string = WIFI_ENCRYPTION_WEP64_STR;
        break;

    case WIFI_ENCRYPTION_WEP128:
        temp_string = WIFI_ENCRYPTION_WEP128_STR;
        break;

    case WIFI_ENCRYPTION_WPA:
        temp_string = WIFI_ENCRYPTION_WPA_STR;
        break;

    case WIFI_ENCRYPTION_WPA2:
        temp_string = WIFI_ENCRYPTION_WPA2_STR;
        break;

    case WIFI_ENCRYPTION_WPA2_MIXED:
        temp_string = WIFI_ENCRYPTION_WPA2_MIXED_STR;
        break;

    case WIFI_ENCRYPTION_UNDEF:
    case WIFI_ENCRYPTION_NONE:
    case WIFI_ENCRYPTION_UNSUPPORTED:
    default:
        temp_string = WIFI_ENCRYPTION_NONE_STR;
        break;
    }

    if (temp_string)
    {
        status = (ERR_IS_NOTOK(strcpy_s((char *)encryption_type,
                 VWS_TEMP_STRING_LENGTH_64B, temp_string)))?
                 VWSS_API_STATUS_INTERNAL_SERVER_ERROR : VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapWifiAPConnectionType(UBYTE connection_type, UBYTE *connection_type_str)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    const char *temp_string = NULL;

    VWSS_LOG_FN_ENTRY();

    switch (connection_type)
    {
        case WIFI_CONNECTION_TYPE_MANUAL:
            temp_string = WIFI_CONNECTION_TYPE_MANUAL_STR;
            break;
        case WIFI_CONNECTION_TYPE_NETWORK:
            temp_string = WIFI_CONNECTION_TYPE_NETWORK_STR;
            break;
        case WIFI_CONNECTION_TYPE_WPS_PIN_BASED:
            temp_string = WIFI_CONNECTION_TYPE_WPS_PIN_BASED_STR;
            break;
        case WIFI_CONNECTION_TYPE_WPS_PUSH_BUTTON:
            temp_string = WIFI_CONNECTION_TYPE_WPS_PUSH_BUTTON_STR;
            break;
        default:
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            VWSS_LOG_ERROR(("Failed to retrive connection type"));
            break;
    }

    if ((status == VWSS_API_STATUS_OK) && (temp_string != NULL))
    {
        status = (ERR_IS_NOTOK(strcpy_s((char *)connection_type_str,
                 VWS_TEMP_STRING_LENGTH_64B, temp_string)))?
                 VWSS_API_STATUS_INTERNAL_SERVER_ERROR : VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/* Compare the mac address */
static SYSTEM_STATUS MacCompare(const UBYTE *mac1, const UBYTE *mac2)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    USHORT mac_index = 0;

    for( mac_index = 0; mac_index < WIFI_MAC_ADDR_MAX_LENGTH; mac_index++ )
    {
        if( mac1[mac_index] != mac2[mac_index] )
        {
            break;
        }
    }
    if( mac_index == WIFI_MAC_ADDR_MAX_LENGTH )
    {
        status = VWSS_API_STATUS_OK;
    }
    return status;
}

/* Converts byte array (eg: "0x66, 0x41 0x11 0x11 0x11 0x11 0x11 0x11 0x11 0x11 0xaa 0xae 0xee") to string "66411111111111111111aaaeee" like this */
static SYSTEM_STATUS ConvertASCIItoString(UBYTE *pin, UBYTE *byte_array, UBYTE input_size)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE index = 0;

    for (index = 0; index < input_size; ++index)
    {
        snprintf((char *) &pin[index*2], 3, "%02x",byte_array[index]&0xFF);
    }

    return status;
}


/* Get Wifi PIN based onn ecryption type.*/
static SYSTEM_STATUS GetWifiPin(WIFI_PERSISTENT_INFO *wifi_info,UBYTE *wifi_pin)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    switch (wifi_info->encryption_type)
    {
        case WIFI_ENCRYPTION_WEP64:
            memset_s(wifi_pin, WIFI_WPA_ASCII_KEY_MAX_LENGTH, 0, WIFI_WPA_ASCII_KEY_MAX_LENGTH);
            ConvertASCIItoString(wifi_pin, wifi_info->encryption_key, WIFI_WEP64_KEY_MAX_LENGTH);
            break;

        case WIFI_ENCRYPTION_WEP128:
            memset_s(wifi_pin, WIFI_WPA_ASCII_KEY_MAX_LENGTH, 0, WIFI_WPA_ASCII_KEY_MAX_LENGTH);
            ConvertASCIItoString(wifi_pin, wifi_info->encryption_key, WIFI_WEP128_KEY_MAX_LENGTH);
            break;

        case WIFI_ENCRYPTION_WPA:
        case WIFI_ENCRYPTION_WPA2:
        case WIFI_ENCRYPTION_WPA2_MIXED:
           if (wifi_info->ascii_enable)
            {
                if (EOK != memcpy_s(wifi_pin,WIFI_WPA_ASCII_KEY_MAX_LENGTH,
                                    wifi_info->encryption_key, WIFI_WPA_ASCII_KEY_MAX_LENGTH))
                {
                    VWSS_LOG_ERROR(("GetWifiPin memcpy_s failed "));
                }
            }
            else
            {
                if (EOK != memcpy_s(wifi_pin,WIFI_WPA_ASCII_KEY_MAX_LENGTH,
                                    wifi_info->encryption_key, WIFI_WPA_KEY_MAX_LENGTH))
                {
                    VWSS_LOG_ERROR(("GetWifiPin memcpy_s failed "));
                }
            }
            break;

        case WIFI_ENCRYPTION_NONE:
        case WIFI_ENCRYPTION_UNSUPPORTED:
        default:
            status = VWSS_API_STATUS_ERROR;
            VWSS_LOG_ERROR(("Invalid \"encryptionType\""));
            break;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
static SYSTEM_STATUS MapWifiAccessPointNetworkBandInfo (UBYTE persistent_rf_band,UBYTE* rf_band)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    const char *temp_string = NULL;

    VWSS_LOG_FN_ENTRY();

    if(TRUE == persistent_rf_band)
    {
        temp_string = WIFI_RF_BAND_5GHZ_STR;
    }
    else
    {
        temp_string = WIFI_RF_BAND_2_4GHZ_STR;
    }
    if (temp_string)
    {
        status = (ERR_IS_NOTOK(strcpy_s((char *)rf_band,
                 VWS_TEMP_STRING_LENGTH_8B, temp_string)))?
                 VWSS_API_STATUS_INTERNAL_SERVER_ERROR : VWSS_API_STATUS_OK;
    }

}
#endif /*FEATURE_WIFI_AUTO_SWITCH_SUPPORT*/
#endif /*FEATURE_WIFI_USB_CLIENT_SUPPORT */

#ifdef FEATURE_BLUETOOTH
SYSTEM_STATUS ProcessBluetoothDeleteRequest(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if (!ctx)
    {
        VWSS_LOG_ERROR(("Invalid Parameter"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    switch (ctx->ref_devices_req_type)
    {
    case REF_DEVICES_REQ_TYPE_SETTINGS_BLUETOOTH_SCANNING:
        status = ManageBluetoothScan(ctx);
        break;
    case REF_DEVICES_REQ_TYPE_SETTINGS_BLUETOOTH_CONNECT:
        status = ManageBluetoothRemoteDevice(ctx);
        break;
     case REF_DEVICES_REQ_TYPE_SETTINGS_BLUETOOTH_PAIR:
        status = ManageBluetoothPairDevice(ctx);
        break;
    default:
        status = VWSS_API_STATUS_INVALID_PARAMETER;
        break;
    }

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}


static SYSTEM_STATUS GetBluetoothScanStatusAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    UBYTE scan_id[VWS_TEMP_STRING_LENGTH_128B] = {0};
    UBYTE devices_uri[VWS_TEMP_STRING_LENGTH_128B] = {0};
    UBYTE scan_uri[VWS_TEMP_STRING_LENGTH_128B] = {0};
    USHORT num_devices = 0;
    ULONG scan_status = 0;
    VWSS_LOG_FN_ENTRY();

    sprintf((char*)scan_id,"%d",REF_BT_SCAN_ID);
    FORM_BLUETOOTH_DEVICES_URL(devices_uri,ctx->device_id);
    FORM_BLUETOOTH_SCAN_URL(scan_uri,ctx->device_id,scan_id);

    if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&ctx->json_resp,
            JSON_FIELD_ID,(const char*)scan_id)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed for bluetooth scan id "));
    }
    else if (OK != ENGAPIBluetoothGetScanningStatus(0, &scan_status))/*TODO for bluetooth_adapter_id, as of now we are passing it as zero*/
    {
        VWSS_LOG_ERROR(("ENGAPIBluetoothGetNumOfScannedDevices failed.."));
    }
    else if (OK != ENGAPIBluetoothGetNumOfScannedDevices(0,&num_devices))/*TODO for bluetooth_adapter_id, as of now we are passing it as zero*/
    {
        VWSS_LOG_ERROR(("ENGAPIBluetoothGetNumOfScannedDevices failed.."));
    }
    else
    {
        status = VWSS_API_STATUS_OK;
    }
    if(SYSTEM_STATUS_IS_OK(status))
    {
        if(scan_status == SCAN_STARTED)
        {
            VWS_Format_String_Property_To_JSON(&ctx->json_resp, JSON_REF_DEVICE_BLUETOOTH_STATUS, "SCAN_STARTED" );
        }
        else if(scan_status == SCAN_STOPPED)
        {
            VWS_Format_String_Property_To_JSON(&ctx->json_resp, JSON_REF_DEVICE_BLUETOOTH_STATUS, "SCAN_STOPPED" );
        }
        else if(scan_status == SCAN_IDLE)
        {
            VWS_Format_String_Property_To_JSON(&ctx->json_resp, JSON_REF_DEVICE_BLUETOOTH_STATUS, "SCAN_IDLE" );
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(&ctx->json_resp,
                JSON_REF_DEVICE_BLUETOOTH_NUM_OF_DEVICES_FOUND, num_devices)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed for bluetooth scan id "));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp,
                                  JSON_FIELD_LINKS)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem for bluetooth scan links failed."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject for bluetooth scan links failed."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Link_To_JSON(&ctx->json_resp,
            (const char *)JSON_REF_DEVICE_BLUETOOTH_GET_DEVICE_LIST, (const char *)devices_uri, HTTP_REQ_GET, FALSE)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Link_To_JSON for links failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Link_To_JSON(&ctx->json_resp,
            JSON_FIELD_LINK_SELF, (const char *)scan_uri, HTTP_REQ_GET, FALSE)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Link_To_JSON for links failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject for links failed.."));
        }
        else
        {
            status = VWSS_API_STATUS_OK;
        }
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetBluetoothDevicesAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    USHORT scan_idx=0;
    USHORT num_devices=0;
    UBYTE device_id[VWS_TEMP_STRING_LENGTH_128B] = {0};
    UBYTE self_uri[VWSS_MAX_URI_LENGHT] = {0};
    UBYTE str_mac[VWS_TEMP_STRING_LENGTH_128B] = {0};
    BLUETOOTH_SCANNED_DEVICE scanned_dev = {0};

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp, JSON_REF_DEVICE_BLUETOOTH_DEVICES)))
    {
         VWSS_LOG_ERROR(("VWS_JSON_AddItem for bluetooth failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartArray for bluetooth failed.."));
    }
    else if (OK != ENGAPIBluetoothGetNumOfScannedDevices(0,&num_devices))/*TODO for bluetooth_adapter_id, as of now we are passing it as zero*/
    {
        status= VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        VWSS_LOG_ERROR(("ENGAPIBluetoothGetNumOfScannedDevices failed.."));
    }
    else
    {
        VWSS_LOG_INFO(("ENGAPIBluetoothGetNumOfScannedDevices {%d}..", num_devices));
        for(scan_idx=0; scan_idx < num_devices; scan_idx++)
        {
            VWSS_LOG_INFO(("scan_idx  = %d",scan_idx));
            memset_s(&scanned_dev, sizeof(BLUETOOTH_SCANNED_DEVICE), 0, sizeof(BLUETOOTH_SCANNED_DEVICE));
            if (OK != ENGAPIBluetoothGetScannedDeviceInfo(0,scan_idx,&scanned_dev))/*TODO for bluetooth_adapter_id, as of now we are passing it as zero*/
            {
                VWSS_LOG_ERROR(("ENGAPIBluetoothGetScannedDeviceInfo failed.."));
                /* ignoring error if it fails to get any one of the device info and continuing get the info of for remaining devices*/
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp, NULL)))
            {
               VWSS_LOG_ERROR(("VWS_JSON_AddItem forbluetooth loop failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_EndObject for bluetooth loop failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Bool_Property_To_JSON(&ctx->json_resp,
                 JSON_REF_DEVICE_BLUETOOTH_PAIRED,(bool) scanned_dev.paired)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed for bluetooth "));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Bool_Property_To_JSON(&ctx->json_resp,
                 JSON_REF_DEVICE_NETWORK_CONNECTED,(bool) scanned_dev.connected)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed for bluetooth "));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&ctx->json_resp,
                 JSON_FIELD_ID, (const char *) scanned_dev.address)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed for bluetooth "));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&ctx->json_resp,
                 JSON_REF_DEVICE_BLUETOOTH_FRIENDLY_NAME, (const char *) scanned_dev.friendly_name)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed for bluetooth "));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&ctx->json_resp,
                 JSON_REF_DEVICE_BLUETOOTH_ICON_NAME, (const char *)scanned_dev.icon )))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed for bluetooth "));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&ctx->json_resp,
                 JSON_REF_DEVICE_BLUETOOTH_APPEARANCE, (const char *)scanned_dev.appearance)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed for bluetooth "));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&ctx->json_resp,
                 JSON_REF_DEVICE_BLUETOOTH_NAME, (const char *)scanned_dev.name )))
            {
                 VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed for bluetooth "));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Int32_Property_To_JSON(&ctx->json_resp,
                 JSON_REF_DEVICE_BLUETOOTH_BATTERY,(int)scanned_dev.battery_percentage)))
            {
                 VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed for bluetooth "));
            }
            else
            {
                memset_s((void *)str_mac, VWS_TEMP_STRING_LENGTH_128B, 0, VWS_TEMP_STRING_LENGTH_128B);
                sprintf((char *)str_mac,scanned_dev.address);
            }
            if (!SYSTEM_STATUS_IS_OK(status = AddConnectLinksToBluetoothJSONResponse(ctx, str_mac, &scanned_dev)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed for bluetooth "));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_EndObject for bluetooth loop failed.."));
            }
            VWSS_LOG_INFO(("VWS_JSON_EndObject {Loop END=%d}..", scan_idx));
        }
    }
    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndArray(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartArray for bluetooth failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = FormSelfLinksAndFrameJson(&ctx->json_resp,
        ctx->request_params->path, NULL, NULL)))
    {
        VWSS_LOG_ERROR(("FormSelfLinksAndFrameJson external failed.."));
    }
    VWSS_LOG_INFO(("json response [ %s ]",ctx->json_resp.buffer));
    VWSS_LOG_FN_EXIT(status);
    return status;
}

 static SYSTEM_STATUS AddConnectLinksToBluetoothJSONResponse(SP_REF_DEVICES_CONTEXT *ctx,UBYTE *str_mac, BLUETOOTH_SCANNED_DEVICE *scanned_dev)
 {
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    UBYTE uri[VWSS_MAX_URI_LENGHT] = {0};
    UBYTE remove_uri[VWS_TEMP_STRING_LENGTH_128B] = {0};
    UBYTE temp_str[VWSS_MAX_URI_LENGHT] = {0};
    UBYTE method[VWSS_MAX_URI_LENGHT] = {0};

    VWSS_LOG_FN_ENTRY();

    strcpy_s((char *)temp_str,  VWSS_MAX_URI_LENGHT, ((scanned_dev->paired == 1) ? REF_DEVICES_SETTINGS_BLUETOOTH_CONNECT : REF_DEVICES_SETTINGS_BLUETOOTH_PAIR));

    FORM_BLUETOOTH_CONNECT_URL(uri, ctx->device_id, temp_str, str_mac);

    strcpy_s((char *)method,  VWSS_MAX_URI_LENGHT, ((scanned_dev->connected == 1) ? HTTP_REQ_DELETE : HTTP_REQ_PUT));

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp,
                                      JSON_FIELD_LINKS)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for bluetooth scan links failed."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject for bluetooth scan links failed."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Link_To_JSON(&ctx->json_resp,
                                      (const char *)temp_str, (const char *)uri, (const char *)method, FALSE)))
    {
        VWSS_LOG_ERROR(("VWS_Format_Link_To_JSON for links failed.."));
    }

    if(scanned_dev->paired == 1)
    {
        FORM_BLUETOOTH_REMOVE_DEVICE_URL(remove_uri, ctx->device_id, str_mac);
        status = VWS_Format_Link_To_JSON(&ctx->json_resp, (const char *)JSON_REF_DEVICE_BLUETOOTH_REMOVE, (const char *)remove_uri, HTTP_REQ_DELETE, FALSE);
    }
    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject for links failed.."));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

 static SYSTEM_STATUS GetBluetoothAutoConnect(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    STORAGE_BT_ADAPTER_DEVICE_SETTINGS bt_adapter_settings = {0};

    VWSS_LOG_FN_ENTRY();

    if(OK != ENGAPIStorageGetBTAdapterDeviceSettings(&bt_adapter_settings))
    {
        VWSS_LOG_ERROR(("ENGAPIStorageGetBTAdapterDeviceSettings Failed!!"));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Bool_Property_To_JSON(json_resp,
                                             REF_DEVICES_SETTINGS_BLUETOOTH_AUTOCONNECT,
                                          (bool)bt_adapter_settings.auto_connect)))
    {
        VWSS_LOG_ERROR(("VWS_Format_Bool_Property_To_JSON failed."));
    }

    VWSS_LOG_INFO(("auto_connect:%d",bt_adapter_settings.auto_connect));

    VWSS_LOG_FN_EXIT(status);
    return status;
}

 static SYSTEM_STATUS GetBluetoothSettingsAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;

    VWSS_LOG_FN_ENTRY();

    if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp, JSON_FIELD_PROPERTIES)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for bluetooth settings failed.."));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject for bluetooth settings failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = GetBluetoothAutoConnect(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("GetAutoConnect Failed!!"));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject for bluetooth settings failed.."));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ConfigurebluetoothInterface(SP_REF_DEVICES_CONTEXT *ctx)
{
     SYSTEM_STATUS status = VWSS_API_STATUS_OK;
     int str_operation_ret_status = EOK;
     UBYTE *bt_config_val = NULL;

     VWSS_LOG_FN_ENTRY();

     bt_config_val = ctx->payload_params.settings_params.bt_configure;
     if (ERR_IS_OK(strcmp_s(JSON_REF_DEVICE_WIFI_INTERFACE_ENABLED,
                   sizeof(JSON_REF_DEVICE_WIFI_INTERFACE_ENABLED),
                   (const char*)bt_config_val, &str_operation_ret_status)) &&
                   (!str_operation_ret_status))
     {
        if(OK != ENGAPIBluetoothStartBluetoothAdapter(0))/*TODO for bluetooth_adapter_id, as of now we are passing it as zero*/
        {
          status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
     }
     else if (ERR_IS_OK(strcmp_s(JSON_REF_DEVICE_WIFI_INTERFACE_DISABLED,
                        sizeof(JSON_REF_DEVICE_WIFI_INTERFACE_DISABLED),
                        (const char*)bt_config_val, &str_operation_ret_status)) &&
                        (!str_operation_ret_status))
     {
        if(OK != ENGAPIBluetoothStopBluetoothAdapter(0))/*TODO for bluetooth_adapter_id, as of now we are passing it as zero*/
        {
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
     }
     else
     {
         VWSS_LOG_ERROR(("BT configure invalid paramter"));
         status = VWSS_API_STATUS_INVALID_PARAMETER;
         goto Exit;
     }

 Exit:
     VWSS_LOG_FN_EXIT(status);
     return status;
}

static SYSTEM_STATUS ManageBluetoothScan(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    int str_operation_ret_status = EOK;
    UBYTE uri[VWS_TEMP_STRING_LENGTH_128B] = {0};

    VWSS_LOG_FN_ENTRY();

    FORM_BLUETOOTH_DEVICES_URL(uri,ctx->device_id);

    if (ERR_IS_OK(strcmp_s(HTTP_REQ_PUT, sizeof(HTTP_REQ_PUT), (const char*)ctx->request_params->method, &str_operation_ret_status))
        && (!str_operation_ret_status))
    {
        VWSS_LOG_INFO(("ENGAPIBluetoothSetDiscoveryFilter  discovery filter =%d",ctx->payload_params.settings_params.bt_scan_filter));
        if (OK != ENGAPIBluetoothSetDiscoveryFilter(0, ctx->payload_params.settings_params.bt_scan_filter))
        {
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            VWSS_LOG_ERROR(("ENGAPIBluetoothStartScan failed..status[0x%x]",status));
        }
        else if (OK != ENGAPIBluetoothStartScan(0))/*TODO for bluetooth_adapter_id, as of now we are passing it as zero*/
        {
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            VWSS_LOG_ERROR(("ENGAPIBluetoothStartScan failed..status[0x%x]",status));
        }
        else
        {
            if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_EndObject for bluetooth loop failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = GetBluetoothScanStatusAndFrameJson(ctx)))
            {
                VWSS_LOG_ERROR(("GetBluetoothScanStatusAndFrameJson failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_EndObject for bluetooth loop failed.."));
            }
            VWSS_LOG_INFO(("ManageBluetoothScan start scan  =%x",status));
        }
    }
    else if (ERR_IS_OK(strcmp_s(HTTP_REQ_DELETE, sizeof(HTTP_REQ_DELETE), (const char*)ctx->request_params->method, &str_operation_ret_status))
        && (!str_operation_ret_status))
    {
        if (OK != ENGAPIBluetoothStopScan(0))/*TODO for bluetooth_adapter_id, as of now we are passing it as zero*/
        {
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            VWSS_LOG_ERROR(("ENGAPIBluetoothStopScan failed..status[0x%x]",status));
         }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ManageBluetoothPairDevice(SP_REF_DEVICES_CONTEXT *ctx)
{
     SYSTEM_STATUS status = VWSS_API_STATUS_OK;
     int str_operation_ret_status = EOK;
     UBYTE buffer[VWS_TEMP_STRING_LENGTH_128B] = {0};
     BLUETOOTH_REMOTE_DEVICE remote_dev;

     VWSS_LOG_FN_ENTRY();

     memset_s(remote_dev.address, BLUETOOTH_ADDR_STR_MAX_LENGTH, '\0', BLUETOOTH_ADDR_STR_MAX_LENGTH);

     if (ERR_IS_OK(strcmp_s(HTTP_REQ_PUT, sizeof(HTTP_REQ_PUT), (const char*)ctx->request_params->method, &str_operation_ret_status))
         && (!str_operation_ret_status))
     {
        if (OK != ENGAPIBluetoothStopScan(0))/*TODO for bluetooth_adapter_id, as of now we are passing it as zero*/
        {
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            VWSS_LOG_ERROR(("ENGAPIBluetoothStopScan failed..status[0x%x]",status));
        }
        else
        {
            sprintf((char *)buffer, "%02X:%02X:%02X:%02X:%02X:%02X",
                 ctx->payload_params.settings_params.remote_dev.address[0],
                 ctx->payload_params.settings_params.remote_dev.address[1],
                 ctx->payload_params.settings_params.remote_dev.address[2],
                 ctx->payload_params.settings_params.remote_dev.address[3],
                 ctx->payload_params.settings_params.remote_dev.address[4],
                 ctx->payload_params.settings_params.remote_dev.address[5]);
            strcpy_s((char*) &remote_dev.address, BLUETOOTH_ADDR_STR_MAX_LENGTH, (const char *)buffer);
            VWSS_LOG_INFO(("Pairing request for device  =%s",remote_dev.address));

            if(OK != ENGAPIBluetoothPairRemoteDevice(0,&remote_dev))
            {
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                VWSS_LOG_ERROR(("ENGAPIBluetoothPairRemoteDevice failed..status[0x%x]",status));
            }
        }
     }
     else if (ERR_IS_OK(strcmp_s(HTTP_REQ_DELETE, sizeof(HTTP_REQ_DELETE), (const char*)ctx->request_params->method, &str_operation_ret_status))
         && (!str_operation_ret_status))
     {
        sprintf((char *)buffer, "%02X:%02X:%02X:%02X:%02X:%02X",
            ctx->payload_params.settings_params.remote_dev.address[0],
            ctx->payload_params.settings_params.remote_dev.address[1],
            ctx->payload_params.settings_params.remote_dev.address[2],
            ctx->payload_params.settings_params.remote_dev.address[3],
            ctx->payload_params.settings_params.remote_dev.address[4],
            ctx->payload_params.settings_params.remote_dev.address[5]);

        strcpy_s((char*) &remote_dev.address, BLUETOOTH_ADDR_STR_MAX_LENGTH, (const char *)buffer);
        VWSS_LOG_INFO(("Remove request for device  =%s",remote_dev.address));

        if(OK != ENGAPIBluetoothCancelPairing(0,&remote_dev))/*TODO for bluetooth_adapter_id, as of now we are passing it as zero*/
        {
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            VWSS_LOG_ERROR(("ENGAPIBluetoothCancelPairing failed..status[0x%x]",status));
        }
     }
     VWSS_LOG_FN_EXIT(status);
     return status;
 }

 static SYSTEM_STATUS ManageBluetoothRemoteDevice(SP_REF_DEVICES_CONTEXT *ctx)
 {
     SYSTEM_STATUS status = VWSS_API_STATUS_OK;
     int str_operation_ret_status = EOK;
     UBYTE buffer[VWS_TEMP_STRING_LENGTH_128B] = {0};
     BLUETOOTH_REMOTE_DEVICE remote_dev;
     ULONG scanning_status;

     VWSS_LOG_FN_ENTRY();
     sprintf((char *)buffer, "%02X:%02X:%02X:%02X:%02X:%02X",
          ctx->payload_params.settings_params.remote_dev.address[0],
          ctx->payload_params.settings_params.remote_dev.address[1],
          ctx->payload_params.settings_params.remote_dev.address[2],
          ctx->payload_params.settings_params.remote_dev.address[3],
          ctx->payload_params.settings_params.remote_dev.address[4],
          ctx->payload_params.settings_params.remote_dev.address[5]);
     memset_s(remote_dev.address, BLUETOOTH_ADDR_STR_MAX_LENGTH, '\0', BLUETOOTH_ADDR_STR_MAX_LENGTH);
     strcpy_s((char*) &remote_dev.address, BLUETOOTH_ADDR_STR_MAX_LENGTH,(const char *)buffer);
     VWSS_LOG_INFO(("Remove/disconnect request for device  =%s",remote_dev.address));

     if(OK== ENGAPIBluetoothGetScanningStatus(0,&scanning_status) && scanning_status == SCAN_STARTED)
     {
         if (OK != ENGAPIBluetoothStopScan(0))/*TODO for bluetooth_adapter_id, as of now we are passing it as zero*/
         {
             VWSS_LOG_ERROR(("ENGAPIBluetoothStopScan failed..status[0x%x]",status));
          }
     }

     if (ERR_IS_OK(strcmp_s(HTTP_REQ_DELETE, sizeof(HTTP_REQ_DELETE), (const char*)ctx->request_params->method, &str_operation_ret_status))
         && (!str_operation_ret_status))
     {
        if(ctx->payload_params.settings_params.bt_forget_device == true)
        {
            if(OK != ENGAPIBluetoothRemoveRemoteDevice(0,&remote_dev))/*TODO for bluetooth_adapter_id, as of now we are passing it as zero*/
            {
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                VWSS_LOG_INFO(("ENGAPIBluetoothRemoveRemoteDevice  =%x",status));
            }
        }
        else
        {
            if(OK != ENGAPIBluetoothDisConnectRemoteDevice(0,&remote_dev))/*TODO for bluetooth_adapter_id, as of now we are passing it as zero*/
            {
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                VWSS_LOG_INFO(("ENGAPIBluetoothRemoveRemoteDevice  =%x",status));
            }
        }
     }
     else if (ERR_IS_OK(strcmp_s(HTTP_REQ_PUT, sizeof(HTTP_REQ_PUT), (const char*)ctx->request_params->method, &str_operation_ret_status))
         && (!str_operation_ret_status))
     {
        if(OK != ENGAPIBluetoothConnectRemoteDevice(0,&remote_dev))/*TODO for bluetooth_adapter_id, as of now we are passing it as zero*/
        {
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            VWSS_LOG_INFO(("ENGAPIBluetoothRemoveRemoteDevice  =%x",status));
        }
     }
     VWSS_LOG_FN_EXIT(status);
     return status;
 }

static SYSTEM_STATUS ConfigureBluetoothSettings(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    STORAGE_BT_ADAPTER_DEVICE_SETTINGS bt_adapter_settings = {0};

    VWSS_LOG_FN_ENTRY();

    bt_adapter_settings.auto_connect = ctx->payload_params.settings_params.is_auto_connect_enabled;
    bt_adapter_settings.commit_mask = COMMIT_BT_ADAPTER_AUTO_CONNECT;

    if(OK != ENGAPIStorageSetBTAdapterDeviceSettings(&bt_adapter_settings))
    {
        VWSS_LOG_ERROR(("ENGAPIStorageSetBTAdapterDeviceSettings Failed!!"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }

    // Set it to AppEngine
    ENGAPIBluetoothSetAutoConnect(bt_adapter_settings.auto_connect);

    VWSS_LOG_FN_EXIT(status);
    return status;
}
 #endif /* FEATURE_BLUETOOTH */

static SYSTEM_STATUS GetNetworkArray(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    ULONG front_end_type = 0;
    int nw_index = 0;
    int nw_total_cnt = 0;
    int nw_cnt = 0;

    VWSS_LOG_FN_ENTRY();

    if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartArray for NW failed.."));
    }
    else
    {
        if (OK != ENGAPITransportStreamGetPrimaryFrontEndType (&front_end_type))
        {
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            VWSS_LOG_ERROR(("Get Front Type Failed"));
        }
        else
        {
            nw_total_cnt = VWSS_SP_Ref_Devices_GetNetworkCount(front_end_type);

            for (nw_index = 0; nw_index < nw_total_cnt; nw_index++)
            {
                if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp,
                                                NULL)))
                {
                    VWSS_LOG_ERROR(("VWS_JSON_AddItem for NW loop failed.."));
                    break;
                }
                else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
                {
                    VWSS_LOG_ERROR(("VWS_JSON_StartObject for NW loop failed.."));
                    break;
                }
                else if (!SYSTEM_STATUS_IS_OK(status = FillNetworkDetails(
                        nw_index, front_end_type, json_resp)))
                {
                    VWSS_LOG_ERROR(("FillNetworkDetails failed.."));
                    break;
                }
                else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
                {
                    VWSS_LOG_ERROR(("VWS_JSON_EndObject for NW loop failed.."));
                    break;
                }
                else
                {
                    /* Increment the count to display the count in json response */
                    nw_cnt++;
                }
            }

            if(SYSTEM_STATUS_IS_OK(status))
            {
                if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndArray(json_resp)))
                {
                    VWSS_LOG_ERROR(("VWS_JSON_EndArray for NW failed.."));
                }
                else
                {
                    VWS_Format_Uint32_Property_To_JSON(json_resp,
                    JSON_REF_DEVICE_SETTINGS_COUNT,
                    (uint32_t) nw_cnt);

                    VWS_Format_Uint32_Property_To_JSON(json_resp,
                    JSON_REF_DEVICE_SETTINGS_TOTAL_COUNT,
                    (uint32_t) nw_total_cnt);
                }
            }
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS FillNetworkDetails(UBYTE nw_index,
    ULONG front_end_type, VWS_JSON_Context_t *json_resp)
{
    NETWORK_CONFIG net_config = {{{0}}};
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    status = VWSS_SP_Ref_Devices_GetNetworkDetails(nw_index,
             front_end_type, (void *)&net_config);

    if (SYSTEM_STATUS_IS_OK(status))
    {
        VWS_Format_Uint32_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_NETWORK_ID,
            (int32_t) net_config.network_id);

        VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_NETWORK_NAME,
            (const char*) net_config.network_name);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_SP_Ref_Devices_GetNetworkDetails(UBYTE nw_index,
                                    ULONG front_end_type,
                                    void *network_config)
{
    CLIENT_NETWORK_INFO nw_data = {{0}};
    NETWORK_CONFIG *net_config = NULL;
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    if (!network_config)
    {
        VWSS_LOG_ERROR(("Bad Parameter : NULL"));
        goto Exit;
    }

    net_config = (NETWORK_CONFIG *)network_config;
    /*TO-DO Need to get the default network info for different
    delivery type from cfg other than satellite*/
    switch (front_end_type)
    {
        case SATELLITE_FRONTEND:
            if (OK == CLIENT_GetClientNetworkInfoByIndex(nw_index,
                                &nw_data))
            {
                net_config->network_id = nw_data.network_id;
                net_config->num_network_ts = nw_data.num_transponder;
                net_config->transport_stream.ts_delivery_descriptor = nw_data.tuning_data;

                status = (ERR_IS_NOTOK(strcpy_s((char *)net_config->network_name,
                EPGE_NV_MAX_SATELLITE_NAME, (const char *)nw_data.network_name)))?
                VWSS_API_STATUS_ERROR : VWSS_API_STATUS_OK;
            }
            break;

        case CABLE_FRONTEND:
            net_config->network_id = VWSS_SP_REF_DEVICES_CABLE_DEFAULT_NW_ID;
            status = (ERR_IS_NOTOK(strcpy_s((char *)net_config->network_name,
            EPGE_NV_MAX_SATELLITE_NAME, VWSS_SP_REF_DEVICES_CABLE_DEFAULT_NW_NAME)))?
            VWSS_API_STATUS_ERROR : VWSS_API_STATUS_OK;
            break;

        case IP_FRONTEND:
            net_config->network_id = VWSS_SP_REF_DEVICES_IP_DEFAULT_NW_ID;
            status = (ERR_IS_NOTOK(strcpy_s((char *)net_config->network_name,
            EPGE_NV_MAX_SATELLITE_NAME, VWSS_SP_REF_DEVICES_IP_DEFAULT_NW_NAME)))?
            VWSS_API_STATUS_ERROR : VWSS_API_STATUS_OK;
            break;

        case TERRESTRIAL_FRONTEND:
            net_config->network_id = VWSS_SP_REF_DEVICES_TERRESTRIAL_NW_ID;
            status = (ERR_IS_NOTOK(strcpy_s((char *)net_config->network_name,
            EPGE_NV_MAX_SATELLITE_NAME, VWSS_SP_REF_DEVICES_TERRESTRIAL_NW_NAME)))?
            VWSS_API_STATUS_ERROR : VWSS_API_STATUS_OK;
            break;

        case NWF_FRONTEND:
            net_config->network_id = VWSS_SP_REF_DEVICES_NWF_DEFAULT_NW_ID;
            status = (ERR_IS_NOTOK(strcpy_s((char *)net_config->network_name,
            EPGE_NV_MAX_SATELLITE_NAME, VWSS_SP_REF_DEVICES_NWF_DEFAULT_NW_NAME)))?
            VWSS_API_STATUS_ERROR : VWSS_API_STATUS_OK;
            break;

        default:
            VWSS_LOG_ERROR(("Invalid front end type"));
            break;
    }

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}
/*TO-DO Need to get the default network info for different
delivery type from cfg other than satellite*/
int VWSS_SP_Ref_Devices_GetNetworkCount(ULONG front_end_type)
{
    int nw_cnt = 0;

    VWSS_LOG_FN_ENTRY();

    switch (front_end_type)
    {
        case SATELLITE_FRONTEND:
            nw_cnt = ENGAPITransportStreamGetClientNetworkConfigListSize();
            break;

        case CABLE_FRONTEND:
            nw_cnt = VWSS_SP_REF_DEVICES_CABLE_DEFAULT_NW_COUNT;
            break;

        case IP_FRONTEND:
            nw_cnt = VWSS_SP_REF_DEVICES_IP_DEFAULT_NW_COUNT;
            break;

        case TERRESTRIAL_FRONTEND:
            nw_cnt = VWSS_SP_REF_DEVICES_TERRESTRIAL_NW_COUNT;
            break;

        case NWF_FRONTEND:
            nw_cnt = VWSS_SP_REF_DEVICES_NWF_DEFAULT_NW_COUNT;
            break;

        default:
            VWSS_LOG_ERROR(("Invalid front end type"));
    }

    VWSS_LOG_FN_EXIT(nw_cnt);
    return nw_cnt;
}

#ifdef FEATURE_DYNAMIC_RETURNPATH
static SYSTEM_STATUS GetNetworkPreferenceAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    PERSISTENT_RETURNPATH_CONFIG retpath_config= {};
    UBYTE net_pref_str[VWS_TEMP_STRING_LENGTH_16B] = {'\0'};
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if (OK != ENGAPIStorageGetReturnPathConfiguration(&retpath_config))
    {
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        VWSS_LOG_ERROR(("ENGAPIStorageGetReturnPathConfiguration failed..status[0x%x]",status));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = MapNetworkPreference((NW_DEV_TYPE)retpath_config.device_type, net_pref_str)))
    {
        VWSS_LOG_ERROR(("MapNetworkPreference Failed for network preference "));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
            REF_DEVICES_SETTINGS_NETWORK_PREFERENCE, (const char*)net_pref_str)))
    {
        VWSS_LOG_ERROR(("VWS_Format_Int32_Property_To_JSON Failed for network preference "));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapNetworkPreference(NW_DEV_TYPE device_type, UBYTE *device_type_str)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    const char *dev_type_str = NULL;

    VWSS_LOG_FN_ENTRY();

    switch(device_type)
    {
        case ETHERNET_DEV:
            dev_type_str = REF_DEVICES_SETTINGS_ETHERNET;
            break;
        case WIFI_DEV:
            dev_type_str = REF_DEVICES_SETTINGS_WIFI;
            break;
        case INVALID_DEV:
        default:
            VWSS_LOG_ERROR(("Invalid network preference value"));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
    }

    if(dev_type_str)
    {
        if (ERR_IS_OK(strcpy_s((char *)device_type_str, VWS_TEMP_STRING_LENGTH_16B, dev_type_str)))
            status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}
#endif /* FEATURE_DYNAMIC_RETURNPATH */

#ifdef FEATURE_HMC_NWMGR_SUPPORTED
SYSTEM_STATUS VWSS_Ref_Devices_ProcessNetworkPreferencePutRequest(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    VWSS_LOG_FN_ENTRY();
    if (!ctx)
    {
        VWSS_LOG_ERROR(("Invalid Parameter"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }
    else
    {
       if(OK != ENGAPIStorageSetReturnPathConfiguration(&ctx->payload_params.settings_params.return_path))
        {
          status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
          VWSS_LOG_ERROR(("ENGAPIStorageSetReturnPathConfiguration failed..status[0x%x]",status));
        }
    }

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}
#endif /* FEATURE_HMC_NWMGR_SUPPORTED */

static SYSTEM_STATUS GetEthernetConnectionInfoAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
#ifndef FEATURE_HMC_NWMGR_SUPPORTED
    COMM_LINK_STATE link_state = COMM_LINK_ERROR;
#else
    HMC_NWMGR_IFACE_OPERATIONAL_STATUS link_state = HMC_NW_MGR_IFACE_UNKNOWN;
#endif
    UBYTE connection_state[VWS_TEMP_STRING_LENGTH_16B] = {'\0'};
    DIAGNOSTIC_PARAMETER ip_diag_info = {{0}};
    UBYTE mac_address[MAX_IP_ADDR_LEN]= {'\0'};

    VWSS_LOG_FN_ENTRY();

#ifdef FEATURE_HMC_NWMGR_SUPPORTED
    strcpy_s((char*)ip_diag_info.network_iface_name,MAX_IFACE_NAME_LENGTH,DEFAULT_ETHERNET_INTERFACE);
#endif

#ifndef FEATURE_HMC_NWMGR_SUPPORTED
    if (OK != APIOfsGetCommLinkState(IP_IF_ETHERNET,0,&link_state))
    {
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        VWSS_LOG_ERROR(("APIOfsGetCommLinkState failed.."));
    }
#else
    if (OK != ENGAPIHmcNwmgrGetIfaceCarrierStatus(ETHERNET_DEV,&link_state))
    {
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        VWSS_LOG_ERROR(("ENGAPIHmcNwmgrGetIfaceCarrierStatus failed.."));
    }
#endif
#ifndef FEATURE_HMC_NWMGR_SUPPORTED
    else if (OK != ENGAPIIPGetIPDiagnostics(STB_MAC_ADDRESS,&ip_diag_info, INVALID_DEV))
#else
    else if (OK != ENGAPIIPGetIPDiagnostics(STB_INTERFACE_MAC_ADDRESS,&ip_diag_info, INVALID_DEV))
#endif
    {
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        VWSS_LOG_ERROR(("ENGAPIIPGetIPDiagnostics failed.."));
    }
    else if ((link_state != COMM_LINK_ERROR) && (SYSTEM_STATUS_IS_OK(status)))
    {
        sprintf((char *)mac_address,"%02x:%02x:%02x:%02x:%02x:%02x",ip_diag_info.mac_address[0],ip_diag_info.mac_address[1],
                ip_diag_info.mac_address[2],ip_diag_info.mac_address[3],ip_diag_info.mac_address[4],
                ip_diag_info.mac_address[5]);

        if (!SYSTEM_STATUS_IS_OK(status = MapEthernetConnectionStatus(link_state, connection_state)))
        {
            VWSS_LOG_ERROR(("MapEthernetConnectionStatus Failed for Ethernet connection status "));
        }

        VWSS_LOG_INFO(("GetEthernetConnectionInfoAndFrameJson: link_state %d, mac_address %s",
            link_state, mac_address));

        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_NETWORK_CONNECTION_STATE, (const char *)connection_state)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed for Ethernet Conn status "));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_NETWORK_MAC_ADDRESS, (const char *)mac_address)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed for Ethernet Conn status "));
        }
        else
        {
            VWSS_LOG_ERROR(("GetEthernetConnectionInfoAndFrameJson is succesful!!"));
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapEthernetConnectionStatus(COMM_LINK_STATE link_state, UBYTE *connection_state_str)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    const char *conn_state_str = NULL;

    VWSS_LOG_FN_ENTRY();

    switch (link_state)
    {
    case COMM_LINK_CONNECTED:
         conn_state_str = JSON_REF_DEVICE_NETWORK_CONNECTED;
         break;

    case COMM_LINK_NOT_CONNECTED:
         conn_state_str = JSON_REF_DEVICE_NETWORK_DISCONNECTED;
         break;

    default:
         VWSS_LOG_ERROR(("VWSS_API_STATUS_INTERNAL_SERVER_ERROR"));
         status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
         break;
    }

    if (conn_state_str)
    {
        if (ERR_IS_OK(strcpy_s((char *)connection_state_str, VWS_TEMP_STRING_LENGTH_16B, conn_state_str)))
            status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetEntryPointsInfoAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx,
    UBYTE query_type)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    ULONG front_end_type = 0;

    VWSS_LOG_FN_ENTRY();

    if (OK != ENGAPITransportStreamGetPrimaryFrontEndType(&front_end_type))
    {
        VWSS_LOG_ERROR(("Get primary front end type failed"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(status = FillEntryPointInfo(
                                            ctx,
                                            front_end_type, query_type)))
    {
        VWSS_LOG_ERROR(("FillEntryPointInfo Failed"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS FillEntryPointInfo(SP_REF_DEVICES_CONTEXT *ctx,
                                        ULONG front_end_type, UBYTE query_type)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    switch (front_end_type)
    {
        case SATELLITE_FRONTEND:
            status = GetSatEntryPointInfoAndFrameJson(ctx, front_end_type, query_type);
            break;
        case IP_FRONTEND:
             status = GetIpEntryPointInfoAndFrameJson(ctx, front_end_type );
             break;
        case CABLE_FRONTEND:
        case TERRESTRIAL_FRONTEND:
        case NWF_FRONTEND:
        default:
            /* TODO: Need to add seperate APIs for each front end type */
            VWSS_LOG_INFO(("Invalid Front End Type : %lu", front_end_type));
            break;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS FillHostNameInfo(SP_REF_DEVICES_CONTEXT *ctx,TRANSPORT_STREAM  transport_stream)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp, JSON_REF_DEVICE_HOST_NAME_STR)))
        {
           VWSS_LOG_ERROR(("VWS_JSON_AddItem for hostName  failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
        {
           VWSS_LOG_ERROR(("VWS_JSON_StartObject for hostName  failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&ctx->json_resp,
            JSON_REF_DEVICE_HOST_NAME_STR, transport_stream.ts_delivery_descriptor.network.ip.address.host_name)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for ts type failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
        {
           VWSS_LOG_ERROR(("VWS_JSON_StartObject for transportStream failed.."));
        }

   VWSS_LOG_FN_EXIT(status);
   return status;

}

static SYSTEM_STATUS FillIPAddressInfo(SP_REF_DEVICES_CONTEXT *ctx,TRANSPORT_STREAM  transport_stream)
{

    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE ip_address[MAX_IP_ADDR_LEN] = {'\0'};
    UBYTE temp_ip_address[MAX_IP_ADDR_LEN] = {'\0'};
    UBYTE ip_type_info[MAX_STRING_LENG] = {0};
    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = MapIPType(
        transport_stream.ts_delivery_descriptor.network.ip.address_type , &ip_type_info)))
    {
        VWSS_LOG_ERROR(("Invalid addresstype type"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp, JSON_REF_DEVICE_ITEM_IP_ADDRESSES)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for transportStream failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject for transportStream failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&ctx->json_resp,
    JSON_REF_DEVICE_IP_TYPE,ip_type_info)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON."));
    }

    if ((uint32_t)transport_stream.ts_delivery_descriptor.network.ip.address.ip_address.type== IPV4_ADDRESS_TYPE)
    {
        ConvertIPv4AddrToByteArray(transport_stream.ts_delivery_descriptor.network.ip.address.ip_address.address.IPv4_Address,
            temp_ip_address);
        sprintf((char *)ip_address, "%d.%d.%d.%d", temp_ip_address[0], temp_ip_address[1],
                                            temp_ip_address[2], temp_ip_address[3]);
        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&ctx->json_resp,
                         JSON_REF_DEVICE_IP_ADDRESS,ip_address)))
         {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON."));
         }
    }
    else if ((uint32_t)transport_stream.ts_delivery_descriptor.network.ip.address.ip_address.type == IPV6_ADDRESS_TYPE )
    {
        ConvertIPv6AddrToByteArray(transport_stream.ts_delivery_descriptor.network.ip.address.ip_address.address.IPv6_Address[0],
        ip_address);
        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&ctx->json_resp,
                                                JSON_REF_DEVICE_IP_ADDRESS,ip_address)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON."));
        }
     }
    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
    {
       VWSS_LOG_ERROR(("VWS_JSON_StartObject for transportStream failed.."));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapAddressType(UBYTE type,  UBYTE *address_type)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    VWSS_LOG_FN_ENTRY();

        switch (type)
          {
              case ADDRESS_TYPE_IP_ADDRESS:
                   if (ERR_IS_OK(strncpy_s((char *)address_type, MAX_STRING_LENG,JSON_REF_DEVICE_IP_ADDRESS_TYPE_STR, strlen(JSON_REF_DEVICE_IP_ADDRESS_TYPE_STR))));
                  break;

              case ADDRESS_TYPE_DOMAIN_NAME:
                   if (ERR_IS_OK(strncpy_s((char *)address_type, MAX_STRING_LENG,JSON_REF_DEVICE_HOST_NAME_STR, strlen(JSON_REF_DEVICE_HOST_NAME_STR))));
                  break;

              default:
                  VWSS_LOG_ERROR(("Invalid address type"));
                  status = VWSS_API_STATUS_INVALID_PARAMETER;
                  break;
          }

        VWSS_LOG_FN_EXIT(status);
        return status;
}

static SYSTEM_STATUS MapIPType(UBYTE type,  UBYTE *ip_type)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    VWSS_LOG_FN_ENTRY();

        switch (type)
          {
              case IPV4_ADDRESS_TYPE:
                   if (ERR_IS_OK(strncpy_s((char *)ip_type, MAX_STRING_LENG, JSON_REF_IPV4_STRING, strlen(JSON_REF_IPV4_STRING))));
                  break;

              case IPV6_ADDRESS_TYPE:
                  if (ERR_IS_OK(strncpy_s((char *)ip_type, MAX_STRING_LENG, JSON_REF_IPV6_STRING, strlen(JSON_REF_IPV6_STRING))));
                  break;

              default:
                  VWSS_LOG_ERROR(("Invalid ipaddress "));
                  status = VWSS_API_STATUS_INVALID_PARAMETER;
                  break;
          }
        VWSS_LOG_FN_EXIT(status);
        return status;
}

static SYSTEM_STATUS GetIpEntryPointInfoAndFrameJson(
                                SP_REF_DEVICES_CONTEXT *ctx,
                                ULONG front_end_type )
    {
        TRANSPORT_STREAM transport_stream = {{0}};
        SYSTEM_STATUS status = VWSS_API_STATUS_OK;
        UBYTE transport_stream_type[VWS_TEMP_STRING_LENGTH_32B];
        USHORT ep_index = 0; /* currently suporting only default value at index 0 */
        UBYTE address_type_info[MAX_STRING_LENG] = {0};
        UBYTE ip_type_info[MAX_STRING_LENG] = {0};
        VWSS_LOG_FN_ENTRY();

        if (OK != ENGAPIStorageGetTransportStream(ep_index,
                  &transport_stream, front_end_type))        {
            VWSS_LOG_ERROR(("Get TS from Index failed"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        else if (!SYSTEM_STATUS_IS_OK(status = MapAddressType(
                 transport_stream.ts_delivery_descriptor.network.ip.address_type, &address_type_info)))
        {
            VWSS_LOG_ERROR(("Invalid addresstype type"));
        }
        else if(!SYSTEM_STATUS_IS_OK(status = FindTransportStreamType(
            &(transport_stream.ts_delivery_descriptor), &transport_stream_type)))
        {
            VWSS_LOG_ERROR(("Invalid TS type"));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&ctx->json_resp,
                JSON_REF_DEVICE_TS_TYPE, (const char*)transport_stream_type)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for ts type failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp, JSON_REF_DEVICE_IP_DELIVERY_PARAM_STR)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem for transportStream failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject for transportStream failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(&ctx->json_resp,
                JSON_REF_DEVICE_PORT_STR,(uint32_t)transport_stream.ts_delivery_descriptor.network.ip.port)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for port number failed"));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(&ctx->json_resp,
            JSON_REF_DEVICE_STREAM_TYPE_STR, (uint32_t)transport_stream.ts_delivery_descriptor.network.ip.stream_type)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for address_type failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&ctx->json_resp,
            JSON_REF_DEVICE_ADDRESS_TYPE_STR,address_type_info)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON."));
            status = VWSS_API_STATUS_ERROR;
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject for transportStream failed.."));
        }
        if ((uint32_t)transport_stream.ts_delivery_descriptor.network.ip.address_type == ADDRESS_TYPE_DOMAIN_NAME)
        {
            if (!SYSTEM_STATUS_IS_OK(status = FillHostNameInfo(    ctx,transport_stream)))
            {
                VWSS_LOG_ERROR(("Invalid addresstype type"));
            }
        }
        else if((uint32_t)transport_stream.ts_delivery_descriptor.network.ip.address_type == ADDRESS_TYPE_IP_ADDRESS)
        {
            if (!SYSTEM_STATUS_IS_OK(status = FillIPAddressInfo(ctx,transport_stream)))
            {
                VWSS_LOG_ERROR(("Invalid addresstype type"));
            }
        }

        VWSS_LOG_FN_EXIT(status);
        return status;
     }

static SYSTEM_STATUS GetSatEntryPointInfoAndFrameJson(
                                SP_REF_DEVICES_CONTEXT *ctx,
                                ULONG front_end_type, UBYTE query_type)
{
    TRANSPORT_STREAM transport_stream = {{0}};
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    USHORT num_transport_stream = 0;
    USHORT ep_index = 0;
    USHORT ep_count = 0;
    USHORT current_ep_idx = 0;
    USHORT num_ts_to_evaluate = 0;
    TRANSPORT_STREAM_FILTER ts_filter_params = {0};

    VWSS_LOG_FN_ENTRY();

    if (query_type == VWSS_QUERY_ALL_ENTRY_POINTS_INFO)
    {
        if(ctx->query_params.entry_points_params.retrieval_source == REF_DEVICES_ENTRYPOINTS_SOURCE_STORAGE)
        {
            if (OK != ENGAPIStorageGetTotalTransportStream(&num_transport_stream))
            {
                VWSS_LOG_ERROR(("Get Total transportstream failed"));
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            }
        }
        else if(ctx->query_params.entry_points_params.retrieval_source == REF_DEVICES_ENTRYPOINTS_SOURCE_NIT)
        {
            ts_filter_params.frontend_type = front_end_type;
            ts_filter_params.frontend_data.sat_data.retrieval_source = RETRIEVAL_SOURCE_NIT;

            if(OK != ENGAPITransportStreamGetFilteredTransportStreamListSize(&ts_filter_params, &num_transport_stream))
            {
                VWSS_LOG_ERROR(("Get Total transportstream failed"));
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            }
        }
        else
        {
            VWSS_LOG_ERROR(("Unknown source"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }

        if(status == VWSS_API_STATUS_OK)
        {
            if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp,
                                                REF_DEVICES_SETTINGS_ENTRY_POINTS)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_AddItem for Entry Points failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(&ctx->json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_StartArray for Entry Points failed.."));
            }
        }
    }
    else if (query_type == VWSS_QUERY_CURRENT_ENTRY_POINT_INFO)
    {
        if (OK != ENGAPIStorageGetStartupEntryPointIndex(&current_ep_idx,
                front_end_type))
        {
            VWSS_LOG_ERROR(("ENGAPIStorageGetStartupEntryPointIndex failed"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp,
                                         JSON_REF_DEVICE_STATUS_ENTRY_POINT_INFO)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem for Entry Point failed.."));
        }
        else
        {
            /* Since only current entry point info is requested, num_transport_stream shall be 1 */
            num_ts_to_evaluate = num_transport_stream = 1;
            ep_index = current_ep_idx;
            VWSS_LOG_INFO(("current entrypoint idx:%d ",current_ep_idx));
        }
    }

    if ((SYSTEM_STATUS_IS_OK(status)) && (num_transport_stream > 0))
    {
       num_ts_to_evaluate = num_transport_stream;
       VWSS_LOG_INFO(("No of transport streams %d",num_transport_stream));
        do
        {
            if(ctx->query_params.entry_points_params.retrieval_source == REF_DEVICES_ENTRYPOINTS_SOURCE_STORAGE)
            {
                if (OK != ENGAPIStorageGetTransportStream(ep_index,
                    &transport_stream, front_end_type))
                {
                    VWSS_LOG_ERROR(("ENGAPIStorageGetTransportStream Failed"));
                    status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                    break;
                }
            }
            else if(ctx->query_params.entry_points_params.retrieval_source == REF_DEVICES_ENTRYPOINTS_SOURCE_NIT)
            {
                if (OK != ENGAPITransportStreamGetFilteredTransportStream(ep_index,
                    &ts_filter_params, &transport_stream))
                {
                    VWSS_LOG_ERROR(("ENGAPITransportStreamGetFilteredTransportStream Failed"));
                    status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                    break;
                }
            }
            else
            {
                VWSS_LOG_ERROR(("Invalid source"));
                status = VWSS_API_STATUS_INVALID_PARAMETER;
                break;
            }

            if (!SYSTEM_STATUS_IS_OK(status = FillSatEntryPointDetails(
                        ctx, ep_index, front_end_type, &transport_stream, query_type)))
            {
                VWSS_LOG_ERROR(("FillSatEntryPointDetails Failed"));
                break;
            }
            else
            {
                /* Increment the count to dispaly the count in json response */
                ep_count++;
                ep_index++;
                num_ts_to_evaluate--;
            }
        }while(num_ts_to_evaluate != 0);

        if ((SYSTEM_STATUS_IS_OK(status)) && (query_type == VWSS_QUERY_ALL_ENTRY_POINTS_INFO))
        {
            if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndArray(&ctx->json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_EndArray for Entry Points failed.."));
            }
            else
            {
                VWS_Format_Uint32_Property_To_JSON(&ctx->json_resp,
                    JSON_REF_DEVICE_SETTINGS_COUNT,(uint32_t) ep_count);

                VWS_Format_Uint32_Property_To_JSON(&ctx->json_resp,
                    JSON_REF_DEVICE_SETTINGS_TOTAL_COUNT,(uint32_t) num_transport_stream);
            }
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS SatelliteBroadcastNetworkDeliveryInfoFrameJson(VWS_JSON_Context_t *json_resp,
                                            SATELLITE_DELIVERY *satellite_delivery_descriptor)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    uint32_t entry_point_id = 0;
    UBYTE modulation_type[MODULATION_TYPE_STRING_SIZE] = {0};
    UBYTE modulation_system[MODULATION_SYSTEM_STRING_SIZE] = {0};
    UBYTE west_east_flag[WEST_EAST_STRING_MAX_LEN] = {0};
    UBYTE polarisation[POLARISATION_TYPE_STRING_MAX_LEN] = {0};
    UBYTE fec_inner[FEC_INNER_RATE_STRING_MAX_LEN] = {0};
    UBYTE roll_off_factor[ROLLOFF_FACTOR_STRING_SIZE] = {0};
    UBYTE transport_stream_type[VWS_TEMP_STRING_LENGTH_32B] = {0};

    VWSS_LOG_FN_ENTRY();
    do
    {
        if (!(SYSTEM_STATUS_IS_OK(status = MapModulationType(
            satellite_delivery_descriptor->modulation,(UBYTE *)modulation_type))))
        {
            VWSS_LOG_ERROR(("Invalid mod type"));
            break;
        }
        else if (!(SYSTEM_STATUS_IS_OK(status = MapModulationSystem(
                satellite_delivery_descriptor->modulation,(UBYTE *)modulation_system))))
        {
            VWSS_LOG_ERROR(("Invalid mod system"));
            break;
        }
        else if (!SYSTEM_STATUS_IS_OK(status = MapLnbWestEastFlag(
                (SATELLITE_WEST_EAST_FLAG)satellite_delivery_descriptor->west_east_flag,(UBYTE *)west_east_flag)))
        {
            VWSS_LOG_ERROR(("Invalid west east flag"));
            break;
        }
        else if (!SYSTEM_STATUS_IS_OK(status = MapPolarisation(
                (POLARISATION) satellite_delivery_descriptor->polarisation,(UBYTE *)polarisation)))
        {
            VWSS_LOG_ERROR(("Invalid polarisation type"));
            break;
        }
        else if (!(SYSTEM_STATUS_IS_OK(status = MapRollOffFactor(
                satellite_delivery_descriptor->modulation,(UBYTE *)roll_off_factor))))
        {
            VWSS_LOG_ERROR(("Invalid roll off factor"));
            break;
        }
        else if (!(SYSTEM_STATUS_IS_OK(status = MapFecInnerRate(
                (FEC_RATES)satellite_delivery_descriptor->FEC_inner,(UBYTE *)fec_inner))))
        {
            VWSS_LOG_ERROR(("Invalid FEC inner rate"));
            break;
        }
        else
        {
            if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, JSON_REF_DEVICE_BROADCAST_NETWORK_EDITABLE_TS)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_AddItem for SATELLITE_DELIVERY failed.."));
                break;
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_StartObject for SATELLITE_DELIVERY failed.."));
                break;
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                    JSON_REF_DEVICE_MOD_TYPE, (const char *)modulation_type)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for modulation_type failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                    JSON_REF_DEVICE_MOD_SYSTEM, (const char *)modulation_system)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for modulation_system failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                    JSON_REF_DEVICE_FREQ, (uint32_t)satellite_delivery_descriptor->frequency)))
            {
                VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for frequency failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                    JSON_REF_DEVICE_SYMBOL_RATE, (uint32_t)satellite_delivery_descriptor->symbol_rate)))
            {
                VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for symbol_rate failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                    JSON_REF_DEVICE_POLARISATION, (const char *)polarisation)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for polarisation failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                    JSON_REF_DEVICE_WEST_EAST_FLAG, (const char *)west_east_flag)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for west_east_flag failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                    JSON_REF_DEVICE_ORBITAL_POS, (uint32_t)satellite_delivery_descriptor->orbital_position)))
            {
                VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for orbital_position failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                    JSON_REF_DEVICE_ROLL_OF_FACTOR, (const char *)roll_off_factor)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for roll_off_factor failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                    JSON_REF_DEVICE_FEC_INNER_RATE, (const char *)fec_inner)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for fec_inner failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_EndObject for SATELLITE_DELIVERY failed.."));
                break;
            }
            else
            {
                status = VWSS_API_STATUS_OK;
                VWSS_LOG_INFO(("SATELLITE_DELIVERY update is successful "));
            }
        }
    }while(0);

    VWSS_LOG_FN_EXIT(status);
    return status;
}


static SYSTEM_STATUS FillSatEntryPointDetails(SP_REF_DEVICES_CONTEXT *ctx,
                                            USHORT ep_index,
                                            ULONG front_end_type,
                                            TRANSPORT_STREAM *transport_stream,
                                            UBYTE query_type)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    uint32_t entry_point_id = 0;
    ENTRY_POINT_INFO entry_point_info = {};

    VWSS_LOG_FN_ENTRY();

    if(EOK != memset_s((void *)&entry_point_info, sizeof(entry_point_info), 0, sizeof(entry_point_info)))
    {
        VWSS_LOG_ERROR(("FillSatEntryPointDetails memset_s failed "));
    }
    else if (EOK != memcpy_s((void *)&entry_point_info.delivery, sizeof(DELIVERY_DESC),
        (const void *)&(transport_stream->ts_delivery_descriptor), sizeof(DELIVERY_DESC)))
    {
        VWSS_LOG_ERROR(("FillSatEntryPointDetails memcpy_s failed "));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = MapEntryPointInfo(&entry_point_info)))
    {
        VWSS_LOG_ERROR(("FillSatEntryPointDetails MapEntryPointInfo failed "));
    }
    else
    {
        if ((query_type == VWSS_QUERY_ALL_ENTRY_POINTS_INFO) &&
              (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp, NULL))))
        {
            VWSS_LOG_ERROR(("Adding empty item failed"));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject for transportStream failed.."));
        }
        else
        {
            entry_point_id = GET_ENTRY_POINT_ID(
                ctx->payload_params.settings_params.network_id, (ep_index + 1));

            if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(&ctx->json_resp,
                JSON_REF_DEVICE_ENTRY_POINT_ID, (uint32_t) entry_point_id)))
            {
                VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for entry_point_id failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&ctx->json_resp,
                JSON_REF_DEVICE_TS_TYPE, (const char*)entry_point_info.transport_stream_type)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for ts type failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&ctx->json_resp,
                JSON_REF_DEVICE_ENTRY_POINT_NAME, (const char *)transport_stream->ts_name)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for point_name failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = GetEntryPointFlagsAndFrameJson(
                           &ctx->json_resp, ep_index, front_end_type)))
            {
                VWSS_LOG_ERROR(("Get Sattelite Entry Point Flags failed"));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = FrameTransportDeliveryInfoJson
                (&entry_point_info, &ctx->json_resp)))
            {
                VWSS_LOG_ERROR(("FrameTransportDeliveryInfoJson failed"));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_StartObject for transportStream failed.."));
            }
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapModulationType(UBYTE modulation,
                                    UBYTE *modulation_type)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    const char *mod_type_str = NULL;

    VWSS_LOG_FN_ENTRY();

    switch (GET_MODULATION_TYPE(modulation))
    {
        case MOD_TYPE_AUTO:
            mod_type_str = VWSS_SP_REF_DEVICES_NW_MODULATION_TYPE_AUTO;
            break;

        case MOD_TYPE_QPSK:
            mod_type_str = VWSS_SP_REF_DEVICES_NW_MODULATION_TYPE_QPSK;
            break;

        case MOD_TYPE_8PSK:
            mod_type_str = VWSS_SP_REF_DEVICES_NW_MODULATION_TYPE_8PSK;
            break;

        case MOD_TYPE_16QAM:
            mod_type_str = VWSS_SP_REF_DEVICES_NW_MODULATION_TYPE_16QAM;
            break;

        default:
            VWSS_LOG_ERROR(("Invalid modulation type value"));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
    }

    if(mod_type_str)
    {
        if (ERR_IS_OK(strcpy_s((char *)modulation_type,
            MODULATION_TYPE_STRING_SIZE,
            mod_type_str)))
            status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapModulationSystem(UBYTE modulation,
                                        UBYTE *modulation_system)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    const char *mod_system_str = NULL;

    VWSS_LOG_FN_ENTRY();

    switch (GET_MODULATION_SYSTEM(modulation))
    {
        case DVB_SYSTEM_DVB_S:
            mod_system_str = VWSS_SP_REF_DEVICES_NW_MODULATION_SYSTEM_DVBS;
            break;

        case DVB_SYSTEM_DVB_S2:
            mod_system_str = VWSS_SP_REF_DEVICES_NW_MODULATION_SYSTEM_DVBS2;
            break;

        default:
            VWSS_LOG_ERROR(("Invalid modulation system value"));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
    }

    if(mod_system_str)
    {
        if (ERR_IS_OK(strcpy_s((char *)modulation_system,
            MODULATION_SYSTEM_STRING_SIZE,
            mod_system_str)))
            status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapPolarisation( UBYTE polarisation_type,
                                    UBYTE* polarisation)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    const char* temp_string = NULL;

    VWSS_LOG_FN_ENTRY();

    switch (polarisation_type)
    {
        case DVB_POLARISATION_H:
            temp_string = POLARISATION_HORIZONTAL_STR;
            break;

        case DVB_POLARISATION_V:
            temp_string = POLARISATION_VERTICAL_STR;
            break;

        case DVB_POLARISATION_CL:
            temp_string = POLARISATION_LHCP_STR;
            break;

        case DVB_POLARISATION_CR:
            temp_string = POLARISATION_RHCP_STR;
            break;

        default:
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            VWSS_LOG_ERROR(("orbital polarisation %d", polarisation_type));
            break;
    }

    if (temp_string)
    {
        status = (ERR_IS_NOTOK(strcpy_s((char *)polarisation,
                 POLARISATION_TYPE_STRING_MAX_LEN, temp_string)))?
                 VWSS_API_STATUS_INTERNAL_SERVER_ERROR : VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapFecInnerRate( UBYTE fec_inner_rate,
                                    UBYTE* fec)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    const char* temp_string = NULL;

    VWSS_LOG_FN_ENTRY();

    switch (fec_inner_rate)
    {
        case DVB_FEC_INNER_1_2:
            temp_string = FEC_1_2_STR;
            break;

        case DVB_FEC_INNER_2_3:
            temp_string = FEC_2_3_STR;
            break;

        case DVB_FEC_INNER_3_4:
            temp_string = FEC_3_4_STR;
            break;

        case DVB_FEC_INNER_5_6:
            temp_string = FEC_5_6_STR;
            break;

        case DVB_FEC_INNER_7_8:
            temp_string = FEC_7_8_STR;
            break;

        case DVB_FEC_INNER_1_3:
            temp_string = FEC_1_3_STR;
            break;

        case DVB_FEC_INNER_1_4:
            temp_string = FEC_1_4_STR;
            break;

        case DVB_FEC_INNER_2_4:
            temp_string = FEC_2_4_STR;
            break;

        case DVB_FEC_INNER_2_5:
            temp_string = FEC_2_5_STR;
            break;

        case DVB_FEC_INNER_3_5:
            temp_string = FEC_3_5_STR;
            break;

        case DVB_FEC_INNER_4_5:
            temp_string = FEC_4_5_STR;
            break;

        case DVB_FEC_INNER_8_9:
            temp_string = FEC_8_9_STR;
            break;

        case DVB_FEC_INNER_9_10:
            temp_string = FEC_9_10_STR;
            break;

        case DVB_FEC_INNER_NONE:
            temp_string = FEC_NONE_STR;
            break;

        case DVB_FEC_INNER_AUTO:
            temp_string = FEC_AUTO_STR;
            break;

        case DVB_FEC_INNER_UNDEFINED:
            temp_string = FEC_AUTO_STR;
            break;

        default:
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            VWSS_LOG_ERROR(("FEC Inner Rate %d", fec_inner_rate));
            break;
    }

    if (temp_string)
    {
        status = (ERR_IS_NOTOK(strcpy_s((char *)fec,
                 FEC_INNER_RATE_STRING_MAX_LEN, temp_string)))?
                 VWSS_API_STATUS_INTERNAL_SERVER_ERROR : VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapRollOffFactor(UBYTE modulation,
                                UBYTE *roll_off_factor)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    const char *rof_string = NULL;

    VWSS_LOG_FN_ENTRY();

    switch (GET_ROLL_OFF_FACTOR(modulation))
    {
        case DVB_ROLL_OFF_0_35:
            rof_string = VWSS_SP_REF_DEVICES_NW_ROLLOFF_FACTOR_35;
            break;

        case DVB_ROLL_OFF_0_25:
            rof_string = VWSS_SP_REF_DEVICES_NW_ROLLOFF_FACTOR_25;
            break;

        case DVB_ROLL_OFF_0_20:
            rof_string = VWSS_SP_REF_DEVICES_NW_ROLLOFF_FACTOR_20;
            break;

        default:
            rof_string = VWSS_SP_REF_DEVICES_NW_ROLLOFF_FACTOR_AUTO;
            break;
    }

    if(rof_string)
    {
        if (ERR_IS_OK(strcpy_s((char *)roll_off_factor,
            ROLLOFF_FACTOR_STRING_SIZE,
            rof_string)))
            status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS FindTransportStreamType(
                    DELIVERY_DESC *delivery_descriptor,
                    UBYTE *transport_stream_type)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE mod_sys = 0;

    VWSS_LOG_FN_ENTRY();

    switch(delivery_descriptor->tag)
    {
        case SATELLITE_DELIVERY_TAG:
        case SC_SATELLITE_DELIVERY_TAG:
            sprintf((char *)transport_stream_type, "%s%s",
                SATELLITE_DELIVERY_TAG_NAME, "_");
            mod_sys = GET_MODULATION_SYSTEM(
                delivery_descriptor->network.satellite.modulation);
            if (mod_sys == DVB_SYSTEM_DVB_S)
            {
                strncat_s((char *)transport_stream_type, VWS_TEMP_STRING_LENGTH_32B,
                    DVB_SYSTEM_DVB_S_STR, sizeof(DVB_SYSTEM_DVB_S_STR));
            }
            else if (mod_sys == DVB_SYSTEM_DVB_S2)
            {
                strncat_s((char *)transport_stream_type, VWS_TEMP_STRING_LENGTH_32B,
                    DVB_SYSTEM_DVB_S2_STR, sizeof(DVB_SYSTEM_DVB_S2_STR));
            }
            break;

        case TERRESTRIAL_DELIVERY_TAG:
            sprintf((char *)transport_stream_type, "%s",
                TRANSPORT_STREAM_TYPE_TER_DVB_T_STR);
            break;

        case T2_TERRESTRIAL_DELIVERY_TAG:
            sprintf((char *)transport_stream_type, "%s",
                TRANSPORT_STREAM_TYPE_TER_DVB_T2_STR);
            break;

        case ISDBTb_DELIVERY_TAG:
            sprintf((char *)transport_stream_type, "%s",
                TRANSPORT_STREAM_TYPE_TER_ISDB_T_STR);
            break;

        case ATSC_TERRESTRIAL_DELIVERY_TAG:
            sprintf((char *)transport_stream_type, "%s",
                TRANSPORT_STREAM_TYPE_TER_ATSC_STR);
            break;

        case IP_DELIVERY_TAG:
            sprintf((char *)transport_stream_type, "%s",
                TRANSPORT_STREAM_TYPE_IP_STR);
            break;
        case CABLE_DELIVERY_TAG:
        case SC_CABLE_DELIVERY_TAG:
        default:
            sprintf((char *)transport_stream_type, "%s",
                TRANSPORT_STREAM_TYPE_NONE_STR);
            break;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetEntryPointFlagsAndFrameJson(
                                    VWS_JSON_Context_t *json_resp,
                                    USHORT ep_index,
                                    ULONG front_end_type)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    USHORT default_ep_index = 0;
    BOOLEAN is_default = FALSE;
    BOOLEAN is_editable = FALSE;

    VWSS_LOG_FN_ENTRY();

    if (OK != ENGAPIStorageGetStartupEntryPointIndex(
                &default_ep_index, front_end_type))
    {
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        VWSS_LOG_ERROR(("Get Startup Entry Point Index Failed"));
    }
    else
    {
        is_default = (ep_index == default_ep_index ? TRUE : FALSE);

        is_editable = CLIENT_IsEditableEntryPoint(ep_index);

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp,
                                            JSON_REF_DEVICE_ENTRY_POINT_FLAGS)))
        {
            VWSS_LOG_ERROR(("Adding entry point flags failed"));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartArray for entry point flags failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject for entry point flags failed.."));
        }
        else
        {
            VWS_Format_Bool_Property_To_JSON(json_resp,
                JSON_REF_DEVICE_ENTRY_POINT_IS_READ_ONLY,
                !is_editable);

            VWS_Format_Bool_Property_To_JSON(json_resp,
                JSON_REF_DEVICE_ENTRY_POINT_IS_DEFAULT,
                is_default);

            if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_EndObject for entry point flags failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndArray(json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_EndArray for entry point flags failed.."));
            }
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS UpdateEntryPoint(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    ULONG front_end_type = 0;
    USHORT entry_point_idx = 0;
    BOOLEAN is_editable = FALSE;

    VWSS_LOG_FN_ENTRY();

    entry_point_idx = GET_ENTRY_POINT_INDEX(
        ctx->payload_params.settings_params.entry_point_id);

    is_editable = CLIENT_IsEditableEntryPoint(entry_point_idx);

    if (is_editable)
    {
        if (OK != ENGAPIStorageSetTransportStream(
            entry_point_idx, &(ctx->payload_params.settings_params.transport_stream)))
        {
            VWSS_LOG_ERROR(("Set TransportStream failed"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
    }

    if (ctx->payload_params.settings_params.is_default_entry_point)
    {
        front_end_type = TRANSPORTSTREAM_GetFrontEndTypeFromEntryPointType(
            ctx->payload_params.settings_params.transport_stream.ts_delivery_descriptor.tag);

        if (TRUE != VWSS_SP_Ref_Devices_CheckFrontEndType(front_end_type))
        {
            VWSS_LOG_ERROR(("Not supported front end type"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        else if (OK != ENGAPIStorageSetStartupEntryPointIndex(
            entry_point_idx, front_end_type))
        {
            VWSS_LOG_ERROR(("Set Startup Entry Point failed"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
    }

    if ((!is_editable) &&
        (!ctx->payload_params.settings_params.is_default_entry_point))
    {
        VWSS_LOG_ERROR(("Read Only Entry Point"));
        status = VWSS_API_STATUS_FORBIDDEN_NOT_SUPPORTED;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
static SYSTEM_STATUS GetDevDefaultgatewaySettingAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_OK;
    MEDIASERVER_SETTINGS media_server_settings = {0};
    STATUS status = ERROR;

    VWSS_LOG_FN_ENTRY();

    do
    {
        status = ENGAPIStorageGetMediaServerSettings(&media_server_settings);
        /*If No gateway is saved in Nvram , Default Gateway should be given */
        if ((status != OK) || (media_server_settings.device_type != MEDIAGATEWAY_SERVER)
             || (media_server_settings.device_udn == NULL))
        {
            VWSS_LOG_ERROR(("valid Mediagateway Server Get Failed "));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp,
                                             JSON_REF_DEVICE_DEFAULT_GATEAWAY)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem for Settings failed.."));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject for Settings failed.."));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                                         JSON_REF_DEVICE_DEVICE_ID,
                                         (const char *)media_server_settings.device_udn)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for display name failed.."));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                                     JSON_REF_GATEWAY_DISPLAY_NAME,
                                         (const char *)media_server_settings.friendly_name)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for display name failed.."));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject for Settings failed.."));
            break;
        }

        VWSS_LOG_INFO(("the default gateway is added \n"));
    }while(0);

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}
#endif

#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
static SYSTEM_STATUS GetWifiPowerModeAndDeviceHandle(UBYTE *wifi_power_mode, UBYTE *wifi_device_handle)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    /*Get wifi power mode */
    *wifi_power_mode = ENGAPIWifiGetPowerMode();
    /*Get wifi device handle */
    *wifi_device_handle = ENGAPIWifiGetWifiDeviceHandle();

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ConfigureWifiInterface(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    int str_operation_ret_status = EOK;
    UBYTE *wifi_config_val = NULL;
    UBYTE wifi_power_mode = 0;

    VWSS_LOG_FN_ENTRY();

    wifi_config_val = ctx->payload_params.settings_params.wifi_configure;

    if (ERR_IS_OK(strcmp_s(JSON_REF_DEVICE_WIFI_INTERFACE_ENABLED,
                  sizeof(JSON_REF_DEVICE_WIFI_INTERFACE_ENABLED),
                  (const char*)wifi_config_val, &str_operation_ret_status)) &&
                  (!str_operation_ret_status))
    {
        wifi_power_mode = WIFI_POWER_MODE_ON;
    }
    else if (ERR_IS_OK(strcmp_s(JSON_REF_DEVICE_WIFI_INTERFACE_DISABLED,
                       sizeof(JSON_REF_DEVICE_WIFI_INTERFACE_DISABLED),
                       (const char*)wifi_config_val, &str_operation_ret_status)) &&
                       (!str_operation_ret_status))
    {
        wifi_power_mode = WIFI_POWER_MODE_OFF;
    }
    else
    {
        VWSS_LOG_ERROR(("Wifi configure invalid paramter"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
        goto Exit;
    }

    if (OK != ENGAPIWifiSetPowerModeAndConnect(wifi_power_mode))
    {
        VWSS_LOG_ERROR(("ENGAPIWifiSetPowerModeAndConnect failed"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS HandleMeshRoamingStatus(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE mesh_roaming = 0;

    mesh_roaming = ctx->payload_params.settings_params.is_mesh_roaming_enabled;
    if (OK != ENGAPIWifiEnableRoaming(mesh_roaming))
    {
        VWSS_LOG_ERROR(("ENGAPIWifiEnableRoaming failed"));
        status = VWSS_API_STATUS_ENGINE_ERROR;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS AddLinksToWifiJSONResponse(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    UBYTE uri[VWSS_MAX_URI_LENGHT] = {0};
    UBYTE operation_type[VWS_TEMP_STRING_LENGTH_32B] = {0};

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = GetWifiDeleteLinkURI(ctx, uri, operation_type)))
    {
        VWSS_LOG_ERROR(("GetWifiDeleteLinkURI failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp,
                                      JSON_FIELD_LINKS)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for wifi scan links failed."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject for wifi scan links failed."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Link_To_JSON(&ctx->json_resp,
                                      (const char *)operation_type, (const char *)uri, HTTP_REQ_DELETE, FALSE)))
    {
        VWSS_LOG_ERROR(("VWS_Format_Link_To_JSON for links failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject for links failed.."));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS FrameWifiJSONResponse(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    UBYTE operation_type[VWS_TEMP_STRING_LENGTH_16B] = {0};

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = GetWifiOperationType(ctx, operation_type)))
    {
        VWSS_LOG_ERROR(("GetWifiOperationType failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status =VWS_Format_String_Property_To_JSON
                                          (&ctx->json_resp,
                                          JSON_REF_DEVICE_WIFI_OPERATION_TYPE,
                                          (const char *)operation_type)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = AddLinksToWifiJSONResponse(ctx)))
    {
        VWSS_LOG_ERROR(("AddLinksToWifiJSONResponse failed.for wifi scan"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS StartWifiScan(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE wifi_device_handle = INVALID_WIFI_DEVICE_HANDLE;
    STATUS eng_status = ERROR;
    UBYTE wifi_power_mode = 0;
    ULONG ret_val = 0;
    ULONG scan_timeout = 0;
    VWSS_LOG_FN_ENTRY();
    /* Get wifi power mode and wifi device handle */
    if (SYSTEM_STATUS_IS_OK(status = GetWifiPowerModeAndDeviceHandle(
            &wifi_power_mode, &wifi_device_handle)))
    {
        if (WIFI_POWER_MODE_OFF == wifi_power_mode)
        {
            VWSS_LOG_ERROR(("Start Scan failed due to wifi is in disabled state"));
            status = VWSS_API_STATUS_FORBIDDEN_NOT_SUPPORTED;
            goto Exit;
        }
        else if (INVALID_WIFI_DEVICE_HANDLE == wifi_device_handle)
        {
            VWSS_LOG_ERROR(("Invalid wifi device handle"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            goto Exit;
        }
    }
    ret_val = ENGAPIWifiGetTimeOutValues(WIFI_TIMEOUT_AP_SCAN);
    if (ret_val == 0)
    {
        scan_timeout = REF_WIFI_SCAN_TIMEOUT;
    }
    else
    {
        scan_timeout = ret_val;
    }

    /* start wifi scan and passing default scan timeout value as 9sec */
    if (OK != (eng_status = ENGAPIWifiStartScan(
            wifi_device_handle, scan_timeout)))
    {
        VWSS_LOG_ERROR(("ENGAPIWifiStartScan failed status:[%d]",eng_status));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(status =
            VWS_JSON_StartObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject failed."));
    }
    /* Form the JSON response */
    else if (!SYSTEM_STATUS_IS_OK(status =
            FrameWifiJSONResponse(ctx)))
    {
        VWSS_LOG_ERROR(("FrameWifiJSONResponse failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status =
            VWS_JSON_EndObject(&ctx->json_resp)))
    {

        VWSS_LOG_ERROR(("VWS_JSON_EndObject failed."));
    }

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS AbortWifiScan(void)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE wifi_device_handle = INVALID_WIFI_DEVICE_HANDLE;
    STATUS  eng_status = ERROR;
    UBYTE wifi_power_mode = 0;

    VWSS_LOG_FN_ENTRY();

    /* Get wifi power mode and wifi device handle */
    if (SYSTEM_STATUS_IS_OK(status = GetWifiPowerModeAndDeviceHandle(&wifi_power_mode, &wifi_device_handle)))
    {
        if (WIFI_POWER_MODE_OFF == wifi_power_mode)
        {
            VWSS_LOG_ERROR(("Abort Scan failed due to wifi scan not started"));
            status = VWSS_API_STATUS_FORBIDDEN_NOT_SUPPORTED;
            goto Exit;
        }
        else if (INVALID_WIFI_DEVICE_HANDLE == wifi_device_handle)
        {
            VWSS_LOG_ERROR(("Invalid wifi device handle"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            goto Exit;
        }
    }
    /* Abort wifi scan */
    if (OK != (eng_status = ENGAPIWifiAbortScan(wifi_device_handle)))
    {
        if (ERROR == eng_status)
        {
            VWSS_LOG_ERROR(("ENGAPIWifiAbortScan failed, no scan inprogress status:[%d]",eng_status));
            status = VWSS_API_STATUS_FORBIDDEN_NOT_SUPPORTED;
        }
        else
        {
            VWSS_LOG_ERROR(("ENGAPIWifiAbortScan failed status:[%d]",eng_status));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
    }

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ConnectToWifiAccessPoint(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE device_handle = INVALID_WIFI_DEVICE_HANDLE;

    VWSS_LOG_FN_ENTRY();

    device_handle = ENGAPIWifiGetWifiDeviceHandle();
    switch(ctx->payload_params.settings_params.wifi_connection_type)
    {
        case WIFI_CONNECTION_TYPE_MANUAL:
        case WIFI_CONNECTION_TYPE_NETWORK:
            if (OK != ENGAPIWifiConnectToAccessPoint(
                device_handle,
                &(ctx->payload_params.settings_params.wifi_connection_info),
                ctx->payload_params.settings_params.wifi_connection_type))
            {
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                VWSS_LOG_ERROR(("Connecting to WiFi Access Point failed"));
            }
            else if (!SYSTEM_STATUS_IS_OK(status =
                    VWS_JSON_StartObject(&ctx->json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_StartObject failed."));
            }
            /* Form the JSON response */
            else if (!SYSTEM_STATUS_IS_OK(status =
                    FrameWifiJSONResponse(ctx)))
            {
                VWSS_LOG_ERROR(("FrameWifiJSONResponse failed"));
            }
            else if (!SYSTEM_STATUS_IS_OK(status =
                    VWS_JSON_EndObject(&ctx->json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_EndObject failed."));
            }

            break;

        case WIFI_CONNECTION_TYPE_WPS_PIN_BASED:
        case WIFI_CONNECTION_TYPE_WPS_PUSH_BUTTON:
            status = InitiateWPSRegistration(ctx);
            break;

        default:
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS InitiateWPSRegistration(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    WIFI_WPS_REGISTER_INFO wps_register_info = {{0}};
    UBYTE device_password[WIFI_WPS_MAX_DEVICE_PWD_LENGTH + 1] = {0};
    UBYTE device_handle = INVALID_WIFI_DEVICE_HANDLE;
    ULONG ret_val = 0;
    ULONG wps_timeout = 0;

    VWSS_LOG_FN_ENTRY();

    if (f_is_wifi_callback_registered == FALSE)
    {
        ENGAPIWifiRegisterStatusHandler(VWSS_Ref_Devices_WifiStatusHandler);
        f_is_wifi_callback_registered = TRUE;
    }
    ret_val = ENGAPIWifiGetTimeOutValues(WIFI_TIMEOUT_WPS_REGISTRATION);
    if (ret_val == 0)
    {
        wps_timeout = WIFI_WPS_REGISTRATION_TIMEOUT_VALUE;
    }
    else
    {
        wps_timeout = ret_val;
    }
    device_handle = ENGAPIWifiGetWifiDeviceHandle();
    switch(ctx->payload_params.settings_params.wifi_connection_type)
    {
        case WIFI_CONNECTION_TYPE_WPS_PUSH_BUTTON:
            f_wifi_connection_type = ctx->payload_params.settings_params.wifi_connection_type;
            wps_register_info.config_method = WIFI_WPS_CONFIG_PUSH_BUTTON;
            wps_register_info.device_password_type = WIFI_WPS_PIN_TYPE_PUSH_BUTTON;
            wps_register_info.time_out_value = wps_timeout;
            break;

        case WIFI_CONNECTION_TYPE_WPS_PIN_BASED:
            f_wifi_connection_type = ctx->payload_params.settings_params.wifi_connection_type;
            if (OK != ENGAPIWifiGetWpsGeneratedPassword(
                device_handle, device_password))
            {
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                VWSS_LOG_ERROR(("Get WPS Generated Password failed"));
            }

            if (SYSTEM_STATUS_IS_OK(status))
            {
                device_password[WIFI_WPS_MAX_DEVICE_PWD_LENGTH] = '\0';
                wps_register_info.config_method = WIFI_WPS_CONFIG_LABEL |
                            WIFI_WPS_CONFIG_DISPLAY | WIFI_WPS_CONFIG_KEYPAD;
                wps_register_info.device_password_type = WIFI_WPS_PIN_TYPE_DEFAULT;
                wps_register_info.device_password_length = strnlen_s(
                    (const char *)device_password,
                    WIFI_WPS_MAX_DEVICE_PWD_LENGTH);
                wps_register_info.time_out_value = wps_timeout;
                memcpy_s((void *)wps_register_info.device_password,
                        wps_register_info.device_password_length,
                        (const void *)device_password, wps_register_info.device_password_length);

            }
            break;

        default:
            VWSS_LOG_ERROR(("Invlaid Connection Type"));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
    }

    if (!SYSTEM_STATUS_IS_OK(status =
        VWS_JSON_StartObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject failed"));
    }
    else
    {
        if (ctx->payload_params.settings_params.wifi_connection_type ==
            WIFI_CONNECTION_TYPE_WPS_PIN_BASED)
        {
            VWS_Format_String_Property_To_JSON(&ctx->json_resp,
            JSON_REF_DEVICE_WIFI_PIN,
            (const char *)device_password);
        }

        /* Form the Link JSON response */
        if (!SYSTEM_STATUS_IS_OK(status =
            FrameWifiJSONResponse(ctx)))
        {
            VWSS_LOG_ERROR(("FrameWifiJSONResponse failed"));
        }
        else if (!SYSTEM_STATUS_IS_OK(status =
            VWS_JSON_EndObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject failed"));
        }
    }

    if (OK != ENGAPIWifiInitiateWpsRegistration(
        device_handle, &wps_register_info))
    {
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        VWSS_LOG_ERROR(("Initiate Wps Registration failed"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS DisconnectFromWifiAccessPoint(void)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE wifi_device_handle = INVALID_WIFI_DEVICE_HANDLE;
    STATUS  eng_status = ERROR;
    UBYTE wifi_power_mode = 0;

    VWSS_LOG_FN_ENTRY();

    /* Get wifi power mode and wifi device handle */
    if (SYSTEM_STATUS_IS_OK(status = GetWifiPowerModeAndDeviceHandle(
                &wifi_power_mode, &wifi_device_handle)))
    {
        if (WIFI_POWER_MODE_OFF == wifi_power_mode)
        {
            VWSS_LOG_ERROR(("Abort Scan failed due to wifi scan not started"));
            status = VWSS_API_STATUS_FORBIDDEN_NOT_SUPPORTED;
        }
        else if (INVALID_WIFI_DEVICE_HANDLE == wifi_device_handle)
        {
            VWSS_LOG_ERROR(("Invalid wifi device handle"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
    }

    /* Disconnect from Connected WiFi Access Point */
    if (SYSTEM_STATUS_IS_OK(status) &&
        (OK != (eng_status = ENGAPIWifiDisconnectFromAccessPoint(wifi_device_handle))))
    {
        if (ERROR == eng_status)
        {
            VWSS_LOG_ERROR(("ENGAPIWifiDisconnectFromAccessPoint failed, no AP is connected:[%d]",eng_status));
            status = VWSS_API_STATUS_FORBIDDEN_NOT_SUPPORTED;
        }
        else
        {
            VWSS_LOG_ERROR(("ENGAPIWifiDisconnectFromAccessPoint failed status:[%d]",eng_status));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ResetWifiPersistentAccesspoint(UBYTE *accesspoint_mac)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    WIFI_PERSISTENT_INFO wifi_persistent_info = {{0}};
    USHORT wifi_info_index = 0;
    WIFI_PERSISTENT_INFO wifi_info = {{0}};
    BOOLEAN is_active = FALSE;

    VWSS_LOG_FN_ENTRY();
    VWSS_LOG_INFO(("%s: $$$$ reset nvram AP $$$$\n", __func__));

    if (OK != ENGAPIWifiResetPersistentInfo(accesspoint_mac,&is_active))
    {
        VWSS_LOG_ERROR(("ResetWifiPersistentAccesspoint : Persistent value reset failure.."));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else if( (is_active == TRUE) &&  (VWSS_API_STATUS_OK != DisconnectFromWifiAccessPoint()) )
    {
        VWSS_LOG_ERROR(("ResetWifiPersistentAccesspoint : DisconnectFromWifiAccessPoint failure.."));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else
    {
        VWSS_LOG_INFO(("ResetWifiPersistentAccesspoint is successful "));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS CancelWPSRegistration(void)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE wifi_device_handle = INVALID_WIFI_DEVICE_HANDLE;
    STATUS  eng_status = ERROR;
    UBYTE wifi_power_mode = 0;

    VWSS_LOG_FN_ENTRY();

    /* Get wifi power mode and wifi device handle */
    if (SYSTEM_STATUS_IS_OK(status = GetWifiPowerModeAndDeviceHandle(
        &wifi_power_mode, &wifi_device_handle)))
    {
        if (WIFI_POWER_MODE_OFF == wifi_power_mode)
        {
            VWSS_LOG_ERROR(("Abort Scan failed due to wifi scan not started"));
            status = VWSS_API_STATUS_FORBIDDEN_NOT_SUPPORTED;
        }
        else if (INVALID_WIFI_DEVICE_HANDLE == wifi_device_handle)
        {
            VWSS_LOG_ERROR(("Invalid wifi device handle"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
    }

    /* Cancel WPS Registration */
    if (SYSTEM_STATUS_IS_OK(status) &&
        (OK != (eng_status = ENGAPIWifiCancelWpsRegistration(wifi_device_handle))))
    {
        if (ERROR == eng_status)
        {
            VWSS_LOG_ERROR(("No WPS Registration inprogress status:[%d]",eng_status));
            status = VWSS_API_STATUS_FORBIDDEN_NOT_SUPPORTED;
        }
        else
        {
            VWSS_LOG_ERROR(("ENGAPIWifiCancelWpsRegistration failed status:[%d]",eng_status));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
    }

    f_wifi_connection_type = WIFI_CONNECTION_TYPE_INVALID;

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetWifiDeleteLinkURI(
    SP_REF_DEVICES_CONTEXT *ctx, UBYTE *uri, UBYTE *operation_type)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE device_id[VWS_TEMP_STRING_LENGTH_128B] = {0};
    UBYTE accesspoint_id[VWS_TEMP_STRING_LENGTH_32B] = {0};

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetDeviceId(device_id)))
    {
        VWSS_LOG_ERROR(("VWSS_UTIL_GetDeviceId failed.."));
        goto Exit;
    }

    switch (ctx->ref_devices_req_type)
    {
    case REF_DEVICES_REQ_TYPE_SETTINGS_NETWORK_WIFI_ACCESS_POINTS:
        status = (ERR_IS_NOTOK(strcpy_s((char *)operation_type,
                 VWS_TEMP_STRING_LENGTH_32B,
                 JSON_REF_DEVICE_WIFI_STOP_SCAN))) ?
                 VWSS_API_STATUS_INTERNAL_SERVER_ERROR : VWSS_API_STATUS_OK;
        /* form wifi stop scan uri */
        FORM_WIFI_STOP_SCAN_URL(uri,device_id);
        break;

    case REF_DEVICES_REQ_TYPE_SETTINGS_WIFI_CONNECT:
        if (ctx->payload_params.settings_params.wifi_connection_type == WIFI_CONNECTION_TYPE_MANUAL
            || ctx->payload_params.settings_params.wifi_connection_type == WIFI_CONNECTION_TYPE_NETWORK)
        {
            status = (ERR_IS_NOTOK(strcpy_s((char *)operation_type,
                     VWS_TEMP_STRING_LENGTH_32B,
                     JSON_REF_DEVICE_WIFI_STOP_JOIN))) ?
                     VWSS_API_STATUS_INTERNAL_SERVER_ERROR : VWSS_API_STATUS_OK;
            /* form wifi stop scan uri */
            FORM_WIFI_STOP_JOIN_URL(uri,device_id);
        }
        else if (ctx->payload_params.settings_params.wifi_connection_type == WIFI_CONNECTION_TYPE_WPS_PIN_BASED
            || ctx->payload_params.settings_params.wifi_connection_type == WIFI_CONNECTION_TYPE_WPS_PUSH_BUTTON)
        {
            status = (ERR_IS_NOTOK(strcpy_s((char *)operation_type,
                     VWS_TEMP_STRING_LENGTH_32B,
                     JSON_REF_DEVICE_WIFI_CANCEL_WPS_REGISTRATION))) ?
                     VWSS_API_STATUS_INTERNAL_SERVER_ERROR : VWSS_API_STATUS_OK;
            /* form wifi stop scan uri */
            FORM_WIFI_CANCEL_WPS_REGISTRATION_URL(uri,device_id);
        }
        break;

    default:
        status = VWSS_API_STATUS_INVALID_PARAMETER;
        break;
    }

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetWifiOperationType(
    SP_REF_DEVICES_CONTEXT *ctx, UBYTE *operation_type)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    switch (ctx->ref_devices_req_type)
    {
    case REF_DEVICES_REQ_TYPE_SETTINGS_NETWORK_WIFI_ACCESS_POINTS:
        status = (ERR_IS_NOTOK(strcpy_s((char *)operation_type,
                 VWS_TEMP_STRING_LENGTH_16B,
                 JSON_REF_DEVICE_WIFI_OPERATION_TYPE_SCAN))) ?
                 VWSS_API_STATUS_INTERNAL_SERVER_ERROR : VWSS_API_STATUS_OK;
        break;

    case REF_DEVICES_REQ_TYPE_SETTINGS_WIFI_CONNECT:
        if (ctx->payload_params.settings_params.wifi_connection_type == WIFI_CONNECTION_TYPE_MANUAL
            || ctx->payload_params.settings_params.wifi_connection_type == WIFI_CONNECTION_TYPE_NETWORK)
        {
            status = (ERR_IS_NOTOK(strcpy_s((char *)operation_type,
                 VWS_TEMP_STRING_LENGTH_16B,
                 JSON_REF_DEVICE_WIFI_OPERATION_TYPE_JOIN))) ?
                 VWSS_API_STATUS_INTERNAL_SERVER_ERROR : VWSS_API_STATUS_OK;
        }
        else if (ctx->payload_params.settings_params.wifi_connection_type == WIFI_CONNECTION_TYPE_WPS_PIN_BASED)
        {
            status = (ERR_IS_NOTOK(strcpy_s((char *)operation_type,
                 VWS_TEMP_STRING_LENGTH_16B,
                 JSON_REF_DEVICE_WIFI_OPERATION_TYPE_PIN))) ?
                 VWSS_API_STATUS_INTERNAL_SERVER_ERROR : VWSS_API_STATUS_OK;
        }
        else if (ctx->payload_params.settings_params.wifi_connection_type == WIFI_CONNECTION_TYPE_WPS_PUSH_BUTTON)
        {
            status = (ERR_IS_NOTOK(strcpy_s((char *)operation_type,
                 VWS_TEMP_STRING_LENGTH_16B,
                 JSON_REF_DEVICE_WIFI_OPERATION_TYPE_PUSH))) ?
                 VWSS_API_STATUS_INTERNAL_SERVER_ERROR : VWSS_API_STATUS_OK;
        }
        break;

    default:
        status = VWSS_API_STATUS_INVALID_PARAMETER;
        break;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}
#endif /*FEATURE_WIFI_USB_CLIENT_SUPPORT */

#ifdef FEATURE_WIFI_AP_SUPPORT
static SYSTEM_STATUS GetWifiGWAccessPointOperatingStatusAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    WIFI_ACCESS_POINT_OPERATING_STATUS op_status = WIFI_ACCESS_POINT_DISABLE;

    VWSS_LOG_FN_ENTRY();

    if(OK != ENGAPIWifiAccessPointGetOperatingStatus(&op_status))
    {
       status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
       VWSS_LOG_ERROR(("Get WIFI AP op status Failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Bool_Property_To_JSON(json_resp,
              JSON_REF_DEVICE_WIFI_GW_ACCESSPOINT_OPERATING_STATUS,op_status)))
    {
        VWSS_LOG_ERROR(("VWS_Format_Bool_Property_To_JSON for WIFI AP operating status failed.."));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetWifiGWAccessPointParamsAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    ENG_WIFI_AP_CONFIG_PARAMS wifi_ap_config= {0};
    UBYTE freq_band[VWS_TEMP_STRING_LENGTH_8B]={0};
    UBYTE mac_address[MAX_IP_ADDR_LEN]= {'\0'};
    DIAGNOSTIC_PARAMETER ip_diag_info = {{0}};

    VWSS_LOG_FN_ENTRY();

    if(OK != ENGAPIWifiAccessPointGetConfigParams(&wifi_ap_config))
    {
       status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
       VWSS_LOG_ERROR(("Get WIFI AP Config Failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
              JSON_REF_DEVICE_WIFI_GW_ACCESSPOINT_SSID,(const char *)wifi_ap_config.ap_ssid)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for WIFI AP SSID failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
              JSON_REF_DEVICE_WIFI_GW_ACCESSPOINT_KEY,(const char *)wifi_ap_config.key)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for WIFI AP key failed.."));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = MapWifiAPFreqBand(wifi_ap_config.frequency_band,freq_band)))
    {
        VWSS_LOG_ERROR(("MapWifiAPFreqBand Failed!!"));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
              JSON_REF_DEVICE_WIFI_GW_ACCESSPOINT_FREQ_BAND,(const char*)freq_band)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for Freq Band failed."));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(json_resp,
              JSON_REF_DEVICE_WIFI_GW_ACCESSPOINT_CHANNEL,(uint32_t)wifi_ap_config.ap_channel)))
    {
        VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for WIFI AP Channel failed."));
    }

    WifiGetAccessPointInterfaceName(ip_diag_info.network_iface_name);

    if (OK != ENGAPIIPGetIPDiagnostics(STB_INTERFACE_MAC_ADDRESS,&ip_diag_info, INVALID_DEV))
    {
        VWSS_LOG_ERROR(("Get WIFI AP MAC Address failed."));
    }
    else
    {
        sprintf((char *)mac_address,"%x:%x:%x:%x:%x:%x",ip_diag_info.mac_address[0],ip_diag_info.mac_address[1],
                ip_diag_info.mac_address[2],ip_diag_info.mac_address[3],ip_diag_info.mac_address[4],
                ip_diag_info.mac_address[5]);
        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_NETWORK_MAC_ADDRESS, (const char *)mac_address)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed for WIFI AP MAC Address"));
        }
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapWifiAPFreqBand(UBYTE freq, UBYTE *freq_band)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    const char *temp_string = NULL;

    VWSS_LOG_FN_ENTRY();

    switch (freq)
    {
    case WIFI_FREQUENCY_BAND_5GHZ:
        temp_string = WIFI_FREQ_BAND_5GHZ;
        break;

    case WIFI_FREQUENCY_BAND_2_4GHZ:
        temp_string = WIFI_FREQ_BAND_2_4GHZ;
        break;

    default:
        status = VWSS_API_STATUS_INVALID_PARAMETER;
        VWSS_LOG_ERROR((" Invalid Frequency Band :[%d]",freq));
        break;
    }

    if (temp_string)
    {
        status = (ERR_IS_NOTOK(strcpy_s((char *)freq_band,VWS_TEMP_STRING_LENGTH_64B, temp_string)))?
              VWSS_API_STATUS_INTERNAL_SERVER_ERROR : VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ConfigureWifiGWAccessPointParams(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if (OK != ENGAPIWifiAccessPointSetConfigParams(&ctx->payload_params.settings_params.wifi_ap_config))
    {
        VWSS_LOG_ERROR(("ENGAPIWifiAccessPointSetConfigParams failed"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ConfigureWifiGWAccessPointOperatingStatus(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if (OK != ENGAPIWifiAccessPointSetOperatingStatus(ctx->payload_params.settings_params.wifi_ap_opstatus))
    {
        VWSS_LOG_ERROR(("ENGAPIWifiAccessPointSetOperatingStatus failed"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    VWSS_LOG_FN_EXIT(status);
    return status;

}
#endif /*FEATURE_WIFI_AP_SUPPORT */

static SYSTEM_STATUS GetManagedDeviceInfo(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp,
                                         JSON_REF_DEVICE_MANAGED_DEV_INFO)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for ManagedDevice failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject for ManagedDevice failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = GetDevicePropAndFrameJson(json_resp)))
    {
        VWSS_LOG_ERROR(("GetDevicePropAndFrameJson failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject for ManagedDevice failed.."));
    }
    else
    {
        VWSS_LOG_INFO(("GetManagedDeviceInfo is successful "));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS FormNWInterfaceLinkAndFrameJson(VWS_JSON_Context_t *json_resp, UBYTE *interface_name)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE self_ref[VWS_TEMP_STRING_LENGTH_64B] = { '\0' };
    UBYTE device_id[VWS_TEMP_STRING_LENGTH_128B] = {0};
    UBYTE interface_string[VWS_TEMP_STRING_LENGTH_32B] = {'\0' };
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetDeviceId(device_id)))
    {
        VWSS_LOG_ERROR(("VWSS_UTIL_GetDeviceId failed.."));
        status = VWSS_API_STATUS_ERROR;
    }
    else if (ERR_IS_OK(strcmp_s((const char *)interface_name, VWS_TEMP_STRING_LENGTH_8B,
            JSON_REF_NETWORK_INTERFACE_ETHERNET, &str_operation_ret_status))
                    && (!str_operation_ret_status))
    {
        FORM_NETWORK_ETHERNET_URL(self_ref, device_id);
        sprintf((char *)interface_string,"%s",JSON_REF_DEVICE_STATUS_ETH_INTERFACE);
    }
    else if (ERR_IS_OK(strcmp_s((const char *)interface_name, VWS_TEMP_STRING_LENGTH_8B,
            JSON_REF_NETWORK_INTERFACE_WIFI, &str_operation_ret_status))
                    && (!str_operation_ret_status))
    {
        FORM_NETWORK_WIFI_URL(self_ref, device_id);
        sprintf((char *)interface_string,"%s",JSON_REF_DEVICE_STATUS_WIFI_INTERFACE);
    }
    VWS_JSON_AddItem(json_resp, JSON_FIELD_LINKS);
    VWS_JSON_StartObject(json_resp);
    VWS_Format_Link_To_JSON(json_resp,(const char *) interface_string,
                        (const char *)self_ref, (const char *)HTTP_REQ_GET, TRUE);
    VWS_JSON_EndObject(json_resp);

    VWSS_LOG_FN_EXIT(status);

    return status;
}

static SYSTEM_STATUS getCAErrorStatus(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status=VWSS_API_STATUS_ERROR;
    CONTEXT_ID                  context_id;
    VIDEOGUARD_CA_STATUS  ca_status={0};
    char error_code[VWS_TEMP_STRING_LENGTH_256B]={0};
    char msg[VWSS_MAX_PLAYERSTATE_ERROR_STRING_LENGHT]={0};
    int msg_len=VWSS_MAX_PLAYERSTATE_ERROR_STRING_LENGHT;
    int error_index=0;
    int max_ca_err_num = 0;

    VWSS_LOG_FN_ENTRY();

    if (OK != ENGAPIContextGetPrimaryContextID(&context_id))
    {
        VWSS_LOG_ERROR(("ENGAPIContextGetPrimaryContextID failed."));
        status = VWSS_API_STATUS_ERROR;
    }
    else if (OK !=ENGAPIVideoguardGetCAStatus (context_id,&ca_status))
    {
        VWSS_LOG_ERROR(("ENGAPIVideoguardGetCAStatus failed."));
        status = VWSS_API_STATUS_ERROR;
    }
    else
    {
        snprintf((char *)error_code,VWS_TEMP_STRING_LENGTH_256B, "%d",ca_status.msg_number);

        for (error_index = 0;error_index < VWSS_CA_TOTAL_ERROR_NUM; ++error_index)
        {
            if (f_err_no[error_index].msg_number == ca_status.msg_number)
            {
                if (msg_len>strnlen_s((const char*)f_err_no[error_index].msg_text,msg_len))
                {
                    msg_len = strnlen_s((const char*)f_err_no[error_index].msg_text,msg_len);
                }
                memcpy_s(msg,msg_len,f_err_no[error_index].msg_text,msg_len);
                status = VWSS_API_STATUS_OK;
                break;
            }
        }

        if(status != VWSS_API_STATUS_OK)
        {
            max_ca_err_num = NELEMENTS(f_ca_err_no);
            for (error_index = 0;error_index < max_ca_err_num; ++error_index)
            {
                if (f_ca_err_no[error_index].msg_number == ca_status.msg_number)
                {
                    if (msg_len>strnlen_s((const char*)f_ca_err_no[error_index].msg_text,msg_len))
                    {
                        msg_len = strnlen_s((const char*)f_ca_err_no[error_index].msg_text,msg_len);
                    }
                    memcpy_s(msg,msg_len,f_ca_err_no[error_index].msg_text,msg_len);
                    status = VWSS_API_STATUS_OK;
                    break;
                }
            }
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, JSON_STRING_ERROR)))        /*error : */
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem failed for CA Error Status."));
            status = VWSS_API_STATUS_ERROR;
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))                  /*  { */
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject failed for CA Error Status Object."));
            status = VWSS_API_STATUS_ERROR;
        }
        else if (!SYSTEM_STATUS_IS_OK(status =  VWS_Format_String_Property_To_JSON(json_resp,JSON_STRING_CODE,error_code)))   /*"code" : "ERROR_CA"*/
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for CA Error Code."));
            status = VWSS_API_STATUS_ERROR;
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_DvbString_Property_To_JSON(json_resp,JSON_STRING_MESSAGE,msg)))   /*osd message"*/
        {
            VWSS_LOG_ERROR(("VWS_Format_DvbString_Property_To_JSON for CA Error Mesg."));
            status = VWSS_API_STATUS_ERROR;
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))                        /* } End of error */
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject failed for CA Error Status Object."));
            status = VWSS_API_STATUS_ERROR;
        }
        else
        {
            status=VWSS_API_STATUS_OK;
        }
    }

    VWSS_LOG_INFO(("GetCAErrorStatus -- Exit  STATUS[0x%x]", status));
    return status;
}

static SYSTEM_STATUS GetPvrAuthorizedStatusAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    BOOLEAN is_pvr_authorized = FALSE;
    const char *pvr_authorization_flag = NULL;

    VWSS_LOG_FN_ENTRY();

    is_pvr_authorized = ENGAPIVideoguardIsXtvSupported();

    pvr_authorization_flag = (is_pvr_authorized) ? JSON_REF_DEVICE_STATUS_CARD_FLAG_ENABLED : JSON_REF_DEVICE_STATUS_CARD_FLAG_DISABLED;

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject for Smart card Flags failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
        JSON_REF_DEVICE_STATUS_CARD_AUTH_FLAG,
        JSON_REF_DEVICE_STATUS_CARD_PVR_AUTH_FLAG)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for smartCardAuthFlag failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
        JSON_REF_DEVICE_STATUS_CARD_AUTH_FLAG_VALUE,
        pvr_authorization_flag)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for value failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject failed"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetSmartCardAuthorizationFlagsAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp,
                                         JSON_REF_DEVICE_STATUS_CARD_FLAGS)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for Smart card Flags failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartArray failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = GetPvrAuthorizedStatusAndFrameJson(json_resp)))
    {
        VWSS_LOG_ERROR(("GetPvrAuthorizedStatusAndFrameJson for getting PVR Authorization Flag failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndArray(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndArray failed"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_Ref_Devices_GetSmartCardInfo(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    SYSTEM_STATUS api_status = VWSS_API_STATUS_OK;
    UBYTE card_status = CA_CARD_INVALID;
    UBYTE card_status_str[CA_STB_MAX_DATA_LENGTH] = {0};
    ULONG card_id = 0;
    UBYTE card_id_checkdigit = 0;
    UBYTE temp_str[CA_STB_MAX_DATA_LENGTH] = {0};
    UBYTE actual_card_id_str[CA_STB_MAX_DATA_LENGTH] = {0};

    VWSS_LOG_FN_ENTRY();

    /*If the smart card interface is not there, then just omit this whole object */
    if (!SYSTEM_STATUS_IS_OK(api_status = ENGAPIVideoguardGetCardStatus(&card_status)))
    {
        VWSS_LOG_ERROR(("VWSS_Ref_Devices_GetSmartCardInfo : ENGAPIVideoguardGetCardStatus failed "));
    }
    else if (!SYSTEM_STATUS_IS_OK(api_status = MapCardStatusToVWSCardStatus(card_status, card_status_str)))
    {
        VWSS_LOG_ERROR(("MapCardStatusToVWSCardStatus failed "));
    }
    else
    {
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp,
                                         JSON_REF_DEVICE_STATUS_CARD_INFO)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem for Smart card Info failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject for Smart card Info failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                JSON_REF_DEVICE_STATUS_CARD_IDENTIFIER, (const char *)"id1")))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed for card identifier"));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                JSON_REF_DEVICE_STATUS_CARD_STATUS, (const char *)card_status_str)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed for Card status "));
        }
        else if (!SYSTEM_STATUS_IS_OK(api_status =  VIDEOGUARD_GetSmartCardID(&card_id)))
        {
             VWSS_LOG_ERROR(("VIDEOGUARD_GetSmartCardID Failed "));
        }
        else if (!SYSTEM_STATUS_IS_OK(api_status = VIDEOGUARD_GetSmartCardIDCheckDigit(&card_id_checkdigit)))
        {
             VWSS_LOG_ERROR(("VIDEOGUARD_GetSmartCardID Failed "));
        }
        else
        {
            /* Appending card id with card_id_checkdigit*/
            snprintf((char *)temp_str, CA_STB_MAX_DATA_LENGTH, "%ld%d", card_id, card_id_checkdigit);

/* Card Id must be displayed in SMART_CARD_ID_MAX_LENGTH characters, so prefixing Card Id with ZERO's */
            snprintf((char *)actual_card_id_str, CA_STB_MAX_DATA_LENGTH, "%0*d%s",
                SMART_CARD_ID_MAX_LENGTH - strlen((const char*)temp_str), 0, temp_str);
            if (!SYSTEM_STATUS_IS_OK(VWS_Format_String_Property_To_JSON(json_resp,
                            JSON_REF_DEVICE_STATUS_CARD_ID, (const char *)actual_card_id_str)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed for cardId "));
            }
        }

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed for id / cardStatus"));
        }
        else
        {
            if (!SYSTEM_STATUS_IS_OK(GetSmartCardAuthorizationFlagsAndFrameJson(json_resp)))
            {
                VWSS_LOG_ERROR(("GetSmartCardAuthorizationFlagsAndFrameJson Failed"));
            }
            else if (!SYSTEM_STATUS_IS_OK(getCAErrorStatus(json_resp)))
            {
                VWSS_LOG_ERROR(("getCAErrorStatus Failed"));
            }
            /* Abort only if there is JSON error else continue */
            if (!SYSTEM_STATUS_IS_OK(status = GetCaPersonalBitsInfo(json_resp, &api_status)))
            {
                VWSS_LOG_ERROR(("GetCaPersonalBitsInfo Failed"));
            }
            else
            {
                status = VWS_JSON_EndObject(json_resp);
            }
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetDeviceStatusInfoAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = GetManagedDeviceInfo(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("Managed Device Info fails due to mandatory param missing"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = GetHdmiStatusAndFrameJson(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("GetHdmiStatusAndFrameJson failed "));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = GetBootLoaderInfoAndFrameJson(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("GetBootLoaderInfoAndFrameJson failed "));
    }
#ifdef FEATURE_IVG
    else if (!SYSTEM_STATUS_IS_OK(status = GetCustomerInfoAndFrameJson(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("GetCustomerInfoAndFrameJson failed "));
    }
#endif/*!FEATURE_IVG*/
#ifdef FEATURE_ACCOUNT_BALANCE
    else if (!SYSTEM_STATUS_IS_OK(status = GetAccountInfoAndFrameJson(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("GetAccountInfoAndFrameJson failed "));
    }
#endif/*!FEATURE_ACCOUNT_BALANCE*/
    else if (!SYSTEM_STATUS_IS_OK(status = GetSubscriptionInfo(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("GetSubscriptionInfo failed "));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = GetEmmCallbackDataAndFrameJson(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("GetEmmCallbackDataAndFrameJson failed "));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = GetStbDiagnosticsInfo(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("GetStbDiagnosticsInfo failed, status[%X]", status));
    }
#ifdef FEATURE_REPORT_STB_PUBLIC_IP
    else if (!SYSTEM_STATUS_IS_OK(status = GetReportNetworkStatusAndFrameJson(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("GetReportNetworkStatusAndFrameJson failed, status[%X]", status));
    }
#endif /* FEATURE_REPORT_STB_PUBLIC_IP */
    else{
#if !defined(ENABLE_IP_CLIENT_ONEWAY)
        GetEntryPointsInfoAndFrameJson(ctx, VWSS_QUERY_CURRENT_ENTRY_POINT_INFO);
#endif/*!ENABLE_IP_CLIENT_ONEWAY*/
        GetNetworkInfoAndFrameJson(&ctx->json_resp);
        VWSS_Ref_Devices_GetSmartCardInfo(&ctx->json_resp);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}


static SYSTEM_STATUS EmmEcmLkctProcessDataAndFrameJson(VWS_JSON_Context_t *json_resp,
                                                            ULONG in_buffer_size,
                                                            const char *prop_name,
                                                            EXT_DIAG_PARAMETER_TYPE diag_param_type)
{
    SYSTEM_STATUS    status = VWSS_API_STATUS_ERROR;
    STATUS           int_status = ERROR;
    UBYTE            *info_buffer = NULL;
    UBYTE            *info_fmtbuffer = NULL;
    ULONG            buffer_size = in_buffer_size;
    /* Make output bufer 4 times because we split the input buffer into two hexa bytes string
        and also add spaces for readibility in the formatted buffer */
    ULONG            fmt_buffer_size = ( FOUR_TIMES * in_buffer_size);
    ULONG            final_buffer_size = 0;
    ULONG            buffer_index = 0;
    const char       *empty_string = "";

    VWSS_LOG_FN_ENTRY();

    VWSS_LOG_INFO((" EmmEcmLkctProcessDataAndFrameJson prop_name = %s and diag_param_type = %u",
                    prop_name,diag_param_type));
    /* info_buffer is the buffer used to get the data on which processing will be done */
    info_buffer = (UBYTE *)VWS_alloc(buffer_size);
    if (NULL != info_buffer)
    {
        if (EOK == memset_s(info_buffer, buffer_size, 0, buffer_size))
        {
            /* info_fmtbuffer is the buffer on which the processed and formatted data will be stored */
            info_fmtbuffer = (UBYTE *)VWS_alloc(fmt_buffer_size);
            if (NULL != info_fmtbuffer)
            {
                if (EOK == memset_s(info_fmtbuffer, fmt_buffer_size, 0, fmt_buffer_size))
                {
                    int_status = ENGAPIVideoguardReadExtDiagData(diag_param_type, info_buffer, &buffer_size);
                    if ((OK == int_status) && (0 != buffer_size))
                    {
                        for (buffer_index= 0; buffer_index < buffer_size; buffer_index ++)
                        {
                            /*  put a new line for start of every row of data and move buffer forward by 1 byte */
                            if ( 0 == ((buffer_index + 1) % NO_OF_ENTRIES_IN_ONE_ROW))
                            {
                                *(info_fmtbuffer++) = NEW_LINE;
                                final_buffer_size += 1;
                            }
                            /* Convert the Byte of Data into two bytes of Hexa String and move the buffer 2 bytes forward */
                            Convert_Bytetoa(*(info_buffer + buffer_index),  info_fmtbuffer, HEX_BASE);
                            VWSS_LOG_INFO((" buffer_size=%u and final_buffer_size = %u ",buffer_size,final_buffer_size));
                            info_fmtbuffer += 2;
                            final_buffer_size += 2;
                            /* Put an Empty space for readibility and move forward by 1 byte */
                            *(info_fmtbuffer++) = EMPTY_SPACE;
                            final_buffer_size += 1;
                            VWSS_LOG_INFO((" buffer_size=%u and final_buffer_size = %u  ",buffer_size,final_buffer_size));
                            VWSS_LOG_INFO((" Buffer Index= %u and Buffer value = [0x%x] ",
                                            buffer_index,*(info_buffer + buffer_index)));
                        }
                        VWSS_LOG_INFO(("ENGAPIVideoguardReadExtDiagData success buffer_size = %d", buffer_size));
                        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(
                                json_resp, prop_name, info_fmtbuffer)))
                        {
                            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed %d for %s",
                                status, prop_name));
                        }
                        else
                        {
                            VWSS_LOG_INFO(("EmmEcmLkctProcessDataAndFrameJson success"));
                        }
                    }
                    else
                    {
                        VWSS_LOG_ERROR(("ENGAPIVideoguardReadExtDiagData()fail int_status= 0x%x and buffer_size = %d",
                                         int_status, buffer_size));
                     /* Put an empty string */
                        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(
                                json_resp, prop_name, empty_string)))
                        {
                            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed %d for %s",
                                status, prop_name));
                        }
                        else
                        {
                            VWSS_LOG_INFO(("EmmEcmLkctProcessDataAndFrameJson able to put empty string"));
                        }
                    }
                    VWS_free(info_fmtbuffer);
                    info_fmtbuffer = NULL;
                }
                else
                {
                    VWSS_LOG_ERROR(("memset_s failed for info_fmtbuffer"));
                }
            }
            else
            {
                VWSS_LOG_ERROR(("VWS_alloc Failed for info_fmtbuffer in EmmEcmLkctProcessDataAndFrameJson"));
            }
            VWS_free(info_buffer);
            info_buffer = NULL;
        }
        else
        {
            VWSS_LOG_ERROR(("memset_s failed for info_buffer"));
        }
    }
    else
    {
        VWSS_LOG_ERROR(("VWS_alloc Failed for info_buffer in EmmEcmLkctProcessDataAndFrameJson"));
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static void Convert_Bytetoa(UBYTE number, UBYTE *buf, UBYTE base)
{
    UBYTE               new_num         = number            ;
    UBYTE               char_count      = 1                 ;
    BOOLEAN             is_single_digit  = FALSE;

    while (new_num >= base)
    {
        new_num = new_num/base;
        ++char_count;
    }

    if(char_count == 1)
    {
        is_single_digit = TRUE;
    }
    new_num = number;

    buf[char_count] = 0x00;
    while (char_count != 0)
    {
        if ((base > 10) && ((new_num%base) > 9))
        {
            buf[--char_count] = (UBYTE)(new_num%base) - 10 + 'A';
        }
        else
        {
            buf[--char_count] = (UBYTE)(new_num%base) + '0';
        }
        new_num = new_num / base;
    }
    /* If single digit prepend the data with "0"   */
    if (is_single_digit)
    {
        buf[char_count + 1]= buf[char_count];
        buf[char_count] = '0';

    }
    return;
}



static SYSTEM_STATUS SrvBlkOppvTblPpvSrvAreaABCFrameJson(VWS_JSON_Context_t *json_resp,
                                                                ULONG in_buffer_size,
                                                                ULONG num_blocks,
                                                                const char *prop_name,
                                                                ULONG request_type)
{
    SYSTEM_STATUS   status = VWSS_API_STATUS_ERROR;
    STATUS          int_status = ERROR;
    UBYTE           *blk_buffer = NULL;
    UBYTE           *blk_fmtbuffer = NULL;
    UBYTE           *blk_fmtbuffer_st_addr = NULL;
    UBYTE           *final_buf_ptr = NULL;
    ULONG           blk_buffersize = in_buffer_size;
    /* Make output bufer 4 times because we split the input buffer into two hexa bytes string
        and also add spaces for readibility in the formatted buffer */
    ULONG           full_buffer_size = ( FOUR_TIMES * num_blocks * in_buffer_size);
    ULONG           final_buffer_size = 0;
    UBYTE           block_num = 0;
    USHORT          buffer_index = 0;
    const char      *empty_string = "";

    VWSS_LOG_FN_ENTRY();

    blk_buffer = (UBYTE *)VWS_alloc(blk_buffersize);
    if (NULL != blk_buffer)
    {
        blk_fmtbuffer = (UBYTE *)VWS_alloc(full_buffer_size);
        if (NULL != blk_fmtbuffer )
        {
            VWSS_LOG_INFO((" blk_buffersize=%u and full_buffer_size = %u  blk_buffer = %p and blk_fmtbuffer = %p ",
                            blk_buffersize,full_buffer_size, blk_buffer,blk_fmtbuffer));
            /* Store the start address of processed and formatted data buffer */
            blk_fmtbuffer_st_addr = blk_fmtbuffer;
            if (EOK == memset_s(blk_fmtbuffer, full_buffer_size, 0, full_buffer_size))
            {
                for (block_num = 0; block_num < num_blocks; block_num++)
                {
                    blk_buffersize = in_buffer_size;
                    if (EOK == memset_s(blk_buffer, blk_buffersize, 0, blk_buffersize))
                    {
                        switch (request_type)
                        {
                            case DEVICE_STATUS_CA_DIAGNOSTICS_SERVICE_BLOCK_INDICATOR:
                            int_status = ENGAPIVideoguardGetServiceBitmapBlock(block_num,
                                                            blk_buffer, &blk_buffersize);
                            break;

                            case DEVICE_STATUS_CA_DIAGNOSTICS_OPPV_TABLE_INDICATOR:
                            int_status = ENGAPIVideoguardGetOPPVTable(block_num, blk_buffer,
                                                                        &blk_buffersize);
                            break;

                            case DEVICE_STATUS_CA_DIAGNOSTICS_PPV_SERVICE_INDICATOR:
                            int_status = ENGAPIVideoguardGetPPVSeries(block_num, blk_buffer,
                                                                        &blk_buffersize);
                            break;

                            case DEVICE_STATUS_CA_DIAGNOSTICS_AREA_ABC_INDICATOR:
                            int_status = ENGAPIVideoguardReadCARegionBlock(block_num, blk_buffer);
                            break;

                            default:
                            int_status = ERROR;
                            break;
                        }
                        VWSS_LOG_INFO(("int_status = %u and blk_buffersize = %u  ", int_status ,
                                                                                blk_buffersize));
                        if ((OK == int_status)&& (0 != blk_buffersize))
                        {
                            VWSS_LOG_INFO(("success and  blk_buffersize=%u", blk_buffersize));
                            /* Put the Block Number and then move 2 bytes forward */
                            Convert_Bytetoa(block_num, blk_fmtbuffer, HEX_BASE);
                            VWSS_LOG_INFO(("block_num=%u and blk_fmtbuffer = %s",block_num,blk_fmtbuffer));
                            blk_fmtbuffer += 2;
                            final_buffer_size += 2;
                            VWSS_LOG_INFO((" blk_buffersize=%u and final_buffer_size = %u ",
                                            blk_buffersize,final_buffer_size));
                            /* Put the Block starting Delimiter and then move 1 byte forward */
                            *(blk_fmtbuffer++) = BLOCK_START_INDICATOR;
                            VWSS_LOG_INFO(("block_num=%u and blk_fmtbuffer = %s",block_num,blk_fmtbuffer));
                            final_buffer_size += 1;
                            VWSS_LOG_INFO((" blk_buffersize=%u and final_buffer_size = %u",
                                            blk_buffersize,final_buffer_size));
                            /* Put empty space for readibility and move one byte forward */
                            *(blk_fmtbuffer++) = EMPTY_SPACE;
                            VWSS_LOG_INFO(("block_num=%u and blk_fmtbuffer = %s",block_num,blk_fmtbuffer));
                            final_buffer_size += 1;
                            VWSS_LOG_INFO((" blk_buffersize=%u and final_buffer_size = %u  ",
                                            blk_buffersize,final_buffer_size));

                            for (buffer_index= 0; buffer_index < blk_buffersize; buffer_index ++)
                            {
                                /*  put a new line and move buffer forward by 1 byte */
                                if ( 0 == ((buffer_index+1) % NO_OF_ENTRIES_IN_ONE_ROW))
                                {
                                    *(blk_fmtbuffer++) = NEW_LINE;
                                    final_buffer_size += 1;
                                }
                                /* Convert the Byte into two bytes of Hex String and move forward 2 bytes */
                                Convert_Bytetoa(*(blk_buffer + buffer_index),  blk_fmtbuffer, HEX_BASE);
                                VWSS_LOG_INFO((" blk_buffersize=%u and final_buffer_size = %u",
                                               blk_buffersize,final_buffer_size));
                                blk_fmtbuffer += 2;  /* Move 2 Bytes forward */
                                final_buffer_size += 2;
                                VWSS_LOG_INFO((" blk_buffersize=%u and final_buffer_size = %u",
                                                blk_buffersize,final_buffer_size));
                                /* Put an Empty space and move forward by 1 byte */
                                *(blk_fmtbuffer++) = EMPTY_SPACE;
                                final_buffer_size += 1;
                                VWSS_LOG_INFO((" blk_buffersize=%u and final_buffer_size = %u",
                                                blk_buffersize,final_buffer_size));
                                VWSS_LOG_INFO((" Buffer Index= %u and Buffer value = [0x%x]",
                                               buffer_index,*(blk_buffer + buffer_index)));
                            }
                            VWSS_LOG_INFO((" blk_buffersize=%u and final_buffer_size = %u",
                                            blk_buffersize,final_buffer_size));
                            /* Put one new line between each block. Other than for the last Block */
                            if (block_num != (num_blocks -1))
                            {
                                *(blk_fmtbuffer++) = NEW_LINE;
                                final_buffer_size += 1;
                                VWSS_LOG_INFO((" blk_buffersize=%u and final_buffer_size = %u ",
                                                blk_buffersize,final_buffer_size));
                                VWSS_LOG_INFO(("Success block_num = %d and   and final_buffer_size = %d",
                                                block_num,  final_buffer_size));
                            }
                        }
                        else
                        {
                            VWSS_LOG_INFO(("ENG API Failed %d block_num= %d and blk_buffersize=%d final_buffer_size = %d",
                                            int_status,block_num, blk_buffersize,
                                final_buffer_size));
                        }
                    }
                    else
                    {
                        VWSS_LOG_ERROR(("memset_s failed for blk_buffer"));
                        int_status = ERROR;
                    }
                }

                if ((OK == int_status) && (0 != final_buffer_size))
                {
                    final_buf_ptr = blk_fmtbuffer_st_addr;
                }
                else
                {
                    final_buf_ptr = empty_string;
                }
                if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(
                            json_resp, prop_name, final_buf_ptr)))
                {
                        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed %d for %s",
                            status, prop_name));
                }
                else
                {
                        VWSS_LOG_INFO(("success in putting string"));
                }
                VWS_free(blk_fmtbuffer);
                blk_fmtbuffer = NULL;
            }
            else
            {
                VWSS_LOG_ERROR(("memset_s failed for blk_buffer"));
                int_status = ERROR;
            }
        }
        else
        {
            VWSS_LOG_ERROR(("VWS_alloc Failed for blk_buffer in "));
        }
        VWS_free(blk_buffer);
        blk_buffer = NULL;
    }
    else
    {
        VWSS_LOG_ERROR(("VWS_alloc Failed for blk_fmtbuffer "));
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetAreaABCDataAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS   status = VWSS_API_STATUS_ERROR;
    STATUS          int_status = ERROR;
    UBYTE           no_of_region_block = 0;
    UBYTE           region_block_size = 0;

    VWSS_LOG_FN_ENTRY();
    /* Get the Number of smart card regions and the size of smart card region */
    int_status = ENGAPIVideoguardGetCARegionBlockProperty(&no_of_region_block, &region_block_size);
    if ((int_status == OK) && (no_of_region_block > 0) && (region_block_size > 0))
    {
        VWSS_LOG_INFO(("No_of_region_block = %d and region_block_size = %d",
                     no_of_region_block, region_block_size));

        /* Restrict the number of regions as per requirements */
        no_of_region_block = (no_of_region_block > DEVICE_STATUS_CA_DIAGNOSTICS_MAX_SMARTCARD_AREA_SLOTS )
                              ? DEVICE_STATUS_CA_DIAGNOSTICS_MAX_SMARTCARD_AREA_SLOTS:no_of_region_block;

        status = SrvBlkOppvTblPpvSrvAreaABCFrameJson(json_resp,
                                            region_block_size,
                                            no_of_region_block,
                                            JSON_REF_DEVICE_STATUS_CA_DIAGNOSTICS_AREA_ABC,
                                            DEVICE_STATUS_CA_DIAGNOSTICS_AREA_ABC_INDICATOR);
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetDeviceStatusSDLMPackageInfoAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    SDLM_API_STATUS sdlm_status= SDLM_API_STATUS_OK;
    SDLM_PACKAGE_INFO packageinfo = {0};
    int app_index=0;
    int app_count=0;

    VWSS_LOG_FN_ENTRY();

    VWSS_LOG_INFO(("GetDeviceStatusSDLMPackageInfoAndFrameJson .."));

    sdlm_status = SDLM_API_Get_Package_Count(&app_count);
    if(sdlm_status != SDLM_API_STATUS_OK)
    {
        VWSS_LOG_ERROR(("SDLM_API_Get_Package_Count for package App Info Failed.."));
    }
    else if ((app_count <= 0) || (app_count > MAX_SDLM_PACKAGE_INFO))
    {
        VWSS_LOG_ERROR(("app count is less or greater than max value so Failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp,
                                                            JSON_REF_DEVICE_STATUS_APPS_DOWNLOAD_INFO)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for package App Info Failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartArray Failed.."));
    }
    else
    {
        VWSS_LOG_INFO((" packageinfo->apps_count=%d..",app_count));
        for (app_index = 0; app_index < app_count; app_index++)
        {
            if (EOK != memset_s((void *)&packageinfo, sizeof(SDLM_PACKAGE_INFO), 0, sizeof(SDLM_PACKAGE_INFO)))
            {
                VWSS_LOG_ERROR(("memset_s Failed.."));
                status = VWSS_API_STATUS_ERROR;
                break;
            }

            sdlm_status= SDLM_API_Get_Package_Info(app_index,&packageinfo);
            if(sdlm_status != SDLM_API_STATUS_OK)
            {
                VWSS_LOG_ERROR(("SDLM_API_Get_Package_Info Failed.."));
                status = VWSS_API_STATUS_ERROR;
                break;
            }
            else if (!SYSTEM_STATUS_IS_OK(status = FrameDeviceStatusDownloadedPkgInfoJson(&ctx->json_resp, &packageinfo)))
            {
                VWSS_LOG_ERROR(("FrameDeviceStatusDownloadedPkgInfoJson Failed.."));
                break;
            }
            else
            {
                VWSS_LOG_INFO(("FrameDeviceStatusDownloadedPkgInfoJson is success.."));
            }
        }
        if (SYSTEM_STATUS_IS_OK(status))
        {
            if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndArray(&ctx->json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_EndArray Failed.."));
            }
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

#ifdef FEATURE_REPORT_STB_PUBLIC_IP
/* Maps the engine's DIAGNOSTIC_STATUS enum onto the REST contract's 0/1/2 values */
static int32_t MapReportNetworkDiagStatusToInt(SBS_STATUS status)
{
    int32_t rest_status;

    switch (status)
    {
        case SBS_STATUS_SUCCESS:
            rest_status = 1;
            break;
        case SBS_STATUS_FAILED:
            rest_status = 2;
            break;
        case SBS_STATUS_INVALID:
        default:
            rest_status = 0;
            break;
    }

    return rest_status;
}

/* epoch_timestamp of 0 means "never called"; leaves an empty ISO string in that case */
static SYSTEM_STATUS FormatReportNetworkTimeAndFrameJson(VWS_JSON_Context_t *json_resp, ULONG epoch_timestamp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    char           iso_time[VWS_TEMP_STRING_LENGTH_32B] = {0};
    time_t         epoch_time = (time_t)epoch_timestamp;
    struct tm      utc_tm = {0};

    VWSS_LOG_FN_ENTRY();

    if ((epoch_timestamp != 0) && (gmtime_r(&epoch_time, &utc_tm) != NULL))
    {
        (void)strftime(iso_time, sizeof(iso_time), "%Y-%m-%dT%H:%M:%SZ", &utc_tm);
    }

    if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                             JSON_REF_DEVICE_STATUS_REPORT_NW_LAST_REPORT_TIME, iso_time)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for lastReportTime failed.."));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetReportNetworkStatusAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    REPORT_NETWORK_STATUS_RESULT  diagnostics = {0};

    VWSS_LOG_FN_ENTRY();

    ENGAPISubscrMgmtGetReportNetworkStatusResult(&diagnostics);

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, REF_DEVICES_DEVICE_STATUS_REPORT_NETWORK_STATUS)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for reportNetworkStatus failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject for reportNetworkStatus failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = FormatReportNetworkTimeAndFrameJson(json_resp, diagnostics.timestamp)))
    {
        VWSS_LOG_ERROR(("FormatReportNetworkTimeAndFrameJson for lastReportTime failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Int32_Property_To_JSON(json_resp,
                                  JSON_REF_DEVICE_STATUS_REPORT_NW_LAST_REPORT_STATUS,
                                  MapReportNetworkDiagStatusToInt(diagnostics.status))))
    {
        VWSS_LOG_ERROR(("VWS_Format_Int32_Property_To_JSON for lastReportStatus failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                                  JSON_REF_DEVICE_STATUS_REPORT_NW_LAST_ERROR_CODE,
                                  (const char *)diagnostics.error_code)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for lastReportErrorCode failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject for reportNetworkStatus failed.."));
    }
    else
    {
        VWSS_LOG_INFO(("GetReportNetworkStatusAndFrameJson success"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}
#endif /* FEATURE_REPORT_STB_PUBLIC_IP */

static SYSTEM_STATUS GetAdDiagnosticsAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS   status = VWSS_API_STATUS_ERROR;
    STATUS          int_status = ERROR;
    UBYTE            *info_buffer = NULL;
    ULONG             buffer_size = VWS_TEMP_STRING_LENGTH_2048B * 6;
    const char      *empty_string = "";
    UBYTE           *final_buf_ptr = NULL;

    VWSS_LOG_FN_ENTRY();
/* BEGIN_FEATURE_IRIS_CLIENT | BEGIN_FEATURE_DAI_SDK */
            /* PURPOSE: To fetch IRIS related Diagnostics information from Appengine */
#if defined(FEATURE_IRIS_CLIENT) || defined(FEATURE_DAI_SDK)
    info_buffer = (UBYTE *)VWS_alloc(buffer_size);
    if (NULL != info_buffer)
    {
        if (EOK == memset_s(info_buffer, buffer_size, 0, buffer_size))
        {
            VWSS_LOG_INFO(("ADSUBST_GetDiagnosticsInfo() for type:%d ",ctx->query_params.ad_diag_params.type));
            int_status = ADSUBST_GetDiagnosticsInfo(ctx->query_params.ad_diag_params.type, buffer_size, info_buffer);
            if (OK == int_status)
            {
                final_buf_ptr = info_buffer;
                VWSS_LOG_INFO(("ADSUBST_GetDiagnosticsInfo() success in GetAdDiagnosticsAndFrameJson"));
            }
            else
            {
                final_buf_ptr = empty_string;
                VWSS_LOG_ERROR(("ADSUBST_GetDiagnosticsInfo() fail in GetAdDiagnosticsAndFrameJson int_status= 0x%x ",
                              int_status));
            }
        }
        else
        {
            final_buf_ptr = empty_string;
            VWSS_LOG_ERROR((" memset_s failed for ad diag buffer"));
        }
    }

    if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(
                             &ctx->json_resp, ctx->query_params.ad_diag_params.type_string, final_buf_ptr)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed %d for %s",
                        status, ctx->query_params.ad_diag_params.type_string));
    }
    else
    {
        VWSS_LOG_INFO(("success in putting string"));
        VWSS_LOG_INFO(("ADSUBST_GetDiagnosticsInfo() for type:%s ",ctx->query_params.ad_diag_params.type_string));
    }

    if(NULL != info_buffer)
    {
        VWS_free(info_buffer);
        info_buffer = NULL;
    } /* END_FEATURE_IRIS_CLIENT | END_FEATURE_DAI_SDK */
#else
    VWSS_LOG_ERROR((" DAI Feature Not enabled "));
#endif
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetZipCodeDataAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS   status = VWSS_API_STATUS_ERROR;
    STATUS          int_status = ERROR;
    UBYTE           zipcode_buffer[VWS_TEMP_STRING_LENGTH_16B] = {0};
    const char      *empty_string = "";
    UBYTE           *final_buf_ptr = NULL;

    VWSS_LOG_FN_ENTRY();
    if (EOK == memset_s(zipcode_buffer, sizeof(zipcode_buffer), 0, sizeof(zipcode_buffer)))
    {
        int_status = ENGAPIVideoguardGetZipCode(zipcode_buffer);
        if (OK == int_status)
        {
            final_buf_ptr = zipcode_buffer;
            VWSS_LOG_INFO(("ENGAPIVideoguardGetZipCode() success in GetZipCodeDataAndFrameJson"));
        }
        else
        {
            final_buf_ptr = empty_string;
            VWSS_LOG_ERROR(("ENGAPIVideoguardGetZipCode() fail in GetZipCodeDataAndFrameJson int_status= 0x%x ",
                          int_status));
        }
    }
    else
    {
        final_buf_ptr = empty_string;
        VWSS_LOG_ERROR((" memset_s failed for zipcode_buffer"));
    }

    if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(
                             json_resp, JSON_REF_DEVICE_STATUS_CA_DIAGNOSTICS_ZIPCODE, final_buf_ptr)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed %d for %s",
                        status, JSON_REF_DEVICE_STATUS_CA_DIAGNOSTICS_ZIPCODE));
    }
    else
    {
            VWSS_LOG_INFO(("success in putting string"));
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetBATIDAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS   status = VWSS_API_STATUS_OK;
    STATUS          int_status = ERROR;
    USHORT          bouquet_id = 0;
    UBYTE           bouquet_value[CA_STB_MAX_DATA_LENGTH] = {0};
    const char      *empty_string = "";
    UBYTE           *final_buf_ptr = NULL;

    VWSS_LOG_FN_ENTRY();

    int_status =  ENGAPIVideoguardGetBouquetID(&bouquet_id);

    if (OK == int_status)
    {
        final_buf_ptr = bouquet_value;
        sprintf((char *)bouquet_value, "0x%x", bouquet_id);
        VWSS_LOG_INFO(("Bouquet is %s ", bouquet_value));
    }
    else
    {
        final_buf_ptr = empty_string;
        VWSS_LOG_ERROR(("ENGAPIVideoguardGetBouquetID Failed with status=%d ",int_status ));
    }

    if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_STATUS_CA_DIAGNOSTICS_BOUQUET_ID, (const char *)final_buf_ptr)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed for Bouquet ID "));
    }
    else
    {
        VWSS_LOG_INFO(("success in putting string"));
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}



static SYSTEM_STATUS GetDeviceStatusCaDiagnosticsAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = GetCASTBIDAndFrameJson(&ctx->json_resp,
                                         JSON_REF_DEVICE_STATUS_CA_DIAGNOSTICS_STB_LABEL)))
    {
        VWSS_LOG_ERROR(("GetCASTBIDAndFrameJson Failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = EmmEcmLkctProcessDataAndFrameJson(&ctx->json_resp,
                                      VWS_TEMP_STRING_LENGTH_256B,
                                      JSON_REF_DEVICE_STATUS_CA_DIAGNOSTICS_EMM_PROCESSING_DATA,
                                      DIAG_EMM_ACQUISITION_CONTROL)))
    {
        VWSS_LOG_ERROR(("EmmEcmLkctProcessDataAndFrameJson failed for EMM "));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = EmmEcmLkctProcessDataAndFrameJson(&ctx->json_resp,
                                      VWS_TEMP_STRING_LENGTH_256B,
                                      JSON_REF_DEVICE_STATUS_CA_DIAGNOSTICS_ECM_PROCESSING_DATA,
                                      DIAG_ECM_ACQUISITION_CONTROL)))
    {
        VWSS_LOG_ERROR(("EmmEcmLkctProcessDataAndFrameJson failed for ECM "));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = EmmEcmLkctProcessDataAndFrameJson(&ctx->json_resp,
                                      VWS_TEMP_STRING_LENGTH_256B,
                                      JSON_REF_DEVICE_STATUS_CA_DIAGNOSTICS_LKCT,
                                      DIAG_CARD_TIME_CONTROL)))
    {
        VWSS_LOG_ERROR(("EmmEcmLkctProcessDataAndFrameJson failed for LKCT "));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = GetZipCodeDataAndFrameJson(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("GetZipCodeDataAndFrameJson failed "));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = GetBATIDAndFrameJson(&ctx->json_resp)))

    {
        VWSS_LOG_ERROR(("GetBATIDAndFrameJson failed "));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = SrvBlkOppvTblPpvSrvAreaABCFrameJson(&ctx->json_resp,
                                            VWS_TEMP_STRING_LENGTH_256B,
                                            DEVICE_STATUS_CA_DIAGNOSTICS_MAX_SERVICE_BLOCK_SLOTS,
                                            JSON_REF_DEVICE_STATUS_CA_DIAGNOSTICS_SERVICEBLOCK,
                                            DEVICE_STATUS_CA_DIAGNOSTICS_SERVICE_BLOCK_INDICATOR)))
    {
        VWSS_LOG_ERROR(("SrvBlkOppvTblPpvSrvAreaABCFrameJson failed for Service Block "));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = SrvBlkOppvTblPpvSrvAreaABCFrameJson(&ctx->json_resp,
                                            VWS_TEMP_STRING_LENGTH_256B,
                                            DEVICE_STATUS_CA_DIAGNOSTICS_MAX_OPPV_TABLE_SLOTS,
                                            JSON_REF_DEVICE_STATUS_CA_DIAGNOSTICS_OPPVTABLE,
                                            DEVICE_STATUS_CA_DIAGNOSTICS_OPPV_TABLE_INDICATOR)))
    {
        VWSS_LOG_ERROR(("SrvBlkOppvTblPpvSrvAreaABCFrameJson failed for Oppv Table "));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = SrvBlkOppvTblPpvSrvAreaABCFrameJson(&ctx->json_resp,
                                            VWS_TEMP_STRING_LENGTH_256B,
                                            DEVICE_STATUS_CA_DIAGNOSTICS_MAX_PPV_SERVICE_SLOTS,
                                            JSON_REF_DEVICE_STATUS_CA_DIAGNOSTICS_PPVSERVICE,
                                            DEVICE_STATUS_CA_DIAGNOSTICS_PPV_SERVICE_INDICATOR)))
    {
        VWSS_LOG_ERROR(("SrvBlkOppvTblPpvSrvAreaABCFrameJson failed for PPV Service "));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = GetAreaABCDataAndFrameJson(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("GetAreaABCDataAndFrameJson failed "));
    }
    else
    {
        VWSS_LOG_INFO(("GetDeviceStatusCaDiagnosticsAndFrameJson Success "));
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}


static SYSTEM_STATUS FrameDeviceStatusDownloadedPkgInfoJson(VWS_JSON_Context_t *json_resp,
                                                    SDLM_PACKAGE_INFO *packageinfo)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();
    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, NULL)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for OTT App Info Failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject Failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_STATUS_APPS_DOWNLOAD_NAME, (const char *)packageinfo->package_name)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for OTT App Name Failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_STATUS_APPS_DOWNLOAD_VERSION, (const char *)packageinfo->package_version)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for OTT App Verion Failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject Failed.."));
    }
    else
    {
        VWSS_LOG_INFO(("Successfully Json Created.."));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetDeviceStatusOTTAppsInfoAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
    UBYTE ottapp_count = 0;
    UBYTE ottapp_index = 0;
    PREINTOTTAPPS_DIAG_INFO ottapp_diag_info = {{0}};
    UBYTE ottapp_prov_info[ENG_MAX_SIZE_PROV_STATUS_INFO] = {0};
#endif

    VWSS_LOG_FN_ENTRY();

#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
    /* If the OTT App Count is zero, then just omit this whole object */
    if (OK != ENGAPIDiagnosticsGetPreIntOTTAppCount(&ottapp_count))
    {
        VWSS_LOG_ERROR(("ENGAPIDiagnosticsGetPreIntOTTAppCount Failed.."));
    }
    else if ((0 == ottapp_count) || (ottapp_count > EPGE_MAX_PRE_INT_OTT_APPLICATION))
    {
        VWSS_LOG_ERROR(("Invalid OTT App Count"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp,
                                                            JSON_REF_DEVICE_STATUS_OTT_APP_INFO)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for OTT App Info Failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartArray Failed.."));
    }
    else
    {
        for (ottapp_index = 0; ottapp_index < ottapp_count; ottapp_index++)
        {
            if (EOK != memset_s((void *)&ottapp_diag_info, sizeof(ottapp_diag_info), 0, sizeof(ottapp_diag_info)))
            {
                VWSS_LOG_ERROR(("memset_s Failed.."));
            }
            else if (OK != ENGAPIDiagnosticsGetPreIntOTTAppInfo(ottapp_index, &ottapp_diag_info))
            {
                VWSS_LOG_ERROR(("ENGAPIDiagnosticsGetPreIntOTTAppInfo Failed.."));
            }
#ifdef FEATURE_PROVISION_SUPPORT
            else if (OK != ENGAPIDiagnosticsGetPreIntOTTAppProvStatus(ottapp_diag_info.app_name, ottapp_prov_info))
            {
                VWSS_LOG_ERROR(("ENGAPIDiagnosticsGetPreIntOTTAppInfo Failed.."));
            }
#endif
            else
            {
                if (!SYSTEM_STATUS_IS_OK(status = FrameDeviceStatusOTTAppInfoJson(&ctx->json_resp, ottapp_diag_info, ottapp_prov_info)))
                {
                    VWSS_LOG_ERROR(("FillDeviceStatusOTTAppInfo Failed.."));
                    break;
                }
            }
        }

        if (SYSTEM_STATUS_IS_OK(status))
        {
            if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndArray(&ctx->json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_EndArray Failed.."));
            }
        }
    }
#else
    VWSS_LOG_ERROR(("FEATURE_PRE_INTEGRATED_OTT_APPS is disabled"));
    status = VWSS_API_STATUS_FORBIDDEN_NOT_SUPPORTED;
#endif

    VWSS_LOG_FN_EXIT(status);
    return status;
}

#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
static SYSTEM_STATUS FrameOTTAppAuxInfoObject(VWS_JSON_Context_t *json_resp,
                                                    UBYTE* item_name, UBYTE *item_value)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, NULL)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for OTT App Aux Info Failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject Failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_STATUS_OTT_APP_AUX_ITEM_KEY, (const char *)item_name)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for OTT App Name Failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_STATUS_OTT_APP_AUX_ITEM_VALUE, (const char *)item_value)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for OTT App Verion Failed.."));
    }
    else
    {
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject Failed.."));
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}
static SYSTEM_STATUS FrameOTTAppAuxInfoItems(VWS_JSON_Context_t *json_resp,
                                                    PREINTOTTAPPS_DIAG_INFO ottapp_diag_info, UBYTE *ottapp_prov_info)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    PREINTOTTAPPS_AUX_INFO_REQ_APP app_req = PREINTOTTAPPS_AUX_INFO_REQ_APP_INVALID;
    PREINTOTTAPPS_AUX_INFO aux_info = VWS_OTT_APP_NETFLIX_AUX_INFO_ITEMS_MAP;
    UBYTE aux_index = 0;
    UBYTE *p_meta_key = NULL;
    UBYTE *p_meta_value = NULL;
    char* p2str = NULL;
    rsize_t rem_token_len = VWS_TEMP_STRING_LENGTH_256B;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, JSON_REF_DEVICE_STATUS_OTT_APP_AUX_INFO)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for OTT App Aux Info Failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartArray Failed.."));
    }
    else
    {
        app_req = ENGAPIGetIdForAppFromAppName(ottapp_diag_info.app_name, ENG_MAX_PREINTOTTAPP_NAME_LENGTH);
        switch (app_req)
        {
            case PREINTOTTAPPS_AUX_INFO_REQ_APP_YOUTUBE:
            {
                /* As of now for youtube the auxinfo will be empty array "appAuxInfo": [], TBD while required */
                VWSS_LOG_ERROR(("OTTAppAuxInfo not available for YouTube"));
                status = VWSS_API_STATUS_OK;
            }
            break;

            case PREINTOTTAPPS_AUX_INFO_REQ_APP_AMAZON:
            {
                /* As of now for AmazonInstantVideo the auxinfo will be empty array "appAuxInfo": [], TBD while required */
                VWSS_LOG_ERROR(("OTTAppAuxInfo not available for AmazonInstantVideo"));
                status = VWSS_API_STATUS_OK;
            }
            break;

            case PREINTOTTAPPS_AUX_INFO_REQ_APP_NETFLIX:
            {
                if(aux_info.num_aux_items <= ENG_MAX_SIZE_OTT_APP_AUX_INFO)
                {
                    for(aux_index = 0; aux_index < aux_info.num_aux_items; aux_index++)
                    {
                        if(PREINTOTTAPPS_AUX_INFO_TYPE_NETFLIX_ESN == aux_info.aux_info_items[aux_index])
                        {
                            VWSS_LOG_INFO(("FrameOTTAppAuxInfoItems  app_metadata[%s]",ottapp_diag_info.app_metadata));
                            p_meta_key = (UBYTE*)strtok_s((char*)ottapp_diag_info.app_metadata, (rsize_t *)&rem_token_len,":", &p2str);
                            p_meta_value = (UBYTE*)strtok_s(NULL, (rsize_t *)&rem_token_len, ":", &p2str);
                            VWSS_LOG_INFO(("FrameOTTAppAuxInfoItems ESN p_meta_key[%s] p_meta_value[%s]",p_meta_key, p_meta_value));
                            /* As metadata value is not available, assigning the Not Available(macro) to ESN Json Payload*/
                            if (NULL == p_meta_value)
                            {
                                p_meta_value = (UBYTE*)OTTAPPS_METADATA_DEFAULT_VALUE;
                                VWSS_LOG_INFO(("FrameOTTAppAuxInfoItems ESN metadata value is Not Avialable"));
                            }
                            status = FrameOTTAppAuxInfoObject(json_resp, p_meta_key, p_meta_value);
                        }
                        else if(PREINTOTTAPPS_AUX_INFO_TYPE_PROV_STATUS == aux_info.aux_info_items[aux_index])
                        {
                            status = FrameOTTAppAuxInfoObject(json_resp, PREINTOTTAPPS_AUX_INFO_ITEM_KEY_PROV_STATUS, ottapp_prov_info);
                        }
                        else
                        {
                            VWSS_LOG_ERROR(("Invalid AUX_INFO_TYPE  defined"));
                            status = VWSS_API_STATUS_INVALID_PARAMETER;
                        }
                    }
                }
                else
                {
                    VWSS_LOG_ERROR(("OTTAppAuxInfo possible array boundary overrun, pls adjust ENG_MAX_SIZE_OTT_APP_AUX_INFO value"));
                    status = VWSS_API_STATUS_INVALID_PARAMETER;
                }
            }
            break;

            case PREINTOTTAPPS_AUX_INFO_REQ_APP_WPEBROWSER:
            {
                if (ottapp_diag_info.app_metadata[0])
                {
                    VWSS_LOG_INFO(("FrameOTTAppAuxInfoItems  app_metadata[%s]",ottapp_diag_info.app_metadata));
                    p_meta_key = (UBYTE*)strtok_s((char*)ottapp_diag_info.app_metadata, (rsize_t *)&rem_token_len,":", &p2str);
                    p_meta_value = (UBYTE*)strtok_s(NULL, (rsize_t *)&rem_token_len, ":", &p2str);
                    status = FrameOTTAppAuxInfoObject(json_resp, p_meta_key, p_meta_value);
                }
            }
            break;

            default:
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
        }
    }

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndArray(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndArray Failed.."));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}


static SYSTEM_STATUS FrameDeviceStatusOTTAppInfoJson(VWS_JSON_Context_t *json_resp,
                                                    PREINTOTTAPPS_DIAG_INFO ottapp_diag_info, UBYTE *ottapp_prov_info)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, NULL)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for OTT App Info Failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject Failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_STATUS_OTT_APP_NAME, (const char *)ottapp_diag_info.app_name)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for OTT App Name Failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_STATUS_OTT_APP_VERSION, (const char *)ottapp_diag_info.app_version)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for OTT App Verion Failed.."));
    }
    else
    {
        if (!SYSTEM_STATUS_IS_OK(status = FrameOTTAppAuxInfoItems(json_resp, ottapp_diag_info, ottapp_prov_info)))
        {
            VWSS_LOG_ERROR(("FrameDeviceStatusOTTAppAuxInfoJson Failed"));
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject Failed.."));
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}
#endif

static SYSTEM_STATUS MapEntryPointInfo(ENTRY_POINT_INFO *entry_point_info)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    if(!SYSTEM_STATUS_IS_OK(status = FindTransportStreamType(
            &(entry_point_info->delivery), (UBYTE *)entry_point_info->transport_stream_type)))
    {
        VWSS_LOG_ERROR(("Invalid TS type"));
    }
    else if (!(SYSTEM_STATUS_IS_OK(status = MapModulationType(
        entry_point_info->delivery.network.satellite.modulation,
        (UBYTE *)entry_point_info->modulation_type))))
    {
        VWSS_LOG_ERROR(("Invalid mod type"));
    }
    else if (!(SYSTEM_STATUS_IS_OK(status = MapModulationSystem(
        entry_point_info->delivery.network.satellite.modulation,
        (UBYTE *)entry_point_info->modulation_system))))
    {
        VWSS_LOG_ERROR(("Invalid mod system"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = MapLnbWestEastFlag(
        (SATELLITE_WEST_EAST_FLAG)entry_point_info->delivery.network.satellite.west_east_flag,
        (UBYTE *)entry_point_info->west_east_flag)))
    {
        VWSS_LOG_ERROR(("Invalid west east flag"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = MapPolarisation(
        (POLARISATION) entry_point_info->delivery.network.satellite.polarisation,
        (UBYTE *)entry_point_info->polarisation)))
    {
        VWSS_LOG_ERROR(("Invalid polarisation type"));
    }
    else if (!(SYSTEM_STATUS_IS_OK(status = MapRollOffFactor(
        entry_point_info->delivery.network.satellite.modulation,
        (UBYTE *)entry_point_info->roll_off_factor))))
    {
        VWSS_LOG_ERROR(("Invalid roll off factor"));
    }
    else if (!(SYSTEM_STATUS_IS_OK(status = MapFecInnerRate(
        (FEC_RATES)entry_point_info->delivery.network.satellite.FEC_inner,
        (UBYTE *)entry_point_info->fec_inner))))
    {
        VWSS_LOG_ERROR(("Invalid FEC inner rate"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS FrameTransportDeliveryInfoJson(ENTRY_POINT_INFO *entry_point_info,
    VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, JSON_REF_DEVICE_TS)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for transportStream failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject for transportStream failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_MOD_TYPE, (const char *)entry_point_info->modulation_type)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for modulation_type failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_MOD_SYSTEM, (const char *)entry_point_info->modulation_system)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for modulation_system failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_FREQ, (uint32_t)entry_point_info->delivery.network.satellite.frequency)))
    {
        VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for frequency failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_SYMBOL_RATE, (uint32_t)entry_point_info->delivery.network.satellite.symbol_rate)))
    {
        VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for symbol_rate failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_POLARISATION, (const char *)entry_point_info->polarisation)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for polarisation failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_WEST_EAST_FLAG, (const char *)entry_point_info->west_east_flag)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for west_east_flag failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_ORBITAL_POS, (uint32_t)entry_point_info->delivery.network.satellite.orbital_position)))
    {
        VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for orbital_position failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_ROLL_OF_FACTOR, (const char *)entry_point_info->roll_off_factor)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for roll_off_factor failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_FEC_INNER_RATE, (const char *)entry_point_info->fec_inner)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for fec_inner failed.."));
    }
    else
    {
        status = VWS_JSON_EndObject(json_resp);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetBootLoaderInfoAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    SYSTEM_STATUS api_status = VWSS_API_STATUS_OK;
    uint32_t entry_point_id = 0;
    ENTRY_POINT_INFO entry_point_info = {};

    VWSS_LOG_FN_ENTRY();

    if(EOK != memset_s((void *)&entry_point_info, sizeof(entry_point_info), 0, sizeof(entry_point_info)))
    {
        VWSS_LOG_ERROR(("FillSatEntryPointDetails memset_s failed "));
        status = VWSS_API_STATUS_ERROR;
    }
/* As Boot Loader Info is not mandatory param as per REF Schema, so ignoring the error */
    else if(OK != (api_status= APIGetDownloadDeliveryDesc(&entry_point_info.delivery)))
    {
        VWSS_LOG_INFO(("APIGetDownloadDeliveryDesc failed status[%d]",api_status));
    }
    else
    {
        if (!SYSTEM_STATUS_IS_OK(api_status = VWS_JSON_AddItem(json_resp,
                                            JSON_REF_DEVICE_BOOT_LOADER_ENTRY_POINT)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem for BootLoader Entry Point failed status[%d]",api_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(api_status = VWS_JSON_StartObject(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject for BootLoader Entry Point failed status[%d]",api_status));
        }
        else
        {
            /*As Boot Loader Info is not mandatory param as per REF Schema, so ignoring the error */
            if(!SYSTEM_STATUS_IS_OK(api_status = MapEntryPointInfo(&entry_point_info)))
            {
                VWSS_LOG_ERROR(("MapEntryPointInfo failed status[%d]",api_status));
            }
            else if (!SYSTEM_STATUS_IS_OK(api_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                    JSON_REF_DEVICE_ENTRY_POINT_ID, (uint32_t) entry_point_id)))
            {
                VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON \
                    for entry_point_id failed status[%d]",api_status));
            }
            else if (!SYSTEM_STATUS_IS_OK(api_status = VWS_Format_String_Property_To_JSON(json_resp,
                    JSON_REF_DEVICE_TS_TYPE, (const char*)entry_point_info.transport_stream_type)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON \
                    for ts type failed status[%d]",api_status));
            }
            else if (!SYSTEM_STATUS_IS_OK(api_status = VWS_Format_String_Property_To_JSON(json_resp,
                    JSON_REF_DEVICE_ENTRY_POINT_NAME, (const char *)"Editable Entry")))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON \
                    for point_name failed..status[%d]",api_status));
            }
            else if (!SYSTEM_STATUS_IS_OK(api_status = GetBootLoaderEntryPointFlagsAndFrameJson(json_resp)))
            {
                VWSS_LOG_ERROR(("Get Sattelite Entry Point Flags failed status[%d]",api_status));
            }
            else if (!SYSTEM_STATUS_IS_OK(api_status = FrameTransportDeliveryInfoJson(&entry_point_info, json_resp)))
            {
                VWSS_LOG_ERROR(("FrameTransportDeliveryInfoJson failed status[%d]",api_status));
            }

            status = VWS_JSON_EndObject(json_resp);
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetBootLoaderEntryPointFlagsAndFrameJson(
                                    VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    BOOLEAN is_default = FALSE;
    BOOLEAN is_editable = FALSE;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp,
                                        JSON_REF_DEVICE_BOOT_LOADER_ENTRY_POINT_FLAG)))
    {
        VWSS_LOG_ERROR(("Adding entry point flags failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartArray for entry point flags failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject for entry point flags failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Bool_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_ENTRY_POINT_IS_READ_ONLY, is_editable)))
    {
        VWSS_LOG_ERROR(("VWS_Format_Bool_Property_To_JSON for entry point flags failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Bool_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_ENTRY_POINT_IS_DEFAULT, is_default)))
    {
        VWSS_LOG_ERROR(("VWS_Format_Bool_Property_To_JSON for entry point flags failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject for entry point flags failed.."));
    }
    else
    {
        status = VWS_JSON_EndArray(json_resp);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetStbInfoAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    DIAGNOSTICS_HARDWARE hardware_diagnostics = {0};
    UBYTE prop_value[CA_STB_MAX_DATA_LENGTH] = {'\0'};

    VWSS_LOG_FN_ENTRY();
    if (OK != ENGAPIDiagnosticsGetHardwareDiagnostics(&hardware_diagnostics))
    {
        /*These fields are not mandatory. Don't fail the query if ENGAPI fails*/
        VWSS_LOG_INFO(("ENGAPIDiagnosticsGetHardwareDiagnostics failed "));
    }
    else
    {
        /* Manufacture ID */
        sprintf((char *)prop_value, "0x%x",hardware_diagnostics.manufacturerID);
        if (!SYSTEM_STATUS_IS_OK(status =
            VWS_Format_String_Property_To_JSON(json_resp,
               (const char *)JSON_REF_DEVICE_MANUFACTURE_ID, (const char *)prop_value)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed for manufacture ID "));
        }

        VWSS_LOG_INFO(("Stb manufacturerID: %s ",prop_value));

        /* MODEL ID */
        memset_s(prop_value, CA_STB_MAX_DATA_LENGTH, '\0', CA_STB_MAX_DATA_LENGTH);
        sprintf((char *)prop_value, "0x%x",hardware_diagnostics.STBModel);
        if (!SYSTEM_STATUS_IS_OK(status =
            VWS_Format_String_Property_To_JSON(json_resp,
               (const char *)JSON_REF_DEVICE_MODEL_ID, (const char *)prop_value)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed for model Id "));
        }

        VWSS_LOG_INFO(("Stb STBModel: %s ",prop_value));

        /* Hardware ID */
        memset_s(prop_value, CA_STB_MAX_DATA_LENGTH, '\0', CA_STB_MAX_DATA_LENGTH);
        sprintf((char *)prop_value, "0x%x",hardware_diagnostics.hardwareID);
        if (!SYSTEM_STATUS_IS_OK(status =
            VWS_Format_String_Property_To_JSON(json_resp,
                (const char *)JSON_REF_DEVICE_STB_HARDWARE_ID, (const char *)prop_value)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed for model "));
        }
        VWSS_LOG_INFO(("Stb hardwareID: %s ",prop_value));
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_INFO(("GetStbInfoAndFrameJson status 0x%x ",status));
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetCASTBIDAndFrameJson(VWS_JSON_Context_t *json_resp, const char *prop_name)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    UBYTE hexa_ca_stb_id[CA_STB_MAX_DATA_LENGTH] = {0};
    UBYTE temp_ca_stb_id[CA_STB_MAX_DATA_LENGTH] = {0};
    UBYTE stb_id[VWSS_HEX_BYTE_STRING_LEN + 1]={0};
    ULONG length = 0, idx = 0;

    VWSS_LOG_FN_ENTRY();

    if (OK != ENGAPIDiagnosticsGetCaStbId(temp_ca_stb_id, &length))
    {
        VWSS_LOG_ERROR(("GetCASTBIDAndFrameJson : ENGAPIDiagnosticsGetCaStbId failed "));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else
    {
        VWSS_LOG_INFO(("GetCASTBIDAndFrameJson length %d ",length));

        /* Each byte would be considered as 2 hexadecimal digits */
        length = (length < (CA_STB_MAX_DATA_LENGTH/VWSS_HEX_BYTE_STRING_LEN))?
            length:CA_STB_MAX_DATA_LENGTH/VWSS_HEX_BYTE_STRING_LEN;

        for (idx = 0; idx < length; idx++)
        {
             sprintf((char *)stb_id, "%02x",temp_ca_stb_id[idx]);
             APIStrCat(hexa_ca_stb_id, stb_id);
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
            prop_name, (const char *)hexa_ca_stb_id)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed for CA STB ID "));
        }
        else
        {
            status = VWSS_API_STATUS_OK;
            VWSS_LOG_INFO(("GetCASTBIDAndFrameJson: hexa_ca_stb_id %s",hexa_ca_stb_id));
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_Ref_Devices_GetChipIDAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    UBYTE chip_id[VWSS_HEX_BYTE_STRING_LEN + 1]={0};
    UBYTE hexa_ca_chip_id[CA_STB_MAX_DATA_LENGTH] = {0};
    UBYTE temp_ca_chip_id[CA_STB_MAX_DATA_LENGTH] = {0};
    ULONG idx=0, length = 0;

    VWSS_LOG_FN_ENTRY();

    if(OK != ENGAPIDiagnosticsGetCaChipId(temp_ca_chip_id, &length))
    {
        VWSS_LOG_ERROR(("VWSS_Ref_Devices_GetChipIDAndFrameJson : ENGAPIDiagnosticsGetCaChipId failed "));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else
    {
        VWSS_LOG_INFO(("VWSS_Ref_Devices_GetChipIDAndFrameJson length %d ",length));

        /* Each byte would be considered as 2 hexadecimal digits */
        length = (length < (CA_STB_MAX_DATA_LENGTH/VWSS_HEX_BYTE_STRING_LEN))?
            length:CA_STB_MAX_DATA_LENGTH/VWSS_HEX_BYTE_STRING_LEN;

        for (idx = 0; idx < length; idx++)
        {
             sprintf((char *)chip_id, "%02x",temp_ca_chip_id[idx]);
             APIStrCat(hexa_ca_chip_id, chip_id);
        }

        if (!SYSTEM_STATUS_IS_OK(status =
            VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_CHIP_ID, (const char *)hexa_ca_chip_id)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed for Chip ID "));
        }
        else
        {
            status = VWSS_API_STATUS_OK;
            VWSS_LOG_INFO(("GetCASTBIDAndFrameJson: hexa_ca_chip_id %s ",hexa_ca_chip_id));
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static void GetBouquetIDAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    USHORT bouquet_id;
    UBYTE bouquet_value[CA_STB_MAX_DATA_LENGTH] = {0};

    VWSS_LOG_FN_ENTRY();

    if (OK != ENGAPIVideoguardGetBouquetID(&bouquet_id))
    {
        /*These fields are not mandatory. Don't fail the query if ENGAPI fails*/
        VWSS_LOG_INFO(("GetBouquetIDAndFrameJson : VIDEOGUARD_GetBouquetID failed "));
    }
    else
    {
        sprintf((char *)bouquet_value, "0x%x", bouquet_id);
        VWSS_LOG_INFO(("Bouquet is %s ", bouquet_value));

        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_BOUQUET_ID, (const char *)bouquet_value)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed for Bouquet ID "));
        }
        else
        {
            VWSS_LOG_INFO(("GetBouquetIDAndFrameJson: bouquet_id %d ",bouquet_id));
        }
    }
    VWSS_LOG_FN_EXIT(0);
}

#ifdef FEATURE_HMC_NWMGR_SUPPORTED
static SYSTEM_STATUS GetDHCPServerInfoAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    HMC_NWMGR_STATE dhcp_state = HMC_NWMGR_STATE_UNDEFINED;
    UBYTE dhcp_state_str[VWS_TEMP_STRING_LENGTH_8B] = {'\0'};
    VWSS_LOG_FN_ENTRY();
    dhcp_state = ENGAPIHmcNwmgrGetState();
    if(!SYSTEM_STATUS_IS_OK(status = MapDHCPServerStatus(dhcp_state, dhcp_state_str)))
    {
       VWSS_LOG_ERROR(("MapDHCPServerStatus Failed for DHCP Server State"));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_DEVICES_SETTINGS_DHCP_SERVER_STATUS, (const char*)dhcp_state_str)))
    {
        VWSS_LOG_ERROR(("VWS_Format_Int32_Property_To_JSON Failed for network preferenceDHCP Server State "));
    }
    else
    {
        status = VWSS_API_STATUS_OK;
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}
static SYSTEM_STATUS MapDHCPServerStatus(HMC_NWMGR_STATE dhcp_state, UBYTE *dhcp_state_format_str)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    const char *dhcp_state_str = NULL;
    VWSS_LOG_FN_ENTRY();
    switch (dhcp_state)
    {
    case HMC_NWMGR_STATE_ONLINE:
         dhcp_state_str = JSON_REF_DHCP_STATE_OFF;
         break;
    case HMC_NWMGR_STATE_OFFLINE:
         dhcp_state_str = JSON_REF_DHCP_STATE_ON;
         break;
    case HMC_NWMGR_STATE_UNDEFINED:
         dhcp_state_str = JSON_REF_DHCP_STATE_UNDEF;
         break;
    default:
         VWSS_LOG_ERROR(("VWSS_API_STATUS_INTERNAL_SERVER_ERROR"));
         status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
         break;
    }
    if (dhcp_state_str)
    {
        if (ERR_IS_OK(strcpy_s((char *)dhcp_state_format_str, VWS_TEMP_STRING_LENGTH_8B, dhcp_state_str)))
            status = VWSS_API_STATUS_OK;
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}
#endif /*FEATURE_HMC_NWMGR_SUPPORTED*/

static SYSTEM_STATUS GetMulticastStatusAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    XCONNECTION        xconnection                          = XCONNECTION_INVALID;
    SYSTEM_STATUS      sys_status                           = VWSS_API_STATUS_OK;
    STREAM_TYPE        stream_type                          = STREAM_TYPE_NONE;
    TUNING_STATUS      tuning_status                        = TUNING_STATUS_NOT_LOCKED;
    IPADDRESS_AND_PORT ip_info                              = {0};
    DELIVERY_DESC      del_desc                             = {0};
    CONTEXT_ID         context_id                           = CONTEXT_ID_INVALID;
    XSTATUS            xstatus                              = XSTATUS_ERROR;
    STATUS             status                               = ERROR;
    UBYTE              multicast_status[MAX_STRING_LENG]    = {0};

    VWSS_LOG_FN_ENTRY();

    if (XSTATUS_OK != (xstatus = ENGAPIStreamStateGetCurrentDecoderInfo(&xconnection, &stream_type)))
    {
        VWSS_LOG_ERROR(("ENGAPIStreamStateGetCurrentDecoderInfo() failed, xstatus[%d]", xstatus));
    }

    VWSS_LOG_INFO(("stream_type[%d]", stream_type));

    /* TODO: SI_MULTICAST_STATUS should be based on NULL XCONNCTION presence & lock status */
    if (STREAM_TYPE_NONE == stream_type)
    {
        strcpy_s((char *)multicast_status, (rsize_t)MAX_STRING_LENG, (const char *)JSON_REF_DEVICE_ITEM_MULTICAST_UNAVAILABLE);
    }
    else
    {
        if (OK != (status = ENGAPIGetMulticastAddress((ULONG)IP_STREAM_TYPE_SI_DATA, (ULONG)XCONNTYPE_NULL_CONSUMER, &ip_info)))
        {
            VWSS_LOG_ERROR(("ENGAPIGetMulticastAddress() failed, status[0x%X]", status));
        }

        VWSS_LOG_INFO(("si_ip_type[%d] si_ip_address[0x%X]", ip_info.ipaddr.type, ip_info.ipaddr.address.IPv4_Address));

        if ((OK == status) && (IPV4_ADDRESS_TYPE == (uint32_t)ip_info.ipaddr.type) && (0L != ip_info.ipaddr.address.IPv4_Address))
        {
            strcpy_s((char *)multicast_status, (rsize_t)MAX_STRING_LENG, (const char *)JSON_REF_DEVICE_ITEM_MULTICAST_CONNECTED);
        }
        else
        {
            strcpy_s((char *)multicast_status, (rsize_t)MAX_STRING_LENG, (const char *)JSON_REF_DEVICE_ITEM_MULTICAST_DISCONNECTED);
        }
    }

    if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_ITEM_SI_MULTICAST_STATUS, (const char *)multicast_status)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON() failed for SI_MULTICAST_STATUS, sys_status[0x%X]", sys_status));
    }

    VWSS_LOG_INFO(("si_multicast_status[%s]", multicast_status));

    if (STREAM_TYPE_LIVE == stream_type)
    {
        if (OK != (status = ENGAPITransportStreamGetActiveDeliveryDescriptor(&del_desc)))
        {
            VWSS_LOG_ERROR(("ENGAPITransportStreamGetActiveDeliveryDescriptor() failed, status[0x%X]", status));
        }

        if (OK == (status = ENGAPIContextGetPrimaryContextID(&context_id)))
        {
            if (OK != (status = ENGAPITransportStreamGetContextCurrentTuningStatus(context_id, &tuning_status)))
            {
                VWSS_LOG_ERROR(("ENGAPITransportStreamGetContextCurrentTuningStatus() failed, status[0x%X]", status));
            }
        }
        else
        {
            VWSS_LOG_ERROR(("ENGAPIContextGetPrimaryContextID() failed, status[0x%X]", status));
        }

        VWSS_LOG_INFO(("delivery_tag[%d] tuning_status[%d]", del_desc.tag, tuning_status));

        if ((IP_DELIVERY_TAG == del_desc.tag) && (TUNING_STATUS_LOCKED == tuning_status))
        {
            strcpy_s((char *)multicast_status, (rsize_t)MAX_STRING_LENG, (const char *)JSON_REF_DEVICE_ITEM_MULTICAST_CONNECTED);
        }
        else
        {
            strcpy_s((char *)multicast_status, (rsize_t)MAX_STRING_LENG, (const char *)JSON_REF_DEVICE_ITEM_MULTICAST_DISCONNECTED);
        }
    }
    else
    {
        strcpy_s((char *)multicast_status, (rsize_t)MAX_STRING_LENG, (const char *)JSON_REF_DEVICE_ITEM_MULTICAST_UNAVAILABLE);
    }

    if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_ITEM_AV_MULTICAST_STATUS, (const char *)multicast_status)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON() failed for AV_MULTICAST_STATUS, sys_status[0x%X]", sys_status));
    }

    VWSS_LOG_INFO(("av_multicast_status[%s]", multicast_status));

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}

static SYSTEM_STATUS GetNetworkInfoForMulticastAndFrameJson(VWS_JSON_Context_t *json_resp)
{

    SYSTEM_STATUS sys_status = VWSS_API_STATUS_OK;
    UBYTE ip_address[MAX_IP_ADDR_LEN] = {'\0'};
    UBYTE temp_ip_address[MAX_IP_ADDR_LEN] = {'\0'};
    UBYTE ip_type[MAX_STRING_LENG] = {0};
    IPADDRESS_AND_PORT ipport = {{0}};
    PROVISION_INFORMATION provision_info = {{0}};

    VWSS_LOG_FN_ENTRY();

    if (OK == ENGAPIGetMulticastAddress(IP_STREAM_TYPE_AV, XCONNTYPE_LIVE_VIEWING,&ipport))
    {
      if ((uint32_t)ipport.ipaddr.type == IPV4_ADDRESS_TYPE)
      {
        ConvertIPv4AddrToByteArray(ipport.ipaddr.address.IPv4_Address,temp_ip_address);
        sprintf((char *)ip_address, "%d.%d.%d.%d", temp_ip_address[0], temp_ip_address[1],
                                             temp_ip_address[2], temp_ip_address[3]);
        if (!ERR_IS_OK(strncpy_s((char *)ip_type, MAX_STRING_LENG, JSON_REF_IPV4_STRING, strlen(JSON_REF_IPV4_STRING))))
        {
            VWSS_LOG_ERROR(("strncpy_s for ENGAPIGetMulticastAddress failed.."));
        }

        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_AddItem(json_resp,
                             JSON_REF_DEVICE_ITEM_IP_TUNED_MULTICAST_ADDRESSES_STR)))
        {
             VWSS_LOG_ERROR(("VWS_JSON_AddItem for GetNetworkInfoForMulticastAndFrameJson failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_StartArray(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartArray for GetNetworkInfoForMulticastAndFrameJson failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_StartObject(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject for GetNetworkInfoForMulticastAndFrameJson failed."));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_String_Property_To_JSON(json_resp,
                    JSON_REF_DEVICE_IP_ADDRESS,(const char *)ip_address)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed."));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_String_Property_To_JSON(json_resp,
                    JSON_REF_DEVICE_IP_TYPE,(const char *)ip_type)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed."));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_EndObject(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AVWS_JSON_EndObjectddItem failed."));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status =  VWS_JSON_EndArray(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndArray failed."));
        }
      }
    }
    else
    {
        VWSS_LOG_ERROR(("GetNetworkInfoForMulticastAndFrameJson failed for ENGAPIGetMulticastAddress "));
        sys_status = VWSS_API_STATUS_ERROR;
    }


    if (OK == ENGAPIIPGetIPProvisionInfo(CA_IP_GROUP_TAG_INFO , &provision_info))
    {
        if ( (uint32_t)provision_info.ip_info_list.addr_list[0].ipaddr.type == IPV4_ADDRESS_TYPE)
        {
            ConvertIPv4AddrToByteArray(provision_info.ip_info_list.addr_list[0].ipaddr.address.IPv4_Address,temp_ip_address);
            sprintf((char *)ip_address, "%d.%d.%d.%d", temp_ip_address[0], temp_ip_address[1],
                                            temp_ip_address[2], temp_ip_address[3]);
        if (!ERR_IS_OK(strncpy_s((char *)ip_type, MAX_STRING_LENG, JSON_REF_IPV4_STRING, strlen(JSON_REF_IPV4_STRING))))
        {
            VWSS_LOG_ERROR(("strncpy_s for GetNetworkInfoForMulticastAndFrameJson failed.."));

        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_AddItem(json_resp,
                             JSON_REF_DEVICE_ITEM_IP_EMM_MULTICAST_ADDRESSES_STR)))
        {
             VWSS_LOG_ERROR(("VWS_JSON_AddItem for GetNetworkInfoForMulticastAndFrameJson failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_StartArray(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartArray for GetNetworkInfoForMulticastAndFrameJson failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_StartObject(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem GetNetworkInfoForMulticastAndFrameJson failed."));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_String_Property_To_JSON(json_resp,
                    JSON_REF_DEVICE_IP_ADDRESS,(const char *)ip_address)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem GetNetworkInfoForMulticastAndFrameJson failed."));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_String_Property_To_JSON(json_resp,
                    JSON_REF_DEVICE_IP_TYPE,(const char *)ip_type)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem GetNetworkInfoForMulticastAndFrameJson failed."));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_EndObject(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem failed."));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_EndArray(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem GetNetworkInfoForMulticastAndFrameJson failed."));
        }
      }
    }
    else
    {
        VWSS_LOG_ERROR(("GetNetworkInfoForMulticastAndFrameJson failed for CA_IP_GROUP_TAG_INFO "));
        sys_status = VWSS_API_STATUS_ERROR;
    }


    if (OK ==  ENGAPIIPGetIPProvisionInfo(SI_IP_GROUP_TAG_INFO , &provision_info))
    {
        if ( (uint32_t)provision_info.ip_info_list.addr_list[0].ipaddr.type == IPV4_ADDRESS_TYPE)
        {
            ConvertIPv4AddrToByteArray(provision_info.ip_info_list.addr_list[0].ipaddr.address.IPv4_Address,temp_ip_address);
            sprintf((char *)ip_address, "%d.%d.%d.%d", temp_ip_address[0], temp_ip_address[1],
                                            temp_ip_address[2], temp_ip_address[3]);
        if (!ERR_IS_OK(strncpy_s((char *)ip_type, MAX_STRING_LENG, JSON_REF_IPV4_STRING, strlen(JSON_REF_IPV4_STRING))))
        {
            VWSS_LOG_ERROR(("strncpy_s for GetNetworkInfoForMulticastAndFrameJson SI_IP_GROUP_TAG_INFO failed.."));

        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_AddItem(json_resp,
                             JSON_REF_DEVICE_ITEM_IP_SI_MULTICAST_ADDRESSES_STR)))
        {
             VWSS_LOG_ERROR(("VWS_JSON_AddItem for GetNetworkInfoForMulticastAndFrameJson failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_StartArray(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartArray for GetNetworkInfoForMulticastAndFrameJson failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_StartObject(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem GetNetworkInfoForMulticastAndFrameJson failed."));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_String_Property_To_JSON(json_resp,
                    JSON_REF_DEVICE_IP_ADDRESS,(const char *)ip_address)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem GetNetworkInfoForMulticastAndFrameJson failed."));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_String_Property_To_JSON(json_resp,
                    JSON_REF_DEVICE_IP_TYPE,(const char *)ip_type)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem GetNetworkInfoForMulticastAndFrameJson failed."));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_EndObject(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem failed."));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_EndArray(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem GetNetworkInfoForMulticastAndFrameJson failed."));
        }
      }
    }
    else
    {
       VWSS_LOG_ERROR(("GetNetworkInfoForMulticastAndFrameJson failed for SI_IP_GROUP_TAG_INFO "));
       sys_status = VWSS_API_STATUS_ERROR;
    }

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;

}


static SYSTEM_STATUS GetNetworkInfoAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_OK;
#ifndef FEATURE_HMC_NWMGR_SUPPORTED
    COMM_LINK_STATE link_state = COMM_LINK_ERROR;
#else
    HMC_NWMGR_STATE dhcp_state = HMC_NWMGR_STATE_UNDEFINED;
#endif
    UBYTE nw_interface_name[VWS_TEMP_STRING_LENGTH_8B] = {0};
    UBYTE nw_interface_type[VWS_TEMP_STRING_LENGTH_32B] = {0};
    BOOLEAN dhcp_enabled = FALSE;
    PERSISTENT_RETURNPATH_CONFIG retpath_config= {0};
    DIAGNOSTIC_PARAMETER ipdiagnostics_info = {{0}};
    UBYTE ip_type[MAX_STRING_LENG] = {0};
    UBYTE ip_address[MAX_IP_ADDR_LEN] = {'\0'};
    UBYTE temp_ip_address[MAX_IP_ADDR_LEN] = {'\0'};
    IP_VERSION version = 0;
    USHORT iter = 0;
#ifndef FEATURE_DYNAMIC_RETURNPATH
    int str_operation_ret_status = EOK;
#endif
    BOOLEAN is_json_array_started = FALSE;

    VWSS_LOG_FN_ENTRY();

    /* network interface name */
    if (OK != ENGAPIIPGetIPDiagnostics( STB_NI_IFACE_NAME, &ipdiagnostics_info, INVALID_DEV))
    {
        VWSS_LOG_ERROR(("Get Network info failed for IP Address"));
        goto Exit;
    }

    strcpy_s((char *)nw_interface_name, VWS_TEMP_STRING_LENGTH_8B, (const char *)ipdiagnostics_info.stb_iface_name);

#ifdef FEATURE_DYNAMIC_RETURNPATH
    if (OK != ENGAPIStorageGetReturnPathConfiguration(&retpath_config))
    {
        VWSS_LOG_ERROR(("ENGAPIStorageGetReturnPathConfiguration failed"));
        goto Exit;
    }

    if(!SYSTEM_STATUS_IS_OK(MapNetworkPreference((NW_DEV_TYPE)retpath_config.device_type, nw_interface_type)))
    {
        VWSS_LOG_ERROR(("MapNetworkPreference Failed for network preference "));
        goto Exit;
    }
#else
    if(ERR_IS_OK(strcmp_s(nw_interface_name, VWS_TEMP_STRING_LENGTH_8B, JSON_REF_NETWORK_INTERFACE_ETHERNET, &str_operation_ret_status))
        && (!str_operation_ret_status))
    {
        strcpy_s((char *)nw_interface_type, VWS_TEMP_STRING_LENGTH_32B, REF_DEVICES_SETTINGS_ETHERNET);
    }
    else if(ERR_IS_OK(strcmp_s(nw_interface_name, VWS_TEMP_STRING_LENGTH_8B, JSON_REF_NETWORK_INTERFACE_WIFI, &str_operation_ret_status))
        && (!str_operation_ret_status))
    {
        strcpy_s((char *)nw_interface_type, VWS_TEMP_STRING_LENGTH_32B, REF_DEVICES_SETTINGS_WIFI);
    }
    else if(ERR_IS_OK(strcmp_s(nw_interface_name, VWS_TEMP_STRING_LENGTH_8B, JSON_REF_NETWORK_INTERFACE_WIFI_1, &str_operation_ret_status))
        && (!str_operation_ret_status))
    {
        strcpy_s((char *)nw_interface_type, VWS_TEMP_STRING_LENGTH_32B, REF_DEVICES_SETTINGS_WIFI);
    }
    else if(ERR_IS_OK(strcmp_s((const char *)nw_interface_name, VWS_TEMP_STRING_LENGTH_8B, JSON_REF_NETWORK_INTERFACE_ETHERNET_1, &str_operation_ret_status))
        && (!str_operation_ret_status))
    {
        strcpy_s((char *)nw_interface_type, VWS_TEMP_STRING_LENGTH_32B, REF_DEVICES_SETTINGS_WIFI);
    }
    else if(ERR_IS_OK(strcmp_s(nw_interface_name, VWS_TEMP_STRING_LENGTH_8B, JSON_REF_NETWORK_INTERFACE_ETHERNET_2, &str_operation_ret_status))
        && (!str_operation_ret_status))
    {
        strcpy_s((char *)nw_interface_type, VWS_TEMP_STRING_LENGTH_32B, REF_DEVICES_SETTINGS_ETHERNET);
    }
#endif

    VWS_JSON_AddItem(json_resp, REF_DEVICES_SETTINGS_NETWORKS_INFO);

    VWS_JSON_StartArray(json_resp);/* start networksInfo Array */
    VWS_JSON_StartObject(json_resp);

    VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_NETWORK_INTERFACE_NAME,
            (const char *)nw_interface_name);

    VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_NETWORK_INTERFACE_TYPE,
            (const char *)nw_interface_type);

#ifndef FEATURE_HMC_NWMGR_SUPPORTED
    if (OK != APIOfsGetCommLinkState(COMM_LINK_IF_ETHERNET,0,&link_state))
    {
        sys_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        VWSS_LOG_ERROR(("APIOfsGetCommLinkState failed.."));
    }
    else
    {
        if((link_state == COMM_LINK_CONNECTED) && IsNetworkConnected(FALSE))
        {
            if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_String_Property_To_JSON(json_resp,
                JSON_REF_NETWORK_INTERNET_STATUS, (const char *)JSON_REF_DEVICE_NETWORK_CONNECTED)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed for Internet status "));
                sys_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            }
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_NETWORK_INTERNET_STATUS, (const char *)JSON_REF_DEVICE_NETWORK_DISCONNECTED)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed for Internet status "));
            sys_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
    }
#else
    dhcp_state = ENGAPIHmcNwmgrGetState();
    if(dhcp_state == HMC_NWMGR_STATE_ONLINE)
        {
            if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_String_Property_To_JSON(json_resp,
                JSON_REF_NETWORK_INTERNET_STATUS, (const char *)JSON_REF_DEVICE_NETWORK_CONNECTED)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed for Internet status "));
                sys_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            }
        }
    else if(!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_NETWORK_INTERNET_STATUS, (const char *)JSON_REF_DEVICE_NETWORK_DISCONNECTED)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed for Internet status "));
            sys_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
#endif
#ifdef IP_MULTICAST
        if ((TRUE == VWSS_SP_Ref_Devices_CheckFrontEndType(IP_FRONTEND)) && (!SYSTEM_STATUS_IS_OK(GetMulticastStatusAndFrameJson(json_resp))))
        {
            VWSS_LOG_ERROR(("GetMulticastStatusAndFrameJson Failed"));
        }

        if ((TRUE == VWSS_SP_Ref_Devices_CheckFrontEndType(IP_FRONTEND)) && (!SYSTEM_STATUS_IS_OK(GetNetworkInfoForMulticastAndFrameJson(json_resp))))
        {
            VWSS_LOG_ERROR(("GetNetworkInfoForMulticastAndFrameJson Failed "));
        }
#endif
    /* IP details */
    for (iter = 0; iter <= IP_PARAMETER_SEC_DNS_SERVER; iter++)
    {
        if (OK == ENGAPIStorageGetIPParameter(iter, temp_ip_address, &version))
        {
            if (version == IP_VERSION_IPV4 &&
                ERR_IS_OK(strncpy_s((char *)ip_type, MAX_STRING_LENG, JSON_REF_IPV4_STRING,
                                                    strlen(JSON_REF_IPV4_STRING))))
            {
                sprintf((char *)ip_address, "%d.%d.%d.%d", temp_ip_address[0], temp_ip_address[1],
                                                        temp_ip_address[2], temp_ip_address[3]);
            }
            else if (version == IP_VERSION_IPV6 &&
                ERR_IS_OK(strncpy_s((char *)ip_type, MAX_STRING_LENG, JSON_REF_IPV6_STRING,
                                                    strlen(JSON_REF_IPV6_STRING))))
            {
                sys_status = VWSS_API_STATUS_OK;
            }
            switch (iter)
            {
            case IP_PARAMETER_ADDRESS:
                VWS_JSON_AddItem(json_resp, JSON_REF_DEVICE_ITEM_IP_ADDRESSES);
                break;
            case IP_PARAMETER_SUBNET_MASK:
                VWS_JSON_AddItem(json_resp, JSON_REF_NETWORK_IP_SUBNET_MASK);
                break;
            case IP_PARAMETER_DEFAULT_GATEWAY:
                VWS_JSON_AddItem(json_resp, JSON_REF_NETWORK_IP_DEFAULT_GATEWAY);
                break;
            case IP_PARAMETER_PRI_DNS_SERVER:
                VWS_JSON_AddItem(json_resp, JSON_REF_NETWORK_IP_DNS_SERVER);
                break;
            case IP_PARAMETER_SEC_DNS_SERVER:
                VWS_JSON_AddItem(json_resp, NULL);
                break;
            default:
                VWSS_LOG_ERROR(("Get Network info failed for IP details"));
                sys_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }

            if (IP_PARAMETER_SEC_DNS_SERVER != iter)
            {
                is_json_array_started = TRUE;
                VWS_JSON_StartArray(json_resp); /* start DNS server Array */
            }

            VWS_JSON_StartObject(json_resp);
            VWS_Format_String_Property_To_JSON(json_resp,
                    JSON_REF_DEVICE_IP_ADDRESS,
                    (const char *)ip_address);
            VWS_Format_String_Property_To_JSON(json_resp,
                    JSON_REF_DEVICE_IP_TYPE,
                    (const char *)ip_type);
            VWS_JSON_EndObject(json_resp);

            if (IP_PARAMETER_PRI_DNS_SERVER != iter)
            {
                is_json_array_started = FALSE;
                VWS_JSON_EndArray(json_resp); /* End DNS server Array */
            }
        }
        else if (is_json_array_started)
        {
            VWS_JSON_EndArray(json_resp); /* End DNS server Array */
        }
    }

    /* DHCP status */
    if (OK == ENGAPIIPGetIPDiagnostics( STB_NI_DHCP_SERVER, &ipdiagnostics_info, INVALID_DEV))
    {
        if (ipdiagnostics_info.ip_address.address.IPv4_Address)
            dhcp_enabled = TRUE;

        VWS_Format_Bool_Property_To_JSON(json_resp,
                JSON_REF_NETWORK_DHCP_ENABLED,
                dhcp_enabled);

        if (ipdiagnostics_info.ip_address.type == IPV4_ADDRESS_TYPE)
        {
            ConvertIPv4AddrToByteArray(ipdiagnostics_info.ip_address.address.IPv4_Address, temp_ip_address);
            sprintf((char *)ip_address, "%d.%d.%d.%d", temp_ip_address[0], temp_ip_address[1],
                                                            temp_ip_address[2], temp_ip_address[3]);
            strncpy_s((char *)ip_type, MAX_STRING_LENG, JSON_REF_IPV4_STRING,
                                                        strlen(JSON_REF_IPV4_STRING));
            VWS_JSON_AddItem(json_resp, JSON_REF_NETWORK_IP_DHCP_SERVER);
            VWS_JSON_StartArray(json_resp);
            VWS_JSON_StartObject(json_resp);
            VWS_Format_String_Property_To_JSON(json_resp,
                    JSON_REF_DEVICE_IP_ADDRESS,
                    (const char *)ip_address);
            VWS_Format_String_Property_To_JSON(json_resp,
                    JSON_REF_DEVICE_IP_TYPE,
                    (const char *)ip_type);
            VWS_JSON_EndObject(json_resp);
            VWS_JSON_EndArray(json_resp);
        }
    }

    /* _link */
#ifdef FEATURE_DYNAMIC_RETURNPATH
    if (retpath_config.device_type == ETHERNET_DEV)
#else
    if ((ERR_IS_OK(strcmp_s((char *)nw_interface_name, VWS_TEMP_STRING_LENGTH_8B,
                        JSON_REF_NETWORK_INTERFACE_ETHERNET, &str_operation_ret_status)) && (!str_operation_ret_status)) ||
        (ERR_IS_OK(strcmp_s((char *)nw_interface_name, VWS_TEMP_STRING_LENGTH_8B,
                        JSON_REF_NETWORK_INTERFACE_ETHERNET_2, &str_operation_ret_status)) && (!str_operation_ret_status)))
#endif
    {
        FormNWInterfaceLinkAndFrameJson(json_resp,  (UBYTE *) JSON_REF_NETWORK_INTERFACE_ETHERNET);
        VWS_JSON_EndObject(json_resp);
#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
        VWS_JSON_AddItem(json_resp, NULL);
        VWS_JSON_StartObject(json_resp);
        VWS_Format_String_Property_To_JSON(json_resp,
                JSON_REF_NETWORK_INTERFACE_TYPE,
                JSON_REF_NETWORK_INTERFACE_TYPE_WIFI);
#endif
    }
#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
    FormNWInterfaceLinkAndFrameJson(json_resp, (UBYTE *) JSON_REF_NETWORK_INTERFACE_WIFI);
    VWS_JSON_EndObject(json_resp);
#endif

    VWS_JSON_EndArray(json_resp);/* End networksInfo Array */
    sys_status = VWSS_API_STATUS_OK;

Exit:
    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}

static SYSTEM_STATUS MapCardStatusToVWSCardStatus(USHORT card_status, UBYTE *vws_card_status)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    VWSS_LOG_FN_ENTRY();

    VWSS_LOG_INFO(("MapCardStatusToVWSCardStatus: card_status %d",card_status));

    switch(card_status)
    {
        case CA_CARD_REMOVED:
            memcpy_s(vws_card_status, CA_STB_MAX_DATA_LENGTH, VWSS_SP_REF_CARD_STATUS_REMOVED,
                strlen(VWSS_SP_REF_CARD_STATUS_REMOVED));
        break;
        case CA_CARD_READY:
            memcpy_s(vws_card_status, CA_STB_MAX_DATA_LENGTH, VWSS_SP_REF_CARD_STATUS_READY,
                strlen(VWSS_SP_REF_CARD_STATUS_READY));
            VWSS_LOG_INFO(("MapCardStatusToVWSCardStatus: vws_card_status %s ",vws_card_status));
        break;
        case CA_CARD_FAILURE:
            memcpy_s(vws_card_status, CA_STB_MAX_DATA_LENGTH, VWSS_SP_REF_CARD_STATUS_FAILURE,
                strlen(VWSS_SP_REF_CARD_STATUS_FAILURE));
        break;
        case CA_CARD_INVALID:
            memcpy_s(vws_card_status, CA_STB_MAX_DATA_LENGTH, VWSS_SP_REF_CARD_STATUS_INVALID,
                strlen(VWSS_SP_REF_CARD_STATUS_INVALID));
        break;
        case CA_CARD_CLOSED:
            memcpy_s(vws_card_status, CA_STB_MAX_DATA_LENGTH, VWSS_SP_REF_CARD_STATUS_CLOSED,
                strlen(VWSS_SP_REF_CARD_STATUS_CLOSED));
        break;
        case CA_CARD_IN_TRANSITION:
            memcpy_s(vws_card_status, CA_STB_MAX_DATA_LENGTH, VWSS_SP_REF_CARD_STATUS_IN_TRANSITION,
                strlen(VWSS_SP_REF_CARD_STATUS_IN_TRANSITION));
        break;
        case CA_CARD_INSERTED:
            memcpy_s(vws_card_status, CA_STB_MAX_DATA_LENGTH, VWSS_SP_REF_CARD_STATUS_INSERTED,
                strlen(VWSS_SP_REF_CARD_STATUS_INSERTED));
        break;
        default:
             status = VWSS_API_STATUS_INVALID_PARAMETER;
             VWSS_LOG_ERROR(("MapCardStatusToVWSCardStatus: Invalid Card status "));
        break;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}


static SYSTEM_STATUS MapSWDwnldStatusToVWSDwnldStatus(USHORT dwnld_status, UBYTE *vws_dwnld_status)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    VWSS_LOG_FN_ENTRY();

    VWSS_LOG_INFO(("MapSWDwnldStatusToVWSDwnldStatus: dwnld_status %d",dwnld_status));
    switch(dwnld_status)
    {
        case DLD_IDLE:
            memcpy_s(vws_dwnld_status, CA_STB_MAX_DATA_LENGTH, VWSS_SP_REF_SW_DWNLD_STATUS_IDLE,
                strlen(VWSS_SP_REF_SW_DWNLD_STATUS_IDLE));
        break;
        case DLD_RUNNING:
            memcpy_s(vws_dwnld_status, CA_STB_MAX_DATA_LENGTH, VWSS_SP_REF_SW_DWNLD_STATUS_RUNNING,
                strlen(VWSS_SP_REF_SW_DWNLD_STATUS_RUNNING));
        break;
        case DLD_ABORTED:
            memcpy_s(vws_dwnld_status, CA_STB_MAX_DATA_LENGTH, VWSS_SP_REF_SW_DWNLD_STATUS_ABORTED,
                strlen(VWSS_SP_REF_SW_DWNLD_STATUS_ABORTED));
        break;
        case DLD_WAIT_USER:
            memcpy_s(vws_dwnld_status, CA_STB_MAX_DATA_LENGTH, VWSS_SP_REF_SW_DWNLD_STATUS_WAIT_USER,
                strlen(VWSS_SP_REF_SW_DWNLD_STATUS_WAIT_USER));
        break;
        default:
             status = VWSS_API_STATUS_INVALID_PARAMETER;
             VWSS_LOG_ERROR(("MapSWDwnldStatusToVWSDwnldStatus: Invalid Software Download status "));
        break;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetSoftwareDwnldStatusAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    DIAGNOSTICS_SOFTWARE_DOWNLOAD download_diagnostics = {0};
    UBYTE download_status[CA_STB_MAX_DATA_LENGTH] = {0};
    UBYTE *json_ref_device_download_status[] = {(UBYTE *)JSON_REF_DEVICE_SW_DWNLD_STATUS,
                                                (UBYTE *)JSON_REF_DEVICE_BL_DWNLD_STATUS,
                                                (UBYTE *)JSON_REF_DEVICE_LC_DWNLD_STATUS,
                                                (UBYTE *)JSON_REF_DEVICE_BL3_DWNLD_STATUS};
    UBYTE software_id_index;

    VWSS_LOG_FN_ENTRY();

    for(software_id_index = DLD_DIAG_MRS; software_id_index <= DLD_DIAG_BL3; software_id_index++)
    {
        memset_s(&download_diagnostics, sizeof(DIAGNOSTICS_SOFTWARE_DOWNLOAD), 0,
                      sizeof(DIAGNOSTICS_SOFTWARE_DOWNLOAD));
        memset_s(download_status, CA_STB_MAX_DATA_LENGTH, 0, CA_STB_MAX_DATA_LENGTH);
        if (OK != ENGAPIDiagnosticsGetSoftwareDownloadDiagnostics(&download_diagnostics, software_id_index))
        {
            VWSS_LOG_ERROR(("ENGAPIDiagnosticsGetSoftwareDownloadDiagnostics failed "));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        else if (SYSTEM_STATUS_IS_OK(status =
            MapSWDwnldStatusToVWSDwnldStatus(download_diagnostics.downloadStatus,download_status)))
        {
            if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                (const char *)json_ref_device_download_status[software_id_index],
                (const char *)download_status)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed for Dwnld status "));
            }
            else
            {
                status = VWSS_API_STATUS_OK;
                VWSS_LOG_INFO(("GetSoftwareDwnldStatusAndFrameJson: dwnld_status %s ",
                               download_status));
            }
        }
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetDriverVersion(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    DIAGNOSTICS_DRIVER driver_diagnostics = {{0}};

    VWSS_LOG_FN_ENTRY();

    if (OK != ENGAPIDiagnosticsGetDriverDiagnostics(&driver_diagnostics))
    {
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        VWSS_LOG_ERROR(("ENGAPIDiagnosticsGetDriverDiagnostics failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
    {
       VWSS_LOG_ERROR(("VWS_JSON_StartObject for SoftwareVersions failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
       JSON_REF_DEVICE_SW_COMPO, (const char *)JSON_REF_DEVICE_SW_COMPO_DRIVERS)))
    {
       VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for Sw Component failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
        JSON_REF_DEVICE_SW_COMPO_VERSION, (const char *)driver_diagnostics.driverVersionString)))
    {
       VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for Sw Component Version failed.. "));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
    {
       VWSS_LOG_ERROR(("VWS_JSON_EndObject failed."));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetBootloaderVersion(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    DIAGNOSTICS_HARDWARE hardware_diagnostics = {0};
    UBYTE bootloader_version[CA_STB_MAX_DATA_LENGTH] = {0};

    VWSS_LOG_FN_ENTRY();

    if (OK != ENGAPIDiagnosticsGetHardwareDiagnostics(&hardware_diagnostics) ||
        (OK != APPBASE_Itoa(hardware_diagnostics.software_version_id_bl2, bootloader_version, DECIMAL_BASE)))
    {
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        VWSS_LOG_ERROR(("ENGAPIDiagnosticsGetHardwareDiagnostics failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
    {
       VWSS_LOG_ERROR(("VWS_JSON_StartObject for GetBootloaderVersion failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
       JSON_REF_DEVICE_SW_COMPO, (const char *)JSON_REF_DEVICE_SW_COMPO_BOOTLOADER)))
    {
       VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for GetBootloaderVersion failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
       JSON_REF_DEVICE_SW_COMPO_VERSION, (const char *)bootloader_version)))
    {
       VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for GetBootloaderVersion failed.. "));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
    {
       VWSS_LOG_ERROR(("VWS_JSON_EndObject failed."));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetSoftwareStackVersion(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    DIAGNOSTICS_SOFTWARE software_diagnostics = {{0}};

    VWSS_LOG_FN_ENTRY();

    if (OK != ENGAPIDiagnosticsGetSoftwareDiagnostics(&software_diagnostics , RECVSOFTWARE))
    {
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        VWSS_LOG_ERROR(("ENGAPIDiagnosticsGetSoftwareDiagnostics failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject for GetSoftwareStackVersion failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
       JSON_REF_DEVICE_SW_COMPO, (const char *)JSON_REF_DEVICE_SW_COMPO_SW_STACK)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for GetSoftwareStackVersion failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
       JSON_REF_DEVICE_SW_COMPO_VERSION, (const char *)software_diagnostics.componentVersionByteArray)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for GetSoftwareStackVersion failed.. "));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject failed."));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetSoftwareSigningVersionAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    ULONG signing_version_number = 0;
    UBYTE signing_version_string_value[VWSS_MAX_VERSION_STRING_LEN] = {'\0'};

    VWSS_LOG_FN_ENTRY();

    if(OK == ENGAPIDiagnosticsGetOriginalReleaseNumber(&signing_version_number))
    {

      APPBASE_Itoa(signing_version_number, (UBYTE *)&(signing_version_string_value),
                       HEXA_BASE);

      if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
      {
         VWSS_LOG_ERROR(("VWS_JSON_StartObject for GetSoftwareSigningVersionAndFrameJson failed.."));
      }
      else if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
        JSON_REF_DEVICE_SW_COMPO, (const char *)JSON_REF_DEVICE_SW_COMPO_SW_SIGNING)))
      {
         VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for GetSoftwareSigningVersionAndFrameJson failed.."));
      }
      else if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
        JSON_REF_DEVICE_SW_COMPO_VERSION, (const char *)signing_version_string_value)))
      {
         VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for GetSoftwareSigningVersionAndFrameJson failed.. "));
      }
      else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
      {
         VWSS_LOG_ERROR(("VWS_JSON_EndObject failed."));
      }
    }
    else
    {
       status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
       VWSS_LOG_ERROR(("ENGAPIDiagnosticsGetOriginalReleaseNumber failed.."));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetSoftwareVersionsAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp,
                                         JSON_REF_DEVICE_SW_COMPO_VERSIONS)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for SoftwareVersions failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartArray for SoftwareVersions failed.."));
    }
    else
    {
        if (!SYSTEM_STATUS_IS_OK(status = GetDriverVersion(json_resp)))
        {
            VWSS_LOG_ERROR(("GetDriverVersion failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, NULL)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem failed."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = GetBootloaderVersion(json_resp)))
        {
            VWSS_LOG_ERROR(("GetBootloaderVersion failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = GetLoaderconfigVersionAndFrameJson(json_resp)))
        {
            VWSS_LOG_ERROR(("GetLoaderconfigVersion failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = GetBootloader3VersionAndFrameJson(json_resp)))
        {
            VWSS_LOG_ERROR(("GetBootloader3VersionAndFrameJson failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, NULL)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem failed."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = GetSoftwareStackVersion(json_resp)))
        {
            VWSS_LOG_ERROR(("GetSoftwareStackVersion failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, NULL)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem failed."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = GetSoftwareSigningVersionAndFrameJson(json_resp)))
        {
            VWSS_LOG_ERROR(("GetSoftwareSigningVersionAndFrameJson failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = GetVerifierVersionAndFrameJson(json_resp)))
        {
            VWSS_LOG_ERROR(("GetVerifierVersionAndFrameJson failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = GetVgvVersionAndFrameJson(json_resp)))
        {
            VWSS_LOG_ERROR(("GetVgvVersionAndFrameJson failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = GetDRMAVersionAndFrameJson(json_resp)))
        {
            VWSS_LOG_ERROR(("GetDRMAVersionAndFrameJson failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = GetCURLAndSSLVersionAndFrameJson(json_resp)))
        {
            VWSS_LOG_ERROR(("GetCURLAndSSLVersionAndFrameJson failed.."));
        }
        else
        {
            VWSS_LOG_INFO(("Driver and boot loader version successful "));
        }
    }
    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = VWS_JSON_EndArray(json_resp);
    }
    else
    {
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/* Convert ULONG address (IPv4) to IP Address (byte array) */
static void ConvertIPv4AddrToByteArray(_in_ ULONG address, _out_ UBYTE* byte_array)
{
    /* Get the diagnostic parameters from CORE if source is DHCP
       CHECK: A.B.C.D => in ULONG => DCBA --- MSB = D (lower address) */
    byte_array[3] = (UBYTE)((address >> 24) & 0xff);
    byte_array[2] = (UBYTE)((address >> 16) & 0xff);
    byte_array[1] = (UBYTE)((address >> 8) & 0xff);
    byte_array[0] = (UBYTE) (address & 0xff);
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
         if (ERR_IS_OK(memcpy(byte_array, ubyte_array_address, IPV6_ADDRESS_LENGTH)));
    }
}
static SYSTEM_STATUS GetDeviceMode(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    DVR_SYSTEM_MODE system_mode = DVR_SYSTEM_MODE_NONE;

    VWSS_LOG_FN_ENTRY();

    system_mode = DBP_GetCurrentDVRSystemMode();
    status = VWS_Format_String_Property_To_JSON(json_resp,
                       JSON_REF_DEVICE_DEVICE_MODE,
                       (const char *)system_state[system_mode]);
    if (status != VWSS_API_STATUS_OK)
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for system_mode failed.. "));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetCountryCode(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    COUNTRY_CODE eng_country_code = {{0}};
    UBYTE region_id = 0;
    UBYTE country_code[CURRENCY_CODE_STR_LEN+1] = {0};

    VWSS_LOG_FN_ENTRY();

    if(OK != ENGAPIVideoguardGetCountryAndRegion(&eng_country_code, &region_id))
    {
        VWSS_LOG_ERROR(("ENGAPIVideoguardGetCountryAndRegion failed !!"));
    }
    else
    {
        VWSS_LOG_INFO((" ENGAPIVideoguardGetCountryAndRegion countryCode.country[%c%c%c]",
            eng_country_code.country[0],eng_country_code.country[1], eng_country_code.country[2]));

        if (ERR_IS_OK(strncpy_s((UBYTE *)country_code, sizeof(CURRENCY_CODE_STR_LEN+1),
            (UBYTE *)eng_country_code.country, sizeof(eng_country_code.country))))
        {
            status = VWS_Format_String_Property_To_JSON(json_resp, JSON_REF_DEVICE_COUNTRY_CODE, (UBYTE *)&country_code);
        }
        else
        {
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

#ifdef ENABLE_DRM_SUPPORT
static SYSTEM_STATUS GetDRMTypeAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS   status = VWSS_API_STATUS_OK;
    uint32_t        type = 0 /* VGC_DSAM_ACTIVATION_TYPE_INVALID */;
    uint32_t        time_date = 0;
    const char      *current_drm_type_str = NULL;

    VWSS_LOG_FN_ENTRY();
    if(!ENGAPIDiagnosticsGetDRMReceptionData(&type, &time_date))
    {
        switch(type)
        {
            case VGC_DSAM_ACTIVATION_TYPE_INVALID:
                current_drm_type_str = JSON_REF_DEVICE_DRM_TYPE_INVALID_STR;
                break;
            case VGC_DSAM_ACTIVATION_TYPE_ONE_WAY:
                current_drm_type_str = JSON_REF_DEVICE_DRM_TYPE_ONE_WAY_STR;
                break;
            case VGC_DSAM_ACTIVATION_TYPE_TWO_WAY:
                current_drm_type_str = JSON_REF_DEVICE_DRM_TYPE_TWO_WAY_STR;
                break;
            case VGC_DSAM_ACTIVATION_TYPE_SELF_ACTIVATION:
                current_drm_type_str = JSON_REF_DEVICE_DRM_TYPE_SELF_ACT_STR;
                break;
        }
    }
    else
    {
        current_drm_type_str = JSON_REF_DEVICE_DRM_TYPE_INVALID_STR;
    }

    if (!SYSTEM_STATUS_IS_OK(status =
        VWS_Format_String_Property_To_JSON(json_resp, JSON_REF_DEVICE_DRM_ACTIVATION_TYPE, current_drm_type_str)))
    {
        VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for drm type failed status[0x%x]",status));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = ConvertTimeToStringAndFrameJson(json_resp,
        JSON_REF_DEVICE_DRM_ACTIVATION_TIME, time_date)))
    {
        VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON Reception Time and Date failed status[0x%x]",status));
    }
    else
    {
        status = VWSS_API_STATUS_OK;
        VWSS_LOG_INFO(("JSON_REF_DEVICE_DRM_TYPE: current_drm_type_str %s",current_drm_type_str));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetDRMActivationStatusAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS       status = VWSS_API_STATUS_OK;
    VGDRM_DRMA_STATUS   drma_status = VGDRM_DRMA_STATUS_ERROR;
    const char         *current_drm_status_str = NULL;

    VWSS_LOG_FN_ENTRY();
    if(!ENGAPIDiagnosticsGetDRMActivationStatus(&drma_status))
    {
        switch(drma_status)
        {
            case VGDRM_DRMA_STATUS_ERROR:
                current_drm_status_str = JSON_REF_DEVICE_DRM_ACTIVATION_ERROR_STR;
                break;
            case VGDRM_DRMA_STATUS_OK:
                current_drm_status_str = JSON_REF_DEVICE_DRM_ACTIVATION_OK_STR;
                break;
            case VGDRM_DRMA_STATUS_ACTIVATED:
                current_drm_status_str = JSON_REF_DEVICE_DRM_ACTIVATION_ACTIVATED_STR;
                break;
            case VGDRM_DRMA_STATUS_ONLINE_REQUIRED:
                current_drm_status_str = JSON_REF_DEVICE_DRM_ACTIVATION_ONLINE_REQ_STR;
                break;
            case VGDRM_DRMA_STATUS_SERVER_ERROR:
                current_drm_status_str = JSON_REF_DEVICE_DRM_ACTIVATION_SERVER_ERR_STR;
                break;
            case VGDRM_DRMA_STATUS_NOT_ACTIVE:
                current_drm_status_str = JSON_REF_DEVICE_DRM_ACTIVATION_NOT_ACTIVE_STR;
                break;
        }
    }
    else

    {
        current_drm_status_str = JSON_REF_DEVICE_DRM_ACTIVATION_ERROR_STR;
    }

    if (!SYSTEM_STATUS_IS_OK(status =
        VWS_Format_String_Property_To_JSON(json_resp, JSON_REF_DEVICE_DRM_ACTIVATION_STATUS, current_drm_status_str)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for drm activation status failed.."));
    }
    else
    {
        status = VWSS_API_STATUS_OK;
        VWSS_LOG_INFO(("JSON_REF_DEVICE_DRM_ACTIVATION_STATUS: current_drm_status_str %s",current_drm_status_str));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;

}

static SYSTEM_STATUS GetDRMDeviceIDAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS   status = VWSS_API_STATUS_OK;
    UBYTE           device_id[VGDRM_DEVICE_ID_LENGTH] = {0};

    VWSS_LOG_FN_ENTRY();
    if(!ENGAPIDiagnosticsGetDRMDeviceID(device_id))
    {
        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                JSON_REF_DEVICE_DRM_DEVICEID, (const char *)device_id)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for deviceID failed.."));
        }
        else
        {
            VWSS_LOG_INFO(("JSON_REF_DEVICE_DRM_DEVICEID: device_id %s",device_id));
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetDRMDomainIDAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS   status = VWSS_API_STATUS_OK;
    UBYTE           domain_id[VGDRM_DOMAIN_ID_LENGTH] = {0};
    USHORT          domain_len = VGDRM_DOMAIN_ID_LENGTH;

    VWSS_LOG_FN_ENTRY();
    if(!ENGAPIDiagnosticsGetDRMDomainId(domain_id, &domain_len))
    {
        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                JSON_REF_DEVICE_DRM_DOMAINID, (const char *)domain_id)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for domainID failed.."));
        }
        else
        {
            VWSS_LOG_INFO(("JSON_REF_DEVICE_DRM_DOMAINID: domain_id %s",domain_id));
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

#if defined(ENABLE_SECURE_HOME_NETWORK_SUPPORT) && defined(ENABLE_MEDIA_GATEWAY_CLIENT)
static SYSTEM_STATUS GetDRMProximityInfoAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS           status = VWSS_API_STATUS_OK;
    UBYTE                   max_no_of_sac_objects = 0;
    UBYTE                   no_of_proximity_info = 0;
    PROXIMITY_CHECK_INFO    *proximity_info = NULL;
    CA_VGDRM_STATUS         vg_status = CA_VGDRM_STATUS_FAIL;

    VWSS_LOG_FN_ENTRY();

    max_no_of_sac_objects = CA_DRM_GetMaxNoOfSACObjectSupported();
    VWSS_LOG_INFO(("CA_DRM_GetMaxNoOfSACObjectSupported: max_no_of_sac_objects %d",max_no_of_sac_objects));
    if(max_no_of_sac_objects > 0)
    {
        proximity_info = (PROXIMITY_CHECK_INFO *)VWS_alloc(sizeof(PROXIMITY_CHECK_INFO) * max_no_of_sac_objects);
        if(proximity_info != NULL)
        {
            vg_status = CA_DRM_GetCurrentProximityInfo(&no_of_proximity_info, proximity_info);
            VWSS_LOG_INFO(("CA_DRM_GetCurrentProximityInfo: vg_status 0x%x",vg_status));
            if(vg_status == CA_VGDRM_STATUS_OK)
            {
                /* For IP Client box there will be only one Proximity Info. Take and display the first one only */
                VWSS_LOG_INFO(("GetDRMProximityInfoAndFrameJson: rtt_status[%d], last_try_time [%d] last_rtt [%d]",
                            proximity_info[0].rtt_status, proximity_info[0].last_try_time, proximity_info[0].last_rtt));
                if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, JSON_REF_DEVICE_PROXIMITY_INFO)))
                {
                    VWSS_LOG_ERROR(("VWS_JSON_AddItem for ProximityInfo failed.."));
                }
                else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
                {
                    VWSS_LOG_ERROR(("VWS_JSON_StartObject for ProximityInfo failed.."));
                }
                else if (!SYSTEM_STATUS_IS_OK(status = MapDRMRttStatusAndFrameJson(json_resp,
                    proximity_info[0].rtt_status, proximity_info[0].last_rtt)))
                {
                    VWSS_LOG_ERROR(("MapDRMRttStatusAndFrameJson failed "));
                }
                else if (!SYSTEM_STATUS_IS_OK(status = MapDRMLastTryTimeAndFrameJson(json_resp, proximity_info[0].last_try_time)))
                {
                    VWSS_LOG_ERROR(("MapDRMLastTryTimeAndFrameJson failed "));
                }
                else if (SYSTEM_STATUS_IS_OK(status))
                {
                    status = VWS_JSON_EndObject(json_resp);
                }
            }
            if(proximity_info != NULL)
            {
                VWS_free(proximity_info);
                proximity_info = NULL;
            }
        }
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapDRMRttStatusAndFrameJson(VWS_JSON_Context_t *json_resp, RTT_STATUS rtt_status, ULONG last_rtt)
{
    const char      *current_rtt_status_str = NULL;
    SYSTEM_STATUS   status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();
    switch(rtt_status)
    {
        case RTT_STATUS_VALID:
            current_rtt_status_str = JSON_REF_DEVICE_RTT_STATUS_VALID;
            break;
        case RTT_STATUS_COMMUNICATION_ERROR:
            current_rtt_status_str = JSON_REF_DEVICE_RTT_STATUS_COMMUNICATION_ERROR;
            break;
        case RTT_STATUS_INVALID: /* Defaulting error case to Invalid */
        default:
            current_rtt_status_str = JSON_REF_DEVICE_RTT_STATUS_INVALID;
            break;
    }
    if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                JSON_REF_DEVICE_PROXIMITY_RTT_STATUS, (const char *)current_rtt_status_str)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for rtt_status failed.."));
    }
    else
    {
        VWSS_LOG_INFO(("JSON_REF_DEVICE_PROXIMITY_RTT_STATUS: current_rtt_status_str %s",current_rtt_status_str));
        if(rtt_status == RTT_STATUS_VALID)
        {
            /* relevant only if 'rtt_status' is RTT_STATUS_VALID. the minimal RTT in the last proximity try in milliseconds. */
            if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                     JSON_REF_DEVICE_PROXIMITY_RTT_TIME, last_rtt)))
            {
                VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for last_rtt failed.."));
            }
            else
            {
                VWSS_LOG_INFO(("JSON_REF_DEVICE_PROXIMITY_RTT_TIME: last_rtt %d",last_rtt));
            }
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapDRMLastTryTimeAndFrameJson(VWS_JSON_Context_t *json_resp, ULONG last_try_time)
{
    SYSTEM_STATUS               status = VWSS_API_STATUS_OK;
    ULONG                       time_since_1970 = 0;

    VWSS_LOG_FN_ENTRY();

    /* last_try_time is SVP time i.e. is number of minutes with reference from Jan 1,1997,
            so converting this with the reference to 1970. */
    time_since_1970 = SECONDS_SINCE_1970_TO_1997 + (last_try_time * 60);
    status = ConvertTimeToStringAndFrameJson(json_resp, JSON_REF_DEVICE_PROXIMITY_LAST_RETRY_TIME, time_since_1970);
    if(status != VWSS_API_STATUS_OK)
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for last_try_time failed.."));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}
#endif /* defined(ENABLE_SECURE_HOME_NETWORK_SUPPORT) && defined(ENABLE_MEDIA_GATEWAY_CLIENT) */

static SYSTEM_STATUS GetSACStatusAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS       status = VWSS_API_STATUS_OK;
    VGDRM_SAC_STATUS_INFO sgw_sac_info = {0};
    CADRM_DIAGNOSTIC_PARAMETER diagnostic = {0};
    const char         *current_sac_status_str = NULL;

    VWSS_LOG_FN_ENTRY();

    diagnostic.sgw_sac_info = &sgw_sac_info;
    if ( OK == ENGAPIDiagnosticsGetDRMDiagnostics( &diagnostic))
    {
        switch(diagnostic.sgw_sac_info->sac_error_type)
        {
            case VGDRM_SAC_STATUS_OK:
                current_sac_status_str = JSON_REF_DEVICE_SAC_STATUS_OK_STR;
                break;
            case VGDRM_SAC_STATUS_USER_CREDENTIALS_ERROR:
                current_sac_status_str = JSON_REF_DEVICE_SAC_STATUS_USER_CREDENTIALS_ERROR_STR;
                break;
            case VGDRM_SAC_STATUS_COMMUNICATION_ERROR:
                current_sac_status_str = JSON_REF_DEVICE_SAC_STATUS_COMMUNICATION_ERROR_STR;
                break;
            case VGDRM_SAC_STATUS_INVALID_CREDENTIALS_ERROR:
                current_sac_status_str = JSON_REF_DEVICE_SAC_STATUS_INVALID_CREDENTIALS_ERROR_STR;
                break;
            case VGDRM_SAC_STATUS_SECURITY_ERROR:
                current_sac_status_str = JSON_REF_DEVICE_SAC_STATUS_SECURITY_ERROR_STR;
                break;
            case VGDRM_SAC_STATUS_DEVICE_PROBLEM_ERROR:
                current_sac_status_str = JSON_REF_DEVICE_SAC_STATUS_DEVICE_PROBLEM_ERROR_STR;
                break;
            case VGDRM_SAC_STATUS_NUM_OF_DEVICES_EXCEED_ERROR:
                current_sac_status_str = JSON_REF_DEVICE_SAC_STATUS_NUM_OF_DEVICES_EXCEED_ERROR_STR;
                break;
            case VGDRM_SAC_STATUS_SERVER_ERROR:
                current_sac_status_str = JSON_REF_DEVICE_SAC_STATUS_SERVER_ERROR_STR;
                break;
            case VGDRM_SAC_STATUS_SEC_DEVICE_ERROR:
                current_sac_status_str = JSON_REF_DEVICE_SAC_STATUS_SEC_DEVICE_ERROR_STR;
                break;
            case VGDRM_SAC_STATUS_TIMEOUT_ERROR:
                current_sac_status_str = JSON_REF_DEVICE_SAC_STATUS_TIMEOUT_ERROR_STR;
                break;
            case VGDRM_SAC_STATUS_OUT_OF_RESOURCES:
                current_sac_status_str = JSON_REF_DEVICE_SAC_STATUS_OUT_OF_RESOURCES_ERROR_STR;
                break;
            case VGDRM_SAC_STATUS_SERVER_BUSY:
                current_sac_status_str = JSON_REF_DEVICE_SAC_STATUS_SERVER_BUSY_ERROR_STR;
                break;
            case VGDRM_SAC_STATUS_CHECK_ACTIVATION:
                current_sac_status_str = JSON_REF_DEVICE_SAC_STATUS_CHECK_ACTIVATION_ERROR_STR;
                break;
            case VGDRM_SAC_STATUS_DOWN:
                current_sac_status_str = JSON_REF_DEVICE_SAC_STATUS_DOWN_ERROR_STR;
                break;
            case VGDRM_SAC_STATUS_UNKNOWN_ERROR:
                current_sac_status_str = JSON_REF_DEVICE_SAC_STATUS_UNKNOWN_ERROR_STR;
                break;
            default:
                current_sac_status_str = JSON_REF_DEVICE_SAC_STATUS_UNKNOWN_ERROR_STR;
                break;
        }
    }
    else
    {
        current_sac_status_str = JSON_REF_DEVICE_SAC_STATUS_UNKNOWN_ERROR_STR;
    }

    if (!SYSTEM_STATUS_IS_OK(status =
        VWS_Format_String_Property_To_JSON(json_resp, JSON_REF_DEVICE_SAC_STATUS, current_sac_status_str)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for sac status failed.."));
    }
    else
    {
        status = VWSS_API_STATUS_OK;
        VWSS_LOG_INFO(("JSON_REF_DEVICE_SAC_STATUS: %s",current_sac_status_str));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

#endif /* ENABLE_DRM_SUPPORT */

static SYSTEM_STATUS GetCsdsUrlDAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS   status = VWSS_API_STATUS_OK;
    VWSC_SERVER_t *server = NULL;

    VWSS_LOG_FN_ENTRY();

    server = VWSC_GET_UHE_SERVER(VWSC_SERVER_CSDS);
    if(server != NULL)
    {
        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                JSON_REF_DEVICE_CSDS_URL, (const char *)server->name)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for csdsUrl failed.."));
        }
        else
        {
            VWSS_LOG_INFO(("JSON_REF_DEVICE_CSDS_URL: csdsUrl %s",server->name));
        }
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetConnectivityRequestStatusAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    uint32_t http_code = 0U;
    const char *current_http_code_str = NULL;

    VWSS_LOG_FN_ENTRY();
#ifdef ALIGN_WITH_OVP
    http_code = (uint32_t)VWS_NWM_CheckCTAPAboutStatus();
#endif
    VWSS_LOG_INFO(("JSON_REF_DEVICE_CONNECTIVITY_REQUEST_STATUS: http_code %d",http_code));

    switch(http_code)
    {
        case VWSS_SP_HTTP_CODE_0:
           current_http_code_str = JSON_REF_DEVICE_CONNECTIVITY_0;
           break;
        case VWSS_SP_HTTP_CODE_200:
           current_http_code_str = JSON_REF_DEVICE_CONNECTIVITY_200;
           break;
        case VWSS_SP_HTTP_CODE_401:
           current_http_code_str = JSON_REF_DEVICE_CONNECTIVITY_401;
           break;
        case VWSS_SP_HTTP_CODE_408:
           current_http_code_str = JSON_REF_DEVICE_CONNECTIVITY_408;
           break;
        case VWSS_SP_HTTP_CODE_700:
           current_http_code_str = JSON_REF_DEVICE_CONNECTIVITY_700;
           break;
        case VWSS_SP_HTTP_CODE_800:
           current_http_code_str = JSON_REF_DEVICE_CONNECTIVITY_800;
           break;
        case VWSS_SP_HTTP_CODE_951:
           current_http_code_str = JSON_REF_DEVICE_CONNECTIVITY_951;
           break;
        default:
           current_http_code_str = JSON_REF_DEVICE_CONNECTIVITY_UNKNOWN_ERROR;
           break;
    }

    if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp, JSON_REF_DEVICE_CONNECTIVITY_REQUEST_STATUS, current_http_code_str)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for connectivity request status failed.."));
    }
    else
    {
        status = VWSS_API_STATUS_OK;
        VWSS_LOG_INFO(("JSON_REF_DEVICE_CONNECTIVITY_REQUEST_STATUS: current_http_code_str %s",current_http_code_str));
    }
    VWSS_LOG_FN_EXIT(status);

    return status;
}

static SYSTEM_STATUS ConvertTimeToStringAndFrameJson(VWS_JSON_Context_t *json_resp, const char *prop_name, ULONG time)
{
    SYSTEM_STATUS  status = VWSS_API_STATUS_ERROR;
    uint8_t        time_str[STR_FORMATTED_DATE_TIME_STORAGE] = { 0,};

    VWSS_LOG_FN_ENTRY();

    status = VWSS_formatUtcTime(time, time_str);
    if(status == VWS_STATUS_OK)
    {
        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                prop_name, (const char *)time_str)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for time failed.."));
        }
        else
        {
            VWSS_LOG_INFO(("JSON_REF_DEVICE_PROXIMITY_LAST_RETRY_TIME: time_str %s",time_str));
        }
        status = VWSS_API_STATUS_OK;
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetDevicePropAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = GetStbInfoAndFrameJson(json_resp)))
    {
        VWSS_LOG_ERROR(("GetStbInfoAndFrameJson failed "));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = GetStbIdAndFrameJson(json_resp)))
    {
        VWSS_LOG_ERROR(("GetStbIdAndFrameJson failed "));
    }
#if !defined(ENABLE_IP_CLIENT_ONEWAY)
    else if(!SYSTEM_STATUS_IS_OK(status = GetHardDiskStatusAndFrameJson(json_resp)))
    {
        VWSS_LOG_ERROR(("GetHardDiskStatusAndFrameJson failed "));
    }
#endif/*!ENABLE_IP_CLIENT_ONEWAY*/
#ifdef FEATURE_MEDIA_GATEWAY
    else if(!SYSTEM_STATUS_IS_OK(status = GetHDDFormatStatusAndFrameJson(json_resp)))
    {
        VWSS_LOG_ERROR(("GetHDDFormatStatusAndFrameJson failed "));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = GetNVResetStatusAndFrameJson(json_resp)))
    {
        VWSS_LOG_ERROR(("GetNVResetStatusAndFrameJson failed "));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = GetMaxNoOfCDAllowedAndFrameJson(json_resp)))
    {
        VWSS_LOG_ERROR(("GetMaxNoOfCDAllowedAndFrameJson failed "));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = GetNoOfCDConnectedAndFrameJson(json_resp)))
    {
        VWSS_LOG_ERROR(("GetNoOfCDConnectedAndFrameJson failed "));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = GetNoOfIPClientConnectedAndFrameJson(json_resp)))
    {
        VWSS_LOG_ERROR(("GetNoOfIPClientConnectedAndFrameJson failed "));
    }
#endif /*FEATURE_MEDIA_GATEWAY*/
#ifdef ENABLE_DRM_SUPPORT
    else if (!SYSTEM_STATUS_IS_OK(status = GetDRMTypeAndFrameJson(json_resp)))
    {
        VWSS_LOG_ERROR(("GetDRMTypeAndFrameJson failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = GetDRMActivationStatusAndFrameJson(json_resp)))
    {
        VWSS_LOG_ERROR(("GetDRMActivationStatusAndFrameJson failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = GetDRMDeviceIDAndFrameJson(json_resp)))
    {
        VWSS_LOG_ERROR(("GetDRMDeviceIDAndFrameJson failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = GetDRMDomainIDAndFrameJson(json_resp)))
    {
        VWSS_LOG_ERROR(("GetDRMDomainIDAndFrameJson failed.."));
    }
#if defined(ENABLE_SECURE_HOME_NETWORK_SUPPORT) && defined(ENABLE_MEDIA_GATEWAY_CLIENT)
    else if (!SYSTEM_STATUS_IS_OK(status = GetDRMProximityInfoAndFrameJson(json_resp)))
    {
        VWSS_LOG_ERROR(("GetDRMProximityInfoAndFrameJson failed.."));
    }
#endif /* defined(ENABLE_SECURE_HOME_NETWORK_SUPPORT) && defined(ENABLE_MEDIA_GATEWAY_CLIENT) */
    else if(!SYSTEM_STATUS_IS_OK(status = GetSACStatusAndFrameJson(json_resp)))
    {
        VWSS_LOG_ERROR(("GetSACStatusAndFrameJson failed.."));
    }
#endif /* ENABLE_DRM_SUPPORT */
    else if(!SYSTEM_STATUS_IS_OK(status = GetCsdsUrlDAndFrameJson(json_resp)))
    {
        VWSS_LOG_ERROR(("GetCsdsUrlDAndFrameJson failed.."));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = GetConnectivityRequestStatusAndFrameJson(json_resp)))
    {
        VWSS_LOG_WARN(("GetConnectivityRequestStatusAndFrameJson failed "));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = GetSTBUpTimeAndFrameJson(json_resp)))
    {
        VWSS_LOG_ERROR(("GetHardDiskStatusAndFrameJson failed "));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = GetCASTBIDAndFrameJson(json_resp, JSON_REF_DEVICE_CA_STB_ID)))
    {
        VWSS_LOG_ERROR(("GetCASTBIDAndFrameJson failed "));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWSS_Ref_Devices_GetChipIDAndFrameJson(json_resp)))
    {
        VWSS_LOG_ERROR(("VWSS_Ref_Devices_GetChipIDAndFrameJson failed "));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = GetSoftwareDwnldStatusAndFrameJson(json_resp)))
    {
        VWSS_LOG_ERROR(("GetSoftwareDwnldStatusAndFrameJson failed "));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = GetSoftwareVersionsAndFrameJson(json_resp)))
    {
        VWSS_LOG_ERROR(("GetSoftwareVersionsAndFrameJson failed "));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = GetDeviceMode(json_resp)))
    {
        VWSS_LOG_ERROR(("GetDeviceMode failed "));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = GetBouquetVersionAndFrameJson(json_resp)))
    {
        VWSS_LOG_ERROR(("GetBouquetVersionAndFrameJson failed "));
    }
#ifdef ENABLE_MOCA_SUPPORT
    else if(!SYSTEM_STATUS_IS_OK(status = GetMocaDiagnosticAndFrameJson(json_resp)))
    {
        VWSS_LOG_ERROR(("GetMocaDiagnosticAndFrameJson failed "));
    }
#endif /* ENABLE_MOCA_SUPPORT */
    else if (!SYSTEM_STATUS_IS_OK(status = GetCpuAndHddTempAndFrameJson(json_resp)))
    {
        VWSS_LOG_ERROR(("GetCPUandHDDTempAndFrameJson failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = GetCountryCode(json_resp)))
    {
        VWSS_LOG_ERROR(("GetCountryCode failed "));
    }
    else
    {
        GetBouquetIDAndFrameJson(json_resp);
        status = VWSS_API_STATUS_OK;
    }
    if(!SYSTEM_STATUS_IS_OK(GetStorageDeviceStatusAndFrameJson(json_resp)))
    {
        /*storageDeviceStatus is not a mandatory param, Don't fail "deviceStatus" REF API*/
        VWSS_LOG_ERROR(("GetStorageDeviceStatusAndFrameJson failed!!! Not a Mandatory Param"));
    }

    VWSS_LOG_ERROR(("GetDevicePropAndFrameJson status 0x%x ",status));

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetUserBandSettingsAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    uint32_t total_userband = 0;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = FillUserBandConfigDetails(
                                    &ctx->json_resp, &total_userband)))
    {
        VWSS_LOG_ERROR(("FillUserBandConfigDetails failed.."));
    }
    else
    {
        VWS_Format_Uint32_Property_To_JSON(&ctx->json_resp,
        JSON_REF_DEVICE_SETTINGS_COUNT,
        (uint32_t) total_userband);

        if(!SYSTEM_STATUS_IS_OK(status = FormSelfLinksAndFrameJson(&ctx->json_resp,
            ctx->request_params->path, ctx->request_params->query, NULL)))
        {
            VWSS_LOG_ERROR(("FormSelfLinksAndFrameJson external failed.."));
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetSatCrDevicesSettingsAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE rf_index = 0;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = FillSatCrDevicesConfigDetails(
                                    &ctx->json_resp, rf_index)))
    {
        VWSS_LOG_ERROR(("FillSatCrDevicesConfigDetails failed.."));
    }
    else
    {
        if(!SYSTEM_STATUS_IS_OK(status = FormSelfLinksAndFrameJson(&ctx->json_resp,
            ctx->request_params->path, ctx->request_params->query, NULL)))
        {
            VWSS_LOG_ERROR(("FormSelfLinksAndFrameJson external failed.."));
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetRFPortsSettingsAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = FillRFPortsConfigDetails(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("FillRFPortsConfigDetails failed.."));
    }
    else
    {
        if(!SYSTEM_STATUS_IS_OK(status = FormSelfLinksAndFrameJson(&ctx->json_resp,
            ctx->request_params->path, ctx->request_params->query, NULL)))
        {
            VWSS_LOG_ERROR(("FormSelfLinksAndFrameJson external failed.."));
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}


static SYSTEM_STATUS FillSatCrDevicesConfigDetails(VWS_JSON_Context_t *json_resp, UBYTE rf_index)
{
    SATCR_CONFIG userband_config = {{0}};
    SATCR_DEVICE_INFO *satcr_info = NULL;
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    STATUS status = OK;
    ULONG satcr_device_list[DEVICE_NONE] = {0};
    char tuner_id[VWS_TEMP_STRING_LENGTH_8B] = {0};
    char userband_id[VWS_TEMP_STRING_LENGTH_16B] = {0};
    USHORT max_device = 0;
    USHORT satcr_index = 0;
    USHORT idx = 0;
    USHORT userband_idx = 0;
    USHORT max_userband = MAX_USERBAND;
    UBYTE device_id = 0;
    BOOLEAN is_satcr = FALSE;
    uint32_t total_userband = 0;

    VWSS_LOG_FN_ENTRY();

    if ((OK != CLIENT_GetSATCRDevicesInfo(&satcr_info, &max_device))
        || (satcr_info == NULL) || (max_device == 0))
    {
        VWSS_LOG_ERROR(("CLIENT_GetSATCRDevicesInfo failed.."));
    }
    else if (OK != ENGAPISystemGetSupportedSATCRDevices(satcr_device_list))
    {
        VWSS_LOG_ERROR(("ENGAPISystemGetSupportedSATCRDevices failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(ret_status = VWS_JSON_AddItem(json_resp,
                REF_DEVICES_SETTINGS_SATCR_DEVICES)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for satcr devices failed.."));
    }

    else if (!SYSTEM_STATUS_IS_OK(ret_status = VWS_JSON_StartArray(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartArray for satcr devices failed.."));
    }
    else
    {
        for (idx = 0; (idx < max_device)&&(SYSTEM_STATUS_IS_OK(ret_status)); idx++)
        {
            total_userband = 0;
            if (OK != (status = ENGAPIStorageGetDeviceAndSATCRIdFromLNBMode(
                (UBYTE)satcr_device_list[idx], &device_id, (UBYTE*)&satcr_index, &is_satcr))
                || (is_satcr != TRUE))
            {
                VWSS_LOG_ERROR(("ENGAPIStorageGetDeviceAndSATCRIdFromLNBMode failed.."));
                ret_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
            else if (OK != ENGAPIStorageGetUserbandConfigList(&userband_config,
                            (UBYTE)satcr_device_list[idx], rf_index))
            {
                VWSS_LOG_ERROR(("ENGAPIStorageGetUserbandConfigList failed.."));
                ret_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
            else if (!SYSTEM_STATUS_IS_OK(ret_status = VWS_JSON_AddItem(json_resp, NULL)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_AddItem for satcr device loop failed.."));
                break;
            }
            else if (!SYSTEM_STATUS_IS_OK(ret_status = VWS_JSON_StartObject(json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_StartObject for satcr device loop failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(ret_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                        REF_DEVICES_SETTINGS_SATCR_INDEX, (uint32_t)(satcr_index))))
            {
                VWSS_LOG_ERROR(("Failed to get satcr index= %d \n",satcr_index));
            }
            else if (!SYSTEM_STATUS_IS_OK(ret_status = VWS_JSON_AddItem(json_resp,
                                        REF_DEVICES_SETTINGS_USERBAND)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_AddItem for user band failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(ret_status = VWS_JSON_StartArray(json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_StartArray for user band failed.."));
            }

            else
            {
                for (userband_idx = 0; userband_idx < max_userband; userband_idx++)
                {
                    if (!SYSTEM_STATUS_IS_OK(ret_status = VWS_JSON_AddItem(json_resp, NULL)))
                    {
                        VWSS_LOG_ERROR(("VWS_JSON_AddItem for user band loop failed.."));
                        break;
                    }
                    else if (!SYSTEM_STATUS_IS_OK(ret_status = VWS_JSON_StartObject(json_resp)))
                    {
                        VWSS_LOG_ERROR(("VWS_JSON_StartObject for user band loop failed.."));
                        break;
                    }
                    sprintf((char *)userband_id, "%hu",
                            userband_config.userbandnumber[userband_idx]);

                    VWS_Format_String_Property_To_JSON(json_resp,
                            JSON_REF_DEVICE_SETTINGS_USERBAND_ID,
                            (const char *) userband_id);

                    VWS_Format_Uint32_Property_To_JSON(json_resp,
                            JSON_REF_DEVICE_SETTINGS_USERBAND_FREQ,
                            (uint32_t) userband_config.frequency[userband_idx]);

                    if (userband_config.tuner_id[userband_idx])
                    {
                        sprintf((char *)tuner_id, "%hhu",
                                userband_config.tuner_id[userband_idx]-1);
                    }
                    else
                    {
                        sprintf((char *)tuner_id, "%s", TUNER_INVALID_STR);
                    }

                    VWS_Format_String_Property_To_JSON(json_resp,
                            JSON_REF_DEVICE_SETTINGS_USERBAND_TUNER,
                            (const char *) tuner_id);
                    if (!SYSTEM_STATUS_IS_OK(ret_status = VWS_JSON_EndObject(json_resp)))
                    {
                        VWSS_LOG_ERROR(("VWS_JSON_EndObject for user band loop failed.."));
                        break;
                    }
                    total_userband ++;
                }

                if (!SYSTEM_STATUS_IS_OK(ret_status = VWS_JSON_EndArray(json_resp)))
                {
                    VWSS_LOG_ERROR(("VWS_JSON_EndArray for user band failed.."));
                }
                VWS_Format_Uint32_Property_To_JSON(json_resp, JSON_REF_DEVICE_SETTINGS_COUNT,
                    (uint32_t) total_userband);
                if (!SYSTEM_STATUS_IS_OK(ret_status = VWS_JSON_EndObject(json_resp)))
                {
                    VWSS_LOG_ERROR(("VWS_JSON_EndObject for user band loop failed.."));
                }
            }
        }

        if (SYSTEM_STATUS_IS_OK(ret_status))
        {
            if (!SYSTEM_STATUS_IS_OK(ret_status = VWS_JSON_EndArray(json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_EndArray for satcr devices failed.."));
            }
        }
    }

    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;
}


static SYSTEM_STATUS FillRFPortsConfigDetails(VWS_JSON_Context_t *json_resp)
{
    UBYTE rf_index = 0;
    UBYTE rf_max_count = EPGE_NV_MAX_PORT;
    USHORT mode[EPGE_NV_MAX_PORT] = {0};
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;

    VWSS_LOG_FN_ENTRY();
    if (!SYSTEM_STATUS_IS_OK(ret_status = VWS_JSON_AddItem(json_resp,
        REF_DEVICES_SETTINGS_RF_PORTS)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for RF port failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(ret_status = VWS_JSON_StartArray(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartArray for RF ports failed.."));
    }
    else if (OK == ENGAPIStorageGetSwitchModes(mode))
    {
        for(rf_index = 0; ((rf_index < rf_max_count) && ((LNB_DEVICE)mode[rf_index] != DEVICE_NONE)) ; rf_index++)
        {
            if (!SYSTEM_STATUS_IS_OK(ret_status = VWS_JSON_AddItem(json_resp, NULL)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_AddItem for RF port loop failed.."));
                break;
            }
            else if (!SYSTEM_STATUS_IS_OK(ret_status = VWS_JSON_StartObject(json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_StartObject for RF port loop failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(ret_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                        REF_DEVICES_SETTINGS_RF_PORT_NUMBER, (uint32_t)(rf_index))))
            {
                VWSS_LOG_ERROR(("Failed to get RF port index= %d \n",rf_index));
            }
            else if (!SYSTEM_STATUS_IS_OK(ret_status = FillSatCrDevicesConfigDetails(json_resp, rf_index)))
            {
                VWSS_LOG_ERROR(("FillSatCrDevicesConfigDetails failed.."));
            }
            else
            {
                if (!SYSTEM_STATUS_IS_OK(ret_status = VWS_JSON_EndObject(json_resp)))
                {
                    VWSS_LOG_ERROR(("VWS_JSON_EndObject for RF port loop failed.."));
                }
            }
        }

        if (SYSTEM_STATUS_IS_OK(ret_status))
        {
            if (!SYSTEM_STATUS_IS_OK(ret_status = VWS_JSON_EndArray(json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_EndArray for RF ports failed.."));
            }
        }
    }
    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

static SYSTEM_STATUS FillUserBandConfigDetails(VWS_JSON_Context_t *json_resp,
                                   uint32_t *total_userband)
{
    SATCR_CONFIG userband_config = {{0}};
    SATCR_DEVICE_INFO *satcr_info = NULL;
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    STATUS status = OK;
    ULONG satcr_device_list[DEVICE_NONE] = {0};
    char tuner_id[VWS_TEMP_STRING_LENGTH_8B] = {0};
    char userband_id[VWS_TEMP_STRING_LENGTH_16B] = {0};
    USHORT max_device = 0;
    USHORT satcr_index = 0;
    USHORT idx = 0;
    USHORT userband_idx = 0;
    USHORT max_userband = MAX_USERBAND;
    UBYTE device_id = 0;
    BOOLEAN is_satcr = FALSE;
    UBYTE rf_index =0;

    VWSS_LOG_FN_ENTRY();

    if ((OK != (status = CLIENT_GetSATCRDevicesInfo(&satcr_info, &max_device)))
        || (satcr_info == NULL) || (max_device == 0))
    {
        VWSS_LOG_ERROR(("CLIENT_GetSATCRDevicesInfo failed.."));
    }
    else if (OK != (status = ENGAPISystemGetSupportedSATCRDevices(satcr_device_list)))
    {
        VWSS_LOG_ERROR(("ENGAPISystemGetSupportedSATCRDevices failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(ret_status = VWS_JSON_AddItem(json_resp,
                                        REF_DEVICES_SETTINGS_USERBAND)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for user band failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(ret_status = VWS_JSON_StartArray(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartArray for user band failed.."));
    }
    else
    {
        /*All Supported SATCR device details are added as single object in JSON response*/
        /*TO-DO:In future, SATCR device id shall be added when support multi satcr device*/
        for (idx = 0; (idx < max_device)&&(SYSTEM_STATUS_IS_OK(ret_status)); idx++)
        {
            if (OK != (status = ENGAPIStorageGetDeviceAndSATCRIdFromLNBMode(
                (UBYTE)satcr_device_list[idx], &device_id, (UBYTE*)&satcr_index, &is_satcr))
                || (is_satcr != TRUE))
            {
                VWSS_LOG_ERROR(("ENGAPIStorageGetDeviceAndSATCRIdFromLNBMode failed.."));
                ret_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
            else if (OK != (status = ENGAPIStorageGetUserbandConfigList(&userband_config,
                            (UBYTE)satcr_device_list[idx], rf_index)))
            {
                VWSS_LOG_ERROR(("ENGAPIStorageGetUserbandConfigList failed.."));
                ret_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
            else
            {
                for (userband_idx = 0; userband_idx < max_userband; userband_idx++)
                {
                    if (!SYSTEM_STATUS_IS_OK(ret_status = VWS_JSON_AddItem(json_resp, NULL)))
                    {
                        VWSS_LOG_ERROR(("VWS_JSON_AddItem for user band loop failed.."));
                        break;
                    }
                    else if (!SYSTEM_STATUS_IS_OK(ret_status = VWS_JSON_StartObject(json_resp)))
                    {
                        VWSS_LOG_ERROR(("VWS_JSON_StartObject for user band loop failed.."));
                        break;
                    }

                    sprintf((char *)userband_id, "%hu",
                            userband_config.userbandnumber[userband_idx]);

                    VWS_Format_String_Property_To_JSON(json_resp,
                            JSON_REF_DEVICE_SETTINGS_USERBAND_ID,
                            (const char *) userband_id);

                    VWS_Format_Uint32_Property_To_JSON(json_resp,
                            JSON_REF_DEVICE_SETTINGS_USERBAND_FREQ,
                            (uint32_t) userband_config.frequency[userband_idx]);

                    if (userband_config.tuner_id[userband_idx])
                    {
                        sprintf((char *)tuner_id, "%hhu",
                                userband_config.tuner_id[userband_idx]-1);
                    }
                    else
                    {
                        sprintf((char *)tuner_id, "%s", TUNER_INVALID_STR);
                    }

                    VWS_Format_String_Property_To_JSON(json_resp,
                            JSON_REF_DEVICE_SETTINGS_USERBAND_TUNER,
                            (const char *) tuner_id);

                    if (!SYSTEM_STATUS_IS_OK(ret_status = VWS_JSON_EndObject(json_resp)))
                    {
                        VWSS_LOG_ERROR(("VWS_JSON_EndObject for user band loop failed.."));
                        break;
                    }
                }
            }

            *total_userband += max_userband;
        }

        if (SYSTEM_STATUS_IS_OK(ret_status))
        {
            if (!SYSTEM_STATUS_IS_OK(ret_status = VWS_JSON_EndArray(json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_EndArray for user band failed.."));
            }
        }
    }

    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

static SYSTEM_STATUS GetSTBUpTimeAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_OK;
    ULONG ticks = 0;

    VWSS_LOG_FN_ENTRY();

    if(OK == APIGetOSTime(&ticks))
    {
        if (SYSTEM_STATUS_IS_OK(ret_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
            REF_DEVICES_DEVICE_UP_TIME, (uint32_t)(ticks/TICKS_PER_SECOND))))
        {
            VWSS_LOG_INFO(("GetSTBUpTimeAndFrameJson   ticks[%lu] \n",ticks));
        }
    }
    else
    {
        /*These fields are not mandatory. Don't fail the query if ENGAPI fails*/
        VWSS_LOG_INFO(("APIGetOSTime failed !!!!"));
    }

    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

static SYSTEM_STATUS MapDeviceStorageStatus( STORAGE_DEVICE_STATUS device_status,
                                    UBYTE* device_status_str)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    const char* temp_string = NULL;

    VWSS_LOG_FN_ENTRY();

    switch (device_status)
    {
        case STORAGE_DEVICE_MOUNTING_START:
            temp_string = REF_DEVICES_STORAGE_DISK_STATUS_MOUNTING_START;
            break;
        case STORAGE_DEVICE_MOUNTING_SUCCESS:
            temp_string = REF_DEVICES_STORAGE_DISK_STATUS_MOUNTING_SUCCESS;
            break;
        case STORAGE_DEVICE_MOUNTING_FAIL:
            temp_string = REF_DEVICES_STORAGE_DISK_STATUS_MOUNTING_FAILED;
            break;
        case STORAGE_DEVICE_UNMOUNTING_START:
            temp_string = REF_DEVICES_STORAGE_DISK_STATUS_UNMOUNTING_START;
            break;
        case STORAGE_DEVICE_UNMOUNTING_SUCCESS:
            temp_string = REF_DEVICES_STORAGE_DISK_STATUS_UNMOUNTING_SUCCESS;
            break;
        case STORAGE_DEVICE_UNMOUNTING_FAIL:
            temp_string = REF_DEVICES_STORAGE_DISK_STATUS_UNMOUNTING_FAILED;
            break;
        case STORAGE_DEVICE_FORMAT_START:
            temp_string = REF_DEVICES_STORAGE_DISK_STATUS_FORMAT_START;
            break;
        case STORAGE_DEVICE_FORMAT_SUCCESS:
            temp_string = REF_DEVICES_STORAGE_DISK_STATUS_FORMAT_SUCCESS;
            break;
        case STORAGE_DEVICE_FORMAT_FAIL:
            temp_string = REF_DEVICES_STORAGE_DISK_STATUS_FORMAT_FAILED;
            break;
        case STORAGE_DEVICE_ACTIVATED:
            temp_string = REF_DEVICES_STORAGE_DISK_STATUS_ACTIVATED;
            break;
        case STORAGE_DEVICE_ACTIVATION_FAIL:
            temp_string = REF_DEVICES_STORAGE_DISK_STATUS_ACTIVATION_FAILED;
            break;
        case STORAGE_DEVICE_ACTIVATION_DISABLED:
            temp_string = REF_DEVICES_STORAGE_DISK_STATUS_ACTIVATION_DISABLED;
            break;
        case STORAGE_DEVICE_DEACTIVATED:
            temp_string = REF_DEVICES_STORAGE_DISK_STATUS_DEACTIVATED;
            break;
        case STORAGE_DEVICE_DEACTIVATION_FAIL:
            temp_string = REF_DEVICES_STORAGE_DISK_STATUS_DEACTIVATION_FAILED;
            break;
        case STORAGE_DEVICE_NOT_COMPATIBLE:
            temp_string = REF_DEVICES_STORAGE_DISK_STATUS_NOT_COMPATIBLE;
            break;
        case STORAGE_DEVICE_UNORDERLY_DEACTIVATED:
            temp_string = REF_DEVICES_STORAGE_DISK_STATUS_UNORDERLY_DEACTIVATED;
            break;
        case STORAGE_DEVICE_EVENT_UNDEF:
        default:
            temp_string = REF_DEVICES_STORAGE_DISK_STATUS_UNKNOWN;
            break;
    }

    if (temp_string)
    {
        status = (ERR_IS_NOTOK(strcpy_s((char *)device_status_str,
                 VWS_TEMP_STRING_LENGTH_32B, temp_string)))?
                 VWSS_API_STATUS_INTERNAL_SERVER_ERROR : VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetStorageDeviceStatusAndFrameJson(
                                                VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    STORAGE_DEVICE_STATUS device_status = STORAGE_DEVICE_EVENT_UNDEF;
    ULONG current_status = E_DEVICEMAN_POWER_STATE_UNDEF;

    VWSS_LOG_FN_ENTRY();

    /* ENGAPIPluggableDeviceGetMassStorageDeviceStatus is called to get the mass
       storage device status */
    if (OK != ENGAPIPluggableDeviceGetMassStorageDeviceStatus(&device_status))
    {
        status = VWSS_API_STATUS_ERROR;
        VWSS_LOG_ERROR(("ENGAPIPluggableDeviceGetMassStorageDeviceStatus failed "));

        /* ENGAPIPluggableDeviceGetMassStorageDeviceStatus API is failing for
           internal hard disk cases, so, if the above engine API fails, get HDD
           status using ENGAPISystemGetDeviceStatus API and update the HDD
           connection status */
        if (OK != ENGAPISystemGetDeviceStatus(DEVICE_TYPE_HDD,
            E_DEVICEMAN_DEVICE_DISK1, DEVICE_STATUS_MODE_POWER_STATE,
            &current_status))
        {
            VWSS_LOG_INFO(("ENGAPISystemGetDeviceStatus failed "));
        }
        else
        {
            status = VWSS_API_STATUS_OK;
            device_status = (E_DEVICEMAN_POWER_STATE_ON == current_status) ?
                        STORAGE_DEVICE_ACTIVATED : STORAGE_DEVICE_MOUNTING_FAIL;
        }
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = VWSS_SP_Ref_Devices_FrameStorageDevStatusJson(device_status,json_resp);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetHDDWhiteListedEnabledStatusAndFrameJson(
                                                    VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    BOOLEAN is_static_pvr_whitelist_enabled = FALSE;
    BOOLEAN is_hdd_whitelisted = FALSE;
    const char *hdd_authorized_str = NULL;

    VWSS_LOG_FN_ENTRY();

#if (defined ALIGN_WITH_OVP)  &&  (defined FEATURE_USB_XTVLITE)
    is_hdd_whitelisted = PLUGGABLEDEVICE_GetStaticPVRWhitelistValidationStatus();
    hdd_authorized_str = (is_hdd_whitelisted) ?
                            REF_DEVICES_STORAGE_DISK_STATUS_AUTHORIZED :
                            REF_DEVICES_STORAGE_DISK_STATUS_NOT_AUTHORIZED;
    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp,NULL)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem Failed for hdd_authorized_str"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp,NULL)))
    {
        /* Call VWS_JSON_AddItem with the param "NULL" twice, to add ","
            in the json response */
        VWSS_LOG_ERROR(("VWS_JSON_AddItem Failed for hdd_authorized_str"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddString(json_resp,
                                        (const char *)hdd_authorized_str)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddString for hdd_authorized_str failed.."));
    }
#elif (defined ALIGN_WITH_OVP)  && !(defined FEATURE_USB_XTVLITE)
    if (OK != CLIENT_IsStaticPVRWhiteListEnabled(&is_static_pvr_whitelist_enabled))
    {
        VWSS_LOG_ERROR(("CLIENT_IsStaticPVRWhiteListEnabled #### Error #### \
            unable to read default static pvr whitelist enable from the config file"));
    }
    else if (is_static_pvr_whitelist_enabled)
    {
        is_hdd_whitelisted = PLUGGABLEDEVICE_GetStaticPVRWhitelistValidationStatus();
        hdd_authorized_str = (is_hdd_whitelisted) ?
                                REF_DEVICES_STORAGE_DISK_STATUS_AUTHORIZED :
                                REF_DEVICES_STORAGE_DISK_STATUS_NOT_AUTHORIZED;
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp,NULL)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem Failed for hdd_authorized_str"));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp,NULL)))
        {
            /* Call VWS_JSON_AddItem with the param "NULL" twice, to add ","
                in the json response */
            VWSS_LOG_ERROR(("VWS_JSON_AddItem Failed for hdd_authorized_str"));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddString(json_resp,
                                            (const char *)hdd_authorized_str)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddString for hdd_authorized_str failed.."));
        }
    }
#endif

    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_SP_Ref_Devices_FrameStorageDevStatusJson(
                      ULONG device_status,VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE device_status_str[VWS_TEMP_STRING_LENGTH_32B] = {0};

    VWSS_LOG_FN_ENTRY();

    if (!json_resp)
    {
        VWSS_LOG_ERROR(("Invalid Parameter"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    if (!SYSTEM_STATUS_IS_OK(status = MapDeviceStorageStatus(
                                       device_status,device_status_str)))
    {
        VWSS_LOG_INFO(("MapDeviceStorageStatus failed "));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp,
                                    REF_DEVICES_STORAGE_DISK_STATUS)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem Failed for storageDeviceStatus"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartArray for storageDeviceStatus failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddString(json_resp,
                                        (const char *)device_status_str)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddString for storageDeviceStatus failed.."));
    }
    else
    {
        if (!SYSTEM_STATUS_IS_OK(status = GetHDDWhiteListedEnabledStatusAndFrameJson(
                                                                json_resp)))
        {
            VWSS_LOG_ERROR(("GetHDDWhiteListedEnabledStatusAndFrameJson Failed"));
        }
        VWS_JSON_EndArray(json_resp);
    }

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}
static SYSTEM_STATUS GetHardDiskStatusAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE device_type = DEVICE_TYPE_HDD;
    UBYTE device_id = E_DEVICEMAN_DEVICE_DISK1;
    UBYTE status_mode = DEVICE_STATUS_MODE_FAILED_STATE;
    const char *current_status_str = NULL;
    ULONG current_status = 0;

    VWSS_LOG_FN_ENTRY();

    do
    {
/*
  ENGAPISystemGetDeviceStatus is called with status_mode as DEVICE_STATUS_MODE_FAILED_STATE,
  and verified if current_status is DEVICEINFO_DISK_STATE_FAILED. If not then ENGAPISystemGetDeviceStatus
  would called with status_mode as DEVICE_STATUS_MODE_POWER_STATE to get proper Hard disk power state
*/
        if (OK != ENGAPISystemGetDeviceStatus(device_type, device_id,
            status_mode,&current_status))
        {
            VWSS_LOG_INFO(("GetHddStatusAndFrameJson : ENGAPISystemGetDeviceStatus failed "));
            /*These fields are not mandatory. Don't fail the query if ENGAPI fails*/
            break;
        }
        else if(DEVICEINFO_DISK_STATE_FAILED == current_status)
        {
            current_status_str = REF_DEVICES_STATE_POWER_UNKNOWN;
        }
        else
        {
            status_mode = DEVICE_STATUS_MODE_POWER_STATE;
            if (OK == ENGAPISystemGetDeviceStatus(device_type, device_id,
                status_mode, &current_status))
            {
                switch(current_status)
                {
                    case E_DEVICEMAN_POWER_STATE_ON:
                            current_status_str = REF_DEVICES_STATE_POWER_ON;
                        break;
                    case E_DEVICEMAN_POWER_STATE_OFF:
                            current_status_str = REF_DEVICES_STATE_POWER_OFF;
                        break;
                    case E_DEVICEMAN_POWER_STATE_TURNING_ON:
                            current_status_str = REF_DEVICES_STATE_POWER_TURNING_ON;
                        break;
                    case E_DEVICEMAN_POWER_STATE_TURNING_OFF:
                            current_status_str = REF_DEVICES_STATE_POWER_TURNING_OFF;
                        break;
                    case E_DEVICEMAN_POWER_STATE_UNDEF:
                    default:
                            current_status_str = REF_DEVICES_STATE_POWER_UNKNOWN;
                        break;
                }
            }
            else
            {
                VWSS_LOG_ERROR(("GetHddStatusAndFrameJson : ENGAPISystemGetDeviceStatus failed "));
                /*These fields are not mandatory. Don't fail the query if ENGAPI fails*/
                break;
            }
        }
        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
        REF_DEVICES_HARD_DISK_POWER_STATUS, (const char *)current_status_str)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed for HDD Status "));
        }
        else
        {
            status = VWSS_API_STATUS_OK;
            VWSS_LOG_INFO(("REF_DEVICES_HARD_DISK_POWER_STATUS: hdd_status %s",(char *)current_status_str));
        }

    }while(0);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

#ifdef FEATURE_MEDIA_GATEWAY
static SYSTEM_STATUS GetHDDFormatStatusAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    const char *current_status_str = NULL;

    VWSS_LOG_FN_ENTRY();

    if (ENGAPIXtvControlIsHDDFormatedInitated())
    {
        current_status_str = REF_DEVICES_HDD_FORMAT_INPROGRESS;
    }
    else
    {
        current_status_str = REF_DEVICES_HDD_FORMAT_NOT_INPROGRESS;
    }

    if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
            REF_DEVICES_HDD_FORMAT_STATUS, (const char *)current_status_str)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed to get HDD format status "));
    }
    else
    {
        status = VWSS_API_STATUS_OK;
        VWSS_LOG_INFO(("REF_DEVICES_HDD_FORMAT_STATUS: hdd_status %s",(char *)current_status_str));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetNVResetStatusAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    const char *current_status_str = NULL;

    VWSS_LOG_FN_ENTRY();

    if (!ENGAPIStorageIsSetupDone())
    {
        current_status_str = REF_DEVICES_NVRAM_RESET_INPROGRESS;
    }
    else
    {
        current_status_str = REF_DEVICES_NVRAM_NOT_RESETED;
    }

    if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
            REF_DEVICES_NVRAM_RESET_STATUS, (const char *)current_status_str)))
    {
        VWSS_LOG_ERROR(("GetNVResetStatusAndFrameJson Failed to get NVRAM reset status "));
    }
    else
    {
        status = VWSS_API_STATUS_OK;
        VWSS_LOG_INFO(("REF_DEVICES_NVRAM_RESET_STATUS: nv_reset_status %s",(char *)current_status_str));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetMaxNoOfCDAllowedAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS   status = VWSS_API_STATUS_OK;
    uint32_t        max_horizontal_streaming_session = 0;

    VWSS_LOG_FN_ENTRY();

    max_horizontal_streaming_session = (uint32_t)HNSMS_GetMaxHorizontalStreamingSession();

    if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(json_resp,
        JSON_REF_DEVICE_NO_OF_CD_ALLOWED, max_horizontal_streaming_session)))
    {
        VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON Max no of CD Allowed failed status[0x%x]",status));
    }
    else
    {
        VWSS_LOG_INFO(("JSON_REF_DEVICE_NO_CD_ALLOWED: max_horizontal_streaming_session %ds",max_horizontal_streaming_session));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}
static SYSTEM_STATUS GetNoOfCDConnectedAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS   status = VWSS_API_STATUS_OK;
    uint32_t        current_horizontal_streaming_session = 0;

    VWSS_LOG_FN_ENTRY();

    current_horizontal_streaming_session = HNSMS_SessionGetNumberOfActiveStreamingClients();
    if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(json_resp,
        JSON_REF_DEVICE_NO_OF_CD_CONNECTED, current_horizontal_streaming_session)))
    {
        VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON Max no of current no of CD failed status[0x%x]",status));
    }
    else
    {
        VWSS_LOG_INFO(("JSON_REF_DEVICE_NO_CD_ALLOWED: current_horizontal_streaming_session %ds",current_horizontal_streaming_session));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetNoOfIPClientConnectedAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS   status = VWSS_API_STATUS_OK;
    uint32_t        current_vertical_streaming_session = 0;

    VWSS_LOG_FN_ENTRY();

    current_vertical_streaming_session = (uint32_t)HNSMS_SessionGetNumberOfVerticalSessions();
    if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(json_resp,
        JSON_REF_DEVICE_NO_OF_IP_CLIENT_CONNECTED, current_vertical_streaming_session)))
    {
        VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON Max no of IP Client failed status[0x%x]",status));
    }
    else
    {
        VWSS_LOG_INFO(("JSON_REF_DEVICE_NO_CD_ALLOWED: current_vertical_streaming_session %ds",current_vertical_streaming_session));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}
#endif /*FEATURE_MEDIA_GATEWAY*/

static SYSTEM_STATUS GetBouquetVersionAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    UBYTE version_number_string_value[VWSS_MAX_VERSION_STRING_LEN] = {'\0'};
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE version_number = 0;

    VWSS_LOG_FN_ENTRY();

    if(OK != ENGAPIDiagnosticsGetTableVersion(SUB_TABLE_TYPE_BAT, NULL, &version_number))
    {
        /*These fields are not mandatory. Don't fail the query if ENGAPI fails*/
        VWSS_LOG_INFO(("GetBouquetVersionAndFrameJson : GetTableVersion failed "));
    }
    else
    {
        APPBASE_Itoa(version_number, (UBYTE *)&(version_number_string_value), DECIMAL_BASE);

        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
            REF_DEVICES_BOUQUET_VERSION, (const char *)version_number_string_value)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed for Bouquet Version "));
        }
        else
        {
            status = VWSS_API_STATUS_OK;
            VWSS_LOG_INFO(("GetBouquetVersionAndFrameJson: bouquet version %s",
                (char *)version_number_string_value));
        }
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}


static SYSTEM_STATUS GetHdmiStatusAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, JSON_REF_DEVICE_HDMI_STATUS)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for HDMIStatus failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject for HDMIStatus failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = GetHDMIInfo(json_resp)))
    {
        VWSS_LOG_ERROR(("GetHDMIInfo failed.."));
    }
    else if (SYSTEM_STATUS_IS_OK(status))
    {
        status = VWS_JSON_EndObject(json_resp);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetSubscriptionInfo(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    SUBSCRIPTION_EXPIRATION_INFO  subscription_expiration_info = {0};
    UBYTE threshold_type_buf[VWS_TEMP_STRING_LENGTH_32B] = {'\0'};
    UBYTE currency_code[CURRENCY_CODE_STR_LEN + 1] = {0};

    VWSS_LOG_FN_ENTRY();
    if (OK != ENGAPIVideoguardGetSubscriptionExpiryInfo(&subscription_expiration_info))
    {
        VWSS_LOG_ERROR(("ENGAPIVideoguardGetSubscriptionExpiryInfo failed api_status[%d] ",status));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, JSON_REF_DEVICE_SUB_INFO)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for SubscriptionInfo failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject for SubscriptionInfo failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = MapThresholdType(subscription_expiration_info.threshold_type, threshold_type_buf)))
    {
        VWSS_LOG_ERROR(("MapThresholdType Failed!!"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
        JSON_REF_DEVICE_SUB_INFO_THRESHOLD_TYPE, (const char*)threshold_type_buf)))
    {
        VWSS_LOG_ERROR(("Error in  VWS_Format_Uint32_Property_To_JSON  for JSON_REF_DEVICE_SUB_INFO_THRESHOLD_TYPE!!"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(json_resp,
        JSON_REF_DEVICE_SUB_INFO_DAYS_REMAINING, (uint32_t)subscription_expiration_info.days_remaining)))
    {
        VWSS_LOG_ERROR(("Error in  VWS_Format_Uint32_Property_To_JSON for JSON_REF_DEVICE_SUB_INFO_DAYS_REMAINING!!"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(json_resp,
        JSON_REF_DEVICE_SUB_INFO_MIN_RECHARGE_AMOUNT, (uint32_t)subscription_expiration_info.min_recharge_amount)))
    {
        VWSS_LOG_ERROR(("Error in  VWS_Format_Uint32_Property_To_JSON for JSON_REF_DEVICE_SUB_INFO_MIN_RECHARGE_AMOUNT!!"));
    }
     else
    {
        if (subscription_expiration_info.currency_code[0] != '\0')
        {
            if (EOK != memcpy_s(currency_code,CURRENCY_CODE_STR_LEN,subscription_expiration_info.currency_code,CURRENCY_CODE_STR_LEN))
            {
                status = VWSS_API_STATUS_ERROR;
                VWSS_LOG_ERROR(("memcpy_s failed !!"));
            }
            else
            {
                currency_code[CURRENCY_CODE_STR_LEN] = '\0';
                status = VWS_Format_String_Property_To_JSON(json_resp,
                    JSON_REF_DEVICE_CURRENCY_SYMBOL, (UBYTE *)&currency_code);
                VWSS_LOG_INFO(("GetSubscriptionInfo is currency_code %s", subscription_expiration_info.currency_code));
            }
        }
        if (SYSTEM_STATUS_IS_OK(status))
        {
            status = VWS_JSON_EndObject(json_resp);
            VWSS_LOG_INFO(("GetSubscriptionInfo is successful "));
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapThresholdType(UBYTE threshold_type, _out_ UBYTE *threshold_type_str)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    const char* temp_string = NULL;

    VWSS_LOG_FN_ENTRY();

    switch (threshold_type)
    {
    case THRESHOLD_TYPE_SAFE:
        temp_string = JSON_REF_DEVICE_SUB_INFO_THRESHHOLD_TYPE_SAFE;
        break;

    case THRESHOLD_TYPE_WARNING:
        temp_string = JSON_REF_DEVICE_SUB_INFO_THRESHHOLD_TYPE_WARNING;
        break;

    case THRESHOLD_TYPE_CRITICAL:
        temp_string = JSON_REF_DEVICE_SUB_INFO_THRESHHOLD_TYPE_CRITICAL;
        break;

    case THRESHOLD_TYPE_ELAPSED:
        temp_string = JSON_REF_DEVICE_SUB_INFO_THRESHHOLD_TYPE_ELAPSED;
        break;

    default :
        temp_string = JSON_REF_DEVICE_SUB_INFO_INVALID;
        VWSS_LOG_INFO((" Invalid threshold type :[%d]",threshold_type));
    }

    status = (ERR_IS_NOTOK(strcpy_s((char *)threshold_type_str,
                VWS_TEMP_STRING_LENGTH_32B, temp_string)))?
                VWSS_API_STATUS_INTERNAL_SERVER_ERROR : VWSS_API_STATUS_OK;

    VWSS_LOG_FN_EXIT(status);
    return status;
}

#ifdef FEATURE_IVG
static SYSTEM_STATUS GetCustomerInfoAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE customer_id[SUBSCRIBER_URI_MAX_LENGTH] = {0};
    UBYTE rtn_string[RTN_LENGTH + 1] = {0};

    VWSS_LOG_FN_ENTRY();

    if (OK != ENGAPIVideoGuardGetCustomerInfo(customer_id, rtn_string))
    {
        VWSS_LOG_ERROR(("ENGAPIVideoGuardGetCustomerInfo failed !!"));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, JSON_REF_DEVICE_CUSTOMER_INFO)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for CustomerInfo failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject for CustomerInfo failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
        JSON_REF_DEVICE_CUSTOMER_INFO_REG_TEL_NUM, (const char *)rtn_string)))
    {
        VWSS_LOG_ERROR(("Error while setting JSON_REF_DEVICE_CUSTOMER_INFO_REG_TEL_NUM !!"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
        JSON_REF_DEVICE_CUSTOMER_INFO_CUSTOMER_ID, (const char *)customer_id)))
    {
        VWSS_LOG_ERROR(("Error while setting JSON_REF_DEVICE_CUSTOMER_INFO_CUSTOMER_ID !!"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = GetCustomerInfoRtnStatus(json_resp, rtn_string)))
    {
        VWSS_LOG_ERROR(("Error while setting JSON_REF_DEVICE_CUSTOMER_INFO_RTN_STATUS !!"));
    }
    else
    {
        status = VWS_JSON_EndObject(json_resp);
        VWSS_LOG_INFO(("GetCustomerInfoAndFrameJson is successful "));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetCustomerInfoRtnStatus(VWS_JSON_Context_t *json_resp, UBYTE *rtn_string)
{
    SYSTEM_STATUS       status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    const char          *rtn_status = NULL;
    STORAGE_RTN_INFO    rtn_info = {0};
    int32_t             memdiff = 0;

    VWSS_LOG_FN_ENTRY();

    if (OK != STORAGE_API_GetRTNInfo(&rtn_info))
    {
        VWSS_LOG_ERROR(("STORAGE_API_GetRTNInfo failed."));
    }
    else
    {
        if (rtn_info.rtn[0] == 0)
        {
            rtn_status = JSON_REF_DEVICE_CUSTOMER_INFO_RTN_STATUS_NEW;
        }
        else if ((EOK == memcmp_s((const void *) rtn_info.rtn, (rsize_t) EPGE_NV_MAX_RTN_SIZE,
            (const void *) rtn_string, (rsize_t) RTN_LENGTH, &memdiff)) && (memdiff != 0))
        {
            rtn_status = JSON_REF_DEVICE_CUSTOMER_INFO_RTN_STATUS_CHANGED;
        }
        else
        {
            rtn_status = JSON_REF_DEVICE_CUSTOMER_INFO_RTN_STATUS_EXISTING;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                JSON_REF_DEVICE_CUSTOMER_INFO_RTN_STATUS, rtn_status)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for rtnStatus failed.."));
        }
        else
        {
            status = VWSS_API_STATUS_OK;
        }
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}
#endif /* FEATURE_IVG */

#ifdef FEATURE_ACCOUNT_BALANCE

static void GetAccountBalanceBitSetInfo(BOOLEAN *is_display_bit_set,
    BOOLEAN *is_calculate_bit_set)
{
    UBYTE display_bit_pos = 0;
    UBYTE calculate_bit_pos = 0;
    UBYTE *region_data_block = NULL;

    if (OK == CLIENT_GetAccountBalanceBitPositions(&display_bit_pos,
        &calculate_bit_pos))
    {
        if (OK == ENGAPIVideoguardGetCARegionData (CARD_PERSONAL_AREA_A, &region_data_block))
        {
            *is_display_bit_set = (region_data_block[display_bit_pos / NO_BITS_IN_BYTE] &
                (0x01 << (display_bit_pos % NO_BITS_IN_BYTE)))?TRUE:FALSE;
            *is_calculate_bit_set = (region_data_block[calculate_bit_pos / NO_BITS_IN_BYTE] &
                (0x01 << (calculate_bit_pos % NO_BITS_IN_BYTE)))?TRUE:FALSE;
        }
    }
}

static SYSTEM_STATUS GetAccountInfoAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    ACCOUNT_BALANCE_INFO  account_balance_info = {0};
    UBYTE mjd_to_yymmdd[VWS_TEMP_STRING_LENGTH_32B] = {'\0'};
    UBYTE currency_code[CURRENCY_CODE_STR_LEN + 1] = {0};
    STATUS api_status = ERROR;
    ULONG current_balance = 0;
    BOOLEAN is_display_bit_set = FALSE;
    BOOLEAN is_calculate_bit_set = TRUE;

    VWSS_LOG_FN_ENTRY();

    GetAccountBalanceBitSetInfo(&is_display_bit_set, &is_calculate_bit_set);

    /*Display the account balance info if the display_bit in the card is not set.*/
    if (FALSE == is_display_bit_set)
    {
        api_status = ENGAPIVideoguardGetAccountBalanceInfo(&account_balance_info);
    }
    else
    {
        VWSS_LOG_FN_EXIT(status);
        return VWSS_API_STATUS_OK;
    }

    /*Display the account balance as orignal balance if the calculate_bit is not
    set on the card, else display the current balance.*/
    if (FALSE == is_calculate_bit_set)
    {
        current_balance = account_balance_info.original_balance;
    }
    else
    {
        current_balance = account_balance_info.current_balance;
    }

    if (OK != api_status)
    {
        VWSS_LOG_ERROR(("ENGAPIVideoguardGetAccountBalanceInfo failed api_status[%d] ",api_status));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, JSON_REF_DEVICE_ACCOUNT_INFO)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for AccountInfo failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject for AccountInfo failed.."));
    }
    else if (OK != ENGAPIAppBaseConvertMJDToYYMMDDString((ULONG)account_balance_info.balance_generation_date,&mjd_to_yymmdd))
    {
        status = VWSS_API_STATUS_ERROR;
        VWSS_LOG_ERROR(("Conversion of balance generation date from MJD To YYMMDD failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_ACCOUNT_INFO_BAL_GEN_DATE, (const char*)mjd_to_yymmdd)))
    {
        VWSS_LOG_ERROR(("Error in  VWS_Format_Uint32_Property_To_JSON  for JSON_REF_DEVICE_ACCOUNT_INFO_BAL_GEN_DATE!!"));
    }
    else if (OK != ENGAPIAppBaseConvertMJDToYYMMDDString((ULONG)account_balance_info.previous_recharge_date,&mjd_to_yymmdd))
    {
        status = VWSS_API_STATUS_ERROR;
        VWSS_LOG_ERROR(("Conversion of previous recharge date from MJD To YYMMDD failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_ACCOUNT_INFO_PREV_RECHARGE_DATE, (const char*)mjd_to_yymmdd)))
    {
        VWSS_LOG_ERROR(("Error in  VWS_Format_Uint32_Property_To_JSON for JSON_REF_DEVICE_ACCOUNT_INFO_PREV_RECHARGE_DATE!!"));
    }
    else if (OK != ENGAPIAppBaseConvertMJDToYYMMDDString((ULONG)account_balance_info.next_recharge_date,&mjd_to_yymmdd))
    {
        status = VWSS_API_STATUS_ERROR;
        VWSS_LOG_ERROR(("Conversion of next recharge date from MJD To YYMMDD failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_ACCOUNT_INFO_NEXT_RECHARGE_DATE, (const char*)mjd_to_yymmdd)))
    {
        VWSS_LOG_ERROR(("Error in  VWS_Format_Uint32_Property_To_JSON for JSON_REF_DEVICE_ACCOUNT_INFO_NEXT_RECHARGE_DATE!!"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_ACCOUNT_INFO_ORIGINAL_BAL, (uint32_t)account_balance_info.original_balance)))
    {
        VWSS_LOG_ERROR(("Error in  VWS_Format_Uint32_Property_To_JSON for JSON_REF_DEVICE_ACCOUNT_INFO_ORIGINAL_BAL!!"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_ACCOUNT_INFO_CURRENT_BAL, (uint32_t)current_balance)))
    {
        VWSS_LOG_ERROR(("Error in  VWS_Format_Uint32_Property_To_JSON for JSON_REF_DEVICE_ACCOUNT_INFO_CURRENT_BAL!!"));
    }
     else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_ACCOUNT_INFO_DAILY_BURN_RATE, (uint32_t)account_balance_info.daily_burn_rate)))
    {
        VWSS_LOG_ERROR(("Error in  VWS_Format_Uint32_Property_To_JSON for JSON_REF_DEVICE_ACCOUNT_INFO_DAILY_BURN_RATE!!"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_ACCOUNT_INFO_PREV_RECHARGE_AMT, (uint32_t)account_balance_info.previous_recharge_amount)))
    {
        VWSS_LOG_ERROR(("Error in  VWS_Format_Uint32_Property_To_JSON for JSON_REF_DEVICE_ACCOUNT_INFO_PREV_RECHARGE_AMT!!"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_ACCOUNT_INFO_MONTHLY_RENTAL, (uint32_t)account_balance_info.monthly_rent)))
    {
        VWSS_LOG_ERROR(("Error in  VWS_Format_Uint32_Property_To_JSON for JSON_REF_DEVICE_ACCOUNT_INFO_MONTHLY_RENTAL!!"));
    }
    else
    {
        if (account_balance_info.currency_code[0] != '\0')
        {
            if (EOK != memcpy_s(currency_code,CURRENCY_CODE_STR_LEN,account_balance_info.currency_code,CURRENCY_CODE_STR_LEN))
            {
                status = VWSS_API_STATUS_ERROR;
                VWSS_LOG_ERROR(("memcpy_s failed !!"));
            }
            else
            {
                currency_code[CURRENCY_CODE_STR_LEN] = '\0';
                status = VWS_Format_String_Property_To_JSON(json_resp,
                    JSON_REF_DEVICE_CURRENCY_SYMBOL, (UBYTE *)&currency_code);
                VWSS_LOG_INFO(("GetAccountInfoAndFrameJson is currency_code %s", account_balance_info.currency_code));
            }
        }
        if (SYSTEM_STATUS_IS_OK(status))
        {
            status = VWS_JSON_EndObject(json_resp);
            VWSS_LOG_INFO(("GetAccountInfoAndFrameJson is successful "));
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}
#endif /* FEATURE_ACCOUNT_BALANCE */

static SYSTEM_STATUS GetHDMIInfo(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    SYSTEM_STATUS api_status = VWSS_API_STATUS_ERROR;
    DIAGNOSTIC_PARAMETER  diag_param = {{0}};
    BYTE manufacturer_name[EEDID_MANUFACTURER_SIZE] = {0};
    BYTE serial_no[EEDID_SERIAL_NUMBER_SIZE]= {0};
    BYTE model_name[EEDID_NAME_SIZE]= {0};
    UBYTE hdmi_connection_state_str[VWS_TEMP_STRING_LENGTH_16B] = {'\0'};

    VWSS_LOG_FN_ENTRY();

    diag_param.eedid_diags.manufacturer = (BYTE *)&manufacturer_name;
    diag_param.eedid_diags.model = (BYTE *)&serial_no;
    diag_param.eedid_diags.name = (BYTE *)&model_name;
    diag_param.eedid_diags.hdmi_coonection_status = HDMI_NOT_CONNECTED;

/* As HDMI is mandatory param as per REF Schema, sending dummy data incase of failure */
    if(OK != (api_status = ENGAPIDiagnosticsGetEDIDDiagnostics(&diag_param)))
    {
        VWSS_LOG_ERROR(("ENGAPIDiagnosticsGetEDIDDiagnostics failed api_status[%d] ",api_status));
    }

    /* IPDTH-31991, SUNKING TV details are coming with ASCII Control characters, to remove those*/
    if( !SYSTEM_STATUS_IS_OK(api_status = VWS_UTIL_AsciiCCStrip((uint8_t *)diag_param.eedid_diags.manufacturer,IS_CTRL_CHAR)))
    {
        VWSS_LOG_ERROR(("VWS_UTIL_AsciiCCStrip failed  api_status[%d] for manufacturer",api_status));
    }

    if( !SYSTEM_STATUS_IS_OK(api_status = VWS_UTIL_AsciiCCStrip((uint8_t *)diag_param.eedid_diags.model,IS_CTRL_CHAR)))
    {
         VWSS_LOG_ERROR(("VWS_UTIL_AsciiCCStrip failed  api_status[%d] for model",api_status));
    }

    if( !SYSTEM_STATUS_IS_OK(api_status= VWS_UTIL_AsciiCCStrip((uint8_t *)diag_param.eedid_diags.name,IS_CTRL_CHAR)))
    {
        VWSS_LOG_ERROR(("VWS_UTIL_AsciiCCStrip failed  api_status[%d] for name",api_status));
    }

    if (!SYSTEM_STATUS_IS_OK(api_status = VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_HDMI_MANUFACTURER_NAME, (const char *)diag_param.eedid_diags.manufacturer)))
    {
        VWSS_LOG_ERROR(("Error in  VWS_Format_String_Property_To_JSON !!"));
    }
    else if (!SYSTEM_STATUS_IS_OK(api_status = VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_SERIAL_NO, (const char *)diag_param.eedid_diags.model)))
    {
        VWSS_LOG_ERROR(("Error in  VWS_Format_String_Property_To_JSON !!"));
    }
    else if (!SYSTEM_STATUS_IS_OK(api_status = VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_HDMI_MODEL_NAME, (const char *)diag_param.eedid_diags.name)))
    {
        VWSS_LOG_ERROR(("Error in  VWS_Format_String_Property_To_JSON !!"));
    }
    else if (!SYSTEM_STATUS_IS_OK(api_status = MapHDMIConnectionState(diag_param,
        (UBYTE *)hdmi_connection_state_str)))
    {
        VWSS_LOG_ERROR(("MapHDMIConnectionState failed !!"));
    }
    else if (!SYSTEM_STATUS_IS_OK(api_status = VWS_Format_String_Property_To_JSON(json_resp,
                JSON_REF_DEVICE_HDMI_CONNECTION_STATE, (const char *)hdmi_connection_state_str)))
    {
        VWSS_LOG_ERROR(("Error in VWS_Format_Uint32_Property_To_JSON."));
    }
#ifdef FEATURE_HDSUPPORT
    else if (!SYSTEM_STATUS_IS_OK(api_status = GetPreferredHDResolution(json_resp)))
    {
        VWSS_LOG_ERROR(("GetPreferredHDResolution failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(api_status = GetSupportedResolutionandFrameJson(json_resp)))
    {
        VWSS_LOG_ERROR(("GetSupportedResolutionandFrameJson failed.."));
    }
#endif /* FEATURE_HDSUPPORT */
    else if (!SYSTEM_STATUS_IS_OK(api_status = GetHDCPState(json_resp)))
    {
        VWSS_LOG_ERROR(("GetHDCPState failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(api_status = GetVideoResolution(json_resp)))
    {
        VWSS_LOG_ERROR(("GetVideoResolution failed.."));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

#ifdef FEATURE_HDSUPPORT
static SYSTEM_STATUS GetPreferredHDResolution(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    SYSTEM_STATUS api_status = VWSS_API_STATUS_ERROR;
    VIDEO_MODE video_mode = {0};
    UBYTE video_resolution_buf[VWS_TEMP_STRING_LENGTH_32B] = {'\0'};

    VWSS_LOG_FN_ENTRY();

    video_mode.resolution = DR_AUTO;

    if(OK != (api_status = ENGAPIHIDEFGetActiveResolution(HDMI_AV_PORT, &video_mode)))
    {
        VWSS_LOG_ERROR(("ENGAPIHIDEFGetActiveResolution failed api_status[%d]",api_status));
    }

    if (!SYSTEM_STATUS_IS_OK(api_status = MapVideoResolutionToString(video_mode,
        video_resolution_buf)))
    {
        VWSS_LOG_ERROR(("MapResolution failed !!"));
    }
    else if (!SYSTEM_STATUS_IS_OK(api_status = (VWS_Format_String_Property_To_JSON(json_resp,
              JSON_REF_DEVICE_PREFERRED_RESOLUTIONS, (const char*)video_resolution_buf))))
    {
         VWSS_LOG_ERROR(("Error in VWS_Format_Uint32_Property_To_JSON."));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetSupportedResolutionandFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    STATUS sys_status = ERROR;
    DIAGNOSTIC_PARAMETER  diag_param = {{0}};
    UBYTE port = HDMI_AV_PORT;
    int video_mode_index = 0;
    UBYTE video_resolution_buf[VWS_TEMP_STRING_LENGTH_64B] = {0};
    UBYTE video_refresh_rate_buf[VWS_TEMP_STRING_LENGTH_64B] = {0};

    VWSS_LOG_FN_ENTRY();

    do
    {
        diag_param.eedid_diags.vid_modes_supported = (VIDEO_MODES_SUPPORTED *)VWS_alloc(sizeof(VIDEO_MODES_SUPPORTED));
        if (!diag_param.eedid_diags.vid_modes_supported)
        {
            VWSS_LOG_ERROR(("VWS_alloc failed"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        memset_s ((void *)diag_param.eedid_diags.vid_modes_supported, sizeof(VIDEO_MODES_SUPPORTED),
            0, sizeof(VIDEO_MODES_SUPPORTED));

        if (OK != (sys_status = ENGAPIDiagnosticsGetEDIDDiagnostics(&diag_param)))
        {
            VWSS_LOG_ERROR(("ENGAPIDiagnosticsGetEDIDDiagnostics failed sys_status[%d] ",sys_status));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp,
            JSON_REF_DEVICE_SUPPORTED_RESOLUTIONS)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem for Supported resolutions failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartArray for supportedResolutions failed.."));
        }
        else
        {
            for (video_mode_index=0; video_mode_index<diag_param.eedid_diags.vid_modes_supported->num_of_vid_modes; video_mode_index++)
            {
                if (!(diag_param.eedid_diags.vid_modes_supported->vid_mode[video_mode_index].resolution) &&
                    !(diag_param.eedid_diags.vid_modes_supported->vid_mode[video_mode_index].refresh_rate))
                {
                    break;
                }

                if( video_mode_index != 0)
                {
                    status = VWS_JSON_AddItem(json_resp, NULL);
                }

                if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
                {
                    VWSS_LOG_ERROR(("VWS_JSON_StartObject for Supported Resolution failed.."));
                }
                else if (!SYSTEM_STATUS_IS_OK(status = MapVideoResolutionToString(
                    diag_param.eedid_diags.vid_modes_supported->vid_mode[video_mode_index],video_resolution_buf)))
                {
                    VWSS_LOG_ERROR(("MapVideoResolutionToString Failed!!"));
                }
                else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                    JSON_REF_DEVICE_VIDEO_RESOLUTION, (const char*)video_resolution_buf)))
                {
                    VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed."));
                }
                else if (!SYSTEM_STATUS_IS_OK(status = MapVideoRefreshRateToString(
                    diag_param.eedid_diags.vid_modes_supported->vid_mode[video_mode_index],video_refresh_rate_buf)))
                {
                    VWSS_LOG_ERROR(("MapVideoRefreshRateToString Failed!!"));
                }
                else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                    JSON_REF_DEVICE_VIDEO_REFRESH_RATE, (const char*)video_refresh_rate_buf)))
                {
                    VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed."));
                }
                else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
                {
                    VWSS_LOG_ERROR(("VWS_JSON_EndObject failed."));
                }

                VWSS_LOG_INFO(("video_resolution_buf:%s",video_resolution_buf));
                VWSS_LOG_INFO(("video_refresh_rate_buf:%s",video_refresh_rate_buf));
            }

            if (SYSTEM_STATUS_IS_OK(status))
            {
                status = VWS_JSON_EndArray(json_resp);
            }
        }
    }while(0);

    if (diag_param.eedid_diags.vid_modes_supported)
    {
      VWS_free(diag_param.eedid_diags.vid_modes_supported);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

#endif /* FEATURE_HDSUPPORT */

static SYSTEM_STATUS GetHDCPState(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    SYSTEM_STATUS api_status = VWSS_API_STATUS_ERROR;
    DIAGNOSTIC_PARAMETER  diag_param = {{0}};
    UBYTE hdcp_state_str[VWS_TEMP_STRING_LENGTH_16B] = {'\0'};

    VWSS_LOG_FN_ENTRY();

    diag_param.eedid_diags.hdcp_status = HDCP_RX_NO_HDCP_SUPPORT;

    if(OK != (api_status = ENGAPIDiagnosticsGetEDIDDiagnostics(&diag_param)))
    {
        VWSS_LOG_ERROR(("ENGAPIDiagnosticsGetEDIDDiagnostics failed api_status[%d]",api_status));
    }

    if (!SYSTEM_STATUS_IS_OK(api_status = MapHdcpStatus(diag_param, (UBYTE *)hdcp_state_str)))
    {
        VWSS_LOG_ERROR(("MapHdcpStatus failed !!"));
    }
    else if (!SYSTEM_STATUS_IS_OK(api_status = VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_HDCP_STATE, (const char *)hdcp_state_str)))
    {
        VWSS_LOG_ERROR(("Error in VWS_Format_Uint32_Property_To_JSON."));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapHDMIConnectionState(DIAGNOSTIC_PARAMETER diag_param,
    UBYTE *hdmi_connection_state_str)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    const char *hdmi_connect_state_ptr = NULL;
    VWSS_LOG_FN_ENTRY();

    switch (diag_param.eedid_diags.hdmi_coonection_status)
    {
        case HDMI_NOT_CONNECTED:
            hdmi_connect_state_ptr = "NOT_CONNECTED";
            break;
        case HDMI_CONNECTED:
            hdmi_connect_state_ptr = "HDMI";
            break;
        default :
            VWSS_LOG_ERROR(("Invalid HDMI state."));
            status = VWSS_API_STATUS_ERROR;
            break;
    }

    if(SYSTEM_STATUS_IS_OK(status) && hdmi_connect_state_ptr)
    {
        status = (ERR_IS_OK(strcpy_s((char *)hdmi_connection_state_str,
            VWS_TEMP_STRING_LENGTH_16B, (const char *)hdmi_connect_state_ptr)))?
                (VWSS_API_STATUS_OK):(VWSS_API_STATUS_ERROR);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapHdcpStatus(DIAGNOSTIC_PARAMETER diag_param, UBYTE *hdcp_state_str)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    const char *temp_hdcp_state = NULL;

    VWSS_LOG_FN_ENTRY();

    switch (diag_param.eedid_diags.hdcp_status)
    {
        case HDCP_DISABLED:
            temp_hdcp_state = "OFF";
            break;
        case HDCP_OK:
            temp_hdcp_state = "AUTHENTICATED";
            break;
        case HDCP_RX_NO_HDCP_SUPPORT:
            temp_hdcp_state = "NOT_COMPLIANT";
            break;
        case HDCP_AUTHENTICATE_ERROR:
        case HDCP_RX_BKSV_ERROR:
        case HDCP_TX_AKSV_ERROR:
        case HDCP_REPEATER_AUTHENTICATE_ERROR:
        case HDCP_LINK_FAILURE:
        case HDCP_RX_DEVICES_EXCEEDED:
        case HDCP_REPEATER_DEPTH_EXCEEDED:
        case HDCP_NOT_ENOUGH_MEM:
        case HDCP_NO_AUTHENTICATED_LINK:
        case HDCP_REPEATER_FIFO_NOT_READY:
            temp_hdcp_state = "FAILED";
            break;
        default:
            VWSS_LOG_ERROR(("Invalid HDCP state."));
            status = VWSS_API_STATUS_ERROR;
            break;
    }

    if(SYSTEM_STATUS_IS_OK(status) && temp_hdcp_state)
    {
        status = (ERR_IS_OK(strcpy_s((char *)hdcp_state_str,
            VWS_TEMP_STRING_LENGTH_16B,(const char *)temp_hdcp_state)))?
                (VWSS_API_STATUS_OK):(VWSS_API_STATUS_ERROR);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ProcessSatCrDeviceInfo(SP_REF_DEVICES_CONTEXT *ctx, BOOLEAN multiple_stcr_devices, USHORT rf_port_index)
{
    USERBAND_CONFIG userband_config = {0};
    SATCR_CONFIG satcr_config = {{0}};
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    USHORT satcr_index = 0;
    USHORT userband_idx = 0;
    UBYTE tuner_id = INVALID_TUNER_ID;
    PERSISTENT_LOCALE_CONTROL localeControl = {0};

    VWSS_LOG_FN_ENTRY();

    if (!ctx)
    {
        VWSS_LOG_ERROR(("Invalid Parameter"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    for (userband_idx = 0; userband_idx < MAX_USERBAND;
         userband_idx++)
    {
        if (multiple_stcr_devices)
        {
            satcr_index = ctx->payload_params.settings_params.satcr_device_index;
        }
        userband_config.userbandnumber = ctx->payload_params.settings_params.userband_config[rf_port_index].userbandnumber[userband_idx];
        userband_config.frequency = ctx->payload_params.settings_params.userband_config[rf_port_index].frequency[userband_idx];
        tuner_id = ctx->payload_params.settings_params.userband_config[rf_port_index].tuner_id[userband_idx];

        if (INVALID_TUNER_ID != tuner_id)
        {
            if (OK != ENGAPIStorageSetActiveUserbandConfigList(
                tuner_id, &userband_config, rf_port_index))
            {
                VWSS_LOG_ERROR(("ENGAPIStorageSetActiveUserbandConfigList failed"));
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
        }

        satcr_config.userbandnumber[userband_idx] = (USHORT)userband_config.userbandnumber;
        satcr_config.frequency[userband_idx] = (LONG)userband_config.frequency;
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        if (OK != ENGAPIStorageSetUserbandConfigList(
                       &satcr_config,rf_port_index))
        {
            VWSS_LOG_ERROR(("Storing User band details to NVRAM failed"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
#ifdef FEATURE_OPEN_APP_SUPPORT
        else if (OK != ENGAPIStorageGetLocaleControl(&localeControl))
        {
            VWSS_LOG_ERROR(("ENGAPIStorageGetLocaleControl failed"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        else
        {
            localeControl.regionID = CLIENT_GetDefaultDeliveryRegionId(SATCR_DEVICE_1);
            if (OK != ENGAPIStorageSetLocaleControl(&localeControl))
            {
                VWSS_LOG_ERROR(("ENGAPIStorageSetLocaleControl failed"));
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            }
        }
#endif
    }

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}


SYSTEM_STATUS VWSS_Ref_Devices_ProcessSetSatCrDevicesInfoRequest(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    USHORT rf_port_index = 0

    VWSS_LOG_FN_ENTRY();
    status = ProcessSatCrDeviceInfo(ctx, TRUE, rf_port_index);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_Ref_Devices_ProcessRFPortsPutRequest(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    USHORT rf_port_idx = 0;
    USHORT rf_port_index = 0

    VWSS_LOG_FN_ENTRY();

    for (rf_port_idx = 0; rf_port_idx < ctx->payload_params.settings_params.rf_port_count; rf_port_idx++)
    {
        rf_port_index = ctx->payload_params.settings_params.rf_port_index[rf_port_idx];
        status = ProcessSatCrDeviceInfo(ctx, TRUE, rf_port_index);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_Ref_Devices_ProcessSetUserBandInfoRequest(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    USHORT rf_port_index = 0

    VWSS_LOG_FN_ENTRY();

    status = ProcessSatCrDeviceInfo(ctx, FALSE, rf_port_index);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetAllVideoOutputSettings(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    PERSISTENT_VIDEO_CONTROL video_control = {{{{0}}}};
    VWSS_REF_GET_VIDEO_OUTPUT_SETTINGS video_output_settings[TOTAL_TV_TYPE] = {
                                   {REF_TV_TYPE_HD, GetHDVideoOutputSettings},
                                   {REF_TV_TYPE_SD, GetSDVideoOutputSettings}};

    VWSS_LOG_FN_ENTRY();

    if ( OK != (ENGAPIStorageGetVideoControl(&video_control)))
    {
        VWSS_LOG_ERROR(("ENGAPIStorageGetVideoControl Failed!!"));
    }
    else
    {
        if(REF_TV_TYPE_SD == video_control.tv_type)
        {
            /* Toggle the array index for SD video output settings(i.e. depending on the last
             * TV type stored in NVRAN) in the zeroth index, so that SD video output
             * will populate first in json response. This will display SD video output
             * TV settings */
            video_output_settings[0].tv_type = REF_TV_TYPE_SD;
            video_output_settings[0].get_video_output_settings = GetSDVideoOutputSettings;
            video_output_settings[1].tv_type = REF_TV_TYPE_HD;
            video_output_settings[1].get_video_output_settings = GetHDVideoOutputSettings;
        }
    }

    if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(
            json_resp, JSON_REF_DEVICE_VIDEO_OUTPUT_SETTINGS)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for video output settings failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartArray failed."));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject video output settings for tv_type[%d] failed..",
                                         video_output_settings[0].tv_type));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = video_output_settings[0].get_video_output_settings(json_resp)))
    {
        VWSS_LOG_ERROR(("VideoOutputSettings for tv_type[%d] Failed!!",
                                     video_output_settings[0].tv_type));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject for tv_type[%d] video output settings failed..",
                                         video_output_settings[0].tv_type));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, NULL)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem failed.."));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject for tv_type[%d] video output settings failed..",
                                         video_output_settings[1].tv_type));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = video_output_settings[1].get_video_output_settings(json_resp)))
    {
        VWSS_LOG_ERROR(("VideoOutputSettings for tv_type[%d] Failed!!",
                                         video_output_settings[1].tv_type));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject for tv_type[%d] video output settings failed..",
                                         video_output_settings[1].tv_type));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndArray(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndArray failed.."));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetHDVideoOutputSettings(VWS_JSON_Context_t *json_resp)
{
    NVRAM_HD_SETTINGS nvram_hd_settings = {0};
    UBYTE video_resolution_buf[VWS_TEMP_STRING_LENGTH_32B] = {'\0'};
    UBYTE video_refreshrate_buf[VWS_TEMP_STRING_LENGTH_32B] = {'\0'};
    UBYTE video_aspect_ratio_buf[VWS_TEMP_STRING_LENGTH_32B] = {'\0'};
    UBYTE video_output_buf[VWS_TEMP_STRING_LENGTH_32B] = {'\0'};
    UBYTE video_tv_format_buf[VWS_TEMP_STRING_LENGTH_32B]= {'\0'};
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    VIDEO_MODE video_mode = {0};
    UBYTE tv_type = REF_TV_TYPE_HD;

    VWSS_LOG_FN_ENTRY();

    if (OK != STORAGE_API_GetHDSettings(&nvram_hd_settings))
    {
        VWSS_LOG_ERROR(("STORAGE_API_GetHDSettings Failed!!"));
    }
    else
    {
        /*Adding Video resolution in JSON response*/
        if(DR_AUTO != nvram_hd_settings.active_video_mode)
        {
            video_mode.resolution = (nvram_hd_settings.active_video_mode & RESOLUTION_MASK) >> BIT_TO_SHIFT;
            video_mode.refresh_rate = (nvram_hd_settings.active_video_mode & REFRESH_RATE_MASK);
        }
        else
        {
            video_mode.resolution = nvram_hd_settings.active_video_mode;
            video_mode.refresh_rate = RF_AUTO;
        }

        if (!SYSTEM_STATUS_IS_OK(status = MapVideoResolutionToString(video_mode,
                                                          video_resolution_buf)))
        {
            VWSS_LOG_ERROR(("MapVideoResolutionToString Failed!!"));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                  JSON_REF_DEVICE_VIDEO_RESOLUTION, (const char*)video_resolution_buf)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed."));
        }
        /*Adding Video Refresh Rate as HDMI in JSON response*/
        else if (!SYSTEM_STATUS_IS_OK(status = MapVideoRefreshRateToString(video_mode,
                                                          video_refreshrate_buf)))
        {
            VWSS_LOG_ERROR(("MapVideoRefreshRateToString Failed!!"));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                  JSON_REF_DEVICE_VIDEO_REFRESH_RATE, (const char*)video_refreshrate_buf)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed."));
        }
        /*Adding Video Output type as HDMI in JSON response*/
        else if (!SYSTEM_STATUS_IS_OK(status = MapTVtypeToVideoOutputString(
                  tv_type, video_output_buf)))
        {
            VWSS_LOG_ERROR(("MapTVtypeToVideoOutputString Failed!!"));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(
                json_resp, JSON_REF_DEVICE_VIDEO_OUTPUT, (const char*)video_output_buf)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed."));
        }
        /*Adding HD aspect ratio in JSON response*/
        else if (!SYSTEM_STATUS_IS_OK(status = MapAspectRatioToString(
                 nvram_hd_settings.aspect_ratio, video_aspect_ratio_buf)))
        {
            VWSS_LOG_ERROR(("MapAspectRatioToString Failed!!"));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                  JSON_REF_DEVICE_VIDEO_ASPECT_RATIO, (const char*)video_aspect_ratio_buf)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed."));
        }
        /*Adding HD tv format in JSON response*/
        else if (!SYSTEM_STATUS_IS_OK(status = MapDisplayFormatToVideoTvFormatStr(
                nvram_hd_settings.display_format, nvram_hd_settings.aspect_ratio, video_tv_format_buf)))
        {
            VWSS_LOG_ERROR(("MapDisplayFormatToVideoTvFormatStr Failed!!"));
        }
        else if (!SYSTEM_STATUS_IS_OK(status =VWS_Format_String_Property_To_JSON(
                json_resp, JSON_REF_DEVICE_VIDEO_TV_FORMAT, (const char*)video_tv_format_buf)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed."));
        }
        else
        {
            VWSS_LOG_INFO(("HD resolution[%d] output_type[%hhu] aspect_ratio[%hhu] display_format[%hhu]",
                            video_mode.resolution, tv_type, nvram_hd_settings.aspect_ratio,
                            nvram_hd_settings.display_format));
            status = VWSS_API_STATUS_OK;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetSDVideoOutputSettings(VWS_JSON_Context_t *json_resp)
{
    PERSISTENT_VIDEO_OUTPUT_GROUP_SETTINGS video_output_group_settings = {0};
    VIDEO_MODE video_mode = {0};
    UBYTE video_resolution_buf[VWS_TEMP_STRING_LENGTH_32B] = {'\0'};
    UBYTE video_aspect_ratio_buf[VWS_TEMP_STRING_LENGTH_32B] = {'\0'};
    UBYTE video_output_buf[VWS_TEMP_STRING_LENGTH_32B] = {'\0'};
    UBYTE video_tv_format_buf[VWS_TEMP_STRING_LENGTH_32B]= {'\0'};
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    STATUS api_status = OK;
    VIDEO_OUTPUT_TYPE video_output_type = STANDARD_DEFINITION;
    AV_OUTPUT_PORT port = SD_AV_PORT;
    UBYTE tv_type = REF_TV_TYPE_SD;

    VWSS_LOG_FN_ENTRY();

    if (OK != ENGAPIStorageGetVideoOutputGroupSettings(video_output_type,
              &video_output_group_settings))
    {
        VWSS_LOG_ERROR(("ENGAPIStorageGetVideoOutputGroupSettings Failed!!"));
    }
    else
    {
        /*Adding Video resolution in JSON response*/
        if (OK != (api_status = APIGetAVPortResolution(port, &video_mode)))
        {
            /* Making status = OK, if SD port is not available for box*/
            if(api_status == ILLEGAL_PARAMETER)
            {
                status = VWSS_API_STATUS_OK;
            }
            VWSS_LOG_ERROR(("APIGetAVPortResolution failed."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = MapVideoResolutionToString(video_mode,
                                                          video_resolution_buf)))
        {
            VWSS_LOG_ERROR(("MapVideoResolutionToString Failed!!"));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                  JSON_REF_DEVICE_VIDEO_RESOLUTION, (const char*)video_resolution_buf)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed."));
        }
        /*Adding Video Output type as Composite in JSON response*/
        else if (!SYSTEM_STATUS_IS_OK(status = MapTVtypeToVideoOutputString(
                  tv_type, video_output_buf)))
        {
            VWSS_LOG_ERROR(("MapTVtypeToVideoOutputString Failed!!"));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(
                json_resp, JSON_REF_DEVICE_VIDEO_OUTPUT, (const char*)video_output_buf)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed."));
        }
        /*Adding SD aspect ratio in JSON response*/
        else if (!SYSTEM_STATUS_IS_OK(status = MapAspectRatioToString(
                 video_output_group_settings.aspect_ratio, video_aspect_ratio_buf)))
        {
            VWSS_LOG_ERROR(("MapAspectRatioToString Failed!!"));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                  JSON_REF_DEVICE_VIDEO_ASPECT_RATIO, (const char*)video_aspect_ratio_buf)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed."));
        }
        /*Adding SD tv format in JSON response*/
        else if (!SYSTEM_STATUS_IS_OK(status = MapDisplayFormatToString(
                video_output_group_settings.display_format,
                video_output_group_settings.aspect_ratio, video_tv_format_buf)))
        {
            VWSS_LOG_ERROR(("MapDisplayFormatToString Failed!!"));
        }
        else if (!SYSTEM_STATUS_IS_OK(status =VWS_Format_String_Property_To_JSON(
                json_resp, JSON_REF_DEVICE_VIDEO_TV_FORMAT, (const char*)video_tv_format_buf)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed."));
        }
        else
        {
            VWSS_LOG_INFO(("SD resolution[%d] output_type[%hhu] aspect_ratio[%hu] display_format[%d]",
                            video_mode.resolution,
                            tv_type,
                            video_output_group_settings.aspect_ratio,
                            video_output_group_settings.display_format));
            status = VWSS_API_STATUS_OK;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapDisplayFormatToString(UBYTE display_format,
              UBYTE aspect_ratio, _out_ UBYTE *video_tv_format_str)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    const char* temp_string = NULL;

    VWSS_LOG_FN_ENTRY();

    if ((aspect_ratio == TV_4_3) || (aspect_ratio == TV_16_9) || (aspect_ratio == TV_ALL_RATIOS))
    {
        switch (display_format)
        {
            case DISPLAY_FORMAT_LETTER_BOX:
                temp_string = JSON_REF_DEVICE_VIDEO_TV_FORMAT_LETTER_BOX;
                break;

            case DISPLAY_FORMAT_PILLAR_BOX:
                temp_string = JSON_REF_DEVICE_VIDEO_TV_FORMAT_PILLAR_BOX;
                 break;

            case DISPLAY_FORMAT_CENTER_CUT_12_5_PERCENT:
                if (TV_4_3 == aspect_ratio)
                {
                    temp_string = JSON_REF_DEVICE_VIDEO_TV_FORMAT_PAN_SCAN;
                }
                else if (TV_16_9 == aspect_ratio)
                {
                    /* Below value is not there in spec.
                       But Cut Top & Bottom display mode effect is seen on box */
                    temp_string = JSON_REF_DEVICE_VIDEO_TV_FORMAT_CUT_TOP_AND_BOTTOM;
                }
                break;

            case DISPLAY_FORMAT_FIT_TO_SCREEN:
                temp_string = JSON_REF_DEVICE_VIDEO_TV_FORMAT_FULL_SCREEN;
                break;

            case DISPLAY_FORMAT_CENTER_CUT_6_25_PERCENT:
                temp_string = JSON_REF_DEVICE_VIDEO_TV_FORMAT_CNTR_CUT_6_25_PER;
                break;

            case DISPLAY_FORMAT_CENTER_CUT_3_125_PERCENT:
                temp_string = JSON_REF_DEVICE_VIDEO_TV_FORMAT_CNTR_CUT_3_125_PER;
                break;

            case DISPLAY_FORMAT_CENTER_CUT_14_9_AND_BLACK_BARS:
                temp_string = JSON_REF_DEVICE_VIDEO_TV_FORMAT_CNTR_CUT_14_9_BLK_BARS;
                break;

            default:
                status = VWSS_API_STATUS_INVALID_PARAMETER;
                VWSS_LOG_ERROR(("Invalid videoformat for aspect_ratio:[%d]",aspect_ratio));
        }
    }

    if (SYSTEM_STATUS_IS_OK(status) && (temp_string))
    {
        status = (ERR_IS_NOTOK(strcpy_s((char *)video_tv_format_str,
                 VWS_TEMP_STRING_LENGTH_32B, temp_string)))?
                 VWSS_API_STATUS_INTERNAL_SERVER_ERROR : VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_Ref_Devices_ProcessSetDeviceMode(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    XSTATUS xstatus = XSTATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    if (!ctx)
    {
        VWSS_LOG_ERROR(("Invalid Parameter"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    xstatus = ENGAPIStreamEnableStreams( ctx->payload_params.settings_params.device_mode,
              E_XREC_ERR_REASON_REQUESTED, XPVR_ENABLED_TYPE_ALL);

    if ((XSTATUS_OK == xstatus) || (PVR_IN_SAME_STATE == xstatus) ||
        (XSTATUS_ASYNCHRONOUS == xstatus))
    {
        VWSS_LOG_INFO(("Device Mode set to %d successfully, status[%d]",
                       ctx->payload_params.settings_params.device_mode,
                       xstatus));
    }
    else
    {
        VWSS_LOG_ERROR(("ENGAPIStreamEnableStreams failed status:%0x", xstatus));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_Ref_Devices_ProcessStartSignalMonitorRequest(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_OK;
    STATUS status = OK;
    SIGNAL_MONITOR_PARAM signal_monitor_param = {SIGNAL_MONITOR_TYPE_NONE};
    UBYTE tuner_id[VWS_TEMP_STRING_LENGTH_8B] = {0};
    ULONG signal_source_mask = TUNER_MASK;

    VWSS_LOG_FN_ENTRY();

    if (!ctx)
    {
        VWSS_LOG_ERROR(("Invalid Parameter"));
        sys_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    signal_source_mask |= ctx->payload_params.settings_params.signal_monitor.tuner_number;

    status = ENGAPITransportStreamEnableSignalQualityExMonitoring((USHORT)ctx->payload_params.settings_params.signal_monitor.tuner_number,
                                                                   TRUE);

    if (OK != status)
    {
        VWSS_LOG_ERROR(("ENGAPITransportStreamEnableSignalInformationMonitoring failed status:%0x",
                         status));
        sys_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else
    {
        sprintf((char *)tuner_id, "%hhu",
                ctx->payload_params.settings_params.signal_monitor.tuner_number);

        if(!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_AddItem(&ctx->json_resp, NULL)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem for signal monitor failed.."));
        }
        else if(!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_StartObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject for signal monitor failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_String_Property_To_JSON(&ctx->json_resp,
                JSON_REF_DEVICE_SIGNAL_MONITOR_TUNER_ID, (const char *)tuner_id)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed!!"));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_String_Property_To_JSON(&ctx->json_resp,
                JSON_REF_DEVICE_SIGNAL_MONITOR_STATUS,
                (const char *)JSON_REF_DEVICE_SIGNAL_MONITOR_START)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed!!"));
        }
        else if(!SYSTEM_STATUS_IS_OK(sys_status = FormSignalMonitorLinksAndFrameJson(ctx,
                 (UBYTE*)tuner_id)))
        {
            VWSS_LOG_ERROR(("FormSignalMonitorLinksAndFrameJson external failed.."));
        }
        else if(!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_EndObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject for signal monitor settings failed.."));
        }

    }

Exit:
    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}

SYSTEM_STATUS VWSS_Ref_Devices_ProcessStopSignalMonitorRequest(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_OK;
    STATUS status = OK;
    ULONG signal_source_mask = TUNER_MASK;

    VWSS_LOG_FN_ENTRY();

    if (!ctx)
    {
        VWSS_LOG_ERROR(("Invalid Parameter"));
        sys_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    signal_source_mask |= ctx->payload_params.settings_params.signal_monitor.tuner_number;

    status = ENGAPITransportStreamEnableSignalQualityExMonitoring((USHORT)ctx->payload_params.settings_params.signal_monitor.tuner_number,
                                                                   FALSE);

    if (OK != status)
    {
        VWSS_LOG_ERROR(("ENGAPITransportStreamDisableSignalInformationMonitoring failed status:%0x",
                         status));
        sys_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }

Exit:
    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}

SYSTEM_STATUS VWSS_Ref_Devices_ResetRtnStatus(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS       status = VWSS_API_STATUS_ERROR;
    STORAGE_RTN_INFO    rtn_info = {0};
    UBYTE               customer_id[SUBSCRIBER_URI_MAX_LENGTH] = {0};
    UBYTE               rtn_string[RTN_LENGTH + 1] = {0};
    int32_t             memdiff = 0;

    VWSS_LOG_FN_ENTRY();

    if (OK != STORAGE_API_GetRTNInfo(&rtn_info))
    {
        VWSS_LOG_ERROR(("STORAGE_API_GetRTNInfofailed."));
    }
    else if (OK != ENGAPIVideoGuardGetCustomerInfo(customer_id, rtn_string))
    {
        VWSS_LOG_ERROR(("ENGAPIVideoGuardGetCustomerInfo failed !!"));
    }
    else
    {
        VWSS_LOG_INFO(("VWSS_Ref_Devices_ResetRtnStatus: rtn[%s] new_rtn[%s]",
                rtn_info.rtn, rtn_string));

        /* Check whether RTN is changed then only update */
        if ((rtn_info.rtn[0] == 0) ||
            ((EOK == memcmp_s((const void *) rtn_info.rtn, (rsize_t) EPGE_NV_MAX_RTN_SIZE,
             (const void *) rtn_string, (rsize_t) RTN_LENGTH, &memdiff)) && (memdiff != 0)))
        {
            memcpy_s(rtn_info.rtn, (rsize_t)EPGE_NV_MAX_RTN_SIZE,
                (const void *)rtn_string, (rsize_t)RTN_LENGTH);
            if (OK != STORAGE_API_PutRTNInfo(&rtn_info))
            {
                VWSS_LOG_ERROR(("STORAGE_API_PutRTNInfo failed."));
            }
            else
            {
                status = VWSS_API_STATUS_OK;
                VWSS_LOG_INFO(("VWSS_Ref_Devices_ResetRtnStatus: rtn[%s] after reset",
                        rtn_info.rtn));
            }
        }
        else
        {
            status = VWSS_API_STATUS_OK;
            VWSS_LOG_INFO(("VWSS_Ref_Devices_ResetRtnStatus: reset not required"));
        }
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_SP_Ref_Devices_ProcessRfConnectionType(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    USHORT rf_index = 0;
    USHORT lnb_mode[EPGE_NV_MAX_PORT] = {0};

    VWSS_LOG_FN_ENTRY();

    if (!ctx)
    {
        VWSS_LOG_ERROR(("Invalid Parameter"));
        goto Exit;
    }

    for(rf_index = 0; rf_index < EPGE_NV_MAX_PORT; rf_index++)
    {
        lnb_mode[rf_index] = ctx->payload_params.settings_params.rf_settings[rf_index].lnb_type;
    }
    if (OK == ENGAPIStorageSetSwitchModes(lnb_mode))
    {
        status = VWSS_API_STATUS_OK;
    }
    else
    {
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        VWSS_LOG_INFO(("ENGAPIStorageSetSwitchModes: FAILED"));
    }

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS FormSignalMonitorLinksAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx,
                                                        UBYTE *tuner_id)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE stop_ref[VWS_TEMP_STRING_LENGTH_128B] = { '\0' };
    UBYTE *self_uri_path = ctx->request_params->path;

    VWSS_LOG_FN_ENTRY();

    if (self_uri_path && tuner_id)
    {
        /* Expected format : Device_Path */
        sprintf((char *)stop_ref, "%s/%s", self_uri_path,tuner_id);
    }
    else
    {
        VWSS_LOG_ERROR(("Basic data passed as NULL.....so failed.."));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp, JSON_FIELD_LINKS)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem for links failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject for links failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Link_To_JSON(&ctx->json_resp, JSON_FIELD_LINK_SELF,
                (const char *)self_uri_path, HTTP_REQ_PUT, FALSE)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Link_To_JSON for links failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Link_To_JSON(&ctx->json_resp,
                  JSON_FIELD_LINK_STOP_SIGNAL_MONITOR,
                  (const char *)stop_ref, HTTP_REQ_DELETE, FALSE)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Link_To_JSON for links failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject for links failed.."));
        }
        else
        {
            /* Do Nothing */
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static BOOLEAN IsNetworkConnected(BOOLEAN allow_requests_during_sync)
{
    BOOLEAN is_connected = FALSE;
#ifndef ALIGN_WITH_OVP
    STATUS status = NOT_OK;
    NU_IP_STATUS ip_status = NU_IP_STATUS_UNKNOWN;
#endif

    VWSS_LOG_FN_ENTRY();

#ifdef ALIGN_WITH_OVP
    is_connected = VWS_NWM_IsConnected(allow_requests_during_sync);
#else
    status = NUGetCurrentIPInterfaceStatus(NU_IF_TYPE_ETHERNET_0, &ip_status);
    if((OK == status) &&
        ((NU_IP_EV_IPADDR_OK == ip_status) ||
         (NU_IP_EV_IPADDR_ACQUIRED == ip_status) ||
         (NU_IP_EV_IPADDR_RENEWED == ip_status) ||
         (NU_IP_EV_IPADDR_NEW_IP == ip_status) ||
         (NU_IP_EV_IPADDR_NEW_STATIC_IP == ip_status)))
    {
        is_connected = TRUE;
    }
#endif

    VWSS_LOG_INFO(("is_connected [%d], allow_requests_during_sync [%d]",\
                        is_connected,allow_requests_during_sync));
    VWSS_LOG_FN_EXIT(is_connected);

    return is_connected;
}

static SYSTEM_STATUS GetPvrSettingsInfoAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();
    if(!SYSTEM_STATUS_IS_OK(status = GetStartGuardTime(json_resp)))
    {
        VWSS_LOG_ERROR((" FAILED IN GetStartGuardTime"));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = GetEndGuardTime(json_resp)))
    {
        VWSS_LOG_ERROR((" FAILED IN GetEndGuardTime"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;

}

static SYSTEM_STATUS GetStartGuardTime(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    XLONG duration = 0;
    VWSS_LOG_FN_ENTRY();

    if (OK == XTVCONTROL_GetRecordGuardTime(START_EXTENSION, &duration))
    {
        VWSS_LOG_INFO(("XTVCONTROL_GetRecordGuardTime successful"));
        VWS_Format_Uint32_Property_To_JSON(json_resp, JSON_REF_DEVICE_START_GUARD_TIME, (uint32_t)(duration/1000));
    }
    else
    {
        VWSS_LOG_ERROR((" FAILED IN XTVCONTROL_GetRecordGuardTime"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    VWSS_LOG_FN_EXIT(status);

    return status;
}


static SYSTEM_STATUS GetEndGuardTime(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    XLONG duration = 0;
    VWSS_LOG_FN_ENTRY();

    if (OK == XTVCONTROL_GetRecordGuardTime(END_EXTENSION, &duration))
    {
        VWSS_LOG_INFO(("XTVCONTROL_GetRecordGuardTime successful"));
        VWS_Format_Uint32_Property_To_JSON(json_resp, JSON_REF_DEVICE_END_GUARD_TIME, (uint32_t)(duration/1000));
    }
    else
    {
        VWSS_LOG_ERROR((" FAILED IN XTVCONTROL_GetRecordGuardTime"));
        status= VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    VWSS_LOG_FN_EXIT(status);

    return status;
}

static SYSTEM_STATUS GetStandbySettingsInfoAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
#ifdef FEATURE_AUTO_STANDBY
    PERSISTENT_AUTO_STANDBY_CONTROL auto_standby_control = {0};
    USHORT hour = 0U;
    USHORT minute = 0U;
    char start_time_str[VWS_TEMP_STRING_LENGTH_32B] = {0};
    char end_time_str[VWS_TEMP_STRING_LENGTH_32B] = {0};
#endif /* FEATURE_AUTO_STANDBY */

    VWSS_LOG_FN_ENTRY();

#ifdef FEATURE_AUTO_STANDBY
    if (OK == ENGAPIAutoStandbyGetAutoStandbyControl(&auto_standby_control))
    {
        VWSS_LOG_INFO(("ENGAPIStorageGetAutoStandbyControl successful"));
        VWS_Format_Bool_Property_To_JSON(json_resp,
                            JSON_REF_DEVICE_STANDBY_MODE,
                           (bool)auto_standby_control.autoStandbyMode);

        /* Convert start time and End time values which are in integer 24hr format (Ex. 2359) to string hh:mm format (Ex. "23:59") */
        hour = auto_standby_control.operatingStartTime / 100;
        minute = auto_standby_control.operatingStartTime % 100;
        sprintf(start_time_str, "%02hu:%02hu", hour, minute);
        VWS_Format_String_Property_To_JSON(json_resp,
                                           JSON_REF_DEVICE_STANDBY_START_TIME,
                                           start_time_str);

        hour = auto_standby_control.operatingEndTime / 100;
        minute = auto_standby_control.operatingEndTime % 100;
        sprintf(end_time_str, "%02hu:%02hu", hour, minute);
        VWS_Format_String_Property_To_JSON(json_resp,
                                           JSON_REF_DEVICE_STANDBY_END_TIME,
                                           end_time_str);

        VWS_Format_Uint32_Property_To_JSON(json_resp,
                                           JSON_REF_DEVICE_STANDBY_INACTIVE_PERIOD,
                                           auto_standby_control.inactivePeriod);
        VWS_Format_Uint32_Property_To_JSON(json_resp,
                                           JSON_REF_DEVICE_STANDBY_WARNING_PERIOD,
                                           auto_standby_control.warningPeriod);
    }
    else
    {
        VWSS_LOG_ERROR(("FAILED IN ENGAPIStorageGetAutoStandbyControl"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
#else
    VWSS_LOG_ERROR(("FEATURE_AUTO_STANDBY is disabled"));
    status = VWSS_API_STATUS_FORBIDDEN_NOT_SUPPORTED;
#endif

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetAbrDiagnosticsAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_ERROR;
    STATUS status = ERROR;
    STATUS abr_diag_retrieval_status = ERROR;
    CORE_ABR_DIAGNOSTIC_INFO abr_diagnostics = {0};
    UBYTE sub_channel_list_kbps[VWS_TEMP_STRING_LENGTH_256B] = { '\0' };
    USHORT i;
    XULONG length=0;

    VWSS_LOG_FN_ENTRY();

    /* fetch ABR diagnostics information */
    abr_diag_retrieval_status = ENGAPIDiagnosticsGetABRStreamingDiagnostics(&abr_diagnostics);

    /* Print abr diagnostics informaiton */
    VWSS_LOG_INFO(("buffer_level_in_bytes: %u",abr_diagnostics.buffer_level_in_bytes));
    VWSS_LOG_INFO(("buffer_duration_in_milli: %u",abr_diagnostics.buffer_duration_in_milli));
    VWSS_LOG_INFO(("observed_bitrate: %u",abr_diagnostics.observed_bitrate));
    VWSS_LOG_INFO(("abr_current_decoding_bitrate: %u",abr_diagnostics.downloaded_chunk_no));
    VWSS_LOG_INFO(("decoded_chunk_no: %u",abr_diagnostics.decoded_chunk_no));
    VWSS_LOG_INFO(("decoded_chunk_no: %u",abr_diagnostics.decoded_chunk_no));
    VWSS_LOG_INFO(("decoded_chunk_size: %u",abr_diagnostics.decoded_chunk_size));
    VWSS_LOG_INFO(("downloaded_chunk_bitrate: %u",abr_diagnostics.downloaded_chunk_bitrate));
    VWSS_LOG_INFO(("decoded_chunk_bitrate: %u",abr_diagnostics.decoded_chunk_bitrate));
    VWSS_LOG_INFO(("abr_current_decoding_bitrate: %u",abr_diagnostics.actual_sub_channels_num));

    /* Fetch supported rates & store it in a comma seperated buffer */
    for (i = 0,length = 0; i< CORE_MAX_ABR_SUB_CHANNELS; i++)
    {
        if(abr_diagnostics.sub_chunnel_list_kbps[i]!=0)
        {
            length += snprintf(sub_channel_list_kbps+length, VWS_TEMP_STRING_LENGTH_256B-length, "%u",abr_diagnostics.sub_chunnel_list_kbps[i]);

            if(i < CORE_MAX_ABR_SUB_CHANNELS-1)
                length += snprintf(sub_channel_list_kbps+length, VWS_TEMP_STRING_LENGTH_256B-length,", ");
        }
    }
    VWSS_LOG_INFO(("sub_channel_list_kbps: [%s]",sub_channel_list_kbps));

    /* Formulate response */
    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp,
                                         REF_DEVICES_SETTINGS_ABR_DIAGNOSTICS)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for VOD Diagnostics failed. status: 0x%X",status));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject for VOD Diagnostics failed. status: 0x%X",status));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                     JSON_STRING_BUFFER_LEVEL_IN_BYTES,
                                     (abr_diag_retrieval_status != OK ? 0 : abr_diagnostics.buffer_level_in_bytes))))
    {
        VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for buffer_level_in_bytes failed. status: 0x%X",status));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                     JSON_STRING_BUFFER_DURATION_IN_MILLI,
                                     (abr_diag_retrieval_status != OK ? 0 : abr_diagnostics.buffer_duration_in_milli))))
    {
        VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for buffer_duration_in_milli failed. status: 0x%X",status));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                     JSON_STRING_OBSERVED_BITRATE,
                                     (abr_diag_retrieval_status != OK ? 0 : abr_diagnostics.observed_bitrate))))
    {
        VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for observed_bitrate failed. status: 0x%X",status));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                     JSON_STRING_DOWNLOADED_CHUNK_NO,
                                     (abr_diag_retrieval_status != OK ? 0 : abr_diagnostics.downloaded_chunk_no))))
    {
        VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for downloaded_chunk_no failed. status: 0x%X",status));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                     JSON_STRING_DECODED_CHUNK_NO,
                                     (abr_diag_retrieval_status != OK ? 0 : abr_diagnostics.decoded_chunk_no))))
    {
        VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for decoded_chunk_no failed. status: 0x%X",status));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                     JSON_STRING_DOWNLOADED_CHUNK_SIZE,
                                     (abr_diag_retrieval_status != OK ? 0 : abr_diagnostics.downloaded_chunk_size))))
    {
        VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for downloaded_chunk_size failed. status: 0x%X",status));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                     JSON_STRING_DECODED_CHUNK_SIZE,
                                     (abr_diag_retrieval_status != OK ? 0 : abr_diagnostics.decoded_chunk_size))))
    {
        VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for decoded_chunk_size failed. status: 0x%X",status));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                     JSON_STRING_DOWNLOADED_CHUNK_BITRATE,
                                     (abr_diag_retrieval_status != OK ? 0 : abr_diagnostics.downloaded_chunk_bitrate))))
    {
        VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for downloaded_chunk_bitrate failed. status: 0x%X",status));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                     JSON_STRING_DECODED_CHUNK_BITRATE,
                                     (abr_diag_retrieval_status != OK ? 0 : abr_diagnostics.decoded_chunk_bitrate))))
    {
        VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for decoded_chunk_bitrate failed. status: 0x%X",status));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                                     JSON_STRING_SUB_CHANNEL_LIST_KBPS,
                                     (abr_diag_retrieval_status != OK ? "NULL" : sub_channel_list_kbps))))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for sub_channel_list_kbps failed. status: 0x%X",status));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                     JSON_STRING_ACTUAL_SUB_CHANNEL_NUMS,
                                     (abr_diag_retrieval_status != OK ? 0 : abr_diagnostics.actual_sub_channels_num))))
    {
        VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for actual_sub_channels_num failed. status: 0x%X",status));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject for Settings failed.."));
    }
    else
    {
        VWSS_LOG_INFO(("Abr Diagnostics has been added "));
        sys_status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}



static SYSTEM_STATUS MapAVCUContentTypeAndFrameJson(VWS_JSON_Context_t *json_resp, AVCU_ABR_DIAG_CONTENT_TYPE content_type)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    const char* temp_string = NULL;

    VWSS_LOG_FN_ENTRY();

    switch (content_type)
    {
        case AVCU_API_CONTENT_TYPE_UNDEFINED:
            temp_string = JSON_STRING_AVCU_CONTENT_TYPE_UNDEFINED;
            break;
        case AVCU_API_CONTENT_TYPE_DASH:
            temp_string = JSON_STRING_AVCU_CONTENT_TYPE_DASH;
            break;

        case AVCU_API_CONTENT_TYPE_HLS:
            temp_string = JSON_STRING_AVCU_CONTENT_TYPE_HLS;
            break;

        default:
            VWSS_LOG_ERROR(("avcu_content_type %d", content_type));
            break;
    }

    if (temp_string)
    {
        status = VWS_Format_String_Property_To_JSON(json_resp, JSON_STRING_AVCU_CONTENT_TYPE, temp_string);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}


static SYSTEM_STATUS MapAVCUContentHLSTypeAndFrameJson(VWS_JSON_Context_t *json_resp, AVCU_ABR_DIAG_OTT_HLS_TYPE hls_type)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    const char* temp_string = NULL;

    VWSS_LOG_FN_ENTRY();

    switch (hls_type)
    {
        case AVCU_API_HLS_TYPE_NONE:
            temp_string = JSON_STRING_AVCU_CONTENT_HLS_TYPE_NONE;
            break;

        case AVCU_API_HLS_TYPE_FMP4:
            temp_string = JSON_STRING_AVCU_CONTENT_HLS_TYPE_FMP4;
            break;

        case AVCU_API_HLS_TYPE_TS:
            temp_string = JSON_STRING_AVCU_CONTENT_HLS_TYPE_TS;
            break;

        default:
            VWSS_LOG_ERROR(("avcu_content_hls_type %d", hls_type));
            break;
    }

    if (temp_string)
    {
        status = VWS_Format_String_Property_To_JSON(json_resp, JSON_STRING_AVCU_HLS_TYPE, temp_string);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapAVCUContentDRMTypeAndFrameJson(VWS_JSON_Context_t *json_resp, AVCU_ABR_DIAG_OTT_DRM_TYPE drm_type)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    const char* temp_string = NULL;

    VWSS_LOG_FN_ENTRY();

    switch (drm_type)
    {
        case AVCU_API_DRM_TYPE_INVALID:
            temp_string = JSON_STRING_AVCU_DRM_TYPE_INVALID;
            break;

        case AVCU_API_DRM_TYPE_NONE:
            temp_string = JSON_STRING_AVCU_DRM_TYPE_NONE;
            break;

        case AVCU_API_DRM_TYPE_WIDEVINE:
            temp_string = JSON_STRING_AVCU_DRM_TYPE_WIDEVINE;
            break;

        case AVCU_API_DRM_TYPE_PLAYREADY:
            temp_string = JSON_STRING_AVCU_DRM_TYPE_PLAYREADY;
            break;

        case AVCU_API_DRM_TYPE_CLEARKEY:
            temp_string = JSON_STRING_AVCU_DRM_TYPE_CLEARKEY;
            break;

        default:
            VWSS_LOG_ERROR(("avcu_content_drm_type %d", drm_type));
            break;
    }

    if (temp_string)
    {
        status = VWS_Format_String_Property_To_JSON(json_resp, JSON_STRING_AVCU_DRM_TYPE, temp_string);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS AddVideoChangeInfoPerAdaptationsetToJson(VWS_JSON_Context_t *json_resp, AVCU_VIDEO_STREAM_INFO *video_change_info_per_adaptation_set)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_ERROR;
    int stream_index = 0;
    AVCU_VIDEO_STREAM_INFO    *video_change_info = video_change_info_per_adaptation_set;

    VWSS_LOG_FN_ENTRY();

    for(stream_index = 0; stream_index < MAX_NO_OF_VIDEO; ++stream_index)
    {
        if (stream_index && !SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_AddItem(json_resp,NULL)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem for video_change_info per adaptation set Failed. status:0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_StartObject(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject for video_change_info_per_adaptation_set failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_String_Property_To_JSON(json_resp,
                                     JSON_STRING_AVCU_STREAM_TYPE,
                                     "video")))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for video streamtype failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Int32_Property_To_JSON(json_resp,
                                     JSON_STRING_AVCU_STREAM_ID,
                                     (int)(video_change_info->streamId))))
        {
            VWSS_LOG_ERROR(("VWS_Format_Int32_Property_To_JSON for video streamId failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_String_Property_To_JSON(json_resp,
                                     JSON_STRING_AVCU_STREAM_CODEC,
                                     video_change_info->codecName)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for video codec failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_EndObject(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject for video_change_info per adaptation set failed. status: 0x%X",sys_status));
        }
        else
        {
            VWSS_LOG_INFO(("video_change_info[%d] change info has been added to Json response.", stream_index));
            sys_status = VWSS_API_STATUS_OK;
        }
        video_change_info = video_change_info + 1;
    }
    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}

static SYSTEM_STATUS AddAudioChangeInfoPerAdaptationsetToJson(VWS_JSON_Context_t *json_resp, AVCU_AUDIO_STREAM_INFO *audio_change_info_per_adaptation_set)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_ERROR;
    int stream_index = 0;
    AVCU_AUDIO_STREAM_INFO    *audio_change_info = audio_change_info_per_adaptation_set;

    VWSS_LOG_FN_ENTRY();

    for(stream_index = 0; stream_index < MAX_NO_OF_AUDIO; ++stream_index)
    {
        if (stream_index && !SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_AddItem(json_resp,NULL)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem for audio_change_info per adaptation set Failed. status:0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_StartObject(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject for audio_change_info_per_adaptation_set failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_String_Property_To_JSON(json_resp,
                                     JSON_STRING_AVCU_STREAM_TYPE,
                                     "audio")))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for audio streamtype failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Int32_Property_To_JSON(json_resp,
                                     JSON_STRING_AVCU_STREAM_ID,
                                     (int)(audio_change_info->streamId))))
        {
            VWSS_LOG_ERROR(("VWS_Format_Int32_Property_To_JSON for audio streamId failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_String_Property_To_JSON(json_resp,
                                     JSON_STRING_AVCU_STREAM_CODEC,
                                     audio_change_info->codecName)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for audio codec failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_String_Property_To_JSON(json_resp,
                                     JSON_STRING_AVCU_STREAM_LANGUAGE,
                                     audio_change_info->language)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for audio lang failed. status: 0x%X",sys_status));
        }

        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_EndObject(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject for audio_change_info per adaptation set failed. status: 0x%X",sys_status));
        }
        else
        {
            VWSS_LOG_INFO(("audio_change_info[%d] change info has been added to Json response.", stream_index));
            sys_status = VWSS_API_STATUS_OK;
        }
        audio_change_info = audio_change_info + 1;
    }
    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}

static SYSTEM_STATUS AddSubtitleChangeInfoPerAdaptationsetToJson(VWS_JSON_Context_t *json_resp, AVCU_SUBTITLE_STREAM_INFO *subtitle_change_info_per_adaptation_set)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_ERROR;
    int stream_index = 0;
    AVCU_SUBTITLE_STREAM_INFO    *subt_change_info = subtitle_change_info_per_adaptation_set;

    VWSS_LOG_FN_ENTRY();

    for(stream_index = 0; stream_index < MAX_NO_OF_SUBTITLE; ++stream_index)
    {
        if (stream_index && !SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_AddItem(json_resp,NULL)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem for subtChangeInfoPerAdaptationSet Failed. status:0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_StartObject(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject for subtitle_change_info_per_adaptation_set failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_String_Property_To_JSON(json_resp,
                                     JSON_STRING_AVCU_STREAM_TYPE,
                                     "subtitle")))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for subtitle streamtype failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Int32_Property_To_JSON(json_resp,
                                     JSON_STRING_AVCU_STREAM_ID,
                                     (int)(subt_change_info->streamId))))
        {
            VWSS_LOG_ERROR(("VWS_Format_Int32_Property_To_JSON for subtitle streamId failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_String_Property_To_JSON(json_resp,
                                     JSON_STRING_AVCU_STREAM_CODEC,
                                     subt_change_info->codecName)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for subtitle codec failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_String_Property_To_JSON(json_resp,
                                     JSON_STRING_AVCU_STREAM_LANGUAGE,
                                     subt_change_info->language)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for subtitle language failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_EndObject(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject for subtitleChangeInfo PerAdaptationSet failed. status: 0x%X",sys_status));
        }
        else
        {
            VWSS_LOG_INFO(("subtitleChangeInfo[%d] change info has been added to Json response.", stream_index));
            sys_status = VWSS_API_STATUS_OK;
        }
        subt_change_info = subt_change_info + 1;
    }
    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}

static SYSTEM_STATUS FrameAdaptationSetChangeInfoToJson(VWS_JSON_Context_t *json_resp, AVCU_STREAM_CHANGE_INFO_BETWEEN_PERIOD *adaptation_set_change_info)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_ERROR;
    int periodIndex;
    AVCU_STREAM_CHANGE_INFO_BETWEEN_PERIOD  *adaptation_set_change_info_traverse = adaptation_set_change_info;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_StartArray(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartArray for Adaptationset failed. status:0x%X",sys_status));
    }

    for(periodIndex = 0; periodIndex < MAX_NUMBER_OF_PERIOD_TO_COMPARE; ++periodIndex)
    {
        if (periodIndex && !SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_AddItem(json_resp,NULL)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem Failed. status:0x%X",sys_status));
        }
        else if(!SYSTEM_STATUS_IS_OK(sys_status = AddVideoChangeInfoPerAdaptationsetToJson(json_resp, adaptation_set_change_info_traverse->avcu_video_stream_info)))
        {
            VWSS_LOG_ERROR(("AddVideoChangeInfoPerAdaptationsetToJson failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_AddItem(json_resp,NULL)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem Failed. status:0x%X",sys_status));
        }
        else if(!SYSTEM_STATUS_IS_OK(sys_status = AddAudioChangeInfoPerAdaptationsetToJson(json_resp, adaptation_set_change_info_traverse->avcu_audio_stream_info)))
        {
            VWSS_LOG_ERROR(("AddAudioChangeInfoPerAdaptationsetToJson failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_AddItem(json_resp,NULL)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem Failed. status:0x%X",sys_status));
        }
        else if(!SYSTEM_STATUS_IS_OK(sys_status = AddSubtitleChangeInfoPerAdaptationsetToJson(json_resp, adaptation_set_change_info_traverse->avcu_subtitle_stream_info)))
        {
            VWSS_LOG_ERROR(("AddSubtitleChangeInfoPerAdaptationsetToJson failed. status: 0x%X",sys_status));
        }
        else
        {
            VWSS_LOG_INFO(("Adaptationset[%d] change info has been added to Json response.", periodIndex));
            sys_status = VWSS_API_STATUS_OK;
        }
        adaptation_set_change_info_traverse = adaptation_set_change_info_traverse + 1;
    }

    if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_EndArray(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndArray for Adaptationset failed. status: 0x%X",sys_status));
    }

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}
static SYSTEM_STATUS AddAVCUDiagsToABRDiagnosticsJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_ERROR;
    STATUS avcu_diag_retrieval_status = NOT_OK;
    AVCU_ABR_DIAGNOSTICS avcu_abr_diag = {0};

    VWSS_LOG_FN_ENTRY();

    if(OK == (avcu_diag_retrieval_status = AbrDiag_ReadAVCUDiagnostics(&avcu_abr_diag)))
    {
        if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_AVCU_SAMPLE_BUFFER_SIZE,
                                         avcu_abr_diag.sample_buffer_size)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for sample_buffer_size failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_AVCU_LAST_POSITION_DELIVERED_BY_ABR,
                                         avcu_abr_diag.last_position_delivered_by_abr)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for last_position_delivered_by_abr failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_AVCU_LAST_POSITION_DELIVERED_TO_MS,
                                         avcu_abr_diag.last_position_delivered_to_ms)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for last_position_delivered_to_ms failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Bool_Property_To_JSON(json_resp,
                                         JSON_STRING_AVCU_DRM_PROVISIONING_COMPLETE,
                                         avcu_abr_diag.drm_provision_complete)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for drm_provision_complete failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_AVCU_LICENSE_FETCH_TIME_AVG,
                                         avcu_abr_diag.license_fetch_time_avg)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for license_fetch_time_avg failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_AVCU_LICENSE_FETCH_LAST_ERROR,
                                         avcu_abr_diag.license_fetch_last_error)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for license_fetch_last_error failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_AVCU_LICENSE_FETCH_NUM_FAILURES,
                                         avcu_abr_diag.license_fetch_num_failures)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for license_fetch_num_failures failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Double_Property_With_Format_To_JSON(json_resp,
                                         JSON_STRING_AVCU_DECRYPTION_TIME_AVG,
                                         avcu_abr_diag.decryption_time_average,
                                         "%.3f")))
        {
            VWSS_LOG_ERROR(("VWS_Format_Double_Property_With_Format_To_JSON for decryption_time_average failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = MapAVCUContentTypeAndFrameJson(json_resp,
                                         avcu_abr_diag.content_type)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for content_type failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = MapAVCUContentHLSTypeAndFrameJson(json_resp,
                                         avcu_abr_diag.hls_type)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for hls_type failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = MapAVCUContentDRMTypeAndFrameJson(json_resp,
                                         avcu_abr_diag.drm_type)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for drm_type failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_AVCU_XCONN_NUMBER,
                                         avcu_abr_diag.xconnection)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for xconnection failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_AVCU_MAXIMUM_VIDEO_SEGMENT_SIZE,
                                         avcu_abr_diag.max_video_segment_size)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for max_video_segment_size failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_64Bits_Property_To_JSON(json_resp,
                                         JSON_STRING_AVCU_AUDIO_SEGMENT_START_TIME,
                                         (xint64_t)(avcu_abr_diag.segment_start_time[STREAM_AUDIO]))))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for segment_start_time(A) failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_64Bits_Property_To_JSON(json_resp,
                                         JSON_STRING_AVCU_VIDEO_SEGMENT_START_TIME,
                                         (xint64_t)(avcu_abr_diag.segment_start_time[STREAM_VIDEO]))))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for segment_start_time(V) failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_64Bits_Property_To_JSON(json_resp,
                                         JSON_STRING_AVCU_SUBTITLE_SEGMENT_START_TIME,
                                         (xint64_t)(avcu_abr_diag.segment_start_time[STREAM_SUBTITLE]))))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for segment_start_time(S) failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_64Bits_Property_To_JSON(json_resp,
                                         JSON_STRING_AVCU_AUDIO_SEGMENT_PRESENTATION_TIME,
                                         (xint64_t)(avcu_abr_diag.segment_presentation_time[STREAM_AUDIO]))))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for segment_presentation_time(A) failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_64Bits_Property_To_JSON(json_resp,
                                         JSON_STRING_AVCU_VIDEO_SEGMENT_PRESENTATION_TIME,
                                         (xint64_t)(avcu_abr_diag.segment_presentation_time[STREAM_VIDEO]))))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for segment_presentation_time(V) failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_64Bits_Property_To_JSON(json_resp,
                                         JSON_STRING_AVCU_SUBTITLE_SEGMENT_PRESENTATION_TIME,
                                         (xint64_t)(avcu_abr_diag.segment_presentation_time[STREAM_SUBTITLE]))))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for segment_presentation_time(S) failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_AVCU_AUDIO_SEGMENT_INDEX,
                                         avcu_abr_diag.segment_index[STREAM_AUDIO])))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for segment_index(A) failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_AVCU_VIDEO_SEGMENT_INDEX,
                                         avcu_abr_diag.segment_index[STREAM_VIDEO])))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for segment_index(V) failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_AVCU_SUBTITLE_SEGMENT_INDEX,
                                         avcu_abr_diag.segment_index[STREAM_SUBTITLE])))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for segment_index(S) failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_AVCU_AUDIO_SEGMENT_FIRST_POSITION,
                                         avcu_abr_diag.segment_first_position[STREAM_AUDIO])))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for segment_first_position(A) failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_AVCU_VIDEO_SEGMENT_FIRST_POSITION,
                                         avcu_abr_diag.segment_first_position[STREAM_VIDEO])))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for segment_first_position(V) failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_AVCU_SUBTITLE_SEGMENT_FIRST_POSITION,
                                         avcu_abr_diag.segment_first_position[STREAM_SUBTITLE])))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for segment_first_position(S) failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_String_Property_To_JSON(json_resp,
                                         JSON_STRING_AVCU_CURRENT_PERIOD_ID,
                                         avcu_abr_diag.streamChangeInfo[CURRENT_PERIOD].periodId)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for current period ID failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_String_Property_To_JSON(json_resp,
                                         JSON_STRING_AVCU_NEW_PERIOD_ID,
                                         avcu_abr_diag.streamChangeInfo[NEW_PERIOD].periodId)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for new period ID failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_SELECTED_HORIZONTAL_RESOLUTION,
                                         avcu_abr_diag.video_resolution.horizontal_res)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for selected horizontal resolution failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_SELECTED_VERTICAL_RESOLUTION,
                                         avcu_abr_diag.video_resolution.vertical_res)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for selected vertical resolution failed. status: 0x%X",sys_status));
        }
        else if(!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_AddItem(json_resp,
                                         JSON_STRING_AVCU_ADAPTATION_SET_CHANGE_INFO)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem for adaptation_set_change_info failed."));
        }
        else if(!SYSTEM_STATUS_IS_OK(sys_status = FrameAdaptationSetChangeInfoToJson(json_resp, &avcu_abr_diag.streamChangeInfo)))
        {
            VWSS_LOG_ERROR(("FrameAdaptationSetChangeInfoToJson failed. status: 0x%X",sys_status));
        }
        else
        {
            VWSS_LOG_INFO(("AVCU Diagnostics has been added to OTT Diagnostics Info."));
            sys_status = VWSS_API_STATUS_OK;
        }
    }

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}


static SYSTEM_STATUS MapMSBufferPumpStateAndFrameJson(VWS_JSON_Context_t *json_resp, const char *prop_name, ABR_DIAG_MS_BUFFER_PUMP_STATE buffer_pump_state)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    const char* temp_string = NULL;

    VWSS_LOG_FN_ENTRY();

    switch (buffer_pump_state)
    {
        case ABR_DIAG_MS_BUFFER_PUMP_ST_INVALID:
            temp_string = JSON_STRING_MS_BUFFER_PUMP_STATE_INVALID;
            break;

        case ABR_DIAG_MS_BUFFER_PUMP_ST_HALTED:
            temp_string = JSON_STRING_MS_BUFFER_PUMP_STATE_HALTED;
            break;

        case ABR_DIAG_MS_BUFFER_PUMP_ST_ON_WAIT_FOR_DATA:
            temp_string = JSON_STRING_MS_BUFFER_PUMP_STATE_ON_WAIT_FOR_DATA;
            break;

        case ABR_DIAG_MS_BUFFER_PUMP_ST_ON_WAIT_DATA_WAS_READ:
            temp_string = JSON_STRING_MS_BUFFER_PUMP_STATE_ON_WAIT_DATA_WAS_READ;
            break;

        case ABR_DIAG_MS_BUFFER_PUMP_ST_ON_STEPPING_WAIT_STEP_COMPLETE:
            temp_string = JSON_STRING_MS_BUFFER_PUMP_STATE_ON_STEPPING_WAIT_STEP_COMPLETE;
            break;

        case ABR_DIAG_MS_BUFFER_PUMP_ST_NO_PUMP_AFTER_EOF_WAIT_FOR_DATA:
            temp_string = JSON_STRING_MS_BUFFER_PUMP_STATE_NO_PUMP_AFTER_EOF_WAIT_FOR_DATA;
            break;

        case ABR_DIAG_MS_BUFFER_PUMP_ST_NO_PUMP_AFTER_EOF_WAIT_DATA_WAS_READ:
            temp_string = JSON_STRING_MS_BUFFER_PUMP_STATE_NO_PUMP_AFTER_EOF_WAIT_DATA_WAS_READ;
            break;

        case ABR_DIAG_MS_BUFFER_PUMP_ST_NO_PUMP_UNDERFLOW_WAIT_FOR_DATA:
            temp_string = JSON_STRING_MS_BUFFER_PUMP_STATE_NO_PUMP_UNDERFLOW_WAIT_FOR_DATA;
            break;

        case ABR_DIAG_MS_BUFFER_PUMP_ST_NO_PUMP_UNDERFLOW_WAIT_DATA_WAS_READ:
            temp_string = JSON_STRING_MS_BUFFER_PUMP_STATE_NO_PUMP_UNDERFLOW_WAIT_DATA_WAS_READ;
            break;

        case ABR_DIAG_MS_BUFFER_PUMP_ST_HALTING:
            temp_string = JSON_STRING_MS_BUFFER_PUMP_STATE_HALTING;
            break;

        case ABR_DIAG_MS_BUFFER_PUMP_ST_ERROR:
            temp_string = JSON_STRING_MS_BUFFER_PUMP_STATE_ERROR;
            break;

        case ABR_DIAG_MS_BUFFER_PUMP_ST_IGNORE_UNDERFLOWS_WAIT_FOR_DATA:
            temp_string = JSON_STRING_MS_BUFFER_PUMP_STATE_IGNORE_UNDERFLOWS_WAIT_FOR_DATA;
            break;
        case ABR_DIAG_MS_BUFFER_PUMP_ST_DASH_PERIOD_CHANGE_WAIT_DATA_WAS_READ:
            temp_string = JSON_STRING_MS_BUFFER_PUMP_STATE_DASH_PERIOD_CHANGE_WAIT_DATA_WAS_READ;
            break;
        case ABR_DAIG_MS_BUFFER_PUMP_ST_DASH_PERIOD_CHANGE_HALTED:
            temp_string = JSON_STRING_MS_BUFFER_PUMP_STATE_DASH_PERIOD_CHANGE_HALTED;
            break;
        case ABR_DIAG_MS_BUFFER_PUMP_ST_DASH_PERIOD_CHANGE_HALTING:
            temp_string = JSON_STRING_MS_BUFFER_PUMP_STATE_DASH_PERIOD_CHANGE_HALTING;
            break;
        case ABR_DIAG_MS_BUFFER_PUMP_ST_LAST:
            temp_string = JSON_STRING_MS_BUFFER_PUMP_STATE_LAST;
            break;

        default:
            VWSS_LOG_ERROR(("ms_buffer_pump_state %d for prop_name %s", buffer_pump_state, prop_name));
            break;
    }

    if (temp_string)
    {
        status = VWS_Format_String_Property_To_JSON(json_resp, prop_name, temp_string);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapMSBufferBufferingStateAndFrameJson(VWS_JSON_Context_t *json_resp, const char *prop_name, ABR_DIAG_MS_BUFFER_BUFFERING_STATE buffer_buffering_state)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    const char* temp_string = NULL;

    VWSS_LOG_FN_ENTRY();

    switch (buffer_buffering_state)
    {
        case ABR_DIAG_MS_BUFFER_BUFFERING_ST_INVALID:
            temp_string = JSON_STRING_MS_BUFFER_BUFFERING_STATE_INVALID;
            break;

        case ABR_DIAG_MS_BUFFER_BUFFERING_ST_HALTED:
            temp_string = JSON_STRING_MS_BUFFER_BUFFERING_STATE_HALTED;
            break;

        case ABR_DIAG_MS_BUFFER_BUFFERING_ST_WAITING_READ_DONE:
            temp_string = JSON_STRING_MS_BUFFER_BUFFERING_STATE_WAITING_READ_DONE;
            break;

        case ABR_DIAG_MS_BUFFER_BUFFERING_ST_BUFFER_FILLED:
            temp_string = JSON_STRING_MS_BUFFER_BUFFERING_STATE_BUFFER_FILLED;
            break;

        case ABR_DIAG_MS_BUFFER_BUFFERING_ST_MORE_THAN_ONE_DASH_PERIOD_HALTED:
            temp_string = JSON_STRING_MS_BUFFER_BUFFERING_STATE_MORE_THAN_ONE_DASH_PERIOD_HALTED;
            break;

        case ABR_DIAG_MS_BUFFER_BUFFERING_ST_HALTING:
            temp_string = JSON_STRING_MS_BUFFER_BUFFERING_STATE_HALTING;
            break;

        case ABR_DIAG_MS_BUFFER_BUFFERING_ST_EDGE_OF_FILE_SEEN:
            temp_string = JSON_STRING_MS_BUFFER_BUFFERING_STATE_EDGE_OF_FILE_SEEN;
            break;

        case ABR_DIAG_MS_BUFFER_BUFFERING_ST_EDGE_OF_FILE_SEEN_TRY_READ:
            temp_string = JSON_STRING_MS_BUFFER_BUFFERING_STATE_EDGE_OF_FILE_SEEN_TRY_READ;
            break;

        case ABR_DIAG_MS_BUFFER_BUFFERING_ST_ERROR:
            temp_string = JSON_STRING_MS_BUFFER_BUFFERING_STATE_ERROR;
            break;

        case ABR_DIAG_MS_BUFFER_BUFFERING_ST_ERROR_AFTER_EDGE_OF_FILE_SEEN:
            temp_string = JSON_STRING_MS_BUFFER_BUFFERING_STATE_ERROR_AFTER_EDGE_OF_FILE_SEEN;
            break;

        case ABR_DIAG_MS_BUFFER_BUFFERING_ST_LAST:
            temp_string = JSON_STRING_MS_BUFFER_BUFFERING_STATE_LAST;
            break;

        default:
            VWSS_LOG_ERROR(("ms_buffer_buffering_state %d for prop_name %s", buffer_buffering_state, prop_name));
            break;
    }

    if (temp_string)
    {
        status = VWS_Format_String_Property_To_JSON(json_resp, prop_name, temp_string);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS AddMSDiagsToABRDiagnosticsJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_ERROR;
    STATUS ms_diag_retrieval_status = NOT_OK;
    MEDIASTREAMER_ABR_DIAGNOSTICS ms_abr_diag = {0};

    VWSS_LOG_FN_ENTRY();

    if(OK == (ms_diag_retrieval_status = AbrDiag_ReadMSDiagnostics(&ms_abr_diag)))
    {
        if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_MS_VIDEO_BUFFER_SIZE,
                                         ms_abr_diag.video_buffer_size)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for video_buffer_size failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_MS_VIDEO_BUFFER_USED,
                                         ms_abr_diag.video_buffer_used)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for video_buffer_used failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_MS_AUDIO_BUFFER_SIZE,
                                         ms_abr_diag.audio_buffer_size)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for audio_buffer_size failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_MS_AUDIO_BUFFER_USED,
                                         ms_abr_diag.audio_buffer_used)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for audio_buffer_used failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_MS_SUBTITLE_BUFFER_SIZE,
                                         ms_abr_diag.subtitle_buffer_size)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for subtitle_buffer_size failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_MS_SUBTITLE_BUFFER_USED,
                                         ms_abr_diag.subtitle_buffer_used)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for subtitle_buffer_used failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_MS_DECODER_VIDEO_BUFFER_SIZE,
                                         ms_abr_diag.decoder_buffer_size_video)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for decoder_buffer_size_video failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_MS_DECODER_VIDEO_BUFFER_USED,
                                         ms_abr_diag.decoder_buffer_usage_video)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for decoder_buffer_usage_video failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_MS_DECODER_AUDIO_BUFFER_SIZE,
                                         ms_abr_diag.decoder_buffer_size_audio)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for decoder_buffer_size_audio failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_MS_DECODER_AUDIO_BUFFER_USED,
                                         ms_abr_diag.decoder_buffer_usage_audio)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for decoder_buffer_usage_audio failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_MS_DECODER_SUBTITLE_BUFFER_SIZE,
                                         ms_abr_diag.decoder_buffer_size_subtitles)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for decoder_buffer_size_subtitles failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_MS_DECODER_SUBTITLE_BUFFER_USED,
                                         ms_abr_diag.decoder_buffer_usage_subtitles)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for decoder_buffer_usage_subtitles failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_MS_LAST_WRITTEN_VIDEO_POSITION_TO_DECODER,
                                         ms_abr_diag.video_position_written_to_decoder)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for video_position_written_to_decoder failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_MS_LAST_DISPLAYED_VIDEO_POSITION_BY_DECODER,
                                         ms_abr_diag.video_position_displayed_by_decoder)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for video_position_displayed_by_decoder failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_MS_LAST_WRITTEN_AUDIO_POSITION_TO_DECODER,
                                         ms_abr_diag.audio_position_written_to_decoder)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for audio_position_written_to_decoder failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = MapMSBufferPumpStateAndFrameJson(json_resp,
                                         JSON_STRING_MS_VIDEO_BUFFER_PUMP_CURRENT_STATE,
                                         ms_abr_diag.video_buffer_pump_state)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for video_buffer_pump_state failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = MapMSBufferPumpStateAndFrameJson(json_resp,
                                         JSON_STRING_MS_AUDIO_BUFFER_PUMP_CURRENT_STATE,
                                         ms_abr_diag.audio_buffer_pump_state)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for audio_buffer_pump_state failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = MapMSBufferPumpStateAndFrameJson(json_resp,
                                         JSON_STRING_MS_SUBTITLE_BUFFER_PUMP_CURRENT_STATE,
                                         ms_abr_diag.subtitle_buffer_pump_state)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for subtitle_buffer_pump_state failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = MapMSBufferBufferingStateAndFrameJson(json_resp,
                                         JSON_STRING_MS_VIDEO_BUFFER_BUFFERING_CURRENT_STATE,
                                         ms_abr_diag.video_buffer_buffering_state)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for video_buffer_buffering_state failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = MapMSBufferBufferingStateAndFrameJson(json_resp,
                                         JSON_STRING_MS_AUDIO_BUFFER_BUFFERING_CURRENT_STATE,
                                         ms_abr_diag.audio_buffer_buffering_state)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for audio_buffer_buffering_state failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = MapMSBufferBufferingStateAndFrameJson(json_resp,
                                         JSON_STRING_MS_SUBTITLE_BUFFER_BUFFERING_CURRENT_STATE,
                                         ms_abr_diag.subtitle_buffer_buffering_state)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for subtitle_buffer_buffering_state failed. status: 0x%X",sys_status));
        }
        else
        {
            VWSS_LOG_INFO(("MS Diagnostics has been added to OTT Diagnostics Info."));
            sys_status = VWSS_API_STATUS_OK;
        }
    }

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}

static SYSTEM_STATUS MapABRAssetTypeAndFrameJson(VWS_JSON_Context_t *json_resp, const char *prop_name, CORE_ABR_ASSET_TYPE abr_asset_type)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    const char* temp_string = NULL;

    VWSS_LOG_FN_ENTRY();

    switch (abr_asset_type)
    {
        case CORE_ABR_ASSET_TYPE_INVALID:
            temp_string = JSON_STRING_ABR_ASSET_TYPE_INVALID;
            break;
        case CORE_ABR_ASSET_TYPE_LIVE:
            temp_string = JSON_STRING_ABR_ASSET_TYPE_LIVE;
            break;

        case CORE_ABR_ASSET_TYPE_VOD:
            temp_string = JSON_STRING_ABR_ASSET_TYPE_VOD;
            break;

        case CORE_ABR_ASSET_TYPE_GROWING_VOD:
            temp_string = JSON_STRING_ABR_ASSET_TYPE_GROWING_VOD;
            break;

        default:
            VWSS_LOG_ERROR(("abr_asset_type %d", abr_asset_type));
            break;
    }

    if (temp_string)
    {
        status = VWS_Format_String_Property_To_JSON(json_resp, prop_name, temp_string);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/*As of now this API is not used as the QML implementation to handle data in this response is not currently done yet.*/
static SYSTEM_STATUS GetAbrDiagnosticInfoAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_ERROR;
    STATUS abr_diag_retrieval_status = ERROR;

    CORE_ABR_DIAGNOSTIC_INFO abr_diagnostics = {0};

    ABR_COMP_ABR_DIAGNOSTICS abr_comp_abr_diag = {0};
    CORE_ABR_DIAGNOSTICS core_abr_diag = {0};
    UBYTE sub_channel_list_kbps[VWS_TEMP_STRING_LENGTH_256B] = { '\0' };
    USHORT indx =0;
    XULONG length=0;

    VWSS_LOG_FN_ENTRY();

    /* Fetch ABR diagnostics information */
    if(OK == ENGAPIDiagnosticsGetABRStreamingDiagnostics(&abr_diagnostics))
    {
        /* Print abr diagnostics informaiton */
        VWSS_LOG_INFO(("buffer_level_in_bytes: %u",abr_diagnostics.buffer_level_in_bytes));
        VWSS_LOG_INFO(("buffer_duration_in_milli: %u",abr_diagnostics.buffer_duration_in_milli));
        VWSS_LOG_INFO(("observed_bitrate: %u",abr_diagnostics.observed_bitrate));
        VWSS_LOG_INFO(("downloaded_chunk_no: %u",abr_diagnostics.downloaded_chunk_no));
        VWSS_LOG_INFO(("decoded_chunk_no: %u",abr_diagnostics.decoded_chunk_no));
        VWSS_LOG_INFO(("downloaded_chunk_size: %u",abr_diagnostics.downloaded_chunk_size));
        VWSS_LOG_INFO(("decoded_chunk_size: %u",abr_diagnostics.decoded_chunk_size));
        VWSS_LOG_INFO(("downloaded_chunk_bitrate: %u",abr_diagnostics.downloaded_chunk_bitrate));
        VWSS_LOG_INFO(("decoded_chunk_bitrate: %u",abr_diagnostics.decoded_chunk_bitrate));
        VWSS_LOG_INFO(("actual_sub_channels_num: %u",abr_diagnostics.actual_sub_channels_num));

        /* Fetch supported rates & store it in a comma seperated buffer */
        for (indx = 0,length = 0; indx< CORE_MAX_ABR_SUB_CHANNELS; indx++)
        {
            if(abr_diagnostics.sub_chunnel_list_kbps[indx]!=0)
            {
                length += snprintf(sub_channel_list_kbps+length, VWS_TEMP_STRING_LENGTH_256B-length, "%u",abr_diagnostics.sub_chunnel_list_kbps[indx]);

                if(indx < CORE_MAX_ABR_SUB_CHANNELS-1)
                {
                    length += snprintf(sub_channel_list_kbps+length, VWS_TEMP_STRING_LENGTH_256B-length,", ");
                }
            }
        }
        VWSS_LOG_INFO(("sub_channel_list_kbps: [%s]",sub_channel_list_kbps));
        VWSS_LOG_INFO(("asset_type: %u",abr_diagnostics.abr_asset_type));
        VWSS_LOG_INFO(("playlist_elapsed_time: %lu",abr_diagnostics.playlist_elapsed_time));
        VWSS_LOG_INFO(("playlist_publish_time: %llu",abr_diagnostics.playlist_publish_time));

        for(indx = 0; indx < CORE_MAX_ABR_STREAM_TYPE; indx++)
        {
            if(indx == STREAM_AUDIO)
            {
               VWSS_LOG_INFO(("[AUDIO] :: seg_dwld_elapsed_time: %lu",abr_diagnostics.download_elapsed_time[indx]));
               VWSS_LOG_INFO(("[AUDIO] :: seg_ranges: [ start:%lu - end:%lu ]",abr_diagnostics.segment_ranges[indx].start, abr_diagnostics.segment_ranges[indx].end));
            }
            else if(indx == STREAM_VIDEO)
            {
               VWSS_LOG_INFO(("[VIDEO] :: seg_dwld_elapsed_time: %lu",abr_diagnostics.download_elapsed_time[indx]));
               VWSS_LOG_INFO(("[VIDEO] :: seg_ranges: [ start:%lu - end:%lu ]",abr_diagnostics.segment_ranges[indx].start, abr_diagnostics.segment_ranges[indx].end));
            }
            else if(indx == STREAM_SUBTITLE)
            {
               VWSS_LOG_INFO(("[SUBTITLE] :: seg_dwld_elapsed_time: %lu",abr_diagnostics.download_elapsed_time[indx]));
               VWSS_LOG_INFO(("[SUBTITLE] :: seg_ranges: [ start:%lu - end:%lu ]",abr_diagnostics.segment_ranges[indx].start, abr_diagnostics.segment_ranges[indx].end));
            }
        }

        /* Formulate response */
        if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_AddItem(json_resp,
                                             REF_DEVICES_SETTINGS_ABR_DIAGNOSTICS)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem for VOD Diagnostics failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_StartObject(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject for VOD Diagnostics failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_BUFFER_LEVEL_IN_BYTES,
                                         abr_diagnostics.buffer_level_in_bytes)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for buffer_level_in_bytes failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_BUFFER_DURATION_IN_MILLI,
                                         abr_diagnostics.buffer_duration_in_milli)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for buffer_duration_in_milli failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_OBSERVED_BITRATE,
                                         abr_diagnostics.observed_bitrate)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for observed_bitrate failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_DOWNLOADED_CHUNK_NO,
                                         abr_diagnostics.downloaded_chunk_no)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for downloaded_chunk_no failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_DECODED_CHUNK_NO,
                                         abr_diagnostics.decoded_chunk_no)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for decoded_chunk_no failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_DOWNLOADED_CHUNK_SIZE,
                                         abr_diagnostics.downloaded_chunk_size)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for downloaded_chunk_size failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_DECODED_CHUNK_SIZE,
                                         abr_diagnostics.decoded_chunk_size)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for decoded_chunk_size failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_DOWNLOADED_CHUNK_BITRATE,
                                         abr_diagnostics.downloaded_chunk_bitrate)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for downloaded_chunk_bitrate failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_DECODED_CHUNK_BITRATE,
                                         abr_diagnostics.decoded_chunk_bitrate)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for decoded_chunk_bitrate failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_String_Property_To_JSON(json_resp,
                                         JSON_STRING_SUB_CHANNEL_LIST_KBPS,
                                         sub_channel_list_kbps)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for sub_channel_list_kbps failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_ACTUAL_SUB_CHANNEL_NUMS,
                                         abr_diagnostics.actual_sub_channels_num)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for actual_sub_channels_num failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = MapABRAssetTypeAndFrameJson(json_resp,
                                         JSON_STRING_ABR_ASSET_TYPE,
                                         abr_diagnostics.abr_asset_type)))
        {
            VWSS_LOG_ERROR(("MapABRAssetTypeAndFrameJson for abr_asset_type failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_PLAYLIST_ELAPSED_TIME,
                                         abr_diagnostics.playlist_elapsed_time)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for playlist_elapsed_time failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_PLAYLIST_PUBLISH_TIME,
                                         abr_diagnostics.playlist_publish_time)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for playlist_publish_time failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Bool_Property_To_JSON(json_resp,
                                         JSON_STRING_AUDIO_SEGMENT_VALID,
                                         abr_diagnostics.segment_ranges[STREAM_AUDIO].valid)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Bool_Property_To_JSON for audio_segment_valid failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_AUDIO_SEGMENT_START,
                                         abr_diagnostics.segment_ranges[STREAM_AUDIO].start)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for audio_segment_start failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_AUDIO_SEGMENT_END,
                                         abr_diagnostics.segment_ranges[STREAM_AUDIO].end)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for audio_segment_end failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Bool_Property_To_JSON(json_resp,
                                         JSON_STRING_VIDEO_SEGMENT_VALID,
                                         abr_diagnostics.segment_ranges[STREAM_VIDEO].valid)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Bool_Property_To_JSON for video_segment_valid failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_VIDEO_SEGMENT_START,
                                         abr_diagnostics.segment_ranges[STREAM_VIDEO].start)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for video_segment_start failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_VIDEO_SEGMENT_END,
                                         abr_diagnostics.segment_ranges[STREAM_VIDEO].end)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for video_segment_end failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Bool_Property_To_JSON(json_resp,
                                         JSON_STRING_SUBTITLE_SEGMENT_VALID,
                                         abr_diagnostics.segment_ranges[STREAM_SUBTITLE].valid)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Bool_Property_To_JSON for subtitle_segment_valid failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_SUBTITLE_SEGMENT_START,
                                         abr_diagnostics.segment_ranges[STREAM_SUBTITLE].start)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for subtitle_segment_start failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_SUBTITLE_SEGMENT_END,
                                         abr_diagnostics.segment_ranges[STREAM_SUBTITLE].end)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for subtitle_segment_end failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_AUDIO_SEGMENT_DOWNLOAD_ELAPSED_TIME,
                                         abr_diagnostics.download_elapsed_time[STREAM_AUDIO])))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for audio_download_elapsed_time failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_VIDEO_SEGMENT_DOWNLOAD_ELAPSED_TIME,
                                         abr_diagnostics.download_elapsed_time[STREAM_VIDEO])))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for video_download_elapsed_time failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                                         JSON_STRING_SUBTITLE_SEGMENT_DOWNLOAD_ELAPSED_TIME,
                                         abr_diagnostics.download_elapsed_time[STREAM_SUBTITLE])))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for subtitle_download_elapsed_time failed. status: 0x%X",sys_status));
        }
        else if(!SYSTEM_STATUS_IS_OK(sys_status = AddAVCUDiagsToABRDiagnosticsJson(json_resp)))
        {
            VWSS_LOG_ERROR(("AddAVCUDiagsToABRDiagnosticsJson failed. status: 0x%X",sys_status));
        }
        else if(!SYSTEM_STATUS_IS_OK(sys_status = AddMSDiagsToABRDiagnosticsJson(json_resp)))
        {
            VWSS_LOG_ERROR(("AddMSDiagsToABRDiagnosticsJson failed. status: 0x%X",sys_status));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_EndObject(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject for Settings failed. status: 0x%X",sys_status));
        }
        else
        {
            VWSS_LOG_INFO(("Abr Diagnostics has been added "));
            sys_status = VWSS_API_STATUS_OK;
        }
    }

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}

#ifdef FEATURE_OPEN_APP_SUPPORT
static void UpdateFrontEndDeliveryTypeInFDCA(void)
{
    ULONG *client_front_end_type = NULL;
    UBYTE num_of_front_end = 0;
    STATUS status = ERROR;

    VWSS_LOG_FN_ENTRY();

    CLIENT_GetDefaultFrontEndType(&num_of_front_end, &client_front_end_type);
    status = ENGAPIStorageSetFrontEndTypes(client_front_end_type, num_of_front_end);

    if (OK != status)
    {
        VWSS_LOG_ERROR(("Failed in ENGAPIStorageSetFrontEndTypes"));
    }
    VWSS_LOG_FN_EXIT(status);
}
#endif

#ifdef ENABLE_MOCA_SUPPORT
static SYSTEM_STATUS GetMocaDiagnosticAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS       sys_status = VWSS_API_STATUS_OK;
    ULONG               link_status = XMOCA_INTERFACE_STATE_LINK_DOWN;

    VWSS_LOG_FN_ENTRY();

    if(!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_AddItem(json_resp, JSON_REF_DEVICE_MOCA_INFO)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for Moca Info failed."));
    }
    else if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_StartObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject for Moca Info failed."));
    }
    else if (!SYSTEM_STATUS_IS_OK(sys_status = GetMocaDeviceInfoAndFrameJson(json_resp, &link_status)))
    {
        VWSS_LOG_ERROR(("GetMocaDeviceInfoAndFrameJson failed "));
    }
    else if (link_status == XMOCA_INTERFACE_STATE_LINK_UP)
    {
        /* If Moca link is not up, don't call these API's for getting Interface and Network Info */
        if (!SYSTEM_STATUS_IS_OK(sys_status = GetMocaInterfaceInfoAndFrameJson(json_resp)))
        {
            VWSS_LOG_ERROR(("GetMocaInterfaceInfoAndFrameJson failed "));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = GetMocaNetworkInfoAndFrameJson(json_resp)))
        {
            VWSS_LOG_ERROR(("GetMocaNetworkInfoAndFrameJson failed "));
        }
    }
    if (SYSTEM_STATUS_IS_OK(sys_status))
    {
        sys_status = VWS_JSON_EndObject(json_resp);
    }

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}

static SYSTEM_STATUS GetMocaDeviceInfoAndFrameJson(VWS_JSON_Context_t *json_resp, ULONG  *link_status)
{
    SYSTEM_STATUS       sys_status = VWSS_API_STATUS_ERROR;
    STATUS              status = ERROR;
    MOCA_DEVICE_INFO    dev_info = { 0,};

    UBYTE mac_address[MAX_IP_ADDR_LEN]= {'\0'};
    DIAGNOSTIC_PARAMETER ip_diag_info = {0};

    VWSS_LOG_FN_ENTRY();

    status = ENGAPIMoCAGetDeviceInfo(&dev_info);
    VWSS_LOG_INFO(("ENGAPIMoCAGetDeviceInfo: %d", status));
    if(status == OK)
    {
        VWSS_LOG_INFO(("linkStatus: %d hwVersion: %s mocaSupportedVersion: %d",
            dev_info.linkStatus, dev_info.hwVersion, dev_info.mocaSupportedVersion));
        *link_status = dev_info.linkStatus;
        if (!SYSTEM_STATUS_IS_OK(sys_status = MapMocaInterfaceStateAndFrameJson(json_resp, dev_info.linkStatus)))
        {
            VWSS_LOG_ERROR(("MapMocaInterfaceStateAndFrameJson failed "));
        }
        else if(!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_String_Property_To_JSON(json_resp,
                     JSON_REF_DEVICE_MOCA_HW_VERSION, (const char *)dev_info.hwVersion)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for hwVersion failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(sys_status = MapMocaVersionAndFrameJson(json_resp, dev_info.mocaSupportedVersion)))
        {
            VWSS_LOG_ERROR(("MapMocaVersionAndFrameJson failed "));
        }
        strcpy_s((char*)ip_diag_info.network_iface_name,MAX_IFACE_NAME_LENGTH,DEFAULT_MOCA_INTERFACE);
        if (OK != ENGAPIIPGetIPDiagnostics(STB_INTERFACE_MAC_ADDRESS,&ip_diag_info, INVALID_DEV))
        {
            VWSS_LOG_ERROR(("Get MOCA MAC Address failed."));
        }
        else
        {
            sprintf((char *)mac_address,"%x:%x:%x:%x:%x:%x",ip_diag_info.mac_address[0],ip_diag_info.mac_address[1],
                    ip_diag_info.mac_address[2],ip_diag_info.mac_address[3],ip_diag_info.mac_address[4],
                    ip_diag_info.mac_address[5]);

            if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                JSON_REF_NETWORK_MAC_ADDRESS, (const char *)mac_address)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed for WIFI AP Address"));
            }
        }
    }

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}

static SYSTEM_STATUS GetMocaInterfaceInfoAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS           sys_status = VWSS_API_STATUS_OK;
    STATUS                  status = ERROR;
    MOCA_INTERFACE_INFO     interface_info = {0,};

    VWSS_LOG_FN_ENTRY();

    status = ENGAPIMoCAGetInterfaceInfo(&interface_info);
    VWSS_LOG_INFO(("ENGAPIMoCAGetInterfaceInfo: %d", status));
    if(status == OK)
    {
        VWSS_LOG_INFO(("isNC: %d channelFreq: %d privacyEnabled: %d txPktCnt %d rxPktCnt: %d errPktCnt: %d",
            interface_info.isNC, interface_info.channelFreq, interface_info.privacyEnabled,
            interface_info.txPktCnt, interface_info.rxPktCnt, interface_info.errPktCnt));
        if(!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_String_Property_To_JSON(json_resp,
                     JSON_REF_DEVICE_MOCA_NC_STATUS,
                     (interface_info.isNC ? JSON_REF_DEVICE_MOCA_NC_STATUS_YES : JSON_REF_DEVICE_MOCA_NC_STATUS_NO))))
        {
            VWSS_LOG_ERROR(("VWS_Format_Bool_Property_To_JSON for isNC failed.."));
        }
        else if(!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                     JSON_REF_DEVICE_MOCA_CURR_FREQUENCY, (uint32_t)interface_info.channelFreq)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for channelFreq failed.."));
        }
        else if(!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_String_Property_To_JSON(json_resp,
                     JSON_REF_DEVICE_MOCA_PRIVACY_ENABLED,
                     (interface_info.privacyEnabled ? JSON_REF_DEVICE_MOCA_PRIVACY_ENABLED_ENABLE : JSON_REF_DEVICE_MOCA_PRIVACY_ENABLED_DISABLE))))
        {
            VWSS_LOG_ERROR(("VWS_Format_Bool_Property_To_JSON for privacyEnabled failed.."));
        }
        else if(!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                     JSON_REF_DEVICE_MOCA_TX_PACKET_COUNT, (uint32_t)interface_info.txPktCnt)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for txPktCnt failed.."));
        }
        else if(!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                     JSON_REF_DEVICE_MOCA_RX_PACKET_COUNT, (uint32_t)interface_info.rxPktCnt)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for rxPktCnt failed.."));
        }
        else if(!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                     JSON_REF_DEVICE_MOCA_ERR_PACKET_COUNT, (uint32_t)interface_info.errPktCnt)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for errPktCnt failed.."));
        }
    }

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}

static SYSTEM_STATUS GetMocaNetworkInfoAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS        sys_status = VWSS_API_STATUS_ERROR;
    STATUS               status = ERROR;
    MOCA_NETWORK_INFO    network_info = { 0,};

    VWSS_LOG_FN_ENTRY();

    status = ENGAPIMoCAGetNetworkInfo(&network_info);
    VWSS_LOG_INFO(("MOCA_API_GetNetworkInfo: %d", status));
    if(status == OK)
    {
        VWSS_LOG_INFO(("networkVersion: %d ncNodeID: %d numConnectedNodes: %d", network_info.networkVersion,
            network_info.ncNodeID, network_info.numConnectedNodes));
        if(!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                     JSON_REF_DEVICE_MOCA_NC_NODE_ID, (uint32_t)network_info.ncNodeID)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for ncNodeID failed.."));
        }
        else if(!SYSTEM_STATUS_IS_OK(sys_status = VWS_Format_Uint32_Property_To_JSON(json_resp,
                     JSON_REF_DEVICE_MOCA_NO_OF_CONNECTED_NODES, (uint32_t)network_info.numConnectedNodes)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for numConnectedNodes failed.."));
        }
    }

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}

static SYSTEM_STATUS MapMocaInterfaceStateAndFrameJson(VWS_JSON_Context_t *json_resp, ULONG  link_status)
{
    const char      *link_status_str = NULL;
    SYSTEM_STATUS   status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    switch(link_status)
    {
        case XMOCA_INTERFACE_STATE_LINK_UP:
            link_status_str = JSON_REF_DEVICE_MOCA_LINK_UP;
            break;
        case XMOCA_INTERFACE_STATE_LINK_DOWN:
            link_status_str = JSON_REF_DEVICE_MOCA_LINK_DOWN;
            break;
        case XMOCA_INTERFACE_STATE_LINK_SEARCHING:
            link_status_str = JSON_REF_DEVICE_MOCA_LINK_SEARCHING;
            break;
        case XMOCA_INTERFACE_STATE_LINK_CLOSING:
            link_status_str = JSON_REF_DEVICE_MOCA_LINK_CLOSING;
            break;
        case XMOCA_INTERFACE_STATE_LINK_RESETTING:
            link_status_str = JSON_REF_DEVICE_MOCA_LINK_RESETTING;
            break;
        case XMOCA_INTERFACE_STATE_LINK_IDLE:
            link_status_str = JSON_REF_DEVICE_MOCA_LINK_IDLE;
            break;
        case XMOCA_INTERFACE_STATE_LINK_STANDBY:
            link_status_str = JSON_REF_DEVICE_MOCA_LINK_STANDBY;
            break;
        case XMOCA_INTERFACE_STATE_LINK_SLEEP:
            link_status_str = JSON_REF_DEVICE_MOCA_LINK_SLEEP;
            break;
        default:
            link_status_str = JSON_REF_DEVICE_MOCA_LINK_DOWN;
            break;
    }

    if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                JSON_REF_DEVICE_MOCA_INTERFACE_STATE, link_status_str)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for link_status_str failed.."));
    }

    VWSS_LOG_FN_EXIT(sys_status);
    return status;
}

static SYSTEM_STATUS MapMocaVersionAndFrameJson(VWS_JSON_Context_t *json_resp, MOCA_SPEC_VERSION  moca_supported_version)
{
    const char      *version_status_str = NULL;
    SYSTEM_STATUS   status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    switch(moca_supported_version)
    {
        case MOCA_SPEC_VERSION_1_0:
            version_status_str = JSON_REF_DEVICE_MOCA_VERSION_1_0;
            break;
        case MOCA_SPEC_VERSION_1_1:
            version_status_str = JSON_REF_DEVICE_MOCA_VERSION_1_1;
            break;
        case MOCA_SPEC_VERSION_2_0:
            version_status_str = JSON_REF_DEVICE_MOCA_VERSION_2_0;
            break;
    }

    if(version_status_str && (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                JSON_REF_DEVICE_MOCA_VERSION, version_status_str))))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for version_status_str failed.."));
    }

    VWSS_LOG_FN_EXIT(sys_status);
    return status;
}

#endif /* ENABLE_MOCA_SUPPORT */

static SYSTEM_STATUS GetLocalPvrSettingsInfoAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE is_local_pvr_enabled = false;

    VWSS_LOG_FN_ENTRY();

    if (OK != STORAGE_API_GetLocalPVRInfo(&is_local_pvr_enabled))
    {
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        VWSS_LOG_ERROR(("ENGAPIStorageGetLocalPVRInfo failed.."));
    }
    else
    {
        status = VWS_Format_Bool_Property_To_JSON(json_resp,
                             JSON_REF_DEVICE_IS_LOCAL_PVR_ENABLED, (bool)is_local_pvr_enabled);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS AddDeploymentModeStrings(ULONG* front_end_types, USHORT  num_of_front_end, VWS_JSON_Context_t *json_resp)
{
    USHORT front_end_indx = 0;
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    for(front_end_indx = 0; front_end_indx < num_of_front_end; front_end_indx++)
    {
        if (front_end_indx)
        {
            if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddDelimiter(json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_AddDelimiter for JSON_REF_DEVICE_DEPLOYMENT_MODE failed.."));
                break;
            }
        }
        else
        {
            json_resp->firstItem = false;
        }

        if(front_end_types[front_end_indx] == SATELLITE_FRONTEND)
        {
            if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddString(json_resp, DEPLOYMENT_MODE_DTH_STR)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_AddItem for DEPLOYMENT_MODE_DTH_STR Info failed.."));
                break;
            }
        }

        if(front_end_types[front_end_indx] == OTT_FRONTEND)
        {
           if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddString(json_resp, DEPLOYMENT_MODE_IPTVUNICAST_STR)))
           {
              VWSS_LOG_ERROR(("VWS_JSON_AddItem for DEPLOYMENT_MODE_IPTVUNICAST_STR Info failed.."));
              break;
           }
        }

        if(front_end_types[front_end_indx] == IP_FRONTEND)
        {
            if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddString(json_resp, DEPLOYMENT_MODE_IPMDU_STR)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_AddItem for DEPLOYMENT_MODE_IPMDU_STR failed.."));
                break;
            }
        }
    }
    return status;
}

static SYSTEM_STATUS GetDeploymentModeInfoAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    ULONG front_end_types[MAX_SUPPORTED_FRONT_ENDS] = {0};
    USHORT  num_of_front_end = 0;

    VWSS_LOG_FN_ENTRY();

    status = ENGAPIStorageGetFrontEndTypes(front_end_types, &num_of_front_end);

    if(status == OK)
    {
        if(num_of_front_end > MAX_SUPPORTED_FRONT_ENDS)
        {
            VWSS_LOG_ERROR((" FAILED IN ENGAPIStorageGetFrontEndTypes; num_of_front_end > MAX_SUPPORTED_FRONT_ENDS"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        else
        {
            if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, JSON_REF_DEVICE_DEPLOYMENT_MODE)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_AddItem for JSON_REF_DEVICE_DEPLOYMENT_MODE  failed.."));
            }
            else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_StartArray for JSON_REF_DEVICE_DEPLOYMENT_MODE failed.."));
            }
            else if(!SYSTEM_STATUS_IS_OK(status = AddDeploymentModeStrings(front_end_types, num_of_front_end, json_resp)))
            {
                VWSS_LOG_ERROR(("AddDeploymentModeStrings for JSON_REF_DEVICE_DEPLOYMENT_MODE failed.."));
            }
            else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndArray(json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_EndArray for JSON_REF_DEVICE_DEPLOYMENT_MODE failed.."));
            }
            else
            {
                status = VWSS_API_STATUS_OK;
            }
        }
    }
    else
    {
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    VWSS_LOG_FN_EXIT(status);

    return status;

}

static SYSTEM_STATUS GetDcssReprogramInfoAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    DCSS_REPROGRAMMING_STATUS reprogramming_status = DCSS_STATUS_NONE;

    VWSS_LOG_FN_ENTRY();
#ifdef FEATURE_DCSS_REPROGRAMMING
    if (OK == ENGAPIDCSSGetReprogrammingStatus(&reprogramming_status))
    {
        if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, DCSS_LNB_DEVICE_REPROGRAM_STATUS)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem for JSON_REF_DEVICE_DCSS_REPROGRAM_STATUS  failed.."));
        }
        else
        {
            if(!SYSTEM_STATUS_IS_OK(status = AddDcssReprogramStatusStrings(reprogramming_status, json_resp)))
            {
                VWSS_LOG_ERROR(("AddDcssReprogramStatusStrings string mapping  failed.."));
            }
        }
    }
    else
#endif
    {
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        VWSS_LOG_ERROR(("ENGAPIDCSSGetReprogrammingStatus  failed.."));
    }

    VWSS_LOG_FN_EXIT(status);

    return status;

}

static SYSTEM_STATUS AddDcssReprogramStatusStrings(DCSS_REPROGRAMMING_STATUS reprogramming_status, VWS_JSON_Context_t *json_resp)
{
    USHORT front_end_indx = 0;
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    char reprogram_status_string[VWS_TEMP_STRING_LENGTH_32B] = {0};

    VWSS_LOG_FN_ENTRY();
    /*Map the dCSS reprogram status to string*/
    if (reprogramming_status == DCSS_STATUS_NONE)
    {
        snprintf((char *)reprogram_status_string, VWS_TEMP_STRING_LENGTH_32B, "%s", DCSS_LNB_DEVICE_STATUS_NONE);
    }
    else if (reprogramming_status == DCSS_REPROGRAMMING_STATUS_IN_PROGRESS)
    {
        snprintf((char *)reprogram_status_string, VWS_TEMP_STRING_LENGTH_32B, "%s", DCSS_LNB_DEVICE_REPROGRAM_STATUS_STARTED);
    }
    else if (reprogramming_status == DCSS_REPROGRAMMING_STATUS_SUCCESS)
    {
        snprintf((char *)reprogram_status_string, VWS_TEMP_STRING_LENGTH_32B, "%s", DCSS_LNB_DEVICE_REPROGRAM_STATUS_SUCCESS);
    }
    else if (reprogramming_status == DCSS_REPROGRAMMING_STATUS_FAILURE)
    {
        snprintf((char *)reprogram_status_string, VWS_TEMP_STRING_LENGTH_32B, "%s", DCSS_LNB_DEVICE_REPROGRAM_STATUS_FAILURE);
    }
    else if (reprogramming_status == DCSS_TEST_STATUS_IN_PROGRESS)
    {
        snprintf((char *)reprogram_status_string, VWS_TEMP_STRING_LENGTH_32B, "%s", DCSS_LNB_DEVICE_TEST_STATUS_STARTED);
    }
    else if (reprogramming_status == DCSS_TEST_STATUS_SUCCESS)
    {
        snprintf((char *)reprogram_status_string, VWS_TEMP_STRING_LENGTH_32B, "%s", DCSS_LNB_DEVICE_TEST_STATUS_SUCCESS);
    }
    else if (reprogramming_status == DCSS_TEST_STATUS_FAILURE)
    {
        snprintf((char *)reprogram_status_string, VWS_TEMP_STRING_LENGTH_32B, "%s", DCSS_LNB_DEVICE_TEST_STATUS_FAILURE);
    }
    else
    {
        VWSS_LOG_ERROR(("Unknown reprogram_status %d",reprogramming_status));
        status = VWSS_API_STATUS_ERROR;
    }


    if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddString(json_resp, (const char*)reprogram_status_string)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for reprogramming_status string  failed.."));
    }

    return status;
}

static SYSTEM_STATUS GetReminderSettingsInfoAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;

    VWSS_LOG_FN_ENTRY();

    if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(
                json_resp, REF_DEVICES_SETTINGS_REMINDER)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for Reminder settings failed.."));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject for Reminder settings failed.."));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = GetReminderAlertTime(json_resp)))
    {
        VWSS_LOG_ERROR((" FAILED IN GetReminderAlertTime"));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = GetReminderTuneType(json_resp)))
    {
        VWSS_LOG_ERROR((" FAILED IN GetReminderTuneType"));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject for Reminder settings failed.."));
    }
    else
    {
        status = VWSS_API_STATUS_OK;
        VWSS_LOG_INFO(("Fetching Reminder settings Done.."));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetReminderAlertTime(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    USHORT alert_time = 0;

    VWSS_LOG_FN_ENTRY();

    if (OK != ENGAPIStorageGetBookedProgramAlertTime(&alert_time))
    {
        VWSS_LOG_ERROR((" FAILED IN ENGAPIStorageGetBookedProgramAlertTime"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else
    {
        VWSS_LOG_INFO(("ENGAPIStorageGetBookedProgramAlertTime alert_time[%d]", alert_time));

        alert_time /= SECONDS_PER_MINUTE;

        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(json_resp, JSON_REF_DEVICES_SETTINGS_REMINDER_ALERT_TIME, alert_time)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for reminder alert time failed.."));
        }
    }

    VWSS_LOG_FN_EXIT(status);

    return status;
}

static SYSTEM_STATUS GetReminderTuneType(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    NVRAM_GENERAL_SETTINGS nvram_data = {0};
    UBYTE str[VWS_TEMP_STRING_LENGTH_16B] = { 0 };

    VWSS_LOG_FN_ENTRY();

    if (OK != STORAGE_API_GetGeneralSettings(&nvram_data))
    {
        VWSS_LOG_ERROR((" FAILED IN STORAGE_API_GetGeneralSettings"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(status = MapReminderAutoTuneType(
                                         nvram_data.auto_tune_option, str)))
    {
        VWSS_LOG_ERROR(("Invalid auto_tune_option"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                                                    JSON_REF_DEVICES_SETTINGS_REMINDER_TUNE_TYPE, (const char *)str)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON."));
    }
    else
    {
        status = VWSS_API_STATUS_OK;
        VWSS_LOG_INFO(("GetReminderTuneType:: auto_tune_option[%d] status[0x%X]", nvram_data.auto_tune_option, status));
    }

    VWSS_LOG_FN_EXIT(status);

    return status;
}

static SYSTEM_STATUS MapReminderAutoTuneType(_in_ UBYTE auto_tune_option, _out_ UBYTE *str_tune)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    switch (auto_tune_option)
    {
        case REMIND:
            if (!ERR_IS_OK(strncpy_s((char *)str_tune, VWS_TEMP_STRING_LENGTH_16B,JSON_REF_DEVICES_SETTINGS_REMINDER_TUNE_TYPE_REMIND_STR,
                                                strnlen_s(JSON_REF_DEVICES_SETTINGS_REMINDER_TUNE_TYPE_REMIND_STR, VWS_TEMP_STRING_LENGTH_16B))))
            {
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                VWSS_LOG_ERROR(("strncpy_s for MapReminderAutoTuneType JSON_REF_DEVICES_SETTINGS_REMINDER_TUNE_TYPE_REMIND_STR failed.."));
            }
        break;

        case AUTO_TUNE:
            if (!ERR_IS_OK(strncpy_s((char *)str_tune, VWS_TEMP_STRING_LENGTH_16B,JSON_REF_DEVICES_SETTINGS_REMINDER_TUNE_TYPE_AUTO_STR,
                                                strnlen_s(JSON_REF_DEVICES_SETTINGS_REMINDER_TUNE_TYPE_AUTO_STR, VWS_TEMP_STRING_LENGTH_16B))))
            {
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                VWSS_LOG_ERROR(("strncpy_s for MapReminderAutoTuneType JSON_REF_DEVICES_SETTINGS_REMINDER_TUNE_TYPE_AUTO_STR failed.."));
            }
        break;

        case WAKEUP:
            if (!ERR_IS_OK(strncpy_s((char *)str_tune, VWS_TEMP_STRING_LENGTH_16B,JSON_REF_DEVICES_SETTINGS_REMINDER_TUNE_TYPE_WAKEUP_STR,
                                                strnlen_s(JSON_REF_DEVICES_SETTINGS_REMINDER_TUNE_TYPE_WAKEUP_STR, VWS_TEMP_STRING_LENGTH_16B))))
            {
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                VWSS_LOG_ERROR(("strncpy_s for MapReminderAutoTuneType JSON_REF_DEVICES_SETTINGS_REMINDER_TUNE_TYPE_WAKEUP_STR failed.."));
            }
        break;

        default:
            VWSS_LOG_ERROR(("Invalid type"));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
        break;
    }

    VWSS_LOG_INFO(("MapReminderAutoTuneType:: AutoTuneOption[%d] Str_tune[%s] status[0x%X]", auto_tune_option, str_tune, status));

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetScreenTimeoutSettingsInfoAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;

    VWSS_LOG_FN_ENTRY();

    if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(
                json_resp, REF_DEVICES_SETTINGS_UI_SETTINGS)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for screen timeout failed.."));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject for screen timeout failed.."));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = GetHomeScreenTimeout(json_resp)))
    {
        VWSS_LOG_ERROR((" FAILED IN GetHomeScreenTimeout"));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject for screen timeout failed.."));
    }
    else
    {
        status = VWSS_API_STATUS_OK;
        VWSS_LOG_INFO(("Fetching screen timeout settings Done.."));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetHomeScreenTimeout(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    USHORT alert_time = 0;
    NVRAM_GENERAL_SETTINGS_EX general_settings = {0};

    VWSS_LOG_FN_ENTRY();

    if (OK != STORAGE_API_GetGeneralSettingsEx(&general_settings))
    {
        VWSS_LOG_ERROR(("STORAGE_API_GetGeneralSettingsEx failed."));
    }
    else
    {
        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(json_resp, JSON_REF_DEVICES_SETTINGS_HOME_SCREEN_TIMEOUT, general_settings.home_screen_timeout)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for homeScreenTimeout failed.."));
        }
        else
        {
            status = VWSS_API_STATUS_OK;
        }
    }

    VWSS_LOG_FN_EXIT(status);

    return status;
}


static SYSTEM_STATUS ParseVGVExtDiagCallBackInfo(ULONG vgv_info_str_len,UBYTE *vgv_callback_info,UBYTE *time_str,UBYTE *status_info)
{
    UBYTE *ptr_str = NULL;
    UBYTE connect_status[4] = { 0};
    SYSTEM_STATUS status = VWSS_API_STATUS_INVALID_PARAMETER;
    UBYTE *vgv_callback_sub_str = NULL;

    VWSS_LOG_FN_ENTRY();

    if(vgv_info_str_len != 0)
    {
        /* String format in which Verifier is passing callback information *
        * CB: C:01 R:01 S:02 D:03 RD:04 ST:05 T:2020-11-26T18:06:35Z
        * C = Connect_status
        * R = Recevied Status.
        * S = Send Status.
        * D = Disconnect Status.
        */
        /* setting pointer where "CB:" is there to reach callbackinfo string */
        vgv_callback_sub_str = strstr(vgv_callback_info,VGV_CALLBACK_SUBSTR);

        if(vgv_callback_sub_str != NULL)
        {
            /* setting pointer where "C:" is there to read connect_status */
            ptr_str = strstr(vgv_callback_sub_str,VGV_CB_CONNECT_STATUS_SUBSTR);

            if(ptr_str != NULL)
            {
                if((*(ptr_str+2) == 'F') && (*(ptr_str+3) == 'F'))
                {
                    VWSS_LOG_ERROR(("Connect Status is FF.Hence skiping parsing of callback string Parsing failed"));
                }
                else
                {
                   /* Incrementing pointer 2 byte to read the connect_status value*/
                   snprintf(connect_status,sizeof(connect_status),"%s",(ptr_str+2));
                   /* convert connect status to Integer */
                   *status_info = atoi(connect_status);
                   /* check connect status is valid and under the Array boundry*/
                   if(*status_info < VGV_CB_MAX_CONNECT_STATUS_INVALID)
                   {
                        VWSS_LOG_INFO(("ParseVGVExtDiagCallBackInfo connect_status %d ",*status_info));
                        /* resetting the pointer */
                        ptr_str = NULL;
                       /* Setting pointer where " T:" is there to fetch the Time String */
                        ptr_str = strstr(vgv_callback_sub_str,VGV_CB_UTC_TIME_SUBSTR);
                        if(ptr_str != NULL)
                        {
                            /*To Read Time string , it need to increment the pointer 3 Byte */
                            snprintf(time_str,VGV_CB_UTC_DATE_TIME_LEN,"%s",(ptr_str+3));
                            VWSS_LOG_INFO(("ParseVGVExtDiagCallBackInfo parsed Time String :: %s",time_str));
                            status = VWSS_API_STATUS_OK;
                        }
                   }
                   else
                   {
                       VWSS_LOG_ERROR(("ERROR connect_status is not valid !! parsing Failed status_info :: %d ",*status_info));
                   }
                }
            }
            else
            {
                VWSS_LOG_ERROR(("Connect Status is not present !! parsing failed."));
            }
        }
        else
        {
            VWSS_LOG_ERROR(("callback string is not present !! parsing failed."));
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}


static SYSTEM_STATUS GetEmmCallbackDataAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
#ifdef ENABLE_VG_SESSION_SUPPORT
    UBYTE vgv_callback_info [MAX_CA_DIAG_STRING_LENGTH] = {0,};
    ULONG vgv_info_str_len = MAX_CA_DIAG_STRING_LENGTH;
    UBYTE status_info =0;
    uint8_t time_str[VGV_CB_UTC_DATE_TIME_LEN] = {0,};

    VWSS_LOG_FN_ENTRY();

    if (OK != ENGAPIDiagnosticsVGVGetCallbackInfo(&vgv_info_str_len,vgv_callback_info))
    {
        /*These fields are not mandatory. Don't fail the query if ENGAPI fails*/
        VWSS_LOG_ERROR(("ENGAPIDiagnosticsVGVGetCallbackInfo failed."));
    }
    else
    {
        if (!SYSTEM_STATUS_IS_OK(ParseVGVExtDiagCallBackInfo(vgv_info_str_len,vgv_callback_info,time_str,&status_info)))
        {
           /* Even Parsing of string fails Don't fail the query */
            VWSS_LOG_ERROR(("ParseVGVExtDiagCallBackInfo  failed."));
        }
        else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, JSON_REF_DEVICE_SETTINGS_CA_CALLBACK_INFO)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem for GetEmmCallbackDataAndFrameJson for status failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject for getEmmCallbackDataAndFrameJson failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK( status = VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_SETTINGS_LAST_REPORTBACK_TIME,(const char *)time_str)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for JSON_REF_DEVICE_SETTINGS_EMM_LAST_REPORTBACK_TIME failed "));
        }
        else if (!SYSTEM_STATUS_IS_OK( status = VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_DEVICE_SETTINGS_REPORTBACK_STATUS,(const char *) f_vgv_cb_status[status_info])))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for JSON_REF_DEVICE_SETTINGS_REPORTBACK_STATUS failed "));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject for GetEmmCallbackDataAndFrameJson failed.."));
        }
        else
        {
            VWSS_LOG_INFO(("GetEmmCallbackDataAndFrameJson is succesful!!"));
        }
   }
#endif /* ENABLE_VG_SESSION_SUPPORT */

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetCaDiagnosticsInfo(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS   status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    DIAGNOSTICS_CA  *ca_diag = NULL;
    USHORT          loop_idx = 0;

    VWSS_LOG_FN_ENTRY();

    ca_diag = (DIAGNOSTICS_CA *)VWS_alloc(sizeof(DIAGNOSTICS_CA));
    if (NULL != ca_diag)
    {
        memset_s(ca_diag, sizeof(DIAGNOSTICS_CA), 0, sizeof(DIAGNOSTICS_CA));
        if (OK != ENGAPIDiagnosticsGetCADiagnostics(ca_diag))
        {
            VWSS_LOG_ERROR(("ENGAPIDiagnosticsGetCADiagnostics failed !!"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        else
        {
            for (loop_idx = 0; loop_idx < MAX_CA_DIAG_STRING_LENGTH; loop_idx ++)
            {
                /* CADiagnosticsData contains 0x0D at end of each string.
                 * So Ignoring the last/empty string */
                if ((CA_DIAGNOSTICS_DATA_DELIMITER == ca_diag->CADiagnosticsData[loop_idx]) &&
                    (0 == ca_diag->CADiagnosticsData[loop_idx + 1]))
                {
                    ca_diag->CADiagnosticsData[loop_idx] = '\0';
                    break;
                }
            }

            if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, NULL)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_AddItem failed."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_StartObject for GetCaDiagnosticsInfo failed.."));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(
                        json_resp, JSON_REF_DEVICE_CA_DIAGNOSTICS_INFO, ca_diag->CADiagnosticsData)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed %d for %s",
                        status, JSON_REF_DEVICE_CA_DIAGNOSTICS_INFO));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_EndObject for GetCaDiagnosticsInfo failed.."));
            }
            else
            {
                status = VWSS_API_STATUS_OK;
                VWSS_LOG_INFO(("GetCaDiagnosticsInfo success"));
            }
        }
        VWS_free(ca_diag);
    }
    else
    {
        VWSS_LOG_ERROR(("Failed to allocate memory for GetCaDiagnosticsInfo"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetStbDiagnosticsInfo(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS   status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;

    VWSS_LOG_FN_ENTRY();

    if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, JSON_REF_DEVICE_DIAGNOSTICS_INFO)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for GetStbDiagnosticsInfo failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartArray for GetStbDiagnosticsInfo failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = GetCaDiagnosticsInfo(json_resp)))
    {
        VWSS_LOG_ERROR(("GetCaDiagnosticsInfo for GetStbDiagnosticsInfo failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndArray(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndArray for GetStbDiagnosticsInfo failed.."));
    }
    else
    {
        status = VWSS_API_STATUS_OK;
        VWSS_LOG_INFO(("GetStbDiagnosticsInfo success"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapRCUBatteryStatus(UBYTE battery_status,
                                         UBYTE  **battery_status_str)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    switch (battery_status)
    {
        case RCU_BATTERY_STATE_LOW:
            *battery_status_str = REF_DEVICES_DEVICE_STATUS_REMOTE_BS_LOW;
            break;
        case RCU_BATTERY_STATE_LOW_SNOOZED:
            *battery_status_str = REF_DEVICES_DEVICE_STATUS_REMOTE_BS_LOW_SNOOZED;
            break;
        case RCU_BATTERY_STATE_FULL:
            *battery_status_str = REF_DEVICES_DEVICE_STATUS_REMOTE_BS_FULL;
            break;
        default:
            status = VWSS_API_STATUS_ERROR;
            break;
    }
    return status;
}

static SYSTEM_STATUS MapFrontendType(ULONG frontend_type, UBYTE* frontend_type_str)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    const char* temp_string = NULL;

    VWSS_LOG_FN_ENTRY();
    switch (frontend_type)
    {
        case SATELLITE_FRONTEND:
            temp_string = FRONTEND_TYPE_SATELLITE_STR;
            break;

        case CABLE_FRONTEND:
            temp_string = FRONTEND_TYPE_CABLE_STR;
            break;

        case IP_FRONTEND:
            temp_string = FRONTEND_TYPE_IP_STR;
            break;

        case TERRESTRIAL_FRONTEND:
            temp_string = FRONTEND_TYPE_TERRESTRIAL_STR;
            break;

        case NWF_FRONTEND:
            temp_string = FRONTEND_TYPE_NWF_STR;
            break;

        case OTT_FRONTEND:
            temp_string = FRONTEND_TYPE_OTT_STR;
            break;

        case INVALID_FRONTEND:
            temp_string = FRONTEND_TYPE_INVALID_STR;
            break;

        default:
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            VWSS_LOG_ERROR(("Invalid front end tyep status %ld", frontend_type));
            break;
    }

    if (SYSTEM_STATUS_IS_OK(status) && (temp_string))
    {
        status = (ERR_IS_NOTOK(strcpy_s((char *)frontend_type_str,
                 VWS_TEMP_STRING_LENGTH_16B, temp_string)))?
                 VWSS_API_STATUS_INTERNAL_SERVER_ERROR : VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetDeviceStatusRemoteInfoAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    UBYTE         current_rcu_battery_status = 0;
    UBYTE         *battery_status_str = NULL;
#ifdef FEATURE_BLUETOOTH
    BLUETOOTH_SCANNED_DEVICE scanned_dev = {0};
    UBYTE rcu_sw_version[VWS_TEMP_STRING_LENGTH_32B] = {0};
    USHORT scan_idx=0;
    USHORT num_devices=0;
    int str_operation_ret_status = EOK;
#endif /* FEATURE_BLUETOOTH */

    VWSS_LOG_FN_ENTRY();

    if (OK != ENGAPISystemGetCurrentRCUBatteryStatus(&current_rcu_battery_status))
    {
        VWSS_LOG_ERROR(("ENGAPISystemGetCurrentRCUBatteryStatus Failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(MapRCUBatteryStatus(current_rcu_battery_status,
                &battery_status_str)))
    {
        VWSS_LOG_ERROR(("MapRCUBatteryStatus Failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(
                json_resp, REF_DEVICES_DEVICE_STATUS_REMOTE_BS, battery_status_str)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for batteryStatus failed.."));
    }
#ifdef FEATURE_BLUETOOTH
    else if (OK != ENGAPIBluetoothGetNumOfScannedDevices(0,&num_devices))
    {
        VWSS_LOG_ERROR(("ENGAPIBluetoothGetNumOfScannedDevices failed.."));
    }
    else
    {
        VWSS_LOG_INFO(("ENGAPIBluetoothGetNumOfScannedDevices {%d}..", num_devices));
        for(scan_idx=0; scan_idx < num_devices; scan_idx++)
        {
            VWSS_LOG_INFO(("scan_idx  = %d",scan_idx));
            memset_s(&scanned_dev, sizeof(BLUETOOTH_SCANNED_DEVICE), 0, sizeof(BLUETOOTH_SCANNED_DEVICE));
            if (OK != ENGAPIBluetoothGetScannedDeviceInfo(0,scan_idx,&scanned_dev))
            {
                VWSS_LOG_ERROR(("ENGAPIBluetoothGetScannedDeviceInfo failed.."));
            }
            else if ((scanned_dev.connected) &&
            (ERR_IS_OK(strcmp_s((char *)scanned_dev.appearance, VWS_TEMP_STRING_LENGTH_64B,
                            BTM_RCU_APPEARANCE_TYPE, &str_operation_ret_status)) && (!str_operation_ret_status)) &&
             (CLIENT_IsValidBluetoothRcuName(scanned_dev.name) == OK))
            {
                VWSS_LOG_INFO(("apperence %s name=%s connected=%d",scanned_dev.appearance,
                    scanned_dev.name,scanned_dev.connected));
                if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Int32_Property_To_JSON(json_resp,
                    REF_DEVICES_DEVICE_STATUS_REMOTE_BATTERY_PERCENTAGE,(int)scanned_dev.battery_percentage)))
                {
                    VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for battery_percentage failed.."));
                }
                else if(OK != ENGAPIBluetoothGetCurrentRCUSWVersion(&scanned_dev.address,rcu_sw_version))
                {
                    VWSS_LOG_ERROR(("ENGAPIBluetoothGetCurrentRCUSWVersion Failed.."));
                }
                else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                     REF_DEVICES_DEVICE_STATUS_REMOTE_RCUSW_VERSION,(const char *)rcu_sw_version)))
                {
                    VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON for batteryStatus failed.."));
                }
                else
                {
                    VWSS_LOG_INFO(("app=%s  icon=%s name=%s  connected=%d",scanned_dev.appearance,scanned_dev.icon,scanned_dev.name,
                        scanned_dev.connected));
                    break; /* As of now we have only one rcu remote so breaking here for one devices.
                                    if we have more then one rcu device we can remove this break in future */
                }

            }
            else
            {
                VWSS_LOG_INFO(("The scanned devices is either remote control or Airtel or connected."));
                VWSS_LOG_INFO(("apperence=%s  icon=%s name=%s  connected=%d",scanned_dev.appearance,scanned_dev.icon,scanned_dev.name,
                        scanned_dev.connected));
            }
        }
    }
#endif /* FEATURE_BLUETOOTH */

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetFrontendConfigurationAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    FRONTEND_CONFIGURATION frontend_config = {0};
    UBYTE frontend_type_str[VWS_TEMP_STRING_LENGTH_16B] = {0};

    VWSS_LOG_FN_ENTRY();

    if (OK != ENGAPISystemGetFrontEndConfiguration(&frontend_config))
    {
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        VWSS_LOG_ERROR(("ENGAPISystemGetFrontEndConfiguration failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = MapFrontendType(frontend_config.tuner_info.frontend_type, frontend_type_str)))
    {
        VWSS_LOG_ERROR(("Invalid front end type"));
    }

    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp,
                                         JSON_REF_DEVICES_FRONTEND_CONFIGURATION)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for frontendConfiguration failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject for frontendConfiguration failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                    JSON_REF_DEVICE_FRONTEND_TYPE, (const char*) frontend_type_str)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed for frontend_type !!"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(json_resp,
        JSON_REF_DEVICE_FRONTEND_MAX_TUNERS, frontend_config.tuner_info.max_tuners)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed for max_tuners !!"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(json_resp,
        JSON_REF_DEVICE_FRONTEND_NUM_ACTIVE_TUNERS, frontend_config.num_active_tuners)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed for num_active_tuners !!"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(json_resp,
        JSON_REF_DEVICE_FRONTEND_NUM_RECORDINGS, frontend_config.num_recordings)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed for num_recordings !!"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(json_resp,
        JSON_REF_DEVICE_FRONTEND_NUM_PASSIVE_TUNERS, frontend_config.num_passive_tuners)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed for num_passive_tuners !!"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Bool_Property_To_JSON(json_resp,
        JSON_REF_DEVICE_FRONTEND_LIVE_TUNER_RESERVED, frontend_config.is_live_tuner_reserved)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed for live_tuner_reserved !!"));
    }

    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject for frontendConfiguration failed.."));
    }
    else
    {
        VWSS_LOG_INFO(("GetFrontendConfigurationAndFrameJson completed"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetSatcrConfigurationAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE userband_group_id = 0;

    VWSS_LOG_FN_ENTRY();

    if (OK != ENGAPIStorageGetSatCrUBConfigSet(&userband_group_id))
    {
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        VWSS_LOG_ERROR(("ENGAPIStorageGetSatCrUBConfigSet failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp,
                                         JSON_REF_DEVICES_SATCR_CONFIGURATION)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for satcrConfiguration failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject for satcrConfiguration failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(json_resp,
        JSON_REF_DEVICE_SATCR_USERBAND_GROUP_ID, (uint32_t)userband_group_id)))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed for userbandGroupId !!"));
    }

    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject for satcrConfiguration failed.."));
    }
    else
    {
        VWSS_LOG_INFO(("GetSatcrConfigurationAndFrameJson completed"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetCommercialInfo(UBYTE *commercial_data)
{
    STATUS eng_status = ERROR;
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    eng_status = ENGAPIVideoguardReadCaPersonalProperty(
                        CA_PERSONAL_PROPERTY_IS_COMMERICAL, commercial_data);
    VWSS_LOG_INFO((" GetCommercialInfo eng_status [0x%x] ", eng_status));
    if(eng_status == OK && *commercial_data != INVALID_INFO_BYTE)
    {
        VWSS_LOG_INFO((" is_commercial= %s ", *commercial_data?"true":"false"));
        ret_status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

static SYSTEM_STATUS GetPartialDisconnectInfo(UBYTE *partial_disconnect_data)
{
    STATUS eng_status = ERROR;
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    eng_status = ENGAPIVideoguardReadCaPersonalProperty(
                        CA_PERSONAL_PROPERTY_IS_PARTIAL_DISCONNECT, partial_disconnect_data);
    VWSS_LOG_INFO((" GetPartialDisconnectInfo eng_status [0x%x] ", eng_status));
    if(eng_status == OK && *partial_disconnect_data != INVALID_INFO_BYTE)
    {
        VWSS_LOG_INFO((" is_partial_disconnect= %s ", *partial_disconnect_data?"true":"false"));
        ret_status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

static SYSTEM_STATUS GetCaPersonalBitsInfo(
                        VWS_JSON_Context_t *json_resp, SYSTEM_STATUS *eng_status)
{
    SYSTEM_STATUS   status          = VWSS_API_STATUS_ERROR;
    UBYTE           commercial_data = INVALID_INFO_BYTE;
    UBYTE           partial_disconnect_data = INVALID_INFO_BYTE;
    UBYTE           personal_bits_updated_counter = 0;
    VWSS_LOG_FN_ENTRY();

    /* Get peprsonal bits info : Commercial status */
    if(!SYSTEM_STATUS_IS_OK(*eng_status = GetCommercialInfo(&commercial_data)))
    {
        /* Ignore Engine error as its not mandatory param */
        status = VWSS_API_STATUS_OK;
        commercial_data = INVALID_INFO_BYTE;
        VWSS_LOG_ERROR(("GetCommercialInfo failed eng_status[0x%x] status[0x%x]", *eng_status, status));
    }
    else
    {
        personal_bits_updated_counter++;
    }
    /* Get peprsonal bits info : Partial Disconnect status */
    if(!SYSTEM_STATUS_IS_OK(*eng_status = GetPartialDisconnectInfo(&partial_disconnect_data)))
    {
        /* Ignore Engine error as its not mandatory param */
        status = VWSS_API_STATUS_OK;
        partial_disconnect_data = INVALID_INFO_BYTE;
        VWSS_LOG_ERROR(("GetPartialDisconnectInfo failed eng_status[0x%x] status[0x%x]", *eng_status, status));
    }
    else
    {
        personal_bits_updated_counter++;
    }
    /* Prepare JSON string, only if atleast one Personal bit info is updated */
    if(personal_bits_updated_counter)
    {
        if (!SYSTEM_STATUS_IS_OK(VWS_JSON_AddItem(json_resp, REF_DEVICES_PERSONAL_BITS)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem for personalBitsInfo failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(VWS_JSON_StartObject(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject for personalBitsInfo failed.."));
        }
        else if (commercial_data != INVALID_INFO_BYTE &&
                    (!SYSTEM_STATUS_IS_OK(VWS_Format_Bool_Property_To_JSON(json_resp,
                        REF_DEVICES_PERSONAL_BIT_COMMERICAL,
                        (bool)(commercial_data?TRUE:FALSE)))))
        {
            VWSS_LOG_ERROR(("VWS_Format_Bool_Property_To_JSON for is_commerical failed.."));
        }
        else if (partial_disconnect_data != INVALID_INFO_BYTE &&
                        (!SYSTEM_STATUS_IS_OK(VWS_Format_Bool_Property_To_JSON(json_resp,
                            REF_DEVICES_PERSONAL_BIT_PARTIAL_DISCONNECT,
                            (bool)(partial_disconnect_data?TRUE:FALSE)))))
        {
            VWSS_LOG_ERROR(("VWS_Format_Bool_Property_To_JSON for isPartialDisconnect failed.."));
        }
        else if (!SYSTEM_STATUS_IS_OK(VWS_JSON_EndObject(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject for personalBitsInfo failed.."));
        }
        else
        {
            status = VWSS_API_STATUS_OK;
            VWSS_LOG_INFO(("Done personalBitsInfo "));
        }
    }
    else
    {
        VWSS_LOG_ERROR(("GetCommercialInfo : no personal bits are updated, no need to prepare JSON string"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetCaDiagnosticsDataModel(DIAGNOSTICS_CA  *ca_diag)
{
    SYSTEM_STATUS   status = OK;
    USHORT          loop_idx = 0;

    VWSS_LOG_FN_ENTRY();

    if (NULL != ca_diag && (EOK == memset_s(ca_diag, sizeof(DIAGNOSTICS_CA), 0, sizeof(DIAGNOSTICS_CA))))
    {
        if (OK != ENGAPIDiagnosticsGetCADiagnostics(ca_diag))
        {
            VWSS_LOG_ERROR(("ENGAPIDiagnosticsGetCADiagnostics failed !!"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        else
        {
            for (loop_idx = 0; loop_idx < MAX_CA_DIAG_STRING_LENGTH; loop_idx ++)
            {
                /* CADiagnosticsData contains 0x0D at end of each string.
                 * So Ignoring the last/empty string */
                if ((CA_DIAGNOSTICS_DATA_DELIMITER == ca_diag->CADiagnosticsData[loop_idx]) &&
                    (0 == ca_diag->CADiagnosticsData[loop_idx + 1]))
                {
                    ca_diag->CADiagnosticsData[loop_idx] = '\0';
                    break;
                }
            }
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ProcessMultiBroadcastNetworkScan(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    SP_REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_PARAMS *scan_params = NULL;
    NETWORK_INFO network_info[SAFE_ARRAY_SIZE(EPGE_NV_MAX_NETWORK_INFO)] = {0};
    NETWORK_SEARCH_PARAM nw_search_param[SAFE_ARRAY_SIZE(EPGE_NV_MAX_NETWORK_INFO)] ={0};
    USHORT num_of_network_info = 0U;
    USHORT network_indx = 0U;
    UBYTE indx = 0U;

    VWSS_LOG_FN_ENTRY();

    scan_params = &ctx->payload_params.settings_params.broadcast_network_scan_params;

    if (OK != ENGAPIStorageGetTotalNetworkInfo(&num_of_network_info, NETWORK_TYPE_SATELLITE))
    {
        VWSS_LOG_ERROR(("ENGAPIStorageGetTotalNetworkInfo Failed!!!"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else if (num_of_network_info > EPGE_NV_MAX_NETWORK_INFO)
    {
       VWSS_LOG_ERROR(("ENGAPIStorageGetTotalNetworkInfo num_of_network_info > EPGE_NV_MAX_NETWORK_INFO,\
            wherein num_of_network_info = %d and EPGE_NV_MAX_NETWORK_INFO = %d!!!",
            num_of_network_info  , EPGE_NV_MAX_NETWORK_INFO ));
       status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else
    {
        for (network_indx = 0; network_indx < num_of_network_info; network_indx++)
        {
            if(OK == ENGAPIStorageGetNetworkInfo(network_indx,&network_info[network_indx]))
            {
                nw_search_param[network_indx].search_type = (scan_params->search_type == REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_SEARCH_TYPE_OTHER) ? NETWORK_SEARCH_TYPE_OTHER : NETWORK_SEARCH_TYPE_HOME;
                nw_search_param[network_indx].search_source = (scan_params->scan_source == REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_SOURCE_APP) ? NETWORK_SEARCH_SOURCE_APP : NETWORK_SEARCH_SOURCE_NIT;
                nw_search_param[network_indx].scan_type = scan_params->scan_type;

                if(scan_params->scan_mode == REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_MODE_ALL)
                {
                    nw_search_param[network_indx].scan_mode = NETWORK_SEARCH_SCAN_MODE_ALL;
                }
                else if(scan_params->scan_mode == REF_DEVICES_SETTINGS_BROADCAST_NETWORK_SCAN_MODE_CAS)
                {
                    nw_search_param[network_indx].scan_mode = NETWORK_SEARCH_SCAN_MODE_CAS;
                }
                else
                {
                    nw_search_param[network_indx].scan_mode = NETWORK_SEARCH_SCAN_MODE_FTA;
                }

                for(indx = 0; indx < TS_SOURCE_MAX; indx++)
                {
                    nw_search_param[network_indx].ts_sources[indx] = TS_SOURCE_INVALID;
                }
                nw_search_param[network_indx].ts_sources[0] = (nw_search_param[network_indx].search_source == NETWORK_SEARCH_SOURCE_APP) ? TS_SOURCE_APPLICATION : TS_SOURCE_NIT;

                nw_search_param[network_indx].start_ts_index = 0U;
                nw_search_param[network_indx].stop_scan_on_ts_found = TRUE; /* Should be TRUE, to get EV_NETWORK_SEARCH_MODE_TS_FOUND notifiaction on each TS found */
                nw_search_param[network_indx].is_primary = TRUE;
                nw_search_param[network_indx].isSignalMonitorReq = scan_params->is_signal_monitor_required;
                nw_search_param[network_indx].delivery_desc_num = network_info[network_indx].network.satellite_network_info.network_config.num_network_ts;

                status = VWSS_API_STATUS_OK;
            }
            else
            {
                VWSS_LOG_ERROR(("ENGAPIStorageGetNetworkInfo Failed for network index: [%d]!!!", network_indx));
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
        }

        if (status == VWSS_API_STATUS_OK)
        {
            /* Start scan with the network info of multiple satellites & it's search params by setting flush as FALSE */
            if (OK != ENGAPINetworkSearchStartScan(nw_search_param, network_info, FALSE, num_of_network_info))
            {
                VWSS_LOG_ERROR(("ENGAPINetworkSearchStartScan() FAILED"));
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            }
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapJsonValueToFrontendType(UBYTE *param_value, _out_ UBYTE *value)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    if (ERR_IS_OK(strcmp_s(FRONTEND_TYPE_SATELLITE_STR, sizeof(FRONTEND_TYPE_SATELLITE_STR),
                (const char*)param_value, &str_operation_ret_status)) && (!str_operation_ret_status))
    {
        *value = SATELLITE_FRONTEND;
    }
    else if (ERR_IS_OK(strcmp_s(FRONTEND_TYPE_CABLE_STR, sizeof(FRONTEND_TYPE_CABLE_STR),
                (const char*)param_value, &str_operation_ret_status)) && (!str_operation_ret_status))
    {
        *value = CABLE_FRONTEND;
    }
    else if (ERR_IS_OK(strcmp_s(FRONTEND_TYPE_IP_STR, sizeof(FRONTEND_TYPE_IP_STR),
                (const char*)param_value, &str_operation_ret_status)) && (!str_operation_ret_status))
    {
        *value = IP_FRONTEND;
    }
    else if (ERR_IS_OK(strcmp_s(FRONTEND_TYPE_TERRESTRIAL_STR, sizeof(FRONTEND_TYPE_TERRESTRIAL_STR),
                (const char*)param_value, &str_operation_ret_status)) && (!str_operation_ret_status))
    {
        *value = TERRESTRIAL_FRONTEND;
    }
    else if (ERR_IS_OK(strcmp_s(FRONTEND_TYPE_NWF_STR, sizeof(FRONTEND_TYPE_NWF_STR),
                (const char*)param_value, &str_operation_ret_status)) && (!str_operation_ret_status))
    {
        *value = NWF_FRONTEND;
    }
    else if (ERR_IS_OK(strcmp_s(FRONTEND_TYPE_OTT_STR, sizeof(FRONTEND_TYPE_OTT_STR),
                (const char*)param_value, &str_operation_ret_status)) && (!str_operation_ret_status))
    {
        *value = OTT_FRONTEND;
    }
    else
    {
        VWSS_LOG_ERROR(("MapJsonValueToFrontendType invalid paramter"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
static SYSTEM_STATUS StoreWifiAPSettings(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    WIFI_AP_SETTINGS_INFO wifi_ap_info = {0};

    VWSS_LOG_FN_ENTRY();

    wifi_ap_info.connection_type = ctx->payload_params.settings_params.wifi_auto_connect_info.connection_type;
    wifi_ap_info.encryption_type = ctx->payload_params.settings_params.wifi_auto_connect_info.encryption_type;
    wifi_ap_info.is_auto_connect = ctx->payload_params.settings_params.wifi_auto_connect_info.is_auto_connect;

    strcpy_s((char*)wifi_ap_info.access_point_name,
            WIFI_ACCESS_POINT_NAME_MAX_LENGTH,
            (const char *)ctx->payload_params.settings_params.wifi_auto_connect_info.access_point_name);

    memcpy_s( wifi_ap_info.mac_address,
            WIFI_MAC_ADDR_MAX_LENGTH,
            ctx->payload_params.settings_params.wifi_auto_connect_info.mac_address,
            WIFI_MAC_ADDR_MAX_LENGTH);

    if(OK != ENGAPIWifiUpdateAPSettings( &wifi_ap_info))
    {
        status = VWSS_API_STATUS_ENGINE_ERROR;
        VWSS_LOG_ERROR(("Connecting to WiFi Access Point failed"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}
#endif

static SYSTEM_STATUS GetDeviceStatusSiDiagnostics(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS   status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    STATUS          int_status = ERROR;
    UBYTE           *diaginfo_buffer = NULL;
    USHORT          buffer_size = MAX_MHSI_DIAGNOSTICS_BUFFER_SIZE;

    VWSS_LOG_FN_ENTRY();

    diaginfo_buffer = (UBYTE *)VWS_alloc(buffer_size);
    if (NULL != diaginfo_buffer)
    {
        memset_s(diaginfo_buffer, buffer_size, 0, buffer_size);
        int_status = ENGAPIDiagnosticsGetMhsiDiagnosticInfo(diaginfo_buffer, buffer_size);
        if (OK == int_status)
        {
            if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(
                        json_resp, JSON_REF_DEVICE_SI_DIAGNOSTICS_INFO, diaginfo_buffer)))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed %d for %s",
                        status, JSON_REF_DEVICE_SI_DIAGNOSTICS_INFO));
            }
            else
            {
                status = VWSS_API_STATUS_OK;
                VWSS_LOG_INFO(("GetDeviceStatusSiDiagnostics success"));
            }
        }
        else
        {
            /* Engine API fails only if feature not enabled else return always OK. So sending not implemented  */
            status = VWSS_API_STATUS_NOT_IMPLEMENTED;
            VWSS_LOG_WARN(("GetDeviceStatusSiDiagnostics feature not enabled"));
        }
        VWS_free(diaginfo_buffer);
        diaginfo_buffer = NULL;
    }
    VWSS_LOG_FN_EXIT(status);

    return status;
}

SYSTEM_STATUS VWSS_Ref_Devices_ProcessActiveUserProfile(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS   status = VWSS_API_STATUS_OK;
    STATUS          eng_status = ERROR;
    USHORT          user_profile_id = 0;

    VWSS_LOG_FN_ENTRY();

    if (!ctx)
    {
        VWSS_LOG_ERROR(("Invalid Parameter"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }
    user_profile_id = ctx->payload_params.settings_params.user_profile_id;
    if ((user_profile_id >= EPGE_NV_MAX_NUM_USERS) || (user_profile_id == ALL_USER_ID))
    {
        VWSS_LOG_ERROR(("VWSS_Ref_Devices_ProcessActiveUserProfile: Invalid user_profile_id:%d", user_profile_id));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
        goto Exit;
    }

    eng_status = ENGAPIStorageSetActiveUser(user_profile_id);
    if (eng_status == OK)
    {
        VWSS_LOG_INFO(("ENGAPIStorageSetActiveUser user_profile_id:%d successful", user_profile_id));
    }
    else
    {
        VWSS_LOG_ERROR(("ENGAPIStorageSetActiveUser failed status:%d", eng_status));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}

