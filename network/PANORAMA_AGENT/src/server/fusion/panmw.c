 /*
   Copyright (c) NDS Limited 2009

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

/*
   Panorama MW abstraction API

   This API defines two way functionality used for the PANORAMA <--> MW interaction.

   The MW wrapper (CML) should implement the PANMW_P2M_XXX functions
   The PANORAMA shoud should implement the PANMW_M2P_XXX functions

   PANMW_P2M_GetParam implementation example:
   (MW_XXX funcs are the specific MW calls)

   void PANMW_P2M_GetParam(PANMW_REQ_H reqH, PAN_PARAM param, PAN_PARAM_IVECTOR_t iVec){

   PAN_PARAM_VAL paramVal;
   uint32_t instanceId;

   switch (param){
   case PAN_PARAM_U_STB_TEMP:
//get the param synchronicly from the MW
err_stat = MW_GetStbTemp(&(paramVal.uint32));
if (err_stat == NO_ERR)
//report the param value to panorama
PANMW_M2P_GetParam_Response(reqH, &paramVal);
else
//report error to panorama
PANMW_M2P_Failure_Response(reqH, PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA);
break;

case PAN_PARAM_U_TUNER_id_SIGNAL_STRENGTH:
//get the tuner instance id from panorama
instanceId = iVec[0];

//get the param synchronicly from the MW
err_stat = MW_GetTunerSignalStrength(instanceId, &(paramVal.uint32));
if (err_stat == NO_ERR)
//report the param value to panorama
PANMW_M2P_GetParam_Response(reqH, &paramVal);
else
//report error to panorama
PANMW_M2P_Failure_Response(reqH, PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA);
break;

case PAN_PARAM_U_NUM_OF_USB_DEVICES:
//get the param asynchronicly from the MW
MW_GetNumOfUsbDevicesAsync(numUsbDevicesCallbackFunc, reqH); //see callback body defined below
break;
...
...
...
}
}

numUsbDevicesCallbackFunc(uint32_t numOfDevices, MW_TAG reqH){
PAN_PARAM_VAL paramVal;

paramVal.uint32 = numOfDevices;
PANMW_M2P_GetParam_Response(reqH, &paramVal);
}
 */
#include "panmw_common.h"
#include "pan_common.h"
#include "panmw.h"
#include "panmw_sim.h"
#include "panmw_pdm.h"
#include "pan_params.h"
#include "pan_enums.h"
#include "panorama_agent.h"
#include "panorama_mwf_debug.h"
#include "panorama_mwf_common.h"
#include "panorama_mwf.h"
#include "panorama_server.h"
#include "pan_db.h"
#include "pan_mt.h"
#include "dcf.h"
#include "pan_utils.h"
#include "pan_tracker.h"

#include "pcat_view.h"
#include "pcat_cat.h"
#include "pcat_cat_ext.h"
#include "spm_api_frontend.h"
#include "spm_api_disk.h"
#include "spm_api_sysinfo.h"
#include "spm_api_si.h"
#include "spm_api_ssu.h"
#include "spm_api_update.h"
#include "rmf_quota.h"
#include "prefs_api.h"
#include "prefs_api_session.h"
#include "prefs_api_lang.h"
#include "prefs_api_ui.h"
#include "prefs_api_terminal.h"
#include "prefs_api_record.h"
#include "prefs_api_account.h"
#include "prefs_api_ca.h"
#include "prefs_api_lang.h"
#include "pdm_devices.h"
#include <string.h>
#include "spm_api_network.h"
#include "spm_api_system.h"
#include "spm_api_si.h"
#include <stdlib.h>
#include "pdm_devices.h"
#include "pdm_fs.h"
#include "pdm_fp.h"
#include "ncm_session.h"
#include "ncm_interface.h"
#include "ncm_wifi.h"
#include "ncm_dhcp_alg.h"
#include "systemutil.h"
#include "systemutil_thread.h"
#include "systemutil_ctx.h"
#include "sysinit_api.h"
#include "rnc_cfg.h"
#include "cmdc_api.h"
#include "cmdc_api_pb.h"

typedef struct PAN_PrefsValueTag {
    uint32_t value;
    char * valueName;
} PAN_PrefsValue;

#ifndef PANORAMA_MWF_MOCK
#define PANORAMA_MWF_CONVERT_PAN_STATUS(pStatus) PANORAMA_MWF_ConvertPANtatus(pStatus)
void PANORAMA_MWF_ConvertPANtatus(SYSTEM_STATUS* pStatus);
static RNC_CFG_LISTENER_H pan_rnc_handle;
static SPM_API_Network_ListenerHandle pan_spm_sac_handle;
static SPM_API_Network_ListenerHandle pan_spm_ps_handle;
static SPM_API_Network_ListenerHandle pan_spm_sdms_handle;
static SPM_API_SSU_InfoHandle pan_spm_ssu_handle;
static RNC_CFG_LISTENER_H pan_rnc_handle;
static bool isRNCSupported;
static SPM_API_Network_ListenerHandle pan_spm_sac_handle;
static SPM_API_Network_ListenerHandle pan_spm_ps_handle;
static PREFS_API_ListenerHandle pan_prefs_ps_handle;

static SYSTEM_STATUS getFrontEndStatusProp(SPM_API_FrontEnd_Types feType, SPM_API_FrontEnd_Status_PropId propId, uint32_t* pVal);
static SPM_API_FrontEnd_Types instanceId2FrontEndType(uint32_t instanceId);
static SPM_API_FrontEnd_Status_PropId panParam2frontEndStatusPropId(PAN_PARAM panParam);
static SPM_API_DISK_PROP_ID panParam2DiskPropId(PAN_PARAM panParam);
static SPM_API_SYSINFO_PropId panParam2SysInfoPropId(PAN_PARAM panParam);
static SPM_API_SYSINFO_PropId panParam2SysInfoSecondPropId(PAN_PARAM panParam);
static SYSTEM_STATUS panParamGetString(PAN_PARAM param, PAN_PARAM_VAL *paramVal, const void* value, uint32_t allocSize, char ** strOut);
static SYSTEM_STATUS panParamGetStringSupportedAudioMode(uint32_t supported_audio_modes , char * str, size_t maxLen);
static SYSTEM_STATUS panParamGetStringSupportedResolutionMode(uint32_t supported_resolution, char * str, size_t maxLen);
static int panParamAddString(char *str, char *strToAdd, int i, size_t *maxLen);
static void panParamInt2String(uint32_t uin, char* out256);
static void PAN_RNC_CFG_Listener (RNC_CFG_LISTENER_H listener_h, RNC_CFG_EVENT_TYPE type, RNC_CFG_EVENT_DATA *data, uint32_t prv_data);
static void PAN_SPM_Network_SACErrorListener(SPM_API_Network_SACStatus status, uint32_t user_tag);
static void PAN_SPM_Network_PSErrorListener(SPM_API_Network_PSStatus status, uint32_t user_tag);
static void PAN_SPM_Network_SDMSErrorListener(SPM_API_Network_SDMSStatus status, uint32_t user_tag);
static void PAN_PREFS_PSErrorListener(PREFS_API_SyncState SyncState, PREFS_API_SyncInfo SyncInfo, uint32_t UserTag);
static void PAN_CMDC_ErrorListener(CMDC_API_Error_Response_t *errResponse, uint32_t httpResonseCode, uint8_t *compName);
static char* encType2String(NCM_Wifi_EncryptionType_t encType);
static uint32_t KiB_to_MB(xint64_t x64);
static SYSTEM_STATUS prefsTryCommit(SYSTEM_STATUS sysStat, PAN_PARAM param, const char * prefsPropIdName);
static void param2PAN_PrefsValue ( PAN_PARAM param, const PAN_PrefsValue ** pPrefValues, uint32_t * numPrefValues, uint32_t * prefsPropId, const char** prefsPropIdStr);

static bool cmdc_available;

#define STRING_VIDEO_OUTPUT_LENGTH 5


#define STRING_VIDEO_OUTPUT_RESOLUTION_576P "576p"
#define STRING_VIDEO_OUTPUT_RESOLUTION_576I "576i"
#define STRING_VIDEO_OUTPUT_RESOLUTION_1080I "1080i"
#define STRING_VIDEO_OUTPUT_RESOLUTION_1080P "1080p"
#define STRING_VIDEO_OUTPUT_RESOLUTION_720P "720p"
#define STRING_VIDEO_OUTPUT_RESOLUTION_720I "720i"
#define STRING_VIDEO_OUTPUT_RESOLUTION_AUTO "Auto"
#define STRING_VIDEO_OUTPUT_RESOLUTION_EEDID_PREFERRED  "Eedid Preferred"

#define STRING_PICTURE_FORMAT_4_3		 "FullScreen 4:3"
#define STRING_PICTURE_FORMAT_4_3L		 "Letterbox 4:3"
#define STRING_PICTURE_FORMAT_4_3PS		 "PanAndScan 4:3"
#define STRING_PICTURE_FORMAT_16_9		 "FullScreen 16:9"
#define STRING_PICTURE_FORMAT_16_9Z      "Zoom 16:9"
#define STRING_PICTURE_FORMAT_16_9PBX    "Pillarbox 16:9"
#define STRING_PICTURE_FORMAT_14_9Z      "Zoom 14:9"
#define STRING_PICTURE_FORMAT_4_3NC		 "None 4:3"

#define STRING_NCM_WIFI_ENCRYPTION_NONE "None"
#define STRING_NCM_WIFI_ENCRYPTION_UNSUPPORTED "Unsupported"
#define STRING_NCM_WIFI_ENCRYPTION_WEP64 "WEP64"
#define STRING_NCM_WIFI_ENCRYPTION_WEP128 "WEP128"
#define STRING_NCM_WIFI_ENCRYPTION_WPA "WPA"
#define STRING_NCM_WIFI_ENCRYPTION_WPA2 "WPA2"

#define STRING_NCM_HNMODE_SERVER "Server"
#define STRING_NCM_HNMODE_CLIENT "Client"

#define STRING_SSU_SUCCESS "Success"
#define STRING_SSU_FAIL    "Fail"
#define STRING_SSU_NONE    "None"

#define STRING_CONNECTION_SPEED_1000   "1000"
#define STRING_CONNECTION_SPEED_100    "100"
#define STRING_CONNECTION_SPEED_10     "10"

#define STRING_CONNECTION_DUPLEX_HALF    "Half"
#define STRING_CONNECTION_DUPLEX_FULL    "Full"
#define STRING_CONNECTION_DUPLEX_AUTO    "Auto"

#define STRING_CONNECTION_VALUE_UNDEF    "0"

#define STRING_L1TYPE_WIFI_2_4           "WiFi 2.4"
#define STRING_L1TYPE_WIFI_5             "Wifi 5"
#define STRING_L1TYPE_MOCA               "MoCA"
#define STRING_L1TYPE_ETH                "Ethernet"
#define STRING_L1TYPE_DOCSIS             "Docsis"



#define MAX_LENGTH_STRING_CONNECTION_STATUS  (30U)

#define PANORAMA_MWF_LENGTH_STRING (30U)
#define PANORAMA_MWF_LENGTH_STRING_LIST (300U)

#define PAN_PARAM_MAX_STRLEN_IP4 (sizeof("255.255.255.255"))
#define PAN_PARAM_MAX_STRLEN_MAC (18U)
#define PAN_PARAM_MAX_STRLEN_INT32 (12U)

/* define the RFTuner status returned valid values */
#define INDEX_FRONTEND_ERROR_STATUS  (0U)
#define INDEX_FRONTEND_LOCKED_STATUS (1U)
#define INDEX_FRONTEND_NOT_LOCKED_STATUS (2U)
#define INDEX_FRONTEND_NOT_IN_USE_STATUS (3U)
char *  frontend_string_status[] ={"Error","Locked","Not Locked","Not in use"};
#define VALUE_FRONTEND_ERROR_VALUE (0x7fffffffu) /* NOTE: this value is just used to signal
	the adapter internally that there was an error which require using default instead, without using system status for that */

/* define the video format string  returned  */
#define INDEX_VIDEO_FORMAT_UNDEF (0U)
#define INDEX_VIDEO_FORMAT_CVBS (1U)
#define INDEX_VIDEO_FORMAT_RGB  (2U)
#define INDEX_VIDEO_FORMAT_YUV  (3U)
#define INDEX_VIDEO_FORMAT_YC	(4U)
char *  video_format_string[] ={"Undef","CVBS","RGB","YUV","YC"};

/* define the hdmi status returned valid values */
#define INDEX_HDMI_STATUS_OFF  (0U)
#define INDEX_HDMI_STATUS_NOT_AVAILABLE (1U)
#define INDEX_HDMI_STATUS_CONNECTED (2U)
char *  hdmi_string_status[] ={"Off","Not Available","Connected"};

/* define the hdcp status returned valid values */
#define INDEX_HDCP_STATUS_UNDEF			  (0U)
#define INDEX_HDCP_STATUS_AUTHORIZED	  (1U)
#define INDEX_HDCP_STATUS_NOT_AUTHORIZED  (2U)
#define INDEX_HDCP_STATUS_NO_DEVICE		  (3U)
#define INDEX_HDCP_STATUS_ERROR			  (4U)
#define INDEX_HDCP_STATUS_DISABLED		  (5U)
char *  hdcp_string_status[] ={"undef","Authorized","Not Authorized","No Device","Error","Disabled"};

/* define the audio mode supported */
#define STRING_AUDIO_MODE_PCM    "PCM"
#define STRING_AUDIO_MODE_MPEG   "MPEG"
#define STRING_AUDIO_MODE_MP3    "MP3"
#define STRING_AUDIO_MODE_AC3    "AC3"
#define STRING_AUDIO_MODE_AAC    "AAC"

#define STRING_DEVICE_STATUS_UP			"Up"
#define STRING_DEVICE_STATUS_INIT		"Initializing"
#define STRING_DEVICE_STATUS_ERR		"Error"
#define STRING_DEVICE_STATUS_DISABLED	"Disabled"

#define STRING_HDD_STATUS_SPINNING	"Spinning"
#define STRING_HDD_STATUS_STANDBY	"Standby"
#define STRING_HDD_STATUS_SLEEP		"Sleep"
#define STRING_HDD_STATUS_ERROR		"Error"

#define STRING_PVR_STATUS_NOT_READY		"Not Ready"
#define STRING_PVR_STATUS_UNAVAILABLE	"Unavailable"
#define STRING_PVR_STATUS_READY			"Ready"
#define STRING_PVR_STATUS_MIGRATION		"Migration"
#define STRING_PVR_STATUS_DIGIBOX		"Digibox"

#define STRING_SERIES_SINGLE_CHANNEL "Single Channel"
#define STRING_SERIES_ACROSS_CHANNEL "Across Channels"

#define STRING_DISK_MANAGEMENT_AUTO "AUTOMATIC"
#define STRING_DISK_MANAGEMENT_WARNING "WARNING"
#define STRING_DISK_MANAGEMENT_MANUAL "MANUAL"

#define STRING_SKIP_FORWARD_MARKER "By Marker"
#define STRING_SKIP_FORWARD_TIME   "By Time" 
#define STRING_SKIP_FORWARD_10 "+10s"
#define STRING_SKIP_FORWARD_30 "+30s"
#define STRING_SKIP_FORWARD_60 "+60s"
#define STRING_SKIP_FORWARD_300 "+300s"
#define STRING_SKIP_FORWARD_600 "+600s"

#define STRING_SKIP_BACKWARD_MARKER "By Marker"
#define STRING_SKIP_BACKWARD_TIME "By Time"
#define STRING_SKIP_BACKWARD_10 "-10s"
#define STRING_SKIP_BACKWARD_30 "-30s"
#define STRING_SKIP_BACKWARD_60 "-60s"
#define STRING_SKIP_BACKWARD_300 "-300s"
#define STRING_SKIP_BACKWARD_600 "-600s"

#define SUBTITLES_TYPE_STANDARD "standard"
#define SUBTITLES_TYPE_HOH      "HOH"

#define PAN_SPM_SSU_INVALID_HANDLE 0

typedef struct PAN_PrefsStringValuesTag {
	char * acsValue;
	char * prefsValue;
} PAN_PrefsStringValues;

PAN_PrefsStringValues tvGuideStrings[] = {
/* 		ACS string					PREFS string */
	{ "Overlay Video", 				"OverlayVideo"},
	{ "Full Screen With MiniTV", 	"FullScreenWithMiniTv"},
};



/*#define makePrefStringParam(pan, pref) { PAN_PARAM_S_ ## pan, (pref), PAN_DATATYPE_string, sizeof(pan ## _values)/sizeof(pan ## _values[0]), pan ## _values},*/
/*#define makePrefUintParam(pan, pref) { PAN_PARAM_U_ ## pan, (pref), PAN_DATATYPE_uint32},*/

PAN_PrefsValue ASSETS_VIEW_LIBRARY_values[] = {
    { PAN_ENUM_EPG_ASSETS_VIEW_LIBRARY_LIST, "LIST" },
    { PAN_ENUM_EPG_ASSETS_VIEW_LIBRARY_MOSAIC, "MOSAIC" },
};

PAN_PrefsValue ASSETS_VIEW_STORE_values[] = {
    { PAN_ENUM_EPG_ASSETS_VIEW_STORE_LIST, "LIST" },
    { PAN_ENUM_EPG_ASSETS_VIEW_STORE_MOSAIC, "MOSAIC" },
};

PAN_PrefsValue AV_ANALOG_AUDIO_OUTPUT_values[] = {
    { PREFS_API_TERMINAL_AUDIO_OUTPUTS_STATE_ENABLED, "On" },
    { PREFS_API_TERMINAL_AUDIO_OUTPUTS_STATE_MUTED, "Off" },
};

PAN_PrefsValue AV_MAIN_VIDEO_OUTPUT_values[] = {
    { PREFS_API_TERMINAL_OUTPUT_TYPE_AUTO, "Automatic" },
    { PREFS_API_TERMINAL_OUTPUT_TYPE_COMPONENT, "Component" },
    { PREFS_API_TERMINAL_OUTPUT_TYPE_SD, "SCART" },
    { PREFS_API_TERMINAL_OUTPUT_TYPE_HD, "HDMI" },
};

PAN_PrefsValue AV_HDMI_AUDIO_OUTPUT_values[] = {
    { PREFS_API_TERMINAL_AUDIO_OUTPUTS_STATE_ENABLED, "Enabled" },
    { PREFS_API_TERMINAL_AUDIO_OUTPUTS_STATE_MUTED, "Disabled" },
};

PAN_PrefsValue AV_HDMI_AUDIO_DOLBY_values[] = {
    { PREFS_API_TERMINAL_VALUE_HDMI_AUDIO_FORMAT_OUTPUT_PCM, "Disabled" },
    { PREFS_API_TERMINAL_VALUE_HDMI_AUDIO_FORMAT_OUTPUT_DOLBYD, "Enabled" },
};

PAN_PrefsValue AV_HDMI_RESOLUTION_values[] = {
    { PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_AUTOMATIC, "Auto"},
    { PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_480P, "480p"},
    { PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_576I, "576i"},
    { PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_576P, "576p"},
    { PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_720I, "720i"},
    { PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_720P, "720p"},
    { PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_1080I, "1080i"},
    { PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_1080P, "1080p"},
    { PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_EEDID_PREFERRED, "TV Preferred"},
};

PAN_PrefsValue AV_SCART_AV_CONTROL_values[] = {
    { PREFS_API_TERMINAL_VALUE_VIDEO_SCART_CONTROL_DISABLE, "Disabled" },
    { PREFS_API_TERMINAL_VALUE_VIDEO_SCART_CONTROL_ENABLE, "Enabled" },
};

PAN_PrefsValue AV_SPDIF_OUTPUT_values[] = {
    { PREFS_API_TERMINAL_AUDIO_OUTPUTS_STATE_ENABLED, "Enabled" },
    { PREFS_API_TERMINAL_AUDIO_OUTPUTS_STATE_MUTED, "Disabled" },
};

PAN_PrefsValue AV_SPDIF_DOLBY_values[] = {
    { PREFS_API_TERMINAL_VALUE_OPTICAL_OUTPUT_NORMAL, "Disabled" },
    { PREFS_API_TERMINAL_VALUE_OPTICAL_OUTPUT_DOLBYD, "Enabled" },
};

PAN_PrefsValue AV_DIGITAL_AUDIO_DOLBY_values[] = {
    { PREFS_API_TERMINAL_VALUE_AUDIO_FORMAT_MPEG, "Disabled" },
    { PREFS_API_TERMINAL_VALUE_AUDIO_FORMAT_DOLBYD, "Enabled" },
};

PAN_PrefsValue AV_3D_MODE_values[] = {
    { PREFS_API_TERMINAL_3D_MODE_DISABLED, "Disabled" },
    { PREFS_API_TERMINAL_3D_MODE_ENABLED, "Manual" },
    { PREFS_API_TERMINAL_3D_MODE_AUTO, "Automatic" },
};

PAN_PrefsValue USER_AUDO_STBY_MODE_values[] = {
    { PREFS_API_TERMINAL_AUTOMATIC_STANDBY_DISABLED, "Off" },
    { PREFS_API_TERMINAL_AUTOMATIC_STANDBY_ALWAYS_ENABLED, "Always On" },
    { PREFS_API_TERMINAL_AUTOMATIC_STANDBY_TIME_BASED, "Night Time" },
};


#define STANDBY_MASK (PREFS_API_TERMINAL_VALUE_DEFAULT_STANDBY_ACTIVE_STANDBY | \
PREFS_API_TERMINAL_VALUE_DEFAULT_STANDBY_SUSPEND | PREFS_API_TERMINAL_VALUE_DEFAULT_STANDBY_OFF)

PAN_PrefsValue USER_DEFAULT_STBY_MODE_values[] = {
    { PREFS_API_TERMINAL_VALUE_DEFAULT_STANDBY_ACTIVE_STANDBY, "active" },
    { PREFS_API_TERMINAL_VALUE_DEFAULT_STANDBY_SUSPEND, "suspend" },
    { PREFS_API_TERMINAL_VALUE_DEFAULT_STANDBY_OFF, "off" },
    { PREFS_API_TERMINAL_VALUE_DEFAULT_STANDBY_STANDBY_SUSPEND_WITH_CM_ON, "suspend cm on" },
    { PREFS_API_TERMINAL_VALUE_DEFAULT_STANDBY_STANDBY_OFF_WITH_CM_ON, "off cm on"},
};

PAN_PrefsValue AV_COMPONENT_RESOLUTION_values[] = {
    {PREFS_API_TERMINAL_ANALOGUE_HD_RESOLUTION_AUTO, "TV Auto"},
    {PREFS_API_TERMINAL_ANALOGUE_HD_RESOLUTION_1080_I, "1080i"},
    {PREFS_API_TERMINAL_ANALOGUE_HD_RESOLUTION_720_P, "720p"},
    {PREFS_API_TERMINAL_ANALOGUE_HD_RESOLUTION_480_P, "480p"},
};

PAN_PrefsValue USER_CHANNEL_LINEUP_FILTER_values[] = {
    {PREFS_API_UI_CHANNEL_LINEUP_FILTER_OFF, "Off"},
    {PREFS_API_UI_CHANNEL_LINEUP_FILTER_BY_FAVORITES, "Favorites"},
    {PREFS_API_UI_CHANNEL_LINEUP_FILTER_BY_SUBSCRIBED, "Subscribed"},
};

PAN_PrefsValue AV_SD_ASPECT_RATIO_values[] = {
    {PREFS_API_TERMINAL_VALUE_ASPECT_RATIO_16_9, "16:9"},
    {PREFS_API_TERMINAL_VALUE_ASPECT_RATIO_4_3, "4:3"},
};

PAN_PrefsValue AV_PICTURE_TRANSFORM_TO_4_3_values[] = {
    {PREFS_API_TERMINAL_VALUE_PICTURE_FORMAT_4_3L, "Letterbox"},
    {PREFS_API_TERMINAL_VALUE_PICTURE_FORMAT_4_3PS, "PanAndScan"},
    {PREFS_API_TERMINAL_VALUE_PICTURE_FORMAT_4_3NC, "FullScreen"},
};

PAN_PrefsValue AV_PICTURE_TRANSFORM_TO_16_9_values[] = {
    {PREFS_API_TERMINAL_VALUE_PICTURE_FORMAT_16_9, "FullScreen"},
    {PREFS_API_TERMINAL_VALUE_PICTURE_FORMAT_16_9Z, "Zoom"},
    {PREFS_API_TERMINAL_VALUE_PICTURE_FORMAT_16_9PBX, "Pillarbox"},
};

PAN_PrefsValue HDMI_COLORMODE_values[] = {
    {PREFS_API_TERMINAL_VALUE_COLOR_MODE_AUTO, "Auto"},
    {PREFS_API_TERMINAL_VALUE_COLOR_MODE_RGB, "RGB"},
    {PREFS_API_TERMINAL_VALUE_COLOR_MODE_YCBCR422, "YCBCR422"},
    {PREFS_API_TERMINAL_VALUE_COLOR_MODE_YCBCR444, "YCBCR444"},
};

typedef struct PAN_PrefsParamTag {
    PAN_PARAM param;
    PREFS_API_TERMINAL_PropId prop;
    PAN_DATATYPE_t dataType;
    uint32_t numValues;
    PAN_PrefsValue * values;
} PAN_PrefsParam;


PAN_PrefsParam prefParams[] = {
{PAN_PARAM_S_AV_ANALOG_AUDIO_OUTPUT, PREFS_API_TERMINAL_PROPID_UINT32_SD_AUDIO_OUTPUTS_STATE, PAN_DATATYPE_string, sizeof(AV_ANALOG_AUDIO_OUTPUT_values)/sizeof(AV_ANALOG_AUDIO_OUTPUT_values[0]), AV_ANALOG_AUDIO_OUTPUT_values},
{PAN_PARAM_S_AV_MAIN_VIDEO_OUTPUT, PREFS_API_TERMINAL_PROPID_UINT32_PREFERED_OUTPUT_TYPE, PAN_DATATYPE_string, sizeof(AV_MAIN_VIDEO_OUTPUT_values)/sizeof(AV_MAIN_VIDEO_OUTPUT_values[0]), AV_MAIN_VIDEO_OUTPUT_values},
{PAN_PARAM_S_AV_HDMI_AUDIO_OUTPUT, PREFS_API_TERMINAL_PROPID_UINT32_HD_AUDIO_OUTPUTS_STATE, PAN_DATATYPE_string, sizeof(AV_HDMI_AUDIO_OUTPUT_values)/sizeof(AV_HDMI_AUDIO_OUTPUT_values[0]), AV_HDMI_AUDIO_OUTPUT_values},
{PAN_PARAM_S_AV_HDMI_AUDIO_DOLBY, PREFS_API_TERMINAL_PROPID_UINT32_HDMI_AUDIO_FORMAT_OUTPUT, PAN_DATATYPE_string, sizeof(AV_HDMI_AUDIO_DOLBY_values)/sizeof(AV_HDMI_AUDIO_DOLBY_values[0]), AV_HDMI_AUDIO_DOLBY_values},
{PAN_PARAM_S_AV_HDMI_RESOLUTION, PREFS_API_TERMINAL_PROPID_UINT32_HD_RESOLUTION, PAN_DATATYPE_string, sizeof(AV_HDMI_RESOLUTION_values)/sizeof(AV_HDMI_RESOLUTION_values[0]), AV_HDMI_RESOLUTION_values},
{PAN_PARAM_S_AV_SCART_AV_CONTROL, PREFS_API_TERMINAL_PROPID_UINT32_SCART_CONTROL, PAN_DATATYPE_string, sizeof(AV_SCART_AV_CONTROL_values)/sizeof(AV_SCART_AV_CONTROL_values[0]), AV_SCART_AV_CONTROL_values},
{PAN_PARAM_S_AV_SPDIF_OUTPUT, PREFS_API_TERMINAL_PROPID_UINT32_SPDIF_AUDIO_OUTPUTS_STATE, PAN_DATATYPE_string, sizeof(AV_SPDIF_OUTPUT_values)/sizeof(AV_SPDIF_OUTPUT_values[0]), AV_SPDIF_OUTPUT_values},
{PAN_PARAM_S_AV_SPDIF_DOLBY, PREFS_API_TERMINAL_PROPID_UINT32_OPTICAL_OUTPUT, PAN_DATATYPE_string, sizeof(AV_SPDIF_DOLBY_values)/sizeof(AV_SPDIF_DOLBY_values[0]), AV_SPDIF_DOLBY_values},
{PAN_PARAM_S_AV_DIGITAL_AUDIO_DOLBY, PREFS_API_TERMINAL_PROPID_UINT32_AUDIO_FORMAT, PAN_DATATYPE_string, sizeof(AV_DIGITAL_AUDIO_DOLBY_values)/sizeof(AV_DIGITAL_AUDIO_DOLBY_values[0]), AV_DIGITAL_AUDIO_DOLBY_values},
{PAN_PARAM_S_AV_3D_MODE, PREFS_API_TERMINAL_PROPID_UINT32_3D_MODE, PAN_DATATYPE_string, sizeof(AV_3D_MODE_values)/sizeof(AV_3D_MODE_values[0]), AV_3D_MODE_values},
{PAN_PARAM_S_USER_AUDO_STBY_MODE, PREFS_API_TERMINAL_PROPID_UINT32_AUTOMATIC_STANDBY_MODE, PAN_DATATYPE_string, sizeof(USER_AUDO_STBY_MODE_values)/sizeof(USER_AUDO_STBY_MODE_values[0]), USER_AUDO_STBY_MODE_values},
{PAN_PARAM_S_USER_DEFAULT_STBY_MODE, PREFS_API_TERMINAL_PROPID_UINT32_DEFAULT_STANDBY, PAN_DATATYPE_string, sizeof(USER_DEFAULT_STBY_MODE_values)/sizeof(USER_DEFAULT_STBY_MODE_values[0]), USER_DEFAULT_STBY_MODE_values},
{PAN_PARAM_U_USER_INACTIVE_BEFORE_STBY, PREFS_API_TERMINAL_PROPID_UINT32_INACTIVITY_PERIOD, PAN_DATATYPE_uint32},
{PAN_PARAM_U_AV_SPDIF_DELAY,PREFS_API_TERMINAL_PROPID_UINT32_OPTICAL_AUDIO_OUTPUT_DELAY, PAN_DATATYPE_uint32},
{PAN_PARAM_U_AV_HDMI_DELAY,PREFS_API_TERMINAL_PROPID_UINT32_HDMI_AUDIO_OUTPUT_DELAY, PAN_DATATYPE_uint32},
{PAN_PARAM_U_USER_VFD_LIMINOSITY, PREFS_API_TERMINAL_PROPID_UINT32_FP_MAIN_DISPLAY_LUMINOSITY, PAN_DATATYPE_uint32},
{PAN_PARAM_S_AV_COMPONENT_RESOLUTION, PREFS_API_TERMINAL_PROPID_UINT32_ANALOGUE_HD_RESOLUTION, PAN_DATATYPE_string, sizeof(AV_COMPONENT_RESOLUTION_values)/sizeof(AV_COMPONENT_RESOLUTION_values[0]), AV_COMPONENT_RESOLUTION_values},
{PAN_PARAM_S_AV_PICTURE_TRANSFORM_TO_4_3, PREFS_API_TERMINAL_PROPID_UINT32_PICTURE_TRANSFORM_TO_4_3, PAN_DATATYPE_string, sizeof(AV_PICTURE_TRANSFORM_TO_4_3_values)/sizeof(AV_PICTURE_TRANSFORM_TO_4_3_values[0]), AV_PICTURE_TRANSFORM_TO_4_3_values},
{PAN_PARAM_S_AV_PICTURE_TRANSFORM_TO_16_9, PREFS_API_TERMINAL_PROPID_UINT32_PICTURE_TRANSFORM_TO_16_9, PAN_DATATYPE_string, sizeof(AV_PICTURE_TRANSFORM_TO_16_9_values)/sizeof(AV_PICTURE_TRANSFORM_TO_16_9_values[0]), AV_PICTURE_TRANSFORM_TO_16_9_values},
{PAN_PARAM_S_AV_SD_ASPECT_RATIO, PREFS_API_TERMINAL_PROPID_UINT32_SD_PICTURE_ASPECT_RATIO, PAN_DATATYPE_string, sizeof(AV_SD_ASPECT_RATIO_values)/sizeof(AV_SD_ASPECT_RATIO_values[0]), AV_SD_ASPECT_RATIO_values},
{PAN_PARAM_S_AV_HDMI_COLOR_MODE, PREFS_API_TERMINAL_PROPID_UINT32_HD_COLOR_MODE, PAN_DATATYPE_string, sizeof(HDMI_COLORMODE_values)/sizeof(HDMI_COLORMODE_values[0]), HDMI_COLORMODE_values},
};
#endif

static int PanoramaInitCalls = 0;
static int PanoramaInitCbCalls = 0;
static PCAT_VIEW_HANDLE PAN_RECORDED_VIEW = PCAT_VIEW_ILLEGAL;
static PCAT_VIEW_CLIENT_ID pan_client_id = PCAT_VIEW_CLIENT_ID_UNDEF;
static PREFS_API_SessionHandle s_sessionHandle = 0U;
static PREFS_API_TerminalHandle s_l_terminal_handle =0U;
static PREFS_API_UIHandle s_uiHandle= 0U;
static PREFS_API_RecordHandle s_recHandle = 0U;
static PREFS_API_CAHandle s_caHandle = 0U;
static PREFS_API_AccountHandle s_accountHandle = 0U;
static PREFS_API_LangHandle s_langHandle = 0U;
static SPM_API_FrontEnd_ListenerHandle s_spm_client_handle;
static PREFS_API_ListenerHandle s_panmw_system_prefs_state_listener_handle = 0U;
static NCM_SESSION_Handle_t s_ncm_sessionHandle = NCM_SESSION_ILLEGAL_HANDLE;

static void PANORAMA_MWF_PREFS_API_TERMINAL_HdmiStateListener(PREFS_API_TERMINAL_HdmiState hdmi_state, uint32_t user_tag);
static void PANORAMA_MWF_SignalStateListener(SPM_API_FrontEnd_Types frontend_type, SPM_API_FrontEnd_SignalStatus_Types status, SPM_API_FrontEnd_Job_Type job_type, uint32_t user_tag);
static void PANORAMA_MWF_PREFS_API_SystemStateListener(PREFS_API_SystemStateNotification system_state, uint32_t user_tag);
static void panParamNcmSessionListener(NCM_SESSION_Handle_t sHandle, NCM_SESSION_Event_t *sEvents,void *sUserContext);

static const uint32_t INVALID_SIGNAL_STRENGTH  = 0xffffffffU;


MEMMAN_API_MemoryPoolHandle*    s_panMwfPool = NULL;

static const SYSTEMTIME_CLOCK_CALENDAR default_time_t_cal={2001U,1U,1U,0U,0U,0U,0U};
time_t default_time_t = 0L;


/*===========================================================================*\
  Macros
  \*===========================================================================*/

/* warn about retrival problem stat, without goto */
#define E_WARN_STAT_RET(stat,func) do{ \
	if (!IS_OK((stat))){ \
		PANOS_LOG_ERROR("%s failed: stat=0x%x", (func), (stat));\
		(stat) = PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA; \
	}}while(0)

