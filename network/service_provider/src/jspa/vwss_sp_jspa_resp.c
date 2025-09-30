/**********************************************************************
*
* Copyright (c) Cisco Systems Inc. 2014
*
* P R O P R I E T A R Y  &  C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with any other
* associated intellectual property rights are vested in Cisco Systems and may
* not be used except in accordance with the terms of the license that you have
* entered into with Cisco Systems Inc.. Use of this material without an express
* license from Cisco Systems Inc. shall be an infringement of copyright and any
* other intellectual property rights that may be incorporated with this material.
*
***********************************************************************
*
* Project Name     : MH_VWS
* Task/Module Name :
* File Name        : vwss_sp_jspa_resp.c
* Author           :   Devendar Rao
* Description      : Compose JSON response for JSPA Queries
*
***********************************************************************/
    /* General Includes */
#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "xtvtypes.h"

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
#include "systemconfig_private.h"
#include "systemutil_json.h"

    /* API Includes */
#include "apitype.h"
#include "api_ffs.h"
#include "apisvm.h"
#include "apigui.h"
#include "apiofs.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apicagen.h"
#include "apihdtv.h"
#include "apidlddg.h"
#include "locator.h"
#include "memcfg.h"
#include "apicaprv.h"
#include "apidld.h"
#include "apicontext.h"

    /*NVRAM Includes*/
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

    /* AppEngine includes */
#include "appbase.h"
#include "transportstream.h"
#include "diagnostics.h"
#include "networksearch.h"
#include "system.h"
#include "storage.h"
#include "parental.h"
#include "videoguard.h"

    /* VWS includes */
#include "vws_json.h"

    /* Inter module includes */
#include "content_util.h"

    /* VWSS includes */
#include "vwss_api.h"
#include "vws_context.h"
#include "vwss_diag.h"
#include "vwss_sp.h"
#include "vws_common.h"
#include "vwss_common.h"
#include "vwss_sp_util.h"
#include "vwss_api_types.h"
#include "vwss_sp_jspa.h"
#include "vwss_sp_upm.h"
#ifdef ENABLE_NOTIFICATION_SERVICES_SUUPORT
#include "vwss_sp_jspa_router.h"
#endif /* ENABLE_NOTIFICATION_SERVICES_SUUPORT */
#include "vwss_util.h"

#include "streamstate.h"
#include "lpsapi_common.h"
#include "dpp_pvr_api.h"

#ifdef FEATURE_IVG
    /* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

    /* Verifier includes */
#include "n3t309.h"
#endif /* FEATURE_IVG */

/***************** Local Macros Definitions *******************/

#define JSPA_PROPERTY_ALL_STB_INFO                0x3FF /* 10 bits will be set */
#define JSPA_PROPERTY_INVALID                     (0)
#define MASK_ALL_PROPERTIES                       (0xFFFFFFFF)
#define JSPA_PROPERTY_ALL_VIDEO_CONTROL_INFO      0x0F /* 4 bits will be set */
#ifdef FEATURE_IVG
#define APP_ID_DESCRIPTOR_LEN                     (10)
#define SUBSCRIBER_URI_MAX_LENGTH                 48
#define RTN_LENGTH                                10 /* Registered Telephone Number */
#define SUBSCRIBER_URI_DILIMIER                   "%N"
#define SUBSCRIBER_URI_DILIMIER_LENGTH            2
#define SUBSCRIBER_NAME_URI                       "INS://iVGNP/33120"
#define APP_ID_DESCRIPTOR_TAG                     0x09
#endif /* FEATURE_IVG */

typedef enum _JSPA_REQUEST_TYPE_
{
    JSPA_REQUEST_TYPE_STB_INFO,
    JSPA_REQUEST_TYPE_HDMI_INFO,
    JSPA_REQUEST_TYPE_AUDIO_CONTROL,
    JSPA_REQUEST_TYPE_VIDEO_CONTROL,
    JSPA_REQUEST_TYPE_CARD_INFO,
    JSPA_REQUEST_TYPE_NETWORK_INFO,
    JSPA_REQUEST_TYPE_ACTIVE_SYSTEM_CONTEXT_INFO,

    JSPA_REQUEST_TYPE_LAST
}JSPA_REQUEST_TYPE;


typedef enum _JSPA_RESOLUTION_TYPE
{
    RES_1080p = 1,
    RES_1080i,
    RES_720p,
    RES_576p,
    RES_AUTO,
    RES_TV_PREFERRED ,
    /*Below value is not present in spec.
        But When the NVRAM value is reset, below value is given */
    RES_576i
} JSPA_RESOLUTION_TYPE;

typedef enum _JSPA_HDMI_CONNECTION_STATE
{
    HDMI_STATE_NOT_CONNECTED = 1,
    HDMI_STATE_HDMI,
    HDMI_STATE_DVI
} JSPA_HDMI_CONNECTION_STATE;

typedef enum _JSPA_HDCP_STATE
{
    HDCP_STATE_OFF = 1,
    HDCP_STATE_FAILED,
    HDCP_STATE_AUTHENTICATED,
    HDCP_STATE_NOT_COMPLIANT
} JSPA_HDCP_STATE;

typedef enum _JSPA_VIDEO_CONTROL_ATTRIBUTES
{
    TV_ASPECT_RATIO,
    DISPLAY_MODE_TYPE,
    OP_PRIMARY,
    RESOLUTION
}JSPA_VIDEO_CONTROL_ATTRIBUTES;

typedef enum _JSPA_ASPECT_RATIO_TYPE
{
    AR_16_9 = 1,
    AR_4_3,
    AR_LAST_VALUE
}JSPA_ASPECT_RATIO_TYPE;

typedef enum _JSPA_TV_FORMAT_TYPE
{
    TV_FORMAT_PAN_SCAN = 1,
    TV_FORMAT_LETTER_BOX,
    TV_FORMAT_PILLER_BOX,
    TV_FORMAT_ZOOM,
    TV_FORMAT_FULL_SCREEN,
    /* Below value is not there in spec.
    But Cut Top & Bottom display mode effect is seen on box */
    TV_FORMAT_CUT_TOP_BOTTOM,
    TV_FORMAT_LAST_VALUE
}JSPA_TV_FORMAT_TYPE;

typedef enum _JSPA_OUTPUT_PRIMARY_TYPE
{
    OUTPUT_HDMI = 1,
    OUTPUT_COMPOSITE,
    OUTPUT_AUTOMATIC,
    OUTPUT_LAST_VALUE
}JSPA_OUTPUT_PRIMARY_TYPE;

typedef struct _JSPA_VIDEO_CONTROL_INFO
{
    UBYTE   commitMask;                   /* Commit Mask */
    USHORT  value[MAX_JSPA_VIDEO_PROPERTY_LIST];     /* Property value  */
} JSPA_VIDEO_CONTROL_INFO;

/* Depending on request type we will mask the appropriate bits in setmaskfunc function */
typedef struct _JSPA_REQUEST_PROPERTY_
{
    JSPA_REQUEST_TYPE request_type;
    SYSTEM_STATUS (*setmaskfunc)(const UBYTE *, USHORT, ULONG *);
} JSPA_REQUEST_PROPERTY;

/* Depending on properties we will get and frame the json response callbackfun function */
typedef struct _JSPA_ATTRIBUTE_PROPERTY_
{
    char property_name[MAX_STRING_LENG];
    SYSTEM_STATUS (*get_callbackfun)(VWS_JSON_Context_t *json_resp);
    SYSTEM_STATUS (*set_callbackfun)(USHORT *json_item_value);
} JSPA_ATTRIBUTE_PROPERTY;

/***************** Static Variables Declarations *******************/

/***************** Static Functions Declarations *******************/

static SYSTEM_STATUS CreatePropertyMaskFromJSPAQuery(
                                     VWSS_SP_REQUEST_PARAMS *request_params,
                                     JSPA_REQUEST_TYPE request_ype,
                                     ULONG *property_list_mask);

static SYSTEM_STATUS ParseJSPAPayloadAndSave(
                                    VWSS_SP_REQUEST_PARAMS *request_params,
                                    JSPA_REQUEST_TYPE jspa_req_type,
                                    SYSTEMUTIL_JSON_Item json,
                                    void *destination);

