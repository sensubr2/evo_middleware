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
*  Task/Module Name    :  Video Guard Module                                  *
*  File Name           :  VideoGuard.c                                        *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG Video Guard              *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.40  $$Author:   baskara  $$Date:   Aug 27 2007 15:57:44  $  *
*                                                                             *
******************************************************************************/

/* Common Includes */
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <stdint.h>
#include "type.h"
#include "device.h"
#if (defined FEATURE_METADATA_IMAGE_CACHING || defined FEATURE_CHANNEL_LOGO || FEATURE_DUPM_SUPPORT)
#include <nds/xstd.h>

#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "diag_log.h"
#endif

#include "ucos.h"
#include "xtv1_037.h"
#ifdef FEATURE_MR_DVR_SERVER
#include "ara_server.h"
#endif

#ifdef FEATURE_IVG
#include "n3t009.h"
#include "n3t309.h"
#include "dvernpnc.h"
#endif /* FEATURE_IVG */

/* CMDC */
#include "cmdc_api_pb.h"

/* Core Includes */
#include "apitype.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apigui.h"
#include "apidbm.h"
#include "apicaci.h"
#include "apirtc.h"
#include "api_cmm.h"
#include "apimodem.h"
#include "apihdtv.h"
#include "apixdbg.h"
#include "api_upnp.h"
#include "apidev.h"
#include "apidld.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"
#if (defined ENABLE_EMD_SUPPORT)
#include "apievent.h"
#endif
#if (defined FEATURE_METADATA_IMAGE_CACHING || defined FEATURE_CHANNEL_LOGO)
#include "apimdm.h"
#endif
#include "service_common.h"

/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"
#endif

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* MSP includes */
#include "mspif.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

#ifdef FEATURE_DRM_SUPPORT
#include "vgc_drm.h"
#include "vgc_dsam.h"
#include "vg_dsam.h"
#endif  /*ENABLE_DRM_SUPPORT */

#ifdef FEATURE_OPEN_APP_SUPPORT
#include "vws_common.h"
#endif /* FEATURE_OPEN_APP_SUPPORT  */



/* Girgit */
#include "gimtypes.h"

#include "lpsapi_common.h"

/* AppEngine Includes */
#include "cfg.h"
#include "appbase.h"
#include "states.h"
#include "appevent.h"
#include "transportstream.h"
#include "istorage.h"
#include "dvbsim.h"
#include "favourites.h"
#include "corestubs.h"
#include "blocked.h"
#include "dvbeim.h"
#include "stream.h"
#include "onsim.h"
#include "bmail.h"
#include "parental.h"
#include "videoguard.h"
#include "purchase.h"
#include "xtvsim.h"
#include "xtveim.h"
#include "xtvcontrol.h"
#include "pluggabledevice.h"
#include "xtvdevicevalidation.h"
#include "caservicemapping.h"
#if (defined FEATURE_METADATA_IMAGE_CACHING || defined FEATURE_CHANNEL_LOGO)
#include "imagecaching.h"
#endif
#include "xtvsignup.h"
#include "xtvpush.h"
#include "cam.h"
#include "biss.h"
#include "usermonitoring.h"
#include "hidef.h"
#include "data2ird.h"
#include "session.h"
#include "xtvappengclient.h"
#include "remoteavtaction.h"
#include "system.h"
#include "streamstate.h"
#include "remotebook.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "context.h"
#include "timebasedblock.h"
#include "hephistory.h"
#include "clientdef.h"
#ifdef FEATURE_PANORAMA_ENABLE_SOFT_LAUNCH
#include "remoteaction.h"
#include "remotediag.h"
#endif /* FEATURE_PANORAMA_ENABLE_SOFT_LAUNCH */
#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
#include "wifi.h"
#endif
#ifdef FEATURE_GPRS_PROXIMITY
#include "gprs.h"
#endif

#ifdef FEATURE_HEP_BILL_ON_VIEW
#include "billonview.h"
#endif

/* For Logger */
#include "appenglog.h"
#ifdef ENABLE_FP_MONITORING
#include "fpmonitor.h"
#endif /* ENABLE_FP_MONITORING */
#ifdef FEATURE_EPG_ADS
#include "dltypes.h"
#include "dynamiclite.h"
#endif
#ifdef ENABLE_UPNP_CLIENT
#include "upnpclient.h"
#endif

#ifdef FEATURE_ENABLE_QR_CODE_SUPPORT
#include "api_dvci.h"
#endif /* FEATURE_ENABLE_QR_CODE_SUPPORT */

#ifdef FEATURE_DUPM_SUPPORT
#include "dupm_api.h"
#include "upm.h"
#endif /* FEATURE_DUPM_SUPPORT */

#include "pinman.h"
/*LPS*/
#include "lpsapi_util.h"

#ifdef ENABLE_EMD_SUPPORT
#include "dp_api.h"
#include "db_client_api.h"
#include "service_api.h"
#endif

#ifdef FEATURE_GENIE_SUPPORT
#include "geniesupport.h"
#endif
#ifdef ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT
#include "vwss_sp_ccs_notification.h"
#endif

#ifdef ENABLE_NOTIFICATION_SERVICES_SUPPORT
#include "rnc_cfg.h"
#endif

#if (defined FEATURE_OPEN_APP_SUPPORT && defined FEATURE_MEDIA_GATEWAY_CLIENT)
#include "mgwclient.h"
/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif

#include "apidlddg.h"
#include "diagnostics.h"

#ifdef ENABLED_WATER_MARKING_SUPPORT
#include "wm_api.h"
#endif /* ENABLED_WATER_MARKING_SUPPORT */

#ifdef FEATURE_ONEWAY_RECOMMENDATIONS
#include "recommendations.h"
#endif
#ifdef EPGENGINE_CONFIG_STATISTIC_ENGINE
/* SE Specefic */
#include "setypes.h"
#include "hp.h"
#include "sequery.h"
#include "sedbm.h"
#include "seconfig.h"
#include "sefeeder.h"
#endif
#ifdef FEATURE_CHANNEL_SEGMENTATION
#include "channelsegmentation.h"
#include "csacquisition.h"
#include "csprofile.h"
#endif /*FEATURE_CHANNEL_SEGMENTATION*/

#include "commercialicon.h"

#ifdef FEATURE_CHANNEL_SUBSCRIPTION
/**** do not change value, it is in sync with n3t009.h */
#define SLOT_SERVICE_BITMAP_BLOCK   7
#endif

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)  EPGE_VIDEOGUARD_DBG(params)
#else
    #define EPGE_DBG(params)
#endif



UBYTE   g_vdgd_comp_id = INVALID_COMP_ID;
#ifdef FEATURE_MTBF_SUPPORT
BOOLEAN g_command_led_indicator_status = FALSE;
#endif

#ifdef FEATURE_AUTO_STANDBY
#include "autostandby.h"
#endif /*FEATURE_AUTO_STANDBY*/

#ifdef FEATURE_EMS_TEST_FRAME_WORK
#include "ems_sanity_check_api.h"
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

/* BEGIN_IRIS_LIVE  */
/* PURPOSE:  To handle CA status notify to IRIS-WRAPPER and IRIS-SDK Client*/
#if defined (FEATURE_DAI_SDK) || defined (IRIS_LIVE)
#include "api_dai_sdk.h"
#endif
/* END_IRIS_LIVE  */

/*Even Max parental rating value should excess than FE  (CLIENT_GetMaxParentalRatingValue) ,
Currently max SI parental rating is supported upto 99 */
#define INVALID_PARENTAL_RATING  (0x00)

#define NUMBER_OF_BYTES_TO_READ     1

extern UBYTE determineUnicodePageEx(UBYTE *string);

extern GCA_STATUS APICaContentEnquiry(TAG xconnection, const DVB_EVENT_REF* event_ref, UBYTE* purchase_bundle);
extern GCA_STATUS APICaCancelContentEnquiry(const DVB_EVENT_REF* event_ref);

extern GCA_STATUS APICaGetAccountSlotDataByTag(UBYTE account_slot_type,TAG account_tag, UBYTE *account_slot_data, ULONG *acc_slot_data_size);
extern GCA_STATUS APICaGetExtDiagnosticData(UBYTE *input_data,ULONG input_data_size,UBYTE *output_data, ULONG *output_data_size);

#define ULONG_MAX_VALUE_MASK (0xFFFF)

#define VALID_END_DATE_FLAG_VALUE (0x02) /*If bit1 = 1 and bit0 = 0, then subscription end date is valid */

#define IS_INVALID_EVENT(event_ref) ((event_ref.event_id == 0) && (event_ref.original_network_id == 0) && (event_ref.service_id == 0) && (event_ref.transport_stream_id == 0))

/* The length is in GIGO format(Hex value - length will be in number of
Hex digit; ASCII - number of charachers),
   ca_service_id(4) + series_slot_id(4) + Program_id(8)) +
   Title Name length (40) */
#define EPG_REPORT_BACK_LIMIT_EXCEEDED_SCHEMA_LOOP_LENGTH      (0x38)

/* The descriptor length is inserted at the initial byte of the payload and the
length will be calculated in GIGO format.
data_schema_length(2) + schema_loop_length(2) +
   EPG_REPORT_BACK_LIMIT_EXCEEDED_SCHEMA_LOOP_LENGTH (0x38) */
#define EPG_REPORT_BACK_LIMIT_EXCEEDED_DESCRIPTOR_LENGTH       (0x3C)

/* descriptor_length(1) + data_schema_length(1) + schema_loop_length(1) +
   ca_service_id(2) + ca_account_id(2) + program_id(4) + asset_title(20)
note: This length is in bytes */
#define EPG_REPORT_BACK_LIMIT_EXCEEDED_PAYLOAD_LENGTH          (0x1F)

/* The length is in GIGO format(Hex value - length will be in number of
   Hex digit; ASCII - number of charachers),
   Booking status(2) + program_uri(40)["oig//catalog_id/program_id"] +
   asset_title(40)["Title"]*/
#define EPG_REPORT_BACK_REMOTE_BOOK_STATUS_SCHEMA_LOOP_LENGTH      (0x52)

/* The descriptor length is inserted at the initial byte of the payload and the
length will be calculated in GIGO format.
data_schema_length(2) + schema_loop_length(2) +
   EPG_REPORT_BACK_REMOTE_BOOK_STATUS_SCHEMA_LOOP_LENGTH (0x52) */
#define EPG_REPORT_BACK_REMOTE_BOOK_STATUS_DESCRIPTOR_LENGTH       (0x56)

/* Length in Bytes:
   descriptor_length(1) + data_schema(1) + schema_loop_length(1) +
   booking_status(1) + program_uri(20) + asset_title(20)*/
#define EPG_REPORT_BACK_REMOTE_BOOK_STATUS_PAYLOAD_LENGTH      (0x2C)

/* Maximum payload length can be of EPG_REPORT_BACK_REMOTE_BOOK_STATUS_PAYLOAD_LENGTH.
   This will be used to declare the payload byte array for CA callback */
#define EPG_REPORT_BACK_PAYLOAD_LENGTH (EPG_REPORT_BACK_REMOTE_BOOK_STATUS_PAYLOAD_LENGTH)

#define OIG_URI_PREFIX "oig://"

#define MOVE_TO_NEXT_DATA(data,str,offset)                 \
        memset((void*)str,0,EPGE_MAX_DSMCC_LINE_LENGTH);   \
        data += offset+1;

/* Default ca data initialization value */
#define VIDEOGUARD_CA_DATA_DEFAULT_VALUE                    \
{                                                           \
{0},                                                    \
{0,0},                                                  \
{CA_VIEWING_CARD,   CA_CARD_READY                   },  \
{0,                 0,              CA_VIEWING_CARD },  \
{0, {{  0,      0,      CA_VIEWING_CARD ,       0}}},       \
{{0}},                                                    \
{{0}},                                                    \
{0},                                                    \
{0},                                                    \
{0},                                                    \
{0},                                                    \
{{0}},                                                    \
{0},                                                    \
{0},                                                    \
{{0},0,CARD_CHAIN_STATUS_USE_NONE},                      \
{0},                                                    \
{{0},0},                                                \
    0,                                                      \
    0,                                                      \
    FALSE                                                   \
}

#ifdef FEATURE_HDMI_ENABLER
/* Default HDMI Service Authorized Data initialization value */
#define HDMI_SERVICE_AUTHORIZED_DATA_DEFAULT_VALUE           \
    {                                                        \
        FALSE,                                               \
        TRUE                                                \
    }
#endif /* FEATURE_HDMI_ENABLER */

#define INVALID_TIME 0

#define PS_EXPIRATION_EMM_PAYLOAD_DATA_LENGTH   (0x09)

#define MONOCHROME_COLOUR_MAP_SIZE (2)

#define LAST_TABLE_INDEX_IN_PURCHASE_PROBLEM_TABLE (22)

#ifdef FEATURE_TIME_BASED_BLOCK
#define GET_TIMEBASEDBLOCK_MSG(x) ((TIME_BASED_BLOCKED_STATE_BLOCKED == x)?\
                    APP_CA_MSG_TIME_BASED_BLOCK : APP_CA_MSG_CLEAR)
#endif

#ifdef FEATURE_ACCOUNT_BALANCE
/* Constant used to validate invalid data for Account balance info */
#define INVALID_ACCOUNT_BALANCE_DATA 0xFFFFFFFF
#define VALIDATE_ACCOUNT_BALANCE_DATA(__X__) (__X__ != INVALID_ACCOUNT_BALANCE_DATA)
#endif /* FEATURE_ACCOUNT_BALANCE */

#define NUMBER_OF_MONTHS_IN_YEAR (12)

#define NEXT_CSB_RESET_RETRY_DURATION (10*60)

#define CA_SERVICE_MONITOR_DELAY (60) /* In Seconds */

#define FIXED_LENGTH_OF_EXTENDED_DIAGNOSTIC_DESCRIPTOR       (2)
#define LENGTH_OF_DIAG_REQUEST                               (4)
#define LENGTH_OF_STB_INFO_BUFFER                            (32)
#define MAX_CARD_ID_LEN                                      (12)

/*
    This Macro is used to check whether the pattern "Rs."is present in Extended Event Description of XPush Event
    This is used to extract the price value after the pattern "Rs." in the extended event description.
    see below for example.
    IPPV Event- Rs.110. This is one of the biggest reason for celebrations as Sauraha celebrated 13th Chitwan Elephants.
    NOTE: This Pattern is added specifically for tatasky project.
*/
#define PRICE "Rs."

#define TIMEZONE_COUNTRYCODE_VALUE_LENGTH_MAX       (200)

/* Parental rating migration defines */
#define CA_MASTER_PASSWORD_LENGTH                    (4)

/* Card chaining status enum */
typedef enum
    _CARD_CHAIN_STATUS
    {
        CARD_CHAIN_STATUS_USE_NONE          = 0,
        CARD_CHAIN_STATUS_USE_EVENT_PAYLOAD = 1,
        CARD_CHAIN_STATUS_USE_API_STATUS    = 2
    } CARD_CHAIN_STATUS;

typedef enum _NOTIFICATION_REASON_BIT_MASK
{
    FEATURE_BIT_MASK_NONE = 0x0000,
    FEATURE_ACTIVE_BIT_MASK = 0x0001,
    RECHARGE_AMOUNT_BIT_MASK = 0x0002,
    THRESHOLD_BIT_MASK = 0x0004,
    TIME_OF_DAY_BIT_MASK = 0x0008,
    PERIODICITY_BIT_MASK = 0x0010,
    END_DATE_BIT_MASK = 0x0020
}NOTIFICATION_REASON_BIT_MASK;

#ifdef FEATURE_ACCOUNT_BALANCE
/* The masks 0x0001 and 0x0002 are not added as in the field to update byte that
 * comes in the EMM, bits 0 and 1 are spare bits.
 */
typedef enum _ACCOUNT_BALANCE_FIELD_TO_UPDATE_MASK
{
    FIELD_TO_UPDATE_MASK_NONE = 0x0000,
    ALA_CARTE_UPDATE_MASK = 0X0001,
    SUBSCRIBER_ID_UPDATE_MASK = 0X00002,
    MONTHLY_RENT_UPDATE_MASK = 0x0004,
    NEXT_RECHARGE_DATE_UPDATE_MASK = 0x0008,
    PREVIOUS_RECHARGE_DATE_AMOUNT_UPDATE_MASK = 0x0010,
    DAILY_BURN_RATE_UPDATE_MASK = 0x0020,
    ACCOUNT_BALANCE_GENERATION_DATE_UPDATE_MASK = 0x0040,
    STARTING_ACCOUNT_BALANCE_UPDATE_MASK = 0x0080,
    USER_ID_INFO_UPDATE_MASK = 0X4000,
    PACKAGE_ID_UPDATE_MASK = 0X8000,
    RESERVED_BYTE1_BIT0 = 0X0100,
    RESERVED_BYTE1_BIT1 = 0X0200,
    RESERVED_BYTE1_BIT2 = 0X0400,
    RESERVED_BYTE1_BIT3 = 0X0800,
    RESERVED_BYTE1_BIT4 = 0X1000,
    SUBSCRIBER_RECOMMENDED_RECHARGE_UPDATE_MASK = 0X2000
}ACCOUNT_BALANCE_FIELD_TO_UPDATE_MASK;
#endif /* FEATURE_ACCOUNT_BALANCE */

typedef enum _PPV_MODE
{
    OPPV_MODE = 0,
    IPPV_MODE = 1
}PPV_MODE;

/**/
typedef struct _CA_EVENT_PREFERRED_COMP_INFO
{
    ULONG cur_viewing_problem [MAX_CA_VIEWING_STATUS_WORDS];
    ULONG prev_viewing_problem[MAX_CA_VIEWING_STATUS_WORDS];
    BOOLEAN is_preferred;
}CA_EVENT_PREFERRED_COMP_INFO;

/* Application card chaining payload structure. */
typedef struct
    _APP_PL_CARD_CHAIN_DATA
    {
        PL_CA_CHAINING_STATUS   event_status;
        GCA_STATUS              api_status;
        CARD_CHAIN_STATUS       in_use_status;
    }APP_PL_CARD_CHAIN_DATA;

/* CA_VIEWING_DATA structure */
typedef struct
    _CONTEXT_CA_DATA
    {
        CONTEXT_ID                          context_id;
        PL_CADRM_VIEWING_STATUS             cadrm_viewing_status;
        PL_CA_EVENT_PURCHASE_STATUS         current_purchase_status;  /* current event purchase status (context id based) */
        APP_CA_COMPONENT_VIEWING_STATUS     ca_component_viewing_status;
        PL_UNKNOWN_CAS                      ca_unknown_system_ids;
        BOOLEAN                             is_valid_event_viewing_status;
        USHORT                               encryption_type;
        UBYTE                               parental_rating;
    } CONTEXT_CA_DATA;

/* VIDEOGUARD_CA_DATA structure */
typedef struct
    _VIDEOGUARD_CA_DATA
    {
        PL_CA_VERSION                       version;
        PL_CA_CARD_IMAGE_VERSION            card_image_version;
        PL_CA_CARD_STATUS                   card_status;
        PL_CA_CARD_VIEWING_CONFIG           card_viewing_config;
        PL_CA_CARD_CONFIG_EX                card_config_ex;
        PL_CA_EVENT_ACCOUNT_CONFIG          event_account_config;
        PL_CA_EVENT_ACCOUNT_SLOT_UPDATE     event_account_slot_update;
        PL_CA_OSD_MSG                       osd_msg;
        PL_CA_SYSTEM_CONFIG                 ca_system_config;
        PL_CA_REGION_CONFIG                 ca_region_config;
        PL_CA_EXTENDED_CONFIG               ca_extended_config;
        PL_CA_USER_PARAMETER_UPDATE         ca_user_parameter_update;
#ifdef FEATURE_DRM_SUPPORT
        PL_VGDRM_SAC_STATUS                 drm_sac_status;
#endif
#ifdef FEATURE_PROXIMITY_SUPPORT
        PL_CA_PROXIMITY_STATE               proximity_state;    /* Proximity Control state */
#endif
        APP_PL_CARD_CHAIN_DATA              card_chain_data;
        BOOLEAN                                 card_paired;
        UBYTE                           card_authorised;
        UBYTE                           info_byte;
        BOOLEAN                             tp_fta_subscription_status; /*Third Party FTA Subscription status (enabled/disabled) */
        /* Context(Service) specific information are put under the below structure,
            all other above data are system specific */
        CONTEXT_CA_DATA             context_ca_data[EPGE_MAX_NUMBER_OF_CONTEXTS];
        PL_CA_EVENT_PURCHASE_STATUS         future_purchase_status;/*future event purchase*/
    } VIDEOGUARD_CA_DATA;

#ifdef FEATURE_HDMI_ENABLER
/* HDMI_SERVICE_AUTHORIZED_DATA Structure. */
typedef struct _HDMI_SERVICE_AUTHORIZED_DATA
{
    BOOLEAN    isHDMIServiceAuthorised;
    BOOLEAN    isHDMIHotPlug;
}HDMI_SERVICE_AUTHORIZED_DATA;
#endif /* FEATURE_HDMI_ENABLER */

typedef struct
    _LAST_CA_STATUS
    {
        ULONG   event;
        USHORT  notification_type;
        LOCATOR event_locator;
        USHORT  purchase_status;
    } LAST_CA_STATUS;

typedef struct _EMM_BOUQUET_OFFSET_PAYLOAD
{
    UBYTE action_type;      /* Sub-type =0x21 for Bouque offset */
    UBYTE bouquet_offset;   /* Bouquet offset value. 0xFF mean no changes */
}EMM_BOUQUET_OFFSET_PAYLOAD;

#ifdef FEATURE_DRM_SUPPORT
typedef struct _DRM_EVENT_STATUS_PAYLOAD
{
    ULONG notify_type;
    DRM_SERVICE_STATUS srv_status;
}DRM_EVENT_STATUS_PAYLOAD;
#endif

typedef enum _SUBSCRIPTION_EXP_NOTIFICATION_TYPE
{
    NOTIFICATION_TYPE_LOW_BALANCE = 1,
    NOTIFICATION_TYPE_PREPAID_SERVICE_EXPIRATION = 2
}SUBSCRIPTION_EXP_NOTIFICATION_TYPE;

typedef struct _PREPAID_SERVICE_EXPIRATION_CACHE
{
    USHORT  ca_service_id;
    ULONG   exp_date; /* Prepaid event expiration date */
    ULONG   periodicity_date; /* Notify time for the next channel change */
}PREPAID_SERVICE_EXPIRATION_CACHE;

/* RTN update specific macros */
#define APP_ID_DESCRIPTOR_LEN                   (10)
#define SUBSCRIBER_NAME_URI                     "INS://iVGNP/33120"
#define SUBSCRIBER_URI_DILIMIER                 "%N"
#define SUBSCRIBER_URI_DILIMIER_LENGTH          (2)
#define NP_NAME_RTN                             (0x8160)  /* Named Parameter for Registered Telephone Number */
#define NP_USAGE_GROUP_RTN                      (0x02)

/* RTN update payload */
typedef struct _RTN_UPDATE_PAYLOAD
{
    RTN_ACTION  rtn_action;
} RTN_UPDATE_PAYLOAD;

/**********************Static declaration section******************/

/* Cuurent BAT id */
static
    USHORT  f_active_bouquet_ids[MAX_SUPPORTED_FRONT_ENDS] = {INVALID_BOUQUET_ID, INVALID_BOUQUET_ID};

/* is XTV feature enabled */
static
    BOOLEAN f_xtv_support  =   FALSE;

/* Current over air msg text buffer */
static UBYTE
    f_over_air_ca_msg[APP_CA_MSG_TEXT_MAX_SIZE];

/* Current extended over air msg text buffer */
static UBYTE
    f_extended_over_air_ca_msg[APP_CA_EXTENDED_MSG_TEXT_MAX_SIZE];

/*Max UNKNOWN CA SYSTEM ID Supported*/
static USHORT
     f_unknown_ca_system_ids[APP_MAX_NUM_OF_UNKNOWN_CA_SYSTEM_ID];

static MASTER_CARD_DETAIL f_master_card_detail = {0};

/* Current videoguard ca data structure */
static
    VIDEOGUARD_CA_DATA   f_current_videguard_ca_data = {{0}};

static LAST_CA_STATUS f_last_ca_status = {0};

#ifdef FEATURE_HDMI_ENABLER
/* HDMI Enabler Data Structure */
static
    HDMI_SERVICE_AUTHORIZED_DATA   f_hdmi_service_authorized_data = HDMI_SERVICE_AUTHORIZED_DATA_DEFAULT_VALUE;
#endif /* FEATURE_HDMI_ENABLER */

/* CA restrictions status   */

/* Future event restriction status  */


/* Determines if the current channel is blocked */
static
    BOOLEAN f_current_channel_blocked[EPGE_MAX_NUMBER_OF_CONTEXTS] = {0};

/* Table declaration */
/* Application ca msg table */
static
    APP_CA_MSG_PRIORITY_AND_TEXT f_app_ca_msg_map_table[APP_CA_MSG_MAP_TABLE_SIZE]      = APP_CA_MSG_MAP_TABLE_VALUE;

/* Actual size of the table */
static
    USHORT f_app_ca_msg_map_table_size = APP_CA_MSG_MAP_TABLE_SIZE;

/* Core to application card ca message */
static
    CORE_TO_APP_CA_MSG f_card_ca_msg_map_table[CARD_CA_MSG_MAP_TABLE_SIZE]               = CARD_CA_MSG_MAP_TABLE_VALUE;

/* Core to application ca display message */
static
    CORE_TO_APP_CA_MSG f_ca_display_ca_msg_map_table[CA_DISPLAY_CA_MSG_MAP_TABLE_SIZE]   = CA_DISPLAY_CA_MSG_MAP_TABLE_VALUE;

#ifdef FEATURE_DRM_SUPPORT
/* Core to application sac problem message */
static
    CORE_TO_APP_SAC_MSG f_sac_drm_msg_map_table[SAC_MSG_MAP_TABLE_SIZE]               = SAC_MSG_MAP_TABLE_VALUE;
#endif /*FEATURE_DRM_SUPPORT*/

#ifdef FEATURE_EPGE_UPNP_DEVICE_SETTINGS
static UBYTE f_domain_id_str[VGDRM_DOMAIN_ID_LENGTH + 1] = {0};
#endif /*FEATURE_EPGE_UPNP_DEVICE_SETTINGS*/

#if (defined FEATURE_HOUSEHOLD_FILTER_ENABLED || defined FEATURE_EPGE_UPNP_DEVICE_SETTINGS)
/* DRM Device ID is cached to avoid multiple calls to Core and UPNP for restarting the UPNP services. */
static UBYTE f_cached_drm_device_id[VGDRM_DEVICE_ID_LENGTH] = {0};
#endif

/* Core to application drm problem message */
static
    CORE_TO_APP_DRM_MSG f_drm_viewing_problem_msg_map_table[DRM_VIEWING_PROBLEM_DRM_MSG_MAP_TABLE_SIZE]   = DRM_VIEWING_PROBLEM_DRM_MSG_MAP_TABLE_VALUE;

/* Core to application ca problem message */
static
    CORE_TO_APP_CA_MSG f_ca_viewing_problem_ca_msg_map_table[CA_VIEWING_PROBLEM_CA_MSG_MAP_TABLE_SIZE]   = CA_VIEWING_PROBLEM_CA_MSG_MAP_TABLE_VALUE;

/* Core to application ca problem message */
static
    CORE_TO_APP_CA_MSG f_ca_purchase_problem_ca_msg_map_table[CA_PURCHASE_PROBLEM_CA_MSG_MAP_TABLE_SIZE]   = CA_PURCHASE_PROBLEM_CA_MSG_MAP_TABLE_VALUE;

/* Engine default CA components w.r.t. service types.*/
static const APP_CA_SERVICE_PREFERRED_COMPONENTS f_def_eng_preferred_components[] = ENGINE_DEFAULT_PREFERRED_COMPONENTS;

/* Component for which SI parental problem was notified least recently from Parental module.*/
static APP_COMPONENT_TYPE f_last_notified_PR_problem_comp_type = APP_CT_ALL;

/* CA waiver for Trailer */
static BOOLEAN  f_CA_waiver_set = FALSE;

static ULONG f_subscription_end_date = 0;   /* cache the subscription end date */

static BOOLEAN f_is_SE_monitor_requested = FALSE; /* Has EPG previously registered the SE Handler*/

static BOOLEAN f_is_SE_monitor_started = FALSE; /* SE monitor is started or not */

static BOOLEAN f_is_SE_notification_pending = FALSE; /* notification to EPG is pending or not */

static USHORT f_SE_notification_reason = FEATURE_BIT_MASK_NONE;

static TIMEUTIL_TIMER timer = {0, NULL, NULL};

/* Holds the exipration details of the prepaid/OPPV services */
static PREPAID_SERVICE_EXPIRATION_CACHE *f_prepaid_service_exp_cache = NULL;

/* Holds the ca service id of the current watching prepaid service */
static ULONG f_prepaid_ca_service_id = 0;

/* Flag to say whether prepaid expiration expiration is notified */
static BOOLEAN f_is_prepaid_service_expiration_notified = FALSE;

/* Holds the request Id and Locator */
static REQUEST_TABLE f_request_locator_table[MAX_NUM_OF_REQUESTS] = {{0}};

/* Local Cache of region block data to avoid calls to read from card through verifier */
static UBYTE f_region_a_data_block[CARD_PERSONAL_AREA_A_SIZE] = {0};
static UBYTE f_region_b_data_block[CARD_PERSONAL_AREA_B_SIZE] = {0};
static UBYTE f_region_c_data_block[CARD_PERSONAL_AREA_SIZE] = {0};
static UBYTE f_region_d_data_block[CARD_PERSONAL_AREA_SIZE] = {0};

/* If CA STB ID is part of the default friendly name then we need to wait till
personal bit modified notification comes, because after this only engine will get
the STB ID. As we should not set the friendly name with UPNP on each bit change
we need to use this flag */
static BOOLEAN f_is_friendly_name_set = FALSE;

#ifdef FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS
static SKIP_CH_BY_SUBSCRIPTION_STATUS_CONFIG f_skip_channel_by_subscription_status_config = {0};
#endif

#ifdef ENABLED_WATER_MARKING_SUPPORT
static WM_PL_CIVOL_ERROR f_last_watermark_event = {0,0};
#endif/* ENABLED_WATER_MARKING_SUPPORT */

/* Stores perosonal data from config file */
static CA_PERSONAL_BASED_PROPERTY_CONFIG_DATA
             f_personal_property_cfg_data_list[CA_PERSONAL_PROPERTY_MAX_VALUE];
static UBYTE f_last_ca_personal_property_status[CA_PERSONAL_PROPERTY_MAX_VALUE];
static UBYTE f_personal_bits_count = 0;

/* Composite output disabled or not */
static BOOLEAN f_is_composite_enabled = TRUE;

/* Previous HDCP value */
static UBYTE f_prev_hdcp_val = FALSE;

/* Get perosonal data info from f_personal_property_cfg_data_list else get data from config file */
static STATUS GetConfigInfoForCaPersonalPropertyType(
    _in_ CA_PERSONAL_PROPERTY property_type, _out_ BYTE *property_index);

static STATUS GetPersonalBitInfo(_in_ UBYTE region_block_size,
    _in_ BYTE property_index, _out_ UBYTE *property_value);

#ifdef FEATURE_HDMI_ENABLER
static void EnableHDMIAVPort( _in_ PL_CADRM_VIEWING_STATUS *payload );
#endif

static STATUS MapRequestIdToEventRef(_in_ USHORT slot_index, _out_ DVB_EVENT_REF* event_ref);

static STATUS HandleKeepAliveRequestTest(_in_ PL_CA_KEEP_ALIVE_REQUEST* payload);

/* This function should be called whenever current CA Restriction status is to be stored, for future restoring  */
/* EV_CA_EVENT_ACCOUNT_CONFIG internal handler function */
static STATUS
    HandleCAStatus_CA_EVENT_ACCOUNT_CONFIG (_in_ PL_CA_EVENT_ACCOUNT_CONFIG *payload);

/* EV_CA_EVENT_VIEWING_STATUS_EX internal handler function */
static STATUS
    HandleCAStatus_CA_EVENT_PURCHASE_STATUS(_in_ PL_CA_EVENT_PURCHASE_STATUS *payload, _in_ BOOLEAN notify);

#ifdef ENABLE_OPPV_EXPIRY_FROM_UCCS_RCED
static STATUS
    HandleCAStatus_CA_EVENT_SET_OPPV_EXPIRY_FROM_UCCS_RCED(
                                                    _in_ PL_CA_EV_OPPV_EXPIRY_FROM_UCCS_RCED *payload);
#endif

static STATUS
    HandleCAStatus_CA_EVENT_CGMSA_HDCP_FROM_UCCS_RCED(_in_ PL_CA_EV_CGMSA_HDCP_FROM_UCCS_RCED *payload);

static STATUS
    HandleCAStatus_CA_EVENT_ACCOUNT_SLOT_UPDATE (_in_ PL_CA_EVENT_ACCOUNT_SLOT_UPDATE *payload);

static STATUS
    HandleCAStatus_CA_CARD_STATUS(_in_ PL_CA_CARD_STATUS* payload, _in_ BOOLEAN notify);

static STATUS
    HandleCAStatus_CA_USER_PARAMETERS_READY(_in_ PL_CA_USER_PARAMETERS_READY *payload);

static void HandleBlockedChannelForCardStatus(void);
static void HandleParentalRatingForCardStatus(_in_ PL_CA_CARD_STATUS* payload);

/*Currently EPGEngine is not handling EV_CA_CARD_VIEWING_CONFIG event*/
/*
static STATUS
    HandleCAStatus_CA_CARD_VIEWING_CONFIG (_in_ PL_CA_CARD_VIEWING_CONFIG* payload);*/
static STATUS
    HandleCAStatus_CA_CARD_CONFIG_EX(PL_CA_CARD_CONFIG_EX *payload);
static STATUS
    HandleCAStatus_CA_CHAIN_STATUS(_in_ PL_CA_CHAINING_STATUS *payload, _in_ BOOLEAN notify);

static STATUS
    HandleConfig_CA_EXTENDED_CONFIG(_in_ PL_CA_EXTENDED_CONFIG *payload);

static STATUS
    HandleCAStatus_CA_VERSION(_in_ PL_CA_VERSION* payload);

static STATUS
    HandleCAStatus_CA_MSG_DISPLAY(_in_ PL_CA_OSD_MSG *payload, _in_ BOOLEAN notify);

static STATUS
   HandleCAStatus_CA_EXTENDED_MSG_DISPLAY(_in_ PL_CA_OSD_MSG *payload, _in_ BOOLEAN notify);

static STATUS
    HandleBlocked_AP_EV_EPG_RESTRICTION_BLOCKED_CHANNEL(PL_BLOCKED_STATUS* payload, _in_ BOOLEAN notify);

static STATUS
    HandleCAStatus_CA_REGION_CONFIG(_in_ PL_CA_REGION_CONFIG * ca_region);

static STATUS
    HandleCAStatus_CA_SYSTEM_CONFIG(_in_ PL_CA_SYSTEM_CONFIG *payload);

static STATUS
    HandleCAStatus_CA_CARD_IMAGE_VERSION(_in_ PL_CA_CARD_IMAGE_VERSION* payload);

static STATUS
    HandleCAStatus_CA_UNKNOWN_CA_SYSTEM(_in_ PL_UNKNOWN_CAS* payload, _in_ BOOLEAN notify);

static STATUS
    HandleCAStatus_AP_EV_EPG_RESTRICTION_PARENTAL_RATING(_in_ PL_CADRM_VIEWING_STATUS *payload, _in_ BOOLEAN notify);

static STATUS HandleCASystem_CA_CARD_PAIRED(_in_ PL_CA_CARD_PAIRED *payload);

static STATUS HandleCAStatus_CA_NEW_PMT_UPDATE(_in_ PL_CA_NEW_PMT_UPDATE * payload);

static STATUS HandleCAPurchaseEx(_in_ PL_CA_PURCHASE_COMPLETED *payload);

#ifdef FEATURE_HEADEND_PURCHASE_HISTORY
static STATUS HandleCAPurchaseHistory(_in_ PL_CA_GET_PURCHASE_HISTORY_COMPLETED *payload);
#endif /* FEATURE_HEADEND_PURCHASE_HISTORY */

static STATUS  HandleCAProximityEnforcementDetails(_in_ PL_CA_MASTER_SLAVE_DETAILS *payload);

#ifdef FEATURE_PROXIMITY_SUPPORT
static STATUS HandleProximityOSD(_in_ PL_CA_OSD_MSG *payload);
#endif

static STATUS HandleCAProximityEnforcementOSDMsg(_in_ PL_CADRM_VIEWING_STATUS *payload);

static void SetExpirationDateForOPPVEvent(_in_ LOCATOR *locator, _in_ LOCATOR *xtv_locator);
#ifdef FEATURE_PPV_REMOTE_BOOKING
static void SetExpirationDateForRemoteBookedPPVEvent(_in_ LOCATOR *xtv_locator, _in_ PURCHASE_OPTION * purchase_option);
#endif /*FEATURE_PPV_REMOTE_BOOKING*/
static void SetExpirationDateForLinearEvent(_in_ LOCATOR *locator, _in_ LOCATOR *xtv_locator, PURCHASE_STATUS purchase_status);

static USHORT ComputeBouquetID( _in_ USHORT card_bouquet_id ) ;

static STATUS  VIDEOGUARD_GetCASystemStatus(_out_ VIDEOGUARD_CARD_ERR_STATE *card_err_status);

static STATUS VIDEOGUARD_HandleHDCPCopyProtection(_in_ UBYTE hdcp_attr_value);

static STATUS VIDEOGUARD_HandleCompositeOutput(_in_ UBYTE new_cgmsa_value);

static STATUS PerformParentalThresholdMigration(void);

#if (defined ENABLE_IBSI_SUPPORT && defined FEATURE_EXT_EVENT_INFO)
static STATUS ExtractPriceFromExtEvtDesc(_in_ LOCATOR *event_locator, _out_ UBYTE *price);
#endif /* ENABLE_IBSI_SUPPORT && FEATURE_EXT_EVENT_INFO */

static ULONG
    GetAppCAMsgPriority(_in_ ULONG msg_number);

/* Get the over air message from over air card problem message pool */
static STATUS
    GetCardProblemCAMsgNumber(_out_ ULONG *msg_number);

static STATUS
    GetUnknownCASystemIDCAMsgNumber(_in_ USHORT context_index, _out_ ULONG *msg_number);

/* Get the over air message from card chain Status */
static STATUS
    GetChainCardCAMsgNumber(_out_ ULONG *msg_number);

/* Get the ca display message from CASM display message pool(including over air OSD) */
static STATUS
    GetCADisplayCAMsgNumber(_in_ ULONG *msg_number);

/* Get the PPV related messages     */
static STATUS
    GetPpvCAMsgNumber(_in_ USHORT context_index, _out_ ULONG *msg_number);

/* Get CA message for blocked channels  */
static STATUS
    GetBlockedChannelMsgNumber(USHORT context_index, ULONG *blocked_msg);

static STATUS
    GetVGProblemMsgNumber(_in_ ULONG* ca_problem,_in_ USHORT type, _out_ ULONG *msg_number,_in_ ULONG problem_type);

/* Get the ca msg text */
static STATUS
    GetAppCAMsgText(_in_ ULONG msg_number, _out_ UBYTE *msg_buffer, _in_out_ USHORT buffer_len);

static STATUS
    GetAppCAMsg(_in_ USHORT context_index, _out_ ULONG *msg_number);

static void GetHighestMsgPriority(_in_ ULONG *problem, _in_ USHORT type,
    _out_ ULONG *msg_number, _out_ ULONG *highest_msg_priority);

static BOOLEAN IsProblemMessageExist( _in_ ULONG* problem,
                _in_ ULONG payload_message, _in_ USHORT problem_len);

#ifdef FEATURE_DRM_SUPPORT

static STATUS HandleCADRMSACStatus( _in_ PL_VGDRM_SAC_STATUS *payload );

static STATUS HandleCAStatus_CADRM_DSAM_INIT_STATUS( _in_ PL_VGDRM_DSAM_INIT_STATUS *payload );

static void ControlDRMAOperation(void);
static void RegisterForDRMActiveServiceUpdate(void);
static void DRMActiveSerivcesUpdateHandler(ULONG notificationType,
                                           DRM_SERVICE_STATUS service_status);
static void HandleDRMServiceUpdateEvent (DRM_EVENT_STATUS_PAYLOAD *drm_status_pl);

#if ((defined FEATURE_HOUSEHOLD_FILTER_ENABLED) || (defined FEATURE_SECURE_HOME_NETWORK_SUPPORT))
static STATUS HandleDRMAUpdateStatus( _in_ PL_VGDRM_DRMA_STATUS *payload);
#endif /*(defined FEATURE_HOUSEHOLD_FILTER_ENABLED) || (defined FEATURE_SECURE_HOME_NETWORK_SUPPORT)*/

static STATUS GetSACMsgNumber( _out_ ULONG *msg_number );
#endif /*FEATURE_DRM_SUPPORT*/

#ifdef FEATURE_HOUSEHOLD_FILTER_ENABLED
static BOOLEAN UpdateStorageDomainID(void);
#endif /*FEATURE_HOUSEHOLD_FILTER_ENABLED*/

#ifdef FEATURE_EPGE_UPNP_DEVICE_SETTINGS
static STATUS UpdateUpnpDrmDomainId(void);
static void UpdateUpnpDRMDeviceId(void);
static STATUS UpdateCachedDomainID(UBYTE *domain_id, USHORT domain_id_len);
#endif /*FEATURE_EPGE_UPNP_DEVICE_SETTINGS*/

static STATUS getViewingEventInfo(_in_ CADRM_EVENT_REF *generic_event_ref,
                                  CONTEXT_ID context_id, _out_ LOCATOR* evt_loc,
                                  _out_ STREAM_TYPE *stream_type);

static STATUS HandleCAViewingStatus( _in_ PL_CADRM_VIEWING_STATUS *payload,
                        _in_ LOCATOR *evt_loc, _in_ STREAM_TYPE stream_type,
                                    CONTEXT_ID context_id, _in_ BOOLEAN notify);

static STATUS Handle_CADRM_EVENT_VIEWING_STATUS( _in_ PL_CADRM_VIEWING_STATUS *payload,
                                                          _in_ BOOLEAN notify );

static STATUS HandleCADRMEventViewingStatus( _in_ PL_CADRM_VIEWING_STATUS *payload,
                                                            _in_ BOOLEAN notify );

static STATUS ProcessCAPreferredComponent( _in_ PL_CADRM_VIEWING_STATUS *payload,
    _in_ USHORT context_index,_in_out_ LOCATOR *curr_locator,
    _in_ STREAM_TYPE stream_type,_out_ CA_EVENT_PREFERRED_COMP_INFO *prefferd_data);

static STATUS HandleCAParentalProblem(_in_ USHORT context_index,
    _in_ CA_EVENT_PREFERRED_COMP_INFO *prefferd_data, _in_ LOCATOR *curr_locator);

static STATUS HandleAVBlocking( _in_ USHORT context_index) ;

#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
static STATUS HandleReviewBuffer (_in_ CA_EVENT_PREFERRED_COMP_INFO *prefferd_data);
#endif

static void HandleDRMViewingStatus( _in_ PL_CADRM_VIEWING_STATUS *payload,
                                    _in_ LOCATOR *evt_loc, CONTEXT_ID context_id);

static STATUS HandleCAViewingStatusEx( _in_ PL_CADRM_VIEWING_STATUS *payload);

static void NotifyVGStatusChange( _in_ ULONG event, _in_ CONTEXT_ID context_id);

static void NotifyCAStatusToVC(_in_ ULONG event, _in_ CONTEXT_ID context_id);

static void
    NotifyVGStatus(_in_ CONTEXT_ID context_id, _in_ USHORT notification_type,
                            _in_ LOCATOR* locator, _in_ USHORT purchase_status,
                                        _in_ BOOLEAN notify, _in_ ULONG event );

static void NotifyContextStatusChange(_in_ CONTEXT_ID context_id,
                                                            _in_ ULONG event );

static void NotifyCAStatusToTMS(_in_ ULONG event, _in_ CONTEXT_ID context_id);

static BOOLEAN CheckEventPurchased(_in_ LOCATOR *locator);

static void OPPVLowBalanceFSEHideAVHandler(_in_ TAG private_data);

#ifdef FEATURE_CIVOLUTION_WATERMARKING_SUPPORT
static void SetSmartCardIdForWatermarking(_in_ UBYTE card_authorised, _in_ ULONG card_id);
#endif /* FEATURE_CIVOLUTION_WATERMARKING_SUPPORT */
#ifdef FEATURE_CHANNEL_SUBSCRIPTION
static void HandleSlotTypeVersionChangeEvent(_in_ CA_EVENT_SLOT_TYPE_VERSION_INFO *payload);
#endif

#ifdef ENABLED_WATER_MARKING_SUPPORT
/* EV_WM_EVENT_ERROR_STATUS handler function which notifies watermark event to EPG */
static STATUS HandleWatermarkErrorStatus (_in_ WM_PL_CIVOL_ERROR *payload);

static void UpdateLastWatermarkEvent(_in_ ULONG wm_api, _in_ ULONG wm_error);
#endif /* ENABLED_WATER_MARKING_SUPPORT */

#ifdef ENABLE_FP_MONITORING
/* EV_CA_OVERT_FINGER_PRINT_DISPLAY_STATUS handler function */
static STATUS HandleCAStatus_CA_OVERT_FINGER_PRINT_DISPLAY_STATUS(_in_ PL_CA_FP_MSG *fp_msg);
#endif /* ENABLE_FP_MONITORING */

#ifdef FEATURE_OPEN_APP_SUPPORT
static void UpdateTimeZoneInfo(_in_ COUNTRY_CODE        *country_code);
#endif /* FEATURE_OPEN_APP_SUPPORT  */

/* Infrastructure callback function declaration for native layer */
static CAStatusHandler
    NotifyCAStatusHandler = NULL;

/* Infrastructure callback function declaration for native layer */
static CASystemHandler
    NotifyCASystemHandler = NULL;

#ifdef FEATURE_ENABLE_QR_CODE_SUPPORT
static QRCodeResponseHandler NotifyQRCodeResponseHandler = NULL;
static PurchaseCredentialUpdateHandler NotifyPurchaseCredentialUpdateHandler = NULL;
#endif /* FEATURE_ENABLE_QR_CODE_SUPPORT */

#ifdef FEATURE_ENABLE_HEP_SUPPORT
static PurchaseHEPAuthorizationUpdateHandler NotifyHepAuthorizationUpdateHandler = NULL;
#endif /* FEATURE_ENABLE_HEP_SUPPORT */

/* Infrastructure Proximity callback function declaration for native layer */
static ProximityEnforcementHandler NotifyProximityEnforcementHandler = NULL;

static WatermarkHandler f_NotifyWatermarkHandler = NULL;

/* To notify CA status through TMS to applications */
static TMSCAStatusHandler TMSCAhandler = NULL;
static TMSCASystemHandler NotifyTMSCASystemHandler = NULL;

/* To notify CA status to voice controller */
static VCCAStatusHandler pVCAStatusHandler = NULL;

/* To notify CA settings changes through TMS to applications */
static CASettingsChangeTMSCallback f_TMSCASettingsChangeHandler = NULL;

/* To notify RTN update changes through TMS to applications */
static RTNUpdateHandler f_notifyRTNUpdateHandler = NULL;

/* Get the current Locator */
static STATUS
    GetCurrentLocator(USHORT context_index, LOCATOR* current_locator);

static STATUS
    CheckforBouquetID(void);

/* Gets the mapped  country code from the client defined mapper list */
static STATUS GetMappedCountryCode(_in_out_ COUNTRY_CODE *country_code);

/* Set the currency table with CASM */
static STATUS
    SetClientCurrencyTable(USHORT currency_id);

static STATUS
    HandleCASystem_CA_PERSONAL_BIT_MODIFIED(void* payload);

/*Get unknwon CA system ID's*/
static STATUS
    GetUnknownCASystemId(_in_ USHORT context_index, _out_ USHORT* ca_system_id, _out_ USHORT* num_of_unknown_ca_sys_id);

static STATUS
    getComponentTypeFromCAStreamType(_in_ ULONG stream_types, _out_ APP_COMPONENT_TYPE * comp_type);

static STATUS
    getStreamTypeMaskFromComponentType(_in_ APP_COMPONENT_TYPE comp_type,_out_ ULONG *stream_type);

static STATUS
    getDefaultEnginePreferredComponents(_in_ SERVICE_TYPE svc_type, _out_ APP_CA_SERVICE_PREFERRED_COMPONENTS *svc_preferred_comp);

static STATUS
    getServicePreferredCAComponents(_in_ LOCATOR *loc, _out_ APP_CA_SERVICE_PREFERRED_COMPONENTS *svc_preferred_components);

/* To Update the value of is_valid_event_viewing_status on clear cadrm_viewing_status
   structure in f_current_videguard_ca_data.*/
static void
    ClearEventViewingStatus(_in_ USHORT context_index);

/* To Update the value of is_valid_event_viewing_status on set cadrm_viewing_status
   structure in f_current_videguard_ca_data.*/
static void
    SetEventViewingStatus(_in_ CONTEXT_CA_DATA *context_data, _in_ PL_CADRM_VIEWING_STATUS *payload);

static void SetEventXProgId(_out_ CONTEXT_CA_DATA *context_data,
                                            _in_out_ LOCATOR *curr_locator);

static STATUS
        HandleCAStatusEvents(_in_ ULONG event, _in_ void* payload, BOOLEAN notify);

static void
    UpdateLastCAEvent(_in_ ULONG event, _in_ USHORT notification_type, _in_ LOCATOR event_locator,
                            _in_ USHORT purchase_status);

/* To clear CA problems held by Engine on Card Removal. */
static void ClearCADataOnCardRemoval(void);

static SubscriptionExpirationHandler NotifySubscriptionExpirationHandler = NULL;

static SubscriptionExpirationHandler NotifySubscriptionExpirationTMSHandler = NULL;

static void ParseSubscriptionExpirationPayload(_in_ UBYTE *payload,
                                               _out_ NVRAM_SUBSCRIPTION_EXPIRATION_INFO *payload_data);

static STATUS getCurrentThresholdType(
        _in_ SUBSCRIPTION_EXP_NOTIFICATION_TYPE type,
        _in_ NVRAM_SUBSCRIPTION_EXPIRATION_INFO expiration_info,
        _out_ LOWBALNCE_THRESHOLD_TYPE *threshold_type);

static STATUS TimerProc(_in_ TIMEUTIL_TIMER *threshold_timer);

static STATUS getNumberOfDaysRemainedForExpiration(
        _in_ SUBSCRIPTION_EXP_NOTIFICATION_TYPE type, _out_ USHORT *remaining_days);

static void NotifyThresholdState(void);

static STATUS Handle_OPPV_LOW_BALANCE_ENABLER(_in_ PL_CA_VIEWING_ENABLER_DESCRIPTOR *payload);

static ULONG GetSENotificationTimeoutValue_Algo1(_in_ LOWBALNCE_THRESHOLD_TYPE type,
                                          _in_ NVRAM_SUBSCRIPTION_EXPIRATION_INFO expiration_info);

static ULONG GetSENotificationTimeoutValue_Algo2(_in_ LOWBALNCE_THRESHOLD_TYPE type,
                                          _in_ NVRAM_SUBSCRIPTION_EXPIRATION_INFO expiration_info);

static void HandleThresholdNotification(void);

static void SetSENotificationTimer(_in_ ULONG timeout);

static void RestartSENotificationTimer(ULONG time_out);

static STATUS UpdateLowBalanceInfo();

static STATUS
GetPurchaseOptionFromLocator(_in_ LOCATOR *locator, _in_ UBYTE filter_type, _out_ PURCHASE_OPTION * purchase_option);

static STATUS HandleCAStatus_CA_EVENT_CHANGE_IN_CARD_DATA(
            _in_ PL_CA_CHANGE_IN_CARD_DATA *payload);


#if (defined _DEBUG  || defined WIN32)
static void PrintReportBackPayload(UBYTE *payload, USHORT length);
#endif

/*Method to enable or disable the bouquet id with CORE.*/
static STATUS ActionOnBouquetID(_in_ ADDITIONAL_BOUQUET_INFO *bouquets,
    _in_ USHORT num_of_bouquet);

static STATUS ParsePrepaidServiceExpirationPayload(_in_ UBYTE *payload,
                _out_ NVRAM_PREPAID_SERVICE_EXPIRATION *payload_data);

static BOOLEAN IsPrepaidNotificationRequired(_in_ USHORT prepaid_index);

static void HandlePrepaidServiceExpiration(_in_ ULONG event);

static STATUS GetCurrentPrepaidServiceExpirationSlotIndex(_out_ USHORT *prepaid_index);

static void InitPrepaidServiceExpirationCache(void);

static void GetPrepaidServiceExpirationCache(void);


static void NotifyCAViewingStatusToAVT(_in_ LOCATOR *locator,
    _in_ STREAM_TYPE stream_type, _in_ CONTEXT_ID context_id, _in_ BOOLEAN notify);


static BOOLEAN IsCardMessagesNeedToBeIgnored(void);

static void UpdateContextID(void);

static STATUS GetIndexFromContextID(_in_ CONTEXT_ID context_id, _out_ USHORT* context_index);

static STATUS GetIndexFromXconn(_in_ XCONNECTION xconn, _out_ USHORT* context_index);

static STATUS ConvertCAEventToAppEvent(_in_ ULONG ca_event, _out_ ULONG *app_event);

static void GetEventBasedOnBlockedStatus(_in_ PL_BLOCKED_STATUS *payload, _out_ ULONG *event);

#ifdef FEATURE_ENABLE_QR_CODE_SUPPORT
static STATUS HandleQRCodeResponseEvent(_in_ void *payload);
static void ParseQRCodeCallbackPayload(_in_ UBYTE* payload, _out_ UBYTE *update_status, _out_ USHORT *ppv_type);
static STATUS MapPpvModeToPpvType(_in_ USHORT mode, _out_ PPV_TYPE *ppv_type);
static STATUS AllocateAndInitializeBMImage(_in_ BITMAP_IMAGE **bm_image);
static void FreeBMImage(_in_ BITMAP_IMAGE *bm_image);
#endif /* FEATURE_ENABLE_QR_CODE_SUPPORT */

/* This method will generate random number, which will be used as request id */
static void GenerateRequestId(_out_ USHORT *req_id);

static void FindFreeSlotInRequestTable(_out_ USHORT *slot_index);

static BOOLEAN CheckForEntryInRequestTable(_in_ LOCATOR *loc, _out_ USHORT *slot_index);

static BOOLEAN IsRequestIdPresentInRequestTable(_in_ USHORT event_id, _out_ USHORT *slot_index);

static void GetLocatorFromRequestTable(_out_ LOCATOR *locator, _in_ USHORT slot_index);

static void RemoveEntryFromRequestTable(_in_ USHORT slot_index);

static BOOLEAN IsRequestTableBased(_in_ DVB_EVENT_REF *event_ref);

static void GetLocatorFromEventRef (_in_ DVB_EVENT_REF *event_ref,
    _out_ LOCATOR *locator, _out_ BOOLEAN *notify_ca_status);

#ifdef EPGENGINE_CONFIG_PDL_IPPV_PURCHASE_WHEN_PLAYABLE
static STATUS HandleIPPVSilentPurchase (_in_ LOCATOR *locator,
_in_ PURCHASE_STATUS purchase_status, _out_ BOOLEAN *notify_ca_status);
#endif /* EPGENGINE_CONFIG_PDL_IPPV_PURCHASE_WHEN_PLAYABLE */

static STATUS HandleCASystemTPViewingEnablerStatus(_in_ BOOLEAN *payload);

#ifdef FEATURE_ACCOUNT_BALANCE
#if EPGE_NV_ENABLE_ACCOUNT_BALANCE_EX
static void ParseAccountBalancePayloadEx(_in_ UBYTE *payload,
    _out_ STORAGE_ACCOUNT_BALANCE_INFO_EX *payload_data);
#endif
static STATUS getPackageName(_in_ UBYTE *data,
                             _in_ ULONG data_size,
                             _in_ ULONG package_id,
                             _in_out_ UBYTE *package_name);

static void ParseAccountBalancePayload(_in_ UBYTE *payload,
    _out_ NVRAM_ACCOUNT_BALANCE_INFO *payload_data);
#endif /* FEATURE_ACCOUNT_BALANCE */
static VGStatusHandler NotifyVGStatusHandler = NULL;

#ifdef FEATURE_TIME_BASED_BLOCK
static STATUS HandleTimeBasedBlockNotification(_in_ PL_TIME_BASED_BLOCKED_STATUS *payload);
#endif

static void UpdateCARegionBlockData(void);

/* Will resets the CSB, update the NVRAM with next reset date & triggers the timer for next reset date.
 This is called during bootup or when the reset timer expires */
static STATUS ResetCSBAndUpdateNvram(void);

/* Callback function, this will be called when CSB reset timer expires */
static STATUS CSBResetTimerCallback(_out_ TIMEUTIL_TIMER *tm);

/* Sets the timer for next CSB reset */
static STATUS StartCSBResetTimer(_in_ ULONG time_duration);

/* Gets the time and reset date for next CSB reset */
static STATUS GetCSBNextResetDate(_out_ USHORT *next_csb_reset_date);

#ifdef FEATURE_ENABLE_HEP_SUPPORT
/* Propogate the authorizatin response notification to java layer via native */
static STATUS HandleAuthorizationResponseEvent(_in_ void *payload);
#endif /* FEATURE_ENABLE_HEP_SUPPORT */


static void SetVideguardDataToLPS(void);

#ifdef FEATURE_DYNAMIC_CHANNEL_LISTING_USING_BOUQUET
static USHORT ComputeBouquetIDbasedOnOffsetAndBaseValue( _in_ USHORT card_bouquet_id ) ;
static BOOLEAN IsApplicationBouquetNeedToProcess(void);
static STATUS HandleSCBouquetUpdate(_in_ USHORT bouquet_id);
static void GetCountryFromBouquetIdAndStoreInNvram(_in_ USHORT bouquet_id);

#endif


#if (defined FEATURE_IP_CMDC_CLIENT && defined SELECT_CMDC_HOST_USING_CA_SERVICE)
/* Sets the timer for CA Service check */
static STATUS StartCASeviceCheckTimer(_in_ ULONG time_duration);
static void ClearCASeviceCheckTimer(void);

/* Callback Function for the CA Service check Timer */
static STATUS CAServiceCheckCallback(_out_ TIMEUTIL_TIMER *tm);
#endif /* FEATURE_IP_CMDC_CLIENT && SELECT_CMDC_HOST_USING_CA_SERVICE */


static STATUS HandleMWParentalRating(_in_ PL_MW_PARENTAL_RATING_INFO *payload);

static GCA_STATUS VerifyUserPassword(_in_ UBYTE user_id,
                                     _in_ UBYTE *password_data,
                                     _in_ UBYTE password_length);

static void StoreBouquetId(_in_ USHORT bouquet_id);

/* Timer used for cumulative spending balance reset */
static TIMEUTIL_TIMER f_csb_reset_timer_info = {0};
#if (defined FEATURE_IP_CMDC_CLIENT && defined SELECT_CMDC_HOST_USING_CA_SERVICE)
static TIMEUTIL_TIMER f_periodic_CA_service_check = {0};
#endif
static void HandleDRMParentalProblem(_in_ USHORT context_index,
                            _in_ LOCATOR *curr_locator);

#if (defined FEATURE_MEDIA_GATEWAY_CLIENT || defined FEATURE_PVR_WITH_DRM)
static void ProcessCAProblemInDRMLicenceStatus(_in_out_ CONTEXT_CA_DATA *context_data);
static STATUS MapCAProblemToDRMExtendedProblem(_in_ ULONG ca_viewing_problem,_out_ ULONG *drm_viewing_problem);
#endif

static void HandleAccountDeactivationOnLowBalanceOPPVExpiry(_in_ PL_CADRM_VIEWING_STATUS *payload);

#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
static STATUS HandleGatewayToClientCardStatus(_in_ PL_CA_CARD_STATUS* payload, _in_ BOOLEAN notify);
#endif

#ifdef FEATURE_MEDIA_GATEWAY
static void UpdateHorizontalStreamingSessionVal(void);
extern void HNSMS_SetMaxHorizontalStreamingSession(ULONG max_horizontal_streaming_session);
#endif

#ifdef FEATURE_IP_CMDC_CLIENT
static void SetSTBProperties(void);

static void SetSmartCardIDWithCMDC(_in_ ULONG card_id);

static STATUS SetDeviceInfoWithCMDC(_in_ UBYTE *device_data,_in_ CMDC_API_DeviceProperty_t device_property);
#endif

/* Util APIs used in NP monitoring which available only under FEATURE_IVG */
#ifdef FEATURE_IVG
static void MonitorNPChange(void);
static void NPNativeClientCallback(_in_ int client_id, _in_ NP_ITEM_ACTION *nt);
static void FillAppId(_out_ UBYTE *app_id);
#endif /* FEATURE_IVG */

static BOOLEAN IsCustomerInfoChanged(_out_ UBYTE *customer_id, _out_ UBYTE *rtn_string);

static void HandleProcessingAfterSERegistration(void);

static STATUS ReadCARegionBlock(_in_ UBYTE region_block_index, _out_ UBYTE* region_data_block);

/****************** VIDEOGUARD Functions Exposed ********************/

/* Callback handler from the CA infrastructure level for native layer */
void
    ENGAPIVideoguardRegisterCAStatusHandler(_in_ CAStatusHandler handler)
    {
        EPGE_ENTRY_DBG(("ENGAPIVideoguardRegisterCAStatusHandler"));
        EPGE_DBG(("ENGAPIVideoguardRegisterCAStatusHandler: Input - handler address = 0x%x", handler));
        NotifyCAStatusHandler = handler;
        EPGE_EXIT_DBG(("ENGAPIVideoguardRegisterCAStatusHandler"));
    }

#ifdef FEATURE_ENABLE_QR_CODE_SUPPORT
void ENGAPIVideoGuardRegisterQRCodeResponseHandler(_in_ QRCodeResponseHandler handler)
{
    EPGE_ENTRY_DBG(("ENGAPIVideoGuardRegisterQRCodeResponseCallback"));
    EPGE_DBG(("ENGAPIVideoGuardRegisterQRCodeResponseCallback: Input - handler address = 0x%x", handler));
    NotifyQRCodeResponseHandler = handler;
    EPGE_EXIT_DBG(("ENGAPIVideoGuardRegisterQRCodeResponseCallback"));
}

void ENGAPIVideoguardRegrPurchaseCredentialsUpdateCb(_in_ PurchaseCredentialUpdateHandler handler)
{
    EPGE_ENTRY_DBG(("ENGAPIVideoguardRegrPurchaseCredentialsUpdateCb"));
    EPGE_DBG(("ENGAPIVideoguardRegrPurchaseCredentialsUpdateCb: Input: Handler Address = 0x%x", handler));
    NotifyPurchaseCredentialUpdateHandler = handler;
    EPGE_EXIT_DBG(("ENGAPIVideoguardRegrPurchaseCredentialsUpdateCb"));
}
#endif /* FEATURE_ENABLE_QR_CODE_SUPPORT */

/* Verifies given password matches to saved password or not */
STATUS
    ENGAPIVideoguardVerifyPassword(_in_ UBYTE user_id, _in_ UBYTE *password_data,
        _in_ UBYTE password_length)
    {
        GCA_STATUS          gca_status          = GCA_ACTION_FAILED ;
        STATUS              status              = ERROR             ;

        EPGE_ENTRY_DBG(("ENGAPIVideoguardVerifyPassword"));
        EPGE_DBG(("INPUT: User ID = %d, Password Data = 0X%X, Password Length = %d", \
                    user_id, password_data, password_length));

        EPGE_DBG(("Calling VerifyUserPassword with params: user id = %d, Password = %d, Length = %d", \
                    user_id, password_data, password_length));
        gca_status = VerifyUserPassword(user_id, password_data, password_length);
        EPGE_DBG(("ENGAPIVideoguardVerifyPassword: Return Status = %u", gca_status));

        switch(gca_status)
        {
            case GCA_OK:
                EPGE_DBG(("Case: OK"));
                status = OK;
                break;
            case GCA_INVALID_PASSWORD:
                EPGE_DBG(("Case: GCA_INVALID_PASSWORD"));
                status = ILLEGAL_PARAMETER;
                break;
            default:
          EPGE_ERROR_DBG((" ENGAPIVideoguardVerifyPassword iNVALID GCA STATUS"));
                status = ERROR;
        }
        EPGE_DBG(("ENGAPIVideoguardVerifyPassword: return status = %d", status));
        EPGE_EXIT_DBG((" ENGAPIVideoguardVerifyPassword"));

        return status;
    }


/* Copy the current ca data to ca status */
STATUS ENGAPIVideoguardGetCAStatus (_in_ CONTEXT_ID context_id, _in_ VIDEOGUARD_CA_STATUS * ca_status)
{
    STATUS status = ERROR;
    USHORT context_index = 0;
#ifdef EPGENGINE_CONFIG_STATISTIC_ENGINE
    SE_SUSPEND_LOG se_payload = {0};
#endif

    EPGE_ENTRY_DBG(("ENGAPIVideoguardGetCAStatus"));
    EPGE_DBG(("ENGAPIVideoguardGetCAStatus: Input ca_status address = 0x%x context_id:%d", ca_status,context_id));

    status = GetIndexFromContextID(context_id, &context_index);

    if((ca_status != NULL) && (OK == status))
    {
        /* card status */
        ca_status->card_status      = (ULONG)(f_current_videguard_ca_data.card_status.card_status);

        /* encryption type */
        EPGE_DBG(("ENGAPIVideoguardGetCAStatus: encryption_type = %u",f_current_videguard_ca_data.context_ca_data[context_index].cadrm_viewing_status.encryption_type));
        ca_status->encryption_type = f_current_videguard_ca_data.context_ca_data[context_index].cadrm_viewing_status.encryption_type;

        ca_status->ca_component_viewing_status = f_current_videguard_ca_data.context_ca_data[context_index].ca_component_viewing_status;

        if(ca_status->encryption_type == CADRM_ENCRYPTION_TYPE_DRM)
        {
            /* DRM viewing problem */
            ca_status->viewing_problem = f_current_videguard_ca_data.context_ca_data[context_index].cadrm_viewing_status.viewing_problem_drm[VIEWING_PROBLEM_WORD_0];
            ca_status->ca_viewing_problem_stream_type = APP_CT_ALL ;
        }
        else if(ca_status->encryption_type == CADRM_ENCRYPTION_TYPE_CA)
        {
            /* CA viewing problem */
            ca_status->viewing_problem = f_current_videguard_ca_data.context_ca_data[context_index].cadrm_viewing_status.viewing_problem_ca[VIEWING_PROBLEM_WORD_0];
            ca_status->ca_viewing_problem_stream_type = f_current_videguard_ca_data.context_ca_data[context_index].cadrm_viewing_status.stream_types;
        }

        EPGE_DBG(("ENGAPIVideoguardGetCAStatus: Viewing Problem - primary_component [%d], and Secondary Component [%d]",
            ca_status->ca_component_viewing_status.ca_current_primary_component, ca_status->ca_component_viewing_status.ca_current_secondary_component));

        /* event locator */
        GetCurrentLocator(context_index, &(ca_status->locator));

        /* purchasable flag - This is for current event purchase status.
        Future event purchase will be given through callback function -
        NotifyVGStatusChange#EV_CA_EVENT_PURCHASE_STATUS */
        ca_status->is_purchasable = f_current_videguard_ca_data.context_ca_data[context_index].current_purchase_status.purchasable;

        /* clear mode flag */
        if(f_current_videguard_ca_data.osd_msg.msg_number != CA_MSG_CLEAR_MODE_NOT_ALLOWED)
        {
            EPGE_DBG(("Clear Mode Allowed = TRUE"));
            ca_status->clear_mode_allowed = TRUE;
        }
        else
        {
            EPGE_DBG(("Clear Mode Allowed = FALSE"));
            ca_status->clear_mode_allowed = FALSE;
        }

        EPGE_DBG(("ENGAPIVideoguardGetCAStatus: ca_status->clear_mode_allowed [%d]", ca_status->clear_mode_allowed));

        /* get the application ca msg number */
        GetAppCAMsg(context_index, &(ca_status->msg_number));
#ifdef EPGENGINE_CONFIG_STATISTIC_ENGINE
        if(ca_status->msg_number == APP_CA_MSG_CLEAR)
        {
            se_payload.suspend_logging = SE_FALSE;
        }
        else
        {
            se_payload.suspend_logging = SE_TRUE;
        }
        se_payload.reason = SE_SUSPEND_LOGGING_REASON_CA_STATUS;
        SEFEEDERAPI_LogSuspendLogging(&se_payload);
#endif

        /* Get the application CA message text from the msg number */
        GetAppCAMsgText(ca_status->msg_number, ca_status->msg_text, APP_CA_EXTENDED_MSG_TEXT_MAX_SIZE);

        /* Get the unknow CA system ID's */
        GetUnknownCASystemId(context_index, ca_status->unknown_ca_system_id,&(ca_status->number_of_unknown_ca_system_id));

        /* Get the entitlement status and type */
        ca_status->entitlement_status   = f_current_videguard_ca_data.context_ca_data[context_index].cadrm_viewing_status.entitlement_status;
        ca_status->entitlement_type     = f_current_videguard_ca_data.context_ca_data[context_index].cadrm_viewing_status.entitlement_type;

        status = OK;
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIVideoguardGetCAStatus: Input parameter ca_status is NULL."));
    }
    #ifdef FEATURE_MTBF_SUPPORT
        if((ca_status->msg_number == 0) ||
        ((ca_status->msg_number == 6) && (ca_status->entitlement_type == CA_ENTITLEMENT_FREE_PREVIEW) && (ca_status->entitlement_status ==  CA_EVENT_STATUS_AUTHORISED_MASK)))
        {
            APISetFrontPanelIndicator(INDICATOR_COMMAND,TRUE);
            g_command_led_indicator_status = TRUE;
        }
        else
        {
            APISetFrontPanelIndicator(INDICATOR_COMMAND,FALSE);
            g_command_led_indicator_status = FALSE;
        }
    #endif
    EPGE_DBG(("ENGAPIVideoguardGetCAStatus: Return Status = %u Message no = %d", status, ca_status->msg_number));
    EPGE_EXIT_DBG(("ENGAPIVideoguardGetCAStatus"));
    return status;
}


STATUS
    ENGAPIVideoGuardGetCurrentEventPurchaseStatus( _in_ CONTEXT_ID context_id, _out_ UBYTE *purchase_status )
{
    STATUS status = ERROR ;
    USHORT context_index = 0;

    EPGE_DBG(("ENGAPIVideoGuardGetCurrentEventPurchaseStatus"));
    if(purchase_status != NULL)
    {
        if( OK == GetIndexFromContextID(context_id, &context_index))
        {
            *purchase_status =
                f_current_videguard_ca_data.context_ca_data[context_index].current_purchase_status.purchasable ;
            status = OK ;
            EPGE_DBG(("ENGAPIVideoGuardGetCurrentEventPurchaseStatus: *purchase_status = %u",*purchase_status));
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIVideoGuardGetCurrentEventPurchaseStatus: FAILED"));
        }
    }

    return status;
}


/* Copy the current high priorityCA message from CA status for given CA message category */
STATUS
    ENGAPIVideoguardGetCAMsgNumber(_in_ USHORT ca_message_type,
                _in_ CONTEXT_ID context_id, _out_ ULONG *ca_message,_in_ ULONG problem_type, _out_ USHORT *encryption_type )
{
    STATUS  status = ERROR;
    USHORT context_index = 0;

    EPGE_ENTRY_DBG(("ENGAPIVideoguardGetCAMsgNumber"));

    status = GetIndexFromContextID(context_id, &context_index);

    if ((ca_message != NULL) && (encryption_type != NULL) && (OK == status))
    {
        EPGE_DBG(("ENGAPIVideoguardGetCAMsgNumber: Input: Message Type = %d, Ouput: ca_message Address = 0x%x",
        ca_message_type, ca_message));

        *encryption_type = f_current_videguard_ca_data.context_ca_data[context_index].cadrm_viewing_status.encryption_type;

        switch (ca_message_type)
        {
            case APP_CA_MESSAGE_TYPE_CARD_CHAINING:
            {
                EPGE_DBG(("Case: APP_CA_MESSAGE_TYPE_CARD_CHAINING"));
                status = GetChainCardCAMsgNumber(ca_message);
            }
            break;

            case APP_CA_MESSAGE_TYPE_CARD_PROBLEM:
            {
                EPGE_DBG(("Case: APP_CA_MESSAGE_TYPE_CARD_PROBLEM"));
                status = GetCardProblemCAMsgNumber(ca_message);
            }
            break;

            case APP_CA_MESSAGE_TYPE_VIEWING_PROBLEM:
            {
                EPGE_DBG(("Case: APP_CA_MESSAGE_TYPE_VIEWING_PROBLEM encryption_type %d",
                    f_current_videguard_ca_data.context_ca_data[context_index].cadrm_viewing_status.encryption_type));
                if( CADRM_ENCRYPTION_TYPE_DRM ==
                    f_current_videguard_ca_data.context_ca_data[context_index].cadrm_viewing_status.encryption_type )
                {
                    status = GetVGProblemMsgNumber(f_current_videguard_ca_data.context_ca_data[context_index].cadrm_viewing_status.viewing_problem_drm,
                            CADRM_ENCRYPTION_TYPE_DRM, ca_message,problem_type);
                }
                else if( CADRM_ENCRYPTION_TYPE_CA ==
                    f_current_videguard_ca_data.context_ca_data[context_index].cadrm_viewing_status.encryption_type )
                {
                    status = GetVGProblemMsgNumber(f_current_videguard_ca_data.context_ca_data[context_index].cadrm_viewing_status.viewing_problem_ca,
                            CADRM_ENCRYPTION_TYPE_CA, ca_message,problem_type);
                }
            }
            break;

            case APP_CA_MESSAGE_TYPE_DISPLAY:
            {
                EPGE_DBG(("Case: APP_CA_MESSAGE_TYPE_DISPLAY"));
                status = GetCADisplayCAMsgNumber(ca_message);
            }
            break;

            case APP_CA_MESSAGE_TYPE_PPV:
            {
                EPGE_DBG(("Case: APP_CA_MESSAGE_TYPE_PPV"));
                status = GetPpvCAMsgNumber(context_index, ca_message);
            }
            break;

            case APP_CA_MESSAGE_TYPE_CHANNEL_BLOCKED:
            {
                EPGE_DBG(("Case: APP_CA_MESSAGE_TYPE_CHANNEL_BLOCKED"));
                status = GetBlockedChannelMsgNumber(context_index, ca_message);
            }
            break;
#ifdef FEATURE_TIME_BASED_BLOCK
            case APP_CA_MESSAGE_TYPE_TIME_BASED_BLOCKED:
            {
                EPGE_DBG(("Case: APP_CA_MESSAGE_TYPE_TIME_BASED_BLOCKED"));
                *ca_message = GET_TIMEBASEDBLOCK_MSG(ENGAPITimeBasedBlockGetCurrentState());
                status = OK;
            }
            break;
#endif
            default:
            EPGE_DBG(("Case default: Unhandled CA Message"));
            break;
        }
    }

    return status;
}

/* Overrides the parental rating */
BOOLEAN ENGAPIVideoguardOverrideParentalRating(void)
    {
        BOOLEAN                     overriden           = FALSE                         ;
        BOOLEAN is_blocked = FALSE;
        STATUS                      status              = ERROR                         ;
        UBYTE                       restriction         = CA_USER_RESTRICTIONS_ENABLED ;
        UBYTE                       counter         = 0;
        CONTEXT_ID context_id = CONTEXT_ID_INVALID;
        UBYTE list_index = 0;
        PL_PARENTAL_EVENT payload = {PARENTAL_EVENT_NONE,{0}} ;
        CONTEXT_CA_DATA *context_data = NULL;

        EPGE_ENTRY_DBG(("ENGAPIVideoguardOverrideParentalRating"));

        if (OK == ENGAPIContextGetPrimaryContextID(&context_id))
        {
            payload.event = PARENTAL_EVENT_VALID_PIN_ENTRY;
            payload.private_data = (TAG)(ULONG)context_id;
        }
        status = VIDEOGUARD_HandleParentalRatingEvent (&payload);
        EPGE_DBG(("VIDEOGUARD_HandleParentalRatingEvent: Return status  = %d", status));

        if (status == OK)
        {
            overriden = TRUE;

            /*  Remove the spending limit/parental rating problem if the restrictions are diabled   */
            PARENTAL_GetUserRetriction(&restriction);
            EPGE_DBG(("PARENTAL_GetUserRetriction, Output: Restriction = %d", \
                        restriction));

            if (restriction==CA_USER_RESTRICTIONS_DISABLED)
            {
                for (list_index = 0; list_index < EPGE_MAX_NUMBER_OF_CONTEXTS; list_index++)
                {
                    context_data = &f_current_videguard_ca_data.context_ca_data[list_index];

                    if (context_data->cadrm_viewing_status.encryption_type == CADRM_ENCRYPTION_TYPE_CA)
                    {
                        counter = 0;
                        /* Parental rating problem is in 1st word of the viewing problem */
                        context_data->cadrm_viewing_status.viewing_problem_ca[VIEWING_PROBLEM_WORD_0] &=\
                            ~(CA_PROBLEM_PARENTAL_LIMIT_EXCEED_MASK     |
                              CA_PROBLEM_CUM_SPEND_LIMIT_EXCEED_MASK    |
                              CA_PROBLEM_IND_SPEND_LIMIT_EXCEED_MASK);

                        while(counter < MAX_NUM_COMPONENTS)
                        {
                            context_data->ca_component_viewing_status.comp_viewing_problem.ca[VIEWING_PROBLEM_WORD_0][counter] &=\
                            ~(CA_PROBLEM_PARENTAL_LIMIT_EXCEED_MASK     |
                              CA_PROBLEM_CUM_SPEND_LIMIT_EXCEED_MASK    |
                              CA_PROBLEM_IND_SPEND_LIMIT_EXCEED_MASK);

                            counter++;
                        }
                    }
                    else
                    {
                        context_data->cadrm_viewing_status.viewing_problem_drm[VIEWING_PROBLEM_WORD_0] &= \
                        ~(EPGE_CADRM_MSG_PARENTAL_RATING_EXCEED);
                        context_data->ca_component_viewing_status.comp_viewing_problem.drm[VIEWING_PROBLEM_WORD_0][f_last_notified_PR_problem_comp_type] &= \
                        ~(EPGE_CADRM_MSG_PARENTAL_RATING_EXCEED);
                    }
                }
            }

            if (CLIENT_IsParentalRatingNotHandledByCA() == TRUE)
            {
                is_blocked = VIDEOGUARD_GetBlockedStatus(context_id);

                if (is_blocked == TRUE)
                {
                    ENGAPIBlockedOverrideBlocking(BLOCKED_EVENT_OVERRIDE_BLOCKING);
                }
                EPGE_DBG(("ENGAPIVideoguardOverrideParentalRating: is_blocked[%d]", is_blocked));
            }
        }
        EPGE_EXIT_DBG(("ENGAPIVideoguardOverrideParentalRating"));
        return overriden;
    }


/* Map a CA Problem  to a CA message Number */
STATUS
    ENGAPIVideoguardGetCAMessageNumberFromProblem(_in_ ULONG* problem,
                        _out_ ULONG* message_number,_in_ ULONG problem_type)
    {
        STATUS              status               = ERROR;

        EPGE_ENTRY_DBG(("ENGAPIVideoguardGetCAMessageNumberFromProblem"));

        status = GetVGProblemMsgNumber(problem, CADRM_ENCRYPTION_TYPE_CA,
                                                message_number,problem_type);
        EPGE_DBG(("ENGAPIVideoguardGetCAMessageNumberFromProblem: "
            "GetVGProblemMsgNumber return Status = %u, "
            "Message no = %ld,problem_type = %d",
                status, *message_number,problem_type));

        EPGE_EXIT_DBG(("ENGAPIVideoguardGetCAMessageNumberFromProblem"));
        return status;
    }


/* Map a CA Problem Number  to a CA message Text */
STATUS
    ENGAPIVideoguardGetCAMessageTextFromCAMessageNumber(_in_ ULONG message_number,
        _out_ UBYTE* message)
    {
        STATUS              status          = OK;
        EPGE_ENTRY_DBG(("ENGAPIVideoguardGetCAMessageTextFromCAMessageNumber"));

        EPGE_DBG(("ENGAPIVideoguardGetCAMessageTextFromCAMessageNumber: Input - \
                    Message Number = %d", message_number));

        if(message_number != APP_CA_MSG_CLEAR)
        {
            status = GetAppCAMsgText(message_number, message, APP_CA_EXTENDED_MSG_TEXT_MAX_SIZE);
        }
        EPGE_EXIT_DBG(("ENGAPIVideoguardGetCAMessageTextFromCAMessageNumber: Return status=%u",status));
        return status;
    }

/* get a CA Mesage text character set type for the specified CA Message number  */
STATUS
    ENGAPIVideoguardGetTextCharacterSetFromCAMessageNumber(_in_ ULONG message_number,
        _out_ UBYTE* character_set)
    {
    STATUS              status          = OK;
    UBYTE   message_text[APP_CA_MSG_TEXT_MAX_SIZE]  =   {0};

    EPGE_ENTRY_DBG(("ENGAPIVideoguardGetTextCharacterSetFromCAMessageNumber"));
    EPGE_DBG(("ENGAPIVideoguardGetTextCharacterSetFromCAMessageNumber: Input Message Number = %d", message_number));
    if(message_number != APP_CA_MSG_CLEAR)
    {
        status = GetAppCAMsgText(message_number,(UBYTE*)message_text, APP_CA_MSG_TEXT_MAX_SIZE);
    }

    *character_set = determineUnicodePageEx((UBYTE*)message_text);

    EPGE_DBG(("ENGAPIVideoguardGetTextCharacterSetFromCAMessageNumber character_set = %x\n",*character_set));
    EPGE_EXIT_DBG(("ENGAPIVideoguardGetTextCharacterSetFromCAMessageNumber"));
    return status;
    }

/* Interface is called by the application at each stage in the data transfer for chaining */
void
    ENGAPIVideoguardStartCaCardChain(void)
    {
        EPGE_ENTRY_DBG(("ENGAPIVideoguardStartCaCardChain"));

        EPGE_DBG(("Calling APICaChainCard"));
        f_current_videguard_ca_data.card_chain_data.api_status = APICaChainCard();
        EPGE_DBG(("APICaChainCard returned. Status = %d",
            f_current_videguard_ca_data.card_chain_data.api_status));

        f_current_videguard_ca_data.card_chain_data.in_use_status = CARD_CHAIN_STATUS_USE_API_STATUS ;
        EPGE_EXIT_DBG(("ENGAPIVideoguardStartCaCardChain"));
    }

/* Interface is called by the application at end stage of card chaining.
 * It is mandatory to call this function at end of card chaining.
 */
void
    ENGAPIVideoguardFinishCaCardChain(void)
    {
        EPGE_ENTRY_DBG(("ENGAPIVideoguardFinishCaCardChain"));
        f_current_videguard_ca_data.card_chain_data.in_use_status = CARD_CHAIN_STATUS_USE_NONE ;
        EPGE_EXIT_DBG(("ENGAPIVideoguardFinishCaCardChain"));
    }

/*  Make CA Enquiry for a future event. */
STATUS
    ENGAPIVideoguardFutureEventEnquiry(_in_ LOCATOR* locator)
    {
        STATUS          status      = ERROR;
#ifndef EPGENGINE_CONFIG_PDL_IPPV_PURCHASE_WHEN_PLAYABLE
        DVB_EVENT_REF   event_ref   = {0};
        USHORT          slot_index  = 0;
#endif /* !EPGENGINE_CONFIG_PDL_IPPV_PURCHASE_WHEN_PLAYABLE */

        EPGE_ENTRY_DBG(("ENGAPIVideoguardFutureEventEnquiry"));
        EPGE_DBG(("ENGAPIVideoguardFutureEventEnquiry: Input: locator Address = 0x%x", locator));

        if (locator != NULL)
        {
#ifdef EPGENGINE_CONFIG_PDL_IPPV_PURCHASE_WHEN_PLAYABLE
        if (locator->loc_type == LOCATOR_TYPE_DVB_EVENT)
        {
            status = PURCHASE_QueryPurchaseOption(locator,
                NULL, PURCHASE_REQUEST_CALLER_EPG_FECM_QUERY);
        }
#else
            EPGE_DBG(("Calling APICaEventEnquiry. Input: Event Ref - Event id = %d, \
                        Service id = %d, TS id = %d, NW id = %d",
                  locator->loc.evt_ref.event_id, locator->loc.evt_ref.service_id,
                  locator->loc.evt_ref.transport_stream_id,
                  locator->loc.evt_ref.original_network_id));

            EPGE_DBG(("ENGAPIVideoguardFutureEventEnquiry. Input - Locator Type:[%d],",
                locator->loc_type));
            status = VIDEOGUARD_AddEntryInRequestTable(locator, NULL, &event_ref);
            EPGE_DBG(("ENGAPIVideoguardFutureEventEnquiry:"
                "VIDEOGUARD_CreateEntryInRequestTable Status = %u", status));
            if(OK == status)
            {
            EPGE_DBG(("ENGAPIVideoguardFutureEventEnquiry: original_network_id=%d",
                event_ref.original_network_id ));
            EPGE_DBG(("ENGAPIVideoguardFutureEventEnquiry: transport_stream_id=%d",
                event_ref.transport_stream_id));
            EPGE_DBG(("ENGAPIVideoguardFutureEventEnquiry: service_id=%d",
                event_ref.service_id));
            EPGE_DBG(("ENGAPIVideoguardFutureEventEnquiry: event_id=%d",
                event_ref.event_id));

            status = APICaEventEnquiry(&event_ref);
        EPGE_DBG(("ENGAPIVideoguardFutureEventEnquiry: APICaEventEnquiry Returns Status= %u", status));
                if(OK != status)
                {
                    if(TRUE == CheckForEntryInRequestTable(locator, &slot_index))
                    {
                        RemoveEntryFromRequestTable(slot_index);
                    }
                }
            }
#endif /* EPGENGINE_CONFIG_PDL_IPPV_PURCHASE_WHEN_PLAYABLE */
        }
        EPGE_EXIT_DBG(("ENGAPIVideoguardFutureEventEnquiry"));
        return status;
    }

STATUS VIDEOGUARD_FutureEventEnquiryWithCb(_in_ LOCATOR                 *locator,
                                           _in_ UBYTE                   *str_fecm,
                                           _in_ PURCHASE_STATUS_CB_INFO *cb_info)
{
    STATUS          status      = ERROR;
    DVB_EVENT_REF   event_ref   = {0};
    USHORT          request_id = 0;
    USHORT          slot_index = 0;

    EPGE_DBG(("VIDEOGUARD_FutureEventEnquiryWithCb: locator[%x] fecm[%x] cb[%x]",
            locator, str_fecm, cb_info));

    if ((NULL == locator) || (NULL == str_fecm)
        || (NULL == cb_info) || (NULL == cb_info->callback))
    {
        EPGE_DBG(("VIDEOGUARD_FutureEventEnquiryWithCb: Invalid input passed"));
        return status;
    }

    if ((locator->loc_type == LOCATOR_TYPE_IP_EVENT) ||
        (locator->loc_type == LOCATOR_TYPE_GROUP_CONTENT) ||
        (locator->loc_type == LOCATOR_TYPE_DVB_EVENT))
    {
        EPGE_DBG(("VIDEOGUARD_FutureEventEnquiryWithCb: Locator Type[%d]",
            locator->loc_type));

        status = VIDEOGUARD_AddEntryInRequestTable(locator, cb_info, &event_ref);
        EPGE_DBG(("VIDEOGUARD_FutureEventEnquiryWithCb:"
            "VIDEOGUARD_AddEntryInRequestTable: status[%u]", status));
    }
    else
    {
        event_ref = locator->loc.evt_ref;
        status = OK;
    }

    if (OK == status)
    {
        EPGE_DBG(("Calling APICaContentEnquiry for event_ref"));
        status = APICaContentEnquiry(NULL, &event_ref, str_fecm);
    }

    EPGE_DBG(("VIDEOGUARD_FutureEventEnquiryWithCb: status[%u]", status));
    return status;
}

/*  Make CA Enquiry for a future event. */
STATUS
    ENGAPIVideoguardFutureEventEnquiryFECM(_in_ LOCATOR* locator, _in_ UBYTE* strFECM)
    {
        STATUS          status      = ERROR;
#ifndef EPGENGINE_CONFIG_PDL_IPPV_PURCHASE_WHEN_PLAYABLE
        DVB_EVENT_REF   event_ref   = {0};
        USHORT          request_id = 0;
        USHORT          slot_index = 0;
#endif /* !EPGENGINE_CONFIG_PDL_IPPV_PURCHASE_WHEN_PLAYABLE */

        EPGE_DBG(("Purchase with FECM: Entering. Loc = %x, strFECM = %x, LocType=%d",locator, strFECM, locator->loc_type ));

        if (locator != NULL)
        {
#ifndef EPGENGINE_CONFIG_PDL_IPPV_PURCHASE_WHEN_PLAYABLE
            if ((locator->loc_type == LOCATOR_TYPE_IP_EVENT) ||
                (locator->loc_type == LOCATOR_TYPE_GROUP_CONTENT) ||
                (locator->loc_type == LOCATOR_TYPE_DVB_EVENT))
            {
                EPGE_DBG(("ENGAPIVideoguardFutureEventEnquiryFECM. Input - Locator Type:[%d],",
                    locator->loc_type));

                /* Remove the previous slot used for the locator if any */
                if ((TRUE == VIDEOGUARD_IsLocatorPresentInRequestTable(locator,
                                &request_id, &slot_index)) &&
                    (NULL == f_request_locator_table[slot_index].cb_info.callback))
                {
                    status = ENGAPIVideoguardCancelFutureEventEnquiryFECM(locator);
                    EPGE_DBG(("ENGAPIVideoguardFutureEventEnquiryFECM: "
                        "ENGAPIVideoguardCancelFutureEventEnquiryFECM: status[%d]"
                        " cancelling previous request", status));
                }
                status = VIDEOGUARD_AddEntryInRequestTable(locator, NULL, &event_ref);
                EPGE_DBG(("ENGAPIVideoguardFutureEventEnquiryFECM:"
                    "VIDEOGUARD_CreateEntryInRequestTable Status = %u", status));

                EPGE_DBG(("ENGAPIVideoguardFutureEventEnquiryFECM: original_network_id=%d",
                    event_ref.original_network_id ));
                EPGE_DBG(("ENGAPIVideoguardFutureEventEnquiryFECM: transport_stream_id=%d",
                    event_ref.transport_stream_id));
                EPGE_DBG(("ENGAPIVideoguardFutureEventEnquiryFECM: service_id=%d",
                    event_ref.service_id));
                EPGE_DBG(("ENGAPIVideoguardFutureEventEnquiryFECM: event_id=%d",
                    event_ref.event_id));
            }
            else
            {
                event_ref = locator->loc.evt_ref;
                status = OK;
            }

            EPGE_DBG(("Purchase with FECM: &event_ref =%x \n",&event_ref ));
            EPGE_DBG(("Purchase with FECM: &strFECM=%x \n",strFECM));
            if (OK == status)
            {
                EPGE_DBG(("Calling APICaContentEnquiry for event_ref"));
                status = APICaContentEnquiry(NULL, &event_ref, strFECM);
            }
#else
            status = PURCHASE_QueryPurchaseOption(locator,
                strFECM, PURCHASE_REQUEST_CALLER_EPG_FECM_QUERY);
#endif /* EPGENGINE_CONFIG_PDL_IPPV_PURCHASE_WHEN_PLAYABLE */
        }

            EPGE_DBG((" Status = %u", status));

        return status;
    }

#ifdef EPGENGINE_CONFIG_PDL_IPPV_PURCHASE_WHEN_PLAYABLE
/* Make CA Enquiry for a future event and purchase. */
STATUS
ENGAPIVideoguardInitiateSilentPurchaseProcess(_in_ LOCATOR* locator,
                                              _in_ UBYTE* strFECM)
{
    STATUS  status  = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIVideoguardInitiateSilentPurchaseProcess"));
    if (locator != NULL)
    {
        EPGE_DBG(("ENGAPIVideoguardInitiateSilentPurchaseProcess Loc[%x], strFECM[%x], LocType[%d]",
            locator, strFECM, locator->loc_type));

        status = PURCHASE_QueryPurchaseOption(locator,
            strFECM, PURCHASE_REQUEST_CALLER_EPG_PURCHASE);
    }

    EPGE_DBG(("ENGAPIVideoguardInitiateSilentPurchaseProcess Status[%u]", status));
    EPGE_EXIT_DBG(("ENGAPIVideoguardInitiateSilentPurchaseProcess"));

    return status;
}
#endif /* EPGENGINE_CONFIG_PDL_IPPV_PURCHASE_WHEN_PLAYABLE */


STATUS
    ENGAPIVideoguardCancelFutureEventEnquiryFECM(_in_ LOCATOR* locator)
    {
        BOOLEAN     is_present      = FALSE;
        USHORT      slot_index      = 0;
        STATUS          status      = ERROR;
        DVB_EVENT_REF   event_ref   = {0};

        EPGE_ENTRY_DBG(("ENGAPIVideoguardCancelFutureEventEnquiryFECM"));

        if (locator != NULL)
        {
            EPGE_DBG(("ENGAPIVideoguardCancelFutureEventEnquiryFECM: LocType=[%x]",
                locator->loc_type));

            if ((locator->loc_type == LOCATOR_TYPE_IP_EVENT) ||
                (locator->loc_type == LOCATOR_TYPE_GROUP_CONTENT) ||
                (locator->loc_type == LOCATOR_TYPE_DVB_EVENT))
            {
                is_present = CheckForEntryInRequestTable(locator, &slot_index);
                if (TRUE == is_present)
                {
                    status = MapRequestIdToEventRef(slot_index, &event_ref);

                   /* If Entry is found in the request table for the locator
                      passed, then remove the entry from the table*/
                    RemoveEntryFromRequestTable(slot_index);
                }
            }
            else
            {
                event_ref = locator->loc.evt_ref;
                status = OK;
            }
            EPGE_DBG(("ENGAPIVideoguardCancelFutureEventEnquiryFECM: original_network_id=%d",event_ref.original_network_id ));
            EPGE_DBG(("ENGAPIVideoguardCancelFutureEventEnquiryFECM: transport_stream_id=%d",event_ref.transport_stream_id));
            EPGE_DBG(("ENGAPIVideoguardCancelFutureEventEnquiryFECM: service_id=%d",event_ref.service_id));
            EPGE_DBG(("ENGAPIVideoguardCancelFutureEventEnquiryFECM: event_id=%d",event_ref.event_id));

            if (OK == status)
            {
                EPGE_DBG(("ENGAPIVideoguardCancelFutureEventEnquiryFECM: calling APICaCancelContentEnquiry"));
                status = APICaCancelContentEnquiry(&event_ref);
                EPGE_DBG(("ENGAPIVideoguardCancelFutureEventEnquiryFECM: Status = %u", status));
            }
        }

        EPGE_EXIT_DBG(("ENGAPIVideoguardCancelFutureEventEnquiryFECM"));
        return status;
    }

STATUS
    ENGAPIVideoguardGetOPPVEventIdentifier(_in_ LOCATOR* locator, UBYTE* oppv_id)
    {
        STATUS status = ERROR;
        EPGE_ENTRY_DBG(("ENGAPIVideoguardGetOPPVEventIdentifier"));
        status = DVBEIM_GetOPPVContentIdentifier(locator, oppv_id);
        EPGE_DBG(("DVBEIM_GetOPPVContentIdentifier returned. Status = %d. ", status ));
        EPGE_EXIT_DBG(("ENGAPIVideoguardGetOPPVEventIdentifier: Return Status=%u", status));

        return status;
    }


/* Get the current status of smart card  */
STATUS
    ENGAPIVideoguardGetCardStatus(UBYTE* card_status)
    {
        EPGE_ENTRY_DBG(("ENGAPIVideoguardGetCardStatus"));
        *card_status = f_current_videguard_ca_data.card_status.card_status;
        EPGE_EXIT_DBG(("ENGAPIVideoguardGetCardStatus"));
        return OK;
    }


/* Get the current image version of smart card  */
STATUS
    ENGAPIVideoguardGetImageVersionInSmartCard(_out_ UBYTE* image_version)
    {
        USHORT      tmp_card_version    = 0;
        UBYTE       count               = 0;
        STATUS      status              = ERROR;

        EPGE_ENTRY_DBG(("ENGAPIVideoguardGetImageVersionInSmartCard"));
        EPGE_DBG(("ENGAPIVideoguardGetImageVersionInSmartCard: Input image_version Address = 0x%x", \
                    image_version));

        if(image_version != NULL)
        {
            tmp_card_version = f_current_videguard_ca_data.card_image_version.current_image_version;
            EPGE_DBG(("ENGAPIVideoguardGetImageVersionInSmartCard. tmp_card_version= %d", \
                        tmp_card_version));

            if( tmp_card_version == 0 )
            {
                image_version[0] = 0;
            }
            else
            {
                for(count=0;tmp_card_version >0;count++)
                {
                    image_version[count]= tmp_card_version%10;
                    tmp_card_version = tmp_card_version/10;
                }
            }
            status = OK;
        }
        EPGE_EXIT_DBG(("ENGAPIVideoguardGetImageVersionInSmartCard"));
        return status;
    }

/* Gets if XTV related Features are enabled */
BOOLEAN ENGAPIVideoguardIsXtvSupported(void)
{
    BOOLEAN is_xtv_supported = FALSE;

    EPGE_ENTRY_DBG(("ENGAPIVideoguardIsXtvSupported"));

    if (CLIENT_IsXtvSupportReqInCardlessOp() == TRUE)
    {
        is_xtv_supported = TRUE;
    }
    else
    {
        if (f_current_videguard_ca_data.card_status.card_status == CA_CARD_READY)
        {
            is_xtv_supported = (f_xtv_support == TRUE);
        }
    }
    EPGE_DBG(("ENGAPIVideoguardIsXtvSupported: is_xtv_supported[%d]",
            is_xtv_supported));
    EPGE_EXIT_DBG(("ENGAPIVideoguardIsXtvSupported"));

    return is_xtv_supported;
}

/* Gets card activated status */
BOOLEAN ENGAPIVideoguardIsCardActivated(void)
{
    BOOLEAN is_card_activated = FALSE;

    EPGE_ENTRY_DBG(("ENGAPIVideoguardIsCardActivated"));

    /*if CARD_ACTIVATION_STATUS_BIT value is 0 --> card is activated
      if CARD_ACTIVATION_STATUS_BIT value is 1 --> card is not activated */

    is_card_activated =!((BOOLEAN)(APPBASE_ExtractBitsFromUByte(CARD_ACTIVATION_STATUS_BIT,f_current_videguard_ca_data.info_byte)));

    EPGE_DBG (("ENGAPIVideoguardIsCardActivated    is_card_activated [%d]",is_card_activated));


 #ifdef FEATURE_GENIE_SUPPORT
    is_card_activated=ENGAPIGENIESUPPORTIsCardActivated();

 /*if is_card_activated == TRUE read the actual card bit */
    if(TRUE == ENGAPIGENIESUPPORTIsCardActivated())
        is_card_activated =!((BOOLEAN)(APPBASE_ExtractBitsFromUByte(CARD_ACTIVATION_STATUS_BIT,f_current_videguard_ca_data.info_byte)));

    EPGE_DBG (("ENGAPIVideoguardIsCardActivated  GENIE  is_card_activated [%d]",is_card_activated));
 #endif /* FEATURE_GENIE_SUPPORT */




    EPGE_EXIT_DBG(("ENGAPIVideoguardIsCardActivated"));

    return is_card_activated;
}


STATUS  ENGAPIVideoguardGetSmartCardPairedStatus(_out_ BOOLEAN *is_paired)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIVideoguardGetSmartCardPairedStatus"));
    if (is_paired)
    {
        *is_paired  = f_current_videguard_ca_data.card_paired;
        status      = OK;
        EPGE_DBG(("ENGAPIVideoguardGetSmartCardPairedStatus:card_paired[%d]",\
                    f_current_videguard_ca_data.card_paired));
    }
    else
    {
        EPGE_DBG(("ENGAPIVideoguardGetSmartCardPairedStatus: Invalid parameter"));
    }
    EPGE_EXIT_DBG(("ENGAPIVideoguardGetSmartCardPairedStatus"));
    return status;
}

STATUS ENGAPIVideoguardSetCountryAndRegion(_in_ COUNTRY_CODE country, _in_ UBYTE region)
{
    STATUS status = ERROR;
    NVRAM_REGION_INFO region_info = {0,0,{{0}}};

    EPGE_ENTRY_DBG(("ENGAPIVideoguardSetCountryAndRegion"));

    status = APISetCountryAndRegion(country, region);
    EPGE_DBG(("ENGAPIVideoguardSetCountryAndRegion: Input - Country Code = [%c%c%c], Region = %d", \
                  country.country[0], country.country[1], country.country[2], region));

    if (status == OK && TRUE == CLIENT_IsOverrideCardRegionID())
    {
        region_info.region_id = region;
        region_info.country_code = country;
        EPGE_DBG(("ENGAPIVideoguardSetCountryAndRegion: Calling STORAGE_PutRegionInfo"));
        status = STORAGE_PutRegionInfo(&region_info);
    }

    EPGE_DBG(("ENGAPIVideoguardSetCountryAndRegion :APISetCountryAndRegion returned. status = %d", status));

    return status;
}

STATUS ENGAPIVideoguardGetCountryAndRegion(_out_ COUNTRY_CODE *country_code, _out_ UBYTE *regionID)
{
    STATUS status = ERROR;
    NVRAM_REGION_INFO region_info = {0,0,{{0}}};
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    BOOLEAN is_card_region_id_overridden = EPGE_NV_OVERRIDE_REGIONID_FROM_CARD ? TRUE : FALSE;
#else
    BOOLEAN is_card_region_id_overridden = CLIENT_IsOverrideCardRegionID();
#endif

    EPGE_ENTRY_DBG(("ENGAPIVideoguardGetCountryAndRegion: Entry"));

    if (country_code != NULL && regionID != NULL)
    {
        if (TRUE == is_card_region_id_overridden)
        {
            /*Getting from NVRAM.*/
            status = STORAGE_GetRegionInfo(&region_info);
            EPGE_DBG(("ENGAPIVideoguardGetCountryAndRegion: STORAGE_GetRegionInfo status = %d",status));
            if (status == OK)
            {
                *country_code = region_info.country_code;
                *regionID = region_info.region_id;
            }
        }
        else
        {
            /*Getting from card.*/
            memcpy(country_code->country, f_current_videguard_ca_data.ca_region_config.country_code, sizeof(COUNTRY_CODE));
            status = OK;
         }
    }
    else
    {
       EPGE_ERROR_DBG(("ENGAPIVideoguardGetCountryAndRegion: NULL input pointer parameter"));
    }

    EPGE_ENTRY_DBG(("ENGAPIVideoguardGetCountryAndRegion: Exit"));
    return status;
}

STATUS
    ENGAPIVideoguardSetBouquetID(_in_ USHORT bouquet_id)
    {
        STATUS                  status      = ERROR;

        EPGE_ENTRY_DBG(("ENGAPIVideoguardSetBouquetID"));
        EPGE_DBG(("ENGAPIVideoguardSetBouquetID. Input bouquet id = %d", bouquet_id));

        if ((bouquet_id != 0) && (CLIENT_IsOpenBATFilteringEnabled()== FALSE))
        {
#ifdef FEATURE_DYNAMIC_CHANNEL_LISTING_USING_BOUQUET
            if (TRUE == CLIENT_EnableBouquetfromApplication() && (FALSE == CLIENT_IsOverrideCardRegionID()))
            {
                GetCountryFromBouquetIdAndStoreInNvram(bouquet_id);
            }
            /*Bouquet ID set from EPG menu is given higher priority, only during FTI bouquet ID in the card is given higher priority. */
            if((ENGAPIStorageIsSetupDone() == TRUE) || (IsApplicationBouquetNeedToProcess() == TRUE))
#endif
            {
            /*Here second param is TRUE because bouquet_id is required to store in the global
            variable f_active_bouquet_ids after disbaling the old bouquet.*/
                status = VIDEOGUARD_EnableBouquet(bouquet_id, TRUE);
                StoreBouquetId(f_active_bouquet_ids[0]);
            }
        }
        EPGE_DBG(("ENGAPIVideoguardSetBouquetID: Status = %u    Bouquet Id = %u", status, bouquet_id));
        EPGE_EXIT_DBG(("ENGAPIVideoguardSetBouquetID"));
        return status;
    }

STATUS
    ENGAPIVideoguardGetBouquetID(_in_ USHORT *bouquet_id)
    {
        STATUS      status = ERROR;

        EPGE_ENTRY_DBG(("ENGAPIVideoguardGetBouquetID"));
        EPGE_DBG(("ENGAPIVideoguardGetBouquetID. Input bouquet id Address = 0x%x", bouquet_id));

        if(bouquet_id != NULL)
        {
            status = VIDEOGUARD_GetBouquetID(bouquet_id);
            EPGE_DBG(("VIDEOGUARD_GetBouquetID returned. Status = %d", status));
        }
        EPGE_EXIT_DBG(("ENGAPIVideoguardGetBouquetID: Return Status = %u , bouquet_id = %d",status,*bouquet_id));
        return status;
    }

STATUS
    ENGAPIVideoguardGetCASystemId(_out_ USHORT* arg_ca_system_id)
    {
       STATUS              status          = ERROR;
        EPGE_ENTRY_DBG(("ENGAPIVideoguardGetCASystemId"));
       *arg_ca_system_id = f_current_videguard_ca_data.ca_system_config.ca_system_id;
       status = OK;

       EPGE_EXIT_DBG(("ENGAPIVideoguardGetCASystemId"));
       return status;
    }

STATUS
    ENGAPIVideoguardGetSiFilteringId(_out_ USHORT* si_filtering)
    {
        STATUS              status          = ERROR;
        EPGE_ENTRY_DBG(("ENGAPIVideoguardGetSiFilteringId"));

        *si_filtering = f_current_videguard_ca_data.ca_system_config.si_filtering;
        status = OK;

        EPGE_EXIT_DBG(("ENGAPIVideoguardGetSiFilteringId"));
        return status;
    }


STATUS
    ENGAPIVideoguardGetCARegionBlockProperty(_out_ UBYTE* region_block_count,
                                             _out_ UBYTE* region_block_size)
    {
        STATUS       status = ERROR ;
        EPGE_ENTRY_DBG(("ENGAPIVideoguardGetCARegionBlockProperty"));
        EPGE_DBG(("ENGAPIVideoguardGetCARegionBlockProperty. Input - count Address = 0x%x, \
                size Address = 0x%x", region_block_count, region_block_size));

        if ( (region_block_count != NULL) && (region_block_size != NULL) )
        {
            EPGE_DBG(("Calling APICaRegionGetProperties"));
            status = APICaRegionGetProperties(region_block_count, region_block_size);
            EPGE_DBG(("APICaRegionGetProperties returned. Status = %d.", status));
        }
        EPGE_EXIT_DBG(("ENGAPIVideoguardGetCARegionBlockProperty: Return Status = %u",status));
        return  status;

    }

/* Reads the Region block data from the App Engine cache for Regions A & B */
STATUS
    ENGAPIVideoguardReadCARegionBlock(_in_ UBYTE region_block_index,
                                      _out_ UBYTE* region_data_block)
    {
        STATUS          status              = ERROR;
        UBYTE           region_block_count  = 0;
        UBYTE           region_block_size   = 0;

        EPGE_ENTRY_DBG(("ENGAPIVideoguardReadCARegionBlock"));

        if (region_data_block != NULL)
        {
            EPGE_DBG(("ENGAPIVideoguardReadCARegionBlock: Input index = %d, Output: data \
                    Address = 0x%x", region_block_index, region_data_block));

            /* Below check is added because if the query is made when the card is not
            present we should return error. We cannot use card_status because in case
            of card removal first engine will recieve personal bit modified notification
            then only it recieves card status notification. This API will return error
            when called when card is not present */
            status = APICaRegionGetProperties(&region_block_count, &region_block_size);
            EPGE_DBG(("APICaRegionGetProperties return status = %d.",status));

            if (status == OK)
            {
                /* Cache is valid only when the region block size is less than or equal
					to CARD_PERSONAL_AREA_A_SIZE/CARD_PERSONAL_AREA_B_SIZE */
                if ((region_block_index == CARD_PERSONAL_AREA_A) && (region_block_size <= CARD_PERSONAL_AREA_A_SIZE))
                {
                    memcpy(region_data_block, f_region_a_data_block, CARD_PERSONAL_AREA_A_SIZE);
                }

                else if ((region_block_index == CARD_PERSONAL_AREA_B) && (region_block_size <= CARD_PERSONAL_AREA_B_SIZE))
                {
                    memcpy(region_data_block, f_region_b_data_block, CARD_PERSONAL_AREA_B_SIZE);
                }
                else if ((region_block_index == CARD_PERSONAL_AREA_C) && (region_block_size <= CARD_PERSONAL_AREA_SIZE))
                {
                    memcpy(region_data_block, f_region_c_data_block, region_block_size);
                }
                else if ((region_block_index == CARD_PERSONAL_AREA_D) && (region_block_size <= CARD_PERSONAL_AREA_SIZE))
                {
                    memcpy(region_data_block, f_region_d_data_block, region_block_size);
                }
                else
                {
                    EPGE_DBG(("Calling APICaRegionBlockRead with param: index = %d", region_block_index));
                    status  = APICaRegionBlockRead(region_block_index, region_data_block);
                    EPGE_DBG(("APICaRegionBlockRead return status = %d.",status));
                }
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIVideoguardReadCARegionBlock. NULL Input"));
        }
        EPGE_EXIT_DBG(("ENGAPIVideoguardReadCARegionBlock: Return Status = %d",status));
        return status;
    }

/* ENGAPIVideoguardReadCARegionBlockEx is used to support multiprocess*/
STATUS
    ENGAPIVideoguardReadCARegionBlockEx(_in_ UBYTE region_block_index,_out_ UBYTE* region_data_block,
                                        _in_ UBYTE region_block_size)
    {
        STATUS       status = ERROR;

        EPGE_ENTRY_DBG(("ENGAPIVideoguardReadCARegionBlockEx"));

        status  = ENGAPIVideoguardReadCARegionBlock(region_block_index,region_data_block);

        EPGE_EXIT_DBG(("ENGAPIVideoguardReadCARegionBlockEx: Return Status = %d",status));

        return status;
    }

STATUS
    ENGAPIVideoguardReadCaPersonalProperty(
            _in_ CA_PERSONAL_PROPERTY property_type, _out_ UBYTE *property_value)
    {
        STATUS  status              = ERROR;
        STATUS  int_status          = ERROR;
        UBYTE   no_of_region_block  = 0;
        UBYTE   region_block_size   = 0;
        BYTE    property_index      = -1;

        EPGE_DBG(("ENGAPIVideoguardReadCaPersonalProperty Entry :\
                                            property_type[%d] ", property_type));

        if(!(property_type && property_value))
        {
            status = ILLEGAL_PARAMETER;
            EPGE_ERROR_DBG(("ENGAPIVideoguardReadCaPersonalProperty failed \
                                            INVALID PARAM[0x%x]",status));
        }
        else if(OK != (status = GetConfigInfoForCaPersonalPropertyType(
                                            property_type, &property_index)))
        {
            EPGE_ERROR_DBG(("GetConfigInfoForCaPersonalPropertyType failed \
                                            status[0x%x]",status));
        }
        else
        {
            /* Pick last CA property Value of given property type
               (like Commercial/Partial Disconnect)
                if anything fails from here */
            *property_value = f_last_ca_personal_property_status[property_type];

            status = OK;
            if(OK != (int_status = (STATUS)APICaRegionGetProperties(
                                        &no_of_region_block, &region_block_size)))
            {
                EPGE_ERROR_DBG(("APICaRegionGetProperties failed \
                                        int_status[0x%x]",int_status));
            }
            else if((int_status == OK) && (property_index >= 0) &&
                                (no_of_region_block > 0) && (region_block_size > 0))
            {
                EPGE_ERROR_DBG(("region[%d] block_size[%d] index[%d] ",
                             no_of_region_block, region_block_size, property_index));

                /* Verify we are not exceeding the boundary */
                if ((f_personal_property_cfg_data_list[property_index].region_block_index < no_of_region_block)
                  && ((f_personal_property_cfg_data_list[property_index].start_position
                    + NUMBER_OF_BYTES_TO_READ) <= region_block_size))
                {
                    switch(property_type)
                    {
                        case CA_PERSONAL_PROPERTY_IS_COMMERICAL:
                        case CA_PERSONAL_PROPERTY_IS_PARTIAL_DISCONNECT:
                            int_status = GetPersonalBitInfo(
                                    region_block_size, property_index, property_value);
                            break;
                        /* based on requirement new properties can be added */
                        default :
                            EPGE_ERROR_DBG(("Invalid param [%d] ", property_type));
                    }
                }
            }
        }

        EPGE_DBG(("ENGAPIVideoguardReadCaPersonalProperty: \
                            status[0x%x] int_status[0x%x] ",status, int_status));
        return status;
    }

STATUS
    ENGAPIVideoguardGetCurrencyID(_out_ USHORT *currency_id)
    {
        STATUS      status = ERROR;
        CA_INFO     ca_info = {0};

        EPGE_ENTRY_DBG(("ENGAPIVideoguardGetCurrencyID"));
        EPGE_DBG(("ENGAPIVideoguardGetCurrencyID. Input currency id Address = 0x%x", \
                    currency_id));

        if(currency_id != NULL)
        {
            ca_info.type = CA_INFO_TYPE_CURRENCY_ID;

            status = VIDEOGUARD_GetCAInformation(&ca_info);
            EPGE_DBG(("VIDEOGUARD_GetCAInformation returned. Status = %d. currency id = %d", \
                        status, ca_info.data.currency_id));

            *currency_id = ca_info.data.currency_id;
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIVideoguardGetCurrencyID. NULL Input"));
        }
        EPGE_EXIT_DBG(("ENGAPIVideoguardGetCurrencyID"));
        return status;
    }


STATUS
    ENGAPIVideoguardGetPriceStringFromToken(CA_DATA* Price_string, int Token_price)
    {
        STATUS      status = ERROR;

        EPGE_ENTRY_DBG(("ENGAPIVideoguardGetPriceStringFromToken"));
        EPGE_DBG(("ENGAPIVideoguardGetPriceStringFromToken. Input: Price String Address = 0x%x, \
                Token Price = %ld", Price_string, Token_price));
        if(Price_string != NULL)
        {
            EPGE_DBG(("Calling APICaGetPriceString with params: Token price = %ld", Token_price));
            status = APICaGetPriceString( (ULONG)Token_price, Price_string);
            EPGE_DBG(("APICaGetPriceString returned. Status = %d ", status));
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIVideoguardGetPriceStringFromToken. NULL Input"));
        }

        EPGE_DBG(("status = %x", status));
        EPGE_EXIT_DBG(("ENGAPIVideoguardGetPriceStringFromToken"));
        return status;
    }

/* Get the zipcode, read from the smart card */
STATUS
    ENGAPIVideoguardGetZipCode(UBYTE* zipcode_string)
    {
        STATUS      status = ERROR;
        USHORT  count   = 0;
        EPGE_ENTRY_DBG(("ENGAPIVideoguardGetZipCode"));
        EPGE_DBG(("ENGAPIVideoguardGetZipCode. Input Zipcode string Address = 0x%x",
                    zipcode_string));
        if(zipcode_string != NULL)
        {
            /*Need to check if the smart card has the default values of 8 null ACSII characters*/
            for(count = 0; count < MAX_ZIPCODE_STRING_LENGTH; count++)
            {
                if(f_current_videguard_ca_data.ca_region_config.zipcode[count] != 0xFF)
                {
                    break;
                }
            }

            if(count != MAX_ZIPCODE_STRING_LENGTH)
            {
                memcpy(zipcode_string, f_current_videguard_ca_data.ca_region_config.zipcode, MAX_ZIPCODE_STRING_LENGTH);
                status = OK;
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIVideoguardGetZipCode. NULL Input"));
        }

        EPGE_DBG(("ENGAPIVideoguardGetZipCode : status = %d", status));
        EPGE_EXIT_DBG(("ENGAPIVideoguardGetZipCode"));
        return status;
    }

#ifdef FEATURE_HDMI_ENABLER
/* Get the staus of the HDMI Service Authorized Bit */
BOOLEAN
    ENGAPIVideoguardIsHDMIServiceAuthorized(void)
    {
        BOOLEAN is_hdmi_service_authorised = TRUE;

        EPGE_ENTRY_DBG(("ENGAPIVideoguardIsHDMIServiceAuthorized"));

        is_hdmi_service_authorised = f_hdmi_service_authorized_data.isHDMIServiceAuthorised;

        EPGE_EXIT_DBG(("ENGAPIVideoguardIsHDMIServiceAuthorized"));

        return(is_hdmi_service_authorised);
    }
#endif /* FEATURE_HDMI_ENABLER */

/* Get the secondary viewing problem for the given component type*/
STATUS ENGAPIVideoguardGetComponentViewingProblem(_in_ CONTEXT_ID context_id,
                            _in_ ULONG stream_types,_out_ ULONG* viewing_problem)
{
    STATUS                          status      = ERROR;
    APP_COMPONENT_TYPE      comp_type   = 0;
    USHORT              context_index   = 0;

    EPGE_ENTRY_DBG(("ENGAPIVideoguardGetComponentViewingProblem"));

        status = GetIndexFromContextID(context_id, &context_index);

    if((NULL != viewing_problem) && (OK == status))
    {
        status = getComponentTypeFromCAStreamType(stream_types,&comp_type);

        if(status == OK)
        {
            if( f_current_videguard_ca_data.context_ca_data[context_index].cadrm_viewing_status.encryption_type == CADRM_ENCRYPTION_TYPE_DRM)
            {
                memcpy(viewing_problem,
                    f_current_videguard_ca_data.context_ca_data[context_index].cadrm_viewing_status.viewing_problem_drm,
                    (sizeof(ULONG))*MAX_DRM_VIEWING_STATUS_WORDS);
            }
            else if( f_current_videguard_ca_data.context_ca_data[context_index].cadrm_viewing_status.encryption_type == CADRM_ENCRYPTION_TYPE_CA)
            {
                memcpy(viewing_problem,
                    &(f_current_videguard_ca_data.context_ca_data[context_index].ca_component_viewing_status.comp_viewing_problem.ca[VIEWING_PROBLEM_WORD_0][comp_type]),
                    (sizeof(ULONG))*MAX_CA_VIEWING_STATUS_WORDS);
            }
            EPGE_DBG(("ENGAPIVideoguardGetComponentViewingProblem stream_type[%d] viewing_problem[%d]",
                    stream_types, *viewing_problem ));
        }
        else
        {
            EPGE_DBG(("ENGAPIVideoguardGetComponentViewingProblem Invalid.... stream type"));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIVideoguardGetComponentViewingProblem Invalid param..."));
    }

    EPGE_DBG(("ENGAPIVideoguardGetComponentViewingProblem:comp_type[%d]*viewing_problem [0x%x],ret_status[%d]",comp_type,*viewing_problem,status));
    EPGE_EXIT_DBG(("ENGAPIVideoguardGetComponentViewingProblem"));
    return status;
}

STATUS
    ENGAPIGetExpirationDateFromCAServiceId(_in_ uint32_t* ca_service_id,_in_ ULONG size, _out_ ULONG* exp_date)
    {
        STATUS      status              = ERROR             ;
        USHORT      search_index        = 0                 ;
        ULONG       slot                = 0                 ;
        USHORT      retrieved           = 0                 ;
        UBYTE       card_status         = CA_CARD_INVALID   ;
        UBYTE       total_ippv_slots    = 0                 ;
        UBYTE       total_sub_slots     = 0                 ;
        ULONG       current_time_in_secs= INVALID_TIME      ;
        CA_EXTRA_ACCOUNT_SLOT_DATA_WITH_SERIES_ID extra_info    = {0};
        CA_SUBSCRIPTION_ACCOUNT_SLOT_DATA account_slot_data     = {0};

        EPGE_ENTRY_DBG(("ENGAPIGetExpirationDateFromCAServiceId"));

        ENGAPIVideoguardGetCardStatus(&card_status);

        if ((card_status == CA_CARD_READY) && (ca_service_id != NULL) && (exp_date != NULL))
        {
            VIDEOGUARD_GetTotalSlotNumber(&total_ippv_slots, &total_sub_slots);
            ENGAPIAppBaseGetCurrentUTCTimeAsLong(&current_time_in_secs);
            memset(exp_date, 0, size * sizeof(ULONG) );

            for ( ; ( slot < total_sub_slots ) && (retrieved < size) ; slot++)/*for Skymexico proj (retrieved < size) will not break the loop since retrived is not counted*/
            {
                if (NULL != f_prepaid_service_exp_cache)
                {
                    /* Filling the slot information from the cached data */
                    extra_info.ca_service_id = f_prepaid_service_exp_cache[slot].ca_service_id;
                    account_slot_data.oppv_flag = CA_OPPV_PURCHASED;
                    account_slot_data.expiration_date = f_prepaid_service_exp_cache[slot].exp_date;
                    status = OK;
                }
                else
                {
                    status = APICaEventReadAccountSlotByTag(
                                CA_ACCOUNT_SLOT_SUBSCRIPTION,
                                (TAG)slot, &account_slot_data, &extra_info);
                    EPGE_DBG(("ENGAPIGetExpirationDateFromCAServiceId: \
                       APICaEventReadAccountSlotByTag: status[%d]", status));
                }

                if ((status == OK) && (account_slot_data.oppv_flag == CA_OPPV_PURCHASED) &&
                    (extra_info.ca_service_id > 0))
                {
                    for (search_index = 0; search_index < size; search_index++)
                    {
                        if (extra_info.ca_service_id == ca_service_id[search_index])
                        {
                            /*ULive02373868-CLONE of 2368780: [Pace S12R - FR_01_prepaid] Wrong display of "Expiration date" for Prepaid Services.*/
                            if (CLIENT_IsExpiredOppvEntriesSupported() == TRUE)
                            {
                                exp_date[search_index] = account_slot_data.expiration_date;
                                retrieved++;
                                break;
                            }
                            else if(account_slot_data.expiration_date >= current_time_in_secs)
                            {
                                if(exp_date[search_index] < account_slot_data.expiration_date)
                                {
                                   exp_date[search_index] = account_slot_data.expiration_date;
                                  break;
                                }
                            }
                        }
                    }
                }
            }
            status = OK;
        }
        EPGE_DBG(("ENGAPIGetExpirationDateFromCAServiceId status [%d]",status));
        EPGE_EXIT_DBG(("ENGAPIGetExpirationDateFromCAServiceId"));
        return status;
    }

STATUS
ENGAPIVideoguardGetServiceBitmapBlock(_in_ USHORT slot,
                                                    _out_ UBYTE* output_data,
                                                    _out_ ULONG* output_data_size)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIVideoguardGetServiceBitmapBlock"));

    if (output_data !=NULL)
    {
        status = APICaGetAccountSlotDataByTag(CA_ACCOUNT_SLOT_SERVICE_BITMAP_BLOCK,
                        (TAG)slot, output_data, output_data_size);

        EPGE_DBG(("ENGAPIVideoguardGetServiceBitmapBlock: APICaGetAccountSlotDataByTag: status[%d]", status));
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIVideoguardGetServiceBitmapBlock. NULL Input"));
    }

    EPGE_EXIT_DBG(("ENGAPIVideoguardGetServiceBitmapBlock: Return Status = %d",status));

    return status;
}

STATUS
    ENGAPIVideoguardGetPPVSeries(_in_ USHORT slot,
                                            _out_ UBYTE* output_data,
                                            _out_ ULONG* output_data_size)
    {
        STATUS status = ERROR;

        EPGE_ENTRY_DBG(("ENGAPIVideoguardGetPPVSeries"));

        if (output_data !=NULL)
        {
            status = APICaGetAccountSlotDataByTag(CA_ACCOUNT_SLOT_PPV,
                            (TAG)slot, output_data, output_data_size);

            EPGE_DBG(("ENGAPIVideoguardGetPPVSeries: APICaGetAccountSlotDataByTag: status[%d]", status));
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIVideoguardGetPPVSeries. NULL Input"));
        }

        EPGE_EXIT_DBG(("ENGAPIVideoguardGetPPVSeries: Return Status = %d",status));

        return status;
    }

STATUS
    ENGAPIVideoguardGetOPPVTable(_in_ USHORT slot,
                                            _out_ UBYTE* output_data,
                                            _out_ ULONG* output_data_size)
    {
        STATUS  status  = ERROR;

        EPGE_DBG(("ENGAPIVideoguardGetOPPVTable"));

        if (output_data !=NULL)
        {
            status = APICaGetAccountSlotDataByTag(CA_ACCOUNT_SLOT_OPPV_TABLE,
                    (TAG)slot, output_data, output_data_size);

            EPGE_DBG(("ENGAPIVideoguardGetOPPVTable:APICaGetAccountSlotDataByTag: status[%d]", status));
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIVideoguardGetOPPVTable. NULL Input"));
        }

        EPGE_EXIT_DBG(("ENGAPIVideoguardGetOPPVTable: Return Status = %d",status));

        return status;

    }

STATUS
    ENGAPIVideoguardReadExtDiagData(_in_ USHORT parameter_type,
                                            _out_ UBYTE* output_data,
                                            _out_ ULONG* output_data_size)
{
        STATUS  status = ERROR;
        UBYTE ext_diag_req_desc[LENGTH_OF_DIAG_REQUEST] = {0};
        UBYTE indx = 0;

        EPGE_ENTRY_DBG(("ENGAPIGetExtDiagData"));

        if (output_data != NULL)
        {
            if(parameter_type >= DIAG_EMM_ACQUISITION_CONTROL && parameter_type <= DIAG_CARD_TIME_CONTROL)
            {
                ext_diag_req_desc[indx++] = EXTENDED_DIAGNOSTIC_REQUEST_008_DESCRIPTOR_TAG;
                ext_diag_req_desc[indx++] = FIXED_LENGTH_OF_EXTENDED_DIAGNOSTIC_DESCRIPTOR;
                ext_diag_req_desc[indx++] = (UBYTE)(parameter_type >> 8);
                ext_diag_req_desc[indx++] = (UBYTE)(parameter_type);

                status  = APICaGetExtDiagnosticData(ext_diag_req_desc,sizeof(ext_diag_req_desc),\
                                                            output_data, output_data_size);
            }
            EPGE_DBG(("ENGAPIVideoguardReadExtDiagData:APICaPerformVerifierOperation: status[%d]", status));
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIGetExtDiagData. NULL Input"));
        }

        EPGE_EXIT_DBG(("ENGAPIGetExtDiagData: Return Status = %d",status));

        return status;

}

STATUS ENGAPIVideoGuardGetFutureEventLocator( _out_ LOCATOR *locator )
{
    STATUS status = ERROR ;
    BOOLEAN notify_ca_status = FALSE;

    EPGE_DBG(("ENGAPIVideoGuardGetFutureEventLocator"));

    if( NULL != locator )
    {
        GetLocatorFromEventRef (&f_current_videguard_ca_data.future_purchase_status.event_ref, locator, &notify_ca_status);
        status = OK ;
    }
    EPGE_DBG(("ENGAPIVideoGuardGetFutureEventLocator: e = %u, s = %u, t = %u, n = %u",locator->loc.evt_ref.event_id, locator->loc.evt_ref.service_id,locator->loc.evt_ref.transport_stream_id,locator->loc.evt_ref.original_network_id));
    return status ;
}


STATUS ENGAPIVideoguardGetOPPVEventPriceInfo(_in_ LOCATOR *locator,
                                     _in_out_ EVENT_PRICE_INFO *price_info)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIVideoguardGetOPPVEventPriceInfo"));

    if (locator != NULL && price_info != NULL)
    {
        status = APIGetOPPVEventPriceInfo(&(locator->loc.evt_ref), price_info);
        EPGE_DBG(("ENGAPIVideoguardGetOPPVEventPriceInfo: price = %s, "
            "price_info_length = %lu, status = %d",
            price_info->price, *(price_info->price_info_length), status));
        if (status != OK)
        {
            status = ERROR;
        }
    }

    EPGE_EXIT_DBG(("ENGAPIVideoguardGetOPPVEventPriceInfo"));
    return status;
}

STATUS
ENGAPIVideoguardInitiateCACallback(
                                   _in_ ULONG report_type, _in_ void* call_back_data,
                                   _out_ USHORT *casm_status)
{
    STATUS  status  = ERROR;
    USHORT  length  = 0;
    USHORT  title_length = 0;
    UBYTE   data[EPG_REPORT_BACK_PAYLOAD_LENGTH] = {0};
    CA_CALLBACK_FOR_LIMIT_EXCEED *limit_exceeded = NULL;
    CA_CALLBACK_FOR_REMOTE_BOOK_STATUS *rb_status = NULL;

    UBYTE   *payload = NULL;
    BYTE    *title_format = NULL;

    EPGE_ENTRY_DBG(("ENGAPIVideoguardInitiateCACallback"));

    if (casm_status != NULL)
    {
        if (call_back_data != NULL)
        {
            if (report_type == EPG_REPORTBACK_TYPE_CREDIT_LIMIT_EXCEEDED)
            {
                limit_exceeded = (CA_CALLBACK_FOR_LIMIT_EXCEED*)call_back_data;
                EPGE_DBG(("ENGAPIVideoguardInitiateCACallback() <EPG_REPORTBACK_TYPE_CREDIT_LIMIT_EXCEEDED>"
                            "report_type[%d] ca_service_id[0x%X] ca_account_id[0x%X] program_id[0x%X]"
                            "title_name[%s]",report_type, limit_exceeded->ca_service_id, limit_exceeded->ca_account_id,
                            limit_exceeded->program_id, limit_exceeded->title_name));

                APIStrLen(limit_exceeded->title_name, &title_length);

                /* Fitting the title name to EPG_REPORT_BACK_TITLE_NAME_LENGTH chars.
                * Adding the prefix spaces if it is lesser. */
                if (title_length > EPG_REPORT_BACK_TITLE_NAME_LENGTH)
                {
                    title_format = (BYTE *)"%.*s";
                }
                else
                {
                    title_format = (BYTE *)"%*s";
                }

                data[0] = EPG_REPORT_BACK_LIMIT_EXCEEDED_DESCRIPTOR_LENGTH; /* Descriptor length */
                data[1] = report_type;
                data[2] = EPG_REPORT_BACK_LIMIT_EXCEEDED_SCHEMA_LOOP_LENGTH;

                data[3] = (limit_exceeded->ca_service_id >> 8) & 0x000000FFUL;
                data[4] = (limit_exceeded->ca_service_id) & 0x000000FFUL;

                data[5] = (limit_exceeded->ca_account_id >> 8) & 0x000000FFUL;
                data[6] = (limit_exceeded->ca_account_id) & 0x000000FFUL;

                data[7] = (limit_exceeded->program_id >> 24) & 0x000000FFUL;
                data[8] = (limit_exceeded->program_id >> 16) & 0x000000FFUL;
                data[9] = (limit_exceeded->program_id >> 8) & 0x000000FFUL;
                data[10] = (limit_exceeded->program_id) & 0x000000FFUL;

                sprintf((char *)&data[11], (const char *)title_format,
                    EPG_REPORT_BACK_TITLE_NAME_LENGTH, limit_exceeded->title_name);

                length  = EPG_REPORT_BACK_LIMIT_EXCEEDED_PAYLOAD_LENGTH;

                payload = data;

#if (defined _DEBUG  || defined WIN32)
                PrintReportBackPayload(payload, length);
#endif
            }
            else if (report_type == EPG_REPORTBACK_TYPE_REMOTE_BOOKING_STATUS)
            {
                rb_status = (CA_CALLBACK_FOR_REMOTE_BOOK_STATUS*)call_back_data;
                EPGE_DBG(("ENGAPIVideoguardInitiateCACallback() <EPG_REPORTBACK_TYPE_REMOTE_BOOKING_STATUS>"
                            "report_type[%d] ca_service_id[0x%X] ca_account_id[0x%X] program_id[0x%X]"
                            "title_name[%s]",report_type, rb_status->booking_status , rb_status->catalog_id,
                            rb_status->program_id, rb_status->title_name));

                APIStrLen(rb_status->title_name, &title_length);
                /* Fitting the title name to EPG_REPORT_BACK_TITLE_NAME_LENGTH chars.
                * Adding the prefix spaces if it is lesser. */
                if (title_length > EPG_REPORT_BACK_TITLE_NAME_LENGTH)
                {
                    title_format = (BYTE *)"%.*s";
                }
                else
                {
                    title_format = (BYTE *)"%*s";
                }

                /* Payload construction */
                data[0] = EPG_REPORT_BACK_REMOTE_BOOK_STATUS_DESCRIPTOR_LENGTH;
                data[1] = report_type;
                data[2] = EPG_REPORT_BACK_REMOTE_BOOK_STATUS_SCHEMA_LOOP_LENGTH;
                data[3] = rb_status->booking_status;

                /* program_uri [oig://catalog_id/program_id]
                   Here the length is given as (EPG_REPORT_BACK_TITLE_NAME_LENGTH - 7) for sprintf,
                   This is because catalog_id can go as '0' which will be considered as NULL.
                   Hence "oig://" will be added separately and catalog id and id will be added later.*/
                sprintf((char *)&data[4], (const char *)"%*s",
                        EPG_REPORT_BACK_TITLE_NAME_LENGTH - 7, OIG_URI_PREFIX);
                data[17] = (rb_status->catalog_id >> 8) & 0x000000FFUL;
                data[18] = rb_status->catalog_id & 0x000000FFUL;
                data[19] = '/';
                data[20] = (rb_status->program_id >> 24) & 0x000000FFUL;
                data[21] = (rb_status->program_id >> 16) & 0x000000FFUL;
                data[22] = (rb_status->program_id >> 8) & 0x000000FFUL;
                data[23] = rb_status->program_id & 0x000000FFUL;

                sprintf((char *)&data[24], (const char *)title_format,
                        EPG_REPORT_BACK_TITLE_NAME_LENGTH, rb_status->title_name);

                length = EPG_REPORT_BACK_REMOTE_BOOK_STATUS_PAYLOAD_LENGTH;
                payload = data;
#if (defined _DEBUG  || defined WIN32)
                PrintReportBackPayload(payload, length);
#endif
            }
        }

        *casm_status = APICaDoCaCallBack(CA_CALLBACK_TYPE, length, payload);
        EPGE_DBG(("ENGAPIVideoguardInitiateCACallback: APICaDoCaCallBack : casm_status[%d]",
            *casm_status));

        if (*casm_status == GCA_OK)
        {
            status = OK;
        }
    }

    EPGE_DBG(("ENGAPIVideoguardInitiateCACallback : returned, status [%d]",status));
    EPGE_EXIT_DBG(("ENGAPIVideoguardInitiateCACallback"));
    return status;
}

STATUS ENGAPIVideoguardGetSubscriptionExpiryInfo(_out_ SUBSCRIPTION_EXPIRATION_INFO *expiry_info)
{
    STATUS status = ERROR;
    NVRAM_SUBSCRIPTION_EXPIRATION_INFO nv_expiration_info = {0};
    NVRAM_PREPAID_SERVICE_EXPIRATION    nv_prepaid_ser_exp = {0};
    CLIENT_CURRENCY_CODE client_currency_code = {{0}};
    LOWBALNCE_THRESHOLD_TYPE threshold_type = THRESHOLD_TYPE_INVALID;

    EPGE_ENTRY_DBG(("ENGAPIVideoguardGetSubscriptionExpiryInfo"));

    if (expiry_info != NULL)
    {
        if (TRUE == f_is_prepaid_service_expiration_notified)
        {
            /* Handling specific to prepaid service expiration notification */
            status = STORAGE_GetPrepaidServiceExpirationInfo(&nv_prepaid_ser_exp);
            if(OK == status)
            {
                expiry_info->display_duration = nv_prepaid_ser_exp.timeout;
            }
            expiry_info->ca_service_id     = f_prepaid_ca_service_id;
            expiry_info->notification_type = NOTIFICATION_TYPE_PREPAID_SERVICE_EXPIRATION;

            /* Reset the flag once the notification was reported to upper layer */
            f_is_prepaid_service_expiration_notified = FALSE;

            EPGE_DBG(("ENGAPIVideoguardGetSubscriptionExpiryInfo: display_duration[%d] notification_type[%d]",
                       expiry_info->display_duration, expiry_info->notification_type));
        }
        else
        {
            status = STORAGE_GetSubscriptionExpirationInfo(&nv_expiration_info);
            if (status == OK )
            {
                expiry_info->min_recharge_amount = nv_expiration_info.min_recharge_amount;
                expiry_info->threshold_format   = nv_expiration_info.threshold_format;
                expiry_info->feature_active     = nv_expiration_info.feature_active;
                expiry_info->time_of_day        = nv_expiration_info.time_of_day;
                expiry_info->notification_type = NOTIFICATION_TYPE_LOW_BALANCE;
                expiry_info->notification_reason = f_SE_notification_reason;

                f_SE_notification_reason = FEATURE_BIT_MASK_NONE; /* Reset notification reason */

                EPGE_DBG(("ENGAPIVideoguardGetSubscriptionExpiryInfo: min_recharge_amount[%d] threshold_format[%d] feature_active[%d] notify_reason[%d]",
                    expiry_info->min_recharge_amount,
                    expiry_info->threshold_format,
                    expiry_info->feature_active,
                    expiry_info->notification_reason));
            }
        }

        getNumberOfDaysRemainedForExpiration(expiry_info->notification_type,
                &expiry_info->days_remaining);

        getCurrentThresholdType(expiry_info->notification_type,
                nv_expiration_info, &threshold_type);

        expiry_info->threshold_type = (UBYTE)threshold_type;

        EPGE_DBG(("ENGAPIVideoguardGetSubscriptionExpiryInfo: days_remaining[%d] threshold_type[%d] ca_service_id [0x%x]",
                   expiry_info->days_remaining, expiry_info->threshold_type, expiry_info->ca_service_id));
        memset(expiry_info->currency_code, 0, CURRENCY_CODE_STR_LEN);
        if (OK == CLIENT_GetDefaultCurrencyCode(&client_currency_code))
        {
            memcpy(expiry_info->currency_code,client_currency_code.currency,CURRENCY_CODE_STR_LEN);
        }
    }

    EPGE_EXIT_DBG(("ENGAPIVideoguardGetSubscriptionExpiryInfo"));
    return status;
}

STATUS ENGAPIVideoguardGetSubscriptionExpirationParams(_out_ SUBSCRIPTION_EXPIRATION_PARAMS *expiry_info)
{
    STATUS status = ERROR;
    NVRAM_SUBSCRIPTION_EXPIRATION_INFO nv_expiration_info = {0};

    EPGE_ENTRY_DBG(("ENGAPIVideoguardGetSubscriptionExpirationParams"));

    if (expiry_info != NULL)
    {
        status = STORAGE_GetSubscriptionExpirationInfo(&nv_expiration_info);

        if (status == OK )
        {
             expiry_info->feature_active = nv_expiration_info.feature_active;
             expiry_info->min_recharge_amount = nv_expiration_info.min_recharge_amount;
             expiry_info->warning_threshold = nv_expiration_info.warning_threshold;
             expiry_info->critical_threshold = nv_expiration_info.critical_threshold;
             expiry_info->time_of_day = nv_expiration_info.time_of_day;
             expiry_info->periodicity = nv_expiration_info.periodicity;
             expiry_info->expiration_date = f_subscription_end_date;

             EPGE_DBG(("ENGAPIVideoguardGetSubscriptionExpirationParams: feature_active[%d] min_recharge_amount[%d] warning_threshold[%d] "
                        "critical_threshold[%d] time_of_day[%x] periodicity[%d] expiration_date[%x]",
                        expiry_info->feature_active,expiry_info->min_recharge_amount, expiry_info->warning_threshold,
                        expiry_info->critical_threshold,expiry_info->time_of_day, expiry_info->periodicity,expiry_info->expiration_date));
        }
    }

    EPGE_EXIT_DBG(("ENGAPIVideoguardGetSubscriptionExpirationParams"));
    return status;
}

BOOLEAN ENGAPIVideoguardGetTPFTASubscriptionStatus()
{
    EPGE_DBG(("ENGAPIVideoguardGetTPFTASubscriptionStatus: Subscription Status = %d", f_current_videguard_ca_data.tp_fta_subscription_status));
    return f_current_videguard_ca_data.tp_fta_subscription_status;
}

#ifdef FEATURE_DRM_SUPPORT
STATUS ENGAPIVideoguardGetDRMActiveServices(_out_ VGDRM_ACTIVE_SERVICE *active_services)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIVideoguardGetDRMActiveServices"));

    if(active_services != NULL)
    {
        if(GCA_OK == APIDRMGetActiveServices(active_services))
        {
            status = OK;
        }
        EPGE_DBG(("ENGAPIVideoguardGetDRMActiveServices::Status = %d,active_services = 0x%0x", status,*active_services));
    }
    EPGE_EXIT_DBG(("ENGAPIVideoguardGetDRMActiveServices"));
    return status;
}
#endif /* FEATURE_DRM_SUPPORT*/

#ifdef FEATURE_ACCOUNT_BALANCE
STATUS ENGAPIVideoguardGetPackageName(_in_ UBYTE * file_name,
                                      _in_ ULONG package_id,
                                      _in_out_ UBYTE * package_name)
{
    ULONG file_id = FFS_INVALID_FILE_ID;
    FFS_ERROR ffs_status = FFS_ERR_NOT_SUPPORTED;
    ULONG fileSize = 0;
    UBYTE *fileData = NULL;
    STATUS status = NOT_OK;

     EPGE_ENTRY_DBG(("ENGAPIVideoguardGetPackageName"));
    /*Currently only EPGE_FFS_SCHEMA is supported*/
    if ((file_name != NULL) && (strncmp(
                    (const char*)file_name,
                     (const char*)EPGE_FFS_SCHEMA,
                     strlen((const char*)EPGE_FFS_SCHEMA)) == 0))
    {
        ffs_status = ENGAPIStorageGetFile((const UBYTE *)(file_name + strlen((const char*)EPGE_FFS_SCHEMA)),
                                      (UBYTE)O_RDONLY, (ULONG)fileSize, FALSE, &file_id);
        EPGE_DBG((" ENGAPIVideoguardGetPackageName [ENGAPIStorageGetFile ffs_status =%d ",
                        ffs_status));
    }
    if (ffs_status == FFS_ERR_OK)
    {
        ffs_status = ENGAPIStorageGetFileSize(file_id,&fileSize);
        EPGE_DBG((" ENGAPIVideoguardGetPackageName [ENGAPIStorageGetFileSize ffs_status =%d ",
                        ffs_status));
        if (ffs_status == FFS_ERR_OK && fileSize != 0)
        {
            fileData = APIMalloc(fileSize+2);
            if(fileData != NULL)
            {
                memset(fileData,0,fileSize+2);
                ffs_status = ENGAPIStorageReadFile((const ULONG)file_id,0,fileData,&fileSize);
                EPGE_DBG((" ENGAPIVideoguardGetPackageName [ENGAPIStorageReadFile ffs_status =%d ",
                        ffs_status));
            }
        }
        ffs_status = ENGAPIStorageCloseFile(file_id);
        EPGE_DBG((" ENGAPIVideoguardGetPackageName [ENGAPIStorageCloseFile ffs_status =%d ",
                        ffs_status));
    }
    if (FFS_ERR_OK == ffs_status)
    {
        memset(package_name,0,EPGE_MAX_ACCOUNT_BALANCE_PACKAGE_NAME);
        status = getPackageName (fileData,fileSize,
                                 package_id,package_name);
    }
    if(fileData != NULL)
    {
        APIFree(fileData);
    }

    EPGE_DBG(("ENGAPIVideoguardGetPackageName status[%d]",status));
    EPGE_EXIT_DBG(("ENGAPIVideoguardGetPackageName"));
    return status;
}

STATUS ENGAPIVideoguardGetAccountBalanceData(_in_ USHORT byte_num,_in_ USHORT bit_num,
                                     _in_out_ UBYTE*data,_in_out_ UBYTE *length)
{
    STATUS status = NOT_OK;
#if EPGE_NV_ENABLE_ACCOUNT_BALANCE_EX
    STORAGE_ACCOUNT_BALANCE_INFO_EX acc_bal_info ={{0}};
    STORAGE_ACCOUNT_BALANCE_INFO_EX invalid_info = {{0xFF}};

    EPGE_ENTRY_DBG(("ENGAPIVideoguardGetAccountBalanceData"));
    EPGE_DBG(("ENGAPIVideoguardGetAccountBalanceData byte_num[%d] bit_num[%d]",byte_num,bit_num));

    status = STORAGE_GetAccountBalanceInfoEx(&acc_bal_info);
    if(status == OK)
    {
        memset(&invalid_info,0xff,sizeof(STORAGE_ACCOUNT_BALANCE_INFO_EX));
        switch (byte_num)
        {
        case 0:
        {
            switch (bit_num)
            {
            case 0:
                if(memcmp(acc_bal_info.byte0bit0,invalid_info.byte0bit0,sizeof(acc_bal_info.byte0bit0)))
                {
                    memcpy(data, acc_bal_info.byte0bit0,
                        EPGE_NV_AB_BYTE0BIT0_SIZE);
                    *length=EPGE_NV_AB_BYTE0BIT0_SIZE;
                    status = OK;
                }
                break;
            case 1:
                if (memcmp(acc_bal_info.byte0bit1,invalid_info.byte0bit1,sizeof(acc_bal_info.byte0bit1)))
                {
                    memcpy(data, acc_bal_info.byte0bit1,
                        EPGE_NV_AB_BYTE0BIT1_SIZE);
                    *length =EPGE_NV_AB_BYTE0BIT1_SIZE;
                    status = OK;
                }
                break;
            case 2:
                if (memcmp(acc_bal_info.byte0bit2,invalid_info.byte0bit2,sizeof(acc_bal_info.byte0bit2)))
                {
                    memcpy(data, acc_bal_info.byte0bit2,
                        EPGE_NV_AB_BYTE0BIT2_SIZE);
                    *length =EPGE_NV_AB_BYTE0BIT2_SIZE;
                    status = OK;
                }
                break;
            case 3:
                if (memcmp(acc_bal_info.byte0bit3,invalid_info.byte0bit3,sizeof(acc_bal_info.byte0bit3)))
                {
                    memcpy(data, acc_bal_info.byte0bit3,
                        EPGE_NV_AB_BYTE0BIT3_SIZE);
                    *length =EPGE_NV_AB_BYTE0BIT3_SIZE;
                    status = OK;
                }
                break;
            case 4:
                if (memcmp(acc_bal_info.byte0bit4,invalid_info.byte0bit4,sizeof(acc_bal_info.byte0bit4)))
                {
                    memcpy(data, acc_bal_info.byte0bit4,
                        EPGE_NV_AB_BYTE0BIT4_SIZE);
                    *length =EPGE_NV_AB_BYTE0BIT4_SIZE;
                    status = OK;
                }
                break;
            case 5:
                if (memcmp(acc_bal_info.byte0bit5,invalid_info.byte0bit5,sizeof(acc_bal_info.byte0bit5)))
                {
                    memcpy(data, acc_bal_info.byte0bit5,
                        EPGE_NV_AB_BYTE0BIT5_SIZE);
                    *length =EPGE_NV_AB_BYTE0BIT5_SIZE;
                    status = OK;
                }
                break;
            case 6:
                if (memcmp(acc_bal_info.byte0bit6,invalid_info.byte0bit6,sizeof(acc_bal_info.byte0bit6)))
                {
                    memcpy(data, acc_bal_info.byte0bit6,
                        EPGE_NV_AB_BYTE0BIT6_SIZE);
                    *length =EPGE_NV_AB_BYTE0BIT6_SIZE;
                    status = OK;
                }
                break;
            case 7:
                if (memcmp(acc_bal_info.byte0bit7,invalid_info.byte0bit7,sizeof(acc_bal_info.byte0bit7)))
                {
                    memcpy(data, acc_bal_info.byte0bit7,
                        EPGE_NV_AB_BYTE0BIT7_SIZE);
                    *length =EPGE_NV_AB_BYTE0BIT7_SIZE;
                    status = OK;
                }
                break;
            default:
                status = NOT_OK;
                break;
            }
            break;
        }
        case 1:
        {
            switch (bit_num)
            {
            case 0:
                if (memcmp(acc_bal_info.byte1bit0,invalid_info.byte1bit0,sizeof(acc_bal_info.byte1bit0)))
                {
                    memcpy(data, acc_bal_info.byte1bit0,
                        EPGE_NV_AB_BYTE1BIT0_SIZE);
                    *length =EPGE_NV_AB_BYTE1BIT0_SIZE;
                    status = OK;
                }
                break;
            case 1:
                if (memcmp(acc_bal_info.byte1bit1,invalid_info.byte1bit1,sizeof(acc_bal_info.byte1bit1)))
                {
                    memcpy(data, acc_bal_info.byte1bit1,
                        EPGE_NV_AB_BYTE1BIT1_SIZE);
                    *length =EPGE_NV_AB_BYTE1BIT1_SIZE;
                    status = OK;
                }
                break;
            case 2:
                if (memcmp(acc_bal_info.byte1bit2,invalid_info.byte1bit2,sizeof(acc_bal_info.byte1bit2)))
                {
                    memcpy(data, acc_bal_info.byte1bit2,
                        EPGE_NV_AB_BYTE1BIT2_SIZE);
                    *length =EPGE_NV_AB_BYTE1BIT2_SIZE;
                    status = OK;
                }
                break;
            case 3:
                if (memcmp(acc_bal_info.byte1bit3,invalid_info.byte1bit3,sizeof(acc_bal_info.byte1bit3)))
                {
                    memcpy(data, acc_bal_info.byte1bit3,
                        EPGE_NV_AB_BYTE1BIT3_SIZE);
                    *length =EPGE_NV_AB_BYTE1BIT3_SIZE;
                    status = OK;
                }
                break;
            case 4:
                if (memcmp(acc_bal_info.byte1bit4,invalid_info.byte1bit4,sizeof(acc_bal_info.byte1bit4)))
                {
                    memcpy(data, acc_bal_info.byte1bit4,
                        EPGE_NV_AB_BYTE1BIT4_SIZE);
                    *length =EPGE_NV_AB_BYTE1BIT4_SIZE;
                    status = OK;
                }
                break;
            case 5:
                if (memcmp(acc_bal_info.byte1bit5,invalid_info.byte1bit5,sizeof(acc_bal_info.byte1bit5)))
                {
                        memcpy(data, acc_bal_info.byte1bit5,
                        EPGE_NV_AB_BYTE1BIT5_SIZE);
                    *length =EPGE_NV_AB_BYTE1BIT5_SIZE;
                    status = OK;
                }
                break;
            case 6:
                if (memcmp(acc_bal_info.byte1bit6,invalid_info.byte1bit6,sizeof(acc_bal_info.byte1bit6)))
                {
                    memcpy(data, acc_bal_info.byte1bit6,
                        EPGE_NV_AB_BYTE1BIT6_SIZE);
                    *length =EPGE_NV_AB_BYTE1BIT6_SIZE;
                    status = OK;
                }
                break;
            case 7:
                if (memcmp(acc_bal_info.byte1bit7,invalid_info.byte1bit7,sizeof(acc_bal_info.byte1bit7)))
                {
                    memcpy(data, acc_bal_info.byte1bit7,(acc_bal_info.byte1bit7[0]+1));
                    *length = acc_bal_info.byte1bit7[0]+1;
                    status = OK;
                }
                break;
             default:
                status = NOT_OK;
            }
            break;
        }
        default:
            status = NOT_OK;
            break;
        }
    }
#endif
    EPGE_DBG(("ENGAPIVideoguardGetAccountBalanceData status[%d]",status));
    EPGE_EXIT_DBG(("ENGAPIVideoguardGetAccountBalanceData"));
    return status;
}

STATUS ENGAPIVideoguardGetAccountBalanceInfo(
    _out_ ACCOUNT_BALANCE_INFO *account_balance_info)
{
    STATUS status = NOT_OK;
    NVRAM_ACCOUNT_BALANCE_INFO nv_balance_info = {0};
    CLIENT_CURRENCY_CODE client_currency_code = {{0}};
#if EPGE_NV_ENABLE_ACCOUNT_BALANCE_EX
    STORAGE_ACCOUNT_BALANCE_INFO_EX acc_bal_info ={{0}};
    STORAGE_ACCOUNT_BALANCE_INFO_EX invalid_bal_info = {{0xFF}};
#endif
    NDS_TIME nds_time = {0};
    ULONG calculated_balance = 0;

    EPGE_ENTRY_DBG(("ENGAPIVideoguardGetAccountBalanceInfo"));
    if (account_balance_info == NULL)
    {
        return status;
    }
#if EPGE_NV_ENABLE_ACCOUNT_BALANCE_EX
    /* The New interface for getting the account balance should be used.
       Allowing the object creation.*/
    if (APPBASE_IsValidSystemTimeAvailable())
    {
        status = STORAGE_GetAccountBalanceInfoEx(&acc_bal_info);
        if (status == OK)
        {
            memset(&invalid_bal_info,0xff,sizeof(STORAGE_ACCOUNT_BALANCE_INFO_EX));
            if (memcmp(&acc_bal_info,&invalid_bal_info,sizeof(STORAGE_ACCOUNT_BALANCE_INFO_EX))==0)
            {
               status = NOT_OK;
            }
        }
    }
#else
    status = STORAGE_GetAccountBalanceInfo(&nv_balance_info);
    EPGE_DBG(("ENGAPIVideoguardGetAccountBalanceInfo: "
        "STORAGE_GetAccountBalanceInfo: status[%d]",status));

    if (status == OK)
    {
        /* Copy the information from NVRAM if any of the info is received from HE */
        if (VALIDATE_ACCOUNT_BALANCE_DATA(nv_balance_info.balance_generation_date) ||
            VALIDATE_ACCOUNT_BALANCE_DATA(nv_balance_info.daily_burn_rate) ||
            VALIDATE_ACCOUNT_BALANCE_DATA(nv_balance_info.monthly_rent) ||
            VALIDATE_ACCOUNT_BALANCE_DATA(nv_balance_info.next_recharge_date) ||
            VALIDATE_ACCOUNT_BALANCE_DATA(nv_balance_info.original_balance) ||
            VALIDATE_ACCOUNT_BALANCE_DATA(nv_balance_info.previous_recharge_amount) ||
            VALIDATE_ACCOUNT_BALANCE_DATA(nv_balance_info.previous_recharge_date))
        {
            account_balance_info->balance_generation_date = nv_balance_info.balance_generation_date;
            account_balance_info->daily_burn_rate = nv_balance_info.daily_burn_rate;
            account_balance_info->monthly_rent = nv_balance_info.monthly_rent;
            account_balance_info->next_recharge_date = nv_balance_info.next_recharge_date;
            account_balance_info->original_balance = nv_balance_info.original_balance;
            account_balance_info->previous_recharge_amount = nv_balance_info.previous_recharge_amount;
            account_balance_info->previous_recharge_date = nv_balance_info.previous_recharge_date;

            /* Calcualte the cuurent account balance(in MJD)
             * CAB = (OAB -Â (No. of days that have passed since the date of
             *          accountbalance generation) * Daily Burn Rate)
             */
            if (APPBASE_IsValidSystemTimeAvailable())
            {
                /* Process if all of the below info are VALID */
                if (VALIDATE_ACCOUNT_BALANCE_DATA(account_balance_info->original_balance) &&
                    VALIDATE_ACCOUNT_BALANCE_DATA(account_balance_info->balance_generation_date) &&
                    VALIDATE_ACCOUNT_BALANCE_DATA(account_balance_info->daily_burn_rate))
                {
                    TIMEUTIL_GetUtcNdsCurrentTime(&nds_time);

                    /* current date should be greater than balance generation date */
                    if (nds_time.mjd > account_balance_info->balance_generation_date)
                    {
                        calculated_balance = (nds_time.mjd -account_balance_info->balance_generation_date) *
                            account_balance_info->daily_burn_rate;
                    }

                    /* Return the current balance as zero on below scenarios,
                     * - Next recharge date has expired(compared with current
                     *      date).
                     * - Wrong data received from HE. i.e., Original balance is
                     *      lesser than the calculated balance amount.
                     */
                    if ((nds_time.mjd <= account_balance_info->next_recharge_date) &&
                        (calculated_balance < account_balance_info->original_balance))
                    {
                        account_balance_info->current_balance =
                            account_balance_info->original_balance - calculated_balance;
                    }
                    else
                    {
                        account_balance_info->current_balance = 0;
                        EPGE_DBG(("ENGAPIVideoguardGetAccountBalanceInfo: "
                                "Expired/wrong data from EMM"));
                    }
                }
                else
                {
                    EPGE_DBG(("ENGAPIVideoguardGetAccountBalanceInfo: "
                                "Main Information not available from NVRAM"));
                    account_balance_info->current_balance = INVALID_ACCOUNT_BALANCE_DATA;
                }
            }
            else
            {
                EPGE_DBG(("ENGAPIVideoguardGetAccountBalanceInfo: Time not available"));
                status = NOT_OK;
            }
        }
        else
        {
            EPGE_DBG(("ENGAPIVideoguardGetAccountBalanceInfo: "
                        "Information not available from NVRAM"));
            status = NOT_OK;
        }
        memset(account_balance_info->currency_code, 0, CURRENCY_CODE_STR_LEN);
        if (OK == CLIENT_GetDefaultCurrencyCode(&client_currency_code))
        {
            memcpy(account_balance_info->currency_code,client_currency_code.currency,CURRENCY_CODE_STR_LEN);
        }
    }
#endif
    EPGE_DBG(("ENGAPIVideoguardGetAccountBalanceInfo status[%d]",status));
    EPGE_EXIT_DBG(("ENGAPIVideoguardGetAccountBalanceInfo"));
    return status;
}
#endif /* FEATURE_ACCOUNT_BALANCE */

ULONG ENGAPIVideoguardGetSubscriberId (void)
{
    return f_current_videguard_ca_data.card_config_ex.card_config.card_config_type1.subscriber_id;
}

#ifdef FEATURE_PROXIMITY_SUPPORT
PROXIMITY_CONFIG_STATE ENGAPIVideoguardGetProximityControlState (void)
{
    return f_current_videguard_ca_data.proximity_state.pxm_state;
}
#endif

/* Wrapper for TMS Settings: Get the smart card number */
STATUS ENGAPIVideoguardGetSmartCardNumber(_out_ ULONG* card_id)
{
    return VIDEOGUARD_GetSmartCardID(card_id);
}

STATUS ENGAPIVideoguardGetSmartCardIDCheckDigit(_out_ UBYTE* card_id_checkdigit)
{
    return VIDEOGUARD_GetSmartCardIDCheckDigit(card_id_checkdigit);
}

/* Wrapper for VWS JSPA: Get the smart card authorisation status*/
STATUS ENGAPIVideoguardGetCardAuthorisationStatus(_out_ UBYTE* card_authorised)
{
    return VIDEOGUARD_GetCardAuthorisationStatus(card_authorised);
}

/* Wrapper for VWS JSPA: Get the CA region data*/
STATUS ENGAPIVideoguardGetCARegionData(_in_ UBYTE region_block_index, _out_ UBYTE **region_data)
{
    return VIDEOGUARD_GetCARegionData(region_block_index, region_data);
}

STATUS ENGAPIVideoguardSetLowBalanceBmailAsRead(void)
{
    STATUS status = ERROR;
    NVRAM_LOW_BALANCE_INFO low_balance_info = {0};

    EPGE_ENTRY_DBG(("ENGAPIVideoguardSetLowBalanceBmailAsRead "));

    status =  STORAGE_GetLowBalanceInfo(&low_balance_info);
    if (status == OK)
    {
        low_balance_info.bmail_read_status = TRUE;
        status = STORAGE_PutLowBalanceInfo(&low_balance_info);
    }
    EPGE_DBG(("ENGAPIVideoguardSetLowBalanceBmailAsRead status[%d]", status));

    EPGE_EXIT_DBG(("ENGAPIVideoguardSetLowBalanceBmailAsRead "));

    return status;
}

STATUS ENGAPIVideoguardGetLowBalanceBmailReadStatus(BOOLEAN *bmail_status)
{
    STATUS status = ERROR;
    NVRAM_LOW_BALANCE_INFO low_balance_info = {0};

    EPGE_ENTRY_DBG(("ENGAPIVideoguardGetLowBalanceBmailReadStatus "));

    if(bmail_status != NULL)
    {
        status =  STORAGE_GetLowBalanceInfo(&low_balance_info);
        if (status == OK)
        {
            *bmail_status = (BOOLEAN) low_balance_info.bmail_read_status;

            EPGE_DBG(("ENGAPIVideoguardGetLowBalanceBmailReadStatus: bmail read status [%d]",
                            *bmail_status));
        }
    }

    EPGE_DBG(("ENGAPIVideoguardGetLowBalanceBmailReadStatus status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIVideoguardGetLowBalanceBmailReadStatus "));

    return status;
}

/* Get the Unknwon CA System ID's*/
static STATUS
    GetUnknownCASystemId(_in_ USHORT context_index, _out_ USHORT* ca_system_id, _out_ USHORT* num_of_unknown_ca_sys_id)
    {
        STATUS      status = ERROR;

        EPGE_ENTRY_DBG(("GetUnknownCASystemId"));

        if(num_of_unknown_ca_sys_id != NULL && ca_system_id!=NULL )
        {
            *num_of_unknown_ca_sys_id = f_current_videguard_ca_data.context_ca_data[context_index].ca_unknown_system_ids.no_of_unknown_CAsysID;
            if(*num_of_unknown_ca_sys_id > 0)
            {
                memcpy(ca_system_id,f_current_videguard_ca_data.context_ca_data[context_index].ca_unknown_system_ids.ca_system_id, APP_MAX_NUM_OF_UNKNOWN_CA_SYSTEM_ID);
                status = OK;
            }
            else
            {
                EPGE_ERROR_DBG(("GetUnknownCASystemId num_of_unknown_ca_sys_id is 0"));
            }
        }

        EPGE_DBG(("GetUnknownCASystemId : status = %d number_of_unknown_ca_sys_id=%d", status,*num_of_unknown_ca_sys_id));
        EPGE_EXIT_DBG(("GetUnknownCASystemId"));
        return status;
    }

STATUS ENGAPIVideoguardGetDRMAStatus(_out_ VGDRM_DRMA_STATUS *drma_status)
{
    STATUS status = ERROR;
    GCA_STATUS gca_status = GCA_OK;

    if (NULL == drma_status)
    {
        EPGE_ERROR_DBG(("ENGAPIVideoguardGetDRMAStatus: Invalid input"));
        return status;
    }
    gca_status = APIDRMGetDRMAStatus(drma_status);
    if (GCA_OK == gca_status)
    {
        status = OK;
    }
    EPGE_DBG(("ENGAPIVideoguardGetDRMAStatus: APIDRMGetDRMAStatus: gca_status: %X "
                "drma_status: 0x%X status: %X", gca_status, *drma_status, status));
    return status;
}

STATUS ENGAPIVideoGuardGetDRMDomainId(_out_ UBYTE *domain_id, _in_out_ USHORT *domain_id_len)
{
    STATUS status = ERROR;
    GCA_STATUS gca_status = GCA_OK;

    EPGE_ENTRY_DBG(("ENGAPIVideoGuardGetDRMDomainId"));

    if ((NULL == domain_id) || (NULL == domain_id_len))
    {
        EPGE_ERROR_DBG(("ENGAPIVideoGuardGetDRMDomainId: Invalid input"));
        return status;
    }

    gca_status = APIDRMGetDomainId(domain_id, domain_id_len);
    EPGE_DBG(("ENGAPIVideoGuardGetDRMDomainId: APIDRMGetDomainId: status[%d] "
            "domain_id[%s], domain_id_len[%d]", gca_status, domain_id, *domain_id_len));
    if ((GCA_OK == gca_status) && (*domain_id_len != 0))
    {
        status = OK;
    }
    EPGE_DBG(("ENGAPIVideoGuardGetDRMDomainId: status[%d]", status));

    EPGE_EXIT_DBG(("ENGAPIVideoGuardGetDRMDomainId"));
    return status;
}

void ENGAPIVideoGuardRegisterRtnUpdateHandler(_in_ RTNUpdateHandler handler)
{
    EPGE_ENTRY_DBG(("ENGAPIVideoGuardRegisterRtnUpdateHandler"));
    EPGE_DBG(("ENGAPIVideoGuardRegisterRtnUpdateHandler: Input - handler address = 0x%x", handler));
    f_notifyRTNUpdateHandler = handler;
    EPGE_EXIT_DBG(("ENGAPIVideoGuardRegisterRtnUpdateHandler"));
}

/* API to get the customer info and RTN from iVG
 * customer_id of size SUBSCRIBER_URI_MAX_LENGTH and rtn_string of size RTN_LENGTH
 */
STATUS ENGAPIVideoGuardGetCustomerInfo(_out_ UBYTE *customer_id, _out_ UBYTE *rtn_string)
{
    STATUS status = ERROR;
#ifdef FEATURE_IVG
    UBYTE app_id[APP_ID_DESCRIPTOR_LEN] = {0};
    UBYTE subscriber_uri[SUBSCRIBER_URI_MAX_LENGTH] = {0};
    UBYTE *sub_string = NULL;
    int ivg_status = IVG_STATUS_OK;
    int subscriber_uri_len = SUBSCRIBER_URI_MAX_LENGTH;

    EPGE_ENTRY_DBG(("ENGAPIVideoGuardGetCustomerInfo"));

    if ((NULL != customer_id) && (NULL != rtn_string))
    {
        FillAppId(app_id);

        ivg_status = iVG_GetUserProfileURI(app_id, NULL,
                        SUBSCRIBER_NAME_URI, &subscriber_uri_len, subscriber_uri);

        /* !!! Added temporarily to make the boxes go connected mode.
         * This will be reverted immediately once we have EMM available for all boxes.
         */
        if (ivg_status != IVG_STATUS_OK)
        {
            if (OK == CLIENT_GetDefaultSubscriberUri(subscriber_uri, subscriber_uri_len))
            {
                ivg_status = IVG_STATUS_OK;
                EPGE_DBG(("ENGAPIVideoGuardGetCustomerInfo: iVG_GetUserProfileURI overriden with "
                    "CLIENT_GetDefaultSubscriberUri: subscriber_uri %s", subscriber_uri));
            }
        }

        EPGE_DBG(("ENGAPIVideoGuardGetCustomerInfo: iVG_GetUserProfileURI returned "
                    "status %d subscriber_uri %s", ivg_status, subscriber_uri));
        if (ivg_status != IVG_STATUS_OK)
        {
            EPGE_ERROR_DBG(("ENGAPIVideoGuardGetCustomerInfo: iVG_GetUserProfileURI failed!!"));
        }
#ifdef SAFEC_LIB_SUPPORT
        else if (EOK != memcpy_s(rtn_string, (rsize_t)RTN_LENGTH, subscriber_uri, (rsize_t)RTN_LENGTH))
        {
            EPGE_ERROR_DBG(("ENGAPIVideoGuardGetCustomerInfo: memcpy_s failed  for RTN!!"));
        }
        else if (EOK != strstr_s((char *)subscriber_uri, (rsize_t)SUBSCRIBER_URI_MAX_LENGTH,
            (const char *)SUBSCRIBER_URI_DILIMIER, (rsize_t)SUBSCRIBER_URI_DILIMIER_LENGTH, (char **)&sub_string))
        {
            EPGE_ERROR_DBG(("ENGAPIVideoGuardGetCustomerInfo: strstr_s failed!!"));
        }
        else if (EOK != memcpy_s(customer_id, (rsize_t)SUBSCRIBER_URI_MAX_LENGTH, sub_string +
            SUBSCRIBER_URI_DILIMIER_LENGTH, (rsize_t)subscriber_uri_len - (RTN_LENGTH + SUBSCRIBER_URI_DILIMIER_LENGTH)))
        {
            EPGE_ERROR_DBG(("ENGAPIVideoGuardGetCustomerInfo: memcpy_s failed for Customer Id"));
        }
#endif /* SAFEC_LIB_SUPPORT */
        else
        {
#ifndef SAFEC_LIB_SUPPORT
            memcpy(rtn_string, subscriber_uri, RTN_LENGTH);
            sub_string = strstr(subscriber_uri, SUBSCRIBER_URI_DILIMIER);
            if (NULL != sub_string)
            {
                memcpy(customer_id,
                        (sub_string + SUBSCRIBER_URI_DILIMIER_LENGTH),
                        subscriber_uri_len - (RTN_LENGTH + SUBSCRIBER_URI_DILIMIER_LENGTH));
            }
#endif /* !SAFEC_LIB_SUPPORT */

            status = OK;
            EPGE_DBG(("ENGAPIVideoGuardGetCustomerInfo: customer_id[%s] rtn_string[%s]",
                customer_id, rtn_string));
        }
    }
    EPGE_EXIT_DBG(("ENGAPIVideoGuardGetCustomerInfo"));
#endif /* FEATURE_IVG */
    return status;
}

/*Get Card Problem*/
/******************************************************************************
*  Function    : ENGAPIGetCardProblemCAMsgNumber
*  Description :  Getting Card Problem using msg_number (Refer CARD_CA_MSG_MAP_TABLE_VALUE +
*                 For mapping from card_status to msg_number)
*                 Example: CA_CARD_REMOVED => APP_CA_MSG_INSERT_CARD
*  Parameters  : msg_number = msg_number is card_status converted to msg_number
*                got from f_card_ca_msg_map_table[table_index]).msg_number variable
*  Returns     : STATUS - OK if successful, ERROR otherwise
*****************************************************************************/
STATUS  ENGAPIGetCardProblemCAMsgNumber(_out_ ULONG *msg_number)
{

    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIGetCardProblemCAMsgNumber"));

    if (msg_number != NULL)
    {
        status  =  GetCardProblemCAMsgNumber(msg_number);
    }

    EPGE_EXIT_DBG(("ENGAPIGetCardProblemCAMsgNumber Exit  status:%d  msg_number:0x%lx", status,*msg_number));

    return status;
}


/****************Functions Internal To AppEngine ******************************/

/* Entry point for Cumulative spending Balance auto reset. This will be called when TDT is acquired */
STATUS VIDEOGUARD_CheckAndUpdateCSB(void)
{
    STATUS status = ERROR;
    NDS_TIME nds_time = {0};
    STORAGE_PPV_CONFIGURATION ppv_config = {0};

    EPGE_ENTRY_DBG(("VIDEOGUARD_CheckAndUpdateCSB"));

    /* If reset frequency is zero EPGE should not do auto reset. Only manual reset of CSB
    will be happening*/
    if ((CLIENT_GetCSBResetFrequency() > 0) && (!TIMEUTIL_IsTimerRunning(&f_csb_reset_timer_info)))
    {
        status = STORAGE_GetPPVConfiguration(&ppv_config);
        EPGE_DBG(("VIDEOGUARD_CheckAndUpdateCSB: STORAGE_GetPPVConfiguration: status[%d]",
                     status));

        if (status == OK)
        {
            TIMEUTIL_GetUtcNdsCurrentTime(&nds_time);
            EPGE_DBG(("VIDEOGUARD_CheckAndUpdateCSB: reset_date: %d nds_time.mjd:%d",
                         ppv_config.next_csb_reset_date, nds_time.mjd));

            /*
             * Reset the CSB in the below condition,
             * 1. During first time bootup or when NVRAM is corrupted
             * 2. If next reset date of CSB is reached or expired
             *
             * Otherwise Restart the timer for resetting CSB
             */

            /* During fresh bootup or when CSB reset date has reached EPGE need to reset the CSB */
            if ((ppv_config.next_csb_reset_date == INVALID_CSB_RESET_DATE)||
                (ppv_config.next_csb_reset_date <= nds_time.mjd))
            {
                EPGE_DBG(("VIDEOGUARD_CheckAndUpdateCSB: Reset CSB"));
                status = ResetCSBAndUpdateNvram();
            }
            else
            {
                EPGE_DBG(("VIDEOGUARD_CheckAndUpdateCSB: Reset time not reached"));

                /* Calculate the timer duration for next CSB reset date and start the timer*/
                status = StartCSBResetTimer(
                   (ppv_config.next_csb_reset_date - nds_time.mjd)*NUM_SECONDS_IN_A_DAY);
            }

        }
    }

    EPGE_EXIT_DBG(("VIDEOGUARD_CheckAndUpdateCSB"));

    return status;
}

/* Initializer for videoguard module. Initializes the CA Messages priority table */
void
    VIDEOGUARD_Init()
{
    USHORT          size            = APP_CA_MSG_MAP_TABLE_SIZE;
    EPGE_ENTRY_DBG(("VIDEOGUARD_Init"));

    f_current_videguard_ca_data.card_status.card_status = CA_CARD_READY;
#ifdef FEATURE_DRM_SUPPORT
    f_current_videguard_ca_data.drm_sac_status.sac_status.sac_error_type = VGDRM_SAC_STATUS_OK;

    RegisterForDRMActiveServiceUpdate();
#endif
    SetVideguardDataToLPS();

    UpdateContextID();

    CLIENT_GetCAMessagePriorityTable(f_app_ca_msg_map_table, &size);

    f_app_ca_msg_map_table_size = size;
    CheckforBouquetID();

#ifdef FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT
      /* register with xdebug */
      VIDEOGUARD_RegisterForXDebug();
#endif
#ifdef FEATURE_EPG_COLOURING
    VIDEOGUARD_GetCaPersonalBits();
#endif  /*FEATURE_EPG_COLOURING */

#ifdef FEATURE_SKIP_CHANNEL_BY_CARDBIT
/*During Initialisation, blindly update the skip region block, no need to check against anything. Hence passing FALSE */
    VIDEOGUARD_CheckAndUpdateSkipRegionBlock(FALSE);
#endif



#ifdef EPGENGINE_CONFIG_PDL_IPPV_PURCHASE_WHEN_PLAYABLE
    PURCHASE_InitialisePDLSilentPurchaseInfo();
#endif /* EPGENGINE_CONFIG_PDL_IPPV_PURCHASE_WHEN_PLAYABLE */

    memset((void *)&f_request_locator_table, 0, (MAX_NUM_OF_REQUESTS * sizeof(REQUEST_TABLE)));

    /* initializing region id to invalid value */
    f_current_videguard_ca_data.ca_region_config.region_code = INVALID_REGION_ID;

    /*initializing info byte to invalid */
    f_current_videguard_ca_data.info_byte = INVALID_INFO_BYTE;

#ifdef FEATURE_IP_CMDC_CLIENT
    /* Setting STB Properties for CMDC logging */
    SetSTBProperties();
#endif

   /* Monitor for NP (Named Parameter) value changes */
#ifdef FEATURE_IVG
    MonitorNPChange();
#endif /* FEATURE_IVG */

#ifdef ENABLE_VSTB_PROFILE
    /* Application is disabling the AV if card is not authorized */
    f_current_videguard_ca_data.card_authorised = TRUE;
    EPGE_DBG(("VIDEOGUARD_Init: Keeping card_authorised as TRUE by default for vSTB"));
#endif /* ENABLE_VSTB_PROFILE */

    EPGE_EXIT_DBG(("VIDEOGUARD_Init"));
}



void
    VIDEOGUARD_RegisterForXDebug()
    {
        EPGE_ENTRY_DBG(("VIDEOGUARD_RegisterForXDebug"));
        APPDebugRegisterCompXDebug("VDGD:EPGE",&g_vdgd_comp_id);
        EPGE_EXIT_DBG(("VIDEOGUARD_RegisterForXDebug"));
    }

/*
    Set the state of blocking i.e., the variable f_current_channel_blocked. This
    function should be used by blocked.c to set an appropriate value, so that
    this value is updated at all times.
 */
STATUS VIDEOGUARD_SetBlockedStatus(_in_ TAG private_data, _in_ BOOLEAN blocked)
{
    USHORT context_index=  0;
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("VIDEOGUARD_SetBlockedStatus"));
    EPGE_DBG(("VIDEOGUARD_SetBlockedStatus. Input - Blocked = %d", blocked));
        if (OK == GetIndexFromContextID((CONTEXT_ID)(ULONG)private_data, &context_index))
        {
            f_current_channel_blocked[context_index] = blocked;
            status = OK;
        }
    EPGE_EXIT_DBG(("VIDEOGUARD_SetBlockedStatus"));
    return status;
}

/*
    Get the state of blocking i.e., the variable f_current_channel_blocked. This
    function can be used to get the blocked status of current service.
 */
BOOLEAN VIDEOGUARD_GetBlockedStatus(_in_ CONTEXT_ID context_id)
{
    USHORT context_index = 0;
    BOOLEAN blocked_status = FALSE;

    EPGE_ENTRY_DBG(("VIDEOGUARD_GetBlockedStatus"));
    EPGE_EXIT_DBG(("VIDEOGUARD_GetBlockedStatus"));
    if ((OK == GetIndexFromContextID(context_id, &context_index)) && (context_index < EPGE_MAX_NUMBER_OF_CONTEXTS))
    {
        blocked_status = f_current_channel_blocked[context_index];
    }
    return blocked_status;
}

#ifdef FEATURE_HDMI_ENABLER
/* Read the HDMI Service Authorized Bit from Smart Card */
BOOLEAN VIDEOGUARD_ReadHDMIServiceAuthorizedBit(void)
{
    STATUS          status = ERROR;
    BOOLEAN         hdmi_service_authorized_bit = TRUE;
    UBYTE           region_block_count = 0;
    USHORT          start_pos;
    UBYTE           region_block_size;
    UBYTE           *region_data_block = 0;
    UBYTE           f_region_data_block[CARD_PERSONAL_AREA_B_SIZE] = {0};

    EPGE_ENTRY_DBG(("VIDEOGUARD_ReadHDMIServiceAuthorizedBit"));
    EPGE_DBG(("Calling APICaRegionGetProperties"));
    status = APICaRegionGetProperties(&region_block_count, &region_block_size);
    EPGE_DBG(("VIDEOGUARD_ReadHDMIServiceAuthorizedBit[APICaRegionGetProperties _out_ Status [= %d], \
                        _out_ count [ = %d], _out_  size [ = %d] ]", status, region_block_count, \
                        region_block_size));
    if(OK == status)
    {
        if (region_block_size > 0)
        {
            region_data_block = f_region_data_block;
        }

        EPGE_DBG(("Calling APICaRegionBlockRead with param: index = %d", \
                        CARD_PERSONAL_AREA_B));
        status = APICaRegionBlockRead(CARD_PERSONAL_AREA_B, region_data_block);
        EPGE_DBG(("APICaRegionBlockRead returned. _out_ Status [= %d] ", status));
        if(status == OK)
        {
            start_pos = CLIENT_GetHDMIEServiceAuthorizedBitPos();
            region_data_block += (start_pos/8);
            start_pos = start_pos % 8;
            hdmi_service_authorized_bit = (((*region_data_block) & (1 << (start_pos))) >> (start_pos));
        }
    }

    EPGE_DBG(("VIDEOGUARD_ReadHDMIServiceAuthorizedBit: HDMI Bit [= %d]",hdmi_service_authorized_bit));
    EPGE_EXIT_DBG(("VIDEOGUARD_ReadHDMIServiceAuthorizedBit"));
    return hdmi_service_authorized_bit;
}

/* Get the staus of the HDMI Service */
BOOLEAN
    VIDEOGUARD_IsEnableHDMIService(void)
    {
        BOOLEAN is_enable_hdmi_service = FALSE;

        EPGE_ENTRY_DBG(("VIDEOGUARD_IsEnableHDMIService"));

        if(f_hdmi_service_authorized_data.isHDMIServiceAuthorised \
            && f_hdmi_service_authorized_data.isHDMIHotPlug)
        {
            is_enable_hdmi_service = TRUE;
        }

        EPGE_EXIT_DBG(("VIDEOGUARD_IsEnableHDMIService"));

        return(is_enable_hdmi_service);
    }

/* Set the HDMI Service Status */
void
    VIDEOGUARD_UpdateHDMIServiceAuthorizedStatus(_in_ BOOLEAN hdmi_service_authorized_status)
    {
        EPGE_ENTRY_DBG(("VIDEOGUARD_UpdateHDMIServiceAuthorizedStatus"));

        f_hdmi_service_authorized_data.isHDMIServiceAuthorised = hdmi_service_authorized_status;

        EPGE_EXIT_DBG(("VIDEOGUARD_UpdateHDMIServiceAuthorizedStatus"));
    }

/* Get the staus of the HDMI Hot Plug */
BOOLEAN
    VIDEOGUARD_IsHDMIHotPlug(void)
    {
        BOOLEAN is_hdmi_hot_plug = FALSE;

        EPGE_ENTRY_DBG(("VIDEOGUARD_IsHDMIHotPlug"));

        is_hdmi_hot_plug = f_hdmi_service_authorized_data.isHDMIHotPlug;

        EPGE_EXIT_DBG(("VIDEOGUARD_IsHDMIHotPlug"));

        return(is_hdmi_hot_plug);
    }

/* Set The HDMIT Hot Plug Status */
void
    VIDEOGUARD_UpdateHDMIHotPlugStatus(_in_ BOOLEAN hdmi_hotplug_status)
    {
        EPGE_ENTRY_DBG(("VIDEOGUARD_UpdateHDMIHotPlugStatus"));

        f_hdmi_service_authorized_data.isHDMIHotPlug = hdmi_hotplug_status;

        EPGE_EXIT_DBG(("VIDEOGUARD_UpdateHDMIHotPlugStatus"));
    }

#endif /* FEATURE_HDMI_ENABLER */

static STATUS HandleCAStatus_CA_NEW_PMT_UPDATE(_in_ PL_CA_NEW_PMT_UPDATE * payload)
{
    STATUS status = ERROR;
    STREAM_TYPE stream_type = STREAM_TYPE_NONE;
    PL_PARENTAL_EVENT parental_payload = {(PARENTAL_EVENT)0,{0}};
    XCONNECTION  xconnection = XCONNECTION_INVALID;
    CONTEXT_ID context_id = CONTEXT_ID_INVALID;

    EPGE_DBG(("HandleCAStatus_CA_NEW_PMT_UPDATE: Input Payload - XCONN =%d Serv Ref: Service id = %d, \
        TS id = %d, NW id = %d", (XCONNECTION)payload->xconnection, payload->event_ref.event_id, \
        payload->event_ref.service_id, payload->event_ref.transport_stream_id, \
        payload->event_ref.original_network_id));

    ENGAPIStreamStateGetCurrentDecoderInfo(&xconnection, &stream_type);
    EPGE_DBG(("HandleCAStatus_CA_NEW_PMT_UPDATE  Current decoding XCONN=%d Stream Type=%d ",
                xconnection, stream_type));

    if(xconnection == (XCONNECTION)payload->xconnection)
    {
        if(stream_type == STREAM_TYPE_LIVE || stream_type == STREAM_TYPE_PLAYBACK)
        {
            if (OK == APIGetContextIDbyXConnection(xconnection, &context_id))
            {
                parental_payload.event = PARENTAL_EVENT_NEW_PMT_UPDATE;

                parental_payload.evt_ref.loc.srv_ref.original_network_id = payload->event_ref.original_network_id;
                parental_payload.evt_ref.loc.srv_ref.transport_stream_id = payload->event_ref.transport_stream_id;
                parental_payload.evt_ref.loc.srv_ref.service_id = payload->event_ref.service_id;
                parental_payload.evt_ref.loc_type = LOCATOR_TYPE_DVB_SERVICE;
                parental_payload.private_data = (TAG)(ULONG)context_id;

                status = VIDEOGUARD_HandleParentalRatingEvent(&parental_payload);

#if defined (ENABLE_FP_MONITORING) && !defined (ENABLE_VG_SESSION_SUPPORT)
                /* Handle PMT update for FP monitoring using event-based architecture */
                FPMONITOR_HandleEvent(FP_MONITOR_EVENT_PMT_UPDATE, NULL);
#endif
            }
        }
    }
    return status;
}

BOOLEAN VIDEOGUARD_IsCurrentServiceScrambled(void)
{
    ULONG scrambledStreams = 0x00;
    GCA_STATUS ca_status = GCA_UNSPECIFIED;
    BOOLEAN  is_scrambled = FALSE;
    CONTEXT_ID context_id = CONTEXT_ID_INVALID;
    XCONNECTION xconnection;

    if (OK == ENGAPIContextGetPrimaryContextID(&context_id))
    {
        ENGAPIStreamStateGetCurrentDecoderInfoEx(context_id, &xconnection, NULL);
        ca_status = APICaIsCurrentServiceScrambledEx(&scrambledStreams, (TAG)xconnection);
    }
    if(ca_status == GCA_OK && scrambledStreams > 0)
    {
        is_scrambled = TRUE;
    }
    EPGE_DBG(("VIDEOGUARD_IsCurrentServiceScrambled  APICaIsCurrentServiceScrambled() \
            Status = [%d] ScrambledStreams = [%d]",ca_status, scrambledStreams ));
    return is_scrambled;
}

STATUS  VIDEOGUARD_GetCardErrorStatus(_out_ VIDEOGUARD_CARD_ERR_STATE *card_err_status)
{
    GCA_STATUS gca_status = GCA_UNSPECIFIED;
    UBYTE card_status = CA_CARD_REMOVED;
    BOOLEAN is_paired = FALSE;
    ULONG scrambled_streams = 0x00;
    XCONNECTION xconnection;

    EPGE_ENTRY_DBG(("VIDEOGUARD_GetCardErrorStatus"));

    ENGAPIStreamStateGetCurrentDecoderInfo(&xconnection, NULL);
    gca_status = APICaIsCurrentServiceScrambledEx(&scrambled_streams, (TAG)xconnection) ;
    EPGE_DBG(("VIDEOGUARD_GetCardErrorStatus: APICaIsCurrentServiceScrambled() status [%d] scrambled_streams [%d]",
                    gca_status, scrambled_streams));

    if ((gca_status == GCA_OK) && (scrambled_streams != 0))
    {
        ENGAPIVideoguardGetCardStatus(&card_status);

        if (card_status == CA_CARD_READY)
        {
            ENGAPIVideoguardGetSmartCardPairedStatus(&is_paired);
            if (is_paired == TRUE)
            {
                if (VIDEOGUARD_GetXTVCapabilityStatus() == FALSE)
                {
                    *card_err_status = VIDEOGUARD_CARD_ERR_STATE_XTV_NOT_SUPPORTED;
                    EPGE_ERROR_DBG(("VIDEOGUARD_GetCardErrorStatus: VIDEOGUARD_CARD_ERR_STATE_XTV_NOT_SUPPORTED"));
                }
            }
            else
            {
                *card_err_status = VIDEOGUARD_CARD_ERR_STATE_NOT_PAIRED;
                EPGE_ERROR_DBG((" VIDEOGUARD_GetCardErrorStatus : VIDEOGUARD_CARD_ERR_STATE_NOT_PAIRED "));
            }
        }
        else
        {
            *card_err_status = VIDEOGUARD_CARD_ERR_STATE_NOT_INSERTED;
            EPGE_ERROR_DBG(("VIDEOGUARD_GetCardErrorStatus : VIDEOGUARD_CARD_ERR_STATE_NOT_INSERTED"));
        }
    }

    EPGE_DBG((" VIDEOGUARD_GetCardErrorStatus: card_err_status [%d] ", *card_err_status));
    EPGE_EXIT_DBG(("VIDEOGUARD_GetCardErrorStatus"));
    return OK;
}

static STATUS  VIDEOGUARD_GetCASystemStatus(_out_ VIDEOGUARD_CARD_ERR_STATE *card_err_status)
{
    UBYTE card_status = CA_CARD_REMOVED;
    BOOLEAN is_paired = FALSE;

    EPGE_ENTRY_DBG(("VIDEOGUARD_GetCardErrorStatus"));

    ENGAPIVideoguardGetCardStatus(&card_status);

    if (card_status == CA_CARD_READY)
    {
        ENGAPIVideoguardGetSmartCardPairedStatus(&is_paired);
        if (is_paired == TRUE)
        {
            if (VIDEOGUARD_GetXTVCapabilityStatus() == FALSE)
            {
                *card_err_status = VIDEOGUARD_CARD_ERR_STATE_XTV_NOT_SUPPORTED;
                EPGE_ERROR_DBG(("VIDEOGUARD_GetCardErrorStatus: VIDEOGUARD_CARD_ERR_STATE_XTV_NOT_SUPPORTED"));
            }
        }
        else
        {
            *card_err_status = VIDEOGUARD_CARD_ERR_STATE_NOT_PAIRED;
            EPGE_ERROR_DBG((" VIDEOGUARD_GetCardErrorStatus : VIDEOGUARD_CARD_ERR_STATE_NOT_PAIRED "));
        }
    }
    else
    {
        *card_err_status = VIDEOGUARD_CARD_ERR_STATE_NOT_INSERTED;
        EPGE_ERROR_DBG(("VIDEOGUARD_GetCardErrorStatus : VIDEOGUARD_CARD_ERR_STATE_NOT_INSERTED"));
    }

    EPGE_DBG((" VIDEOGUARD_GetCardErrorStatusEx: card_err_status [%d] ", *card_err_status));
    EPGE_EXIT_DBG(("VIDEOGUARD_GetCardErrorStatus"));
    return OK;
}

/* Main Handler for all the CA related events */
STATUS
    VIDEOGUARD_Handler (_in_ ULONG event, _in_ void* payload)
    {
        STATUS              status                  = OK            ;

        EPGE_ENTRY_DBG((" VIDEOGUARD Handler"));
        EPGE_DBG((" VIDEOGUARD Handler: event =  0x%X", event));

        status = HandleCAStatusEvents(event, payload, TRUE);

        EPGE_DBG((" VIDEOGUARD_HandlerStatus = %u", status));
        EPGE_EXIT_DBG((" VIDEOGUARD_HandlerStatus "));
        return status;
    }

#ifdef FEATURE_ENABLE_QR_CODE_SUPPORT
static STATUS HandleQRCodeResponseEvent(_in_ void *payload)
{
    STATUS status = OK;
    BITMAP_IMAGE *bm_image = NULL;
    DavinciCanvas *native_canvas = NULL;
    PL_APP_QR_CODE_MSG *response_payload = payload;

    if (NULL != response_payload)
    {
        bm_image = (BITMAP_IMAGE *)response_payload->buffer;

        if (NULL != bm_image)
        {
            /* Create native canvas */
            if (OK == response_payload->ret_status)
            {
                status = APIDavinci_CreateCanvasFromImageData((UBYTE *)"DYNAMIC_MEMORY",
                    (UBYTE *)bm_image, MAX_SIZE_OF_QR_CODE_BM_DATA, &native_canvas);

                if (OK != status)
                {
                    /* canvas creation failed, set qr code response status as ERROR */

                    response_payload->ret_status = ERROR;
                }
                EPGE_DBG(("HandleQRCodeResponseEvent: APIDavinci_CreateCanvasFromImageData: status = %d",status));
            }

            /* Free Bitmap Image memory */
            FreeBMImage(bm_image);

            if (NULL != NotifyQRCodeResponseHandler)
            {
                EPGE_DBG(("HandleQRCodeResponseEvent: NotifyQRCodeResponseHandler"));
                NotifyQRCodeResponseHandler(response_payload->ret_status,
                    response_payload->req_type, (ULONG)native_canvas);
            }
            else
            {
                EPGE_DBG(("HandleQRCodeResponseEvent: NotifyQRCodeResponseHandler is not registered!!!"));
            }
        }
    }

    EPGE_DBG(("HandleQRCodeResponseEvent: status = %d",status));

    return status;
}
#endif /* FEATURE_ENABLE_QR_CODE_SUPPORT */

STATUS
    VIDEOGUARD_PropagateEvent (_in_ ULONG event, _in_ void* payload)
    {
        STATUS  status  = OK;

        EPGE_ENTRY_DBG((" VIDEOGUARD_PropagateEvent"));
        EPGE_DBG((" VIDEOGUARD_PropagateEvent: event =  0x%X", event));

        status = HandleCAStatusEvents(event, payload, FALSE);

        EPGE_DBG((" VIDEOGUARD_PropagateEventStatus = %u", status));
        EPGE_EXIT_DBG((" VIDEOGUARD_PropagateEventStatus "));

        return status;
    }

#ifdef FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS
void VIDEOGUARD_UpdateSkipChannelsBySubscriptionStatus()
{
    STATUS status = ERROR;
    UBYTE bit_index = 0;
    SKIP_CH_BY_SUBSCRIPTION_STATUS_CONFIG config = {0};

    EPGE_ENTRY_DBG(("VIDEOGUARD_UpdateSkipChannelsBySubscriptionStatus"));

    if(CLIENT_GetSkipChannelBySubscrptionStatusConfig(&config) == OK)
    {
        EPGE_DBG(("f_skip_channel_by_subscription_status_config.num_of_bits = %d",config.num_of_bits));

        for(bit_index= 0; bit_index < config.num_of_bits; bit_index++)
        {
            config.skip_ch_bit_info[bit_index].region_bit_value =
            VIDEOGUARD_IsCAPersonalBitSet(config.skip_ch_bit_info[bit_index].region_block_index, config.skip_ch_bit_info[bit_index].region_bit_location);
            EPGE_DBG(("config.skip_ch_bit_info[%d].region_block_index = %d",bit_index,config.skip_ch_bit_info[0].region_block_index));
            EPGE_DBG(("config.skip_ch_bit_info[%d].region_bit_location = %d",bit_index,config.skip_ch_bit_info[0].region_bit_location));
            EPGE_DBG(("config.skip_ch_bit_info[%d].region_bit_value = %d",bit_index,config.skip_ch_bit_info[0].region_bit_value));
        }

        if(f_skip_channel_by_subscription_status_config.num_of_bits > 0)
        {
            if(memcmp(&f_skip_channel_by_subscription_status_config,&config,sizeof(SKIP_CH_BY_SUBSCRIPTION_STATUS_CONFIG)))
            {
                memcpy(&f_skip_channel_by_subscription_status_config,&config,sizeof(SKIP_CH_BY_SUBSCRIPTION_STATUS_CONFIG));
                SDBM_API_UpdateSkipChannelsBySubscriptionStatus(SDBM_SKIP_CH_UPDATE_REASON_CARD_BIT_CHANGE);
#ifdef FEATURE_ONEWAY_RECOMMENDATIONS
                EPGE_DBG(("OWR_HandleUpdate :: OWR_UPDATE_TYPE_SUBSCRIPTION_INFO"));
                OWR_HandleUpdate(OWR_UPDATE_TYPE_SUBSCRIPTION_INFO);
            }
#endif
        }
        else
        {
            memcpy(&f_skip_channel_by_subscription_status_config,&config,sizeof(SKIP_CH_BY_SUBSCRIPTION_STATUS_CONFIG));
        }
    }

    EPGE_EXIT_DBG(("VIDEOGUARD_UpdateSkipChannelsBySubscriptionStatus"));
}


void VIDEOGUARD_UpdateDiagnosticInfo(UBYTE *diaginfo_buffer, USHORT buffer_size)
{
    SKIP_CH_BY_SUBSCRIPTION_STATUS_CONFIG config = {0};
    BOOLEAN                         bscl_bit_set = FALSE;

    if (CLIENT_GetSkipChannelBySubscrptionStatusConfig(&config) == OK)
    {
        bscl_bit_set = VIDEOGUARD_IsCAPersonalBitSet(config.skip_ch_bit_info[0].region_block_index, config.skip_ch_bit_info[0].region_bit_location);
        snprintf((char*)(diaginfo_buffer+strlen((char*)diaginfo_buffer)),buffer_size,
            "BSCL: Bit %d %s\n",config.skip_ch_bit_info[0].region_bit_location,(bscl_bit_set == TRUE)?"SET\n":"NOT SET\n");
    }
}

#endif

#ifdef FEATURE_SKIP_CHANNEL_BY_CARDBIT
void VIDEOGUARD_CheckAndUpdateSkipRegionBlock(BOOLEAN is_check_for_updation_required)
{
    STATUS status = ERROR;
    UBYTE region_data_block[CARD_PERSONAL_AREA_SIZE]= {0};
    UBYTE card_personal_area = 0;

    EPGE_ENTRY_DBG(("VIDEOGUARD_CheckAndUpdateSkipRegionBlock"));

    if (OK == CLIENT_GetPersonalAreaForSkipChannelByCardBit(&card_personal_area))
   {
        status = APICaRegionBlockRead(card_personal_area, region_data_block);

        EPGE_DBG(("APICaRegionBlockRead returned. Status = %d.",status));
        if(OK == status)
        {
            DVBSIM_UpdateSkipChannelRegionBlock(region_data_block, is_check_for_updation_required);
        }
        else
        {
            EPGE_DBG(("Error reading Card Personal Area"));
        }
    }
    EPGE_EXIT_DBG(("VIDEOGUARD_CheckAndUpdateSkipRegionBlock"));
}
#endif

#ifdef FEATURE_EPG_COLOURING
void VIDEOGUARD_GetCaPersonalBits(void)
{
    STATUS status = ERROR;

    UBYTE region_block_count = 0;
    UBYTE region_block_size = 0;
    UBYTE region_data_buffer[CARD_PERSONAL_AREA_B_SIZE]= {0};

    EPGE_ENTRY_DBG(("VIDEOGUARD_GetCaPersonalBits"));
    EPGE_DBG(("Calling APICaRegionGetProperties"));
    status = APICaRegionGetProperties(&region_block_count, &region_block_size);
    EPGE_DBG(("APICaRegionGetProperties returned. Status = %d. Output: \
                    count = %u, size = %u", status, region_block_count, \
                    region_block_size));

    if(OK == status)
    {
        EPGE_DBG(("Calling APICaRegionBlockRead with param: index = %d", \
                        CARD_PERSONAL_AREA_B));
        status = APICaRegionBlockRead(CARD_PERSONAL_AREA_B, region_data_buffer);
        EPGE_DBG(("APICaRegionBlockRead returned. Status = %d.",status));
        if(status == OK)
        {
            DVBSIM_UpdateRegionDataBlock(region_data_buffer);
        }
        else
        {
            EPGE_DBG(("Error reading Card Area B Personal Bits"));
        }
    }
    EPGE_EXIT_DBG(("VIDEOGUARD_GetCaPersonalBits"));
}

void VIDEOGUARD_ResetCaPersonalBits(void)
{
     UBYTE region_data_buffer[CARD_PERSONAL_AREA_B_SIZE]= {0};

    EPGE_ENTRY_DBG(("VIDEOGUARD_ResetCaPersonalBits"));

    memset(region_data_buffer, 0, CARD_PERSONAL_AREA_B_SIZE);

    DVBSIM_UpdateRegionDataBlock(region_data_buffer);

    EPGE_EXIT_DBG(("VIDEOGUARD_ResetCaPersonalBits"));
}
#endif

static STATUS VIDEOGUARD_HandleHDCPCopyProtection(_in_ UBYTE hdcp_attr_value)
{
    STATUS status = OK;
    STREAM_TYPE stream_type = STREAM_TYPE_NONE;
    XCONNECTION xconnection = XCONNECTION_INVALID;
    XSTATUS xstatus = XSTATUS_ERROR;
    UBYTE *region_data_block = 0;
    UBYTE f_region_data_block[CARD_PERSONAL_AREA_A_SIZE] = {0};
    UBYTE region_block_count = 0;
    UBYTE region_block_size = 0;
    USHORT start_pos = 0;
    BOOLEAN hdcp_copy_protection_off_bit = FALSE;

    EPGE_ENTRY_DBG(("VIDEOGUARD_HandleHDCPCopyProtection"));

    /* Get HDCP copy protection bit offset */
    if(CLIENT_GetHDCPCopyProtectionBitPos(&start_pos) == OK)
    {
        f_prev_hdcp_val = hdcp_attr_value;
        if(hdcp_attr_value)
        {
            status = APICaRegionGetProperties(&region_block_count, &region_block_size);
            EPGE_DBG(("APICaRegionGetProperties returned. Status [= %d], \
                          _out_ count [ = %d], _out_ size [ = %d] ]", status, region_block_count, \
                          region_block_size));

            if(OK == status)
            {
                if(region_block_size > 0)
                {
                    region_data_block = f_region_data_block;
                }
                status = APICaRegionBlockRead(CARD_PERSONAL_AREA_A, region_data_block);
                EPGE_DBG(("APICaRegionBlockRead returned. Status = %d.",status));
                if(status == OK)
                {
                    region_data_block += (start_pos/8);
                    start_pos = start_pos % 8;
                    hdcp_copy_protection_off_bit = (((*region_data_block) & (1 << (start_pos))) >> (start_pos));
                    xstatus = ENGAPIStreamStateGetCurrentDecoderInfo(&xconnection, &stream_type);
                    if((xstatus == XSTATUS_OK) && (stream_type == STREAM_TYPE_LIVE || stream_type == STREAM_TYPE_PLAYBACK))
                    {
                       APISetHDCPCopyProtection(xconnection,!hdcp_copy_protection_off_bit);
                    }
                }
                else
                {
                    EPGE_DBG(("Error reading Card Area A Personal Bits, returned Status = %d.",status));
                }
            }
        }
    }
    EPGE_EXIT_DBG(("VIDEOGUARD_HandleHDCPCopyProtection"));

    return (status);
}

static STATUS VIDEOGUARD_HandleCompositeOutput(_in_ UBYTE new_cgmsa_value)
{
    STATUS status = OK;
    XSTATUS xstatus = XSTATUS_ERROR;
    STREAM_TYPE stream_type = STREAM_TYPE_NONE;
    XCONNECTION xconnection = XCONNECTION_INVALID;
    UBYTE cgmsa_config_value = 0;
    BOOLEAN composite_enable = FALSE;
    BOOLEAN is_comp_update_req = FALSE;

    EPGE_ENTRY_DBG(("VIDEOGUARD_HandleCompositeOutput"));

    /* Get client defined CGMSA value */
    if(CLIENT_GetCGMSAValueToControlCompositeOutput(&cgmsa_config_value) == OK)
    {
        /*
         * Control composite video and audio based on new CGMSA value,
         * Disable composite output if new CGMSA value is 0x02 (copy once).
         * Enable composite output for CGMSA values 0x00 (Copy freely),
         * 0x01 (Copy No Further), and 0x03(Copy Never).
        */
        if(cgmsa_config_value == new_cgmsa_value)
        {
            /* Disable composite output */
            composite_enable = FALSE;
            if(f_is_composite_enabled == TRUE)
            {
                is_comp_update_req = TRUE;
            }
        }
        else
        {
            /* Enable composite output */
            composite_enable = TRUE;
            if(f_is_composite_enabled == FALSE)
            {
                is_comp_update_req = TRUE;
            }
        }
        /* check is composite port update required */
        if(is_comp_update_req == TRUE)
        {
            xstatus = ENGAPIStreamStateGetCurrentDecoderInfo(&xconnection, &stream_type);
            if((xstatus == XSTATUS_OK) && (stream_type == STREAM_TYPE_LIVE || stream_type == STREAM_TYPE_PLAYBACK))
            {
                /* Configure composite output */
                status = APIConfigureCompositePort(composite_enable);
                if(status == OK)
                {
                    f_is_composite_enabled = composite_enable;
                }
            }
        }
    }

    EPGE_EXIT_DBG(("VIDEOGUARD_HandleCompositeOutput"));
    return (status);
}

/* Get the card id */

STATUS
    VIDEOGUARD_GetSmartCardID(_out_ ULONG* card_id)
    {
        EPGE_ENTRY_DBG(("VIDEOGUARD_GetSmartCardID"));
        *card_id = f_current_videguard_ca_data.card_config_ex.card_config.card_config_type1.card_id;
        EPGE_EXIT_DBG(("VIDEOGUARD_GetSmartCardID"));
        return OK;
    }

STATUS
    VIDEOGUARD_GetMasterSmartCardIDDetails(_out_ MASTER_CARD_DETAIL *master_card_detail)
{
    ULONG master_card_id = 0;
    USHORT master_check_digit = 0;

    EPGE_ENTRY_DBG(("VIDEOGUARD_GetMasterSmartCardIDDetails"));

    /*
     * Get the master card id and check digit from CA diagnostics string.
     * If it is not available then return from the cached value which got from
     * the EV_CA_MASTER_SLAVE_DETAILS event.
     */
    if (GCA_OK == APICaGetMasterCardIDAndCheckDigit(&master_card_id, &master_check_digit))
    {
        /* Override the cache value */
        f_master_card_detail.card_id = master_card_id;
        f_master_card_detail.check_digit = (UBYTE)master_check_digit;
    }

    master_card_detail->card_id = f_master_card_detail.card_id;
    master_card_detail->check_digit = f_master_card_detail.check_digit;

    EPGE_DBG(("VIDEOGUARD_GetMasterSmartCardIDDetails: card_id[%d] check_digit[%d]",
        master_card_detail->card_id, master_card_detail->check_digit));

    EPGE_EXIT_DBG(("VIDEOGUARD_GetMasterSmartCardIDDetails"));
    return OK;
}

/* Get the smart card authorisation status*/
STATUS
    VIDEOGUARD_GetCardAuthorisationStatus(_out_ UBYTE* card_authorised)
    {
        STATUS status = ERROR;

         if(card_authorised != NULL)
         {
            *card_authorised = f_current_videguard_ca_data.card_authorised;
            status = OK;
                EPGE_DBG(("VIDEOGUARD_GetCardAuthorisationStatus : card_authorised = %d : ststus = %d", *card_authorised, status));
     }
     else
     {
         EPGE_ERROR_DBG(("VIDEOGUARD_GetCardAuthorisationStatus : card_authorised = NULL : status = %d", status));
     }
        return status;
    }



/* Get the card check id*/
STATUS
    VIDEOGUARD_GetSmartCardIDCheckDigit(_out_ UBYTE* card_id_checkdigit)
    {
        EPGE_ENTRY_DBG(("VIDEOGUARD_GetSmartCardIDCheckDigit"));
        *card_id_checkdigit = f_current_videguard_ca_data.card_config_ex.card_config.card_config_type1.card_id_check_digit;
        EPGE_EXIT_DBG(("VIDEOGUARD_GetSmartCardIDCheckDigit"));
        return OK;
    }

static void OPPVLowBalanceFSEHideAVHandler(_in_ TAG private_data)
{
    ULONG current_time = 0;
    NVRAM_LOW_BALANCE_INFO low_balance_info;

    if(ENGAPIAppBaseGetCurrentUTCTimeAsLong(&current_time) != OK)
    {
        EPGE_ERROR_DBG((" Failed to get Current UTC Time "));
    }
    else if(STORAGE_GetLowBalanceInfo(&low_balance_info) != OK)
    {
        EPGE_ERROR_DBG((" Failed to get Low_balance_info Data "));
    }
    /* When the box is from non-LBO to LBO environment low_balance_info.subscription_exp_date will be 0 till this value get updated
        AV will be blocekd. To avoid this (low_balance_info.subscription_exp_date != 0) check added */
    else if((low_balance_info.subscription_exp_date != 0) && (low_balance_info.subscription_exp_date <= current_time) )
    {
        STREAM_HideAVComponents(private_data, AV_BLOCK_REQ_MODULE_VIDEOGUARD, TRUE);
    }
    else
    {
        STREAM_HideAVComponents(private_data, AV_BLOCK_REQ_MODULE_VIDEOGUARD, FALSE);
    }
}

/* Channel change handler for videoguard  */
STATUS VIDEOGUARD_ChannelChangeHandler(_in_ CONTEXT_ID context_id,
                                                            _in_ LOCATOR  *locator)
{
    STATUS                  status                  = OK;
    PL_PARENTAL_EVENT       parental_payload = {(PARENTAL_EVENT)0,{0}};
    PL_BLOCKED_EVENT        blocked_event_payload = {{0},{0}};
    USHORT context_index = 0;
    UBYTE cgmsa_config_value = 0;

/* BEGIN_IRIS_LIVE  */
/* PURPOSE:  To handle channel block notify to IRIS-WRAPPER and IRIS-SDK Client*/
#if defined (FEATURE_DAI_SDK) || defined (IRIS_LIVE)
    BOOLEAN current_blocked_state = FALSE;
#endif
/* END_IRIS_LIVE  */

    EPGE_ENTRY_DBG(("VIDEOGUARD_ChannelChangeHandler"));
    EPGE_DBG(("VIDEOGUARD_ChannelChangeHandler. Input - Locator: Service id = %d,"
                " TS id = %d, NW id = %d", locator->loc.srv_ref.service_id,
                locator->loc.srv_ref.transport_stream_id,
                locator->loc.srv_ref.original_network_id));

    status = GetIndexFromContextID(context_id, &context_index);

    if (OK == status)
    {
        ClearEventViewingStatus(context_index);
        memset(&(f_current_videguard_ca_data.context_ca_data[context_index].current_purchase_status), 0, sizeof(PL_CA_EVENT_PURCHASE_STATUS));
        memset(&(f_current_videguard_ca_data.context_ca_data[context_index].ca_unknown_system_ids), 0, sizeof(PL_UNKNOWN_CAS));
        memset(&f_current_videguard_ca_data.context_ca_data[context_index].parental_rating, 0 , sizeof(UBYTE));
    }

    parental_payload.event = PARENTAL_EVENT_CHANNEL_CHANGE;
    /*CQ#255054 copy the loactor also in payload . It will be used in HandleChannelChange()*/
    parental_payload.evt_ref.loc.srv_ref.original_network_id = locator->loc.srv_ref.original_network_id;
    parental_payload.evt_ref.loc.srv_ref.transport_stream_id = locator->loc.srv_ref.transport_stream_id;
    parental_payload.evt_ref.loc.srv_ref.service_id = locator->loc.srv_ref.service_id;
    parental_payload.private_data = (TAG)(ULONG)context_id;
    parental_payload.evt_ref.loc_type               =   LOCATOR_TYPE_DVB_SERVICE;
    VIDEOGUARD_HandleParentalRatingEvent (&parental_payload);

    EPGE_DBG((" VIDEOGUARD_ChannelChangeHandler: Status = %u", status));

    /* OPPV Low Balance Expiry Handling */
    if(CLIENT_IsAVBlockedOnOPPVLowBalExpiry() == TRUE)
    {
        OPPVLowBalanceFSEHideAVHandler((TAG)(ULONG)context_id);
    }

#ifdef FEATURE_TIME_BASED_BLOCK
    TIMEBASEDBLOCK_EventHandler(TIME_BASED_BLOCK_EV_CHANNEL_CHANGE);
#endif

    f_current_channel_blocked[context_index] = FALSE;

    blocked_event_payload.service_ref = locator->loc.srv_ref;
    blocked_event_payload.before_tune = FALSE;
    blocked_event_payload.cache_info = locator->extra_info.cache_info;
    blocked_event_payload.private_data = (TAG)(ULONG)context_id;
    /* send event to blocked channel module as well */
    status = BLOCKED_Handler(BLOCKED_EVENT_CHANNEL_CHANGE, &blocked_event_payload);

    /* send callback notification to dai-sdk when we tune to blocked service*/
/* BEGIN_IRIS_LIVE  */
/* PURPOSE:  To handle channel block notify to IRIS-WRAPPER and IRIS-SDK Client */
#if defined (FEATURE_DAI_SDK) || defined (IRIS_LIVE)
    if(status == OK)
    {
        current_blocked_state = VIDEOGUARD_GetBlockedStatus((CONTEXT_ID)(ULONG)blocked_event_payload.private_data);
        if(current_blocked_state == TRUE)
        {
            EPGE_DBG(("BLOCKED_Handler: calling APIDaiSdkSetCAInfo for blocked notification"));
            APIDaiSdkSetCAInfo(E_XCONN_DAI_SESSION_CA_INFO_TYPE_CHANNEL_LOCKED);
        }
    }
#endif
/* END_IRIS_LIVE  */

#ifdef FEATURE_HEP_BILL_ON_VIEW
    /* Send event to bill on view module to take necessary action for AV blocking or not depending on the billing trigger state */
    BILLONVIEW_HideAVComponentHandler(BILL_ON_VIEW_EVENT_CHANNEL_CHANGE, context_id);
#endif

    /* Check for CGMSA value configuration */
    if(CLIENT_GetCGMSAValueToControlCompositeOutput(&cgmsa_config_value) == OK)
    {
        /* check if composite output disabled */
        if(f_is_composite_enabled == FALSE)
        {
            /* Enabling composite output */
            status = APIConfigureCompositePort(TRUE);
            if(status == OK)
            {
                f_is_composite_enabled = TRUE;
            }
        }
    }

    EPGE_DBG(("VIDEOGUARD_ChannelChangeHandler: Return Status = %d", status));
    EPGE_EXIT_DBG(("VIDEOGUARD_ChannelChangeHandler"));
    return status;
}


/* Get the bouquet ID obtained from the SC.*/
STATUS
    VIDEOGUARD_GetBouquetID(_out_ USHORT *bouquet_id)
    {
        STATUS status = ERROR;
        EPGE_ENTRY_DBG(("VIDEOGUARD_GetBouquetID"));
        EPGE_DBG(("VIDEOGUARD_GetBouquetID. Out Param: bouquet id Address = 0x%x", bouquet_id));

        if(f_active_bouquet_ids[0] != INVALID_BOUQUET_ID)
        {
            *bouquet_id = f_active_bouquet_ids[0];
            status = OK;
        }
        else
        {
            EPGE_ERROR_DBG(("VIDEOGUARD_GetBouquetID. NULL Input"));
        }

        EPGE_EXIT_DBG(("VIDEOGUARD_GetBouquetID"));
        return status;
    }

STATUS VIDEOGUARD_GetRegionID(_out_ UBYTE *region_id)
{
    STATUS             status      = ERROR;
    NVRAM_REGION_INFO region_info = {0,0,{{0}}};
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    BOOLEAN is_card_region_id_overridden = EPGE_NV_OVERRIDE_REGIONID_FROM_CARD ? TRUE : FALSE;
#else
    BOOLEAN is_card_region_id_overridden = CLIENT_IsOverrideCardRegionID();
#endif

    EPGE_ENTRY_DBG(("VIDEOGUARD_GetRegionID"));

    if (region_id != NULL)
    {
        if (TRUE == is_card_region_id_overridden)
        {
            status = STORAGE_GetRegionInfo(&region_info);
            if (status == OK && region_info.region_id != INVALID_REGION_ID)
            {
                *region_id = region_info.region_id;
            }
            else
            {
                EPGE_ERROR_DBG(("VIDEOGUARD_GetRegionID. STORAGE_GetRegionInfo status[%d]", status));
            }
        }
        else if (f_current_videguard_ca_data.ca_region_config.region_code != INVALID_REGION_ID)
        {
            *region_id = f_current_videguard_ca_data.ca_region_config.region_code;
            status = OK;
        }
        EPGE_DBG(("VIDEOGUARD_GetRegionID. region_id [%d]", *region_id));
    }
    else
    {
        EPGE_ERROR_DBG(("VIDEOGUARD_GetRegionID. NULL Input"));
    }
    EPGE_DBG(("VIDEOGUARD_GetRegionID. status [%d]", status));
    EPGE_EXIT_DBG(("VIDEOGUARD_GetRegionID"));
    return status;
}

STATUS VIDEOGUARD_GetBouquetIDFromFrontEndType(
    _in_ FRONTEND_TYPE front_end_type, _out_ USHORT *bouquet_id)
{
    STATUS status = ERROR;
#ifdef FEATURE_UNIFIED_PROFILE_SUPPORT
    USHORT installation_mode = INVALID_MODE;
#endif

    EPGE_DBG(("VIDEOGUARD_GetBouquetIDFromFrontEndType. front_end_type [%d]", front_end_type));

    if (bouquet_id != NULL)
    {
        if (f_active_bouquet_ids[0] != INVALID_BOUQUET_ID)
        {
            switch(front_end_type)
            {

                case IP_FRONTEND:
#if defined (FEATURE_UNIFIED_PROFILE_SUPPORT)
                    status = APIGetInstallationMode(&installation_mode);

                    if ( OK == status )
                    {
                        if(IPMC_OTT_MODE != installation_mode)
                        {
                            *bouquet_id = f_active_bouquet_ids[0] + VIDEOGUARD_GetBouquetOffsetForHybrid ();
                        }
                        else
                        {
                             *bouquet_id = f_active_bouquet_ids[0];
                        }
                    }
#elif defined (FEATURE_HYBRID_SERVICE_LIST)
                    *bouquet_id = f_active_bouquet_ids[0] + VIDEOGUARD_GetBouquetOffsetForHybrid ();
#else
                    if (CLIENT_IsCMDCRegionIDFromUPM())
                    {
                        *bouquet_id = f_active_bouquet_ids[1];
                    }
                    else
                    {
                        *bouquet_id = f_active_bouquet_ids[0];
                    }
#endif /*FEATURE_HYBRID_SERVICE_LIST*/
                    break;

                case SATELLITE_FRONTEND:
                case CABLE_FRONTEND:
                case TERRESTRIAL_FRONTEND:
                case OTT_FRONTEND:
                default:
                    *bouquet_id = f_active_bouquet_ids[0];
                    break;
            }
            status = OK;
        }
    }
    else
    {
        EPGE_ERROR_DBG(("VIDEOGUARD_GetBouquetIDFromFrontEndType. NULL Input"));
    }

    EPGE_DBG(("VIDEOGUARD_GetBouquetIDFromFrontEndType. status [%d]", status));
    return status;
}


STATUS VIDEOGUARD_SetBouquetIDFromFrontEndType(
    _in_ FRONTEND_TYPE front_end_type, _out_ USHORT bouquet_id)
{
    STATUS status = OK;

    EPGE_DBG(("VIDEOGUARD_SetBouquetIDFromFrontEndType. front_end_type [%d], bouquet_id [%d]", front_end_type, bouquet_id));

    switch(front_end_type)
    {
        case SATELLITE_FRONTEND:
        case CABLE_FRONTEND:
        case TERRESTRIAL_FRONTEND:
            f_active_bouquet_ids[0] = bouquet_id;
            break;

        case IP_FRONTEND:
            if (CLIENT_IsCMDCRegionIDFromUPM())
            {
                f_active_bouquet_ids[1] = bouquet_id;
            }
            else
            {
                f_active_bouquet_ids[0] = bouquet_id;
            }
            break;

        default:
            status = ERROR;
            break;
    }

    EPGE_DBG(("VIDEOGUARD_SetBouquetIDFromFrontEndType. status [%d]", status));
    return status;
}

/* Handle the Events that are of interest to Parental module. NOTE: Earlier this
 * was being done by message posting, but now it is a function call.
 */
STATUS
    VIDEOGUARD_HandleParentalRatingEvent(_in_ PL_PARENTAL_EVENT* payload)
    {
        STATUS                  status          = OK                    ;

        EPGE_ENTRY_DBG(("VIDEOGUARD_HandleParentalRatingEvent"));

        PARENTAL_Handler(payload);

        EPGE_EXIT_DBG(("VIDEOGUARD_HandleParentalRatingEvent"));
        return status;
    }

STATUS VIDEOGUARD_GetParentalRating(_in_ TAG private_data , UBYTE *parental_rating)
{
    STATUS status = ERROR;
    USHORT context_index = 0;

    EPGE_ENTRY_DBG(("VIDEOGUARD_GetParentalRating"));

    if (parental_rating != NULL)
    {
        status = GetIndexFromContextID((CONTEXT_ID)(ULONG)private_data, &context_index);
        if (OK == status)
        {
            *parental_rating = f_current_videguard_ca_data.context_ca_data[context_index].parental_rating;
            if (*parental_rating == INVALID_PARENTAL_RATING)
            {
                status = ERROR;
                EPGE_ERROR_DBG(("VIDEOGUARD_GetParentalRating: Inavlid context[%d]",
                    private_data));
            }
        }
    }

    EPGE_DBG(("VIDEOGUARD_GetParentalRating. private_data [%d] *parental_rating [%d] "
        "status [%d]", private_data, *parental_rating, status));
    EPGE_EXIT_DBG(("VIDEOGUARD_GetParentalRating"));
    return status;
}
/* Get the Total slot number obtained from the SC.*/
STATUS
    VIDEOGUARD_GetTotalSlotNumber(_out_ UBYTE *total_ippv_slots, _out_ UBYTE *total_sub_slots )
    {
        EPGE_ENTRY_DBG(("VIDEOGUARD_GetTotalSlotNumber"));
        *total_ippv_slots = f_current_videguard_ca_data.event_account_config.number_of_ippv_records;
        *total_sub_slots  = f_current_videguard_ca_data.event_account_config.number_of_sub_records;
        EPGE_EXIT_DBG(("VIDEOGUARD_GetTotalSlotNumber"));
        return OK;
    }

static STATUS MapRequestIdToEventRef(_in_ USHORT slot_index, _out_ DVB_EVENT_REF* event_ref)
{
    EPGE_DBG(("MapRequestIdToEventRef. Input - slot_index:[%d]", slot_index));
    EPGE_DBG(("MapRequestIdToEventRef. Input - content_identifier: [%s]",
        f_request_locator_table[slot_index].locator.content_identifier));

    if (f_request_locator_table[slot_index].locator.loc_type == LOCATOR_TYPE_DVB_EVENT)
    {
        *event_ref = f_request_locator_table[slot_index].locator.loc.evt_ref;
    }
    else
    {
        /* Fill the request id into event id of event ref */
        event_ref->original_network_id = 0;
        event_ref->transport_stream_id = 0;
        event_ref->service_id = 0;
        event_ref->event_id = f_request_locator_table[slot_index].request_id;
    }

    EPGE_DBG(("MapRequestIdToEventRef Event ID:[%d]", event_ref->event_id));

    return OK;
}

static void GenerateRequestId(_out_ USHORT *req_id)
{
    static USHORT request_id = 0;

    request_id++;

    /* If Req id generated is 0, then re-generate request id again,
    as 0 is invalid id */
    if (INVALID_REQUEST_ID == request_id)
    {
        request_id++;
    }
    *req_id = request_id;
}

static BOOLEAN CheckForEntryInRequestTable(_in_ LOCATOR *loc, _out_ USHORT *slot_index)
{
    USHORT idx = 0;
    BOOLEAN is_equal = FALSE;

    for (idx = 0; idx < MAX_NUM_OF_REQUESTS; idx++)
    {
        if ((f_request_locator_table[idx].request_id != INVALID_REQUEST_ID) &&
            (OK == ENGAPIAppBaseEqualLocator(&(f_request_locator_table[idx].locator), loc, &is_equal)))
        {
            if (is_equal == TRUE)
            {
                *slot_index = idx;
                break;
            }
        }
    }
    return is_equal;
}

static void FindFreeSlotInRequestTable(_out_ USHORT *slot_index)
{
    static USHORT idx = 0;

    if (idx >= MAX_NUM_OF_REQUESTS)
    {
        idx = 0;
    }
    *slot_index = idx++;

    /*If slot is already used, then reset the slot */
    if (f_request_locator_table[*slot_index].in_use != FALSE)
    {
        RemoveEntryFromRequestTable(*slot_index);
    }

}

STATUS VIDEOGUARD_AddEntryInRequestTable(_in_ LOCATOR                 *loc,
                                         _in_ PURCHASE_STATUS_CB_INFO *cb_info,
                                         _out_ DVB_EVENT_REF          *evt_ref)
{
    USHORT req_id = INVALID_REQUEST_ID;
    USHORT slot_index = (MAX_NUM_OF_REQUESTS - 1);
    BOOLEAN is_present = FALSE;

    EPGE_DBG(("VIDEOGUARD_AddEntryInRequestTable: INPUT Locator CID: [%s]", loc->content_identifier));
    is_present = CheckForEntryInRequestTable(loc, &slot_index);
    if (TRUE == is_present)
    {
        if (((NULL != cb_info) && (NULL == f_request_locator_table[slot_index].cb_info.callback)) ||
             ((NULL == cb_info) && (NULL != f_request_locator_table[slot_index].cb_info.callback)))
        {
            is_present = FALSE;
            EPGE_DBG(("VIDEOGUARD_AddEntryInRequestTable: allow EPG and MW "
                "triggered locator parallelly"));
        }
    }

    if (FALSE == is_present)
    {
        FindFreeSlotInRequestTable(&slot_index);
        GenerateRequestId(&req_id);
        /* Add the request into Request Locator table */
        f_request_locator_table[slot_index].request_id = req_id;
        f_request_locator_table[slot_index].locator = *loc;
        f_request_locator_table[slot_index].in_use = TRUE;
        if (NULL != cb_info)
        {
            f_request_locator_table[slot_index].cb_info = *cb_info;
        }
    }

    EPGE_DBG(("VIDEOGUARD_AddEntryInRequestTable: slot_index: [%d] is_present: [%d]", slot_index, is_present));

    /* Map request to event_ref. */
    MapRequestIdToEventRef(slot_index, evt_ref);

    return OK;
}

static BOOLEAN IsEventRefPresentInRequestTable(_in_ DVB_EVENT_REF *evt_ref, _out_ USHORT *slot_index)
{
    USHORT idx = 0;
    BOOLEAN event_id_found = FALSE;

    for (idx = 0; idx < MAX_NUM_OF_REQUESTS; idx++)
    {
        if ((f_request_locator_table[idx].locator.loc_type == LOCATOR_TYPE_DVB_EVENT) &&
            (APPBASE_CompareDVBEventRef(&f_request_locator_table[idx].locator.loc.evt_ref, evt_ref) == TRUE))
        {
            *slot_index = idx;
            event_id_found = TRUE;
            break;
    }
    }

    return event_id_found;
}

static BOOLEAN IsRequestIdPresentInRequestTable(_in_ USHORT event_id, _out_ USHORT *slot_index)
{
    USHORT idx = 0;
    BOOLEAN event_id_found = FALSE;

    for (idx = 0; idx < MAX_NUM_OF_REQUESTS; idx++)
    {
        if (f_request_locator_table[idx].request_id == event_id)
        {
            *slot_index = idx;
            event_id_found = TRUE;
            break;
        }
    }

    EPGE_DBG(("IsRequestIdPresentInRequestTable: request id:[%d] event_id_found[%d]",
        event_id, event_id_found));
    return event_id_found;
}

BOOLEAN VIDEOGUARD_IsLocatorPresentInRequestTable(_in_ LOCATOR *locator,
    _out_ USHORT *request_id, _out_ USHORT *slot_index)
{
    BOOLEAN is_present = FALSE;
    USHORT slot_idx = MAX_NUM_OF_REQUESTS;

    EPGE_ENTRY_DBG(("VIDEOGUARD_IsLocatorPresentInRequestTable"));
    EPGE_DBG(("INPUT: Locator: type = %d, program id = %d, catalog id = %d,"
        "group program id = %d",
        locator->loc_type,
        locator->loc.ip_evt_loc.programme_id,
        locator->loc.ip_evt_loc.catalogue_id,
        locator->loc.ip_evt_loc.group_programme_id));

    is_present = CheckForEntryInRequestTable(locator, &slot_idx);
    EPGE_DBG(("CheckForEntryInRequestTable: is_present[%d]",is_present));
    if ((TRUE == is_present) && (slot_idx != MAX_NUM_OF_REQUESTS))
    {
        *request_id = f_request_locator_table[slot_idx].request_id;
        *slot_index = slot_idx;
    }
    EPGE_DBG(("VIDEOGUARD_IsLocatorPresentInRequestTable: Outputslot index:[%d], request id:[%d]",
        *slot_index, *request_id));

    return is_present;
}


static void GetLocatorFromRequestTable(_out_ LOCATOR *locator, _in_ USHORT slot_index)
{
    *locator = f_request_locator_table[slot_index].locator;
}

static void RemoveEntryFromRequestTable(_in_ USHORT slot_index)
{
    EPGE_DBG(("RemoveEntryFromRequestTable. Input - slot index:[%d]", slot_index));

    f_request_locator_table[slot_index].request_id = INVALID_REQUEST_ID;
    f_request_locator_table[slot_index].in_use = FALSE;

    /* Notifying the callback with PURCHASE_STATUS_NONE */
    if (NULL != f_request_locator_table[slot_index].cb_info.callback)
    {
        f_request_locator_table[slot_index].cb_info.callback(
            f_request_locator_table[slot_index].cb_info.tag,
            &f_request_locator_table[slot_index].locator, PURCHASE_STATUS_NONE);

        f_request_locator_table[slot_index].cb_info.tag = 0;
        f_request_locator_table[slot_index].cb_info.callback = NULL;
    }
    memset((void *)&f_request_locator_table[slot_index].locator, 0, sizeof(LOCATOR));
}

STATUS VIDEOGUARD_MapRequestIdToEventRef(_in_ USHORT request_id, _out_ DVB_EVENT_REF* event_ref)
{
    EPGE_ENTRY_DBG(("VIDEOGUARD_MapRequestIdToEventRef"));
    EPGE_DBG(("VIDEOGUARD_MapRequestIdToEventRef. Input - Request ID:[%d]", request_id));

    /* Fill the request id into event id of event ref */
    event_ref->original_network_id = 0;
    event_ref->transport_stream_id = 0;
    event_ref->service_id = 0;
    event_ref->event_id = request_id;
    EPGE_DBG(("VIDEOGUARD_MapRequestIdToEventRef Event ID:[%d]", event_ref->event_id));

    EPGE_EXIT_DBG(("VIDEOGUARD_MapRequestIdToEventRef"));

    return OK;
}

/* Get the Currency ID read from the SC.*/
STATUS
    VIDEOGUARD_GetCAInformation(_out_ CA_INFO *ca_info)
    {
        STATUS status = ERROR;

        EPGE_ENTRY_DBG(("VIDEOGUARD_GetCAInformation"));

        EPGE_DBG(("Calling APICaGetInformation"));
        status = APICaGetInformation(ca_info);
        EPGE_DBG(("APICaGetInformation returned. Status = %d", status));

        EPGE_EXIT_DBG(("VIDEOGUARD_GetCAInformation"));
        return status;
    }


STATUS VIDEOGUARD_HandleParentalRatingChange(UBYTE new_rating)
{
    STATUS status = ERROR;
    PL_PARENTAL_EVENT   parental_payload    = {(PARENTAL_EVENT)0,{0}};
    CONTEXT_ID context_id = CONTEXT_ID_INVALID;

    EPGE_ENTRY_DBG(("VIDEOGUARD_HandleParentalRatingChange"));
    EPGE_DBG(("VIDEOGUARD_HandleParentalRatingChange. Input New Rating = %d", new_rating));

    status = ENGAPIContextGetPrimaryContextID(&context_id);
    if (TRUE == CLIENT_IsParentalRatingHandledbyMW())
    {
        status |= ENGAPIStreamStateGetCurrentDecoderLocatorEx(context_id, &(parental_payload.evt_ref));
    }
    else
    {
        status |= STREAMSTATE_GetCurrentLiveLocator(&(parental_payload.evt_ref));
    }

    if (status == OK)
    {
        parental_payload.event = PARENTAL_EVENT_USER_RATING_CHANGE;
        parental_payload.private_data = (TAG)(ULONG)context_id;
        status = VIDEOGUARD_HandleParentalRatingEvent (&parental_payload);
    }
    EPGE_DBG(("VIDEOGUARD_HandleParentalRatingChange, return status = %d", status));
    EPGE_EXIT_DBG(("VIDEOGUARD_HandleParentalRatingChange"));
    return status;
}

void VIDEOGUARD_PostClearScreenMessage(_in_ TAG tag)
{
        LOCATOR         service_locator     = {0};
        SERVICE_TYPE    service_type        = 0;
        PL_CADRM_VIEWING_STATUS  paylod  = {{0}};
        XCONNECTION xconnection=0xFFFF;

        VIDEOGUARD_GetCurrentEventViewingStatus(tag, &paylod);
        STREAMSTATE_GetCurrentDecoderServiceLocatorEx((CONTEXT_ID)(ULONG)tag, &service_locator);
        paylod.generic_event_ref.event_ref.dvb_ref.transport_stream_id = service_locator.loc.srv_ref.transport_stream_id;
        paylod.generic_event_ref.event_ref.dvb_ref.original_network_id = service_locator.loc.srv_ref.original_network_id;
        paylod.generic_event_ref.event_ref.dvb_ref.service_id          = service_locator.loc.srv_ref.service_id;

        ENGAPIDvbSimGetServiceType(&service_locator, &service_type);

        if(service_type == SRVC_TYPE_PURE_INTERACTIVE)
        {
            paylod.stream_types = CA_STREAM_TYPE_DSMCC_MASK;
        }
        else if((service_type == SRVC_TYPE_DIGITAL_RADIO) || (service_type == SRVC_TYPE_FM_RADIO))
        {
            paylod.stream_types = CA_STREAM_TYPE_AUDIO_MASK;
        }
        else
        {
            paylod.stream_types = CA_STREAM_TYPE_VIDEO_MASK;
        }
        paylod.encryption_type = VIDEOGUARD_GetEnryptionType((CONTEXT_ID)(ULONG)tag);
        VIDEOGUARD_SetSIParentalViewingProblem(tag, &paylod);

        if (paylod.encryption_type == CADRM_ENCRYPTION_TYPE_CA)
        {
            paylod.viewing_problem_ca[VIEWING_PROBLEM_WORD_0]  &= ~CA_PROBLEM_PARENTAL_LIMIT_EXCEED_MASK;
        }
        else
        {
            paylod.viewing_problem_drm[VIEWING_PROBLEM_WORD_0]  &= ~EPGE_CADRM_MSG_PARENTAL_RATING_EXCEED;
        }

        ENGAPIStreamStateGetCurrentDecoderInfoEx((CONTEXT_ID)(ULONG)tag, &xconnection, NULL);

        paylod.xconnection = (void *)xconnection;
        APISendSelfEvent(AP_EV_EPG_RESTRICTION_PARENTAL_RATING, &paylod, sizeof(PL_CADRM_VIEWING_STATUS));

        PARENTAL_ClearParentalViewingProblem();
}

/*Gets the current event viewing status */
STATUS
    VIDEOGUARD_GetCurrentEventViewingStatus(TAG private_data,
                    PL_CADRM_VIEWING_STATUS  *pl_ca_event_viewing_status)
    {
        STATUS status = OK;
        USHORT context_index = 0;

        status = GetIndexFromContextID((CONTEXT_ID)(ULONG)private_data, &context_index);
        if (OK == status)
        {
            memcpy( (void *)pl_ca_event_viewing_status,  (void *)&(f_current_videguard_ca_data.context_ca_data[context_index].cadrm_viewing_status),
                        sizeof(PL_CADRM_VIEWING_STATUS) );
        }

         return status;
    }

STATUS VIDEOGUARD_SetSIParentalViewingProblem(_in_ TAG tag,
                            _in_ PL_CADRM_VIEWING_STATUS *payload)
{
    APP_COMPONENT_TYPE  comp_type = 0;
    STATUS status = ERROR;
    USHORT context_index = 0;
    CONTEXT_CA_DATA *context_data = NULL;

    status = GetIndexFromContextID((CONTEXT_ID)(ULONG)tag, &context_index);
    if ((payload!= NULL) && (OK == status))
    {
        context_data = &(f_current_videguard_ca_data.context_ca_data[context_index]);
        SetEventViewingStatus( context_data, payload);

        if (context_data->cadrm_viewing_status.encryption_type == CADRM_ENCRYPTION_TYPE_CA)
        {
            status = getComponentTypeFromCAStreamType(payload->stream_types, &comp_type);
            if (OK == status)
            {
                if((payload->viewing_problem_ca[VIEWING_PROBLEM_WORD_0] & CA_PROBLEM_PARENTAL_LIMIT_EXCEED_MASK)!=0)
                {
                    context_data->ca_component_viewing_status.comp_viewing_problem.ca[VIEWING_PROBLEM_WORD_0][comp_type] |= CA_PROBLEM_PARENTAL_LIMIT_EXCEED_MASK;
                }
                else
                {
                    context_data->ca_component_viewing_status.comp_viewing_problem.ca[VIEWING_PROBLEM_WORD_0][comp_type] &= ~CA_PROBLEM_PARENTAL_LIMIT_EXCEED_MASK;
                }
                f_last_notified_PR_problem_comp_type = comp_type;
            }
        }
        else
        {
            if((payload->viewing_problem_drm[VIEWING_PROBLEM_WORD_0] & EPGE_CADRM_MSG_PARENTAL_RATING_EXCEED)!=0)
            {
                f_last_notified_PR_problem_comp_type = APP_CT_ALL;
                context_data->cadrm_viewing_status.viewing_problem_drm[VIEWING_PROBLEM_WORD_0] |= \
                    EPGE_CADRM_MSG_PARENTAL_RATING_EXCEED;
                context_data->ca_component_viewing_status.comp_viewing_problem.drm[VIEWING_PROBLEM_WORD_0][f_last_notified_PR_problem_comp_type] |= EPGE_CADRM_MSG_PARENTAL_RATING_EXCEED;
            }
        }
    }
    return OK;
}

BOOLEAN VIDEOGUARD_IsPreferredComponent(_in_ LOCATOR *loc, _in_ ULONG stream_type)
{
    STATUS status = ERROR;
    BOOLEAN is_preferred = TRUE; /* By default we consider the component as primary. */
    USHORT count = 0;
    ULONG svc_prefered_stream_type = 0;
    ULONG comp_stream_type = 0;
    APP_CA_SERVICE_PREFERRED_COMPONENTS svc_preferred_components = {0,0,{0}};

    EPGE_ENTRY_DBG(("VIDEOGUARD_IsPreferredComponent"));

    status = getServicePreferredCAComponents(loc, &svc_preferred_components);

    if (status == OK)
    {
        for (count = 0; count < svc_preferred_components.num_components; count++)
        {
            status = getStreamTypeMaskFromComponentType(svc_preferred_components.ca_component[count], &comp_stream_type);
            if (status == OK)
            {
                svc_prefered_stream_type |= comp_stream_type;
            }
        }

        if (stream_type != 0)
        {
            if (!(stream_type & svc_prefered_stream_type))
            {
                is_preferred = FALSE;
            }
        }
    }

    EPGE_DBG(("VIDEOGUARD_IsPreferredComponent: is_preferred [%d]", is_preferred));

    EPGE_EXIT_DBG(("VIDEOGUARD_IsPreferredComponent"));
    return is_preferred;
}

BOOLEAN VIDEOGUARD_GetXTVCapabilityStatus(void)
{
    BOOLEAN xtv_status = FALSE;

    if (f_current_videguard_ca_data.card_status.card_status == CA_CARD_READY)
    {
        xtv_status = (f_xtv_support == TRUE);
    }

    EPGE_DBG(("VIDEOGUARD_GetXTVCapabilityStatus: xtv_capability_status[%d]",
            xtv_status));
    return xtv_status;
}

STATUS
    VIDEOGUARD_TriggerLastCAStatus(void)
    {
        STATUS status = OK;

        EPGE_DBG(("VIDEOGUARD_TriggerCAStatus: event[%d]", f_last_ca_status.event));

        if(f_last_ca_status.event != 0)
        {
            if(NotifyCAStatusHandler != NULL)
            {

                NotifyCAStatusHandler(f_last_ca_status.notification_type, &f_last_ca_status.event_locator,
                            f_last_ca_status.purchase_status);
            }
            else
            {
                EPGE_DBG(("NOTICE: cannot notify CA Status to app, as handler is not registered"));
            }
        }
        return status;
    }

/* Clears viewing status, purchase status and unknown ca system ID */
void VIDEOGUARD_HandleStreamStop (_in_ CONTEXT_ID context_id)
{
    USHORT context_index = 0;
    EPGE_DBG(("VIDEOGUARD_HandleStreamStop"));

    if (OK == GetIndexFromContextID(context_id, &context_index))
    {
        ClearEventViewingStatus(context_index);
        memset(&(f_current_videguard_ca_data.context_ca_data[context_index].current_purchase_status), 0, sizeof(PL_CA_EVENT_PURCHASE_STATUS));
        memset(&(f_current_videguard_ca_data.context_ca_data[context_index].ca_unknown_system_ids), 0, sizeof(PL_UNKNOWN_CAS));
    }
}

STATUS VIDEOGUARD_GetCAPurchaseProblemCAMsgPriority(_in_ ULONG* ca_problem,
        _in_ UBYTE ca_problem_len,_out_ ULONG *msg_priority, _out_ ULONG *msg_number)
{
    STATUS status = ERROR;
    USHORT table_index = 0;
    ULONG current_msg_priority = 0;
    ULONG highest_msg_priority = 0;
    ULONG problem = 0;
    ULONG problem_index = 0;

    EPGE_DBG(("VIDEOGUARD_GetCAPurchaseProblemCAMsgPriority: Input: ca_problem = [%x], OutParam msg_priority Address = [0x%x]",
            *ca_problem, msg_priority));

    if ((ca_problem != NULL) && (msg_priority != NULL) && (ca_problem_len > 0))
    {
        *msg_number = APP_CA_MSG_CLEAR;
        *msg_priority = 0;
        problem = ca_problem[problem_index];
        EPGE_DBG(("VIDEOGUARD_GetCAPurchaseProblemCAMsgPriority: problem_index = [%d], problem = [%d]",
                    problem_index, problem));

        /* please use the priority table */
        while (table_index < CA_PURCHASE_PROBLEM_CA_MSG_MAP_TABLE_SIZE)
        {
            if (problem & f_ca_purchase_problem_ca_msg_map_table[table_index].ca_payload_message)
            {
                /* Check this one is the highest in the Client priority table */
                current_msg_priority = GetAppCAMsgPriority(f_ca_purchase_problem_ca_msg_map_table[table_index].msg_number);
                if (current_msg_priority > highest_msg_priority)
                {
                    highest_msg_priority = current_msg_priority;
                    *msg_number = f_ca_purchase_problem_ca_msg_map_table[table_index].msg_number;
                }
            }
            if (((++table_index) % LAST_TABLE_INDEX_IN_PURCHASE_PROBLEM_TABLE) == 0) /* One UL index in prolem array is processed*/
            {
                if ((++problem_index) < ca_problem_len)
                {
                    problem = ca_problem[problem_index];
                    EPGE_DBG(("VIDEOGUARD_GetCAPurchaseProblemCAMsgPriority: problem_index = [%d], problem = [%d]",
                                problem_index, problem));
                }
                else
                {
                    break; /* All problem UL's are processed*/
                }
            }
        }

        status = OK;
        *msg_priority =highest_msg_priority;
        EPGE_DBG(("VIDEOGUARD_GetCAPurchaseProblemCAMsgPriority: Status = [%d]. Output: Message Priority = [%d], Message Number = [%d]",
                status, *msg_priority, *msg_number));
    }

    return status;
}

BOOLEAN
    VIDEOGUARD_IsCAPersonalBitSet(_in_ UBYTE region_block_index , _in_ USHORT region_bit_location)
    {
        STATUS  status                  = ERROR;
        UBYTE   region_block_count      = 0;
        UBYTE   region_block_size       = 0;
        UBYTE   *region_data_block      = NULL;
        BOOLEAN  is_bit_set             = FALSE;

        EPGE_DBG(("VIDEOGUARD_IsPersonalBitOrRegionalBitSet region_block_index[%d],region_bit_location=[%d]",region_block_index,region_bit_location));
        status = ENGAPIVideoguardGetCARegionBlockProperty(&region_block_count,&region_block_size);
        if ((status == OK) && (region_block_size > 0)&& (region_bit_location < (region_block_size * NO_BITS_IN_BYTE)))
        {
            region_data_block = (UBYTE*)APIMalloc(region_block_size);
            if (region_data_block != NULL)
            {
                status = ENGAPIVideoguardReadCARegionBlock(region_block_index,region_data_block);
                if (status == OK)
                {
                    is_bit_set = (region_data_block[region_bit_location / NO_BITS_IN_BYTE] & (0x01 << (region_bit_location % NO_BITS_IN_BYTE)))?TRUE:FALSE;
                }
                APIFree(region_data_block);
            }
        }
        EPGE_DBG(("VIDEOGUARD_IsPersonalBitOrRegionalBitSet status[%d],is_bit_set=[%d]",status,is_bit_set));
        return is_bit_set;
    }


STATUS VIDEOGUARD_GetCatalogId(_out_ ULONG *catalog_Id)
{
    STATUS  status                  = ERROR;
    UBYTE   region_block_count      = 0;
    UBYTE   region_block_size       = 0;
    UBYTE   *region_data_block      = NULL;
    UBYTE   byte_index              = 0;
    CATALOG_ID_CARD_CONFIG catalog_id_config = {0};

    status = CLIENT_GetCatalogIdCardConfig(&catalog_id_config);
    EPGE_DBG(("VIDEOGUARD_GetCatalogId: CLIENT_GetCatalogIdCardConfig "
              "status[%d] region_block_index[%d] read_index[%d] no_of_bytes[%d]",
              status,
              catalog_id_config.region_block_index,
              catalog_id_config.read_index,
              catalog_id_config.no_of_bytes));

    if((status == OK) && (catalog_id_config.no_of_bytes < CATALOG_ID_MAX_NUM_BYTES))
    {
        status = ENGAPIVideoguardGetCARegionBlockProperty(&region_block_count, &region_block_size);
        EPGE_DBG(("VIDEOGUARD_GetCatalogId: ENGAPIVideoguardGetCARegionBlockProperty status[%d]", status));

        if ((status == OK) && (region_block_size > 0) && (catalog_id_config.region_block_index < region_block_count))
        {
            region_data_block = (UBYTE *)APIMalloc(region_block_size);
            if (region_data_block != NULL)
            {
#ifdef SAFEC_LIB_SUPPORT
                memzero_s(region_data_block, region_block_size);
#else
                memset(region_data_block, 0, region_block_size);
#endif
                status = ENGAPIVideoguardReadCARegionBlock(catalog_id_config.region_block_index, region_data_block);
                EPGE_DBG(("VIDEOGUARD_GetCatalogId: ENGAPIVideoguardReadCARegionBlock status[%d]", status));

                if (status == OK)
                {
                    for(byte_index = 0; byte_index < catalog_id_config.no_of_bytes; byte_index++)
                    {
                        *catalog_Id |= region_data_block[(catalog_id_config.read_index + byte_index)] << (8 * byte_index);
                    }
                }
                EPGE_DBG(("VIDEOGUARD_GetCatalogId: catalog_Id[%x]", *catalog_Id));
                APIFree(region_data_block);
            }
        }
    }
    EPGE_DBG(("VIDEOGUARD_GetCatalogId: status[%d]", status));
    return status;
}

STATUS VIDEOGUARD_HandleBouquetOffsetEMM(_in_ void* payload)
{
    STATUS status = ERROR;
    EMM_BOUQUET_OFFSET_PAYLOAD *payload_data = (EMM_BOUQUET_OFFSET_PAYLOAD*) payload;
    NVRAM_GENERAL_SETTINGS general_settings = {0};
    UBYTE emm_bouquet_offset = 0xFF;

    if (NULL != payload)
    {
        /* bouquet offset 0xFF mean no changes in bouquet */
        if (0xFF != payload_data->bouquet_offset)
        {
            emm_bouquet_offset = 0x01 << payload_data->bouquet_offset;
            EPGE_DBG(("VIDEOGUARD_HandleBouquetOffsetEMM() <New bouquet offset> bit= %d",
                payload_data->bouquet_offset));
        }
        EPGE_DBG(("VIDEOGUARD_HandleBouquetOffsetEMM() New offset =0x%x",
            emm_bouquet_offset));

        status = STORAGE_GetGeneralSettings(&general_settings);
        EPGE_DBG(("VIDEOGUARD_HandleBouquetOffsetEMM() STORAGE_GetGeneralSettings status = %d",
            status));

        if ((OK == status) && (general_settings.emm_based_bouquet_offset != emm_bouquet_offset))
        {
            EPGE_DBG(("VIDEOGUARD_HandleBouquetOffsetEMM() New bouquet offset = %d Old bouquet offset = %d",
                emm_bouquet_offset, general_settings.emm_based_bouquet_offset));

            general_settings.emm_based_bouquet_offset = emm_bouquet_offset;
            status = STORAGE_PutGeneralSettings(&general_settings);
            EPGE_DBG(("VIDEOGUARD_HandleBouquetOffsetEMM()  STORAGE_PutGeneralSettings status = %d",
                status));
        }
    }
    return status;
}

STATUS VIDEOGUARD_EnableIPBouquetFromUPM(_in_ USHORT new_bouquet_id)
{
    STATUS status = ERROR;
    UBYTE count   = 0;
    USHORT current_bouquet_id = INVALID_BOUQUET_ID;
    ADDITIONAL_BOUQUET_INFO bouquet_info[MAX_SUPPORTED_FRONT_ENDS] = {{0}};

    EPGE_DBG(("VIDEOGUARD_EnableIPBouquetFromUPM: bouquet_id[%d]", new_bouquet_id));

    VIDEOGUARD_GetBouquetIDFromFrontEndType(IP_FRONTEND, &current_bouquet_id);
    EPGE_DBG(("VIDEOGUARD_EnableIPBouquetFromUPM: current_bouquet_id[%d]", current_bouquet_id));

    /*  Case#1: First call to VIDEOGUARD_GetBouquetIDFromFrontEndType() returns INVALID_BOUQUET_ID
                in which case we need to commence bouquet acquisition, so control passes to the else case.
                Since current_bouquet_id != new_bouquet_id, this scenario is handled & bouqet ID is updated.
        Case#2: current_bouquet_id & new_bouquet_id are different.
                Next subsequent call will not return INVALID_BOUQUET_ID. Again, only if
                (current_bouquet_id != INVALID_BOUQUET_ID) && (current_bouquet_id != new_bouquet_id),
                we need to disable the previous bouquet acquisition & commence a new one.
        Case#3:current_bouquet_id & new_bouquet_id are same.
                No action should be taken. Fails both if & else case.
    */
    if ((current_bouquet_id != INVALID_BOUQUET_ID) &&
        (current_bouquet_id != new_bouquet_id))
    {
        /* Disable the previous bouquet acquisition */
        bouquet_info[count].bouquet_id = current_bouquet_id;
        bouquet_info[count].source = IP_FRONTEND;
        bouquet_info[count].action = FREE_BOUQUET;
        count++;

        /* Enable the new bouquet */
        bouquet_info[count].bouquet_id = (USHORT)new_bouquet_id;
        bouquet_info[count].source = IP_FRONTEND;
        bouquet_info[count].action = COMMENCE_BOUQUET;
        count++;
    }
    else if (current_bouquet_id != new_bouquet_id)
    {
        bouquet_info[count].bouquet_id = (USHORT)new_bouquet_id;
        bouquet_info[count].source = IP_FRONTEND;
        bouquet_info[count].action = COMMENCE_BOUQUET;
        count++;
    }

    if (count > 0)
    {
        EPGE_DBG(("VIDEOGUARD_EnableIPBouquetFromUPM: Calling APIEnableBouquetEx() for [%d] bouquets", count));
        status = APIEnableBouquetEx(&bouquet_info, count);
        if (OK == status)
        {
            VIDEOGUARD_SetBouquetIDFromFrontEndType(IP_FRONTEND, new_bouquet_id);
        }
    }
    return status;
}

STATUS VIDEOGUARD_EnableBouquet(_in_ USHORT new_bouquet_id,
    _in_ BOOLEAN is_new_bouquet)
{
    STATUS status = ERROR;
    USHORT count = 0;
    USHORT bouquet_id = 0;
    USHORT nv_num_of_front_end = 0;
    ULONG nv_front_end_types[MAX_SUPPORTED_FRONT_ENDS] = {0};
    ADDITIONAL_BOUQUET_INFO bouquets[MAX_SUPPORTED_FRONT_ENDS] = {{0}};

    EPGE_DBG(("VIDEOGUARD_EnableBouquet: bouquet_id[%u] is_new_bouquet[%d]",
        new_bouquet_id, is_new_bouquet));

    status = ENGAPITransportStreamGetFrontEndTypes(nv_front_end_types, &nv_num_of_front_end);

    for(count = 0; count < nv_num_of_front_end && count < MAX_SUPPORTED_FRONT_ENDS; count++)
    {
        status |= VIDEOGUARD_GetBouquetIDFromFrontEndType(nv_front_end_types[count],
            &bouquet_id);
        bouquets[count].bouquet_id = bouquet_id;
        bouquets[count].action = BOUQUET_ID_ACTION_DISABLE;
        bouquets[count].source = nv_front_end_types[count];
    }
    if (status == OK)
    {
        /*Disable the bouquet with Core*/
        status = ActionOnBouquetID(bouquets, count);
    }

    if (is_new_bouquet == TRUE)
    {
        /*sets the new_bouquet_id in the global variable f_active_bouquet_ids[0].*/
        VIDEOGUARD_SetBouquetId(new_bouquet_id);
    }

    for(count = 0; count < nv_num_of_front_end && count < MAX_SUPPORTED_FRONT_ENDS; count++)
    {
        status = VIDEOGUARD_GetBouquetIDFromFrontEndType(nv_front_end_types[count],
            &bouquet_id);
        bouquets[count].bouquet_id = bouquet_id;
        bouquets[count].action = BOUQUET_ID_ACTION_ENABLE;
        bouquets[count].source = nv_front_end_types[count];
    }
    if (status == OK)
    {
        /*Enable the bouquet with Core*/
        status = ActionOnBouquetID(bouquets, count);
    }
#if ((defined FEATURE_METADATA_IMAGE_CACHING) || (defined FEATURE_CHANNEL_LOGO))
        IMAGECACHING_SetImageContentConfigurationSettings();
#endif /* FEATURE_METADATA_IMAGE_CACHING ||  FEATURE_CHANNEL_LOGO */

    EPGE_DBG(("VIDEOGUARD_EnableBouquet : returned : status [%d]", status));
    return status;
}

/* when user tries to watch a PDL trailer, if it is a FTA content, call
   this api before configuring the playback xconnection for the trailer. */
void VIDEOGUARD_CaOverrideClearModePermission(BOOLEAN waiver)
{
    EPGE_DBG(("VIDEOGUARD_CaOverrideClearModePermission: : reset CA clear mode"
        "permission: waiver = %d", waiver));
    if (waiver == TRUE)
    {
        APICaControlClearModePermission(CA_ALLOW_CLEAR_MODE_VIEWING);
        f_CA_waiver_set = TRUE;
    }
    else if ((f_CA_waiver_set == TRUE) && (waiver == FALSE))
    {
        APICaControlClearModePermission(CA_USE_CA_CLEAR_MODE_PERMISSION);
        f_CA_waiver_set = FALSE;
    }
}

CADRM_ENCRYPTION_TYPE VIDEOGUARD_GetEnryptionType(CONTEXT_ID context_id)
{
    LOCATOR locator ={0};
    ULONG local_encrytion_type;
    STREAM_TYPE stream_type = STREAM_TYPE_NONE;
    CADRM_ENCRYPTION_TYPE encryption_type = CADRM_ENCRYPTION_TYPE_CA;

    EPGE_ENTRY_DBG(("VIDEOGUARD_GetEnryptionType"));

    if (XSTATUS_OK == ENGAPIStreamStateGetCurrentDecoderInfoEx(context_id, NULL, &stream_type))
    {
        EPGE_DBG(("VIDEOGUARD_GetEnryptionType: ENGAPIStreamStateGetCurrentDecoderInfo() "
                " stream_type [%d]", stream_type));

        if ((stream_type == STREAM_TYPE_PLAYBACK) || (stream_type == STREAM_TYPE_REVIEWBUFFER_PLAYBACK))
        {
            ENGAPIStreamStateGetCurrentDecoderLocatorEx(context_id, &locator);
            if ((XSTATUS_OK == LPS_API_GetXTVEventEncryptionInfo(&locator, &local_encrytion_type)) &&
                (local_encrytion_type != CADRM_ENCRYPTION_TYPE_INVALID))
            {
                encryption_type = local_encrytion_type;
            }
        }
    }
    EPGE_DBG(("VIDEOGUARD_GetEnryptionType: encryption_type[%x] ", encryption_type));
    return encryption_type;
}
/************************ Low Balance Handling ********************************/

STATUS VIDEOGUARD_HandleSubscriptionExpirationEMM(_in_ void* payload)
{
    STATUS status = ERROR;
    NVRAM_SUBSCRIPTION_EXPIRATION_INFO expiration_info = {0};
    NVRAM_SUBSCRIPTION_EXPIRATION_INFO payload_data = {0};

    EPGE_ENTRY_DBG(("VIDEOGUARD_HandleSubscriptionExpirationEMM"));

    if (payload != NULL)
    {
        f_SE_notification_reason = FEATURE_BIT_MASK_NONE;
        status = STORAGE_GetSubscriptionExpirationInfo(&expiration_info);
        memcpy(&payload_data,&expiration_info,sizeof(NVRAM_SUBSCRIPTION_EXPIRATION_INFO));
        ParseSubscriptionExpirationPayload((UBYTE *)payload, &payload_data);
        EPGE_DBG(("VIDEOGUARD_HandleSubscriptionExpirationEMM: Before: expiration_info.feature_active[0x%x] min_recharge_amount[0x%x]"
            "threshold_format[0x%x] warning_threshold[0x%x] critical_threshold[0x%x] time_of_day[0x%x] periodicity[0x%x]",
            expiration_info.feature_active, expiration_info.min_recharge_amount, expiration_info.threshold_format,
            expiration_info.warning_threshold, expiration_info.critical_threshold, expiration_info.time_of_day,
            expiration_info.periodicity));

        if (status == OK)
        {
            if (expiration_info.feature_active != payload_data.feature_active)
            {
                expiration_info.feature_active = payload_data.feature_active;
                f_SE_notification_reason |= FEATURE_ACTIVE_BIT_MASK;
                EPGE_DBG(("VIDEOGUARD_HandleSubscriptionExpirationEMM: change in feature_active"));
            }
            if (expiration_info.min_recharge_amount != payload_data.min_recharge_amount)
            {
                expiration_info.min_recharge_amount = payload_data.min_recharge_amount;
                f_SE_notification_reason |= RECHARGE_AMOUNT_BIT_MASK;
                EPGE_DBG(("VIDEOGUARD_HandleSubscriptionExpirationEMM: change in min_recharge_amount"));
            }
            if (expiration_info.threshold_format != payload_data.threshold_format)
            {
                expiration_info.threshold_format = payload_data.threshold_format;
                f_SE_notification_reason |= THRESHOLD_BIT_MASK;
                EPGE_DBG(("VIDEOGUARD_HandleSubscriptionExpirationEMM: change in threshold_format"));
            }
            if (expiration_info.warning_threshold != payload_data.warning_threshold)
            {
                expiration_info.warning_threshold = payload_data.warning_threshold;
                f_SE_notification_reason |= THRESHOLD_BIT_MASK;
                EPGE_DBG(("VIDEOGUARD_HandleSubscriptionExpirationEMM: change in warning_threshold"));
            }
            if (expiration_info.critical_threshold != payload_data.critical_threshold)
            {
                expiration_info.critical_threshold = payload_data.critical_threshold;
                f_SE_notification_reason |= THRESHOLD_BIT_MASK;
                EPGE_DBG(("VIDEOGUARD_HandleSubscriptionExpirationEMM: change in critical_threshold"));
            }
            if (expiration_info.time_of_day != payload_data.time_of_day)
            {
                expiration_info.time_of_day = payload_data.time_of_day;
                f_SE_notification_reason |= TIME_OF_DAY_BIT_MASK;
                EPGE_DBG(("VIDEOGUARD_HandleSubscriptionExpirationEMM: change in time_of_day"));
            }
            if (expiration_info.periodicity != payload_data.periodicity)
            {
                expiration_info.periodicity = payload_data.periodicity;
                f_SE_notification_reason |= PERIODICITY_BIT_MASK;
                EPGE_DBG(("VIDEOGUARD_HandleSubscriptionExpirationEMM: change in periodicity"));
            }

            if (f_SE_notification_reason)
            {
                status = STORAGE_PutSubscriptionExpirationInfo(&expiration_info);
            }

            EPGE_DBG(("VIDEOGUARD_HandleSubscriptionExpirationEMM: f_SE_notification_reason[%x] status[%d]",
                f_SE_notification_reason, status));

            EPGE_DBG(("VIDEOGUARD_HandleSubscriptionExpirationEMM: expiration_info.feature_active[0x%x] min_recharge_amount[0x%x]"
                "threshold_format[0x%x] warning_threshold[0x%x] critical_threshold[0x%x] time_of_day[0x%x] periodicity[0x%x]",
                expiration_info.feature_active, expiration_info.min_recharge_amount, expiration_info.threshold_format,
                expiration_info.warning_threshold, expiration_info.critical_threshold, expiration_info.time_of_day,
                expiration_info.periodicity));

            EPGE_DBG(("VIDEOGUARD_HandleSubscriptionExpirationEMM: payload_data.feature_active[0x%x] min_recharge_amount[0x%x]"
                "threshold_format[0x%x] warning_threshold[0x%x] critical_threshold[0x%x] time_of_day[0x%x] periodicity[0x%x]",
                payload_data.feature_active, payload_data.min_recharge_amount, payload_data.threshold_format,
                payload_data.warning_threshold, payload_data.critical_threshold, payload_data.time_of_day,
                payload_data.periodicity));

            if ((status == OK) && f_SE_notification_reason)
            {
                EPGE_DBG(("VIDEOGUARD_HandleSubscriptionExpirationEMM: VIDEOGUARD_MonitorSE"));
                VIDEOGUARD_MonitorSE();
            }
        }
        else
        {
            EPGE_DBG(("VIDEOGUARD_HandleSubscriptionExpirationEMM: NVRAM read failed"));
        }
    }

    EPGE_EXIT_DBG(("VIDEOGUARD_HandleSubscriptionExpirationEMM"));
    return status;
}

static void HandleProcessingAfterSERegistration(void)
{
    STATUS status = ERROR;
    BYTE dummy;
    ULONG timeout = INVALID_TIME;

    if (!f_is_SE_monitor_requested)     /* First time monitoring requested*/
    {
        f_is_SE_monitor_requested = TRUE;
        f_SE_notification_reason = FEATURE_BIT_MASK_NONE; /* Reset notification reason on first time.*/
        /* post self event to break the register context*/
        status = APISendSelfEvent(AP_EV_MISC_START_SE_MONITORING, &dummy, sizeof(dummy));
        EPGE_DBG(("HandleProcessingAfterSERegistration() APISendSelfEvent status[%d]", status));
    }
    else /* Monitoring request has done previously*/
    {
        if (f_is_SE_notification_pending) /*Previous notification pending. */
        {
            /* Notify pending state to EPG and restart monitoring */
            SetSENotificationTimer(timeout); /* Zero timer to change the context */
        }
        else if(CLIENT_NotiyLowBalanceThresholdState()== TRUE)
        {
            RestartSENotificationTimer(timeout);
            SetSENotificationTimer(timeout); /* Zero timer to change the context */
        }else
        {
            /* Monitoring in progress. Do nothing */
        }

    }
}


/* Callback from the subscription expiration for native layer*/
void ENGAPIVideoguardRegisterSEHandler(_in_ SubscriptionExpirationHandler handler)
{
    EPGE_ENTRY_DBG(("ENGAPIVideoguardRegisterSEHandler"));

    NotifySubscriptionExpirationHandler = handler;
    EPGE_DBG(("ENGAPIVideoguardRegisterSEHandler:Input: Handler Address[0x%x] ", handler));
    if (handler != NULL)
    {
        HandleProcessingAfterSERegistration();
    }

    EPGE_EXIT_DBG(("ENGAPIVideoguardRegisterSEHandler"));
}

/* Callback from the subscription expiration for System Module */
void ENGAPIVideoguardRegisterTMSSEHandler(_in_ SubscriptionExpirationHandler handler)
{
    EPGE_ENTRY_DBG(("ENGAPIVideoguardRegisterTMSSEHandler"));

    NotifySubscriptionExpirationTMSHandler = handler;
    EPGE_DBG(("ENGAPIVideoguardRegisterTMSSEHandler:Input: Handler Address[0x%x] ", handler));
    if (handler != NULL)
    {
        HandleProcessingAfterSERegistration();
    }

    EPGE_EXIT_DBG(("ENGAPIVideoguardRegisterTMSSEHandler"));
}

void VIDEOGUARD_MonitorSE(void)
{
    STATUS status = ERROR;
    NVRAM_SUBSCRIPTION_EXPIRATION_INFO expiration_info = {0};

    if (f_is_SE_monitor_requested && f_subscription_end_date && (APPBASE_IsSystemTimeAvailable()))
    {
        UpdateLowBalanceInfo();
        status = STORAGE_GetSubscriptionExpirationInfo(&expiration_info);
        EPGE_DBG(("VIDEOGUARD_MonitorSE: STORAGE_GetSubscriptionExpirationInfo: status = %d", status));
        if (status == OK)
        {
            f_is_SE_monitor_started = TRUE;
            HandleThresholdNotification();
        }
    }
    else
    {
        EPGE_DBG(("VIDEOGUARD_MonitorSE: f_is_SE_monitor_requested[%d] f_subscription_end_date[%d]"
            ,f_is_SE_monitor_requested, f_subscription_end_date));
    }
}

ULONG ENGAPIVideoguardGetSubscriptionEndDate(void)
{
    return f_subscription_end_date;
}

BOOLEAN VIDEOGUARD_IsSEMonitorStartRequired(void)
{
    return ((TRUE == f_is_SE_monitor_requested) && (FALSE == f_is_SE_monitor_started));
}

void ENGAPIVideoguardSetExpirationDetailsViewed(void)
{
    STATUS      status          = ERROR;
    NVRAM_PREPAID_SERVICE_EXPIRATION nv_prepaid_ser_exp = {0};
    NDS_TIME    nds_time        = {0};
    ULONG       notify_time     = 0;
    USHORT      prepaid_index   = 0;

    EPGE_DBG(("ENGAPIVideoguardSetExpirationDetailsViewed"));

    if (NULL != f_prepaid_service_exp_cache)
    {
        TIMEUTIL_GetUtcNdsCurrentTime(&nds_time);

        /*
         * Increase the next notify time to exact d days by taking only date
         * and ignoring seconds. i.e., Next notify time will be exact of 00:00 AM.
         */
        status = STORAGE_GetPrepaidServiceExpirationInfo(&nv_prepaid_ser_exp);
        if(OK == status)
        {
            nds_time.mjd += nv_prepaid_ser_exp.periodicity;
            nds_time.mutc = 0;

            /* Convert the notify time to seconds */
            status = APINdsTimeToAnsiTimeType(&nds_time, &notify_time);

            status |= GetCurrentPrepaidServiceExpirationSlotIndex(&prepaid_index);
            if (status == OK)
            {
                f_prepaid_service_exp_cache[prepaid_index].periodicity_date = notify_time;
            }
        }
    }

    EPGE_DBG(("ENGAPIVideoguardSetExpirationDetailsViewed: ca_service_id[%d] next notify time[%d]",
               f_prepaid_ca_service_id, notify_time));
}

#ifdef FEATURE_ENABLE_QR_CODE_SUPPORT
STATUS ENGAPIVideoguardRequestQRCode(_in_ USHORT request_type, _in_ TAG *option_tag, _in_ DVB_EVENT_REF evt_ref)
{
    STATUS status = ERROR;
    BITMAP_IMAGE *bm_image = NULL;
    QR_CODE_REQ_INFO req_info = {QR_CODE_REQ_TYPE_UNDEFINED, {NULL}};
    QR_CODE_PURCHASE_INFO purchase_info = {{0}, NULL};

    EPGE_ENTRY_DBG(("ENGAPIVideoguardRequestQRCode:"));

    if(NULL != option_tag)
    {
        /* Free this memory in QR code respose handler */
        status = AllocateAndInitializeBMImage(&bm_image);

        if (OK == status)
        {
            req_info.req.purchase_info = &purchase_info;
            req_info.req_type = (QR_CODE_REQ_TYPE)request_type;
            req_info.req.purchase_info->event_ref = evt_ref;
            req_info.req.purchase_info->purchase_option_tag = option_tag;

            status = (STATUS)APICaGenerateQRCodeBM(&req_info, (UBYTE *)bm_image, MAX_SIZE_OF_QR_CODE_BM_DATA, MIN_SIZE_OF_PALETTE);
            if (OK != status)
            {
                FreeBMImage(bm_image);
            }
        }
    }

    EPGE_DBG(("ENGAPIVideoguardRequestQRCode:APICaGenerateQRCodeBM: status = %d",status));
    EPGE_EXIT_DBG(("ENGAPIVideoguardRequestQRCode:"));

    return status;
}
#endif /* FEATURE_ENABLE_QR_CODE_SUPPORT */

#ifdef FEATURE_HYBRID_SERVICE_LIST
/*Method to changes the bouquet based on the old front ends (stored in the NVRAM) and
new front ends (requested by application to store in NVRAM)*/
void VIDEOGUARD_ChangeBouquet(_in_ ULONG *old_front_end_types,
    _in_ USHORT old_num_of_front_end, _in_ ULONG *new_front_end_type,
    _in_ USHORT new_num_of_front_end)
{
    STATUS status = ERROR;
    USHORT count = 0;
    USHORT bouquet_id = 0;
    USHORT bouquet_index = 0;
    ADDITIONAL_BOUQUET_INFO bouquets[MAX_SUPPORTED_FRONT_ENDS] = {{0}};
    BOOLEAN set_new_ip_bouquet = FALSE;
    ADDITIONAL_BOUQUET_INFO ip_bouquet = {0};

    EPGE_DBG(("VIDEOGUARD_ChangeBouquet"));

    if ((old_front_end_types == NULL) && (new_front_end_type == NULL))
    {
        return;
    }

    /*Handling the conditions where number of stored frontends are one(either SAT or IP) and
    requested frontends to store in NVRAM are either one or two (SAT, IP or HYB (SAT & IP))*/
    if (old_num_of_front_end == 1)
    {
        for(count = 0; count < new_num_of_front_end && count < MAX_SUPPORTED_FRONT_ENDS
            && bouquet_index < MAX_SUPPORTED_FRONT_ENDS; count++)
        {
            if (old_front_end_types[0] != new_front_end_type[count])
            {
                if (new_num_of_front_end == 1)
                {
                    status = VIDEOGUARD_GetBouquetIDFromFrontEndType(
                        old_front_end_types[0], &bouquet_id);
                    /*If the number of old front ends and number of new front ends
                    have same value (one) and if both of these front ends are different
                    then old front end type is disabled first.*/
                    bouquets[bouquet_index].action = BOUQUET_ID_ACTION_DISABLE;
                    /* if previous front end was IP and if CLIENT_USE_BOUQUET_OFFSET_FOR_IP_MODE is defined as FALSE
                    then the bouquet id which was set previously will be f_active_bouquet_ids[0] i.e. without offset*/
                    if ((FALSE == CLIENT_UseBouquetOffsetForIPMode()) && (IP_FRONTEND == old_front_end_types[0]))
                    {
                        bouquet_id = f_active_bouquet_ids[0];
                    }
                    bouquets[bouquet_index].bouquet_id = bouquet_id;
                    bouquets[bouquet_index].source = old_front_end_types[0];
                    bouquet_index++;
                }
                status = VIDEOGUARD_GetBouquetIDFromFrontEndType(
                    new_front_end_type[count],&bouquet_id);
                /* Enable the bouquet id for new front end.*/
                bouquets[bouquet_index].action = BOUQUET_ID_ACTION_ENABLE;
                bouquets[bouquet_index].bouquet_id = bouquet_id;
                bouquets[bouquet_index].source = new_front_end_type[count];
                bouquet_index++;
            }
            else if ((IP_FRONTEND == old_front_end_types[0]) && (FALSE == CLIENT_UseBouquetOffsetForIPMode()))
            {
                 /* bouquet set for IP front end while in hybrid and while in pure IP are different */
                set_new_ip_bouquet = TRUE;

                /*Disable old boquet for IP front end.*/
                bouquets[bouquet_index].action = BOUQUET_ID_ACTION_DISABLE;
                bouquets[bouquet_index].bouquet_id = f_active_bouquet_ids[0];
                bouquets[bouquet_index].source = IP_FRONTEND;
                bouquet_index++;

                /*Enable new boquet for IP front end.*/
                ip_bouquet.action = BOUQUET_ID_ACTION_ENABLE;
                ip_bouquet.bouquet_id = f_active_bouquet_ids[0] + CLIENT_GetBouquetOffsetForHybrid ();
                ip_bouquet.source = IP_FRONTEND;
            }
        }
    }
    /*Handling the conditions where number of stored frontends are two(HYB (SAT and IP) and
    requested frontends to store in NVRAM are one (SAT or IP)*/
    else if ((old_num_of_front_end == MAX_SUPPORTED_FRONT_ENDS)
        && (new_num_of_front_end == 1))
    {
        for(count = 0; count < old_num_of_front_end&& count < MAX_SUPPORTED_FRONT_ENDS
            && bouquet_index < MAX_SUPPORTED_FRONT_ENDS; count++)
        {
            if (old_front_end_types[count] != new_front_end_type[0])
            {
                status = VIDEOGUARD_GetBouquetIDFromFrontEndType(
                    old_front_end_types[count],&bouquet_id);
                /*Disable the old front end.*/
                bouquets[bouquet_index].action = BOUQUET_ID_ACTION_DISABLE;
                bouquets[bouquet_index].bouquet_id = bouquet_id;
                bouquets[bouquet_index].source = old_front_end_types[count];
                bouquet_index++;
            }
            /* for IP frontend check whether the bouquet set during hybrid mode is same as what
              is needed to be set while in pure IP */
            else if ((IP_FRONTEND == new_front_end_type[0]) && (FALSE == CLIENT_UseBouquetOffsetForIPMode()))
            {
                /* bouquet set for IP front end while in hybrid and while in pure IP are different */
                set_new_ip_bouquet = TRUE;

                /*Disable old boquet for IP front end.*/
                bouquets[bouquet_index].action = BOUQUET_ID_ACTION_DISABLE;
                bouquets[bouquet_index].bouquet_id = f_active_bouquet_ids[0] + CLIENT_GetBouquetOffsetForHybrid ();
                bouquets[bouquet_index].source = IP_FRONTEND;
                bouquet_index++;

                /*Enable new boquet for IP front end.*/
                ip_bouquet.action = BOUQUET_ID_ACTION_ENABLE;
                ip_bouquet.bouquet_id = f_active_bouquet_ids[0];
                ip_bouquet.source = IP_FRONTEND;
            }
        }
    }

    if (status == OK)
    {
        ActionOnBouquetID(bouquets, bouquet_index);
        if (TRUE == set_new_ip_bouquet)
        {
            ActionOnBouquetID(&ip_bouquet, 1);
        }
    }
}

#endif /*FEATURE_HYBRID_SERVICE_LIST*/

STATUS VIDEOGUARD_HandlePrepaidServiceExpirationEMM(_in_ void* payload)
{
    STATUS status = ERROR;
    NVRAM_PREPAID_SERVICE_EXPIRATION nv_prepaid_ser_exp = {0};
    NVRAM_PREPAID_SERVICE_EXPIRATION payload_prepaid_ser_exp = {0};

    EPGE_DBG(("VIDEOGUARD_HandlePrepaidServiceExpirationEMM"));
    if (NULL != payload)
    {
        status = STORAGE_GetPrepaidServiceExpirationInfo(&nv_prepaid_ser_exp);

        if (OK == status)
        {
            status = ParsePrepaidServiceExpirationPayload(
                            (UBYTE *)payload, &payload_prepaid_ser_exp);

            if ((OK == status) &&
                ((nv_prepaid_ser_exp.start_date != payload_prepaid_ser_exp.start_date) ||
                (nv_prepaid_ser_exp.threshold_days != payload_prepaid_ser_exp.threshold_days) ||
                (nv_prepaid_ser_exp.timeout != payload_prepaid_ser_exp.timeout) ||
                (nv_prepaid_ser_exp.periodicity != payload_prepaid_ser_exp.periodicity)))
            {
                nv_prepaid_ser_exp.start_date = payload_prepaid_ser_exp.start_date;
                nv_prepaid_ser_exp.threshold_days = payload_prepaid_ser_exp.threshold_days;
                nv_prepaid_ser_exp.timeout = payload_prepaid_ser_exp.timeout;
                nv_prepaid_ser_exp.periodicity = payload_prepaid_ser_exp.periodicity;

                /* Current EMM data is having difference wrt NVRAM data. So update NVRAM */
                status = STORAGE_PutPrepaidServiceExpirationInfo(&nv_prepaid_ser_exp);
                EPGE_DBG(("VIDEOGUARD_HandlePrepaidServiceExpirationEMM: STORAGE_PutPrepaidServiceExpirationInfo, status[%d]", status));
            }
        }
    }

    return status;
}

/* ULive00884463: To update purchase status data, once we purchase Xpush event when it is currently playing back */
void VIDEOGUARD_UpdatePurchaseStatus(DVB_EVENT_REF *event_ref)
{
    DVB_EVENT_REF ev_ref = *event_ref;
       CONTEXT_ID context_id = CONTEXT_ID_INVALID;
       STATUS status = ERROR;
        USHORT context_index = 0;

        status = ENGAPIContextGetPrimaryContextID(&context_id);
        if (OK == status)
        {
            GetIndexFromContextID(context_id, &context_index);
        }
    if ((!IS_INVALID_EVENT(ev_ref)) && (APPBASE_CompareDVBEventRef(event_ref, &(f_current_videguard_ca_data.context_ca_data[context_index].cadrm_viewing_status.generic_event_ref.event_ref.dvb_ref))))
        f_current_videguard_ca_data.context_ca_data[context_index].current_purchase_status.purchasable =PURCHASE_STATUS_NONE;
}

STATUS
    VIDEOGUARD_GetDefaultPrivateData(TAG *data)
    {
        STATUS status = ERROR;
        CONTEXT_ID context_id = CONTEXT_ID_INVALID;

        if (NULL != data)
        {
            status = ENGAPIContextGetPrimaryContextID(&context_id);
            *data = (TAG)(ULONG)context_id;
        }

        return status;
}

STATUS VIDEOGUARD_IsSystemStateUpdateRequired(TAG tag, BOOLEAN *update)
    {
        STATUS status = ERROR;
        CONTEXT_ID context_id = CONTEXT_ID_INVALID;

        if ((update != NULL) && (OK == ENGAPIContextGetPrimaryContextID(&context_id)))
        {
            status = OK;
            if ((CONTEXT_ID)(ULONG)tag == context_id)
            {
                *update = TRUE;
            }
            else
            {
                *update = FALSE;
            }
        }

        return status;
    }

USHORT VIDEOGUARD_GetBouquetOffsetForHybrid (void)
{
    USHORT offset = 0;
#if(defined FEATURE_HYBRID_SERVICE_LIST || defined FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST)
    USHORT  num_of_front_end = 0;
    ULONG front_end_types[MAX_SUPPORTED_FRONT_ENDS] = {0};
    BOOLEAN use_offset = TRUE;

    if (OK == ENGAPITransportStreamGetFrontEndTypes(front_end_types, &num_of_front_end))
    {
        /* If only IP frontend is set then check whether offset need to be added based on client config */
        if ((1== num_of_front_end) && (IP_FRONTEND == front_end_types[0]))
        {
            use_offset = CLIENT_UseBouquetOffsetForIPMode();
        }
    }
    if (TRUE == use_offset)
    {
        offset = CLIENT_GetBouquetOffsetForHybrid();
    }
#endif
    return offset;
}

#ifdef FEATURE_ENABLE_QR_CODE_SUPPORT
STATUS VIDEOGUARD_HandleQRCodeCallbackEMM(_in_ void *payload)
{
    STATUS status = ERROR;
    UBYTE update_status = 0;
    USHORT mode = 0;
    PPV_TYPE ppv_type = PPV_TYPE_UNKNOWN;

    if (NULL != payload)
    {
        ParseQRCodeCallbackPayload((UBYTE *)payload, &update_status, &mode);
        status = MapPpvModeToPpvType(mode, &ppv_type);
        EPGE_DBG(("VIDEOGUARD_HandleQRCodeCallbackEMM: update_status = %d, mode = %d, ppv_type = %d",
                update_status, mode, ppv_type));
        if ((OK == status) && (NULL != NotifyPurchaseCredentialUpdateHandler))
        {
            EPGE_DBG(("VIDEOGUARD_HandleQRCodeCallbackEMM: NotifyPurchaseCredentialUpdateHandler"));
            NotifyPurchaseCredentialUpdateHandler(update_status, ppv_type);
        }
        else
        {
            EPGE_DBG(("VIDEOGUARD_HandleQRCodeCallbackEMM: NotifyPurchaseCredentialUpdateHandler not registered!!!"));
        }
    }

    EPGE_DBG(("VIDEOGUARD_HandleQRCodeCallbackEMM: status = %d",status));
    return status;
}
#endif /* FEATURE_ENABLE_QR_CODE_SUPPORT */

STATUS VIDEOGUARD_GetVGViewingProblemMsgPriority(_in_ ULONG* problem,
    _in_ USHORT type, _out_ ULONG *msg_priority, _out_ ULONG *msg_number)
{
    STATUS status = ERROR;

    EPGE_DBG(("VIDEOGUARD_GetVGViewingProblemMsgPriority: Input: ca_problem = [%x],"
                "OutParam msg_priority Address = [0x%x]",*problem, msg_priority));

    if ((problem != NULL) && (msg_priority != NULL))
    {
        *msg_number = APP_CA_MSG_CLEAR;
        *msg_priority = 0;
        EPGE_DBG(("VIDEOGUARD_GetVGViewingProblemMsgPriority: "
                                                    "problem = [%d]",problem));

        GetHighestMsgPriority( problem, type, msg_number, msg_priority);
        status = OK;

        EPGE_DBG(("VIDEOGUARD_GetVGViewingProblemMsgPriority: "
                "Status = [%d]. Output: Message Priority = [%d], "
                "Message Number = [%lu]", status, *msg_priority, *msg_number));
    }
    return status;
}

#ifdef FEATURE_TIME_BASED_BLOCK
static STATUS HandleTimeBasedBlockNotification(_in_ PL_TIME_BASED_BLOCKED_STATUS *payload)
{
    STATUS status = ERROR;
    USHORT list_index = 0;
    LOCATOR loc = {0};

    if (payload == NULL)
    {
        EPGE_ERROR_DBG((" HandleTimeBasedBlockNotification input  Payload is NULL"));
        return status;
    }

    status = GetIndexFromContextID( payload->context_id, &list_index);
    if (status == OK)
    {
        /* Exit interactive application if tbb mode is blocked*/
       if ((TIME_BASED_BLOCKED_STATE_BLOCKED == ENGAPITimeBasedBlockGetCurrentState())
           && (A_ITV == ENGAPIStatesGetApplicationType()))
        {
            EPGE_DBG(("HandleTimeBasedBlockNotification: ITV is active"));
            ENGAPIAppStateSetLastITVExitEvent(AP_EV_EPG_RESTRICTION_TIME_BASED_BLOCKED);
            status = ApplicationExitInteractive();
            EPGE_DBG(("HandleTimeBasedBlockNotification "
                "ApplicationExitInteractive status [%d]", status));
        }

        GetCurrentLocator(list_index, &loc);
        NotifyVGStatus(payload->context_id, EVENT_CURRENT, &loc, PURCHASE_STATUS_NONE, TRUE,
            AP_EV_EPG_RESTRICTION_TIME_BASED_BLOCKED);
    }

    EPGE_DBG(("HandleTimeBasedBlockNotification: status %d", status));
    return status ;
}
#endif

STATUS VIDEOGUARD_GetCARegionData(_in_ UBYTE region_block_index, _out_ UBYTE **region_data)
{
    UBYTE   region_block_count = 0;
    UBYTE   region_block_size  = 0;
    STATUS  status             = ERROR;
    EPGE_ENTRY_DBG(("VIDEOGUARD_GetCARegionData"));

    /*Below check is added because if the query is made when the card is not
    present we should return error. We cannot use card_status because in case
    of card removal first engine will recieve personal bit modified notification
    then only it recieves card status notification. This API will return error
    when called when card is not present*/
    status = APICaRegionGetProperties(&region_block_count, &region_block_size);
    if(status == OK)
    {
        if (region_block_index == CARD_PERSONAL_AREA_A)
        {
            *region_data = f_region_a_data_block;
        }
        else if (region_block_index == CARD_PERSONAL_AREA_B)
        {
            *region_data = f_region_b_data_block;
        }
        else if (region_block_index == CARD_PERSONAL_AREA_C)
        {
            *region_data = f_region_c_data_block;
        }
        else if (region_block_index == CARD_PERSONAL_AREA_D)
        {
            *region_data = f_region_d_data_block;
        }
        else
        {
            EPGE_ERROR_DBG(("VIDEOGUARD_GetCARegionData: Invalid region_block_index"));
            status = ERROR;
        }
    }
    EPGE_EXIT_DBG(("VIDEOGUARD_GetCARegionData"));

    return status;
}

STATUS VIDEOGUARD_HandlePassiveStandby(_in_ OPERATING_MODES mode)
{
    STATUS status = OK;
    CONTEXT_ID context_id_list[EPGE_MAX_NUMBER_OF_CONTEXTS] = {0};
    USHORT loop_index = 0;
#ifdef FEATURE_HDMI_ENABLER
    HDMI_SERVICE_AUTHORIZED_DATA hdmi_ser_def = HDMI_SERVICE_AUTHORIZED_DATA_DEFAULT_VALUE;
#endif /*FEATURE_HDMI_ENABLER*/
    /* Clear all CA related data. On wakeup from PSS verifier notifies all CA data */
    if (SHUTDOWN_MODE == mode)
    {
        /* Dont clear the context id */
        for (loop_index = 0; loop_index < EPGE_MAX_NUMBER_OF_CONTEXTS; loop_index++)
        {
            context_id_list[loop_index] = f_current_videguard_ca_data.context_ca_data[loop_index].context_id;
        }

        memset(&f_current_videguard_ca_data, 0, sizeof (f_current_videguard_ca_data));

        for (loop_index = 0; loop_index < EPGE_MAX_NUMBER_OF_CONTEXTS; loop_index++)
        {
            f_current_videguard_ca_data.context_ca_data[loop_index].context_id = context_id_list[loop_index];
        }
#ifdef FEATURE_HDMI_ENABLER
        f_hdmi_service_authorized_data = hdmi_ser_def;
#endif /* FEATURE_HDMI_ENABLER */
        memset(f_over_air_ca_msg, 0, APP_CA_MSG_TEXT_MAX_SIZE);
    }
    else if (STANDBY_MODE == mode)/* wakeup */
    {
        f_current_videguard_ca_data.card_status.card_status = CA_CARD_READY;
#ifdef FEATURE_DRM_SUPPORT
        f_current_videguard_ca_data.drm_sac_status.sac_status.sac_error_type = VGDRM_SAC_STATUS_OK;
#endif
        f_current_videguard_ca_data.ca_region_config.region_code = INVALID_REGION_ID;
    }

    return status;
}

/*****************************Static Functions******************************/
/* Common notification function */

static void NotifyContextStatusChange(_in_ CONTEXT_ID context_id, _in_ ULONG event )
{
    ULONG app_event = 0;

    if (OK == ConvertCAEventToAppEvent(event, &app_event))
    {
        CONTEXT_NotifyApplicationStatusChange(context_id, app_event);
    }
}

static void NotifyCAStatusToTMS(_in_ ULONG event, _in_ CONTEXT_ID context_id)
{
    ULONG msg_num = 0;
    USHORT context_index = 0 ;

    if (NULL != TMSCAhandler)
    {
        if ((OK == GetIndexFromContextID(context_id, &context_index)) &&
            (OK == GetAppCAMsg(context_index, &msg_num)))
        {
            EPGE_DBG(("NotifyCAStatusToTMS to APP: event = 0x%x, "
                "   context_id = %u, msg_num = %u",event, context_id, msg_num));

            /* Currently only the CA message number being notified to application,
             * the payload will be extended based on the requirements in future
             */
            TMSCAhandler(context_id, msg_num);
        }
    }

    return;
}

static void NotifyCAStatusToVC(_in_ ULONG event, _in_ CONTEXT_ID context_id)
{
    ULONG msg_num = 0;
    USHORT context_index = 0 ;

    EPGE_DBG(("NotifyCAStatusToTMS to VC: event = 0x%x, context_id = %u", event, context_id));

    if (NULL != pVCAStatusHandler)
    {
        if ((OK == GetIndexFromContextID(context_id, &context_index)) &&
            (OK == GetAppCAMsg(context_index, &msg_num)))
        {
            EPGE_DBG(("NotifyCAStatusToTMS to VC: msg_num = %u", msg_num));

            /* Currently only the CA message number being notified to application,
             * the payload will be extended based on the requirements in future
             */
            pVCAStatusHandler(context_id, msg_num);
        }
    }
    return;
}


static void
    NotifyVGStatus(_in_ CONTEXT_ID context_id, _in_ USHORT notification_type, _in_ LOCATOR* locator,
        _in_ USHORT purchase_status, _in_ BOOLEAN notify, _in_ ULONG event )
    {
        CONTEXT_ID primary_context_id = CONTEXT_ID_INVALID;
        STATUS status = ERROR;
#ifdef ENABLE_FP_MONITORING
        USHORT context_index = 0;
        ULONG msg_num = APP_CA_MSG_CLEAR;
        FP_MONITOR_EVENT_PAYLOAD fp_payload = {0};
#endif

        EPGE_DBG(("NotifyVGStatus: Input - Type = %d,  Locator: Type = %d, Purchase Status = %d, context_id = %d", \
        notification_type, locator->loc_type, purchase_status, context_id));
        status = ENGAPIContextGetPrimaryContextID(&primary_context_id);

        /* send card status callback notification to dai-sdk either CARD_REMOVED/CARD_INSERTED*/
/* BEGIN_IRIS_LIVE  */
/* PURPOSE:  To handle card present status  to IRIS-WRAPPER and IRIS-SDK Client */
#if defined (FEATURE_DAI_SDK) || defined (IRIS_LIVE)
        if(event == EV_CA_CARD_STATUS)
        {
            if(f_current_videguard_ca_data.card_status.card_status == CA_CARD_REMOVED)
            {
                EPGE_DBG(("NotifyVGStatus: card status:%u",f_current_videguard_ca_data.card_status.card_status));
                APIDaiSdkSetCAInfo(E_XCONN_DAI_SESSION_CA_INFO_TYPE_CARD_REMOVED);
            }
            else if(f_current_videguard_ca_data.card_status.card_status == CA_CARD_READY)
            {
                 EPGE_DBG(("NotifyVGStatus: card status:%u",f_current_videguard_ca_data.card_status.card_status));
                 APIDaiSdkSetCAInfo(E_XCONN_DAI_SESSION_CA_INFO_TYPE_CARD_INSERTED);
            }
        }
#endif
/* END_IRIS_LIVE  */

        /* To notify CA status through TMS to applications */
        if (TMSCAhandler != NULL)
        {
            NotifyCAStatusToTMS(event, context_id);
        }

        if (pVCAStatusHandler != NULL)
        {
            NotifyCAStatusToVC(event, context_id);
        }

        if( NotifyVGStatusHandler != NULL )
        {
                /*The below part is to notify VideoGuard listener*/
            if((( notification_type == EVENT_CURRENT) &&
                        (event != EV_CA_EVENT_PURCHASE_STATUS))||
                ((notification_type == EVENT_FUTURE ) &&
                        (event == EV_CA_EVENT_PURCHASE_STATUS)))
            {
                EPGE_DBG((" NotifyVGStatusChange "));
                NotifyVGStatusChange( event, context_id );
            }
        }
        else if((NotifyCAStatusHandler != NULL) && (OK == status) && (context_id == primary_context_id))
        {
            EPGE_DBG((" NotifyCAStatusHandler "));
            NotifyCAStatusHandler(notification_type, locator, purchase_status);
        }
        else
        {
            EPGE_DBG(("NOTICE: cannot notify CA/VG Status to app, as handler is not registered"));
        }

#ifdef ENABLE_FP_MONITORING
        if (OK == GetIndexFromContextID(primary_context_id, &context_index))
        {
           GetAppCAMsg(context_index, &msg_num);
        }
        /* Handle CA message display for FP monitoring */
        fp_payload.ca_msg_num = msg_num;
        FPMONITOR_HandleEvent(FP_MONITOR_EVENT_CA_PROBLEM, &fp_payload);
#endif

        /* The below part is to notify context listeners */
        NotifyContextStatusChange( context_id, event );

        UpdateLastCAEvent(event, notification_type, *locator, purchase_status);
    }

/* EV_CA_EVENT_ACCOUNT_CONFIG internal handler function */
static STATUS
    HandleCAStatus_CA_EVENT_ACCOUNT_CONFIG (_in_ PL_CA_EVENT_ACCOUNT_CONFIG *payload)
    {
        STATUS              status          = OK;

        EPGE_DBG(("HandleCAStatus_CA_EVENT_ACCOUNT_CONFIG: Input Payload: Num IPPV = %d, \
                   Num Sub Records = %d, Num Account Slots = %d", payload->number_of_ippv_records, \
                   payload->number_of_sub_records, payload->number_of_account_slots));

        /* Update the master VIDEOGUARD_CA_DATA structure */
        memcpy((void *)&(f_current_videguard_ca_data.event_account_config),
               (const void *)payload, sizeof(PL_CA_EVENT_ACCOUNT_CONFIG));

        InitPrepaidServiceExpirationCache();

        EPGE_DBG(("HandleCAStatus_CA_EVENT_ACCOUNT_CONFIG, return status = %d", status));
        return status;
    }

static void ClearEventViewingStatus(_in_ USHORT context_index)
{
    UBYTE counter = 0;
    USHORT loop_index = 0;

    EPGE_DBG(("ClearEventViewingStatus: encryption_type = %u",f_current_videguard_ca_data.context_ca_data[context_index].cadrm_viewing_status.encryption_type));

    /* Clear according to service encryption type */
    memset(&(f_current_videguard_ca_data.context_ca_data[context_index].cadrm_viewing_status), 0, sizeof(PL_CADRM_VIEWING_STATUS));

    /* Clear the problem of all individual components. */
    for( loop_index = 0 ; loop_index < MAX_CA_VIEWING_STATUS_WORDS; loop_index++)
    {
        while(counter < MAX_NUM_COMPONENTS)
        {
            f_current_videguard_ca_data.context_ca_data[context_index].ca_component_viewing_status.comp_viewing_problem.ca[loop_index][counter] = 0;
            ++counter;
        }
        counter = 0;
    }

    f_current_videguard_ca_data.context_ca_data[context_index].ca_component_viewing_status.ca_current_primary_component = INVALID_COMPONENT_TYPE;
    f_current_videguard_ca_data.context_ca_data[context_index].ca_component_viewing_status.ca_current_secondary_component = INVALID_COMPONENT_TYPE;

    f_current_videguard_ca_data.context_ca_data[context_index].is_valid_event_viewing_status = FALSE;
}

static void
    SetEventViewingStatus(_in_ CONTEXT_CA_DATA *context_data, _in_ PL_CADRM_VIEWING_STATUS *payload)
    {
        memcpy((void *)&(context_data->cadrm_viewing_status),
        (const void *)payload, sizeof(PL_CADRM_VIEWING_STATUS));
        context_data->is_valid_event_viewing_status = TRUE;
        return;
    }

static void NotifyVGStatusChange( _in_ ULONG event, _in_ CONTEXT_ID context_id )
{
    USHORT status = ERROR ;
    ULONG msg_num = 0;
    USHORT context_index = 0 ;
    VG_STATUS_EVENT_TYPE event_type = VG_EVENT_TYPE_NONE;

    EPGE_DBG(("NotifyVGStatusChange: Entry"));

    if( NotifyVGStatusHandler != NULL )
    {
        EPGE_DBG(("NotifyVGStatusChange:"));
        if( (OK == GetIndexFromContextID(context_id, &context_index)) &&
                                (OK == GetAppCAMsg( context_index, &msg_num )))
        {
            EPGE_DBG(("NotifyVGStatusChange:msg_num = %lu",msg_num));
            switch(event)
            {
                case EV_CA_CARD_STATUS :
                    event_type = VG_EVENT_TYPE_CARD_STATUS ;
                    status = (USHORT)(f_current_videguard_ca_data.card_status.card_status);
                    EPGE_DBG(("NotifyVGStatusChange: VG_EVENT_TYPE_CARD_STATUS"));
                break;
                case EV_CA_CHAIN_STATUS:
                    event_type = VG_EVENT_TYPE_CARD_STATUS ;
                    status = (USHORT)(f_current_videguard_ca_data.card_chain_data.in_use_status);
                    EPGE_DBG(("NotifyVGStatusChange: VG_EVENT_TYPE_CARD_STATUS"));
                break;
                case EV_CA_MSG_DISPLAY :
                    event_type = VG_EVENT_TYPE_CARD_STATUS ;
                    status = (USHORT)(f_current_videguard_ca_data.osd_msg.msg_number);
                    EPGE_DBG(("NotifyVGStatusChange: VG_EVENT_TYPE_CARD_STATUS"));
                break;
                case EV_CA_EXTENDED_MSG_DISPLAY :
                    event_type = VG_EVENT_TYPE_CARD_STATUS ;
                    status = (USHORT)(f_current_videguard_ca_data.osd_msg.msg_number);
                    EPGE_DBG(("NotifyVGStatusChange: VG_EVENT_TYPE_CARD_STATUS"));
                break;

#ifdef FEATURE_DRM_SUPPORT
                case EV_CA_CADRM_SAC_STATUS:
                    event_type = VG_EVENT_TYPE_SAC_STATUS ;
                    status = (USHORT)(f_current_videguard_ca_data.drm_sac_status.sac_status.sac_error_type) ;
                    EPGE_DBG(("NotifyVGStatusChange: EV_CA_CADRM_SAC_STATUS"));
                break;
#endif
                case EV_CA_CARD_CONFIG_EX:
                    event_type = VG_EVENT_TYPE_CA_SYSTEM_STATUS ;
                    status = CA_SYSTEM_NOTIFICATION_CA_CARD_CONFIG_EX ;
                    EPGE_DBG(("NotifyVGStatusChange: EV_CA_CARD_CONFIG_EX"));
                break;
                case EV_CA_PERSONAL_BIT_MODIFIED:
                    event_type = VG_EVENT_TYPE_CA_SYSTEM_STATUS ;
                    status = CA_SYSTEM_NOTIFICATION_PERSONAL_BIT_MODIFIED ;
                    EPGE_DBG(("NotifyVGStatusChange: EV_CA_PERSONAL_BIT_MODIFIED"));
                break;
                case EV_CA_EXTENDED_CONFIG:
                    event_type = VG_EVENT_TYPE_CA_SYSTEM_STATUS ;
                    status = CA_SYSTEM_NOTIFICATION_XTV_SUBSCRIPTION_BIT_MODIFIED ;
                    EPGE_DBG(("NotifyVGStatusChange: EV_CA_EXTENDED_CONFIG"));
                break;
                case EV_CA_EVENT_PURCHASE_STATUS:
                    event_type = VG_EVENT_TYPE_FUTURE_PURCHASE_STATUS ;
                    status = (USHORT)f_current_videguard_ca_data.future_purchase_status.purchasable;
                    EPGE_DBG(("NotifyVGStatusChange: EV_CA_EVENT_PURCHASE_STATUS"));
                break;
                default :
                    EPGE_DBG(("NotifyVGStatusChange: STATUS ERROR "));
                    break;
            }

            if(status != ERROR)
            {
                EPGE_DBG(("NotifyVGStatusChange to APP:event_type = %u, "
                    "   status = %u, msg_num = %u",event_type, status, msg_num));
                NotifyVGStatusHandler( event_type, status, msg_num);
            }
        }
        EPGE_DBG(("NotifyVGStatusChange:event_type = %u, "
                    "status = %u, msg_num = %u",event_type, status, msg_num));
    }
    else
    {
        EPGE_DBG(("NotifyVGStatusChange: NotifyVGStatusHandler == NULL"));
    }
}

static BOOLEAN IsRequestTableBased(_in_ DVB_EVENT_REF *event_ref)
{
    BOOLEAN is_req_based = FALSE;

    if ((0 == event_ref->service_id) && (0 == event_ref->transport_stream_id) &&
        (0 == event_ref->original_network_id) && (event_ref->event_id != INVALID_REQUEST_ID))
        {
            is_req_based = TRUE;
        }
    return is_req_based;
}

static void GetPurchaseStatusCb(_in_ DVB_EVENT_REF             *event_ref,
                                _out_ PURCHASE_STATUS_CB_INFO  *cb_info)
{
    USHORT  slot_index = MAX_NUM_OF_REQUESTS;

    if (TRUE == IsRequestTableBased(event_ref))
    {
        if (IsRequestIdPresentInRequestTable(event_ref->event_id, &slot_index))
        {
            *cb_info = f_request_locator_table[slot_index].cb_info;
        }
    }
}

/* This function will give back the Locator (IPEventLocator/Locator)
   depending the paylod got from CASM */
static void GetLocatorFromEventRef (_in_ DVB_EVENT_REF *event_ref, _out_ LOCATOR *locator, _out_ BOOLEAN *notify_ca_status)
{
    USHORT  slot_index = MAX_NUM_OF_REQUESTS;

    if (TRUE == IsRequestTableBased(event_ref))
    {
        if (IsRequestIdPresentInRequestTable(event_ref->event_id, &slot_index))
        {
            GetLocatorFromRequestTable(locator, slot_index);
        }
        else
        {
            *notify_ca_status = FALSE;
        }
        EPGE_DBG(("GetLocatorFromEventRef: GetLocatorFromRequestTable:"
            " Locator - Type[%d]",
            locator->loc_type));
    }
    else
    {
        /* Valid DVB Event. Check whether the event is part of Request table or not. */
        if (IsEventRefPresentInRequestTable(event_ref, &slot_index) == TRUE)
        {
            EPGE_DBG(("GetLocatorFromEventRef: slot_index: [%d]", slot_index));
            GetLocatorFromRequestTable(locator, slot_index);
            EPGE_DBG(("GetLocatorFromEventRef: tsid: [%d] onid: [%d] serid: [%d] evtid: [%d] cid: [%s]",
                locator->loc.evt_ref.transport_stream_id, locator->loc.evt_ref.original_network_id,
                locator->loc.evt_ref.service_id, locator->loc.evt_ref.event_id, locator->content_identifier));
        }
        else
        {
            /* Request is not present in request table. */
            EPGE_DBG(("GetLocatorFromEventRef: Event Ref is not present in table"));
            locator->loc_type = LOCATOR_TYPE_DVB_EVENT;
            locator->loc.evt_ref = *event_ref;
        }
    }
}

#ifdef EPGENGINE_CONFIG_PDL_IPPV_PURCHASE_WHEN_PLAYABLE
static STATUS HandleIPPVSilentPurchase (_in_ LOCATOR *locator,
_in_ PURCHASE_STATUS purchase_status, _out_ BOOLEAN *notify_ca_status)
{
    PDL_SILENT_PURCHASE_INFO *purchase_info = NULL;
    LOCATOR loc_cache = {0};
    PURCHASE_OPTION purchase_option = {0};
    STATUS status = OK;
    BOOLEAN is_equal = FALSE;

    purchase_info = PURCHASE_getPDLPurchaseInfo();

    if (purchase_info->active_request_caller == PURCHASE_REQUEST_CALLER_EPG_FECM_QUERY)
    {
        loc_cache = purchase_info->purchase_request_cache[purchase_info->active_request_caller].locator;

        if ((locator->loc_type == LOCATOR_TYPE_IP_EVENT) || (locator->loc_type == LOCATOR_TYPE_GROUP_CONTENT))
        {
#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
            EPGE_DBG(("HandleIPPVSilentPurchas: locator type[%d] Content Identifier:[%s]",
                locator->loc_type, locator->content_identifier));
#endif
            ENGAPIAppBaseEqualLocator(locator, &loc_cache, &is_equal);
            if (FALSE == is_equal)
            {
                *notify_ca_status = FALSE;
                EPGE_DBG(("HandleIPPVSilentPurchase: Ignore to notify for old request"));
            }

            if (locator->loc_type == LOCATOR_TYPE_IP_EVENT)
            {
                EPGE_DBG(("HandleIPPVSilentPurchase: Locator cache:Catalog id[%d]"
                    " Program id[%d], Group Program id[%d]",
                    loc_cache.loc.ip_evt_loc.catalogue_id,\
                    loc_cache.loc.ip_evt_loc.programme_id,\
                    loc_cache.loc.ip_evt_loc.group_programme_id));
            }
        }
    }
    else if (purchase_info->active_request_caller != PURCHASE_REQUEST_CALLER_INVALID)
    {
        EPGE_DBG(("Ignoring the notification of purchase status"));

        /* Notify the status only for EPG FECM query */
        *notify_ca_status = FALSE;

        /* Credit Check/Purchase handling not required for the EPG FECM Query */
        /* Proceed for credit check/purchase for other than EPG FECM query caller */
        if (purchase_status == PURCHASE_STATUS_PURCHASABLE)
        {
            status = GetPurchaseOptionFromLocator(locator,
                    OPTION_TYPE_ALL, &purchase_option);
            EPGE_DBG(("HandleIPPVSilentPurchase : GetPurchaseOptionFromLocator status[%d]", status));
        }

        status = PURCHASE_HandleIPPVSilentPurchase(locator,
                        purchase_status, &purchase_option);
    }
    return status;
}
#endif /* EPGENGINE_CONFIG_PDL_IPPV_PURCHASE_WHEN_PLAYABLE */

#ifdef FEATURE_PPV_REMOTE_BOOKING
static void SetExpirationDateForRemoteBookedPPVEvent(_in_ LOCATOR *xtv_locator, _in_ PURCHASE_OPTION * purchase_option)
{
    STATUS              status          = ERROR;
    XSTATUS             xstatus         = XSTATUS_ERROR;
    ULONG               expiry_dates_types = 0;
    status = CLIENT_GetCAExpiryDateTypesSupported(&expiry_dates_types);
    if (OK == status)
    {
        if (expiry_dates_types & CA_EXPIRY_DATE_TYPE_MED)
        {
            xstatus = LPS_API_XCtlgSetXTVEventExpiryDate(xtv_locator, purchase_option->extra_info.expiration_date);
            EPGE_DBG(("LPS_API_XCtlgSetXTVEventExpiryDate returned. expiration_date = 0x%x Status = %d", \
                       purchase_option->extra_info.expiration_date, xstatus));
            if (xstatus == XCATALOG_WARN_DIDNT_FIND_BY_ID)
            {
                xstatus = LPS_API_XCtlgSetXTVEventExpiryDateForRB(xtv_locator, purchase_option->extra_info.expiration_date);
                EPGE_DBG(("LPS_API_XCtlgSetXTVEventExpiryDateForRB returned. expiration_date = 0x%x Status = %d", \
                           purchase_option->extra_info.expiration_date, xstatus));
            }
        }
        if (expiry_dates_types & CA_EXPIRY_DATE_TYPE_FED)
        {
            xstatus = LPS_API_XCtlgSetXTVEventFinalExpirationDate(xtv_locator, purchase_option->extra_info.final_expiry_date);
            EPGE_DBG(("LPS_API_XCtlgSetXTVEventFinalExpirationDate. final_expiry_date = 0x%x Status = %d", \
                       purchase_option->extra_info.final_expiry_date, xstatus));
            if (xstatus == XCATALOG_WARN_DIDNT_FIND_BY_ID)
            {
                xstatus = LPS_API_XCtlgSetXTVEventFinalExpirationDateForRB(xtv_locator, purchase_option->extra_info.final_expiry_date);
                EPGE_DBG(("LPS_API_XCtlgSetXTVEventFinalExpirationDateForRB. final_expiry_date = 0x%x Status = %d", \
                           purchase_option->extra_info.final_expiry_date, xstatus));
            }
        }
    }
    else
    {
        EPGE_DBG(("CLIENT_GetLinearEventsExpiryDateTypesSupported failed. Expiry Date not Set"));
    }
    EPGE_DBG(("SetExpirationDateForRemoteBookedPPVEvent: Return Status = %d xstatus = %d", status, xstatus));
}
#endif /*FEATURE_PPV_REMOTE_BOOKING*/
static void SetExpirationDateForLinearEvent(_in_ LOCATOR *locator, _in_ LOCATOR *xtv_locator, PURCHASE_STATUS purchase_status)
{
    PURCHASE_OPTION     purchase_option = {0};
    STATUS              status          = ERROR;
    XSTATUS             xstatus         = XSTATUS_ERROR;
    ULONG               expiry_dates_types = 0;

    status = CLIENT_GetLinearEventsExpiryDateTypesSupported(&expiry_dates_types);

    if ((OK == status) && (purchase_status == PURCHASE_STATUS_PURCHASABLE))
    {
        status = GetPurchaseOptionFromLocator(locator, OPTION_TYPE_ALL , &purchase_option);
        EPGE_DBG(("GetPurchaseOptionFromLocator returned. Status = %d", status));

        EPGE_DBG(("SetExpirationDateForLinearEvent : FED[%ld] MED[%ld] EED[%d] oppv_exp[%ld] entitlement_location[%d] entitlement_type[%d] entitlement_status[%d]",
                purchase_option.extra_info.final_expiry_date, purchase_option.extra_info.expiration_date,
                purchase_option.extra_info.rent_duration, purchase_option.extra_info.oppv_expiration_date,
                purchase_option.extra_info.entitlement_location, purchase_option.entitlement_type,
                purchase_option.entitlement_status));

        if ((purchase_option.entitlement_type == CA_ENTITLEMENT_SUBSCRIPTION) && (status == OK) )
        {
            /* Setting the OPPV expiration date as MED for catalog events */
            if (expiry_dates_types & CA_EXPIRY_DATE_TYPE_MED)
            {
                xstatus = LPS_API_XCtlgSetXTVEventExpiryDate(xtv_locator, purchase_option.extra_info.expiration_date);
                EPGE_DBG(("LPS_API_XCtlgSetXTVEventExpiryDate returned. purchase_option.extra_info.oppv_expiration_date = 0x%x Status = %d", \
                           purchase_option.extra_info.expiration_date, xstatus));

                /* If we did not found the event in general catalog, we are setting the MED in RB catalog */
                if (xstatus == XCATALOG_WARN_DIDNT_FIND_BY_ID)
                {
                    xstatus = LPS_API_XCtlgSetXTVEventExpiryDateForRB(xtv_locator, purchase_option.extra_info.expiration_date);
                    EPGE_DBG(("LPS_API_XCtlgSetXTVEventExpiryDateForRB returned. purchase_option.extra_info.oppv_expiration_date = 0x%x Status = %d", \
                               purchase_option.extra_info.expiration_date, xstatus));
                }
            }

            /* Setting the final expiry date acquired from the FECM for catalog events */
            if (expiry_dates_types & CA_EXPIRY_DATE_TYPE_FED)
            {

                xstatus = LPS_API_XCtlgSetXTVEventFinalExpirationDate(xtv_locator, purchase_option.extra_info.final_expiry_date);
                EPGE_DBG(("LPS_API_XCtlgSetXTVEventFinalExpirationDate. purchase_option.extra_info.final_expiry_date = 0x%x Status = %d", \
                           purchase_option.extra_info.final_expiry_date, xstatus));

                /* If we did not found the event in general catalog, we are setting the FED in RB catalog */
                if (xstatus == XCATALOG_WARN_DIDNT_FIND_BY_ID)
                {
                    xstatus = LPS_API_XCtlgSetXTVEventFinalExpirationDateForRB(xtv_locator, purchase_option.extra_info.final_expiry_date);
                    EPGE_DBG(("LPS_API_XCtlgSetXTVEventFinalExpirationDateForRB. purchase_option.extra_info.final_expiry_date = 0x%x Status = %d", \
                               purchase_option.extra_info.final_expiry_date, xstatus));
                }
            }
        }
    }
    else
    {
        EPGE_DBG(("CLIENT_GetLinearEventsExpiryDateTypesSupported failed. Expiry Date not Set"));
    }

    EPGE_DBG(("SetExpirationDateForLinearEvent: Return Status = %d xstatus = %d", status, xstatus));
}

#if (defined ENABLE_IBSI_SUPPORT && defined FEATURE_EXT_EVENT_INFO)
/*    This method searches for the pattern (#define PRICE "Rs.") in the extended event description of
       XTV Event and extracts the price value after the pattern match and returns the price string to the caller */
static STATUS ExtractPriceFromExtEvtDesc(_in_ LOCATOR *xtv_event_loc, _out_ UBYTE *price)
{
    STATUS status = ERROR;
    XSTATUS xstatus = XSTATUS_ERROR;
    UBYTE *ext_event_desc = NULL;
    UBYTE *temp = (UBYTE *)PRICE;
    UBYTE dvb_char_set = 0;
    USHORT length = 0;
    USHORT incr = 1;
    USHORT i = 0;
    USHORT j = 0;
    BOOLEAN flag = FALSE;

    xstatus = ENGAPIXtvEimGetXTVExtendedEventDescription(xtv_event_loc, &ext_event_desc, &length);

    if(xstatus == XSTATUS_OK && (ext_event_desc != NULL))
    {
        dvb_char_set = determineUnicodePageEx(ext_event_desc);

        if (dvb_char_set == CHARSET_UNICODE)
        {
            incr = 2;
        }
        while (i < length)
        {
            if ((ext_event_desc[i] == temp[0]) && ((ext_event_desc[i + incr] == temp[1]) ||
                (ext_event_desc[i + incr] == temp[1]) -32) && (ext_event_desc[i + incr + incr] == temp[2]))
            {
                i = i + (3 * incr);

                while (ext_event_desc[i] != 0x2e)
                {
                    if ((ext_event_desc[i] >= '0') && (ext_event_desc[i] <= '9'))
                    {
                        price[j] = ext_event_desc[i];
                        i = i + incr;
                        j++;

                        flag = TRUE;
                    }
                    else
                    {
                        break;
                    }
                }
                if (flag)
                {
                status = OK;
                    break;
                }
            }
            i++;
        }
        price[j] = '\0';
    }

    EPGE_DBG(("ExtractPriceFromExtEvtDesc: price string[%s] status[%d]",price, status));
    return status;
}
#endif /* ENABLE_IBSI_SUPPORT && FEATURE_EXT_EVENT_INFO */

#ifdef ENABLE_OPPV_EXPIRY_FROM_UCCS_RCED
/*
    CASM extracts RCED field from UCCS and passes the value to videoguard via event
    EV_CA_SET_OPPV_EXPIRY_FROM_UCCS_RCED to set expiry date of OPPV rec events
*/
static STATUS
    HandleCAStatus_CA_EVENT_SET_OPPV_EXPIRY_FROM_UCCS_RCED(
                                                    _in_ PL_CA_EV_OPPV_EXPIRY_FROM_UCCS_RCED *payload)
{
    XSTATUS     xstatus = XSTATUS_ERROR;
    STATUS      status = ERROR;
    LOCATOR     xtv_locator = {0};
    LOCATOR     evt_locator = {0};

    if(payload != NULL)
    {
        EPGE_DBG(("HandleCAStatus_CA_EVENT_SET_OPPV_EXPIRY_FROM_UCCS_RCED : expiry date 0x%x for event %u service %u",
                    payload->expiry_date,payload->event_ref.event_id,payload->event_ref.service_id));

        evt_locator.loc.evt_ref = payload->event_ref;
        evt_locator.loc_type = LOCATOR_TYPE_DVB_EVENT;

        /*Set expiry for schedule recording*/
        xstatus = LPS_API_GetXTVLocatorFromDVBLocatorByRef(&evt_locator, &xtv_locator);
        if((xstatus == XSTATUS_OK) && (xtv_locator.loc.xtv_prog_id != XPROGRAM_ID_ILLEGAL))
        {
            xstatus = LPS_API_XCtlgSetXTVEventExpiryDate(&xtv_locator, payload->expiry_date);

            EPGE_DBG(("HandleCAStatus_CA_EVENT_SET_OPPV_EXPIRY_FROM_UCCS_RCED : Setting expiry for schedule recording : prog id 0x%x status 0x%x",
                        xtv_locator.loc.xtv_prog_id, xstatus));
        }
        else
        {
            /*Set expiry for SFRB events*/
            xstatus = LPS_API_GetXTVLocatorFromDVBLocatorByRefForSFRB(&evt_locator, &xtv_locator);
            if((xstatus == XSTATUS_OK) && (xtv_locator.loc.xtv_prog_id != XPROGRAM_ID_ILLEGAL))
            {
                xstatus = LPS_API_XCtlgSetXTVEventExpiryDateForRB(&xtv_locator, payload->expiry_date);

                EPGE_DBG(("HandleCAStatus_CA_EVENT_SET_OPPV_EXPIRY_FROM_UCCS_RCED : Setting expiry for SFRB event : prog id 0x%x status 0x%x",
                            xtv_locator.loc.xtv_prog_id, xstatus));
            }
        }
    }

    if(xstatus == XSTATUS_OK)
    {
        status = OK;
    }

    return status;
}
#endif

/*
    CASM extracts RCED field from UCCS and passes the value to videoguard via event
    EV_CA_SET_CGMSA_HDCP_FROM_UCCS_RCED to set composite output and HDCP copy protection events
*/
static STATUS
    HandleCAStatus_CA_EVENT_CGMSA_HDCP_FROM_UCCS_RCED(_in_ PL_CA_EV_CGMSA_HDCP_FROM_UCCS_RCED *payload)
{
    STATUS status = ERROR;

    if(payload != NULL)
    {
        EPGE_DBG(("HandleCAStatus_CA_EVENT_CGMSA_HDCP_FROM_UCCS_RCED : Data type:%d attribute value:%d ",
                                                        payload->data_type, payload->attr_value));

        if(payload->data_type & UCCS_DATA_TYPE_CGMSA)
        {
            /* Handle Composite output based on CGMS-A bits */
            status = VIDEOGUARD_HandleCompositeOutput(payload->attr_value);
        }
        else if(payload->data_type & UCCS_DATA_TYPE_HDCP)
        {
            /* Handle HDCP copy protection */
            status = VIDEOGUARD_HandleHDCPCopyProtection(payload->attr_value);
        }
    }

    return status;
}

/* EV_CA_EVENT_PURCHASE_STATUS internal handler function */
static STATUS
    HandleCAStatus_CA_EVENT_PURCHASE_STATUS(_in_ PL_CA_EVENT_PURCHASE_STATUS *payload, _in_ BOOLEAN notify)
    {
        STATUS              status                      = OK;
        UBYTE               purchasable                 = payload->purchasable;
        LOCATOR             locator                     = {0};
        LOCATOR             locator_payload             = {0};
        LOCATOR             xtv_locator                 = {0};
#ifdef EPGENGINE_CONFIG_PDL_IPPV_PURCHASE_WHEN_PLAYABLE
        PDL_SILENT_PURCHASE_INFO *purchase_info = NULL;
#endif /* EPGENGINE_CONFIG_PDL_IPPV_PURCHASE_WHEN_PLAYABLE */
        SCHEDULE_EVENT      event_info                  = {{0}};
        PURCHASE_STATUS     purchase_status             = PURCHASE_STATUS_NONE;
        NOTIFICATION_TYPE   notification_type           = EVENT_CURRENT;
        PURCHASE_OPTION     purchase_option             = {0};
        BOOLEAN             is_push_srv                 = FALSE;
        BOOLEAN             is_recording                = FALSE;
        XCONNECTION         xconn                       = XCONNECTION_INVALID;
        XTV_BOOKING_TYPE    booking_type                = XTV_BOOKING_TYPE_UNKNOWN;
        UBYTE               counter                     = 0;
        BOOLEAN             multi_offer_flag            = FALSE;
        BOOLEAN             notify_ca_status            = TRUE;
        CONTEXT_ID          context_id                  = CONTEXT_ID_INVALID;
        USHORT              context_index               = 0;
        PURCHASE_STATUS_CB_INFO cb_info                 = {0};

        EPGE_DBG(("HandleCAStatus_CA_EVENT_PURCHASE_STATUS: Input: Payload - Event Ref: Event id = %d, \
                    Service id = %d, TS id = %d, NW id = %d, Purchasable = %d", payload->event_ref.event_id, \
                    payload->event_ref.service_id, payload->event_ref.transport_stream_id, \
                    payload->event_ref.original_network_id, payload->purchasable));

        if ((OK == ENGAPIContextGetPrimaryContextID(&context_id)) &&
            (OK == GetIndexFromContextID(context_id, &context_index)))
        {
            if (payload->purchasable & CA_EVENT_STATUS_PURCHASE_AVAILABLE_MASK)
            {
                purchase_status = PURCHASE_STATUS_PURCHASABLE;
            }
            else if (payload->purchasable & CA_EVENT_STATUS_NO_PURCHASE_INFO)
            {
                purchase_status = PURCHASE_STATUS_NO_INFO_AVAILABLE;
            }

            GetLocatorFromEventRef(&(payload->event_ref), &locator, &notify_ca_status);
            if ((locator.loc_type == LOCATOR_TYPE_IP_EVENT) || (locator.loc_type == LOCATOR_TYPE_GROUP_CONTENT))
            {
#ifdef EPGENGINE_CONFIG_PDL_IPPV_PURCHASE_WHEN_PLAYABLE
                status = HandleIPPVSilentPurchase(&locator, purchase_status, &notify_ca_status);
#endif /* EPGENGINE_CONFIG_PDL_IPPV_PURCHASE_WHEN_PLAYABLE */
                memcpy((void *)&(f_current_videguard_ca_data.future_purchase_status), (const void *)payload, sizeof(PL_CA_EVENT_PURCHASE_STATUS));
                f_current_videguard_ca_data.future_purchase_status.purchasable = purchase_status ;
                notification_type   = EVENT_FUTURE;
            }
            else
            {
                notify_ca_status = TRUE;
                /* Determine if the event is PPV */
                EPGE_DBG(("HandleCAStatus_CA_EVENT_PURCHASE_STATUS. Is DVB Event"));
                locator.loc.evt_ref = payload->event_ref;
                locator.loc_type    = LOCATOR_TYPE_DVB_EVENT;

                /*ULive00798990 xtv_locator will be passed to all the functions which is expecting
                XTV locator as argument. Earlier when locator was passed which is of type
                DVB event the prog id was going wrong. */
                xtv_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
                xtv_locator.loc.xtv_prog_id = payload->event_ref.event_id;

#ifdef FEATURE_MULTI_OFFER
                multi_offer_flag = TRUE;

                if( TRUE == XTVEIM_IsPPVEvent(&locator) )
                {
                        EPGE_DBG(("HandleCAStatus_CA_EVENT_PURCHASE_STATUS: Is PPV = TRUE"));
                    purchase_option.event_locator = locator;
                    purchase_option.index  = PURCHASE_OPTION_FIRST;
                    status=ENGAPIPurchaseGetPurchaseOption(&purchase_option);
                    EPGE_DBG(("ENGAPIPurchaseGetPurchaseOption returned. Status = %d. Output: Purchase Option Tag = 0x%x", \
                                status, purchase_option.option_tag));
                    /*set the default expiry date acquired from the FECM */
                    if(status == OK)
                    {
                        status = XTVEIM_SetFECMPushExpiryDate(&xtv_locator,
                                    purchase_option.extra_info.expiration_date);
                        EPGE_DBG(("XTVEIM_SetFECMPushExpiryDate returned. Status = %d", status));
                    }
                }
#endif
                status = ENGAPIXtvEimGetXTVEventBookingType(&xtv_locator, &booking_type);
                if(status == OK && booking_type == XTV_BOOKING_TYPE_XPUSH)
                {
                    is_push_srv = TRUE;
                }

                SetExpirationDateForOPPVEvent(&locator, &xtv_locator);
#ifdef FEATURE_PPV_REMOTE_BOOKING
                if(booking_type == XTV_BOOKING_TYPE_REMOTE_BOOK_RECORD)
                {
                    status = GetPurchaseOptionFromLocator(&locator, OPTION_TYPE_ALL , &purchase_option);
                    EPGE_DBG(("RemoteBookedPPVEvent : FED[%ld] MED[%ld] EED[%d] oppv_exp[%ld] entitlement_location[%d] entitlement_type[%d] entitlement_status[%d] price[%s]",
                    purchase_option.extra_info.final_expiry_date, purchase_option.extra_info.expiration_date,
                    purchase_option.extra_info.rent_duration, purchase_option.extra_info.oppv_expiration_date,
                    purchase_option.extra_info.entitlement_location, purchase_option.entitlement_type,
                    purchase_option.entitlement_status,purchase_option.price_array));
                    if ( (status == OK) && (purchase_option.entitlement_type == CA_ENTITLEMENT_XTV_RENT) && (purchase_option.entitlement_status & CA_EVENT_STATUS_PURCHASE_POSSIBLE_MASK))
                    {
                        SetExpirationDateForRemoteBookedPPVEvent( &xtv_locator, &purchase_option);
                        XTVEIM_SetXTVEventPrice(&xtv_locator, purchase_option.price_array);
                        XTVEIM_SetXTVEventPPVType(&xtv_locator,PPV_TYPE_IPPV);
                    }
                }
#endif /*FEATURE_PPV_REMOTE_BOOKING*/

                if(!is_push_srv)
                {
                     /* Need to confirm whether purchase_status to be passed or not ???*/
                     SetExpirationDateForLinearEvent(&locator, &xtv_locator, purchase_status);
                }

                /*Check if it is a push service */
                if(is_push_srv ==TRUE)
                {
                EPGE_DBG(("HandleCAStatus_CA_EVENT_PURCHASE_STATUS. Is Push Service = TRUE"));
                    xconn = (XCONNECTION) payload->extra_info;
                    /*check if it getting recorded currently*/
                    if(XTVSIM_IsCurrentlyRecording(xconn, &locator_payload)==TRUE)
                    {
                        EPGE_DBG(("XTVSIM_IsCurrentlyRecording == TRUE"));
                        is_recording=TRUE;
                    }
                    if(purchase_status == PURCHASE_STATUS_PURCHASABLE)
                    {
                        status = GetPurchaseOptionFromLocator(&locator, OPTION_TYPE_ALL , &purchase_option);
                            /*set the default expiry date acquired from the FECM */
                            if(status == OK)
                            {
                                if(is_recording == TRUE)
                                {
                                    /*Below fix has been done for CQ#ULive00775202 as interim solution for the MED date*/
                                    if(purchase_option.entitlement_type == CA_ENTITLEMENT_SUBSCRIPTION)
                                    {
                                        /* Some of the event have lower MED value than FED and shows wrong expiry date.
                                           To resolve this issue MED date is overriden with FED date if the entitlement type is SUBSCRIPTION */
                                        status = XTVEIM_SetFECMPushExpiryDate(&locator,
                                                    purchase_option.extra_info.final_expiry_date);
                                        EPGE_DBG(("HandleCAStatus_CA_EVENT_PURCHASE_STATUS. XTVEIM_SetFECMPushExpiryDate. Status = %d, final_expiry_date = 0x%x", \
                                        status,purchase_option.extra_info.final_expiry_date));
                                    }
                                    else
                                    {
                                        status = XTVEIM_SetFECMPushExpiryDate(&xtv_locator,
                                                    purchase_option.extra_info.expiration_date);
                                        EPGE_DBG(("HandleCAStatus_CA_EVENT_PURCHASE_STATUS. XTVEIM_SetFECMPushExpiryDate. Status = %d, expiration_date = 0x%x", \
                                        status,purchase_option.extra_info.expiration_date));
                                    }
#if (defined ENABLE_IBSI_SUPPORT && defined FEATURE_EXT_EVENT_INFO)
                                    /* Extracts the price value from the Evevnt description of XPush Event. */
                                    status = ExtractPriceFromExtEvtDesc(&xtv_locator, purchase_option.price_array);
                                    if (OK == status)
                                    {
                                        XTVEIM_SetXTVEventPrice(&xtv_locator, purchase_option.price_array);
                                    }
#endif /* ENABLE_IBSI_SUPPORT && FEATURE_EXT_EVENT_INFO */
                                    /*set the final expiry date acquired from the FECM */
                                    XTVEIM_SetXTVEventFinalExpirationDate(&xtv_locator,
                                        purchase_option.extra_info.final_expiry_date);
                                    EPGE_DBG(("HandleCAStatus_CA_EVENT_PURCHASE_STATUS. purchase_option.extra_info.final_expiry_date = 0x%x", \
                                        purchase_option.extra_info.final_expiry_date));

                                }
                                else if((purchase_option.entitlement_type == CA_ENTITLEMENT_OPPV) && (purchase_option.entitlement_status & CA_EVENT_STATUS_AUTHORISED_MASK))
                                {
                                    status = XTVEIM_SetXTVEventPPVType(&xtv_locator,PPV_TYPE_OPPV);
                                    EPGE_DBG(("HandleCAStatus_CA_EVENT_PURCHASE_STATUS. XTVEIM_SetXTVEventPPVType. Status = %d, ppv_type = PPV_TYPE_OPPV",status));
                                    status |= XTVEIM_SetFECMPushExpiryDate(&xtv_locator, purchase_option.extra_info.oppv_expiration_date);
                                    EPGE_DBG(("HandleCAStatus_CA_EVENT_PURCHASE_STATUS. XTVEIM_SetFECMPushExpiryDate. Status = %d, expiration_date = 0x%x", \
                                            status,purchase_option.extra_info.oppv_expiration_date));
                                }
                            }
                        }
                    /*Since the event is not purchasable so stop the recording*/
                    /*Currently this is applied for the push service only but is applicable for all*/
                    /*TODO -need to test  the scenario for all types of service */
                    else if(is_recording ==TRUE && purchase_status == PURCHASE_STATUS_NO_INFO_AVAILABLE)
                    {
                        EPGE_DBG(("HandleCAStatus_CA_EVENT_PURCHASE_STATUS. Is Recording = TRUE AND Purchase Info Not Available"));
                        /* set the record failed property as E_XREC_WARN_REASON_CA_NO_ALLOW*/
                        /* check if already purchased? and for non XPUSH event recording should be stopped or not */
                        if(status ==OK)
                        {
                            XPVR_StopCurrentRecording((xtv_locator.loc).xtv_prog_id);
                        }
                    }
                } /* End if is_push_srv == TRUE */

                ENGAPIDvbEimGetEventInfo(&locator, &event_info);

                /* If the notification is for current event ...*/

                EPGE_DBG(("HandleCAStatus_CA_EVENT_PURCHASE_STATUS: IS_INVALID_EVENT = %u\n",(IS_INVALID_EVENT(payload->event_ref))));
                EPGE_DBG(("HandleCAStatus_CA_EVENT_PURCHASE_STATUS: Input: Payload - Event Ref: Event id = %d, \
                Service id = %d, TS id = %d, NW id = %d", f_current_videguard_ca_data.context_ca_data[context_index].cadrm_viewing_status.generic_event_ref.event_ref.dvb_ref.event_id, \
                f_current_videguard_ca_data.context_ca_data[context_index].cadrm_viewing_status.generic_event_ref.event_ref.dvb_ref.service_id, f_current_videguard_ca_data.context_ca_data[context_index].cadrm_viewing_status.generic_event_ref.event_ref.dvb_ref.transport_stream_id, \
                f_current_videguard_ca_data.context_ca_data[context_index].cadrm_viewing_status.generic_event_ref.event_ref.dvb_ref.original_network_id));

                if ( !(IS_INVALID_EVENT(payload->event_ref)) &&
                    (APPBASE_CompareDVBEventRef(&(payload->event_ref), &(f_current_videguard_ca_data.context_ca_data[context_index].cadrm_viewing_status.generic_event_ref.event_ref.dvb_ref))))
                {
                    EPGE_DBG(("HandleCAStatus_CA_EVENT_PURCHASE_STATUS. Is Current Event. Updating Purchase Status Data"));
                    /* ... Update the current event purchase status - data, from the payload    */
                    memcpy((void *)&(f_current_videguard_ca_data.context_ca_data[context_index].current_purchase_status), (const void *)payload, sizeof(PL_CA_EVENT_PURCHASE_STATUS));

                    /*ULive00884463: To updating Purchase Status Data if Xpush event is purchased */
                    if(CheckEventPurchased(&locator))
                    {
                        EPGE_DBG(("HandleCAStatus_CA_EVENT_PURCHASE_STATUS. Updating Purchase Status Data"));
                        f_current_videguard_ca_data.context_ca_data[context_index].current_purchase_status.purchasable = PURCHASE_STATUS_NONE;
                    }

                    /* Only if purchase is available ... */
                    if(CLIENT_ClearViewingProblemOnPurchaseStatus())
                    {
                        if (purchasable & CA_EVENT_STATUS_PURCHASE_AVAILABLE_MASK)
                        {
                            EPGE_DBG(("HandleCAStatus_CA_EVENT_PURCHASE_STATUS. Clearing Viewing Problems Except Parental"));
                            /*...mask all the problems except PARENTAL Rating */
                            f_current_videguard_ca_data.context_ca_data[context_index].cadrm_viewing_status.viewing_problem_ca[VIEWING_PROBLEM_WORD_0] &= (CA_PROBLEM_PARENTAL_LIMIT_EXCEED_MASK);

                        while(counter < MAX_NUM_COMPONENTS)
                        {
                            f_current_videguard_ca_data.context_ca_data[context_index].ca_component_viewing_status.comp_viewing_problem.ca[VIEWING_PROBLEM_WORD_0][counter] &= (CA_PROBLEM_PARENTAL_LIMIT_EXCEED_MASK);
                            ++counter;
                        }
                    }
             }
                    GetCurrentLocator(context_index, &locator);
                }
                else /* if the notification is for future event */
                {
                    EPGE_DBG(("HandleCAStatus_CA_EVENT_PURCHASE_STATUS. Is Future Event"));
                    notification_type = EVENT_FUTURE;

                    /* Future event notification can be only for DVB event locator*/
                    locator.loc_type    = LOCATOR_TYPE_DVB_EVENT;
                    locator.loc.evt_ref = payload->event_ref;
                    memcpy(&f_current_videguard_ca_data.future_purchase_status, payload, sizeof(PL_CA_EVENT_PURCHASE_STATUS));
                    f_current_videguard_ca_data.future_purchase_status.purchasable = purchase_status ;
                }

                /* ULive01136659: notify xtv locator to EPG for all Xpush events */
                if((is_push_srv == TRUE)
#ifdef FEATURE_PPV_REMOTE_BOOKING
                    ||(booking_type == XTV_BOOKING_TYPE_REMOTE_BOOK_RECORD)
#endif /*FEATURE_PPV_REMOTE_BOOKING*/
                 )
                {
                    EPGE_DBG(("HandleCAStatus_CA_EVENT_PURCHASE_STATUS. Copying xtv locator for xpush"));
                    locator = xtv_locator;
                }
            } /* end else */

            /*The notification to the Application should not be send when it is a push service FECM update.The notifaction should
                be send only when the user try to playback a push service and FECM update is recived during the PPV period*/
            if((notify_ca_status == TRUE) && !((is_push_srv == TRUE) && (is_recording == TRUE) &&
                (notification_type == EVENT_FUTURE) && (multi_offer_flag == TRUE)))
            {
                GetPurchaseStatusCb(&payload->event_ref, &cb_info);
                if (NULL != cb_info.callback)
                {
                    cb_info.callback(cb_info.tag, &locator, purchase_status);
                    EPGE_DBG(("HandleCAStatus_CA_EVENT_PURCHASE_STATUS: "
                        "NotifyVGStatus callback[%x] tag[%d] purchase_status[%d]",
                        cb_info.callback, cb_info.tag, purchase_status));
                }
                else
                {
                    NotifyVGStatus(context_id, notification_type, &locator, purchase_status,
                        notify, EV_CA_EVENT_PURCHASE_STATUS);
                    EPGE_DBG(("HandleCAStatus_CA_EVENT_PURCHASE_STATUS: NotifyVGStatus notification_type[%d] purchase_status[%d]",
                        notification_type, purchase_status));
                }

#ifdef EPGENGINE_CONFIG_PDL_IPPV_PURCHASE_WHEN_PLAYABLE
                purchase_info = PURCHASE_getPDLPurchaseInfo();
                if (purchase_info->active_request_caller == PURCHASE_REQUEST_CALLER_EPG_FECM_QUERY)
                {
                    /* We should proceed for the next request only after notifying
                        to EPG. Because before notifying if we give other FECM
                        request to CASM, and when EPG queried for the purchase
                        object, they will get wrong information */
                    PURCHASE_DoNextPurchaseRequest();
                }
#endif /* EPGENGINE_CONFIG_PDL_IPPV_PURCHASE_WHEN_PLAYABLE */
            }
        }
        EPGE_DBG(("HandleCAStatus_CA_EVENT_PURCHASE_STATUS: purchase_status=%d",purchase_status));
        EPGE_DBG(("HandleCAStatus_CA_EVENT_PURCHASE_STATUS: Status = %u", status));

        return status;
    }

/* EV_CA_EVENT_ACCOUNT_SLOT_UPDATE internal handler function */
static STATUS
    HandleCAStatus_CA_EVENT_ACCOUNT_SLOT_UPDATE (_in_ PL_CA_EVENT_ACCOUNT_SLOT_UPDATE *payload)
    {
        STATUS              status              = OK    ;

     EPGE_DBG(("HandleCAStatus_CA_EVENT_ACCOUNT_SLOT_UPDATE: Input: Account Tag = %ld, Account Slot Type = %d",\
                    payload->account_tag, payload->account_slot_type));

        /* Update the master CA DATA structure */
        memcpy((void *)&(f_current_videguard_ca_data.event_account_slot_update),
                (const void *)payload, sizeof(PL_CA_EVENT_ACCOUNT_SLOT_UPDATE));
        /*Update Nvram smart card PPV data. This data is used as a part of PPV hsitory information*/
        status = ENGAPIXtvEimUpdateNvramPPVCardSlotData((PL_CA_EVENT_ACCOUNT_SLOT_UPDATE *) payload);
        EPGE_DBG(("ENGAPIXtvEimUpdateNvramPPVCardSlotData returned. Status = %d", status));

        EPGE_DBG(("HandleCAStatus_CA_EVENT_ACCOUNT_SLOT_UPDATE, return status = %d", status));

        return status;
    }

static void HandleBlockedChannelForCardStatus(void)
{
    USHORT list_index = 0;
    PL_BLOCKED_EVENT blocked_event_payload = {{0},{0}};

    EPGE_DBG(("HandleBlockedChannelForCardStatus: Card REMOVED/READY/INSERTED. Notifying Blocked Modules"));

    for (list_index = 0; list_index < EPGE_MAX_NUMBER_OF_CONTEXTS; list_index++)
    {
        blocked_event_payload.before_tune = FALSE;
        blocked_event_payload.private_data= (TAG)(ULONG)f_current_videguard_ca_data.context_ca_data[list_index].context_id;
        /* Handle if the service is a blocked service */
        BLOCKED_Handler(BLOCKED_EVENT_SMART_CARD_REMOVAL, &blocked_event_payload);
    }
}

static void HandleParentalRatingForCardStatus(_in_ PL_CA_CARD_STATUS* payload)
{
    CONTEXT_ID context_id = CONTEXT_ID_INVALID;
    PL_PARENTAL_EVENT       parental_payload    = {PARENTAL_EVENT_NONE,{0}};

    if ((payload != NULL) && (payload->card_status == CA_CARD_REMOVED || payload->card_status == CA_CARD_READY))
    {
        EPGE_DBG(("HandleParentalRatingForCardStatus: Card REMOVED/READY. Notifying Parental Modules"));
        if (OK == ENGAPIContextGetPrimaryContextID(&context_id))
        {
            /*
             * Problem: Parental pop-up seen on non-parental event when card is removed and inserted back.
             * In parental module, by default the parental flag is set when CARD is removed, bcz of that
             * PARENTAL MASK of viewing problem is also set.
             * So clearing the viewing status as PR & viewing statuses going to SET again
             *
             * TODO: The same scenario can be tested for SI parenal rating and
             * this fix needs to be enabled if required
             */
            if ((TRUE == CLIENT_IsParentalRatingHandledbyMW()) &&
                (payload->card_status == CA_CARD_READY))
            {
                ClearEventViewingStatus(context_id);
            }
            parental_payload.event = PARENTAL_EVENT_SMART_CARD_RESET;
            parental_payload.private_data = (TAG)(ULONG)context_id;
            /* Notify the Videoguard handler */
            VIDEOGUARD_HandleParentalRatingEvent (&parental_payload);
        }
    }
}

/*Gateway IP Client is card less box, gateway card error need to be notified to UI of IP Client for OSD display purpose*/
#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
static STATUS HandleGatewayToClientCardStatus(_in_ PL_CA_CARD_STATUS* payload, _in_ BOOLEAN notify)
{
    USHORT      list_index = 0;
    STATUS      status = ERROR;
    LOCATOR     locator = {0};

    if ((payload->card_type == CA_VIEWING_CARD) && (payload != NULL))
    {
        EPGE_DBG(("HandleGatewayToClientCardStatus: Is  A Viewing Card"));

        HandleParentalRatingForCardStatus(payload);
        HandleBlockedChannelForCardStatus();

        for (list_index = 0; list_index < EPGE_MAX_NUMBER_OF_CONTEXTS; list_index++)
        {
            memcpy_s((void *)&(f_current_videguard_ca_data.card_status), sizeof(PL_CA_CARD_STATUS),
                     (const void *)payload,sizeof(PL_CA_CARD_STATUS));
            GetCurrentLocator(list_index, &locator);
            NotifyVGStatus( f_current_videguard_ca_data.context_ca_data[list_index].context_id,
                            EVENT_CURRENT, &locator, PURCHASE_STATUS_NONE, notify, EV_CA_CARD_STATUS);
       }
       status = STATUS_CONTINUE;
    }

    return status;
}
#endif

/* EV_CA_CARD_STATUS internal handler function */
static STATUS HandleCAStatus_CA_CARD_STATUS(_in_ PL_CA_CARD_STATUS* payload, _in_ BOOLEAN notify)
{
   PL_PARENTAL_EVENT       parental_payload    = {PARENTAL_EVENT_NONE,{0}};
   LOCATOR                 locator             = {0};
   PL_BLOCKED_EVENT blocked_event_payload = {{0},{0}};
#ifdef FEATURE_HDMI_ENABLER
    STATUS status = ERROR;
    BOOLEAN             is_enable_hdmi_service      = FALSE;
    PERSISTENT_HD_PORT  persistent_hd_port          = {{0}};
    BOOLEAN             is_setup_done               = FALSE;
    BOOLEAN             hdmi_service_authorized_bit = FALSE;
    NVRAM_ACTIVE_VIDEO_OUTPUT_PORT video_output_port = {0};
    BOOLEAN enable = TRUE;
#endif /* FEATURE_HDMI_ENABLER */
    ULONG scrambled_stream = 0x00;
    GCA_STATUS ca_status = GCA_OK;
    CONTEXT_ID context_id = CONTEXT_ID_INVALID;
    USHORT list_index = 0;
    XCONNECTION xconnection;
#ifdef FEATURE_EMS_TEST_FRAME_WORK
    EMS_SRV_MSG             msg={0};
#endif /* FEATURE_EMS_TEST_FRAME_WORK */
#ifdef ALIGN_WITH_OVP
    USHORT cloud_sync_flag = 0;
#endif /* ALIGN_WITH_OVP */

    if (payload == NULL)
    {
        EPGE_DBG(("HandleCAStatus_CA_CARD_STATUS: return status = STATUS_CONTINUE"));
        return STATUS_CONTINUE;
    }

    EPGE_DBG(("HandleCAStatus_CA_CARD_STATUS: Input Payload - Card Type = %d, Card Status = %d", \
            payload->card_type, payload->card_status));

    /*Gateway IP Client is card less box, gateway card error need to be notified to UI of IP Client for OSD display purpose*/
#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
    return HandleGatewayToClientCardStatus(payload, notify);
#endif

    /* Update the master VIDEOGUARD_CA_DATA structure */
    if (payload->card_type == CA_VIEWING_CARD)
    {
        EPGE_DBG(("HandleCAStatus_CA_CARD_STATUS: Is  A Viewing Card"));
        /* If the card has been removed inform the parental module  and blocked module about it */
        if((payload->card_status == CA_CARD_REMOVED)||(payload->card_status == CA_CARD_READY) || (payload->card_status == CA_CARD_INSERTED))
        {
            EPGE_DBG(("HandleCAStatus_CA_CARD_STATUS: Card REMOVED/READY/INSERTED. Notifying Parental and Blocked Modules"));

#ifdef FEATURE_EPG_COLOURING
            VIDEOGUARD_ResetCaPersonalBits();
#endif
#ifdef FEATURE_HDMI_ENABLER
            if((payload->card_status == CA_CARD_REMOVED))
            {
                is_enable_hdmi_service = VIDEOGUARD_IsEnableHDMIService();
                if(FALSE == is_enable_hdmi_service)
                {
                    persistent_hd_port.port_type = HDMI_AV_PORT;
                    status = ENGAPIStorageGetHDPort(&persistent_hd_port);
                    if(OK == status)
                    {
                        persistent_hd_port.port_type = HDMI_AV_PORT;
                        status = HIDEF_SetHDPortPropertiesWithCore(&persistent_hd_port);
                        if (EPGE_NV_ENABLE_ACTIVE_AV_OUTPUT_PORT)
                        {
                            status = STORAGE_GetActiveVideoOutputPorts(&video_output_port);
                            enable = (video_output_port.port_mask & HDMI_PORT_BITMASK)? TRUE : FALSE;
                        }
                        status = APIEnableAVOutputPort((AV_OUTPUT_PORT)HDMI_AV_PORT, enable);
                    }
                }
            }
            if((payload->card_status == CA_CARD_INSERTED))
            {
                hdmi_service_authorized_bit = VIDEOGUARD_ReadHDMIServiceAuthorizedBit();
                VIDEOGUARD_UpdateHDMIServiceAuthorizedStatus(hdmi_service_authorized_bit);
                is_setup_done = ENGAPIStorageIsSetupDone();
                is_enable_hdmi_service = VIDEOGUARD_IsEnableHDMIService();
                if((FALSE == is_enable_hdmi_service) && (TRUE == is_setup_done))
                {
                    status = ENGAPIHIDEFSetEnable(HDMI_AV_PORT,FALSE);
                }
            }
            if ((payload->card_status == CA_CARD_READY)
                && (TRUE == CLIENT_IsDVBTableSigningEnabled()))
            {
                TRANSPORTSTREAM_ProcessDynamicPassphrase();
            }
#endif /* FEATURE_HDMI_ENABLER */

#ifdef FEATURE_TIME_BASED_BLOCK
            if (payload->card_status == CA_CARD_INSERTED)
            {
                TIMEBASEDBLOCK_EventHandler(TIME_BASED_BLOCK_EV_SC_INSERTED);
            }
#endif/*FEATURE_TIME_BASED_BLOCK*/

#ifdef FEATURE_EMS_TEST_FRAME_WORK
            if (payload->card_status == CA_CARD_READY)
            {
                EMS_SRV_SET_CompStatusInBootup(EMS_SRV_BOOTUP_CA_CARD_READY);
            }
#endif /* FEATURE_EMS_TEST_FRAME_WORK */
#ifdef FEATURE_EMS_TEST_FRAME_WORK
            EPGE_DBG(("HandleCAStatus_CA_CARD_STATUS: Sending Message to EMS card_status[%u]", payload->card_status));
            memset(&msg, 0, sizeof(EMS_SRV_MSG));
            msg.msg_class =E_EMS_SRV_CLASS_SERVICE_DYNAMIC_STB_EVENT;
            msg.type = E_EMS_SRV_MSG_CLASS_TYPE_DYNAMIC_CA_CARD_STATUS;
            msg.info.ems_dynamic_stb_event_info.card_status = payload->card_status;
            EMS_MONITOR_SendMessage(&msg);
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

            HandleParentalRatingForCardStatus(payload);

#ifdef FEATURE_CONTENT_USER_RATING
            UPM_HandleCAStatusCardStatus(payload);
#endif /* FEATURE_CONTENT_USER_RATING */

            HandleBlockedChannelForCardStatus();

            if(payload->card_status == CA_CARD_REMOVED)
            {
                EPGE_DBG(("HandleCAStatus_CA_CARD_STATUS: Card Removed, resetting the current CA Data."));
                ClearCADataOnCardRemoval();

#if (defined FEATURE_IP_CMDC_CLIENT && defined SELECT_CMDC_HOST_USING_CA_SERVICE)
                /* Clear the CA Service Timer */
                ClearCASeviceCheckTimer();
#endif
            }
            /* ULive00780279 & ULive00759217 - On card removal cached CA Data will be cleared.
               On card re insert Engine has to explictly request CASM to resend
               the CA messages, if any */
            if (payload->card_status == CA_CARD_READY)
            {
                APICaEventStatusEnable();

#if (defined FEATURE_IP_CMDC_CLIENT && defined SELECT_CMDC_HOST_USING_CA_SERVICE)
        /* Start Card CA service monitor */
                StartCASeviceCheckTimer(CA_SERVICE_MONITOR_DELAY);
#endif
            }
#if (defined ALIGN_WITH_OVP)
            if (payload->card_status == CA_CARD_READY)
            {
                /* Sync to cloud only if supported */
                cloud_sync_flag = CLIENT_GetDefaultCloudSyncFlag();
                if ((cloud_sync_flag & E_NV_GSEX_CS_PARENTAL_RATING_BIT_MASK) > 0)
                {
                    STORAGE_API_UpdateGeneralSettingsExSyncFlag(E_NV_GSEX_CS_PARENTAL_RATING_BIT_MASK,FALSE);
                }
                EPGE_DBG(("HandleCAStatus_CA_CARD_STATUS: Card Ready, retrieve commercial icon info"));
                COMMERCIAL_ICON_HandleCAEvents();
            }
#endif /* ALIGN_WITH_OVP */
#ifdef FEATURE_AUTO_STANDBY_REBOOT
            /* Handle CE bit change for AutoStandby on boot-up and card ready */
            AUTOSTANDBY_HandleCAEvents();
#endif /* FEATURE_AUTO_STANDBY_REBOOT */
        }

        for (list_index = 0; list_index < EPGE_MAX_NUMBER_OF_CONTEXTS; list_index++)
        {
            /* ULive00611379 - Need to call this API before send the card status notification to Application.
            * Otherwise, if case of current stream is RB playback, this API will fail since EPG jump to live */
            ENGAPIStreamStateGetCurrentDecoderInfoEx(f_current_videguard_ca_data.context_ca_data[list_index].context_id, &xconnection, NULL);
            ca_status = APICaIsCurrentServiceScrambledEx(&scrambled_stream, (TAG)xconnection);
            memcpy((void *)&(f_current_videguard_ca_data.card_status), (const void *)payload, sizeof(PL_CA_CARD_STATUS));

            SetVideguardDataToLPS();

            GetCurrentLocator(list_index, &locator);
            NotifyVGStatus(f_current_videguard_ca_data.context_ca_data[list_index].context_id,
                    EVENT_CURRENT, &locator, PURCHASE_STATUS_NONE, notify, EV_CA_CARD_STATUS);
        }
#if ((defined FEATURE_EPGE_UPNP_DEVICE_SETTINGS) || (defined ENABLE_BG_DEVICE_DISCOVERY))
        if (payload->card_status == CA_CARD_REMOVED)
        {
            /* Advertisement will happen in HandleCAStatus_CA_CARD_CONFIG_EX */
#ifdef FEATURE_EPGE_UPNP_DEVICE_SETTINGS
            UPNPCLIENT_ControlServices();
#endif /* FEATURE_EPGE_UPNP_DEVICE_SETTINGS */

#ifdef ENABLE_BG_DEVICE_DISCOVERY
            UPNPCLIENT_ControlCPOperations();
#endif /* ENABLE_BG_DEVICE_DISCOVERY */
        }
#endif /* FEATURE_EPGE_UPNP_DEVICE_SETTINGS */

    }
    else if (payload->card_type == CA_OLD_VIEWING_CARD)
    {
        for (list_index = 0; list_index < EPGE_MAX_NUMBER_OF_CONTEXTS; list_index++)
        {
            /* ULive00611379 - Need to call this API before send the card status notification to Application.
            * Otherwise, if case of current stream is RB playback, this API will fail since EPG jump to live */
            ENGAPIStreamStateGetCurrentDecoderInfoEx(f_current_videguard_ca_data.context_ca_data[list_index].context_id, &xconnection, NULL);
            ca_status = APICaIsCurrentServiceScrambledEx(&scrambled_stream, (TAG)xconnection);
            memcpy((void *)&(f_current_videguard_ca_data.card_status), (const void *)payload, sizeof(PL_CA_CARD_STATUS));

            GetCurrentLocator(list_index, &locator);
            NotifyVGStatus(f_current_videguard_ca_data.context_ca_data[list_index].context_id,
                EVENT_CURRENT, &locator, PURCHASE_STATUS_NONE, notify, EV_CA_CARD_STATUS);
        }
    }

#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
   if (CLIENT_IsXtvSupportReqInCardlessOp() == TRUE)
   {
      EPGE_DBG(("HandleCAStatus_CA_CARD_STATUS: status[%d] scrambled status [0x%x]",
               ca_status,
               scrambled_stream));

      if ((GCA_OK == ca_status) && (0x00 != scrambled_stream))
      {
         XTVREVIEWBUFFER_CardStatusHandler(payload);
      }
   }
   else
   {
      XTVREVIEWBUFFER_CardStatusHandler(payload);
   }
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */

    /* Notify the Card status to Usermonitoring module*/
    USERMONITORING_CardStatusHandler(payload);
    EPGE_DBG((" HandleCAStatus_CA_CARD_STATUS:Card Status = %d", f_current_videguard_ca_data.card_status));

    EPGE_DBG(("HandleCAStatus_CA_CARD_STATUS: return status = STATUS_CONTINUE"));
    return STATUS_CONTINUE;
}

#ifdef FEATURE_CIVOLUTION_WATERMARKING_SUPPORT
static void SetSmartCardIdForWatermarking(_in_ UBYTE card_authorised, _in_ ULONG card_id)
{
    STATUS status = ERROR;
    WATERMARKING_DATA watermarking_data = {0};

    if (CARD_AUTHORIZED == card_authorised)
    {
        watermarking_data.low = card_id;
        status = APISetWatermarkingData(&watermarking_data);
        EPGE_DBG(("APISetWatermarkingData returned. Status = %d, card_id = %d",
                status, card_id));
    }
    else
    {
        EPGE_DBG(("SetSmartCardIdForWatermarking: Card not Authorised"));
    }
}
#endif /* FEATURE_CIVOLUTION_WATERMARKING_SUPPORT */

/* EV_CA_CARD_VIEWING_CONFIG internal handler function */
/*Currently EPGEngine is not handling EV_CA_CARD_VIEWING_CONFIG event*/

/*static STATUS
    HandleCAStatus_CA_CARD_VIEWING_CONFIG (_in_ PL_CA_CARD_VIEWING_CONFIG* payload)
    {
        STATUS              status          = OK;

        // Update the master VIDEOGUARD_CA_DATA structure
        memcpy((void *)&(f_current_videguard_ca_data.card_viewing_config),
                (const void *)payload, sizeof(PL_CA_CARD_VIEWING_CONFIG));

        return status;
    }*/
/* EV_CA_CARD_CONFIG_EX handler function */
static STATUS
    HandleCAStatus_CA_CARD_CONFIG_EX(PL_CA_CARD_CONFIG_EX *payload)
    {
#ifdef FEATURE_EPGE_UPNP_DEVICE_SETTINGS
        STATUS status = ERROR;
        ULONG old_card_id = 0;
#endif /* FEATURE_EPGE_UPNP_DEVICE_SETTINGS */
        CONTEXT_ID context_id = 0;
#if (defined FEATURE_METADATA_IMAGE_CACHING || defined FEATURE_CHANNEL_LOGO)
        API_MDM_SUBSCRIBER_INFO subscriber_info = {0,0};
#endif
#ifdef ENABLE_NOTIFICATION_SERVICES_SUPPORT
        STATUS stat = ERROR;
        DEVICE_ID_TYPE device_id_type = DEVICE_ID_TYPE_NONE;
#endif
        ULONG card_id = 0;

        EPGE_DBG(("HandleCAStatus_CA_CARD_CONFIG_EX: Input: Payload -Tag = 0x%x", payload->tag));
        /* If the card got unpaired dynamically (e.g. through VGC console). From CASM,
        *   EV_CA_CARD_CONFIG_EX is followed by EV_CA_CARD_PAIRED if card is paired.
        *  Hence resetting this flag here.*/
        f_current_videguard_ca_data.card_paired = FALSE;
        SetVideguardDataToLPS();

        /* Update the master VIDEOGUARD_CA_DATA structure */
        if(payload->tag == CA_CARD_CONFIG_TYPE_1)
        {
            EPGE_DBG(("HandleCAStatus_CA_CARD_CONFIG_EX: Input: Payload - Card id = %ld, Subsciber id = %ld, Card Type = %d, \
                    Check Digit = %d", payload->card_config.card_config_type1.card_id, payload->card_config.card_config_type1.subscriber_id, \
                    payload->card_config.card_config_type1.card_type, payload->card_config.card_config_type1.card_id_check_digit));

#ifdef ENABLE_NOTIFICATION_SERVICES_SUPPORT
            stat = CLIENT_GetDeviceIDTypeForRNCCPEIDConfig(&device_id_type);

            if ((stat == OK) && (device_id_type == DEVICE_ID_TYPE_CARD))
            {
                if (payload->card_config.card_config_type1.card_id != 0) /* Consider Zero as Invalid Card ID */
                {
                   /* Update the card id to RNC component */
                   (void)RNC_CFG_SetCpeId((ULONG)payload->card_config.card_config_type1.card_id); /* return value is not useful , so casting to void*/
                }
            }
#endif

#if (defined FEATURE_METADATA_IMAGE_CACHING || defined FEATURE_CHANNEL_LOGO)
            /* Setting both card id and subscriber id to MDM  */
            subscriber_info.subscriber_id = payload->card_config.card_config_type1.subscriber_id;
            subscriber_info.card_id       = payload->card_config.card_config_type1.card_id;
            (void)APIMDMSetSubscriberInfo(&subscriber_info);
#endif /* FEATURE_METADATA_IMAGE_CACHING */

#ifdef FEATURE_EPGE_UPNP_DEVICE_SETTINGS
            old_card_id = f_current_videguard_ca_data.card_config_ex.card_config.card_config_type1.card_id;
#endif /* FEATURE_EPGE_UPNP_DEVICE_SETTINGS */

            card_id = payload->card_config.card_config_type1.card_id;

            f_current_videguard_ca_data.card_config_ex.tag=payload->tag;
            f_current_videguard_ca_data.card_config_ex.card_config.card_config_type1.card_id= payload->card_config.card_config_type1.card_id;
            f_current_videguard_ca_data.card_config_ex.card_config.card_config_type1.subscriber_id = payload->card_config.card_config_type1.subscriber_id;
            f_current_videguard_ca_data.card_config_ex.card_config.card_config_type1.card_type = payload->card_config.card_config_type1.card_type;
            f_current_videguard_ca_data.card_config_ex.card_config.card_config_type1.card_id_check_digit = payload->card_config.card_config_type1.card_id_check_digit;
            if (f_TMSCASettingsChangeHandler != NULL)
            {
                f_TMSCASettingsChangeHandler(SMARTCARD_NUMBER, &card_id);
            }

#ifdef ENABLED_WATER_MARKING_SUPPORT
            WaterMark_API_SetUniqueIdentifier(f_current_videguard_ca_data.card_config_ex.card_config.card_config_type1.card_id);

#if (defined (FEATURE_CMAF_2_0) && defined (ENABLED_WATER_MARKING_SUPPORT) && defined (CIVOL_WATER_MARKING_USED))
            EPGE_DBG(("HandleCAStatus_CA_CARD_CONFIG_EX: Calling WaterMark_API_Trigger_Wm()"));
            WaterMark_API_Trigger_Wm(TRUE);
#endif
#endif /* ENABLED_WATER_MARKING_SUPPORT */

#ifdef FEATURE_EPGE_UPNP_DEVICE_SETTINGS
            if (old_card_id != payload->card_config.card_config_type1.card_id)
            {
                STORAGE_InitUpnpDeviceSettings();
                /*ULive01752348: Enable the UPNP services here as well. This would be required
                  if smart card ID is set after smart card ready notification is sent by Verifier*/
                UPNPCLIENT_ControlServices();

#ifdef ENABLE_BG_DEVICE_DISCOVERY
                UPNPCLIENT_ControlCPOperations();
#endif /* ENABLE_BG_DEVICE_DISCOVERY */
            }
#endif /* FEATURE_EPGE_UPNP_DEVICE_SETTINGS */

#ifdef FEATURE_CONTENT_USER_RATING
           UPM_HandleCAStatusCardConfigEx(payload);
#endif /* FEATURE_CONTENT_USER_RATING */
        }
        else if(payload->tag == CA_CARD_INFO_TAG)
        {
            EPGE_DBG(("HandleCAStatus_CA_CARD_CONFIG_EX: Input: Payload - Card Authorised = %d", payload->card_config.card_info.card_authorised));
            f_current_videguard_ca_data.card_authorised = payload->card_config.card_info.card_authorised;
            f_current_videguard_ca_data.info_byte= payload->card_config.card_info.info_bytes[0];

#ifdef FEATURE_CHANNEL_SEGMENTATION
            CSPROFILE_HandleStbAttributeUpdate(CS_PROFILE_ATTRIBUTE_OTHER);
#endif /*FEATURE_CHANNEL_SEGMENTATION*/

#ifdef FEATURE_CIVOLUTION_WATERMARKING_SUPPORT
            SetSmartCardIdForWatermarking(f_current_videguard_ca_data.card_authorised, f_current_videguard_ca_data.card_config_ex.card_config.card_config_type1.card_id);
#endif /* FEATURE_CIVOLUTION_WATERMARKING_SUPPORT */
            if(NotifyTMSCASystemHandler != NULL)
            {
                EPGE_DBG(("HandleCAStatus_CA_CARD_CONFIG_EX: calling NotifyTMSCASystemHandler for CA_SYSTEM_NOTIFICATION_CA_CARD_CONFIG_EX"));
                NotifyTMSCASystemHandler(VG_EVENT_TYPE_CA_SYSTEM_STATUS, CA_SYSTEM_NOTIFICATION_CA_CARD_CONFIG_EX, (const void *)payload);
            }
        }

#ifdef FEATURE_IP_CMDC_CLIENT
        /* Setting SmartCard ID*/
        SetSmartCardIDWithCMDC(f_current_videguard_ca_data.card_config_ex.card_config.card_config_type1.card_id);
#endif
        /* Notify the Event for CA Card configuration */
        if(NotifyCASystemHandler != NULL)
        {
            NotifyCASystemHandler(CA_SYSTEM_NOTIFICATION_CA_CARD_CONFIG_EX);
        }
        /*VideoGuard listener */
        if(OK == ENGAPIContextGetPrimaryContextID(&context_id))
        {
            NotifyVGStatusChange( EV_CA_CARD_CONFIG_EX, context_id );
        }

     EPGE_DBG(("HandleCAStatus_CA_CARD_CONFIG_EX: return status = OK"));
        return OK;
    }

/* EV_CA_CHAIN_STATUS handler function */
static STATUS
    HandleCAStatus_CA_CHAIN_STATUS(_in_ PL_CA_CHAINING_STATUS *payload, _in_ BOOLEAN notify)
    {
        STATUS              status          = OK;
        LOCATOR             locator         = {0};
        USHORT              list_index      = 0;

       EPGE_DBG(("HandleCAStatus_CA_CHAIN_STATUS: Input: Payload - Chaining Stage = %d", payload->chaining_stage));
        /* Update the master VIDEOGUARD_CA_DATA structure */
        memcpy((void *)&(f_current_videguard_ca_data.card_chain_data.event_status), (const void *)payload, sizeof(PL_CA_CHAINING_STATUS));

        f_current_videguard_ca_data.card_chain_data.in_use_status = CARD_CHAIN_STATUS_USE_EVENT_PAYLOAD;

        for (list_index = 0; list_index < EPGE_MAX_NUMBER_OF_CONTEXTS; list_index++)
        {
            GetCurrentLocator(list_index, &locator);
            NotifyVGStatus(f_current_videguard_ca_data.context_ca_data[list_index].context_id,
                EVENT_CURRENT, &locator, PURCHASE_STATUS_NONE, notify, EV_CA_CHAIN_STATUS);
        }
        EPGE_DBG(("HandleCAStatus_CA_CHAIN_STATUS: return status = %d", status));
        return status;
    }

static STATUS HandleConfig_CA_EXTENDED_CONFIG(_in_ PL_CA_EXTENDED_CONFIG *payload)
{
    STATUS  status = OK;
    UBYTE   xtv_capability_mask = 0;
    CONTEXT_ID context_id = 0;
    static UBYTE   curr_xtv_support = 0xFF;

    EPGE_DBG(("HandleConfig_CA_EXTENDED_CONFIG: Input: Payload - Info = %d", payload->info));
    memcpy((void *)&(f_current_videguard_ca_data.ca_extended_config), (const void *)payload,
    sizeof(PL_CA_EXTENDED_CONFIG));

    xtv_capability_mask = CLIENT_GetXTVCapabilityMask();

    if ((((PL_CA_EXTENDED_CONFIG*)payload)->info & xtv_capability_mask) == xtv_capability_mask)
    {
        EPGE_DBG(("HandleConfig_CA_EXTENDED_CONFIG: XTV Capabilty Mask(s) Set"));
        f_xtv_support =  TRUE;
    }
    else
    {
        EPGE_DBG(("HandleConfig_CA_EXTENDED_CONFIG: XTV Capabilty Mask(s) NOT Set"));
        f_xtv_support =  FALSE;
    }

    SetVideguardDataToLPS();

    /* ULive00773191 */
    if(NotifyCASystemHandler != NULL)
    {
        NotifyCASystemHandler(CA_SYSTEM_NOTIFICATION_XTV_SUBSCRIPTION_BIT_MODIFIED);
    }

    if(NotifyTMSCASystemHandler != NULL)
    {
        NotifyTMSCASystemHandler(VG_EVENT_TYPE_CA_SYSTEM_STATUS, CA_SYSTEM_NOTIFICATION_XTV_SUBSCRIPTION_BIT_MODIFIED, (const void *)payload);
    }
    /*VideoGuard listener */
    if(OK == ENGAPIContextGetPrimaryContextID(&context_id))
    {
        NotifyVGStatusChange( EV_CA_EXTENDED_CONFIG, context_id );
    }

#if defined ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE
    if (curr_xtv_support != f_xtv_support)
    {
        XTVDEVICEVALIDATION_HandleXtvBitChange();
    }
    curr_xtv_support = f_xtv_support;
#endif /* ENABLE_PLUGGABLE_DEVICE_VALIDATION_IN_ENGINE */

    EPGE_DBG(("HandleConfig_CA_EXTENDED_CONFIG: return status = %d", status));
    return status;
}


/* EV_CA_VERSION internal handler function */
static STATUS
    HandleCAStatus_CA_VERSION(_in_ PL_CA_VERSION* payload)
    {
        STATUS              status          = OK                ;

    EPGE_DBG(("HandleCAStatus_CA_VERSION: Input: Payload - CA API Version = %ld", payload->ca_api_version));
        /* Update the master CA DATA structure */
        memcpy((void *)&(f_current_videguard_ca_data.version), (const void *)payload, sizeof(PL_CA_VERSION));
          EPGE_DBG(("HandleCAStatus_CA_VERSION: return status = %d", status));
        return status;
    }

static STATUS HandleCAStatus_CA_USER_PARAMETERS_READY(
    _in_ PL_CA_USER_PARAMETERS_READY *payload)
{
    STATUS  status = OK;
    PL_PARENTAL_EVENT   parental_payload = {PARENTAL_EVENT_NONE,{0}};

    /* Perform parental rating migration, once Smart card is ready */
    if(TRUE == CLIENT_IsParentalMigrationSupported())
    {
        PerformParentalThresholdMigration();
    }

    parental_payload.event = PARENTAL_EVENT_SMART_CARD_READY;
    /* Notify the Videoguard handler */
    VIDEOGUARD_HandleParentalRatingEvent (&parental_payload);
    EPGE_DBG(("HandleCAStatus_CA_USER_PARAMETERS_READY: return status = %d", status));

    return status;
}

static STATUS
    HandleCAStatus_CA_CARD_IMAGE_VERSION(_in_ PL_CA_CARD_IMAGE_VERSION* payload)
    {
        STATUS      status  = OK ;
        EPGE_DBG(("HandleCAStatus_CA_CARD_IMAGE_VERSION"));
        /* Update the master CA DATA structure */
        memcpy((void *)&(f_current_videguard_ca_data.card_image_version), (const void *)payload, sizeof(PL_CA_CARD_IMAGE_VERSION));
        EPGE_DBG(("HandleCAStatus_CA_CARD_IMAGE_VERSION[current_image_version = %d ]",f_current_videguard_ca_data.card_image_version.current_image_version));
        return status;
    }

/*Handle unknown CA system ID*/
static STATUS
    HandleCAStatus_CA_UNKNOWN_CA_SYSTEM(_in_ PL_UNKNOWN_CAS* payload, _in_ BOOLEAN notify)
    {
        STATUS      status  = OK ;
        LOCATOR     locator = {0};
             USHORT context_index = 0;

        EPGE_DBG(("HandleCAStatus_CA_CA_UNKNOWN_CAS"));

             status = GetIndexFromXconn((XCONNECTION )(((PL_UNKNOWN_CAS*)payload)->xconnection), &context_index);

        /***
            ULive00600351: In case of CARD removed the verifier is posting a CA UNKOWN CAS ID.
            This cannot be suppressed in the CASM.EPGE should not handle this event if the card
            is removed or invalid card etc.
        */

        if ((OK == status) && ((f_current_videguard_ca_data.card_status.card_status  ==  CA_CARD_INSERTED) ||
            (f_current_videguard_ca_data.card_status.card_status == CA_CARD_READY)))
        {
            /* Clear the Previous cached data */
            memset(f_unknown_ca_system_ids, 0, sizeof(f_unknown_ca_system_ids));
            f_current_videguard_ca_data.context_ca_data[context_index].ca_unknown_system_ids.ca_system_id = f_unknown_ca_system_ids;
            f_current_videguard_ca_data.context_ca_data[context_index].ca_unknown_system_ids.no_of_unknown_CAsysID = 0;

            if (payload != NULL)
            {
                /* Update the master CA DATA structure */
                memcpy((void *)&(f_current_videguard_ca_data.context_ca_data[context_index].ca_unknown_system_ids),(const void *)payload, sizeof(PL_UNKNOWN_CAS));
            }
            else
            {
                EPGE_ERROR_DBG((" PL_UNKNOWN_CAS Payload is NULL"));
            }

            GetCurrentLocator(context_index, &locator);

            NotifyVGStatus(f_current_videguard_ca_data.context_ca_data[context_index].context_id,
                     EVENT_CURRENT, &locator, PURCHASE_STATUS_NONE, notify, EV_CA_UNKNOWN_CAS);

#ifdef FEATURE_EMS_TEST_FRAME_WORK
            if (IsEMSRequestedTuneToChannel())
            {
                 EMS_SRV_MSG             msg={0};
                 memset(&msg, 0, sizeof(EMS_SRV_MSG));
                 msg.msg_class =E_EMS_SRV_CLASS_SERVICE_RUNNING_STATUS;
                 msg.type = E_EMS_SRV_MSG_CLASS_TYPE_SERVICE_UNKNOWN_CA_STATUS;
                 msg.info.ems_tune_info.service_id= locator.loc.evt_ref.service_id;
                 msg.info.ems_tune_info.ts_id= locator.loc.evt_ref.transport_stream_id;
                 EMS_SRV_SendMessage(&msg);
            }
#endif /* FEATURE_EMS_TEST_FRAME_WORK */
        }
        else
        {
            EPGE_DBG(("Getting the Unknown CAS ID On card removed [ card status =%d ]", \
                f_current_videguard_ca_data.card_status.card_status));
        }

        EPGE_DBG(("HandleCAStatus_CA_CA_UNKNOWN_CAS[no_of_unknown_CAsysID = %d ]", \
            f_current_videguard_ca_data.context_ca_data[context_index].ca_unknown_system_ids.no_of_unknown_CAsysID));
        return OK;
    }

static void SetExpirationDateForOPPVEvent(_in_ LOCATOR *locator, _in_ LOCATOR *xtv_locator)
{
    PURCHASE_OPTION     purchase_option = {0};
    STATUS              status          = ERROR;
    XSTATUS             xstatus         = XSTATUS_ERROR;
    ULONG               expiry_dates_types = 0;

    status = CLIENT_GetCAExpiryDateTypesSupported(&expiry_dates_types);

    if (OK == status)
    {
        status = GetPurchaseOptionFromLocator(locator, OPTION_TYPE_ALL , &purchase_option);
        EPGE_DBG(("GetPurchaseOptionFromLocator returned. Status = %d", status));

        EPGE_DBG(("SetExpirationDateForOPPVEvent : FED[%ld] MED[%ld] EED[%d] oppv_exp[%ld] entitlement_location[%d] entitlement_type[%d] entitlement_status[%d]",
                purchase_option.extra_info.final_expiry_date, purchase_option.extra_info.expiration_date,
                purchase_option.extra_info.rent_duration, purchase_option.extra_info.oppv_expiration_date,
                purchase_option.extra_info.entitlement_location, purchase_option.entitlement_type,
                purchase_option.entitlement_status));
        if ((purchase_option.extra_info.entitlement_location == CA_ENTITLEMENT_OPPV) && (status == OK) )
        {
            /* Setting the OPPV expiration date as MED for catalog events */
            if (expiry_dates_types & CA_EXPIRY_DATE_TYPE_MED)
            {
                xstatus = LPS_API_XCtlgSetXTVEventExpiryDate(xtv_locator, purchase_option.extra_info.oppv_expiration_date);
                EPGE_DBG(("LPS_API_XCtlgSetXTVEventExpiryDate returned. purchase_option.extra_info.oppv_expiration_date = 0x%x Status = %d", \
                           purchase_option.extra_info.oppv_expiration_date, xstatus));

                /* If we did not found the event in general catalog, we are setting the MED in RB catalog */
                if (xstatus == XCATALOG_WARN_DIDNT_FIND_BY_ID)
                {
                    xstatus = LPS_API_XCtlgSetXTVEventExpiryDateForRB(xtv_locator, purchase_option.extra_info.oppv_expiration_date);
                    EPGE_DBG(("LPS_API_XCtlgSetXTVEventExpiryDateForRB returned. purchase_option.extra_info.oppv_expiration_date = 0x%x Status = %d", \
                               purchase_option.extra_info.oppv_expiration_date, xstatus));
                }
            }

            /* Setting the final expiry date acquired from the FECM for catalog events */
            if (expiry_dates_types & CA_EXPIRY_DATE_TYPE_FED)
            {
                xstatus = LPS_API_XCtlgSetXTVEventFinalExpirationDate(xtv_locator, purchase_option.extra_info.final_expiry_date);
                EPGE_DBG(("LPS_API_XCtlgSetXTVEventFinalExpirationDate. purchase_option.extra_info.final_expiry_date = 0x%x Status = %d", \
                           purchase_option.extra_info.final_expiry_date, xstatus));

                /* If we did not found the event in general catalog, we are setting the FED in RB catalog */
                if (xstatus == XCATALOG_WARN_DIDNT_FIND_BY_ID)
                {
                    xstatus = LPS_API_XCtlgSetXTVEventFinalExpirationDateForRB(xtv_locator, purchase_option.extra_info.final_expiry_date);
                    EPGE_DBG(("LPS_API_XCtlgSetXTVEventFinalExpirationDateForRB. purchase_option.extra_info.final_expiry_date = 0x%x Status = %d", \
                               purchase_option.extra_info.final_expiry_date, xstatus));
                }
            }
        }
    }
    else
    {
        EPGE_DBG(("CLIENT_GetCAExpiryDateTypesSupported failed. Expiry Date not Set"));
    }

    EPGE_DBG(("SetExpirationDateForOPPVEvent: Return Status = %d xstatus = %d", status, xstatus));
}

/* Gets the mapped  country code from the client defined mapper list */
static STATUS GetMappedCountryCode(_in_out_ COUNTRY_CODE *country_code)
{
    STATUS          status              = OK    ;
    USHORT          table_row_index     = 0;
    COUNTRY_CODE    *map_country_code   = NULL;

    EPGE_DBG(("GetMappedCountryCode: Input Country Code = [%c%c%c]", \
            country_code->country[0], country_code->country[1], country_code->country[2]));

     for(table_row_index = 0; table_row_index < CLIENT_GetMaxContryCodeList(); table_row_index++)
     {
        status = CLIENT_GetCountryCodeMapperData(table_row_index, &map_country_code);
        if(status == OK)
        {
            if( (map_country_code->country[0] == country_code->country[0]) &&
                (map_country_code->country[1] == country_code->country[1]) &&
                (map_country_code->country[2] == country_code->country[2])  )
            {
                *country_code = *(++map_country_code);
                break;
            }
        }
     }

    EPGE_DBG(("GetMappedCountryCode: Return status = %d, Output Country Code = [%c%c%c]", \
            status,country_code->country[0], country_code->country[1], country_code->country[2]));
     return status;
}


#ifdef FEATURE_OPEN_APP_SUPPORT
static void UpdateTimeZoneInfo(_in_ COUNTRY_CODE        *country_code)
{
    UBYTE *tz_softlink_path = NULL;
    UBYTE *tz_prefix_path = NULL;
    UBYTE *tz_info = NULL;
    TIME_ZONE_COUNTRY_DATA *timezone_data = NULL;
    ULONG max_supported_country = 0;
    ULONG loop_count = 0;
    ULONG tz_length = TIMEZONE_COUNTRYCODE_VALUE_LENGTH_MAX;
    char time_zone[TIMEZONE_COUNTRYCODE_VALUE_LENGTH_MAX] = {0};

    if (OK == CLIENT_GetTimeZoneInfo(&tz_softlink_path, &tz_prefix_path, &timezone_data, &max_supported_country))
    {
        if (tz_softlink_path != NULL && tz_prefix_path != NULL && timezone_data != NULL && max_supported_country > 0)
        {
            EPGE_DBG(("UpdateTimeZoneInfo: tz_softlink_path[%s] tz_prefix_path[%s] max_supported_country[%d] ReqCountryCode [%c%c%c]",
                            tz_softlink_path, tz_prefix_path, max_supported_country,
                            country_code->country[0], country_code->country[1], country_code->country[2]));

            for (loop_count = 0; loop_count < max_supported_country; loop_count++)
            {
                if (timezone_data[loop_count].country_code[0] == country_code->country[0]
                       && timezone_data[loop_count].country_code[1] == country_code->country[1]
                       && timezone_data[loop_count].country_code[2] == country_code->country[2])
                {
                    snprintf((char *)time_zone,
                                TIMEZONE_COUNTRYCODE_VALUE_LENGTH_MAX,
                                "%s%s", tz_prefix_path, timezone_data[loop_count].time_zone_value);
                    EPGE_DBG(("UpdateTimeZoneInfo: time_zone[%s]", time_zone));
                    /* Set the TimeZone in the OS/Kernel */
                    if (OS_NO_ERR == OSSetTimeZone(tz_softlink_path, time_zone))
                    {
                        tz_info = timezone_data[loop_count].time_zone_value;
                        if (timezone_data[loop_count].time_zone_offset[0] != '\0')
                        {
                            /* time_zone_offset will be set if present. Else time_zone_value will be set. */
                            tz_info = timezone_data[loop_count].time_zone_offset;
                            tz_length = TIMEZONE_OFFSET_LENGTH_MAX;
                        }
                        EPGE_DBG(("UpdateTimeZoneInfo: Adding time_zone[%s] to VWS", tz_info));
                        /* Set the TimeZone to CTAP and dCTAP */
                        if (VWS_STATUS_OK != VWSC_UHE_UpdateTimeZone(tz_info,
                                                    strnlen_s(tz_info, TIMEZONE_COUNTRYCODE_VALUE_LENGTH_MAX)))
                        {
                            EPGE_ERROR_DBG(("UpdateTimeZoneInfo: VWSC_UHE_UpdateTimeZone failed"));
                            /*TODO: On Failure of VWSC_UHE_UpdateTimeZone() need to revert back*/
                        }
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("UpdateTimeZoneInfo: OSSetTimeZone failed"));
                    }
                    break;
                }
            }
        }
        else
        {
            EPGE_ERROR_DBG(("UpdateTimeZoneInfo: Got Invalid Data from CLIENT_GetTimeZoneInfo"));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("UpdateTimeZoneInfo: CLIENT_GetTimeZoneInfo failed"));
    }
    return;
}
#endif /* #ifdef FEATURE_OPEN_APP_SUPPORT */

/* EV_CA_VERSION internal handler function */
static STATUS
    HandleCAStatus_CA_REGION_CONFIG(_in_ PL_CA_REGION_CONFIG * payload)
    {
        STATUS              status          = OK    ;
        COUNTRY_CODE        country_code    = {{0}} ;
        COUNTRY_CODE        country_code_old    = {{0}} ;
        USHORT              currency_id     = 0;
        NVRAM_REGION_INFO region_info = {0,0,{{0}}};
        BOOLEAN is_set_region_info = FALSE;

#ifdef DYNAMIC_BAT_PID_HANDLING
        UBYTE               region_block_index = 0;
        USHORT              region_bit_location = 0;
        TABLE_TYPE_PID      ghost_bat_type_pid[2] = {0};
        BOOLEAN             result = FALSE;
#endif

#ifdef FEATURE_METADATA_IMAGE_CACHING
        REGION_ID_SOURCE region_id_source = REGION_ID_SOURCE_NONE;
#endif /* FEATURE_METADATA_IMAGE_CACHING */

#ifdef FEATURE_CONFIGURE_WIFI_DOMAIN
        COUNTRY_CODE        wifi_country_code   = {{0}} ;
        UBYTE wifi_domain[WIFI_REGULATORY_DOMAIN_MAX_LENGTH];
#endif

#ifdef ENABLE_SAFEC_LIB_SUPPORT
        errno_t err_status = EOK;
#endif

        EPGE_DBG(("HandleCAStatus_CA_REGION_CONFIG: Input: Payload Country Code = %c%c%c, Region Code = %u", \
            payload->country_code[0],payload->country_code[1],payload->country_code[2], payload->region_code));

#ifdef ENABLE_SAFEC_LIB_SUPPORT
        err_status = memcpy_s(country_code_old.country, MAX_COUNTRY_CODE_LENGTH, f_current_videguard_ca_data.ca_region_config.country_code, MAX_COUNTRY_CODE_LENGTH);
#else
        memcpy(country_code_old.country, f_current_videguard_ca_data.ca_region_config.country_code, MAX_COUNTRY_CODE_LENGTH);
#endif
        memcpy((void *)&(f_current_videguard_ca_data.ca_region_config), (const void *)payload,
                sizeof(PL_CA_REGION_CONFIG));

#ifdef ENABLE_SAFEC_LIB_SUPPORT
        if(err_status == EOK)
        {
            err_status = memcpy_s(country_code.country, MAX_COUNTRY_CODE_LENGTH, payload->country_code, MAX_COUNTRY_CODE_LENGTH);
        }
#else
        memcpy(country_code.country, payload->country_code, MAX_COUNTRY_CODE_LENGTH);
#endif

        if ((country_code.country[0] != country_code_old.country[0]) ||
            (country_code.country[1] != country_code_old.country[1]) ||
            (country_code.country[2] != country_code_old.country[2]))
        {
#ifdef ENABLE_SAFEC_LIB_SUPPORT
            if (err_status == EOK)
#endif
            {
                if (f_TMSCASettingsChangeHandler != NULL)
                {
                    f_TMSCASettingsChangeHandler(COUNTRY_CODE_CA, country_code.country);
                }

#ifdef FEATURE_OPEN_APP_SUPPORT
                UpdateTimeZoneInfo(&country_code);
#endif /* FEATURE_OPEN_APP_SUPPORT  */
            }
        }

#ifdef FEATURE_CONFIGURE_WIFI_DOMAIN
        /*  Check if the country code is available in the wifi mapper list,
            if available, set wifi regulatory domain with that country code,
            if not available, get default country code from client config and  set wifi regulatory domain
            if getting default country code from client config fails, then set same country code received from payload
        */
        memcpy(wifi_country_code.country, payload->country_code, 3);
        if (ERROR == CLIENT_GetWifiRegulatoryDomain(&wifi_country_code,wifi_domain))
        {
            EPGE_DBG(("Wifi Country code not found in mapper, getting default country code from client config"));
            if (OK == CLIENT_GetDefaultCountryCodeForWifiRegulatoryDomain (&wifi_country_code))
            {
                EPGE_DBG(("Got default country code for Wifi regulatory domain : Country Code = %c%c%c",
                    wifi_country_code.country[0],wifi_country_code.country[1],wifi_country_code.country[2]));
            }
        }
        WIFI_SetWifiRegulatoryDomain(&wifi_country_code);
#endif /* FEATURE_CONFIGURE_WIFI_DOMAIN */

        EPGE_DBG(("Calling APISetSiCountryCode with Country Code Param"));
        status = APISetSiCountryCode(country_code);
        EPGE_DBG(("APISetSiCountryCode returned. Status = %d", status));

        if(CLIENT_EnableCountryCodeMapper() == TRUE)
        {
            EPGE_DBG(("HandleCAStatus_CA_REGION_CONFIG: CLIENT_EnableCountryCodeMapper() == TRUE"));
            GetMappedCountryCode(&country_code);
        }
        if(TRUE == CLIENT_IsOverrideCardRegionID())
        {
            status = STORAGE_GetRegionInfo(&region_info);
            if (status == OK && region_info.region_id != INVALID_REGION_ID)
            {
                status = APISetCountryAndRegion(region_info.country_code, region_info.region_id);
                EPGE_DBG(("HandleCAStatus_CA_REGION_CONFIG: APISetCountryAndRegion returned. Status = %d",status));
                is_set_region_info = TRUE;
            }
        }
        if(is_set_region_info == FALSE)
        {
            EPGE_DBG(("Calling APISetCountryAndRegion with Country Code and Region Code"));
            status = APISetCountryAndRegion(country_code, payload->region_code);
            EPGE_DBG(("APISetCountryAndRegion returned. Status = %d", status));
            is_set_region_info = TRUE;
        }

        status = ENGAPIVideoguardGetCurrencyID(&currency_id);
        EPGE_DBG(("ENGAPIVideoguardGetCurrencyID returned. Status = %d, Output: Currency id = %d", status, currency_id));
        if(status == OK)
        {
            SetClientCurrencyTable(currency_id);
        }
#ifdef FEATURE_EPG_COLOURING
        VIDEOGUARD_GetCaPersonalBits();
#endif
#ifdef FEATURE_SKIP_CHANNEL_BY_CARDBIT
      VIDEOGUARD_CheckAndUpdateSkipRegionBlock(TRUE);
#endif
#ifdef FEATURE_ONEWAY_RECOMMENDATIONS
     EPGE_DBG(("OWR_HandleUpdate :: OWR_UPDATE_TYPE_ZIPCODE"));
     OWR_HandleUpdate(OWR_UPDATE_TYPE_ZIPCODE);
#endif
#ifdef DYNAMIC_BAT_PID_HANDLING
        /* CQ1502212: Dynamic BAT PID usage*/
        /* Below personal bit should be read once the corresponding notification comes from CASM (EV_CA_REGION_CONFIG) */
        region_block_index = CLIENT_GetPersonalAreaForDynamicBATPid();
        region_bit_location = CLIENT_GetPersonalBitForDynamicBATPid();
        result = VIDEOGUARD_IsCAPersonalBitSet(region_block_index, region_bit_location);
        EPGE_DBG(("VIDEOGUARD_IsCAPersonalBitSet returned in HandleCAStatus_CA_REGION_CONFIG. result = %d, region_block_index = %d, region_bit_location = %d", result, region_block_index, region_bit_location));

        /* Get Client defined private BAT PID from client.h */
        status = CLIENT_GetGhostBATPid(&ghost_bat_type_pid);

        if(status == OK)
        {
            if(result == FALSE)
            {
                /*if personal bit is not set or Smartcard is not insert -> failure return, then use private BAT PID */
                status = APISetTablePID(ghost_bat_type_pid[0].table_type, ghost_bat_type_pid[0].pid);
                EPGE_DBG(("APISetTablePID returned in HandleCAStatus_CA_REGION_CONFIG. Status = %d, ghost_bat_type_pid.table_type = %d, ghost_bat_type_pid.pid = %d", status, ghost_bat_type_pid[0].table_type, ghost_bat_type_pid[0].pid));
            }
            else
            {
                /*if personal bit is set, the set BAT PID == standard value 0x11 */
                status = APISetTablePID(ghost_bat_type_pid[1].table_type, ghost_bat_type_pid[1].pid);
                EPGE_DBG(("APISetTablePID returned in HandleCAStatus_CA_REGION_CONFIG. Status = %d, ghost_bat_type_pid.table_type = %d, ghost_bat_type_pid.pid = %d", status, ghost_bat_type_pid[1].table_type, ghost_bat_type_pid[1].pid));
            }
        }
        else
        {
            EPGE_DBG(("CLIENT_GetGhostBATPid failed. Status = %d", status));
        }
#endif

#ifdef FEATURE_METADATA_IMAGE_CACHING
        status = CLIENT_GetLocalConfigRegionIDSource(&region_id_source);
        if (status == OK && region_id_source == REGION_ID_SOURCE_REGION_ID)
        {
            IMAGECACHING_SetImageContentConfigurationSettings();
        }
#endif /* FEATURE_METADATA_IMAGE_CACHING */
#ifdef FEATURE_CHANNEL_SEGMENTATION
        CSPROFILE_HandleStbAttributeUpdate(CS_PROFILE_ATTRIBUTE_ZIP_CODE);
#endif /*FEATURE_CHANNEL_SEGMENTATION*/
        EPGE_DBG(("HandleCAStatus_CA_REGION_CONFIG return status = %d", status));
        return status;
    }

/* EV_CA_MSG_DISPLAY internal handler function */
static STATUS
    HandleCAStatus_CA_MSG_DISPLAY(_in_ PL_CA_OSD_MSG *payload, _in_ BOOLEAN notify)
    {
        CA_DATA                 ca_msg_data     = {0}               ;
        LOCATOR                 locator         = {0};
     GCA_STATUS         status  = ERROR;
        USHORT                  list_index   = 0;

    EPGE_DBG(("HandleCAStatus_CA_MSG_DISPLAY: Input: Payload - Msg Handle = %ld, Msg Number = %d, \
                Text Lenght = %d", payload->msg_handle, payload->msg_number, payload->msg_text_length));

        /*  Verifier sends CA Messages for Proximity control feature which has to be mapped to
                    Proximity Enforcement message before giving to the application. For application its not a CA OSD*/
        if ((payload->msg_number != STANDARD_OSD_MSG_PROXIMITY_WARNING) &&
            (payload->msg_number != STANDARD_OSD_MSG_PROXIMITY_ERROR))
        {
        /* Update the master VIDEOGUARD_CA_DATA structure */
        memcpy((void *)&(f_current_videguard_ca_data.osd_msg), (const void *)payload, sizeof(PL_CA_OSD_MSG));

        if((f_current_videguard_ca_data.osd_msg.msg_number == CA_MSG_OVER_AIR_OSD) ||
            (f_current_videguard_ca_data.osd_msg.msg_number == CA_MSG_SCROLLING_TEXT_OSD))
        {
        EPGE_DBG(("HandleCAStatus_CA_MSG_DISPLAY. Msg number = CA_MSG_OVER_AIR_OSD"));
            memset(f_over_air_ca_msg, 0, APP_CA_MSG_TEXT_MAX_SIZE);
            ca_msg_data.buffer          = f_over_air_ca_msg;
            ca_msg_data.buffer_length   = APP_CA_MSG_TEXT_MAX_SIZE;
            ca_msg_data.data_length     = f_current_videguard_ca_data.osd_msg.msg_text_length;
        EPGE_DBG(("Calling APICaMessageGetText for message handle = %ld", \
                    f_current_videguard_ca_data.osd_msg.msg_handle));
            status = APICaMessageGetText(f_current_videguard_ca_data.osd_msg.msg_handle, &ca_msg_data);
        EPGE_DBG(("APICaMessageGetText returned. Status = %d", status));
        }

#ifdef FEATURE_PROXIMITY_SUPPORT
            if (f_current_videguard_ca_data.osd_msg.msg_number == CA_MSG_CLEAR_SCREEN)
            {
                EPGE_DBG(("HandleCAStatus_CA_MSG_DISPLAY [CA_MSG_CLEAR_SCREEN]"));
                HandleProximityOSD(payload);
            }
#endif

        for (list_index = 0; list_index < EPGE_MAX_NUMBER_OF_CONTEXTS; list_index++)
        {
            GetCurrentLocator(list_index, &locator);
            NotifyVGStatus(f_current_videguard_ca_data.context_ca_data[list_index].context_id,
                EVENT_CURRENT, &locator, PURCHASE_STATUS_NONE, notify, EV_CA_MSG_DISPLAY);
        }
        }
#ifdef FEATURE_PROXIMITY_SUPPORT
        else
        {
            EPGE_DBG(("HandleCAStatus_CA_MSG_DISPLAY [Msg number = %d]", payload->msg_number));
            HandleProximityOSD(payload);
        }
#endif

        EPGE_DBG(("HandleCAStatus_CA_MSG_DISPLAY return status = STATUS_CONTINUE"));
        return STATUS_CONTINUE;
    }

/* EV_CA_EXTENDED_MSG_DISPLAY internal handler function */
static STATUS
    HandleCAStatus_CA_EXTENDED_MSG_DISPLAY(_in_ PL_CA_OSD_MSG *payload, _in_ BOOLEAN notify)
    {
        CA_DATA                 ca_msg_data     = {0};
        LOCATOR                 locator         = {0};
        GCA_STATUS              status  = ERROR;
        USHORT                  list_index   = 0;

     EPGE_DBG(("HandleCAStatus_CA_EXTENDED_MSG_DISPLAY:  Input: Payload - Msg Handle = %ld, Msg Number = %d, \
                Text Lenght = %d", payload->msg_handle, payload->msg_number, payload->msg_text_length));

        /* Update the master VIDEOGUARD_CA_DATA structure */
        memcpy((void *)&(f_current_videguard_ca_data.osd_msg), (const void *)payload, sizeof(PL_CA_OSD_MSG));

        if((f_current_videguard_ca_data.osd_msg.msg_number == CA_MSG_OVER_AIR_OSD) ||
            (f_current_videguard_ca_data.osd_msg.msg_number == CA_MSG_SCROLLING_TEXT_OSD))
        {
            EPGE_DBG(("HandleCAStatus_CA_EXTENDED_MSG_DISPLAY. Msg number = CA_MSG_OVER_AIR_OSD"));
            memset(f_extended_over_air_ca_msg, 0, APP_CA_EXTENDED_MSG_TEXT_MAX_SIZE);
            ca_msg_data.buffer          = f_extended_over_air_ca_msg;
            ca_msg_data.buffer_length   = APP_CA_EXTENDED_MSG_TEXT_MAX_SIZE;
            ca_msg_data.data_length     = f_current_videguard_ca_data.osd_msg.msg_text_length;
            EPGE_DBG(("Calling APICaMessageGetText for message handle = %ld", \
                    f_current_videguard_ca_data.osd_msg.msg_handle));

            status = APICaMessageGetText(f_current_videguard_ca_data.osd_msg.msg_handle, &ca_msg_data);
            EPGE_DBG(("APICaMessageGetText returned. Status = %d", status));
        }

        for (list_index = 0; list_index < EPGE_MAX_NUMBER_OF_CONTEXTS; list_index++)
        {
            GetCurrentLocator(list_index, &locator);
            NotifyVGStatus(f_current_videguard_ca_data.context_ca_data[list_index].context_id,
                EVENT_CURRENT, &locator, PURCHASE_STATUS_NONE, notify, EV_CA_EXTENDED_MSG_DISPLAY);
        }

        EPGE_DBG(("HandleCAStatus_CA_EXTENDED_MSG_DISPLAY return status = STATUS_CONTINUE"));
        return STATUS_CONTINUE;
    }

static USHORT ComputeBouquetID( _in_ USHORT bouquet_id )
{
    STATUS status = ERROR ;
    USHORT new_bouquet               = 0;
    USHORT bouquet_client_offset     = 0;
    USHORT sub_bouquet_id            = 0;
    USHORT sub_bouquet_client_offset = 0;
    NVRAM_GENERAL_SETTINGS general_settings = {0};

    if (bouquet_id == CLIENT_GetDefaultCardBouquetID())
    {
        bouquet_id = CLIENT_GetDefaultBroadcasterBouquetID();
    }

    EPGE_DBG(("ComputeBouquetID: CLIENT_EnableBouquetfromApplication() == FALSE"));
    bouquet_client_offset = CLIENT_BouquetOffset();
    EPGE_DBG(("CLIENT_BouquetOffset returned = %d", bouquet_client_offset));
    sub_bouquet_client_offset = CLIENT_SubBouquetOffset();
    EPGE_DBG(("CLIENT_SubBouquetOffset returned = %d", sub_bouquet_client_offset));

    if(bouquet_client_offset != 0)
    {
        new_bouquet = CLIENT_BouquetBaseValue();
        EPGE_DBG(("CLIENT_BouquetBaseValue returned = %d", new_bouquet));
        if(sub_bouquet_client_offset != 0)
        {
            new_bouquet += ((bouquet_id & bouquet_client_offset) >> NO_BITS_IN_BYTE);
            sub_bouquet_id = bouquet_id & sub_bouquet_client_offset;
            EPGE_DBG(("ComputeBouquetID: sub_bouquet_id  = 0x%X", sub_bouquet_id));
            APISetCoreConfigParam(SET_SUB_BOUQUET_ID,(TAG)sub_bouquet_id);
        }
        else
        {
            new_bouquet +=  (bouquet_id & bouquet_client_offset);
        }
    }
    else
    {
        new_bouquet = bouquet_id;
    }

    EPGE_DBG(("ComputeBouquetID: new_bouquet After CLIENT_BouquetOffset() and CLIENT_BouquetBaseValue() = 0x%X", new_bouquet));

    status = STORAGE_GetGeneralSettings (&general_settings);
    EPGE_DBG(("ComputeBouquetID: STORAGE_GetGeneralSettings() Status = %d, BouquetOffset = 0x%X",
        status, general_settings.emm_based_bouquet_offset));

    /* bouquet offset 0xFF mean no changes in bouquet */
    if ((OK == status) && (0xFF != general_settings.emm_based_bouquet_offset))
    {
        new_bouquet |= general_settings.emm_based_bouquet_offset;
        EPGE_DBG(("ComputeBouquetID: new_bouquet = 0x%X", new_bouquet));
    }

    return new_bouquet ;
}

static STATUS HandleCAStatus_CA_SYSTEM_CONFIG(_in_ PL_CA_SYSTEM_CONFIG *payload)
{
    STATUS          status                  = OK;
    USHORT          bouquet_id         = 0;
#ifdef FEATURE_UNIFIED_PROFILE_SUPPORT
    USHORT installation_mode          = INVALID_MODE;
#endif


    if ( NULL != payload )
    {
        bouquet_id = (USHORT)(payload->si_filtering);

        EPGE_DBG(("HandleCAStatus_CA_SYSTEM_CONFIG: Input payload: CA System id = %d, SI Filtering = %d, bouquet_id = 0x%x ", \
        payload->ca_system_id, payload->si_filtering, bouquet_id));

        memcpy((void *)&(f_current_videguard_ca_data.ca_system_config), (const void *)payload,
        sizeof(PL_CA_SYSTEM_CONFIG));

#ifdef FEATURE_UNIFIED_PROFILE_SUPPORT
        /* If user has not selected the installation mode yet, just store the bouquet_id here.
           Call VIDEOGUARD_EnableBouquetID after installation mode is selected and required FE type is set */
        status = APIGetInstallationMode(&installation_mode);
        if (INVALID_MODE == installation_mode)
        {
            StoreBouquetId(bouquet_id);
        }
        else
#endif /*FEATURE_UNIFIED_PROFILE_SUPPORT*/
        {
          status = VIDEOGUARD_EnableBouquetID( bouquet_id );
        }
    }

    EPGE_DBG(("HandleCAStatus_CA_SYSTEM_CONFIG return status = %d", status));
    return status;
}

/*Notify the blocked channel (blocking/unblocking) if required. i.e., if there is change in status  */
static STATUS
    HandleBlocked_AP_EV_EPG_RESTRICTION_BLOCKED_CHANNEL(PL_BLOCKED_STATUS* payload, _in_ BOOLEAN notify)
    {
        LOCATOR locator = {0};
        USHORT context_index = 0;
        ULONG event = AP_EV_EPG_RESTRICTION_BLOCKED_CHANNEL;
        STATUS status = ERROR;

        EPGE_DBG(("HandleBlocked_AP_EV_EPG_RESTRICTION_BLOCKED_CHANNEL: Input: Payload - Blocked = %d", \
                    payload->blocked));
        if (OK == GetIndexFromContextID((CONTEXT_ID)(ULONG)payload->private_data, &context_index))
        {
        /* Exit interactive application if interactive channel is blocked*/
            if ((TRUE == payload->blocked)
            && (A_ITV == ENGAPIStatesGetApplicationType()))
            {
                EPGE_DBG(("HandleTimeBasedBlockNotification: ITV is active"));
                ENGAPIAppStateSetLastITVExitEvent(AP_EV_EPG_RESTRICTION_BLOCKED_CHANNEL);
                status = ApplicationExitInteractive();
                EPGE_DBG(("HandleTimeBasedBlockNotification "
                    "ApplicationExitInteractive status [%d]", status));
            }
            GetCurrentLocator(context_index, &locator);

            GetEventBasedOnBlockedStatus(payload, &event);

            NotifyVGStatus((CONTEXT_ID)(ULONG)payload->private_data, EVENT_CURRENT, &locator,
                        PURCHASE_STATUS_NONE, notify, event);
        }

        EPGE_DBG(("HandleBlocked_AP_EV_EPG_RESTRICTION_BLOCKED_CHANNEL: return status = OK"));
        return OK;
    }

static STATUS HandleCAStatus_CA_EVENT_CHANGE_IN_CARD_DATA(_in_ PL_CA_CHANGE_IN_CARD_DATA *payload)
{
    GCA_STATUS gca_status = NOT_OK;

    EPGE_DBG(("HandleCAStatus_CA_EVENT_CHANGE_IN_CARD_DATA: payload_handle[%d] size[%d]",
               payload->payload_handle, payload->size));

    if (payload->size != 0)
    {
        /* Calling with NULL to free the verifier cache data */
        gca_status = APICaGetVerifierEventPayload(
                        EV_CA_EVENT_CHANGE_IN_CARD_DATA,
                        payload->payload_handle, payload->size, NULL, NULL);
        EPGE_DBG(("HandleCAStatus_CA_EVENT_CHANGE_IN_CARD_DATA: APICaGetVerifierEventPayload, gca_status[%d]",
                   gca_status));
    }

    HandlePrepaidServiceExpiration(EV_CA_EVENT_CHANGE_IN_CARD_DATA);

    return OK;
}

/* Get the priority for the given msg number */
static ULONG
    GetAppCAMsgPriority(_in_ ULONG msg_number)
    {
        USHORT                  table_index                   = 0;
        ULONG                   msg_priority            = 0;

        for(table_index = 0; table_index < f_app_ca_msg_map_table_size; table_index++)
        {
            if((f_app_ca_msg_map_table[table_index].msg_number) == msg_number)
            {
                /* pick the priority from the table. The index of the message is the priority (instead of using seperate priority) */
                msg_priority = table_index;   /*f_app_ca_msg_map_table[index].msg_priority*/
                break;
            }
        }
        EPGE_DBG(("GetAppCAMsgPriority: Input - Message Number = %ld Returning - Priority = %ld", msg_number, msg_priority));
        return msg_priority;
    }

/* Get the over air message from over air card problem message pool */
static STATUS
    GetCardProblemCAMsgNumber(_out_ ULONG *msg_number)
    {
        STATUS              status          = ERROR                                                 ;
        USHORT              table_index           = 0                                                     ;
        ULONG               card_status     = f_current_videguard_ca_data.card_status.card_status   ;
        ULONG               card_type     = f_current_videguard_ca_data.card_status.card_type;

        EPGE_DBG(("GetCardProblemCAMsgNumber: Out Param: msg number Address = 0x%x",
            msg_number));

        EPGE_DBG(("GetCardProblemCAMsgNumber: card_status = 0x%x card_type = 0x%x",
            card_status,card_type));


        if(msg_number != NULL)
        {
            /** ULive01483615 To handle Old Viewing Card. */
            if ((card_type == CA_OLD_VIEWING_CARD) && (card_status == CA_CARD_READY))
            {
                *msg_number = APP_CA_MSG_OLD_VIEWING_CARD;
                status = OK;
            }
            else
            {
                *msg_number = APP_CA_MSG_CLEAR;
                for(table_index = 0; table_index < CARD_CA_MSG_MAP_TABLE_SIZE; table_index++)
                {
                    EPGE_DBG(("GetCardProblemCAMsgNumber: card_status = 0x%x ca_payload_message = 0x%x",
                        card_status,f_card_ca_msg_map_table[table_index].ca_payload_message));


                    if((card_status) == (f_card_ca_msg_map_table[table_index]).ca_payload_message)
                    {
                        *msg_number =  (f_card_ca_msg_map_table[table_index]).msg_number;
                        EPGE_DBG(("GetCardProblemCAMsgNumber: found card_status = 0x%x msg_number = 0x%x",
                            card_status,*msg_number));

                        status = OK;
                        break;
                    }
                }
            }
        }

        EPGE_DBG(("GetCardProblemCAMsgNumber: Output msg number  = %ld. Status = %d", \
            msg_number, status));
        return status;
    }

/* Get the unknow ca system ID message */
static STATUS
    GetUnknownCASystemIDCAMsgNumber(_in_ USHORT context_index, _out_ ULONG *msg_number)
    {
        USHORT   num_of_unknown_ca_sys_id = f_current_videguard_ca_data.context_ca_data[context_index].ca_unknown_system_ids.no_of_unknown_CAsysID;

        EPGE_DBG(("GetUnknownCASystemIDCAMsgNumber: Out Param: msg number Address = 0x%x",msg_number));

        if(msg_number != NULL)
        {
            *msg_number = APP_CA_MSG_CLEAR;

            if(num_of_unknown_ca_sys_id >  0)
            {
                *msg_number = APP_CA_MSG_UNKNOWN_CA_SYSTEM_ID;
            }
        }
        EPGE_DBG(("GetUnknownCASystemIDCAMsgNumber: Output msg number  = %ld. ",msg_number));
        return OK;
    }

/* Get the over air message from card chain Status */
static STATUS
    GetChainCardCAMsgNumber(_out_ ULONG *msg_number)
    {
        STATUS              status      = OK         ;
        *msg_number = APP_CA_MSG_CLEAR;

        if(f_current_videguard_ca_data.card_chain_data.in_use_status !=CARD_CHAIN_STATUS_USE_NONE )
        {
            EPGE_DBG(("GetChainCardCAMsgNumber: In Use Status is NOT equal to CARD_CHAIN_STATUS_USE_NONE"));

            if( f_current_videguard_ca_data.card_chain_data.in_use_status == CARD_CHAIN_STATUS_USE_API_STATUS)
            {
                    EPGE_DBG(("GetChainCardCAMsgNumber: IN Use Status = CARD_CHAIN_STATUS_USE_API_STATUS"));
                 switch (f_current_videguard_ca_data.card_chain_data.api_status)
                {
                    case GCA_OK:
                EPGE_DBG(("GetChainCardCAMsgNumber: API status - Case: GCA_OK"));
                        *msg_number = APP_CA_MSG_CARD_CHAIN_ONE_MOMENT;
                        break;

                    case GCA_WRONG_CARD_NEED_NEW:
                EPGE_DBG(("GetChainCardCAMsgNumber: API status - Case: GCA_WRONG_CARD_NEED_NEW"));
                        *msg_number = APP_CA_MSG_CARD_CHAIN_WRONG_CARD_NEED_NEW;
                        break;

                    case GCA_WRONG_CARD_NEED_OLD:
                EPGE_DBG(("GetChainCardCAMsgNumber: API status - Case: GCA_WRONG_CARD_NEED_OLD"));
                        *msg_number = APP_CA_MSG_CARD_CHAIN_WRONG_CARD_NEED_OLD;
                        break;

                    default:
                EPGE_DBG(("GetChainCardCAMsgNumber: API status - Case: default"));
                        *msg_number =  APP_CA_MSG_CARD_CHAIN_FAILED;
                        break;
                }
            }
            else if( f_current_videguard_ca_data.card_chain_data.in_use_status == CARD_CHAIN_STATUS_USE_EVENT_PAYLOAD)
            {
                    EPGE_DBG(("GetChainCardCAMsgNumber: IN Use Status = CARD_CHAIN_STATUS_USE_EVENT_PAYLOAD"));
                    switch (f_current_videguard_ca_data.card_chain_data.event_status.chaining_stage)
                    {
                        case CA_CHAIN_STAGE_COMPLETED:
                    EPGE_DBG(("GetChainCardCAMsgNumber: Chaining Stage Case: CA_CHAIN_STAGE_COMPLETED"));
                             *msg_number = APP_CA_MSG_CARD_CHAIN_COMPLETED;
                            break;

                        case CA_CHAIN_STAGE_SWITCH_TO_NEW_CARD:
                    EPGE_DBG(("GetChainCardCAMsgNumber: Chaining Stage Case: CA_CHAIN_STAGE_SWITCH_TO_NEW_CARD"));
                            *msg_number = APP_CA_MSG_CARD_CHAIN_NEED_NEW_CARD;
                            break;

                        case CA_CHAIN_STAGE_SWITCH_TO_OLD_CARD:
                    EPGE_DBG(("GetChainCardCAMsgNumber: Chaining Stage Case: CA_CHAIN_STAGE_SWITCH_TO_OLD_CARD"));
                             *msg_number = APP_CA_MSG_CARD_CHAIN_NEED_OLD_CARD;
                            break;

                        case CA_CHAIN_STAGE_INITIATING:
                    EPGE_DBG(("GetChainCardCAMsgNumber: Chaining Stage Case: CA_CHAIN_STAGE_INITIATING"));
                             *msg_number = APP_CA_MSG_CARD_CHAIN_INITIATING;
                            break;

                        case CA_CHAIN_STAGE_FAILED:
                        case GCA_CARD_ERROR:
                        case GCA_CARD_NOT_CHAINABLE:
                        case GCA_INSUFFICIENT_MEMORY_AVAILABLE:
                        case GCA_NOT_SUPPORTED:
                        default:
                EPGE_DBG(("GetChainCardCAMsgNumber: Chaining Stage ERROR Case"));
                             *msg_number = APP_CA_MSG_CARD_CHAIN_FAILED;
                            break;

                    }
            }

        }
        EPGE_DBG(("GetChainCardCAMsgNumber: Return status = %d, Output: Message Number = %d", \
                    status, *msg_number));
        return status;
    }

/* Get CA message for blocked channels  */
static STATUS
    GetBlockedChannelMsgNumber(USHORT context_index, ULONG *blocked_msg)
    {
        STATUS status = OK;
        *blocked_msg = APP_CA_MSG_CLEAR;

        if (TRUE == f_current_channel_blocked[context_index])
        {
            *blocked_msg = APP_CA_MSG_CHANNEL_BLOCKED;
        }
        EPGE_DBG(("GetBlockedChannelMsgNumber: Return status = %d. Output: Block Message = %ld", \
                    status, *blocked_msg));
        return status;
    }


/* Get the ca display message from CASM display message pool(including over air OSD) */
static STATUS
    GetCADisplayCAMsgNumber(_in_ ULONG *msg_number)
    {
        STATUS              status                  = ERROR                                             ;
        USHORT              table_index                   = 0                                                 ;
        ULONG               over_air_msg_number     = f_current_videguard_ca_data.osd_msg.msg_number    ;

        EPGE_DBG(("GetCADisplayCAMsgNumber: Out Param: msg number Address = 0x%x", msg_number));
        if(msg_number != NULL)
        {
            *msg_number = APP_CA_MSG_CLEAR;
            for(table_index = 0; table_index < CA_DISPLAY_CA_MSG_MAP_TABLE_SIZE; table_index++)
            {
                if((over_air_msg_number) == (f_ca_display_ca_msg_map_table[table_index]).ca_payload_message)
                {
                    *msg_number =  (f_ca_display_ca_msg_map_table[table_index]).msg_number;
                    status = OK;
                    break;
                }
            }
        }

        EPGE_DBG(("GetCADisplayCAMsgNumber: Output: msg_number = %ld. Return status = %d", \
                    *msg_number, status));
        return status;
    }

/* Get the PPV related messages     */
static STATUS GetPpvCAMsgNumber(USHORT context_index, ULONG *msg_number)

{
    STATUS status = OK;

    *msg_number = APP_CA_MSG_CLEAR;

    EPGE_DBG(("GetPpvCAMsgNumber: Purchasable = 0x%x, Entitlement Status = 0x%x", \
                f_current_videguard_ca_data.context_ca_data[context_index].current_purchase_status.purchasable, \
                f_current_videguard_ca_data.context_ca_data[context_index].cadrm_viewing_status.entitlement_status));

    if (f_current_videguard_ca_data.context_ca_data[context_index].current_purchase_status.purchasable & CA_EVENT_STATUS_NO_PURCHASE_INFO)
    {
        *msg_number =   APP_CA_MSG_NO_PURCHASE_INFO;
    }
    else
    {
        /* If is purchasable and has not been purchased already then -- OFFER PPV   */
        if ( f_current_videguard_ca_data.context_ca_data[context_index].current_purchase_status.purchasable & CA_EVENT_STATUS_PURCHASE_AVAILABLE_MASK )
        {
            *msg_number = APP_CA_MSG_OFFER_PPV;

            /* In free preview - higher priority than offer PPV, override the previous msg. */
            if (f_current_videguard_ca_data.context_ca_data[context_index].cadrm_viewing_status.entitlement_status & CA_EVENT_STATUS_AUTHORISED_MASK)
            {
                *msg_number = APP_CA_MSG_OFFER_FREE_PREVIEW;
            }
        }
    }
    EPGE_DBG(("GetPpvCAMsgNumber: Return status = %d. Output: msg_number = %ld", status, *msg_number));
    return status;
}

/* Get the over ca problem message from over ca problem message pool */
static STATUS GetVGProblemMsgNumber(_in_ ULONG* ca_problem, _in_ USHORT type,
                                _out_ ULONG *msg_number,_in_ ULONG problem_type)
{
    STATUS status = ERROR;
    ULONG msg_priority = 0;
    ULONG current_msg_number = 0;

    EPGE_DBG(("GetVGProblemMsgNumber: Input: ca_problem = [%x], "
            "OutParam msg_number Address = [0x%x]", *ca_problem, msg_number));

    if ((ca_problem != NULL) && (msg_number != NULL))
    {
        if (problem_type == PT_VIEWING_PROBLEM)
        {
            status = VIDEOGUARD_GetVGViewingProblemMsgPriority( ca_problem,
                            type, &msg_priority, &current_msg_number);
        }
        else if (problem_type == PT_PURCHASE_PROBLEM)
        {
            status = VIDEOGUARD_GetCAPurchaseProblemCAMsgPriority(ca_problem,
                            CA_PROBLEM_VIEWING_PROBLEM_SIZE,
                                            &msg_priority, &current_msg_number);
        }
        else
        {
            EPGE_DBG(("GetVGProblemMsgNumber Invalid Problem Type"));
        }
        if (status == OK)
        {
            *msg_number = current_msg_number;
        }
    }

    EPGE_DBG(("GetVGProblemMsgNumber: Return Status = [%d]. Output: Message Number = [%d]",
                status, *msg_number));
    return status;
}

/* Check if viewing problem exists in the problem passed */
static BOOLEAN IsProblemMessageExist( _in_ ULONG* problem,
                    _in_ ULONG payload_message, _in_ USHORT problem_len)
{
    USHORT loop_index = 0;
    BOOLEAN isProblem = FALSE ;

    /* loop through number of words */
    while ( loop_index < problem_len )
    {
        /* check for the problem in each word i.e. problem[loop_index] */
        if( (problem[loop_index]!= 0) && (problem[loop_index] & payload_message))
        {
            /* problem exists if any bit in any word is set */
            isProblem = TRUE;
            break;
        }
        loop_index++;
    }
    EPGE_DBG(("IsProblemMessageExist: isProblem = %u problem_len = %u ",isProblem, problem_len));
    return isProblem ;
}

/*Sort out message priority and get the highest message priority &
                                        its cooresponding message number */
static void GetHighestMsgPriority( _in_ ULONG *problem,_in_ USHORT type,
    _out_ ULONG *msg_number, _out_ ULONG *highest_msg_priority)
{
    ULONG current_msg_priority = 0;
    USHORT problem_len = 0;
    ULONG payload_message = 0;
    ULONG msg_numb = 0;
    USHORT table_index = 0;
    USHORT table_size = 0;

    EPGE_DBG(("GetHighestMsgPriority: problem = %lu",*problem));

    if ( CADRM_ENCRYPTION_TYPE_CA == type )
    {
        problem_len = MAX_CA_VIEWING_STATUS_WORDS ;
        table_size = CA_VIEWING_PROBLEM_CA_MSG_MAP_TABLE_SIZE ;
        EPGE_DBG(("GetHighestMsgPriority: CADRM_ENCRYPTION_TYPE_CA"));
    }
    else if( CADRM_ENCRYPTION_TYPE_DRM == type )
    {
        problem_len = MAX_DRM_VIEWING_STATUS_WORDS ;
        table_size = DRM_VIEWING_PROBLEM_DRM_MSG_MAP_TABLE_SIZE;
        EPGE_DBG(("GetHighestMsgPriority: CADRM_ENCRYPTION_TYPE_DRM"));
    }

    while (table_index < table_size)
    {
        /*viewing problem can be either CA or DRM*/
        if( CADRM_ENCRYPTION_TYPE_DRM == type )
        {
            payload_message = f_drm_viewing_problem_msg_map_table[table_index].drm_payload_message;
            msg_numb = f_drm_viewing_problem_msg_map_table[table_index].msg_number ;
        }
        else if( CADRM_ENCRYPTION_TYPE_CA == type )
        {
            payload_message = f_ca_viewing_problem_ca_msg_map_table[table_index].ca_payload_message;
            msg_numb = f_ca_viewing_problem_ca_msg_map_table[table_index].msg_number ;
        }

        /*Check whether viewing problem exists in first word or 2nd word */
        if ( TRUE == IsProblemMessageExist(problem, payload_message, problem_len))
        {
            /* Check for the highest in the Client priority table */
            current_msg_priority = GetAppCAMsgPriority( msg_numb );
            if (current_msg_priority > *highest_msg_priority)
            {
                *highest_msg_priority = current_msg_priority;
                *msg_number = msg_numb;
            }
        }
        EPGE_DBG(("GetHighestMsgPriority: payload_message = %lu, msg_numb = %lu "
            "*highest_msg_priority = %lu *msg_number = %lu ",payload_message,msg_numb,
            *highest_msg_priority, *msg_number));
        table_index++;
    }

        EPGE_DBG(("GetHighestMsgPriority: msg_number = %lu,"
                "highest_msg_priority = %lu",*msg_number,*highest_msg_priority));
}

#ifdef FEATURE_DRM_SUPPORT
static STATUS GetSACMsgNumber( _out_ ULONG *msg_number )
{
    STATUS              status          = ERROR                                                 ;
    USHORT              table_index           = 0                                                     ;

    EPGE_DBG(("GetSACMsgNumber: Input: sac_error_type = [%x], OutParam msg_number Address = [0x%x]",
            f_current_videguard_ca_data.drm_sac_status.sac_status.sac_error_type, msg_number));

    if(msg_number != NULL)
    {
        *msg_number = APP_CA_MSG_CLEAR;
        for(table_index = 0; table_index < SAC_MSG_MAP_TABLE_SIZE; table_index++)
        {
            EPGE_DBG(("GetSACMsgNumber: sac_type = %u, "
                "f_sac_drm_msg_map_table[table_index]).sac_payload_message = %u",f_current_videguard_ca_data.drm_sac_status.sac_status.sac_error_type, (f_sac_drm_msg_map_table[table_index]).sac_payload_message));
            if((f_current_videguard_ca_data.drm_sac_status.sac_status.sac_error_type) == (f_sac_drm_msg_map_table[table_index]).sac_payload_message)
            {
                *msg_number =  (f_sac_drm_msg_map_table[table_index]).msg_number;
                status = OK;
                break;
            }
        }
    }

    EPGE_DBG(("GetSACMsgNumber: Output msg number  = %ld. Status = %d", \
        *msg_number, status));
    return status;
}

static void RegisterForDRMActiveServiceUpdate(void)
{
    DRM_SERVICE_NOTIFY_TYPE notify_type ={0};

    notify_type.type |= ( VGC_DSAM_ACTIVATION_NOTIFY_TYPE_ACTIVATION |
                          VGC_DSAM_ACTIVATION_NOTIFY_TYPE_SAC |
                          VGC_DSAM_ACTIVATION_NOTIFY_TYPE_SERVICES);

   notify_type.activation_type = VGC_DSAM_ACTIVATION_TYPE_TWO_WAY;

   CA_RegisterForDRMServiceStatus ( notify_type, DRMActiveSerivcesUpdateHandler);
}

static void DRMActiveSerivcesUpdateHandler(ULONG notificationType,
                                           DRM_SERVICE_STATUS service_status)
{
    DRM_EVENT_STATUS_PAYLOAD drm_status_pl;

    EPGE_DBG((" notification type [0x%d] service_status [%d]", notificationType, service_status));

    drm_status_pl.notify_type = notificationType;
    drm_status_pl.srv_status = service_status;
    APISendSelfEvent(AP_EV_MISC_DRM_ACTIVE_SRV_STATUS_UPDATE, &drm_status_pl, sizeof(DRM_EVENT_STATUS_PAYLOAD));
    EPGE_DBG(("SelfPostDRMActiveSerivcesUpdateHandler AP_EV_MISC_DRM_ACTIVE_SRV_STATUS_UPDATE "));
}

static void HandleDRMServiceUpdateEvent (DRM_EVENT_STATUS_PAYLOAD *drm_status_pl)
{
    if (drm_status_pl->notify_type & VGC_DSAM_ACTIVATION_NOTIFY_TYPE_ACTIVATION)
    {
        EPGE_DBG(("HandleDRMServiceUpdateEvent VGC_DSAM_ACTIVATION_NOTIFY_TYPE_ACTIVATION "));
    }
    else if (drm_status_pl->notify_type & VGC_DSAM_ACTIVATION_NOTIFY_TYPE_SAC)
    {
        EPGE_DBG(("HandleDRMServiceUpdateEvent VGC_DSAM_ACTIVATION_NOTIFY_TYPE_SAC "));
    }
    else if (drm_status_pl->notify_type & VGC_DSAM_ACTIVATION_NOTIFY_TYPE_SERVICES)
    {
        EPGE_DBG(("HandleDRMServiceUpdateEvent VGC_DSAM_ACTIVATION_NOTIFY_TYPE_SERVICES "));
#if (defined FEATURE_OPEN_APP_SUPPORT && defined FEATURE_MEDIA_GATEWAY_CLIENT)
      MGWCLIENT_HandleDiscoveryOperation();
#endif
    }
    else
    {
        EPGE_ERROR_DBG((" Unkown Notification Type"));
    }
}
#endif

#ifdef FEATURE_CHANNEL_SUBSCRIPTION
static void HandleSlotTypeVersionChangeEvent(_in_ CA_EVENT_SLOT_TYPE_VERSION_INFO *payload)
{
    USHORT slot_count = 0;

    EPGE_DBG(("HandleSlotTypeVersionChangeEvent, payload->number_of_slots = %d\n", payload->number_of_slots));
    for (; slot_count < payload->number_of_slots; slot_count++)
    {
        if (payload->slot_status_data[slot_count].slot_type == SLOT_SERVICE_BITMAP_BLOCK)
		{
            CASERVICEMAPPING_HandleBitMapBlockVersionChange(payload->slot_status_data[slot_count].version_number);
#ifdef FEATURE_CHANNEL_SEGMENTATION
            EPGE_DBG(("NotifyCaServiceMapperStatus :: CS_PROFILE_ATTRIBUTE_CASERVICE_ID"));
            CSPROFILE_HandleStbAttributeUpdate(CS_PROFILE_ATTRIBUTE_CASERVICE_ID);
#endif /*FEATURE_CHANNEL_SEGMENTATION*/
        }
    }
    return;
}
#endif

/* Get the ca msg text */
static STATUS
    GetAppCAMsgText(_in_ ULONG msg_number, _out_ UBYTE *msg_buffer, _in_out_ USHORT buffer_len)
    {
        STATUS              status                      = ERROR         ;
        USHORT              table_index                       = 0             ;

        EPGE_DBG(("GetAppCAMsgText: Input: msg_number = %d, Buffer Length = %d f_current_videguard_ca_data.osd_msg.msg_text_length =%d ", msg_number, buffer_len, f_current_videguard_ca_data.osd_msg.msg_text_length));

        memset(msg_buffer, 0, buffer_len);

        if((msg_number == APP_CA_MSG_OVER_AIR_OSD) || (msg_number == APP_CA_MSG_SCROLLING_TEXT_OSD) )
        {
            EPGE_DBG(("GetAppCAMsgText: msg_number is APP_CA_MSG_OVER_AIR_OSD"));
           if(f_current_videguard_ca_data.osd_msg.msg_text_length < APP_CA_MSG_TEXT_MAX_SIZE )
            {
                memcpy(msg_buffer, f_over_air_ca_msg, f_current_videguard_ca_data.osd_msg.msg_text_length);
            }
           else
            {
                memcpy(msg_buffer, f_extended_over_air_ca_msg, f_current_videguard_ca_data.osd_msg.msg_text_length);
            }
            status = OK;
        }
        else
        {
            EPGE_DBG(("GetAppCAMsgText: msg_number is NOT APP_CA_MSG_OVER_AIR_OSD"));
            /* only for Engine Purpose */
            for(table_index = 0; table_index < f_app_ca_msg_map_table_size; table_index++)
            {
                if((f_app_ca_msg_map_table[table_index].msg_number) == msg_number)
                {
                    memcpy(msg_buffer, f_app_ca_msg_map_table[table_index].msg_text, APP_CA_MSG_TEXT_MAX_SIZE);
                    status = OK;
                    break;
                }
            }
        }
        EPGE_DBG(("GetAppCAMsgText: Return Status = %d. Output message = %s", status, msg_buffer));
        return status;
    }

/* Algorithm for get the highest priority message */
/* TODO : write a algorithm */
/* get the current CA Status osd message after priority filtering */
static STATUS
    GetAppCAMsg(_in_ USHORT context_index, _out_ ULONG *msg_number)
    {
        ULONG   card_msg                = APP_CA_MSG_CLEAR;
        ULONG   cardchain_msg           = APP_CA_MSG_CLEAR;
        ULONG   over_air_msg            = APP_CA_MSG_CLEAR;
        ULONG   unknown_ca_sys_id_msg   = APP_CA_MSG_CLEAR;
        ULONG   blocked_msg             = 0;
        ULONG   ppv_msg                 = 0;
        ULONG   msg_priority            = 0;
        ULONG   old_msg_priority        = 0;
#ifdef FEATURE_TIME_BASED_BLOCK
        ULONG   time_based_blocked_msg    = 0;
#endif
#ifdef ALIGN_WITH_OVP
        UBYTE           entitlement_status;
        UBYTE           entitlement_type;
#endif /* ALIGN_WITH_OVP */

    /* Check for the Card messages related problem */
    if (IsCardMessagesNeedToBeIgnored() == FALSE)
    {
        GetChainCardCAMsgNumber(&cardchain_msg);
        if(cardchain_msg != APP_CA_MSG_CLEAR)
        {
            msg_priority = GetAppCAMsgPriority(cardchain_msg);
            EPGE_DBG(("GetAppCAMsg: Card Chaining Msg Priority = %d, "
                        "Old Priority = %d", msg_priority, old_msg_priority));
            if(msg_priority > old_msg_priority)
            {
                old_msg_priority = msg_priority;
                *msg_number      = cardchain_msg;
            }
        }

        GetCardProblemCAMsgNumber(&card_msg);

        if(card_msg != APP_CA_MSG_CLEAR)
        {
            msg_priority = GetAppCAMsgPriority(card_msg);
            EPGE_DBG(("GetAppCAMsg: Card Problem Msg Priority = %d, "
                        "Old Priority = %d", msg_priority, old_msg_priority));
            if(msg_priority > old_msg_priority)
            {
                old_msg_priority = msg_priority;
                *msg_number      = card_msg;
            }
        }
    }

    EPGE_DBG(("GetAppCAMsg: encryption_type = %u",
        f_current_videguard_ca_data.context_ca_data[context_index].cadrm_viewing_status.encryption_type));

    /* Check for the CA/DRM viewing problem */
    if( CADRM_ENCRYPTION_TYPE_DRM == f_current_videguard_ca_data.context_ca_data[context_index].cadrm_viewing_status.encryption_type)
    {
        GetVGProblemMsgNumber( f_current_videguard_ca_data.context_ca_data[context_index].cadrm_viewing_status.viewing_problem_drm,
            CADRM_ENCRYPTION_TYPE_DRM, &over_air_msg,PT_VIEWING_PROBLEM);
    }
    else if ( CADRM_ENCRYPTION_TYPE_CA == f_current_videguard_ca_data.context_ca_data[context_index].cadrm_viewing_status.encryption_type)
    {
        GetVGProblemMsgNumber( f_current_videguard_ca_data.context_ca_data[context_index].cadrm_viewing_status.viewing_problem_ca,
            CADRM_ENCRYPTION_TYPE_CA, &over_air_msg,PT_VIEWING_PROBLEM);
    }

   EPGE_DBG(("GetAppCAMsg: over_air_msg = %u",over_air_msg));

   if(over_air_msg != APP_CA_MSG_CLEAR)
   {
       msg_priority = GetAppCAMsgPriority(over_air_msg);
       EPGE_DBG(("GetAppCAMsg: CA Problem Msg Priority = %d, Old Priority = %d",
                   msg_priority, old_msg_priority));
       if(msg_priority > old_msg_priority)
       {
           old_msg_priority = msg_priority;
           *msg_number      = over_air_msg;
       }
   }

#ifdef FEATURE_DRM_SUPPORT
    /* Check for the SAC errors */
    GetSACMsgNumber( &over_air_msg );
    if(over_air_msg != APP_CA_MSG_CLEAR)
    {
        msg_priority = GetAppCAMsgPriority(over_air_msg);
        EPGE_DBG(("GetAppCAMsg: CA Problem Msg Priority = %d, Old Priority = %d",
                    msg_priority, old_msg_priority));
        if(msg_priority > old_msg_priority)
        {
            old_msg_priority = msg_priority;
            *msg_number      = over_air_msg;
        }
    }
#endif

    /* Check for the Purchase problem */
    GetVGProblemMsgNumber(f_current_videguard_ca_data.context_ca_data[context_index].cadrm_viewing_status.viewing_problem_ca,
             CADRM_ENCRYPTION_TYPE_CA, &over_air_msg, PT_PURCHASE_PROBLEM);

    if(over_air_msg != APP_CA_MSG_CLEAR)
    {
        msg_priority = GetAppCAMsgPriority(over_air_msg);
        EPGE_DBG(("GetAppCAMsg: CA Problem Msg Priority = %d, Old Priority = %d",
                    msg_priority, old_msg_priority));
        if(msg_priority > old_msg_priority)
        {
            old_msg_priority = msg_priority;
            *msg_number      = over_air_msg;
        }
    }

    /* Check for the CA OSD message display related problem */
    GetCADisplayCAMsgNumber(&over_air_msg);
    if(over_air_msg != APP_CA_MSG_CLEAR)
    {
        msg_priority = GetAppCAMsgPriority(over_air_msg);
        EPGE_DBG(("GetAppCAMsg: CA Display Msg Priority = %d, Old Priority = %d",
                    msg_priority, old_msg_priority));
        if(msg_priority > old_msg_priority)
        {
            old_msg_priority = msg_priority;
            *msg_number      = over_air_msg;
        }
    }

    /* Check for the PPV CA messages related problem */
    GetPpvCAMsgNumber(context_index, &ppv_msg);
    if (ppv_msg != APP_CA_MSG_CLEAR)
    {
        msg_priority = GetAppCAMsgPriority(ppv_msg);
        EPGE_DBG(("GetAppCAMsg: PPV Msg Priority = %d, Old Priority = %d",
                    msg_priority, old_msg_priority));
        if(msg_priority > old_msg_priority)
        {
            old_msg_priority = msg_priority;
            *msg_number      = ppv_msg;
        }
    }
#ifdef FEATURE_TIME_BASED_BLOCK
    /*check for time base block message problem */
    time_based_blocked_msg = GET_TIMEBASEDBLOCK_MSG(ENGAPITimeBasedBlockGetCurrentState());

    if (time_based_blocked_msg != APP_CA_MSG_CLEAR)
    {
        msg_priority = GetAppCAMsgPriority(time_based_blocked_msg);
        EPGE_DBG(("GetAppCAMsgPriority: time based Blocked Msg Priority = %d,"
            " Old Priority = %d", msg_priority, old_msg_priority));
        if(msg_priority > old_msg_priority)
        {
            old_msg_priority = msg_priority;
            *msg_number      = time_based_blocked_msg;
        }
    }
#endif
    /* Check for the Blocked messages problem */
    GetBlockedChannelMsgNumber(context_index, &blocked_msg);
    if (blocked_msg != APP_CA_MSG_CLEAR)
    {
        msg_priority = GetAppCAMsgPriority(blocked_msg);
        EPGE_DBG(("GetAppCAMsg: Blocked Msg Priority = %d, Old Priority = %d",
                    msg_priority, old_msg_priority));
        if(msg_priority > old_msg_priority)
        {
            old_msg_priority = msg_priority;
            *msg_number      = blocked_msg;
        }
    }

    /* Check for the Unknown CA system ID message problem */
    GetUnknownCASystemIDCAMsgNumber(context_index, &unknown_ca_sys_id_msg);
    if(unknown_ca_sys_id_msg != APP_CA_MSG_CLEAR)
    {
        msg_priority = GetAppCAMsgPriority(unknown_ca_sys_id_msg);

        EPGE_DBG(("GetAppCAMsg: Unknown CA System ID Msg Priority = %d, Old Priority = %d",
                    msg_priority, old_msg_priority));

        if(msg_priority > old_msg_priority)
        {
            old_msg_priority = msg_priority;
            *msg_number      = unknown_ca_sys_id_msg;
        }
    }
#ifdef ALIGN_WITH_OVP
	/* APP_CA_MSG_CLEAR is highest priority,so priority check is not added */
	if(*msg_number == APP_CA_MSG_CLEAR)
	{
        entitlement_status   = f_current_videguard_ca_data.context_ca_data[context_index].cadrm_viewing_status.entitlement_status;
        entitlement_type     = f_current_videguard_ca_data.context_ca_data[context_index].cadrm_viewing_status.entitlement_type;

        /* Check for entitlement type if it is CA_ENTITLEMENT_INDIVIDUAL_FREE_PREVIEW then assign APP_CA_MSG_INDIVIDUAL_FREE_PREVIEW */
        if((entitlement_type == CA_ENTITLEMENT_INDIVIDUAL_FREE_PREVIEW) && (entitlement_status ==  CA_EVENT_STATUS_AUTHORISED_MASK))
        {
            *msg_number      = APP_CA_MSG_INDIVIDUAL_FREE_PREVIEW;
        }
    }
#endif

    EPGE_DBG(("GetAppCAMsg: Return Status = OK. Output Message Number = %d",
                *msg_number));
    return OK;
}


    static STATUS
        GetCurrentLocator(USHORT context_index, LOCATOR* current_locator)
    {
        STATUS  status  = ERROR;
        LOCATOR locator = {0};

        status = ENGAPIStreamStateGetCurrentDecoderLocatorEx(f_current_videguard_ca_data.context_ca_data[context_index].context_id,
                                                                                    &locator);

        if(locator.loc_type == LOCATOR_TYPE_DVB_SERVICE)
        {
            current_locator->loc_type = LOCATOR_TYPE_DVB_EVENT;
            if(f_current_videguard_ca_data.context_ca_data[context_index].is_valid_event_viewing_status == TRUE)
            {
                current_locator->loc.evt_ref = f_current_videguard_ca_data.context_ca_data[context_index].cadrm_viewing_status.generic_event_ref.event_ref.dvb_ref;
                EPGE_DBG(("f_current_videguard_ca_data.cadrm_viewing_status is valid"));
            }
            else
            {
                /*if the current event_ref in f_current_videguard_ca_data.cadrm_viewing_status is invalid,
                we have the valid service locator, we put the event_id as 0 and form the event locator.*/
                EPGE_DBG(("f_current_videguard_ca_data.cadrm_viewing_status is invalid"));
                current_locator->loc.evt_ref.event_id = 0;
                current_locator->loc.evt_ref.service_id = locator.loc.srv_ref.service_id;
                current_locator->loc.evt_ref.original_network_id = locator.loc.srv_ref.original_network_id;
                current_locator->loc.evt_ref.transport_stream_id = locator.loc.srv_ref.transport_stream_id;
            }
            EPGE_DBG(("GetCurrentLocator: Event Ref: Event id = %d, Service id = %d, TS id = %d, NW id = %d", \
                current_locator->loc.evt_ref.event_id, current_locator->loc.evt_ref.service_id, \
                current_locator->loc.evt_ref.transport_stream_id, current_locator->loc.evt_ref.original_network_id));
        }
        else if (locator.loc_type == LOCATOR_TYPE_XTV_EVENT)
        {
            *current_locator = locator;
            EPGE_DBG(("GetCurrentLocator: Type = XTV Event Locator"));
            EPGE_DBG(("GetCurrentLocator: XTV Program Id =%ld", current_locator->loc.xtv_prog_id));
        }
        EPGE_DBG(("GetCurrentLocator: return status = %d", status));
        return status;
    }

static STATUS CheckforBouquetID(void)
{
    STATUS                  status      = OK;
    NVRAM_GENERAL_SETTINGS  nvramData   = {0};

    if (CLIENT_EnableBouquetfromApplication() == TRUE)
    {
        EPGE_DBG(("CheckforBouquetID: CLIENT_EnableBouquetfromApplication() = TRUE"));
        if (ENGAPIStorageIsSetupDone() == TRUE)
        {
            EPGE_DBG(("CheckforBouquetID: ENGAPIStorageIsSetupDone() = TRUE"));

            /* Read NVRAM General settings and get Bouquet ID value */
            status = STORAGE_GetGeneralSettings (&nvramData);
            EPGE_DBG(("STORAGE_GetGeneralSettings returned. Status = %d, Bouquet id = %d",
                status, nvramData.bouquet_id));
            if ((nvramData.bouquet_id != 0) && (CLIENT_IsOpenBATFilteringEnabled() == FALSE))
            {
                status = VIDEOGUARD_EnableBouquet(nvramData.bouquet_id, TRUE);
            }
        }
    }
    else
    {
    /* FEATURE_FIXED_BOUQUETID Allows evolution to pick up the bouquet id from
       client.h in case of stubbed verifier or no verifier */
#if defined (FEATURE_FIXED_BOUQUETID)
        status = ENGAPIVideoguardSetBouquetID( CLIENT_GetDefaultCardBouquetID() );
#endif
    }

    if(CLIENT_IsOpenBATFilteringEnabled() == TRUE)
    {
        status = APIEnableBouquet(RESERVED_BOUQUET_ID);
        if (status == OK)
        {
            VIDEOGUARD_SetBouquetId(RESERVED_BOUQUET_ID);
            status |= STORAGE_GetGeneralSettings(&nvramData);
            if ((nvramData.bouquet_id != RESERVED_BOUQUET_ID)&&(status == OK))
            {
                nvramData.bouquet_id = RESERVED_BOUQUET_ID;
                status |= STORAGE_PutGeneralSettings(&nvramData);
            }
        }
    }
    EPGE_DBG(("CheckforBouquetID: Status = %u", status));
    return status;
}

/* To get the scramble status of current service, for the correponding component*/
STATUS
    ENGAPIVideoguardIsCurrentServiceComponentScrambled( _in_ USHORT componenttype, _out_ BOOLEAN *is_scrambled )
    {
        ULONG scrambledstreams = 0;
        GCA_STATUS status  = ERROR;
        XCONNECTION xconnection;

    EPGE_ENTRY_DBG(("ENGAPIVideoguardIsCurrentServiceComponentScrambled"));
    EPGE_DBG(("ENGAPIVideoguardIsCurrentServiceComponentScrambled. Input Component Type = %d, Out Param is_scrambled \
                Address = 0x%x", componenttype, is_scrambled));

        if(is_scrambled != NULL)
        {
            EPGE_DBG(("Calling APICaIsCurrentServiceScrambled"));

            ENGAPIStreamStateGetCurrentDecoderInfo(&xconnection, NULL);
            status = APICaIsCurrentServiceScrambledEx(&scrambledstreams, (TAG)xconnection);
            EPGE_DBG(("APICaIsCurrentServiceScrambled returned. Status = %d, OUtput: Scrambled Streams = %d", \
                                    status, scrambledstreams));

            if(status == OK)
            {
                switch(componenttype)
                {
                    case APP_CT_VIDEO:
                        /* Get Video scrambling Bit */
                EPGE_DBG(("ENGAPIVideoguardIsCurrentServiceComponentScrambled. Case: APP_CT_VIDEO"));
                        scrambledstreams = (scrambledstreams & CA_STREAM_TYPE_VIDEO_MASK);
                        break;
                    case APP_CT_AUDIO:
                        /* Get Audio scrambling Bit */
                EPGE_DBG(("ENGAPIVideoguardIsCurrentServiceComponentScrambled. Case: APP_CT_AUDIO"));
                        scrambledstreams = (scrambledstreams & CA_STREAM_TYPE_AUDIO_MASK);
                        break;
                    case APP_CT_DATA:
                        /* Get DATA/LOWSPEED scrambling Bit */
                EPGE_DBG(("ENGAPIVideoguardIsCurrentServiceComponentScrambled. Case: APP_CT_DATA"));
                        scrambledstreams = (scrambledstreams & CA_STREAM_TYPE_LOWSPEED_MASK);
                        break;
                    case APP_CT_SUBTITLES:
                        /* Get SUBTITLE scrambling Bit */
                EPGE_DBG(("ENGAPIVideoguardIsCurrentServiceComponentScrambled. Case: APP_CT_SUBTITLES"));
                        scrambledstreams = (scrambledstreams & CA_STREAM_TYPE_SUBTITLES_MASK);
                        break;
                    case APP_CT_TELETEXT:
                        /* Get TELETEXT scrambling Bit */
                EPGE_DBG(("ENGAPIVideoguardIsCurrentServiceComponentScrambled. Case: APP_CT_TELETEXT"));
                        scrambledstreams = (scrambledstreams & CA_STREAM_TYPE_TELETXT_MASK);
                        break;
                    case APP_CT_DSMCC:
                        /* Get DSMCC scrambling Bit */
                EPGE_DBG(("ENGAPIVideoguardIsCurrentServiceComponentScrambled. Case: APP_CT_DSMCC"));
                        scrambledstreams = (scrambledstreams & CA_STREAM_TYPE_DSMCC_MASK);
                        break;

                    default:
                        EPGE_ERROR_DBG((" ENGAPIVideoguardIsCurrentServiceComponentScrambled Invalid Component Type"));
                        break;

                }

            EPGE_DBG(("ENGAPIVideoguardIsCurrentServiceComponentScrambled. Scrambled = %d", scrambledstreams));
                if ( scrambledstreams > 0)
                {
                    *is_scrambled = TRUE;
                }
            }

        }
        EPGE_EXIT_DBG(("ENGAPIVideoguardIsCurrentServiceComponentScrambled"));
        return (status);
    }

/* Callback handler from the CA DATA change for native layer */
void
    ENGAPIVideoguardRegisterCASystemHandler(_in_ CASystemHandler handler)
    {
        EPGE_ENTRY_DBG(("ENGAPIVideoguardRegisterCASystemHandler"));
    EPGE_DBG(("ENGAPIVideoguardRegisterCASystemHandler: Input: Handler Address = 0x%x", handler));
        NotifyCASystemHandler = handler;
    EPGE_EXIT_DBG(("ENGAPIVideoguardRegisterCASystemHandler"));
    }

/* Callback from the proximity enforcement change for native layer*/
void
    ENGAPIVideoguardRegistertProximityEnforcementHandler(_in_ ProximityEnforcementHandler handler)
    {
        EPGE_ENTRY_DBG(("ENGAPIVideoguardRegisterCASystemHandler"));
        EPGE_DBG(("ENGAPIVideoguardRegistertProximityEnforcementHandler:Input: Handler Address = 0x%x", handler));
        NotifyProximityEnforcementHandler = handler;
        EPGE_EXIT_DBG(("ENGAPIVideoguardRegisterCASystemHandler"));
    }

/* Callback to notify VG Status through TMS to Application */
void ENGAPIVideoguardRegisterTMSCAStatusHandler(_in_ TMSCAStatusHandler handler)
{
    EPGE_ENTRY_DBG(("ENGAPIVideoguardRegisterTMSCAStatusHandler"));
    EPGE_DBG(("ENGAPIVideoguardRegisterTMSCAStatusHandler:Input: Handler Address = 0x%x", handler));
    TMSCAhandler = handler;
    EPGE_EXIT_DBG(("ENGAPIVideoguardRegisterCASystemHandler"));
}

/**** Callback to notify VG Status to  Voice controller ****/
void ENGAPIVideoguardRegisterVCCAStatusHandler(_in_ VCCAStatusHandler handler)
{
    EPGE_ENTRY_DBG(("ENGAPIVideoguardRegisterTMSCAStatusHandler"));
    EPGE_DBG(("ENGAPIVideoguardRegisterTMSCAStatusHandler:Input: Handler Address = 0x%x", handler));
    pVCAStatusHandler = handler;
    EPGE_EXIT_DBG(("ENGAPIVideoguardRegisterCASystemHandler"));
}

void ENGAPIVideoguardRegisterTMSCASystemHandler(_in_ TMSCASystemHandler handler)
{
    EPGE_ENTRY_DBG(("ENGAPIVideoguardRegisterTMSCASystemHandler"));
    EPGE_DBG(("ENGAPIVideoguardRegisterTMSCASystemHandler: Input - handler address = 0x%x", handler));
    NotifyTMSCASystemHandler = handler;
    EPGE_EXIT_DBG(("ENGAPIVideoguardRegisterTMSCASystemHandler"));
}

/* Callback to notify CA settings change through TMS to Application */
void ENGAPIVideoguardRegisterTMSSettingsChangeHandler(_in_ CASettingsChangeTMSCallback handler)
{
    EPGE_ENTRY_DBG(("ENGAPIVideoguardRegisterTMSSettingsChangeHandler"));
    EPGE_DBG(("ENGAPIVideoguardRegisterTMSSettingsChangeHandler:Input: Handler Address = 0x%x", handler));
    f_TMSCASettingsChangeHandler = handler;
    EPGE_EXIT_DBG(("ENGAPIVideoguardRegisterTMSSettingsChangeHandler"));
}

STATUS ENGAPIVideoguardGetCASubscriptionStatus(_in_ USHORT ca_service_id,
                                       _out_ SUBSCRIPTION_STATUS *subscription_status)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIVideoguardGetCASubscriptionStatus"));
    EPGE_DBG(("ENGAPIVideoguardGetCASubscriptionStatus: ca_service_id [%d]", ca_service_id));

    if (subscription_status != NULL)
    {
        status = APICaGetCaServiceSubscriptionStatus(ca_service_id, subscription_status);
        EPGE_DBG(("APICaGetCaServiceSubscriptionStatus returned status [%d], "
            "subscription_status [%d]", status, *subscription_status));
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIVideoguardGetCASubscriptionStatus: Invalid input"));
    }

    EPGE_EXIT_DBG(("ENGAPIVideoguardGetCASubscriptionStatus"));
    return status;
}

void ENGAPIVideoguardRegisterWatermarkEvent(_in_ WatermarkHandler handler)
{
    EPGE_ENTRY_DBG(("ENGAPIVideoguardRegisterWatermarkEvent"));
    if(handler != NULL)
    {
        EPGE_DBG(("ENGAPIVideoguardRegisterWatermarkEvent:Input: Handler Address = 0x%x", handler));
        f_NotifyWatermarkHandler = handler;
    }
    EPGE_EXIT_DBG(("ENGAPIVideoguardRegisterWatermarkEvent"));
}

void Videoguard_CA_FECM_QUERY(XPROGRAM_ID prog_id)
{
    STATUS status = ERROR;
    XSTATUS xstatus = XSTATUS_ERROR;
    /* CQ 244346 - made fecm dynamic to avoid big variables on stack */
    UBYTE *fecm = NULL;
    LOCATOR xtv_locator = {0};
    DVB_EVENT_REF ev_ref = {0};
    XPVR_PROGRAM_INFO xpvr_program_info = {0};
    XCONNECTION rec_xcon = XCONNECTION_INVALID;
    USHORT length = CASM_MAX_PURCHASE_BUNDLE_SIZE;

    if (XPROGRAM_ID_ILLEGAL == prog_id)
        goto Exit;

    EPGE_DBG(("Calling APIMalloc with params: Size = %d",
        (sizeof(UBYTE)*length)));
    fecm = (UBYTE*)APIMalloc(sizeof(UBYTE) * length);
    EPGE_DBG(("APIMalloc Returned. Return value = 0x%x", fecm));
    if (fecm == NULL)
        goto Exit;

    xtv_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
    xtv_locator.loc.xtv_prog_id = prog_id;

    xstatus = ENGAPIXtvEimQueryFecm(&xtv_locator, fecm, &length);
    EPGE_DBG(("ENGAPIXtvEimQueryFecm returned. Status = %d", xstatus));
    if (XSTATUS_OK != xstatus)
        goto Exit;

    xstatus = XPVR_GetProgramInfo(prog_id, &xpvr_program_info);
    EPGE_DBG(("XPVR_GetProgramInfo returned. Status = %d. Output: "
        "Num Rec Xconnections = %d", xstatus, xpvr_program_info.num_rec_xcons));
    if (XSTATUS_OK != xstatus)
        goto Exit;

    if (1 == xpvr_program_info.num_rec_xcons)
    {
        /* one recording xconn pertaining to this prog_id found */
        rec_xcon = xpvr_program_info.rec_xcon[0];
        EPGE_DBG(("Videoguard_CA_FECM_QUERY: Rec Xconnection = %ld", rec_xcon));
    }

    /* pass the recording xconn so that the same can be returned in the
     * Purchase status by the CASM
     */
    EPGE_DBG(("Calling APICaContentEnquiry with Rec Xcon, Event Ref, FECM"));
    ev_ref.event_id = prog_id;
    status = APICaContentEnquiry((TAG)rec_xcon, &ev_ref, fecm);
    EPGE_DBG(("APICaContentEnquiry returned. Status = %d", status));

Exit:
    if (fecm)
    {
        EPGE_DBG(("Calling APIFree for Address 0x%x", fecm));
        APIFree(fecm);
    }
    EPGE_DBG(("Videoguard_CA_FECM_QUERY Exit"));
}

#ifdef ENABLED_WATER_MARKING_SUPPORT
void VIDEOGUARD_TriggerLastWatermarkEvent(void)
{
    EPGE_ENTRY_DBG(("VIDEOGUARD_TriggerLastWatermarkEvent"));

    EPGE_DBG(("VIDEOGUARD_TriggerLastWatermarkEvent: WM Api[%d] WM_Error[%d]", f_last_watermark_event.wm_api, f_last_watermark_event.wm_err));

    if(f_NotifyWatermarkHandler != NULL)
    {
        f_NotifyWatermarkHandler(f_last_watermark_event.wm_api, f_last_watermark_event.wm_err);
    }
    else
    {
        EPGE_DBG(("VIDEOGUARD_TriggerLastWatermarkEvent: f_NotifyWatermarkHandler is NULL"));
    }
    EPGE_EXIT_DBG(("VIDEOGUARD_TriggerLastWatermarkEvent"));
}
#endif/* ENABLED_WATER_MARKING_SUPPORT */

static STATUS
    SetClientCurrencyTable(USHORT currency_id)
    {
        UBYTE*          currency_table      = NULL;
        ULONG           currency_table_size = 0;
        STATUS          status              = ERROR;

    EPGE_DBG(("SetClientCurrencyTable: Input: Currency id = %d", currency_id));
        /* Set the currency table with CASM to allow purchase without RF */
        currency_table =  CLIENT_GetClientCurrencyTable(currency_id, &currency_table_size);
        EPGE_DBG(("SetClientCurrencyTable: Got Currency Table from Client Config. Address = 0x%x", currency_table));

        if(currency_table != NULL)
        {
            EPGE_DBG(("Calling APICaSetDefaultCurrencyTable with Currency Table Size = %d", currency_table_size));
            APICaSetDefaultCurrencyTable(currency_table, currency_table_size);
            EPGE_DBG(("APICaSetDefaultCurrencyTable returned"));

            status = OK;
        }
     else
     {
        EPGE_ERROR_DBG(("SetClientCurrencyTable: Got NULL Currency Table!!!"));
     }
    EPGE_DBG(("SetClientCurrencyTable: Return Status = %d", status));
        return status;
}

/*Notify the change in personal bits if callback registered. */
static STATUS
    HandleCASystem_CA_PERSONAL_BIT_MODIFIED(void* payload)
    {
        CONTEXT_ID context_id = 0;
        STATUS status = OK;

#ifdef FEATURE_HDMI_ENABLER
        BOOLEAN             hdmi_service_authorized_bit = FALSE;
        PERSISTENT_HD_PORT  persistent_hd_port          = {{0}};
#endif /* FEATURE_HDMI_ENABLER */
#if (defined FEATURE_METADATA_IMAGE_CACHING || defined FEATURE_CHANNEL_LOGO)
        USHORT bouquet_id = 0;
#endif
#ifdef FEATURE_EPGE_UPNP_DEVICE_SETTINGS
        STORAGE_UPNP_DEVICE_SETTINGS upnp_settings = {0};
        NVRAM_UPNP_DEVICE_SETTINGS nv_upnp_settings = {0};
#endif /* FEATURE_EPGE_UPNP_DEVICE_SETTINGS */

        EPGE_DBG(("HandleCASystem_CA_PERSONAL_BIT_MODIFIED"));

        UpdateCARegionBlockData();
#ifdef FEATURE_EPG_COLOURING
        VIDEOGUARD_GetCaPersonalBits();
        DVBSIM_UpateServiceEnabledData();
#endif
#ifdef FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS
    VIDEOGUARD_UpdateSkipChannelsBySubscriptionStatus();
#endif

#ifdef FEATURE_CHANNEL_SUBSCRIPTION
     if (FALSE ==CLIENT_IsCaSlotStatusChangeAvail())
     {
        status = CASERVICEMAPPING_HandleUpdate();
     }
#endif
#ifdef FEATURE_SKIP_CHANNEL_BY_CARDBIT
      VIDEOGUARD_CheckAndUpdateSkipRegionBlock(TRUE);
#endif
#ifdef FEATURE_HDD_EXTENDER_SUPPORT
    XTVDEVICEVALIDATION_HandlePersonalBitUpdate();
#endif /* FEATURE_HDD_EXTENDER_SUPPORT */
#ifdef FEATURE_HDMI_ENABLER
        hdmi_service_authorized_bit = VIDEOGUARD_ReadHDMIServiceAuthorizedBit();
        if(f_hdmi_service_authorized_data.isHDMIServiceAuthorised != hdmi_service_authorized_bit)
        {
            VIDEOGUARD_UpdateHDMIServiceAuthorizedStatus(hdmi_service_authorized_bit);
            if(TRUE == f_hdmi_service_authorized_data.isHDMIHotPlug)
            {
                if(TRUE == hdmi_service_authorized_bit)
                {
                    persistent_hd_port.port_type = HDMI_AV_PORT;
                    status = ENGAPIStorageGetHDPort(&persistent_hd_port);
                    if(OK == status)
                    {
                        persistent_hd_port.port_type = HDMI_AV_PORT;
                        status = HIDEF_SetHDPortPropertiesWithCore(&persistent_hd_port);
                        status = ENGAPIHIDEFSetEnable(HDMI_AV_PORT,TRUE);
                    }
                }
                else
                {
                    status = ENGAPIHIDEFSetEnable(HDMI_AV_PORT,FALSE);
                }
            }
        }
        /* Fix this!!! Set to OK to keep this function to return OK */
        status = OK;
#endif /* FEATURE_HDMI_ENABLER */


#ifdef FEATURE_EPGE_UPNP_DEVICE_SETTINGS
        /* If default friendly name contains STB ID then engine need to wait for
        personal bit notifiation. Because only after this notification engine can
        read the STB ID value. But if friendly name is changed by the user, then
        it is stored in NVRAM, so need to set with UPNP again as it will be done
        on bootup in the call STORAGE_InitUpnpDeviceSettings */
        status = STORAGE_API_GetUpnpDeviceSetings(&nv_upnp_settings);
        if ( (status == OK) && (nv_upnp_settings.friendly_name[0] == '\0') &&
            (f_is_friendly_name_set == FALSE) )
        {
            if (ENGAPIStorageGetUpnpDeviceSettings(&upnp_settings) == OK)
            {
                UPNPCLIENT_SetDeviceProperty(upnp_settings.friendly_name,
                    UPNP_DEVICE_PROPERTY_FRIENDLY_NAME);
                UPNPCLIENT_RestartServices();
                f_is_friendly_name_set = TRUE;
            }
        }
        else
        {
            UPNPCLIENT_ControlServices();
        }

        /* Fix this!!! Set to OK to keep this function to return OK */
        status = OK;

#endif /* FEATURE_EPGE_UPNP_DEVICE_SETTINGS */

#ifdef ENABLE_BG_DEVICE_DISCOVERY
        UPNPCLIENT_ControlCPOperations();
#endif /* ENABLE_BG_DEVICE_DISCOVERY */

#ifdef FEATURE_CONTENT_STREAMING
        SYSTEM_HandleTranscoding(FEATURE_ID_CONTENT_STREAMING);
#endif /* FEATURE_CONTENT_STREAMING */

#ifdef FEATURE_SYNC_AND_GO
        SYSTEM_HandleTranscoding(FEATURE_ID_SYNC_AND_GO);
#endif /* FEATURE_SYNC_AND_GO */

#if ((defined FEATURE_DRM_SUPPORT) && !(defined FEATURE_PROXIMITY_SUPPORT))
        /* For proximity control, event will be sent from CASM and no personal
           bit update need to be handled at present. If needed will be taken when
           requirement comes. */
        /* Activate DRMA based on the feature configurations. */
        ControlDRMAOperation();
#endif
#ifdef FEATURE_PANORAMA_ENABLE_SOFT_LAUNCH
        REMOTEDIAG_HandlePanoramaSoftLaunch(FEATURE_ID_PANORAMA);
#endif /* FEATURE_PANORAMA_ENABLE_SOFT_LAUNCH */

        if(NotifyCASystemHandler != NULL)
        {
            NotifyCASystemHandler(CA_SYSTEM_NOTIFICATION_PERSONAL_BIT_MODIFIED);
        }
        if(NotifyTMSCASystemHandler != NULL)
        {
            NotifyTMSCASystemHandler(VG_EVENT_TYPE_CA_SYSTEM_STATUS, CA_SYSTEM_NOTIFICATION_PERSONAL_BIT_MODIFIED, (const void *)payload);
        }

        /*VideoGuard listener */
        if(OK == ENGAPIContextGetPrimaryContextID(&context_id))
        {
            NotifyVGStatusChange( EV_CA_PERSONAL_BIT_MODIFIED, context_id );
        }

        if (TRUE == CLIENT_IsDVBTableSigningEnabled())
        {
            TRANSPORTSTREAM_ProcessDynamicPassphrase();
        }
#if (defined FEATURE_METADATA_IMAGE_CACHING || defined FEATURE_CHANNEL_LOGO)
        if(VIDEOGUARD_GetBouquetID(&bouquet_id) == OK)
        {
            IMAGECACHING_SetImageContentConfigurationSettings();
        }
#endif /* FEATURE_METADATA_IMAGE_CACHING */

#ifdef FEATURE_EPG_ADS
    DLAPICardDataChanged();
#endif
#ifdef FEATURE_MEDIA_GATEWAY
        UpdateHorizontalStreamingSessionVal();
        EPGE_DBG(("UpdateHorizontalStreamingSessionVal Called"));
#endif

        /* Handle HDCP copy protection */
        status = VIDEOGUARD_HandleHDCPCopyProtection(f_prev_hdcp_val);

#ifdef FEATURE_CHANNEL_SEGMENTATION
        CSPROFILE_HandleStbAttributeUpdate(CS_PROFILE_ATTRIBUTE_BITNUMBEROR);
#endif /* FEATURE_CHANNEL_SEGMENTATION */

        EPGE_DBG(("HandleCASystem_CA_PERSONAL_BIT_MODIFIED: retrieve commercial icon info"));
        COMMERCIAL_ICON_HandleCAEvents();

#ifdef FEATURE_AUTO_STANDBY_REBOOT
        /* Handle CE bit change for AutoStandby */
        AUTOSTANDBY_HandleCAEvents();
#endif /* FEATURE_AUTO_STANDBY_REBOOT */

        EPGE_DBG(("HandleCASystem_CA_PERSONAL_BIT_MODIFIED: return status = OK"));
        return status;
    }

/* To get the corresponding component index from stream type */
static STATUS getComponentTypeFromCAStreamType(_in_ ULONG stream_types,_out_ APP_COMPONENT_TYPE *comp_type)
{
    STATUS status =OK;

    if(stream_types & CA_STREAM_TYPE_VIDEO_MASK)
    {
        *comp_type = APP_CT_VIDEO;
    }
    else if(stream_types & CA_STREAM_TYPE_AUDIO_MASK)
    {
        *comp_type = APP_CT_AUDIO;
    }
    else if (stream_types & CA_STREAM_TYPE_LOWSPEED_MASK)
    {
        *comp_type = APP_CT_DATA;
    }
    else if (stream_types & CA_STREAM_TYPE_SUBTITLES_MASK)
    {
        *comp_type = APP_CT_SUBTITLES;
    }
    else if (stream_types & CA_STREAM_TYPE_TELETXT_MASK)
    {
        *comp_type = APP_CT_TELETEXT;
    }
    else if (stream_types & CA_STREAM_TYPE_DSMCC_MASK)
    {
        *comp_type = APP_CT_DSMCC;
    }
    else if (stream_types & CA_STREAM_TYPE_TRIGGER_MASK)
    {
        *comp_type = APP_CT_PRIVATE_TRIGGER;
    }
    else
    {
        *comp_type = APP_CT_ALL;
        status = ERROR;
    }
    EPGE_DBG(("getComponentTypeFromCAStreamType:stream_types[0x%x]*comp_type[%d]",stream_types,*comp_type));
    return status;
}

/* To get the corresponding CA Stream Type Mask from component type */
static STATUS getStreamTypeMaskFromComponentType(_in_ APP_COMPONENT_TYPE comp_type,_out_ ULONG *stream_type)
{
    STATUS status = OK;

    switch (comp_type)
    {
        case APP_CT_VIDEO:
                *stream_type = CA_STREAM_TYPE_VIDEO_MASK;
                break;
        case APP_CT_AUDIO:
                *stream_type = CA_STREAM_TYPE_AUDIO_MASK;
                break;
        case APP_CT_DATA:
                *stream_type = CA_STREAM_TYPE_LOWSPEED_MASK;
                break;
        case APP_CT_SUBTITLES:
                *stream_type = CA_STREAM_TYPE_SUBTITLES_MASK;
                break;
        case APP_CT_TELETEXT:
                *stream_type = CA_STREAM_TYPE_TELETXT_MASK;
                break;
        case APP_CT_DSMCC:
                *stream_type = CA_STREAM_TYPE_DSMCC_MASK;
                break;
        case APP_CT_PRIVATE_TRIGGER:
                *stream_type = CA_STREAM_TYPE_TRIGGER_MASK;
                break;
        default:
                *stream_type = CA_STREAM_TYPE_UNKNOWN_MASK;
                status = ERROR;
    }

    EPGE_DBG(("getStreamTypeMaskFromComponentType: with comp_type[%d] returns stream_types[0x%x]", comp_type, *stream_type));
    return status;
}
static STATUS HandleCAStatus_AP_EV_EPG_RESTRICTION_PARENTAL_RATING(_in_ PL_CADRM_VIEWING_STATUS *payload, _in_ BOOLEAN notify)
    {
        APP_COMPONENT_TYPE  comp_type = 0;
        ULONG viewing_problem[MAX_CA_VIEWING_STATUS_WORDS] = {0};
        STATUS status = ERROR;
        PL_CADRM_VIEWING_STATUS  pld = {{0}};
        CONTEXT_ID context_id  = CONTEXT_ID_INVALID;
        USHORT context_index= 0;
        CONTEXT_CA_DATA *context_data = NULL;

        EPGE_DBG(("HandleCAStatus_AP_EV_EPG_RESTRICTION_PARENTAL_RATING"));

        status = ENGAPIContextGetPrimaryContextID(&context_id);
        if (OK == status)
        {
            status = GetIndexFromContextID(context_id, &context_index);
        }
        /*sync up with the viewing problem of component for which we posted PR
        otherwise we end up overwriting existing updated problem of that component*/

        if (OK == status)
        {
            /*As of now we are not maintaining viewing status seperately for individual
            components. So just sync up with the current viewing status(which is recently notified)
            */
            VIDEOGUARD_GetCurrentEventViewingStatus((TAG)(ULONG)context_id, &pld);
            context_data = &f_current_videguard_ca_data.context_ca_data[context_index];


            EPGE_DBG(("AP_EV_EPG_RESTRICTION_PARENTAL_RATING entry pld.viewing_problem_drm %d pld.viewing_problem_ca %d",
                pld.viewing_problem_drm, pld.viewing_problem_ca));

            if (payload->encryption_type == CADRM_ENCRYPTION_TYPE_CA)
            {
                getComponentTypeFromCAStreamType(payload->stream_types, &comp_type);
                memcpy(viewing_problem, &(context_data->ca_component_viewing_status.comp_viewing_problem.ca[VIEWING_PROBLEM_WORD_0][comp_type]),
                    (sizeof(ULONG))*MAX_CA_VIEWING_STATUS_WORDS);

                if((payload->viewing_problem_ca[VIEWING_PROBLEM_WORD_0] & CA_PROBLEM_PARENTAL_LIMIT_EXCEED_MASK)!=0)
                {
                    viewing_problem[VIEWING_PROBLEM_WORD_0] |= CA_PROBLEM_PARENTAL_LIMIT_EXCEED_MASK;
                }
                else
                {
                    viewing_problem[VIEWING_PROBLEM_WORD_0] &=  (~CA_PROBLEM_PARENTAL_LIMIT_EXCEED_MASK);
                }
                memcpy(pld.viewing_problem_ca ,viewing_problem,(sizeof(ULONG))*MAX_CA_VIEWING_STATUS_WORDS);
            }
            else
            {
               f_last_notified_PR_problem_comp_type = APP_CT_ALL;
                memcpy(viewing_problem, &(context_data->ca_component_viewing_status.comp_viewing_problem.drm[VIEWING_PROBLEM_WORD_0][f_last_notified_PR_problem_comp_type]),
                    (sizeof(ULONG))*MAX_DRM_VIEWING_STATUS_WORDS);

                if((payload->viewing_problem_drm[VIEWING_PROBLEM_WORD_0] & EPGE_CADRM_MSG_PARENTAL_RATING_EXCEED)!=0)
                {
                    viewing_problem[VIEWING_PROBLEM_WORD_0] |= EPGE_CADRM_MSG_PARENTAL_RATING_EXCEED;
                }
                else
                {
                    viewing_problem[VIEWING_PROBLEM_WORD_0] &=  (~EPGE_CADRM_MSG_PARENTAL_RATING_EXCEED);
                }
                memcpy(pld.viewing_problem_drm ,viewing_problem,(sizeof(ULONG))*MAX_DRM_VIEWING_STATUS_WORDS);
            }

            EPGE_DBG(("AP_EV_EPG_RESTRICTION_PARENTAL_RATING exit pld.viewing_problem_drm %d pld.viewing_problem_ca %d",
                pld.viewing_problem_drm, pld.viewing_problem_ca));

            /* Copy the payload infomration on to the output becuase the function checks for these values and take action */
            pld.xconnection = payload->xconnection;
            pld.encryption_type = payload->encryption_type;
            pld.stream_types = payload->stream_types;
            pld.generic_event_ref.event_ref.dvb_ref = payload->generic_event_ref.event_ref.dvb_ref;
            status = HandleCADRMEventViewingStatus(&pld, notify);
        }

    return status;
    }

static STATUS   HandleCASystem_CA_CARD_PAIRED(_in_ PL_CA_CARD_PAIRED *payload)
{
#ifdef FEATURE_HDMI_ENABLER
    STATUS status = ERROR;
    BOOLEAN             is_enable_hdmi_service      = FALSE;
    BOOLEAN             is_setup_done               = FALSE;
#endif /* FEATURE_HDMI_ENABLER */

    /*Getting this event means the card is paired, for unpaired card this event will not be posted */
    if (((PL_CA_CARD_PAIRED*)payload)->card_type == CA_VIEWING_CARD)
    {
        f_current_videguard_ca_data.card_paired = TRUE;
        SetVideguardDataToLPS();

#ifdef FEATURE_EMS_TEST_FRAME_WORK
          EMS_SRV_SET_CompStatusInBootup(EMS_SRV_BOOTUP_CA_CARD_PAIRED);
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

#ifdef FEATURE_HDMI_ENABLER
        is_enable_hdmi_service = VIDEOGUARD_IsEnableHDMIService();
        is_setup_done = ENGAPIStorageIsSetupDone();
        if(FALSE == is_enable_hdmi_service && TRUE == is_setup_done)
        {
            status = ENGAPIHIDEFSetEnable(HDMI_AV_PORT,FALSE);
        }
#endif /* FEATURE_HDMI_ENABLER */
    }
    else
    {
        EPGE_ERROR_DBG(("HandleCASystem_CA_CARD_PAIRED: No action on this event as card type is not CA_VIEWING_CARD"));
    }
    EPGE_DBG(("HandleCASystem_CA_CARD_PAIRED:card_paired[%d]",f_current_videguard_ca_data.card_paired));
    return OK;
}

static STATUS HandleCAProximityEnforcementDetails(_in_ PL_CA_MASTER_SLAVE_DETAILS *payload)
{
    if (payload != NULL)
    {
        f_master_card_detail.card_id = payload->master_card_id;
        f_master_card_detail.check_digit =payload->mater_card_id_check_digit;
    }

     return OK;
}

#ifdef FEATURE_PROXIMITY_SUPPORT
static STATUS HandleProximityOSD(_in_ PL_CA_OSD_MSG *payload)
{
    USHORT  event_id = CARD_PROXIMITY_ENFORCEMENT_EVENT_CLEAR;

    if (payload->msg_number == STANDARD_OSD_MSG_PROXIMITY_WARNING)
    {
        event_id = CARD_PROXIMITY_ENFORCEMENT_EVENT_WARNING;
    }
    else if (payload->msg_number == STANDARD_OSD_MSG_PROXIMITY_ERROR)
    {
        event_id = CARD_PROXIMITY_ENFORCEMENT_EVENT_ERROR;
    }

    if (NotifyProximityEnforcementHandler != NULL)
    {
        EPGE_DBG(("HandleProximityOSD [Notifying Event ID = %d]", event_id));
        NotifyProximityEnforcementHandler(event_id);
    }

    return OK;
}
#endif

static STATUS HandleCAProximityEnforcementOSDMsg(_in_ PL_CADRM_VIEWING_STATUS *payload)
{
    ULONG   master_slave_status = 0;
    UBYTE   entitlement_status = 0;
    USHORT  event_id = CARD_PROXIMITY_ENFORCEMENT_EVENT_CLEAR;

    if (payload == NULL || NotifyProximityEnforcementHandler == NULL)
    {
        EPGE_ERROR_DBG(("HandleCAProximityEnforcementOSDMsg [ERROR NULL Payload Or NULL handler ]"));
        /*The event should be consume in error case also */
        return OK;
    }

    master_slave_status = payload->master_slave_status;
    entitlement_status  = payload->entitlement_status;

    if ((master_slave_status & 0x01))
    {
        /*if BIT 0 is set but the event is authorized then slave warning OSD should be displayed*/
        if(entitlement_status & CA_EVENT_STATUS_AUTHORISED_MASK)
        {
            event_id = CARD_PROXIMITY_ENFORCEMENT_EVENT_SLAVE_EXPIRATION_GRACE_PERIOD;
        }
        /*if BIT 0 is set and the event is not authorized then slave blocked OSD should be displayed*/
        else
        {
            event_id = CARD_PROXIMITY_ENFORCEMENT_EVENT_SLAVE_EXPIRED;
        }
    }
    /*if BIT 1 is set then master card mismatch OSD should be displayed*/
    else if(master_slave_status & 0x02)
    {
        event_id = CARD_PROXIMITY_ENFORCEMENT_EVENT_MASTER_CARD_MISMATCH;
    }
    /* if BIT 0 AND BIT 1 is not set then clear OSD should be send , which
       is the default intialized value*/

    /* Notify the Event for Master slave Configuration */
    EPGE_DBG(("HandleCAProximityEnforcementOSDMsg[Notifying Event ID = %d]", event_id));
    NotifyProximityEnforcementHandler(event_id);
    return OK;
}

static STATUS getDefaultEnginePreferredComponents(_in_ SERVICE_TYPE svc_type, _out_ APP_CA_SERVICE_PREFERRED_COMPONENTS *svc_preferred_comp)
{
    STATUS status = ERROR;
    USHORT svc_type_count = 0;
    USHORT comp_count = 0;
    USHORT max_service_types = 0;

    max_service_types = sizeof(f_def_eng_preferred_components) / sizeof(APP_CA_SERVICE_PREFERRED_COMPONENTS);

    for (svc_type_count = 0; svc_type_count < max_service_types; svc_type_count++)
    {
        if (f_def_eng_preferred_components[svc_type_count].service_type == svc_type)
        {
            svc_preferred_comp->service_type = f_def_eng_preferred_components[svc_type_count].service_type;
            svc_preferred_comp->num_components = f_def_eng_preferred_components[svc_type_count].num_components;

            for (comp_count = 0; comp_count < svc_preferred_comp->num_components; comp_count++)
            {
                svc_preferred_comp->ca_component[comp_count] = f_def_eng_preferred_components[svc_type_count].ca_component[comp_count];
            }
            status = OK;
            break;
        }
    }

    if (status != OK)
    {
        /* Give default values, if the required service type is not found in desfult list. */
        EPGE_DBG(("getDefaultEnginePreferredComponents: Couldn't find the given service type in Engine defaults."
                  "APP_CT_VIDEO is returned as preferred component."));
        svc_preferred_comp->service_type = svc_type;
        svc_preferred_comp->num_components = 1;
        svc_preferred_comp->ca_component[0] = APP_CT_VIDEO;
        status = OK;
    }

    return status;
}

static STATUS getServicePreferredCAComponents(_in_ LOCATOR *loc, _out_ APP_CA_SERVICE_PREFERRED_COMPONENTS *svc_preferred_components)
{
    STATUS status = ERROR;
    LOCATOR svc_loc = {0};
    SERVICE_TYPE service_type = SERV_TYPE_MASK_UNKNOWN;
    XUSHORT xservice_type = SERV_TYPE_MASK_UNKNOWN;

    if (loc != NULL)
    {
        if (LOCATOR_TYPE_XTV_EVENT == loc->loc_type)
        {
            status = ENGAPIXTVGetEventServiceType(loc, &xservice_type);
            service_type = (SERVICE_TYPE)xservice_type;
        }
        else
        {
            svc_loc.loc_type = LOCATOR_TYPE_DVB_SERVICE;
            ((svc_loc.loc).srv_ref).original_network_id = ((loc->loc).evt_ref).original_network_id  ;
            ((svc_loc.loc).srv_ref).service_id          = ((loc->loc).evt_ref).service_id           ;
            ((svc_loc.loc).srv_ref).transport_stream_id = ((loc->loc).evt_ref).transport_stream_id  ;

            status = ENGAPIDvbSimGetServiceType(&svc_loc, &service_type);
            EPGE_DBG(("getServicePreferredCAComponents: ENGAPIDvbSimGetServiceType() returned status [%d] and service_type [0x%x]",
                    status, service_type));
        }

        if (status == OK)
        {
            status = CLIENT_GetServicePreferredComponents(service_type, svc_preferred_components);
            EPGE_DBG(("getServicePreferredCAComponents: CLIENT_GetServicePreferredComponents() returned status [%d], No. of components [%d]",
                      status, svc_preferred_components->num_components));
        }
        else
        {
            /* Incase service type could not be found, get Engine default primary components for SRVC_TYPE_DIGITAL_TV. */
            service_type = SRVC_TYPE_DIGITAL_TV;
        }

        if (status != OK)
        {
            /* Client hasn't defined primary component for this service type.
               Check with default definition in Engine.*/
            status = getDefaultEnginePreferredComponents(service_type, svc_preferred_components);
            EPGE_DBG(("getServicePreferredCAComponents: getDefaultEnginePreferredComponents() returned status [%d], No. of components [%d]",
                    status, svc_preferred_components->num_components));
        }
    }

    return status;
}

static void
    UpdateLastCAEvent(_in_ ULONG event, _in_ USHORT notification_type, _in_ LOCATOR event_locator,
                            _in_ USHORT purchase_status)
    {
        memset(&f_last_ca_status, 0, sizeof(LAST_CA_STATUS));

        f_last_ca_status.event = event;
        f_last_ca_status.event_locator= event_locator;
        f_last_ca_status.notification_type= notification_type;
        f_last_ca_status.purchase_status= purchase_status;
    }

BOOLEAN VIDEOGUARD_IsDRMAStatusActive(void)
{
    VGDRM_DRMA_STATUS drma_status = VGDRM_DRMA_STATUS_ERROR;
    BOOLEAN is_active = FALSE;

    if (OK == ENGAPIVideoguardGetDRMAStatus(&drma_status))
    {
        EPGE_DBG(("VIDEOGUARD_IsDRMAStatusActive: drma_status: 0x%X", drma_status));

        if (VGDRM_DRMA_STATUS_ACTIVATED & drma_status)
        {
            is_active = TRUE;
        }
    }
    else
    {
        EPGE_ERROR_DBG(("VIDEOGUARD_IsDRMAStatusActive: calling ENGAPIVideoguardGetDRMAStatus() failed"));
    }

    return is_active;
}

BOOLEAN VIDEOGUARD_IsDomainIdAvailable(void)
{
    STATUS status = ERROR;
    BOOLEAN is_available = FALSE;
    STORAGE_HOUSEHOLD_INFO hh_info = {0};

    if (TRUE == VIDEOGUARD_IsDRMAStatusActive())
    {
        EPGE_DBG(("VIDEOGUARD_IsDomainIdAvailable: DRM active"));
        is_available = TRUE;
    }
    else
    {
        status = STORAGE_API_GetHouseholdInfo(&hh_info);
        EPGE_DBG(("VIDEOGUARD_IsDomainIdAvailable domain_id[%.*s], domain_id_len[%d]",
                    hh_info.domain_id_len, hh_info.domain_id, hh_info.domain_id_len));

        if ((status == OK) && (hh_info.domain_id_len != 0))
        {
            is_available = TRUE;
        }
    }
    return is_available;
}

STATUS VIDEOGUARD_GetDomainId(_out_ UBYTE *domain_id, _in_out_ USHORT *domain_id_len)
{
    STATUS status = ERROR;
    STORAGE_HOUSEHOLD_INFO hh_info = {0};

    /* If DRMA is activated ,get the DomainId otherwise not*/
    if (TRUE == VIDEOGUARD_IsDRMAStatusActive())
    {
        status = APIDRMGetDomainId(domain_id, domain_id_len);
        EPGE_DBG(("VIDEOGUARD_GetDomainId: APIDRMGetDomainId domain_id[%s], domain_id_len[%d]",
                    domain_id, *domain_id_len));
    }
    else
    {
        /* If DRMA is de-activated ,get the DomainId from the nvram */
        status = STORAGE_API_GetHouseholdInfo(&hh_info);
        /* Domain id length will be 0 if no domain id is present in NVRAM */
        if ((status == OK) && (hh_info.domain_id_len != 0))
        {
            if (*domain_id_len < hh_info.domain_id_len)
            {
                hh_info.domain_id_len = *domain_id_len;
            }
            memcpy((void *)domain_id, (const void *)hh_info.domain_id, hh_info.domain_id_len);
            *domain_id_len = hh_info.domain_id_len;
            EPGE_DBG(("VIDEOGUARD_GetDomainId : STORAGE_API_GetHouseholdInfo domain_id[%.*s], domain_id_len[%d]",
                    hh_info.domain_id_len, hh_info.domain_id, hh_info.domain_id_len));
        }
        else
        {
            status = ERROR;
            EPGE_DBG(("VIDEOGUARD_GetDomainId: No DRM domain ID avialable in NVRAM!!"));
        }
    }
    EPGE_DBG(("VIDEOGUARD_GetDomainId status[%d]", status));
    return status;
}

#ifdef FEATURE_DRM_SUPPORT
static STATUS HandleCADRMSACStatus( _in_ PL_VGDRM_SAC_STATUS *payload )
{
    CONTEXT_ID context_id = 0;
#ifdef FEATURE_AUTO_STANDBY
    STATUS status = ERROR;
    ULONG front_end_types[MAX_SUPPORTED_FRONT_ENDS] = {0};
    LONG current_offset_seconds = 0;
    USHORT  num_of_front_end = 0;
    USHORT  front_end_indx = 0;
    uint32_t  offset_minutes  = 0;
#endif/*FEATURE_AUTO_STANDBY*/

    EPGE_DBG(("HandleCADRMSACStatus"));

    if( NULL != payload )
    {
        EPGE_DBG(("HandleCADRMSACStatus: sac_error_type = %u", payload->sac_status.sac_error_type));
        EPGE_IPC_MILESTONE_DBG(("IPCMSB3 SAC2 DONE  sac status= %d" ,payload->sac_status.sac_error_type));
        EPGE_MGW_MILESTONE_DBG(("MGWMSB SAC2 DONE sac status= %d", payload->sac_status.sac_error_type));

/* if Frontend type is  UNICAST and SAC  authentication IS success trigger AutoStandbyInitilization  */
#ifdef FEATURE_AUTO_STANDBY
       if (VGDRM_SAC_STATUS_OK == payload->sac_status.sac_error_type)
       {
          status = ENGAPIStorageGetFrontEndTypes(front_end_types, &num_of_front_end);
          if(status == OK)
          {
              if(num_of_front_end > MAX_SUPPORTED_FRONT_ENDS)
              {
                  EPGE_ERROR_DBG((" FAILED IN ENGAPIStorageGetFrontEndTypes; num_of_front_end > MAX_SUPPORTED_FRONT_ENDS"));
              }
              else
              {
                  if(front_end_types[front_end_indx] == OTT_FRONTEND)
                  {
                      /* In case of IP operating mode, TOT table is not acquired.
                      So, Read client cfg and set the time offset before initializing
                      AutoStandby in case of Unicast mode (OTT_FRONTEND) */
                      EPGE_DBG(("Set Timeoffset and Initialize AutoStandby for Unicast mode"));

                      if (OK != APIGetLocalTimeOffsetSeconds(&current_offset_seconds))
                      {
                          EPGE_DBG(("APIGetLocalTimeOffsetSeconds failed"));
                      }
                      else if (current_offset_seconds == 0)
                      {
                          EPGE_DBG(("current_offset_seconds = %ld\n", current_offset_seconds));

                          offset_minutes = Client_GetTimeOffsetForIpOperatingMode();
                          EPGE_DBG(("Time Offset = %u value from Client.cfg", offset_minutes));

                          if (offset_minutes != 0)
                          {
                              EPGE_DBG(("Set Time Offset before initializing Auto Standby"));
                              APISetLocalTimeOffsetSeconds(((LONG)offset_minutes*SECONDS_PER_MINUTE));
                          }
                      }

                      status = ENGAPIAutoStandbyInit();
                      if(OK != status )
                      {
                          EPGE_ERROR_DBG((" ENGAPIAutoStandbyInit FAILED "));
                      }
                  }
              }
            }
        }
#endif/*FEATURE_AUTO_STANDBY*/

        memcpy( (void *) &( f_current_videguard_ca_data.drm_sac_status ), (const void *)payload, sizeof( PL_VGDRM_SAC_STATUS ) );

        /*VideoGuard listener */
        if(OK == ENGAPIContextGetPrimaryContextID(&context_id))
        {
            NotifyVGStatusChange( EV_CA_CADRM_SAC_STATUS, context_id );
        }
    }
    return STATUS_CONTINUE ;
}

static STATUS HandleCAStatus_CADRM_DSAM_INIT_STATUS( _in_ PL_VGDRM_DSAM_INIT_STATUS *payload )
{
#if ((defined FEATURE_DRM_ABR_LINEARTV) || (defined FEATURE_DRM_ABR_VOD) || (defined FEATURE_MEDIA_GATEWAY_CLIENT) || (defined FEATURE_DSAM_SUPPORT))

    GCA_STATUS gca_status = GCA_ACTION_FAILED;

    EPGE_DBG(("HandleCAStatus_CADRM_DSAM_INIT_STATUS"));

/* Once DRMA is initialized activate DRMA for Card less box. For other feature like Sync and Go, Content streaming,
     Household filtering etc.. it will be based on Personal bit
     Gateway client box does not having any card and No FEATURE ID is defined Since It is pure DRM based box */
    if( NULL != payload )
    {
        EPGE_DBG(("HandleCAStatus_CADRM_DSAM_INIT_STATUS: dsam_init_status = 0X%x", payload->dsam_init_status));

        /*VideoGuard listener */
        if(VGDRM_DSAM_INIT_OK == payload->dsam_init_status)
        {
            gca_status = APIDRMPerformOperation(CA_DSAM_OPERATION_TYPE_ACTIVATE);

            EPGE_DBG(("HandleCAStatus_CADRM_DSAM_INIT_STATUS: APIDRMPerformOperation() return status = 0X%x", gca_status));
        }
    }
#endif

    return OK ;
}

static void ControlDRMAOperation(void)
{
#if ((defined FEATURE_SYNC_AND_GO) || (defined FEATURE_CONTENT_STREAMING) || (defined FEATURE_HOUSEHOLD_FILTER_ENABLED) \
        || (defined FEATURE_MEDIA_GATEWAY) || (defined FEATURE_PROXIMITY_SUPPORT) || ((defined FEATURE_ENABLE_HEP_SUPPORT) && (defined FEATURE_DSAM_SUPPORT)) || (defined FEATURE_PVR_WITH_DRM))
    CA_DSAM_OPERATION_TYPE operation_type = CA_DSAM_OPERATION_TYPE_FULL_DEACTIVATE_AND_SUSPEND;
    GCA_STATUS gca_status = GCA_ACTION_FAILED;

    do
    {
#ifdef FEATURE_SYNC_AND_GO
        if (TRUE == SYSTEM_IsFeatureAuthorized(FEATURE_ID_SYNC_AND_GO))
        {
            EPGE_DBG(("ControlDRMAOperation: FEATURE_ID_SYNC_AND_GO is authorized. "));
            /* Activate DRMA. */
            operation_type = CA_DSAM_OPERATION_TYPE_ACTIVATE;
            break;
        }
#endif /* FEATURE_SYNC_AND_GO */

#ifdef FEATURE_CONTENT_STREAMING
        if (TRUE == SYSTEM_IsFeatureAuthorized(FEATURE_ID_CONTENT_STREAMING))
        {
            EPGE_DBG(("ControlDRMAOperation: FEATURE_ID_CONTENT_STREAMING is authorized. "));
            /* Activate DRMA. */
            operation_type = CA_DSAM_OPERATION_TYPE_ACTIVATE;
            break;
        }
#endif /* FEATURE_CONTENT_STREAMING */

#ifdef FEATURE_HOUSEHOLD_FILTER_ENABLED
        if (TRUE == SYSTEM_IsFeatureAuthorized(FEATURE_ID_MRDVR))
        {
            EPGE_DBG(("ControlDRMAOperation: FEATURE_ID_MRDVR is authorized. "));
            /* Activate DRMA. */
            operation_type = CA_DSAM_OPERATION_TYPE_ACTIVATE;
            break;
        }
#endif /* FEATURE_HOUSEHOLD_FILTER_ENABLED */

#ifdef FEATURE_PROXIMITY_SUPPORT
        if (PROXIMITY_STATE_ENABLED == ENGAPIVideoguardGetProximityControlState())
        {
            EPGE_DBG(("ControlDRMAOperation: PROXIMITY_STATE_ENABLED. "));
            /* Activate DRMA. */
            operation_type = CA_DSAM_OPERATION_TYPE_ACTIVATE;
            break;
        }
#endif /* FEATURE_PROXIMITY_SUPPORT */

#ifdef FEATURE_MEDIA_GATEWAY
        if (TRUE == SYSTEM_IsFeatureAuthorized(FEATURE_ID_MEDIA_GATEWAY))
        {
            EPGE_DBG(("ControlDRMAOperation: FEATURE_ID_MEDIA_GATEWAY is authorized. "));
            /* Activate DRMA. */
            operation_type = CA_DSAM_OPERATION_TYPE_ACTIVATE;
            break;
        }
#endif /* FEATURE_MEDIA_GATEWAY */

#ifdef FEATURE_PVR_WITH_DRM
        if (TRUE == SYSTEM_IsFeatureAuthorized(FEATURE_ID_DRM2DISK))
        {
            EPGE_DBG(("ControlDRMAOperation: FEATURE_ID_MEDIA_GATEWAY is authorized. "));
            /* Activate DRMA. */
            operation_type = CA_DSAM_OPERATION_TYPE_ACTIVATE;
            break;
        }
#endif

#if ((defined FEATURE_ENABLE_HEP_SUPPORT) && (defined FEATURE_DSAM_SUPPORT))
        if (TRUE == SYSTEM_IsFeatureAuthorized(FEATURE_ID_HE_PURCHASE_SUPPORT))
        {
            EPGE_DBG(("ControlDRMAOperation: FEATURE_ID_HE_PURCHASE_SUPPORT is authorized. "));
            /* Activate DRMA. */
            operation_type = CA_DSAM_OPERATION_TYPE_ACTIVATE;
            break;
        }
#endif

    } while(0);

    EPGE_DBG(("ControlDRMAOperation: operation_type: [%s]",
        ((operation_type == CA_DSAM_OPERATION_TYPE_ACTIVATE)? "CA_DSAM_OPERATION_TYPE_ACTIVATE" :
            "CA_DSAM_OPERATION_TYPE_FULL_DEACTIVATE_AND_SUSPEND")));

    gca_status = APIDRMPerformOperation(operation_type);

    if (GCA_OK != gca_status)
    {
        EPGE_ERROR_DBG(("ControlDRMAOperation: APIDRMPerformOperation() failed with status: [0X%X]",
            gca_status));
    }
#endif /* FEATURE_SYNC_AND_GO || FEATURE_CONTENT_STREAMING || FEATURE_HOUSEHOLD_FILTER_ENABLED || FEATURE_PROXIMITY_SUPPORT */
}
#endif /* FEATURE_DRM_SUPPORT */

#ifdef FEATURE_EPGE_UPNP_DEVICE_SETTINGS
/* Function to restart the UPNP service, if the Device ID is received from CASM and it is successfully set with Core.*/
static void UpdateUpnpDRMDeviceId(void)
{
    UBYTE device_id[VGDRM_DEVICE_ID_LENGTH] = {0};
    USHORT device_id_len = VGDRM_DEVICE_ID_LENGTH;
    STATUS status = ERROR;

    if (GCA_OK == APIDRMGetDRMDeviceId(device_id, &device_id_len))     /* Get the Device Id from CASM */
    {
        /* Compare the cached device id. */
        if (memcmp(device_id, f_cached_drm_device_id, device_id_len))
        {
            status = UPNPCLIENT_SetDeviceProperty(device_id, UPNP_DEVICE_PROPERTY_DRM_IDENTITY);
            if (OK == status)
            {
                memcpy(f_cached_drm_device_id, device_id, device_id_len);      /* Cache the Device id */
                status = UPNPCLIENT_RestartServices();              /* Restart the UPNP service */
                EPGE_DBG(("UpdateUpnpDRMDeviceId: SYSTEM_RestartUpnpServices status = %d", status));
            }
        }
        else
        {
            EPGE_DBG(("UpdateUpnpDRMDeviceId: Device Id matching with the existing."));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("UpdateUpnpDRMDeviceId: APIDRMGetDRMDeviceId Failed"));
    }
}
#endif /* FEATURE_EPGE_UPNP_DEVICE_SETTINGS */

#if ((defined FEATURE_HOUSEHOLD_FILTER_ENABLED) || (defined FEATURE_SECURE_HOME_NETWORK_SUPPORT))
static STATUS HandleDRMAUpdateStatus( _in_ PL_VGDRM_DRMA_STATUS *payload )
{
    EPGE_DBG(("HandleDRMAUpdateStatus"));

    if (NULL != payload )
    {
        EPGE_DBG(("HandleDRMAUpdateStatus: drma_status = 0x%X", payload->drma_status));

        if (payload->drma_status & VGDRM_DRMA_STATUS_ACTIVATED)
        {
            /* When DRMA is activated Engine need to update
               the DRM with new listner properties */
#ifdef FEATURE_SECURE_HOME_NETWORK_SUPPORT
            SYSTEM_SetDrmaListenerProperties();
#endif /*FEATURE_SECURE_HOME_NETWORK_SUPPORT*/

#ifdef FEATURE_HOUSEHOLD_FILTER_ENABLED
            /* Update the DRM domain ID in NVRAM */
            /* Stop BG discovery if domain ID changed */
            if (TRUE == UpdateStorageDomainID())
            {
                UPNPCLIENT_StopCPOperations();
            }
#endif /* FEATURE_HOUSEHOLD_FILTER_ENABLED */

#ifdef FEATURE_EPGE_UPNP_DEVICE_SETTINGS
            UpdateUpnpDrmDomainId();
            UpdateUpnpDRMDeviceId();
#endif /* FEATURE_EPGE_UPNP_DEVICE_SETTINGS */

#ifdef FEATURE_HOUSEHOLD_FILTER_ENABLED
            SYSTEM_DRMAStatusChangeHandler();
#endif /* FEATURE_HOUSEHOLD_FILTER_ENABLED */
        }


/* Depends on DRMA stauts , start(or)stop BG discovery*/
#ifdef ENABLE_BG_DEVICE_DISCOVERY
        UPNPCLIENT_ControlCPOperations();
#endif /* ENABLE_BG_DEVICE_DISCOVERY */

#ifdef FEATURE_HOUSEHOLD_FILTER_ENABLED
/* Depends on DRMA stauts , enable/disable upnp media server*/
#ifdef FEATURE_EPGE_UPNP_DEVICE_SETTINGS
        UPNPCLIENT_ControlServices();
#endif /* FEATURE_EPGE_UPNP_DEVICE_SETTINGS */

#if (defined FEATURE_OPEN_APP_SUPPORT && defined FEATURE_MEDIA_GATEWAY_CLIENT)
      MGWCLIENT_HandleDiscoveryOperation();
#endif

   /* ToDo: Notify to EPG to be done, when proper CASM notification for dynamic
            domain change is in place. This is for handling the domian chnage of the STB dynamically*/

#endif /* FEATURE_HOUSEHOLD_FILTER_ENABLED */

#ifdef ENABLE_IP_CLIENT_ONEWAY
        /*Update DRMA authentication status with mgwclient */
        MGWCLIENT_UpdateDRMAStatus(payload->drma_status);
#endif  /*ENABLE_IP_CLIENT_ONEWAY*/
    }

    return STATUS_CONTINUE ;
}
#endif /* FEATURE_SECURE_HOME_NETWORK_SUPPORT || FEATURE_HOUSEHOLD_FILTER_ENABLED*/

#ifdef FEATURE_EPGE_UPNP_DEVICE_SETTINGS
static STATUS UpdateUpnpDrmDomainId(void)
{
    STATUS status = ERROR;
    UBYTE domain_id_str[VGDRM_DOMAIN_ID_LENGTH + 1] = {0};
    UBYTE domain_id[VGDRM_DOMAIN_ID_LENGTH] = {0};
    USHORT domain_id_len = VGDRM_DOMAIN_ID_LENGTH;

    /* If DRMA is activated ,get the DomainId and set with DeviceProperty,Else not*/
    if (TRUE == VIDEOGUARD_IsDRMAStatusActive())
    {
        status = APIDRMGetDomainId(domain_id, &domain_id_len);
        EPGE_DBG(("APIDRMGetDomainId domain_id[%s], domain_id_len[%d]",
            domain_id, domain_id_len));

        if ((OK == status) && (domain_id_len != 0))
        {
            domain_id_len++; /* To add a null char at the end of the string */
            snprintf((char *)domain_id_str, (size_t )domain_id_len,"%s",domain_id);

            /* Compare the cached domain id if mismatch then set to upnp device. */
            if (UpdateCachedDomainID(domain_id_str, domain_id_len) == OK)
            {
                status = UPNPCLIENT_SetDeviceProperty(domain_id_str, UPNP_DEVICE_PROPERTY_HOUSEHOLD_TOKEN);
                if (OK == status)
                {
                    status = UPNPCLIENT_RestartServices(); /* Restart the UPNP service */
                }
            }
            else
            {
                EPGE_DBG(("UpdateUpnpDrmDomainId Same domain Id "));
            }
        }
    }
    EPGE_DBG(("UpdateUpnpDrmDomainId status[%d]", status));
    return status;
}

static STATUS UpdateCachedDomainID(UBYTE *domain_id, USHORT domain_id_len)
{
    STATUS status = ERROR;

    if (memcmp((const void *)domain_id, (const void *)f_domain_id_str, domain_id_len) != 0)
    {
        memcpy((void *)f_domain_id_str, (const void *)domain_id, domain_id_len);
        status = OK;
    }
    EPGE_DBG(("UpdateCachedDomainID: status[%d] domain_id[%s] domain_id_len[%d] f_domain_id_str[%s]",
                    status, domain_id, domain_id_len, f_domain_id_str));

    return status;
}

void VIDEOGUARD_ResetCachedDomainID(void)
{
    memset(f_domain_id_str, 0, VGDRM_DOMAIN_ID_LENGTH + 1);
    EPGE_DBG(("VIDEOGUARD_ResetCachedDomainID"));
}
#endif /*FEATURE_EPGE_UPNP_DEVICE_SETTINGS*/

#ifdef FEATURE_HOUSEHOLD_FILTER_ENABLED
static BOOLEAN UpdateStorageDomainID(void)
{
    STATUS status = ERROR;
    UBYTE domain_id[VGDRM_DOMAIN_ID_LENGTH] = {0};
    USHORT domain_id_len = VGDRM_DOMAIN_ID_LENGTH;
    BOOLEAN is_changed = FALSE;
    STORAGE_HOUSEHOLD_INFO hh_info = {0};

    if (VIDEOGUARD_GetDomainId(domain_id, &domain_id_len) == OK)
    {
        status = STORAGE_API_GetHouseholdInfo(&hh_info);
        EPGE_DBG(("UpdateStorageDomainID: STORAGE_API_GetHouseholdInfo: status [%x] domain_id[%.*s] domain_id_len[%d]",
                    status, hh_info.domain_id_len, hh_info.domain_id, hh_info.domain_id_len));

        if (status == OK)
        {
            if (memcmp((const void *)domain_id, (const void *)hh_info.domain_id, domain_id_len) != 0)
            {
                if (hh_info.domain_id_len != 0)
                {
                    is_changed = TRUE;
                }
                if (domain_id_len > EPGE_NV_MAX_DRM_DOMAIN_ID_LENGTH)
                {
                    domain_id_len = EPGE_NV_MAX_DRM_DOMAIN_ID_LENGTH;
                }
                memcpy((void *)(hh_info.domain_id), (const void *)domain_id, domain_id_len);
                hh_info.domain_id_len = domain_id_len;
                status = STORAGE_API_PutHouseHoldInfo(&hh_info);
                EPGE_DBG(("UpdateStorageDomainID : STORAGE_API_PutHouseHoldInfo: status [%x] domain_id[%.*s] domain_id_len[%d]",
                    status, hh_info.domain_id_len, hh_info.domain_id, hh_info.domain_id_len));
            }
        }
    }
    return is_changed;
}
#endif /*FEATURE_HOUSEHOLD_FILTER_ENABLED*/

static STATUS Handle_CADRM_EVENT_VIEWING_STATUS( _in_ PL_CADRM_VIEWING_STATUS *payload, _in_ BOOLEAN notify )
{
    EPGE_ENTRY_DBG(("Handle_CADRM_EVENT_VIEWING_STATUS:"));
    if( NULL != payload )
    {
        EPGE_DBG(("Handle_CADRM_EVENT_VIEWING_STATUS: Input Payload - Stream Types = %d, "
        "encryption_type = %u, Entitlement Type = %u, Entitlement Status = %u, "
        "Extra Authorisation = %u", payload->stream_types, payload->encryption_type,
        payload->entitlement_type, payload->entitlement_status, payload->extra_authorisation));

        if ( CADRM_ENCRYPTION_TYPE_CA == payload->encryption_type )
        {
            /* this to be excuted only for CA */
            HandleCAViewingStatusEx( payload );
        }

        HandleCADRMEventViewingStatus( payload, notify );

         /* Handle for prepaid service expiration notification for OPPV services */
        if ( CADRM_ENCRYPTION_TYPE_CA == payload->encryption_type )
        {
            if (CA_ENTITLEMENT_OPPV == payload->entitlement_type)
            {
                /* Cache the current CA service Id */
                f_prepaid_ca_service_id = payload->ca_service_id;
                HandlePrepaidServiceExpiration(EV_CA_EVENT_VIEWING_STATUS_EX);
            }
            else
            {
                /* Reset the prepaid CA service id */
                f_prepaid_ca_service_id = 0;
            }
        }

    }
    EPGE_EXIT_DBG(("Handle_CADRM_EVENT_VIEWING_STATUS:"));

    return STATUS_CONTINUE;
}

static STATUS HandleCADRMEventViewingStatus( _in_ PL_CADRM_VIEWING_STATUS *payload,
                                                            _in_ BOOLEAN notify )
{
    LOCATOR evt_loc = {0};
    CONTEXT_ID context_id = 0;
    STREAM_TYPE stream_type = STREAM_TYPE_NONE ;

    EPGE_DBG(("HandleCADRMEventViewingStatus: encryption_type = %u",
                                                payload->encryption_type));

    if (( OK == APIGetContextIDbyXConnection((XCONNECTION )(payload->xconnection), &context_id))
        && ( OK == getViewingEventInfo(&(payload->generic_event_ref),
                                        context_id, &evt_loc, &stream_type)))
    {
        if( payload->encryption_type == CADRM_ENCRYPTION_TYPE_CA )
        {
            HandleCAViewingStatus( payload, &evt_loc, stream_type,context_id, notify);
        }
        else if( payload->encryption_type == CADRM_ENCRYPTION_TYPE_DRM )
        {
            HandleDRMViewingStatus( payload, &evt_loc, context_id);
        }
    }

#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
    /* CSCvp11699 : On authorising the parentally rated OPPV service after disappering
    CA OSD 04, AV was blank.  As we are not starting AV after over ridding the parental pin
    entry. So here we check for the viewing problems and if thier is nothing then starting the AV.*/

    if(PARENTAL_IsParentalViewingProblem() == FALSE )
    {
        EPGE_DBG(("HandleCADRMEventViewingStatus: viewing_problem_ca== %d"
            "viewing_problem_drm=%d ", payload->viewing_problem_ca[VIEWING_PROBLEM_WORD_0],
            payload->viewing_problem_drm[VIEWING_PROBLEM_WORD_0]));

        if ((payload->viewing_problem_ca[VIEWING_PROBLEM_WORD_0] == 0) &&
            (payload->viewing_problem_drm[VIEWING_PROBLEM_WORD_0] == CADRM_LICENSE_STATUS_FLAGS_READY) )
        {
            /*Incase videoguard module blocked AV, unblock it*/
            EPGE_DBG(("HandleCADRMEventViewingStatus: The component have"
                " authorisation to watch.Videoguard Module will start AV decoding."));
            STREAM_HideAVComponents((TAG)(ULONG)context_id, AV_BLOCK_REQ_MODULE_VIDEOGUARD, FALSE);
        }
    }
#endif /*FEATURE_MEDIA_GATEWAY_CLIENT*/

    EPGE_DBG((" HandleCADRMEventViewingStatus:"));
    return OK;
}

/* get locator of viewing service by considering LIVE, PLAYBACK, RB cases
The first step here should be to check if the event has arrived for currently
viewing service. For PB/RBPB this will always be TRUE.If this fails then we need
not handle anything*/
static STATUS getViewingEventInfo(_in_ CADRM_EVENT_REF *generic_event_ref,
                                  CONTEXT_ID context_id, _out_ LOCATOR* evt_loc,
                                  _out_ STREAM_TYPE *stream_type)
{
    STATUS status = ERROR ;
    LOCATOR service_locator ={ 0 };
    XCONNECTION  xconnection = XCONNECTION_INVALID;
    SERVICE_REF viewing_status_service_ref  = { 0 };

    EPGE_DBG(("getViewingEventLocator: Input Payload - Event Ref: Event id = %d "
    "Service id = %d, TS id = %d, NW id = %d", generic_event_ref->event_ref.dvb_ref.event_id,
    generic_event_ref->event_ref.dvb_ref.service_id, generic_event_ref->event_ref.dvb_ref.transport_stream_id,
    generic_event_ref->event_ref.dvb_ref.original_network_id));

    /* For CQ154350 - 03102007 - Check whether viewing status has come for current service */
    if (OK == ENGAPIStreamStateGetCurrentDecoderInfoEx(context_id, &xconnection, stream_type))
    {
        if( *stream_type == STREAM_TYPE_NONE )
           return ERROR ;

        evt_loc->loc_type = LOCATOR_TYPE_DVB_EVENT;
        evt_loc->loc.evt_ref = generic_event_ref->event_ref.dvb_ref;

        /* Current viewing service*/
        if( *stream_type == STREAM_TYPE_LIVE )
        {
            STREAMSTATE_GetCurrentDecoderServiceLocatorEx(context_id, &service_locator);
            EPGE_DBG(("getViewingEventLocator returned. Output Service Locator: Service id = %d, "
            "TS id = %d, NW id = %d", service_locator.loc.srv_ref.service_id,
            service_locator.loc.srv_ref.transport_stream_id, service_locator.loc.srv_ref.original_network_id));

            viewing_status_service_ref.transport_stream_id  = generic_event_ref->event_ref.dvb_ref.transport_stream_id;
            viewing_status_service_ref.original_network_id  = generic_event_ref->event_ref.dvb_ref.original_network_id;
            viewing_status_service_ref.service_id = generic_event_ref->event_ref.dvb_ref.service_id;
            if(TRUE == APPBASE_CompareDVBServiceRef(&(viewing_status_service_ref),
                                            &(service_locator.loc.srv_ref)))
            {
                status = OK ;
            }
        }
        else
        {
            status = OK ;
            if ((IS_INVALID_EVENT(generic_event_ref->event_ref.dvb_ref)) &&
                (*stream_type == STREAM_TYPE_PLAYBACK))
            {
                status = ENGAPIStreamStateGetCurrentDecoderLocatorEx(context_id, evt_loc);
                EPGE_DBG(("getViewingEventLocator: STREAM_TYPE_PLAYBACK"));
            }
        }
    }
      EPGE_DBG(("getViewingEventLocator returned. status == %d, stream_type = %u", status, *stream_type));
    return status ;
}

static void HandleAccountDeactivationOnLowBalanceOPPVExpiry(_in_ PL_CADRM_VIEWING_STATUS *payload)
{
    STATUS status = ERROR;
    ULONG current_time      = INVALID_TIME; /* in seconds */
    NVRAM_SUBSCRIPTION_EXPIRATION_INFO nv_expiration_info = {0};

    if(f_subscription_end_date)
    {
        if((payload->viewing_problem_ca[VIEWING_PROBLEM_WORD_0] & CA_PROBLEM_SERVICE_NOT_AUTHORISED_MASK) ||
            ((payload->entitlement_type == CA_ENTITLEMENT_FREE_PREVIEW) && (payload->entitlement_status == CA_EVENT_STATUS_AUTHORISED_MASK)))
        {
            status =  ENGAPIAppBaseGetCurrentUTCTimeAsLong(&current_time);
            status |= STORAGE_GetSubscriptionExpirationInfo(&nv_expiration_info);
            if ((status  == OK) && APPBASE_IsSystemTimeAvailable() &&
                (nv_expiration_info.feature_active == FEATURE_DEACTIVE) && (f_subscription_end_date <= current_time))
            {
                payload->viewing_problem_ca[VIEWING_PROBLEM_WORD_0] |= CA_PROBLEM_CARD_NOT_AUTHORISED_MASK;
            }
        }
    }
}

/* function to handle parental problem, AV blocking, RB and process preferred
components based on ca viewing problem*/
static STATUS HandleCAViewingStatus( _in_ PL_CADRM_VIEWING_STATUS *payload,
                        _in_ LOCATOR *evt_loc, _in_ STREAM_TYPE stream_type,
                                    CONTEXT_ID context_id, _in_ BOOLEAN notify)
{
    CA_EVENT_PREFERRED_COMP_INFO pref_data = {{0}};
    USHORT context_index = 0;

    if(CLIENT_HandleAccountDeactivationOnLowBalanceOPPVExpiry())
    {
        HandleAccountDeactivationOnLowBalanceOPPVExpiry(payload);
    }

#ifdef FEATURE_HDMI_ENABLER
    EnableHDMIAVPort( payload );
#endif

    if( OK == GetIndexFromContextID(context_id, &context_index))
    {
        f_current_videguard_ca_data.context_ca_data[context_index].context_id = context_id;
        /* Get the preferred service components and process viewing problems */
        ProcessCAPreferredComponent( payload, context_index, evt_loc,
                                                    stream_type, &pref_data);

        /* Process Parental rating viewing restrictions */
        HandleCAParentalProblem( context_index, &pref_data, evt_loc);

        if( TRUE == pref_data.is_preferred )
        {
            HandleAVBlocking( context_index );
        }

        NotifyVGStatus(context_id, EVENT_CURRENT, evt_loc, PURCHASE_STATUS_NONE,
                                            notify, EV_CA_EVENT_VIEWING_STATUS);
        NotifyCAViewingStatusToAVT(evt_loc, stream_type, context_id, notify);

        if( TRUE == pref_data.is_preferred )
        {
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
             /*Handle RB start & stop on viewing problem */
            HandleReviewBuffer( &pref_data);
#endif
        }
    }

    EPGE_EXIT_DBG(("HandleCAViewingStatus:"));
    return OK ;
}

#ifdef FEATURE_HDMI_ENABLER
static void EnableHDMIAVPort( _in_ PL_CADRM_VIEWING_STATUS *payload )
{
    STATUS status = ERROR;
    BOOLEAN enable = TRUE;
    BOOLEAN is_enable_hdmi_service = FALSE;
    NVRAM_ACTIVE_VIDEO_OUTPUT_PORT video_output_port = {0};

    if ( payload->viewing_problem_ca[VIEWING_PROBLEM_WORD_0]& CA_PROBLEM_CARD_NOT_PAIRED_MASK )
    {
        is_enable_hdmi_service = VIDEOGUARD_IsEnableHDMIService();
        if (FALSE == is_enable_hdmi_service)
        {
            if (EPGE_NV_ENABLE_ACTIVE_AV_OUTPUT_PORT)
            {
                status = STORAGE_GetActiveVideoOutputPorts(&video_output_port);
                enable = (video_output_port.port_mask & HDMI_PORT_BITMASK) ? TRUE : FALSE;
            }
            status = APIEnableAVOutputPort(HDMI_AV_PORT, enable);
        }
    }
}
#endif

static STATUS ProcessCAPreferredComponent( _in_ PL_CADRM_VIEWING_STATUS *payload,
                    _in_ USHORT context_index,_in_out_ LOCATOR *curr_locator,
_in_ STREAM_TYPE stream_type, _out_ CA_EVENT_PREFERRED_COMP_INFO *pref_data)
{
    STATUS status = ERROR ;
    USHORT loop_index = 0;
    USHORT counter = 0;
    USHORT count = 0;
    USHORT comp_idx = 0;
    UBYTE    comp_index    = 0;
    APP_COMPONENT_TYPE comp_type = 0;
    APP_CA_SERVICE_PREFERRED_COMPONENTS svc_preferred_components = {0,0,{0}};
    CONTEXT_CA_DATA *context_data = NULL;

    context_data = &f_current_videguard_ca_data.context_ca_data[context_index];

    pref_data->is_preferred =
        VIDEOGUARD_IsPreferredComponent(curr_locator, payload->stream_types);

    EPGE_DBG(("ProcessCAPreferredComponent: is_preferred = %d,"
        "stream_types = %u", pref_data->is_preferred, payload->stream_types));

    /* Update primary/secondary component viewing status. */
    if ( OK == getComponentTypeFromCAStreamType(payload->stream_types, &comp_type))
    {
        /*
         * ULive01915251-[Dev raised] Parental pop up does not appear when tuned
         * to service that is guarded by the parental rating
         */
        for(counter = 0;counter < MAX_CA_VIEWING_STATUS_WORDS;counter++)
        {
                context_data->ca_component_viewing_status.comp_viewing_problem.ca[counter][comp_type] = \
                                               payload->viewing_problem_ca[counter];
        }
        /* To store the last updated component type. */
        if (pref_data->is_preferred == TRUE)
        {
            context_data->ca_component_viewing_status.ca_current_primary_component = comp_type;
        }
        else
        {
            context_data->ca_component_viewing_status.ca_current_secondary_component = comp_type;
        }
    }

    /* store the previous and current viewing status */
    memcpy(pref_data->prev_viewing_problem, context_data->cadrm_viewing_status.viewing_problem_ca, (sizeof(ULONG))*MAX_CA_VIEWING_STATUS_WORDS);
    SetEventViewingStatus(context_data, payload);
    /*
    CQ ULive01937278 - requirement for AJS ONLY to ignore the viewing problems
    if the verifier can generate valid CW status.We will not update the CA viewing
    problem or the DRM viewing problem if the following Client Macro is enabled
    and the entitlement status is 'CA_EVENT_STATUS_AUTHORISED_MASK'. Here
    we are negating the viewing problem for the above 2 conditions.
    */
    if ((CLIENT_IgnoreViewingProblemOnValidCW() == TRUE) && ((payload->entitlement_status  & CA_EVENT_STATUS_AUTHORISED_MASK) == CA_EVENT_STATUS_AUTHORISED_MASK))
        {
            for (counter = 0 ; counter < MAX_CA_VIEWING_STATUS_WORDS ; counter++)
            {
                context_data->cadrm_viewing_status.viewing_problem_ca[counter] &= ~(payload->viewing_problem_ca[counter]);
                while(comp_index < MAX_NUM_COMPONENTS)
                {
                    context_data->ca_component_viewing_status.comp_viewing_problem.ca[counter][comp_index] = 0;
                    ++comp_index;
                }
            }

        }

    /*ULive00884463: To copy the correct event_reference for XPUSH events */
    if ((IS_INVALID_EVENT(context_data->cadrm_viewing_status.generic_event_ref.event_ref.dvb_ref))
        && (STREAM_TYPE_PLAYBACK == stream_type))
    {
        SetEventXProgId(context_data, curr_locator);
    }

    if (pref_data->is_preferred == TRUE)
    {
        status = getServicePreferredCAComponents(curr_locator, &svc_preferred_components);

        memset(pref_data->cur_viewing_problem, 0, (sizeof(ULONG))*MAX_CA_VIEWING_STATUS_WORDS) ;
        for (count = 0; count < svc_preferred_components.num_components; count++)
        {
            comp_idx = svc_preferred_components.ca_component[count];
            EPGE_DBG(("ProcessCAPreferredComponent: comp_idx = %u",comp_idx));

            while( loop_index < MAX_CA_VIEWING_STATUS_WORDS)
            {
                pref_data->cur_viewing_problem[loop_index] |= context_data->ca_component_viewing_status.comp_viewing_problem.ca[loop_index][comp_idx];
                loop_index++;
            }
            loop_index = 0;
        }
        memcpy( context_data->cadrm_viewing_status.viewing_problem_ca, pref_data->cur_viewing_problem, (sizeof(ULONG))*MAX_CA_VIEWING_STATUS_WORDS);
    }
    else
    {
        memcpy( pref_data->cur_viewing_problem, context_data->cadrm_viewing_status.viewing_problem_ca, (sizeof(ULONG))*MAX_CA_VIEWING_STATUS_WORDS);
        memcpy( context_data->cadrm_viewing_status.viewing_problem_ca, pref_data->prev_viewing_problem, (sizeof(ULONG))*MAX_CA_VIEWING_STATUS_WORDS);
    }

    EPGE_DBG(("ProcessCAPreferredComponent: cadrm_viewing_status.viewing_problem_ca[0] = %lu",context_data->cadrm_viewing_status.viewing_problem_ca[VIEWING_PROBLEM_WORD_0]));

    return OK ;
}

static void SetEventXProgId(_out_ CONTEXT_CA_DATA *context_data,
                                            _in_out_ LOCATOR *curr_locator)
{
    STATUS status = ERROR ;
    LOCATOR evt_loc = {0};

    if (IS_INVALID_EVENT(context_data->cadrm_viewing_status.generic_event_ref.event_ref.dvb_ref))
    {
        status = ENGAPIStreamStateGetCurrentDecoderLocatorEx(context_data->context_id, &evt_loc);
        EPGE_DBG(("SetEventXProgId. ENGAPIStreamStateGetCurrentDecoderLocatorEx, "
                                                        "status [%d]", status));

        if ((status == OK) && ( evt_loc.loc_type == LOCATOR_TYPE_XTV_EVENT ))
        {
           EPGE_DBG(("SetEventXProgId. Updating the event reference"));
           /* Here the intention is to copy only the prog id */
           context_data->cadrm_viewing_status.generic_event_ref.event_ref.dvb_ref = evt_loc.loc.evt_ref;
           *curr_locator = evt_loc;
        }
    }

    EPGE_DBG(("SetEventXProgId. curr_locator.loc_type [%d]", evt_loc.loc_type));
    return;
}

static STATUS HandleCAParentalProblem(_in_ USHORT context_index,
                            _in_ CA_EVENT_PREFERRED_COMP_INFO  *preferrerd_data,
                            _in_ LOCATOR *curr_locator)
{
    USHORT count = 0;
    CONTEXT_ID context_id = 0;
    STATUS status = ERROR;
    UBYTE restriction = CA_USER_RESTRICTIONS_DISABLED ;
    PL_PARENTAL_EVENT parental_payload = {(PARENTAL_EVENT)0,{0}};
    CONTEXT_CA_DATA *context_data = NULL;

    context_data = &f_current_videguard_ca_data.context_ca_data[context_index];
    context_id = f_current_videguard_ca_data.context_ca_data[context_index].context_id ;

    if (( preferrerd_data->is_preferred == TRUE) &&
        (CLIENT_IsParentalRatingNotHandledByCA() == TRUE) &&
        (PARENTAL_IsParentalViewingProblem() == TRUE))
    {
        EPGE_DBG(("HandleCAParentalProblem: Set the component viewing problem again"));
        preferrerd_data->cur_viewing_problem[VIEWING_PROBLEM_WORD_0] |= CA_PROBLEM_PARENTAL_LIMIT_EXCEED_MASK;
        /* Set the component viewing problem again, in case CASM has cleared it.*/
        context_data->ca_component_viewing_status.comp_viewing_problem.ca[VIEWING_PROBLEM_WORD_0][f_last_notified_PR_problem_comp_type] |=
            CA_PROBLEM_PARENTAL_LIMIT_EXCEED_MASK;
    }

    /* checking only the first word of viewing problem as PR is in 1st word */
    if (preferrerd_data->cur_viewing_problem[VIEWING_PROBLEM_WORD_0] & CA_PROBLEM_PARENTAL_LIMIT_EXCEED_MASK)
    {
        parental_payload.private_data = (TAG)(ULONG)context_id;

        parental_payload.event = PARENTAL_EVENT_RATING_PROBLEM;
        parental_payload.evt_ref = *curr_locator;

        VIDEOGUARD_HandleParentalRatingEvent (&parental_payload);
        EPGE_DBG(("HandleCAParentalProblem: VIDEOGUARD_HandleParentalRatingEvent"));
    }

    status = PARENTAL_GetUserRetriction(&restriction);
    EPGE_DBG(("HandleCAParentalProblem: PARENTAL_GetUserRetriction "
                    "Status = %d, Restrictions = %d", status, restriction));

    if ((status == OK) && (restriction==CA_USER_RESTRICTIONS_DISABLED))
    {
        EPGE_DBG(("HandleParentalProblem: GCA_OK : CA_USER_RESTRICTIONS_DISABLED"));
        /* Remove the spending limit/parental rating problem
         * if the restrictions are disabled.
         */
        preferrerd_data->cur_viewing_problem[VIEWING_PROBLEM_WORD_0] &= ~( CA_PROBLEM_PARENTAL_LIMIT_EXCEED_MASK  |
            CA_PROBLEM_CUM_SPEND_LIMIT_EXCEED_MASK |
            CA_PROBLEM_IND_SPEND_LIMIT_EXCEED_MASK );

        EPGE_DBG(("HandleCAParentalProblem: viewing_problem[0] = %lu",preferrerd_data->cur_viewing_problem[VIEWING_PROBLEM_WORD_0]));

        /* Update all the component viewing problems. */
        for(count = 0; count < MAX_NUM_COMPONENTS; count++)
        {
            context_data->ca_component_viewing_status.comp_viewing_problem.ca[VIEWING_PROBLEM_WORD_0][count] &=
                ~( CA_PROBLEM_PARENTAL_LIMIT_EXCEED_MASK  |
                CA_PROBLEM_CUM_SPEND_LIMIT_EXCEED_MASK |
                CA_PROBLEM_IND_SPEND_LIMIT_EXCEED_MASK );
        }
    }
    if( TRUE == preferrerd_data->is_preferred )
    {
        /* update the viewing problem data  for CA */
        memcpy( f_current_videguard_ca_data.context_ca_data[context_index].cadrm_viewing_status.viewing_problem_ca ,
                preferrerd_data->cur_viewing_problem,
                (sizeof(ULONG))*MAX_CA_VIEWING_STATUS_WORDS);
    }
    return OK ;
}

static STATUS HandleAVBlocking( _in_ USHORT context_index )
{
    ULONG av_viewing_problem = 0;
    CONTEXT_CA_DATA *context_data = NULL;

    context_data = &f_current_videguard_ca_data.context_ca_data[context_index];

    /* Note:
    AV Blocking on viewing problem should be enabled only when CORE
    is built with COMP_ENABLE_NEW_HANDLING feature enabled for the project.
    Otherwise, system behavior would be improper on authorisation and de-authorisation
    of components, as ENGAPIStreamStopAVDecoding() leads to stopping the PIDs too.
    */
    if (CLIENT_IsAVBlockedOnViewingProblem() == TRUE)
    {
        /* only 1st subscript(0) of the vieweing problem needs to be checked as
            CA_PROBLEM_SERVICE_NOT_AUTHORISED_MASK is in 1st word */
        av_viewing_problem =
            context_data->ca_component_viewing_status.comp_viewing_problem.ca[VIEWING_PROBLEM_WORD_0][APP_CT_VIDEO] |
            context_data->ca_component_viewing_status.comp_viewing_problem.ca[VIEWING_PROBLEM_WORD_0][APP_CT_AUDIO];

        /* ULive00773762:
                    If either of audio or video component is not authorised, block both
                    audio and video (otherwise the authorised component alone will start play).
                    For other CA problems verifier will take default action.
                */

        if (av_viewing_problem & CA_PROBLEM_SERVICE_NOT_AUTHORISED_MASK)
        {
                /* Block AV if there exists a problem for either Audio/Video component. */
                EPGE_DBG(("HandleAVBlocking: Unauthorisation problem for AV."
                " Videoguard Module stopping AV decoding."));
                STREAM_HideAVComponents((TAG)(ULONG)context_data->context_id,
                    AV_BLOCK_REQ_MODULE_VIDEOGUARD, TRUE);
        }
        else
        {
            /*Incase videoguard module blocked AV, unblock it*/
            EPGE_DBG(("HandleAVBlocking: The component have"
                "authorisation to watch.Videoguard Module allows to start AV decoding."));
            STREAM_HideAVComponents((TAG)(ULONG)context_data->context_id,
                AV_BLOCK_REQ_MODULE_VIDEOGUARD, FALSE);
        }
    }

    return OK;
}

#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
static STATUS HandleReviewBuffer ( _in_ CA_EVENT_PREFERRED_COMP_INFO *preferrerd_data)
{

    USHORT loop_index = 0;
    BOOLEAN is_problem_exists = FALSE;

    /*ULive00982883:
     * If any one of the following viewing problems occur, the reviewbuffer is to be
     * stopped and cleared.
     * ReviewBuffer should be restarted once these viewing problems are no more.
    */
    if ( preferrerd_data->cur_viewing_problem[VIEWING_PROBLEM_WORD_0] & (CA_PROBLEM_SERVICE_NOT_AUTHORISED_MASK |
                           CA_PROBLEM_CARD_NOT_PAIRED_MASK |
                           CA_PROBLEM_CARD_NOT_AUTHORISED_MASK))
        {
            EPGE_DBG(("HandleReviewBuffer: XTVREVIEWBUFFER_ViewingStatusHandler"));
            XTVREVIEWBUFFER_ViewingStatusHandler();
        }
    else if((preferrerd_data->prev_viewing_problem[VIEWING_PROBLEM_WORD_0] &
                          (CA_PROBLEM_SERVICE_NOT_AUTHORISED_MASK |
                           CA_PROBLEM_CARD_NOT_PAIRED_MASK |
                           CA_PROBLEM_CARD_NOT_AUTHORISED_MASK)))

        {
            while( loop_index < MAX_CA_VIEWING_STATUS_WORDS )
            {
                if((preferrerd_data->cur_viewing_problem[loop_index++] != 0x00))
                {
                    is_problem_exists = TRUE ;
                    break;
                }
            }
            if( FALSE == is_problem_exists )
            {
                /* start RB only if there is no viewing problem */
                XTVREVIEWBUFFER_StartReviewBuffer(TRUE);
                EPGE_DBG(("HandleReviewBuffer: XTVREVIEWBUFFER_StartReviewBuffer"));
            }
        }
    return OK ;
}
#endif

static STATUS HandleCAViewingStatusEx( _in_ PL_CADRM_VIEWING_STATUS *payload )
{
    STATUS status = OK ;
    ULONG mask_master_slave = 0;

    EPGE_DBG(("HandleCAViewingStatusEx: entitlement_type[%d]",
                                                   payload->entitlement_type));

    if (CLIENT_EnableProximityEnforcement() == TRUE)
    {
        status = HandleCAProximityEnforcementOSDMsg((PL_CADRM_VIEWING_STATUS*)payload);
        mask_master_slave = CA_PROBLEM_NO_AUTH_FROM_MASTER_STB_MASK;
        /*Removing the master slave problem from the viewing problem . This is send as a part of Master slave notification */
        payload->viewing_problem_ca[VIEWING_PROBLEM_WORD_0] = payload->viewing_problem_ca[VIEWING_PROBLEM_WORD_0] & (mask_master_slave ^ ULONG_MAX_VALUE_MASK);
    }

    return status ;
}

static void HandleDRMViewingStatus( _in_ PL_CADRM_VIEWING_STATUS *payload,_in_ LOCATOR *evt_loc,
                                    _in_ CONTEXT_ID context_id)
{
    USHORT context_index = 0;
    USHORT counter = 0;
    UBYTE    comp_index    = 0;
    CONTEXT_CA_DATA *context_data = NULL;

    EPGE_DBG(("HandleDRMViewingStatus"));

    if( OK == GetIndexFromContextID(context_id, &context_index))
    {
        context_data = &f_current_videguard_ca_data.context_ca_data[context_index];
        /*Update payload info*/
        memcpy((void *)&(context_data->cadrm_viewing_status),
            (const void *)payload, sizeof(PL_CADRM_VIEWING_STATUS));
        context_data->is_valid_event_viewing_status = TRUE;
        /*
        CQ ULive01937278 - requirement for AJS ONLYo ignore the viewing problems
        if the verifier can generate valid CW status.We will not update the CA viewing
        problem or the DRM viewing problem if the following Client Macro is enabled
        and the entitlement status is 'CA_EVENT_STATUS_AUTHORISED_MASK'
        */
        if ((CLIENT_IgnoreViewingProblemOnValidCW() == TRUE) && ((payload->entitlement_status  & CA_EVENT_STATUS_AUTHORISED_MASK) == CA_EVENT_STATUS_AUTHORISED_MASK))
        {
            for (counter = 0 ; counter < MAX_DRM_VIEWING_STATUS_WORDS ; counter++)
            {
                context_data->cadrm_viewing_status.viewing_problem_drm[counter] &= ~(payload->viewing_problem_drm[counter]);
                while(comp_index < MAX_NUM_COMPONENTS)
                {
                    context_data->ca_component_viewing_status.comp_viewing_problem.drm[counter][comp_index] = 0;
                    ++comp_index;
                }
            }
         }
        else
        {
            /*Update component viewing status As only All component type all is uesed for DRM veiwing status */
            context_data->ca_component_viewing_status.comp_viewing_problem.drm[VIEWING_PROBLEM_WORD_0][APP_CT_ALL] =\
            payload->viewing_problem_drm[VIEWING_PROBLEM_WORD_0];
        }
        /*for DRM services  all components will have single problem message and all are preferred components */
        context_data->ca_component_viewing_status.ca_current_primary_component = APP_CT_ALL;
        context_data->ca_component_viewing_status.ca_current_secondary_component = APP_CT_ALL;

#if (defined FEATURE_MEDIA_GATEWAY_CLIENT || defined FEATURE_PVR_WITH_DRM)
        ProcessCAProblemInDRMLicenceStatus(context_data);
#endif
    if (CLIENT_IsParentalRatingHandledbyMW() == TRUE)
       {
            HandleDRMParentalProblem(context_index, evt_loc);
       }
        NotifyContextStatusChange(context_id, EV_CA_EVENT_VIEWING_STATUS );

        if (TMSCAhandler != NULL)
        {
            NotifyCAStatusToTMS(EV_CA_EVENT_VIEWING_STATUS, context_id);
        }

    }

    EPGE_DBG(("HandleDRMViewingStatus: viewing_problem_drm[0] = %d comp status %d",
        context_data->cadrm_viewing_status.viewing_problem_drm[0],
        context_data->ca_component_viewing_status.comp_viewing_problem.drm[VIEWING_PROBLEM_WORD_0][APP_CT_ALL]));
}

#ifdef FEATURE_PROXIMITY_SUPPORT
static STATUS HandleCAStatus_CA_PROXIMITY_STATE(_in_ PL_CA_PROXIMITY_STATE *payload)
{
    EPGE_DBG(("HandleCAStatus_CA_PROXIMITY_STATE:proximity state = %d",payload->pxm_state));

    if (payload != NULL)
    {
        f_current_videguard_ca_data.proximity_state.pxm_state = payload->pxm_state;

        ControlDRMAOperation();

#ifdef ENABLE_BG_DEVICE_DISCOVERY
        UPNPCLIENT_ControlCPOperations();
#endif
    }

    return OK;
}
#endif

static STATUS HandleCAStatusEvents(_in_ ULONG event, _in_ void* payload, BOOLEAN notify)
{
    STATUS status = ERROR ;

    switch(event)
    {
        case EV_CA_EVENT_ACCOUNT_CONFIG:
            EPGE_DBG(("Case: EV_CA_EVENT_ACCOUNT_CONFIG"));
            status = HandleCAStatus_CA_EVENT_ACCOUNT_CONFIG ((PL_CA_EVENT_ACCOUNT_CONFIG *) payload);
        break;

        case EV_CADRM_VIEWING_STATUS:
            EPGE_DBG(("EV_CADRM_VIEWING_STATUS"));
            status = Handle_CADRM_EVENT_VIEWING_STATUS((PL_CADRM_VIEWING_STATUS *)payload, notify);
        break;

#ifdef FEATURE_DRM_SUPPORT
        case EV_CADRM_DSAM_INIT_STATUS:
            EPGE_DBG(("EV_CADRM_DSAM_INIT_STATUS"));
            status = HandleCAStatus_CADRM_DSAM_INIT_STATUS((PL_VGDRM_DSAM_INIT_STATUS *)payload);
            break;

        case EV_CA_CADRM_SAC_STATUS:
            EPGE_DBG(("EV_CA_CADRM_SAC_STATUS"));
            status = HandleCADRMSACStatus((PL_VGDRM_SAC_STATUS *) payload);
        break ;
#endif

#if ((defined FEATURE_HOUSEHOLD_FILTER_ENABLED) || (defined FEATURE_SECURE_HOME_NETWORK_SUPPORT))
        case EV_CA_CADRM_DRMA_STATUS_UPDATED:
            EPGE_DBG(("EV_CA_CADRM_DRMA_STATUS_UPDATED"));
            status = HandleDRMAUpdateStatus(( PL_VGDRM_DRMA_STATUS *) payload);
        break;
#endif

        case AP_EV_EPG_RESTRICTION_PARENTAL_RATING:
            EPGE_DBG(("Case: AP_EV_EPG_RESTRICTION_PARENTAL_RATING"));
            HandleCAStatus_AP_EV_EPG_RESTRICTION_PARENTAL_RATING((PL_CADRM_VIEWING_STATUS *) payload, notify);
            /* Not allowing this event to propagate further down the default handler list by returning STATUS OK */
            status = OK;
        break;

        case  EV_CA_NEW_PMT_UPDATE:
            EPGE_DBG(("Case: EV_CA_NEW_PMT_UPDATE"));
            status = HandleCAStatus_CA_NEW_PMT_UPDATE((PL_CA_NEW_PMT_UPDATE *)payload);
        break;

        case EV_CA_EVENT_PURCHASE_STATUS:
            EPGE_DBG(("Case: EV_CA_EVENT_PURCHASE_STATUS"));
            status = HandleCAStatus_CA_EVENT_PURCHASE_STATUS ((PL_CA_EVENT_PURCHASE_STATUS *) payload, notify);
        break;

#ifdef ENABLE_OPPV_EXPIRY_FROM_UCCS_RCED
        case EV_CA_SET_OPPV_EXPIRY_FROM_UCCS_RCED:
            EPGE_DBG(("Case: EV_CA_SET_OPPV_EXPIRY_FROM_UCCS_RCED"));
            status = HandleCAStatus_CA_EVENT_SET_OPPV_EXPIRY_FROM_UCCS_RCED((PL_CA_EV_OPPV_EXPIRY_FROM_UCCS_RCED *) payload);
        break;
#endif

        case EV_CA_SET_CGMSA_HDCP_FROM_UCCS_RCED:
            EPGE_DBG(("Case: EV_CA_SET_CGMSA_HDCP_FROM_UCCS_RCED"));
            status = HandleCAStatus_CA_EVENT_CGMSA_HDCP_FROM_UCCS_RCED((PL_CA_EV_CGMSA_HDCP_FROM_UCCS_RCED *) payload);
        break;

        case EV_CA_EVENT_ACCOUNT_SLOT_UPDATE:
            EPGE_DBG(("Case: EV_CA_EVENT_ACCOUNT_SLOT_UPDATE"));
            status = HandleCAStatus_CA_EVENT_ACCOUNT_SLOT_UPDATE ((PL_CA_EVENT_ACCOUNT_SLOT_UPDATE *) payload);
        break;

        case EV_CA_CARD_STATUS:
            EPGE_DBG(("Case: EV_CA_CARD_STATUS"));
            status = HandleCAStatus_CA_CARD_STATUS ((PL_CA_CARD_STATUS *) payload,notify);
        break;
        /*Currently EPGEngine is not handling EV_CA_CARD_VIEWING_CONFIG event*/
        /*case EV_CA_CARD_VIEWING_CONFIG:
        status = HandleCAStatus_CA_CARD_VIEWING_CONFIG ((PL_CA_CARD_VIEWING_CONFIG *) payload);
        break;*/

        case EV_CA_CARD_CONFIG_EX:
            EPGE_DBG(("Case: EV_CA_CARD_CONFIG_EX"));
            status = HandleCAStatus_CA_CARD_CONFIG_EX ((PL_CA_CARD_CONFIG_EX *) payload);
        break;

        case EV_CA_VERSION:
            EPGE_DBG(("Case: EV_CA_VERSION"));
            status = HandleCAStatus_CA_VERSION ((PL_CA_VERSION *) payload);
        break;

        case EV_CA_USER_PARAMETERS_READY:
            EPGE_DBG(("Case: EV_CA_USER_PARAMETERS_READY"));
            status = HandleCAStatus_CA_USER_PARAMETERS_READY ((PL_CA_USER_PARAMETERS_READY *) payload);

        case EV_CA_USER_PARAMETER_UPDATE:
            EPGE_DBG(("Case: EV_CA_USER_PARAMETER_UPDATE"));
        break;

        case EV_CA_REGION_CONFIG:
            EPGE_DBG(("Case: EV_CA_REGION_CONFIG"));
            HandleCAStatus_CA_REGION_CONFIG((PL_CA_REGION_CONFIG *)payload);
        break;

        case EV_CA_SYSTEM_CONFIG:
            EPGE_DBG(("Case: EV_CA_SYSTEM_CONFIG"));
            HandleCAStatus_CA_SYSTEM_CONFIG((PL_CA_SYSTEM_CONFIG *)payload);
        break;

        case EV_CA_EXTENDED_CONFIG:
            EPGE_DBG(("Case: EV_CA_EXTENDED_CONFIG"));
            status = HandleConfig_CA_EXTENDED_CONFIG((PL_CA_EXTENDED_CONFIG *)payload);
        break;

        case EV_CA_MSG_DISPLAY:
            EPGE_DBG(("Case: EV_CA_MSG_DISPLAY"));
            status = HandleCAStatus_CA_MSG_DISPLAY ((PL_CA_OSD_MSG *) payload, notify);
        break;

        case EV_CA_EXTENDED_MSG_DISPLAY:
            EPGE_DBG(("Case: EV_CA_EXTENDED_MSG_DISPLAY"));
            status = HandleCAStatus_CA_EXTENDED_MSG_DISPLAY ((PL_CA_OSD_MSG *) payload, notify);
        break;

        case EV_CA_CHAIN_STATUS:
            EPGE_DBG(("Case: EV_CA_CHAIN_STATUS"));
            status = HandleCAStatus_CA_CHAIN_STATUS((PL_CA_CHAINING_STATUS *)payload, notify);
        break;

#ifdef FEATURE_BMAIL
        case EV_CA_EMAIL_NEW_EMAIL:
        case EV_CA_EMAIL_CHANGE_IN_STATUS:
            EPGE_DBG(("Case: EV_CA_EMAIL_NEW_EMAIL or EV_CA_EMAIL_CHANGE_IN_STATUS"));
            status = BMAIL_Handler(event, payload);
        break;
#endif  /* FEATURE_BMAIL */

        case AP_EV_EPG_RESTRICTION_BLOCKED_CHANNEL:
            EPGE_DBG(("Case: AP_EV_EPG_RESTRICTION_BLOCKED_CHANNEL"));
            status = HandleBlocked_AP_EV_EPG_RESTRICTION_BLOCKED_CHANNEL((PL_BLOCKED_STATUS *)payload, notify);
        break;

#ifdef FEATURE_CAM
        case EV_CA_CAM_MSG_DISPLAY:
        case EV_CA_CAM_STATUS:
            EPGE_DBG(("Case: EV_CA_CAM_STATUS or EV_CA_CAM_MSG_DISPLAY"));
            status = CAM_Handler(event, payload);
        break;
#endif /* FEATURE_CAM */

#ifdef FEATURE_BISS
        case EV_CA_NEW_BISS_PROGRAM:
            EPGE_DBG(("Case: EV_CA_NEW_BISS_PROGRAM"));
            BISS_NewBISSServiceHandler(event, payload);
        break;
#endif /* FEATURE_BISS */

        case EV_CA_PERSONAL_BIT_MODIFIED:
            EPGE_DBG(("Case: EV_CA_PERSONAL_BIT_MODIFIED"));
            status = HandleCASystem_CA_PERSONAL_BIT_MODIFIED(payload);
        break;

        case EV_CA_CARD_IMAGE_VERSION:
            EPGE_DBG(("Case: EV_CA_CARD_IMAGE_VERSION"));
            status = HandleCAStatus_CA_CARD_IMAGE_VERSION ((PL_CA_CARD_IMAGE_VERSION *) payload);
        break;

        /*In some projects like TC :CASM need to provide the information to application whether particular channel is
        scrambled or not with the NDS CA based on the CA descriptor inside the PMT.In case of unknown CA system below event will be notified to application.*/
        case EV_CA_UNKNOWN_CAS:
            status = HandleCAStatus_CA_UNKNOWN_CA_SYSTEM((PL_UNKNOWN_CAS *)payload, notify);
        break;

        case EV_CA_CARD_PAIRED:
            status = HandleCASystem_CA_CARD_PAIRED((PL_CA_CARD_PAIRED *)payload);
        break;

        case EV_CA_MASTER_SLAVE_DETAILS:
            status = HandleCAProximityEnforcementDetails((PL_CA_MASTER_SLAVE_DETAILS *)payload);
        break;

        case EV_CA_RAW_DATA_TO_EPG:
            Data2EPG_Handler(event, payload);
            status = OK;
        break;

        case EV_CA_RAW_DATA_TO_IRD:
        case EV_NCP_MESSAGE:
            Data2IRD_Handler(event, payload);
            status = OK;
        break;

        case EV_CA_OPPV_LOW_BALANCE_ENABLER:
    /*Earlier we were getting only EV_CA_OPPV_LOW_BALANCE_ENABLER event from Verifier for Low Balance OSD feature.
    Now they will pass EV_CA_PHONE_SLOT_VIEWING_ENABLER event for old P1 cards(which do not have OPPV slot) for LBO feature.*/
    case EV_CA_PHONE_SLOT_VIEWING_ENABLER:
            status = Handle_OPPV_LOW_BALANCE_ENABLER((PL_CA_VIEWING_ENABLER_DESCRIPTOR *)payload);
        break;

        /* EV_CA_PURCHASE_COMPLETED will be removed once all the CASM notification modified to CB method based */
        case EV_CA_PURCHASE_COMPLETED:
#ifdef FEATURE_ENABLE_HEP_SUPPORT
        case AP_EV_PURCHASE_COMPLETED:
#endif /* FEATURE_ENABLE_HEP_SUPPORT */
            status = HandleCAPurchaseEx((PL_CA_PURCHASE_COMPLETED *) payload);
        break;

        case EV_CA_EVENT_CHANGE_IN_CARD_DATA:
            EPGE_DBG(("EV_CA_EVENT_CHANGE_IN_CARD_DATA"));
            status = HandleCAStatus_CA_EVENT_CHANGE_IN_CARD_DATA(
                    (PL_CA_CHANGE_IN_CARD_DATA *)payload);
        break;

#ifdef FEATURE_HEADEND_PURCHASE_HISTORY
        case EV_CA_GET_PURCHASE_HISTORY_COMPLETED:
            status = HandleCAPurchaseHistory((PL_CA_GET_PURCHASE_HISTORY_COMPLETED *) payload);
        break;
#endif /* FEATURE_HEADEND_PURCHASE_HISTORY */

#ifdef FEATURE_ENABLE_QR_CODE_SUPPORT
        case EV_CA_QR_CODE_BITMAP_STATUS:
            status = HandleQRCodeResponseEvent(payload);
        break;
#endif /*  FEATURE_ENABLE_QR_CODE_SUPPORT*/

#ifdef FEATURE_GPRS_PROXIMITY
        case EV_CA_MIDDLEWARE_PROBLEM:
            EPGE_DBG(("Case: EV_CA_MIDDLEWARE_PROBLEM "));
            status = GPRS_EventHandler(event, payload);
            break;
#endif  /* FEATURE_GPRS_PROXIMITY */

        case EV_CA_TP_VIEWING_ENABLER_STATUS:
        status = HandleCASystemTPViewingEnablerStatus((BOOLEAN*)payload);
        break;

#ifdef FEATURE_ENABLE_HEP_SUPPORT
        case AP_EV_PURCHASE_AUTHOR_RESPONSE:
        EPGE_DBG(("Engine:VG HandleCAStatusEvents Received the event AP_EV_PURCHASE_AUTHOR_RESPONSE"));
        status = HandleAuthorizationResponseEvent(payload);
        status = OK;
        break;
#endif /* FEATURE_ENABLE_HEP_SUPPORT */

#ifdef FEATURE_TIME_BASED_BLOCK
        case AP_EV_EPG_RESTRICTION_TIME_BASED_BLOCKED:
        status = HandleTimeBasedBlockNotification((PL_TIME_BASED_BLOCKED_STATUS *)payload);
        break;
#endif

#ifdef FEATURE_HEP_BILL_ON_VIEW
        case EV_CA_VIEW_REPORT_COMPLETED:
            status = BILLONVIEW_ViewReportStatusHandler((VIEW_REPORT_STATUS_DESC *)payload);
        break;
#endif /* FEATURE_HEP_BILL_ON_VIEW */

#ifdef FEATURE_PROXIMITY_SUPPORT
        case EV_CA_PROXIMITY_STATE:
            status = HandleCAStatus_CA_PROXIMITY_STATE((PL_CA_PROXIMITY_STATE*)payload);
            break;
#endif

        case EV_CA_KEEP_ALIVE_REQUEST:
            status = HandleKeepAliveRequestTest((PL_CA_KEEP_ALIVE_REQUEST*)payload);
            break;

        case EV_CA_MW_PARENTAL_RATING:
             EPGE_DBG(("EV_CA_MW_PARENTAL_RATING"));
             HandleMWParentalRating((PL_MW_PARENTAL_RATING_INFO *)payload);
             break;

#ifdef FEATURE_DRM_SUPPORT
        case AP_EV_MISC_DRM_ACTIVE_SRV_STATUS_UPDATE:
            HandleDRMServiceUpdateEvent((DRM_EVENT_STATUS_PAYLOAD *)payload);
            break;
#endif

#ifdef FEATURE_CHANNEL_SUBSCRIPTION
        case EV_CA_SLOT_TYPE_VERSION_CHANGE:
        {
            HandleSlotTypeVersionChangeEvent((CA_EVENT_SLOT_TYPE_VERSION_INFO *)payload);
            break;
        }
#endif

#ifdef ENABLED_WATER_MARKING_SUPPORT
        case EV_WM_EVENT_ERROR_STATUS:
            EPGE_DBG(("Case: EV_WM_EVENT_ERROR_STATUS  TaskId=%d",OSGetTaskID()));
            status = HandleWatermarkErrorStatus ((WM_PL_CIVOL_ERROR *) payload);
        break;
#endif/* ENABLED_WATER_MARKING_SUPPORT */

#ifdef ENABLE_FP_MONITORING
        case EV_CA_OVERT_FINGER_PRINT_DISPLAY_STATUS:
        {
            PL_CA_FP_MSG *fp_msg = (PL_CA_FP_MSG *)payload;
            status = HandleCAStatus_CA_OVERT_FINGER_PRINT_DISPLAY_STATUS(fp_msg);
        }
        break;
#ifdef ENABLE_VG_SESSION_SUPPORT
        case EV_CA_PMT_RESPONSE_STATUS:
        {
            PL_CA_PMT_RESPONSE_STATUS *ca_pmt_response_status = (PL_CA_PMT_RESPONSE_STATUS *)payload;
            status = FPMONITOR_HandleEvent(FP_MONITOR_EVENT_PMT_RESPONSE_STATUS,NULL);
        }
        break;
#endif /* ENABLE_VG_SESSION_SUPPORT */
#endif /* ENABLE_FP_MONITORING */

        default:
            status = STATUS_CONTINUE;
        break;
    }
    return status;
}

static STATUS HandleKeepAliveRequestTest(_in_ PL_CA_KEEP_ALIVE_REQUEST* payload)
{
    STATUS status = ERROR;
    status = APICaKeepAliveResponse(payload->request_id);
    return status;
}

void ENGAPIVideoguardRegisterVGStatusHandler(_in_ VGStatusHandler handler)
{
    EPGE_ENTRY_DBG(("ENGAPIVideoguardRegisterVGStatusHandler"));
    EPGE_DBG(("ENGAPIVideoguardRegisterVGStatusHandler: Input - handler address = 0x%x", handler));
    NotifyVGStatusHandler = handler;
    EPGE_EXIT_DBG(("ENGAPIVideoguardRegisterVGStatusHandler"));
}

static STATUS HandleCASystemTPViewingEnablerStatus(_in_ BOOLEAN *payload)
{
    STATUS status = ERROR;

    EPGE_DBG(("HandleCASystemTPViewingEnablerStatus"));

    if (NULL != payload)
    {
        /*If payload is TRUE then it implies, FTA viewing is expired/ Subscription status is FALSE.
          If payload is FALSE, then FTA viewing is not expired/ Subscription status is TRUE*/
        f_current_videguard_ca_data.tp_fta_subscription_status = !(*payload);
        EPGE_DBG(("HandleCASystemTPViewingEnablerStatus: Subscription status %d ",f_current_videguard_ca_data.tp_fta_subscription_status));

        if (NULL != NotifyCASystemHandler)
        {
            NotifyCASystemHandler(CA_SYSTEM_NOTIFICATION_TP_FTA_SUBSCRIPTION_MODIFIED);
        }
        else
        {
            EPGE_DBG(("HandleCASystemTPViewingEnablerStatus: Invalid Handler"));
        }
        status = OK;
    }
    else
    {
        EPGE_DBG(("HandleCASystemTPViewingEnablerStatus: Invalid Payload"));
    }
    return status;
}

static void ClearCADataOnCardRemoval(void)
{
    APP_PL_CARD_CHAIN_DATA card_chain_data = {{0}};
    PL_CA_OSD_MSG osd_msg = {0};
    USHORT loop_index = 0;
    CONTEXT_ID context_id_list[EPGE_MAX_NUMBER_OF_CONTEXTS] = {0};
    BOOLEAN tp_fta_subscription = FALSE;
#ifdef FEATURE_PROXIMITY_SUPPORT
    PL_CA_PROXIMITY_STATE proximity_state = {0};
#endif

    if(CLIENT_IsOTAOSDOnCardRemovalRetained() == TRUE)
    {
        osd_msg = f_current_videguard_ca_data.osd_msg;
    }

    /* On card removal, all the current CA data has to be cleared, except
       card chaining data. Ref - ULive00687392*/
    card_chain_data = f_current_videguard_ca_data.card_chain_data;

#ifdef FEATURE_PROXIMITY_SUPPORT
    /* On card removal, all the current CA data has to be cleared, except
       proximity control state. */
    proximity_state = f_current_videguard_ca_data.proximity_state;
#endif

    /* Dont clear the context id as well */
    for (loop_index = 0; loop_index < EPGE_MAX_NUMBER_OF_CONTEXTS; loop_index++)
    {
        context_id_list[loop_index] = f_current_videguard_ca_data.context_ca_data[loop_index].context_id;
    }

    /*Dont Clear the Third Party FTA Subscription status*/
    tp_fta_subscription = f_current_videguard_ca_data.tp_fta_subscription_status;

    memset(&f_current_videguard_ca_data, 0, sizeof (f_current_videguard_ca_data));

    f_current_videguard_ca_data.card_chain_data = card_chain_data;

#ifdef FEATURE_PROXIMITY_SUPPORT
        /* On card removal, all the current CA data has to be cleared, except
           proximity control state. */
        f_current_videguard_ca_data.proximity_state = proximity_state;
#endif

    for (loop_index = 0; loop_index < EPGE_MAX_NUMBER_OF_CONTEXTS; loop_index++)
    {
        f_current_videguard_ca_data.context_ca_data[loop_index].context_id = context_id_list[loop_index];
    }

    if(CLIENT_IsOTAOSDOnCardRemovalRetained() == TRUE)
    {
        f_current_videguard_ca_data.osd_msg = osd_msg;
    }

    f_current_videguard_ca_data.tp_fta_subscription_status = tp_fta_subscription;

   /*  initializing info byte to invalid   */
    f_current_videguard_ca_data.info_byte = INVALID_INFO_BYTE;

    SetVideguardDataToLPS();
}

/*Method sets the new bouquet id in global variable f_active_bouquet_ids[0]*/
void VIDEOGUARD_SetBouquetId(_in_ USHORT bouquet_id)
{
    EPGE_DBG(("VIDEOGUARD_SetBouquetID. In Param: bouquet id = 0x%x",
            bouquet_id));

    f_active_bouquet_ids[0] = bouquet_id;

#ifdef ENABLE_EMD_SUPPORT
    DP_API_SetConfigParams(DP_API_CONFIG_PARAMS_BOUQUET_ID, (void*)&bouquet_id);
    EPGE_DBG(("VIDEOGUARD_SetBouquetID. Applied bouquet Id to EMD 0x%x",
            bouquet_id));
#else
    SDBM_API_SetConfigParams(SDBM_COMMIT_PARAMS_BOUQUET_ID,
            (void*)&f_active_bouquet_ids[0]);
#endif
#ifdef FEATURE_CHANNEL_SEGMENTATION
    CSPROFILE_HandleStbAttributeUpdate(CS_PROFILE_ATTRIBUTE_BOUQUET_ID);
#endif /* FEATURE_CHANNEL_SEGMENTATION */
}

STATUS VIDEOGUARD_EnableBouquetID( _in_ USHORT bouquet_id )
{
    STATUS status = OK ;
    USHORT new_bouquet = 0;
#ifdef FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST
    USHORT num_of_front_end = 0;
    ULONG front_end_types[MAX_SUPPORTED_FRONT_ENDS] = {0};
#endif /* FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST */

    if (CLIENT_EnableBouquetfromApplication() == FALSE)
    {
        new_bouquet = ComputeBouquetID( bouquet_id );
#ifdef FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST
        /* We need to get the values from NVRAM, not from MW. This will address below scenario for Astro
            1. Initiating a Transponder Scan
            2. Installation setting tuning
            In the above mentioned scenario EPG will set number of FE to MW but will not update NVRAM */
        if((OK == ENGAPIStorageGetFrontEndTypes(front_end_types, &num_of_front_end)) &&
           (MAX_SUPPORTED_FRONT_ENDS == num_of_front_end))
        {
            new_bouquet += CLIENT_GetBouquetOffsetForHybrid();
            EPGE_DBG(("VIDEOGUARD_EnableBouquetID: VIDEOGUARD_EnableBouquet: new_bouquet = 0X%x",new_bouquet));
        }
#endif /* FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST */

         /*  if bouquet has changed */
        if ( new_bouquet != f_active_bouquet_ids[0] && (CLIENT_IsOpenBATFilteringEnabled() == FALSE))
        {
            /*Here second param is TURE because new_bouquet is required to store in the global
            variable f_active_bouquet_ids after disabling the old one(as per the old behaviour) */
            status = VIDEOGUARD_EnableBouquet(new_bouquet, TRUE);
            EPGE_DBG(("VIDEOGUARD_EnableBouquetID: VIDEOGUARD_EnableBouquet: status = %u",status));

            /* Volume adjustment by bouquet will be Done*/
            /*  APISetCoreConfigParam(SET_VOLUME_BOUQUET, (TAG)f_active_bouquet_ids[0]); */
        }
    }
    else
    {
#ifdef FEATURE_DYNAMIC_CHANNEL_LISTING_USING_BOUQUET
        status = HandleSCBouquetUpdate(bouquet_id);
#endif
    }
    return status ;
}

#ifdef FEATURE_ACCOUNT_BALANCE
#if EPGE_NV_ENABLE_ACCOUNT_BALANCE_EX
STATUS VIDEOGUARD_HandleAccountBalanceUpdateEMMEx(_in_ void* payload)
{
    STATUS status = ERROR;
    STORAGE_ACCOUNT_BALANCE_INFO_EX balance_info = {0};

    if (payload == NULL)
    {
        return status;
    }
    status = STORAGE_GetAccountBalanceInfoEx(&balance_info);
    EPGE_DBG(("VIDEOGUARD_HandleAccountBalanceUpdateEMMEx STORAGE_GetAccountBalanceInfoEx status[%d]",
              status));
    if (status == OK)
    {
        ParseAccountBalancePayloadEx((UBYTE *)payload, &balance_info);
    }
    status = STORAGE_PutAccountBalanceInfoEx(&balance_info);
    EPGE_DBG(("VIDEOGUARD_HandleAccountBalanceUpdateEMMEx status[%d]",status));
    EPGE_EXIT_DBG(("VIDEOGUARD_HandleAccountBalanceUpdateEMMEx"));
    return status;
}
#endif
STATUS VIDEOGUARD_HandleAccountBalanceUpdateEMM(_in_ void* payload)
{
    STATUS status = ERROR;
    NVRAM_ACCOUNT_BALANCE_INFO balance_info = {0};
    NVRAM_ACCOUNT_BALANCE_INFO payload_data = {0};
    BOOLEAN field_update = FALSE;

    EPGE_ENTRY_DBG(("VIDEOGUARD_HandleAccountBalanceUpdateEMM"));

    if (payload == NULL)
    {
        return status;
    }

    status = STORAGE_GetAccountBalanceInfo(&balance_info);
    EPGE_DBG(("VIDEOGUARD_HandleAccountBalanceUpdateEMM STORAGE_GetAccountBalanceInfo status[%d]",status));

    if (status == OK)
    {
        payload_data = balance_info;
        ParseAccountBalancePayload((UBYTE *)payload, &payload_data);

        if (balance_info.balance_generation_date != payload_data.balance_generation_date)
        {
            balance_info.balance_generation_date = payload_data.balance_generation_date;
            field_update = TRUE;
        }
        if (balance_info.previous_recharge_date != payload_data.previous_recharge_date)
        {
            balance_info.previous_recharge_date = payload_data.previous_recharge_date;
            field_update = TRUE;
        }
        if (balance_info.next_recharge_date != payload_data.next_recharge_date)
        {
            balance_info.next_recharge_date = payload_data.next_recharge_date;
            field_update = TRUE;
        }
        if (balance_info.original_balance != payload_data.original_balance)
        {
            balance_info.original_balance = payload_data.original_balance;
            field_update = TRUE;
        }
        if (balance_info.daily_burn_rate != payload_data.daily_burn_rate)
        {
            balance_info.daily_burn_rate = payload_data.daily_burn_rate;
            field_update = TRUE;
        }
        if (balance_info.previous_recharge_amount != payload_data.previous_recharge_amount)
        {
            balance_info.previous_recharge_amount = payload_data.previous_recharge_amount;
            field_update = TRUE;
        }
        if (balance_info.monthly_rent != payload_data.monthly_rent)
        {
            balance_info.monthly_rent = payload_data.monthly_rent;
            field_update = TRUE;
        }

        if (field_update == TRUE)
        {
            /* Current EMM data is having difference wrt NVRAM data. So update NVRAM */
            status = STORAGE_PutAccountBalanceInfo(&balance_info);

            EPGE_DBG(("VIDEOGUARD_HandleAccountBalanceUpdateEMM: STORAGE_PutAccountBalanceInfo, status[%d]", status));
        }
    }

    EPGE_DBG(("VIDEOGUARD_HandleAccountBalanceUpdateEMM status[%d]",status));
    EPGE_EXIT_DBG(("VIDEOGUARD_HandleAccountBalanceUpdateEMM"));
    return status;
}
#endif /* FEATURE_ACCOUNT_BALANCE */

/* AP_EV_MISC_RTN_EVENT */
void VIDEOGUARD_HandleRtnUpdated(_in_ void *payload)
{
    RTN_UPDATE_PAYLOAD  *rtn_update = (RTN_UPDATE_PAYLOAD *)payload;
    UBYTE               customer_id[SUBSCRIBER_URI_MAX_LENGTH] = {0};
    UBYTE               rtn_string[RTN_LENGTH + 1] = {0};

    if (NULL != rtn_update)
    {
        EPGE_DBG(("VIDEOGUARD_HandleRtnUpdated: rtn_action[%d] app_type[%d]",
            rtn_update->rtn_action, ENGAPIStatesGetApplicationType()));

        /* Update when RTN status changed */
        if ((TRUE == IsCustomerInfoChanged(customer_id, rtn_string)) &&
            ((RTN_ACTION_NEW == rtn_update->rtn_action) ||
             (RTN_ACTION_CHANGED == rtn_update->rtn_action)))
        {
            if (NULL != f_notifyRTNUpdateHandler)
            {
                f_notifyRTNUpdateHandler(customer_id, rtn_string, rtn_update->rtn_action);
                EPGE_DBG(("VIDEOGUARD_HandleRtnUpdated: f_notifyRTNUpdateHandler "
                    "customer_id[%s] rtn_string[%s] rtn_action[%d] notified",
                    customer_id, rtn_string, rtn_update->rtn_action));
            }

            /* Kill the iTV App if running */
            if (ENGAPIStatesGetApplicationType() == A_ITV)
            {
                ENGAPIAppStateSetLastITVExitEvent(
                    (RTN_ACTION_NEW == rtn_update->rtn_action) ?
                        AP_EV_MISC_RTN_NEW : AP_EV_MISC_RTN_CHANGED);

                ApplicationExitInteractive();
                EPGE_DBG(("VIDEOGUARD_HandleRtnUpdated: ITV Exit due to RTN update, "
                    "rtn_action[%d]", rtn_update->rtn_action));
            }
        }
        else
        {
            EPGE_DBG(("VIDEOGUARD_HandleRtnUpdated: rtn_action[%d] not handled",
                rtn_update->rtn_action));
        }
    }
}

/************************ Low Balance Handling ********************************/

static STATUS Handle_OPPV_LOW_BALANCE_ENABLER(_in_ PL_CA_VIEWING_ENABLER_DESCRIPTOR *payload)
{
    NVRAM_LOW_BALANCE_INFO low_balance_info;
    ULONG new_subscription_end_date = 0;

    if (payload != NULL)
    {
        /* payload flags:
        Bit 0: monitoring status.
        Value of 1 - monitoring is in progress. The requested data may already be available,
        or may not be available yet (the value of Bit 1 will determine this). A subsequent
        event will be sent when monitoring is complete.
        Value of 0 - monitoring is not in progress.
        Bit 1: the requested data availability
        Value of 1 - the data is available;
        Value of 0 - the data is not available.
        */
        if (payload->flags & VALID_END_DATE_FLAG_VALUE)
        {
            new_subscription_end_date = payload->expiration_date;
            new_subscription_end_date -= CLIENT_GetLocalTimeOffsetForLowBalanceEnabler();
        }
        else if(STORAGE_GetLowBalanceInfo(&low_balance_info) == OK)
        {
            new_subscription_end_date = low_balance_info.subscription_exp_date;
        }

        if(f_subscription_end_date != new_subscription_end_date)
        {
            f_SE_notification_reason = FEATURE_BIT_MASK_NONE;/* Clear previous set value */
            f_SE_notification_reason = END_DATE_BIT_MASK;
            f_subscription_end_date = new_subscription_end_date;
            EPGE_DBG(("Handle_OPPV_LOW_BALANCE_ENABLER: f_subscription_end_date = [%x]", f_subscription_end_date));
            EPGE_DBG(("Handle_OPPV_LOW_BALANCE_ENABLER: VIDEOGUARD_MonitorSE"));
            VIDEOGUARD_MonitorSE();
        }
    }
    return OK;
}

static void NotifyThresholdState(void)
{

    if (NotifySubscriptionExpirationHandler != NULL)
    {
        NotifySubscriptionExpirationHandler();
        f_is_SE_notification_pending = FALSE;
    }
    else if (NotifySubscriptionExpirationTMSHandler != NULL)
    {
        NotifySubscriptionExpirationTMSHandler();
        f_is_SE_notification_pending = FALSE;
    }
    else
    {
        EPGE_DBG(("NotifyThresholdState: Call back Handler is not available. Set notification state as pending"));
        f_is_SE_notification_pending = TRUE;
    }
#ifdef FEATURE_CHANNEL_SEGMENTATION
    CSPROFILE_HandleStbAttributeUpdate(CS_PROFILE_ATTRIBUTE_OTHER);
#endif /* FEATURE_CHANNEL_SEGMENTATION */
}

static void ParseSubscriptionExpirationPayload(_in_ UBYTE *payload, _out_ NVRAM_SUBSCRIPTION_EXPIRATION_INFO *payload_data)
{
    UBYTE  fileds_to_update = 0;
    UBYTE payload_length = 0;
    USHORT bytes_to_skip = 0;

    /* skip action_type from payload */
    bytes_to_skip = NVRAM_BYTE;

    /* read payload lenght from payload */
    payload_length =  *(UBYTE *)(payload + bytes_to_skip);
    bytes_to_skip += NVRAM_BYTE;
    EPGE_DBG(("ParseSubscriptionExpirationPayload: payload_length = 0x%x", payload_length));

    /* read updated fields form payload */
    fileds_to_update = *(UBYTE*)(payload + bytes_to_skip);
    bytes_to_skip += NVRAM_SHORT;

    EPGE_DBG(("ParseSubscriptionExpirationPayload: fileds_to_update = 0x%x", fileds_to_update));

    /**/
    if (fileds_to_update & FEATURE_ACTIVE_BIT_MASK)
    {
        PAYLOAD_COPY(&(payload_data->feature_active), (payload + bytes_to_skip), bytes_to_skip, NVRAM_BYTE);
    }

    if (fileds_to_update & RECHARGE_AMOUNT_BIT_MASK)
    {
        PAYLOAD_COPY(&(payload_data->min_recharge_amount), (payload + bytes_to_skip), bytes_to_skip, NVRAM_SHORT);
        APPBASE_ChangeEndianShort(&(payload_data->min_recharge_amount));
    }

    if (fileds_to_update & THRESHOLD_BIT_MASK)
    {
        PAYLOAD_COPY(&(payload_data->threshold_format), (payload + bytes_to_skip), bytes_to_skip, NVRAM_BYTE);

        PAYLOAD_COPY(&(payload_data->warning_threshold), (payload + bytes_to_skip), bytes_to_skip, NVRAM_SHORT);
        APPBASE_ChangeEndianShort(&(payload_data->warning_threshold));

        PAYLOAD_COPY(&(payload_data->critical_threshold), (payload + bytes_to_skip), bytes_to_skip, NVRAM_SHORT);
        APPBASE_ChangeEndianShort(&(payload_data->critical_threshold));
    }

    if ( fileds_to_update & TIME_OF_DAY_BIT_MASK)
    {
        PAYLOAD_COPY(&(payload_data->time_of_day), (payload + bytes_to_skip), bytes_to_skip, NVRAM_SHORT);
        APPBASE_ChangeEndianShort(&(payload_data->time_of_day));
    }

    if (fileds_to_update & PERIODICITY_BIT_MASK)
    {
        PAYLOAD_COPY(&(payload_data->periodicity), (payload + bytes_to_skip), bytes_to_skip, NVRAM_SHORT);
        APPBASE_ChangeEndianShort(&(payload_data->periodicity));
    }
}

/* Handles only days threshold format.
TODO: Handle balance threshold format in future.*/
static STATUS getCurrentThresholdType(
        _in_ SUBSCRIPTION_EXP_NOTIFICATION_TYPE type,
        _in_ NVRAM_SUBSCRIPTION_EXPIRATION_INFO expiration_info,
        _out_ LOWBALNCE_THRESHOLD_TYPE *threshold_type)
{
    STATUS status = ERROR;
    ULONG current_time      = INVALID_TIME; /* in seconds */
    ULONG warning_threshold = INVALID_TIME; /* in seconds */
    ULONG critical_threshold= INVALID_TIME; /* in seconds */
    ULONG exp_duration       = INVALID_TIME; /* in seconds */
    BOOLEAN is_notification_req = FALSE;
    USHORT prepaid_index = 0;

    if (type == NOTIFICATION_TYPE_PREPAID_SERVICE_EXPIRATION)
    {
        status = GetCurrentPrepaidServiceExpirationSlotIndex(&prepaid_index);
        if (status == OK)
        {
            is_notification_req = IsPrepaidNotificationRequired(prepaid_index);

            if (is_notification_req == TRUE)
            {
                *threshold_type = THRESHOLD_TYPE_WARNING;
            }
            else
            {
                *threshold_type = THRESHOLD_TYPE_SAFE;
            }
        }
    }
    else
    {
        status = ENGAPIAppBaseGetCurrentUTCTimeAsLong(&current_time);
        exp_duration = f_subscription_end_date - current_time;

        if (status == OK)
        {
            if(f_subscription_end_date <= current_time){
                EPGE_DBG(("getCurrentThresholdType: subscription end date has reached"));
                *threshold_type = THRESHOLD_TYPE_ELAPSED;
            }
            else
            {
                warning_threshold = expiration_info.warning_threshold * SECONDS_PER_DAY;
                critical_threshold = expiration_info.critical_threshold * SECONDS_PER_DAY;
                EPGE_DBG(("getCurrentThresholdType: exp_duration[%d] warning_threshold[%d] critical_threshold[%d]"
                    "f_subscription_end_date[%d] current_time[%d]",
                    exp_duration,
                    warning_threshold,
                    critical_threshold,
                    f_subscription_end_date,
                    current_time));

                if (INVALID_TIME != warning_threshold) /* warning threshold data available */
                {
                    if (exp_duration > warning_threshold)
                    {
                        *threshold_type = THRESHOLD_TYPE_SAFE;
                    }
                    else if ((INVALID_TIME != critical_threshold) && (exp_duration <= critical_threshold))
                    {
                        *threshold_type = THRESHOLD_TYPE_CRITICAL;
                    }
                    else
                    {
                        *threshold_type = THRESHOLD_TYPE_WARNING;
                    }
                }
                else if (INVALID_TIME != critical_threshold) /* only critical threshold data available */
                {
                    if (exp_duration > critical_threshold)
                    {
                        *threshold_type = THRESHOLD_TYPE_SAFE;
                    }
                    else
                    {
                        *threshold_type = THRESHOLD_TYPE_CRITICAL;
                    }
                }
                else
                {
                    status = ERROR; /* Warning and critical data not available*/
                    EPGE_ERROR_DBG(("getCurrentThresholdType: Both warning and critical threshold are not defined"));
                }
            }
        }
    }

    EPGE_DBG(("getCurrentThresholdType: STORAGE_GetSubscriptionExpirationInfo: threshold_type[%x] status[%d]",
        *threshold_type, status));
    return status;
}
static ULONG GetSENotificationTimeoutValue_Algo2(_in_ LOWBALNCE_THRESHOLD_TYPE type,
                                           NVRAM_SUBSCRIPTION_EXPIRATION_INFO expiration_info)
{
    NDS_TIME nds_time = {0};
    ULONG time_out_value = INVALID_TIME; /* in seconds */
    ULONG current_time = INVALID_TIME; /* in seconds */
    ULONG warning_threshold = 0; /* in seconds */
    ULONG critical_threshold= 0; /* in seconds */
    ULONG exp_duration = 0; /* Subscription expiration duration in seconds */
    ULONG periodicity = INVALID_TIME; /* in seconds */
    ULONG time_of_day = INVALID_TIME; /* in seconds */

    ENGAPIAppBaseGetCurrentUTCTimeAsLong(&current_time);
    exp_duration = (f_subscription_end_date - current_time);
    TIMEUTIL_GetUtcNdsCurrentTime(&nds_time);

    warning_threshold = expiration_info.warning_threshold * SECONDS_PER_DAY;
    critical_threshold = expiration_info.critical_threshold * SECONDS_PER_DAY;
    periodicity = expiration_info.periodicity * SECONDS_PER_MINUTE;

    EPGE_DBG(("GetSENotificationTimeoutValue_Algo2 expiration_info.time_of_day [%x] ::: expiration_info.periodicity[%x]\n"
                                ,expiration_info.time_of_day,expiration_info.periodicity));

    time_of_day = ((((expiration_info.time_of_day & 0xFF00) >> 8) * SECONDS_PER_HOUR) +
    ((expiration_info.time_of_day & 0x00FF) * SECONDS_PER_MINUTE));

    EPGE_DBG(("GetSENotificationTimeoutValue_Algo2, f_subscription_end_date[%d] current_time[%d] exp_duration[%d]"
    "warning_threshold[%d] critical_threshold[%d] periodicity[%d] time_of_day[%d] nds_time.mutc[%d]",
    f_subscription_end_date,
    current_time,
    exp_duration,
    warning_threshold,
    critical_threshold,
    periodicity,
    time_of_day,
    nds_time.mutc));

    /* If system is in safe mode, from safe mode it can go to warning,
    if warning is not set then it enters into  critical mode*/
    if (THRESHOLD_TYPE_SAFE == type)
    {
        /*If the warning mode is set then OSD should be displayed as soon as
        box enters warning mode*/
        if ( INVALID_TIME != warning_threshold )
        {
            time_out_value = exp_duration - warning_threshold;
        }
        /*If the warning mode is not set then OSD should be displayed as soon as
        box enters critical mode*/
        else if ( INVALID_TIME != critical_threshold )
        {
            time_out_value = exp_duration - critical_threshold;
        }
        else
        {
            EPGE_ERROR_DBG(("GetSENotificationTimeoutValue_Algo2: Both warning and critical threshold are not defined"));
        }
        /*If the TOD is set then OSD should be displayed only on TOD arrives*/
        if ( (INVALID_TIME != time_of_day)  && (time_out_value != INVALID_TIME))
        {
            time_out_value = time_out_value + time_of_day;
        }
    }
    /*Warning and critical the OSD display logic is same*/
    else
    {
        if((time_of_day != INVALID_TIME) && (time_of_day > nds_time.mutc))
        {
            if(((THRESHOLD_TYPE_WARNING == type) && (INVALID_TIME != warning_threshold))|| ((THRESHOLD_TYPE_CRITICAL== type) && (INVALID_TIME != critical_threshold)))
            {
                time_out_value =  (time_of_day - nds_time.mutc);
            }
            else
            {
                EPGE_ERROR_DBG(("GetSENotificationTimeoutValue_Algo2: Both warning and critical threshold are not defined"));
            }
        }
        else if (periodicity != INVALID_TIME && (time_of_day != INVALID_TIME) && time_of_day <= nds_time.mutc)
        {
            time_out_value = periodicity - ((nds_time.mutc - time_of_day)%periodicity);
        }
        else if ((periodicity != INVALID_TIME) && (time_of_day == INVALID_TIME) )
        {
            time_out_value = periodicity;
        }
        else
        {
            EPGE_ERROR_DBG(("GetSENotificationTimeoutValue_Algo2: TOD and periodicity  and warning and critical threshold are not defined"));
        }
    }
    EPGE_DBG(("GetSENotificationTimeoutValue_Algo2 time_out_value : [%d]",time_out_value));
    return time_out_value;
}


/* Function to get timer time out value*/
static ULONG GetSENotificationTimeoutValue_Algo1(
                                            _in_ LOWBALNCE_THRESHOLD_TYPE type,
                                           _in_ NVRAM_SUBSCRIPTION_EXPIRATION_INFO expiration_info)
{
    NDS_TIME nds_time = {0};
    ULONG time_out_value = INVALID_TIME;  /* in seconds */
    ULONG current_time = INVALID_TIME; /* in seconds */
    ULONG warning_threshold = 0;       /* in seconds */
    ULONG critical_threshold= 0;       /* in seconds */
    ULONG exp_duration = 0;            /* Subscription expiration duration in seconds */
    ULONG periodicity = INVALID_TIME; /* in seconds */
    ULONG time_of_day = INVALID_TIME; /* in seconds */
    ULONG minimum_time = INVALID_TIME; /* in seconds */

    ENGAPIAppBaseGetCurrentUTCTimeAsLong(&current_time);
    exp_duration = (f_subscription_end_date - current_time);
    TIMEUTIL_GetUtcNdsCurrentTime(&nds_time);

    warning_threshold = expiration_info.warning_threshold * SECONDS_PER_DAY;
    critical_threshold = expiration_info.critical_threshold * SECONDS_PER_DAY;
    periodicity = expiration_info.periodicity * SECONDS_PER_MINUTE;

    time_of_day = ((((expiration_info.time_of_day & 0xFF00) >> 8) * SECONDS_PER_HOUR) +
        ((expiration_info.time_of_day & 0x00FF) * SECONDS_PER_MINUTE));

    /* Calculate time of day to show OSD, check if current time of day is less then time of day to show osd, if
    time of day to show osd has passed then time of day to show osd will occur in next day*/
    if (INVALID_TIME != time_of_day)
    {
        time_of_day = (LONG)((time_of_day > nds_time.mutc) ? (time_of_day - nds_time.mutc) :
            ((SECONDS_PER_DAY - nds_time.mutc) + time_of_day));
    }

    EPGE_DBG(("GetSENotificationTimeoutValue_Algo1, f_subscription_end_date[%d] current_time[%d] exp_duration[%d]"
        "warning_threshold[%d] critical_threshold[%d] periodicity[%d] time_of_day[%d] nds_time.mutc[%d]",
        f_subscription_end_date,
        current_time,
        exp_duration,
        warning_threshold,
        critical_threshold,
        periodicity,
        time_of_day,
        nds_time.mutc));

    /* If system is in safe mode, from safe mode it can go to warning,
    if warning is not set then it enters into  critical mode*/
    if (THRESHOLD_TYPE_SAFE == type)
    {
        if (INVALID_TIME != warning_threshold)
        {
            time_out_value = exp_duration - warning_threshold;
        }
        else if (INVALID_TIME != critical_threshold)
        {
            time_out_value = exp_duration - critical_threshold;
        }
        else
        {
            EPGE_ERROR_DBG(("GetSENotificationTimeoutValue_Algo1: Both warning and critical threshold are not defined"));
        }
    }
    else if ((THRESHOLD_TYPE_WARNING == type) || (THRESHOLD_TYPE_CRITICAL == type))
    {
        /* Get the minimum of periodicity and Time of day */
        if (INVALID_TIME != periodicity)
        {
            if (INVALID_TIME != time_of_day)
            {
                minimum_time = periodicity < time_of_day ? periodicity : time_of_day;
            }
            else
            {
                minimum_time = periodicity;
            }
        }
        else if (INVALID_TIME != time_of_day)
        {
            minimum_time = time_of_day;
        }
        EPGE_DBG(("GetSENotificationTimeoutValue_Algo1, minimum_time[%d] type[%d]", minimum_time,type));
        /* If system in warning mode then timer should be started for critical mode or periodicity
        or time of day to show OSD which ever is earlier.
        */
        if (THRESHOLD_TYPE_WARNING == type)
        {
            /* Check for Threshold change before minimum time hit */
            if ((INVALID_TIME != critical_threshold) &&
                ((INVALID_TIME == minimum_time) || ((exp_duration - critical_threshold) < minimum_time)))
            {
                time_out_value = exp_duration - critical_threshold;
            }
            else if (exp_duration > minimum_time) /* If Minimum is invalid then invalid time will set */
            {
                time_out_value = minimum_time;
            }
            else
            {
                time_out_value = exp_duration;
            }
        }
        else  /* Critical case */
        {
            /* If Minimum is invalid then invalid time will set */
            if ((INVALID_TIME != minimum_time) && (exp_duration > minimum_time))
            {
                time_out_value = minimum_time;
            }
            else
            {
                time_out_value = exp_duration;
            }
        }
    }
    else
    {
        EPGE_ERROR_DBG(("GetSENotificationTimeoutValue_Algo1: Invalid threshold type"));
    }

    EPGE_DBG(("GetSENotificationTimeoutValue_Algo1, time_out_value[%d]", time_out_value));

    return time_out_value;
}

static STATUS TimerProc(_in_ TIMEUTIL_TIMER *threshold_timer)
{
    SE_NOTIFICATION_ALGO se_algo = CLIENT_GetSENotificationAlgorithmId();
    EPGE_DBG(("TimerProc: VIDEOGUARD_MonitorSE se_algo [%d]",se_algo));
    if(se_algo == SE_NOTIFICATION_ALGO_2)
    {
        NotifyThresholdState();
    }
    VIDEOGUARD_MonitorSE();
    return OK;
}

static STATUS getNumberOfDaysRemainedForExpiration(
        _in_ SUBSCRIPTION_EXP_NOTIFICATION_TYPE type, _out_ USHORT *remaining_days)
{
    STATUS status = ERROR;
    ULONG current_time = INVALID_TIME; /* in seconds */
    USHORT  prepaid_index = 0;


    if (APPBASE_IsSystemTimeAvailable())
    {
        status = ENGAPIAppBaseGetCurrentUTCTimeAsLong(&current_time);

        /* Take the expiration based on prepaid service expiration or Low balance */
        if (type == NOTIFICATION_TYPE_PREPAID_SERVICE_EXPIRATION)
        {
            status |= GetCurrentPrepaidServiceExpirationSlotIndex(&prepaid_index);
            if (status == OK)
            {
                f_subscription_end_date = f_prepaid_service_exp_cache[prepaid_index].exp_date;

                if (f_subscription_end_date > current_time)
                    *remaining_days = (((f_subscription_end_date / SECONDS_PER_DAY) - (current_time / SECONDS_PER_DAY)) ) + 1;
            }
        }
        else
        {
            if((OK == status) && (f_subscription_end_date > current_time))
            {
                *remaining_days = ((f_subscription_end_date - current_time) / SECONDS_PER_DAY) + 1;
                /* Add 1 day, to adjust date.
                            Reason: If subscription is expiring today, then above caluclation gives remaining_days as zero.
                            So we need to add one day to correct it*/
            }
            else
            {
                EPGE_ERROR_DBG(("getNumberOfDaysRemainedForExpiration: Unsubscribed"));
            }
        }
    }

    EPGE_DBG(("getNumberOfDaysRemainedForExpiration, remaining_days[%d] status[%d]", *remaining_days, status));
    return status;
}

static void SetSENotificationTimer(_in_ ULONG timeout)
{
    timer.delay = timeout;
    timer.timer_proc = TimerProc;
    TIMEUTIL_SetTimer(&timer);
}

static void RestartSENotificationTimer(ULONG time_out)
{
    TIMEUTIL_ClearTimer(&timer);

    if (INVALID_TIME != time_out)
    {
        SetSENotificationTimer(time_out);
    }
}

static STATUS UpdateLowBalanceInfo()
{
    STATUS status = ERROR;
    NVRAM_LOW_BALANCE_INFO low_balance_info;
    NVRAM_SUBSCRIPTION_EXPIRATION_INFO nv_expiration_info = {0};
    LOWBALNCE_THRESHOLD_TYPE threshold_type = THRESHOLD_TYPE_INVALID;

    status = STORAGE_GetLowBalanceInfo(&low_balance_info);
    EPGE_DBG(("UpdateLowBalanceInfo STORAGE_GetLowBalanceInfo status[%d]",status));

    if(status == OK)
    {
        status = STORAGE_GetSubscriptionExpirationInfo(&nv_expiration_info);
        if((status == OK) && (nv_expiration_info.feature_active == FEATURE_ACTIVE))
        {
            getCurrentThresholdType(NOTIFICATION_TYPE_LOW_BALANCE,nv_expiration_info, &threshold_type);

            if((threshold_type != low_balance_info.threshold_type)|| (low_balance_info.subscription_exp_date !=f_subscription_end_date))
            {
                low_balance_info.threshold_type = threshold_type;
                if(threshold_type == THRESHOLD_TYPE_SAFE)
                {
                    low_balance_info.bmail_read_status = TRUE;
                }
                else
                {
                    low_balance_info.bmail_read_status = FALSE;
                }
                 low_balance_info.subscription_exp_date=f_subscription_end_date;
                status = STORAGE_PutLowBalanceInfo(&low_balance_info);
                EPGE_DBG(("UpdateLowBalanceInfo STORAGE_PutLowBalanceInfo status[%d]",status));
            }
        }
        else
        {
            low_balance_info.bmail_read_status = TRUE;
            low_balance_info.threshold_type = THRESHOLD_TYPE_INVALID;
            low_balance_info.subscription_exp_date = 0;
            status = STORAGE_PutLowBalanceInfo(&low_balance_info);
        }
    }
    return status;
}

static void HandleThresholdNotification(void)
{
    ULONG time_out = INVALID_TIME;
    LOWBALNCE_THRESHOLD_TYPE threshold_type = THRESHOLD_TYPE_INVALID;
    STATUS status = ERROR;
    NVRAM_SUBSCRIPTION_EXPIRATION_INFO expiration_info = {0};
    SE_NOTIFICATION_ALGO se_algo = CLIENT_GetSENotificationAlgorithmId();

    EPGE_DBG(("HandleThresholdNotification: se_algo = [%d]",se_algo));
    if(se_algo == SE_NOTIFICATION_ALGO_1)
    {
        NotifyThresholdState();
    }
    if (!f_is_SE_notification_pending) /* check notification is not pending */
    {
        status = STORAGE_GetSubscriptionExpirationInfo(&expiration_info);
        EPGE_DBG(("HandleThresholdNotification: STORAGE_GetSubscriptionExpirationInfo: status = [%d]",status));

        status = getCurrentThresholdType(NOTIFICATION_TYPE_LOW_BALANCE,
                    expiration_info, &threshold_type);
        if (OK == status)
        {
            if( se_algo == SE_NOTIFICATION_ALGO_1 )
            {
                time_out = GetSENotificationTimeoutValue_Algo1(threshold_type, expiration_info);
            }
            else if ( se_algo == SE_NOTIFICATION_ALGO_2 )
            {
                time_out = GetSENotificationTimeoutValue_Algo2(threshold_type, expiration_info);
            }
            else
            {
                status = ERROR;
                EPGE_ERROR_DBG(("Unsupported SE ALGO"));
            }
            if ( status == OK )
            {
                if (( CLIENT_GetSENotificationAlgorithmId() == SE_NOTIFICATION_ALGO_2 ) && (time_out == INVALID_TIME))
                {
                    NotifyThresholdState();
                }
                RestartSENotificationTimer(time_out);
            }

        }
    }
    else
    {
        /* Monitoring will be continued once EPG consumed data */
        EPGE_DBG(("HandleThresholdNotification: Monitoring will be continued once EPG consumed data"));
    }
}

static STATUS GetPurchaseOptionFromLocator(_in_ LOCATOR *locator, _in_ UBYTE filter_type,
                                           _out_ PURCHASE_OPTION * purchase_option)
{
    STATUS                  status      = ERROR;
    PURCHASE_OPTION_FILTER  filter      = {0};
    PURCHASE_OPTION_LIST    option_list = {0};

    filter.type = filter_type;
    filter.best_option = TRUE;
    status = ENGAPIPurchaseGetPurchaseOptionList(locator, &filter, &option_list);
    EPGE_DBG(("GetPurchaseOptionFromLocator: ENGAPIPurchaseGetPurchaseOptionList. Status = %d, NumOfOptions = %d", \
        status,option_list.size));
    if(status == OK)
    {
        purchase_option->event_locator = *locator;
        purchase_option->index  = option_list.index_list[0];
        status = ENGAPIPurchaseGetPurchaseOption(purchase_option);
        EPGE_DBG(("GetPurchaseOptionFromLocator: ENGAPIPurchaseGetPurchaseOption. Status = %d, OptionIndex = %d", \
            status,purchase_option->index));
    }

    return status;
}

#if (defined _DEBUG  || defined WIN32)
static void PrintReportBackPayload(UBYTE *payload, USHORT length)
{
    USHORT  loop = 0;

    EPGE_DBG(("PrintReportBackPayload: length[%d]", length));
    for (; loop < length; loop += 8)
    {
        EPGE_DBG(("%02X %02X %02X %02X %02X %02X %02X %02X\n",
            payload[loop + 0], payload[loop + 1], payload[loop + 2],
            payload[loop + 3], payload[loop + 4], payload[loop + 5],
            payload[loop + 6], payload[loop + 7]));
    }
}
#endif

/*Method to enable or disable the bouquet id with CORE.*/
static STATUS ActionOnBouquetID(_in_ ADDITIONAL_BOUQUET_INFO *bouquets,
    _in_ USHORT num_of_bouquet)
{
    STATUS status = ERROR;
#ifdef FEATURE_UNIFIED_PROFILE_SUPPORT
    USHORT installation_mode = INVALID_MODE;
#endif

    if (CLIENT_GetTableMaskForServiceListUpdation() == SI_EVENT_MASK_NIT)
    {
       EPGE_DBG(("ActionOnBouquetID:  BAT is not Applicable for the current "
        "configeration , No need to set bouquet id with Core"));
       status = OK;
    }
    else
    {
#if defined (FEATURE_UNIFIED_PROFILE_SUPPORT)
        status = APIGetInstallationMode(&installation_mode);

        if ( OK == status)
        {
            if ( IPMC_OTT_MODE != installation_mode)
            {
                status = APIEnableBouquetEx(bouquets, num_of_bouquet);
                EPGE_DBG(("APIEnableBouquetEx returned. Status [%d]", status));
            }
            else
            {
                if (bouquets[0].action == BOUQUET_ID_ACTION_DISABLE)
                {
                    status = APIDisableBouquet();
                    EPGE_DBG(("APIDisableBouquet returned. Status [%d]", status));
                }
                else if (bouquets[0].action == BOUQUET_ID_ACTION_ENABLE)
                {
                    status = APIEnableBouquet(bouquets[0].bouquet_id);
                    EPGE_DBG(("APIEnableBouquet returned. Status [%d]", status));
                }
            }
        }
#elif defined (FEATURE_HYBRID_SERVICE_LIST) || defined (ACQ_CMDC_SRV_ID_IN_NON_IP_FE)
        status = APIEnableBouquetEx(bouquets, num_of_bouquet);
        EPGE_DBG(("APIEnableBouquetEx returned. Status [%d]", status));
#else
        if (bouquets[0].action == BOUQUET_ID_ACTION_DISABLE)
        {
            status = APIDisableBouquet();
            EPGE_DBG(("APIDisableBouquet returned. Status [%d]", status));
        }
        else if (bouquets[0].action == BOUQUET_ID_ACTION_ENABLE)
        {
            status = APIEnableBouquet(bouquets[0].bouquet_id);
            EPGE_DBG(("APIEnableBouquet returned. Status [%d]", status));
        }
#endif /*FEATURE_HYBRID_SERVICE_LIST*/
    }
    EPGE_DBG(("ActionOnBouquetID : returned : status [%d]", status));
    return status;
}

static STATUS HandleCAPurchaseEx(_in_ PL_CA_PURCHASE_COMPLETED *payload)
{
    STATUS status = ERROR;

    EPGE_DBG(("HandleCAPurchaseEx() <INPUT> payload addres = 0x%x", payload));

    if (NULL != payload)
    {
        status = PURCHASE_PurchaseExHandler(payload);
        EPGE_DBG(("HandleCAPurchaseEx() <status of PURCHASE_PurchaseExHandler> status = %d", status));
    }

    EPGE_DBG(("HandleCAPurchaseEx() <return status> status = %d", status));

    return status;
}

#ifdef FEATURE_HEADEND_PURCHASE_HISTORY
static STATUS HandleCAPurchaseHistory(_in_ PL_CA_GET_PURCHASE_HISTORY_COMPLETED *payload)
{
    EPGE_DBG(("HandleCAPurchaseHistory() <received EV_CA_GET_PURCHASE_HISTORY_COMPLETED event>"));
    return HEPHISTORY_HandlePurchaseHistory(payload);
}
#endif /* FEATURE_HEADEND_PURCHASE_HISTORY */

/* Prepaid Service Expiration Handling */

static void InitPrepaidServiceExpirationCache(void)
{
    STATUS  status = ERROR;
    NVRAM_PREPAID_SERVICE_EXPIRATION nv_prepaid_ser_exp = {0};

    status = STORAGE_GetPrepaidServiceExpirationInfo(&nv_prepaid_ser_exp);
    EPGE_DBG(("InitPrepaidServiceExpirationCache: STORAGE_GetPrepaidServiceExpirationInfo: status[%d] date[%u] d[%d]",
                status, nv_prepaid_ser_exp.start_date, nv_prepaid_ser_exp.periodicity));

    /* Proceed cache only if feature enabled */
    if ((OK == status) && (nv_prepaid_ser_exp.start_date != 0xFFFFFFFF) &&
        (nv_prepaid_ser_exp.periodicity != 0) && (NULL == f_prepaid_service_exp_cache) &&
        (f_current_videguard_ca_data.event_account_config.number_of_sub_records > 0))
    {
        f_prepaid_service_exp_cache = APIMalloc(
            f_current_videguard_ca_data.event_account_config.number_of_sub_records
                * sizeof(PREPAID_SERVICE_EXPIRATION_CACHE));

        if (f_prepaid_service_exp_cache != NULL)
        {
            memset(f_prepaid_service_exp_cache, 0,
                (f_current_videguard_ca_data.event_account_config.number_of_sub_records
                    * sizeof(PREPAID_SERVICE_EXPIRATION_CACHE)));

            /* Cache the expiration date for the prepaid services from card slot */
            GetPrepaidServiceExpirationCache();
        }
    }
}

static void GetPrepaidServiceExpirationCache(void)
{
    STATUS  status  = ERROR;
    ULONG   slot    = 0;
    UBYTE   card_status = CA_CARD_INVALID;
    CA_EXTRA_ACCOUNT_SLOT_DATA_WITH_SERIES_ID extra_info    = {0};
    CA_SUBSCRIPTION_ACCOUNT_SLOT_DATA account_slot_data     = {0};

    EPGE_DBG(("GetPrepaidServiceExpirationCache"));

    /* Proceed cache only if feature enabled */
    if ((NULL != f_prepaid_service_exp_cache) &&
        (f_current_videguard_ca_data.event_account_config.number_of_sub_records > 0))
    {
         ENGAPIVideoguardGetCardStatus(&card_status);

        if (card_status == CA_CARD_READY)
        {
            for (slot = 0;
                 slot < f_current_videguard_ca_data.event_account_config.number_of_sub_records;
                 slot++)
            {
                status = APICaEventReadAccountSlotByTag(CA_ACCOUNT_SLOT_SUBSCRIPTION,
                            (TAG)slot, &account_slot_data, &extra_info);

                /* cache only for Prepaid/OPPV slot */
                if ((status == OK) && (account_slot_data.oppv_flag == CA_OPPV_PURCHASED) &&
                    (extra_info.ca_service_id > 0))
                {
                    f_prepaid_service_exp_cache[slot].ca_service_id = extra_info.ca_service_id;
                    f_prepaid_service_exp_cache[slot].exp_date = account_slot_data.expiration_date;
                }
             }
        }
    }
}

static STATUS GetCurrentPrepaidServiceExpirationSlotIndex(_out_ USHORT *prepaid_index)
{
    STATUS status = ERROR;
    USHORT slot = 0;
    ULONG max_exp_date=0;

    if (f_prepaid_service_exp_cache == NULL)
    {
        /* Feature may get activated after box bootup. So, cache the data */
        InitPrepaidServiceExpirationCache();
    }

    if ((f_prepaid_service_exp_cache != NULL) && (f_prepaid_ca_service_id != 0))
    {
        for (slot =0;
             slot < f_current_videguard_ca_data.event_account_config.number_of_sub_records;
             slot++)
        {
            if ((f_prepaid_service_exp_cache[slot].ca_service_id == f_prepaid_ca_service_id) && (max_exp_date<=f_prepaid_service_exp_cache[slot].exp_date))
            {
                *prepaid_index = slot;
                max_exp_date=f_prepaid_service_exp_cache[slot].exp_date;/*update the furthermost expiry date*/
                status = OK;
            }
        }
    }

    EPGE_DBG(("GetCurrentPrepaidServiceExpirationSlotIndex: status[%d] ca_service_id[%d] index[%d]",
               status, f_prepaid_ca_service_id, *prepaid_index));

    return status;
}

/*
 * EMM Format
 * ==========
 * 2H - [1 byte] Descriptor Tag value
 * 2H - [1 byte] Payload length
 * 2H - [1 byte] Subtype 0x93 (Prepaid Service Expiration EMM)
 * 2H - [1 byte] Data length
 * 12A -[6 bytes] Start Date/Time (YYYYMMDDHHMM) in packed BCD format
 * 2H - [1 byte] Threshold days for comparison between prepaid expiration date
 *                  and the current date
 * 2H - [1 byte] Number of seconds to display notification OSD after
 *                  information banner had been removed
 * 2H - [1 byte] Number of days that serves as the frequency to display the
 *                  notification OSD at the specified Start Date/Time
 *
 * The conversion from BCD to decimal is needed as the values got from
 * EMM for the Start Date/Time are considered as hex. For Ex: say the feature
 * date/time is 2012/02/10 10:0 then it will be received as 0x20 0x12 0x02 0x10 0x10 0x0
 * Which needs the BCD to decimal conversion to get the actual date/time.
 *
 * Example of EMM data
 * Desc | Len | ActType | DataLen |  Year     | Month | Date Hour  Min | NN | SS | DD
 * 0x2E | 0x0B| 0x93    | 0x09    | 0x20 0x12 | 0x02  | 0x10 0x10  0x0 | 0x3| 0x5| 0x1
 */
static STATUS ParsePrepaidServiceExpirationPayload(_in_ UBYTE *payload,
                _out_ NVRAM_PREPAID_SERVICE_EXPIRATION *payload_data)
{
    STATUS  status = ERROR;
    UBYTE payload_length = 0;
    USHORT bytes_to_skip = 3; /* Start from the Data Length in the Payload */
    USHORT years = 0;
    UBYTE months = 0;
    UBYTE days = 0;
    UBYTE hours = 0;
    UBYTE mins = 0;

    EPGE_DBG(("ParsePrepaidServiceExpirationPayload"));

    /* read payload data length from payload */
    payload_length =  *(UBYTE *)(payload + bytes_to_skip);
    bytes_to_skip += NVRAM_BYTE;

    EPGE_DBG(("ParsePrepaidServiceExpirationPayload: payload data length[0x%X]",
               payload_length));

    if (payload_length >= PS_EXPIRATION_EMM_PAYLOAD_DATA_LENGTH)
    {
        EPGE_DBG(("%X %X %X %X %X %X %X %X %X %X %X %X %X",
                   payload[0], payload[1], payload[2], payload[3], payload[4],
                   payload[5], payload[6], payload[7], payload[8], payload[9],
                   payload[10], payload[11], payload[12]));

        PAYLOAD_COPY(&years, (payload + bytes_to_skip), bytes_to_skip, NVRAM_SHORT);
        APPBASE_ChangeEndianShort(&years);
        years = APPBASE_ConvertBCDtoDecimal((ULONG)years);

        PAYLOAD_COPY(&months, (payload + bytes_to_skip), bytes_to_skip, NVRAM_BYTE);
        months = APPBASE_ConvertBCDtoDecimal((ULONG)months);

        PAYLOAD_COPY(&days, (payload + bytes_to_skip), bytes_to_skip, NVRAM_BYTE);
        days = APPBASE_ConvertBCDtoDecimal((ULONG)days);

        PAYLOAD_COPY(&hours, (payload + bytes_to_skip), bytes_to_skip, NVRAM_BYTE);
        hours = APPBASE_ConvertBCDtoDecimal((ULONG)hours);

        PAYLOAD_COPY(&mins, (payload + bytes_to_skip), bytes_to_skip, NVRAM_BYTE);
        mins = APPBASE_ConvertBCDtoDecimal((ULONG)mins);

        /* Convert the date/time format to seconds */
        APPBASE_ConvertJupiterDateToSeconds(
            years, months, days, hours, mins, 0, &payload_data->start_date);

        EPGE_DBG(("ParsePrepaidServiceExpirationPayload: Yr[%d] Mon[%d] Dt[%d] Hr[%d] Min[%d] TotSec[%lu]",
                   years, months, days, hours, mins, payload_data->start_date));

        PAYLOAD_COPY(&(payload_data->threshold_days), (payload + bytes_to_skip), bytes_to_skip, NVRAM_BYTE);
        PAYLOAD_COPY(&(payload_data->timeout), (payload + bytes_to_skip), bytes_to_skip, NVRAM_BYTE);
        PAYLOAD_COPY(&(payload_data->periodicity), (payload + bytes_to_skip), bytes_to_skip, NVRAM_BYTE);

        EPGE_DBG(("ParsePrepaidServiceExpirationPayload: threshold[%d] timeout[%d] periodicity[%d]",
                   payload_data->threshold_days, payload_data->timeout, payload_data->periodicity));

        status = OK;
    }

    return status;
}

static BOOLEAN IsPrepaidNotificationRequired(_in_ USHORT prepaid_index)
{
    STATUS  status = ERROR;
    NVRAM_PREPAID_SERVICE_EXPIRATION nv_prepaid_ser_exp = {0};
    BOOLEAN is_notification_req = FALSE;
    ULONG   current_time_in_secs = 0;
    USHORT  days_remaining = 0;

    /* Get the number of days before the service expiration */
    status = getNumberOfDaysRemainedForExpiration(
        NOTIFICATION_TYPE_PREPAID_SERVICE_EXPIRATION, &days_remaining);

    /* Get the current time */
    status |= ENGAPIAppBaseGetCurrentUTCTimeAsLong(&current_time_in_secs);

    status |= STORAGE_GetPrepaidServiceExpirationInfo(&nv_prepaid_ser_exp);

    EPGE_DBG(("IsPrepaidNotificationRequired: status[%d] days remain[%d] exp_duration[%ld] cur.time[%ld] start date[%ld] N[%d] D[%d] periodicity_date[%ld]",
               status, days_remaining, f_prepaid_service_exp_cache[prepaid_index].exp_date,
               current_time_in_secs, nv_prepaid_ser_exp.start_date,
               nv_prepaid_ser_exp.threshold_days, nv_prepaid_ser_exp.periodicity,
               f_prepaid_service_exp_cache[prepaid_index].periodicity_date));

    if ((status == OK) && (days_remaining != 0) && (nv_prepaid_ser_exp.periodicity != 0) &&
        ((days_remaining - 1) <= nv_prepaid_ser_exp.threshold_days) && /*  CQ 2370580 - [TV153] Pre-paid alert feature.We will remove additional day from calculated number of days (days_remaining - 1 ). */
        (current_time_in_secs >= nv_prepaid_ser_exp.start_date) &&
        (current_time_in_secs > f_prepaid_service_exp_cache[prepaid_index].periodicity_date))
    {
        is_notification_req = TRUE;
    }

    EPGE_DBG(("IsPrepaidNotificationRequired: is_notification_req[%d]",
               is_notification_req));

    return is_notification_req;
}

static void HandlePrepaidServiceExpiration(_in_ ULONG event)
{
    STATUS  status = OK;
    USHORT  prepaid_index = 0;
    BOOLEAN is_notification_req = TRUE;

    EPGE_DBG(("HandlePrepaidServiceExpiration: event[%X]", event));

    /*
     * Check whether current service is in notify period before processing
     * change in card data. If it is in notify period then is_notification_req
     * becomes TRUE, and after the slot update if the current service is not in
     * notify period then we have to send notification to EPG as THERSHOLD_SAFE
     * for EPG to clear the pop up.
     */
    if (event == EV_CA_EVENT_CHANGE_IN_CARD_DATA)
    {
        status = GetCurrentPrepaidServiceExpirationSlotIndex(&prepaid_index);
        if (status == OK)
        {
            is_notification_req = IsPrepaidNotificationRequired(prepaid_index);
        }

        /* Update the latest value from the card */
        GetPrepaidServiceExpirationCache();
    }

    if ((status == OK) && (is_notification_req == TRUE))
    {
        status = GetCurrentPrepaidServiceExpirationSlotIndex(&prepaid_index);
        if (status == OK)
        {
            is_notification_req = IsPrepaidNotificationRequired(prepaid_index);

            /* Notify to EPG if any change occurs for current service */
            if (((NotifySubscriptionExpirationHandler != NULL) || (NotifySubscriptionExpirationTMSHandler != NULL)) &&
               (((event == EV_CA_EVENT_VIEWING_STATUS_EX) && (is_notification_req == TRUE)) ||
                ((event == EV_CA_EVENT_CHANGE_IN_CARD_DATA) && (is_notification_req == FALSE))))
            {
                f_is_prepaid_service_expiration_notified = TRUE;
                if(NotifySubscriptionExpirationHandler != NULL)
                {
                    NotifySubscriptionExpirationHandler();
                }
                else if(NotifySubscriptionExpirationTMSHandler != NULL)
                {
                    NotifySubscriptionExpirationTMSHandler();
                }
                EPGE_DBG(("HandlePrepaidServiceExpiration: Prepaid service expiration is notified"));
            }
        }
    }
}


static void NotifyCAViewingStatusToAVT(_in_ LOCATOR *locator,
    _in_ STREAM_TYPE stream_type, _in_ CONTEXT_ID context_id, _in_ BOOLEAN notify)
{
#if ((defined FEATURE_UPNP_MEDIARENDERER)||(defined ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT))
    ULONG msg_number= 0;
    if (notify)
    {
        GetAppCAMsg(context_id,&msg_number);
        /*ULive01907996 - We will only notify CA Viewing Status to AVT if the below
        conditions are met because, for the below CA_MSGs EPG already notifies AVT of
        PIN_REQUIRED error.
        Also, in order for ENGINE to remain in sync with the notifications sent to
        EPG and AVT, we will notify AVT of the current CA viewing status based on
        the CA message number.
        */
        if ((msg_number  != APP_CA_MSG_PARENTAL_RATING_EXCEEDED) &&
            (msg_number  != APP_CA_MSG_SPENDING_LIMIT_EXCEEDED) &&
            (msg_number  != APP_CA_MSG_CHANNEL_BLOCKED) &&
            (msg_number  != APP_CA_MSG_CUM_SPENDING_LIMIT_EXCEEDED))
       {
#ifdef FEATURE_UPNP_MEDIARENDERER
            REMOTEAVTACTION_NotifyCAViewingStatus(context_id, locator, stream_type, msg_number);
#endif
#ifdef ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT
            VWSS_CCS_SP_NotifyCAViewingStatus(msg_number);
#endif
        }
    }
#endif /* FEATURE_UPNP_MEDIARENDERER */
}

static BOOLEAN CheckEventPurchased(_in_ LOCATOR *locator)
{
    STATUS                  status      = ERROR;
    PURCHASE_OPTION_FILTER  filter      = {0};
    PURCHASE_OPTION_LIST    option_list = {0};
    PURCHASE_OPTION     purchase_option  = {0};
    USHORT          purchase_index     = 0;
    BOOLEAN event_purchased = FALSE;

    filter.type = OPTION_TYPE_ALL;
    filter.best_option = FALSE;

    status = ENGAPIPurchaseGetPurchaseOptionList(locator, &filter, &option_list);
    EPGE_DBG(("CheckEventPurchased: ENGAPIPurchaseGetPurchaseOptionList. Status = %d, NumOfOptions = %d", \
        status,option_list.size));

    if(status == OK)
    {
        purchase_option.event_locator = *locator;
        for(purchase_index = 0; purchase_index < option_list.size;  purchase_index++)
        {
             purchase_option.index  = option_list.index_list[purchase_index];
             status = ENGAPIPurchaseGetPurchaseOption(&purchase_option);
             EPGE_DBG(("CheckEventPurchased: ENGAPIPurchaseGetPurchaseOption. Status = %d, OptionIndex = %d", \
               status,purchase_option.index));

             if( (status == OK) && PURCHASE_IsEventPurchased(purchase_option))
             {
                     EPGE_DBG(("CheckEventPurchased: Event is purchased "));
                     event_purchased = TRUE;
                     break;
             }
        }
    }

    return event_purchased;
}

static BOOLEAN IsCardMessagesNeedToBeIgnored(void)
{
    IGNORE_CARD_MESSAGES_CONFIG card_msg_config = IGNORE_CARD_MESSAGES_NONE;
    BOOLEAN ignore_card_msgs = FALSE;
    CONTEXT_ID context_id = CONTEXT_ID_INVALID;
    XCONNECTION  xconnection = XCONNECTION_INVALID;

    if ((OK == ENGAPIContextGetPrimaryContextID(&context_id)) && \
        (XSTATUS_OK == ENGAPIStreamStateGetCurrentDecoderInfoEx(context_id, &xconnection, NULL)))
    {
        if (CLIENT_GetIgnoreCardMsgStatus(&card_msg_config) == OK)
        {
            switch (card_msg_config)
            {
                case IGNORE_CARD_MESSAGES_ON_FTA_SERVICES:
                {
                    ignore_card_msgs = (VIDEOGUARD_IsCurrentServiceScrambled() == FALSE);
                }
                break;

                case IGNORE_CARD_MESSAGES_ON_ALL_SERVICES:
                {
                    ignore_card_msgs = TRUE;
                }
                break;

                default:
                break;
            }
        }
        /*CQ ULive01278176 If XTV support is required in smart cardless operations then we need to ignore all
        card messages for FTA services*/
        else if(CLIENT_IsXtvSupportReqInCardlessOp() == TRUE)
        {
            ignore_card_msgs = (VIDEOGUARD_IsCurrentServiceScrambled() == FALSE);
        }
    }
    EPGE_DBG(("IsCardMessagesNeedToBeIgnored: Ignore[%d]", ignore_card_msgs));

    return ignore_card_msgs;
}

static void UpdateContextID()
{
    STATUS status = ERROR;
    CONTEXT_ID context_id_list[EPGE_MAX_NUMBER_OF_CONTEXTS] = {0};
    USHORT used_no_contexts = 0;
    USHORT list_index = 0;

    status = ENGAPIStreamStateGetContextIDList(context_id_list, &used_no_contexts);

    if (OK == status)
    {
        for (list_index = 0; list_index < EPGE_MAX_NUMBER_OF_CONTEXTS; list_index++)
        {
            f_current_videguard_ca_data.context_ca_data[list_index].context_id = context_id_list[list_index];
        }
    }
}

static STATUS GetIndexFromContextID(_in_ CONTEXT_ID context_id, _out_ USHORT* context_index)
{
    STATUS status = ERROR;

    if (context_id != CONTEXT_ID_INVALID)
    {
        for (*context_index = 0; *context_index < EPGE_MAX_NUMBER_OF_CONTEXTS; (*context_index)++)
        {
            if (context_id == f_current_videguard_ca_data.context_ca_data[*context_index].context_id)
            {
                status = OK;
                break;
            }
        }
    }
    return status;
}

static STATUS GetIndexFromXconn(_in_ XCONNECTION xconn, _out_ USHORT* context_index)
{
    STATUS status = ERROR;
    CONTEXT_ID context_id = CONTEXT_ID_INVALID;

    status = APIGetContextIDbyXConnection(xconn, &context_id);

    if (OK == status)
    {
        status = GetIndexFromContextID(context_id, context_index);
    }
    return status;
}

static STATUS ConvertCAEventToAppEvent(_in_ ULONG ca_event, _out_ ULONG *app_event)
{
    STATUS status = OK;

    switch (ca_event)
    {
        case EV_CA_EVENT_VIEWING_STATUS:
            *app_event = EVENT_TYPE_VIEWING_STATUS;
            break;

        case EV_CA_UNKNOWN_CAS :
            *app_event = EVENT_TYPE_CA_UNKNOWN_CAS_STATUS;
            break;

        case AP_EV_EPG_RESTRICTION_BLOCKED_CHANNEL :
            *app_event = EVENT_TYPE_BLOCKED_CHANNEL_STATUS;
            break;

        case EV_CA_EVENT_PURCHASE_STATUS :
            *app_event = EVENT_TYPE_PURCHASE_STATUS;
            break;

        default :
            status = ERROR;
            break;
    }

    return status;
}

static void GetEventBasedOnBlockedStatus(PL_BLOCKED_STATUS *payload, ULONG *event)
{
    if (FALSE == VIDEOGUARD_GetBlockedStatus((CONTEXT_ID)(ULONG)payload->private_data))
    {
        *event = EV_CA_EVENT_VIEWING_STATUS;
    }
    else
    {
        *event = AP_EV_EPG_RESTRICTION_BLOCKED_CHANNEL;
    }
}

#ifdef FEATURE_ENABLE_QR_CODE_SUPPORT
/*
 * EMM FORMAT
 *
 * [ACTION TYPE]              = 1 Byte
 * [TOTAL LENGTH]             = 5 Byte
 * [FIELDS TO UPDATE]         = 2 Bytes
 *
 * Byte 0 - action code
 * Byte 1 - data length
 * Byte 2 - action type
 * Byte 3 - action status
 * Byte 4 - PPV mode
 * Byte 5 - checksum
 * Byte 6 - CAM section length
 *
 * 1st 3 Bytes and last 2 Bytes are skipped as they are not required.
 */
static void ParseQRCodeCallbackPayload(_in_ UBYTE* payload, _out_ UBYTE *update_status, _out_ USHORT *ppv_type)
{
    UBYTE bytes_to_skip = 0;

    bytes_to_skip = NVRAM_BYTE + NVRAM_BYTE + NVRAM_BYTE; /* skip action code + data length + action type */
    /* copy status from payload */
    PAYLOAD_COPY(update_status, (payload + bytes_to_skip), bytes_to_skip, NVRAM_BYTE);

    /* copy PPV Mode from payload */
    PAYLOAD_COPY(ppv_type, (payload + bytes_to_skip), bytes_to_skip, NVRAM_BYTE);
}

static STATUS MapPpvModeToPpvType(_in_ USHORT mode, _out_ PPV_TYPE *ppv_type)
{
    STATUS status = OK;

    switch(mode)
    {
        case OPPV_MODE:
            *ppv_type = PPV_TYPE_OPPV;
            break;

        case IPPV_MODE:
            *ppv_type = PPV_TYPE_IPPV;
            break;

        default:
            status = ERROR;
            break;
    }

    return status;
}

static STATUS AllocateAndInitializeBMImage(_in_ BITMAP_IMAGE **bitmap_image)
{
    STATUS status = ERROR;
    BITMAP_IMAGE *bm_image = NULL;


    bm_image = (BITMAP_IMAGE *)APIMalloc(sizeof(BITMAP_IMAGE));
    if (bm_image != NULL)
    {
        bm_image->colour_map = (UBYTE *)APIMalloc(MONOCHROME_COLOUR_MAP_SIZE * sizeof(UBYTE));
        if (NULL != bm_image->colour_map)
        {
            bm_image->bm =(BITMAP *) APIMalloc(sizeof(BITMAP));
            if (NULL != bm_image->bm)
            {
                bm_image->bm->data = (UBYTE *)APIMalloc(MAX_SIZE_OF_QR_CODE_BM_DATA);
                if(NULL != bm_image->bm->data)
                {
                    status = OK;
                    *bitmap_image = bm_image;
                }
                else
                {
                    EPGE_FATAL_DBG(("AllocateAndInitializeBMImage: Data Malloc operation failed!"));
                    APIFree(bm_image->bm);
                    bm_image->bm = NULL;
                    APIFree((UBYTE *)(bm_image->colour_map));
                    bm_image->colour_map = NULL;
                    APIFree(bm_image);
                    bm_image = NULL;
                }
            }
            else
            {
                EPGE_FATAL_DBG(("AllocateAndInitializeBMImage: BITMAP Malloc operation failed!"));
                APIFree((UBYTE *)(bm_image->colour_map));
                bm_image->colour_map = NULL;
                APIFree(bm_image);
                bm_image = NULL;
            }
        }
        else
        {
            EPGE_FATAL_DBG(("AllocateAndInitializeBMImage: colur_map Malloc operation failed!"));
            APIFree(bm_image);
            bm_image = NULL;
        }
    }
    else
    {
        EPGE_FATAL_DBG(("AllocateAndInitializeBMImage: BITMAP_IMAGE Malloc operation failed!"));
    }

    EPGE_DBG(("AllocateAndInitializeBMImage: status = %d",status));
    return status;
}

static void FreeBMImage(_in_ BITMAP_IMAGE *bm_image)
{
    if (NULL != bm_image)
    {
        if (NULL != bm_image->colour_map)
        {
            APIFree((UBYTE *)(bm_image->colour_map));
            bm_image->colour_map = NULL;
        }
        if (NULL != bm_image->bm)
        {
            if (NULL != bm_image->bm->data)
            {
                APIFree((UBYTE *)(bm_image->bm->data));
                bm_image->bm->data = NULL;
            }
            APIFree(bm_image->bm);
            bm_image->bm = NULL;
        }
        APIFree(bm_image);
        bm_image = NULL;
    }
}
#endif /* FEATURE_ENABLE_QR_CODE_SUPPORT */

#ifdef FEATURE_ACCOUNT_BALANCE
static STATUS getPackageName(_in_ UBYTE *data,
                             _in_ ULONG data_size,
                             _in_ ULONG package_id,
                             _in_out_ UBYTE *package_name)
{
    ULONG bytes_read = 0;
    UBYTE line_data[EPGE_MAX_DSMCC_LINE_LENGTH] = {0};
    UBYTE temp_data[EPGE_MAX_DSMCC_LINE_LENGTH] = {0};
    ULONG data_offset = 0;
    STATUS status = NOT_OK;
    ULONG package_id_read = 0;

     /*
     CSV File contain the two fields. Package id and Package Name.
     First line is the header.Following lines
         Example:
                     ID,NAME
                     2,EMPLOYEE PACKAGE
                     3,COMMERCIAL FLEXI
                     4,NEW SOUTH DIAMOND
    */
    if ((data !=NULL) && (package_name != NULL))
    {
        /*Read Header and Skip*/
        EPGE_DBG(("Input package_id =%d \n",package_id));
        APPBASE_ReadLineFromRawData(data+bytes_read, EPGE_MAX_DSMCC_LINE_LENGTH, data_size, &bytes_read, line_data);
        while (bytes_read != data_size)
        {
            /* clear the buffer before read the next line */
            memset(line_data,0,EPGE_MAX_DSMCC_LINE_LENGTH);
            APPBASE_ReadLineFromRawData(data+bytes_read, EPGE_MAX_DSMCC_LINE_LENGTH, data_size, &bytes_read, line_data);
            APPBASE_GetNextString(line_data,temp_data,EPGE_CSV_DELIMITER,&data_offset);
            APPBASE_Atoi(temp_data,&package_id_read);
            if (package_id_read == package_id)
            {
                APPBASE_GetNextString(line_data+data_offset,package_name,'\n',&data_offset);
                APPBASE_RemoveCharFromString(package_name,EPGE_CSV_DELIMITER);
                EPGE_DBG(("MATCH FOUND package name[%s]",package_name));
                status = OK;
                break;
            }
 #ifdef PACKAGE_INFO_DEBUG
            EPGE_DBG(("pacakge id String Found = [%s] \n",temp_data));
            EPGE_DBG((" package_id Integer value =[%d] Found in file",
                                package_id_read));
            EPGE_DBG(("*File_size =%ul,bytes_read =%ul \n ",data_size,bytes_read));
 #endif
        }
    }
    EPGE_DBG((" ENGAPIVideoguardGetPackageInfo status =%d \n",status));
    EPGE_EXIT_DBG(("ENGAPIVideoguardGetPackageInfo"));
    return status;
}

#if EPGE_NV_ENABLE_ACCOUNT_BALANCE_EX

/*
 * EMM FORMAT
 *
 * [ACTION TYPE]                                                   = 1Byte
 * [TOTAL LENGTH]                                                  = 1Byte
 * [FIELDS TO UPDATE]                                              = 2Bytes
 *   BYTE 0:
 *      Bit 7     -  Starting Account Balance or reserved
 *      Bit 6     -  Date of generation of account balance or reserved
 *      Bit 5     -  DBR (Daily Burn Rate) or reserved
 *      Bit 4     -  Previous Recharge Date & Amount or reserved
 *      Bit 3     -  Next Recharge Date or reserved
 *      Bit 2     -  Monthly Rent or reserved
 *      Bit 1     - package Id or reserved
 *    Bit 0     - A la carte flag or reserved
 *
 *   BYTE 1:
 *      Bit 7      - Package IDs (Base package ID + AddOn Ids) or may be reserved
 *    Bit 6      - User Identification Info or may be reserved
 *      Bit 0-7   -All bits may be reserved
 *
 * [DATA] = Variable, Depends on the FIELDS TO UPDATE bit set
 *   Data for FIELDS TO UPDATE Bit 7 = 1
 *      STARTING ACCOUNT BALANCE                                   = 4Bytes
 *
 *   Data for FIELDS TO UPDATE Bit 6 = 1
 *      ACCOUNT BALANCE GENERATION DATE(MJD)                       = 4Bytes
 *
 *   Data for FIELDS TO UPDATE Bit 5 = 1
 *      Reserved                                            = 4Bytes
 *
 *   Data for FIELDS TO UPDATE Bit 4 = 1
 *      PREVIOUS RECHARGE DATE(MJD)                                = 4Bytes
 *      PREVIOUS RECHARGE AMOUNT                                   = 4Bytes
 *
 *   Data for FIELDS TO UPDATE Bit 3 = 1
 *      NEXT RECHARGE DATE(MJD)                                    = 4Bytes
 *
 *   Data for FIELDS TO UPDATE Bit 2 = 1
 *      MONTHLY RENT                                               = 4Bytes
 *
 */
static void ParseAccountBalancePayloadEx(_in_ UBYTE *payload,
    _out_ STORAGE_ACCOUNT_BALANCE_INFO_EX *payload_data)
{
    USHORT  fields_to_update = 0;
    USHORT bytes_to_skip = NVRAM_BYTE; /* skip action_type from payload */
    UBYTE payload_length = 0;
    USHORT bit_value;
    /* read payload length from payload */
    PAYLOAD_COPY(&payload_length, (payload+bytes_to_skip ), bytes_to_skip, NVRAM_BYTE);
    /* read updated fields from payload */
    PAYLOAD_COPY(&fields_to_update, (payload+bytes_to_skip), bytes_to_skip, NVRAM_SHORT);
    APPBASE_ChangeEndianShort(&fields_to_update);
   /* The EMM should be parsed in the same order as it is recieved.
   *   In the Account Balance EMM, since the order is
   *            -  Starting Account Balance
   *            -  Date of generation of account balance
   *            -  DBR (Daily Burn Rate)
   *            -  Previous Recharge Date & Amount
   *            -  Next Recharge Date
   *            -  Monthly Rent
   *   hence, the field to update mask needs to be parsed in the same order
   * Also the information received is converted to little Endian format
   */
    while ((FIELD_TO_UPDATE_MASK_NONE != fields_to_update) && (bytes_to_skip < payload_length))
    {

     if (fields_to_update & STARTING_ACCOUNT_BALANCE_UPDATE_MASK)
        {
            PAYLOAD_COPY((payload_data->byte0bit7), (payload + bytes_to_skip), bytes_to_skip,
                EPGE_NV_AB_BYTE0BIT7_SIZE);
            fields_to_update ^= STARTING_ACCOUNT_BALANCE_UPDATE_MASK;

        }
        else if (fields_to_update & ACCOUNT_BALANCE_GENERATION_DATE_UPDATE_MASK)
        {
            PAYLOAD_COPY((payload_data->byte0bit6), (payload +bytes_to_skip), bytes_to_skip,
                EPGE_NV_AB_BYTE0BIT6_SIZE);
            fields_to_update ^= ACCOUNT_BALANCE_GENERATION_DATE_UPDATE_MASK;
        }
        else if (fields_to_update & DAILY_BURN_RATE_UPDATE_MASK)
        {
            PAYLOAD_COPY((payload_data->byte0bit5), (payload + bytes_to_skip), bytes_to_skip,
                EPGE_NV_AB_BYTE0BIT5_SIZE);
            fields_to_update ^= DAILY_BURN_RATE_UPDATE_MASK;
        }
        else if (fields_to_update & PREVIOUS_RECHARGE_DATE_AMOUNT_UPDATE_MASK)
        {
            PAYLOAD_COPY((payload_data->byte0bit4), (payload + bytes_to_skip), bytes_to_skip,
                EPGE_NV_AB_BYTE0BIT4_SIZE);
            fields_to_update ^= PREVIOUS_RECHARGE_DATE_AMOUNT_UPDATE_MASK;
        }
        else if (fields_to_update & NEXT_RECHARGE_DATE_UPDATE_MASK)
        {
            PAYLOAD_COPY((payload_data->byte0bit3), (payload + bytes_to_skip), bytes_to_skip,
                EPGE_NV_AB_BYTE0BIT3_SIZE);
            fields_to_update ^= NEXT_RECHARGE_DATE_UPDATE_MASK;
        }
        else if (fields_to_update & MONTHLY_RENT_UPDATE_MASK)
        {
            PAYLOAD_COPY((payload_data->byte0bit2), (payload +bytes_to_skip), bytes_to_skip,
                EPGE_NV_AB_BYTE0BIT2_SIZE);
            fields_to_update ^= MONTHLY_RENT_UPDATE_MASK;
        }
       else if (fields_to_update & SUBSCRIBER_ID_UPDATE_MASK)
        {
            PAYLOAD_COPY((payload_data->byte0bit1), (payload + bytes_to_skip), bytes_to_skip,
                EPGE_NV_AB_BYTE0BIT1_SIZE);
            fields_to_update ^= SUBSCRIBER_ID_UPDATE_MASK;
        }
        else if (fields_to_update & ALA_CARTE_UPDATE_MASK)
        {
            PAYLOAD_COPY((payload_data->byte0bit0), (payload +bytes_to_skip), bytes_to_skip,
                EPGE_NV_AB_BYTE0BIT0_SIZE);
            fields_to_update ^= ALA_CARTE_UPDATE_MASK;
        }
        else if(fields_to_update & PACKAGE_ID_UPDATE_MASK)
         {
            PAYLOAD_COPY((payload_data->byte1bit7), (payload+bytes_to_skip), bytes_to_skip ,
                (*(payload + bytes_to_skip)+1));
            fields_to_update ^= PACKAGE_ID_UPDATE_MASK;
        }
        else if(fields_to_update & USER_ID_INFO_UPDATE_MASK)
        {
            PAYLOAD_COPY((payload_data->byte1bit6), (payload+bytes_to_skip), bytes_to_skip ,
                EPGE_NV_AB_BYTE1BIT6_SIZE);
            fields_to_update ^= USER_ID_INFO_UPDATE_MASK;
        }
        else if(fields_to_update & SUBSCRIBER_RECOMMENDED_RECHARGE_UPDATE_MASK)
        {
            PAYLOAD_COPY((payload_data->byte1bit5), (payload+bytes_to_skip), bytes_to_skip ,
                EPGE_NV_AB_BYTE1BIT5_SIZE);
            fields_to_update ^= SUBSCRIBER_RECOMMENDED_RECHARGE_UPDATE_MASK;
        }
        else if(fields_to_update & RESERVED_BYTE1_BIT4)
        {
            PAYLOAD_COPY((payload_data->byte1bit4), (payload+bytes_to_skip), bytes_to_skip ,
                EPGE_NV_AB_BYTE1BIT4_SIZE);
            fields_to_update ^= RESERVED_BYTE1_BIT4;
        }
        else if(fields_to_update & RESERVED_BYTE1_BIT3)
        {
            PAYLOAD_COPY((payload_data->byte1bit3), (payload+bytes_to_skip), bytes_to_skip ,
                EPGE_NV_AB_BYTE1BIT3_SIZE);
            fields_to_update ^= RESERVED_BYTE1_BIT3;
        }
        else if(fields_to_update & RESERVED_BYTE1_BIT2)
        {
            PAYLOAD_COPY((payload_data->byte1bit2), (payload+bytes_to_skip), bytes_to_skip ,
                EPGE_NV_AB_BYTE1BIT2_SIZE);
            fields_to_update ^= RESERVED_BYTE1_BIT2;
        }
        else if(fields_to_update & RESERVED_BYTE1_BIT1)
        {
            PAYLOAD_COPY((payload_data->byte1bit1), (payload+bytes_to_skip), bytes_to_skip ,
                EPGE_NV_AB_BYTE1BIT1_SIZE);
            fields_to_update ^= RESERVED_BYTE1_BIT1;
        }
        else if(fields_to_update & RESERVED_BYTE1_BIT0)
        {
            PAYLOAD_COPY((payload_data->byte1bit0), (payload+bytes_to_skip), bytes_to_skip ,
                EPGE_NV_AB_BYTE1BIT0_SIZE);
            fields_to_update ^= RESERVED_BYTE1_BIT0;
        }
    }
    /* After the above loop the expected values for fields_to_update is FIELD_TO_UPDATE_MASK_NONE
    * and bytes_to_skip should be equal to the payload length.
    * If not then, it means there has been an change in the EMM format/data.
    * Hence the below print is added to confirm the same.
    */
    EPGE_DBG(("ParseAccountBalancePayloadEx fields_to_update = 0x%0x bytes_to_skip = %d",
                        fields_to_update, bytes_to_skip));
}
#endif
/*
 * EMM FORMAT
 *
 * [ACTION TYPE]                                                   = 1Byte
 * [TOTAL LENGTH]                                                  = 1Byte
 * [FIELDS TO UPDATE]                                              = 2Bytes
 *   BYTE 0:
 *      Bit 7     -  Starting Account Balance
 *      Bit 6     -  Date of generation of account balance
 *      Bit 5     -  DBR (Daily Burn Rate)
 *      Bit 4     -  Previous Recharge Date & Amount
 *      Bit 3     -  Next Recharge Date
 *      Bit 2     -  Monthly Rent
 *      Bit 1,0   -  Spare (=0)
 *
 *   BYTE 1:
 *      Bit 0-7   -  Spare (= 0)
 *
 * [DATA] = Variable, Depends on the FIELDS TO UPDATE bit set
 *   Data for FIELDS TO UPDATE Bit 7 = 1
 *      STARTING ACCOUNT BALANCE                                   = 4Bytes
 *
 *   Data for FIELDS TO UPDATE Bit 6 = 1
 *      ACCOUNT BALANCE GENERATION DATE(MJD)                       = 4Bytes
 *
 *   Data for FIELDS TO UPDATE Bit 5 = 1
 *      DAILY BURN RATE                                            = 4Bytes
 *
 *   Data for FIELDS TO UPDATE Bit 4 = 1
 *      PREVIOUS RECHARGE DATE(MJD)                                = 4Bytes
 *      PREVIOUS RECHARGE AMOUNT                                   = 4Bytes
 *
 *   Data for FIELDS TO UPDATE Bit 3 = 1
 *      NEXT RECHARGE DATE(MJD)                                    = 4Bytes
 *
 *   Data for FIELDS TO UPDATE Bit 2 = 1
 *      MONTHLY RENT                                               = 4Bytes
 *
 */
static void ParseAccountBalancePayload(_in_ UBYTE *payload,
    _out_ NVRAM_ACCOUNT_BALANCE_INFO *payload_data)
{
    USHORT  fields_to_update = 0;
    USHORT bytes_to_skip = NVRAM_BYTE; /* skip action_type from payload */
    UBYTE payload_length = 0;

    /* read payload length from payload */
    PAYLOAD_COPY(&payload_length, (payload + bytes_to_skip), bytes_to_skip, NVRAM_BYTE);
    EPGE_DBG(("ParseAccountBalancePayload: payload_length = 0x%x", payload_length));

    /* read updated fields form payload */
    PAYLOAD_COPY(&fields_to_update, (payload + bytes_to_skip), bytes_to_skip, NVRAM_SHORT);
    APPBASE_ChangeEndianShort(&fields_to_update);
    EPGE_DBG(("ParseAccountBalancePayload: fileds_to_update = 0x%x", fields_to_update));

   /* The EMM should be parsed in the same order as it is recieved.
   *   In the Account Balance EMM, since the order is
   *            -  Starting Account Balance
   *            -  Date of generation of account balance
   *            -  DBR (Daily Burn Rate)
   *            -  Previous Recharge Date & Amount
   *            -  Next Recharge Date
   *            -  Monthly Rent
   *   hence, the field to update mask needs to be parsed in the same order
   */
    while ((FIELD_TO_UPDATE_MASK_NONE != fields_to_update) && (bytes_to_skip < payload_length))
    {
        if (fields_to_update & STARTING_ACCOUNT_BALANCE_UPDATE_MASK)
        {
            PAYLOAD_COPY(&(payload_data->original_balance), (payload + bytes_to_skip), bytes_to_skip, NVRAM_LONG);
            APPBASE_ChangeEndianLong(&(payload_data->original_balance), NVRAM_LONG);
            fields_to_update ^= STARTING_ACCOUNT_BALANCE_UPDATE_MASK;
        }
        else if (fields_to_update & ACCOUNT_BALANCE_GENERATION_DATE_UPDATE_MASK)
        {
            PAYLOAD_COPY(&(payload_data->balance_generation_date), (payload + bytes_to_skip), bytes_to_skip, NVRAM_LONG);
            APPBASE_ChangeEndianLong(&(payload_data->balance_generation_date), NVRAM_LONG);
            fields_to_update ^= ACCOUNT_BALANCE_GENERATION_DATE_UPDATE_MASK;
        }
        else if (fields_to_update & DAILY_BURN_RATE_UPDATE_MASK)
        {
            PAYLOAD_COPY(&(payload_data->daily_burn_rate), (payload + bytes_to_skip), bytes_to_skip, NVRAM_LONG);
            APPBASE_ChangeEndianLong(&(payload_data->daily_burn_rate), NVRAM_LONG);
            fields_to_update ^= DAILY_BURN_RATE_UPDATE_MASK;
        }
        else if (fields_to_update & PREVIOUS_RECHARGE_DATE_AMOUNT_UPDATE_MASK)
        {
            PAYLOAD_COPY(&(payload_data->previous_recharge_date), (payload + bytes_to_skip), bytes_to_skip, NVRAM_LONG);
            APPBASE_ChangeEndianLong(&(payload_data->previous_recharge_date), NVRAM_LONG);

            PAYLOAD_COPY(&(payload_data->previous_recharge_amount), (payload + bytes_to_skip), bytes_to_skip, NVRAM_LONG);
            APPBASE_ChangeEndianLong(&(payload_data->previous_recharge_amount), NVRAM_LONG);
            fields_to_update ^= PREVIOUS_RECHARGE_DATE_AMOUNT_UPDATE_MASK;
        }
        else if (fields_to_update & NEXT_RECHARGE_DATE_UPDATE_MASK)
        {
            PAYLOAD_COPY(&(payload_data->next_recharge_date), (payload + bytes_to_skip), bytes_to_skip, NVRAM_LONG);
            APPBASE_ChangeEndianLong(&(payload_data->next_recharge_date), NVRAM_LONG);
            fields_to_update ^= NEXT_RECHARGE_DATE_UPDATE_MASK;
        }
        else if (fields_to_update & MONTHLY_RENT_UPDATE_MASK)
        {
            PAYLOAD_COPY(&(payload_data->monthly_rent), (payload + bytes_to_skip), bytes_to_skip, NVRAM_LONG);
            APPBASE_ChangeEndianLong(&(payload_data->monthly_rent), NVRAM_LONG);
            fields_to_update ^= MONTHLY_RENT_UPDATE_MASK;
        }
    }

    /* After the above loop the expected values for fields_to_update is FIELD_TO_UPDATE_MASK_NONE
    * and bytes_to_skip should be equal to the payload length.
    * If not then, it means there has been an change in the EMM format/data.
    * Hence the below print is added to confirm the same.
    */
    EPGE_DBG(("ParseAccountBalancePayload fields_to_update = 0x%0x bytes_to_skip = %d",fields_to_update, bytes_to_skip));
}
#endif /* FEATURE_ACCOUNT_BALANCE */

static void UpdateCARegionBlockData(void)
{
    STATUS  status             = ERROR;
    UBYTE   region_block_count = 0;
    UBYTE   region_block_size  = 0;
    UBYTE   cnt                = 0;

    /*We are using the static array for region block, if size fo the region block
    size got from the below API exceeds defined array size then we are asserting*/
    status = APICaRegionGetProperties(&region_block_count,&region_block_size);
    if (status == OK && region_block_size <= CARD_PERSONAL_AREA_SIZE)
    {
        for (cnt = 0; cnt < region_block_count; cnt++)
        {
            switch(cnt)
            {
                case CARD_PERSONAL_AREA_A:
                {
                    status = ReadCARegionBlock(CARD_PERSONAL_AREA_A, f_region_a_data_block);
                    EPGE_DBG(("UpdateCARegionBlockData: ReadCARegionBlock status = %d", status));
                }
                break;

                case CARD_PERSONAL_AREA_B:
                {
                    status = ReadCARegionBlock(CARD_PERSONAL_AREA_B, f_region_b_data_block);
                    EPGE_DBG(("UpdateCARegionBlockData: ReadCARegionBlock status = %d", status));
                }
                break;

                case CARD_PERSONAL_AREA_C:
                {
                    status = ReadCARegionBlock(CARD_PERSONAL_AREA_C, f_region_c_data_block);
                    EPGE_DBG(("UpdateCARegionBlockData: ReadCARegionBlock status = %d", status));
                }
                break;

                case CARD_PERSONAL_AREA_D:
                {
                    status = ReadCARegionBlock(CARD_PERSONAL_AREA_D, f_region_d_data_block);
                    EPGE_DBG(("UpdateCARegionBlockData: ReadCARegionBlock status = %d", status));
                }

                default:
                {
                    status = OK;
                    EPGE_DBG(("UpdateCARegionBlockData: unused area= %d", status));
                }
                break;
            }
        }
    }
#ifdef _DEBUG
    else if (region_block_size > CARD_PERSONAL_AREA_SIZE)
    {
        assert(0);
    }
#endif
}


/* Will resets the CSB, update the NVRAM with next reset date & triggers the timer for next reset date.
 This is called during bootup or when the reset timer expires */
static STATUS ResetCSBAndUpdateNvram(void)
{
    STATUS status = ERROR;
    NDS_TIME nds_time = {0};
    STORAGE_PPV_CONFIGURATION ppv_config = {0};

    /* This call will fail on bootup as Price table would not have been accquired by that time
    On the next try after timer expires this call will be a success*/
    status = ENGAPIStorageResetCSB();
    EPGE_DBG(("ResetCSBAndUpdateNvram:ENGAPIStorageResetCSB: status: %d", status));

    /* If reset is success, need to update the NVRAM with next reset date and trigger a
    timer for next reset time*/
    if (status == OK)
    {
        status = STORAGE_GetPPVConfiguration(&ppv_config);
        EPGE_DBG(("ResetCSBAndUpdateNvram: STORAGE_GetPPVConfiguration: "
                    "status[%d]", status));

        if(status == OK)
        {
           status = GetCSBNextResetDate(&ppv_config.next_csb_reset_date);

           if (status == OK)
           {
              status = STORAGE_PutPPVConfiguration(&ppv_config);
              EPGE_DBG(("ResetCSBAndUpdateNvram: STORAGE_PutPPVConfiguration: status %d "
                          "reset_date:%d", status, ppv_config.next_csb_reset_date));

              if (status == OK)
              {
                  TIMEUTIL_GetUtcNdsCurrentTime(&nds_time);

                  /* Starting the timer for next reset date */
                  StartCSBResetTimer(
                    (ppv_config.next_csb_reset_date - nds_time.mjd) * NUM_SECONDS_IN_A_DAY);
              }
           }
        }
    }
    if (status != OK)
    {
        EPGE_DBG(("VIDEOGUARD_ResetCSBAndUpdateNvram: reset failed triggering timer for reset"));
        /* Since reset failed, EPGE will try to reset the CSB every 10 minutes till reset is success */
        StartCSBResetTimer(NEXT_CSB_RESET_RETRY_DURATION);
    }

    return status;
}

/* Gets the time and reset date for next CSB reset */
static STATUS GetCSBNextResetDate(_out_ USHORT *next_csb_reset_date)
{
    STATUS status = ERROR;
    USHORT reset_freq = 0;
    ANSI_TIME ansi_tm = {0};
    ULONG utc_date = 0;

    /* Getting the reset frequency */
    reset_freq = CLIENT_GetCSBResetFrequency();

    status = ENGAPIAppBaseGetCurrentUTCTimeAsLong(&utc_date);
    EPGE_DBG(("GetCSBNextResetDate:ENGAPIAppBaseGetCurrentUTCTimeAsLong status:%d "
            "utc_date:%d", status, utc_date));

    status |= ENGAPIAppBaseConvertAnsiTimeToAnsiTM(utc_date, &ansi_tm);
    EPGE_DBG(("GetCSBNextResetDate:ENGAPIAppBaseConvertAnsiTimeToAnsiTM status = %d",status));

    if (status == OK)
    {
        ansi_tm.tm_year += (ansi_tm.tm_mon + reset_freq) / NUMBER_OF_MONTHS_IN_YEAR;
        ansi_tm.tm_mon = (ansi_tm.tm_mon + reset_freq) % NUMBER_OF_MONTHS_IN_YEAR;

        /* 1st of a month reset will happen */
        ansi_tm.tm_mday = 1;

       APPBASE_YMDToModJulienDate(next_csb_reset_date, ansi_tm.tm_year,
           ansi_tm.tm_mon, ansi_tm.tm_mday);
    }

    EPGE_DBG(("GetCSBNextResetDate: Return status: %u ",status));

    return status;
}

/* Callback function, this will be called when CSB reset timer expires */
static STATUS CSBResetTimerCallback(_out_ TIMEUTIL_TIMER *tm)
{
    ResetCSBAndUpdateNvram();
    EPGE_DBG(("CSBResetTimerCallback: Timer Reached"));

    return OK;
}

/* Sets the timer for next CSB reset */
static STATUS StartCSBResetTimer(_in_ ULONG time_duration)
{
     STATUS status = ERROR;

     EPGE_DBG(("CSBResetTimer: time_duration: %d", time_duration));

     /* clears the existing timer before starting new timer*/
     TIMEUTIL_ClearTimer(&f_csb_reset_timer_info);

     f_csb_reset_timer_info.delay = time_duration;
     f_csb_reset_timer_info.timer_proc = CSBResetTimerCallback;
     f_csb_reset_timer_info.userdata = NULL;
     status = TIMEUTIL_SetTimer(&f_csb_reset_timer_info);

     EPGE_DBG(("CSBResetTimer: Return status: %u", status));

     return status;
}

#ifdef FEATURE_ENABLE_HEP_SUPPORT

void ENGAPIVideoguardRegrHEPAuthorizationUpdateHandler(_in_ PurchaseHEPAuthorizationUpdateHandler handler)
        {
    EPGE_ENTRY_DBG(("ENGAPIVideoguardRegrHEPAuthorizationUpdateHandler Entry"));
    EPGE_DBG(("ENGAPIVideoguardRegrHEPAuthorizationUpdateHandler: Input: Handler Address = 0x%x", handler));
    NotifyHepAuthorizationUpdateHandler = handler;
    EPGE_EXIT_DBG(("ENGAPIVideoguardRegrHEPAuthorizationUpdateHandler Exit"));
    }

static STATUS HandleAuthorizationResponseEvent(_in_ void *payload)
{
    STATUS status = ERROR;
    BOOLEAN found_match = FALSE;
    PL_AUTHORIZATION_RESPONSE *response_payload = (PL_AUTHORIZATION_RESPONSE*)payload;

    if (response_payload != NULL)
    {
        found_match = Purchase_IsAuthorizationRequestTagMatches(response_payload->request_tag);
        /* Post the notification to EPG both in error_status OK as well NOT OK case (error case) */
        if ((NotifyHepAuthorizationUpdateHandler != NULL) && (found_match == TRUE))
        {
            NotifyHepAuthorizationUpdateHandler((ULONG)response_payload->request_tag,
                                     response_payload->error_status, response_payload->num_of_results);
              status = OK;
        }

       /*
        * APICasmDestoryAuthorizationStatus() will be triggered only in the positive scenario. So, calling destory
        * here by considering all other nagative scenarios, to avoid unnecssary memory overflow in HEPC.
        */
        if ((found_match == FALSE) || (response_payload->error_status != CASM_REQUEST_STATUS_OK)
                ||((status == ERROR) && (NotifyHepAuthorizationUpdateHandler == NULL)))
      {
              /* (found_match == FALSE) means, we got CB notification for the previous request. not for current
               *request. since as of now, we are supporting only one instance.(recent most request)
               *ignore the response of all other old request and wait to receive response CB recent most one
               */
              status |= ENGAPIPurchaseDestoryAuthorizationResponse(response_payload->request_tag);
      }
    }

    EPGE_DBG(("Engine: HandleAuthorizationResponseEvent response_payload->error_status = %u return_status = %u"
                            , response_payload->error_status, status));

    return status;
}

#endif /*FEATURE_ENABLE_HEP_SUPPORT*/

/* Updating videoguard cache data to LPS for doing booking which requires as prechecks */
static void SetVideguardDataToLPS(void)
{
    LPS_CONFIG_VIDEOGUARD_DATA vg_data = {0};

    VIDEOGUARD_GetCASystemStatus((VIDEOGUARD_CARD_ERR_STATE *)&vg_data.card_err);
    vg_data.card_status = f_current_videguard_ca_data.card_status.card_status;
    vg_data.is_xtv_support = f_xtv_support;

    XTVCONTROL_SetLPSConfigParams(LPS_CONFIG_PARAM_VIDEOGUARD_DATA, (void *) &vg_data);
}

#ifdef FEATURE_GENIE_SUPPORT
void VIDEOGUARD_SetSmartCardIDForGenieSimulation(_in_ ULONG card_id)
{
    EPGE_DBG(("GENIE_VIDEOGUARD_SetSmartCardID, card_id:[%ul]", card_id));
    f_current_videguard_ca_data.card_config_ex.card_config.card_config_type1.card_id = card_id;
}
#endif /* FEATURE_GENIE_SUPPORT */

#ifdef FEATURE_DYNAMIC_CHANNEL_LISTING_USING_BOUQUET


static USHORT ComputeBouquetIDbasedOnOffsetAndBaseValue( _in_ USHORT bouquet_id )
{
    USHORT          bouquet_client_offset   = 0;
    USHORT          new_bouquet             = 0;

    EPGE_DBG(("Input  bouquet_id = 0x%x", bouquet_id));

    bouquet_client_offset = CLIENT_BouquetOffset();
    EPGE_DBG(("ComputeBouquetIDbasedOnOffsetAndBaseValue: CLIENT_BouquetOffset() returned = 0x%x", bouquet_client_offset));

    if(bouquet_client_offset != 0)
    {
        new_bouquet = CLIENT_BouquetBaseValue();
        EPGE_DBG(("ComputeBouquetIDbasedOnOffsetAndBaseValue: CLIENT_BouquetBaseValue() returned = 0x%x", new_bouquet));
        new_bouquet += (bouquet_id & bouquet_client_offset);
    }
    else
    {
        new_bouquet = bouquet_id;
    }
    EPGE_DBG(("ComputeBouquetIDbasedOnOffsetAndBaseValue: Modified  bouquet_id = 0x%x", new_bouquet));
    return new_bouquet;

}

static BOOLEAN IsApplicationBouquetNeedToProcess(void)
{
    USHORT    input_card_bouquet_id = 0;
    USHORT    output_card_bouquet_id = 0;
    BOOLEAN   process_bouquet=TRUE;

    input_card_bouquet_id = f_current_videguard_ca_data.ca_system_config.si_filtering;
    output_card_bouquet_id = ComputeBouquetIDbasedOnOffsetAndBaseValue(input_card_bouquet_id);

    if ((output_card_bouquet_id != CLIENT_GetDefaultCardBouquetID()) && (output_card_bouquet_id != 0))
    {
        process_bouquet=FALSE;
    }
    return process_bouquet;
}

static STATUS HandleSCBouquetUpdate(_in_ USHORT bouquet_id)
{
    STATUS status = OK;
    NVRAM_GENERAL_SETTINGS  nvramData = {0};
    COUNTRY_CODE country_code = {0};
    UBYTE region_id = INVALID_REGION_ID;
    USHORT country_based_bat_id = 0;
    BOOLEAN enable_bouquet = FALSE;

    EPGE_DBG(("HandleSCBouquetUpdate: Input  bouquet_id = 0x%x",bouquet_id));
    bouquet_id = ComputeBouquetIDbasedOnOffsetAndBaseValue(bouquet_id);
    EPGE_DBG(("HandleSCBouquetUpdate: bouquet_id After ComputeBouquetIDbasedOnOffsetAndBaseValue = 0x%x",bouquet_id));

    if ((bouquet_id != CLIENT_GetDefaultCardBouquetID()) && (bouquet_id != f_active_bouquet_ids[0]))
    {
        enable_bouquet = TRUE;
    }
    /*IF boquet call back from SC comes with default bouquet before application has set with Engine and
    no need to get country code for this time. Hence checking f_active_bouquet_ids with INVALID_BOUQUET_ID*/
    else if((f_active_bouquet_ids[0] != INVALID_BOUQUET_ID) && (bouquet_id == CLIENT_GetDefaultCardBouquetID()))
    {
        if (OK == ENGAPIVideoguardGetCountryAndRegion(&country_code, &region_id))
        {
            if (OK == CLIENT_GetBouquetIDFromCountryCode(country_code, &country_based_bat_id))
            {
                /*Check whether bouquet id is already set or not*/
                if (f_active_bouquet_ids[0] != country_based_bat_id)
                {
                    enable_bouquet = TRUE;
                    bouquet_id = country_based_bat_id;
                }
            }
        }
    }

    if (enable_bouquet)
    {
        status = VIDEOGUARD_EnableBouquet(bouquet_id, TRUE);
        EPGE_DBG(("HandleSCBouquetUpdate: VIDEOGUARD_EnableBouquet returned. status = %d", status));
        StoreBouquetId(bouquet_id);
    }
    return status;
}

/*For Dynamic channel listing through bouquet  and when application is setting bouquet id based on courtry and
CLIENT_IsOverrideCardRegionID is false then we need to get country code to save it NVRAM as country code is
required when it resets back to default bouquet*/
static void GetCountryFromBouquetIdAndStoreInNvram(_in_ USHORT bouquet_id)
{
    COUNTRY_CODE country_code = {0};
    NVRAM_REGION_INFO region_info = {0,0,{{0}}};
    STATUS status = ERROR;

    status = CLIENT_GetCountryCodeFromBouquetID( bouquet_id, &country_code);
    if (status == OK)
    {
        region_info.region_id = INVALID_REGION_ID;
        region_info.country_code = country_code;
        EPGE_DBG(("GetCountryFromBouquetIdAndStoreInNvram: Calling STORAGE_PutRegionInfo with country_code =%s",country_code.country));
        status = STORAGE_PutRegionInfo(&region_info);
    }
}
#endif

#if (defined FEATURE_IP_CMDC_CLIENT && defined SELECT_CMDC_HOST_USING_CA_SERVICE)
void VIDEOGUARD_HandleCMDCHostHeaderOverride(void)
{
    STATUS status = ERROR;
    SYSTEM_STATUS sys_status = CMDC_API_STATUS_OK;
    USHORT ca_service_id = 0;
    USHORT num_dev_prop = 0;
    UBYTE *cmdc_host_hdr = NULL;
    UBYTE *hep_host_hdr = NULL;
    CMDC_API_DeviceInfo_t device_info = {0};
    SYSTEMSTRING_Handle host_name = NULL;
    SUBSCRIPTION_STATUS subscription_status  = CA_INVALID_SUBSCRIPTION;
    static int prev_subscription_status = -1;

    /* Get Service used to idntify which CMDC  and HEP server to use  if service is not set then action is ignored*/
    status = CLIENT_GetCAServiceIDForHostSelection(&ca_service_id);
    EPGE_DBG(("HandleCMDCHostHeaderOverride: CLIENT_GetCAServiceIDForHostSelection() returned ca_service_id [%d]", ca_service_id));

    if(OK == status)
    {
        /* Get CA Service status from smart card to decide which CMDC/HEP server to use */
        status = ENGAPIVideoguardGetCASubscriptionStatus(ca_service_id, &subscription_status);

        if (OK == status)
        {

            EPGE_DBG(("HandleCMDCHostHeaderOverride: subscription_status of CA_Svc_ID %d is [%d], prev_subscription_status [%d]",
                    ca_service_id, subscription_status, prev_subscription_status));

            /* If status is different from what was earlier set perform change*/
            if(subscription_status != prev_subscription_status)
            {
                switch (subscription_status)
                {
                    case CA_INVALID_SUBSCRIPTION:
                        status = CLIENT_GetCMDCHostHeader(&cmdc_host_hdr, 0);
                        EPGE_DBG(("HandleCMDCHostHeaderOverride: CLIENT_GetCMDCHostHeader(0) returned status [%d], cmdc_host_hdr [%s]",
                            status, (cmdc_host_hdr == NULL)? "NULL STRING" : cmdc_host_hdr));
                        hep_host_hdr = NULL; /* Reset HEP Host Header to default.*/
                        break;

                    case CA_VALID_SUBSCRIPTION:
                        status = CLIENT_GetCMDCHostHeader(&cmdc_host_hdr, 1);
                        EPGE_DBG(("HandleCMDCHostHeaderOverride: CLIENT_GetCMDCHostHeader(1) returned status [%d], cmdc_host_hdr [%s]",
                            status, (cmdc_host_hdr == NULL)? "NULL STRING" : cmdc_host_hdr));
                        status = CLIENT_GetHEPHostHeader(&hep_host_hdr);
                        EPGE_DBG(("HandleCMDCHostHeaderOverride: CLIENT_GetHEPHostHeader() returned status [%d], hep_host_hdr [%s]",
                            status, (hep_host_hdr == NULL)? "NULL STRING" : hep_host_hdr));
                        break;
                }

                if(cmdc_host_hdr != NULL)
                {
                    num_dev_prop = 1;
                    device_info.cmdc_device_property_id = CMDC_API_DEVICE_PROPERTY_S_HOST_HTTP_HEADER;
                    device_info.num_of_device_property_values = 1;

                    status = ENGAPICmcUtilCreateSystemString(cmdc_host_hdr, (UBYTE *)"eng", strlen((char *)cmdc_host_hdr), &host_name);
                    device_info.cmdc_device_property_value.str_handles = &host_name;

                    if (status  == OK)
                    {
                        sys_status = CMDC_API_PB_SetDeviceInfo(num_dev_prop, &device_info);
                        SYSTEMSTRING_Destroy(host_name);
                    }
                    EPGE_DBG(("HandleCMDCHostHeaderOverride: CMDC_API_PB_SetDeviceInfo() sys_status [%u]",sys_status));

                    /* Update HEP Host Header. When called with NULL, it would reset to default internally. */
                    EPGE_DBG(("HandleCMDCHostHeaderOverride: APICaSetHEPHostHeader() is called with [0x%x]", hep_host_hdr));
                    APICaSetHEPHostHeader(hep_host_hdr);
                }
            }
            prev_subscription_status = subscription_status;
        }
    }
}

/* Sets the timer for next CA Service Validation  */
static STATUS StartCASeviceCheckTimer(_in_ ULONG time_duration)
{
     STATUS status = ERROR;
     USHORT ca_service_id = 0;

    status = CLIENT_GetCAServiceIDForHostSelection(&ca_service_id);

    if(status == OK)
    {
         EPGE_DBG(("StartCASeviceCheckTimer: time_duration: %d", time_duration));

         /* clears the existing timer before starting new timer*/
         TIMEUTIL_ClearTimer(&f_periodic_CA_service_check );

         f_periodic_CA_service_check .delay = time_duration;
         f_periodic_CA_service_check .timer_proc = CAServiceCheckCallback;
         f_periodic_CA_service_check .userdata = NULL;
         status = TIMEUTIL_SetTimer(&f_periodic_CA_service_check );

         EPGE_DBG(("StartCASeviceCheckTimer: Return status: %u", status));
     }
     return status;
}

/* Clear the timer for next CA Service Validation  */
static void ClearCASeviceCheckTimer(void)
{

     EPGE_DBG(("ClearCASeviceCheckTimer"));

     /* clears the existing timer before starting new timer*/
     TIMEUTIL_ClearTimer(&f_periodic_CA_service_check );
     EPGE_DBG(("ClearCASeviceCheckTimer"));

     return ;
}

/* Callback function, this will be called when CA Service check timer trigger */
static STATUS CAServiceCheckCallback(_out_ TIMEUTIL_TIMER *tm)
{
    EPGE_DBG(("CSBResetTimerCallback: Timer Reached"));

    VIDEOGUARD_HandleCMDCHostHeaderOverride();
    StartCASeviceCheckTimer(CA_SERVICE_MONITOR_DELAY);

    return OK;
}

#endif /* FEATURE_IP_CMDC_CLIENT && SELECT_CMDC_HOST_USING_CA_SERVICE */

static STATUS HandleMWParentalRating(_in_ PL_MW_PARENTAL_RATING_INFO *payload)
{
    LOCATOR locator = {0};
    USHORT context_index = 0;
    CONTEXT_ID context_id = CONTEXT_ID_INVALID;
    STATUS status = ERROR;
    XSTATUS xstatus = XSTATUS_ERROR;
    PL_PARENTAL_EVENT parental_payload = {(PARENTAL_EVENT)0,{0}};

    if (payload == NULL)
    {
        EPGE_ERROR_DBG(("HandleMWParentalRating: Payload is null"));
        return status;
    }

    status = APIGetContextIDbyXConnection(payload->xconnection, &context_id);
    EPGE_DBG(("HandleMWParentalRating: xconn [%d] context id [%d]",
        payload->xconnection, context_id));
    if (status == OK)
    {
        xstatus = ENGAPIStreamStateGetCurrentDecoderLocatorEx(context_id, &locator);
        status = GetIndexFromContextID((CONTEXT_ID)(ULONG)context_id, &context_index);
        if ((status == OK) && (xstatus == XSTATUS_OK))
        {
            f_current_videguard_ca_data.context_ca_data[context_index].parental_rating = payload->parental_rating;
            parental_payload.private_data = (TAG)(ULONG)context_id;

            parental_payload.event = PARENTAL_EVENT_MW_PARENTAL_RATING;
            parental_payload.evt_ref = locator;
            parental_payload.force = TRUE;

            EPGE_DBG(("HandleMWParentalRating: Posting Event to Parenatal module [%d] ",
                payload->parental_rating));
            VIDEOGUARD_HandleParentalRatingEvent (&parental_payload);
        }
        else
        {
            EPGE_ERROR_DBG(("HandleMWParentalRating: xstatus %d payload rating status [%d]",
            xstatus, status));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("HandleMWParentalRating: Notified event is not for valid context "
        "Notified context [%d] ", context_id));
    }

     EPGE_DBG(("HandleMWParentalRating: Exit status %d ", status));
     return status;
}

static GCA_STATUS VerifyUserPassword(_in_ UBYTE user_id,
                                     _in_ UBYTE *password_data,
                                     _in_ UBYTE password_length)
{
    GCA_STATUS gca_status = GCA_ACTION_FAILED ;
    PINCODEOVERLAY pincode = {0};
    STATUS status = ERROR;

    if (CLIENT_AreUserRestrictionsManagedByMW() == FALSE)
    {
        pincode.pincode_as_ulong = (ULONG)atol((const char *)password_data);
        pincode.pincode_as_ulong = (ULONG)GET_32BIGEND((UBYTE *)pincode.pincode_as_byte_array);

        gca_status = APICaUserVerifyPassword(user_id, pincode.pincode_as_byte_array, password_length);
    }
    else
    {
        status = PINMAN_VerifySecondaryPin( password_data, password_length, GENERIC_PIN_TYPE_NV_1);

        if (OK == status)
        {
            gca_status = GCA_OK;
        }
        else if (PINMAN_STATUS_WRONG_PIN == status)
        {
            gca_status = GCA_INVALID_PASSWORD;
        }
    }

    EPGE_DBG(("VerifyUserPassword  gca_status [%d]", gca_status));
    return gca_status;
}

static void HandleDRMParentalProblem(_in_ USHORT context_index, _in_ LOCATOR *curr_locator)
{
    STATUS status = ERROR;
    UBYTE restriction = CA_USER_RESTRICTIONS_DISABLED ;
    PL_PARENTAL_EVENT parental_payload = {(PARENTAL_EVENT)0,{0}};
    CONTEXT_CA_DATA *context_data = NULL;

    context_data = &f_current_videguard_ca_data.context_ca_data[context_index];

    f_last_notified_PR_problem_comp_type = APP_CT_ALL;
    if (PARENTAL_IsParentalViewingProblem() == TRUE)
    {
        /* Set the component viewing problem again, in case CASM has cleared it.*/
        context_data->ca_component_viewing_status.comp_viewing_problem.drm[VIEWING_PROBLEM_WORD_0][f_last_notified_PR_problem_comp_type] |=
            EPGE_CADRM_MSG_PARENTAL_RATING_EXCEED;
        context_data->cadrm_viewing_status.viewing_problem_drm[VIEWING_PROBLEM_WORD_0] |= EPGE_CADRM_MSG_PARENTAL_RATING_EXCEED;
    }

    /* checking only the first word of viewing problem as PR is in 1st word */
    if (context_data->cadrm_viewing_status.viewing_problem_drm[VIEWING_PROBLEM_WORD_0] & EPGE_CADRM_MSG_PARENTAL_RATING_EXCEED)
    {
        parental_payload.private_data = (TAG)(ULONG)f_current_videguard_ca_data.context_ca_data[context_index].context_id;

        parental_payload.event = PARENTAL_EVENT_RATING_PROBLEM;
        parental_payload.evt_ref = *curr_locator;
        VIDEOGUARD_HandleParentalRatingEvent (&parental_payload);
    }

    status = PARENTAL_GetUserRetriction(&restriction);
    EPGE_DBG(("HandleDRMParentalProblem: PARENTAL_GetUserRetriction Status = %d, Restrictions = %d", status, restriction));
    if ((status == OK) && (restriction == CA_USER_RESTRICTIONS_DISABLED))
    {
        context_data->cadrm_viewing_status.viewing_problem_drm[VIEWING_PROBLEM_WORD_0] &= ~( EPGE_CADRM_MSG_PARENTAL_RATING_EXCEED);
        context_data->ca_component_viewing_status.comp_viewing_problem.drm[VIEWING_PROBLEM_WORD_0][f_last_notified_PR_problem_comp_type] &=\
            ~(EPGE_CADRM_MSG_PARENTAL_RATING_EXCEED);
    }
}

#if (defined FEATURE_MEDIA_GATEWAY_CLIENT || defined FEATURE_PVR_WITH_DRM)
static void ProcessCAProblemInDRMLicenceStatus(_in_out_ CONTEXT_CA_DATA *context_data)
{
    ULONG drm_ca_problem = 0;

    if (context_data->cadrm_viewing_status.viewing_problem_drm[0] & EPGE_CADRM_MSG_CA_ERROR)
    {
        if (OK == MapCAProblemToDRMExtendedProblem(context_data->cadrm_viewing_status.viewing_problem_ca[0], &drm_ca_problem))
        {
            context_data->cadrm_viewing_status.viewing_problem_drm[VIEWING_PROBLEM_WORD_0] |= drm_ca_problem;
            context_data->ca_component_viewing_status.comp_viewing_problem.drm[VIEWING_PROBLEM_WORD_0][APP_CT_ALL] |=\
                (drm_ca_problem);
            context_data->cadrm_viewing_status.viewing_problem_drm[VIEWING_PROBLEM_WORD_0] &= ~( EPGE_CADRM_MSG_CA_ERROR);
            context_data->ca_component_viewing_status.comp_viewing_problem.drm[VIEWING_PROBLEM_WORD_0][APP_CT_ALL] &=\
                ~(EPGE_CADRM_MSG_CA_ERROR);
        }
        context_data->cadrm_viewing_status.viewing_problem_ca[VIEWING_PROBLEM_WORD_0] = 0;
    }
}

static STATUS MapCAProblemToDRMExtendedProblem(_in_ ULONG ca_viewing_problem, _out_ ULONG *drm_viewing_problem)
{
    STATUS status = OK;

    if(ca_viewing_problem & CA_PROBLEM_SERVICE_NOT_AUTHORISED_MASK )
    {
        *drm_viewing_problem |= EPGE_CADRM_MSG_SERVICE_NOT_AUTHORISED;
    }
    else
    {
        status = ERROR;
    }

    EPGE_DBG(("MapCAProblemToDRMExtendedProblem status %d ca_viewing_problem = %d ,drm_viewing_problem = %d ",
               status, ca_viewing_problem, *drm_viewing_problem));
    return status;
}
#endif /*(defined FEATURE_MEDIA_GATEWAY_CLIENT || defined FEATURE_PVR_WITH_DRM)*/

static void StoreBouquetId(_in_ USHORT bouquet_id)
{
    STATUS                  status      = ERROR;
    NVRAM_GENERAL_SETTINGS  nvramData   =   {0};

    status = STORAGE_GetGeneralSettings(&nvramData);
    if(OK == status)
    {
        if(nvramData.bouquet_id != bouquet_id)
        {
            nvramData.bouquet_id = bouquet_id;
            status = STORAGE_PutGeneralSettings(&nvramData);
            if (status != OK)
            {
                EPGE_ERROR_DBG(("StoreBouquetId:STORAGE_PutGeneralSettings: NVRAM write failed"));
            }
        }
    }
    else
    {
        EPGE_ERROR_DBG(("StoreBouquetId:STORAGE_GetGeneralSettings: NVRAM read failed"));
    }
}

#ifdef FEATURE_IP_CMDC_CLIENT
static void SetSTBProperties(void)
{
    STATUS status = NOT_OK;
    DIAGNOSTICS_HARDWARE hardware_diagnostics = {0};
    DIAGNOSTICS_VERSION version = {0};
    UBYTE *stb_version = NULL;
    UBYTE temp_buf[LENGTH_OF_STB_INFO_BUFFER] = {0};

    if ( OK == ENGAPIDiagnosticsGetHardwareDiagnostics(&hardware_diagnostics))
    {
        if ( OK == APPBASE_Itoa(hardware_diagnostics.serialNumber,&temp_buf,DECIMAL_BASE) )
        {
            status = SetDeviceInfoWithCMDC(temp_buf,CMDC_API_DEVICE_PROPERTY_S_STB_ID);
            EPGE_DBG(("SetSTBProperties() :: CMDC_API_DEVICE_PROPERTY_S_STB_ID %d",status));
        }

        if ( OK == APPBASE_Itoa(hardware_diagnostics.STBModel,&temp_buf,DECIMAL_BASE) )
        {
            status = SetDeviceInfoWithCMDC(temp_buf,CMDC_API_DEVICE_PROPERTY_S_STB_MODEL);
            EPGE_DBG(("SetSTBProperties() :: CMDC_API_DEVICE_PROPERTY_S_STB_MODEL %d",status));
        }
    }

    stb_version = GetReceiverSwVersion();

    if(NULL != stb_version)
    {
        status = DIAGNOSTICS_GetVersionFromString(stb_version,&version);
        if(OK == status)
        {
            status = SetDeviceInfoWithCMDC(version.id,CMDC_API_DEVICE_PROPERTY_S_STB_VERSION);
            EPGE_DBG(("SetSTBProperties() :: PROPERTY_FOR_TAGING_STBVERSION %d",status));
        }
    }
}

static void SetSmartCardIDWithCMDC(_in_ ULONG card_id)
{
    STATUS status = ERROR;
    UBYTE card_info[MAX_CARD_ID_LEN] = {0};

    if( OK == APPBASE_Itoa(card_id,&card_info,DECIMAL_BASE))
    {
        status = SetDeviceInfoWithCMDC(card_info,CMDC_API_DEVICE_PROPERTY_S_STB_SMART_CARD_ID);
        EPGE_DBG(("SetSmartCardIDWithCMDC() CMDC_API_DEVICE_PROPERTY_S_STB_SMART_CARD_ID :: %d",status));
    }
}

static STATUS SetDeviceInfoWithCMDC(_in_ UBYTE *device_data,_in_ CMDC_API_DeviceProperty_t device_property)
{
    STATUS status = NOT_OK;
    CMDC_API_DeviceInfo_t device_info = {0};
    USHORT num_dev_prop = 0;
    SYSTEMSTRING_Handle info = NULL;
    SYSTEM_STATUS sys_status = CMDC_API_STATUS_FAILED;

    device_info.cmdc_device_property_id = device_property;
    status = ENGAPICmcUtilCreateSystemString(device_data, (UBYTE *)"eng", strlen((char *)device_data), &info);
    device_info.cmdc_device_property_value.str_handles = &info;
    device_info.num_of_device_property_values = 1;

    if (OK  == status)
    {
        num_dev_prop = 1;
        sys_status = CMDC_API_PB_SetDeviceInfo(num_dev_prop, &device_info);
        SYSTEMSTRING_Destroy(info);
    }
    EPGE_DBG(("SetDeviceInfoWithCMDC() sys_status [%d] && stuatus [%d]",sys_status,status));
    return status;
}
#endif

#ifdef ENABLED_WATER_MARKING_SUPPORT
static void UpdateLastWatermarkEvent(_in_ ULONG wm_api, _in_ ULONG wm_error)
{
    f_last_watermark_event.wm_api = wm_api;
    f_last_watermark_event.wm_err = wm_error;
}

/*Handle the failed watermark API error status and notify to EPG*/
static STATUS HandleWatermarkErrorStatus(_in_ WM_PL_CIVOL_ERROR *payload)
{
    STATUS            status   = OK;
    static ULONG      wm_api   = 0; /* this variables made as static To hold the earlier NG API and Error values*/
    static ULONG      wm_error = 0; /* Have to post old and new error values to Application*/

    EPGE_DBG(("HandleWatermarkErrorStatus: Input  payload->wm_api = 0x%x payload->wm_err = 0x%x",payload->wm_api,payload->wm_err));

    wm_api = wm_api | payload->wm_api;
    wm_error = wm_error | payload->wm_err;
    if(ENGAPIStatesGetApplicationType() == A_ITV)
    {
        UpdateLastWatermarkEvent(wm_api,wm_error);
        ENGAPIAppStateSetLastITVExitEvent(AP_EV_ITV_WATERMARK_EVENT_RECEIVED);
        ApplicationExitInteractive();
    }
    else if (f_NotifyWatermarkHandler != NULL)
    {
        EPGE_DBG(("HandleWatermarkErrorStatus  [Notifying wm_api =0x%X  wm_error = 0x%X]",wm_api,wm_error));
        f_NotifyWatermarkHandler(wm_api,wm_error);
    }
    else
    {
        EPGE_DBG(("HandleWatermarkErrorStatus: f_NotifyWatermarkHandler is NULL"));
        status = NOT_OK;
    }

    EPGE_DBG(("HandleWatermarkErrorStatus, return status = %d", status));
    return status;
}
#endif/* ENABLED_WATER_MARKING_SUPPORT */

#ifdef ENABLE_FP_MONITORING
/*******************************************************************************
 * Function     : HandleCAStatus_CA_OVERT_FINGER_PRINT_DISPLAY_STATUS
 * Description  : Handles the EV_CA_OVERT_FINGER_PRINT_DISPLAY_STATUS event.
 *                When FP_RECEIVED is indicated, restarts the FP monitor timer.
 * Parameters   : _in_ fp_msg - pointer to PL_CA_FP_MSG containing FP status
 * Returns      : OK on success, ERROR otherwise
 *******************************************************************************/
static STATUS HandleCAStatus_CA_OVERT_FINGER_PRINT_DISPLAY_STATUS(_in_ PL_CA_FP_MSG *fp_msg)
{
    STATUS status = ERROR;

    if (fp_msg == NULL)
    {
        return ERROR;
    }

    EPGE_DBG(("HandleCAStatus_CA_OVERT_FINGER_PRINT_DISPLAY_STATUS: x=%d y=%d width=%d height=%d fp_display_status=%d",
              fp_msg->x, fp_msg->y, fp_msg->width, fp_msg->height, fp_msg->fp_display_status));

    if (fp_msg->fp_display_status == FP_RECEIVED)
    {
        /* Handle overt FP received event */
        status = FPMONITOR_HandleEvent(FP_MONITOR_EVENT_OVERT_FP_RECEIVED, NULL);
    }

    return status;
}
#endif /* ENABLE_FP_MONITORING */

STATUS ENGAPIVideoguardGetCASubscriptionMonitoringStatus(SUBSCRIPTION_STATUS *subscription_status)
{
    STATUS              status    = NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIVideoguardGetCASubscriptionMonitoringStatus"));

    if(NULL != subscription_status)
    {
        status = APICaGetCaSubscriptionMonitoringStatus(subscription_status);

        EPGE_DBG(("APICaGetCaSubscriptionMonitoringStatus returned status[%u] [%s]",
            status, (*subscription_status == CA_VALID_SUBSCRIPTION) ? "CA_VALID_SUBSCRIPTION" : "CA_INVALID_SUBSCRIPTION"));
    }

    EPGE_EXIT_DBG(("ENGAPIVideoguardGetCASubscriptionMonitoringStatus"));
    return status;
}

STATUS ENGAPIVideoguardSetWhitelistedFTAServices(DVB_EVENT_REF* event_ref, UBYTE no_of_services)
{
    STATUS              status    = NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIVideoguardSetWhitelistedFTAServices"));

    if((NULL != event_ref) && (0 != no_of_services))
    {
        status = APICaControlClearModePermissionEx(CA_ALLOW_SELECTIVE_SERVICE_VIEWING, event_ref, no_of_services);

        EPGE_DBG(("APICaControlClearModePermissionEx returned status:%u, no_of_services:%u", status, no_of_services));
    }

    EPGE_EXIT_DBG(("ENGAPIVideoguardSetWhitelistedFTAServices"));
    return status;
}

#ifdef FEATURE_MEDIA_GATEWAY
static void UpdateHorizontalStreamingSessionVal(void)
{
    UBYTE   region_block_index   = 255;
    UBYTE   *region_data_block   = NULL;
    UBYTE   no_horizontal_streaming_session_val = 0;
    USHORT  which_bit            = 0;
    STATUS  status               = NOT_OK;
    USHORT  region_bit_location  = 0;
    static UBYTE no_horizontal_streaming_session_val_prev = 255;

    EPGE_ENTRY_DBG(("UpdateHorizontalStreamingSessionVal"));

    status= CLIENT_GetPersonalAreaForHorizontalStreamingSession(&region_block_index, &region_bit_location);
    EPGE_DBG(("CLIENT_GetPersonalAreaForHorizontalStreamingSession returned status:%d", status));
    if(status == OK)
    {
        EPGE_DBG(("region_block_index :%d region_bit_location: %d", region_block_index, region_bit_location));
        if(region_block_index == CARD_PERSONAL_AREA_B)
        {
            if(region_bit_location > 112)
            {
                region_bit_location = (USHORT)(region_bit_location - 112);
            }
        }
        status = VIDEOGUARD_GetCARegionData(region_block_index, &region_data_block);
        EPGE_DBG(("VIDEOGUARD_GetCARegionData returned status:%d", status));
        if(status == OK)
        {
            no_horizontal_streaming_session_val = region_data_block[region_bit_location / NO_BITS_IN_BYTE];
            EPGE_DBG(("region_data_block:%d[0x%X]", (region_bit_location / NO_BITS_IN_BYTE), region_data_block[region_bit_location / NO_BITS_IN_BYTE]));
            which_bit = (USHORT) ((region_bit_location % NO_BITS_IN_BYTE) - 1);
            no_horizontal_streaming_session_val = (UBYTE)(((no_horizontal_streaming_session_val & (0x03 << which_bit))) >> which_bit);
            /* Requirement is opposite to the MSB and LSB positioning. So swapping the bits
            Bit 130 = 0, Bit 131 = 0 Ò concurrency limit 0
            Bit 130 = 0, Bit 131 = 1 Ò concurrency limit 1
            Bit 130 = 1, Bit 131 = 0 Ò concurrency limit 2   */
            no_horizontal_streaming_session_val = (((no_horizontal_streaming_session_val << 1) | (no_horizontal_streaming_session_val >> 1)) & 0x3);
            EPGE_DBG(("no_horizontal_streaming_session_val :%d, which_bit %d", no_horizontal_streaming_session_val, which_bit));
            EPGE_DBG(("no_horizontal_streaming_session_val Current :%d, Previous %d", no_horizontal_streaming_session_val, no_horizontal_streaming_session_val_prev));
            if (no_horizontal_streaming_session_val_prev != no_horizontal_streaming_session_val)
            {
                HNSMS_SetMaxHorizontalStreamingSession((ULONG)no_horizontal_streaming_session_val);
                no_horizontal_streaming_session_val_prev = no_horizontal_streaming_session_val;
            }
        }
    }

    EPGE_EXIT_DBG(("UpdateHorizontalStreamingSessionVal"));
    return;
}
#endif /* FEATURE_MEDIA_GATEWAY */

#ifdef FEATURE_IVG
static void NPNativeClientCallback(_in_ int client_id, _in_ NP_ITEM_ACTION *nt)
{
    STATUS status = ERROR;
    RTN_UPDATE_PAYLOAD payload = {0};

    if (NULL != nt)
    {
        EPGE_DBG(("NPNativeClientCallback: client_id[0x%X] action[%d] usage_group[%d] "
                "name[0x%X] length[%d] card_slot_handle[%d]", client_id, nt->action,
                nt->usage_group, nt->name, nt->length, nt->card_slot_handle));

        /* Handle only RTN (Registered Telephone Number) update now */
        if (NP_NAME_RTN == nt->name)
        {
            payload.rtn_action = nt->action;
            if (OK != (status = APISendSelfEvent(AP_EV_MISC_RTN_EVENT,
                    &payload, (int)sizeof(payload))))
            {
                EPGE_ERROR_DBG(("NPNativeClientCallback: Failed to notify AP_EV_MISC_RTN_EVENT: "
                    "status[%d]", status));
            }
        }
    }
}

static void MonitorNPChange(void)
{
    int status = NP_OK;

    /* Monitoring for the Named Parameter change callback */
    if (NP_OK != (status = NPRegisterNativeClient(NPNC_RTN_CLIENT_ID,
                                NPNativeClientCallback,
                                (unsigned char)NP_USAGE_GROUP_RTN,
                                (unsigned short)(NPNC_RTN_CLIENT_MIN_NAME),
                                (unsigned short)(NPNC_RTN_CLIENT_MAX_NAME))))
    {
        EPGE_ERROR_DBG(("MonitorNPChange: Failed to monitor: status[%d]", status));
    }
}

static void FillAppId(UBYTE *app_id)
{
    UBYTE indx = 0;

    /* Set the descriptor tag */
    app_id[0] = APP_ID_DESCRIPTOR_TAG;

    /* Set the number of bytes that follow this byte */
    app_id[1] = APP_ID_DESCRIPTOR_LEN - 2;

    /* Initialize reset of payload to 0xFF */
    for (indx = 2; indx < APP_ID_DESCRIPTOR_LEN; indx++)
    {
        app_id[indx] = 0xFF;
    }
}
#endif /* FEATURE_IVG */

static BOOLEAN IsCustomerInfoChanged(_out_ UBYTE *customer_id, _out_ UBYTE *rtn_string)
{
    STORAGE_RTN_INFO    rtn_info = {0};
    BOOLEAN             is_changed = FALSE;
    int32_t             memdiff = 0;

    if (OK != STORAGE_API_GetRTNInfo(&rtn_info))
    {
        EPGE_ERROR_DBG(("IsCustomerInfoChanged: Failed to get RTN info from NVRAM"));
    }
    else if (OK != ENGAPIVideoGuardGetCustomerInfo(customer_id, rtn_string))
    {
        EPGE_ERROR_DBG(("IsCustomerInfoChanged: Failed to get RTN info from iVG"));
    }
    else
    {
        EPGE_DBG(("IsCustomerInfoChanged: stored_rtn[%s] new_rtn[%s] new_customer_id[%s]",
            rtn_info.rtn, rtn_string, customer_id));

        if ((rtn_info.rtn[0] == 0) ||
#ifdef SAFEC_LIB_SUPPORT
            ((EOK == memcmp_s((const void *) rtn_info.rtn, (rsize_t) EPGE_NV_MAX_RTN_SIZE,
             (const void *) rtn_string, (rsize_t) RTN_LENGTH, &memdiff)) && (memdiff != 0))
#else
            (memcmp((const void *) rtn_info.rtn, (const void *) rtn_string, RTN_LENGTH) != 0)
#endif /* SAFEC_LIB_SUPPORT */
             )
        {
            is_changed = TRUE;
        }
    }
    EPGE_DBG(("IsCustomerInfoChanged: is_changed[%d]", is_changed));
    return is_changed;
}

/* Get perosonal data info from f_personal_property_cfg_data_list else get data from config file */
static STATUS GetConfigInfoForCaPersonalPropertyType(
    _in_ CA_PERSONAL_PROPERTY property_type, _out_ BYTE *property_index)
{
    STATUS         status          = ERROR;
    /* ILLEGAL_FEATURE : when required project configs are missing */
    STATUS         ret_status      = ILLEGAL_FEATURE;
    BYTE           ind             = 0;
    static BOOLEAN f_cfg_read_done = FALSE;

    EPGE_DBG(("GetConfigInfoForCaPersonalPropertyType Entry \
        count[%d] property_type[%d] ", f_personal_bits_count, property_type));

    if(f_cfg_read_done)
    {
        for(ind=0; ind < f_personal_bits_count; ind++)
        {
            if(property_type == f_personal_property_cfg_data_list[ind].property_type)
            {
                *property_index = ind;
                ret_status = OK;
                break;
            }
        }
    }
    else
    {
        /* Get peronsal config info from client.cfg file */
        status = CLIENT_GetCaPersonalBitsCfg((UBYTE)CA_PERSONAL_PROPERTY_MAX_VALUE,
                &f_personal_bits_count, f_personal_property_cfg_data_list);
        /*Success or Failure we tried reading cfg file */
        f_cfg_read_done = TRUE;
        if(status == OK && f_personal_bits_count)
        {
            for(ind=0; ind < f_personal_bits_count; ind++)
            {
                if(property_type == f_personal_property_cfg_data_list[ind].property_type)
                {
                    *property_index = ind;
                    if((property_type == CA_PERSONAL_PROPERTY_IS_COMMERICAL) ||
                        (property_type == CA_PERSONAL_PROPERTY_IS_PARTIAL_DISCONNECT))
                    {
                        /* This will be used incase of card failure use-cases */
                        f_last_ca_personal_property_status[property_type] =
                            f_personal_property_cfg_data_list[ind].cfg_default_value;
                    }
                    ret_status = OK;
                    break;
                }
            }
        }
    }

    EPGE_DBG(("GetConfigInfoForCaPersonalPropertyType Exit count[%d] index[%d] \
            ret_status[0x%x]", f_personal_bits_count, *property_index, ret_status));
    return ret_status;
}

static STATUS GetPersonalBitInfo(_in_ UBYTE region_block_size,
                        _in_ BYTE property_index, _out_ UBYTE *property_value)
{
    STATUS status        = ERROR;
    UBYTE  required_byte = 0;
    UBYTE  *blk_buffer   = NULL;
    CA_PERSONAL_PROPERTY property_type = CA_PERSONAL_PROPERTY_NONE;

    EPGE_DBG(("GetPersonalBitInfo Entry property_index[%d] ", property_index));

    if(NULL != (blk_buffer = (UBYTE *)APIMalloc((size_t)(region_block_size+1))))
    {
#ifdef SAFEC_LIB_SUPPORT
        memset_s((void*)blk_buffer, (rsize_t)region_block_size+1,
                                        0, (rsize_t)region_block_size+1);
#else
        memset((void*)blk_buffer, 0, (size_t)region_block_size+1);
#endif /* SAFEC_LIB_SUPPORT */

        if(OK == (status = (STATUS)APICaRegionBlockRead(
                    f_personal_property_cfg_data_list[property_index].region_block_index, blk_buffer)))
        {
#ifdef SAFEC_LIB_SUPPORT
            if(EOK == memcpy_s((void*)&required_byte, (rsize_t)sizeof(required_byte),
                (const void *)(blk_buffer + f_personal_property_cfg_data_list[property_index].start_position),
                (rsize_t)NUMBER_OF_BYTES_TO_READ))
#else
            memcpy((void*)&required_byte,
                (const void *)(blk_buffer + f_personal_property_cfg_data_list[property_index].start_position),
                (size_t)NUMBER_OF_BYTES_TO_READ);
#endif /* SAFEC_LIB_SUPPORT */
            {
                property_type = f_personal_property_cfg_data_list[property_index].property_type;
                *property_value = ((required_byte & f_personal_property_cfg_data_list[property_index].bit_value) ==
                                f_personal_property_cfg_data_list[property_index].bit_value)?TRUE:FALSE;

                /* On successfully reading, update last CA property Value of given property type*/
                f_last_ca_personal_property_status[property_type] = *property_value;
                switch(property_type)
                {
                    case CA_PERSONAL_PROPERTY_IS_COMMERICAL:
                        EPGE_DBG(("f_last_ca_personal_property_status[%d]= %d is_commercial[%s] ",property_type,
                            f_last_ca_personal_property_status[property_type], *property_value ? "true" : "false"));
                        break;
                    case CA_PERSONAL_PROPERTY_IS_PARTIAL_DISCONNECT:
                        EPGE_DBG(("f_last_ca_personal_property_status[%d]= %d is_partial_disconnect[%s] ",property_type,
                            f_last_ca_personal_property_status[property_type], *property_value ? "true" : "false"));
                        break;
                    /* based on requirement new properties can be added */
                    default :
                        EPGE_ERROR_DBG(("Invalid param [%d] ", property_type));
                }
                status = OK;
            }
        }
        APIFree(blk_buffer);
    }

    EPGE_DBG(("GetPersonalBitInfo Exit property_value[%d] status[0x%x]",
                *property_value, status));
    return status;
}

static STATUS ReadCARegionBlock(_in_ UBYTE region_block_index, _out_ UBYTE* region_data_block)
{
    STATUS       status = ERROR;

    EPGE_ENTRY_DBG(("ReadCARegionBlock"));
    EPGE_DBG(("Calling APICaRegionBlockRead with param: index = %d", \
            region_block_index));
    status  = APICaRegionBlockRead(region_block_index, region_data_block);
    EPGE_DBG(("APICaRegionBlockRead returned status = %d.",status));

    EPGE_EXIT_DBG(("ReadCARegionBlock: Return Status = %d",status));
    return status;
}

static STATUS PerformParentalThresholdMigration(void)
{
    NVRAM_GENERAL_SETTINGS_EX   general_settings_ex = {0};
    UBYTE                       ca_parental_rating = 0;
    STATUS                      status = ERROR;
    UBYTE old_threshold_values[MAX_PARENTAL_MIGRATION_MAPPING_TABLE_SIZE] = {0};
    UBYTE new_threshold_values[MAX_PARENTAL_MIGRATION_MAPPING_TABLE_SIZE] = {0};
    UBYTE count = 0;
    UBYTE index = 0;
    static UBYTE                f_master_password[CA_MASTER_PASSWORD_LENGTH] = {0xFE,0xFE,0xFE,0xFE};

    EPGE_ENTRY_DBG(("PerformParentalThresholdMigration"));
    status =  STORAGE_API_GetGeneralSettingsEx(&general_settings_ex);
    if (OK == status)
    {
        /* check if parental migration is completed, based on flag in nvram */
        if (general_settings_ex.gen_purpose_flags && E_NVRAM_GS_GEN_PURPOSE_PARENTAL_MIGRATION_FLAG)
        {
            EPGE_DBG(("PerformParentalThresholdMigration: Parental migration completed already"));
        }
        else
        {
            EPGE_DBG(("PerformParentalThresholdMigration: Performing parental migration"));
            status = CLIENT_GetParentalMigrationMappingTable(old_threshold_values, new_threshold_values, &count);
            if(OK == status && count > 0)
            {
                /* Get CA user parental rating */
                if (OK == STORAGE_GetParentalRating(CA_SUPER_USER_ID, &ca_parental_rating))
                {
                    EPGE_DBG(("PerformParentalThresholdMigration: CA Parental rating [%d]", ca_parental_rating));
                    /* Check if current user parental rating is 15 and change to 17, as per new parentel rating system */
                    for (index = 0; index < count; ++index)
                    {
                        /* Based on migration mapping table config, find the matching threshold value */
                        if (ca_parental_rating == old_threshold_values[index])
                        {
                            /* Change smartcard threshold value to new migrated value using master pin */
                            status = APICaUserVerifyPassword(CA_SUPER_USER_ID, &f_master_password, CA_MASTER_PASSWORD_LENGTH);
                            if (OK == status)
                            {
                                EPGE_DBG(("PerformParentalThresholdMigration: Set CA Parental rating [%d]", new_threshold_values[index]));
                                status = STORAGE_SetParentalRating(CA_SUPER_USER_ID, (UBYTE)new_threshold_values[index]);
                                if (OK == status)
                                {
                                    status = VIDEOGUARD_HandleParentalRatingChange(new_threshold_values[index]);
                                }
                                else
                                {
                                    EPGE_ERROR_DBG(("PerformParentalThresholdMigration: STORAGE_SetParentalRating failed"));
                                }
                            }
                            else
                            {
                                EPGE_ERROR_DBG(("PerformParentalThresholdMigration: APICaUserVerifyPassword failed"));
                            }
                        }
                    }
                    EPGE_DBG(("PerformParentalThresholdMigration: Update migration status in nvram"));
                    /* Update nvram flag that parental migration is completed */
                    STORAGE_API_UpdateGeneralSettingsExGeneralPurposeFlag(E_NVRAM_GS_GEN_PURPOSE_PARENTAL_MIGRATION_FLAG, FALSE);
                }
                else
                {
                    EPGE_ERROR_DBG(("PerformParentalThresholdMigration: CA Parental rating fetch failed"));
                }
            }
            else
            {
                EPGE_ERROR_DBG(("PerformParentalThresholdMigration: CA Parental rating config mapping table fetch failed"));
            }
        }
    }

    EPGE_DBG(("PerformParentalThresholdMigration: status = %d", status));
    EPGE_EXIT_DBG(("PerformParentalThresholdMigration"));
    return status;
}

STATUS VIDEOGUARD_GetLowBalanceType(_in_ LOWBALNCE_THRESHOLD_TYPE *threshold_type)
{
    NVRAM_SUBSCRIPTION_EXPIRATION_INFO expiration_info = {0};
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("VIDEOGUARD_GetLowBalanceType"));
    if (threshold_type != NULL)
    {
        *threshold_type = THRESHOLD_TYPE_INVALID;
        status = STORAGE_GetSubscriptionExpirationInfo(&expiration_info);

        if (OK == status)
        {
            status = getCurrentThresholdType(NOTIFICATION_TYPE_LOW_BALANCE, expiration_info, threshold_type);
        }
    }
    EPGE_DBG(("VIDEOGUARD_GetLowBalanceType: threshold_type[%d], status = [%d]",*threshold_type, status));
    EPGE_EXIT_DBG(("VIDEOGUARD_GetLowBalanceType"));
    return status;
}