/* warn about retrival problem stat, without goto with PARAM */
#define E_WARN_STAT_RET_PARAM(stat,func) do{ \
	if (!IS_OK((stat))){ \
		PANOS_LOG_ERROR("%s failed: stat=0x%x, param=%s", (func), (stat), DCF_GetParamName(param));\
		(stat) = PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA; \
	}}while(0)

/* handle unknown value*/
#define E_VALUE_UNKNOWN_U(stat,value) do{ \
	PANOS_LOG_ERROR("Unkown retrived value, param : %d, value : %d", param, (uint32_t)(value));\
	(stat) = PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA; \
}while(0)

/* handle pointer to unknown value*/
#define E_PVALUE_UNKNOWN_U(stat) do{ \
	PANOS_LOG_ERROR("Unkown retrived value, param : %d, value : %d", param, *((uint32_t*)(value)) );\
	(stat) = PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA; \
}while(0)

/* handle unknown enum value*/
#define E_EVALUE_UNKNOWN_U(stat,value,paramVal1) do{ \
	PANOS_LOG_ERROR("Unkown retrived value, param : %d, value : %d", param, (uint32_t)(value));\
	(paramVal1).panEnum = PAN_ENUM_NULL; \
}while(0)

/*===========================================================================*\
  Panorama to MW functions (PANMW_P2M_)
  THOSE FUNCTIONS SHOULD BE IMPLEMENTED BY THE MW WRAPPER (CML)
  \*===========================================================================*/

/*===========================================================================*/
/**  @brief Get param value request function
 *   In response to this call the CML should call PANMW_M2P_GetParam_Response for reporting the param value or PANMW_M2P_Failure_Response in case of a failure
 *   After one of those two functions is called the request is closed and the the reqH is no longer valid.
 *
 *  @param[in] reqH: the request handle
 *  @param[in] param: the param requested
 *  @param[in] iVec: the instance indexes
 */