static SYSTEM_STATUS ProcessJspaPathAndSetStbMode(VWSS_SP_REQUEST_PARAMS *request_params,
                        VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS SetActiveContextInfoMask(const UBYTE *param_value,
                        USHORT param_value_len, ULONG *property_list_mask);

static SYSTEM_STATUS SetNetworkInfoMask(const UBYTE *param_value,
                        USHORT param_value_len, ULONG *property_list_mask);

static SYSTEM_STATUS SetCardInfoMask(const UBYTE *param_value,
                         USHORT param_value_len, ULONG *property_list_mask);

static SYSTEM_STATUS SetSTBInfoMask(const UBYTE *param_value,
                        USHORT param_value_len, ULONG *property_list_mask);

static SYSTEM_STATUS SetHDMIInfoMask(const UBYTE *param_value,
                        USHORT param_value_len, ULONG *property_list_mask);

static SYSTEM_STATUS SetAudioControlMask( const UBYTE *param_value,
                        USHORT param_value_len, ULONG *property_list_mask);

static SYSTEM_STATUS SetVideoControlMask( const UBYTE *param_value,
                        USHORT param_value_len, ULONG *property_list_mask);

/* STBInfo static functions */
static SYSTEM_STATUS GetManufacturerName(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetModelName(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetHardwareVersion(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetSerialNo(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetChipsetId(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetSoftwareVersion(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetLastSWUpdateDate(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetCountryCode(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetRegionId(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetStbId(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetSTBInfoAndComposeJson(VWS_JSON_Context_t *json_resp);

/* HDMIInfo static functions */
static SYSTEM_STATUS GetPreferredHDResolution(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetHDMIManufacturerName(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetHDMISerialNo(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetHDMIConnectionState(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetHDCPState(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetHDMIInfoAndComposeJson(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS MapResolution(VIDEO_MODE video_mode, USHORT *pref_HD_resolution);

static SYSTEM_STATUS MapHdcpStatus(DIAGNOSTIC_PARAMETER  diag_param, USHORT *hdcp_status);

static SYSTEM_STATUS MapHDMIConnectionState(
                    DIAGNOSTIC_PARAMETER  diag_param, USHORT *hdcp_status);

/* Audio Control static functions */
static SYSTEM_STATUS GetSPDIFAudioOutput(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetHDMIAudioOutput(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetSPDIFAudioDelay(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetHDMIAudioDelay(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS SetHDMIAudioOutput(USHORT *json_item_value);

static SYSTEM_STATUS SetSPDIFAudioOutput(USHORT *json_item_value);

static SYSTEM_STATUS SetHDMIAudioDelay(USHORT *json_item_value);

static SYSTEM_STATUS SetSPDIFAudioDelay(USHORT *json_item_value);

static SYSTEM_STATUS GetPowerModeAndComposeJson(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS MappingFromJSPAToBoxStandbyMode(EPG_STANDBY_MODE stb_mode_from_app,
                        OPERATING_MODES *stb_mode);

/* Video Control static functions */
static SYSTEM_STATUS GetVideoControlInfoAndComposeJson(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetVideoAspectRatio(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetVideoFormat(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetVideoOutputPrimary(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetVideoResolution(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS SetVideoControlAttributes(JSPA_VIDEO_CONTROL_INFO video_control_info);

static SYSTEM_STATUS SetVideoAspectRatio(USHORT *json_item_value);

static SYSTEM_STATUS SetVideoFormat(USHORT *json_item_value);

static SYSTEM_STATUS SetVideoOutputPrimary(USHORT *json_item_value);

static SYSTEM_STATUS SetVideoResolution(USHORT *json_item_value);

static SYSTEM_STATUS GetGroupId(UBYTE tv_type, USHORT *group_id);

static SYSTEM_STATUS mapApplicationValueToAspectRatio(USHORT param_value, UBYTE *value);

static SYSTEM_STATUS MapApplicationValueToResolution(USHORT param_value, DISPLAY_RESOLUTION *resolution);

static SYSTEM_STATUS SetAspectRatioToCore(USHORT group_id, TV_ASPECT_RATIOS value);

static SYSTEM_STATUS GetDisplayFormatFromJSONString(USHORT param_value,
                                                    UBYTE aspect_ratio,
                                                    UBYTE *nv_display_format,
                                                    DISPLAY_FORMAT *core_type);

static SYSTEM_STATUS MapAspectRatioToApplicationValue(UBYTE aspect_ratio, USHORT* param_value);

static SYSTEM_STATUS MapDisplayFormatToApplicationValue(UBYTE display_format, UBYTE aspect_ratio, USHORT *param_value);

static SYSTEM_STATUS MapTVtypeToApplicationValue(UBYTE tv_type, USHORT* param_value);

static SYSTEM_STATUS MapApplicationValueToTvType(USHORT param_value, UBYTE *tv_type);

static void FillHDPortInfoFromNVHDsettings(PERSISTENT_HD_PORT *hd_port,
    NVRAM_HD_SETTINGS *nvram_hd_settings);


static SYSTEM_STATUS GetPowerModeAndComposeJson(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS MappingFromJSPAToBoxStandbyMode(EPG_STANDBY_MODE stb_mode_from_app,
                        OPERATING_MODES *stb_mode);

static BOOLEAN IsDisplayProblemMessage(ULONG msg_number);

static BOOLEAN IsViewingProblemMessage(ULONG msg_number);

static BOOLEAN IsCardProblemMessage(ULONG msg_number);

#ifdef FEATURE_IVG
static void FillAppId(UBYTE *app_id);
#endif /* FEATURE_IVG */

static SYSTEM_STATUS GetPINInfoAndComposeJson(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetPINTriesLeft(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetPINIsPinEnabled(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetPINTimeLeft(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetCardInfoAndComposeJson(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetCardInfoCardID(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetCardInfoCardIDCheckDigit(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetCardInfoCardType(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetCardInfoPersonalBits(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetCardInfoMessageType(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetCardInfoSubscriberID(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetCardInfoIsAuthorised(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetCardInfoIsPaired(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetCardInfoCardStatus(VWS_JSON_Context_t *json_resp);

#ifdef FEATURE_IVG
static SYSTEM_STATUS GetCardInfoRegisteredMobileNumber(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetCardInfoCustomerID(VWS_JSON_Context_t *json_resp);
#endif /* FEATURE_IVG */

static SYSTEM_STATUS GetNetworkInfoIPAddress(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetNetworkInfoSubnetMask(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetNetworkInfoDefaultGateway(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetNetworkInfoPrimaryDnsServer(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetNetworkInfoSecondaryDnsServer(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetNetworkInfoAndComposeJson(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetActiveContextServiceId(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetActiveContextItemType(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetActiveContextContentId(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetActiveContextContentInstanceId(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetActiveContextUri(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetActiveContextInfoAndComposeJson(VWS_JSON_Context_t *json_resp);

/***************** Static Variables Definitions *******************/

/* All request types */

static JSPA_REQUEST_PROPERTY f_jspa_req_property[MAX_JSPA_REQUEST_PROPERTY_LIST] = {
                {JSPA_REQUEST_TYPE_STB_INFO, SetSTBInfoMask},
                {JSPA_REQUEST_TYPE_HDMI_INFO, SetHDMIInfoMask},
                {JSPA_REQUEST_TYPE_AUDIO_CONTROL, SetAudioControlMask},
                {JSPA_REQUEST_TYPE_VIDEO_CONTROL, SetVideoControlMask},
                {JSPA_REQUEST_TYPE_CARD_INFO, SetCardInfoMask},
                {JSPA_REQUEST_TYPE_NETWORK_INFO, SetNetworkInfoMask},
                {JSPA_REQUEST_TYPE_ACTIVE_SYSTEM_CONTEXT_INFO, SetActiveContextInfoMask},
            };

/* All attribute properties */

/* All STBInfo attribute properties */
static JSPA_ATTRIBUTE_PROPERTY f_jspa_stb_property[MAX_JSPA_STBINFO_PROPERTY_LIST] = {
                {JSON_FIELD_MANUFACTURER_NAME, GetManufacturerName, NULL},
                {JSON_FIELD_MODEL_NAME, GetModelName, NULL},
                {JSON_FIELD_HARDWARE_VERSION, GetHardwareVersion, NULL},
                {JSON_FIELD_SERIAL_NO, GetSerialNo, NULL},
                {JSON_FIELD_CHIPSET_ID, GetChipsetId, NULL},
                {JSON_FIELD_SOFTWARE_VERSION, GetSoftwareVersion, NULL},
                {JSON_FIELD_LAST_SWUPDATE_DATE,GetLastSWUpdateDate, NULL},
                {JSON_FIELD_COUNTRY, GetCountryCode, NULL},
                {JSON_FIELD_REGION, GetRegionId, NULL},
                {JSON_FIELD_STB_ID, GetStbId, NULL}
            };

/* All HDMIInfo attribute properties */
static JSPA_ATTRIBUTE_PROPERTY f_jspa_hdmi_property[MAX_JSPA_HDMIINFO_PROPERTY_LIST] = {
                {JSON_FIELD_PREFERRED_HD_RESOLUTION, GetPreferredHDResolution, NULL},
                {JSON_FIELD_MANUFACTURER_NAME, GetHDMIManufacturerName, NULL},
                {JSON_FIELD_SERIAL_NO, GetHDMISerialNo, NULL},
                {JSON_FIELD_HDMI_CONNECTION_STATE, GetHDMIConnectionState, NULL},
                {JSON_FIELD_HDCP_STATE, GetHDCPState, NULL}
            };

static JSPA_ATTRIBUTE_PROPERTY f_jspa_audio_property[MAX_JSPA_AUDIO_PROPERTY_LIST] = {
                {JSON_FIELD_HDMI_AUDIO_OUTPUT, GetHDMIAudioOutput, SetHDMIAudioOutput},
                {JSON_FIELD_SPDIF_AUDIO_OUTPUT, GetSPDIFAudioOutput, SetSPDIFAudioOutput},
                {JSON_FIELD_HDMI_AUDIO_DELAY, GetHDMIAudioDelay, SetHDMIAudioDelay},
                {JSON_FIELD_SPDIF_AUDIO_DELAY, GetSPDIFAudioDelay, SetSPDIFAudioDelay}
            };

static JSPA_ATTRIBUTE_PROPERTY f_jspa_video_property[MAX_JSPA_VIDEO_PROPERTY_LIST] = {
                {JSON_FIELD_VIDEO_ASPECT_RATIO, GetVideoAspectRatio, SetVideoAspectRatio},
                {JSON_FIELD_VIDEO_FORMAT, GetVideoFormat, SetVideoFormat},
                {JSON_FIELD_VIDEO_OUTPUT_PRIMARY, GetVideoOutputPrimary, SetVideoOutputPrimary},
                {JSON_FIELD_VIDEO_RESOLUTION, GetVideoResolution, SetVideoResolution}
            };

/* All CardInfo attribute properties */
static JSPA_ATTRIBUTE_PROPERTY f_jspa_card_property[MAX_JSPA_CARDINFO_PROPERTY_LIST] = {
                {JSON_FIELD_CARD_INFO_CARD_ID, GetCardInfoCardID, NULL},
                {JSON_FIELD_CARD_INFO_CARD_CHECK_DIGIT, GetCardInfoCardIDCheckDigit, NULL},
                {JSON_FIELD_CARD_INFO_CARD_TYPE, GetCardInfoCardType, NULL},
                {JSON_FIELD_CARD_INFO_PERSONAL_BITS, GetCardInfoPersonalBits, NULL},
                {JSON_FIELD_CARD_INFO_MESSAGE_TYPE, GetCardInfoMessageType, NULL},
                {JSON_FIELD_CARD_INFO_IS_AUTHORISED, GetCardInfoIsAuthorised, NULL},
                {JSON_FIELD_CARD_INFO_IS_PAIRED, GetCardInfoIsPaired, NULL},
                {JSON_FIELD_CARD_INFO_SUBSCRIBER_ID, GetCardInfoSubscriberID, NULL},
                {JSON_FIELD_CARD_INFO_CARD_STATUS, GetCardInfoCardStatus, NULL},
#ifdef FEATURE_IVG
                {JSON_FIELD_CARD_INFO_REG_TEL_NUM, GetCardInfoRegisteredMobileNumber, NULL},
                {JSON_FIELD_CARD_INFO_CUSTOMER_ID, GetCardInfoCustomerID, NULL},
#endif /* FEATURE_IVG */
                {JSON_FIELD_PIN_INFO_TRIES_LEFT, GetPINTriesLeft, NULL},
                {JSON_FIELD_PIN_INFO_IS_PIN_ENABLED, GetPINIsPinEnabled, NULL},
                {JSON_FIELD_PIN_INFO_TIME_LEFT, GetPINTimeLeft, NULL},
            };

/* All NetworkInfo attribute properties */
static JSPA_ATTRIBUTE_PROPERTY f_jspa_network_property[MAX_JSPA_NETWORKINFO_PROPERTY_LIST] = {
                {JSON_FIELD_NETWORK_INFO_IP_ADDRESS, GetNetworkInfoIPAddress, NULL},
                {JSON_FIELD_NETWORK_INFO_IP_SUBNET_MASK, GetNetworkInfoSubnetMask, NULL},
                {JSON_FIELD_NETWORK_INFO_DEFAULT_GATEWAY, GetNetworkInfoDefaultGateway, NULL},
                {JSON_FIELD_NETWORK_INFO_PRIMARY_DNS_SERVER, GetNetworkInfoPrimaryDnsServer, NULL},
                {JSON_FIELD_NETWORK_INFO_SECONDARY_DNS_SERVER, GetNetworkInfoSecondaryDnsServer, NULL},
            };

/* All ActSysCtxInfo attribute properties */
static JSPA_ATTRIBUTE_PROPERTY f_jspa_actsysctx_property[MAX_JSPA_ACTIVE_SYSTEM_CONTEXTINFO_PROPERTY_LIST] = {
                {JSON_FIELD_ACT_SYS_CONXT_ITEM_TYPE, GetActiveContextItemType, NULL},
                {JSON_FIELD_ACT_SYS_CONXT_SERVICE_ID, GetActiveContextServiceId, NULL},
                {JSON_FIELD_ACT_SYS_CONXT_CONTENT_ID, GetActiveContextContentId, NULL},
                {JSON_FIELD_ACT_SYS_CONXT_CONTENT_INSTANCE_ID, GetActiveContextContentInstanceId, NULL},
                {JSON_FIELD_ACT_SYS_CONXT_URI, GetActiveContextUri, NULL},
            };

/* Core to application ca problem message */
static
    CORE_TO_APP_CA_MSG f_ca_viewing_problem_ca_msg_map_table[CA_VIEWING_PROBLEM_CA_MSG_MAP_TABLE_SIZE]   = CA_VIEWING_PROBLEM_CA_MSG_MAP_TABLE_VALUE;

/* Core to application ca display message */
static
    CORE_TO_APP_CA_MSG f_ca_display_ca_msg_map_table[CA_DISPLAY_CA_MSG_MAP_TABLE_SIZE]   = CA_DISPLAY_CA_MSG_MAP_TABLE_VALUE;

/* Core to application card ca message */
static
    CORE_TO_APP_CA_MSG f_card_ca_msg_map_table[CARD_CA_MSG_MAP_TABLE_SIZE]               = CARD_CA_MSG_MAP_TABLE_VALUE;

/***************** Global Functions Definitions *******************/

/******************************************************************************
 *  Function Name : VWSS_JSPA_GetSTBInfo
 *****************************************************************************/
 /*!
 *  \brief          An interface to get STB Info and form JSON response
 *
 *  \param[IN]      request_params - JSPA Request params
 *
 *  \param[IN]      json_resp - JSON buffer
 *
 *
 *  \return         status
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_JSPA_GetSTBInfo(VWSS_SP_REQUEST_PARAMS *request_params,
                        VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    UBYTE jspa_index = 0;
    ULONG property_list_mask = 0;

    VWSS_LOG_FN_ENTRY();

    if( !VWS_UTIL_IsValidRequest(request_params) || !json_resp || !request_params->path )
    {
        VWSS_LOG_ERROR(("VWSS_JSPA_GetSTBInfo failed   Invalid Input Params !!!"));
        return status;
    }
    else if(VWSS_API_STATUS_OK != (status = CreatePropertyMaskFromJSPAQuery(
                            request_params, JSPA_REQUEST_TYPE_STB_INFO,
                            (ULONG *)&property_list_mask)))
    {
        VWSS_LOG_ERROR(("CreatePropertyMaskFromJSPAQuery failed !!"));
        status = VWSS_API_STATUS_ERROR;
    }
    else
    {
        if(VWS_STATUS_OK != VWS_JSON_StartObject(json_resp))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject failed !!"));
            status = VWSS_API_STATUS_ERROR;
        }
        else if (property_list_mask == MASK_ALL_PROPERTIES)
        {
            status = GetSTBInfoAndComposeJson(json_resp);
        }
        else
        {
            for(jspa_index = 0; (property_list_mask &&
                (jspa_index < MAX_JSPA_STBINFO_PROPERTY_LIST)); jspa_index++)
            {

                /* Calling approriate function as per property_list_mask */
                if ((property_list_mask & 1) && (VWSS_API_STATUS_OK !=
                    (status = f_jspa_stb_property[jspa_index].get_callbackfun(json_resp))))
                {
                    VWSS_LOG_ERROR((" Failed in f_jspa_stb_property index[%d] ",jspa_index));
                    break;
                }
                property_list_mask >>= 1;
            }
            }

        if((status == VWSS_API_STATUS_OK) &&
            (VWS_STATUS_OK != VWS_JSON_EndObject(json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_EndObject failed !!"));
                status = VWSS_API_STATUS_ERROR;
            }
        }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : VWSS_JSPA_GetHDMIInfo
 *****************************************************************************/
 /*!
 *  \brief          An interface to get HDMI Info and form JSON response
 *
 *  \param[IN]      request_params - JSPA Request params
 *
 *  \param[IN]      json_resp - JSON buffer
 *
 *
 *  \return         status
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_JSPA_GetHDMIInfo(VWSS_SP_REQUEST_PARAMS *request_params,
                                    VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    UBYTE jspa_index = 0;
    ULONG property_list_mask = 0;

    VWSS_LOG_FN_ENTRY();

    if( !VWS_UTIL_IsValidRequest(request_params) || !json_resp || !request_params->path)
    {
        VWSS_LOG_ERROR(("VWSS_JSPA_GetHDMIInfo failed   Invalid Input Params !!!"));
        return status;
    }
    else if(VWSS_API_STATUS_OK != (status = CreatePropertyMaskFromJSPAQuery(
                        request_params, JSPA_REQUEST_TYPE_HDMI_INFO,
                        (ULONG *)&property_list_mask)))
    {
        VWSS_LOG_ERROR(("CreatePropertyMaskFromJSPAQuery failed !!"));
    }
    else
    {
        if(VWS_STATUS_OK != VWS_JSON_StartObject(json_resp))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject failed !!"));
        }
        else if (property_list_mask == MASK_ALL_PROPERTIES)
        {
            status = GetHDMIInfoAndComposeJson(json_resp);
        }
        else
        {
            for(jspa_index = 0; (property_list_mask &&
                (jspa_index < MAX_JSPA_HDMIINFO_PROPERTY_LIST)); jspa_index++)
            {
                /* Calling approriate function as per property_list_mask */
                if ((property_list_mask & 1) && (VWSS_API_STATUS_OK !=
                    (status = f_jspa_hdmi_property[jspa_index].get_callbackfun(json_resp))))
                {
                    VWSS_LOG_ERROR((" Failed in f_jspa_hdmi_property index[%d] ",jspa_index));
                    break;
                }
                property_list_mask >>= 1;
            }
        }

        if((status == VWSS_API_STATUS_OK) &&
            (VWS_STATUS_OK != VWS_JSON_EndObject(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject failed !!"));
            status = VWSS_API_STATUS_ERROR;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : VWSS_JSPA_GetAudioControl
 *****************************************************************************/
 /*!
 *  \brief          An interface to get audio control and form JSON response
 *
 *  \param[IN]      request_params - JSPA Request params
 *
 *  \param[IN]      json_resp - JSON buffer
 *
 *
 *  \return         status
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_JSPA_GetAudioControl(VWSS_SP_REQUEST_PARAMS *request_params,
                                    VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    UBYTE jspa_index = 0;
    ULONG property_list_mask = 0;

    VWSS_LOG_FN_ENTRY();

    if( !VWS_UTIL_IsValidRequest(request_params) || !json_resp || !request_params->path)
    {
        VWSS_LOG_ERROR(("VWSS_JSPA_GetAudioControl failed   Invalid Input Params !!!"));
        return status;
    }
    else if(VWSS_API_STATUS_OK !=
        (status = CreatePropertyMaskFromJSPAQuery(request_params,
        JSPA_REQUEST_TYPE_AUDIO_CONTROL, (ULONG *)&property_list_mask)))
    {
        VWSS_LOG_ERROR(("CreatePropertyMaskFromJSPAQuery failed !!"));
        status = VWSS_API_STATUS_ERROR;
    }
    else
    {
        if(VWS_STATUS_OK != VWS_JSON_StartObject(json_resp))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject failed !!"));
            status = VWSS_API_STATUS_ERROR;
        }
        else
        {
            for(jspa_index = 0; (property_list_mask &&
                (jspa_index < MAX_JSPA_AUDIO_PROPERTY_LIST)); jspa_index++)
            {
                /* Calling approriate function as per property_list_mask */
                if ((property_list_mask & 1) && (VWSS_API_STATUS_OK !=
                    (status = f_jspa_audio_property[jspa_index].get_callbackfun(json_resp))))
                {
                    VWSS_LOG_ERROR((" Failed in f_jspa_hdmi_property index[%d] ",jspa_index));
                    break;
                }
                property_list_mask >>= 1;
            }
            }

        if((status == VWSS_API_STATUS_OK) &&
            (VWS_STATUS_OK != VWS_JSON_EndObject(json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_EndObject failed !!"));
                status = VWSS_API_STATUS_ERROR;
            }
        }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : VWSS_JSPA_SetAudioControl
 *****************************************************************************/
 /*!
 *  \brief          An interface to set audio control
 *
 *  \param[IN]      request_params - JSPA Request params
 *
 *  \param[IN]      json_resp - JSON buffer
 *
 *
 *  \return         status
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_JSPA_SetAudioControl(VWSS_SP_REQUEST_PARAMS *request_params,
                                    VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    SYSTEMUTIL_CTX_Context sysutil_ctx = {0};
    SYSTEMUTIL_JSON_Item json = NULL;

    VWSS_LOG_FN_ENTRY();

    if( !VWS_UTIL_IsValidRequest(request_params) || !json_resp || !request_params->path)
    {
        VWSS_LOG_ERROR(("VWSS_JSPA_SetAudioControl failed   Invalid Input Params !!!"));
        return status;
    }
    else if (VWS_STATUS_OK != VWS_ctxGet(&sysutil_ctx))
    {
        VWSS_LOG_ERROR(("VWS_ctxGet status=%u", status));
        return status;
    }
    else if (!(json = SYSTEMUTIL_JSON_Parse(request_params->payload, sysutil_ctx)))
    {
        VWSS_LOG_ERROR(("SYSTEMUTIL_JSON_Parse error, body=%s, %p",
            request_params->payload, sysutil_ctx));
    }
    else if (VWSS_API_STATUS_OK !=
        (status = ParseJSPAPayloadAndSave(request_params,
        JSPA_REQUEST_TYPE_AUDIO_CONTROL, json, NULL)))
    {
        VWSS_LOG_ERROR(("ParseJSPAPayloadAndSave failed !!"));
    }

    if (json != NULL)
    {
        SYSTEMUTIL_JSON_Item_Delete(json);
        json = NULL;
    }

    VWS_ctxRelease();

    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_JSPA_ProcessPowerMngrRequest(VWSS_SP_REQUEST_PARAMS *request_params,
                        VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    OPERATING_MODES stbMode = 0;
    ULONG property_list_mask = 0;

    VWSS_LOG_FN_ENTRY();

    if( !VWS_UTIL_IsValidRequest(request_params) || !json_resp || !request_params->path)
    {
        VWSS_LOG_ERROR(("VWS_JSPA_GetHDMIInfo failed   Invalid Input Params !!!"));
        return status;
    }
    /* Chk if its Get stb power mode query */
    else if(STRCMP(request_params->method, HTTP_REQ_GET) &&
        STRCMP(request_params->path, JSPA_QUERY_GET_POWERMODE))
    {
        status = GetPowerModeAndComposeJson(json_resp);
    }
    /* Chk if its Set standby mode query */
    else if(STRCMP(request_params->method, HTTP_REQ_POST) &&
        (VWSS_API_STATUS_OK != (status =
        ProcessJspaPathAndSetStbMode(request_params,json_resp))))
    {
        VWSS_LOG_ERROR(("ProcessJspaPathAndSetStbMode failed    !!!"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : VWSS_JSPA_GetVideoControl
 *****************************************************************************/
 /*!
 *  \brief          An interface to get video control information and form JSON response
 *
 *  \param[IN]      request_params - JSPA Request params
 *
 *  \param[OUT]      json_resp - JSON buffer
 *
 *
 *  \return         status
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_JSPA_GetVideoControl(VWSS_SP_REQUEST_PARAMS *request_params,
                                    VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    UBYTE jspa_index = 0;
    ULONG property_list_mask = 0;

    VWSS_LOG_FN_ENTRY();

    if( !VWS_UTIL_IsValidRequest(request_params) || !json_resp || !request_params->path)
    {
        VWSS_LOG_ERROR(("VWSS_JSPA_GetVideoControl failed   Invalid Input Params !!!"));
        return status;
    }
    else if(VWSS_API_STATUS_OK !=
        (status = CreatePropertyMaskFromJSPAQuery(request_params,
        JSPA_REQUEST_TYPE_VIDEO_CONTROL, (ULONG *)&property_list_mask)))
    {
        VWSS_LOG_ERROR(("CreatePropertyMaskFromJSPAQuery failed !!"));
        status = VWSS_API_STATUS_ERROR;
    }
    else
    {
        if(VWS_STATUS_OK != VWS_JSON_StartObject(json_resp))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject failed !!"));
            status = VWSS_API_STATUS_ERROR;
        }
        else if (property_list_mask == MASK_ALL_PROPERTIES)
        {
            /* Get All the attributes of Video Control*/
            status = GetVideoControlInfoAndComposeJson(json_resp);
        }
        else
        {
            for(jspa_index = 0; (property_list_mask &&
                (jspa_index < MAX_JSPA_VIDEO_PROPERTY_LIST)); jspa_index++)
            {
                /* Calling approriate function as per property_list_mask */
                if ((property_list_mask & 1) && (VWSS_API_STATUS_OK !=
                    (status = f_jspa_video_property[jspa_index].get_callbackfun(json_resp))))
                {
                    VWSS_LOG_ERROR((" Failed in f_jspa_video_property index[%d] ",jspa_index));
                    break;
                }
                property_list_mask >>= 1;
            }
        }

        if((status == VWSS_API_STATUS_OK) &&
            (VWS_STATUS_OK != VWS_JSON_EndObject(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject failed !!"));
            status = VWSS_API_STATUS_ERROR;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : VWSS_JSPA_SetVideoControl
 *****************************************************************************/
 /*!
 *  \brief          An interface to set audio control
 *
 *  \param[IN]      request_params - JSPA Request params
 *
 *  \param[IN]      json_resp - JSON buffer
 *
 *
 *  \return         status
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_JSPA_SetVideoControl(VWSS_SP_REQUEST_PARAMS *request_params,
                                    VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    SYSTEMUTIL_CTX_Context sysutil_ctx = {0};
    SYSTEMUTIL_JSON_Item json = NULL;
    JSPA_VIDEO_CONTROL_INFO video_control_info = {0};
    USHORT jspa_index = 0;

    VWSS_LOG_FN_ENTRY();

    if( !VWS_UTIL_IsValidRequest(request_params) || !json_resp || !request_params->path)
    {
        VWSS_LOG_ERROR(("VWSS_JSPA_SetAudioControl failed   Invalid Input Params !!!"));
        return status;
    }
    else if (VWS_STATUS_OK != VWS_ctxGet(&sysutil_ctx))
    {
        VWSS_LOG_ERROR(("VWS_ctxGet status=%u", status));
        return status;
    }
    else if (!(json = SYSTEMUTIL_JSON_Parse(request_params->payload, sysutil_ctx)))
    {
        VWSS_LOG_ERROR(("SYSTEMUTIL_JSON_Parse error, body=%s, %p",
            request_params->payload, sysutil_ctx));
    }
    else if (VWSS_API_STATUS_OK !=
        (status = ParseJSPAPayloadAndSave(request_params,
        JSPA_REQUEST_TYPE_VIDEO_CONTROL, json, (void *)&video_control_info)))
    {
        VWSS_LOG_ERROR(("ParseJSPAPayloadAndSave failed !!"));
    }
    else if (video_control_info.commitMask == JSPA_PROPERTY_ALL_VIDEO_CONTROL_INFO)
    {
        /*Sets all the video control attributes */
        if (VWSS_API_STATUS_OK !=(status = SetVideoControlAttributes(video_control_info)))
        {
            VWSS_LOG_ERROR(("SetVideoControlAttributes failed !!"));
        }
    }
    else
    {
        for(jspa_index = 0; jspa_index < MAX_JSPA_AUDIO_PROPERTY_LIST; jspa_index++)
        {
            /* calls the appropriate function depending on given attributes to set */
            if ((video_control_info.commitMask >> jspa_index) & 1)
            {
                status = f_jspa_video_property[jspa_index].set_callbackfun(&video_control_info.value[jspa_index]);

                if(status != VWSS_API_STATUS_OK)
                {
                    VWSS_LOG_ERROR(("Video Conrol Set Failed status=0x%x", status));
                    break;
                }
            }
        }
    }

    if (json != NULL)
    {
        SYSTEMUTIL_JSON_Item_Delete(json);
        json = NULL;
    }

    VWS_ctxRelease();
    VWSS_LOG_FN_EXIT(status);
    return status;
}

 /******************************************************************************
  *  Function Name : VWSS_JSPA_GetCardInfo
  *****************************************************************************/
  /*!
  *  \brief          An interface to get Card Info
  *
  *  \param[IN]      request_params - JSPA Request params
  *
  *  \param[IN]      json_resp - JSON buffer
  *
  *
  *  \return         status
  *
  *****************************************************************************/
 SYSTEM_STATUS VWSS_JSPA_GetCardInfo(VWSS_SP_REQUEST_PARAMS *request_params,
                                     VWS_JSON_Context_t *json_resp)
 {
     SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
     UBYTE jspa_index = 0;
     ULONG property_list_mask = 0;

     VWSS_LOG_FN_ENTRY();

     VWSS_LOG_INFO(("Start!!"));
     if( !VWS_UTIL_IsValidRequest(request_params) || !json_resp || !request_params->path)
     {
         VWSS_LOG_ERROR(("VWS_UTIL_IsValidRequest failed     Invalid Input Params !!!"));
         return status;
     }
     else if(VWSS_API_STATUS_OK != (status = CreatePropertyMaskFromJSPAQuery(
                         request_params, JSPA_REQUEST_TYPE_CARD_INFO,
                         (ULONG *)&property_list_mask)))
     {
         VWSS_LOG_ERROR(("CreatePropertyMaskFromJSPAQuery failed !!"));
     }
     else
     {
         if(VWS_STATUS_OK != VWS_JSON_StartObject(json_resp))
         {
             VWSS_LOG_ERROR(("VWS_JSON_StartObject failed !!"));
         }
         else if (property_list_mask == MASK_ALL_PROPERTIES)
         {
             status = GetCardInfoAndComposeJson(json_resp);
             status |= GetPINInfoAndComposeJson(json_resp);
         }
         else
         {
             for(jspa_index = 0; (property_list_mask &&
                 (jspa_index < MAX_JSPA_CARDINFO_PROPERTY_LIST)); jspa_index++)
             {
                 /* Calling approriate function as per property_list_mask */
                 if ((property_list_mask & 1) && (VWSS_API_STATUS_OK !=
                     (status = f_jspa_card_property[jspa_index].get_callbackfun(json_resp))))
                 {
                     VWSS_LOG_ERROR((" Failed in f_jspa_card_property index[%d] ",jspa_index));
                     break;
                 }
                 property_list_mask >>= 1;
             }
         }

         if((status == VWSS_API_STATUS_OK) &&
             (VWS_STATUS_OK != VWS_JSON_EndObject(json_resp)))
         {
             VWSS_LOG_ERROR(("VWS_JSON_EndObject failed !!"));
             status = VWSS_API_STATUS_ERROR;
         }
     }

     VWSS_LOG_FN_EXIT(status);
     return status;
 }


 /******************************************************************************
  *  Function Name : VWSS_JSPA_GetNetworkInfo
  *****************************************************************************/
  /*!
  *  \brief          An interface to get Netowrk Info
  *
  *  \param[IN]      request_params - JSPA Request params
  *
  *  \param[IN]      json_resp - JSON buffer
  *
  *
  *  \return         status
  *
  *****************************************************************************/
 SYSTEM_STATUS VWSS_JSPA_GetNetworkInfo(VWSS_SP_REQUEST_PARAMS *request_params,
                                     VWS_JSON_Context_t *json_resp)
 {
     SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
     UBYTE jspa_index = 0;
     ULONG property_list_mask = 0;

     VWSS_LOG_FN_ENTRY();

     VWSS_LOG_INFO(("Start!!"));
     if( !VWS_UTIL_IsValidRequest(request_params) || !json_resp || !request_params->path)
     {
         VWSS_LOG_ERROR(("VWS_UTIL_IsValidRequest failed     Invalid Input Params !!!"));
         return status;
     }
     else if(VWSS_API_STATUS_OK != (status = CreatePropertyMaskFromJSPAQuery(
                         request_params, JSPA_REQUEST_TYPE_NETWORK_INFO,
                         (ULONG *)&property_list_mask)))
     {
         VWSS_LOG_ERROR(("CreatePropertyMaskFromJSPAQuery failed !!"));
     }
     else
     {
         if(VWS_STATUS_OK != VWS_JSON_StartObject(json_resp))
         {
             VWSS_LOG_ERROR(("VWS_JSON_StartObject failed !!"));
         }
         else if (property_list_mask == MASK_ALL_PROPERTIES)
         {
             status = GetNetworkInfoAndComposeJson(json_resp);
         }
         else
         {
             for(jspa_index = 0; (property_list_mask &&
                 (jspa_index < MAX_JSPA_NETWORKINFO_PROPERTY_LIST)); jspa_index++)
             {
                 /* Calling approriate function as per property_list_mask */
                 if ((property_list_mask & 1) && (VWSS_API_STATUS_OK !=
                     (status = f_jspa_network_property[jspa_index].get_callbackfun(json_resp))))
                 {
                     VWSS_LOG_ERROR((" Failed in f_jspa_network_property index[%d] ",jspa_index));
                     break;
                 }
                 property_list_mask >>= 1;
             }
         }

         if((status == VWSS_API_STATUS_OK) &&
             (VWS_STATUS_OK != VWS_JSON_EndObject(json_resp)))
         {
             VWSS_LOG_ERROR(("VWS_JSON_EndObject failed !!"));
             status = VWSS_API_STATUS_ERROR;
         }
     }

     VWSS_LOG_FN_EXIT(status);
     return status;
 }

 /******************************************************************************
  *  Function Name : VWSS_JSPA_GetActiveContextInfo
  *****************************************************************************/
  /*!
  *  \brief          An interface to get Active System Context Info
  *
  *  \param[IN]      request_params - JSPA Request params
  *
  *  \param[IN]      json_resp - JSON buffer
  *
  *
  *  \return         status
  *
  *****************************************************************************/
 SYSTEM_STATUS VWSS_JSPA_GetActiveContextInfo(VWSS_SP_REQUEST_PARAMS *request_params,
                                     VWS_JSON_Context_t *json_resp)
 {
     SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
     UBYTE jspa_index = 0;
     ULONG property_list_mask = 0;

     VWSS_LOG_FN_ENTRY();

     VWSS_LOG_INFO(("Start!!"));
     if( !VWS_UTIL_IsValidRequest(request_params) || !json_resp || !request_params->path)
     {
         VWSS_LOG_ERROR(("VWS_UTIL_IsValidRequest failed     Invalid Input Params !!!"));
         return status;
     }
     else if(VWSS_API_STATUS_OK != (status = CreatePropertyMaskFromJSPAQuery(
                         request_params, JSPA_REQUEST_TYPE_ACTIVE_SYSTEM_CONTEXT_INFO,
                         (ULONG *)&property_list_mask)))
     {
         VWSS_LOG_ERROR(("CreatePropertyMaskFromJSPAQuery failed !!"));
     }
     else
     {
         if(VWS_STATUS_OK != VWS_JSON_StartObject(json_resp))
         {
             VWSS_LOG_ERROR(("VWS_JSON_StartObject failed !!"));
         }
         else if (property_list_mask == MASK_ALL_PROPERTIES)
         {
             status = GetActiveContextInfoAndComposeJson(json_resp);
         }
         else
         {
             for(jspa_index = 0; (property_list_mask &&
                 (jspa_index < MAX_JSPA_ACTIVE_SYSTEM_CONTEXTINFO_PROPERTY_LIST)); jspa_index++)
             {
                 /* Calling approriate function as per property_list_mask */
                 if ((property_list_mask & 1) && (VWSS_API_STATUS_OK !=
                     (status = f_jspa_actsysctx_property[jspa_index].get_callbackfun(json_resp))))
                 {
                     VWSS_LOG_ERROR((" Failed in f_jspa_actsysctx_property index[%d] ",jspa_index));
                     break;
                 }
                 property_list_mask >>= 1;
             }
         }

         if((status == VWSS_API_STATUS_OK) &&
             (VWS_STATUS_OK != VWS_JSON_EndObject(json_resp)))
         {
             VWSS_LOG_ERROR(("VWS_JSON_EndObject failed !!"));
             status = VWSS_API_STATUS_ERROR;
         }
     }

     VWSS_LOG_FN_EXIT(status);
     return status;
 }

 /***************** Static Functions Definitions *******************/

 static SYSTEM_STATUS SetCardInfoMask(const UBYTE *param_value,
                         USHORT param_value_len, ULONG *property_list_mask)
 {
     SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
     USHORT offset = 0, return_val=0, jspa_index = 0;
     UBYTE keyword[MAX_STRING_LENG] = {0};

     VWSS_LOG_FN_ENTRY();

     while(return_val = VWSS_UTIL_GetTokenFromPath((UBYTE *)(param_value+offset),
                         COMMA_DELIMITER, (MAX_STRING_LENG - 1), (UBYTE *)&keyword))
     {
         offset+=return_val;

         for(jspa_index = 0; jspa_index < MAX_JSPA_CARDINFO_PROPERTY_LIST; jspa_index++)
         {
             VWSS_LOG_INFO(("%s %s ",keyword, f_jspa_card_property[jspa_index].property_name));
             if(STRCMP(keyword, f_jspa_card_property[jspa_index].property_name))
             {
                 VWSS_LOG_INFO((" Card Property Found [%s] ",keyword));

                 /* Setting property associated bit in the property list */
                 *property_list_mask |= 1 << jspa_index;
                 status = VWSS_API_STATUS_OK;
                 break;
             }
         }

         if(jspa_index == MAX_JSPA_CARDINFO_PROPERTY_LIST)
         {
             status = VWSS_API_STATUS_INVALID_PARAMETER;
             VWSS_LOG_ERROR((" Invalid Param Value[%s] ",keyword));
             break;
         }
     }

     VWSS_LOG_FN_EXIT(status);
     return status;
 }

 static SYSTEM_STATUS SetNetworkInfoMask(const UBYTE *param_value,
                         USHORT param_value_len, ULONG *property_list_mask)
 {
     SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
     USHORT offset = 0, return_val=0, jspa_index = 0;
     UBYTE keyword[MAX_STRING_LENG] = {0};

     VWSS_LOG_FN_ENTRY();

     while(return_val = VWSS_UTIL_GetTokenFromPath((UBYTE *)(param_value+offset),
                         COMMA_DELIMITER, (MAX_STRING_LENG - 1), (UBYTE *)&keyword))
     {
         offset+=return_val;

         for(jspa_index = 0; jspa_index < MAX_JSPA_NETWORKINFO_PROPERTY_LIST; jspa_index++)
         {
             VWSS_LOG_INFO(("%s %s ",keyword, f_jspa_network_property[jspa_index].property_name));
             if(STRCMP(keyword, f_jspa_network_property[jspa_index].property_name))
             {
                 VWSS_LOG_INFO((" Network Property Found [%s] ",keyword));

                 /* Setting property associated bit in the property list */
                 *property_list_mask |= 1 << jspa_index;
                 status = VWSS_API_STATUS_OK;
                 break;
             }
         }

         if(jspa_index == MAX_JSPA_NETWORKINFO_PROPERTY_LIST)
         {
             status = VWSS_API_STATUS_INVALID_PARAMETER;
             VWSS_LOG_ERROR((" Invalid Param Value[%s] ",keyword));
             break;
         }
     }

     VWSS_LOG_FN_EXIT(status);
     return status;
 }

 static SYSTEM_STATUS SetActiveContextInfoMask(const UBYTE *param_value,
                         USHORT param_value_len, ULONG *property_list_mask)
 {
     SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
     USHORT offset = 0, return_val=0, jspa_index = 0;
     UBYTE keyword[MAX_STRING_LENG] = {0};

     VWSS_LOG_FN_ENTRY();

     while(return_val = VWSS_UTIL_GetTokenFromPath((UBYTE *)(param_value+offset),
                         COMMA_DELIMITER, (MAX_STRING_LENG - 1), (UBYTE *)&keyword))
     {
         offset+=return_val;

         for(jspa_index = 0; jspa_index < MAX_JSPA_ACTIVE_SYSTEM_CONTEXTINFO_PROPERTY_LIST; jspa_index++)
         {
             VWSS_LOG_INFO(("%s %s ",keyword, f_jspa_actsysctx_property[jspa_index].property_name));
             if(STRCMP(keyword, f_jspa_actsysctx_property[jspa_index].property_name))
             {
                 VWSS_LOG_INFO((" Card Property Found [%s] ",keyword));

                 /* Setting property associated bit in the property list */
                 *property_list_mask |= 1 << jspa_index;
                 status = VWSS_API_STATUS_OK;
                 break;
             }
         }

         if(jspa_index == MAX_JSPA_ACTIVE_SYSTEM_CONTEXTINFO_PROPERTY_LIST)
         {
             status = VWSS_API_STATUS_INVALID_PARAMETER;
             VWSS_LOG_ERROR((" Invalid Param Value[%s] ",keyword));
             break;
         }
     }

     VWSS_LOG_FN_EXIT(status);
     return status;
 }

static SYSTEM_STATUS SetSTBInfoMask(const UBYTE *param_value,
                    USHORT param_value_len, ULONG *property_list_mask)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    USHORT offset = 0, return_val=0, jspa_index = 0;
    UBYTE keyword[MAX_STRING_LENG] = {0};

    VWSS_LOG_FN_ENTRY();

    while(return_val = VWSS_UTIL_GetTokenFromPath((UBYTE *)(param_value+offset), COMMA_DELIMITER, (MAX_STRING_LENG - 1), (UBYTE *)&keyword))
    {
        offset+=return_val;

        for(jspa_index = 0; jspa_index < MAX_JSPA_STBINFO_PROPERTY_LIST; jspa_index++)
        {
            if (STRCMP(keyword, f_jspa_stb_property[jspa_index].property_name))
            {
                VWSS_LOG_INFO((" STB Property Found [%s] ",keyword));

                /* Setting property associated bit in the property list */
                *property_list_mask |= 1 << jspa_index;
                status = VWSS_API_STATUS_OK;
                break;
            }
        }

        if(jspa_index == MAX_JSPA_STBINFO_PROPERTY_LIST)
        {
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            VWSS_LOG_ERROR((" Invalid Param Value[%s] ",keyword));
            break;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS SetHDMIInfoMask(const UBYTE *param_value,
                        USHORT param_value_len, ULONG *property_list_mask)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    USHORT offset = 0, return_val=0, jspa_index = 0;
    UBYTE keyword[MAX_STRING_LENG] = {0};

    VWSS_LOG_FN_ENTRY();

    while(return_val = VWSS_UTIL_GetTokenFromPath((UBYTE *)(param_value+offset),
                        COMMA_DELIMITER, (MAX_STRING_LENG - 1), (UBYTE *)&keyword))
    {
        offset+=return_val;

        for(jspa_index = 0; jspa_index < MAX_JSPA_HDMIINFO_PROPERTY_LIST; jspa_index++)
        {
            if(STRCMP(keyword, f_jspa_hdmi_property[jspa_index].property_name))
            {
                VWSS_LOG_INFO((" HDMI Property Found [%s] ",keyword));

                /* Setting property associated bit in the property list */
                *property_list_mask |= 1 << jspa_index;
                status = VWSS_API_STATUS_OK;
                break;
            }
        }

        if(jspa_index == MAX_JSPA_HDMIINFO_PROPERTY_LIST)
        {
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            VWSS_LOG_ERROR((" Invalid Param Value[%s] ",keyword));
            break;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS SetAudioControlMask(const UBYTE *param_value,
    USHORT param_value_len, ULONG *property_list_mask)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    USHORT offset = 0, return_val=0, jspa_index = 0;
    UBYTE keyword[MAX_STRING_LENG] = {0};

    VWSS_LOG_FN_ENTRY();

    while(return_val = VWSS_UTIL_GetTokenFromPath((UBYTE *)(param_value+offset), COMMA_DELIMITER, (MAX_STRING_LENG - 1), (UBYTE *)&keyword))
    {
        offset+=return_val;

        for(jspa_index = 0; jspa_index < MAX_JSPA_AUDIO_PROPERTY_LIST; jspa_index++)
        {
            if(STRCMP(keyword, f_jspa_audio_property[jspa_index].property_name))
            {
                VWSS_LOG_INFO((" Property Found [%s] ",keyword));

                /* Setting property associated bit in the property list */
                *property_list_mask |= 1 << jspa_index;
                status = VWSS_API_STATUS_OK;
                break;
            }
        }

        if(jspa_index == MAX_JSPA_AUDIO_PROPERTY_LIST)
        {
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            VWSS_LOG_ERROR((" Invalid Param Value[%s] ",keyword));
            break;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS SetVideoControlMask( const UBYTE *param_value,
                        USHORT param_value_len, ULONG *property_list_mask)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    USHORT offset = 0, return_val=0, jspa_index = 0;
    UBYTE keyword[MAX_STRING_LENG] = {0};

    VWSS_LOG_FN_ENTRY();

    while(return_val = VWSS_UTIL_GetTokenFromPath((UBYTE *)(param_value+offset), COMMA_DELIMITER, (MAX_STRING_LENG - 1), (UBYTE *)&keyword))
    {
        offset+=return_val;

        for(jspa_index = 0; jspa_index < MAX_JSPA_VIDEO_PROPERTY_LIST; jspa_index++)
        {
            if(STRCMP(keyword, f_jspa_video_property[jspa_index].property_name))
            {
                VWSS_LOG_INFO((" Property Found [%s] ",keyword));

                /* Setting property associated bit in the property list */
                *property_list_mask |= 1 << jspa_index;
                status = VWSS_API_STATUS_OK;
                break;
            }
        }

        if(jspa_index == MAX_JSPA_VIDEO_PROPERTY_LIST)
        {
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            VWSS_LOG_ERROR((" Invalid Param Value[%s] ",keyword));
            break;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS CreatePropertyMaskFromJSPAQuery(
                                    VWSS_SP_REQUEST_PARAMS *request_params,
                                    JSPA_REQUEST_TYPE request_type,
                                    ULONG *property_list_mask )
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    USHORT jspa_index = 0;
    USHORT param_name_len  = 0;
    USHORT param_value_len = 0;
    USHORT query_offset = 0;
    const UBYTE *param_name = NULL;
    const UBYTE *param_value = NULL;
    USHORT escaped_query_length = 0;
    UBYTE *escaped_query = NULL;

    VWSS_LOG_FN_ENTRY();

    if (request_type >= JSPA_REQUEST_TYPE_LAST)
    {
        VWSS_LOG_ERROR(("ParseCMDCQuery: Invalid params "));
        return status;
    }

    if( request_params->query && ((request_params->query_length-1) > 0))
    {
        if((escaped_query = (UBYTE *)VWSS_UTIL_UnescapeString(
            request_params->query, &request_params->query_length)) == NULL)
        {
            VWSS_LOG_ERROR(("ParseCMDCQuery: UnescapeString Failed "));
        }
        else
        {
        escaped_query_length = strlen(escaped_query);
        do
        {
                VWS_UTIL_ParseRestfulQueryString(escaped_query, escaped_query_length,
                                    &query_offset, &param_name, &param_name_len,
                                    &param_value, &param_value_len);

            if(param_value && param_value_len)
            {
                /* search for attributes in query */
                if(IS_PARAM_PRESENT(param_name, JSPA_ATTRIBUTES, param_name_len))
                {
                        status = f_jspa_req_property[request_type].setmaskfunc(
                            param_value, param_value_len, property_list_mask);
                }
                else
                {
                        VWSS_LOG_ERROR(("Invalid Path(Should not come here). "));
                    }
                }
                else
                {
                    status = VWSS_API_STATUS_INVALID_PARAMETER;
                    VWSS_LOG_ERROR(("Invalid Param Name "));
                    break;
                }
           }while (query_offset+1 < request_params->query_length);
            }
    }
    else
    {
        /* Setting all properties associated bits in the property list */
        *property_list_mask = MASK_ALL_PROPERTIES;
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseJSPAPayloadAndSave(
                                VWSS_SP_REQUEST_PARAMS *request_params,
                                JSPA_REQUEST_TYPE jspa_req_type,
                                SYSTEMUTIL_JSON_Item json,
                                void *destination)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    USHORT jspa_index = 0;
    ULONG item_value = 0;

    VWSS_LOG_FN_ENTRY();

    if (!request_params->payload && !json)
    {
        VWSS_LOG_ERROR(("Invalid parameters"));
        return VWSS_API_STATUS_INVALID_PARAMETER;
    }

    switch(jspa_req_type)
    {
    case JSPA_REQUEST_TYPE_AUDIO_CONTROL:
        for(jspa_index = 0; jspa_index < MAX_JSPA_AUDIO_PROPERTY_LIST; jspa_index++)
        {
            /* Calling approriate function as per json item name in payload */
            if( VWSS_API_STATUS_OK ==  VWSS_UTIL_GetItemValueFromJSON
                (json, f_jspa_audio_property[jspa_index].property_name, (void *)&item_value))
            {
                    status = f_jspa_audio_property[jspa_index].set_callbackfun(&item_value);

                if(status != VWSS_API_STATUS_OK)
                {
                    VWSS_LOG_ERROR(("SET Failed status=0x%x", status));
                    break;
                }
            }
        }
        break;
    case JSPA_REQUEST_TYPE_VIDEO_CONTROL:
        for(jspa_index = 0; jspa_index < MAX_JSPA_VIDEO_PROPERTY_LIST; jspa_index++)
        {
            if( VWSS_API_STATUS_OK ==  VWSS_UTIL_GetItemValueFromJSON
                (json, f_jspa_video_property[jspa_index].property_name, (void *)&item_value))
            {
                ((JSPA_VIDEO_CONTROL_INFO *)destination)->value[jspa_index] = item_value;
                ((JSPA_VIDEO_CONTROL_INFO *)destination)->commitMask |=1 << jspa_index;
            }
        }
        break;
    default:
        status = VWSS_API_STATUS_INVALID_PARAMETER;
        VWSS_LOG_ERROR((" Invalid Param Value "));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetManufacturerName(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    UBYTE data[MAX_STB_PROP_DATA_LENGTH] = {0};
    ULONG length = 0;

    VWSS_LOG_FN_ENTRY();

    if(OK != ENGAPIDiagnosticsGetSTBProperty(PROPERTY_MANUFACTURER_NAME, (UBYTE *)&data, &length))
    {
        VWSS_LOG_ERROR(("ENGAPIDiagnosticsGetSTBProperty failed !!"));
    }
    else if(VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(json_resp,
            JSON_FIELD_MANUFACTURER_NAME, (UBYTE *)data))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed !!"));
    }
    else
    {
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetModelName(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    UBYTE data[MAX_STB_PROP_DATA_LENGTH] = {0};
    ULONG length = 0;

    VWSS_LOG_FN_ENTRY();

    if(OK != ENGAPIDiagnosticsGetSTBProperty(PROPERTY_MODEL_NAME, (UBYTE *)&data, &length))
    {
        VWSS_LOG_ERROR(("ENGAPIDiagnosticsGetSTBProperty failed !!"));
    }
    else if(VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(json_resp,
        JSON_FIELD_MODEL_NAME, (UBYTE *)data))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed !!"));
    }
    else
    {
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetHardwareVersion(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    DIAGNOSTICS_HARDWARE hardware_diagnostics = {0};

    VWSS_LOG_FN_ENTRY();

    if(OK != ENGAPIDiagnosticsGetHardwareDiagnostics(&hardware_diagnostics))
    {
        VWSS_LOG_ERROR(("ENGAPIDiagnosticsGetHardwareDiagnostics failed !!"));
    }
    else if(VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(json_resp,
        JSON_FIELD_HARDWARE_VERSION, (UBYTE *)&hardware_diagnostics.hardwareID))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed !!"));
    }
    else
    {
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetSerialNo(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    DIAGNOSTICS_HARDWARE hardware_diagnostics = {0};
    UBYTE num_as_str[MAX_STRING_LENG] = {0};

    VWSS_LOG_FN_ENTRY();

    if(OK != ENGAPIDiagnosticsGetHardwareDiagnostics(&hardware_diagnostics))
    {
        VWSS_LOG_ERROR(("ENGAPIDiagnosticsGetHardwareDiagnostics failed !!"));
    }
    else
    {
        LONG_INT_TO_STRING(num_as_str,hardware_diagnostics.serialNumber);
        if(VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(json_resp,
            JSON_FIELD_SERIAL_NO, (UBYTE *)&num_as_str))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed !!"));
        }
        else
        {
            status = VWSS_API_STATUS_OK;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetChipsetId(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    UBYTE data[MAX_STB_PROP_DATA_LENGTH] = {0};
    ULONG length = 0;

    VWSS_LOG_FN_ENTRY();

    if(OK != ENGAPIDiagnosticsGetCaChipId((UBYTE *)&data, &length))
    {
        VWSS_LOG_ERROR(("ENGAPIDiagnosticsGetCaChipId failed !!"));
    }
    else if(VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(json_resp,
            JSON_FIELD_CHIPSET_ID, (UBYTE *)data))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed !!"));
    }
    else
    {
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetSoftwareVersion(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    ULONG releaseNum = 0;
    UBYTE num_as_str[MAX_STRING_LENG] = {0};

    VWSS_LOG_FN_ENTRY();

    if(OK != ENGAPIDiagnosticsGetOriginalReleaseNumber(&releaseNum))
    {
        VWSS_LOG_ERROR(("ENGAPIDiagnosticsGetOriginalReleaseNumber failed !!"));
    }
    else
    {
        LONG_INT_TO_STRING(num_as_str,releaseNum);
        if(VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(json_resp,
            JSON_FIELD_SOFTWARE_VERSION, (UBYTE *)&num_as_str))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed !!"));
        }
        else
        {
            status = VWSS_API_STATUS_OK;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetLastSWUpdateDate(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    DIAGNOSTICS_SOFTWARE swDiagnostics = {{0}};
    UBYTE num_as_str[MAX_STRING_LENG] = {0};

    VWSS_LOG_FN_ENTRY();

    if(OK != ENGAPIDiagnosticsGetSoftwareDiagnostics(&swDiagnostics, RECVSOFTWARE))
    {
        VWSS_LOG_ERROR(("ENGAPIDiagnosticsGetSoftwareDiagnostics failed !!"));
    }
    else
    {
        LONG_INT_TO_STRING(num_as_str,swDiagnostics.componentVersionDate);
        if(VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(json_resp,
            JSON_FIELD_LAST_SWUPDATE_DATE, (UBYTE *)&num_as_str))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed !!"));
        }
        else
        {
            status = VWSS_API_STATUS_OK;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetCountryCode(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    COUNTRY_CODE countryCode = {{0}};
    UBYTE regionID = 0;
    UBYTE country_code[STR_LEN] = {0};

    VWSS_LOG_FN_ENTRY();

    if(OK != ENGAPIVideoguardGetCountryAndRegion(&countryCode, &regionID))
    {
        VWSS_LOG_ERROR(("ENGAPIVideoguardGetCountryAndRegion failed !!"));
    }
    else
    {
        strncpy(country_code,countryCode.country,STR_LEN-1);
        country_code[STR_LEN-1] = '\0';

        if(VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(json_resp,
            JSON_FIELD_COUNTRY, (UBYTE *)&country_code))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed !!"));
        }
        else
        {
            status = VWSS_API_STATUS_OK;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetRegionId(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    COUNTRY_CODE countryCode = {{0}};
    UBYTE regionID = 0;
    UBYTE num_as_str[MAX_STRING_LENG] = {0};

    VWSS_LOG_FN_ENTRY();

    if(OK != ENGAPIVideoguardGetCountryAndRegion(&countryCode, &regionID))
    {
        VWSS_LOG_ERROR(("ENGAPIVideoguardGetCountryAndRegion failed !!"));
    }
    else
    {
        SHORT_INT_TO_STRING(num_as_str,regionID);
        if(VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(json_resp,
            JSON_FIELD_REGION, (UBYTE *)num_as_str))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed !!"));
        }
        else
        {
            status = VWSS_API_STATUS_OK;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetStbId(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    UBYTE data[CA_STB_MAX_DATA_LENGTH] = {0};
    ULONG length = 0;

    VWSS_LOG_FN_ENTRY();

    if(OK != ENGAPIDiagnosticsGetCaStbId((UBYTE *)&data, &length))
    {
        VWSS_LOG_ERROR(("ENGAPIDiagnosticsGetCaStbId failed !!"));
    }
    else if(VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(json_resp,
            JSON_FIELD_STB_ID, (UBYTE *)data))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed !!"));
    }
    else
    {
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetSTBInfoAndComposeJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    UBYTE num_as_str[MAX_STRING_LENG] = {0};
    UBYTE regionID = 0;
    UBYTE country_code[STR_LEN] = {0};
    COUNTRY_CODE countryCode = {{0}};
    DIAGNOSTICS_HARDWARE hardware_diagnostics = {0};

    VWSS_LOG_FN_ENTRY();

    if(VWSS_API_STATUS_OK != GetManufacturerName(json_resp))
    {
        VWSS_LOG_ERROR(("GetManufacturerName failed !!"));
    }
    else if(VWSS_API_STATUS_OK != GetModelName(json_resp))
    {
        VWSS_LOG_ERROR(("GetModelName failed !!"));
    }
    else if(VWSS_API_STATUS_OK != GetChipsetId(json_resp))
    {
        VWSS_LOG_ERROR(("GetChipsetId failed !!"));
    }
    else if(VWSS_API_STATUS_OK != GetSoftwareVersion(json_resp))
    {
        VWSS_LOG_ERROR(("GetSoftwareVersion failed !!"));
    }
    else if(VWSS_API_STATUS_OK != GetLastSWUpdateDate(json_resp))
    {
        VWSS_LOG_ERROR(("GetStbId failed !!"));
    }
    else if(VWSS_API_STATUS_OK != GetStbId(json_resp))
    {
        VWSS_LOG_ERROR(("GetStbId failed !!"));
    }
    else if(OK != ENGAPIDiagnosticsGetHardwareDiagnostics(&hardware_diagnostics))
    {
        VWSS_LOG_ERROR(("ENGAPIDiagnosticsGetHardwareDiagnostics failed !!"));
    }
    else if(VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(json_resp,
        JSON_FIELD_HARDWARE_VERSION, (UBYTE *)&hardware_diagnostics.hardwareID))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed !!"));
    }
    else if(OK != ENGAPIVideoguardGetCountryAndRegion(&countryCode, &regionID))
    {
        VWSS_LOG_ERROR(("ENGAPIVideoguardGetCountryAndRegion failed !!"));
    }
    else
    {
        LONG_INT_TO_STRING(num_as_str,hardware_diagnostics.serialNumber);
        if(VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(json_resp,
            JSON_FIELD_SERIAL_NO, (UBYTE *)&num_as_str))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed !!"));
        }
        else
        {
            SHORT_INT_TO_STRING(num_as_str,regionID);
            strncpy(country_code,countryCode.country,STR_LEN-1);
            country_code[STR_LEN-1] = '\0';

            if(VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(json_resp,
                JSON_FIELD_COUNTRY, (UBYTE *)&country_code))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed !!"));
            }
            else if(VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(json_resp,
                JSON_FIELD_REGION, (UBYTE *)num_as_str))
            {
                VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed !!"));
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

static SYSTEM_STATUS GetPreferredHDResolution(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    VIDEO_MODE video_mode;
    USHORT preferred_HD_resolution = 0;

    VWSS_LOG_FN_ENTRY();

    if(OK != ENGAPIHIDEFGetActiveResolution(HDMI_AV_PORT, &video_mode))
    {
        VWSS_LOG_ERROR(("ENGAPIHIDEFGetActiveResolution failed !!"));
    }
    else if (VWSS_API_STATUS_OK != MapResolution(video_mode,
        &preferred_HD_resolution))
    {
        VWSS_LOG_ERROR(("MapResolution failed !!"));
        }
    else if (VWS_STATUS_OK != (VWS_Format_Uint32_Property_To_JSON(json_resp,
              JSON_FIELD_PREFERRED_HD_RESOLUTION, (uint32_t)preferred_HD_resolution)))
        {
            VWSS_LOG_ERROR(("Error in VWS_Format_Uint32_Property_To_JSON."));
        }
    else
    {
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetHDMIManufacturerName(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    DIAGNOSTIC_PARAMETER  diag_param = {{0}};
    BYTE manufacturer_name[EEDID_MANUFACTURER_SIZE] = {0};

    VWSS_LOG_FN_ENTRY();

    diag_param.eedid_diags.manufacturer = (char *)&manufacturer_name;
    if(OK != ENGAPIDiagnosticsGetEDIDDiagnostics(&diag_param))
    {
        VWSS_LOG_ERROR(("GetHDMIManufacturerName failed !!"));
    }
    else if (VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(json_resp,
            JSON_FIELD_MANUFACTURER_NAME, (const char *)diag_param.eedid_diags.manufacturer))
    {
        VWSS_LOG_ERROR(("Error in  VWS_Format_String_Property_To_JSON !!"));
    }
    else
    {
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetHDMISerialNo(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    DIAGNOSTIC_PARAMETER  diag_param = {{0}};
    BYTE serial_no[EEDID_SERIAL_NUMBER_SIZE]= {0};

    VWSS_LOG_FN_ENTRY();

    diag_param.eedid_diags.model = (char *)&serial_no;
    if(OK != ENGAPIDiagnosticsGetEDIDDiagnostics(&diag_param))
    {
        VWSS_LOG_ERROR(("GetHDMISerialNo failed !!"));
    }
    else if (VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(json_resp,
            JSON_FIELD_SERIAL_NO, (const char *)diag_param.eedid_diags.model))
    {
        VWSS_LOG_ERROR(("Error in  VWS_Format_String_Property_To_JSON !!"));
    }
    else
    {
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetHDMIConnectionState(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    DIAGNOSTIC_PARAMETER  diag_param = {{0}};
    USHORT hdmi_connection_state = 0;

    VWSS_LOG_FN_ENTRY();

    if(OK != ENGAPIDiagnosticsGetEDIDDiagnostics(&diag_param))
    {
        VWSS_LOG_ERROR(("ENGAPIDiagnosticsGetEDIDDiagnostics failed !!"));
    }
    else if (VWSS_API_STATUS_OK != (status = MapHDMIConnectionState(diag_param,
            &hdmi_connection_state)))
    {
        VWSS_LOG_ERROR(("MapHDMIConnectionState failed !!"));
    }
    else
    {
        if ((status == VWSS_API_STATUS_OK) &&
            (VWS_STATUS_OK != VWS_Format_Uint32_Property_To_JSON(json_resp,
            JSON_FIELD_HDMI_CONNECTION_STATE, (uint32_t)hdmi_connection_state)))
        {
            VWSS_LOG_ERROR(("Error in VWS_Format_Uint32_Property_To_JSON."));
            status = VWSS_API_STATUS_ERROR;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetHDCPState(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    DIAGNOSTIC_PARAMETER  diag_param = {{0}};
    USHORT hdcp_status = 0;

    VWSS_LOG_FN_ENTRY();

    if(OK != ENGAPIDiagnosticsGetEDIDDiagnostics(&diag_param))
    {
        VWSS_LOG_ERROR(("ENGAPIDiagnosticsGetEDIDDiagnostics failed !!"));
    }
    else if (VWSS_API_STATUS_OK != MapHdcpStatus(diag_param, &hdcp_status))
    {
        VWSS_LOG_ERROR(("MapHdcpStatus failed !!"));
    }
    if (VWS_STATUS_OK != VWS_Format_Uint32_Property_To_JSON(json_resp,
        JSON_FIELD_HDCP_STATE, (uint32_t)hdcp_status))
    {
        VWSS_LOG_ERROR(("Error in VWS_Format_Uint32_Property_To_JSON."));
    }
    else
    {
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetHDMIInfoAndComposeJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    USHORT preferred_HD_resolution = 0;
    USHORT hdmi_connection_state = 0;
    USHORT hdcp_status = 0;
    BYTE serial_no[EEDID_SERIAL_NUMBER_SIZE]= {0};
    BYTE manufacturer_name[EEDID_MANUFACTURER_SIZE] = {0};
    VIDEO_MODE video_mode;
    DIAGNOSTIC_PARAMETER  diag_param = {{0}};

    VWSS_LOG_FN_ENTRY();

    diag_param.eedid_diags.model = (char *)&serial_no;
    diag_param.eedid_diags.manufacturer = (char *)&manufacturer_name;

    if(OK != ENGAPIHIDEFGetActiveResolution(HDMI_AV_PORT, &video_mode))
    {
        VWSS_LOG_ERROR(("ENGAPIHIDEFGetActiveResolution failed !!"));
    }
    else if(OK != ENGAPIDiagnosticsGetEDIDDiagnostics(&diag_param))
    {
        VWSS_LOG_ERROR(("ENGAPIDiagnosticsGetEDIDDiagnostics failed !!"));
    }
    else
    {
        if (VWSS_API_STATUS_OK != MapResolution(video_mode,
            &preferred_HD_resolution))
        {
            VWSS_LOG_ERROR(("Error in MapResolution !!"));
        }
        else if (VWSS_API_STATUS_OK != MapHdcpStatus(diag_param, &hdcp_status))
        {
            VWSS_LOG_ERROR(("Error in MapHdcpStatus !!"));
        }
        else if (VWSS_API_STATUS_OK != MapHDMIConnectionState(diag_param,
                                        &hdmi_connection_state))
        {
            VWSS_LOG_ERROR(("Error in MapHdcpStatus !!"));
        }
        else if (VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(json_resp,
                            JSON_FIELD_MANUFACTURER_NAME,
                            (const char *)diag_param.eedid_diags.manufacturer))
        {
            VWSS_LOG_ERROR(("Error while setting  JSON_FIELD_MANUFACTURER_NAME !!"));
        }
        else if (VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(json_resp,
            JSON_FIELD_SERIAL_NO, (const char *)diag_param.eedid_diags.model))
        {
            VWSS_LOG_ERROR(("Error while setting  JSON_FIELD_SERIAL_NO !!"));

        }
        else if (VWS_STATUS_OK != (VWS_Format_Uint32_Property_To_JSON(json_resp,
           JSON_FIELD_PREFERRED_HD_RESOLUTION, (uint32_t)preferred_HD_resolution)))
        {
            VWSS_LOG_ERROR(("Error while setting JSON_FIELD_PREFERRED_HD_RESOLUTION !!"));
        }

        else if (VWS_STATUS_OK != VWS_Format_Uint32_Property_To_JSON(json_resp,
            JSON_FIELD_HDMI_CONNECTION_STATE, (uint32_t)hdmi_connection_state))
        {
            VWSS_LOG_ERROR(("Error while setting  JSON_FIELD_HDMI_CONNECTION_STATE !!"));
        }
        else if (VWS_STATUS_OK != VWS_Format_Uint32_Property_To_JSON(json_resp,
            JSON_FIELD_HDCP_STATE, (uint32_t)hdcp_status))
        {
            VWSS_LOG_ERROR(("Error while setting  JSON_FIELD_HDCP_STATE !!"));
        }
        else
        {
            status = VWSS_API_STATUS_OK;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapResolution(VIDEO_MODE video_mode, USHORT *pref_HD_resolution)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    switch (video_mode.resolution)
    {
        case DR_PASS_THROUGH:
            *pref_HD_resolution = RES_TV_PREFERRED ;
            break;
        case DR_720X576P:
            *pref_HD_resolution = RES_576p;
            break;
        case DR_1280X720P:
            *pref_HD_resolution = RES_720p;
            break;
        case DR_1920X1080I:
            *pref_HD_resolution = RES_1080i;
            break;
        case DR_1920X1080P:
            *pref_HD_resolution = RES_1080p;
            break;
        case DR_720X576I:
            *pref_HD_resolution = RES_576i;
            break;
        default :
            VWSS_LOG_ERROR(("Invalid Resolution type."));
        status = VWSS_API_STATUS_ERROR;
            break;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
    }

static SYSTEM_STATUS MapHdcpStatus(DIAGNOSTIC_PARAMETER  diag_param,
    USHORT *hdcp_status)
    {
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

        switch (diag_param.eedid_diags.hdcp_status)
        {
            case HDCP_DISABLED:
            *hdcp_status = HDCP_STATE_OFF;
                break;
            case HDCP_OK:
            *hdcp_status = HDCP_STATE_AUTHENTICATED;
                break;
            case HDCP_RX_NO_HDCP_SUPPORT:
            *hdcp_status = HDCP_STATE_NOT_COMPLIANT;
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
            *hdcp_status = HDCP_STATE_FAILED;
                break;
            default:
                VWSS_LOG_ERROR(("Invalid HDCP state."));
                status = VWSS_API_STATUS_ERROR;
                break;

        }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapHDMIConnectionState(
    DIAGNOSTIC_PARAMETER  diag_param, USHORT *hdmi_connection_state)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    switch (diag_param.eedid_diags.hdmi_coonection_status)
    {
        case HDMI_NOT_CONNECTED:
            *hdmi_connection_state = HDMI_STATE_NOT_CONNECTED;
            status = VWSS_API_STATUS_OK;
            break;
        case HDMI_CONNECTED:
            *hdmi_connection_state = HDMI_STATE_HDMI;
            status = VWSS_API_STATUS_OK;
            break;
        default :
            VWSS_LOG_ERROR(("Invalid HDMI state."));
            status = VWSS_API_STATUS_ERROR;
            break;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetHDMIAudioOutput(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    BOOLEAN enabled = false;

    VWSS_LOG_FN_ENTRY();

    if (OK != APIGetAVOutputPortStatus(HDMI_AV_PORT, &enabled))
    {
        VWSS_LOG_ERROR(("Error in APIGetAVOutputPortStatus."));
    }
    else if(VWS_STATUS_OK != VWS_Format_Uint32_Property_To_JSON
        (json_resp, JSON_FIELD_HDMI_AUDIO_OUTPUT, enabled))
    {
        VWSS_LOG_ERROR(("Error in VWS_Format_Uint32_Property_To_JSON."));
    }
    else
    {
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS SetHDMIAudioOutput(USHORT *json_item_value)
{
    /* Do Nothing for NOW */
    return VWSS_API_STATUS_OK;
}

static SYSTEM_STATUS GetHDMIAudioDelay(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    NVRAM_AUDIO_CONTROL nvramdata ={0};

    VWSS_LOG_FN_ENTRY();

    if (OK == STORAGE_API_GetAudioControl(&nvramdata,DIGITAL_AUDIO_DEVICE_HDMI))
    {
        VWS_Format_Uint32_Property_To_JSON(json_resp, JSON_FIELD_HDMI_AUDIO_DELAY,
            (nvramdata.audio_delay*NVRAM_AUDIO_DELAY_CONVERSION_UNIT));
    }
    else
    {
        VWSS_LOG_ERROR((" FAILED IN STORAGE_API_GetAudioControl"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS SetHDMIAudioDelay(USHORT *json_item_value)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    USHORT audio_delay = 0;
    NVRAM_AUDIO_CONTROL nvramdata = {0};

    VWSS_LOG_FN_ENTRY();

    audio_delay = *json_item_value;

    if (OK == STORAGE_API_SetAudioOutputDelay(DIGITAL_AUDIO_DEVICE_HDMI,audio_delay))
    {
           nvramdata.audio_delay = audio_delay / NVRAM_AUDIO_DELAY_CONVERSION_UNIT;
        if (OK == STORAGE_API_SetAudioControl(&nvramdata,DIGITAL_AUDIO_DEVICE_HDMI))
        {
            VWSS_LOG_INFO(("STORAGE_API_SetAudioControl Success for DIGITAL_AUDIO_DEVICE_HDMI"));
            status = VWSS_API_STATUS_OK;
        }
    }
    else
    {
        VWSS_LOG_ERROR(("STORAGE_API_GetAudioControl Failed for DIGITAL_AUDIO_DEVICE_HDMI"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetSPDIFAudioOutput(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    BOOLEAN enabled = false;

    VWSS_LOG_FN_ENTRY();

    if (OK != APIGetAVOutputPortStatus(YPrPb_AV_PORT, &enabled))
    {
        VWSS_LOG_ERROR(("Error in APIGetAVOutputPortStatus."));
    }
    else if(VWS_STATUS_OK != VWS_Format_Uint32_Property_To_JSON
        (json_resp, JSON_FIELD_SPDIF_AUDIO_OUTPUT, enabled))
        {
            VWSS_LOG_ERROR(("Error in VWS_Format_Uint32_Property_To_JSON."));
        }
    else
    {
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
    }

static SYSTEM_STATUS SetSPDIFAudioOutput(USHORT *json_item_value)
{
    /* Do Nothing for NOW */
    return VWSS_API_STATUS_OK;
}

 static SYSTEM_STATUS GetSPDIFAudioDelay(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    NVRAM_AUDIO_CONTROL nvramdata ={0};

    VWSS_LOG_FN_ENTRY();

    if (OK == STORAGE_API_GetAudioControl(&nvramdata,DIGITAL_AUDIO_DEVICE_IEC958))
    {
        VWS_Format_Uint32_Property_To_JSON(json_resp, JSON_FIELD_SPDIF_AUDIO_DELAY,
            (nvramdata.audio_delay*NVRAM_AUDIO_DELAY_CONVERSION_UNIT));
    }
    else
    {
        VWSS_LOG_ERROR((" FAILED IN STORAGE_API_GetAudioControl"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS SetSPDIFAudioDelay(USHORT *json_item_value)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    UBYTE audio_delay = 0;
    NVRAM_AUDIO_CONTROL nvramdata ={0};

    VWSS_LOG_FN_ENTRY();

    audio_delay = *json_item_value;

    if (OK == STORAGE_API_SetAudioOutputDelay(DIGITAL_AUDIO_DEVICE_IEC958, audio_delay))
    {
           nvramdata.audio_delay = audio_delay / NVRAM_AUDIO_DELAY_CONVERSION_UNIT;
        if (OK == STORAGE_API_SetAudioControl(&nvramdata, DIGITAL_AUDIO_DEVICE_IEC958))
        {
            VWSS_LOG_INFO(("STORAGE_API_SetAudioControl Success for DIGITAL_AUDIO_DEVICE_IEC958"));
            status = VWSS_API_STATUS_OK;
        }
    }
    else
    {
        VWSS_LOG_ERROR(("STORAGE_API_SetAudioOutputDelay Failed for DIGITAL_AUDIO_DEVICE_IEC958"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetPowerModeAndComposeJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    OPERATING_MODES stb_mode = 0;

    VWSS_LOG_FN_ENTRY();

    if (OK != ENGAPISystemGetSTBOpertingMode(&stb_mode))
    {
        VWSS_LOG_ERROR(("ENGAPISystemGetSTBOpertingMode Failed "));
    }
    else
    {
        switch (stb_mode)
        {
        case NORMAL_MODE:
        case STANDBY_MODE:
            json_resp->offset = sprintf(json_resp->buffer, "{ \"mode\" : %d }", stb_mode);
            status = VWSS_API_STATUS_OK;
            break;

        /* Note: We will never receive SHUTDOWN and PASSIVE STB MODE */
        default:
            VWSS_LOG_ERROR(("Invalid STB Mode stb_mode[%d] ", stb_mode));
            break;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ProcessJspaPathAndSetStbMode(VWSS_SP_REQUEST_PARAMS *request_params,
                        VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    OPERATING_MODES stb_mode = 0;
    EPG_STANDBY_MODE stb_mode_from_app = 0;
    UBYTE keyword[MAX_STRING_LENG] = {"0"};
    UBYTE resp_buffer[MAX_RESP_BUFFER_SIZE] = {"SUCCESS"};
    BOOLEAN is_set_stb_mode_required = FALSE;

    VWSS_LOG_FN_ENTRY();

    if(!request_params->path || !request_params->path_length)
    {
        VWSS_LOG_ERROR(("Invalid Query Passed "));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else if(VWSS_UTIL_GetTokenFromPath((request_params->path)+strlen(JSPA_QUERY_POWER_MANAGER),
                                        '/', (MAX_STRING_LENG - 1), keyword))
    {
        /*Query for GotoStandby : jspa/query/powerManager/goToStandby?mode=0 */
        if(STRCMP(keyword, JSPA_QUERY_GOTO_STANDBY))
        {
            if(sscanf(request_params->query,"mode=%d",&stb_mode_from_app))
            {
                status = MappingFromJSPAToBoxStandbyMode(stb_mode_from_app,&stb_mode);
                is_set_stb_mode_required = TRUE;
            }
            else
            {
                status = VWSS_API_STATUS_INVALID_PARAMETER;
            }
        }
        /*Query for WakeUp : jspa/query/powerManager/wakeUp */
        else if(STRCMP(keyword, JSPA_QUERY_WAKE_UP))
        {
            stb_mode = NORMAL_MODE;
            is_set_stb_mode_required = TRUE;
            status = VWSS_API_STATUS_OK;
        }
        /*Query for Reboot : jspa/query/powerManager/wakeup */
        else if(STRCMP(keyword, JSPA_QUERY_REBOOT))
        {
            ENGAPISystemResetSTB();
            status = VWSS_API_STATUS_OK;
        }
        else
        {
            VWSS_LOG_INFO((" Invalid STB Mode Found [%s] ",keyword));
             status = VWSS_API_STATUS_INVALID_PARAMETER;
        }

        /* No need to set incase of STB Reboot scanerio */
        if(status == VWSS_API_STATUS_OK
            && is_set_stb_mode_required)
        {
            if(OK != ENGAPISystemSetSTBOperatingMode(stb_mode))
            {
                status = VWSS_API_STATUS_ERROR;
            }
        }
    }

    if(status == VWSS_API_STATUS_OK)
    {
        request_params->response_callback(request_params->user_data, VWSS_SP_HTTP_CODE_200,
        strlen(resp_buffer), VWSS_SP_CONTENT_TYPE_APPLICATION_JSON, true, NULL, resp_buffer,
        strlen(resp_buffer) + 1, false);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;

}

static SYSTEM_STATUS MappingFromJSPAToBoxStandbyMode(EPG_STANDBY_MODE stb_mode_from_app,
                        OPERATING_MODES *stb_mode)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    /* Mapping MW STB Mode values with JSPA Standby Mode values  */
    switch(stb_mode_from_app)
    {
        case JSPA_STANDBY_MODE_ACTIVE_STANDBDY:
            *stb_mode = STANDBY_MODE;
            break;

        case JSPA_STANDBY_MODE_SHUTDOWN:
            *stb_mode = SHUTDOWN_MODE;
            break;

        case JSPA_STANDBY_MODE_PASSIVE_STANDBY:
            *stb_mode = PASSIVE_STANDBY_MODE;
            break;

        default:
            VWSS_LOG_INFO((" Invalid STB Standby Mode Found [%d] ",stb_mode_from_app));
             status = VWSS_API_STATUS_INVALID_PARAMETER;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;

}

static SYSTEM_STATUS GetVideoControlInfoAndComposeJson(VWS_JSON_Context_t *json_resp)
{

    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    NVRAM_HD_SETTINGS nvram_hd_settings = {0};
    USHORT aspect_ratio_value = 0;
    USHORT tv_type_value = 0;
    USHORT display_format_value = 0;
    VIDEO_MODE video_mode = {0};
    USHORT resolution = 0;
    NVRAM_GENERAL_SETTINGS nvramData = {0};

    VWSS_LOG_FN_ENTRY();

    /*Gets the Values of video control attributes from NVRAM and maps to application value */
    if (OK != STORAGE_API_GetHDSettings(&nvram_hd_settings))
    {
        VWSS_LOG_ERROR(("STORAGE_API_GetHDSettings Failed"));
        return status;
    }

    video_mode.resolution = (nvram_hd_settings.active_video_mode & RESOLUTION_MASK) >> BIT_TO_SHIFT;

    if(VWSS_API_STATUS_OK !=
        MapAspectRatioToApplicationValue(nvram_hd_settings.aspect_ratio, &aspect_ratio_value))
    {
        VWSS_LOG_ERROR(("MapAspectRatioToApplicationValue Failed"));
    }
    else if(VWSS_API_STATUS_OK != MapDisplayFormatToApplicationValue
        (nvram_hd_settings.display_format,nvram_hd_settings.aspect_ratio, &display_format_value))
    {
        VWSS_LOG_ERROR(("MapDisplayFormatToApplicationValue Failed"));
    }
    else if (OK != STORAGE_API_GetGeneralSettings(&nvramData))
    {
        VWSS_LOG_ERROR(("STORAGE_API_GetGeneralSettings Failed"));
    }
    else if(VWSS_API_STATUS_OK != MapTVtypeToApplicationValue
        (nvramData.tv_type, &tv_type_value))
    {
        VWSS_LOG_ERROR(("MapTVtypeToApplicationValue Failed"));
    }
    else if(VWSS_API_STATUS_OK != MapResolution(video_mode, &resolution))
    {
         VWSS_LOG_ERROR(("MapResolution Failed "));
    }
    else
    {
        /* Forms JSON response of videControl attributes */
        if (VWS_STATUS_OK != VWS_Format_Uint32_Property_To_JSON(json_resp,
            JSON_FIELD_VIDEO_ASPECT_RATIO, (uint32_t)aspect_ratio_value))
        {
            VWSS_LOG_ERROR(("Error while setting  JSON_FIELD_VIDEO_ASPECT_RATIO !!"));
        }
        else if (VWS_STATUS_OK != VWS_Format_Uint32_Property_To_JSON(json_resp,
            JSON_FIELD_VIDEO_FORMAT, (uint32_t)display_format_value))
        {
            VWSS_LOG_ERROR(("Error while setting  JSON_FIELD_VIDEO_FORMAT !!"));
        }
        else if (VWS_STATUS_OK != VWS_Format_Uint32_Property_To_JSON(json_resp,
            JSON_FIELD_VIDEO_OUTPUT_PRIMARY, (uint32_t)tv_type_value))
        {
            VWSS_LOG_ERROR(("Error while setting  JSON_FIELD_VIDEO_FORMAT !!"));
        }
        else if (VWS_STATUS_OK != VWS_Format_Uint32_Property_To_JSON(json_resp,
            JSON_FIELD_VIDEO_RESOLUTION, (uint32_t)resolution))
        {
            VWSS_LOG_ERROR(("Error while setting  JSON_FIELD_VIDEO_FORMAT !!"));
        }
        else
        {
            status = VWSS_API_STATUS_OK;
        }
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetVideoAspectRatio(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    NVRAM_HD_SETTINGS   nvram_hd_settings = {0};
    USHORT param_value = 0;

    VWSS_LOG_FN_ENTRY();

    if (OK != STORAGE_API_GetHDSettings(&nvram_hd_settings))
    {
        VWSS_LOG_ERROR(("STORAGE_API_GetHDSettings Failed!!"));
    }
    else if(VWSS_API_STATUS_OK ==
    (status = MapAspectRatioToApplicationValue(nvram_hd_settings.aspect_ratio, &param_value)))
    {
        VWS_Format_Uint32_Property_To_JSON(json_resp, JSON_FIELD_VIDEO_ASPECT_RATIO, (uint32_t)param_value);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetVideoFormat(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    NVRAM_HD_SETTINGS   nvram_hd_settings = {0};
    USHORT param_value = 0;

    VWSS_LOG_FN_ENTRY();

    if (OK != STORAGE_API_GetHDSettings(&nvram_hd_settings))
    {
        VWSS_LOG_ERROR(("STORAGE_API_GetHDSettings Failed!!"));
    }
    else if(VWSS_API_STATUS_OK ==(status = MapDisplayFormatToApplicationValue
            (nvram_hd_settings.display_format,nvram_hd_settings.aspect_ratio, &param_value)))
    {
        VWS_Format_Uint32_Property_To_JSON(json_resp, JSON_FIELD_VIDEO_FORMAT, (uint32_t)param_value);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetVideoOutputPrimary(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    NVRAM_GENERAL_SETTINGS nvramData = {0};
    USHORT param_value = 0;

    VWSS_LOG_FN_ENTRY();

    if (OK != STORAGE_API_GetGeneralSettings(&nvramData))
    {
        VWSS_LOG_ERROR(("STORAGE_API_GetGeneralSettings Failed!!"));
    }
    else if(VWSS_API_STATUS_OK ==(status = MapTVtypeToApplicationValue
                                    (nvramData.tv_type, &param_value)))
    {
        VWS_Format_Uint32_Property_To_JSON(json_resp, JSON_FIELD_VIDEO_OUTPUT_PRIMARY, (uint32_t)param_value);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetVideoResolution(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    NVRAM_HD_SETTINGS   nvram_hd_settings = {0};
    VIDEO_MODE video_mode = {0};
    USHORT resolution = 0;

    VWSS_LOG_FN_ENTRY();

    if (OK != STORAGE_API_GetHDSettings(&nvram_hd_settings))
    {
        VWSS_LOG_ERROR(("STORAGE_API_GetHDSettings Failed!!"));
        return status;
    }

    video_mode.resolution = (nvram_hd_settings.active_video_mode & RESOLUTION_MASK) >> BIT_TO_SHIFT;

    if(VWSS_API_STATUS_OK ==(status = MapResolution(video_mode,&resolution)))
    {
         VWS_Format_Uint32_Property_To_JSON(json_resp, JSON_FIELD_VIDEO_RESOLUTION, (uint32_t)resolution);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS SetVideoControlAttributes(JSPA_VIDEO_CONTROL_INFO video_control_info)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    NVRAM_GENERAL_SETTINGS nvramData = {0};
    NVRAM_HD_SETTINGS   nvram_hd_settings = {0};
    USHORT group_id = 0;
    DISPLAY_FORMAT core_type = DF_INVALID_FORMAT;
    VIDEO_MODE mode = {0};
    PERSISTENT_HD_PORT hd_port = {{0}};

    mode.refresh_rate = RF_50HZ;

    VWSS_LOG_FN_ENTRY();

    do
    {
        if (OK != STORAGE_API_GetGeneralSettings(&nvramData))
        {
            VWSS_LOG_ERROR((" STORAGE_API_GetGeneralSettings FAILED"));
            break;
        }
        else if (OK != STORAGE_API_GetHDSettings(&nvram_hd_settings))
        {
            VWSS_LOG_ERROR(("STORAGE_API_GetHDSettings Failed "));
            break;
        }

        if (VWSS_API_STATUS_OK !=
            MapApplicationValueToTvType(video_control_info.value[OP_PRIMARY],(UBYTE *)&nvramData.tv_type))
        {
            VWSS_LOG_ERROR(("MapApplicationValueToTvType Failed for HD_VIDEO_OUTPUT_GROUP_ID"));
            break;
        }
        /* Group Id is fetched depending on the TV type value given from application*/
        else if (VWSS_API_STATUS_OK != GetGroupId(nvramData.tv_type, &group_id))
        {
            VWSS_LOG_ERROR((" GetGroupId FAILED"));
            break;
        }
        else if (VWSS_API_STATUS_OK != mapApplicationValueToAspectRatio(video_control_info.value[TV_ASPECT_RATIO],
            &nvram_hd_settings.aspect_ratio))
        {
            VWSS_LOG_ERROR((" mapApplicationValueToAspectRatio FAILED"));
            break;
        }
        else if(VWSS_API_STATUS_OK != GetDisplayFormatFromJSONString(video_control_info.value[DISPLAY_MODE_TYPE],
            nvram_hd_settings.aspect_ratio,
            &nvram_hd_settings.display_format, &core_type))
        {
            VWSS_LOG_ERROR(("GetDisplayFormatFromJSONString Failed "));
            break;
        }
        /* Setting both Aspect Ratio and Display Format */
        else if (OK != APISetAspectRatioAndDisplayFormat(group_id , DF_TYPE_PREFERRED,
                        (TV_ASPECT_RATIOS)nvram_hd_settings.aspect_ratio,core_type,-1))
        {
            VWSS_LOG_ERROR(("APISetAspectRatioAndDisplayFormat Failed for group_id[%d]",group_id));
            break;
        }
        else if (VWSS_API_STATUS_OK !=
            MapApplicationValueToResolution(video_control_info.value[RESOLUTION], (DISPLAY_RESOLUTION *)&mode.resolution))
        {
            VWSS_LOG_ERROR(("MapApplicationValueToResolution Failed for HD_VIDEO_OUTPUT_GROUP_ID"));
            break;
        }
        nvram_hd_settings.active_video_mode = (mode.resolution << BIT_TO_SHIFT) | mode.refresh_rate;
        FillHDPortInfoFromNVHDsettings(&hd_port, &nvram_hd_settings);

        /*Takes care of setting resolution for all the active ports.*/
        if (OK != STORAGE_SetHDValuesToCore(&hd_port))
        {
            VWSS_LOG_ERROR(("STORAGE_API_PutHDSettings Failed "));
            break;
        }
        /*Set All the values to NVRAM */
        else if (OK != STORAGE_API_PutHDSettings(&nvram_hd_settings))
        {
            VWSS_LOG_ERROR(("STORAGE_API_PutHDSettings Failed "));
            break;
        }
        else if (OK != STORAGE_API_PutGeneralSettings(&nvramData))
        {
            VWSS_LOG_ERROR(("STORAGE_API_PutGeneralSettings Failed "));
            break;
        }
    status = VWSS_API_STATUS_OK;
    }while(FALSE);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS SetVideoAspectRatio(USHORT *json_item_value)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    NVRAM_HD_SETTINGS   nvram_hd_settings = {0};
    NVRAM_GENERAL_SETTINGS nvramData = {0};
    USHORT group_id = 0;

    VWSS_LOG_FN_ENTRY();

    do
    {
        if (OK != STORAGE_API_GetGeneralSettings(&nvramData))
        {
            VWSS_LOG_ERROR((" STORAGE_API_GetGeneralSettings FAILED"));
            break;
        }
        else if (OK != STORAGE_API_GetHDSettings(&nvram_hd_settings))
        {
            VWSS_LOG_ERROR(("STORAGE_API_GetHDSettings Failed \n"));
            break;
        }
        else if (VWSS_API_STATUS_OK !=
            mapApplicationValueToAspectRatio(*json_item_value, &nvram_hd_settings.aspect_ratio))
        {
            VWSS_LOG_ERROR((" mapApplicationValueToAspectRatio FAILED"));
            break;
        }
        else if (VWSS_API_STATUS_OK != GetGroupId(nvramData.tv_type, &group_id))
        {
            VWSS_LOG_ERROR((" GetGroupId FAILED"));
            break;
        }
        else if(VWSS_API_STATUS_OK != SetAspectRatioToCore(group_id, nvram_hd_settings.aspect_ratio))
        {
            VWSS_LOG_ERROR(("SetAspectRatioToCore Failed for group_id[%d]\n",group_id));
            break;
        }
        else if (OK != STORAGE_API_PutHDSettings(&nvram_hd_settings))
        {
            VWSS_LOG_ERROR(("STORAGE_API_PutHDSettings Failed\n "));
            break;
        }
        status = VWSS_API_STATUS_OK;
    }while(false);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS SetVideoFormat(USHORT *json_item_value)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    NVRAM_HD_SETTINGS nvram_hd_settings = {0};
    DISPLAY_FORMAT core_type = DF_INVALID_FORMAT;
    USHORT group_id = 0;
    NVRAM_GENERAL_SETTINGS nvramData = {0};

    VWSS_LOG_FN_ENTRY();

    do
    {
        if (OK != STORAGE_API_GetHDSettings(&nvram_hd_settings))
        {
            VWSS_LOG_ERROR(("STORAGE_API_GetHDSettings Failed "));
            break;
        }
        else if (OK != STORAGE_API_GetGeneralSettings(&nvramData))
        {
            VWSS_LOG_ERROR(("STORAGE_API_GetGeneralSettings Failed "));
            break;
        }
        if(VWSS_API_STATUS_OK != GetDisplayFormatFromJSONString(*json_item_value,
            nvram_hd_settings.aspect_ratio, &nvram_hd_settings.display_format, &core_type))
        {
            VWSS_LOG_ERROR(("GetDisplayFormatFromJSONString Failed "));
            break;
        }
        else if (VWSS_API_STATUS_OK != GetGroupId(nvramData.tv_type, &group_id))
        {
            VWSS_LOG_ERROR((" GetGroupId FAILED"));
            break;
        }
        else if (OK != APISetAspectRatioAndDisplayFormat(group_id , DF_TYPE_PREFERRED,
            (TV_ASPECT_RATIOS)nvram_hd_settings.aspect_ratio,core_type,-1))
       {
            VWSS_LOG_ERROR(("APISetAspectRatioAndDisplayFormat Failed for HD_VIDEO_OUTPUT_GROUP_ID"));
            break;
       }
        else if(OK != STORAGE_API_PutHDSettings(&nvram_hd_settings))
        {
            VWSS_LOG_ERROR(("STORAGE_API_PutHDSettings Failed "));
            break;
        }
        status = VWSS_API_STATUS_OK;

    }while(false);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS SetVideoOutputPrimary(USHORT *json_item_value)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    NVRAM_GENERAL_SETTINGS nvramData = {0};

    VWSS_LOG_FN_ENTRY();

    do
    {
        if (OK != STORAGE_API_GetGeneralSettings(&nvramData))
        {
            VWSS_LOG_ERROR(("STORAGE_API_GetGeneralSettings Failed "));
            break;
        }
        else if (VWSS_API_STATUS_OK !=
            MapApplicationValueToTvType(*json_item_value,&nvramData.tv_type))
        {
            VWSS_LOG_ERROR(("MapApplicationValueToTvType Failed"));
            break;
        }
        else if (OK != STORAGE_API_PutGeneralSettings(&nvramData))
        {
            VWSS_LOG_ERROR(("STORAGE_API_PutGeneralSettings Failed "));
            break;
        }
        status = VWSS_API_STATUS_OK;
    }while(false);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS SetVideoResolution(USHORT *json_item_value)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    VIDEO_MODE mode = {0};
    NVRAM_HD_SETTINGS   nvram_hd_settings   = {0};
    PERSISTENT_HD_PORT hd_port = {{0}};

    VWSS_LOG_FN_ENTRY();

    do
    {
        mode.refresh_rate = RF_50HZ;
        if (VWSS_API_STATUS_OK !=
            MapApplicationValueToResolution(*json_item_value, &mode.resolution))
        {
            VWSS_LOG_ERROR(("MapApplicationValueToResolution Failed for HD_VIDEO_OUTPUT_GROUP_ID"));
            break;
        }
        else if (OK != STORAGE_API_GetHDSettings(&nvram_hd_settings))
        {
            VWSS_LOG_ERROR(("STORAGE_API_GetHDSettings Failed "));
            break;
        }

         nvram_hd_settings.active_video_mode = (mode.resolution << BIT_TO_SHIFT) | mode.refresh_rate;
         FillHDPortInfoFromNVHDsettings(&hd_port, &nvram_hd_settings);

        /*Takes care of setting resolution for all the active ports.*/
        if (OK != STORAGE_SetHDValuesToCore(&hd_port))
        {
            VWSS_LOG_ERROR(("STORAGE_API_PutHDSettings Failed "));
            break;
        }
        else if (OK != STORAGE_API_PutHDSettings(&nvram_hd_settings))
        {
            VWSS_LOG_ERROR(("STORAGE_API_PutHDSettings Failed "));
            break;
        }
        status = VWSS_API_STATUS_OK;

    }while(false);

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
       VWSS_LOG_ERROR(("APIGetAspectRatioAndDisplayFormat Failed for  group_id:%d\n ",group_id));
    }
    else if (OK != APISetAspectRatioAndDisplayFormat(group_id, DF_TYPE_PREFERRED,
                            value,display_format,-1))
    {
        VWSS_LOG_ERROR(("APISetAspectRatioAndDisplayFormat Failed for  group_id:%d\n",group_id));
    }
    else
    {
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetPINTriesLeft(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    PIN_CONTROL entry;

    VWSS_LOG_FN_ENTRY();

    if(OK != ENGAPIStorageGetPinControl(PIN_TYPE_CARD, &entry))
    {
        VWSS_LOG_ERROR(("ENGAPIStorageGetPinControl failed !!"));
    }
    else
    {
        if (VWS_STATUS_OK != VWS_Format_Uint32_Property_To_JSON(json_resp,
                JSON_FIELD_PIN_INFO_TRIES_LEFT, (uint32_t)entry.triesleft))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON Failed"));
        }
        else
        {
            status = VWSS_API_STATUS_OK;
        }
    }

    VWSS_LOG_INFO(("tries %d", entry.triesleft));
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetPINIsPinEnabled(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    NVRAM_GENERAL_SETTINGS nvramData = {0};

    VWSS_LOG_FN_ENTRY();

    if (OK != STORAGE_API_GetGeneralSettings(&nvramData))
    {
        VWSS_LOG_ERROR(("STORAGE_API_GetGeneralSettings Failed "));
    }
    else
    {
        if (VWS_STATUS_OK != VWS_Format_Bool_Property_To_JSON(json_resp,
                JSON_FIELD_PIN_INFO_IS_PIN_ENABLED, (uint32_t)nvramData.pin_status))
        {
            VWSS_LOG_ERROR(("VWS_Format_Bool_Property_To_JSON Failed"));
        }
        else
        {
            status = VWSS_API_STATUS_OK;
        }
    }

    VWSS_LOG_INFO(("pin_status %d", nvramData.pin_status));
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetPINTimeLeft(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    PIN_CONTROL entry;

    VWSS_LOG_FN_ENTRY();

    if(OK != ENGAPIStorageGetPinControl(PIN_TYPE_CARD, &entry))
    {
        VWSS_LOG_ERROR(("ENGAPIStorageGetPinControl failed !!"));
    }
    else
    {
        if (VWS_STATUS_OK != VWS_Format_Uint32_Property_To_JSON(json_resp,
                JSON_FIELD_PIN_INFO_TIME_LEFT, (uint32_t)entry.timeleft))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON Failed"));
        }
        else
        {
            status = VWSS_API_STATUS_OK;
        }
    }

    VWSS_LOG_INFO(("time %d", entry.timeleft));
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetPINInfoAndComposeJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    VWSS_LOG_FN_ENTRY();

    if(VWSS_API_STATUS_OK != GetPINIsPinEnabled(json_resp))
    {
        VWSS_LOG_ERROR(("GetPINIsPinEnabled failed !!"));
    }
    else if(VWSS_API_STATUS_OK != GetPINTimeLeft(json_resp))
    {
        VWSS_LOG_ERROR(("GetPINTimeLeft failed !!"));
    }
    else if(VWSS_API_STATUS_OK != GetPINTriesLeft(json_resp))
    {
        VWSS_LOG_ERROR(("GetPINTriesLeft failed !!"));
    }
    else
    {
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetCardInfoCardID(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    DIAGNOSTICS_CA ca_diag;
    UBYTE string[CA_STB_MAX_DATA_LENGTH] = {0};

    VWSS_LOG_FN_ENTRY();

    if(OK != ENGAPIDiagnosticsGetCADiagnostics(&ca_diag))
    {
        VWSS_LOG_ERROR(("ENGAPIDiagnosticsGetCADiagnostics failed !!"));
    }
    else
    {
        sprintf((char*)string, "%u", (unsigned int)ca_diag.cardID);
        if (VWS_STATUS_OK != (VWS_Format_String_Property_To_JSON(json_resp,
           JSON_FIELD_CARD_INFO_CARD_ID, (const char *)string)))
        {
            VWSS_LOG_ERROR(("Error while setting JSON_FIELD_CARD_INFO_CARD_ID !!"));
        }
        else
        {
            status = VWSS_API_STATUS_OK;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetCardInfoSubscriberID(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    ULONG subscriberID = 0xFF;
    UBYTE  string[CA_STB_MAX_DATA_LENGTH] = {0};

    VWSS_LOG_FN_ENTRY();

    subscriberID = ENGAPIVideoguardGetSubscriberId();
    sprintf((char*)string, "%u", (unsigned int)subscriberID);
    if (VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(json_resp,
        JSON_FIELD_CARD_INFO_SUBSCRIBER_ID, (const char *)string))
    {
        VWSS_LOG_ERROR(("Error while setting  JSON_FIELD_CARD_INFO_SUBSCRIBER_ID !!"));
    }
    else
    {
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetCardInfoIsAuthorised(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    UBYTE card_authorised;

    VWSS_LOG_FN_ENTRY();

    if(OK != ENGAPIVideoguardGetCardAuthorisationStatus(&card_authorised))
    {
        VWSS_LOG_ERROR(("ENGAPIVideoguardGetCardAuthorisationStatus failed !!"));
    }
    else
    {
        if (VWS_STATUS_OK != VWS_Format_Bool_Property_To_JSON(json_resp,
            JSON_FIELD_CARD_INFO_IS_AUTHORISED, (bool)card_authorised))
        {
            VWSS_LOG_ERROR(("Error while setting  JSON_FIELD_CARD_INFO_IS_AUTHORISED !!"));
        }
        else
        {
            status = VWSS_API_STATUS_OK;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetCardInfoIsPaired(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    BOOLEAN is_paired = FALSE;

    VWSS_LOG_FN_ENTRY();

    if(OK != ENGAPIVideoguardGetSmartCardPairedStatus(&is_paired))
    {
        VWSS_LOG_ERROR(("ENGAPIVideoguardGetSmartCardPairedStatus failed !!"));
    }
    else
    {
        if (VWS_STATUS_OK != VWS_Format_Bool_Property_To_JSON(json_resp,
            JSON_FIELD_CARD_INFO_IS_PAIRED, (bool)is_paired))
        {
            VWSS_LOG_ERROR(("Error while setting  JSON_FIELD_CARD_INFO_IS_PAIRED !!"));
        }
        else
        {
            status = VWSS_API_STATUS_OK;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetCardInfoCardIDCheckDigit(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    DIAGNOSTICS_CA ca_diag;
    UBYTE  string[CA_STB_MAX_DATA_LENGTH] = {0};

    VWSS_LOG_FN_ENTRY();

    if(OK != ENGAPIDiagnosticsGetCADiagnostics(&ca_diag))
    {
        VWSS_LOG_ERROR(("ENGAPIDiagnosticsGetCADiagnostics failed !!"));
    }
    else
    {
        sprintf((char*)string, "%u", (unsigned int)ca_diag.cardIDCheckdigit);
        if (VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(json_resp,
            JSON_FIELD_CARD_INFO_CARD_CHECK_DIGIT, (const char*)string))
        {
            VWSS_LOG_ERROR(("Error while setting  JSON_FIELD_CARD_INFO_CARD_CHECK_DIGIT !!"));
        }
        else
        {
            status = VWSS_API_STATUS_OK;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetCardInfoCardType(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    UBYTE card_type = CA_VIEWING_CARD;

    VWSS_LOG_FN_ENTRY();

    if (VWS_STATUS_OK != VWS_Format_Uint32_Property_To_JSON(json_resp,
        JSON_FIELD_CARD_INFO_CARD_TYPE, (uint32_t)card_type))
    {
        VWSS_LOG_ERROR(("Error while setting  JSON_FIELD_CARD_INFO_CARD_TYPE !!"));
    }
    else
    {
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetCardInfoCardStatus(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    UBYTE card_status = 0xFf;

    VWSS_LOG_FN_ENTRY();

    if(OK != ENGAPIVideoguardGetCardStatus(&card_status))
    {
        VWSS_LOG_ERROR(("ENGAPIVideoguardGetCardStatus failed !!"));
    }
    else
    {
        if (VWS_STATUS_OK != VWS_Format_Uint32_Property_To_JSON(json_resp,
            JSON_FIELD_CARD_INFO_CARD_STATUS, (uint32_t)card_status))
        {
            VWSS_LOG_ERROR(("Error while setting  JSON_FIELD_CARD_INFO_CARD_STATUS !!"));
        }
        else
        {
            status = VWSS_API_STATUS_OK;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetCardInfoPersonalBits(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    UBYTE  *region_data_blocka = NULL;
    UBYTE  *region_data_blockb = NULL;
    SYSTEM_STATUS vws_status = VWS_STATUS_ERROR;
    int indx = 0;

    VWSS_LOG_FN_ENTRY();

    if(OK != ENGAPIVideoguardGetCARegionData(CARD_PERSONAL_AREA_A, &region_data_blocka))
    {
        VWSS_LOG_ERROR(("ENGAPIVideoguardGetCARegionData A failed !!"));
    }
    else if(OK != ENGAPIVideoguardGetCARegionData(CARD_PERSONAL_AREA_B, &region_data_blockb))
    {
        VWSS_LOG_ERROR(("ENGAPIVideoguardGetCARegionData B failed !!"));
    }
    else
    {
        vws_status=VWS_JSON_AddItem(json_resp, JSON_FIELD_CARD_INFO_PERSONAL_BITS);
        vws_status |= VWS_JSON_StartArray(json_resp);
        json_resp->firstItem = false;
        for(indx = 0; indx < CARD_PERSONAL_AREA_A_SIZE; indx++)
        {
            vws_status |= VWS_JSON_AddUint32(json_resp, region_data_blocka[indx]);
            vws_status |= VWS_JSON_AddDelimiter(json_resp);
        }
        for(indx = 0; indx < CARD_PERSONAL_AREA_B_SIZE; indx++)
        {
            vws_status |= VWS_JSON_AddUint32(json_resp, region_data_blockb[indx]);
            if(indx != (CARD_PERSONAL_AREA_B_SIZE - 1))
            {
                vws_status |= VWS_JSON_AddDelimiter(json_resp);
            }
        }
        vws_status|=VWS_JSON_EndArray(json_resp);
        if(VWS_STATUS_OK == vws_status)
        {
            status = VWSS_API_STATUS_OK;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

#ifdef FEATURE_IVG
static SYSTEM_STATUS GetCardInfoRegisteredMobileNumber(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    UBYTE app_id[APP_ID_DESCRIPTOR_LEN];
    UBYTE subscriber_uri[SUBSCRIBER_URI_MAX_LENGTH] = {0};
    UBYTE string[SUBSCRIBER_URI_MAX_LENGTH] = {0};
    UBYTE indx = 0;
    UBYTE *sub_string = NULL;
    int ivg_status;
    int length = SUBSCRIBER_URI_MAX_LENGTH;

    VWSS_LOG_FN_ENTRY();

    FillAppId(app_id);

    ivg_status = iVG_GetUserProfileURI(app_id, NULL, SUBSCRIBER_NAME_URI, &length, subscriber_uri);
    VWSS_LOG_INFO(("iVG_GetUserProfileURI returned status %d subscriber_uri %s\n", ivg_status, subscriber_uri));
    if (ivg_status != IVG_STATUS_OK)
    {
        VWSS_LOG_ERROR(("iVG_GetUserProfileURI failed !!"));
    }
    else
    {
        memcpy_s(string, SUBSCRIBER_URI_MAX_LENGTH, subscriber_uri, RTN_LENGTH);
        VWSS_LOG_INFO(("RTN %s\n", string));
        if (VWS_STATUS_OK != (VWS_Format_String_Property_To_JSON(json_resp,
           JSON_FIELD_CARD_INFO_REG_TEL_NUM, (const char *)string)))
        {
            VWSS_LOG_ERROR(("Error while setting JSON_FIELD_CARD_INFO_REG_TEL_NUM !!"));
        }
        else
        {
            status = VWSS_API_STATUS_OK;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetCardInfoCustomerID(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    UBYTE app_id[APP_ID_DESCRIPTOR_LEN];
    UBYTE subscriber_uri[SUBSCRIBER_URI_MAX_LENGTH] = {0};
    UBYTE string[SUBSCRIBER_URI_MAX_LENGTH] = {0};
    UBYTE *sub_string = NULL;
    int ivg_status;
    int length = SUBSCRIBER_URI_MAX_LENGTH;

    VWSS_LOG_FN_ENTRY();

    FillAppId(app_id);

    ivg_status = iVG_GetUserProfileURI(app_id, NULL, SUBSCRIBER_NAME_URI, &length, subscriber_uri);
    VWSS_LOG_INFO(("iVG_GetUserProfileURI returned status %d subscriber_uri %s\n", ivg_status, subscriber_uri));
    if (ivg_status != IVG_STATUS_OK)
    {
        VWSS_LOG_ERROR(("iVG_GetUserProfileURI failed !!"));
    }
    else if (EOK != strstr_s(subscriber_uri, SUBSCRIBER_URI_MAX_LENGTH, SUBSCRIBER_URI_DILIMIER,
                    SUBSCRIBER_URI_DILIMIER_LENGTH, (char **)&sub_string))
    {
        VWSS_LOG_ERROR(("strstr_s failed !!"));
    }
    else
    {
        memcpy_s(string, SUBSCRIBER_URI_MAX_LENGTH,
                         sub_string + SUBSCRIBER_URI_DILIMIER_LENGTH,
                         length - (RTN_LENGTH + SUBSCRIBER_URI_DILIMIER_LENGTH));
        VWSS_LOG_INFO(("Customer ID %s\n", string));
        if (VWS_STATUS_OK != (VWS_Format_String_Property_To_JSON(json_resp,
           JSON_FIELD_CARD_INFO_CUSTOMER_ID, (const char *)string)))
        {
            VWSS_LOG_ERROR(("Error while setting JSON_FIELD_CARD_INFO_CUSTOMER_ID !!"));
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

static BOOLEAN IsDisplayProblemMessage(ULONG msg_number)
{
    int indx = 0;
    BOOLEAN status = FALSE;

    for(; indx < CA_DISPLAY_CA_MSG_MAP_TABLE_SIZE; indx++)
    {
        if(f_ca_display_ca_msg_map_table[indx].msg_number == msg_number)
        {
            status = true;
            break;
        }
    }

    return status;
}

static BOOLEAN IsViewingProblemMessage(ULONG msg_number)
{
    int indx = 0;
    BOOLEAN status = FALSE;

    for(; indx < CA_VIEWING_PROBLEM_CA_MSG_MAP_TABLE_SIZE; indx++)
    {
        if(f_ca_viewing_problem_ca_msg_map_table[indx].msg_number == msg_number)
        {
            status = true;
            break;
        }
    }

    return status;
}

static BOOLEAN IsCardProblemMessage(ULONG msg_number)
{
    int indx = 0;
    BOOLEAN status = FALSE;

    for(; indx < CARD_CA_MSG_MAP_TABLE_SIZE; indx++)
    {
        if(f_card_ca_msg_map_table[indx].msg_number == msg_number)
        {
            status = true;
            break;
        }
    }

    return status;
}

static SYSTEM_STATUS GetCardInfoMessageType(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    CONTEXT_ID context_id;
    VIDEOGUARD_CA_STATUS  ca_status={0};
    ULONG message_type = 0xFF; /* There is not default as such, so kept 0xFF*/

    VWSS_LOG_FN_ENTRY();

    if (OK != ENGAPIContextGetPrimaryContextID(&context_id))
    {
        VWSS_LOG_ERROR(("ENGAPIContextGetPrimaryContextID failed."));
    }
    else if (OK!=ENGAPIVideoguardGetCAStatus (context_id,&ca_status))
    {
        VWSS_LOG_ERROR(("ENGAPIVideoguardGetCAStatus failed."));
    }
    else
    {
        if(ca_status.msg_number == APP_CA_MSG_CHANNEL_BLOCKED)
        {
            message_type = APP_CA_MESSAGE_TYPE_CHANNEL_BLOCKED;
        }
        else if((ca_status.msg_number >= APP_CA_MSG_CARD_CHAIN_INITIATING) &&
           (ca_status.msg_number <= APP_CA_MSG_CARD_CHAIN_COMPLETED))
        {
            message_type = APP_CA_MESSAGE_TYPE_CARD_CHAINING;
        }
        else if((ca_status.msg_number >= APP_CA_MSG_OFFER_PPV) &&
           (ca_status.msg_number <= APP_CA_MSG_NO_PURCHASE_INFO))
        {
            message_type = APP_CA_MESSAGE_TYPE_PPV;
        }
        else if(IsCardProblemMessage(ca_status.msg_number))
        {
            message_type = APP_CA_MESSAGE_TYPE_CARD_PROBLEM;
        }
        else if(IsViewingProblemMessage(ca_status.msg_number))
        {
            message_type = APP_CA_MESSAGE_TYPE_VIEWING_PROBLEM;
        }
        else if(IsDisplayProblemMessage(ca_status.msg_number))
        {
            message_type = APP_CA_MESSAGE_TYPE_DISPLAY;
        }
        else
        {
            /*Nothing.. no default :(*/
        }

        if (VWS_STATUS_OK != VWS_Format_Uint32_Property_To_JSON(json_resp,
            JSON_FIELD_CARD_INFO_MESSAGE_TYPE, (uint32_t)message_type))
        {
            VWSS_LOG_ERROR(("Error while setting  JSON_FIELD_CARD_INFO_MESSAGE_TYPE !!"));
        }
        else
        {
            status = VWSS_API_STATUS_OK;
        }
    }

    VWSS_LOG_INFO(("GetcardInfoMessageType %d", ca_status.msg_number));

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetCardInfoAndComposeJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    if(VWSS_API_STATUS_OK != GetCardInfoCardID(json_resp))
    {
        VWSS_LOG_ERROR(("GetCardInfoCardID failed !!"));
    }
    else if(VWSS_API_STATUS_OK != GetCardInfoCardIDCheckDigit(json_resp))
    {
        VWSS_LOG_ERROR(("GetCardInfoCardIDCheckDigit failed !!"));
    }
    else if(VWSS_API_STATUS_OK != GetCardInfoCardStatus(json_resp))
    {
        VWSS_LOG_ERROR(("GetCardInfoCardStatus failed !!"));
    }
    else if(VWSS_API_STATUS_OK != GetCardInfoCardType(json_resp))
    {
        VWSS_LOG_ERROR(("GetCardInfoCardType failed !!"));
    }
    else if(VWSS_API_STATUS_OK != GetCardInfoIsAuthorised(json_resp))
    {
        VWSS_LOG_ERROR(("GetCardInfoIsAuthorised failed !!"));
    }
    else if(VWSS_API_STATUS_OK != GetCardInfoIsPaired(json_resp))
    {
        VWSS_LOG_ERROR(("GetCardInfoIsPaired failed !!"));
    }
    else if(VWSS_API_STATUS_OK != GetCardInfoMessageType(json_resp))
    {
        VWSS_LOG_ERROR(("GetCardInfoMessageType failed !!"));
    }
    else if(VWSS_API_STATUS_OK != GetCardInfoPersonalBits(json_resp))
    {
        VWSS_LOG_ERROR(("GetCardInfoPersonalBits failed !!"));
    }
    else if(VWSS_API_STATUS_OK != GetCardInfoSubscriberID(json_resp))
    {
        VWSS_LOG_ERROR(("GetCardInfoSubscriberID failed !!"));
    }
#ifdef FEATURE_IVG
    else if(VWSS_API_STATUS_OK != GetCardInfoRegisteredMobileNumber(json_resp))
    {
        VWSS_LOG_ERROR(("GetCardInfoRegisteredMobileNumber failed !!"));
    }
    else if(VWSS_API_STATUS_OK != GetCardInfoCustomerID(json_resp))
    {
        VWSS_LOG_ERROR(("GetCardInfoCustomerID failed !!"));
    }
#endif /* FEATURE_IVG */
    else
    {
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetActiveContextItemType(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    CONTEXT_ID context_id;
    LOCATOR locator      = {0};
    XCONNECTION xconnection = XCONNECTION_INVALID;
    STREAM_TYPE stream_type = STREAM_TYPE_NONE;
    char item_type[MAX_JSPA_PLAYERSTATE_ITEM_LENGTH]={0};
    BOOLEAN is_download = FALSE;

    VWSS_LOG_FN_ENTRY();

    if (OK != ENGAPIContextGetPrimaryContextID(&context_id))
    {
        VWSS_LOG_ERROR(("ENGAPIContextGetPrimaryContextID failed."));
    }
    else if (OK != ENGAPIStreamStateGetCurrentDecoderLocatorEx(context_id, &locator))
    {
        /* In case of error while getting decoder locator, stream might not
           be running(for example : bootup scenario). Hence not returing error */
        VWSS_LOG_ERROR(("ENGAPIStreamStateGetCurrentDecoderLocatorEx failed.."));
    }
    else
    {
        if (XSTATUS_ERROR == ENGAPIStreamStateGetCurrentDecoderInfoEx(
                    context_id, &xconnection, &stream_type))
        {
            /* In case of error, stream is not running, hence not returning error.
                 But instead returning player state as none at the end */
            VWSS_LOG_ERROR(("ENGAPIStreamStateGetCurrentDecoderInfoEx failed."));
        }
        else
        {
            switch(stream_type)
            {
                case STREAM_TYPE_LIVE:
                    strcpy(item_type,"LINEARTV");
                    break;
                case STREAM_TYPE_PLAYBACK:
                    if(XSTATUS_OK != ENGAPIXtvEimIsDownloadEvent(&locator,&is_download))                 /*Verify if it is PDL event or not */
                    {
                        VWSS_LOG_ERROR(("AddPlayerStateItemType, ENGAPIXtvEimIsDownloadEvent failed"));
                        status = VWSS_API_STATUS_ERROR;
                    }
                    else if(is_download)
                    {
                        strcpy(item_type,"DOWNLOADEDVOD");
                    }
                    else
                    {
                        strcpy(item_type,"RECORDING");
                    }
                    break;
                case STREAM_TYPE_REVIEWBUFFER_PLAYBACK:
                    strcpy(item_type,"REVIEWBUFFER");
                    break;
                case STREAM_TYPE_NONE :
                    strcpy(item_type, "NONE");
                    break;
                default:
                    status=VWSS_API_STATUS_ERROR;
                    break;
            }

            VWSS_LOG_INFO(("itemType %s", item_type));
            if(item_type[0] != 0)
            {
                if (VWS_STATUS_OK != (VWS_Format_String_Property_To_JSON(json_resp,
                   JSON_FIELD_ACT_SYS_CONXT_ITEM_TYPE, (const char*)item_type)))
                {
                    VWSS_LOG_ERROR(("Error while setting JSON_FIELD_ACT_SYS_CONXT_ITEM_TYPE !!"));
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

static SYSTEM_STATUS GetActiveContextServiceId(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    CONTEXT_ID context_id;
    LOCATOR locator      = {0};
    LOCATOR temp_locator = {0};
    DP_PVR_CATALOG_ITEM_DETAILS catalog_item ={0};

    VWSS_LOG_FN_ENTRY();

    if (OK != ENGAPIContextGetPrimaryContextID(&context_id))
    {
        VWSS_LOG_ERROR(("ENGAPIContextGetPrimaryContextID failed."));
    }
    else if (OK != ENGAPIStreamStateGetCurrentDecoderLocatorEx(context_id, &locator))
    {
        /* In case of error while getting decoder locator, stream might not
           be running(for example : bootup scenario). Hence not returing error */
        VWSS_LOG_ERROR(("ENGAPIStreamStateGetCurrentDecoderLocatorEx failed.."));
    }
    else
    {
        if(locator.loc_type == LOCATOR_TYPE_DVB_SERVICE ||
           locator.loc_type == LOCATOR_TYPE_DVB_REF_SERVICE ||
           locator.loc_type == LOCATOR_TYPE_DVB_TS_SERVICE)
        {
            if (OK != ENGAPIDvbEimGetCurrentEventLocator(&locator, &temp_locator))
            {
                VWSS_LOG_ERROR(("ENGAPIDvbEimGetCurrentEventLocator failed..So Get Service CI "));
            }
            else
            {
                memcpy(&locator, &temp_locator, sizeof(LOCATOR));
            }
        }

        VWSS_LOG_INFO(("Locator Type %d", locator.loc_type));
        if(locator.loc_type==LOCATOR_TYPE_DVB_EVENT)
        {
            sprintf((char *)locator.content_identifier,"dvb://%04X.%04X.%04X",
                                                   locator.loc.evt_ref.original_network_id,
                                                   locator.loc.evt_ref.transport_stream_id,
                                                   locator.loc.evt_ref.service_id);

            VWSS_LOG_INFO(("make identifier %s", locator.content_identifier));
            if (VWS_STATUS_OK != (VWS_Format_String_Property_To_JSON(json_resp,
               JSON_FIELD_ACT_SYS_CONXT_SERVICE_ID, (const char*)locator.content_identifier)))
            {
                VWSS_LOG_ERROR(("Error while setting JSON_FIELD_ACT_SYS_CONXT_SERVICE_ID !!"));
            }
            else
            {
                status = VWSS_API_STATUS_OK;
            }
        }
        else if(locator.loc_type==LOCATOR_TYPE_XTV_EVENT)   /*When STB boots up there may be delay in event acquistion*/
        {
            if(SYSTEM_STATUS_IS_OK(status = DPPPVR_API_GetLocatedProgramInfo(&catalog_item, locator.loc.xtv_prog_id)))
            {
                if(DP_PVR_BOOKING_TYPE_RECORD == catalog_item.event_type)
                {
                    if (VWS_STATUS_OK != (VWS_Format_String_Property_To_JSON(json_resp,
                       JSON_FIELD_ACT_SYS_CONXT_SERVICE_ID, (const char*)catalog_item.channel_id)))
                    {
                        VWSS_LOG_ERROR(("Error while setting JSON_FIELD_ACT_SYS_CONXT_SERVICE_ID !!"));
                    }
                    else
                    {
                        status = VWSS_API_STATUS_OK;
                    }
                }
                else /* For Download event we return OK with out data */
                {
                    status = VWSS_API_STATUS_OK;
                }
            }
        }
        else
        {
            /* add more types*/
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetActiveContextContentId(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    CONTEXT_ID context_id;
    LOCATOR locator      = {0};
    LOCATOR temp_locator = {0};
    DP_PVR_CATALOG_ITEM_DETAILS catalog_item ={0};

    VWSS_LOG_FN_ENTRY();

    if (OK != ENGAPIContextGetPrimaryContextID(&context_id))
    {
        VWSS_LOG_ERROR(("ENGAPIContextGetPrimaryContextID failed."));
    }
    else if (OK != ENGAPIStreamStateGetCurrentDecoderLocatorEx(context_id, &locator))
    {
        /* In case of error while getting decoder locator, stream might not
           be running(for example : bootup scenario). Hence not returing error */
        VWSS_LOG_ERROR(("ENGAPIStreamStateGetCurrentDecoderLocatorEx failed.."));
    }
    else
    {
        VWSS_LOG_INFO(("Locator Type %d", locator.loc_type));
        if(locator.loc_type == LOCATOR_TYPE_DVB_SERVICE ||
           locator.loc_type == LOCATOR_TYPE_DVB_REF_SERVICE ||
           locator.loc_type == LOCATOR_TYPE_DVB_TS_SERVICE)
        {
            if (OK != ENGAPIDvbEimGetCurrentEventLocator(&locator, &temp_locator))
            {
                VWSS_LOG_ERROR(("ENGAPIDvbEimGetCurrentEventLocator failed..So Get Service CI "));
            }
            else
            {
                memcpy(&locator, &temp_locator, sizeof(LOCATOR));
                VWSS_LOG_INFO(("Copy Locator"));
            }
        }

        if(locator.loc_type==LOCATOR_TYPE_DVB_EVENT)
        {
            sprintf((char *)locator.content_identifier,"dvb://%04X.%04X.%04X.%04X",
                                                   locator.loc.evt_ref.original_network_id,
                                                   locator.loc.evt_ref.transport_stream_id,
                                                   locator.loc.evt_ref.service_id,
                                                   locator.loc.evt_ref.event_id);

            VWSS_LOG_INFO(("make identifier %s", locator.content_identifier));
            if (VWS_STATUS_OK != (VWS_Format_String_Property_To_JSON(json_resp,
               JSON_FIELD_ACT_SYS_CONXT_CONTENT_ID, (const char*)locator.content_identifier)))
            {
                VWSS_LOG_ERROR(("Error while setting JSON_FIELD_ACT_SYS_CONXT_CONTENT_ID !!"));
            }
            else
            {
                status = VWSS_API_STATUS_OK;
            }
        }
        else if(locator.loc_type==LOCATOR_TYPE_XTV_EVENT)   /*When STB boots up there may be delay in event acquistion*/
        {
            if(SYSTEM_STATUS_IS_OK(status = DPPPVR_API_GetLocatedProgramInfo(&catalog_item, locator.loc.xtv_prog_id)))
            {
                if(DP_PVR_BOOKING_TYPE_RECORD == catalog_item.event_type)
                {
                    if (VWS_STATUS_OK != (VWS_Format_String_Property_To_JSON(json_resp,
                       JSON_FIELD_ACT_SYS_CONXT_CONTENT_ID, (const char*)catalog_item.scheduleInstance)))
                    {
                        VWSS_LOG_ERROR(("Error while setting JSON_FIELD_ACT_SYS_CONXT_CONTENT_ID !!"));
                    }
                    else
                    {
                        status = VWSS_API_STATUS_OK;
                    }
                }
                else /* For Download event we return OK with out data */
                {
                    status = VWSS_API_STATUS_OK;
                }
            }
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetActiveContextContentInstanceId(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    CONTEXT_ID context_id;
    LOCATOR locator      = {0};
    LOCATOR temp_locator = {0};
    DP_PVR_CATALOG_ITEM_DETAILS catalog_item ={0};

    VWSS_LOG_FN_ENTRY();

    if (OK != ENGAPIContextGetPrimaryContextID(&context_id))
    {
        VWSS_LOG_ERROR(("ENGAPIContextGetPrimaryContextID failed."));
    }
    else if (OK != ENGAPIStreamStateGetCurrentDecoderLocatorEx(context_id, &locator))
    {
        /* In case of error while getting decoder locator, stream might not
           be running(for example : bootup scenario). Hence not returing error */
        VWSS_LOG_ERROR(("ENGAPIStreamStateGetCurrentDecoderLocatorEx failed.."));
    }
    else
    {
        if(locator.loc_type == LOCATOR_TYPE_DVB_SERVICE ||
           locator.loc_type == LOCATOR_TYPE_DVB_REF_SERVICE ||
           locator.loc_type == LOCATOR_TYPE_DVB_TS_SERVICE)
        {
            if (OK != ENGAPIDvbEimGetCurrentEventLocator(&locator, &temp_locator))
            {
                VWSS_LOG_ERROR(("ENGAPIDvbEimGetCurrentEventLocator failed..So Get Service CI "));
            }
            else
            {
                memcpy(&locator, &temp_locator, sizeof(LOCATOR));
                VWSS_LOG_INFO(("Copy Locator"));
            }
        }

        VWSS_LOG_INFO(("Locator Type %d", locator.loc_type));
        if(locator.loc_type==LOCATOR_TYPE_DVB_EVENT)
        {
            sprintf((char *)locator.content_identifier,"dvb://%04X.%04X.%04X.%04X",
                                                   locator.loc.evt_ref.original_network_id,
                                                   locator.loc.evt_ref.transport_stream_id,
                                                   locator.loc.evt_ref.service_id,
                                                   locator.loc.evt_ref.event_id);

            VWSS_LOG_INFO(("make identifier %s", locator.content_identifier));
            if (VWS_STATUS_OK != (VWS_Format_String_Property_To_JSON(json_resp,
               JSON_FIELD_ACT_SYS_CONXT_CONTENT_INSTANCE_ID, (const char*)locator.content_identifier)))
            {
                VWSS_LOG_ERROR(("Error while setting JSON_FIELD_ACT_SYS_CONXT_CONTENT_INSTANCE_ID !!"));
            }
            else
            {
                status = VWSS_API_STATUS_OK;
            }
        }
        else if(locator.loc_type==LOCATOR_TYPE_XTV_EVENT)   /*When STB boots up there may be delay in event acquistion*/
        {
            if(SYSTEM_STATUS_IS_OK(status = DPPPVR_API_GetLocatedProgramInfo(&catalog_item, locator.loc.xtv_prog_id)))
            {
                if(DP_PVR_BOOKING_TYPE_RECORD == catalog_item.event_type)
                {
                    if (VWS_STATUS_OK != (VWS_Format_String_Property_To_JSON(json_resp,
                       JSON_FIELD_ACT_SYS_CONXT_CONTENT_INSTANCE_ID, (const char*)catalog_item.scheduleInstance)))
                    {
                        VWSS_LOG_ERROR(("Error while setting JSON_FIELD_ACT_SYS_CONXT_CONTENT_INSTANCE_ID !!"));
                    }
                    else
                    {
                        status = VWSS_API_STATUS_OK;
                    }
                }
                else /* For Download event we return OK with out data */
                {
                    status = VWSS_API_STATUS_OK;
                }
            }
        }
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetActiveContextUri(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    CONTEXT_ID context_id;
    LOCATOR locator      = {0};
    LOCATOR temp_locator = {0};
    DP_PVR_CATALOG_ITEM_DETAILS catalog_item ={0};

    VWSS_LOG_FN_ENTRY();

    if (OK != ENGAPIContextGetPrimaryContextID(&context_id))
    {
        VWSS_LOG_ERROR(("ENGAPIContextGetPrimaryContextID failed."));
    }
    else if (OK != ENGAPIStreamStateGetCurrentDecoderLocatorEx(context_id, &locator))
    {
        /* In case of error while getting decoder locator, stream might not
           be running(for example : bootup scenario). Hence not returing error */
        VWSS_LOG_ERROR(("ENGAPIStreamStateGetCurrentDecoderLocatorEx failed.."));
    }
    else
    {
        if(locator.loc_type == LOCATOR_TYPE_DVB_SERVICE || locator.loc_type == LOCATOR_TYPE_DVB_REF_SERVICE ||locator.loc_type == LOCATOR_TYPE_DVB_TS_SERVICE)
        {
            if (OK != ENGAPIDvbEimGetCurrentEventLocator(&locator, &temp_locator))
            {
                VWSS_LOG_ERROR(("ENGAPIDvbEimGetCurrentEventLocator failed..So Get Service CI "));
            }
            else
            {
                memcpy(&locator, &temp_locator, sizeof(LOCATOR));
                VWSS_LOG_INFO(("Copy Locator"));
            }
        }

        VWSS_LOG_INFO(("Locator Type %d", locator.loc_type));
        if(locator.loc_type==LOCATOR_TYPE_DVB_EVENT)
        {
            sprintf((char *)locator.content_identifier,"dvb://%04X.%04X.%04X.%04X",
                                                   locator.loc.evt_ref.original_network_id,
                                                   locator.loc.evt_ref.transport_stream_id,
                                                   locator.loc.evt_ref.service_id,
                                                   locator.loc.evt_ref.event_id);

            VWSS_LOG_INFO(("make identifier %s", locator.content_identifier));
            if (VWS_STATUS_OK != (VWS_Format_String_Property_To_JSON(json_resp,
               JSON_FIELD_ACT_SYS_CONXT_URI, (const char*)locator.content_identifier)))
            {
                VWSS_LOG_ERROR(("Error while setting JSON_FIELD_ACT_SYS_CONXT_URI !!"));
            }
            else
            {
                status = VWSS_API_STATUS_OK;
            }
        }
        else if(locator.loc_type==LOCATOR_TYPE_XTV_EVENT)   /*When STB boots up there may be delay in event acquistion*/
        {
            if(SYSTEM_STATUS_IS_OK(status = DPPPVR_API_GetLocatedProgramInfo(&catalog_item, locator.loc.xtv_prog_id)))
            {
                if((DP_PVR_BOOKING_TYPE_RECORD == catalog_item.event_type) ||
                   (DP_PVR_BOOKING_TYPE_DOWNLOAD == catalog_item.event_type))
                {
                    if (VWS_STATUS_OK != (VWS_Format_String_Property_To_JSON(json_resp,
                       JSON_FIELD_ACT_SYS_CONXT_URI, (const char*)catalog_item.uri)))
                    {
                        VWSS_LOG_ERROR(("Error while setting JSON_FIELD_ACT_SYS_CONXT_URI !!"));
                    }
                    else
                    {
                        status = VWSS_API_STATUS_OK;
                    }
                }
            }
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetActiveContextInfoAndComposeJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    if(VWSS_API_STATUS_OK != GetActiveContextItemType(json_resp))
    {
        VWSS_LOG_ERROR(("GetActiveContextItemType failed !!"));
    }
    else if(VWSS_API_STATUS_OK != GetActiveContextServiceId(json_resp))
    {
        VWSS_LOG_ERROR(("GetActiveContextServiceId failed !!"));
    }
    else if(VWSS_API_STATUS_OK != GetActiveContextContentId(json_resp))
    {
        VWSS_LOG_ERROR(("GetActiveContextContentId failed !!"));
    }
    else if(VWSS_API_STATUS_OK != GetActiveContextContentInstanceId(json_resp))
    {
        VWSS_LOG_ERROR(("GetActiveContextContentInstanceId failed !!"));
    }
    else if(VWSS_API_STATUS_OK != GetActiveContextUri(json_resp))
    {
        VWSS_LOG_ERROR(("GetActiveContextUri failed !!"));
    }
    else
    {
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);

    return status;
}

static SYSTEM_STATUS GetNetworkInfoIPAddress(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    UBYTE address[MAX_IP_ADDR_LEN]  = {0};
    UBYTE json_string[MAX_IP_ADDR_LEN] = {0};
    IP_VERSION version=0;

    VWSS_LOG_FN_ENTRY();

    if(OK != ENGAPIStorageGetIPParameter(IP_PARAMETER_ADDRESS, address, &version))
    {
        VWSS_LOG_ERROR(("ENGAPIStorageGetIPParameter IP_PARAMETER_ADDRESS failed !!"));
    }
    else
    {
        if(IP_VERSION_IPV4 == version)
        {
            sprintf((char *)json_string, "%d.%d.%d.%d", address[0],address[1],address[2],address[3]);
            VWSS_LOG_INFO(("The addres is %s", json_string));
            if (VWS_STATUS_OK != (VWS_Format_String_Property_To_JSON(json_resp,
               JSON_FIELD_NETWORK_INFO_IP_ADDRESS, (const char *)json_string)))
            {
                VWSS_LOG_ERROR(("Error while setting JSON_FIELD_NETWORK_INFO_IP_ADDRESS !!"));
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

static SYSTEM_STATUS GetNetworkInfoSubnetMask(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    UBYTE address[MAX_IP_ADDR_LEN]  = {0};
    UBYTE json_string[MAX_IP_ADDR_LEN] = {0};
    IP_VERSION version=0;

    VWSS_LOG_FN_ENTRY();

    if(OK != ENGAPIStorageGetIPParameter(IP_PARAMETER_SUBNET_MASK, address, &version))
    {
        VWSS_LOG_ERROR(("ENGAPIStorageGetIPParameter IP_PARAMETER_SUBNET_MASK failed !!"));
    }
    else
    {
        if(IP_VERSION_IPV4 == version)
        {
            sprintf((char *)json_string, "%d.%d.%d.%d", address[0],address[1],address[2],address[3]);
            VWSS_LOG_INFO(("The addres is %s", json_string));
            if (VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(json_resp,
                JSON_FIELD_NETWORK_INFO_IP_SUBNET_MASK, (const char *)json_string))
            {
                VWSS_LOG_ERROR(("Error while setting  JSON_FIELD_NETWORK_INFO_IP_SUBNET_MASK !!"));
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

static SYSTEM_STATUS GetNetworkInfoDefaultGateway(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    UBYTE address[MAX_IP_ADDR_LEN]  = {0};
    UBYTE json_string[MAX_IP_ADDR_LEN] = {0};
    IP_VERSION version=0;

    VWSS_LOG_FN_ENTRY();

    if(OK != ENGAPIStorageGetIPParameter(IP_PARAMETER_DEFAULT_GATEWAY, address, &version))
    {
        VWSS_LOG_ERROR(("ENGAPIStorageGetIPParameter IP_PARAMETER_DEFAULT_GATEWAY failed !!"));
    }
    else
    {
        if(IP_VERSION_IPV4 == version)
        {
            sprintf((char *)json_string, "%d.%d.%d.%d", address[0],address[1],address[2],address[3]);
            VWSS_LOG_INFO(("The addres is %s", json_string));
            if (VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(json_resp,
                JSON_FIELD_NETWORK_INFO_DEFAULT_GATEWAY, (const char *)json_string))
            {
                VWSS_LOG_ERROR(("Error while setting  JSON_FIELD_NETWORK_INFO_DEFAULT_GATEWAY !!"));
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

static SYSTEM_STATUS GetNetworkInfoPrimaryDnsServer(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    UBYTE address[MAX_IP_ADDR_LEN]  = {0};
    UBYTE json_string[MAX_IP_ADDR_LEN] = {0};
    IP_VERSION version=0;

    VWSS_LOG_FN_ENTRY();

    if(OK != ENGAPIStorageGetIPParameter(IP_PARAMETER_PRI_DNS_SERVER, address, &version))
    {
        VWSS_LOG_ERROR(("ENGAPIStorageGetIPParameter IP_PARAMETER_PRI_DNS_SERVER failed !!"));
    }
    else
    {
        if(IP_VERSION_IPV4 == version)
        {
            sprintf((char *)json_string, "%d.%d.%d.%d", address[0],address[1],address[2],address[3]);
            VWSS_LOG_INFO(("The addres is %s", json_string));
            if (VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(json_resp,
                JSON_FIELD_NETWORK_INFO_PRIMARY_DNS_SERVER, (const char *)json_string))
            {
                VWSS_LOG_ERROR(("Error while setting  JSON_FIELD_NETWORK_INFO_PRIMARY_DNS_SERVER !!"));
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

static SYSTEM_STATUS GetNetworkInfoSecondaryDnsServer(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    UBYTE address[MAX_IP_ADDR_LEN]  = {0};
    UBYTE json_string[MAX_IP_ADDR_LEN] = {0};
    IP_VERSION version=0;

    VWSS_LOG_FN_ENTRY();

    if(OK != ENGAPIStorageGetIPParameter(IP_PARAMETER_SEC_DNS_SERVER, address, &version))
    {
        VWSS_LOG_ERROR(("ENGAPIStorageGetIPParameter IP_PARAMETER_SEC_DNS_SERVER failed !!"));
    }
    else
    {
        if(IP_VERSION_IPV4 == version)
        {
            sprintf((char *)json_string, "%d.%d.%d.%d", address[0],address[1],address[2],address[3]);
            VWSS_LOG_INFO(("The addres is %s", json_string));
            if (VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(json_resp,
                JSON_FIELD_NETWORK_INFO_SECONDARY_DNS_SERVER, (const char *)json_string))
            {
                VWSS_LOG_ERROR(("Error while setting  JSON_FIELD_NETWORK_INFO_SECONDARY_DNS_SERVER !!"));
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

static SYSTEM_STATUS GetNetworkInfoAndComposeJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    if(VWSS_API_STATUS_OK != GetNetworkInfoIPAddress(json_resp))
    {
        VWSS_LOG_ERROR(("GetNetworkInfoIPAddress failed !!"));
    }
    else if(VWSS_API_STATUS_OK != GetNetworkInfoSubnetMask(json_resp))
    {
        VWSS_LOG_ERROR(("GetNetworkInfoSubnetMask failed !!"));
    }
    else if(VWSS_API_STATUS_OK != GetNetworkInfoDefaultGateway(json_resp))
    {
        VWSS_LOG_ERROR(("GetNetworkInfoDefaultGateway failed !!"));
    }
    else if(VWSS_API_STATUS_OK != GetNetworkInfoPrimaryDnsServer(json_resp))
    {
        VWSS_LOG_ERROR(("GetNetworkInfoPrimaryDnsServer failed !!"));
    }
    else if(VWSS_API_STATUS_OK != GetNetworkInfoSecondaryDnsServer(json_resp))
    {
        VWSS_LOG_ERROR(("GetNetworkInfoSecondaryDnsServer failed !!"));
    }
    else
    {
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetDisplayFormatFromJSONString(USHORT param_value,
                                                    UBYTE aspect_ratio,
                                                    UBYTE *nv_display_format,
                                                    DISPLAY_FORMAT *core_type)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    switch(aspect_ratio)
    {
        case TV_4_3:
        {
            if (param_value == TV_FORMAT_LETTER_BOX)
            {
                *core_type = DF_LETTER_BOX;
                *nv_display_format = DISPLAY_MODE_LETTERBOX;
            }
            else if (param_value == TV_FORMAT_PAN_SCAN)
            {
                *core_type = DF_CENTER_CUT_12_5_PERCENT;
                *nv_display_format = DISPLAY_MODE_HORIZ_PAN_SCAN;
            }
            else if (param_value == TV_FORMAT_FULL_SCREEN)
            {
                *core_type = DF_FIT_TO_SCREEN;
                *nv_display_format = DISPLAY_MODE_HORIZ_COMPRESSION;
            }
            else
            {
                VWSS_LOG_ERROR(("videoFormat invalid paramter"));
                status = VWSS_API_STATUS_INVALID_PARAMETER;
            }
        }
        break;
        case TV_16_9:
        {
            if (param_value == TV_FORMAT_PILLER_BOX)
            {
                *core_type = DF_PILLAR_BOX;
                *nv_display_format = DISPLAY_MODE_PILLARBOX;
            }
            else if (param_value == TV_FORMAT_CUT_TOP_BOTTOM)
            {
                *core_type = DF_CENTER_CUT_12_5_PERCENT;
                *nv_display_format = DISPLAY_MODE_VERT_PAN_SCAN;
            }
            else if (param_value == TV_FORMAT_FULL_SCREEN)
            {
                *core_type = DF_FIT_TO_SCREEN;
                *nv_display_format = DISPLAY_MODE_HORIZ_EXPANSION;
            }
            else
            {
                VWSS_LOG_ERROR(("videoFormat invalid paramter"));
                status = VWSS_API_STATUS_INVALID_PARAMETER;
            }
        }
        break;
        default :
            VWSS_LOG_ERROR(("Invalid spect Ratio"));
            status = VWSS_API_STATUS_ERROR;
        break;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static void MapDisplayModeTypeToDisplayFormatType(DisplayModeType  disp_mode_type,
            DisplayFormatType *pdisp_format_type)
{
    VWSS_LOG_FN_ENTRY();

    switch(disp_mode_type)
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
        {
            VWSS_LOG_ERROR((" Invalid Display Mode Type"));
        }
    }
}

static SYSTEM_STATUS MapAspectRatioToApplicationValue(UBYTE aspect_ratio, USHORT *param_value)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    switch(aspect_ratio)
    {
        case TV_4_3:
        {
            *param_value = AR_4_3;
        }
        break;
        case TV_16_9:
        {
            *param_value = AR_16_9;
        }
        break;
        default :
        {
            VWSS_LOG_ERROR((" Invalid Aspect ratio"));
            status = VWSS_API_STATUS_ERROR;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapDisplayFormatToApplicationValue(UBYTE display_format, UBYTE aspect_ratio, USHORT *param_value)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    DisplayFormatType disp_format_type;

    VWSS_LOG_FN_ENTRY();

    if(display_format < TV_FORMAT_LAST_VALUE)
    {
        MapDisplayModeTypeToDisplayFormatType((DisplayModeType)(display_format),
                                            &disp_format_type);
    }
    else
    {
        disp_format_type = (DisplayModeType)display_format;
    }

    if(aspect_ratio == TV_4_3)
    {
        switch(disp_format_type)
        {
            case DISPLAY_FORMAT_LETTER_BOX:
            {
                *param_value = TV_FORMAT_LETTER_BOX;
            }
            break;
            case DISPLAY_FORMAT_CENTER_CUT_12_5_PERCENT:
            {
                *param_value = TV_FORMAT_PAN_SCAN;
            }
            break;
            case DISPLAY_FORMAT_FIT_TO_SCREEN:
            {
                *param_value = TV_FORMAT_FULL_SCREEN;
            }
            break;
            default:
            {
                VWSS_LOG_ERROR(("Invalid videoformat for TV_4_3"));
                status = VWSS_API_STATUS_ERROR;
            }
        }
    }
    else if(aspect_ratio == TV_16_9)
    {
        switch(disp_format_type)
        {
            case DISPLAY_FORMAT_PILLAR_BOX:
            {
                *param_value = TV_FORMAT_PILLER_BOX ;
            }
            break;
            case DISPLAY_FORMAT_FIT_TO_SCREEN:
            {
                *param_value = TV_FORMAT_FULL_SCREEN;
            }
            break;
            case DISPLAY_FORMAT_CENTER_CUT_12_5_PERCENT:
            {
                *param_value = TV_FORMAT_CUT_TOP_BOTTOM;
            }
            break;
            default:
            {
                VWSS_LOG_ERROR(("Invalid videoformat for TV_16_9"));
                status = VWSS_API_STATUS_ERROR;
            }
        }
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapTVtypeToApplicationValue(UBYTE tv_type, USHORT *param_value)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    switch(tv_type)
    {
        case TV_TYPE_HD:
        {
            *param_value = OUTPUT_HDMI;
        }
        break;
        case TV_TYPE_SD:
        {
            *param_value = OUTPUT_COMPOSITE;
        }
        break;
        default :
        {
            VWSS_LOG_ERROR((" Invalid TV type"));
            status = VWSS_API_STATUS_ERROR;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapApplicationValueToTvType(USHORT param_value, UBYTE *tv_type)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if (param_value == OUTPUT_HDMI)
    {
        *tv_type = TV_TYPE_HD;
    }
    else if (param_value == OUTPUT_COMPOSITE )
    {
        *tv_type = TV_TYPE_SD;
    }
    else
    {
        VWSS_LOG_ERROR(("Invalid TV type"));
        status = VWSS_API_STATUS_ERROR;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapApplicationValueToResolution(USHORT param_value, DISPLAY_RESOLUTION *resolution)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if (param_value == RES_TV_PREFERRED)
    {
        *resolution = DR_PASS_THROUGH;
    }
    else if (param_value == RES_576p)
    {
        *resolution = DR_720X576P;
    }
    else if (param_value == RES_576i)
    {
        *resolution = DR_720X576I;
    }
    else if (param_value == RES_720p)
    {
        *resolution = DR_1280X720P;
    }
    else if (param_value == RES_1080i)
    {
        *resolution = DR_1920X1080I;
    }
    else if (param_value == RES_1080p)
    {
        *resolution = DR_1920X1080P;
    }
    else
    {
        VWSS_LOG_ERROR(("videoResolution invalid paramter"));
        status = VWSS_API_STATUS_ERROR;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS mapApplicationValueToAspectRatio(USHORT param_value, UBYTE *value)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if (param_value == AR_4_3)
    {
        *value = TV_4_3;
    }
    else if (param_value == AR_16_9)
    {
        *value = TV_16_9;
    }
    else
    {
        VWSS_LOG_ERROR(("videoAspectRatio invalid paramter"));
        status = VWSS_API_STATUS_ERROR;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetGroupId(UBYTE tv_type, USHORT *group_id)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    /* TV type HD by default sets all the videos in 16 : 9 format.
    There is no effect observed when 4:3 aspect ratio is set in TV type HD*/
    if (tv_type == TV_TYPE_HD)
    {
        *group_id = HD_VIDEO_OUTPUT_GROUP_ID;
    }
    else if (tv_type == TV_TYPE_SD)
    {
        *group_id = SD_VIDEO_OUTPUT_GROUP_ID;
    }
    else
    {
        VWSS_LOG_ERROR(("TV type is not supported"));
        status = VWSS_API_STATUS_ERROR;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static void FillHDPortInfoFromNVHDsettings(PERSISTENT_HD_PORT *hd_port,
    NVRAM_HD_SETTINGS *nvram_hd_settings)
{
    hd_port->port_type         = nvram_hd_settings->port_type;
    hd_port->aspect_ratio       = nvram_hd_settings->aspect_ratio;
    hd_port->display_format     = nvram_hd_settings->display_format;
    hd_port->active_video_mode  = nvram_hd_settings->active_video_mode;
    memcpy(hd_port->pref_res, nvram_hd_settings->pref_res, EPGE_NV_MAX_USER_VIDEO_MODES);
}

#ifdef FEATURE_IVG
static void FillAppId(UBYTE *app_id)
{
    UBYTE indx = 0;

    /* Set the descriptor tag */
    app_id[0] = APP_ID_DESCRIPTOR_TAG;

    /* Set the number of bytes that follow this byte */
    app_id[1] = APP_ID_DESCRIPTOR_LEN - 2;

    for (indx = 2; indx < APP_ID_DESCRIPTOR_LEN; indx++)
    {
        app_id[indx] = 0xFF;
    }
}
#endif /* FEATURE_IVG */