PANMW_STAT PANMW_P2M_GetParam(PANMW_REQ_H reqH, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec)
{
	PAN_PARAM_VAL paramVal;
	char* strForVal = NULL;
#ifndef PANORAMA_MWF_MOCK
	uint32_t instanceId = 0;
	SYSTEM_STATUS sysStat = PANORAMA_AGENT_STATUS_OK;
#endif
	PANOS_DECLARE_FUNCTION("PANMW_P2M_GetParam");
	PANOS_LOG_FN_ENTRY();
	PANOS_LOG_INFO("reqH = %d and param = %d ", reqH,param);
#ifdef PANORAMA_MWF_MOCK
	paramVal.int32 = (int32_t) 5;


	PANOS_LOG_INFO("MOCK PANMW_P2M_GetParam called ?- %d", paramVal.int32);

	PANMW_M2P_GetParam_Response(reqH, &paramVal);
	return PANMW_STAT_OK;
#else
	char tmp[128];
	tmp[0]=0;
	paramVal.string.buf=tmp;
	paramVal.string.len=sizeof(tmp);
	switch (param)
	{
		case PAN_PARAM_D_INFO_LAST_MAINTENANCE:
			{
				SYSTEMTIME_TIMEDATE tmpTime;
				sysStat = SPM_API_UPDATE_GetLastSuccessfulUpdateTime(&tmpTime); E(sysStat);
				paramVal.dateTime = (time_t)tmpTime;
				if (paramVal.dateTime == SYSTEMTIME_TIMEDATE_INVALID)
				{
					paramVal.dateTime = 0;
				}
				panParamGetParamSyncResponse(&sysStat,reqH,&paramVal,NULL);
				break;
			}

		case PAN_PARAM_S_STB_EPG_VERSION:
		case PAN_PARAM_S_RFRCU_LAST_KEY_CODE:
			{
				paramVal.string.buf = "";
				panParamGetParamSyncResponse(&sysStat,reqH,&paramVal,NULL);
				break;
			}
        case PAN_PARAM_D_LAST_AMS_PROXY_FAILURE:
        case PAN_PARAM_D_LAST_APP_STORE_FAILURE:
        case PAN_PARAM_D_LAST_AUTH_FAILURE:
        case PAN_PARAM_D_LAST_CMDC_FAILURE:
        case PAN_PARAM_D_LAST_IMAGE_SERVER_FAILURE:
        case PAN_PARAM_D_LAST_PS_FAILURE:
        case PAN_PARAM_D_LAST_TMS_FAILURE:
        case PAN_PARAM_D_MW_HeadendServices_LastVODPumpFailure:
        case PAN_PARAM_D_MW_HeadendServices_LastVODSRMFailure:
        case PAN_PARAM_D_HDD_i_MAX_TEMP_TIME:
        case PAN_PARAM_D_LAST_HEP_FAILURE:
        case PAN_PARAM_D_LAST_SDMS_FAILURE:
		case PAN_PARAM_D_RFRCU_LAST_KEY_TIMESTAMP:
			{
				paramVal.dateTime = 0;
				panParamGetParamSyncResponse(&sysStat,reqH,&paramVal,NULL);
				break;
			}
		case PAN_PARAM_I_HDD_i_MAX_TEMP:
			{
				paramVal.int32 = INVALID_TEMPERATURE;
				panParamGetParamSyncResponse(&sysStat,reqH,&paramVal,NULL);
				break;
			}
		case PAN_PARAM_S_PANEL_LED_i_NAME:
		case PAN_PARAM_S_PANEL_LED_i_STATE:
			{
				PDM_FP_HANDLE handles[PDM_FP_MAX_HANDLES];
				uint32_t count;
				char name[PDM_FP_MAX_INDICATOR_LENGTH];

				/*the option of index = 0 is blocked in cwmp_params*/
				PANOS_LOG_ASSERT((iVec[0]>0));

				instanceId = ((uint32_t)iVec[0])-1U;
				if(SYSTEM_STATUS_IS_OK(sysStat))
				{
					sysStat = PDM_FP_GetNumIndicators(&count, handles);
					E_WARN_STAT_RET_PARAM(sysStat,"PDM_FP_GetNumIndicators");
				}
				if(param==PAN_PARAM_S_PANEL_LED_i_NAME)
				{
					if(SYSTEM_STATUS_IS_OK(sysStat))
					{
						sysStat = PDM_FP_GetIndicatorName(handles[instanceId], (unsigned char*) name);
						E_WARN_STAT_RET_PARAM(sysStat,"PDM_FP_GetIndicatorName");
						paramVal.string.buf = name;
					}

				}
				else /*if(param==PAN_PARAM_S_PANEL_LED_i_STATE)*/
				{
					PDM_FP_STATE state;
					uint32_t luminosity_dummy;
					if(SYSTEM_STATUS_IS_OK(sysStat))
					{
						sysStat = PDM_FP_GetState(handles[instanceId], &state, &luminosity_dummy);
						E_WARN_STAT_RET_PARAM(sysStat,"PDM_FP_GetState");
					}
					if(SYSTEM_STATUS_IS_OK(sysStat))
					{
						switch (state)
						{
							case PDM_FP_STATE_ON:
								paramVal.string.buf = "On";
								break;
							case PDM_FP_STATE_OFF:
								paramVal.string.buf = "Off";
								break;
							case PDM_FP_STATE_RED:
								paramVal.string.buf = "Red";
								break;
							case PDM_FP_STATE_GREEN:
								paramVal.string.buf = "Green";
								break;
							case PDM_FP_STATE_ORANGE:
								paramVal.string.buf = "Orange";
								break;
							case PDM_FP_STATE_BLUE:
								paramVal.string.buf = "Blue";
								break;
							case PDM_FP_STATE_AMBER:
								paramVal.string.buf = "Amber";
								break;
							case PDM_FP_STATE_YELLOW:
								paramVal.string.buf = "Yellow";
								break;
							case PDM_FP_STATE_WHITE:
								paramVal.string.buf = "White";
								break;
							default:
								sysStat = PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA;
					                        break;
                                        	}
						E_WARN_STAT_RET_PARAM(sysStat,"PDM_FP_STATE");
					}
				}
				panParamGetParamSyncResponse(&sysStat,reqH,&paramVal,NULL);
				break;
			}
		case PAN_PARAM_S_TUNER_i_SIGNAL_MODULATION :
			paramVal.string.buf="";
			panParamGetParamSyncResponse(&sysStat,reqH,&paramVal,NULL);
			break;
		case PAN_PARAM_I_TUNER_i_SIGNAL_STRENGTH :
		case PAN_PARAM_U_TUNER_i_SIGNAL_STRENGTH_CENT :
		case PAN_PARAM_U_TUNER_i_SIGNAL_QUALITY :
		case PAN_PARAM_U_TUNER_i_SIGNAL_QUALITY_CENT :
		case PAN_PARAM_S_TUNER_i_SIGNAL_STATUS :
		case PAN_PARAM_S_TUNER_i_SIGNAL_NETWORK_ID :
		case PAN_PARAM_S_TUNER_i_SIGNAL_TRANSPORT_ID :
		case PAN_PARAM_S_TUNER_i_SIGNAL_FREQUENCY :
			{
				SPM_API_FrontEnd_Types  feType=  SPM_API_FRONTEND_UNDEF;
				uint32_t				return_value = 0U;
				

				/* get the tuner instance id from panorama */
				instanceId = iVec[0];

				/* convert the tuner instance id to front-end-type */
				feType = instanceId2FrontEndType(instanceId);
				if (feType == SPM_API_FRONTEND_UNDEF)
				{
					sysStat= PANORAMA_AGENT_STATUS_INVALID_PARAMETERS;
					PANOS_LOG_ERROR("Invalid front-end type");
				}

				/* get the param synchronicly from the MW */
				if (SYSTEM_STATUS_IS_OK(sysStat))
				{
					sysStat = getFrontEndStatusProp(feType, panParam2frontEndStatusPropId(param), &return_value);
					E_WARN_STAT_RET_PARAM(sysStat,"getFrontEndStatusProp");
				}

				/* transfer the value to final format */
				if (SYSTEM_STATUS_IS_OK(sysStat))
				{
					switch(param)
					{
						/* check if not close/don't have media connected "Not in use", otherwise,
						convert the signal status to string "Error", "Locked" or "Not Locked" */
						case PAN_PARAM_S_TUNER_i_SIGNAL_STATUS:
							{
								uint32_t mediaCon = 0U;
								uint32_t l_fe_status = 0;
								sysStat = getFrontEndStatusProp(feType, SPM_API_FRONTEND_STATUS_PROPID_TUNER_STATUS, &l_fe_status);
								E_WARN_STAT_RET_PARAM(sysStat,"getFrontEndStatusProp");
								if (l_fe_status!=SPM_API_FRONTEND_TUNERSTATUS_CLOSED && SYSTEM_STATUS_IS_OK(sysStat))
								{
									sysStat = getFrontEndStatusProp(feType, SPM_API_FRONTEND_STATUS_PROPID_ACTIVE_MEDIA_CONNECTIONS, &mediaCon);
									E_WARN_STAT_RET_PARAM(sysStat,"getFrontEndStatusProp");
								}
								if ((l_fe_status==SPM_API_FRONTEND_TUNERSTATUS_CLOSED || mediaCon==0U) && SYSTEM_STATUS_IS_OK(sysStat))
								{
									paramVal.string.buf = frontend_string_status[INDEX_FRONTEND_NOT_IN_USE_STATUS];
									break;
								}
								sysStat = panParamGetString(param, &paramVal, &return_value, PANORAMA_MWF_LENGTH_STRING, &strForVal);
								break;
							}
						/* convert the uint32_t return value to string using snprintf */
						case PAN_PARAM_S_TUNER_i_SIGNAL_FREQUENCY:
						case PAN_PARAM_S_TUNER_i_SIGNAL_NETWORK_ID:							
						case PAN_PARAM_S_TUNER_i_SIGNAL_TRANSPORT_ID:						
							sysStat = panParamGetString(param, &paramVal, &return_value, PAN_PARAM_MAX_STRLEN_INT32, &strForVal);
							break;
						case PAN_PARAM_I_TUNER_i_SIGNAL_STRENGTH:
							if(return_value == VALUE_FRONTEND_ERROR_VALUE || return_value ==(uint32_t)INVALID_SIGNAL_STRENGTH)
							{
								paramVal.int32 = 0;
							}
							else
							{
								paramVal.int32 =(((int32_t) return_value)-255)/2;
							}
							PANOS_LOG_INFO("int32_t = <%d>", paramVal.int32);
							break;
						case PAN_PARAM_U_TUNER_i_SIGNAL_STRENGTH_CENT:
						case PAN_PARAM_U_TUNER_i_SIGNAL_QUALITY:
						case PAN_PARAM_U_TUNER_i_SIGNAL_QUALITY_CENT:
							paramVal.uint32 = (return_value != VALUE_FRONTEND_ERROR_VALUE)? return_value : 0;
							PANOS_LOG_INFO("uint32_t = <%d>", paramVal.uint32);
							break;
						default: /* only for MISRA, we handle default for switch case here*/
							break;
					}
				}
				panParamGetParamSyncResponse(&sysStat,reqH,&paramVal,strForVal);
				break;
			}
			/* list of the no supported API*/
			/*case PAN_PARAM_B_CINCH_ANALOG_AUDIO_OUTPUT:
			  case PAN_PARAM_B_SPDIF_DIGITAL_AUDIO_OUTPUT:
			  case PAN_PARAM_S_DEFAULT_VIDEO_OUTPUT:
			  case PAN_PARAM_S_LED_i_NAME:
			  case PAN_PARAM_U_HDD_READ_ERROR_COUNT:
			  case PAN_PARAM_U_HDD_WRITE_ERROR_COUNT:
			  case PAN_PARAM_B_HDMI_AUDIO_ACTIVE:
			  case PAN_PARAM_U_HDD_i_MAX_TEMPERATURE:
			  case PAN_PARAM_B_SCART_TV_STATUS:
			  case PAN_PARAM_U_HDD_i_WRITE_ERROR_COUNT:
			  */

		case PAN_PARAM_U_HDD_i_READ_ERROR_COUNT:
		case PAN_PARAM_U_HDD_i_REALLOCATED_SECTOR_COUNT:
		case PAN_PARAM_S_HDD_i_SERIAL_NUM:
		case PAN_PARAM_H_HDD_i_MANUFACTURER:
		case PAN_PARAM_S_HDD_i_MODEL_NUM:
		case PAN_PARAM_S_HDD_i_STATUS:
			{
				SYSTEMCOMMON_DEVICE_HANDLE devHandle = SYSTEMCOMMON_DEVICE_HANDLE_INVALID;
				if (iVec[0]!= 1)
				{
					sysStat = PANORAMA_AGENT_STATUS_INVALID_PARAMETERS;
					PANOS_LOG_ERROR("iVec[0]=%d is not a valid HDD index", iVec[0]);
				}
				if ( SYSTEM_STATUS_IS_OK(sysStat) )
				{
					sysStat = PDM_FS_GetPrimaryDevice(&devHandle);
					E_WARN_STAT_RET_PARAM(sysStat,"PDM_FS_GetPrimaryDevice");
				}

				if ( SYSTEM_STATUS_IS_OK(sysStat) )
				{
					switch(param)
					{
						case PAN_PARAM_U_HDD_i_READ_ERROR_COUNT:
							{
								uint8_t readErr = 0U;
								sysStat = PDM_DEVICES_GetReadErrorCount(devHandle,&readErr);
								E_WARN_STAT_RET_PARAM(sysStat,"PDM_DEVICES_GetReadErrorCount");
								if (SYSTEM_STATUS_IS_OK(sysStat))
								{
									paramVal.uint32 = (uint32_t)readErr;
									PANOS_LOG_INFO("paramVal.uint32(): value = %d", paramVal.uint32);
								}
								break;
							}
						case PAN_PARAM_U_HDD_i_REALLOCATED_SECTOR_COUNT:
							{
								uint8_t reallocCount = 0U;
								sysStat = PDM_DEVICES_GetReallocCount(devHandle,&reallocCount);
								E_WARN_STAT_RET_PARAM(sysStat,"PDM_DEVICES_GetReallocCount");
								if (SYSTEM_STATUS_IS_OK(sysStat))
								{
									paramVal.uint32 = (uint32_t)reallocCount;
									PANOS_LOG_INFO("paramVal.uint32(): value = %d", paramVal.uint32);
								}
								break;
							}
						case PAN_PARAM_S_HDD_i_SERIAL_NUM:
						case PAN_PARAM_H_HDD_i_MANUFACTURER:
						case PAN_PARAM_S_HDD_i_MODEL_NUM:
							{
								sysStat = panParamGetString(param, &paramVal, &devHandle, PANORAMA_MWF_LENGTH_STRING_LIST, &strForVal);
								break;
							}
						case PAN_PARAM_S_HDD_i_STATUS:
							{
								PDM_FS_DeviceInfo l_pdmFsDevInfo;
								sysStat = PDM_FS_DevGetInfo(devHandle, &l_pdmFsDevInfo);
								E_WARN_STAT_RET_PARAM(sysStat,"PDM_FS_DevGetInfo");
								if (SYSTEM_STATUS_IS_OK(sysStat))
								{
									sysStat = panParamGetString(param, &paramVal, &l_pdmFsDevInfo, PANORAMA_MWF_LENGTH_STRING_LIST, &strForVal);
								}
								break;
							}
						default: break;
					}
				}
				panParamGetParamSyncResponse(&sysStat,reqH,&paramVal,strForVal);
				break;
			}

		case PAN_PARAM_B_HDMI_AUDIO_ACTIVE:
		case PAN_PARAM_U_HDD_i_MAX_TEMPERATURE:
		case PAN_PARAM_B_CINCH_ANALOG_AUDIO_OUTPUT:
		case PAN_PARAM_B_SPDIF_DIGITAL_AUDIO_OUTPUT:
		case PAN_PARAM_B_SCART_TV_STATUS:
		case PAN_PARAM_S_DEFAULT_VIDEO_OUTPUT:
		case PAN_PARAM_U_HDD_i_WRITE_ERROR_COUNT:
		case PAN_PARAM_S_LED_i_NAME:
			{
				sysStat=PANORAMA_AGENT_STATUS_NOT_SUPPORTED_API;
				panParamGetParamSyncResponse(&sysStat,reqH,&paramVal,NULL);
				break;
			}
		case PAN_PARAM_U_HDD_i_AVAILABLE_USER_QUOTA :
		case PAN_PARAM_U_HDD_i_USER_QUOTA_SIZE :
		case PAN_PARAM_U_HDD_i_AVAILABLE_NETWORK_QUOTA :
		case PAN_PARAM_U_HDD_i_NETWORK_QUOTA_SIZE :
			{
				static char s_quotaNameUSER[RMF_MAX_QUOTA_NAME] = "user";
				static char s_quotaNameNETWORK[RMF_MAX_QUOTA_NAME] = "system";
				char*       quotaName = NULL;
				xint64_t    maxSizeInKiB;
				xint64_t    usedSizeInKiB;
				uint32_t    usedPercents;
				xint64_t    availableSizeInKiB;

				/* decide the quota-name to use */
				switch (param)
				{
					case PAN_PARAM_U_HDD_i_AVAILABLE_USER_QUOTA :
					case PAN_PARAM_U_HDD_i_USER_QUOTA_SIZE :
						quotaName = s_quotaNameUSER;
						break;
					case PAN_PARAM_U_HDD_i_AVAILABLE_NETWORK_QUOTA :
					case PAN_PARAM_U_HDD_i_NETWORK_QUOTA_SIZE :
						quotaName = s_quotaNameNETWORK;
						break;
					default: /* only for MISRA */
						break;
				}

				if (iVec[0]!= 1)
				{
					sysStat = PANORAMA_AGENT_STATUS_INVALID_PARAMETERS;
					PANOS_LOG_ERROR("iVec[0]=%d is not a valid HDD index", iVec[0]);
				}
				if (SYSTEM_STATUS_IS_OK(sysStat) )
				{
					sysStat = RMF_QUOTA_GetQuotaStatus(quotaName, RMF_QUOTA_LISTENER_PARAMS_HANDLE_ILLEGAL,
							&maxSizeInKiB, &usedSizeInKiB, &usedPercents, NULL);
					if ( !SYSTEM_STATUS_IS_OK(sysStat) && (sysStat != RMF_QUOTA_STATUS_ILLEGAL_RUN_LEVEL) && (sysStat != RMF_QUOTA_STATUS_UNKNOWN_QUOTA) )
					{
						E_WARN_STAT_RET_PARAM(sysStat,"RMF_QUOTA_GetQuotaStatus");
					}
				}

				if (SYSTEM_STATUS_IS_OK(sysStat) )
				{
					if ( (param == PAN_PARAM_U_HDD_i_NETWORK_QUOTA_SIZE) || (param == PAN_PARAM_U_HDD_i_USER_QUOTA_SIZE))
					{
						/* Size given in KiB, we convert them to MB. */
						paramVal.uint32 = KiB_to_MB(maxSizeInKiB);
						PANOS_LOG_INFO(" size = %d",  paramVal.uint32);
					}
					else /* compute the available size maxSize - usedSize*/
					{
						/* Size given in KiB, we convert them to MB. */
						availableSizeInKiB = xint64_t_sub(&maxSizeInKiB,&usedSizeInKiB);
						paramVal.uint32= KiB_to_MB(availableSizeInKiB);
						PANOS_LOG_INFO("Available size = %d",  paramVal.uint32);
					}
				}
				if ((sysStat == RMF_QUOTA_STATUS_ILLEGAL_RUN_LEVEL) || (sysStat == RMF_QUOTA_STATUS_UNKNOWN_QUOTA ) ) /* in case of error ILLEGAL_RUN_LEVEL or UNKNOWN_QUOTA, don't return an error to PANORAMA_AGENT */
				{
					paramVal.uint32 = 0U;
					PANOS_LOG_ERROR("RMF_QUOTA_GetQuotaStatus() failed: status = 0x%x The information is not available", sysStat);
					sysStat = PANORAMA_AGENT_STATUS_OK;
				}
				panParamGetParamSyncResponse(&sysStat,reqH,&paramVal,NULL);
				break;
			}
		case PAN_PARAM_I_HDD_i_TEMPERATURE :
			/*  case PAN_PARAM_U_HDD_MAX_TEMPERATURE :*/
			{
				/* get the temperature from SPM components */
				if (iVec[0]!= 1)
				{
					sysStat = PANORAMA_AGENT_STATUS_INVALID_PARAMETERS;
					PANOS_LOG_ERROR("iVec[0]=%d is not a valid HDD index", iVec[0]);
				}
				if (SYSTEM_STATUS_IS_OK(sysStat) )
				{
					sysStat = SPM_API_Disk_GetProperty(panParam2DiskPropId(param),(uint32_t *) &(paramVal.int32));
					E_WARN_STAT_RET_PARAM(sysStat,"SPM_API_Disk_GetProperty");
				}
				panParamGetParamSyncResponse(&sysStat,reqH,&paramVal,NULL);
				break;
			}
		case PAN_PARAM_S_PVR_STATUS:
			{
				SPM_API_SYSTEM_PVR_STATE pvrState = SPM_API_SYSTEM_PVR_STATE_UNDEF;

				sysStat = SPM_API_System_GetPvrState(&pvrState);
				E_WARN_STAT_RET_PARAM(sysStat,"SPM_API_SysInfo_CreateVersionInformationString");

				if (SYSTEM_STATUS_IS_OK(sysStat) )
				{
					sysStat = panParamGetString(param, &paramVal, &pvrState, PANORAMA_MWF_LENGTH_STRING, &strForVal);
				}
				panParamGetParamSyncResponse(&sysStat,reqH,&paramVal,strForVal);
				break;
			}
        case PAN_PARAM_U_PVR_NUM_USER_RECORDING:
            {
                sysStat = PCAT_VIEW_GetNumItems(PAN_RECORDED_VIEW,&(paramVal.uint32));
                panParamGetParamSyncResponse(&sysStat,reqH,&paramVal,NULL);
                break;
            }
		case PAN_PARAM_S_STB_BOOT_LOADER_VERSION:
                case PAN_PARAM_S_INFO_MANUFACTURER_OUI:
			{
				SYSTEMSTRING_Handle strHandle = SYSTEMSTRING_NULL_HANDLE;
				const char * propName = NULL;
				char * cachedValue = NULL;
				if ( PAN_PARAM_S_STB_BOOT_LOADER_VERSION == param)
				{
					static char cachedBootLoaderVersion[PAN_PARAM_MAX_STRLEN] = "";
					propName = "BSL_SW_VER";
					cachedValue=cachedBootLoaderVersion;
				}
				else /*if ( PAN_PARAM_S_INFO_MANUFACTURER_OUI == param)*/
				{
					static char cachedManufacturerOuiVersion[PAN_PARAM_MAX_STRLEN] = "";
					propName = "SSU_OUI_ID";
					cachedValue=cachedManufacturerOuiVersion;
                                }
				paramVal.string.buf = cachedValue;
				if (cachedValue[0] == 0)
				{
					sysStat = SYSINIT_API_GetVersionInformationString(propName, &strHandle);
					E_WARN_STAT_RET_PARAM(sysStat,"SYSINIT_API_GetVersionInformationString");

					if (SYSTEM_STATUS_IS_OK(sysStat))
					{
						sysStat = panParamGetStringFromSystemString( strHandle, &strForVal);
						FREE_SYSTEMSTRING(&strHandle);
					}
					if (SYSTEM_STATUS_IS_OK(sysStat) )
					{
						strncpy_s(cachedValue, strForVal, PAN_PARAM_MAX_STRLEN);
					}
				}
				panParamGetParamSyncResponse(&sysStat,reqH,&paramVal,strForVal);
				break;
			}
		case PAN_PARAM_S_STB_ID:
		case PAN_PARAM_S_STB_SW_IMAGE_ID:
		case PAN_PARAM_S_STB_MODEL_NAME:
		case PAN_PARAM_S_STB_MANUFACTURER:
		case PAN_PARAM_S_STB_USAGE_ID:
		case PAN_PARAM_S_STB_OPERATOR_SN:
		case PAN_PARAM_S_STB_COUNTRY:
			{
				SYSTEMSTRING_Handle strHandle = SYSTEMSTRING_NULL_HANDLE;

				/* panParam2SysInfoPropId convert the param to property name using by SPM*/
				sysStat = SPM_API_SysInfo_CreateVersionInformationString(panParam2SysInfoPropId(param), &strHandle);
				E_WARN_STAT_RET_PARAM(sysStat,"SPM_API_SysInfo_CreateVersionInformationString");

				if (SYSTEM_STATUS_IS_OK(sysStat) )
				{
                                    /* CONVERT the systemString to char */
				    sysStat = panParamGetStringFromSystemString( strHandle, &strForVal);
				}
				if (SYSTEM_STATUS_IS_OK(sysStat))
                                {
                                    sysStat = FREE_SYSTEMSTRING(&strHandle);
				}
				if (SYSTEM_STATUS_IS_OK(sysStat) )
				{
					paramVal.string.buf = strForVal;
					PANOS_LOG_INFO("str = <%s>", paramVal.string.buf);
				}
				panParamGetParamSyncResponse(&sysStat,reqH,&paramVal,strForVal);
				break;
			}
		case PAN_PARAM_S_STB_SW_VERSION:
		case PAN_PARAM_S_STB_HW_VERSION :
		case PAN_PARAM_S_STB_FOS_PROFILE :
			{
				SYSTEMSTRING_Handle             strHandle = SYSTEMSTRING_NULL_HANDLE;
				char*                           str1 = NULL;
				char*                           str2 = NULL;
				uint32_t                        conLen = 0U;

				/* - Get 1st string */
				sysStat = SPM_API_SysInfo_CreateVersionInformationString(panParam2SysInfoPropId(param), &strHandle);
				E_WARN_STAT_RET_PARAM(sysStat,"SPM_API_SysInfo_CreateVersionInformationString");
				if (SYSTEM_STATUS_IS_OK(sysStat) )
				{
					sysStat = panParamGetStringFromSystemString(strHandle, &str1);
				}
				if (SYSTEM_STATUS_IS_OK(sysStat))
                {
                    sysStat = FREE_SYSTEMSTRING(&strHandle);
                }

				/* - Get 2nd string */
				if (SYSTEM_STATUS_IS_OK(sysStat) )
				{
					sysStat = SPM_API_SysInfo_CreateVersionInformationString(panParam2SysInfoSecondPropId(param), &strHandle);
					E_WARN_STAT_RET_PARAM(sysStat,"SPM_API_SysInfo_CreateVersionInformationString");
				}
				if (SYSTEM_STATUS_IS_OK(sysStat) )
				{
					sysStat = panParamGetStringFromSystemString(strHandle, &str2);
				}
                if (SYSTEM_STATUS_IS_OK(sysStat))
                {
                    sysStat = FREE_SYSTEMSTRING(&strHandle);
                }
				/* - Concatenating 1st & 2nd strings */
				if (SYSTEM_STATUS_IS_OK(sysStat) )
				{
					conLen = (uint32_t) (strlen(str1) + strlen(str2)) + 2U;
					strForVal = (char*) PANOS_Alloc(conLen);
				}
				if (SYSTEM_STATUS_IS_OK(sysStat) && (strForVal == NULL))
				{
					PANOS_LOG_ERROR("Failed allocating string");
					sysStat=PANORAMA_AGENT_STATUS_FAILURE;
				}
				if (SYSTEM_STATUS_IS_OK(sysStat) )
				{
					snprintf(strForVal, conLen, "%s:%s", str1, str2);
				}
				panParamFreeString(str1);
				panParamFreeString(str2);

				/* - Report result */
				if (SYSTEM_STATUS_IS_OK(sysStat) )
				{
					paramVal.string.buf = strForVal;
					PANOS_LOG_INFO("str = <%s>", paramVal.string.buf);
				}

				panParamGetParamSyncResponse(&sysStat,reqH,&paramVal,strForVal);
				break;
			}
		case PAN_PARAM_S_STB_LAST_DOWNLOAD_STATUS:
		case PAN_PARAM_D_STB_LAST_DOWNLOAD_TIME:
			{
				SYSTEMTIME_TIMEDATE time_suc = SYSTEMTIME_TIMEDATE_INVALID;
				SYSTEMTIME_TIMEDATE time_fail = SYSTEMTIME_TIMEDATE_INVALID;
				SYSTEMTIME_TIMEDATE time_none = (SYSTEMTIME_TIMEDATE) default_time_t;

				if (SYSTEM_STATUS_IS_OK(sysStat) )
				{
                                    if (pan_spm_ssu_handle != PAN_SPM_SSU_INVALID_HANDLE)
                                    {
					sysStat = SPM_API_SSU_Info_GetSystemTimeProp(pan_spm_ssu_handle,SPM_API_SSU_INFO_PROPID_LAST_UPDATE_TIME, &time_suc);
                                        E_WARN_STAT_RET_PARAM(sysStat,"SPM_API_SSU_Info_GetSystemTimeProp");
                                    }

				}
				if (SYSTEM_STATUS_IS_OK(sysStat) )
				{
                                    if (pan_spm_ssu_handle != PAN_SPM_SSU_INVALID_HANDLE)
                                    {
					sysStat = SPM_API_SSU_Info_GetSystemTimeProp(pan_spm_ssu_handle,SPM_API_SSU_INFO_PROPID_LAST_FAILURE_TIME, &time_fail);
                                        E_WARN_STAT_RET_PARAM(sysStat,"SPM_API_SSU_Info_GetSystemTimeProp");
                                    }

				}
				if (SYSTEM_STATUS_IS_OK(sysStat) )
				{
					PANOS_LOG_INFO("SPM_API_SSU_Info_GetSystemTimeProp(): lastSuc = %d,lastFail = %d", (int)time_suc, (int)time_fail);
					time_suc = (time_suc==SYSTEMTIME_TIMEDATE_INVALID)?time_none:time_suc;
					time_fail = (time_fail==SYSTEMTIME_TIMEDATE_INVALID)?time_none:time_fail;
                                if (time_none>=time_suc && time_none>=time_fail)
				{
                                    if (PAN_PARAM_S_STB_LAST_DOWNLOAD_STATUS==param)
                                    {
                                        paramVal.string.buf = STRING_SSU_NONE;
                                    }
                                    else
                                    {
                                        paramVal.dateTime = (time_t)time_none;
                                    }
				}
				else if (time_suc>=time_none && time_suc>=time_fail)
				{
                                    if (PAN_PARAM_S_STB_LAST_DOWNLOAD_STATUS==param)
                                    {
                                        paramVal.string.buf = STRING_SSU_SUCCESS;
                                    }
                                    else
                                    {
                                        paramVal.dateTime = (time_t)time_suc;
                                    }
				}
				else /* time_fail is the largest */
				{
                                    if (PAN_PARAM_S_STB_LAST_DOWNLOAD_STATUS==param)
                                    {
                                        paramVal.string.buf = STRING_SSU_FAIL;
                                    }
                                    else
                                    {
                                        paramVal.dateTime = (time_t)time_fail;
                                    }
				}
			       }
				panParamGetParamSyncResponse(&sysStat,reqH,&paramVal,NULL);
				break;
			}
		case PAN_PARAM_S_SUBTITLE_LANGUAGE :
        case PAN_PARAM_S_AV_AUDIO_LANGUAGE:
        case PAN_PARAM_S_EPG_LANGUAGE:
			{
				SYSTEMLANG_ISO639       iso639Handle = SYSTEMLANG_NONE;
				SYSTEMLANG_ISO639_CODE  iso639 = {.code={0U,0U,0U}};
                PREFS_API_Lang_PropId   propId;
				char iso_language [SYSTEMLANG_BYTES_IN_ISO639_CODE+1U];
				PAN_PARAM_VAL pVal;

                if (PAN_PARAM_S_SUBTITLE_LANGUAGE==param)
                {
                    propId=PREFS_API_LANG_PROPID_ISO639_SUBTITLE;
                }
                else if (PAN_PARAM_S_AV_AUDIO_LANGUAGE==param)
                {
                    propId=PREFS_API_LANG_PROPID_ISO639_AUDIO;
                }
                else /*if (PAN_PARAM_S_EPG_LANGUAGE==param)*/
                {
                    propId=PREFS_API_LANG_PROPID_ISO639_UI;
                }

				if (SYSTEM_STATUS_IS_OK(sysStat) )
				{
					sysStat = PREFS_API_Lang_GetPropISO639(s_langHandle, propId, &iso639Handle);
					E_WARN_STAT_RET_PARAM(sysStat,"PREFS_API_Lang_GetPropISO639");
				}
				if (SYSTEM_STATUS_IS_OK(sysStat) )
				{
					/* convert SYSTEMLANG_ISO639 to SYSTEMLANG_ISO639_CODE */
					sysStat = SYSTEMLANG_GetIso639Code(iso639Handle, &iso639);
					E_WARN_STAT_RET_PARAM(sysStat,"SYSTEMLANG_GetIso639Code");
				}
				if ( SYSTEM_STATUS_IS_OK(sysStat) )
				{
					iso_language[0]=(char)iso639.code[0];
					iso_language[1]=(char)iso639.code[1];
					iso_language[2]=(char)iso639.code[2];
					iso_language[3]='\0';
					pVal.string.buf = iso_language;
					PANOS_LOG_INFO("Audio lang = %s", pVal.string.buf);
				}
				panParamGetParamSyncResponse(&sysStat,reqH,&pVal,NULL);
				break;
			}
        case PAN_PARAM_S_EPG_TV_GUIDE_BACKGROUND:
            {
                SYSTEMSTRING_Handle strHandle;
                char * str=NULL;
                sysStat = PREFS_API_UI_GetPropSystemString(s_uiHandle,
                            PREFS_API_UI_PROPID_SYSTEMSTRING_APPEARANCE, &strHandle);
                 
                if (SYSTEM_STATUS_IS_OK(sysStat))
                {
                    sysStat=panParamGetStringFromSystemString(strHandle,&str);
					sysStat|=FREE_SYSTEMSTRING(&strHandle);
                }
        	if (SYSTEM_STATUS_IS_OK(sysStat) )
			{
                    unsigned int i;
                    sysStat=PANORAMA_AGENT_STATUS_FAILURE;
                        for (i=0U; i<sizeof(tvGuideStrings)/sizeof(tvGuideStrings[0]); i++)
                        {
                            if (!strcmp(tvGuideStrings[i].prefsValue, str))
                            {
                                paramVal.string.buf=tvGuideStrings[i].acsValue;
                                sysStat=PANORAMA_AGENT_STATUS_OK;
                            }
                        }
		}
		panParamFreeString(str);
		panParamGetParamSyncResponse(&sysStat,reqH,&paramVal,NULL);
		break;
            }

		case PAN_PARAM_E_EPG_ASSETS_VIEW_LIBRARY:
		case PAN_PARAM_E_EPG_ASSETS_VIEW_STORE:
            {
                SYSTEMSTRING_Handle strHandle;
                char * str=NULL;
				uint32_t propId = 0U,numParamPrefValues= 0U;
				const PAN_PrefsValue *paramPrefValues = NULL;
				const char* temp=NULL;
				param2PAN_PrefsValue(param, &paramPrefValues, &numParamPrefValues ,&propId, &temp);
                sysStat = PREFS_API_UI_GetPropSystemString(s_uiHandle, propId, &strHandle);
				E_WARN_STAT_RET_PARAM(sysStat,"PREFS_API_UI_GetPropSystemString");
                if (SYSTEM_STATUS_IS_OK(sysStat))
                {
                    sysStat=panParamGetStringFromSystemString(strHandle,&str);
					sysStat|=FREE_SYSTEMSTRING(&strHandle);
                }
        		if (SYSTEM_STATUS_IS_OK(sysStat) )
				{
                    unsigned int i;
                    sysStat=PANORAMA_AGENT_STATUS_FAILURE;
                    for (i=0U; i<numParamPrefValues; i++)
                    {
                        if (!strcmp(paramPrefValues[i].valueName, str))
                        {
                            paramVal.panEnum=paramPrefValues[i].value;
                            sysStat=PANORAMA_AGENT_STATUS_OK;
                        }
                    }
				}
				panParamFreeString(str);
				panParamGetParamSyncResponse(&sysStat,reqH,&paramVal,NULL);
				break;
            }


	case PAN_PARAM_B_SUBTITLES_ACTIVE :
        case PAN_PARAM_U_EPG_CHANNELBAR_TIMEOUT:
        case PAN_PARAM_B_AV_AUDIO_DESCTIPTION:
        case PAN_PARAM_S_SUBTITLES_TYPE:
        case PAN_PARAM_B_USER_REMINDER:
        case PAN_PARAM_U_EPG_TRANSPARENCY:
        case PAN_PARAM_B_USER_CALLER_ID_NOTIFICATION_FLAG:
        case PAN_PARAM_S_USER_CHANNEL_LINEUP_FILTER:     
            {
                uint32_t                uiVal;
                PREFS_API_UI_PropId     propId;
                if (PAN_PARAM_B_SUBTITLES_ACTIVE==param)
                {
                    propId=PREFS_API_UI_PROPID_UINT32_SUBTITLE;
                }
                else if (PAN_PARAM_B_AV_AUDIO_DESCTIPTION==param)
                {
                    propId=PREFS_API_UI_PROPID_UINT32_NARRATIVE;
                }
                else if (PAN_PARAM_S_SUBTITLES_TYPE==param)
                {
                    propId=PREFS_API_UI_PROPID_UINT32_SUBTITLE_TYPE;
                }
                else if (PAN_PARAM_B_USER_REMINDER==param)
                {
                    propId=PREFS_API_UI_PROPID_UINT32_REMINDER_NOTIFICATION_FLAG;
                }
                else if (PAN_PARAM_U_EPG_TRANSPARENCY==param)
                {
                    propId=PREFS_API_UI_PROPID_UINT32_TRANSPARENCY_LEVEL;
                }
                else if (PAN_PARAM_B_USER_CALLER_ID_NOTIFICATION_FLAG==param)
                {
                    propId=PREFS_API_UI_PROPID_UINT32_CALLER_ID_NOTIFICATION_FLAG;
                }
                else if (PAN_PARAM_S_USER_CHANNEL_LINEUP_FILTER==param)
                {
                    propId=PREFS_API_UI_PROPID_UINT32_CHANNEL_LINEUP_FILTER;
                } 
                else /* if (PAN_PARAM_U_EPG_CHANNELBAR_TIMEOUT==param) */
                {
                    propId=PREFS_API_UI_PROPID_UINT32_CHANNEL_BAR_TIMEOUT;
                }

                sysStat = PREFS_API_UI_GetPropUint32(s_uiHandle, propId, &uiVal);
					E_WARN_STAT_RET_PARAM(sysStat,"PREFS_API_UI_GetPropUint32");

				if (SYSTEM_STATUS_IS_OK(sysStat) )
				{
                    if (PAN_PARAM_B_SUBTITLES_ACTIVE==param)
				{
					PANOS_LOG_INFO("Subtitles mode = %d", uiVal);

					switch (uiVal)
					{
						case PREFS_API_UI_SUBTITLE_OFF :
							paramVal.boolean = false;
							PANOS_LOG_INFO("Subtitles enabled?- %d", paramVal.boolean);
							break;
						case PREFS_API_UI_SUBTITLE_ON :
							paramVal.boolean = true;
							PANOS_LOG_INFO("Subtitles enabled?- %d", paramVal.boolean);
							break;
						default :
							E_VALUE_UNKNOWN_U(sysStat, uiVal);
							break;
					}
				}
                    else if (PAN_PARAM_B_AV_AUDIO_DESCTIPTION==param)
                    {
                        switch (uiVal)
                        {
                            case PREFS_API_UI_NARRATIVE_OFF:
                                paramVal.boolean = false;
                                break;
                            case PREFS_API_UI_NARRATIVE_ON :
                                paramVal.boolean = true;
                                break;
                            default :
                                E_VALUE_UNKNOWN_U(sysStat, uiVal);
                                break;
                        }
                    }
                    else if (PAN_PARAM_S_SUBTITLES_TYPE==param)
                    {
                        switch (uiVal)
                        {
                            case PREFS_API_UI_SUBTITLE_TYPE_STANDARD:
                                paramVal.string.buf = SUBTITLES_TYPE_STANDARD;
                                break;
                            case PREFS_API_UI_SUBTITLE_TYPE_HARD_OF_HEARING:
                                paramVal.string.buf = SUBTITLES_TYPE_HOH;
                                break;
                            default :
                                E_VALUE_UNKNOWN_U(sysStat, uiVal);
                                break;
                        }
                    }
                    else if (PAN_PARAM_B_USER_REMINDER==param)
                    {
                        switch (uiVal)
                        {
                            case PREFS_API_UI_REMINDER_NOTIFICATION_FLAG_OFF:
                                paramVal.boolean = false;
                                break;
                            case PREFS_API_UI_REMINDER_NOTIFICATION_FLAG_ON:
                                paramVal.boolean = true;
                                break;
                            default :
                                E_VALUE_UNKNOWN_U(sysStat, uiVal);
                                break;
                        }
                    }
                    else if (PAN_PARAM_B_USER_CALLER_ID_NOTIFICATION_FLAG==param)
                    {
                        switch (uiVal)
                        {
                            case PREFS_API_UI_CALLER_ID_NOTIFICATION_FLAG_OFF:
                                paramVal.boolean = false;
                                break;
                            case PREFS_API_UI_CALLER_ID_NOTIFICATION_FLAG_ON:
                                paramVal.boolean = true;
                                break;
                            default :
                                E_VALUE_UNKNOWN_U(sysStat, uiVal);
                                break;
                        }
                    }
                    else if (PAN_PARAM_U_EPG_TRANSPARENCY==param)
                    {
                        paramVal.uint32=uiVal;
                    }
                    else if (PAN_PARAM_S_USER_CHANNEL_LINEUP_FILTER == param)
                    {
                        int valIndex;
                        int valSize = sizeof(USER_CHANNEL_LINEUP_FILTER_values)/sizeof(USER_CHANNEL_LINEUP_FILTER_values[0]);
                        sysStat = PANORAMA_AGENT_STATUS_FAILURE;
                        for (valIndex=0; valIndex<valSize; valIndex++)
                        {
                            if (USER_CHANNEL_LINEUP_FILTER_values[valIndex].value == uiVal)
                            {
                                paramVal.string.buf=USER_CHANNEL_LINEUP_FILTER_values[valIndex].valueName;
                                sysStat=PANORAMA_AGENT_STATUS_OK;
                                break;
                            }
                        }
                    }
                    else /* if (PAN_PARAM_U_EPG_CHANNELBAR_TIMEOUT==param) */
                    {
                        paramVal.uint32 = uiVal/1000U;
                    }
				}
				panParamGetParamSyncResponse(&sysStat,reqH,&paramVal,NULL);
				break;
			}
		case PAN_PARAM_U_PVR_SETTINGS_RECORD_SGT :
		case PAN_PARAM_U_PVR_SETTINGS_RECORD_EGT :
		case PAN_PARAM_B_PVR_SETTINGS_RECORD_AUTO_SGT :
		case PAN_PARAM_B_PVR_SETTINGS_RECORD_AUTO_EGT :
        case PAN_PARAM_S_PVR_SETTINGS_SERIES_BOOKING:
        case PAN_PARAM_U_PVR_SETTINGS_MAX_APRS:
        case PAN_PARAM_E_PVR_SETTINGS_DISK_MANAGEMENT:
        case PAN_PARAM_B_USER_MASTER_PERSONALIZATION:
        case PAN_PARAM_S_USER_SKIP_FORWARD_MODE:
        case PAN_PARAM_U_USER_SKIP_FORWARD_TIME:
        case PAN_PARAM_S_USER_SKIP_BACKWARD_MODE:
        case PAN_PARAM_U_USER_SKIP_BACKWARD_TIME:
        case PAN_PARAM_B_PVR_SETTINGS_SERIES_BOOKING_BOOK_FIRST_RUN:
        case PAN_PARAM_B_USER_EXTEND_LIVE_RECORDING_ACTIVE:
        case PAN_PARAM_U_USER_MAXIMUM_LATE_RECORDING_START:            
        case PAN_PARAM_U_USER_MAXIMUM_RECORDING_SEARCH:
        {
		PREFS_API_Record_PropId recPropId= PREFS_API_RECORD_PROPID_UNDEF;
		uint32_t tempVal = 0U;
                switch(param)
		{
                    case PAN_PARAM_U_PVR_SETTINGS_RECORD_SGT:
                         recPropId = PREFS_API_RECORD_PROPID_UINT32_START_GUARD_TIME;
			 break;
		    case PAN_PARAM_U_PVR_SETTINGS_RECORD_EGT:
                         recPropId = PREFS_API_RECORD_PROPID_UINT32_END_GUARD_TIME;
			 break;
                    case PAN_PARAM_B_PVR_SETTINGS_RECORD_AUTO_SGT:
			 recPropId = PREFS_API_RECORD_PROPID_UINT32_AUTO_START_GUARD_TIME;
			 break;
		    case PAN_PARAM_B_PVR_SETTINGS_RECORD_AUTO_EGT:
			 recPropId = PREFS_API_RECORD_PROPID_UINT32_AUTO_END_GUARD_TIME;
			 break;
                    case PAN_PARAM_S_PVR_SETTINGS_SERIES_BOOKING:
                        recPropId = PREFS_API_RECORD_PROPID_UINT32_SINGLE_CHANNEL_SERIES_BOOKING_FLAG;
                        break;
                    case PAN_PARAM_B_PVR_SETTINGS_SERIES_BOOKING_BOOK_FIRST_RUN:
                        recPropId = PREFS_API_RECORD_PROPID_UINT32_NEW_EPISODE_SERIES_BOOKING_FLAG;
                        break;
                    case PAN_PARAM_U_PVR_SETTINGS_MAX_APRS:
                        recPropId = PREFS_API_RECORD_PROPID_UINT32_NUMBER_OF_DAILY_ARR;
                        break;
                    case PAN_PARAM_E_PVR_SETTINGS_DISK_MANAGEMENT:
                        recPropId = PREFS_API_RECORD_PROPID_UINT32_DELETION_MODES;
                        break;
                    case PAN_PARAM_B_USER_MASTER_PERSONALIZATION:
                        recPropId = PREFS_API_RECORD_PROPID_UINT32_MASTER_PERSONALIZATION_FLAG;
                        break;
                    case PAN_PARAM_S_USER_SKIP_FORWARD_MODE:
                        recPropId = PREFS_API_RECORD_PROPID_UINT32_SKIP_FORWARD_MODE;
                        break;
                    case PAN_PARAM_U_USER_SKIP_FORWARD_TIME:
                        recPropId = PREFS_API_RECORD_PROPID_UINT32_SKIP_FORWARD_TIME;
                        break;
                    case PAN_PARAM_S_USER_SKIP_BACKWARD_MODE:
                        recPropId = PREFS_API_RECORD_PROPID_UINT32_SKIP_BACKWARD_MODE;
                        break;
                    case PAN_PARAM_U_USER_SKIP_BACKWARD_TIME:
                        recPropId = PREFS_API_RECORD_PROPID_UINT32_SKIP_BACKWARD_TIME;
                        break;
                    case PAN_PARAM_B_USER_EXTEND_LIVE_RECORDING_ACTIVE:
                        recPropId = PREFS_API_RECORD_PROPID_UINT32_EXTEND_LIVE_RECORDING_FLAG;
                        break;
                    case PAN_PARAM_U_USER_MAXIMUM_LATE_RECORDING_START:
                        recPropId = PREFS_API_RECORD_PROPID_UINT32_MAX_LATE_RECORDING_START;
                        break;
                    case PAN_PARAM_U_USER_MAXIMUM_RECORDING_SEARCH:
                        recPropId = PREFS_API_RECORD_PROPID_UINT32_MAX_DAILY_RECORDINGS_PER_SAVED_SEARCH;
                        break;
         		default: break;
		}
				if (SYSTEM_STATUS_IS_OK(sysStat) )
				{
					sysStat = PREFS_API_Record_GetPropUint32(s_recHandle, recPropId, &tempVal);
					E_WARN_STAT_RET_PARAM(sysStat,"PREFS_API_Record_GetPropUint32");
				}
				if (SYSTEM_STATUS_IS_OK(sysStat) )
				{
					if ((PAN_PARAM_U_PVR_SETTINGS_RECORD_SGT == param) || (PAN_PARAM_U_PVR_SETTINGS_RECORD_EGT == param))
					{
						paramVal.uint32 = tempVal;
					}
                    else if (PAN_PARAM_S_PVR_SETTINGS_SERIES_BOOKING == param)
                    {
                        switch (tempVal)
                        {
                            case PREFS_API_RECORD_SINGLE_CHANNEL_SERIES_BOOKING_FLAG_ON:
                                paramVal.string.buf=STRING_SERIES_SINGLE_CHANNEL;
                                break;
                            case PREFS_API_RECORD_SINGLE_CHANNEL_SERIES_BOOKING_FLAG_OFF:
                                paramVal.string.buf=STRING_SERIES_ACROSS_CHANNEL;
                                break;
							default:
								E_VALUE_UNKNOWN_U(sysStat, tempVal);
                                break;
                        }
                    }
                    else if (PAN_PARAM_B_PVR_SETTINGS_SERIES_BOOKING_BOOK_FIRST_RUN == param)
                    {
                        switch (tempVal)
                        {
                            case PREFS_API_RECORD_NEW_EPISODE_SERIES_BOOKING_FLAG_NEW:
                                paramVal.boolean=true;
                                break;
                            case PREFS_API_RECORD_NEW_EPISODE_SERIES_BOOKING_FLAG_ALL:
                                paramVal.boolean=false;
                                break;
                            default:    
                                E_VALUE_UNKNOWN_U(sysStat, tempVal);
                                break;
                        }
                    }
                    else if (PAN_PARAM_B_USER_EXTEND_LIVE_RECORDING_ACTIVE == param)
                    {
                        switch (tempVal)
                        {
                            case PREFS_API_RECORD_EXTEND_LIVE_RECORDING_FLAG_ENABLED:
                                paramVal.boolean=true;
                                break;
                            case PREFS_API_RECORD_EXTEND_LIVE_RECORDING_FLAG_DISABLED:
                                paramVal.boolean=false;
                                break;
                            default:    
                                E_VALUE_UNKNOWN_U(sysStat, tempVal);
                                break;
                        }
                    }                    
                    else if (PAN_PARAM_U_USER_MAXIMUM_LATE_RECORDING_START == param)
                    {
                        paramVal.uint32 = tempVal;
                    }            
                    else if (PAN_PARAM_U_USER_MAXIMUM_RECORDING_SEARCH == param)
                    {
                        paramVal.uint32 = tempVal; 
                    }
                    else if (PAN_PARAM_U_PVR_SETTINGS_MAX_APRS == param)
                    {
                        paramVal.uint32=tempVal;
                    }
                    else if (PAN_PARAM_E_PVR_SETTINGS_DISK_MANAGEMENT == param)
                    {
                        switch (tempVal)
                        {
                            case PREFS_API_RECORD_DELETION_MODES_AUTOMATIC:
                                paramVal.panEnum=PAN_ENUM_PVRSettings_DiskManagement_AUTOMATIC;
                                break;
                            case PREFS_API_RECORD_DELETION_MODES_WARNING:
                                paramVal.panEnum=PAN_ENUM_PVRSettings_DiskManagement_WARNING;
                                break;
                            case PREFS_API_RECORD_DELETION_MODES_MANUAL:
                                paramVal.panEnum=PAN_ENUM_PVRSettings_DiskManagement_MANUAL;
                                break;
							default:
								E_EVALUE_UNKNOWN_U(sysStat, tempVal, paramVal);
                                break;
                        }
                    }
                    else if (PAN_PARAM_B_USER_MASTER_PERSONALIZATION == param)
                    {
                        switch (tempVal)
                        {
                            case PREFS_API_RECORD_MASTER_PERSONALIZATION_FLAG_ENABLED:
								paramVal.boolean = true;
								break;
							case PREFS_API_RECORD_MASTER_PERSONALIZATION_FLAG_DISABLED:
								paramVal.boolean = false;
								break;
							default:
								E_VALUE_UNKNOWN_U(sysStat, tempVal);
								break;
						}
                    }
                    else if (PAN_PARAM_S_USER_SKIP_FORWARD_MODE == param)
                    {
                        if (PREFS_API_RECORD_SKIP_MODE_BY_MARKER==tempVal)
                        {
                            paramVal.string.buf=STRING_SKIP_FORWARD_MARKER;
                        }
                        else if (PREFS_API_RECORD_SKIP_MODE_BY_TIME==tempVal)
                        {
                            paramVal.string.buf=STRING_SKIP_FORWARD_TIME;
                        }
                        else
                        {
                            E_VALUE_UNKNOWN_U(sysStat, tempVal);
                        }
                    }
                    else if (PAN_PARAM_U_USER_SKIP_FORWARD_TIME == param)
                    {
                        paramVal.uint32=tempVal;
                    }                   
                    else if (PAN_PARAM_S_USER_SKIP_BACKWARD_MODE == param)
                    {
                        if (PREFS_API_RECORD_SKIP_MODE_BY_MARKER==tempVal)
                        {
                            paramVal.string.buf=STRING_SKIP_BACKWARD_MARKER;
                        }
                        else if (PREFS_API_RECORD_SKIP_MODE_BY_TIME==tempVal)
                        {
                            paramVal.string.buf=STRING_SKIP_BACKWARD_TIME;
                        }
                        else
                        {
                            E_VALUE_UNKNOWN_U(sysStat, tempVal);
                        }
                    }
                    else if (PAN_PARAM_U_USER_SKIP_BACKWARD_TIME == param)
                    {
                        paramVal.uint32=tempVal;
                    }              
                    else if (PAN_PARAM_B_PVR_SETTINGS_RECORD_AUTO_SGT == param)
                                        {
						switch (tempVal)
						{
							case PREFS_API_RECORD_AUTO_START_GUARD_TIME_OFF:
								paramVal.boolean = false;
								break;
							case PREFS_API_RECORD_AUTO_START_GUARD_TIME_ON:
								paramVal.boolean = true;
								break;
							default:
								E_VALUE_UNKNOWN_U(sysStat, tempVal);
                                                                break;
						}
					}
					else /*if (PAN_PARAM_B_PVR_SETTINGS_RECORD_AUTO_EGT == param)*/
					{
						switch (tempVal)
						{
							case PREFS_API_RECORD_AUTO_END_GUARD_TIME_OFF:
								paramVal.boolean = false;
								break;
							case PREFS_API_RECORD_AUTO_END_GUARD_TIME_ON:
								paramVal.boolean = true;
								break;
							default:
								E_VALUE_UNKNOWN_U(sysStat, tempVal);
                                                                break;
						}
					}
				}
				panParamGetParamSyncResponse(&sysStat,reqH,&paramVal,NULL);
				break;
			}
		case PAN_PARAM_U_USER_PARENTAL_PIN:
		case PAN_PARAM_U_USER_PURCHASE_PIN:
			{
				paramVal.uint32 = 0U;
				panParamGetParamSyncResponse(&sysStat,reqH,&paramVal,NULL);
                break;
			}
        case PAN_PARAM_B_USER_STARTUP_PROTECT:
        case PAN_PARAM_B_USER_USE_MPIN_FOR_SUBSCRIPTION_PURCHASE:
        case PAN_PARAM_U_USER_PARENTAL_CONTROL_LEVEL:
        case PAN_PARAM_B_USER_HIDE_ADULT_TITLES:
        case PAN_PARAM_B_USER_PROTECT_VOD_PURCHASE_WITH_PIN:
            {
                PREFS_API_CA_PropId propId;
                uint32_t tempVal;
                if (PAN_PARAM_B_USER_STARTUP_PROTECT==param)
                {
                    propId=PREFS_API_CA_PROPID_UINT32_STARTUP_PIN;
                }
                else if (PAN_PARAM_U_USER_PARENTAL_CONTROL_LEVEL==param)
                {
                    propId=PREFS_API_CA_PROPID_UINT32_USER_RATING;
                }
                else if (PAN_PARAM_B_USER_HIDE_ADULT_TITLES == param)
                {
                    propId = PREFS_API_CA_PROPID_UINT32_HIDE_ADULT_TEXT;
                }
                else if (PAN_PARAM_B_USER_PROTECT_VOD_PURCHASE_WITH_PIN == param)
                {
                    propId = PREFS_API_CA_PROPID_UINT32_ON_DEMAND_BUYING_PIN;
                }
                else /* if (PAN_PARAM_B_USER_USE_MPIN_FOR_SUBSCRIPTION_PURCHASE==param) */
                {
                    propId=PREFS_API_CA_PROPID_UINT32_SUBSCRIPTION_BUYING_PIN;
                }
                if (SYSTEM_STATUS_IS_OK(sysStat) )
		{
			sysStat = PREFS_API_CA_GetPropUint32(s_caHandle, propId, &tempVal);
			E_WARN_STAT_RET_PARAM(sysStat,"PREFS_API_CA_GetPropUint32");
		}
                if (SYSTEM_STATUS_IS_OK(sysStat))
                {
                    if (PAN_PARAM_B_USER_STARTUP_PROTECT==param ||
                        PAN_PARAM_B_USER_USE_MPIN_FOR_SUBSCRIPTION_PURCHASE==param)
                    {
						switch (tempVal)
						{
							case PREFS_API_CA_PIN_DISABLED:
								paramVal.boolean = false;
								break;
							case PREFS_API_CA_PIN_ENABLED:
								paramVal.boolean = true;
								break;
							default:
								E_VALUE_UNKNOWN_U(sysStat, tempVal);
								break;
						}
                    }
                    else if (PAN_PARAM_B_USER_HIDE_ADULT_TITLES == param)
                    {
			switch (tempVal)
			{
                            case PREFS_API_CA_HIDE_ADULT_TEXT_ENABLED:
				paramVal.boolean = true;
				break;
			    case PREFS_API_CA_HIDE_ADULT_TEXT_DISABLED:
				paramVal.boolean = false;
				break;
			    default:
				E_VALUE_UNKNOWN_U(sysStat, tempVal);
				break;
                        }

                    } 
                    else if (PAN_PARAM_B_USER_PROTECT_VOD_PURCHASE_WITH_PIN == param)
                    {
                        switch (tempVal)
			{
                            case PREFS_API_CA_ON_DEMAND_BUYING_PIN_ENABLED:
				paramVal.boolean = true;
				break;
			    case PREFS_API_CA_ON_DEMAND_BUYING_PIN_DISABLED:
				paramVal.boolean = false;
				break;
			    default:
				E_VALUE_UNKNOWN_U(sysStat, tempVal);
				break;
                        }
                    } 
                    else /* if (PREFS_API_CA_PROPID_UINT32_USER_RATING==param) */
                    {
						paramVal.uint32 = tempVal;
                    }
                }
				panParamGetParamSyncResponse(&sysStat,reqH,&paramVal,NULL);
                break;
            }
        case PAN_PARAM_S_USER_PROFILE_NAME:
        case PAN_PARAM_S_FRIENDLY_NAME:    
            {
                SYSTEMSTRING_Handle name;
                char * str;
                if (PAN_PARAM_S_USER_PROFILE_NAME == param)
                {
                    sysStat = PREFS_API_Account_GetPropSystemString(s_accountHandle,
                                   PREFS_API_ACCOUNT_PROPID_SYSTEMSTRING_NAME, &name);
                }
                else /*PAN_PARAM_S_FRIENDLY_NAME*/
                {
                    sysStat = PREFS_API_TERMINAL_GetPropSystemString(s_l_terminal_handle,
                                 PREFS_API_TERMINAL_PROPID_SYSTEMSTRING_FRIENDLY_NAME, &name);
                }
                if (SYSTEM_STATUS_IS_OK(sysStat))
                {
                    sysStat=panParamGetStringFromSystemString(name,&str);
                    paramVal.string.buf=str;
                }
        	if (SYSTEM_STATUS_IS_OK(sysStat))
                {
                    sysStat = FREE_SYSTEMSTRING(&name);
                }
				panParamGetParamSyncResponse(&sysStat,reqH,&paramVal,str);
                break;
            }
        case PAN_PARAM_B_USER_APP_MESSAGES:
            {
                PREFS_API_ACCOUNT_PropId propId;
                uint32_t tempVal;
				propId=PREFS_API_ACCOUNT_PROPID_UINT32_WIDGET_NOTIFICATION_FLAG;
                sysStat = PREFS_API_Account_GetPropUint32(s_accountHandle, propId, &tempVal);
                if (SYSTEM_STATUS_IS_OK(sysStat))
                {
						switch (tempVal)
						{
							case PREFS_API_ACCOUNT_WIDGET_NOTIFICATION_FLAG_OFF:
								paramVal.boolean = false;
								break;
							case PREFS_API_ACCOUNT_WIDGET_NOTIFICATION_FLAG_ON:
								paramVal.boolean = true;
								break;
							default:
								E_VALUE_UNKNOWN_U(sysStat, tempVal);
								break;
                        }
                    }
				panParamGetParamSyncResponse(&sysStat,reqH,&paramVal,NULL);
                break;
            }
        case PAN_PARAM_S_AV_ANALOG_AUDIO_OUTPUT:
        case PAN_PARAM_S_AV_MAIN_VIDEO_OUTPUT:
        case PAN_PARAM_S_AV_HDMI_AUDIO_OUTPUT:
        case PAN_PARAM_S_AV_HDMI_AUDIO_DOLBY:
        case PAN_PARAM_S_AV_DIGITAL_AUDIO_DOLBY:
        case PAN_PARAM_S_AV_HDMI_RESOLUTION:
        case PAN_PARAM_S_AV_SCART_AV_CONTROL:
        case PAN_PARAM_S_AV_SPDIF_OUTPUT:
        case PAN_PARAM_S_AV_SPDIF_DOLBY:
        case PAN_PARAM_S_AV_3D_MODE:
        case PAN_PARAM_S_USER_AUDO_STBY_MODE:
        case PAN_PARAM_U_USER_INACTIVE_BEFORE_STBY:
        case PAN_PARAM_U_AV_SPDIF_DELAY:
        case PAN_PARAM_U_AV_HDMI_DELAY:
        case PAN_PARAM_U_USER_VFD_LIMINOSITY:
        case PAN_PARAM_S_AV_COMPONENT_RESOLUTION:
        case PAN_PARAM_S_AV_PICTURE_TRANSFORM_TO_4_3:
        case PAN_PARAM_S_AV_PICTURE_TRANSFORM_TO_16_9:
        case PAN_PARAM_S_AV_SD_ASPECT_RATIO:
        case PAN_PARAM_S_AV_HDMI_COLOR_MODE:

            {
                unsigned int paramIndex = 0U;
                unsigned int valueIndex;
                uint32_t prefRet = 0U;
                while ((prefParams[paramIndex].param!=param) && (paramIndex < sizeof(prefParams)/sizeof(prefParams[0])))
                {
                    paramIndex++;
                }
                sysStat = PREFS_API_TERMINAL_GetPropUint32(s_l_terminal_handle, prefParams[paramIndex].prop, &prefRet);
                PANOS_LOG_INFO("PREFS_API_TERMINAL_GetPropUint32 returned with %d", prefRet);
                if (SYSTEM_STATUS_IS_OK(sysStat))
                {
                    if (prefParams[paramIndex].dataType==PAN_DATATYPE_uint32)
                    {
                        paramVal.uint32=prefRet;
                        sysStat=PANORAMA_AGENT_STATUS_OK;
                    }
                    else
                    {
                        paramVal.string.buf="";
                        for (valueIndex=0U; valueIndex < prefParams[paramIndex].numValues; valueIndex++)
                        {
                            if (prefParams[paramIndex].values[valueIndex].value==prefRet)
                            {
                                paramVal.string.buf=prefParams[paramIndex].values[valueIndex].valueName;
                                sysStat=PANORAMA_AGENT_STATUS_OK;
                                break;
                            }
                        }
                    }
                }
				panParamGetParamSyncResponse(&sysStat,reqH,&paramVal,strForVal);
                break;
            }
	    case PAN_PARAM_S_USER_DEFAULT_STBY_MODE:
	    {
                    uint32_t prefRet = 0U;
		    sysStat = PREFS_API_TERMINAL_GetPropUint32(s_l_terminal_handle, PREFS_API_TERMINAL_PROPID_UINT32_DEFAULT_STANDBY, &prefRet);
		    unsigned int valueIndex;
		    if (SYSTEM_STATUS_IS_OK(sysStat))
                    {
			sysStat = PANORAMA_AGENT_STATUS_FAILURE;
                        for (valueIndex=0U; valueIndex < ARRAY_SIZE(USER_DEFAULT_STBY_MODE_values); valueIndex++)
                        {
                            if (USER_DEFAULT_STBY_MODE_values[valueIndex].value == prefRet)
                            {
                                paramVal.string.buf=USER_DEFAULT_STBY_MODE_values[valueIndex].valueName;
                                sysStat=PANORAMA_AGENT_STATUS_OK;
                                break;
                            }
                        }
										
		     }
		     panParamGetParamSyncResponse(&sysStat,reqH,&paramVal,NULL);
                     break;
		}
		case PAN_PARAM_S_USER_STBY_WINDOW:
			{
				int i=0;
				uint32_t prefRetArr[] = {0U,0U,0U,0U};
				uint32_t prefPropArr[] = {
					PREFS_API_TERMINAL_PROPID_UINT32_POWER_SAVE_START_PERIOD1_HOURS,
					PREFS_API_TERMINAL_PROPID_UINT32_POWER_SAVE_START_PERIOD1_MINUTES,
					PREFS_API_TERMINAL_PROPID_UINT32_POWER_SAVE_END_PERIOD1_HOURS,
					PREFS_API_TERMINAL_PROPID_UINT32_POWER_SAVE_END_PERIOD1_MINUTES};
				char stbyWin[12]; /* enought for "00:00-23:59\0"  */
				for (i=0; (i<4) && SYSTEM_STATUS_IS_OK(sysStat) ;++i)
				{
					sysStat = PREFS_API_TERMINAL_GetPropUint32(s_l_terminal_handle, prefPropArr[i], &prefRetArr[i]);
				}
				E_WARN_STAT_RET_PARAM(sysStat,"PREFS_API_TERMINAL_GetPropUint32");
				if (SYSTEM_STATUS_IS_OK(sysStat))
				{
					snprintf(stbyWin,12,"%02d:%02d-%02d:%02d", prefRetArr[0],prefRetArr[1],prefRetArr[2],prefRetArr[3]);
				}
				paramVal.string.buf=stbyWin;
				panParamGetParamSyncResponse(&sysStat,reqH,&paramVal,NULL);
                                break;
			}
		case PAN_PARAM_S_HDMI_TV_VENDOR_ID :
		case PAN_PARAM_S_HDMI_TV_MODEL:
			{
				PREFS_API_TERMINAL_EDID_INFO edid_info;

				if ( SYSTEM_STATUS_IS_OK(sysStat) )
				{
					sysStat=PREFS_API_TERMINAL_GetEdidInformation(s_l_terminal_handle,&edid_info);
					E_WARN_STAT_RET_PARAM(sysStat,"PREFS_API_TERMINAL_GetEdidInformation");
				}

				if ( SYSTEM_STATUS_IS_OK(sysStat) )
				{
					if (param == PAN_PARAM_S_HDMI_TV_VENDOR_ID)
					{
						sysStat = panParamGetString(param, &paramVal, &edid_info, PREFS_API_TERMINAL_MAX_EDID_MANUFACTURE_ID_LENGTH+1U, &strForVal);
					}
					else /*if (param == PAN_PARAM_S_HDMI_TV_MODEL)*/
					{
						sysStat = panParamGetString(param, &paramVal, &edid_info, PREFS_API_TERMINAL_MAX_EDID_MODEL_NAME_LENGTH+1U, &strForVal);
					}
				}
				panParamGetParamSyncResponse(&sysStat,reqH,&paramVal,strForVal);
				break;
			}
		case PAN_PARAM_E_HDMI_CURRENT_RESOLUTION:
			{
				PREFS_API_TERMINAL_VideoResolution l_hd_resolution_output;
				if ( SYSTEM_STATUS_IS_OK(sysStat) )
				{
					sysStat = PREFS_API_TERMINAL_GetHDResolutionOutput(s_l_terminal_handle,&l_hd_resolution_output);
					E_WARN_STAT_RET_PARAM(sysStat,"PREFS_API_TERMINAL_GetHDResolutionOutput");
				}

				if ( SYSTEM_STATUS_IS_OK(sysStat) )
				{
					switch(l_hd_resolution_output)
					{
						case PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_576P: paramVal.panEnum = PAN_ENUM_HDMI_CurrentResolution_576p; break;
						case PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_720P: paramVal.panEnum = PAN_ENUM_HDMI_CurrentResolution_720p; break;
						case PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_1080P: paramVal.panEnum = PAN_ENUM_HDMI_CurrentResolution_1080p; break;
						case PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_1080I: paramVal.panEnum = PAN_ENUM_HDMI_CurrentResolution_1080i; break;
						case PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_AUTOMATIC: paramVal.panEnum = PAN_ENUM_HDMI_CurrentResolution_Auto; break;
						case PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_576I:
						case PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_720I:
						default:
							E_EVALUE_UNKNOWN_U(sysStat, l_hd_resolution_output, paramVal); break;
					}
				}
				panParamGetParamSyncResponse(&sysStat,reqH,&paramVal,NULL);
				break;
			}
		case PAN_PARAM_S_HDMI_SUPPORTED_RESOLUTIONS :
			{
				uint32_t hdmi_resolution =0U;

				if ( SYSTEM_STATUS_IS_OK(sysStat) )
				{
					sysStat = PREFS_API_TERMINAL_GetHDMISupportedVideoResolutions(s_l_terminal_handle,&hdmi_resolution);
					E_WARN_STAT_RET_PARAM(sysStat,"PREFS_API_TERMINAL_GetHDMISupportedVideoResolutions");
				}
				if ( SYSTEM_STATUS_IS_OK(sysStat) )
				{
					sysStat = panParamGetString(param, &paramVal, &hdmi_resolution, PANORAMA_MWF_LENGTH_STRING_LIST, &strForVal);
				}
				panParamGetParamSyncResponse(&sysStat,reqH,&paramVal,strForVal);
				break;
			}
		case PAN_PARAM_S_HDMI_SUPPORTED_AUDIO_MODES:
			{
				uint32_t audio_modes =0U;

				if ( SYSTEM_STATUS_IS_OK(sysStat) )
				{
					sysStat = PREFS_API_TERMINAL_GetHDMISupportedAudioModes(s_l_terminal_handle,&audio_modes);
					E_WARN_STAT_RET_PARAM(sysStat,"PREFS_API_TERMINAL_GetHDMISupportedAudioModes");
				}
				if ( SYSTEM_STATUS_IS_OK(sysStat) )
				{
					sysStat = panParamGetString(param, &paramVal, &audio_modes, PANORAMA_MWF_LENGTH_STRING_LIST, &strForVal);
				}
				panParamGetParamSyncResponse(&sysStat,reqH,&paramVal,strForVal);
				break;
			}
		case PAN_PARAM_B_HDMI_IS_SUPPORTED:
			{
				if ( SYSTEM_STATUS_IS_OK(sysStat) )
				{
					sysStat = PREFS_API_TERMINAL_GetHDMISupport(s_l_terminal_handle,&paramVal.boolean);
					E_WARN_STAT_RET_PARAM(sysStat,"PREFS_API_TERMINAL_GetHDMISupport");
				}
				panParamGetParamSyncResponse(&sysStat,reqH,&paramVal,NULL);
				break;
			}
			/* the two following parameters are waiting for a decision */
			/*case PAN_PARAM_U_NUM_OF_USB_DEVICES :
			  {
			  uint32_t num_devices_connected = 0U;
			  SYSTEMCOMMON_DEVICE_HANDLE device_handle[PDM_DEVICES_DEVMAXHANDLES];

			  sysStat = PDM_DEVICES_GetList(&num_devices_connected,device_handle);
			  E_WARN_STAT_RET(sysStat,PDM_DEVICES_GetList);
			  if (SYSTEM_STATUS_IS_OK(sysStat) )
			  {
			  PANOS_LOG_INFO("num of USB devices connected = %d", num_devices_connected);
			  paramVal.uint32 =  num_devices_connected;
			  }
			  break;
			  }*/

			/*case PAN_PARAM_B_SCART_TV_STATUS:*/
			/*{
			  sysStat = PREFS_API_TERMINAL_GetPropUint32(s_l_terminal_handle,  PREFS_API_TERMINAL_PROPID_UINT32_VCR_SCART_CONTROL, &prefs_returned_value);
			  if (SYSTEM_STATUS_IS_OK(sysStat))
			  {
			  if (prefs_returned_value == PREFS_API_TERMINAL_VALUE_VIDEO_SCART_CONTROL_DISABLE)
			  {
			  paramVal.boolean =true;
			  }
			  else if (prefs_returned_value == PREFS_API_TERMINAL_VALUE_VIDEO_SCART_CONTROL_ENABLE)
			  {
			  paramVal.boolean =false;
			  }
			  }*/
		case PAN_PARAM_S_AV_SCART_TV_FORMAT:
			{
				uint32_t prefs_returned_value = 0U;
				uint32_t i = INDEX_VIDEO_FORMAT_UNDEF;

				sysStat = PREFS_API_TERMINAL_GetPropUint32(s_l_terminal_handle, PREFS_API_TERMINAL_PROPID_UINT32_VIDEO_OUTPUT, &prefs_returned_value);
				E_WARN_STAT_RET(sysStat,"PREFS_API_TERMINAL_GetPropUint32");
				if ( SYSTEM_STATUS_IS_OK(sysStat) )
				{
					if (prefs_returned_value == PREFS_API_TERMINAL_VALUE_VIDEO_OUTPUT_RGB )
					{
						i = INDEX_VIDEO_FORMAT_RGB;
					}
					if (prefs_returned_value == PREFS_API_TERMINAL_VALUE_VIDEO_OUTPUT_YUV )
					{
						i = INDEX_VIDEO_FORMAT_YUV;
					}
					if (prefs_returned_value == PREFS_API_TERMINAL_VALUE_VIDEO_OUTPUT_CVBS )
					{
						i = INDEX_VIDEO_FORMAT_CVBS;
					}
					if (prefs_returned_value == PREFS_API_TERMINAL_VALUE_VIDEO_OUTPUT_YC )
					{
						i = INDEX_VIDEO_FORMAT_YC;
					}
					if (i == INDEX_VIDEO_FORMAT_UNDEF )
					{
						sysStat =PANORAMA_AGENT_STATUS_FAILURE;
						PANOS_LOG_ERROR("PREFS_API_TERMINAL_GetPropUint32() returns invalid video format %d", prefs_returned_value);
					}
				}
				/* also for PAN_PARAM_B_SCART_TV_STATUS, if become non-obsolete*/
				if (SYSTEM_STATUS_IS_OK(sysStat))
				{
					sysStat = panParamGetString(param, &paramVal, &i, PANORAMA_MWF_LENGTH_STRING, &strForVal);
				}
				panParamGetParamSyncResponse(&sysStat,reqH,&paramVal,strForVal);
				break;
			}
		case PAN_PARAM_S_LAN_i_IP_ADRESS:
		case PAN_PARAM_S_LAN_i_STB_NETMASK:
		case PAN_PARAM_S_LAN_i_DEFAULT_GATEWAY_IP:
		case PAN_PARAM_S_LAN_i_DNS_IP:
#ifdef PAN_USE_NEW_SPM_API
			{
				SPM_API_Network_ConnConfV46 network_conf;
				SPM_Network_InterfaceType interfaceType = SPM_Network_InterfaceType_UNDEF;
				memset(&network_conf, 0, sizeof(network_conf));

				if (iVec[0]!= 1)
				{
					sysStat = PANORAMA_AGENT_STATUS_INVALID_PARAMETERS;
					PANOS_LOG_ERROR("iVec[0]=%d is not a valid LAN index", iVec[0]);
				}
				if (SYSTEM_STATUS_IS_OK(sysStat) )
				{
					sysStat = SPM_API_Network_GetCurrentConnType(&interfaceType);
					E_WARN_STAT_RET(sysStat,"SPM_API_Network_GetCurrentConnType");
				}
				if (SYSTEM_STATUS_IS_OK(sysStat) )
				{
					network_conf.sin_family = AF_INET;
					sysStat = SPM_API_Network_GetNetworkConnConfV46(interfaceType == SPM_Network_InterfaceType_Wifi ? SPM_API_NETWORK_CONNECTIVITY_TYPE_WIFI : SPM_API_NETWORK_CONNECTIVITY_TYPE_ETHERNET,&network_conf);
					E_WARN_STAT_RET(sysStat,"SPM_API_Network_GetNetworkMainConnConf");
				}
				if ( SYSTEM_STATUS_IS_OK(sysStat) )
				{
					switch(param)
					{
						case PAN_PARAM_S_LAN_i_IP_ADRESS:
							{
								paramVal.string.buf = (char*)inet_ntop(AF_INET, &network_conf.family.v4.ip_address, paramVal.string.buf, paramVal.string.len);
								break;
							}
						case PAN_PARAM_S_LAN_i_STB_NETMASK:
							{
								struct  in_addr subnetMask = { htonl(0xFFFFFFFF << (32-network_conf.family.v4.prefix_len))};
								paramVal.string.buf = (char*)inet_ntop(AF_INET, &subnetMask, paramVal.string.buf, paramVal.string.len);
								break;
							}
						case PAN_PARAM_S_LAN_i_DEFAULT_GATEWAY_IP:
							{
								paramVal.string.buf = (char*)inet_ntop(AF_INET, &network_conf.family.v4.gateway, paramVal.string.buf, paramVal.string.len);
								break;
							}
						case PAN_PARAM_S_LAN_i_DNS_IP:
							{
								struct sockaddr_storage zeroSock;
								memset(&zeroSock, 0, sizeof(zeroSock));
								struct sockaddr_in *sockIn = (struct sockaddr_in *)(void *)&network_conf.dns_servers[0];
								if (memcmp(&network_conf.dns_servers[0],&zeroSock, sizeof(zeroSock)))
								{
									paramVal.string.buf = (char*)inet_ntop(AF_INET, &(sockIn->sin_addr), paramVal.string.buf, paramVal.string.len);
									sockIn = (struct sockaddr_in *)(void *)&network_conf.dns_servers[0];
									if (memcmp(&network_conf.dns_servers[1],&zeroSock, sizeof(zeroSock)))
									{
										int dnsLen=strlen(paramVal.string.buf);
										paramVal.string.buf[dnsLen]=',';
										inet_ntop(AF_INET, &(sockIn->sin_addr), paramVal.string.buf + dnsLen + 1, paramVal.string.len - dnsLen);
									}

								}
								break;
							}
						default:
							break;
					}
				}
				if ( SYSTEM_STATUS_IS_OK(sysStat) )
				{
					PANOS_LOG_INFO("string = <%s>", paramVal.string.buf);
					panParamGetParamSyncResponse(&sysStat,reqH,&paramVal,NULL);
				}
			}
#else
			{
				char * str = NULL;
				SPM_API_Network_MainConnConf network_conf;
				network_conf.dhcp_on = true;
				network_conf.ip_address = SPM_NETWORK_NOT_VALID_IP_ADDRESS;
				network_conf.subnet_mask = SPM_NETWORK_NOT_VALID_NETWORK_MASK;
				network_conf.gateway = SPM_NETWORK_NOT_VALID_IP_ADDRESS;
				network_conf.primary_dns = SPM_NETWORK_NOT_VALID_IP_ADDRESS;
				network_conf.secondary_dns = SPM_NETWORK_NOT_VALID_IP_ADDRESS;

				if (iVec[0]!= 1)
				{
					sysStat = PANORAMA_AGENT_STATUS_INVALID_PARAMETERS;
					PANOS_LOG_ERROR("iVec[0]=%d is not a valid LAN index", iVec[0]);
				}
				if (SYSTEM_STATUS_IS_OK(sysStat) )
				{
					sysStat = SPM_API_Network_GetNetworkMainConnConf(&network_conf);
					E_WARN_STAT_RET(sysStat,"SPM_API_Network_GetNetworkMainConnConf");
				}

				if ( SYSTEM_STATUS_IS_OK(sysStat) )
				{
					str = (char*)PANOS_Alloc(PAN_PARAM_MAX_STRLEN);
					E_AB_CND(PAN_PARAM_MAX_STRLEN > PAN_PARAM_MAX_STRLEN_IP4*2u+1u);
					if ( str == NULL )
					{
						PANOS_LOG_ERROR("Failed allocating string");
						sysStat= PANORAMA_AGENT_STATUS_FAILURE;
					}
				}

				if ( SYSTEM_STATUS_IS_OK(sysStat) )
				{
					memset(str, 0, sizeof(str));
					switch(param)
					{
						case PAN_PARAM_S_LAN_i_IP_ADRESS:
							{
								if (network_conf.ip_address  != SPM_NETWORK_NOT_VALID_IP_ADDRESS)
								{
									snprintf(str, PAN_PARAM_MAX_STRLEN_IP4, "%d.%d.%d.%d",(network_conf.ip_address >> 24U) & 0xffU,(network_conf.ip_address  >> 16U) & 0xffU,(network_conf.ip_address  >> 8U) &    0xffU,(network_conf.ip_address  & 0xffU));
								}
								else
								{
                                                                    strncpy_s(str,"", sizeof(str));
								}
								break;
							}
						case PAN_PARAM_S_LAN_i_STB_NETMASK:
							{
								if (network_conf.subnet_mask  != SPM_NETWORK_NOT_VALID_IP_ADDRESS)
								{
									snprintf(str, PAN_PARAM_MAX_STRLEN_IP4, "%d.%d.%d.%d",(network_conf.subnet_mask >> 24U) & 0xffU,((network_conf.subnet_mask  >> 16U) & 0xffU),((network_conf.subnet_mask  >> 8U) &
												0xffU),(network_conf.subnet_mask  & 0xffU));
								}
								else
								{
                                                                    strncpy_s(str,"", sizeof(str));
								}
								break;
							}
						case PAN_PARAM_S_LAN_i_DEFAULT_GATEWAY_IP:
							{
								if (network_conf.gateway  != SPM_NETWORK_NOT_VALID_IP_ADDRESS)
								{
									snprintf(str, PAN_PARAM_MAX_STRLEN_IP4, "%d.%d.%d.%d",(network_conf.gateway >> 24U) & 0xffU,(network_conf.gateway  >> 16U) & 0xffU,(network_conf.gateway  >> 8U) &  0xffU,(network_conf.gateway  & 0xffU));
								}
								else
								{
                                                                    strncpy_s(str,"", sizeof(str));
								}
								break;
							}
						case PAN_PARAM_S_LAN_i_DNS_IP:
							{
								if (network_conf.primary_dns  != SPM_NETWORK_NOT_VALID_IP_ADDRESS)
								{
									snprintf(str, PAN_PARAM_MAX_STRLEN_IP4, "%d.%d.%d.%d",(network_conf.primary_dns >> 24U) & 0xffU,(network_conf.primary_dns >> 16U) & 0xffU,(network_conf.primary_dns  >> 8U) &
											0xffU,(network_conf.primary_dns  & 0xffU));
								}
								if (network_conf.secondary_dns != SPM_NETWORK_NOT_VALID_IP_ADDRESS)
								{
									snprintf(str+strlen(str), PAN_PARAM_MAX_STRLEN_IP4+1U ,",%d.%d.%d.%d",(network_conf.secondary_dns >> 24U) & 0xffU,(network_conf.secondary_dns >> 16U) & 0xffU,(network_conf.secondary_dns  >> 8U) &
											0xffU,(network_conf.secondary_dns  & 0xffU));
								}
								if ((network_conf.primary_dns  == SPM_NETWORK_NOT_VALID_IP_ADDRESS) && (network_conf.secondary_dns  == SPM_NETWORK_NOT_VALID_IP_ADDRESS) )
								{
                                                                    strncpy_s(str,"", sizeof(str));
								}
								break;
							}
						default:
							break;
					}
				}
				if ( SYSTEM_STATUS_IS_OK(sysStat) )
				{
					paramVal.string.buf = str;
					PANOS_LOG_INFO("string = <%s>", paramVal.string.buf);
					panParamGetParamSyncResponse(&sysStat,reqH,&paramVal,str);
				}
			}
#endif
			break;
            case PAN_PARAM_S_LAN_i_L1TYPE:
            case PAN_PARAM_S_LAN_i_CONNECTION_SPEED:
            case PAN_PARAM_S_LAN_i_CONNECTION_DUPLEX:
            {
                    NCM_IF_Type_t l1Type = NCM_IF_TYPE_UNDEF;
                    NCM_Interface_t interface; 
                    if (iVec[0]!= 1)
		    {
			sysStat = PANORAMA_AGENT_STATUS_INVALID_PARAMETERS;
			PANOS_LOG_ERROR("iVec[0]=%d is not a valid LAN index", iVec[0]);
                    }
                    if (SYSTEM_STATUS_IS_OK(sysStat))
                    {
                        sysStat = NCM_IF_GetDefaultLANInterface(s_ncm_sessionHandle, &interface);
                    }
                    E_WARN_STAT_RET(sysStat, "NCM_IF_GetDefaultLanInterface");
                    l1Type = interface.type;
                    if (PAN_PARAM_S_LAN_i_L1TYPE == param)
                    {
                        switch(l1Type)
                        {
                            case NCM_IF_TYPE_MOCA:
                                paramVal.string.buf = STRING_L1TYPE_MOCA;
                                break;
                            case NCM_IF_TYPE_ETH:
                                paramVal.string.buf = STRING_L1TYPE_ETH;
                                break;
                            case NCM_IF_TYPE_WIFI:
                                paramVal.string.buf = STRING_L1TYPE_WIFI_5;    
                                break;
                            default:
                                sysStat = PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA;
                                PANOS_LOG_ERROR("Failed to read l1 type, %d", l1Type);
				break;
                        }    
                     } /*end when param = L1Type*/
                     else if (l1Type == NCM_IF_TYPE_ETH) /*param is speed or duplex*/
                     {
                          NCM_IF_TransportPhysicalSettings_t phSettings;
                          bool phCarrier;
                          sysStat = NCM_IF_GetTransportPhysicalStatus(s_ncm_sessionHandle, interface.name, &phSettings, &phCarrier);
                          E_WARN_STAT_RET(sysStat, "NCM_IF_GetTransportPhysicalStatus");    
                          if (param == PAN_PARAM_S_LAN_i_CONNECTION_SPEED)
                          { 
                              if (phSettings.speed & NCM_IF_TRANSPORT_PHYSICAL_SPEED_ETHERNET_10BASE_T)
                              {
                                      paramVal.string.buf =  STRING_CONNECTION_SPEED_10;
                              }
                              else if  (phSettings.speed & NCM_IF_TRANSPORT_PHYSICAL_SPEED_ETHERNET_100BASE_TX)
                              {
                                      paramVal.string.buf =  STRING_CONNECTION_SPEED_100;
                              }
                              else if (phSettings.speed & NCM_IF_TRANSPORT_PHYSICAL_SPEED_ETHERNET_1000BASE_T)
                              {
                                      paramVal.string.buf =  STRING_CONNECTION_SPEED_1000;
                              }
                              else
                              {
                                  PANOS_LOG_ERROR("Failed to read connection speed, %d", phSettings.speed);
                                  paramVal.string.buf = STRING_CONNECTION_VALUE_UNDEF;  
                              }
                          }
                          else if ((param == PAN_PARAM_S_LAN_i_CONNECTION_DUPLEX) && (l1Type == NCM_IF_TYPE_ETH))
                          {
                              if (phSettings.duplex &  NCM_IF_TRANSPORT_PHYSICAL_DUPLEX_HALF)
                              {
                                      paramVal.string.buf = STRING_CONNECTION_DUPLEX_HALF;
                              }
                              else if (phSettings.duplex & NCM_IF_TRANSPORT_PHYSICAL_DUPLEX_FULL)
                              {
                                      paramVal.string.buf =  STRING_CONNECTION_DUPLEX_FULL;
                              } 
                              else
                              {
                                  PANOS_LOG_ERROR("Failed to read connection duplex, %d", phSettings.duplex);
                                  paramVal.string.buf = STRING_CONNECTION_VALUE_UNDEF;  
                              }
                          }
                          else /* param is duplex and l1Type other then ethernet*/
                          {
                              paramVal.string.buf = STRING_CONNECTION_VALUE_UNDEF;  
                          }
                    } /*end when param is speed or duplex and l1Type is ethernet or Moca*/
                    else 
                    {
                         paramVal.string.buf = STRING_CONNECTION_VALUE_UNDEF;
                    }                                                      
                    panParamGetParamSyncResponse(&sysStat, reqH, &paramVal, NULL); 
                    break;    
                }
		case PAN_PARAM_S_HN_GATEWAY_MAC_ADDRESS:
		case PAN_PARAM_S_LAN_i_MACADDRESS:
			{
				char * str =NULL;
				SPM_API_Network_MacAddress macAddress = {0U, 0U, 0U, 0U, 0U, 0U, };

				if (iVec[0]!= 1 && param==PAN_PARAM_S_LAN_i_MACADDRESS)
				{
					sysStat = PANORAMA_AGENT_STATUS_INVALID_PARAMETERS;
					PANOS_LOG_ERROR("iVec[0]=%d is not a valid LAN index", iVec[0]);
				}
				if (SYSTEM_STATUS_IS_OK(sysStat) )
				{
					if (param==PAN_PARAM_S_LAN_i_MACADDRESS)
				{
					sysStat = SPM_API_Network_GetMacAddress(macAddress);
						E_WARN_STAT_RET(sysStat,"SPM_API_Network_GetMacAddress");
					}
					else /*if (param==PAN_PARAM_S_HN_GATEWAY_MAC_ADDRESS)*/ /*condition removed - elad's suggestion - to include empty else case*/
					{
                                            sysStat = SPM_API_Network_GetDocsisAddress(macAddress);
                                            E_WARN_STAT_RET(sysStat,"SPM_API_Network_GetDocsisAddress");
					}
				}
				if ( SYSTEM_STATUS_IS_OK(sysStat) )
				{
					str = (char*)PANOS_Alloc(PAN_PARAM_MAX_STRLEN);
					if ( str == NULL )
					{
						PANOS_LOG_ERROR("Failed allocating string");
						sysStat= PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA;
					}
					else
					{
						memset(str, 0, sizeof(str));
						snprintf( str, PAN_PARAM_MAX_STRLEN_MAC, "%02x:%02x:%02x:%02x:%02x:%02x",(macAddress[0] & 0xFFU)
								, (macAddress[1] & 0xFFU)
								, (macAddress[2] & 0xFFU)
								, (macAddress[3] & 0xFFU)
								, (macAddress[4] & 0xFFU)
								, (macAddress[5] & 0xFFU));

						paramVal.string.buf = str;
						PANOS_LOG_INFO("string = <%s>", paramVal.string.buf);
					}
				}
				panParamGetParamSyncResponse(&sysStat,reqH,&paramVal,str);
				break;
			} 
					
		case PAN_PARAM_U_LAN_i_CONNECTION_UPTIME:
			{
				SPM_API_Network_ConnectionStatistics network_stat = {0U, 0U, 0U, 0U, 0U, };
				if (iVec[0]!= 1)
				{
					sysStat = PANORAMA_AGENT_STATUS_INVALID_PARAMETERS;
					PANOS_LOG_ERROR("iVec[0]=%d is not a valid LAN index", iVec[0]);
				}
				if (SYSTEM_STATUS_IS_OK(sysStat) )
				{
					sysStat = SPM_API_Network_GetConnectionStatistics(&network_stat);
					E_WARN_STAT_RET(sysStat,"SPM_API_Network_GetConnectionStatistics");
				}
				if (SYSTEM_STATUS_IS_OK(sysStat))
				{
					paramVal.uint32 = network_stat.connection_uptime;
					PANOS_LOG_INFO("uint32 = <%d>", paramVal.uint32);
				}
				panParamGetParamSyncResponse(&sysStat,reqH,&paramVal,NULL);
				break;
			}
		case PAN_PARAM_U_LAN_i_TOTAL_BYTES_SENT:
			{
				SPM_API_Network_ConnectionStatistics network_stat = {0U, 0U, 0U, 0U, 0U, };
				if (iVec[0]!= 1)
				{
					sysStat = PANORAMA_AGENT_STATUS_INVALID_PARAMETERS;
					PANOS_LOG_ERROR("iVec[0]=%d is not a valid LAN index", iVec[0]);
				}
				if (SYSTEM_STATUS_IS_OK(sysStat) )
				{
					sysStat = SPM_API_Network_GetConnectionStatistics(&network_stat);
					E_WARN_STAT_RET(sysStat,"SPM_API_Network_GetConnectionStatistics");
				}
				if (SYSTEM_STATUS_IS_OK(sysStat))
				{
					paramVal.uint32 = network_stat.totalBytesSent;
					PANOS_LOG_INFO("uint32 = <%d>", paramVal.uint32);
				}
				panParamGetParamSyncResponse(&sysStat,reqH,&paramVal,NULL);
				break;
			}
		case PAN_PARAM_U_LAN_i_TOTAL_BYTES_RECEIVED:
			{
				SPM_API_Network_ConnectionStatistics network_stat = {0U, 0U, 0U, 0U, 0U, };
				if (iVec[0]!= 1)
				{
					sysStat = PANORAMA_AGENT_STATUS_INVALID_PARAMETERS;
					PANOS_LOG_ERROR("iVec[0]=%d is not a valid LAN index", iVec[0]);
				}
				if (SYSTEM_STATUS_IS_OK(sysStat) )
				{
					sysStat = SPM_API_Network_GetConnectionStatistics(&network_stat);
					E_WARN_STAT_RET(sysStat,"SPM_API_Network_GetConnectionStatistics");
				}
				if (SYSTEM_STATUS_IS_OK(sysStat))
				{
					paramVal.uint32 = network_stat.totalBytesReceived;
					PANOS_LOG_INFO("uint32 = <%d>", paramVal.uint32);
				}

				panParamGetParamSyncResponse(&sysStat,reqH,&paramVal,NULL);
				break;
			}
		case PAN_PARAM_U_LAN_i_TOTAL_PACKETS_SENT:
			{
				SPM_API_Network_ConnectionStatistics network_stat = {0U, 0U, 0U, 0U, 0U, };
				if (iVec[0]!= 1)
				{
					sysStat = PANORAMA_AGENT_STATUS_INVALID_PARAMETERS;
					PANOS_LOG_ERROR("iVec[0]=%d is not a valid LAN index", iVec[0]);
				}
				if (SYSTEM_STATUS_IS_OK(sysStat) )
				{
					sysStat = SPM_API_Network_GetConnectionStatistics(&network_stat);
					E_WARN_STAT_RET(sysStat,"SPM_API_Network_GetConnectionStatistics");
				}
				if (SYSTEM_STATUS_IS_OK(sysStat))
				{
					paramVal.uint32 = network_stat.totalPacketsSent;
					PANOS_LOG_INFO("uint32 = <%d>", paramVal.uint32);
				}
				panParamGetParamSyncResponse(&sysStat,reqH,&paramVal,NULL);
				break;
			}
		case PAN_PARAM_U_LAN_i_TOTAL_PACKETS_RECEIVED:
			{
				SPM_API_Network_ConnectionStatistics network_stat = {0U, 0U, 0U, 0U, 0U, };
				if (iVec[0]!= 1)
				{
					sysStat = PANORAMA_AGENT_STATUS_INVALID_PARAMETERS;
					PANOS_LOG_ERROR("iVec[0]=%d is not a valid LAN index", iVec[0]);
				}
				if (SYSTEM_STATUS_IS_OK(sysStat) )
				{
					sysStat = SPM_API_Network_GetConnectionStatistics(&network_stat);
					E_WARN_STAT_RET(sysStat,"SPM_API_Network_GetConnectionStatistics");
				}
				if (SYSTEM_STATUS_IS_OK(sysStat))
				{
					paramVal.uint32 = network_stat.totalPacketsReceived;
					PANOS_LOG_INFO("uint32 = <%d>", paramVal.uint32);
				}
				panParamGetParamSyncResponse(&sysStat,reqH,&paramVal,NULL);
				break;
			}
		case PAN_PARAM_H_SERVICE_PROVIDER_NETWORK_ID:
			{
				PAN_PARAM_VAL pVal;
				SYSTEMSTRING_Handle strHandle = SYSTEMSTRING_NULL_HANDLE; /* do not free this string! this is a global SPM owned var */
				uint32_t tempVal = 0U;
				char strHex[10], strBin[5];
				sysStat = SPM_API_SI_GetCurrentNetworkDetails((SPM_API_SI_ACQUISITION_HANDLE) SPM_API_SI_ILLEGAL_ACQUISITION_HANDLE, &strHandle, &tempVal);
				E_WARN_STAT_RET_PARAM(sysStat,"SPM_API_SI_GetCurrentNetworkDetails");
				if (SYSTEM_STATUS_IS_OK(sysStat))
				{
					pVal.string.buf = strHex;
					panParamInt2String(tempVal,strBin);
					panParamString2Hex(pVal.string.buf, strBin, sizeof(uint32_t));
				}
				panParamGetParamSyncResponse(&sysStat,reqH,&pVal,NULL);
				break;
			}
		case PAN_PARAM_S_SERVICE_LOCALE_CITY:
		case PAN_PARAM_S_SERVICE_LOCALE_COUNTRY:
		case PAN_PARAM_S_SERVICE_LOCALE_REGION:
                case PAN_PARAM_S_SERVICE_LOCALE_PROVINCE:    
			{
				uint32_t tempVal = 0U;
				SPM_API_SI_PropId s_spm_api_si_propid = SPM_API_SI_PROPID_UNDEF;
				switch (param)
				{
					case PAN_PARAM_S_SERVICE_LOCALE_CITY:
						s_spm_api_si_propid = SPM_API_SI_PROPID_CITY_ID;
						break;
					case PAN_PARAM_S_SERVICE_LOCALE_COUNTRY:
						s_spm_api_si_propid = SPM_API_SI_PROPID_COUNTRY_ID;
						break;
					case PAN_PARAM_S_SERVICE_LOCALE_REGION:
						s_spm_api_si_propid = SPM_API_SI_PROPID_REGION_ID;
						break;
                                        case PAN_PARAM_S_SERVICE_LOCALE_PROVINCE:
						s_spm_api_si_propid = SPM_API_SI_PROPID_PROVINCE;
						break;
					default:
						break;
				}
				sysStat = SPM_API_SI_GetUint32Prop (s_spm_api_si_propid,&tempVal);
				if (SYSTEM_STATUS_IS_OK(sysStat))
				{
					sysStat = panParamGetString(param, &paramVal, &tempVal, PAN_PARAM_MAX_STRLEN_INT32, &strForVal);
				}
				panParamGetParamSyncResponse(&sysStat,reqH,&paramVal,strForVal);
				break;
			}
		case PAN_PARAM_S_HN_MODE:
		case PAN_PARAM_U_HN_WIFI_AP_CHANNEL:
		case PAN_PARAM_B_HN_WIFI_AP_ENABLED:
		case PAN_PARAM_S_HN_WIFI_AP_ENCRYPTION:
		case PAN_PARAM_S_HN_WIFI_AP_SSID:
		case PAN_PARAM_B_HN_WIFI_ST_ENABLED:
		case PAN_PARAM_S_HN_WIFI_ST_ENCRYPTION:
		case PAN_PARAM_S_HN_WIFI_ST_SSID:
		case PAN_PARAM_U_HN_WIFI_ST_PRIMARY_CHANNEL:
		case PAN_PARAM_U_HN_WIFI_ST_RX_SIGNAL_LEVEL:
			{
				NCM_IF_Type_t l_interface_type = (param==PAN_PARAM_S_HN_MODE)? NCM_IF_TYPE_UNDEF : NCM_IF_TYPE_WIFI;
				NCM_Interface_t l_interfaces[64U];
				NCM_Wifi_InterfaceConfig_t l_interfaceConfig;
				NCM_Wifi_Capabilities_t l_interfaceCapabilites;
				NCM_DHCP_ALG_Capabilities_t l_interfaceDhcpCapabilities;
				NCM_DHCP_ALG_Info_t l_interfaceDhcpInfo;
				NCM_Wifi_AP_Config_t l_ap_conf; /* for AP */
				NCM_Wifi_AP_t l_ap; /* for SSID */
				NCM_Wifi_Connect_t l_conKey; /* for encryption */
				NCM_Wifi_PowerState_t l_powerState = NCM_WIFI_POWER_OFF; /* for power */
				uint32_t l_numInterfacesReturned;

				memset(l_interfaces, 0, sizeof(l_interfaces));
				memset(&l_interfaceConfig, 0, sizeof(l_interfaceConfig));

				int ifFound=-1;
				int i=0;
				bool useNcmValue = false;
			
				/* - get IFs */
				sysStat = NCM_IF_GetInterfacesByType(s_ncm_sessionHandle, l_interfaces,64U, &l_numInterfacesReturned,l_interface_type,NCM_IF_ACCESS_ALL_METHODS);
				E_WARN_STAT_RET(sysStat,"NCM_IF_GetInterfacesByType");
				/* - check IFs for AP or STA */
				if (SYSTEM_STATUS_IS_OK(sysStat))
				{
					for (i=0;i<l_numInterfacesReturned;++i)
					{
						if( param!=PAN_PARAM_S_HN_MODE)
						{
						sysStat = NCM_Wifi_InterfaceGetConfig(s_ncm_sessionHandle,l_interfaces[i].name,&l_interfaceConfig);
						}
						else
						{
							sysStat = NCM_DHCP_ALG_GetCapabilities(s_ncm_sessionHandle,l_interfaces[i].name,&l_interfaceDhcpCapabilities);
							sysStat = (SYSTEM_STATUS_IS_OK(sysStat))? NCM_DHCP_ALG_GetInfo(s_ncm_sessionHandle, l_interfaces[i].name, &l_interfaceDhcpInfo) : sysStat;
						}
						if (SYSTEM_STATUS_IS_OK(sysStat))
						{
							if ((param==PAN_PARAM_U_HN_WIFI_AP_CHANNEL
								|| param==PAN_PARAM_B_HN_WIFI_AP_ENABLED
								|| param==PAN_PARAM_S_HN_WIFI_AP_ENCRYPTION
								|| param==PAN_PARAM_S_HN_WIFI_AP_SSID) &&
								l_interfaceConfig.operatingMode == NCM_WIFI_OPERATING_MODE_MASTER)
							{
								sysStat = NCM_Wifi_GetCapabilities(s_ncm_sessionHandle,l_interfaces[i].name,&l_interfaceCapabilites);
								if (SYSTEM_STATUS_IS_OK(sysStat) && l_interfaceCapabilites.frequencyBands == NCM_WIFI_FREQUENCY_BAND_2_4GHZ)
								{
									ifFound=i;
								}
							}
							else if ((param==PAN_PARAM_B_HN_WIFI_ST_ENABLED
								|| param==PAN_PARAM_S_HN_WIFI_ST_ENCRYPTION
								|| param==PAN_PARAM_S_HN_WIFI_ST_SSID
								|| param==PAN_PARAM_U_HN_WIFI_ST_PRIMARY_CHANNEL
								|| param==PAN_PARAM_U_HN_WIFI_ST_RX_SIGNAL_LEVEL
								) &&
								l_interfaceConfig.operatingMode == NCM_WIFI_OPERATING_MODE_MANAGED)
							{
								ifFound=i;
							}
							else if (param==PAN_PARAM_S_HN_MODE)
							{
								ifFound=i;
								break;
							}
						}
					}
					sysStat = PANORAMA_AGENT_STATUS_OK;
				}
				useNcmValue = ((ifFound >= 0) && SYSTEM_STATUS_IS_OK(sysStat));
				PANOS_LOG_INFO("using NGI interface[%d]: %s",ifFound,(useNcmValue) ? l_interfaces[ifFound].name : "N/A, will use default values instead");

				/* - get the value */
				switch(param)
				{
				case PAN_PARAM_B_HN_WIFI_AP_ENABLED:
				case PAN_PARAM_B_HN_WIFI_ST_ENABLED:
					if (useNcmValue)
					{
						sysStat = NCM_Wifi_PowerGetState (s_ncm_sessionHandle, l_interfaces[ifFound].name,&l_powerState);
						E_WARN_STAT_RET_PARAM(sysStat,"NCM_Wifi_PowerGetState");
					} else { /* l_powerState should stay OFF */ }
						paramVal.boolean = (l_powerState==NCM_WIFI_POWER_ON);
					break;
				case PAN_PARAM_S_HN_MODE:
					paramVal.string.buf = (useNcmValue && l_interfaceDhcpInfo.status!=NCM_DHCP_ALG_STATUS_DISABLED)? STRING_NCM_HNMODE_CLIENT : STRING_NCM_HNMODE_SERVER;
					break;
				case PAN_PARAM_S_HN_WIFI_AP_SSID:
				case PAN_PARAM_U_HN_WIFI_AP_CHANNEL:
				case PAN_PARAM_S_HN_WIFI_AP_ENCRYPTION:
					if (useNcmValue)
					{
						sysStat=NCM_Wifi_AP_GetConfig(s_ncm_sessionHandle, l_interfaces[ifFound].name,&l_ap_conf);
						E_WARN_STAT_RET_PARAM(sysStat,"NCM_Wifi_AP_GetConfig");
						useNcmValue = useNcmValue && SYSTEM_STATUS_IS_OK(sysStat);
					}
					switch (param){
						case PAN_PARAM_S_HN_WIFI_AP_SSID:
							paramVal.string.buf = (useNcmValue)? (char*)l_ap_conf.apSSID : ""; break;
						case PAN_PARAM_S_HN_WIFI_AP_ENCRYPTION:
							paramVal.string.buf = (useNcmValue)? encType2String(l_ap_conf.apEncryption.encryptionType) : STRING_NCM_WIFI_ENCRYPTION_NONE;break;
						case PAN_PARAM_U_HN_WIFI_AP_CHANNEL:
							paramVal.uint32 = (useNcmValue)? ((uint32_t)l_ap_conf.apChannel) : 0;break;
						default: /* not possible */
							PANOS_LOG_ASSERT(false);
							break;
					}
					sysStat = PANORAMA_AGENT_STATUS_OK;
					break;
				case PAN_PARAM_S_HN_WIFI_ST_SSID:
				case PAN_PARAM_S_HN_WIFI_ST_ENCRYPTION:
				case PAN_PARAM_U_HN_WIFI_ST_PRIMARY_CHANNEL:
				case PAN_PARAM_U_HN_WIFI_ST_RX_SIGNAL_LEVEL:
					if (useNcmValue)
					{
						sysStat = NCM_Wifi_GetConnectionConfig(s_ncm_sessionHandle, l_interfaces[ifFound].name,&l_ap,&l_conKey);
						E_WARN_STAT_RET_PARAM(sysStat,"NCM_Wifi_PowerGetState");
						useNcmValue = useNcmValue && SYSTEM_STATUS_IS_OK(sysStat);
					}

					if ( ( PAN_PARAM_U_HN_WIFI_ST_PRIMARY_CHANNEL == param ) || ( PAN_PARAM_U_HN_WIFI_ST_RX_SIGNAL_LEVEL == param ) )
					{
						NCM_Wifi_AP_Information_t apInfo;
						sysStat = NCM_Wifi_GetAccessPointInfo( s_ncm_sessionHandle, l_interfaces[ifFound].name,&l_ap, &apInfo);
						E_WARN_STAT_RET_PARAM(sysStat,"NCM_Wifi_GetAccessPointInfo");
						useNcmValue = useNcmValue && SYSTEM_STATUS_IS_OK(sysStat);
						if ( PAN_PARAM_U_HN_WIFI_ST_PRIMARY_CHANNEL == param )
						{
							paramVal.uint32 = (useNcmValue) ? apInfo.primaryChannel : 0;
						}
						else /* PAN_PARAM_U_HN_WIFI_ST_RX_SIGNAL_LEVEL */
						{
							paramVal.uint32 = (useNcmValue) ? apInfo.rxSignalLevel : 0;
						}

					}
					else if (param==PAN_PARAM_S_HN_WIFI_ST_ENCRYPTION)
					{
						paramVal.string.buf = (useNcmValue)? encType2String(l_conKey.encryptionType) : STRING_NCM_WIFI_ENCRYPTION_NONE;
					}
					else /* PAN_PARAM_S_HN_WIFI_ST_SSID */
					{
						paramVal.string.buf = (useNcmValue)? (char*)l_ap.SSID : "";
					}
					break;
				default:
					PANOS_LOG_ASSERT(false);
					break;
				} /* inner switch */
				panParamGetParamSyncResponse(&sysStat,reqH,&paramVal,NULL);
				break;
			} /* HN params */
		case PAN_PARAM_S_USB_HOST_i_DEV_i_PRODUCT_CLASS:
		case PAN_PARAM_H_USB_HOST_i_DEV_i_DEV_CLASS:
		case PAN_PARAM_H_USB_HOST_i_DEV_i_DEV_PROTOCOL:
		case PAN_PARAM_H_USB_HOST_i_DEV_i_DEV_SUBCLASS:
		case PAN_PARAM_S_USB_HOST_i_DEV_i_MANUFACTURER:
		case PAN_PARAM_S_USB_HOST_i_DEV_i_PRODUCT_ID:
		case PAN_PARAM_S_USB_HOST_i_DEV_i_SERIAL_NUMBER:
		case PAN_PARAM_S_USB_HOST_i_DEV_i_VENDOR_ID:
		case PAN_PARAM_E_USB_HOST_i_STATUS:
			sysStat = PANMW_PDM_GetParam(reqH, param, iVec);
			break;
	    default:
			sysStat = PANORAMA_AGENT_STATUS_INVALID_PARAMETERS;
			panParamGetParamSyncResponse(&sysStat,reqH,&paramVal,NULL);
			break;
	}
E_EXIT:
	PANORAMA_MWF_DIAG_EXIT(sysStat);

	return sysStat;
#endif
	}

    PANMW_STAT PANMW_P2M_GetIndexRange(PAN_PARAM param, int32_t dimension, uint32_t *pFirstIndex, uint32_t *pNumInstances)
	{
		PANMW_STAT sysStat = PANMW_STAT_OK;

		PANOS_DECLARE_FUNCTION("PANMW_P2M_GetNumInstances");
		PANOS_LOG_FN_ENTRY();
                PANOS_LOG_INFO("param = %d and dimension = %d ", param,dimension);

        *pFirstIndex=1U;

		switch(param)
		{
		    case PAN_PARAM_S_PANEL_LED_i_NAME:
		    case PAN_PARAM_S_PANEL_LED_i_STATE:
				{
					SYSTEM_STATUS stat;
					PDM_FP_HANDLE handles[PDM_FP_MAX_HANDLES];
					uint32_t count;
					stat = PDM_FP_GetNumIndicators(&count, handles);
					*pNumInstances = count;
					break;
				}
			case PAN_PARAM_S_TUNER_i_SIGNAL_FREQUENCY:
			case PAN_PARAM_I_TUNER_i_SIGNAL_STRENGTH:
			case PAN_PARAM_U_TUNER_i_SIGNAL_STRENGTH_CENT:
			case PAN_PARAM_U_TUNER_i_SIGNAL_QUALITY:
			case PAN_PARAM_U_TUNER_i_SIGNAL_QUALITY_CENT:
			case PAN_PARAM_S_TUNER_i_SIGNAL_STATUS:
			case PAN_PARAM_S_TUNER_i_SIGNAL_NETWORK_ID:
			case PAN_PARAM_S_TUNER_i_SIGNAL_TRANSPORT_ID:
			case PAN_PARAM_S_TUNER_i_SIGNAL_MODULATION :
				{
						uint32_t val = 0U;
						sysStat = SPM_API_FrontEnd_Config_GetProp(SPM_API_FRONTEND_CONFIG_PROPID_NUMBER_OF_FRONTENDS, &val);
						*pNumInstances = val;
						PANORAMA_MWF_CONVERT_PAN_STATUS(&sysStat);
					break;
				}
			case PAN_PARAM_U_HDD_i_READ_ERROR_COUNT:
			case PAN_PARAM_U_HDD_i_WRITE_ERROR_COUNT:
			case PAN_PARAM_U_HDD_i_AVAILABLE_USER_QUOTA:
			case PAN_PARAM_U_HDD_i_USER_QUOTA_SIZE:
			case PAN_PARAM_U_HDD_i_AVAILABLE_NETWORK_QUOTA:
			case PAN_PARAM_U_HDD_i_NETWORK_QUOTA_SIZE:
			case PAN_PARAM_I_HDD_i_TEMPERATURE:
			case PAN_PARAM_S_HDD_i_SERIAL_NUM:
			case PAN_PARAM_H_HDD_i_MANUFACTURER:
			case PAN_PARAM_S_HDD_i_MODEL_NUM:
			case PAN_PARAM_U_HDD_i_REALLOCATED_SECTOR_COUNT:
			case PAN_PARAM_U_HDD_i_MAX_TEMPERATURE:
                        case PAN_PARAM_I_HDD_i_MAX_TEMP:
                        case PAN_PARAM_D_HDD_i_MAX_TEMP_TIME:
			case PAN_PARAM_S_HDD_i_STATUS:
                        case PAN_PARAM_S_HDD_i_DATA:
				{
					*pNumInstances = 1U;
					break;
				}
			case PAN_PARAM_S_LAN_i_IP_ADRESS:
			case PAN_PARAM_S_LAN_i_STB_NETMASK:
			case PAN_PARAM_S_LAN_i_DEFAULT_GATEWAY_IP:
			case PAN_PARAM_S_LAN_i_DNS_IP:
			case PAN_PARAM_S_LAN_i_MACADDRESS:
			case PAN_PARAM_U_LAN_i_CONNECTION_UPTIME:
			case PAN_PARAM_U_LAN_i_TOTAL_BYTES_SENT:
			case PAN_PARAM_U_LAN_i_TOTAL_BYTES_RECEIVED:
			case PAN_PARAM_U_LAN_i_TOTAL_PACKETS_SENT:
			case PAN_PARAM_U_LAN_i_TOTAL_PACKETS_RECEIVED:
                        case PAN_PARAM_S_LAN_i_CONNECTION_DUPLEX:    
                        case PAN_PARAM_S_LAN_i_CONNECTION_SPEED:
                        case PAN_PARAM_S_LAN_i_L1TYPE:
				{
					*pNumInstances = 1U;
					break;
				}
			case PAN_PARAM_S_USB_HOST_i_DEV_i_PRODUCT_CLASS:
			case PAN_PARAM_H_USB_HOST_i_DEV_i_DEV_CLASS:
			case PAN_PARAM_H_USB_HOST_i_DEV_i_DEV_PROTOCOL:
			case PAN_PARAM_H_USB_HOST_i_DEV_i_DEV_SUBCLASS:
			case PAN_PARAM_S_USB_HOST_i_DEV_i_MANUFACTURER:
			case PAN_PARAM_S_USB_HOST_i_DEV_i_PRODUCT_ID:
			case PAN_PARAM_S_USB_HOST_i_DEV_i_SERIAL_NUMBER:
			case PAN_PARAM_S_USB_HOST_i_DEV_i_VENDOR_ID:
			case PAN_PARAM_E_USB_HOST_i_STATUS:
				sysStat = PANMW_PDM_GetIndexRange(param, dimension, pFirstIndex, pNumInstances);
				break;
			default:
				sysStat = PANORAMA_AGENT_STATUS_INVALID_PARAMETERS;
                                PANOS_LOG_INFO("param = %d couldnt find", param);
                                break;
		}
		if (SYSTEM_STATUS_IS_OK(sysStat))
		{
			sysStat = PANMW_STAT_OK;
		}
		PANORAMA_MWF_DIAG_EXIT(sysStat);

		return sysStat;
	}

	/*===========================================================================*/
	/**  @brief Set param value request function
	 *   In response to this call the CML should call PANMW_M2P_SetParam_Response for reporting set finished successfully or PANMW_M2P_Failure_Response in case of a failure
	 *   After one of those two functions is called the request is closed and the the reqH is no longer valid.
	 *
	 *  @param[in] reqH: the request handle
	 *  @param[in] param: the param requested
	 *  @param[in] iVec: the instance indexes
	 *  @param[in] pVal: the value to set the param to, NOTE: when this function returns this pointer is no longer valid
	 */
	PANMW_STAT PANMW_P2M_SetParam(PANMW_REQ_H reqH, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, const PAN_PARAM_VAL* pVal)
	{
#ifndef PANORAMA_MWF_MOCK
		SYSTEM_STATUS sysStat = PANORAMA_AGENT_STATUS_OK;
		SYSTEM_STATUS sysStatRB = PANORAMA_AGENT_STATUS_OK; /* for rollbacks */
#endif
		PANOS_DECLARE_FUNCTION("PANMW_P2M_SetParam");
		PANOS_LOG_FN_ENTRY();
		PANOS_LOG_INFO("reqH = %d and param = %d ", reqH,param);
#ifdef PANORAMA_MWF_MOCK


		PANMW_M2P_SetParam_Response(reqH);
		return PANMW_STAT_OK;
#else
		switch (param)
		{
				case PAN_PARAM_S_EPG_TV_GUIDE_BACKGROUND:
                {
					unsigned int valueIndex;
					SYSTEMSTRING_Handle prefsVal = SYSTEMSTRING_NULL_HANDLE;
					sysStat=PANORAMA_AGENT_STATUS_INVALID_PARAMETERS;
					for (valueIndex=0U; valueIndex < sizeof(tvGuideStrings)/sizeof(tvGuideStrings[0]); valueIndex++)
					{
						if (!strcmp(tvGuideStrings[valueIndex].acsValue, pVal->string.buf))
						{
							sysStat = SYSTEMSTRING_Create((uint8_t *)tvGuideStrings[valueIndex].prefsValue,
									strlen(tvGuideStrings[valueIndex].prefsValue),
									SYSTEMSTRING_ENCODING_UTF8,
									SYSTEMLANG_ISO639_english,
									true,
									&prefsVal);
							break;
						}
					}
					if (SYSTEM_STATUS_IS_OK(sysStat))
					{
						sysStat=PREFS_API_UI_SetPropSystemString(s_uiHandle, PREFS_API_UI_PROPID_SYSTEMSTRING_APPEARANCE, prefsVal);                                            
					}
					(void) FREE_SYSTEMSTRING(&prefsVal);
					sysStat = prefsTryCommit(sysStat, param, "PREFS_API_UI_PROPID_SYSTEMSTRING_APPEARANCE");
					break;
                }
				case PAN_PARAM_E_EPG_ASSETS_VIEW_LIBRARY:
				case PAN_PARAM_E_EPG_ASSETS_VIEW_STORE:
                {
					unsigned int valueIndex;
					SYSTEMSTRING_Handle prefsVal = SYSTEMSTRING_NULL_HANDLE;
					sysStat=PANORAMA_AGENT_STATUS_INVALID_PARAMETERS;
					uint32_t propId = 0U,numParamPrefValues= 0U;
					const PAN_PrefsValue *paramPrefValues = NULL;
					const char* propIdStr=NULL;

					param2PAN_PrefsValue(param, &paramPrefValues, &numParamPrefValues ,&propId, &propIdStr);
					for (valueIndex=0U; valueIndex < numParamPrefValues; valueIndex++)
					{
						if (paramPrefValues[valueIndex].value == pVal->panEnum)
						{
							sysStat = SYSTEMSTRING_Create((uint8_t *)paramPrefValues[valueIndex].valueName,
									strlen(paramPrefValues[valueIndex].valueName),
									SYSTEMSTRING_ENCODING_UTF8,
									SYSTEMLANG_ISO639_english,
									true,
									&prefsVal);
							E_WARN_STAT_RET_PARAM(sysStat,"SYSTEMSTRING_Create");
							break;
						}
					}
					E_WARN_STAT_RET_PARAM(sysStat,"SYSTEMSTRING_Create/didn't found the value");
					if (SYSTEM_STATUS_IS_OK(sysStat))
					{
						sysStat=PREFS_API_UI_SetPropSystemString(s_uiHandle, propId, prefsVal);
						E_WARN_STAT_RET_PARAM(sysStat,"PREFS_API_UI_SetPropSystemString");
					}
					(void) FREE_SYSTEMSTRING(&prefsVal);
					sysStat = prefsTryCommit(sysStat, param, propIdStr);
					break;
                }
			case PAN_PARAM_B_SUBTITLES_ACTIVE :
            case PAN_PARAM_U_EPG_CHANNELBAR_TIMEOUT:
            case PAN_PARAM_B_AV_AUDIO_DESCTIPTION:
            case PAN_PARAM_S_SUBTITLES_TYPE:
            case PAN_PARAM_B_USER_REMINDER:
            case PAN_PARAM_U_EPG_TRANSPARENCY:
            case PAN_PARAM_B_USER_CALLER_ID_NOTIFICATION_FLAG:    
            case PAN_PARAM_S_USER_CHANNEL_LINEUP_FILTER:
				{
					uint32_t                uiVal = 0U;
                    PREFS_API_UI_PropId     propId;
                    if (PAN_PARAM_B_SUBTITLES_ACTIVE==param)
                    {
                        propId=PREFS_API_UI_PROPID_UINT32_SUBTITLE;
					PANOS_LOG_INFO("Enable subtitles?- %d", pVal->boolean);

					if (pVal->boolean)
					{
						uiVal =(uint32_t) PREFS_API_UI_SUBTITLE_ON;
					}
					else
					{
						uiVal = (uint32_t) PREFS_API_UI_SUBTITLE_OFF;
					}

					PANOS_LOG_INFO("Setting subtitles mode to %d", uiVal);
                    }
                    else if (PAN_PARAM_B_AV_AUDIO_DESCTIPTION==param)
                    {
                        propId=PREFS_API_UI_PROPID_UINT32_NARRATIVE;
                        if (pVal->boolean)
                        {
                            uiVal=PREFS_API_UI_NARRATIVE_ON;
                        }
                        else
                        {
                            uiVal=PREFS_API_UI_NARRATIVE_OFF;
                        }
                    }
                    else if (PAN_PARAM_S_SUBTITLES_TYPE==param)
                    {
                        propId=PREFS_API_UI_PROPID_UINT32_SUBTITLE_TYPE;
                        if (!strcmp(pVal->string.buf, SUBTITLES_TYPE_HOH))
                        {
                            uiVal=PREFS_API_UI_SUBTITLE_TYPE_HARD_OF_HEARING;
                        }
                        else
                        {
                            uiVal=PREFS_API_UI_SUBTITLE_TYPE_STANDARD;
                        }
                    }
                    else if (PAN_PARAM_B_USER_REMINDER==param)
                    {
                        propId=PREFS_API_UI_PROPID_UINT32_REMINDER_NOTIFICATION_FLAG;
                        if (pVal->boolean)
                        {
                            uiVal=PREFS_API_UI_REMINDER_NOTIFICATION_FLAG_ON;
                        }
                        else
                        {
                            uiVal=PREFS_API_UI_REMINDER_NOTIFICATION_FLAG_OFF;
                        }
                    }
                    else if (PAN_PARAM_B_USER_CALLER_ID_NOTIFICATION_FLAG==param)
                    {
                        propId=PREFS_API_UI_PROPID_UINT32_CALLER_ID_NOTIFICATION_FLAG;
                        if (pVal->boolean)
                        {
                            uiVal=PREFS_API_UI_CALLER_ID_NOTIFICATION_FLAG_ON;
                        }
                        else
                        {
                            uiVal=PREFS_API_UI_CALLER_ID_NOTIFICATION_FLAG_OFF;
                        }
                    }
                    else if (PAN_PARAM_S_USER_CHANNEL_LINEUP_FILTER == param )
                    {
                        int valIndex;
                        int valSize = sizeof(USER_CHANNEL_LINEUP_FILTER_values)/sizeof(USER_CHANNEL_LINEUP_FILTER_values[0]);
                        propId = PREFS_API_UI_PROPID_UINT32_CHANNEL_LINEUP_FILTER;
                        sysStat = PANORAMA_AGENT_STATUS_FAILURE;
                        for (valIndex=0U; valIndex < valSize; valIndex++)
                        {
                            if (!strcmp(USER_CHANNEL_LINEUP_FILTER_values[valIndex].valueName, pVal->string.buf))
                            {
                                uiVal=USER_CHANNEL_LINEUP_FILTER_values[valIndex].value;
                                sysStat=PANORAMA_AGENT_STATUS_OK;
                                break;
                            }
                        }
                        
                    }
                    else if (PAN_PARAM_U_EPG_TRANSPARENCY==param)
                    {
                        propId=PREFS_API_UI_PROPID_UINT32_TRANSPARENCY_LEVEL;
                        uiVal=pVal->uint32;
                    }
                    else /* if (PAN_PARAM_U_EPG_CHANNELBAR_TIMEOUT==param) */
                    {
                        propId=PREFS_API_UI_PROPID_UINT32_CHANNEL_BAR_TIMEOUT;
                        uiVal = pVal->uint32*1000U;
                    }


			if ( SYSTEM_STATUS_IS_OK(sysStat) )
			{
                            sysStat = PREFS_API_UI_SetPropUint32(s_uiHandle, propId, uiVal);
			    if ( !SYSTEM_STATUS_IS_OK(sysStat) )
                            {
				PANOS_LOG_ERROR("PREFS_API_UI_SetPropUint32() failed: status = 0x%x", sysStat);
				sysStat= PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA;
                            }
			}

					if ( SYSTEM_STATUS_IS_OK(sysStat) )
					{
						sysStat = PREFS_API_Session_CommitTemporary(s_sessionHandle);
						if ( !SYSTEM_STATUS_IS_OK(sysStat) )
						{
							PANOS_LOG_ERROR("PREFS_API_Session_CommitTemporary() failed: status = 0x%x", sysStat);
							sysStat = PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA;
						}
					}

					if ( SYSTEM_STATUS_IS_OK(sysStat) )
					{
						sysStat = PREFS_API_Session_CommitPermanent(s_sessionHandle);
						if ( !SYSTEM_STATUS_IS_OK(sysStat) )
						{
							PANOS_LOG_ERROR("PREFS_API_Session_CommitPermanent() failed: status = 0x%x", sysStat);
							sysStat = PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA;
						}
					}
                    else
                    {
                        sysStatRB = PREFS_API_Session_RollbackChanges(s_sessionHandle);
                        if ( !SYSTEM_STATUS_IS_OK(sysStatRB) )
                        {
                            PANOS_LOG_ERROR("PREFS_API_Session_RollbackChanges() failed: status = 0x%x", sysStatRB);
                        }
                    }
					break;
				}

			case PAN_PARAM_S_SUBTITLE_LANGUAGE :
            case PAN_PARAM_S_AV_AUDIO_LANGUAGE:
            case PAN_PARAM_S_EPG_LANGUAGE:
				{
                    PREFS_API_Lang_PropId   propId;
					SYSTEMLANG_ISO639       iso639Handle = 0U;

                    if (PAN_PARAM_S_SUBTITLE_LANGUAGE==param)
                    {
                        propId=PREFS_API_LANG_PROPID_ISO639_SUBTITLE;
                    }
                    else if (PAN_PARAM_S_AV_AUDIO_LANGUAGE==param)
                    {
                        propId=PREFS_API_LANG_PROPID_ISO639_AUDIO;
                    }
                    else /*if (PAN_PARAM_S_EPG_LANGUAGE==param)*/
                    {
                        propId=PREFS_API_LANG_PROPID_ISO639_UI;
					}

					if (SYSTEM_STATUS_IS_OK(sysStat) )
					{
						PANOS_LOG_INFO("Setting language  = %s", pVal->string.buf);
						sysStat = SYSTEMLANG_MapIso639((uint8_t *)pVal->string.buf, &iso639Handle);

						if ( !SYSTEM_STATUS_IS_OK(sysStat) )
						{
							PANOS_LOG_ERROR("SYSTEMLANG_MapIso639() failed: status = 0x%x", sysStat);
							sysStat= PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA;
						}
					}

					if (SYSTEM_STATUS_IS_OK(sysStat) )
					{
						sysStat = PREFS_API_Lang_SetPropISO639(s_langHandle, propId, iso639Handle);
						PANOS_LOG_INFO("Setting language iso_handle = %d", iso639Handle);
						if ( !SYSTEM_STATUS_IS_OK(sysStat) )
						{
							PANOS_LOG_ERROR("PREFS_API_Lang_GetPropISO639() failed: status = 0x%x", sysStat);
							sysStat= PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA;
						}
					}
					if ( SYSTEM_STATUS_IS_OK(sysStat) )
					{
						sysStat = PREFS_API_Session_CommitTemporary(s_sessionHandle);
						if ( !SYSTEM_STATUS_IS_OK(sysStat) )
						{
							PANOS_LOG_ERROR("PREFS_API_Session_CommitTemporary() failed: status = 0x%x", sysStat);
							sysStat = PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA;
						}
					}

					if ( SYSTEM_STATUS_IS_OK(sysStat) )
					{
						sysStat = PREFS_API_Session_CommitPermanent(s_sessionHandle);
						if ( !SYSTEM_STATUS_IS_OK(sysStat) )
						{
							PANOS_LOG_ERROR("PREFS_API_Session_CommitPermanent() failed: status = 0x%x", sysStat);
							sysStat = PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA;
						}
					}
                    else
                    {
                        sysStatRB = PREFS_API_Session_RollbackChanges(s_sessionHandle);
                        if ( !SYSTEM_STATUS_IS_OK(sysStatRB) )
                        {
                            PANOS_LOG_ERROR("PREFS_API_Session_RollbackChanges() failed: status = 0x%x", sysStatRB);
                        }
                    }
					break;
				}

			case PAN_PARAM_U_PVR_SETTINGS_RECORD_SGT :
			case PAN_PARAM_U_PVR_SETTINGS_RECORD_EGT :
			case PAN_PARAM_B_PVR_SETTINGS_RECORD_AUTO_SGT :
			case PAN_PARAM_B_PVR_SETTINGS_RECORD_AUTO_EGT :
            case PAN_PARAM_S_PVR_SETTINGS_SERIES_BOOKING:
            case PAN_PARAM_U_PVR_SETTINGS_MAX_APRS:
            case PAN_PARAM_E_PVR_SETTINGS_DISK_MANAGEMENT:
            case PAN_PARAM_B_USER_MASTER_PERSONALIZATION:
            case PAN_PARAM_S_USER_SKIP_FORWARD_MODE:
            case PAN_PARAM_U_USER_SKIP_FORWARD_TIME:
            case PAN_PARAM_S_USER_SKIP_BACKWARD_MODE:
            case PAN_PARAM_U_USER_SKIP_BACKWARD_TIME:
            case PAN_PARAM_B_PVR_SETTINGS_SERIES_BOOKING_BOOK_FIRST_RUN:
            case PAN_PARAM_B_USER_EXTEND_LIVE_RECORDING_ACTIVE:
            case PAN_PARAM_U_USER_MAXIMUM_LATE_RECORDING_START:            
            case PAN_PARAM_U_USER_MAXIMUM_RECORDING_SEARCH:

				{
					PREFS_API_Record_PropId recPropId= PREFS_API_RECORD_PROPID_UNDEF;
					uint32_t tempVal = 0U;

					switch(param)
					{
						case PAN_PARAM_U_PVR_SETTINGS_RECORD_SGT:
							recPropId = PREFS_API_RECORD_PROPID_UINT32_START_GUARD_TIME;
							tempVal = pVal->uint32;
							break;
						case PAN_PARAM_U_PVR_SETTINGS_RECORD_EGT:
							recPropId = PREFS_API_RECORD_PROPID_UINT32_END_GUARD_TIME;
							tempVal = pVal->uint32;
							break;
						case PAN_PARAM_B_PVR_SETTINGS_RECORD_AUTO_SGT:
							recPropId = PREFS_API_RECORD_PROPID_UINT32_AUTO_START_GUARD_TIME;
							if (false == pVal->boolean)
							{
								tempVal=(unsigned)PREFS_API_RECORD_AUTO_START_GUARD_TIME_OFF;
							}
							else
							{
								tempVal=(unsigned)PREFS_API_RECORD_AUTO_START_GUARD_TIME_ON;
							}
							break;
						case PAN_PARAM_B_PVR_SETTINGS_RECORD_AUTO_EGT:
							recPropId = PREFS_API_RECORD_PROPID_UINT32_AUTO_END_GUARD_TIME;
							if (false == pVal->boolean)
							{
								tempVal=(unsigned)PREFS_API_RECORD_AUTO_END_GUARD_TIME_OFF;
							}
							else
							{
								tempVal=(unsigned)PREFS_API_RECORD_AUTO_END_GUARD_TIME_ON;
							}
							break;
                        case PAN_PARAM_S_PVR_SETTINGS_SERIES_BOOKING:
                            recPropId = PREFS_API_RECORD_PROPID_UINT32_SINGLE_CHANNEL_SERIES_BOOKING_FLAG;
                            if (!strcmp(pVal->string.buf,STRING_SERIES_SINGLE_CHANNEL))
                            {
                                tempVal = PREFS_API_RECORD_SINGLE_CHANNEL_SERIES_BOOKING_FLAG_ON;
                            }
                            else if (!strcmp(pVal->string.buf,STRING_SERIES_ACROSS_CHANNEL))
                            {
                                tempVal = PREFS_API_RECORD_SINGLE_CHANNEL_SERIES_BOOKING_FLAG_OFF;
                            }
                            else
                            {
                                PANOS_LOG_WARN("Unknown tv series recording option %s", pVal->string.buf);
                                sysStat=PANORAMA_AGENT_STATUS_INVALID_PARAMETERS;
                            }
                            break;
                        case PAN_PARAM_U_PVR_SETTINGS_MAX_APRS:
                            recPropId = PREFS_API_RECORD_PROPID_UINT32_NUMBER_OF_DAILY_ARR;
                            tempVal=pVal->uint32;
                            break;
                        case PAN_PARAM_U_USER_MAXIMUM_LATE_RECORDING_START:            
                        {
                            recPropId = PREFS_API_RECORD_PROPID_UINT32_MAX_LATE_RECORDING_START;
                            tempVal = pVal->uint32;
                            break;
                        }    
                        case PAN_PARAM_U_USER_MAXIMUM_RECORDING_SEARCH:
                        {
                            recPropId = PREFS_API_RECORD_PROPID_UINT32_MAX_DAILY_RECORDINGS_PER_SAVED_SEARCH;
                            tempVal = pVal->uint32;
                            break;
                        }    
                        case PAN_PARAM_E_PVR_SETTINGS_DISK_MANAGEMENT:
                            recPropId = PREFS_API_RECORD_PROPID_UINT32_DELETION_MODES;
                            if (pVal->panEnum==PAN_ENUM_PVRSettings_DiskManagement_AUTOMATIC)
                            {
                                tempVal=PREFS_API_RECORD_DELETION_MODES_AUTOMATIC;
                            }
                            else if (pVal->panEnum==PAN_ENUM_PVRSettings_DiskManagement_WARNING)
                            {
                                tempVal=PREFS_API_RECORD_DELETION_MODES_WARNING;
                            }
                            else if (pVal->panEnum==PAN_ENUM_PVRSettings_DiskManagement_MANUAL)
                            {
                                tempVal=PREFS_API_RECORD_DELETION_MODES_MANUAL;
                            }
                            else
                            {
                                PANOS_LOG_WARN("Unknown disk management option %s", pVal->string.buf);
                                sysStat=PANORAMA_AGENT_STATUS_INVALID_PARAMETERS;
                            }
                            break;
                        case PAN_PARAM_B_USER_MASTER_PERSONALIZATION:
                            recPropId = PREFS_API_RECORD_PROPID_UINT32_MASTER_PERSONALIZATION_FLAG;
                            if (false == pVal->boolean)
                            {
                                tempVal=PREFS_API_RECORD_MASTER_PERSONALIZATION_FLAG_DISABLED;
                            }
                            else
                            {
                                tempVal=PREFS_API_RECORD_MASTER_PERSONALIZATION_FLAG_ENABLED;
                            }
                            break;
                        case PAN_PARAM_B_PVR_SETTINGS_SERIES_BOOKING_BOOK_FIRST_RUN:
                        {
                            recPropId = PREFS_API_RECORD_PROPID_UINT32_NEW_EPISODE_SERIES_BOOKING_FLAG;
                            if (true == pVal->boolean)
                            {
                                tempVal=PREFS_API_RECORD_NEW_EPISODE_SERIES_BOOKING_FLAG_NEW;
                            }
                            else
                            {
                                tempVal=PREFS_API_RECORD_NEW_EPISODE_SERIES_BOOKING_FLAG_ALL;
                            }
                            break;
                        }
                        case PAN_PARAM_B_USER_EXTEND_LIVE_RECORDING_ACTIVE:
                        {
                            recPropId = PREFS_API_RECORD_PROPID_UINT32_EXTEND_LIVE_RECORDING_FLAG;
                            if (true == pVal->boolean)
                            {
                                tempVal=PREFS_API_RECORD_EXTEND_LIVE_RECORDING_FLAG_ENABLED;
                            }
                            else
                            {
                                tempVal=PREFS_API_RECORD_EXTEND_LIVE_RECORDING_FLAG_DISABLED;
                            }
                            break;
                        }

                        case PAN_PARAM_S_USER_SKIP_BACKWARD_MODE:
                        {
                            recPropId = PREFS_API_RECORD_PROPID_UINT32_SKIP_BACKWARD_MODE;
                            if (!strcmp(pVal->string.buf, STRING_SKIP_BACKWARD_MARKER))
                            {
                                tempVal=PREFS_API_RECORD_SKIP_MODE_BY_MARKER;
                            }
                            else if (!strcmp(pVal->string.buf, STRING_SKIP_BACKWARD_TIME))
                            {
                                tempVal = PREFS_API_RECORD_SKIP_MODE_BY_TIME;
                            }
                            else
                            {
                                sysStat=PANORAMA_AGENT_STATUS_INVALID_PARAMETERS;
                            }
                            break; 
                        }
                        case  PAN_PARAM_U_USER_SKIP_BACKWARD_TIME:  
                        {
                             recPropId = PREFS_API_RECORD_PROPID_UINT32_SKIP_BACKWARD_TIME;
                             tempVal = pVal->uint32;
                             break;
                        }
                        case PAN_PARAM_S_USER_SKIP_FORWARD_MODE:
                        {
                            recPropId = PREFS_API_RECORD_PROPID_UINT32_SKIP_FORWARD_MODE;
                            if (!strcmp(pVal->string.buf, STRING_SKIP_FORWARD_MARKER))
                            {
                                tempVal=PREFS_API_RECORD_SKIP_MODE_BY_MARKER;
                            }
                            else if (!strcmp(pVal->string.buf, STRING_SKIP_BACKWARD_TIME))
                            {
                                tempVal=PREFS_API_RECORD_SKIP_MODE_BY_TIME;
                            }
                            else
                            {
                                sysStat=PANORAMA_AGENT_STATUS_INVALID_PARAMETERS;
                            }
                            break;
                               
                        }
                        case  PAN_PARAM_U_USER_SKIP_FORWARD_TIME:  
                        {
                             recPropId = PREFS_API_RECORD_PROPID_UINT32_SKIP_FORWARD_TIME;
                             tempVal = pVal->uint32;
                             break;
                        }
                        default: break;
                   }


			if (SYSTEM_STATUS_IS_OK(sysStat) )
			{
                            sysStat = PREFS_API_Record_SetPropUint32(s_recHandle, recPropId, tempVal);
			    if ( !SYSTEM_STATUS_IS_OK(sysStat) )
                            {
				PANOS_LOG_ERROR("PREFS_API_Record_SetPropUint32() failed: status = 0x%x", sysStat);
				sysStat = PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA;
			    }
                    }
                    if ( SYSTEM_STATUS_IS_OK(sysStat) )
                    {
                        sysStat = PREFS_API_Session_CommitTemporary(s_sessionHandle);
                        if ( !SYSTEM_STATUS_IS_OK(sysStat) )
                        {
                            PANOS_LOG_ERROR("PREFS_API_Session_CommitTemporary() failed: status = 0x%x", sysStat);
                            sysStat =PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA;
                        }
                    }

                    if ( SYSTEM_STATUS_IS_OK(sysStat) )
                    {
                        sysStat = PREFS_API_Session_CommitPermanent(s_sessionHandle);
                        if ( !SYSTEM_STATUS_IS_OK(sysStat) )
                        {
                            PANOS_LOG_ERROR("PREFS_API_Session_CommitPermanent() failed: status = 0x%x", sysStat);
                            sysStat = PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA;
                        }
                    }
                    else
                    {
                        sysStatRB = PREFS_API_Session_RollbackChanges(s_sessionHandle);
                        if ( !SYSTEM_STATUS_IS_OK(sysStatRB) )
                        {
                            PANOS_LOG_ERROR("PREFS_API_Session_RollbackChanges() failed: status = 0x%x", sysStatRB);
                        }
                    }
					break;
				}
            case PAN_PARAM_B_USER_STARTUP_PROTECT:
            case PAN_PARAM_B_USER_USE_MPIN_FOR_SUBSCRIPTION_PURCHASE:
            case PAN_PARAM_U_USER_PARENTAL_CONTROL_LEVEL:
            case PAN_PARAM_B_USER_HIDE_ADULT_TITLES:
			case PAN_PARAM_B_USER_PROTECT_VOD_PURCHASE_WITH_PIN:
			case PAN_PARAM_U_USER_PARENTAL_PIN:
			case PAN_PARAM_U_USER_PURCHASE_PIN:
               {
                    PREFS_API_CA_PropId propId;
                    uint32_t tempVal;
                    if (PAN_PARAM_B_USER_STARTUP_PROTECT==param)
                    {
                        propId=PREFS_API_CA_PROPID_UINT32_STARTUP_PIN;
                        tempVal=pVal->boolean ? PREFS_API_CA_PIN_ENABLED : PREFS_API_CA_PIN_DISABLED;
                    }
                    else if (PAN_PARAM_U_USER_PARENTAL_CONTROL_LEVEL==param)
                    {
                        propId=PREFS_API_CA_PROPID_UINT32_USER_RATING;
                        tempVal=pVal->uint32;
                    }
                    else if (PAN_PARAM_B_USER_HIDE_ADULT_TITLES==param)
                    {
                        propId=PREFS_API_CA_PROPID_UINT32_HIDE_ADULT_TEXT;
                        tempVal=pVal->boolean ? PREFS_API_CA_HIDE_ADULT_TEXT_ENABLED : PREFS_API_CA_HIDE_ADULT_TEXT_DISABLED;
                    }
                    else if (PAN_PARAM_B_USER_PROTECT_VOD_PURCHASE_WITH_PIN==param)
                    {
                        propId=PREFS_API_CA_PROPID_UINT32_ON_DEMAND_BUYING_PIN;
                        tempVal=pVal->boolean ? PREFS_API_CA_ON_DEMAND_BUYING_PIN_ENABLED : PREFS_API_CA_ON_DEMAND_BUYING_PIN_DISABLED;
                    }

                    else if (PAN_PARAM_B_USER_USE_MPIN_FOR_SUBSCRIPTION_PURCHASE==param)
                    {
                        propId=PREFS_API_CA_PROPID_UINT32_SUBSCRIPTION_BUYING_PIN;
                        tempVal=pVal->boolean ? PREFS_API_CA_PIN_ENABLED : PREFS_API_CA_PIN_DISABLED;
                    }
					else if (PAN_PARAM_U_USER_PARENTAL_PIN==param)
                    {
                        propId=PREFS_API_CA_PROPID_UINT32_MASTER_PIN;
                        tempVal=pVal->uint32;						
                    }
					else /*if (PAN_PARAM_U_USER_PURCHASE_PIN==param)*/
                    {
                        propId=PREFS_API_CA_PROPID_UINT32_BUYING_PIN;
                        tempVal=pVal->uint32;
                    }

                    sysStat = PREFS_API_CA_SetPropUint32(s_caHandle, propId, tempVal);
                    if ( SYSTEM_STATUS_IS_OK(sysStat) )
                    {
                        sysStat = PREFS_API_Session_CommitTemporary(s_sessionHandle);
                        if ( !SYSTEM_STATUS_IS_OK(sysStat) )
                        {
                            PANOS_LOG_ERROR("PREFS_API_Session_CommitTemporary() failed: status = 0x%x", sysStat);
                            sysStat =PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA;
                        }
                    }

                    if ( SYSTEM_STATUS_IS_OK(sysStat) )
                    {
                        sysStat = PREFS_API_Session_CommitPermanent(s_sessionHandle);
                        if ( !SYSTEM_STATUS_IS_OK(sysStat) )
                        {
                            PANOS_LOG_ERROR("PREFS_API_Session_CommitPermanent() failed: status = 0x%x", sysStat);
                            sysStat = PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA;
                        }
                    }
                    else
                    {
                        sysStatRB = PREFS_API_Session_RollbackChanges(s_sessionHandle);
                        if ( !SYSTEM_STATUS_IS_OK(sysStatRB) )
                        {
                            PANOS_LOG_ERROR("PREFS_API_Session_RollbackChanges() failed: status = 0x%x", sysStatRB);
                        }
                    }
                    break;
                }
            case PAN_PARAM_S_USER_PROFILE_NAME:
            case PAN_PARAM_S_FRIENDLY_NAME:
                {
                    SYSTEMSTRING_Handle name;
                    SYSTEM_STATUS sysStatCreate = SYSTEMSTRING_Create((uint8_t *)pVal->string.buf,
                                                  strlen(pVal->string.buf),
                                                  SYSTEMSTRING_ENCODING_UTF8,
                                                  SYSTEMLANG_ISO639_english,
                                                  true,
                                                  &name);
                    sysStat = sysStatCreate;
                    if (SYSTEM_STATUS_IS_OK(sysStat))
                    {
                        if (PAN_PARAM_S_USER_PROFILE_NAME == param)
                        {
                            sysStat=PREFS_API_Account_SetPropSystemString(s_accountHandle,
                                        PREFS_API_ACCOUNT_PROPID_SYSTEMSTRING_NAME,
                                        name);
                        }
                        else /*PAN_PARAM_S_FRIENDLY_NAME*/
                        {
                            sysStat=PREFS_API_TERMINAL_SetPropSystemString(s_l_terminal_handle,
                                        PREFS_API_TERMINAL_PROPID_SYSTEMSTRING_FRIENDLY_NAME,
                                        name);
                        }
                    }
                    if ( SYSTEM_STATUS_IS_OK(sysStat) )
                    {
                        sysStat = PREFS_API_Session_CommitTemporary(s_sessionHandle);
                        if ( !SYSTEM_STATUS_IS_OK(sysStat) )
                        {
                            PANOS_LOG_ERROR("PREFS_API_Session_CommitTemporary() failed: status = 0x%x", sysStat);
                            sysStat =PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA;
                        }
                    }

                    if ( SYSTEM_STATUS_IS_OK(sysStat) )
                    {
                        sysStat = PREFS_API_Session_CommitPermanent(s_sessionHandle);
                        if ( !SYSTEM_STATUS_IS_OK(sysStat) )
                        {
                            PANOS_LOG_ERROR("PREFS_API_Session_CommitPermanent() failed: status = 0x%x", sysStat);
                            sysStat = PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA;
                        }
                    }
                    else
                    {
                        sysStatRB = PREFS_API_Session_RollbackChanges(s_sessionHandle);
                        if ( !SYSTEM_STATUS_IS_OK(sysStatRB) )
                        {
                            PANOS_LOG_ERROR("PREFS_API_Session_RollbackChanges() failed: status = 0x%x", sysStatRB);
                        }
                    }
                    if (SYSTEM_STATUS_IS_OK(sysStatCreate))
		    {
		      sysStat = FREE_SYSTEMSTRING(&name);
                    }
                    break;
                }
            case PAN_PARAM_B_USER_APP_MESSAGES:
                {
                    PREFS_API_ACCOUNT_PropId propId;
                    uint32_t tempVal;
                        propId=PREFS_API_ACCOUNT_PROPID_UINT32_WIDGET_NOTIFICATION_FLAG;
                        tempVal=pVal->boolean ? PREFS_API_ACCOUNT_WIDGET_NOTIFICATION_FLAG_ON :
                                                PREFS_API_ACCOUNT_WIDGET_NOTIFICATION_FLAG_OFF;
                    sysStat = PREFS_API_Account_SetPropUint32(s_accountHandle, propId, tempVal);
                    if ( SYSTEM_STATUS_IS_OK(sysStat) )
                    {
                        sysStat = PREFS_API_Session_CommitTemporary(s_sessionHandle);
                        if ( !SYSTEM_STATUS_IS_OK(sysStat) )
                        {
                            PANOS_LOG_ERROR("PREFS_API_Session_CommitTemporary() failed: status = 0x%x", sysStat);
                            sysStat =PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA;
                        }
                    }

                    if ( SYSTEM_STATUS_IS_OK(sysStat) )
                    {
                        sysStat = PREFS_API_Session_CommitPermanent(s_sessionHandle);
                        if ( !SYSTEM_STATUS_IS_OK(sysStat) )
                        {
                            PANOS_LOG_ERROR("PREFS_API_Session_CommitPermanent() failed: status = 0x%x", sysStat);
                            sysStat = PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA;
                        }
                    }
                    else
                    {
                        sysStatRB = PREFS_API_Session_RollbackChanges(s_sessionHandle);
                        if ( !SYSTEM_STATUS_IS_OK(sysStatRB) )
                        {
                            PANOS_LOG_ERROR("PREFS_API_Session_RollbackChanges() failed: status = 0x%x", sysStatRB);
                        }
                    }
                    break;
                }
            case PAN_PARAM_S_AV_ANALOG_AUDIO_OUTPUT:
            case PAN_PARAM_S_AV_MAIN_VIDEO_OUTPUT:
            case PAN_PARAM_S_AV_HDMI_AUDIO_OUTPUT:
            case PAN_PARAM_S_AV_HDMI_AUDIO_DOLBY:
            case PAN_PARAM_S_AV_DIGITAL_AUDIO_DOLBY:
            case PAN_PARAM_S_AV_HDMI_RESOLUTION:
            case PAN_PARAM_S_AV_SCART_AV_CONTROL:
            case PAN_PARAM_S_AV_SPDIF_OUTPUT:
            case PAN_PARAM_S_AV_SPDIF_DOLBY:
            case PAN_PARAM_S_AV_3D_MODE:
            case PAN_PARAM_S_USER_AUDO_STBY_MODE:
            case PAN_PARAM_U_USER_INACTIVE_BEFORE_STBY:
            case PAN_PARAM_U_AV_SPDIF_DELAY:
            case PAN_PARAM_U_AV_HDMI_DELAY:
            case PAN_PARAM_U_USER_VFD_LIMINOSITY:
            case PAN_PARAM_S_AV_COMPONENT_RESOLUTION:    
            case PAN_PARAM_S_AV_PICTURE_TRANSFORM_TO_4_3:
            case PAN_PARAM_S_AV_PICTURE_TRANSFORM_TO_16_9:
            case PAN_PARAM_S_AV_SD_ASPECT_RATIO:
			case PAN_PARAM_S_AV_HDMI_COLOR_MODE:

                {
                    unsigned int paramIndex = 0U;
                    unsigned int valueIndex;
                    uint32_t prefsVal = 0U;
                    sysStat=PANORAMA_AGENT_STATUS_INVALID_PARAMETERS;
                    while (prefParams[paramIndex].param!=param)
                    {
                        paramIndex++;
                    }
                    if (prefParams[paramIndex].dataType==PAN_DATATYPE_uint32)
                    {
                        prefsVal=pVal->uint32;
                        sysStat=PANORAMA_AGENT_STATUS_OK;
                    }
                    else
                    {
                        for (valueIndex=0U; valueIndex < prefParams[paramIndex].numValues; valueIndex++)
                        {
                            if (!strcmp(prefParams[paramIndex].values[valueIndex].valueName, pVal->string.buf))
                            {
                                prefsVal=prefParams[paramIndex].values[valueIndex].value;
                                sysStat=PANORAMA_AGENT_STATUS_OK;
                                break;
                            }
                        }
                    }

                    if (sysStat==PANORAMA_AGENT_STATUS_OK)
                    {
						/* - do the change */
                        sysStat=PREFS_API_TERMINAL_SetPropUint32(s_l_terminal_handle,
                                                                prefParams[paramIndex].prop,
                                                                prefsVal);
						/* - commit/rollback changes */
                        if ( SYSTEM_STATUS_IS_OK(sysStat) )
                        {
                            sysStat = PREFS_API_Session_CommitTemporary(s_sessionHandle);
                            if ( !SYSTEM_STATUS_IS_OK(sysStat) )
                            {
                                PANOS_LOG_ERROR("PREFS_API_Session_CommitTemporary() failed: status = 0x%x", sysStat);
                                sysStat =PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA;
                            }
                        }

                        if ( SYSTEM_STATUS_IS_OK(sysStat) )
                        {
                            sysStat = PREFS_API_Session_CommitPermanent(s_sessionHandle);
                            if ( !SYSTEM_STATUS_IS_OK(sysStat) )
                            {
                                PANOS_LOG_ERROR("PREFS_API_Session_CommitPermanent() failed: status = 0x%x", sysStat);
                                sysStat = PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA;
                            }
                        }
                        else
                        {
                            sysStatRB = PREFS_API_Session_RollbackChanges(s_sessionHandle);
                            if ( !SYSTEM_STATUS_IS_OK(sysStat) )
                            {
                                PANOS_LOG_ERROR("PREFS_API_Session_RollbackChanges() failed: status = 0x%x", sysStatRB);
                            }
                        }
                    }
                    break;
                }
			case PAN_PARAM_S_USER_DEFAULT_STBY_MODE:
			{
				uint32_t prefsVal = 0U;
				unsigned int valueIndex;
				sysStat=PANORAMA_AGENT_STATUS_FAILURE;
				for (valueIndex=0U; valueIndex < ARRAY_SIZE(USER_DEFAULT_STBY_MODE_values); valueIndex++)
				{
					if (!strcmp(USER_DEFAULT_STBY_MODE_values[valueIndex].valueName, pVal->string.buf))
					{
                                            prefsVal=USER_DEFAULT_STBY_MODE_values[valueIndex].value;
					    sysStat=PANORAMA_AGENT_STATUS_OK;
					    break;
					}
				}
				if (sysStat==PANORAMA_AGENT_STATUS_OK)
                                {
				    /* - do the change */
                                    sysStat=PREFS_API_TERMINAL_SetPropUint32(s_l_terminal_handle,
                                                                PREFS_API_TERMINAL_PROPID_UINT32_DEFAULT_STANDBY,
                                                                prefsVal);
                                }
				    /* - commit/rollback changes */
                                if ( SYSTEM_STATUS_IS_OK(sysStat) )
                                {
                                    sysStat = PREFS_API_Session_CommitTemporary(s_sessionHandle);
                                    if ( !SYSTEM_STATUS_IS_OK(sysStat) )
                                    {
                                        PANOS_LOG_ERROR("PREFS_API_Session_CommitTemporary() failed: status = 0x%x", sysStat);
                                        sysStat =PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA;
                                    }
                                }

                                if ( SYSTEM_STATUS_IS_OK(sysStat) )
                                {
                                    sysStat = PREFS_API_Session_CommitPermanent(s_sessionHandle);
                                    if ( !SYSTEM_STATUS_IS_OK(sysStat) )
                                    {
                                        PANOS_LOG_ERROR("PREFS_API_Session_CommitPermanent() failed: status = 0x%x", sysStat);
                                        sysStat = PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA;
                                    }
                                }
                                else
                                {
                                    sysStatRB = PREFS_API_Session_RollbackChanges(s_sessionHandle);
                                    if ( !SYSTEM_STATUS_IS_OK(sysStat) )
                                    {
                                        PANOS_LOG_ERROR("PREFS_API_Session_RollbackChanges() failed: status = 0x%x", sysStatRB);
                                    }
                                }
                        
				break;
				}
			case PAN_PARAM_S_USER_STBY_WINDOW:
				{
					int i=0;
					uint32_t prefRetArr[4];
					uint32_t prefPropArr[] = {
					PREFS_API_TERMINAL_PROPID_UINT32_POWER_SAVE_START_PERIOD1_HOURS,
					PREFS_API_TERMINAL_PROPID_UINT32_POWER_SAVE_START_PERIOD1_MINUTES,
					PREFS_API_TERMINAL_PROPID_UINT32_POWER_SAVE_END_PERIOD1_HOURS,
					PREFS_API_TERMINAL_PROPID_UINT32_POWER_SAVE_END_PERIOD1_MINUTES};

					i = sscanf(pVal->string.buf,"%02d:%02d-%02d:%02d",&prefRetArr[0],&prefRetArr[1],&prefRetArr[2],&prefRetArr[3]);
					sysStat = (i==4)? PANORAMA_AGENT_STATUS_OK : PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA;
					if ( !SYSTEM_STATUS_IS_OK(sysStat) )
					{
						PANOS_LOG_ERROR("sscanf() failed: string=%s, i=%d, a[0]=%d,a[1]=%d,a[2]=%d,a[3]=%d", pVal->string.buf,i,prefRetArr[0],prefRetArr[1],prefRetArr[2],prefRetArr[3]);
						sysStat = PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA;
					}
					if (SYSTEM_STATUS_IS_OK(sysStat))
                    {
						/* - do the change */
						for (i=0; (i<4) && SYSTEM_STATUS_IS_OK(sysStat) ; ++i)
						{
							sysStat = PREFS_API_TERMINAL_SetPropUint32(s_l_terminal_handle, prefPropArr[i], prefRetArr[i]);
							if ( !SYSTEM_STATUS_IS_OK(sysStat) )
                            {
                                PANOS_LOG_ERROR("PREFS_API_TERMINAL_SetPropUint32() failed: status = 0x%x, i=%d", sysStat, i);
                                sysStat = PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA;
                            }
						}

                        if ( SYSTEM_STATUS_IS_OK(sysStat) )
                        {
							/* - commit/rollback changes */
                            sysStat = PREFS_API_Session_CommitTemporary(s_sessionHandle);
                            if ( !SYSTEM_STATUS_IS_OK(sysStat) )
                            {
                                PANOS_LOG_ERROR("PREFS_API_Session_CommitTemporary() failed: status = 0x%x", sysStat);
                                sysStat =PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA;
                            }
                        }

                        if ( SYSTEM_STATUS_IS_OK(sysStat) )
                        {
                            sysStat = PREFS_API_Session_CommitPermanent(s_sessionHandle);
                            if ( !SYSTEM_STATUS_IS_OK(sysStat) )
                            {
                                PANOS_LOG_ERROR("PREFS_API_Session_CommitPermanent() failed: status = 0x%x", sysStat);
                                sysStat = PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA;
                            }
                        }
                        else
                        {
                            sysStatRB = PREFS_API_Session_RollbackChanges(s_sessionHandle);
                            if ( !SYSTEM_STATUS_IS_OK(sysStatRB) )
                            {
                                PANOS_LOG_ERROR("PREFS_API_Session_RollbackChanges() failed: status = 0x%x", sysStatRB);
                            }
                        }
					}
					break;
				}
			case PAN_PARAM_E_HDMI_CURRENT_RESOLUTION :
				{
					uint32_t hdmi_resolution =0U;
					switch(pVal->panEnum)
					{
						case PAN_ENUM_HDMI_CurrentResolution_576p: hdmi_resolution=PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_576P; break;
						case PAN_ENUM_HDMI_CurrentResolution_720p: hdmi_resolution=PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_720P; break;
						case PAN_ENUM_HDMI_CurrentResolution_1080p: hdmi_resolution=PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_1080P; break;
						case PAN_ENUM_HDMI_CurrentResolution_1080i: hdmi_resolution=PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_1080I; break;
						default:
							E_VALUE_UNKNOWN_U(sysStat, pVal->panEnum); break;
					}
					if ( SYSTEM_STATUS_IS_OK(sysStat) )
					{
						sysStat = PREFS_API_TERMINAL_SetPropUint32(s_l_terminal_handle,PREFS_API_TERMINAL_PROPID_UINT32_HD_RESOLUTION,hdmi_resolution);
						if ( !SYSTEM_STATUS_IS_OK(sysStat) )
						{
							PANOS_LOG_ERROR("PREFS_API_TERMINAL_GetPropUint32() failed: status = 0x%x", sysStat);
							sysStat= PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA;
						}
					}

					if ( SYSTEM_STATUS_IS_OK(sysStat) )
					{
						sysStat = PREFS_API_Session_CommitTemporary(s_sessionHandle);
						if ( !SYSTEM_STATUS_IS_OK(sysStat) )
						{
							PANOS_LOG_ERROR("PREFS_API_Session_CommitTemporary() failed: status = 0x%x", sysStat);
							sysStat =PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA;
						}
					}

					if ( SYSTEM_STATUS_IS_OK(sysStat) )
					{
						sysStat = PREFS_API_Session_CommitPermanent(s_sessionHandle);
						if ( !SYSTEM_STATUS_IS_OK(sysStat) )
						{
							PANOS_LOG_ERROR("PREFS_API_Session_CommitPermanent() failed: status = 0x%x", sysStat);
							sysStat = PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA;
						}
					}
                    else
                    {
                        sysStatRB = PREFS_API_Session_RollbackChanges(s_sessionHandle);
                        if ( !SYSTEM_STATUS_IS_OK(sysStatRB) )
                        {
                            PANOS_LOG_ERROR("PREFS_API_Session_RollbackChanges() failed: status = 0x%x", sysStatRB);
                        }
                    }
					break;
				}
			case PAN_PARAM_S_AV_SCART_TV_FORMAT:
		{

			uint32_t video_format = 0U;


			if (SYSTEM_STATUS_IS_OK(sysStat) )
			{
				if (strcmp(pVal->string.buf,video_format_string[INDEX_VIDEO_FORMAT_RGB])==0 )
				{
					video_format= PREFS_API_TERMINAL_VALUE_VIDEO_OUTPUT_RGB;
				}
				else if (strcmp(pVal->string.buf,video_format_string[INDEX_VIDEO_FORMAT_YUV])==0 )
				{
					video_format= PREFS_API_TERMINAL_VALUE_VIDEO_OUTPUT_YUV;
				}
				else if (strcmp(pVal->string.buf,video_format_string[INDEX_VIDEO_FORMAT_CVBS])==0 )
				{
					video_format= PREFS_API_TERMINAL_VALUE_VIDEO_OUTPUT_CVBS;
				}
				else if (strcmp(pVal->string.buf,video_format_string[INDEX_VIDEO_FORMAT_YC])==0 )
				{
					video_format= PREFS_API_TERMINAL_VALUE_VIDEO_OUTPUT_YC;
				}
				else
				{
					sysStat = PANORAMA_AGENT_STATUS_FAILURE;
					PANOS_LOG_ERROR("Invalid scart tv video format %s ", pVal->string.buf);

				}
			}
			if (SYSTEM_STATUS_IS_OK(sysStat) )
			{
				sysStat = PREFS_API_TERMINAL_SetPropUint32(s_l_terminal_handle, PREFS_API_TERMINAL_PROPID_UINT32_VIDEO_OUTPUT, video_format);
				if ( !SYSTEM_STATUS_IS_OK(sysStat) )
				{
					PANOS_LOG_ERROR("PREFS_API_TERMINAL_SetPropUint32() failed: status = 0x%x", sysStat);
					sysStat = PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA;
				}
			}

			if (SYSTEM_STATUS_IS_OK(sysStat) )
			{
				sysStat = PREFS_API_Session_CommitTemporary(s_sessionHandle);
				if ( !SYSTEM_STATUS_IS_OK(sysStat) )
				{
					PANOS_LOG_ERROR("PREFS_API_Session_CommitTemporary() failed: status = 0x%x", sysStat);
					sysStat = PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA;
				}
			}

			if (SYSTEM_STATUS_IS_OK(sysStat) )
			{
				sysStat = PREFS_API_Session_CommitPermanent(s_sessionHandle);
				if ( !SYSTEM_STATUS_IS_OK(sysStat) )
				{
					PANOS_LOG_ERROR("PREFS_API_Session_CommitPermanent() failed: status = 0x%x", sysStat);
					sysStat = PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA;
				}
			}
            else
            {
                sysStatRB = PREFS_API_Session_RollbackChanges(s_sessionHandle);
                if ( !SYSTEM_STATUS_IS_OK(sysStatRB) )
                {
                    PANOS_LOG_ERROR("PREFS_API_Session_RollbackChanges() failed: status = 0x%x", sysStatRB);
                }
            }
			break;
		}
		
			default:
			sysStat= PANORAMA_AGENT_STATUS_INVALID_PARAMETERS;
			PANOS_LOG_ERROR("Cannot set param, not found, param=%d", param);
			break;
		}

		PANORAMA_MWF_DIAG_EXIT(sysStat);

		PANORAMA_MWF_CONVERT_PAN_STATUS(&sysStat);
		if (sysStat== PANMW_STAT_OK)
		{
			PANMW_M2P_SetParam_Response(reqH);
		}
		else
		{
			PANMW_M2P_Failure_Response(reqH, sysStat);
		}

		return sysStat;
#endif
	}

	/*===========================================================================*/
	/*
	   Notifications on Value Change. The protocol looks like this:
	   +-----+                                        +-------+
	   | PAN |                                        |  MW   |
	   +-----+                                        +-------+
	   |                                               |
	   |  PANMW_P2M_EnableValChangeNotification        |
	   |---------------------------------------------->|
	   [... when value changes]
	   |        PANMW_M2P_NotifyValChanged             |
	   |<----------------------------------------------|
	   [... when value changes, again]
	   |        PANMW_M2P_NotifyValChanged             |
	   |<----------------------------------------------|
	   [... when value change not required anymore]
	   |  PANMW_P2M_DisableValChangeNotification       |
	   |---------------------------------------------->|
	 */

	/*===========================================================================*/
	/**  @brief Enables notifications on changes of the value of given param
	 *
	 *  @param[in] param: parameter
	 *  @param[in] iVec: relevant indexes
	 *  @retval PANMW_STAT_OK on success
	 *  @retval PANMW_STAT_NOT_SUPPORTED if MW does not support such notifications on given param
	 *  @retval other if other error
	 */
	PANMW_STAT PANMW_P2M_EnableValChangeNotification(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec)
	{
        switch(param)
        {
            case PAN_PARAM_S_STB_EPG_VERSION:
            case PAN_PARAM_S_EPG_OSD_ID:
            case PAN_PARAM_D_LAST_AMS_PROXY_FAILURE:
            case PAN_PARAM_D_LAST_APP_STORE_FAILURE:
            case PAN_PARAM_D_LAST_AUTH_FAILURE:
            case PAN_PARAM_D_LAST_CMDC_FAILURE:
            case PAN_PARAM_D_LAST_IMAGE_SERVER_FAILURE:
            case PAN_PARAM_D_LAST_PS_FAILURE:
            case PAN_PARAM_D_LAST_TMS_FAILURE:
            case PAN_PARAM_D_MW_HeadendServices_LastVODPumpFailure:
            case PAN_PARAM_D_MW_HeadendServices_LastVODSRMFailure:
            case PAN_PARAM_D_HDD_i_MAX_TEMP_TIME:
            case PAN_PARAM_I_HDD_i_MAX_TEMP:
            case PAN_PARAM_D_LAST_HEP_FAILURE:
            case PAN_PARAM_D_LAST_SDMS_FAILURE: 
                return PANMW_STAT_OK;
            default:
                return PANMW_STAT_NOT_SUPPORTED;
        }
	}

	/*===========================================================================*/
	/**  @brief Disables notifications on changes of the value of given param
	 *
	 *  @param[in] param: parameter
	 *  @param[in] iVec: relevant indexes
	 */
	void PANMW_P2M_DisableValChangeNotification(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec)
	{
		return;
	}

	/*===========================================================================*/
	/*
	   Driver Level Threshold. The protocol looks like this:
	   +-----+                                     +-------+
	   | PAN |                                     |  MW   |
	   +-----+                                     +-------+
	   |                                            |
	   | PANMW_P2M_EnableDriverThreshold(param, v1) |
	   |------------------------------------------->|
	   [... when threshold crossed]
	   |  PANMW_M2P_NotifyDriverThresholdCrossed    |
	   |<-------------------------------------------|
	   [... reconfiguring the threshold value]
	   | PANMW_P2M_DisableDriverThreshold           |
	   |------------------------------------------->|
	   | PANMW_P2M_EnableDriverThreshold(param, v2) |
	   |------------------------------------------->|
	   [... when threshold crossed]
	   |     PANMW_M2P_NotifyDriverThresholdCrossed |
	   |<-------------------------------------------|
	 */

	/*===========================================================================*/
	/**  @brief Enables driver level threshold providing a value that should be the threshold
	 *		when applicable
	 *
	 *  @param[in] param: parameter
	 *  @param[in] iVec: relevant indexes
	 *  @param[in] relation: threshold relation
	 *  @param[in] pThresholdVal: value for the threshold, NOTE: when this function returns this pointer is no longer valid
	 *
	 *  @retval PANMW_STAT_OK on success
	 *  @retval PANMW_STAT_NOT_SUPPORTED if MW does not support such threshold
	 *  @retval other if other error
	 */
	PANMW_STAT PANMW_P2M_EnableDriverThreshold(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, PANMW_RELATION relation, const PAN_PARAM_VAL* pThresholdVal)
	{
		return PANMW_STAT_NOT_SUPPORTED;
	}

	/*===========================================================================*/
	/**  @brief Disables driver level threshold
	 *
	 *  @param[in] param: parameter
	 *  @param[in] iVec: relevant indexes
	 */
	void PANMW_P2M_DisableDriverThreshold(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec)
	{
		return;
	}


	PANMW_STAT PANMW_P2M_ParamListCreate(PANMW_REQ_H reqH, const PAN_PARAM *params, uint32_t numParams)
	{
    PANMW_M2P_ParamListCreate_Response(reqH, numParams);
	return PANMW_STAT_OK;
}
#ifndef PANORAMA_MWF_MOCK
	void panParamFreeString(char *str)
	{
		SYSTEM_STATUS sysStat = MEMMAN_API_STATUS_OK;
		PANOS_DECLARE_FUNCTION("panParamFreeString");
	sysStat = PANOS_Free(str);
			PANOS_LOG_ASSERT(SYSTEM_STATUS_IS_OK(sysStat));
		}

	void panParamGetParamSyncResponse(SYSTEM_STATUS *sysStat, PANMW_REQ_H reqH, const PAN_PARAM_VAL *paramVal, char *str)
	{
		PANORAMA_MWF_CONVERT_PAN_STATUS(sysStat);
		if (*sysStat== PANMW_STAT_OK)
		{
			PANMW_M2P_GetParam_Response(reqH, paramVal);
		}
		else
		{
			PANMW_M2P_Failure_Response(reqH, *sysStat);
		}
		panParamFreeString(str);
	}

	SYSTEM_STATUS panParamGetStringFromSystemString(SYSTEMSTRING_Handle strHandle, char ** str)
	{
		SYSTEM_STATUS sysStat = MEMMAN_API_STATUS_OK;
		SYSTEMSTRING_Encoding           encoding  = SYSTEMSTRING_ENCODING_UTF8;
		uint32_t                        byteLength = 0U;
		uint32_t                        actualLength=0U;

		PANOS_DECLARE_FUNCTION("panParamGetStringFromSystemString");

		*str = NULL;

		if (SYSTEM_STATUS_IS_OK(sysStat) )
		{
			sysStat = SYSTEMSTRING_GetByteLength(strHandle, encoding, &byteLength);
			E_WARN_STAT_RET(sysStat,"SYSTEMSTRING_GetByteLength");
		}
		if (SYSTEM_STATUS_IS_OK(sysStat) )
		{
			*str = (char*)PANOS_Alloc(byteLength + 1U);
			if ( *str == NULL )
			{
				PANOS_LOG_ERROR("Failed allocating string");
				sysStat = PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA;
			}
		}
		if (SYSTEM_STATUS_IS_OK(sysStat) )
		{
			sysStat = SYSTEMSTRING_GetBytes(strHandle, encoding, byteLength, &actualLength, (uint8_t*)*str);
			if (SYSTEM_STATUS_IS_OK(sysStat))
			{
				(*str)[actualLength] = (char)'\0';
			}
			E_WARN_STAT_RET(sysStat,"SYSTEMSTRING_GetBytes");
		}
		return sysStat;
	}


	/*===========================================================================*/
	/**  @brief Destroys a successfully created parameter list
	 *  @param[in] reqH: the request handle
	 */
	PANMW_STAT PANMW_P2M_ParamListDestroy(PANMW_REQ_H reqH)
	{
		PANMW_STAT sysStat = PANMW_STAT_OK;
		/* in case a value list is nor freed, free it now */
		return sysStat;
	}





	/*===========================================================================*\
	  MW to Panorama functions (PANMW_M2P_)
	  THOSE FUNCTIONS SHOULD BE IMPLEMENTED BY THE PANORAMA
	  \*===========================================================================*/
	/*===========================================================================*/
	/**  @brief Signals that a list has been created and ready to be used
	 *    @param[in] reqH: the request handle
	 *    @param[in] len: list's length
	 */
	/*void PANMW_M2P_ParamListCreate_Response(PANMW_REQ_H reqH, uint32_t len)
	  {

	  }*/

	/* request response functions */

	/*===========================================================================*/
	/**  @brief get param response function
	 *   This func can be called from within the context that called PANMW_P2M_GetParam or asynchronically from other context
	 *
	 *  @param[in] reqH: the request handle
	 *  @param[in] pVal: the value of the parameter, NOTE: when this function returns this pointer is no longer valid
	 */
	/*void PANMW_M2P_GetParam_Response(PANMW_REQ_H reqH, PAN_PARAM_VAL* pVal)
	  {
	  PANOS_DECLARE_FUNCTION("PANMW_M2P_GetParam_Response");

	  PANOS_LOG_INFO("Request %d returned value = [uint32] %d", reqH, pVal->uint32);
	  }*/

	/*===========================================================================*/
	/**  @brief set param response function
	 *   This func can be called from within the context that called PANMW_P2M_SetParam or asynchronically from other context
	 *
	 *  @param[in] reqH: the request handle
	 */
	/*void PANMW_M2P_SetParam_Response(PANMW_REQ_H reqH)
	  {
	  }*/

	/*===========================================================================*/
	/**  @brief function for reporting request has failed
	 *   This func can be called from within the context that called PANMW_P2M_GetParam/PANMW_P2M_SetParam or asynchronously from other context
	 *
	 *  @param[in] reqH: the request handle
	 *  @param[in] status: the failure code
	 */
	/*void PANMW_M2P_Failure_Response(PANMW_REQ_H reqH, PANMW_STAT status)
	  {
	  PANOS_DECLARE_FUNCTION("PANMW_M2P_Failure_Response");

	  PANOS_LOG_ERROR("Request %d failed with status %d", reqH, status);
	  }*/






	/*----------------------------------------------------------------------------*\
Description: Get value of specified front-end-status property
Returns    :
Paremeters :
\*----------------------------------------------------------------------------*/
	static SYSTEM_STATUS getFrontEndStatusProp(SPM_API_FrontEnd_Types feType, SPM_API_FrontEnd_Status_PropId propId, uint32_t* pVal)
	{
		SYSTEM_STATUS sysStat = PANORAMA_AGENT_STATUS_OK;
		SPM_API_FrontEnd_StatusHandle feStatHandle = 0U;

		PANOS_DECLARE_FUNCTION("getFrontEndStatusProp");

		if ( (feType <= SPM_API_FRONTEND_UNDEF)  ||  (feType >= SPM_API_FRONTEND_LAST_VALUE))
		{
			PANOS_LOG_ERROR("Invalid front-end type");
			sysStat = SPM_API_STATUS_INVALID_PARAM;
		}

		if (SYSTEM_STATUS_IS_OK(sysStat))
		{
			sysStat = SPM_API_FrontEnd_GetStatus(feType, &feStatHandle);
			if ( !SYSTEM_STATUS_IS_OK(sysStat) )
			{
				PANOS_LOG_WARN("SPM_API_FrontEnd_GetStatus() failed: status = 0x%x", sysStat);
			}
		}

		if (SYSTEM_STATUS_IS_OK(sysStat))
		{
			sysStat = SPM_API_FrontEnd_GetStatusProp(feStatHandle, propId, pVal);
			if ( !SYSTEM_STATUS_IS_OK(sysStat) )
			{
				PANOS_LOG_WARN("SPM_API_FrontEnd_GetStatusProp() failed: status = 0x%x", sysStat);
			}
			else
			{
				PANOS_LOG_INFO("prop value = %d", *pVal);
			}
		}

		if ( !SYSTEM_STATUS_IS_OK(sysStat) )
		{
			sysStat = SPM_API_STATUS_OK;
			*pVal = VALUE_FRONTEND_ERROR_VALUE;
			PANOS_LOG_INFO("prop default value = %d", *pVal);
		}

		/* delete the handle anyway */
		if (feStatHandle != 0U)
		{
			if ( !SYSTEM_STATUS_IS_OK( SPM_API_FrontEnd_DeleteStatus(feStatHandle)))
			{
				PANOS_LOG_ERROR("SPM_API_FrontEnd_DeleteStatus() failed: ");
			}
		}

		return sysStat;
	}

	static SYSTEM_STATUS panParamGetStringSupportedAudioMode(uint32_t supported_audio_modes , char * str, size_t maxLen)
	{
		SYSTEM_STATUS l_status = PANORAMA_AGENT_STATUS_OK;
		int i=0;

		PANOS_DECLARE_FUNCTION("panParamGetStringSupportedAudioMode");

		if  ( (supported_audio_modes & PREFS_HDMI_AUDIO_MODE_PCM )== PREFS_HDMI_AUDIO_MODE_PCM )
		{
			i = panParamAddString(str,STRING_AUDIO_MODE_PCM,i,&maxLen);
			PANOS_LOG_INFO("Supported audio mode = %s", STRING_AUDIO_MODE_PCM);
		}
		if ( (supported_audio_modes & PREFS_HDMI_AUDIO_MODE_MPEG )== PREFS_HDMI_AUDIO_MODE_MPEG )
		{
			i = panParamAddString(str,STRING_AUDIO_MODE_MPEG,i,&maxLen);
			PANOS_LOG_INFO("Supported audio mode = %s", STRING_AUDIO_MODE_MPEG);
		}
		if  ((supported_audio_modes & PREFS_HDMI_AUDIO_MODE_AC3 )== PREFS_HDMI_AUDIO_MODE_AC3 )
		{
			i = panParamAddString(str,STRING_AUDIO_MODE_AC3,i,&maxLen);
			PANOS_LOG_INFO("Supported audio mode = %s", STRING_AUDIO_MODE_AC3);
		}

		if  ((supported_audio_modes & PREFS_HDMI_AUDIO_MODE_MP3 )== PREFS_HDMI_AUDIO_MODE_MP3 )
		{
			i = panParamAddString(str,STRING_AUDIO_MODE_MP3,i,&maxLen);
			PANOS_LOG_INFO("Supported audio mode = %s", STRING_AUDIO_MODE_MP3);
		}
		if  ((supported_audio_modes & PREFS_HDMI_AUDIO_MODE_AAC )== PREFS_HDMI_AUDIO_MODE_AAC )
		{
			i = panParamAddString(str,STRING_AUDIO_MODE_AAC,i,&maxLen);
			PANOS_LOG_INFO("Supported audio mode = %s", STRING_AUDIO_MODE_AAC);
		}
		return l_status;
	}

	static SYSTEM_STATUS panParamGetStringSupportedResolutionMode(uint32_t supported_resolution , char * str, size_t maxLen)
	{
		SYSTEM_STATUS l_status = PANORAMA_AGENT_STATUS_OK;
		int i=0;

		PANOS_DECLARE_FUNCTION("panParamGetStringSupportedResolutionMode");

		if  ( (supported_resolution  &  (uint32_t) PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_AUTOMATIC )==(unsigned) PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_AUTOMATIC )
		{
			i = panParamAddString(str,STRING_VIDEO_OUTPUT_RESOLUTION_AUTO,i,&maxLen);
			PANOS_LOG_INFO("Supported video mode = %s", STRING_VIDEO_OUTPUT_RESOLUTION_AUTO);
		}
		if ( (supported_resolution  &  (uint32_t) PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_576I )==(unsigned) PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_576I )
		{
			i = panParamAddString(str,STRING_VIDEO_OUTPUT_RESOLUTION_576I,i,&maxLen);
			PANOS_LOG_INFO("Supported video mode = %s", STRING_VIDEO_OUTPUT_RESOLUTION_576I);
		}
		if  ((supported_resolution  &  (uint32_t) PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_576P )==(unsigned) PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_576P )
		{
			i = panParamAddString(str,STRING_VIDEO_OUTPUT_RESOLUTION_576P,i,&maxLen);
			PANOS_LOG_INFO("Supported video mode = %s", STRING_VIDEO_OUTPUT_RESOLUTION_576P);
		}
		if  ((supported_resolution  &  (uint32_t) PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_720I )==(unsigned) PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_720I )
		{
			i = panParamAddString(str,STRING_VIDEO_OUTPUT_RESOLUTION_720I,i,&maxLen);
			PANOS_LOG_INFO("Supported video mode = %s", STRING_VIDEO_OUTPUT_RESOLUTION_720I);
		}
		if  ((supported_resolution  &  (uint32_t) PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_720P )==(unsigned) PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_720P )
		{
			i = panParamAddString(str,STRING_VIDEO_OUTPUT_RESOLUTION_720P,i,&maxLen);
			PANOS_LOG_INFO("Supported video mode = %s", STRING_VIDEO_OUTPUT_RESOLUTION_720P);
		}
		if  ((supported_resolution  &  (uint32_t) PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_1080I )==(unsigned) PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_1080I )
		{
			i = panParamAddString(str,STRING_VIDEO_OUTPUT_RESOLUTION_1080I,i,&maxLen);
			PANOS_LOG_INFO("Supported video mode = %s", STRING_VIDEO_OUTPUT_RESOLUTION_1080I);
		}
		if  ((supported_resolution  &  (uint32_t) PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_1080P )==(unsigned) PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_1080P )
		{
			i = panParamAddString(str,STRING_VIDEO_OUTPUT_RESOLUTION_1080P,i,&maxLen);
			PANOS_LOG_INFO("Supported video mode = %s", STRING_VIDEO_OUTPUT_RESOLUTION_1080P);
		}

		return l_status;
	}

	/*----------------------------------------------------------------------------*\
Description: Map instance-id to front-end-type
Returns    : SPM_API_FRONTEND_DISH_INPUT1 if instanceId=0,
SPM_API_FRONTEND_DISH_INPUT2 If instanceId=1
or SPM_API_FRONTEND_UNDEF for other values of instanceId
Paremeters :
\*----------------------------------------------------------------------------*/
	static SPM_API_FrontEnd_Types instanceId2FrontEndType(uint32_t instanceId)
	{
		SPM_API_FrontEnd_Types res = SPM_API_FRONTEND_UNDEF;

		PANOS_DECLARE_FUNCTION("instanceId2FrontEndType");

		PANOS_LOG_INFO("instanceId = %d", instanceId);

		switch (instanceId) {
			case 1 : res = SPM_API_FRONTEND_DISH_INPUT1; break;
			case 2 : res = SPM_API_FRONTEND_DISH_INPUT2; break;
			case 3 : res = SPM_API_FRONTEND_DISH_INPUT3; break;
			case 4 : res = SPM_API_FRONTEND_DISH_INPUT4; break;
			case 5 : res = SPM_API_FRONTEND_DISH_INPUT5; break;
			case 6 : res = SPM_API_FRONTEND_DISH_INPUT6; break;
			case 7 : res = SPM_API_FRONTEND_DISH_INPUT7; break;
			case 8 : res = SPM_API_FRONTEND_DISH_INPUT8; break;
			case 9 : res = SPM_API_FRONTEND_DISH_INPUT9; break;
			case 10 : res = SPM_API_FRONTEND_DISH_INPUT10; break;
			default : res = SPM_API_FRONTEND_UNDEF; break;
		} /* switch */

		PANOS_LOG_INFO("Corresponding front-end type = %d", res);
		return res;
	}


	/*----------------------------------------------------------------------------*\
Description: Map PAN_PARAM to front-end-status prop-id
Returns    :
Paremeters :
\*----------------------------------------------------------------------------*/
	static SPM_API_FrontEnd_Status_PropId panParam2frontEndStatusPropId(PAN_PARAM panParam)
	{
		SPM_API_FrontEnd_Status_PropId res;

		PANOS_DECLARE_FUNCTION("panParam2frontEndStatusPropId");

		PANOS_LOG_INFO("panParam = %d", panParam);

		switch (panParam) {
			case PAN_PARAM_I_TUNER_i_SIGNAL_STRENGTH : res = SPM_API_FRONTEND_STATUS_PROPID_SIGNAL_STRENGTH; break;
			case PAN_PARAM_U_TUNER_i_SIGNAL_STRENGTH_CENT : res = SPM_API_FRONTEND_STATUS_PROPID_SIGNAL_STRENGTH_PERCENTAGE; break;
			case PAN_PARAM_U_TUNER_i_SIGNAL_QUALITY : res = SPM_API_FRONTEND_STATUS_PROPID_SIGNAL_QUALITY; break;
			case PAN_PARAM_U_TUNER_i_SIGNAL_QUALITY_CENT : res = SPM_API_FRONTEND_STATUS_PROPID_SIGNAL_QUALITY_PERCENTAGE; break;
			case PAN_PARAM_S_TUNER_i_SIGNAL_STATUS : res = SPM_API_FRONTEND_STATUS_PROPID_SIGNAL_STATUS; break;
			case PAN_PARAM_S_TUNER_i_SIGNAL_NETWORK_ID : res = SPM_API_FRONTEND_STATUS_PROPID_NETWORK_ID; break;
			case PAN_PARAM_S_TUNER_i_SIGNAL_TRANSPORT_ID : res = SPM_API_FRONTEND_STATUS_PROPID_TRANSPORT_STREAM; break;
			case PAN_PARAM_S_TUNER_i_SIGNAL_FREQUENCY : res = SPM_API_FRONTEND_STATUS_PROPID_FREQUENCY; break;
			default : res = SPM_API_FRONTEND_STATUS_PROPID_UNDEF; break;
		} /* switch */

		PANOS_LOG_INFO("Corresponding front-end-status prop-id = %d", res);
		return res;
	}


	/*----------------------------------------------------------------------------*\
Description: Map PAN_PARAM to disk prop-id
Returns    :
Paremeters :
\*----------------------------------------------------------------------------*/
	static SPM_API_DISK_PROP_ID panParam2DiskPropId(PAN_PARAM panParam)
	{
		SPM_API_DISK_PROP_ID res;

		PANOS_DECLARE_FUNCTION("panParam2DiskPropId");

		PANOS_LOG_INFO("panParam = %d", panParam);

		switch (panParam) {
			case PAN_PARAM_I_HDD_i_TEMPERATURE : res = SPM_API_DISK_PROP_CURRENT_TEMP; break;
			case PAN_PARAM_U_HDD_i_MAX_TEMPERATURE : res = SPM_API_DISK_PROP_MAX_TEMP_REACHED; break;
			default : res = SPM_API_DISK_PROP_UNDEF; break;
		} /* switch */

		PANOS_LOG_INFO("Corresponding disk prop-id = %d", res);
		return res;
	}


	/*----------------------------------------------------------------------------*\
Description: Map PAN_PARAM to sys-info prop-id
Returns    :
Paremeters :
\*----------------------------------------------------------------------------*/
static SPM_API_SYSINFO_PropId panParam2SysInfoPropId(PAN_PARAM panParam)
{
	SPM_API_SYSINFO_PropId res;
	PANOS_DECLARE_FUNCTION("panParam2SysInfoPropId");
	switch (panParam)
	{
		case PAN_PARAM_S_STB_ID : res = SPM_API_SYSINFO_PROPID_STB_SERIAL_NUM; break;
		case PAN_PARAM_S_STB_MANUFACTURER: res = SPM_API_SYSINFO_PROPID_STB_MFR_NAME;break;
		case PAN_PARAM_S_STB_MODEL_NAME: res = SPM_API_SYSINFO_PROPID_STB_MODEL_NAME;break;
		case PAN_PARAM_S_STB_SW_IMAGE_ID: res = SPM_API_SYSINFO_PROPID_STB_SW_IMAGE_ID; break;
		case PAN_PARAM_S_STB_USAGE_ID: res = SPM_API_SYSINFO_PROPID_STB_USAGE_ID; break;
		case PAN_PARAM_S_STB_OPERATOR_SN: res = SPM_API_SYSINFO_PROPID_OPERATOR_STB_SN; break;
		case PAN_PARAM_S_STB_COUNTRY: res = SPM_API_SYSINFO_PROPID_STB_DEPLOYED_COUNTRY; break;
		/* have 2nd prop id: */
		case PAN_PARAM_S_STB_SW_VERSION : res = SPM_API_SYSINFO_PROPID_STB_SW_VER; break;
		case PAN_PARAM_S_STB_HW_VERSION: res = SPM_API_SYSINFO_PROPID_STB_MODEL_NUM; break;
		case PAN_PARAM_S_STB_FOS_PROFILE: res = SPM_API_SYSINFO_PROPID_FOS_PROF; break;
                case PAN_PARAM_S_INFO_MANUFACTURER_OUI: res = SPM_API_SYSINFO_PROPID_STB_MFR_ID; break;
		default : res = SPM_API_SYSINFO_PROPID_UNDEF; break;
	}
	PANOS_LOG_INFO("panParam = %d, Corresponding sysinfo prop-id = %d", panParam, res);
	return res;
}
static SPM_API_SYSINFO_PropId panParam2SysInfoSecondPropId(PAN_PARAM panParam)
{
	SPM_API_SYSINFO_PropId res;
	PANOS_DECLARE_FUNCTION("panParam2SysInfoPropId2");

	switch (panParam) {
		case PAN_PARAM_S_STB_SW_VERSION : res = SPM_API_SYSINFO_PROPID_FOS_SW_VER; break;
		case PAN_PARAM_S_STB_HW_VERSION: res = SPM_API_SYSINFO_PROPID_STB_MODEL_VER; break;
		case PAN_PARAM_S_STB_FOS_PROFILE: res = SPM_API_SYSINFO_PROPID_FOS_PROF_VER; break;
		default : res = SPM_API_SYSINFO_PROPID_UNDEF; break;
	}
	PANOS_LOG_INFO("panParam = %d, Corresponding sysinfo 2nd prop-id = %d", panParam, res);
		return res;
	}

	void PANORAMA_MWF_ConvertPANtatus(SYSTEM_STATUS* pStatus)
	{
		if(SYSTEM_STATUS_IS_OK(*pStatus))
		{
			*pStatus = PANMW_STAT_OK;
		}
		else
		{
			if (*pStatus == PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA)
			{
				*pStatus = PANMW_STAT_FAILED_TO_RETRIVE_DATA;
			}
			else if (*pStatus == PANORAMA_AGENT_STATUS_INVALID_PARAMETERS)
			{
				*pStatus = PANMW_STAT_INVALID_ARGUMENTS;
			}
			else if (*pStatus == PANORAMA_AGENT_STATUS_NOT_SUPPORTED_API)
			{
				*pStatus = PANMW_STAT_NOT_SUPPORTED;
			}
			else
			{
				*pStatus = PANMW_STAT_ERR;
			}
		}
	}
#endif


#ifdef PAN_LEGACY_RPC
	/*===========================================================================*/
	/**  @brief Command to be executed by the MW.
	 *   In case there is a problem with command parameters, the return status should be PANORAMA_AGENT_STATUS_INVALID_PARAMETERS, and the reqH is no longer valid.
	 *   Otherwise, In response to this call the CML should call PANMW_M2P_Cmd_Response for reporting the Command result or PANMW_M2P_Failure_Response in case of a failure
	 *   After one of those two functions is called the request is closed and the reqH is no longer valid.
	 *
	 *  @param[in] reqH: The request handle
	 *  @param[in] cmd: The command to execute
	 *  @param[in] argv: Command attributes, pairs of name/value. This object can be accessed as long as reqH is valid.
	 *  @param[in] argc: Number of command parameters
	 *
	 *  @retval PANMW_STAT_OK on success
	 *  @retval PANORAMA_AGENT_STATUS_INVALID_PARAMETERS if there is problem with arguments ( i.e. : invalid command, missing parameters, invalid types)
	 */
	PANMW_STAT PANMW_P2M_Cmd(PANMW_REQ_H reqH, const char * cmd, const PANMW_CMD_ARG argv[], uint32_t argc)
	{
		SYSTEM_STATUS sysStat =PANORAMA_AGENT_STATUS_INVALID_PARAMETERS;
		
        PANOS_DECLARE_FUNCTION("PANMW_P2M_Cmd");

        PANOS_LOG_INFO("cmd = %s", cmd);

		/* !!NOTE!!  This function should not bused any more in fusion as the new panmw3g deprecate this method.
		   REBOOT and REST are move to the new invocation method
		   This method stay here only for compatibale with other MW used this function and not to broke the compliation.


		   */



		PANOS_LOG_ERROR("Unknown command: %s", cmd);
		sysStat=PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA;
		
		PANORAMA_MWF_CONVERT_PAN_STATUS(&sysStat);
		if (sysStat == PANMW_STAT_OK)
		{
			PANMW_M2P_Cmd_Response(reqH,(const char *)"RESULT_OK");
		}
		else
		{
			PANMW_M2P_Failure_Response(reqH,sysStat);
		}


		PANOS_LOG_RETURN("0x%x",sysStat);
		return sysStat;
                }
#endif

	PANMW_STAT PANMW_P2M_NotifyAttrValue(PANMW_ATTR_CODE_t attrCode, const PAN_ATTR_VAL *pValue)
	{
		/* stub */
		return PANMW_STAT_NOT_SUPPORTED;
	}

	SYSTEM_STATUS PANORAMA_MWF_CREATE_PCAT_VIEW(void)
	{
		SYSTEM_STATUS status= PCAT_VIEW_STATUS_OK;

		PCAT_VIEW_SPEC_HANDLE view_spec_none = PCAT_VIEW_SPEC_ILLEGAL;

		PANOS_DECLARE_FUNCTION(("PANORAMA_MWF_CREATE_PCAT_VIEW"));

		if(SYSTEM_STATUS_IS_OK(status)){
			status = PCAT_VIEW_RegisterClient("PANORAMA_MWF",&pan_client_id);
			PANOS_LOG_ASSERT(SYSTEM_STATUS_IS_OK(status));
		}

		if(SYSTEM_STATUS_IS_OK(status)){
			status = PCAT_VIEW_VIEWSPEC_CreateEmpty(&view_spec_none);
			PANOS_LOG_ASSERT(SYSTEM_STATUS_IS_OK(status));
		}

		if(SYSTEM_STATUS_IS_OK(status)){
			status = PCAT_VIEW_VIEWSPEC_SetFilterType(view_spec_none,PCAT_CAT_FILTER_TYPE_PVR_RECORDED_EVENT);
			PANOS_LOG_ASSERT(SYSTEM_STATUS_IS_OK(status));
		}

		if(SYSTEM_STATUS_IS_OK(status)){
			status = PCAT_VIEW_VIEWSPEC_SetSortType(view_spec_none,PCAT_CAT_SORT_TYPE_TIME);
			PANOS_LOG_ASSERT(SYSTEM_STATUS_IS_OK(status));
		}

		if(SYSTEM_STATUS_IS_OK(status)){
			status = PCAT_VIEW_New(pan_client_id,"PAN_RECORDED",view_spec_none,&PAN_RECORDED_VIEW);
			PANOS_LOG_ASSERT(SYSTEM_STATUS_IS_OK(status));
		}
		if( view_spec_none != PCAT_VIEW_SPEC_ILLEGAL){
			status = PCAT_VIEW_VIEWSPEC_Free(view_spec_none);
			PANOS_LOG_ASSERT(SYSTEM_STATUS_IS_OK(status));
		}

		PANOS_LOG_RETURN("0x%x",status);

		return status;

	}

	void PANORAMA_MWF_FREE_PCAT_VIEW(void)
	{
		SYSTEM_STATUS status= PCAT_VIEW_STATUS_OK;

		PANOS_DECLARE_FUNCTION(("PANORAMA_MWF_FREE_PCAT_VIEW"));

		if (PAN_RECORDED_VIEW != PCAT_VIEW_ILLEGAL)
		{
			status = PCAT_VIEW_Free(PAN_RECORDED_VIEW);
			PANOS_LOG_ASSERT(SYSTEM_STATUS_IS_OK(status));
			if (SYSTEM_STATUS_IS_OK(status))
			{
				PAN_RECORDED_VIEW = PCAT_VIEW_ILLEGAL;
			}
		}
		if (pan_client_id != PCAT_VIEW_CLIENT_ID_UNDEF )
		{
			status = PCAT_VIEW_UnRegisterClient(pan_client_id);
			PANOS_LOG_ASSERT(SYSTEM_STATUS_IS_OK(status));
			if (SYSTEM_STATUS_IS_OK(status))
			{
				pan_client_id = PCAT_VIEW_CLIENT_ID_UNDEF;
			}
		}

		PANOS_LOG_RETURN("0x%x",status);

		return;
	}

	SYSTEM_STATUS PANORAMA_MWF_Init(void)
	{
		SYSTEM_STATUS sysStat = PANORAMA_AGENT_STATUS_OK;

		PANOS_DECLARE_FUNCTION("PANORAMA_MWF_Init");

		PANOS_LOG_FN_ENTRY();

		if (PanoramaInitCalls == 0)
		{
			PanoramaInitCalls++;
			/* - get the memory pool */
			sysStat = PANOS_GetPrivatePool(&s_panMwfPool);
			if ( !SYSTEM_STATUS_IS_OK(sysStat) )
			{
				PANOS_LOG_ERROR("PANORAMA_MWF_GetPrivatePool() failed: status = 0x%x", sysStat);
				sysStat=  PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA;
			}
			/* - init complex statics */
			if ( SYSTEM_STATUS_IS_OK(sysStat) )
			{
				sysStat = SYSTEMTIME_ConvertClockCalendarToTimeDate(&default_time_t_cal, (SYSTEMTIME_TIMEDATE*) &default_time_t);
				if ( !SYSTEM_STATUS_IS_OK(sysStat) )
				{
					PANOS_LOG_ERROR("PREFS_API_CreateSession() failed: status = 0x%x", sysStat);
					sysStat= PANORAMA_AGENT_STATUS_FAILURE;
				}
			}
			/* - init handles to other components */
			if ( SYSTEM_STATUS_IS_OK(sysStat) )
			{
				sysStat = PREFS_API_CreateSession(&s_sessionHandle);
				if ( !SYSTEM_STATUS_IS_OK(sysStat) )
				{
					PANOS_LOG_ERROR("PREFS_API_CreateSession() failed: status = 0x%x", sysStat);
					sysStat= PANORAMA_AGENT_STATUS_FAILURE;
				}
			}

			if ( SYSTEM_STATUS_IS_OK(sysStat) )
			{
				sysStat = PREFS_API_Session_GetTerminal(s_sessionHandle, &s_l_terminal_handle);
				if ( !SYSTEM_STATUS_IS_OK(sysStat) )
				{
					PANOS_LOG_ERROR("PREFS_API_Session_GetTerminal() failed: status = 0x%x", sysStat);
					sysStat= PANORAMA_AGENT_STATUS_FAILURE;
					if (!SYSTEM_STATUS_IS_OK(PREFS_API_DestroySession(s_sessionHandle)))
					{
						PANOS_LOG_ERROR("PREFS_API_DestroySession() failed: status = 0x%x", sysStat);
					}
				}
			}
			if ( SYSTEM_STATUS_IS_OK(sysStat) )
			{
				sysStat = PREFS_API_Session_GetUI(s_sessionHandle, &s_uiHandle);
				if ( !SYSTEM_STATUS_IS_OK(sysStat) )
				{
					PANOS_LOG_ERROR("PREFS_API_Session_GetUI() failed: status = 0x%x", sysStat);
					sysStat= PANORAMA_AGENT_STATUS_FAILURE;
					if (!SYSTEM_STATUS_IS_OK(PREFS_API_DestroySession(s_sessionHandle)))
					{
						PANOS_LOG_ERROR("PREFS_API_DestroySession() failed: status = 0x%x", sysStat);
					}
				}
			}
            if (SYSTEM_STATUS_IS_OK(sysStat) )
            {
                sysStat = PREFS_API_Session_GetLang(s_sessionHandle, &s_langHandle);
				if ( !SYSTEM_STATUS_IS_OK(sysStat) )
				{
					PANOS_LOG_ERROR("PREFS_API_Session_GetLang() failed: status = 0x%x", sysStat);
					sysStat= PANORAMA_AGENT_STATUS_FAILURE;
					if (!SYSTEM_STATUS_IS_OK(PREFS_API_DestroySession(s_sessionHandle)))
					{
						PANOS_LOG_ERROR("PREFS_API_DestroySession() failed: status = 0x%x", sysStat);
					}
				}
            }
            if (SYSTEM_STATUS_IS_OK(sysStat) )
            {
                sysStat = PREFS_API_Session_GetAccount(s_sessionHandle, &s_accountHandle);
				if ( !SYSTEM_STATUS_IS_OK(sysStat) )
				{
					PANOS_LOG_ERROR("PREFS_API_Session_GetAccount() failed: status = 0x%x", sysStat);
					sysStat= PANORAMA_AGENT_STATUS_FAILURE;
					if (!SYSTEM_STATUS_IS_OK(PREFS_API_DestroySession(s_sessionHandle)))
					{
						PANOS_LOG_ERROR("PREFS_API_DestroySession() failed: status = 0x%x", sysStat);
					}
				}
            }
            if (SYSTEM_STATUS_IS_OK(sysStat) )
            {
                sysStat = PREFS_API_Session_GetRecord(s_sessionHandle, &s_recHandle);
				if ( !SYSTEM_STATUS_IS_OK(sysStat) )
				{
					PANOS_LOG_ERROR("PREFS_API_Session_GetRecord() failed: status = 0x%x", sysStat);
					sysStat= PANORAMA_AGENT_STATUS_FAILURE;
					if (!SYSTEM_STATUS_IS_OK(PREFS_API_DestroySession(s_sessionHandle)))
					{
						PANOS_LOG_ERROR("PREFS_API_DestroySession() failed: status = 0x%x", sysStat);
					}
				}
            }
            if (SYSTEM_STATUS_IS_OK(sysStat) )
            {
                sysStat = PREFS_API_Session_GetCA(s_sessionHandle, &s_caHandle);
				if ( !SYSTEM_STATUS_IS_OK(sysStat) )
				{
					PANOS_LOG_ERROR("PREFS_API_Session_GetCA() failed: status = 0x%x", sysStat);
					sysStat= PANORAMA_AGENT_STATUS_FAILURE;
					if (!SYSTEM_STATUS_IS_OK(PREFS_API_DestroySession(s_sessionHandle)))
					{
						PANOS_LOG_ERROR("PREFS_API_DestroySession() failed: status = 0x%x", sysStat);
					}
				}
            }
			if ( SYSTEM_STATUS_IS_OK(sysStat) )
			{
                sysStat = NCM_SESSION_CreateSession(&s_ncm_sessionHandle,panParamNcmSessionListener,NULL);
                if ( !SYSTEM_STATUS_IS_OK(sysStat) )
                {
                    PANOS_LOG_ERROR("NCM_SESSION_CreateSession() failed: status = 0x%x", sysStat);
                        sysStat= PANORAMA_AGENT_STATUS_FAILURE;
                }
            }

			if ( SYSTEM_STATUS_IS_OK(sysStat) )
			{
				sysStat = RNC_CFG_Init();
				if ( SYSTEM_STATUS_IS_OK(sysStat) )
				{
					isRNCSupported=true;
				}
				else if (RNC_CFG_STATUS_NOT_SUPPORTED==sysStat)
				{
					PANOS_LOG_INFO("RNC not available, hopefully it isn't in the DM");
					sysStat=RNC_CFG_STATUS_OK;
					isRNCSupported=false;
				}
				else
				{
					PANOS_LOG_ERROR("RNC_CFG_Init() failed: status = 0x%x", sysStat);
					sysStat= PANORAMA_AGENT_STATUS_FAILURE;
				}
            }

            if ( SYSTEM_STATUS_IS_OK(sysStat) )
            {
                sysStat = SPM_API_SSU_GetInfoHandle(&pan_spm_ssu_handle);
                if (!SYSTEM_STATUS_IS_OK(sysStat) && (sysStat != SPM_API_STATUS_FEATURE_NOT_SUPPORTED))
                {
                    PANOS_LOG_ERROR("SPM_API_SSU_GetInfoHandle() failed: status = 0x%x", sysStat);
                    pan_spm_ssu_handle = PAN_SPM_SSU_INVALID_HANDLE;
                    sysStat= PANORAMA_AGENT_STATUS_FAILURE;
                }
                if (sysStat == SPM_API_STATUS_FEATURE_NOT_SUPPORTED)
                {
                    PANOS_LOG_ERROR("SPM_API_SSU_GetInfoHandle() returned status unsupported");
                    pan_spm_ssu_handle = PAN_SPM_SSU_INVALID_HANDLE;
                    sysStat = PANORAMA_AGENT_STATUS_OK;
                }
            }

            if ( SYSTEM_STATUS_IS_OK(sysStat) )
            {
				SYSTEM_STATUS status1, status2;
				status1 = CMDC_API_PB_Init();
				status2 = CMDC_API_Init();

				if (status1==CMDC_API_STATUS_NOT_SUPPORTED && status2==CMDC_API_STATUS_NOT_SUPPORTED)
				{
					PANOS_LOG_INFO("CMDC not available, hopefully it isn't in the DM");
					sysStat=PANORAMA_AGENT_STATUS_OK;
					cmdc_available=false;
				}
				else if (! (SYSTEM_STATUS_IS_OK(status1) || (SYSTEM_STATUS_IS_OK(status2))))
				{
					PANOS_LOG_ERROR("CMDC_API_Init() failed: status = 0x%x", sysStat);
					sysStat= PANORAMA_AGENT_STATUS_FAILURE;
				}
				else 
				{
					cmdc_available=true;
					sysStat = PANORAMA_AGENT_STATUS_OK;
				}
			}
           
            /*if (SYSTEM_STATUS_IS_OK(sysStat))
            {
                sysStat = CMDC_HEP_API_Init();
                if (! (SYSTEM_STATUS_IS_OK(sysStat)))
                {
                    PANOS_LOG_ERROR("CMDC_HEP_API_Init() failed: status = 0x%x", sysStat);
                    sysStat = PANORAMA_AGENT_STATUS_FAILURE;
                }
                }*/
	    if (!SYSTEM_STATUS_IS_OK(sysStat)){
		PanoramaInitCalls = 0;
	    }

		}

		if ( SYSTEM_STATUS_IS_OK(sysStat) )
		{
			sysStat = PANORAMA_AGENT_STATUS_OK;
		}
		return sysStat;
	}

	SYSTEM_STATUS PANORAMA_MWF_InitTheCb(void)
	{
		SYSTEM_STATUS sysStat = PANORAMA_AGENT_STATUS_OK;

		PANOS_DECLARE_FUNCTION("PANORAMA_MWF_InitCb");

		PANOS_LOG_FN_ENTRY();

		if (PanoramaInitCbCalls == 0)
		{
			PanoramaInitCbCalls++;

			if ( SYSTEM_STATUS_IS_OK(sysStat) )
			{
                                
				sysStat = PREFS_API_TERMINAL_RegisterHdmiStateListener(s_l_terminal_handle ,PANORAMA_MWF_PREFS_API_TERMINAL_HdmiStateListener,0U);
				if ( !SYSTEM_STATUS_IS_OK(sysStat) )
				{
					PANOS_LOG_ERROR("PREFS_API_TERMINAL_RegisterHdmiStateListener() failed: status = 0x%x", sysStat);
					sysStat= PANORAMA_AGENT_STATUS_FAILURE;
					if (!SYSTEM_STATUS_IS_OK(PREFS_API_DestroySession(s_sessionHandle)))
					{
						PANOS_LOG_ERROR("PREFS_API_DestroySession() failed: status = 0x%x", sysStat);
					}
				}
			}
			if ( SYSTEM_STATUS_IS_OK(sysStat) )
			{
				sysStat = PREFS_API_RegisterSystemStateListener(PANORAMA_MWF_PREFS_API_SystemStateListener,0U,&s_panmw_system_prefs_state_listener_handle);
				if ( !SYSTEM_STATUS_IS_OK(sysStat) )
				{
					PANOS_LOG_ERROR("PANORAMA_MWF_PREFS_API_SystemStateListener() failed: status = 0x%x", sysStat);
					sysStat= PANORAMA_AGENT_STATUS_FAILURE;
					if (!SYSTEM_STATUS_IS_OK(PREFS_API_DestroySession(s_sessionHandle)))
					{
						PANOS_LOG_ERROR("PREFS_API_DestroySession() failed: status = 0x%x", sysStat);
					}
				}
			}
			if ( SYSTEM_STATUS_IS_OK(sysStat) )
			{
				sysStat = PANMW_UAM_Init();
			}
			
			if (SYSTEM_STATUS_IS_OK(sysStat)){
                            sysStat = SPM_API_FrontEnd_RegisterAllFrontEndStateListener(PANORAMA_MWF_SignalStateListener, 0U, &s_spm_client_handle);
                            if ( !SYSTEM_STATUS_IS_OK(sysStat) )
                            {
                                PANOS_LOG_ERROR("SPM_API_FrontEnd_RegisterAllFrontEndStateListener() failed: status = 0x%x", sysStat);
                                sysStat= PANORAMA_AGENT_STATUS_FAILURE;
			    }
			}

			if ( SYSTEM_STATUS_IS_OK(sysStat) )
			{
				sysStat = panmw_sim_init();
				if ( !SYSTEM_STATUS_IS_OK(sysStat) )
				{
					PANOS_LOG_ERROR("panmw_sim_init() failed: status = 0x%x", sysStat);
						sysStat= PANORAMA_AGENT_STATUS_FAILURE;
				}
			}

			if ( SYSTEM_STATUS_IS_OK(sysStat) && isRNCSupported )
			{
				sysStat = RNC_CFG_RegisterEventListener(PAN_RNC_CFG_Listener, 0U, &pan_rnc_handle);
				if ( !SYSTEM_STATUS_IS_OK(sysStat) )
				{
					PANOS_LOG_ERROR("RNC_CFG_RegisterEventListener() failed: status = 0x%x", sysStat);
						sysStat= PANORAMA_AGENT_STATUS_FAILURE;
				}
			}

			if ( SYSTEM_STATUS_IS_OK(sysStat) )
			{
				sysStat = SPM_API_Network_RegisterSACErrorListener(PAN_SPM_Network_SACErrorListener, 0U, &pan_spm_sac_handle);
				if ( !SYSTEM_STATUS_IS_OK(sysStat) )
				{
					PANOS_LOG_ERROR("SPM_API_Network_RegisterSACErrorListener() failed: status = 0x%x", sysStat);
						sysStat= PANORAMA_AGENT_STATUS_FAILURE;
				}
			}

			if ( SYSTEM_STATUS_IS_OK(sysStat) )
			{
				sysStat = PREFS_API_RegisterSyncStateListener(PAN_PREFS_PSErrorListener, 0U, &pan_prefs_ps_handle);
				if ( !SYSTEM_STATUS_IS_OK(sysStat) )
				{
					PANOS_LOG_ERROR("PREFS_API_RegisterSyncStateListener() failed: status = 0x%x", sysStat);
						sysStat= PANORAMA_AGENT_STATUS_FAILURE;
				}
			}

			if ( SYSTEM_STATUS_IS_OK(sysStat) )
			{
				sysStat = SPM_API_Network_RegisterPSConnectivityListener(PAN_SPM_Network_PSErrorListener, 0U, &pan_spm_ps_handle);
				if ( !SYSTEM_STATUS_IS_OK(sysStat) )
				{
					PANOS_LOG_ERROR("SPM_API_Network_RegisterPSConnectivityListener() failed: status = 0x%x", sysStat);
						sysStat= PANORAMA_AGENT_STATUS_FAILURE;
				}
			}
                        if (SYSTEM_STATUS_IS_OK(sysStat))
                        {
                            sysStat = SPM_API_Network_RegisterSDMSErrorListener(PAN_SPM_Network_SDMSErrorListener, 0U, &pan_spm_sdms_handle);
                            if (!SYSTEM_STATUS_IS_OK(sysStat))
                            {
                                PANOS_LOG_ERROR("SPM_API_Network_RegisterSDMSErrorListener() failed: status = 0x%x", sysStat);
                                sysStat = PANORAMA_AGENT_STATUS_FAILURE;
                            }    
                        }

            if ( cmdc_available && SYSTEM_STATUS_IS_OK(sysStat) )
            {
                sysStat = CMDC_API_SetErrorMonitorCallback(PAN_CMDC_ErrorListener);
				if ( !SYSTEM_STATUS_IS_OK(sysStat) )
                {
                    PANOS_LOG_ERROR("CMDC_API_SetErrorMonitorCallback() failed: status = 0x%x", sysStat);
                        sysStat= PANORAMA_AGENT_STATUS_FAILURE;
                }
            }
            /* - if failed to init*/
			if (!SYSTEM_STATUS_IS_OK(sysStat)){
				PanoramaInitCalls = 0;
			}

		}

		if ( SYSTEM_STATUS_IS_OK(sysStat) )
		{
			sysStat = PANORAMA_AGENT_STATUS_OK;
		}
		return sysStat;
	}

static void PAN_CMDC_ErrorListener(CMDC_API_Error_Response_t *errResponse, uint32_t httpResonseCode, uint8_t *compName)
{
	PANOS_DECLARE_FUNCTION("PAN_CMDC_ErrorListener");
	PANOS_LOG_CB_ENTRY();
	PANDB_SampledParam val = { PAN_PARAM_D_LAST_CMDC_FAILURE, {0,0,0,0}, {.dt = PAN_DATATYPE_dateTime, .ds={.dateTime = PANOS_TIME_GetTime()}}};
    PANMW_M2P_CacheParam(&val, true);
}

static void PAN_PREFS_PSErrorListener(PREFS_API_SyncState SyncState, PREFS_API_SyncInfo SyncInfo, uint32_t UserTag)
{
	PANOS_DECLARE_FUNCTION("PAN_PREFS_PSErrorListener");
	PANOS_LOG_CB_ENTRY();
	if (PREFS_API_SYNC_STATE_FAILURE==SyncState)
	{
        PANDB_SampledParam val = { PAN_PARAM_D_LAST_PS_FAILURE, {0,0,0,0}, {.dt = PAN_DATATYPE_dateTime, .ds.dateTime = PANOS_TIME_GetTime()}};
        PANMW_M2P_CacheParam(&val, true);
	}
}

static void PAN_SPM_Network_PSErrorListener(SPM_API_Network_PSStatus status, uint32_t user_tag)
{
	PANOS_DECLARE_FUNCTION("PAN_SPM_Network_PSErrorListener");
	PANOS_LOG_CB_ENTRY();
    if (SPM_API_NETWORK_PS_ERROR==status)
    {
        PANDB_SampledParam val = { PAN_PARAM_D_LAST_PS_FAILURE, {0,0,0,0}, {.dt = PAN_DATATYPE_dateTime, .ds.dateTime = PANOS_TIME_GetTime()}};
        PANMW_M2P_CacheParam(&val, true);
    }
}

static void PAN_SPM_Network_SDMSErrorListener(SPM_API_Network_SDMSStatus status, uint32_t user_tag)
{
	PANOS_DECLARE_FUNCTION("PAN_SPM_Network_SDMSErrorListener");
	PANOS_LOG_CB_ENTRY();
    if (SPM_API_NETWORK_SDMS_CONNECTION_ERROR==status)
    {
        PANDB_SampledParam val = {PAN_PARAM_D_LAST_SDMS_FAILURE, {0,0,0,0}, {.dt = PAN_DATATYPE_dateTime, .ds.dateTime = PANOS_TIME_GetTime()}};
        PANMW_M2P_CacheParam(&val, true);
    }
}

static void PAN_SPM_Network_SACErrorListener(SPM_API_Network_SACStatus status, uint32_t user_tag)
{
	PANOS_DECLARE_FUNCTION("PAN_SPM_Network_SACErrorListener");
	PANOS_LOG_CB_ENTRY();
    if (SPM_API_NETWORK_SAC_ERROR==status)
    {
        PANDB_SampledParam val = { PAN_PARAM_D_LAST_AUTH_FAILURE, {0,0,0,0}, {.dt = PAN_DATATYPE_dateTime, .ds.dateTime = PANOS_TIME_GetTime()}};
        PANMW_M2P_CacheParam(&val, true);
    }
}


static void PAN_RNC_CFG_Listener (RNC_CFG_LISTENER_H listener_h, RNC_CFG_EVENT_TYPE type, RNC_CFG_EVENT_DATA *data, uint32_t prv_data)
{
    if (RNC_CFG_EVENT_TYPE_ON_DEMAND_SERVER_CONNECTION_FAILED==type)
    {
        PANDB_SampledParam val = { PAN_PARAM_D_LAST_TMS_FAILURE, {0,0,0,0}, {.dt = PAN_DATATYPE_dateTime, .ds.dateTime = PANOS_TIME_GetTime()}};
        PANMW_M2P_CacheParam(&val, true);
    }
}

	void PANORAMA_MWF_Terminate(void)
	{
		SYSTEM_STATUS sysStat = PANORAMA_AGENT_STATUS_OK;

		PANOS_DECLARE_FUNCTION("PANORAMA_MWF_Terminate");

		PANOS_LOG_FN_ENTRY();


		if( PanoramaInitCalls > 0 )
		{
			PanoramaInitCalls = 0;

			if (cmdc_available)
			{
				sysStat = CMDC_API_Terminate(); E_WARN_STAT(sysStat);
				sysStat = CMDC_API_PB_Terminate(); E_WARN_STAT(sysStat);
				/*sysStat = CMDC_HEP_API_Terminate(); E_WARN_STAT(sysStat);*/
			}


            if (pan_spm_ssu_handle != PAN_SPM_SSU_INVALID_HANDLE)
            {
			(void) SPM_API_SSU_DeleteInfoHandle(pan_spm_ssu_handle);
            }

			if (isRNCSupported)
			{
				sysStat = RNC_CFG_Term(); E_WARN_STAT(sysStat);
			}
			sysStat = NCM_SESSION_DestroySession(s_ncm_sessionHandle); E_WARN_STAT(sysStat);
			sysStat = PREFS_API_DestroySession(s_sessionHandle); E_WARN_STAT(sysStat);
		}
		if ( SYSTEM_STATUS_IS_OK(sysStat) )
		{
			sysStat = PANORAMA_AGENT_STATUS_OK;
		}
		PANOS_LOG_RETURN("0x%x",  sysStat);
	}

	void PANORAMA_MWF_TerminateTheCb(void)
	{
		SYSTEM_STATUS sysStat = PANORAMA_AGENT_STATUS_OK;

		PANOS_DECLARE_FUNCTION("PANORAMA_MWF_TerminateTheCb");

		PANOS_LOG_FN_ENTRY();

		if( PanoramaInitCbCalls > 0 )
		{
			PanoramaInitCbCalls = 0;
			if (cmdc_available)
			{
				sysStat = CMDC_API_UnsetErrorMonitorCallback(); E_WARN_STAT(sysStat);
				/*sysStat = CMDC_HEP_API_UnsetErrorMonitorCallback(); E_WARN_STAT(sysStat);*/
			}
			sysStat = SPM_API_Network_DeregisterPSConnectivityListener(pan_spm_ps_handle); E_WARN_STAT(sysStat);
                        sysStat = SPM_API_Network_DeregisterSDMSErrorListener(pan_spm_sdms_handle); E_WARN_STAT(sysStat);
			sysStat = PREFS_API_DeregisterSyncStateListener(pan_prefs_ps_handle); E_WARN_STAT(sysStat);
			sysStat = SPM_API_Network_DeregisterSACErrorListener(pan_spm_sac_handle); E_WARN_STAT(sysStat);
			if (isRNCSupported)
			{
				sysStat = RNC_CFG_UnregisterEventListener(pan_rnc_handle); E_WARN_STAT(sysStat);
			}
			panmw_sim_term();

            PANMW_UAM_Term();
			sysStat = SPM_API_FrontEnd_DeregisterAllFrontEndStateListener(s_spm_client_handle); E_WARN_STAT(sysStat);
			sysStat = PREFS_API_TERMINAL_DeregisterHdmiStateListener(s_l_terminal_handle); E_WARN_STAT(sysStat);
			sysStat = PREFS_API_DeregisterSystemStateListener(s_panmw_system_prefs_state_listener_handle); E_WARN_STAT(sysStat);

		}
		if ( SYSTEM_STATUS_IS_OK(sysStat) )
		{
			sysStat = PANORAMA_AGENT_STATUS_OK;
		}
		PANOS_LOG_RETURN("0x%x",  sysStat);
	}


	static void PANORAMA_MWF_PREFS_API_TERMINAL_HdmiStateListener(PREFS_API_TERMINAL_HdmiState hdmi_state, uint32_t user_tag)
	{
		const static struct {
			PREFS_API_TERMINAL_HdmiState prefsState;
			char* hdmiStatus;
			char* hdcpStatus;
		} hdmi_states[]  = {
						/*PREFS ENUM											HDMI STATE		HDCP STATE*/
						{PREFS_API_TERMINAL_HDMI_STATE_UNDEF,					"Off",		"No Device"},
						{PREFS_API_TERMINAL_HDMI_STATE_HDMI_OFF,				"Off",		"No Device"},
						{PREFS_API_TERMINAL_HDMI_STATE_HDMI_NOT_AVAILABLE,		"Not Available","No Device"},
						{PREFS_API_TERMINAL_HDMI_STATE_HDCP_DISABLED,			"Connected",	"Disabled"},
						{PREFS_API_TERMINAL_HDMI_STATE_HDCP_ENCRYPTING,			"Connected",	"Authorized"},
						{PREFS_API_TERMINAL_HDMI_STATE_HDCP_NOT_AVAILABLE,		"Connected",	"Not Authorized"},
						{PREFS_API_TERMINAL_HDMI_STATE_HDCP_NOT_AVAILABLE_MESSAGE, "Connected",	"Not Authorized"},
						{PREFS_API_TERMINAL_HDMI_STATE_HDCP_ERROR,				"Connected",	"Error"},
						{PREFS_API_TERMINAL_HDMI_STATE_HDCP_REVOCATION,			"Connected",	"Error"},
						{PREFS_API_TERMINAL_HDMI_STATE_HDCP_AUTHENTICATING,		"Connected",	"Authorized"},
						{PREFS_API_TERMINAL_HDMI_STATE_LAST_VALUE,				"Connected",	"undef"}};

		PANOS_DECLARE_FUNCTION("PANORAMA_MWF_PREFS_API_TERMINAL_HdmiStateListener");

		PANOS_LOG_FN_ENTRY();

		unsigned int i;
		for (i = 0U; i< sizeof(hdmi_states)/sizeof(hdmi_states[0]); i++)
		{
			if (hdmi_state == hdmi_states[i].prefsState)
			{
				PANDB_SampledParam hdmiVal = { PAN_PARAM_S_HDMI_STATUS, {0,0,0,0}, {.dt = PAN_DATATYPE_string, .ds.string.buf = hdmi_states[i].hdmiStatus }};
				PANDB_SampledParam hdcpVal = { PAN_PARAM_S_HDCP_STATUS, {0,0,0,0}, {.dt = PAN_DATATYPE_string, .ds.string.buf = hdmi_states[i].hdcpStatus }};
				PANMW_M2P_CacheParam(&hdmiVal, false);
				PANMW_M2P_CacheParam(&hdcpVal, false);
				break;
			}
		}

		PANOS_LOG_INFO("PANORAMA_MWF_PREFS_API_TERMINAL_HdmiStateListener is called with hdmi_state =%d",hdmi_state );
	}

static void PANORAMA_MWF_SignalStateListener(SPM_API_FrontEnd_Types frontend_type, SPM_API_FrontEnd_SignalStatus_Types status, SPM_API_FrontEnd_Job_Type job_type, uint32_t user_tag)
{
        PANMW_TRACKER_RFTuningEventData data;
		memset(&data, 0, sizeof(data));
        data.tunerId = (uint32_t)frontend_type;
        data.isLocked = status == SPM_API_FRONTEND_SIGNALSTATUS_LOCKED;
        data.isScanJob = job_type == SPM_API_FRONTEND_JOB_SCAN;
        PANMW_TRACKER_ReportRFTuningEvent(&data);
}

static void PANORAMA_MWF_PREFS_API_SystemStateListener(PREFS_API_SystemStateNotification system_state, uint32_t user_tag)
{
	PANDB_SampledParam val = { PAN_PARAM_S_STANDBY, {0,0,0,0}, {.dt=PAN_DATATYPE_string}};
	PANOS_DECLARE_FUNCTION("PANORAMA_MWF_PREFS_API_SystemStateListener");

	PANOS_LOG_FN_ENTRY();

	if (system_state == PREFS_API_SYSTEM_STATE_NOTIFICATION_STANDBY)
	{
		val.val.ds.string.buf = "Standby";
	}
	if (system_state == PREFS_API_SYSTEM_STATE_NOTIFICATION_ACTIVE)
	{
		val.val.ds.string.buf = "Active";
	}
	PANMW_M2P_CacheParam(&val, false);

	PANOS_LOG_INFO("PANORAMA_MWF_PREFS_API_SystemStateListener is called with system_state =%d",system_state );
}


	static SYSTEM_STATUS panParamGetString(PAN_PARAM param, PAN_PARAM_VAL *paramVal, const void* value, uint32_t allocSize, char ** strOut)
	{
		SYSTEM_STATUS sysStat = PANORAMA_AGENT_STATUS_OK;
		char* str = NULL;

		PANOS_DECLARE_FUNCTION("panParamGetString");

		*strOut = PANOS_Alloc(allocSize);
		if (*strOut == NULL)
		{
			PANOS_LOG_ERROR("Failed allocating string");
			sysStat= PANORAMA_AGENT_STATUS_FAILURE;
		}

		if (SYSTEM_STATUS_IS_OK(sysStat))
		{
			str=*strOut;
			str[0]='\0'; /* for safety, never return garbage. e.g. to return "" in case of empty lists */
			switch(param){
				case PAN_PARAM_S_PVR_STATUS:
					{
						SPM_API_SYSTEM_PVR_STATE value_pvr_state = *((SPM_API_SYSTEM_PVR_STATE*) value);
						switch(value_pvr_state)
						{
							case SPM_API_SYSTEM_PVR_STATE_NOT_READY:
                                                            strncpy_s(str , STRING_PVR_STATUS_NOT_READY, allocSize);
								break;
							case SPM_API_SYSTEM_PVR_STATE_UNAVAILABLE:
								strncpy_s(str , STRING_PVR_STATUS_UNAVAILABLE, allocSize);
								break;
							case SPM_API_SYSTEM_PVR_STATE_DIGIBOX:
								strncpy_s(str , STRING_PVR_STATUS_DIGIBOX, allocSize);
								break;
							case SPM_API_SYSTEM_PVR_STATE_READY:
								strncpy_s(str , STRING_PVR_STATUS_READY, allocSize);
								break;
							case SPM_API_SYSTEM_PVR_STATE_MIGRATION:
								strncpy_s(str , STRING_PVR_STATUS_MIGRATION, allocSize);
								break;
							case SPM_API_SYSTEM_PVR_STATE_LAST_VALUE:
							case SPM_API_SYSTEM_PVR_STATE_UNDEF:
							default:
								E_PVALUE_UNKNOWN_U(sysStat);
								break;
						}
						break;
					}
				case PAN_PARAM_S_TUNER_i_SIGNAL_STATUS:
					{
						SPM_API_FrontEnd_SignalStatus_Types feType= *((SPM_API_FrontEnd_SignalStatus_Types*) value);
						memset(str, 0, (size_t)allocSize);
						if (feType == SPM_API_FRONTEND_SIGNALSTATUS_LOCKED)
						{
                                                    strncpy_s(str,frontend_string_status[INDEX_FRONTEND_LOCKED_STATUS], allocSize);
						}
						else if (feType == SPM_API_FRONTEND_SIGNALSTATUS_UNLOCKED)
						{
							strncpy_s(str,frontend_string_status[INDEX_FRONTEND_NOT_LOCKED_STATUS], allocSize);
						}
						else if (feType == VALUE_FRONTEND_ERROR_VALUE)
						{
							strncpy_s(str,frontend_string_status[INDEX_FRONTEND_ERROR_STATUS], allocSize);
						}
						else
						{
							E_PVALUE_UNKNOWN_U(sysStat);
						}
						break;
					}
				case PAN_PARAM_S_HDD_i_SERIAL_NUM:
					sysStat = PDM_DEVICES_GetSerialNumberString(*((SYSTEMCOMMON_DEVICE_HANDLE*)value),str);
					E_WARN_STAT_RET_PARAM(sysStat,"PDM_DEVICES_GetSerialNumberString");
					break;
				case PAN_PARAM_S_HDD_i_MODEL_NUM:
					sysStat = PDM_DEVICES_GetModelString(*((SYSTEMCOMMON_DEVICE_HANDLE*)value),str);
					E_WARN_STAT_RET_PARAM(sysStat,"PDM_DEVICES_GetSerialNumberString");
					break;
				case PAN_PARAM_H_HDD_i_MANUFACTURER:
					{
						SYSTEMCOMMON_DEVICE_HANDLE devHandle = *((SYSTEMCOMMON_DEVICE_HANDLE*)value);
						PDM_DEVICES_DeviceType type = PDM_DEVICES_DeviceTypeUNDEF;
						sysStat = PDM_DEVICES_GetType(devHandle, &type);
						E_WARN_STAT_RET_PARAM(sysStat,"PDM_DEVICES_GetType");
						switch (type)
						{
							case PDM_DEVICES_DeviceTypeUSBStorage :
							case PDM_DEVICES_DeviceTypeUSB_HID :
								{
									PDM_DEVICES_USBInfo     info;
									sysStat = PDM_DEVICES_USBGetInfo(devHandle, &info);
									E_WARN_STAT_RET_PARAM(sysStat,"PDM_DEVICES_USBGetInfo");
									if (SYSTEM_STATUS_IS_OK(sysStat))
									{
										panParamString2Hex(str, info.uManufacturer, PDM_DEV_MAXWWNSTRING);
									}
									break;
								}
							case PDM_DEVICES_DeviceTypeESATA :
							case PDM_DEVICES_DeviceTypeSATA :
								{
									char* strTemp = (char*) PANOS_Alloc(allocSize);
									if (strTemp == NULL)
									{
										PANOS_LOG_ERROR("Failed allocating string");
										sysStat= PANORAMA_AGENT_STATUS_FAILURE;
									}
									if (SYSTEM_STATUS_IS_OK(sysStat))
									{
										sysStat = PDM_DEVICES_GetWWNString(devHandle, strTemp);
										E_WARN_STAT_RET_PARAM(sysStat,"PDM_DEVICES_GetWWNString");
									}
									if (SYSTEM_STATUS_IS_OK(sysStat))
									{
										panParamString2Hex(str, strTemp, PDM_DEV_MAXWWNSTRING);
									}
									panParamFreeString(strTemp);
									break;
								}
							default :
								E_PVALUE_UNKNOWN_U(sysStat);
								break;
						}
						break;
					}
				case PAN_PARAM_S_HDD_i_STATUS:
					{
						PDM_FS_DeviceInfo l_pdmFsDevInfo = *((PDM_FS_DeviceInfo*) value);
						switch(l_pdmFsDevInfo.state)
						{
							case PDM_FS_StateActive:
							case PDM_FS_StateIdlePending:
							case PDM_FS_StateIdleUnmountPending:
								strncpy_s(str , STRING_HDD_STATUS_SPINNING, allocSize);
								break;
							case PDM_FS_StateIdle:
								strncpy_s(str , STRING_HDD_STATUS_SLEEP, allocSize);
								break;
							case PDM_FS_StateNotMounted:
							case PDM_FS_StateFailed:
								strncpy_s(str , STRING_HDD_STATUS_ERROR, allocSize);
								break;
							case PDM_FS_StateUNDEF:
							case PDM_FS_StateLastValue:
							case PDM_FS_StateComponentActive:
							default:
								E_PVALUE_UNKNOWN_U(sysStat);
								break;
						}
						break;
					}
				case PAN_PARAM_S_HDMI_TV_VENDOR_ID :
				case PAN_PARAM_S_HDMI_TV_MODEL:
					if (param == PAN_PARAM_S_HDMI_TV_VENDOR_ID)/* edid_info;*/
					{
                                            strncpy_s(str,((PREFS_API_TERMINAL_EDID_INFO*) value)->id_manufacturer_id,allocSize);
					}
					else
					{
					    strncpy_s(str, ((PREFS_API_TERMINAL_EDID_INFO*) value)->model_name, allocSize);
					}
					break;
				case PAN_PARAM_S_HDMI_SUPPORTED_RESOLUTIONS :
					sysStat = panParamGetStringSupportedResolutionMode( *((uint32_t*)value) ,str, (size_t)allocSize);
					break;
				case PAN_PARAM_S_HDMI_SUPPORTED_AUDIO_MODES:
					sysStat = panParamGetStringSupportedAudioMode( *((uint32_t*)value), str, (size_t)allocSize);
					break;
				case PAN_PARAM_S_HDCP_STATUS:
					strcpy(str,hdcp_string_status[ *((uint32_t*)value) ]);
					break;
				case PAN_PARAM_S_AV_SCART_TV_FORMAT:
					strcpy(str,video_format_string[ *((uint32_t*)value) ]);
					break;
					/* basic cases: */
				case PAN_PARAM_S_TUNER_i_SIGNAL_NETWORK_ID:
				case PAN_PARAM_S_TUNER_i_SIGNAL_TRANSPORT_ID:
				case PAN_PARAM_S_TUNER_i_SIGNAL_FREQUENCY:
					{
						uint32_t return_value = *((uint32_t*)value);
						if (return_value != VALUE_FRONTEND_ERROR_VALUE)
						{
							snprintf(str, allocSize ,"%u" ,return_value);
						}
						else
						{
							str[0] = '\0';
						}
						break;
					}
				case PAN_PARAM_S_SERVICE_LOCALE_CITY:
				case PAN_PARAM_S_SERVICE_LOCALE_COUNTRY:
				case PAN_PARAM_S_SERVICE_LOCALE_REGION:
                                case PAN_PARAM_S_SERVICE_LOCALE_PROVINCE:    
					/* uint32 to string */
					snprintf(str, allocSize ,"%u" ,*((uint32_t*)value));
					break;
				default:
					E_PVALUE_UNKNOWN_U(sysStat);
                                        break;
			}
		}
		if (SYSTEM_STATUS_IS_OK(sysStat))
		{
			paramVal->string.buf = str;
			PANOS_LOG_INFO("param = <%d>,str = <%s>", param, paramVal->string.buf);
		}
		return sysStat;
	}

	static int panParamAddString(char *str, char *strToAdd, int i, size_t *maxLen)
	{
		size_t lenUsed = 0U;
		/* - first item in list, copy the string */
		if (i==0)
		{
			(void) strncpy_s(str,strToAdd,*maxLen);
			lenUsed = strlen(strToAdd);
			str[lenUsed+1U] = '\0';
		}
		/* - non-first item in list, concate the string */
		else
		{
		  lenUsed = (uint32_t)snprintf (str+strlen(str), *maxLen,",%s",strToAdd);
		}
		/* - update maxLen*/
		(*maxLen)-= lenUsed+1U;
		/* - return the new i */
		return i+1;
	}

	static void panParamNcmSessionListener(NCM_SESSION_Handle_t sHandle, NCM_SESSION_Event_t *sEvents,void *sUserContext)
	{
		PANOS_DECLARE_FUNCTION("panParamNcmSessionListener");
		PANOS_LOG_ERROR("REACHED WRONG LISTENER!!!!!!!!!!!!!!!!");
	}
	static void panParamInt2String(uint32_t uin, char* out256)
	{
		uint32_t i=0U;
		int32_t in=(int32_t) uin;
		static const int base = 256;
		PANOS_DECLARE_FUNCTION("panParamUint2String");
		if (out256==NULL)
		{
			PANOS_LOG_ERROR("!!! arrays not initialized!");
			return;
		}
		for (i=0U;i<4U;i++)
		{
			out256[4U-i-1] = (char)in%base;
			in/=base;
		}
		*out256='\0';
	}

static char* encType2String(NCM_Wifi_EncryptionType_t encType)
{
	PANOS_DECLARE_FUNCTION("encType2String");
	if ((encType&NCM_WIFI_ENCRYPTION_NONE)>0)
	{
		return STRING_NCM_WIFI_ENCRYPTION_NONE;
	}
	if ((encType&NCM_WIFI_ENCRYPTION_UNSUPPORTED)>0)
	{
		return STRING_NCM_WIFI_ENCRYPTION_UNSUPPORTED;
	}
	if ((encType&NCM_WIFI_ENCRYPTION_WEP64)>0)
	{
		return STRING_NCM_WIFI_ENCRYPTION_WEP64;
	}
	if ((encType&NCM_WIFI_ENCRYPTION_WEP128)>0)
	{
		return STRING_NCM_WIFI_ENCRYPTION_WEP128;
	}
	if ((encType&NCM_WIFI_ENCRYPTION_WPA)>0)
	{
		return STRING_NCM_WIFI_ENCRYPTION_WPA;
	}
	if ((encType&NCM_WIFI_ENCRYPTION_WPA2)>0)
	{
		return STRING_NCM_WIFI_ENCRYPTION_WPA2;
	}
	PANOS_LOG_ERROR("!!! NCM_Wifi_EncryptionType_t=%d and is not OK!",(uint32_t) encType );
	return "";
	}

SYSTEM_STATUS FREE_SYSTEMSTRING(SYSTEMSTRING_Handle* strHandle)
{
  SYSTEM_STATUS sysStat = PANORAMA_AGENT_STATUS_OK;
  PANOS_DECLARE_FUNCTION("FREE_SYSTEMSTING");
  if((*strHandle) != SYSTEMSTRING_NULL_HANDLE)
  {
	  sysStat = SYSTEMSTRING_Destroy(*strHandle);
	  if (!SYSTEM_STATUS_IS_OK(sysStat))
	  {
		PANOS_LOG_ERROR("SYSTEMSTRING_Destroy of %x failed", (int)(*strHandle));
	  }
	  else
	  {
		  *strHandle = SYSTEMSTRING_NULL_HANDLE;
	  }
  }
  return sysStat;

}

static uint32_t KiB_to_MB(xint64_t x64)
{
	xint64_t x64_1000 = u32_to_xuint64_t(0,1000U);
	xint64_t x64_1024 = u32_to_xuint64_t(0,1024U);
	x64=xint64_t_mult(&x64,&x64_1024);
	x64=xint64_t_div(&x64,&x64_1000);
	x64=xint64_t_div(&x64,&x64_1000);
	return xint64_t_low(&x64);
}

static SYSTEM_STATUS prefsTryCommit(SYSTEM_STATUS sysStat, PAN_PARAM param, const char * prefsPropIdName)
{
	SYSTEM_STATUS sysStatRB = PANORAMA_AGENT_STATUS_OK; /* for rollbacks */
	PANOS_DECLARE_FUNCTION("prefsTryCommit");
	UNUSED_ON_RELEASE(param);
	UNUSED_ON_RELEASE(sysStatRB);
	UNUSED_ON_RELEASE_CONST(prefsPropIdName,param);

	if ( SYSTEM_STATUS_IS_OK(sysStat) )
	{
		sysStat = PREFS_API_Session_CommitTemporary(s_sessionHandle);
		if ( !SYSTEM_STATUS_IS_OK(sysStat) )
		{
			PANOS_LOG_ERROR("PREFS_API_Session_CommitTemporary() failed: status = 0x%x, param = %d, prodId = %s", sysStat, param, prefsPropIdName);
			sysStat =PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA;
		}
	}

	if ( SYSTEM_STATUS_IS_OK(sysStat) )
	{
		sysStat = PREFS_API_Session_CommitPermanent(s_sessionHandle);
		if ( !SYSTEM_STATUS_IS_OK(sysStat) )
		{
			PANOS_LOG_ERROR("PREFS_API_Session_CommitPermanent() failed: status = 0x%x, param = %d, prodId = %s", sysStat, param, prefsPropIdName);
			sysStat = PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA;
		}
	}
	else
	{
		sysStatRB = PREFS_API_Session_RollbackChanges(s_sessionHandle);
		if ( !SYSTEM_STATUS_IS_OK(sysStatRB) )
		{
			PANOS_LOG_ERROR("PREFS_API_Session_RollbackChanges() failed: status = 0x%x, param = %d, prodId = %s", sysStatRB, param, prefsPropIdName);
		}
	}
	return sysStat;
}


static void param2PAN_PrefsValue ( PAN_PARAM param, const PAN_PrefsValue ** pPrefValues, uint32_t * numPrefValues, uint32_t * prefsPropId, const char** prefsPropIdStr)
{
	PANOS_DECLARE_FUNCTION("param2PAN_PrefsValue");
	switch (param)
	{
		case PAN_PARAM_E_EPG_ASSETS_VIEW_LIBRARY:
			*pPrefValues=ASSETS_VIEW_LIBRARY_values;
			*numPrefValues=sizeof(ASSETS_VIEW_LIBRARY_values)/sizeof(ASSETS_VIEW_LIBRARY_values[0]);
			*prefsPropId = PREFS_API_UI_PROPID_SYSTEMSTRING_ASSETS_VIEW_LIBRARY;
			*prefsPropIdStr = "PREFS_API_UI_PROPID_SYSTEMSTRING_ASSETS_VIEW_LIBRARY";
			break;
		case PAN_PARAM_E_EPG_ASSETS_VIEW_STORE:
			*pPrefValues=ASSETS_VIEW_STORE_values;
			*numPrefValues=sizeof(ASSETS_VIEW_STORE_values)/sizeof(ASSETS_VIEW_STORE_values[0]);
			*prefsPropId = PREFS_API_UI_PROPID_SYSTEMSTRING_ASSETS_VIEW_STORE;
			*prefsPropIdStr = "PREFS_API_UI_PROPID_SYSTEMSTRING_ASSETS_VIEW_STORE";
			break;
		default:
			*numPrefValues = 0U;
			*prefsPropId = 0U;
			*prefsPropIdStr = "";
			PANOS_LOG_ASSERT(false);
			break;
	}
	return;
}



