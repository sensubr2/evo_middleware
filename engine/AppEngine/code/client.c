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
*  Project Name        :  Application Client                                  *
*  Task/Module Name    :  XTV client Application configuration                *
*  File Name           :  Client.c                                            *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Application configuration    *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.48  $$Author:   satisha  $$Date:   Jun 27 2007 18:36:52  $ *
*                                                                             *
******************************************************************************/
#include <stdio.h>
#include <time.h>
#include <string.h>

#if (defined FEATURE_METADATA_IMAGE_CACHING || defined FEATURE_RICH_METADATA_STORAGE_IN_DISK \
 || defined FEATURE_CHANNEL_LOGO)
#include <nds/xstd.h>
#endif /*FEATURE_METADATA_IMAGE_CACHING || defined FEATURE_RICH_METADATA_STORAGE_IN_DISK || defined FEATURE_CHANNEL_LOGO*/

#include "type.h"
#include "device.h"
#include "apitype.h"

#include "xtv1_037.h"

#include "appevent.h"
#include "apigui.h"
#include "apisvm.h"
#include "apisienq.h"
#include "api_ieng.h"
#include "apirtc.h"
#include "apicagen.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apimodem.h"
#include "apicdb.h"
#include "apidev.h"
#include "apiprov.h"
#include "apidld.h"
#include "appmgr.h"
#include "apihdtv.h"
#include "apinvram.h"
#include "apievent.h"
#include "api_upnp.h"
#include "api_ffs.h"

#include "apicontext.h"
#ifdef FEATURE_GLOBAL_SEARCH
#include "gsa_api.h"
#endif

/* CMCF Inc */
#if (defined FEATURE_RICH_METADATA || defined FEATURE_METADATA_IMAGE_CACHING \
    || defined FEATURE_RICH_METADATA_STORAGE_IN_DISK || defined FEATURE_CHANNEL_LOGO)
#include "systemtime.h"
#include "systemstring.h"
#include "systemlocator.h"
#endif

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif /* SAFEC_LIB_SUPPORT */

#if (defined FEATURE_RICH_METADATA_STORAGE_IN_DISK || defined FEATURE_METADATA_IMAGE_CACHING \
    || defined FEATURE_CHANNEL_LOGO)
#include "apimdm.h"
#endif

#if (defined FEATURE_METADATA_IMAGE_CACHING || defined FEATURE_CHANNEL_LOGO)
#include "imagecaching.h"
#endif /* FEATURE_METADATA_IMAGE_CACHING || defined FEATURE_CHANNEL_LOGO */

#include "memcfg.h"
#include "psclite_nvram.h"
#include "locator.h"
#include "storage_api.h"
/* #define EXTERN_CLIENT_API - For MHDK on Win32 */
#define EXTERN_CLIENT_API
#include "client_cfg.h"

/* Girgit */
#include "gimtypes.h"

/* AppEngine */
#include "appbase.h"
#include "istorage.h"
#include "transportstream.h"
#include "apicaprv.h"
#include "purchase.h"
#include "dvbsim.h"
#include "xtvsim.h"
#include "dvbeim.h"
#include "onsim.h"
#include "xtveim.h"
#include "mosaic.h"
#include "parental.h"
#include "videoguard.h"
#include "favourites.h"
#include "cablescan.h"
#include "sevensegmentdisplay.h"
#include "xtvcontrol.h"
#include "pluggabledevice.h"
#include "stream.h"
#include "system.h"
#include "pinman.h"
#include "ppcparams.h"
#include "frontpanel.h"
#include "networksearch.h"
#include "streamstate.h"
#include "remotebook.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "context.h"
#include "blocked.h"
#include "profile.h"
#ifdef FEATURE_SKIPPED_SERVICE
#include "skippedservice.h"
#endif /* FEATURE_SKIPPED_SERVICE */
#include "servicequery.h"

#ifdef FEATURE_AMS
#include "amsdata.h"
#endif /* FEATURE_AMS */
#include "wifi.h"

#ifndef FEATURE_ALL
#include "client.h"
#endif

#ifdef FEATURE_GLOBAL_SEARCH
#include "globalsearch.h"
#endif

#ifdef ENGINE_AIT_SUPPORT_ENABLED
#include "api_ait.h"
#include "aithandler.h"
#endif
#include "mhcclient.h"
/* Extern all Client APIs in clientdef.h */
#include "clientdef.h"

#include "systemconfig.h"

#ifdef FEATURE_MOCA_SUPPORT
#include "moca_api.h"
#endif /* FEATURE_MOCA_SUPPORT */

#ifdef FEATURE_DCSS_REPROGRAMMING
#include "dcss_reprogram.h"
#endif

#include "appenglog.h"

#ifdef ENABLE_EPG_RELOAD
#define APPLICATION_CONFIG_FILE "/NDS/config/application_config.cfg"
UBYTE asset_url[URL_SIZE];
#endif

/* This macro will initilize the PPC params with 100% download, so that the asset purchase from
   Enigne will be initiated on download completion of 100%*/
#define PPC_CONFIG_FOR_PURCHASING_ASSET {PPC_CONFIG_IN_PERCENTAGE, {0, {{100, 0, 0}, {100, 0, 0}}}}

#ifdef DROID_DEBUG
/* This configuration is required for executing Overlay NetFront Application test case in CI */
#define CLIENT_SD_DEFAULT_OVERLAY_PROPERTIES            {1234, 1465, FALSE, FALSE, {10, 10, 450, 600}}
#ifdef CLIENT_SUBTITLE_FONT
#undef CLIENT_SUBTITLE_FONT
#endif                          /*CLIENT_SUBTITLE_FONT */

#ifdef CLIENT_SUBTITLE_FONT_LIST
#undef CLIENT_SUBTITLE_FONT_LIST
#endif                          /*CLIENT_SUBTITLE_FONT_LIST */
#endif /*DROID_DEBUG */

#define CLIENT_CONFIG_FILE_NAME "client.cfg"
#define DEFAULT_CLIENT_CFG_DATA_SECTION_LEN     64

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)   printf params;
#else
    #define EPGE_DBG(params)
#endif

/********************************************************************
 Adding/Modifying Client APIs:
 -----------------------------
 Please follow the below process -
 1. Add/Modify extern declaration for the Client API within the WIN32 switch below.
 2. Add/Modify extern declaration in the AppEngine_Common/include/ClientDef.h file.
 3. Notify MHDK team about the modification.
 ********************************************************************/

/* the index of currency id inside currency table is 3 */
#define CURRENCY_ID_INDEX                                       (3)

#ifdef FEATURE_ENABLE_HEP_SUPPORT
#define DEAFULT_VIEWED_REPORT_PARAM_LIST \
    {CASM_VIEWED_REPORT_REQ_PARAM_TYPE_DEVICE_INFO, CASM_VIEWED_REPORT_REQ_PARAM_TYPE_OFFER_ID}
#else
#define DEAFULT_VIEWED_REPORT_PARAM_LIST \
    {CASM_VIEWED_REPORT_REQ_PARAM_TYPE_OFFER_ID, CASM_VIEWED_REPORT_REQ_PARAM_TYPE_VIEW_REPORT_META_INFO}
#endif

typedef struct _DVB_PREFIX_ALTERNATE_CONFIG
{
   UBYTE original_dvb_prefix;
   UBYTE alternate_dvb_prefix;
   UBYTE bytes_to_skip;
} DVB_PREFIX_ALTERNATE_CONFIG;

/*Used to store the automatic key repeat characteristics*/
typedef struct keyperiod
{
    UBYTE   hold_time;
    UBYTE   repeat_period;
}KEY_PERIOD;

/* Used to store the engine signature information */
typedef struct _SIGNATURE_INFO
{
    USHORT  signature_id;
    USHORT  signature_length;
    UBYTE   signature[MAX_NIT_PASSPHRASE_LENGTH];
}SIGNATURE_INFO;

typedef struct _CLIENT_STORAGE_DEVICE_CAPACITY
{
    USHORT bus_type;
    USHORT min_capacity;
    USHORT max_capacity;
}CLIENT_STORAGE_DEVICE_CAPACITY;

/* Used to store the static key table from client configuration.Key type is NORMAL/REPEAT/LONG*/
/*FEATURE_LONG_REPEAT_KEY_SUPPORT */
typedef struct _ENHANCED_KEY_INFO
{
    ULONG key_code;
    ULONG key_type;
}ENHANCED_KEY_INFO;
typedef struct _KEY_MAPPING
{
    ULONG actual_key;
    ULONG mapped_key;
}KEY_MAPPING;

/* Client Currency table related defines, structures and functions */

#if defined (CLIENT_CURRENCY_TABLE_INFO) && defined (CLIENT_MAX_CURRENCY_TABLE_SIZE) && defined (CLIENT_NUM_CURRENCY_TABLES)
    #define CURRENCY_TABLE_SUPPORT
#else
    #undef CURRENCY_TABLE_SUPPORT
#endif

#ifdef CURRENCY_TABLE_SUPPORT
    typedef struct _CURRENCY_TABLE_INFO
        {
            USHORT length;
            UBYTE table[CLIENT_MAX_CURRENCY_TABLE_SIZE];
        }CURRENCY_TABLE_INFO;
#endif

/* CQ1728225: Enable HTTP server */
/* FEATURE_HTTP_SERVER */
typedef struct _HTTPSERVER_CLIENT_ALIAS_CONFIGURATION
{
    UBYTE *ip_addr;
    UBYTE *alias_path;
    USHORT port_num;
}HTTPSERVER_CLIENT_ALIAS_CONFIGURATION;

/* ULive02245110: Configure Wifi Regulatory Domain on box bootup */
/* structure to hold dvb country code and the corresponding wifi regulatory domain */
typedef struct _DVB_WIFI_COUNTRY_CODE_CONFIG
{
    COUNTRY_CODE  dvb_country_code;
    UBYTE wifi_domain[WIFI_REGULATORY_DOMAIN_MAX_LENGTH];
}DVB_WIFI_COUNTRY_CODE_CONFIG;


/* Maps both networktype and validation tables */
typedef struct _NETWORK_SCAN_VALIDATION_TABLES
{
    NETWORK_TYPE network_info_type;     /* network type */
    USHORT       validation_tables;     /* tables to validate for above network type */
}NETWORK_SCAN_VALIDATION_TABLES;

/* CA Personal bits info number of horizontal streaming session */
typedef struct _HORIZONTAL_SESSION_PERSONAL_BIT_INFO
{
    UBYTE   region_block_index;     /* Region block */
    USHORT  region_bit_location;    /* CA personal bits*/
}HORIZONTAL_SESSION_PERSONAL_BIT_INFO;

#ifdef CLIENT_TS_SCAN_VALIDATE_TABLES
static NETWORK_SCAN_VALIDATION_TABLES f_client_ts_scan_validation_tables[] = {CLIENT_TS_SCAN_VALIDATE_TABLES};
#endif /* CLIENT_TS_SCAN_VALIDATE_TABLES */

#ifdef CLIENT_DVB_WIFI_COUNTRY_CODE_MAPPER
static DVB_WIFI_COUNTRY_CODE_CONFIG f_client_dvb_wifi_country_code_mapper[] = {CLIENT_DVB_WIFI_COUNTRY_CODE_MAPPER};
#endif

/*For animated loading icons*/
#ifdef CLIENT_ANIMATED_LOADING_ICON_FILES
  static UBYTE* f_clientAnimatedLoadingIconFiles[] = {CLIENT_ANIMATED_LOADING_ICON_FILES};
#endif

#ifdef CLIENT_SUBTITLE_FONT_LIST
    static SUBTITLE_FONTS f_SubtitleFontList[] =  { CLIENT_SUBTITLE_FONT_LIST };
#endif

#ifdef CLIENT_TELETEXT_TRIPLET_LIST
    static TELETEXT_TRIPLET_DETAILS f_TeletextTripletList[] = { CLIENT_TELETEXT_TRIPLET_LIST };
#endif

#ifdef CLIENT_WHITE_LISTED_DEVICE_LIST
    static USB_DEVICE_INFORMATION f_DeviceList[] =  {CLIENT_WHITE_LISTED_DEVICE_LIST};
#endif

#ifdef CLIENT_WHITE_LISTED_ESATA_DEVICE_LIST
    static ESATA_DEVICE_INFORMATION f_EsataDeviceList[] = {CLIENT_WHITE_LISTED_ESATA_DEVICE_LIST};
#endif

#ifdef CLIENT_GLOW_LED_BASED_ON_SERVICE_TYPE
    static ENG_SVC_INDICATOR_TYPE f_led_indicatory_type[] =  {CLIENT_GLOW_LED_BASED_ON_SERVICE_TYPE};
#endif
#ifdef CLIENT_MULTIPLE_LNB_TYPES_CONFIG
    static LNB_CONFIG_EX f_lnb_config[] =  {CLIENT_MULTIPLE_LNB_TYPES_CONFIG};
#endif

#if defined (CLIENT_HD_DEFAULT_OVERLAY_PROPERTIES) ||  defined (CLIENT_SD_DEFAULT_OVERLAY_PROPERTIES)
    typedef struct _CLIENT_OVERLAY_PROPERTIES {
        ULONG               application_id;
        ULONG               provider_id;
        BOOLEAN             is_full_screen;
        BOOLEAN             is_service_bound;
        APPMGR_RECTANGLE    overlay_rect;
    } CLIENT_OVERLAY_PROPERTIES;
#endif

#ifdef CLIENT_COUNTRY_TO_BOUQUETID_MAPPING
    typedef struct _COUNTRY_TO_BOUQUETID_MAPPING {
        COUNTRY_CODE country_code_val;
        USHORT bouquet_id;
    } COUNTRY_TO_BOUQUETID_MAPPING;
#endif

/****************************************************************************/
#ifdef CLIENT_TERRESTRIAL_NETWORK_INFO
static TERRESTRIAL_NETWORK_INFO
    f_client_ter_nw_info[] = CLIENT_TERRESTRIAL_NETWORK_INFO;
#endif

#ifdef CLIENT_ISDB_TERRESTRIAL_NETWORK_INFO
static ISDB_TERRESTRIAL_NETWORK_INFO
    f_client_isdb_ter_nw_info[] = CLIENT_ISDB_TERRESTRIAL_NETWORK_INFO;
#endif

#ifdef CLIENT_ATSC_TERRESTRIAL_NETWORK_INFO
static ATSC_TERRESTRIAL_NETWORK_INFO
    f_client_atsc_ter_nw_info[] = CLIENT_ATSC_TERRESTRIAL_NETWORK_INFO ;
#endif

#if defined (BMAIL_LED_EXCLUDE_DESTINATION_LIST_SIZE) && defined (BMAIL_LED_EXCLUDE_DESTINATION_LIST)
    static LONG f_bmail_LED_destination_exclude_list[BMAIL_LED_EXCLUDE_DESTINATION_LIST_SIZE]
                                                        =  BMAIL_LED_EXCLUDE_DESTINATION_LIST;
#endif

#ifdef CLIENT_SERVICE_PREFERRED_COMPONENTS
    static const APP_CA_SERVICE_PREFERRED_COMPONENTS f_client_svc_preferred_components[] = CLIENT_SERVICE_PREFERRED_COMPONENTS;
#endif

#ifdef CLIENT_COUNTRY_CODE_MAPPER_TABLE
    static  COUNTRY_CODE f_country_code_mapper_table[][2] = {CLIENT_COUNTRY_CODE_MAPPER_TABLE};
#endif

#ifdef CURRENCY_TABLE_SUPPORT
    static CURRENCY_TABLE_INFO f_currency_table_info[CLIENT_NUM_CURRENCY_TABLES] = CLIENT_CURRENCY_TABLE_INFO;
#endif

#ifdef SNTP_SERVER_MODE
    static SNTPC_CONFIG f_sntp_config;
#endif

#ifdef UNICAST_SNTP_SERVER_DETAILS
    static UNICAST_SERVER_CONFIG f_unicast_sntp_config = UNICAST_SNTP_SERVER_DETAILS;
#endif

#ifdef CLIENT_MRDVR_DEVICE_DESC_DOC
    static UBYTE *f_device_desc_doc = CLIENT_MRDVR_DEVICE_DESC_DOC;
#endif

#ifdef CLIENT_DEFAULT_WEB_DIR
    static UBYTE *f_default_web_dir = CLIENT_DEFAULT_WEB_DIR;
#endif

#ifdef CLIENT_LONG_REPEAT_KEY_TABLE
const static ENHANCED_KEY_INFO  f_enhanced_key_table[] = {CLIENT_LONG_REPEAT_KEY_TABLE};
#endif

#ifdef CLIENT_FIXED_RB_BUS_TYPES
const static USHORT f_fixed_rb_plugin_device [] = {CLIENT_FIXED_RB_BUS_TYPES};
#endif

#ifdef CLIENT_RESTRICTED_PVR_PLUGGABLE_DEVICE_INFO
const static ENG_RESTRICTED_PVR_DEVICE_INFO f_restricted_pvr_device_info [] = {CLIENT_RESTRICTED_PVR_PLUGGABLE_DEVICE_INFO};
#endif

#ifdef CLIENT_MAGIC_PIN_CODE
const static UBYTE magic_pin[] = CLIENT_MAGIC_PIN_CODE;
#endif

#ifdef CLIENT_HOME_TS_SCAN_ENTRY_POINT_SOURCE
const static USHORT f_homets_scan_entry_point_src [] = CLIENT_HOME_TS_SCAN_ENTRY_POINT_SOURCE;
#else
const static USHORT f_homets_scan_entry_point_src [] = {EP_SOURCE_NVRAM};
#endif

static SYSTEMCONFIG_HANDLE f_client_cfg_file_handle = SYSTEMCONFIG_HANDLE_INVALID;

#ifdef FEATURE_OPEN_APP_SUPPORT
#define CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_INT32 -1
#define CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_BOOLEAN FALSE
#define CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_BYTE -1

#define CLIENT_STB_FRIENDLY_NAME_SECTION    "STB_FRIENDLY_NAME"
#define DEFAULT_FRIENDLY_NAME_PREFIX_LEN    32

#define CLIENT_SYSTEM_KEY_ACTION_CONFIG_SECTION "CLIENT_SYSTEM_KEY_ACTION_CONFIG"

static int32_t f_client_cfg_default_bouquet_id = CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_INT32;
static int32_t f_client_cfg_default_bouquet_base = CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_INT32;
static int32_t f_client_cfg_default_bouquet_offset = CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_INT32;
static int32_t f_client_cfg_default_sub_bouquet_offset = CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_INT32;
static bool    f_client_cfg_default_is_bouquet_id_from_epg = CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_BOOLEAN;
static bool    f_client_cfg_default_is_last_viewed_channel_in_nvram = CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_BOOLEAN;
static bool    f_client_cfg_default_is_fp_display_time_on_bootup = CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_BOOLEAN;
static bool f_client_cfg_is_exit_support_pure_interactive = CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_BOOLEAN;
static bool f_client_cfg_is_itv_same_service_tuning_supported = CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_BOOLEAN;
static DISPLAY_ITEM_INFO f_client_cfg_default_display_info_item = {0};
static bool f_client_cfg_ignore_viewing_problem_on_valid_cw = CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_BOOLEAN ;
static int32_t f_client_cfg_default_lbi_low_key_count = CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_INT32;
static int32_t f_client_cfg_default_lbi_full_key_count = CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_INT32;
static int32_t f_client_cfg_default_lbi_snooze_sec = CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_INT32;
static BYTE f_client_cfg_default_min_rcu_battery_percentage = CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_BYTE;
static bool f_client_cfg_default_low_battery_notification_on_standbyout = CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_BOOLEAN;
static STB_FRIENDLY_NAME_INFO *f_client_cfg_stb_friendly_name = NULL;
static int32_t f_client_cfg_broadcaster_network_tune_duration = CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_INT32;
static SYSTEM_KEY_ACTION_CONFIG *f_key_action_list = NULL;
#endif /* FEATURE_OPEN_APP_SUPPORT */

#ifdef FEATURE_SECURE_NVRAM_CLEAR
#ifdef CLIENT_SECURE_NVRAM_CLEAR_KEYS
const static ULONG f_secure_nvram_clear_key_info[] = CLIENT_SECURE_NVRAM_CLEAR_KEYS;
#endif
#ifdef CLIENT_SECURE_NVRAM_CLEAR_LED_INFO
const static UBYTE f_secure_nvram_clear_led_info[] = CLIENT_SECURE_NVRAM_CLEAR_LED_INFO;
#endif
#endif /* FEATURE_SECURE_NVRAM_CLEAR */

#ifdef FEATURE_WATER_MARKING_CIVOL_DYNAMIC_SUPPORT
#ifdef CLIENT_CIVOL_WATERMARKING_DYNAMIC_DATA
static UBYTE f_client_civol_watermarking_dynamic_data[][CLIENT_WM_DYNAMIC_DATA_BYTE_SIZE] = {CLIENT_CIVOL_WATERMARKING_DYNAMIC_DATA};
#endif
#endif /* FEATURE_WATER_MARKING_CIVOL_DYNAMIC_SUPPORT */

#if (defined CLIENT_DVRLITE_DISK_CAPACITY_FOR_PVR || defined CLIENT_DVRLITE_DISK_CAPACITY_FOR_PVR_WITHOUT_RB)
static STATUS GetPVRMinMaxStorageCapacity(
    CLIENT_STORAGE_DEVICE_CAPACITY *storage_capacity_pvr, USHORT array_size,
    USHORT bus_type, STORAGE_DEVICE_CAPACITY device_capacity, USHORT *capacity);
#endif

#ifdef CURRENCY_TABLE_SUPPORT
static void
    ChangeEndianUSHORT(USHORT *data);

static CURRENCY_TABLE_INFO* GetCurrencyTableInfo(USHORT currency_id);
#endif

/************* Device Discovery Definitions **************/
#ifdef CLIENT_DLNA_DEVICE_DISCOVERY_CONFIGURATION
static ENG_DLNA_DEVICE_DISCOVERY_CONFIG f_dev_discovery_config[] = {CLIENT_DLNA_DEVICE_DISCOVERY_CONFIGURATION};
#endif

/*Getting proxy_settings for MHDK-STBS*/
#ifdef MHDK_STBS
extern BOOLEAN getProxyFromMiddlewareConfig(proxy_settings);
#endif

#ifdef CLIENT_KEY_MAPPING_TABLE
const static KEY_MAPPING  f_key_table[] = {CLIENT_KEY_MAPPING_TABLE};
#endif

#ifdef CLIENT_COUNTRY_TO_BOUQUETID_MAPPING
const static COUNTRY_TO_BOUQUETID_MAPPING f_country_bouquet_mapper[]= { CLIENT_COUNTRY_TO_BOUQUETID_MAPPING };
#endif

#ifdef FEATURE_UNIFIED_PROFILE_SUPPORT
const static COUNTRY_TO_BOUQUETID_MAPPING f_country_bouquet_mapper_ipmc[]= { CLIENT_COUNTRY_TO_BOUQUETID_MAPPING_IPMC };
#endif/*FEATURE_UNIFIED_PROFILE_SUPPORT*/

#ifdef CLIENT_INTERACTIVE_APP_FONTS
 static UBYTE* f_iApp_fonts[] = {CLIENT_INTERACTIVE_APP_FONTS};
#endif

#ifdef CLIENT_EPG_APP_FONTS
 static UBYTE* f_Epg_fonts[] = {CLIENT_EPG_APP_FONTS};
#endif

#ifdef CLIENT_COUNTRY_TO_BOUQUETID_MAPPING
static void GetCountryBouquetIDMapper(COUNTRY_TO_BOUQUETID_MAPPING **country_bouquet_mapper, UBYTE *num_of_bouquet_mapping_index );
#endif/*CLIENT_COUNTRY_TO_BOUQUETID_MAPPING*/

static STATUS OpenClientcfgFile ( char *file_name,  SYSTEMCONFIG_HANDLE *file_handle );

#ifdef FEATURE_OPEN_APP_SUPPORT
static STATUS GetDefaultCardBouquetIDFromClientcfg ( char *file_name, USHORT *bouquet_id );
static STATUS EnableBouquetfromApplicationFromClientcfg ( char *file_name, BOOLEAN *is_bouquet_id_from_epg );
static STATUS BouquetBaseValueFromClientcfg ( char *file_name, USHORT *bouquet_base );
static STATUS BouquetOffsetFromClientcfg ( char *file_name, USHORT *bouquet_offset );
static STATUS SubBouquetOffsetFromClientcfg ( char *file_name, USHORT *sub_bouquet_offset );
static STATUS EnableFrontPanelLEDFromClientcfg ( char *file_name, DISPLAY_ITEM_INFO *display_info );
static STATUS IsFPDisplayTimeOnBootup ( char *file_name, BOOLEAN *is_fp_display_time_on_bootup );
static STATUS IsLastViewedChannelStoredInNVRAMFromClientcfg ( char *file_name, BOOLEAN *is_last_viewed_channel_in_nvram );
static void GetPureInteractiveExitExtensionFromClientcfg(char *file_name, BOOLEAN *is_exit_support_pure_interactive);
static STATUS GetAppLaunchValidationList(
                            _in_out_ UBYTE                      *num_criteria,
                            _out_    APP_LAUNCH_CRITERIA_TYPE   *launch_criteria);
static STATUS GetIgnoreViewingProblemOnValidCWFromClientCfg(char *file_name, BOOLEAN *value);
static STATUS GetLowBatteryMinLowKeyCount(_in_ char *file_name, _out_ ULONG *key_count);
static STATUS GetLowBatteryMinFullKeyCount(_in_ char *file_name, _out_ ULONG *key_count);
static STATUS GetLowBatterySnoozeSec(_in_ char *file_name, _out_ ULONG *snooze_sec);
static STATUS GetRcuLowBatteryMinPercentage(_in_ char *file_name, _out_ UBYTE *battery_percentage);
static STATUS IsRcuLowBatteryNotificationNeededOnStandbyOut(_in_ char *file_name, _out_ BOOLEAN *low_battery_notification_on_standbyout);
static STATUS GetSTBDefaultFriendlyName(_in_ char *file_name, _out_ STB_FRIENDLY_NAME_INFO *stb_friendly_name);
static STATUS GetBroadcasterNetworkTuneDuration(ULONG *duration);
static STATUS GetSystemKeyActionConfig(_out_ SYSTEM_KEY_ACTION_CONFIG **key_action_list, _out_ USHORT *num_action);
#endif /* FEATURE_OPEN_APP_SUPPORT */

/************* Function Definitions **************/

/*******************************************************************************
 *
 *  Function Name : OpenClientcfgFile
 *  Description   : returns the filehandle of client.cfg file
 *
 *  Parameters    : filename, *filehandle
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS OpenClientcfgFile ( char *file_name,  SYSTEMCONFIG_HANDLE *file_handle )
{
    STATUS ret_val = OK;

    static BOOLEAN is_client_cfg_file_opened = FALSE;

    /* Check if the file is already opened if not then open it else just store the handle and return OK */
    if(is_client_cfg_file_opened == FALSE)
    {
        if((SYSTEMCONFIG_Init() != SYSTEMCONFIG_STATUS_OK) \
              || (SYSTEMCONFIG_OpenFile(file_name, &f_client_cfg_file_handle) != SYSTEMCONFIG_STATUS_OK))
        {
            EPGE_DBG((" [%s] [%d] => #### Error #### SYSTEMCONFIG_OpenFile () Failed to open file %s\n\n",__FUNCTION__,__LINE__,file_name));
            f_client_cfg_file_handle = SYSTEMCONFIG_HANDLE_INVALID;
            ret_val = ERROR;
        }
        else
        {
            is_client_cfg_file_opened = TRUE;
            ret_val = OK;
        }
    }

    if(ret_val == OK)
    {
        *file_handle = f_client_cfg_file_handle;
    }

    return ret_val;
}

#ifdef FEATURE_OPEN_APP_SUPPORT
/*******************************************************************************
 *
 *  Function Name : GetDefaultCardBouquetIDFromClientcfg
 *  Description   : returns the default Bouquet ID from client.cfg
 *
 *  Parameters    : bouquet_ID
 *                  The bouquet id which box should LOCK
 *  Changes       :
 *  Returns       : STATUS
 *                  If client CLIENT_DEFAULT_CARD_BOUQUET_ID is define then
 *                  it returns status OK else ERROR
 ******************************************************************************/

static STATUS GetDefaultCardBouquetIDFromClientcfg (char *file_name,USHORT *bouquet_id)
{
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    if(f_client_cfg_default_bouquet_id == CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_INT32)
    {
        /* Open the client.cfg file */
        ret_val = OpenClientcfgFile(file_name, &file_handle);
        if(ret_val == OK)
        {
            /* Read the Card Bouquet ID */
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "DEFAULT_TUNING_CONFIGURATION",
                    "CLIENT_DEFAULT_CARD_BOUQUET_ID",
                    (uint32_t *)&f_client_cfg_default_bouquet_id)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                EPGE_DBG((" [%s] [%d] => #### Error #### unable to read CLIENT_DEFAULT_CARD_BOUQUET_ID from the config file \n\n",__FUNCTION__,__LINE__));
                f_client_cfg_default_bouquet_id = CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_INT32;
                ret_val = ERROR;
            }
        }
    }

    if(ret_val == OK)
    {
        *bouquet_id = (USHORT) f_client_cfg_default_bouquet_id;
    }

    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : BouquetBaseValueFromClientcfg
 *  Description   : returns the default Bouquet basev from client.cfg
 *
 *  Parameters    : bouquet_base
 *                  The bouquet id base value which box should LOCK
 *  Changes       :
 *  Returns       : STATUS
 *                  If client CLIENT_BOUQUET_BASE_VALUE is define then
 *                  it returns status OK else ERROR
 ******************************************************************************/

static STATUS BouquetBaseValueFromClientcfg (char *file_name,USHORT *bouquet_base)
{
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    if(f_client_cfg_default_bouquet_base == CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_INT32)
    {
        /* Open the client.cfg file */
        ret_val = OpenClientcfgFile(file_name, &file_handle);
        if(ret_val == OK)
        {
            /* Read the Card Bouquet ID */
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "DEFAULT_TUNING_CONFIGURATION",
                    "CLIENT_BOUQUET_BASE_VALUE",
                    (uint32_t *)&f_client_cfg_default_bouquet_base)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                EPGE_DBG((" [%s] [%d] => #### Error #### unable to read CLIENT_BOUQUET_BASE_VALUE from the config file \n\n",__FUNCTION__,__LINE__));
                f_client_cfg_default_bouquet_base = CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_INT32;
                ret_val = ERROR;
            }
        }
    }

    if(ret_val == OK)
    {
        *bouquet_base = (USHORT) f_client_cfg_default_bouquet_base;
    }

    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : BouquetOffsetFromClientcfg
 *  Description   : returns the default Bouquet offset from client.cfg
 *
 *  Parameters    : bouquet_offset
 *                  The bouquet offset value which box should LOCK
 *  Changes       :
 *  Returns       : STATUS
 *                  If client CLIENT_BOUQUET_BASE_OFFSET  is define then
 *                  it returns status OK else ERROR
 ******************************************************************************/

static STATUS BouquetOffsetFromClientcfg (char *file_name,USHORT *bouquet_offset)
{
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    if(f_client_cfg_default_bouquet_offset == CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_INT32)
    {
        /* Open the client.cfg file */
        ret_val = OpenClientcfgFile(file_name, &file_handle);
        if(ret_val == OK)
        {
            /* Read the Card Bouquet ID */
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "DEFAULT_TUNING_CONFIGURATION",
                    "CLIENT_BOUQUET_BASE_OFFSET",
                    (uint32_t *)&f_client_cfg_default_bouquet_offset)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                EPGE_DBG((" [%s] [%d] => #### Error #### unable to read CLIENT_BOUQUET_BASE_OFFSET from the config file \n\n",__FUNCTION__,__LINE__));
                ret_val = ERROR;
                f_client_cfg_default_bouquet_offset = CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_INT32;
            }
        }
    }

    if(ret_val == OK)
    {
        *bouquet_offset = (USHORT) f_client_cfg_default_bouquet_offset;
    }

    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : SubBouquetOffsetFromClientcfg
 *  Description   : returns the default Sub Bouquet offset from client.cfg
 *
 *  Parameters    : sub_bouquet_offset
 *                  The bouquet offset value which box should LOCK
 *  Changes       :
 *  Returns       : STATUS
 *                  If client CLIENT_SUB_BOUQUET_BASE_OFFSET  is define then
 *                  it returns status OK else ERROR
 ******************************************************************************/
static STATUS SubBouquetOffsetFromClientcfg (char *file_name,USHORT *sub_bouquet_offset)
{
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    if(f_client_cfg_default_sub_bouquet_offset == CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_INT32)
    {
        /* Open the client.cfg file */
        ret_val = OpenClientcfgFile(file_name, &file_handle);
        if(ret_val == OK)
        {
            /* Read the Card Bouquet ID */
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "DEFAULT_TUNING_CONFIGURATION",
                    "CLIENT_SUB_BOUQUET_BASE_OFFSET",
                    (uint32_t *)&f_client_cfg_default_sub_bouquet_offset)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                EPGE_DBG((" [%s] [%d] => #### Error #### unable to read CLIENT_SUB_BOUQUET_BASE_OFFSET from the config file \n\n",__FUNCTION__,__LINE__));
                ret_val = ERROR;
                f_client_cfg_default_sub_bouquet_offset = CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_INT32;
            }
        }
    }

    if(ret_val == OK)
    {
        *sub_bouquet_offset = (USHORT) f_client_cfg_default_sub_bouquet_offset;
    }

    return ret_val;
}


/*******************************************************************************
 *
 *  Function Name : EnableBouquetfromApplicationFromClientcfg
 *  Description   : returns the default Bouquet enabling source(card or epg) from client.cfg
 *
 *  Parameters    : is_bouquet_id_from_epg
 *                  The is_bouquet_id_from_epg value which box should look for it
 *  Changes       :
 *  Returns       : STATUS
 *                  If client CLIENT_GET_BOUQUET_ID_FROM_EPG  is define then
 *                  it returns status OK else ERROR
 ******************************************************************************/
static STATUS EnableBouquetfromApplicationFromClientcfg ( char *file_name, BOOLEAN *is_bouquet_id_from_epg )
{
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    if(f_client_cfg_default_is_bouquet_id_from_epg == CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_BOOLEAN)
    {
        /* Open the client.cfg file */
        ret_val = OpenClientcfgFile(file_name, &file_handle);
        if(ret_val == OK)
        {
            /* Read the Card Bouquet ID */
            if(SYSTEMCONFIG_GetBooleanValue(file_handle,
                    "DEFAULT_TUNING_CONFIGURATION",
                    "CLIENT_GET_BOUQUET_ID_FROM_EPG",
                    (bool *)&f_client_cfg_default_is_bouquet_id_from_epg)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                EPGE_DBG((" [%s] [%d] => #### Error #### unable to read CLIENT_GET_BOUQUET_ID_FROM_EPG from the config file \n\n",__FUNCTION__,__LINE__));
                ret_val = ERROR;
                f_client_cfg_default_is_bouquet_id_from_epg = CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_BOOLEAN;
            }
        }
    }

    if(ret_val == OK)
    {
        *is_bouquet_id_from_epg = (BOOLEAN) f_client_cfg_default_is_bouquet_id_from_epg;
    }

    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : IsLastViewedChannelStoredInNVRAMFromClientcfg
 *  Description   : returns last viewed channel storage in nvram value from client.cfg
 *
 *  Parameters    : is_last_viewed_channel_in_nvram
 *                  Value to indicate if last viewed channel to be stored in nvram
 *  Changes       :
 *  Returns       : STATUS
 *                  If client CLIENT_LAST_VIEWED_CHANNEL_IN_NVRAM  is defined then
 *                  it returns status OK else ERROR
 ******************************************************************************/
static STATUS IsLastViewedChannelStoredInNVRAMFromClientcfg ( char *file_name, BOOLEAN *is_last_viewed_channel_in_nvram )
{
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    if(f_client_cfg_default_is_last_viewed_channel_in_nvram == CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_BOOLEAN)
    {
        /* Open the client.cfg file */
        ret_val = OpenClientcfgFile(file_name, &file_handle);
        if(ret_val == OK)
        {
            /* Read the last channel in nvram config value */
            if(SYSTEMCONFIG_GetBooleanValue(file_handle,
                    "CLIENT_LAST_VIEWED_CHANNEL_IN_NVRAM_FIELD",
                    "CLIENT_LAST_VIEWED_CHANNEL_IN_NVRAM",
                    (bool *)&f_client_cfg_default_is_last_viewed_channel_in_nvram)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                EPGE_DBG((" [%s] [%d] => #### Error #### unable to read CLIENT_LAST_VIEWED_CHANNEL_IN_NVRAM from the config file \n\n",__FUNCTION__,__LINE__));
                ret_val = ERROR;
                f_client_cfg_default_is_last_viewed_channel_in_nvram = CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_BOOLEAN;
            }
        }
    }

    if(ret_val == OK)
    {
        *is_last_viewed_channel_in_nvram = (BOOLEAN) f_client_cfg_default_is_last_viewed_channel_in_nvram;
    }

    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : EnableFrontPanelLEDFromClientcfg
 *  Description   : returns the DISPLAY_ITEM_INFO for LED display from client.cfg
 *
 *  Parameters    : display_info
 *                  on bootup this LED is displayed
 *  Changes       :
 *  Returns       : STATUS
 *                  If client   is define then
 *                  it returns status OK else ERROR
 ******************************************************************************/
static STATUS EnableFrontPanelLEDFromClientcfg ( char *file_name, DISPLAY_ITEM_INFO *display_info)
{
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t int_val = 0;

    if(f_client_cfg_default_display_info_item.type == FP_DISPLAY_ITEM_TYPE_INVALID)
    {
        /* Open the client.cfg file */
        ret_val = OpenClientcfgFile(file_name, &file_handle);
        if(ret_val == OK)
        {
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "DEFAULT_FRONTPANEL_CONFIGURATION",
                    "CLIENT_FRONTPANEL_CONFIGURATION_DATA_TYPE",
                    (uint32_t *)&int_val)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                EPGE_DBG((" [%s] [%d] => #### Error #### unable to read CLIENT_FRONTPANEL_CONFIGURATION_DATA_TYPE from the config file \n\n",__FUNCTION__,__LINE__));
                ret_val = ERROR;
            }
            if(int_val == FP_DISPLAY_ITEM_TYPE_TEXT)
            {
                f_client_cfg_default_display_info_item.type = int_val;

                if((ret_val == OK) && (SYSTEMCONFIG_GetIntegerValue(file_handle,
                        "DEFAULT_FRONTPANEL_CONFIGURATION",
                        "CLIENT_FRONTPANEL_CONFIGURATION_DATA_TEXT_LENGTH",
                        (uint32_t *)&int_val)
                        != SYSTEMCONFIG_STATUS_OK))
                {
                    EPGE_DBG((" [%s] [%d] => #### Error #### unable to read CLIENT_FRONTPANEL_CONFIGURATION_DATA_TEXT_LENGTH from the config file \n\n",__FUNCTION__,__LINE__));
                    ret_val = ERROR;
                }
                if(ret_val == OK)
                {
                    f_client_cfg_default_display_info_item.info.text_info.length = int_val;
                    f_client_cfg_default_display_info_item.info.text_info.text = (USHORT*)malloc(f_client_cfg_default_display_info_item.info.text_info.length);
                }

                if((ret_val == OK) && (SYSTEMCONFIG_GetStringValue(file_handle,
                        "DEFAULT_FRONTPANEL_CONFIGURATION",
                        "CLIENT_FRONTPANEL_CONFIGURATION_DATA_TEXT",
                        (uint32_t *)&int_val, (char *)(f_client_cfg_default_display_info_item.info.text_info.text))
                        != SYSTEMCONFIG_STATUS_OK))
                {
                    EPGE_DBG((" [%s] [%d] => #### Error #### unable to read CLIENT_FRONTPANEL_CONFIGURATION_DATA_TEXT from the config file \n\n",__FUNCTION__,__LINE__));
                    ret_val = ERROR;
                    free((void*)(f_client_cfg_default_display_info_item.info.text_info.text));
                }
            }
            else if(int_val == FP_DISPLAY_ITEM_TYPE_TIME)
            {
                f_client_cfg_default_display_info_item.type = int_val;

                if((ret_val == OK) && (SYSTEMCONFIG_GetIntegerValue(file_handle,
                        "DEFAULT_FRONTPANEL_CONFIGURATION",
                        "CLIENT_FRONTPANEL_CONFIGURATION_DATA_TIME_FORMAT",
                        (uint32_t *)&int_val)
                        != SYSTEMCONFIG_STATUS_OK))
                {
                    EPGE_DBG((" [%s] [%d] => #### Error #### unable to read CLIENT_FRONTPANEL_CONFIGURATION_DATA_TIME_FORMAT from the config file \n\n",__FUNCTION__,__LINE__));
                    ret_val = ERROR;
                }
                if((int_val == HOURS_FORMAT_24) || (int_val == HOURS_FORMAT_12))
                {
                    f_client_cfg_default_display_info_item.info.time_format = int_val;
                }
                else
                {
                    ret_val = ERROR;
                }
            }
            else
            {
                ret_val = ERROR;
            }

            if(ret_val != OK)
            {
                memset(&f_client_cfg_default_display_info_item, 0, sizeof(f_client_cfg_default_display_info_item));
            }
        }
    }

    if(ret_val == OK)
    {
        *display_info = f_client_cfg_default_display_info_item;
    }

    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : GetIgnoreViewingProblemOnValidCWFromClientCfg
 *  Description   : returns the value from client.cfg
 *
 *  Parameters    : file_name, value
 *
 *  Changes       : f_client_cfg_ignore_viewing_problem_on_valid_cw
 *  Returns       : STATUS
 *                  If CLIENT_CLEAR_VIEWING_PROBLEM_ON_VALID_CONTROL_WORD is defined then
 *                  it returns status OK else ERROR
 ******************************************************************************/
static STATUS GetIgnoreViewingProblemOnValidCWFromClientCfg(char *file_name, BOOLEAN *value)
{
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    if(f_client_cfg_ignore_viewing_problem_on_valid_cw == CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_BOOLEAN)
    {
        ret_val = OpenClientcfgFile(file_name, &file_handle);
        if(ret_val == OK)
        {
            if(SYSTEMCONFIG_GetBooleanValue(file_handle,
                                            "CLIENT_CLEAR_VIEWING_PROBLEM_CONFIGURATION",
                                            "CLIENT_CLEAR_VIEWING_PROBLEM_ON_VALID_CONTROL_WORD",
                                            &f_client_cfg_ignore_viewing_problem_on_valid_cw)
                                            != SYSTEMCONFIG_STATUS_OK)
            {
               EPGE_DBG((" [%s] [%d] => #### Error #### unable to read CLIENT_CLEAR_VIEWING_PROBLEM_ON_VALID_CONTROL_WORD from the config file \n\n",
                         __FUNCTION__,__LINE__));
               f_client_cfg_ignore_viewing_problem_on_valid_cw = CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_BOOLEAN;
               ret_val = ERROR;
            }
        }
    }
    if(ret_val == OK)
    {
        *value = (BOOLEAN)f_client_cfg_ignore_viewing_problem_on_valid_cw;
    }
    return ret_val;
}

static STATUS GetLowBatteryMinLowKeyCount(_in_ char *file_name, _out_ ULONG *key_count)
{
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    if (f_client_cfg_default_lbi_low_key_count == CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_INT32)
    {
        /* Open the client.cfg file */
        ret_val = OpenClientcfgFile(file_name, &file_handle);
        if (ret_val == OK)
        {
            /* Read the min low battery key count */
            if (SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "CLIENT_RCU_LOW_BATTERY_CONFIGURATION",
                    "MIN_LOW_BATTERY_EVENT_COUNT",
                    (uint32_t *)&f_client_cfg_default_lbi_low_key_count)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                ret_val = ERROR;
                f_client_cfg_default_lbi_low_key_count = CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_INT32;
                EPGE_DBG(("[%s] [%d] => #### Error #### unable to read MIN_LOW_BATTERY_EVENT_COUNT "
                    "from the config file \n\n", __FUNCTION__,__LINE__));
            }
        }
    }

    if (ret_val == OK)
    {
        *key_count = (ULONG) f_client_cfg_default_lbi_low_key_count;
    }
    return ret_val;
}

static STATUS GetLowBatteryMinFullKeyCount(_in_ char *file_name, _out_ ULONG *key_count)
{
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    if (f_client_cfg_default_lbi_full_key_count == CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_INT32)
    {
        /* Open the client.cfg file */
        ret_val = OpenClientcfgFile(file_name, &file_handle);
        if (ret_val == OK)
        {
            /* Read the min full battery count */
            if (SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "CLIENT_RCU_LOW_BATTERY_CONFIGURATION",
                    "MIN_FULL_BATTERY_EVENT_COUNT",
                    (uint32_t *)&f_client_cfg_default_lbi_full_key_count)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                ret_val = ERROR;
                f_client_cfg_default_lbi_full_key_count = CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_INT32;
                EPGE_DBG(("[%s] [%d] => #### Error #### unable to read MIN_FULL_BATTERY_EVENT_COUNT "
                    "from the config file \n\n", __FUNCTION__,__LINE__));
            }
        }
    }

    if (ret_val == OK)
    {
        *key_count = (ULONG) f_client_cfg_default_lbi_full_key_count;
    }
    return ret_val;
}

static STATUS GetLowBatterySnoozeSec(_in_ char *file_name, _out_ ULONG *snooze_sec)
{
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    if (f_client_cfg_default_lbi_snooze_sec == CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_INT32)
    {
        /* Open the client.cfg file */
        ret_val = OpenClientcfgFile(file_name, &file_handle);
        if (ret_val == OK)
        {
            /* Read the low battery snooze duration */
            if (SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "CLIENT_RCU_LOW_BATTERY_CONFIGURATION",
                    "SNOOZE_SECONDS",
                    (uint32_t *)&f_client_cfg_default_lbi_snooze_sec)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                ret_val = ERROR;
                f_client_cfg_default_lbi_snooze_sec = CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_INT32;
                EPGE_DBG(("[%s] [%d] => #### Error #### unable to read SNOOZE_SECONDS "
                    "from the config file \n\n", __FUNCTION__,__LINE__));
            }
        }
    }

    if (ret_val == OK)
    {
        *snooze_sec = (ULONG) f_client_cfg_default_lbi_snooze_sec;
    }
    return ret_val;
}

static STATUS GetRcuLowBatteryMinPercentage(_in_ char *file_name, _out_ UBYTE *battery_percentage)
{
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t temp_percentage = 0;

    if (f_client_cfg_default_min_rcu_battery_percentage == CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_BYTE)
    {
        /* Open the client.cfg file */
        ret_val = OpenClientcfgFile(file_name, &file_handle);
        if (ret_val == OK)
        {
            /* Read the min full battery count */
            if (SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "CLIENT_RCU_LOW_BATTERY_CONFIGURATION",
                    "MIN_LOW_BATTERY_PERCENTAGE",
                    &temp_percentage)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                ret_val = ERROR;
                EPGE_ERROR_DBG(("[%s] [%d] => #### Error #### unable to read MIN_FULL_BATTERY_EVENT_COUNT "
                    "from the config file \n\n", __FUNCTION__,__LINE__));
            }
            else
            {
                f_client_cfg_default_min_rcu_battery_percentage = (BYTE) temp_percentage;
                ret_val = OK;
            }
        }
    }

    if (ret_val == OK)
    {
        *battery_percentage = f_client_cfg_default_min_rcu_battery_percentage;
    }

    return ret_val;
}

static STATUS IsRcuLowBatteryNotificationNeededOnStandbyOut(_in_ char *file_name, _out_ BOOLEAN *low_battery_notification_on_standbyout)
{
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    if (f_client_cfg_default_low_battery_notification_on_standbyout== CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_BOOLEAN)
    {
        /* Open the client.cfg file */
        ret_val = OpenClientcfgFile(file_name, &file_handle);
        if (ret_val == OK)
        {
            /* Read the low battery notification needed or not value on standby out */
            if (SYSTEMCONFIG_GetBooleanValue(file_handle,
                    "CLIENT_RCU_LOW_BATTERY_CONFIGURATION",
                    "RESET_SNOOZE_ON_STANDBY_OUT",
                    &f_client_cfg_default_low_battery_notification_on_standbyout)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                ret_val = ERROR;
                f_client_cfg_default_low_battery_notification_on_standbyout = CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_BOOLEAN;
                EPGE_ERROR_DBG(("[%s] [%d] => #### Error #### unable to read RESET_SNOOZE_ON_STANDBY_OUT "
                    "from the config file \n\n", __FUNCTION__,__LINE__));
            }
        }
    }

    if (ret_val == OK)
    {
        *low_battery_notification_on_standbyout = (BOOLEAN) f_client_cfg_default_low_battery_notification_on_standbyout;
    }
    return ret_val;
}

static STATUS GetSTBDefaultFriendlyName(_in_ char *file_name, _out_ STB_FRIENDLY_NAME_INFO *stb_friendly_name)
{
    STATUS              ret_val = ERROR;
    uint32_t            int_val = 0;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    static char         default_friendly_name[DEFAULT_FRIENDLY_NAME_PREFIX_LEN + 1] = {0};

    do
    {
        if (NULL != f_client_cfg_stb_friendly_name)
        {
            /* Config read already */
            ret_val = OK;
            break;
        }

        if (OK != OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
        {
            EPGE_ERROR_DBG(("GetSTBDefaultFriendlyName: #### Error #### OpenClientcfgFile () Failed to open file "
                    CLIENT_CONFIG_FILE_NAME));
            file_handle = SYSTEMCONFIG_HANDLE_INVALID;
            break;
        }

        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(file_handle,
                CLIENT_STB_FRIENDLY_NAME_SECTION, "TYPE", &int_val))
        {
            EPGE_ERROR_DBG(("GetSTBDefaultFriendlyName: #### Error #### unable to read TYPE in "
                CLIENT_STB_FRIENDLY_NAME_SECTION" From the config file"));
            ret_val = ERROR;
            break;
        }

        /* Allocate after first config read */
        if (NULL == (f_client_cfg_stb_friendly_name =
            (STB_FRIENDLY_NAME_INFO *)APIMalloc(sizeof(STB_FRIENDLY_NAME_INFO))))
        {
            EPGE_ERROR_DBG(("GetSTBDefaultFriendlyName: #### Error #### Failed to allocate memory"));
            break;
        }

        memset_s(f_client_cfg_stb_friendly_name,
                sizeof(STB_FRIENDLY_NAME_INFO),
                0,
                sizeof(STB_FRIENDLY_NAME_INFO));

        f_client_cfg_stb_friendly_name->friendly_name_type = int_val;

        int_val = DEFAULT_FRIENDLY_NAME_PREFIX_LEN;
        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(file_handle,
                CLIENT_STB_FRIENDLY_NAME_SECTION, "FRIENDLY_NAME", &int_val, default_friendly_name))
        {
            EPGE_ERROR_DBG(("GetSTBDefaultFriendlyName: #### Error #### unable to read FRIENDLY_NAME in "
                CLIENT_STB_FRIENDLY_NAME_SECTION" From the config file"));
            ret_val = ERROR;
            break;
        }
        f_client_cfg_stb_friendly_name->str = default_friendly_name;
        ret_val = OK;
    } while(FALSE);

    if (OK == ret_val)
    {
        *stb_friendly_name = *f_client_cfg_stb_friendly_name;
    }
    else
    {
        /* Free in case of ERROR */
        if (NULL != f_client_cfg_stb_friendly_name)
        {
            APIFree(f_client_cfg_stb_friendly_name);
            f_client_cfg_stb_friendly_name = NULL;
        }
    }
    return ret_val;
}

static STATUS GetBroadcasterNetworkTuneDuration(ULONG *duration)
{
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    if(f_client_cfg_broadcaster_network_tune_duration == CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_INT32)
    {
        ret_val = OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle);
        if(ret_val == OK)
        {
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "CLIENT_BROADCASTER_NETWORK_TUNE",
                    "CLIENT_BROADCASTER_NETWORK_TUNE_DURATION",
                    (uint32_t *)&f_client_cfg_broadcaster_network_tune_duration)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                EPGE_ERROR_DBG(("GetBroadcasterNetworkTuneDuration: #### Error #### unable to read "
                    "CLIENT_BROADCASTER_NETWORK_TUNE_DURATION in CLIENT_BROADCASTER_NETWORK_TUNE From the config file"));
                f_client_cfg_broadcaster_network_tune_duration = CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_INT32;
                ret_val = ERROR;
            }
        }
    }

    if(ret_val == OK)
    {
        *duration = (ULONG) f_client_cfg_broadcaster_network_tune_duration;
    }

    return ret_val;
}

static STATUS GetSystemKeyActionConfig(_out_ SYSTEM_KEY_ACTION_CONFIG **key_action_list, _out_ USHORT *num_action)
{
    STATUS              ret_val = OK;
    uint32_t            int_val = 0;
    char                field_name[DEFAULT_CLIENT_CFG_DATA_SECTION_LEN] = "";
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    UBYTE               key_index = 0;
    static BYTE         f_max_action_list = CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_BYTE;

    do
    {
        if (NULL != f_key_action_list)
        {
            /* Config read already */
            ret_val = OK;
            break;
        }

        if (OK != OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
        {
            EPGE_ERROR_DBG(("GetSystemKeyActionConfig: #### Error #### OpenClientcfgFile () Failed to open file "
                    CLIENT_CONFIG_FILE_NAME));
            file_handle = SYSTEMCONFIG_HANDLE_INVALID;
            break;
        }

        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(file_handle,
                CLIENT_SYSTEM_KEY_ACTION_CONFIG_SECTION, "CLIENT_SYSTEM_KEY_ACTION_COUNT", &int_val))
        {
            EPGE_ERROR_DBG(("GetSystemKeyActionConfig: #### Error #### unable to read CLIENT_SYSTEM_KEY_ACTION_COUNT in "
                CLIENT_SYSTEM_KEY_ACTION_CONFIG_SECTION" From the config file"));
            ret_val = ERROR;
            break;
        }

        if (0 == int_val)
        {
            EPGE_ERROR_DBG(("GetSystemKeyActionConfig: #### Error #### CLIENT_SYSTEM_KEY_ACTION_COUNT is zero in "
                CLIENT_SYSTEM_KEY_ACTION_CONFIG_SECTION" From the config file"));
            ret_val = ERROR;
            break;
        }

        /* Allocate after first config read */
        if (NULL == (f_key_action_list =
            (SYSTEM_KEY_ACTION_CONFIG *)APIMalloc(int_val * sizeof(SYSTEM_KEY_ACTION_CONFIG))))
        {
            EPGE_ERROR_DBG(("GetSystemKeyActionConfig: #### Error #### Failed to allocate memory"));
            ret_val = ERROR;
            break;
        }
        memzero_s(f_key_action_list, (int_val * sizeof(SYSTEM_KEY_ACTION_CONFIG)));

        f_max_action_list = int_val;
        for (key_index = 0; key_index < f_max_action_list; key_index ++)
        {
            int_val = 0;
            (void)snprintf(field_name,
                           DEFAULT_CLIENT_CFG_DATA_SECTION_LEN,
                           "CLIENT_SYSTEM_KEY_ACTION_%d",
                           key_index);
            if (SYSTEMCONFIG_GetIntegerValue(file_handle,
                    field_name,
                    "HDI_KEY",
                    &int_val)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                EPGE_ERROR_DBG(("GetSystemKeyActionConfig: #### Error #### unable to read "
                        "HDI_KEY from %s of the config file", field_name));
                ret_val = ERROR;
                break;
            }
            else
            {
                f_key_action_list[key_index].hdi_key = int_val;
            }

            if (SYSTEMCONFIG_GetIntegerValue(file_handle, field_name, "KEY_DURATION", &int_val) == SYSTEMCONFIG_STATUS_OK)
            {
                f_key_action_list[key_index].duration_in_sec = int_val;
            }

            if (SYSTEMCONFIG_GetIntegerValue(file_handle, field_name, "ACTION_ON_SINGLE_PRESS", &int_val) == SYSTEMCONFIG_STATUS_OK)
            {
                if (int_val < SYSTEM_ACTION_MAX)
                {
                    f_key_action_list[key_index].action_on_single_key = int_val;
                }
                else
                {
                    EPGE_ERROR_DBG(("GetSystemKeyActionConfig: #### Error #### wrong action[%d] for "
                            "ACTION_ON_SINGLE_PRESS configured", int_val));
                    ret_val = ERROR;
                    break;
                }
            }

            if (SYSTEMCONFIG_GetIntegerValue(file_handle, field_name, "ACTION_ON_LONG_PRESS", &int_val) == SYSTEMCONFIG_STATUS_OK)
            {
                if (int_val < SYSTEM_ACTION_MAX)
                {
                    f_key_action_list[key_index].action_on_long_key = int_val;
                }
                else
                {
                    EPGE_ERROR_DBG(("GetSystemKeyActionConfig: #### Error #### wrong action[%d] for "
                            "ACTION_ON_LONG_PRESS configured", int_val));
                    ret_val = ERROR;
                    break;
                }
            }

            if (SYSTEMCONFIG_GetIntegerValue(file_handle, field_name, "ACTION_ON_REPEAT_KEY", &int_val) == SYSTEMCONFIG_STATUS_OK)
            {
                if (int_val < SYSTEM_ACTION_MAX)
                {
                    f_key_action_list[key_index].action_on_repeat_key = int_val;
                }
                else
                {
                    EPGE_ERROR_DBG(("GetSystemKeyActionConfig: #### Error #### wrong action[%d] for "
                            "ACTION_ON_REPEAT_KEY configured", int_val));
                    ret_val = ERROR;
                    break;
                }
            }

            if ((SYSTEM_ACTION_UNKNOWN == f_key_action_list[key_index].action_on_single_key) &&
                (SYSTEM_ACTION_UNKNOWN == f_key_action_list[key_index].action_on_repeat_key) &&
                (SYSTEM_ACTION_UNKNOWN == f_key_action_list[key_index].action_on_long_key))
            {
                EPGE_ERROR_DBG(("GetSystemKeyActionConfig: #### Error #### no action defined for key:%x "
                    CLIENT_SYSTEM_KEY_ACTION_CONFIG_SECTION" From the config file", f_key_action_list[key_index].hdi_key));
                ret_val = ERROR;
                break;
            }

            if ((SYSTEM_ACTION_UNKNOWN != f_key_action_list[key_index].action_on_long_key) &&
                (0 == f_key_action_list[key_index].duration_in_sec))
            {
                EPGE_ERROR_DBG(("GetSystemKeyActionConfig: #### Error #### duration_in_sec not defined for key:%x "
                    CLIENT_SYSTEM_KEY_ACTION_CONFIG_SECTION" From the config file", f_key_action_list[key_index].hdi_key));
                ret_val = ERROR;
                break;
            }
        }
    }  while(FALSE);

    if (ret_val == OK)
    {
        *key_action_list = f_key_action_list;
        *num_action = f_max_action_list;
    }
    else
    {
        APIFree(f_key_action_list);
        f_key_action_list = NULL;
        f_max_action_list = 0;
    }
    return ret_val;
}
#endif /* FEATURE_OPEN_APP_SUPPORT */

/*******************************************************************************
 *
 *  Function Name : CLIENT_ClientSubtitleFont
 *  Description   : returns the subtitle core font from the #define specified.

 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : CORE_FONT  *
 *
 ******************************************************************************/
FONT  *CLIENT_ClientSubtitleFont(void)
{
    FONT *subtitleFont = NULL;

#ifdef CLIENT_SUBTITLE_FONT
    subtitleFont = (FONT *)CLIENT_SUBTITLE_FONT ;
#endif

    return subtitleFont;
}
/*******************************************************************************
 *
 *  Function Name : CLIENT_GetSubtitleFontList
 *  Description   : returns the client subtitle core fonts list from the #define specified.
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : SUBTITLE_FONTS  *
 *
 ******************************************************************************/
SUBTITLE_FONTS  *CLIENT_GetSubtitleFontList(void)
{
    static SUBTITLE_FONTS *subtitle_fonts = {NULL};

#ifdef FEATURE_OPEN_APP_SUPPORT
    subtitle_fonts = CLIENT_GetDynamicFontList();
    if(NULL == subtitle_fonts)
    {
        EPGE_DBG((" [%s] [%d] => #### Error #### Failed to read client_fonts from client.cfg. Try to load from f_SubtitleFontList. \n\n",__FUNCTION__,__LINE__));

#ifdef CLIENT_SUBTITLE_FONT_LIST
        subtitle_fonts = (SUBTITLE_FONTS*) f_SubtitleFontList;
#endif

    }

#else /* if FEATURE_OPEN_APP_SUPPORT is not defined, below code will execute. */

#ifdef CLIENT_SUBTITLE_FONT_LIST
    subtitle_fonts = (SUBTITLE_FONTS*) f_SubtitleFontList;
#endif

#endif/* End of FEATURE_OPEN_APP_SUPPORT */

    return subtitle_fonts;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetSubtitleFontCount
 *  Description   : Number of subtitle font list count that is defined in CLIENT_ClientSubtitleFonts.
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : USHORT
 *
 ******************************************************************************/
USHORT  CLIENT_GetSubtitleFontCount(void)
{
    USHORT  subtitle_font_count = 0;
    SUBTITLE_FONTS *pSubtitle_fonts = NULL;

#ifdef FEATURE_OPEN_APP_SUPPORT
    subtitle_font_count = CLIENT_GetNumDynamicFontsInList();
    pSubtitle_fonts = CLIENT_GetDynamicFontList();

    if( (0 == subtitle_font_count) || (NULL == pSubtitle_fonts) )
    {
        EPGE_DBG((" [%s] [%d] => #### Error #### dynamic fonts count from client.cfg is 0, or subtitle_fonts list form clent.cfg is NULL. Trying to get from CLIENT_SUBTITLE_FONT_LIST(if defined). \n\n",__FUNCTION__,__LINE__));

#ifdef CLIENT_SUBTITLE_FONT_LIST
    subtitle_font_count = sizeof(f_SubtitleFontList)/sizeof(SUBTITLE_FONTS);
#endif

    }

#else/* if FEATURE_OPEN_APP_SUPPORT is not defined, below code will execute. */

#ifdef CLIENT_SUBTITLE_FONT_LIST
    subtitle_font_count = sizeof(f_SubtitleFontList)/sizeof(SUBTITLE_FONTS);
#endif

#endif/* End of FEATURE_OPEN_APP_SUPPORT */

    return subtitle_font_count;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetTeletextTripletList
 *  Description   : returns the client Teletext Triplets data (language, {triplet values}, triplet values count)
 *              from the #define specified.
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : TELETEXT_TRIPLET_DETAILS  *
 *
 ******************************************************************************/
TELETEXT_TRIPLET_DETAILS  *CLIENT_GetTeletextTripletList(void)
{
    static TELETEXT_TRIPLET_DETAILS *teletext_triplet = {NULL};

#ifdef CLIENT_TELETEXT_TRIPLET_LIST
    teletext_triplet = (TELETEXT_TRIPLET_DETAILS*) f_TeletextTripletList;
#endif

    return teletext_triplet;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetTeletextTripletsCount
 *  Description   : Number of languages count for which clinet defined teletext triplet replacement required.
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : USHORT
 *
 ******************************************************************************/
USHORT  CLIENT_GetTeletextTripletsCount(void)
{
    USHORT  teletext_triplets_count = 0;

#ifdef CLIENT_TELETEXT_TRIPLET_LIST
    teletext_triplets_count = sizeof(f_TeletextTripletList)/sizeof(TELETEXT_TRIPLET_DETAILS);
#endif

    return teletext_triplets_count;
}


/******************************************************************************

                              TUNING  RELATED FUNCTION

*******************************************************************************/


/*******************************************************************************
 *
 *  Function Name : CLIENT_NumServicesWithEitSch
 *  Description   : returns the number of services with EIT schedule used by
 *                  during the initialisation of the EIT Services by EPG Engines
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : ULONG
 *
 ******************************************************************************/
ULONG CLIENT_NumServicesWithEitSch (void)
{
    /* Default value to use if not defined, as EPG Engine requires this value */
    ULONG num_services_with_EIT_sch = 140;

    #ifdef CLIENT_NUM_SERVICES_WITH_EIT_SCH
        num_services_with_EIT_sch = CLIENT_NUM_SERVICES_WITH_EIT_SCH;
    #endif

    return num_services_with_EIT_sch;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_BouquetBaseValue
 *  Description   : returns the Bouqet base value which is used by EPG Engines
 *                  to obtain the Bouqet ID
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : USHORT
 *
 ******************************************************************************/
USHORT CLIENT_BouquetBaseValue (void)
{
    STATUS rc = ERROR;
    /* Default value to use if not defined, as EPG Engine requires this value */
    USHORT default_val = (0xFFFF);

#ifdef FEATURE_OPEN_APP_SUPPORT
    rc = BouquetBaseValueFromClientcfg(CLIENT_CONFIG_FILE_NAME,&default_val);
#endif /* FEATURE_OPEN_APP_SUPPORT */

#ifdef CLIENT_BOUQUET_BASE_VALUE
    if(rc != OK)
    {
        default_val = CLIENT_BOUQUET_BASE_VALUE;
    }
#endif

    return default_val;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_BouquetOffset
 *  Description   : returns the Bouqet offset value which is used by EPG Engines
 *                  to obtain the Bouqet ID
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : USHORT
 *
 ******************************************************************************/
USHORT CLIENT_BouquetOffset (void)
{
    STATUS rc = ERROR;
    /* Default value to use if not defined, as EPG Engine requires this value */
    USHORT default_val = (0x7FFF);

#ifdef FEATURE_OPEN_APP_SUPPORT
    rc = BouquetOffsetFromClientcfg(CLIENT_CONFIG_FILE_NAME,&default_val);
#endif /* FEATURE_OPEN_APP_SUPPORT */

#ifdef CLIENT_BOUQUET_BASE_OFFSET
    if(rc!=OK)
    {
       default_val = CLIENT_BOUQUET_BASE_OFFSET;
    }
#endif

    return default_val;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_SubBouquetOffset
 *  Description   : returns the Sub Bouqet offset value which is used by EPG Engines
 *                  to obtain the Bouqet ID
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : USHORT
 *
 ******************************************************************************/
USHORT CLIENT_SubBouquetOffset (void)
{
    STATUS rc = ERROR;
    /* Default value to use if not defined, as EPG Engine requires this value */
    USHORT default_val = (0x0000);

#ifdef FEATURE_OPEN_APP_SUPPORT
    rc = SubBouquetOffsetFromClientcfg(CLIENT_CONFIG_FILE_NAME,&default_val);
#endif /* FEATURE_OPEN_APP_SUPPORT */

#ifdef CLIENT_SUB_BOUQUET_BASE_OFFSET
    if(rc!=OK)
    {
       default_val = CLIENT_SUB_BOUQUET_BASE_OFFSET;
    }
#endif

    return default_val;

}

/*******************************************************************************
 *
 *  Function Name : CLIENT_NumConstantEntryPoints
 *  Description   : returns num of constant entry points in the nvram.
 *                  User editable entry points is excluded.
 *                  This information is currently used by the auto scan module
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : USHORT
 *
 ******************************************************************************/


USHORT
    CLIENT_NumConstantEntryPoints(void)
    {
        USHORT  ret = 0;

        #ifdef CLIENT_CONSTANT_ENTRY_POINTS
                ret = CLIENT_CONSTANT_ENTRY_POINTS;
        #endif

        return ret;
    }

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetServiceScanExcludeNetworkID
 *  Description   : If the CLIENT_SERVICE_SCAN_EXCLUDE_NETWORK_ID is defined
 *                  scanned services will be excluded for defined network ids.
 *                  CLIENT_SERVICE_SCAN_EXCLUDE_NETWORK_ID is an array of
 *                  network ids for which scanned services will not be included.
 *
 *  Parameters    : num_of_item
 *                  scan_exclude_network_id
 *
 *  Returns       : STATUS
 *                  If client CLIENT_SERVICE_SCAN_EXCLUDE_NETWORK_ID is define
 *                  returns status OK else ERROR
 ******************************************************************************/
STATUS
    CLIENT_GetServiceScanExcludeNetworkID(_out_ USHORT *num_of_item,
                                        _out_ USHORT **scan_exclude_network_id)
{
    STATUS status = ERROR;

#ifdef CLIENT_SERVICE_SCAN_EXCLUDE_NETWORK_ID
    static USHORT  client_scan_exclude_network_id[] = CLIENT_SERVICE_SCAN_EXCLUDE_NETWORK_ID;

    if((scan_exclude_network_id != NULL) && ( num_of_item != NULL))
    {
        *scan_exclude_network_id = client_scan_exclude_network_id;
        *num_of_item = NELEMENTS(client_scan_exclude_network_id);
        status = OK;
    }
#endif
    return status;
}

ULONG CLIENT_GetBroadcasterNetworkTuneDuration(void)
{
    ULONG duration = 0;
    STATUS status = ERROR;

#ifdef FEATURE_OPEN_APP_SUPPORT
    status = GetBroadcasterNetworkTuneDuration(&duration);
#endif

#ifdef CLIENT_DEFAULT_BROADCASTER_NETWORK_TUNE_DURATION
    if (status != OK)
    {
        duration = CLIENT_DEFAULT_BROADCASTER_NETWORK_TUNE_DURATION;
    }
#endif

    return duration;
}

STATUS
    CLIENT_GetHomeNetworkInfoIndex(_out_ USHORT **client_index, _out_ USHORT *num_of_home_nw)
{
    STATUS  status = 0;

#ifdef CLIENT_HOME_NETWORK_INFO_INDICES
{
    static USHORT  client_nw_index[] = CLIENT_HOME_NETWORK_INFO_INDICES;

    if((client_index != NULL) && ( num_of_home_nw != NULL))
    {
        *client_index = client_nw_index;
        *num_of_home_nw = NELEMENTS(client_nw_index);
        status = OK;
    }
}
#elif (defined CLIENT_HOME_NETWORK_INFO_INDEX)
    static USHORT client_nw_index = CLIENT_HOME_NETWORK_INFO_INDEX;

    if((client_index != NULL) && ( num_of_home_nw != NULL))
    {
        *client_index = &client_nw_index;
        *num_of_home_nw = 1;
        status = OK;
    }
#endif

    return status;
}

UBYTE
    CLIENT_GetPersonalAreaForDynamicBATPid(void)
     {
          UBYTE  personal_area = 0;

         #ifdef CLIENT_PERSONAL_AREA_FOR_DYNAMIC_BAT_PID
            personal_area = CLIENT_PERSONAL_AREA_FOR_DYNAMIC_BAT_PID;
         #endif

         return personal_area;
     }

USHORT
    CLIENT_GetPersonalBitForDynamicBATPid(void)
     {
          USHORT  personal_bit = 0;

         #ifdef CLIENT_PERSONAL_BIT_FOR_DYNAMIC_BAT_PID
            personal_bit = CLIENT_PERSONAL_BIT_FOR_DYNAMIC_BAT_PID;
         #endif

         return personal_bit;
     }

/* Function to get the non standard BAT PID's value */
STATUS
    CLIENT_GetGhostBATPid(TABLE_TYPE_PID *table_type_pid)
    {
        STATUS rc = ERROR;

        #ifdef CLIENT_GHOST_BAT_PID
            TABLE_TYPE_PID table_typepid_def[] = {CLIENT_GHOST_BAT_PID};
            if( table_type_pid != NULL )
            {
                memcpy(table_type_pid, table_typepid_def, sizeof(TABLE_TYPE_PID)*2);
                rc = OK;
            }
        #endif

        return rc;
    }

USHORT
    CLIENT_GetMaxTablePidInfo(void)
     {
          USHORT  max_table_pid_info = 0;

         #ifdef CLIENT_MAX_TABLE_PID_INFO
            max_table_pid_info = CLIENT_MAX_TABLE_PID_INFO;
         #endif

         return max_table_pid_info ;
     }

/* Function to get the non standard Table PID's value */
STATUS
    CLIENT_GetTablePidData(USHORT client_index, TABLE_TYPE_PID *table_typepid)
    {
        STATUS rc = ERROR;

        #ifdef CLIENT_TABLE_TYPE_PID_DATA
            TABLE_TYPE_PID table_typepid_def[] = {CLIENT_TABLE_TYPE_PID_DATA};
            if( table_typepid != NULL )
            {
                *table_typepid = table_typepid_def[client_index] ;
                rc = OK;
            }
        #endif

        return rc;
    }

BOOLEAN
    CLIENT_EnableChannelStackingLNBFSupport(void)
    {
        BOOLEAN ret = FALSE;

       #ifdef CLIENT_ENABLE_CHANNEL_STACKING_LNBF_SUPPORT
            ret = CLIENT_ENABLE_CHANNEL_STACKING_LNBF_SUPPORT;
       #endif

       return ret;
    }

BOOLEAN
    CLIENT_ResetTuningParamsOnLNBChange(void)
    {
      BOOLEAN ret = FALSE;
       #ifdef CLIENT_RESET_TUNING_PARAMS_ON_LNB_CHANGE
            ret = CLIENT_RESET_TUNING_PARAMS_ON_LNB_CHANGE;
       #endif
       return ret;
    }
STATUS
    CLIENT_GetSATCRUserBandFrequencies(USHORT *user_frequncies)
    {
        STATUS rc = ERROR;

        #ifdef CLIENT_DEFAULT_USERBAND_FREQUENCIES
            USHORT client_index = 0;
            USHORT def_user_frequncies[MAX_USERBAND] = CLIENT_DEFAULT_USERBAND_FREQUENCIES;
            if( user_frequncies != NULL )
            {
                for(client_index = 0; client_index < MAX_USERBAND; client_index++)
                {
                    user_frequncies[client_index] = def_user_frequncies[client_index];
                }
                rc = OK;
            }
        #endif

        return rc;
    }

STATUS
    CLIENT_GetDefaultSATCRUserbandFrequencyToTunerMap(UBYTE *tuner_map)
    {
        STATUS rc = ERROR;

        #ifdef CLIENT_DEFAULT_SATCR_USERBAND_FREQUENCY_TO_TUNER_MAP
            USHORT client_index = 0;
            UBYTE def_tuner_map[MAX_USERBAND] = CLIENT_DEFAULT_SATCR_USERBAND_FREQUENCY_TO_TUNER_MAP;
            if( tuner_map != NULL )
            {
                for(client_index = 0; client_index < MAX_USERBAND; client_index++)
                {
                    tuner_map[client_index] = def_tuner_map[client_index];
                }
                rc = OK;
            }
        #endif

        return rc;
    }

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetHomeNetworkIndex
 *  Description   : get the Home transponder index for auto scan at boot up time.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : ULONG priority
 *
 ******************************************************************************/

UBYTE CLIENT_GetHomeNetworkIndex(void)
{
    UBYTE home_network_index = 0;
    #ifdef CLIENT_HOME_NETWORK_INDEX
    home_network_index  =   CLIENT_HOME_NETWORK_INDEX;
    #endif

    return home_network_index;


}

/*******************************************************************************
 *
 *  Function Name : CLIENT_DefaultOriginalNetworkID
 *  Description   : Default n/w id used in Locator Object
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : USHORT
 *
 ******************************************************************************/

USHORT
    CLIENT_DefaultOriginalNetworkID(void)
{
    USHORT nw_id = INVALID_NETWORK_ID;

    #ifdef CLIENT_CABLE_VOD_DEFAULT_ORIGINAL_NETWORK_ID
            nw_id = CLIENT_CABLE_VOD_DEFAULT_ORIGINAL_NETWORK_ID;
    #endif

    return nw_id;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetSNTPServerConfig
 *  Description   : Get the default SNTP Server config defined by client.
 *
 *  Parameters    : Sntp config data. made void** to avoid inclusion of
 *                  apirtc.h in all files including clientdef.h.
 *                  For structure details see apirtc.h
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
void
    CLIENT_GetSNTPServerConfig(void** sntp_config)
    {

        SNTPC_CONFIG* config = NULL;

        #ifdef SNTP_SERVER_MODE
            f_sntp_config.op_mode = SNTP_SERVER_MODE;

            if(f_sntp_config.op_mode == SNTP_SERVER_MODE_UNICAST)
            {
            #ifdef UNICAST_SNTP_SERVER_DETAILS
                f_sntp_config.config.unicast = f_unicast_sntp_config;
                config = &f_sntp_config;
            #endif
            }
        #endif

        *sntp_config = (SNTPC_CONFIG*)config;

    }

/*******************************************************************************
 *
 *  Function Name : CLIENT_OverRideTimeOffsetFromTOT
 *  Description   : returns the boolean value true if the time-offset of the NVRAM
 *                  general settings has to be overriden by time offset recived
 *                  through TOT.
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
BOOLEAN
    CLIENT_OverrideTimeOffsetFromTOT(void)
    {
        BOOLEAN override = FALSE;

        #ifdef CLIENT_OVERRIDE_TIMEOFFSET_FROM_TOT
        override = CLIENT_OVERRIDE_TIMEOFFSET_FROM_TOT;
        #endif

        return override;
    }

/*******************************************************************************
 *
 *  Function Name : CLIENT_IgnoreViewingProblemOnValidCW
 *  Description   : returns the boolean value true if the feature
 *                       CLIENT_CLEAR_VIEWING_PROBLEM_ON_VALID_CONTROL_WORD has been enabled
 *                       for the project. This should be True if there is a requirement
 *                       to ignore the viewing problems if the verifier can generate valid CW status
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
BOOLEAN CLIENT_IgnoreViewingProblemOnValidCW(void)
{
    BOOLEAN ignore = FALSE;
    STATUS status = ERROR;

#ifdef FEATURE_OPEN_APP_SUPPORT
    status = GetIgnoreViewingProblemOnValidCWFromClientCfg(CLIENT_CONFIG_FILE_NAME, &ignore);
#endif /* FEATURE_OPEN_APP_SUPPORT */

#ifdef CLIENT_CLEAR_VIEWING_PROBLEM_ON_VALID_CONTROL_WORD
    if(status != OK)
    {
        ignore = CLIENT_CLEAR_VIEWING_PROBLEM_ON_VALID_CONTROL_WORD;
    }
#endif
    return ignore;
}

/*****************************************************************************************************************************************************

                                                                BLOCKED  RELATED FUNCTION

*****************************************************************************************************************************************************/



/*******************************************************************************
 *
 *  Function Name : CLIENT_BlockedChannelOverrideTimeout
 *  Description   : returns the default blocked channel override time out value in secs
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : int
 *
 ******************************************************************************/
ULONG CLIENT_BlockedChannelOverrideTimeout (void)
{
    /* Default value to use if not defined, as EPG Engine requires this value */
    ULONG blocked_channel_override_timeout = 120;

    #ifdef CLIENT_BLOCKED_CHANNEL_OVERRIDE_TIMEOUT
        blocked_channel_override_timeout = CLIENT_BLOCKED_CHANNEL_OVERRIDE_TIMEOUT;
    #endif

    return blocked_channel_override_timeout;
}


/*****************************************************************************************************************************************************

                                                                EPG SETTINGS RELATED FUNCTION

*****************************************************************************************************************************************************/

/*******************************************************************************
 *
 *  Function Name : CLIENT_ParentalRatingOverrideTimeout
 *  Description   : returns the default parental rating override time out value in secs
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : int
 *
 ******************************************************************************/
LONG CLIENT_ParentalRatingOverrideTimeout (void)
{
    /* Default value to use if not defined, as EPG Engine requires this value */
    LONG parental_rating_override_timeout = 120;

    #ifdef CLIENT_PARENTAL_RATING_OVERRIDE_TIMEOUT
        parental_rating_override_timeout = CLIENT_PARENTAL_RATING_OVERRIDE_TIMEOUT;
    #endif

    return parental_rating_override_timeout;
}


/*******************************************************************************
 *
 *  Function Name : CLIENT_GetDefaultAverageBitRate
 *  Description   : returns the avarage bit rate from the #define specified.

 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : LONG
 *
 ******************************************************************************/
LONG CLIENT_GetDefaultAverageBitRate (void)
{
    /* Default value to use if not defined, as EPG Engine requires this value */
    LONG bit_rate = 3000000;

    #ifdef CLIENT_DEFAULT_BITRATE
        bit_rate = CLIENT_DEFAULT_BITRATE;
    #endif

    return bit_rate;
}

#if 0
USHORT CLIENT_GetPPVGracePeriod ()
{
    /* Default value to use if not defined, as EPG Engine requires this value */
    USHORT grace_period_time = 0;

    #ifdef PPV_RECORD_GRACE_PERIOD
        grace_period_time = PPV_RECORD_GRACE_PERIOD;
    #endif

    return grace_period_time;
}
#endif

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetRBCleanupStartTime
 *  Description   : returns the RB cleanup start time from the #define specified.
 *                  The RB cleanup is done after specified delay.Engine suggestes
 *                  to keep the delay as default 0.
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : USHORT
 *
 ******************************************************************************/
USHORT CLIENT_GetRBCleanupStartTime(void)
{
    USHORT    start_time = 0;

    #ifdef CLIENT_RB_CLEANUP_START_TIME
        start_time = CLIENT_RB_CLEANUP_START_TIME;
    #endif

    return start_time;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetRBAllowedServiceTypes
 *  Description   : returns the RB allowed service types from #define specified.

 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : LONG
 *
 ******************************************************************************/
LONG CLIENT_GetRBAllowedServiceTypes (void)
{
    LONG    service_mask = 0x00000001;

    #ifdef CLIENT_DEFAULT_RB_SERVICES
        service_mask = CLIENT_DEFAULT_RB_SERVICES;
    #endif

    return service_mask;
}




USHORT CLIENT_GetLedDisplayTimeout (void)
{
    USHORT    timeout = 10;

    #ifdef CLIENT_DEFAULT_LED_CHANNEL_NUMBER_DISPLAY_TIMEOUT
        timeout = CLIENT_DEFAULT_LED_CHANNEL_NUMBER_DISPLAY_TIMEOUT;
    #endif

    return timeout;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_IsSingleSILanguageSupported
 *  Description   : If Single SI feature is supported then  SI change is not allowed from EPG.
 *               The box language  will not be applied as SI language
 *  Parameters    : none
 *  Changes       :
 *  Returns       : return TRUE if single SI is supported else FALSE
 *
 ******************************************************************************/
BOOLEAN  CLIENT_IsSingleSILanguageSupported(void)
{

    BOOLEAN  ret = FALSE;

#ifdef CLIENT_SINGLE_SI_LANGUAGE_SUPPORTED
    ret = CLIENT_SINGLE_SI_LANGUAGE_SUPPORTED;
#endif

    return ret;
}

BOOLEAN
    CLIENT_IncreaseSubGenreRange(void)
    {
        BOOLEAN enable = FALSE;

        #ifdef CLIENT_INCREASE_SUBGENRE_RANGE
            enable = CLIENT_INCREASE_SUBGENRE_RANGE;
        #endif

        return enable;
    }

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetDefaultResolutionListSize
 *  Description : Returns the no of supported resolutions
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS
    CLIENT_GetDefaultResolutionListSize(USHORT *list_size)
{
    STATUS status   =   ERROR;

#ifdef CLIENT_SUPPORTED_RESOLUTION
    UBYTE res[] = {CLIENT_SUPPORTED_RESOLUTION};
    if (list_size != NULL)
    {
        *list_size = sizeof(res)/sizeof(UBYTE);

        if (*list_size > EPGE_NV_MAX_USER_VIDEO_MODES)
        {
            *list_size = EPGE_NV_MAX_USER_VIDEO_MODES;
        }

        status = OK ;
    }
#endif

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetDefaultResolutionList
 *  Description : Returns the supported resolution types
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS
    CLIENT_GetDefaultResolutionList(UBYTE *client_supported_resolution)
{
    STATUS status   =   ERROR;

#ifdef CLIENT_SUPPORTED_RESOLUTION
    UBYTE   res_index = 0;
    USHORT list_size = 0;
    UBYTE res[] = {CLIENT_SUPPORTED_RESOLUTION};

    CLIENT_GetDefaultResolutionListSize(&list_size);
    if (client_supported_resolution != NULL)
    {
        for (res_index = 0 ; res_index < list_size; res_index++)
        *(client_supported_resolution + res_index )  = res[res_index];
        status = OK ;
    }
#endif

    return status;
}


/* Time stamp difference to enter into fast channel zap mode in milliseconds */
ULONG CLIENT_DefaultFastZapTimeDuration(void)
{
    ULONG fast_zap_duration = 0;

    #ifdef CLIENT_TIME_DURATION_FASTZAPPING
        fast_zap_duration = CLIENT_TIME_DURATION_FASTZAPPING;
    #endif

    return fast_zap_duration;
}

/* Time delay to tune in fast channel zap mode in milliseconds */
ULONG CLIENT_DefaultFastZapTimerDelay(void)
{
    ULONG fast_zap_delay = 0;

    #ifdef CLIENT_TIME_DELAY_FASTZAPPING
        fast_zap_delay = CLIENT_TIME_DELAY_FASTZAPPING;
    #endif

    return fast_zap_delay;
}

/* Time delay to log AMS tune info in milliseconds */
LONG CLIENT_GetAMSLiveTuneInitiateTimerDelay(void)
{
    LONG live_tune_initiate_delay = -1;

    #ifdef CLIENT_TIME_DELAY_AMS_LIVE_TUNE_INITIATE
        live_tune_initiate_delay = CLIENT_TIME_DELAY_AMS_LIVE_TUNE_INITIATE;
    #endif

    return live_tune_initiate_delay;
}

/* Delay in seconds before notifying the application about signal loss.*/
USHORT
    CLIENT_GetTimeoutSignalLockNotification(void)
{
    USHORT time_out_value = 5;

    #ifdef CLIENT_TIMEOUT_FOR_SIGNAL_LOCK_NOTIFICATION
            time_out_value = CLIENT_TIMEOUT_FOR_SIGNAL_LOCK_NOTIFICATION;
    #endif

    return time_out_value;
}

USHORT CLIENT_GetAdditionalTimeoutSignalLockNotification(void)
{
    USHORT time_out_value = 0;

    #ifdef CLIENT_ADDITIONAL_TIMEOUT_FOR_SIGNAL_LOCK_NOTIFICATION
            time_out_value = CLIENT_ADDITIONAL_TIMEOUT_FOR_SIGNAL_LOCK_NOTIFICATION;
    #endif

    return time_out_value;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetTimeoutSignalLockNotificationByTunerType
 *  Description   : Delay in seconds before notifying the application about signal
 *                  loss for the frontend and frontend sub type.
 *
 *  Parameters    : _in_ FRONTEND_TYPE tuner type
 *                  _in_ FRONTEND_SUB_TYPE tuner_sub_type
 *                  _out_ USHORT timeout value
 *  Changes       :
 *  Returns       : ERROR if CLIENT_TIMEOUT_FOR_SIGNAL_LOCK_BY_TUNER_TYPE not defined
 *                        or if the frontend type/sub type combo not found else
 *                  OK on success.
 *
 ******************************************************************************/
STATUS CLIENT_GetTimeoutSignalLockNotificationByTunerType(_in_ FRONTEND_TYPE tuner_type,
    _in_ FRONTEND_SUB_TYPE tuner_sub_type, _out_ USHORT *timeout)
{
    STATUS status = ERROR;

#ifdef CLIENT_TIMEOUT_FOR_SIGNAL_LOCK_BY_TUNER_TYPE
    SIGNAL_LOCK_TIMEOUT_INFO timeout_info[] = CLIENT_TIMEOUT_FOR_SIGNAL_LOCK_BY_TUNER_TYPE;
    UBYTE count = 0;

    for (count = 0; count < (sizeof(timeout_info)/sizeof(SIGNAL_LOCK_TIMEOUT_INFO)); count++)
    {
        if( (tuner_type == timeout_info[count].tuner_type) &&
            (tuner_sub_type == timeout_info[count].tuner_sub_type))
        {
            *timeout = timeout_info[count].timeout;
            status = OK;
            break;
        }
    }
#endif

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_ImageRunningFromRAM
 *  Description   : returns the boolean value true if the software image is
 *                  running from RAM, else false.
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
BOOLEAN
    CLIENT_ImageRunningFromRAM(void)
    {
        BOOLEAN from_ram = TRUE;

        #ifdef CLIENT_IMAGE_RUNNING_FROM_RAM
        from_ram = CLIENT_IMAGE_RUNNING_FROM_RAM;
        #endif

        #if defined(WIN32) || defined(MHDK_STBS)
        from_ram = FALSE;
        #endif

        return from_ram;
    }

/*******************************************************************************
 *
 *  Function Name : CLIENT_SetKeyRepeatPeriod
 *  Description   : This function controls the automatic key repeat characteristics
 *
 *  Parameters    : _OUT_ UBYTE *hold_time and _OUT_ UBYTE *repeat_period
 *  Changes       :
 *  Returns       : OK
 *                  ERROR
 *
 ******************************************************************************/
STATUS CLIENT_SetKeyRepeatPeriod(UBYTE *hold_time, UBYTE *repeat_period)
{
    STATUS status = ERROR;

    #ifdef CLIENT_KEY_REPEAT_PERIOD
        KEY_PERIOD key_value    =   CLIENT_KEY_REPEAT_PERIOD;
        *hold_time = key_value.hold_time;
        *repeat_period = key_value.repeat_period;
        status = OK;
    #endif

    return status;

}

/*******************************************************************************
 *
 *  Function Name : CLIENT_IsIAppLegacyKeyHandlingEnabled
 *  Description   :This macro need to be defined to true when legacy key event notifications
 *  need to be given for IApp (for FEATURE_LONG_REPEAT_KEY_SUPPORT defined projects).
 *  Else IApp will not get any repeat key events. And only one key event will reach IAPP
 *  for press and hold scenarios.
 *
 *  Parameters    : Boolean: TRUE / FALSE
 *  Returns       : None
 *
 ******************************************************************************/
void CLIENT_IsIAppLegacyKeyHandlingEnabled(_out_ BOOLEAN *is_enabled)
{
    #ifdef CLIENT_IAPP_LEGACY_KEY_HANDLING_ENABLED
        *is_enabled = CLIENT_IAPP_LEGACY_KEY_HANDLING_ENABLED ;
    #else
        *is_enabled = FALSE;
    #endif
}

void CLIENT_IsIAppLegacyKeyReleaseRequired (_out_ BOOLEAN *is_key_release_req)
{
#ifdef CLIENT_IAPP_LEGACY_KEY_RELEASE_REQUIRED
        *is_key_release_req = CLIENT_IAPP_LEGACY_KEY_RELEASE_REQUIRED ;
#else
        *is_key_release_req = FALSE;
#endif
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_ConfigureProxyserver
 *  Description   : This function gives proxy server settings.
 *
 *  Parameters    : _OUT_ PROXY_SERVER
 *  Changes       :
 *  Returns       : OK
 *                  ERROR
 *
 ******************************************************************************/

STATUS CLIENT_ConfigureProxyserver(PROXY_SERVER *proxy_settings)
{
#ifdef CLIENT_PROXY_SERVER_SETTING
    PROXY_SERVER proxy =  CLIENT_PROXY_SERVER_SETTING;
    memcpy(proxy_settings , &proxy, sizeof(PROXY_SERVER));
#else
    proxy_settings->port = 0;                                    /*Port*/
    proxy_settings->secure_port = 0;                 /*secure Port*/
    *(char *)proxy_settings->server_domain = '\0';  /*Server domain*/
#endif /*end of CLIENT_PROXY_SERVER_SETTING*/

#ifdef MHDK_STBS
    if(proxy_settings != NULL)
    {
        if(!(getProxyFromMiddlewareConfig(proxy_settings)))
        {
            proxy_settings->port = 0;
            proxy_settings->secure_port = 0;
            *(char *)proxy_settings->server_domain = '\0';
        }
    }
#endif /*MHDK_STBS*/


    return OK;
}

BOOLEAN
    CLIENT_EnableCountryCodeMapper(void)
     {
          BOOLEAN  client_country_code_mapper = FALSE;

         #ifdef CLIENT_GET_COUNTRY_CODE_MAPPER
            client_country_code_mapper = CLIENT_GET_COUNTRY_CODE_MAPPER;
         #endif

         return client_country_code_mapper ;
     }

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetWifiRegulatoryDomain
 *  Description   :This function is used to get the wifi regulatory domain configured
 *  in the client.h corresponding to the dvb country code
 *
 *
 *  Parameters    : dvb_country_code: 3 byte dvb country code [in]
 *                  wifi_domain : wifi regulatory domain corresponding to the dvb country code.
 *  Returns       : STATUS : OK - if wifi domain is found from the mapper table.
 *                           ERROR - if not able to find wifi domain from mapper.
 *
 ******************************************************************************/
STATUS
    CLIENT_GetWifiRegulatoryDomain(_in_ COUNTRY_CODE *dvb_country_code,_out_ UBYTE *wifi_domain)
     {
        STATUS ret_status = ERROR;
#ifdef CLIENT_DVB_WIFI_COUNTRY_CODE_MAPPER
        USHORT count = 0;
        if ((NULL != wifi_domain) && (NULL != dvb_country_code))
        {
            for (count = 0; count < (sizeof(f_client_dvb_wifi_country_code_mapper)/sizeof(DVB_WIFI_COUNTRY_CODE_CONFIG)); count++)
            {
                if (memcmp(&f_client_dvb_wifi_country_code_mapper[count].dvb_country_code, dvb_country_code, sizeof(COUNTRY_CODE)) == 0)
                {
                    memcpy(wifi_domain,&f_client_dvb_wifi_country_code_mapper[count].wifi_domain, WIFI_REGULATORY_DOMAIN_MAX_LENGTH);
                    ret_status = OK;
                    break;
                }
            }
        }
#endif
        return ret_status ;
     }

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetDefaultCountryCodeForWifiRegulatoryDomain
 *  Description   :This function is used to get the default country code for wifi regulatory domain
 *
 *
 *  Parameters    : dvb_country_code: 3 byte dvb country code [in]
  *  Returns       : STATUS : OK - if default country code is found in client.h.
 *                           ERROR - if country code is not found in client.h..
 *
 ******************************************************************************/

STATUS CLIENT_GetDefaultCountryCodeForWifiRegulatoryDomain ( _out_ COUNTRY_CODE *dvb_country_code )
{
    STATUS ret_status = ERROR;
#ifdef CLIENT_DEFAULT_COUNTRY_CODE_FOR_WIFI
    if (NULL != dvb_country_code)
    {
        memcpy(dvb_country_code,CLIENT_DEFAULT_COUNTRY_CODE_FOR_WIFI, sizeof(COUNTRY_CODE));
        ret_status = OK;
    }
#endif
    return ret_status ;
}

/*****************************************************************************************************************************************************

                                                                CA RELATED FUNCTION

*****************************************************************************************************************************************************/



/*******************************************************************************
 *
 *  Function Name : CLIENT_GetCaHoleSkipLength
 *  Description   : returns the Ca holw skip length from the #define specified.

 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : USHORT
 *
 ******************************************************************************/
USHORT CLIENT_GetCaHoleSkipLength (void)
{
    /* Default value to use if not defined, as EPG Engine requires this value */
    USHORT skip_length = 122;

    #ifdef CLIENT_CA_HOLE_SKIP_LENGTH
        skip_length = CLIENT_CA_HOLE_SKIP_LENGTH;
    #endif
    return skip_length;
}




USHORT CLIENT_GetNumCASubscriberAccounts(void)
{
    USHORT num = 1;

#ifdef CLIENT_NUM_CA_SUBSCRIBER_ACCOUNTS
    num = CLIENT_NUM_CA_SUBSCRIBER_ACCOUNTS;
#endif

    return num;
}

STATUS
    CLIENT_GetCAMessagePriorityTable(APP_CA_MSG_PRIORITY_AND_TEXT* engine_table_ptr, USHORT* size)
    {

#if defined (CLIENT_CA_MSG_PRIORITY_TABLE_SIZE) && defined (CLIENT_CA_MSG_PRIORITY_TABLE_VALUE)

    APP_CA_MSG_PRIORITY_AND_TEXT client_ca_msg_table[CLIENT_CA_MSG_PRIORITY_TABLE_SIZE] = CLIENT_CA_MSG_PRIORITY_TABLE_VALUE;


        if ((CLIENT_CA_MSG_PRIORITY_TABLE_SIZE > 0) && (CLIENT_CA_MSG_PRIORITY_TABLE_SIZE <= *size))
        {
            memset(engine_table_ptr, 0,
                    sizeof(APP_CA_MSG_PRIORITY_AND_TEXT)*(*size));

            memcpy(engine_table_ptr, client_ca_msg_table,
                    sizeof(APP_CA_MSG_PRIORITY_AND_TEXT)*CLIENT_CA_MSG_PRIORITY_TABLE_SIZE);

            *size = CLIENT_CA_MSG_PRIORITY_TABLE_SIZE;
        }
#endif
        return OK;
    }

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetRatingForForcedCAPIN
 *  Description   : Retuns the ca pin force tuning rating

 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : UBYTE Ca pin rating
 *
 ******************************************************************************/

UBYTE CLIENT_GetRatingForForcedCAPIN(void)
{
    UBYTE ca_pin_rating = 255;
    #ifdef CLIENT_CA_PIN_ENABLED_PARENTAL_RATING
        ca_pin_rating = CLIENT_CA_PIN_ENABLED_PARENTAL_RATING;
    #endif
    return ca_pin_rating;
}

/************************************************************************************************************************************************/
/*                   Dolby Digital Settings                             */
/************************************************************************************************************************************************/

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetConstrainImageSizePort
 *
 *  Description   : If the macro CLIENT_CONSTRAIN_IMAGE_SIZE_PORT is defined, client
 *                  specific value is used Otherwise default value is used
 *                  to constrain the image for the given port
 *
 *  Parameters    : UBYTE* no_of_ports
 *                  CONSTRAIN_IMAGE_SIZE_PORT** constrain_size
 *
 *  Returns       : STATUS
 *                  if success returns OK, else ERROR
 ******************************************************************************/

STATUS
    CLIENT_GetConstrainImageSizePort(_out_ UBYTE* no_of_ports,
        _out_ CONSTRAIN_IMAGE_SIZE_PORT** constrain_size)
    {
        STATUS  status = ERROR;
 #ifdef CLIENT_CONSTRAIN_IMAGE_SIZE_PORT
        static CONSTRAIN_IMAGE_SIZE_PORT default_constrain_size[] = CLIENT_CONSTRAIN_IMAGE_SIZE_PORT;
 #else
       static CONSTRAIN_IMAGE_SIZE_PORT default_constrain_size[] =
                                                {
                                                    {DVI_AV_PORT, 0, 0},
                                                    {HDMI_AV_PORT,  0,   0},
                                                    {RGBHV_AV_PORT, 720, 576},
                                                    {YPrPb_AV_PORT, 720, 576},
                                                    {SD_AV_PORT, 720, 576}
                                                };
 #endif
        if ((no_of_ports != NULL) && (constrain_size != NULL))
        {
            *no_of_ports = NELEMENTS(default_constrain_size);
            *constrain_size = (CONSTRAIN_IMAGE_SIZE_PORT*)default_constrain_size;
            status = OK;
        }
        return status;
    }

/*****************************************************************************************************************************************************

                                                                NVRAM RELATED FUNCTION

*****************************************************************************************************************************************************/

#ifndef FEATURE_EPGE_NVRAM_TLV_FORMAT

STATUS Client_GetNvramResetItems(_in_out_ NVRAM_RESET_SETTINGS *pstreset_settings)
{
    STATUS status = ERROR;

#ifdef CLIENT_NVRAM_RESET_ITEMS
    NVRAM_RESET_SETTINGS nvram_reset_items[NV_MAX_ITEM] = CLIENT_NVRAM_RESET_ITEMS;
    if (pstreset_settings != NULL)
    {
        memcpy((void *)pstreset_settings, (void *)nvram_reset_items, (size_t)sizeof(nvram_reset_items));
    }
    status = OK;
#endif /*CLIENT_NVRAM_RESET_ITEMS*/

    return status;
}

#endif /*FEATURE_EPGE_NVRAM_TLV_FORMAT*/

ULONG
    CLIENT_GetNVRAMResetMask(void)
    {
        ULONG nvram_reset_mask = 0x00;

        #ifdef CLIENT_NVRAM_RESET_MASK
            nvram_reset_mask = CLIENT_NVRAM_RESET_MASK;
        #endif

        return nvram_reset_mask;
    }

/*******************************************************************************
 *
 *  Function Name : CLIENT_IsLastViewedChannelStoredInNVRAM
 *  Description   : returns last viewed channel is stored in NVRAM or not
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : TRUE -- last viewed channel stored in NVRAM
 *              FALSE -- last viewed channel NOT stored in NVRAM
 *
 ******************************************************************************/
BOOLEAN CLIENT_IsLastViewedChannelStoredInNVRAM(void)
{
    STATUS rc = ERROR;
    BOOLEAN ret = TRUE;

#ifdef FEATURE_OPEN_APP_SUPPORT
    rc = IsLastViewedChannelStoredInNVRAMFromClientcfg(CLIENT_CONFIG_FILE_NAME,&ret);
#endif /* FEATURE_OPEN_APP_SUPPORT */

#ifdef CLIENT_LAST_VIEWED_CHANNEL_IN_NVRAM
    if(rc != OK)
    {
        ret = CLIENT_LAST_VIEWED_CHANNEL_IN_NVRAM;
    }
#endif

    return ret;
}

/********************************************************************************

                        LED RELATED FUNCTION

*********************************************************************************/

/*  In client.h
    Define BMAIL_LED_EXCLUDE_DESTINATION_LIST and BMAIL_LED_EXCLUDE_DESTINATION_LIST_SIZE
    as desired to mention the list of destination IDs to be ignored for turning ON the
    Bmail LED in interactive applications. Possible Destination IDs are

    typedef enum _DESTINATION_ID
    {

        EID_NULL =0,

        EID_FIRST                   = 'A',
        EID_WHATSNEW_TOP            = 'B',
        EID_WHATSNEW_BOTTOM         = 'C',
        EID_WHATSNEW_NEW_SERVICES   = 'D',
        EID_WHATSNEW_COMING_SOON    = 'E',
        EID_WHATSNEW_MARKETING      = 'F',
        EID_SCHEDULE_TITLE          = 'G',
        EID_ACCOUNT_STATUS          = 'H',
        EID_SPARE_1                 = 'I',
        EID_HELP_TELEPHONE_NUMBERS  = 'J',
        EID_HELP_TOP                = 'K',
        EID_HELP_BOTTOM             = 'L',
        EID_URGENT                  = 'M',
        EID_PROGRAMS_TOP            = 'N',
        EID_PROGRAMS_BOTTOM         = 'O',
        EID_CHANNELS_TOP            = 'P',
        EID_CHANNELS_BOTTOM         = 'Q',
        EID_PERSONAL_TOP            = 'R',
        EID_PERSONAL_BOTTOM         = 'S',
        EID_SYSTEMSETUP_TOP         = 'T',
        EID_SYSTEMSETUP_BOTTOM      = 'U',
        EID_SPARE_2                 = 'V',
        EID_INTERACTIVE_TOP         = 'W',
        EID_INTERACTIVE_BOTTOM      = 'X',
        EID_LAST

    } DESTINATION_ID;

    e.g
    #define BMAIL_LED_EXCLUDE_DESTINATION_LIST  \
    {0,'J'}
    #define BMAIL_LED_EXCLUDE_DESTINATION_LIST_SIZE (2)

    If these are not defined LED will be turned on for Bmails of all destinations.
    Note that this will be effective only if
    CLIENT_BMAIL_LED_CONTROL_IN_INTERACTIVE_REQUIRED is TRUE
*/

STATUS
    CLIENT_GetBmailLEDExcludeDestinationList(LONG** list, USHORT* size)
{
        *size = 0;

#if defined (BMAIL_LED_EXCLUDE_DESTINATION_LIST_SIZE) && defined (BMAIL_LED_EXCLUDE_DESTINATION_LIST)

        *list   = f_bmail_LED_destination_exclude_list;
        *size   = BMAIL_LED_EXCLUDE_DESTINATION_LIST_SIZE;
#endif
        return OK;
    }


/*  In client.h
    Define CLIENT_BMAIL_LED_CONTROL_IN_INTERACTIVE_REQUIRED to TRUE, if controlling of
    BMail LED in interactive applications, is to be handled by engine.
*/
BOOLEAN
    CLIENT_IsLEDControlInInteractiveRequired(void)
    {
        BOOLEAN required = FALSE;

#ifdef CLIENT_BMAIL_LED_CONTROL_IN_INTERACTIVE_REQUIRED
        required = CLIENT_BMAIL_LED_CONTROL_IN_INTERACTIVE_REQUIRED;
#endif

        return required;
    }


/*  In client.h
    Define CLIENT_BMAIL_LED_FOR_URGENT_MAILS_ONLY to TRUE, if BMail LED in interactive
    applications, is to be turned on for Urgent Mails only. Note that this will
    be effective only if CLIENT_BMAIL_LED_CONTROL_IN_INTERACTIVE_REQUIRED is TRUE
*/
BOOLEAN
    CLIENT_LightBmailLEDForUrgentMailsOnly(void)
    {
        BOOLEAN urgent_only = FALSE;

#ifdef CLIENT_BMAIL_LED_FOR_URGENT_MAILS_ONLY
        urgent_only = CLIENT_BMAIL_LED_FOR_URGENT_MAILS_ONLY;
#endif

        return urgent_only;
    }


/*******************************************************************************
 *
 *  Function Name   : CLIENT_FrontPanelDisplayInfo
 *  Description     : if Returns OK, LED default display text will be shown in the LED front panel
                                otherwise won't be shown
 *
 *  Parameters  :display_info
 *  Changes     :display_info
 *  Returns     :  return OK,LED default display text will be shown in the LED front panel
                                otherwise won't be shown
 *
 ******************************************************************************/
STATUS CLIENT_FrontPanelDisplayInfo(DISPLAY_ITEM_INFO *display_info)
{
    STATUS rc = NOT_OK;

#ifdef FEATURE_OPEN_APP_SUPPORT
    if(display_info != NULL)
    {
        rc = EnableFrontPanelLEDFromClientcfg(CLIENT_CONFIG_FILE_NAME,display_info);
    }
#endif /* FEATURE_OPEN_APP_SUPPORT */

    return rc;
}

/*******************************************************************************
 *
 *  Function Name   : CLIENT_ISLEDDecimalPointAssociatedWithDigit
 *  Description     : if Returns true , Decimal point will be shown in the LED front panel
                                otherwise won't be shown
 *
 *  Parameters      :
 *  Changes     :
 *  Returns     :  return true if decimal segment is enable false otherwise
 *
 ******************************************************************************/

BOOLEAN CLIENT_IsLEDDecimalPointEnabled(void)
{
    BOOLEAN ret = TRUE;

    /*
        Decimal point  is associated with Different Digit segment across the different projects.
        So decimal will be shown in led front panel depends on return value of this function .
    */

    #ifdef CLIENT_DISABLE_LED_DECIMAL_ASSOCIATED_WITH_DIGIT
        ret = FALSE;
    #endif

    return ret;
}

/*****************************************************************************************************************************************************

                                                                PRIORITY RELATED FUNCTION

*****************************************************************************************************************************************************/


/*****************************************************************************************************************************************************

                                                                COMPONET AND SETTINGS ENABLE FUNCTION

*****************************************************************************************************************************************************/


BOOLEAN
    CLIENT_GetIVGEnableStatus(void)
    {
        BOOLEAN ivg_enable_status = FALSE;

        #ifdef CLIENT_IVG_ENABLE_STATUS
        ivg_enable_status = CLIENT_IVG_ENABLE_STATUS;
        #endif

        return ivg_enable_status;
    }

/* Function to get the bouquet ID from Application if CLIENT_GET_BOUQUET_ID_FROM_EPG --> TRUE */
BOOLEAN
    CLIENT_EnableBouquetfromApplication(void)
    {
        STATUS rc = ERROR;
        BOOLEAN default_val = FALSE;

        #ifdef FEATURE_OPEN_APP_SUPPORT
        rc = EnableBouquetfromApplicationFromClientcfg(CLIENT_CONFIG_FILE_NAME,&default_val);
        #endif /* FEATURE_OPEN_APP_SUPPORT */

        #ifdef CLIENT_GET_BOUQUET_ID_FROM_EPG
        if(rc != OK)
        {
            default_val = CLIENT_GET_BOUQUET_ID_FROM_EPG;
        }
        #endif

        return default_val;
    }



BOOLEAN
    CLIENT_EnableNonStdTablePID(void)
     {
          BOOLEAN  non_std_table_pid = FALSE;

         #ifdef CLIENT_GET_TABLE_PID
            non_std_table_pid = CLIENT_GET_TABLE_PID;
         #endif

         return non_std_table_pid ;
     }



USHORT
    CLIENT_GetMaxSATCRUserBands(void)
    {
        USHORT user_bands = 0;

        #ifdef CLIENT_MAX_SATCR_USERBAND
            user_bands = CLIENT_MAX_SATCR_USERBAND;
        #endif

        return user_bands;
    }




#ifdef WIN32

/* Simulating Core API */
STATUS APIStrnCpy(UBYTE *dest, const UBYTE *src, USHORT count)
{
    char *p = strncpy(dest, src, count);
    return 0; /* OK */
}

STATUS APIStrCpy(UBYTE *dest, const UBYTE *src)
{
    strcpy(dest,src);
    return OK;
}
#endif


/*****************************************************************************************************************************************************

                                                                INTERACTIVE RELATED  FUNCTION

*****************************************************************************************************************************************************/




/* Function to get the invalid carousel PID for interactive */
USHORT
    CLIENT_GetInvalidIntteractiveCarouselPID(void)
    {
        USHORT CaouselID = 0;

        #ifdef CLIENT_INVALID_INTERACTIVE_CAROUSEL_ID
        CaouselID = CLIENT_INVALID_INTERACTIVE_CAROUSEL_ID;
        #endif

        return CaouselID;
    }

USHORT CLIENT_GetITVTransitoinKeyBufferSize(void)
{
    USHORT buffer_size = 0;

#ifdef CLIENT_ITV_TRANSITION_KEY_BUFFER_SIZE
    buffer_size = CLIENT_ITV_TRANSITION_KEY_BUFFER_SIZE;
#endif

    return buffer_size;
}

/*****************************************************************************************************************************************************

                                                                HD RELATED FUNCTION

*****************************************************************************************************************************************************/
STATUS
    CLIENT_SupportedListHDMI(UBYTE *flag)
    {

        #ifdef CLIENT_DEFAULT_RES_LIST_SUPPORTED
                *flag = CLIENT_DEFAULT_RES_LIST_SUPPORTED ;

        #else
                *flag = 0 ;

        #endif

        return OK ;
    }


/*****************************************************************************************************************************************************

                                                                VOD RELATED FUNCTION

*****************************************************************************************************************************************************/


/*******************************************************************************
 *
 *  Function Name : CLIENT_GetCableVODvendorType
 *  Description   : returns the boolean value true if Cable VOD supported in
 *                  project else false.
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
int
    CLIENT_GetCableVODvendorType(void)
    {
        int VodVendorType = 0xFFFFFFFF;

#ifdef CABLE_VOD_VENDOR_TYPE_TANDBERG_CISCO
        VodVendorType = CABLE_VOD_VENDOR_TYPE_TANDBERG_CISCO;
#endif

#ifdef CABLE_VOD_VENDOR_TYPE_CISCO_TRAXIS
        VodVendorType = CABLE_VOD_VENDOR_TYPE_CISCO_TRAXIS;
#endif

        return VodVendorType;
}

/*******************************************************************************
 *
 *  Function Name   : CLIENT_IsVODServiceTSIDAvailabeFromSRM
 *  Description     : Some of the SRM server doesnt give TS id as a part of event referance.
 *              : For Example in case of KBW SRM server [EVENTIS] doest give TSID,
 *              : in that case engine need to to use barker TS id while registering supplementry
 *              : section with core.This function will inform the engine whether TSID is availabe from SRM or NOT.
 *  Parameters  : none
 *  Changes     :
 *  Returns     : BOOLEAN - Whether TS ID is being supported from SRM or NOT.
 *
 ******************************************************************************/
BOOLEAN
    CLIENT_IsVODServiceTSIDAvailabeFromSRM(void)
{
    BOOLEAN is_availabe = TRUE;

    #ifdef CLIENT_IS_VOD_SERVICE_TS_ID_AVAILBE_FROM_SRM
            is_availabe = CLIENT_IS_VOD_SERVICE_TS_ID_AVAILBE_FROM_SRM;
    #endif
    return is_availabe;
}

/*****************************************************************************************************************************************************

                                                                COUNTRY RELATED FUNCTION

*****************************************************************************************************************************************************/





USHORT
    CLIENT_GetMaxContryCodeList(void)
     {
          USHORT  client_max_country_code_list = 0;

         #ifdef CLIENT_MAX_COUNTRY_CODE_LIST
            client_max_country_code_list = CLIENT_MAX_COUNTRY_CODE_LIST;
         #endif

         return client_max_country_code_list ;
     }

/* Function to get the country code mapper data */
STATUS
    CLIENT_GetCountryCodeMapperData(USHORT client_index, COUNTRY_CODE **country_mapper_table)
    {
        STATUS rc = ERROR;

        #ifdef CLIENT_COUNTRY_CODE_MAPPER_TABLE
            #ifdef CLIENT_MAX_COUNTRY_CODE_LIST
                if( country_mapper_table != NULL && client_index < CLIENT_MAX_COUNTRY_CODE_LIST)
                {
                    *country_mapper_table = (f_country_code_mapper_table[client_index]) ;
                    rc = OK;
                }
            #endif
        #endif

        return rc;
    }

/*****************************************************************************************************************************************************

                                                                HDD RELATED FUNCTION

*****************************************************************************************************************************************************/

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetPPCConfigValueType
 *  Description   : PPC config value can be in seconds or in percentage based on the project requirement.
 *                  We can use the same NVRAM area and the same client macro CLIENT_PPC_CONFIG
 *                  for both the Duration and for the percentage. This is achieved by using this client macro
 *                  CLIENT_PPC_CONFIG_VALUE_TYPE. This client macro gives information about
 *                  the interpretation of the ppc config values, whether to interpret as duration or
 *                  as percentage.
 *                  This client function returns the way of interpreting the ppc config value, as Duration
 *                  or as percentage.
 *
 *                  Note: If PDL is already deployed in field(memory for ppc config is allocated in NVRAM),
 *                        NVRAM mapper should be written to reset the ppc config values in NVRAM with the new
 *                        ppc config value which will be defined in client.h.
 *
 *  Parameters    : none
 *
 *  Returns       : UBYTE:
 *                                  PPC_CONFIG_IN_DURATION        - interpret the ppc config value as seconds
 *                                  PPC_CONFIG_IN_PERCENTAGE  - interpret the ppc config values as percentage
 *
 ******************************************************************************/
UBYTE CLIENT_GetPPCConfigValueType(void)
{
    UBYTE ppc_config_type = PPC_CONFIG_IN_DURATION;

#ifdef CLIENT_PPC_CONFIG_VALUE_TYPE
    ppc_config_type = CLIENT_PPC_CONFIG_VALUE_TYPE;
#endif

    return ppc_config_type;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetPPCTrailerConfigValueType
 *  Description   : PPC config value can be in seconds or in percentage based on the project requirement for trailers.
 *                  We can use the same NVRAM area and the same client macro CLIENT_PPC_CONFIG
 *                  for both the Duration and for the percentage. This is achieved by using this client macro
 *                  CLIENT_PPC_CONFIG_VALUE_TYPE. This client macro gives information about
 *                  the interpretation of the ppc config values, whether to interpret as duration or
 *                  as percentage.
 *                  This client function returns the way of interpreting the ppc config value, as Duration
 *                  or as percentage for trailers.
 *
  *
 *  Parameters    : none
 *
 *  Returns       : UBYTE:
 *                                  PPC_CONFIG_IN_DURATION        - interpret the ppc config value as seconds
 *                                  PPC_CONFIG_IN_PERCENTAGE  - interpret the ppc config values as percentage
 *
 ******************************************************************************/

UBYTE CLIENT_GetPPCTrailerConfigValueType(void)
{
    UBYTE ppc_config_type = PPC_CONFIG_IN_DURATION;

#ifdef CLIENT_PPC_TRAILER_CONFIG_VALUE_TYPE
    ppc_config_type = CLIENT_PPC_TRAILER_CONFIG_VALUE_TYPE;
#endif

    return ppc_config_type;
}

/*****************************************************************************************************************************************************

                                                                CURRENCY TABLE RELATED FUNCTION

*****************************************************************************************************************************************************/



/*******************************************************************************
 *
 *  Function Name : CLIENT_GetClientCurrencyTable
 *  Description   : returns the pointer to default currency table defined in client.h
 *                  This is used to be set with CASM, so that purchase can be done
 *                  without RF connected i.e., the currency table from SI.
 *
 *  Parameters    : IN currency_id -
 *                          currency ID for which the currency table is required.
 *                : OUT size - length of currency table
 *  Changes       :
 *  Returns       : UBYTE* pointer to default currency table defined.
 *
 ******************************************************************************/
UBYTE* CLIENT_GetClientCurrencyTable(USHORT currency_id, ULONG* size)
{
    UBYTE*                  currency_table  = NULL;

#ifdef CURRENCY_TABLE_SUPPORT
    CURRENCY_TABLE_INFO*    currency_info   = NULL;

    currency_info   = GetCurrencyTableInfo(currency_id);
    if(currency_info != NULL)
    {
        currency_table  = currency_info->table;
        *size           = currency_info->length;
    }
#endif

    return currency_table;
}


#ifdef CURRENCY_TABLE_SUPPORT

static CURRENCY_TABLE_INFO*
    GetCurrencyTableInfo(USHORT currency_id)
    {
        USHORT                  currency_table_index    = 0;
        CURRENCY_TABLE_INFO*    currency_table_info     = NULL;
        USHORT                  local_currency_id       = 0;

        for(currency_table_index = 0; currency_table_index < CLIENT_NUM_CURRENCY_TABLES; currency_table_index++)
        {
            memcpy(&local_currency_id,
                    &((f_currency_table_info[currency_table_index]).table[CURRENCY_ID_INDEX]),
                    sizeof(USHORT));

            ChangeEndianUSHORT(&local_currency_id);

            if(currency_id == local_currency_id)
            {
                currency_table_info = &f_currency_table_info[currency_table_index];
                break;
            }
        }

        return currency_table_info;
    }

static void
    ChangeEndianUSHORT(USHORT *data)
    {
#ifndef CPU_BIG_ENDIAN
        USHORT tmp32;
        tmp32 = *data;
        ((UBYTE *)data)[1] = ((UBYTE *)&tmp32)[0];
        ((UBYTE *)data)[0] = ((UBYTE *)&tmp32)[1];
#endif
    }

#endif

/********************************************************************************

                       Auto Scan RELATED FUNCTION

** *****************************************************************************/



/*******************************************************************************
 *
 *  Function Name : CLIENT_IsAutoScanEnabledonUserEntryPoint
 *  Description   : returns TRUE  if the customer want to auto scan to on be done on
 *                  user editable entry points
 *              otherwise FALSE.
 *
 *  Parameters    :
 *  Changes    :
 *  Returns    : TRUE/FALSE
 *
 ******************************************************************************/
BOOLEAN
    CLIENT_IsAutoScanEnabledonUserEntryPoint(void)
    {

        BOOLEAN ret = FALSE;

        #ifdef CLIENT_AUTO_SCAN_ENABLED_ON_USER_ENTRY_POINTS
            ret = CLIENT_AUTO_SCAN_ENABLED_ON_USER_ENTRY_POINTS;
        #endif

        return ret;
    }

/*******************************************************************************
 *
 *  Function Name: CLIENT_IsHomeNwNotAllowedInAutoScan
 *  Description : Returns home network services are allowed in other network search or not
 *
 *  Parameters  :
 *  Changes     :
 *  Returns     : BOOLEAN
 *
 ******************************************************************************/
BOOLEAN
    CLIENT_IsHomeNwServiceNotAllowedInAutoScan(void)
    {
        BOOLEAN ret = FALSE;

    #ifdef CLIENT_DISALLOW_HOME_NETWORK_SERVICES_IN_AUTOSCAN
        ret = CLIENT_DISALLOW_HOME_NETWORK_SERVICES_IN_AUTOSCAN;
    #endif

        return ret;
    }

/*******************************************************************************
                  Low Battery RELATED FUNCTION
********************************************************************************/

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetRCULowBatteryBannerRepeatTimeInSec
 *  Description   : returns the repeat time for lowbattery banner.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : ULONG bannerRepeatTime(Days)
 *
 ******************************************************************************/
ULONG CLIENT_GetRCULowBatteryBannerRepeatTimeInSec(void)
{
    STATUS rc = ERROR;
    ULONG snooze_sec = 4 * NUM_SECONDS_IN_A_DAY; /* Four Days */

#ifdef FEATURE_OPEN_APP_SUPPORT
    rc = GetLowBatterySnoozeSec(CLIENT_CONFIG_FILE_NAME, &snooze_sec);
#endif /* FEATURE_OPEN_APP_SUPPORT */

#ifdef CLIENT_RCU_LOW_BATTERY_SNOOZE_DAYS
    if (rc != OK)
    {
        snooze_sec = CLIENT_RCU_LOW_BATTERY_SNOOZE_DAYS * NUM_SECONDS_IN_A_DAY;
    }
#endif

    return snooze_sec;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetMinRCUBatteryPercentage
 *  Description   : returns the minimum  RCU percentage number
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : UBYTE min_battery_percentage(RCU battery percentage expected to confirm
 *                   low or full).
 *
 ******************************************************************************/
UBYTE CLIENT_GetMinRCUBatteryPercentage(void)
{
    STATUS rc = ERROR;
    UBYTE min_battery_percentage = 20;

#ifdef FEATURE_OPEN_APP_SUPPORT
    rc = GetRcuLowBatteryMinPercentage(CLIENT_CONFIG_FILE_NAME, &min_battery_percentage);
#endif /* FEATURE_OPEN_APP_SUPPORT */

    return min_battery_percentage;
}


/*******************************************************************************
 *
 *  Function Name : CLIENT_GetMinRCUFullBatteryIRKeyCount
 *  Description   : returns the minimum  RCU keys taken before
 *                  full battery notificaton.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : ULONG min_rcu_key_count(RCU key count expected to confirm
 *                  battery has become full).
 *
 ******************************************************************************/
ULONG CLIENT_GetMinRCUFullBatteryIRKeyCount(void)
{
    STATUS rc = ERROR;
    ULONG min_rcu_key_count = 10;

#ifdef FEATURE_OPEN_APP_SUPPORT
    rc = GetLowBatteryMinFullKeyCount(CLIENT_CONFIG_FILE_NAME, &min_rcu_key_count);
#endif /* FEATURE_OPEN_APP_SUPPORT */

#ifdef CLIENT_MIN_RCU_FULL_BATTERY_IR_KEY_COUNT
    if (rc != OK)
    {
        min_rcu_key_count = CLIENT_MIN_RCU_FULL_BATTERY_IR_KEY_COUNT;
    }
#endif

    return min_rcu_key_count;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetMinRCULowBatteryEventCount
 *  Description   : returns the minimum low battery events taken before
 *                  low battery notificaton.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : ULONG min_rcu_low_battery_event_count(low battery event count).
 *
 ******************************************************************************/
ULONG CLIENT_GetMinRCULowBatteryEventCount(void)
{
    STATUS rc = ERROR;
    ULONG min_rcu_low_battery_event_count = 10;

#ifdef FEATURE_OPEN_APP_SUPPORT
    rc = GetLowBatteryMinLowKeyCount(CLIENT_CONFIG_FILE_NAME, &min_rcu_low_battery_event_count);
#endif /* FEATURE_OPEN_APP_SUPPORT */

#ifdef CLIENT_MIN_RCU_LOW_BATTERY_EVENT_COUNT
    if(rc != OK)
    {
        min_rcu_low_battery_event_count = CLIENT_MIN_RCU_LOW_BATTERY_EVENT_COUNT;
    }
#endif

    return min_rcu_low_battery_event_count;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_IsRcuLowBatteryNotificationNeededOnStandbyOut
 *  Description   : returns whether the low battery notification is needed on standby out
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : ULONG notification_needed(notification is needed or not)
 *
 ******************************************************************************/
BOOLEAN CLIENT_IsRcuLowBatteryNotificationNeededOnStandbyOut(void)
{
    STATUS rc = ERROR;
    BOOLEAN notification_needed = FALSE;

#ifdef FEATURE_OPEN_APP_SUPPORT
    rc = IsRcuLowBatteryNotificationNeededOnStandbyOut(CLIENT_CONFIG_FILE_NAME, &notification_needed);
#endif /* FEATURE_OPEN_APP_SUPPORT */

    return notification_needed;
}

BOOLEAN CLIENT_GetAutoOverridePinAfterSetup(void)
{
    BOOLEAN ret = FALSE;

    #ifdef  CLIENT_AUTO_OVERRIDE_PIN_AFTER_SETUP
        ret = CLIENT_AUTO_OVERRIDE_PIN_AFTER_SETUP;
    #endif

    return ret;
}

BOOLEAN CLIENT_GetBmailRawDataEnabled(void)
{
    BOOLEAN ret =   FALSE;

    #ifdef CLIENT_BMAIL_RAW_DATA_ENABLED
        ret = CLIENT_BMAIL_RAW_DATA_ENABLED;
    #endif

    return ret;
}

/*******************************************************************************
 *
 *  Function Name  : CLIENT_GetTimeoutValueForHDDFailureNotification
 *  Description    : return time delay in seconds
 *
 *  Parameters     :
 *  Changes        :
 *  Returns        : USHORT time_out_value
 *
 ******************************************************************************/
USHORT
    CLIENT_GetTimeoutValueForHDDFailureNotification(void)
{
    USHORT time_out_value = 0;

    /* For TataSky PVR It should be 30 seconds */
    #ifdef CLIENT_TIMEOUT_FOR_HDD_FAILURE_NOTIFICATION
            time_out_value = CLIENT_TIMEOUT_FOR_HDD_FAILURE_NOTIFICATION;
    #endif

    return time_out_value;
}



/*******************************************************************************
 *
 *  Function Name : CLIENT_GetDecimalBufferMap
 *  Description   : returns the decimal map with the Seven Segment Display.
 *   1st          2nd         3rd        4th      segment displays
 ---A----         ---A----         ---A----         ---A----
 |      |  .DP_0  |      |  .DP_2  |      | .DP_4   |      | .DP_6
 F      B         F      B         F      B         F      B
 |      |         |      |         |      |         |      |
 ---G----         ---G----         ---G----         ---G----
 |      |         |      |         |      |         |      |
 E      C .DP_1   E      C  .DP_3  E      C .DP_5   E      C .DP_7
 |      |         |      |         |      |         |      |
 ---D----         ---D----         ---D----         ---D----

  LED_0             LED_1           LED_2             LED3
  This decimal buffer map will give the map of each decimal points with
  the Seven Segment Display.
  if DP_2 and DP_# is associated with LED_! only than the
  deciaml buffer map will be {-1,-1,1,1,-1,-1,-1,-1}

 *  Parameters    :
 *  Changes       :
 *  Returns       : led_decimal_buffer_map(retunrs an array with Deciaml map)
 ******************************************************************************/
STATUS
    CLIENT_GetDecimalBufferMap(SHORT *decimal_buffer_map)
    {
        UBYTE   res_index   =   0;
        STATUS  status      = ERROR;

        #ifdef CLIENT_LED_DECIMAL_MAP
            SHORT client_decimal_buffer_map[DECIMAL_MAP_SIZE] = CLIENT_LED_DECIMAL_MAP;
            if(decimal_buffer_map != NULL)
            {
                for(res_index = 0 ; res_index < (DECIMAL_MAP_SIZE); res_index++)
                {
                    *(decimal_buffer_map + res_index) = client_decimal_buffer_map[res_index];
                }
                status = OK;
            }
        #else
            if(decimal_buffer_map != NULL)
            {
                for(res_index = 0 ; res_index < (DECIMAL_MAP_SIZE); res_index++)
                {
                    *(decimal_buffer_map + res_index) = -1;
                }
                status = OK;
            }
        #endif
            return status;
    }

/*******************************************************************************
 *
 *  Function Name : CLIENT_IsLEDEPGControlEnabled
 *  Description   :     returns true or false based on whether EPG controls the
 *          Led Display TransitionState and TimeOut
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : TRUE/FALSE
 ******************************************************************************/
BOOLEAN
    CLIENT_IsLEDEPGControlEnabled(void)
    {
        BOOLEAN ret =   FALSE;

        #ifdef CLIENT_LED_EPG_CONTROL_ENABLED
            ret = CLIENT_LED_EPG_CONTROL_ENABLED;
        #endif

        return ret;
    }


/*******************************************************************************
 *
 *  Function Name : CLIENT_EnableBlockOnPlayback
 *  Description   : returns TRUE if the customer wants a block OSD to be
 *                  displayed on playback, FALSE otherwise.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : TRUE/FALSE
 *
 ******************************************************************************/
BOOLEAN
    CLIENT_EnableBlockOnPlayback(void)
    {
        BOOLEAN ret = FALSE;

        #ifdef CLIENT_ENABLE_BLOCK_ON_PLAYBACK
            ret = CLIENT_ENABLE_BLOCK_ON_PLAYBACK;
        #endif

        return ret;
    }

/*******************************************************************************
 *
 *  Function Name : CLIENT_EnableParentalOnPlayback
 *  Description   : returns TRUE if the customer wants parental pin to be
 *                  displayed on playback if parental settings changed by user,
 *                  FALSE otherwise.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : TRUE/FALSE
 *
 ******************************************************************************/
BOOLEAN
    CLIENT_EnableParentalOnPlayback(void)
    {
        BOOLEAN ret = FALSE;

        #ifdef CLIENT_ENABLE_PARENTAL_ON_PLAYBACK
            ret = CLIENT_ENABLE_PARENTAL_ON_PLAYBACK;
        #endif

        return ret;
    }

/*******************************************************************************
 *
 *  Function Name   : CLIENT_GetNITSignatureInfo
 *  Description : This function to register the client specific NIT signature along with core with respect to
                  given signature index .
 *
 *  Parameters  :   signature index => it's start the index value from 0 to n-1
                    nit_signature_info =>  the caller should allocate the memory to hold the nit signature
                    information.
 *  Changes     :
 *  Returns     : ERROR -- nit signature information browsing was failed.
 *                OK        -- Browsing was success.
 *
 ******************************************************************************/
STATUS CLIENT_GetNITSignatureInfo( USHORT *num_of_signature, NIT_PASSPHRASE *nit_signature_info )
{
    STATUS          status                  = ERROR;
    USHORT          signature_loop_cnt      = 0;

    if(num_of_signature != NULL && nit_signature_info != NULL)
    {
#ifdef  CLIENT_SIGNED_NIT_ENABLE
        for(signature_loop_cnt = 0;
            signature_loop_cnt < *num_of_signature && signature_loop_cnt < CLIENT_MAX_NUM_NIT_SIGNATURE_REGISTERED;
            ++signature_loop_cnt)
        {
            CLIENT_LOAD_NIT_SIGNATURE_INFO(signature_loop_cnt,nit_signature_info[signature_loop_cnt]);
        }
#endif  /*CLIENT_SIGNED_NIT_ENABLE*/
        *num_of_signature = signature_loop_cnt;
        status = OK;
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_ClearViewingProblemOnPurchaseStatus
 *  Description   : returns FALSE if the customer does not want to clear the viewing problem
 *                on getting purchase status event, TRUE otherwise.
 *
 *  Parameters    :
 *  Changes    :
 *  Returns    : TRUE/FALSE
 *
 ******************************************************************************/
 BOOLEAN
     CLIENT_ClearViewingProblemOnPurchaseStatus(void)
     {
         BOOLEAN ret = TRUE;

        #ifdef CLIENT_CLEAR_VIEWING_PROBLEM_ON_PURCHASE_STATUS
                     ret = CLIENT_CLEAR_VIEWING_PROBLEM_ON_PURCHASE_STATUS;
        #endif

        return ret;
     }

/*******************************************************************************
 *
 *  Function Name   : CLIENT_GetAudioStepCount
 *  Description : This function to get the step count based on client macro definition.
 *
 *  CLIENT_AUDIO_STEP_COUNT is to get total num of volume bars shown on screen.
 *  Changes     :
 *  Parameters    : BOOLEAN* is_step_count_defined -  it will be set to true if CLIENT_AUDIO_STEP_COUNT
 *                                                                                        is defined.
 *  Returns     : step count if CLIENT_AUDIO_STEP_COUNT is defined else step level.
 *
 ******************************************************************************/
UBYTE
    CLIENT_GetAudioStepCount(_out_ BOOLEAN* is_step_count_defined)
    {
        UBYTE ret = 1;                                    /*return 1 by default.*/

        if (is_step_count_defined != NULL)
        {
            *is_step_count_defined = FALSE;

   /* this is recommended to define CLIENT_AUDIO_STEP_COUNT instead of CLIENT_AUDIO_STEP_LEVEL,
          if CLIENT_AUDIO_STEP_COUNT is not defined default value will be 1*/
#ifdef CLIENT_AUDIO_STEP_COUNT

            /*Client step setting value is step count*/
            ret = CLIENT_AUDIO_STEP_COUNT;
            *is_step_count_defined = TRUE;
#endif/*CLIENT_AUDIO_STEP_COUNT*/
        }

        return ret;
    }

/*******************************************************************************
 *
 *  Function Name   : CLIENT_GetFingerprintClutColorDepth
 *  Description     : This function gets the value of clut color depth.
 *
 *  Changes     :
 *  Returns     : STATUS - OK if success
 *                       - ERROR otherwise
 *
 ******************************************************************************/
STATUS CLIENT_GetFingerprintClutColorDepth(UBYTE *fp_clut_color_depth)
{
    STATUS  status      = ERROR;

    #ifdef CLIENT_FINGERPRINT_CLUT_COLORS
        const OSDYUVCOLOUR client_fp_colour_lookup_table[]  = {CLIENT_FINGERPRINT_CLUT_COLORS};
        *fp_clut_color_depth = (sizeof(client_fp_colour_lookup_table))/(sizeof(client_fp_colour_lookup_table[0]));
        status = OK;
    #endif

    return status;
}

/*******************************************************************************
 *
 *  Function Name   : CLIENT_GetFingerprintClutColors
 *  Description     : This function gets the client specific finger print color pallete values
 *
 *  Changes     :
 *  Returns     : STATUS - OK if values are defined
 *                       - ERROR if the values are not defined
 *
 ******************************************************************************/
STATUS CLIENT_GetFingerprintClutColors(_out_ OSDYUVCOLOUR *overt_fp_clut, _in_ UBYTE fp_clut_color_depth)
{
    STATUS  status      = ERROR;

    #ifdef CLIENT_FINGERPRINT_CLUT_COLORS

        USHORT  fp_index    = 0;
        const OSDYUVCOLOUR client_fp_colour_lookup_table[]  = {CLIENT_FINGERPRINT_CLUT_COLORS};
        if((overt_fp_clut != NULL) && (fp_clut_color_depth <= FP_CLUT_TWO_FIFTY_FIVE_COLORS))
        {
            for(fp_index = 0;fp_index < fp_clut_color_depth;fp_index++)
            {
                overt_fp_clut[fp_index].y  = client_fp_colour_lookup_table[fp_index].y;
                overt_fp_clut[fp_index].u  = client_fp_colour_lookup_table[fp_index].u;
                overt_fp_clut[fp_index].v  = client_fp_colour_lookup_table[fp_index].v;
                overt_fp_clut[fp_index].transp  = client_fp_colour_lookup_table[fp_index].transp;
            }
            status = OK;
        }
    #endif

    return status;
}

/*******************************************************************************
 *
 *  Function Name  : CLIENT_GetMaxAdvanceSearchResults
 *  Description    : returns the maximum no of advance search results per search
 *
 *  Parameters     :
 *  Changes        :
 *  Returns        :    max_num_results
 *
 ******************************************************************************/
USHORT CLIENT_GetMaxAdvanceSearchResults()
{
    USHORT max_num_results =10;
    #ifdef  CLIENT_MAX_ADVANCESEARCH_RESULTS
        max_num_results = CLIENT_MAX_ADVANCESEARCH_RESULTS;
    #endif

    return max_num_results;
}

/*******************************************************************************
 *
 *  Function Name  : CLIENT_GetNumOfDaysForAdvanceSearch
 *  Description     : returns no. of days for which SI schedule need to be searched
 *
 *  Parameters      :
 *  Changes         :
 *  Returns         :   num_of_days
 *
 ******************************************************************************/

USHORT CLIENT_GetNumOfDaysForAdvanceSearch()
{
    USHORT num_of_days =1;
    #ifdef  CLIENT_NUMOF_DAYS_ADVANCESEARCH
        num_of_days = CLIENT_NUMOF_DAYS_ADVANCESEARCH;
    #endif

    return num_of_days;
}

/*******************************************************************************
 *
 *  Function Name  : CLIENT_GetAdvanceSearchSchemaType
 *  Description    : To get the schema type for which CDB(Compact Database) has to be configured.
 *              Schema type has to be specified during Box initialization to configure database.
 *
 *  Parameters     :
 *  Changes        :
 *  Returns        :    Schema type
 *
 ******************************************************************************/
USHORT CLIENT_GetAdvanceSearchSchemaType()
{
    USHORT schematype = 1;
    #ifdef CLIENT_ADV_SEARCH_SCHEMA_TYPE
    schematype = CLIENT_ADV_SEARCH_SCHEMA_TYPE;
    #endif
    return schematype;
}

/*******************************************************************************
 *
 *  Function Name  : CLIENT_AdvanceSearchNumResultsPerPage
 *  Description     : To get client specific result list size which is created when application query for results.
 *                  esults are given as a list in a single query.
 *
 *  Parameters  :
 *  Changes     :
 *  Returns     : results_per_page
 *
 ******************************************************************************/
USHORT CLIENT_AdvanceSearchNumResultsPerPage()
{
    USHORT results_per_page =10;
    #ifdef  CLIENT_ADVANCESEARCH_NUM_RESULTS_PER_PAGE
        results_per_page = CLIENT_ADVANCESEARCH_NUM_RESULTS_PER_PAGE;
    #endif

    return results_per_page;
}



/*******************************************************************************
 *
 *  Function Name : CLIENT_HddDegradedModeSupported
 *  Description   : returns TRUE if the customer requires the PVR box to behave as zapper
 *                  box on reboot in case of disk failure,FALSE otherwise.
 *
 *  Parameters    :
 *  Changes    :
 *  Returns    : TRUE/FALSE
 *
 ******************************************************************************/

BOOLEAN
    CLIENT_HddDegradedModeSupported(void)
    {
        BOOLEAN ret = FALSE;

        #ifdef CLIENT_HDD_DEGRADED_MODE_SUPPORTED
               ret = CLIENT_HDD_DEGRADED_MODE_SUPPORTED;
        #endif

        return ret;
    }

/*******************************************************************************
 *  Function Name   : CLIENT_GetUserMonitoringSettings
 *  Description     : This function gives The UserMonitoring Timer duration
 *                    nvramUpdateInterval.
 *
 *  Changes         :
 *  Parameters      : returns UserMonitoring timerDuration,nvramUpdateInterval
 *  returns         : OK- if success , ERROR-otherwise
 *
 ******************************************************************************/

STATUS CLIENT_GetUserMonitoringSettings(USHORT* timerDuration, USHORT* nvramUpdateInterval)
{
    STATUS status = ERROR;
    USHORT duration = 0;
    USHORT intervel = 5;

    #ifdef CLIENT_DEFAULT_USER_MONITORING_TARGET_TIME_DURATION_IN_HOUR
        duration = CLIENT_DEFAULT_USER_MONITORING_TARGET_TIME_DURATION_IN_HOUR;

        #ifdef CLIENT_DEFAULT_USER_MONITORING_NVRAM_UPDATE_INTERVEL_IN_MINUTES
            intervel = CLIENT_DEFAULT_USER_MONITORING_NVRAM_UPDATE_INTERVEL_IN_MINUTES;
        #endif

        status = OK;
    #endif
    (*timerDuration) = duration;
    (*nvramUpdateInterval)= intervel;

    return status;
}

#ifdef FEATURE_CONTEXT_SUPPORT
void CLIENT_GetSecondaryVideoOsdGapFill(SECONDARY_VIDEO_OSD_GAP_FILL *gap_fill)
{
    #ifdef CLIENT_VIDEO_OUTPUT_WINDOW_OFFSET_ADJUSTMENT
    SECONDARY_VIDEO_OSD_GAP_FILL  client_pixel_delta[MAX_DISPLAY_RESOLUTIONS] = CLIENT_VIDEO_OUTPUT_WINDOW_OFFSET_ADJUSTMENT;
    if(gap_fill != NULL)
    {
        memcpy(gap_fill,&client_pixel_delta,(MAX_DISPLAY_RESOLUTIONS*sizeof(SECONDARY_VIDEO_OSD_GAP_FILL)));
    }
    #else
    SECONDARY_VIDEO_OSD_GAP_FILL default_pixel_delta[MAX_DISPLAY_RESOLUTIONS]={{0,0,0,0}, /* DR_PASS_THROUGH */
                                                                               {0,0,0,0}, /* DR_640X480P */
                                                                               {0,0,0,0}, /* DR_720X480I */
                                                                               {0,0,0,0}, /* DR_720X480P */
                                                                               {0,0,0,0}, /* DR_720X576I */
                                                                               {0,0,0,0}, /* DR_720X576P */
                                                                               {0,0,0,0}, /* DR_1280X720P */
                                                                               {0,0,0,0}, /* DR_1920X1080I */
                                                                               {0,0,0,0}};/* DR_1920X1080P */
    if(gap_fill != NULL)
    {
        memcpy(gap_fill,&default_pixel_delta,(MAX_DISPLAY_RESOLUTIONS*sizeof(SECONDARY_VIDEO_OSD_GAP_FILL)));
    }
    #endif
}
#endif


STATUS CLIENT_GetSIMonitoringSettings(SIMONITORING_CONFIG_PARAMS *settings)
{
    STATUS status = ERROR;

    #ifdef CLIENT_DEFALUT_SI_MONITORING_SETTINGS
    {
        SIMONITORING_CONFIG_PARAMS  client_settings = CLIENT_DEFALUT_SI_MONITORING_SETTINGS;
        if(settings != NULL)
        {
            memcpy(settings,&client_settings,sizeof(SIMONITORING_CONFIG_PARAMS));
            status = OK;
        }
    }
    #else
    {
        SIMONITORING_CONFIG_PARAMS  default_settings =
                    {
                                            0000,   /* Operating Period Start Time(Format of hh:mm example=>(00hh:00mm))*/
                                             700,   /* Operating Period End Time(Format of hh:mm example=>(7h:00m))*/
                                            3000,   /* target time duration (Format of hh:mm example=> (30h:00m))*/
                        SI_MONITORING_INIT_STATE,   /* Initial state of SIMonitroing*/
                    };
        if(settings != NULL)
        {
            memcpy(settings,&default_settings,sizeof(SIMONITORING_CONFIG_PARAMS));
            status = OK;
        }
    }
    #endif
    return status;
}
/*******************************************************************************
 *
 *  Function Name   : CLIENT_IsUserConfirmedSoftwareDownloadEnabled
 *  Description : This function to take confirmation from the user before going for
 *                  forced download.
 *
 *  Changes     :
 *  Returns     : true  - if forced download needs to wait for user confirmation.
 *                false - otherwise.
 *
 ******************************************************************************/
 BOOLEAN CLIENT_IsUserConfirmedSoftwareDownloadEnabled()
{
BOOLEAN ret = FALSE;

#ifdef CLIENT_USER_CONFIRMED_SOFTWARE_DOWNLOAD_ENABLE
    ret = CLIENT_USER_CONFIRMED_SOFTWARE_DOWNLOAD_ENABLE;
#endif

    return ret;
}

/*******************************************************************************
 *
 *  Function Name   : CLIENT_EnableTransponderlistUpdate
 *  Description     : This function enable the transponerlist update feature
 *
 *  Changes     :
 *  Returns     : STATUS - TRUE if transponderlist is enable
 *                       - FALSE if transponderlist feature is disable
 *
 ******************************************************************************/

BOOLEAN CLIENT_EnableTransponderlistUpdate(void)
{
    BOOLEAN ret =FALSE;

    #ifdef CLIENT_TRANSPONDERLIST_UPDATE_ENABLED
        ret = CLIENT_TRANSPONDERLIST_UPDATE_ENABLED;
    #endif

    return ret;
}

/*******************************************************************************
 *
 *  Function Name   : CLIENT_IsSIMonitoringEnabled
 *  Description     : This function checks if SI monitoring feature on Home TS is enabled or not
 *
 *  Changes     :
 *  Returns     : STATUS - TRUE if  SI monitoring is enable
 *                       - FALSE if  SI monitoring feature is disable
 *
 ******************************************************************************/

BOOLEAN CLIENT_IsSIMonitoringEnabled(void)
{
    BOOLEAN ret =FALSE;

    #ifdef CLIENT_SI_MONITORING_ENABLED
        ret = CLIENT_SI_MONITORING_ENABLED;
    #endif

    return ret;
}

/*******************************************************************************
 *
 *  Function Name   : CLIENT_IsRBAllowedOnNonRecordableService
 *  Description     : This function returns that either the RB allowed or not on nonrecordable service.
 *
 *  Changes     :
 *  Returns     :  TRUE  - If RB allowed on non-recordable Service.
 *                 FALSE - If RB is not allowed on non-recordable Service.
 *
 ******************************************************************************/

BOOLEAN CLIENT_IsRBAllowedOnNonRecordableService(void)
{
    BOOLEAN ret = TRUE; /* By default RB is allowed */

    #ifdef CLIENT_RB_ALLOWED_ON_NONRECORDABLE_SERVICE
        ret = CLIENT_RB_ALLOWED_ON_NONRECORDABLE_SERVICE;
    #endif

    return ret;
}
/*******************************************************************************
 *  Function Name   : CLIENT_GetAppFDRName
 *  Description     : This function gives the client specific application name.
 *
 *  Changes     :
 *  Returns     : STATUS - OK if values are defined
 *                       - ERROR if the values are not defined
 *
 ******************************************************************************/
STATUS CLIENT_GetAppFDRName(UBYTE *app_fdr)
{
    STATUS  status        = ERROR;
    USHORT app_fdr_name_len = 0;
    USHORT str_index = 0;

    if(app_fdr != NULL)
    {
        app_fdr[0] = '/';
        #ifdef CLIENT_GET_APP_FDR
                APIStrCpy( (app_fdr+1) ,(const UBYTE*)CLIENT_GET_APP_FDR);
        #else
                APIStrCpy( (app_fdr+1),(const UBYTE*)"TestApp.fdr");
        #endif
        if(app_fdr[0] == app_fdr[1])    /* Check if '/' is prefixed by client definition itself */
        {
            status = APIStrLen(app_fdr, &app_fdr_name_len);
            if(status == OK)
            {
                str_index = 1;
                memmove(app_fdr, &(app_fdr[str_index]), (size_t)(app_fdr_name_len - str_index));
                app_fdr[app_fdr_name_len-str_index -1] = '\0';
            }
        }
        else
        {
            /*No memmove needed. make status OK*/
            status = OK;
        }
    }
    return status;
}

BOOLEAN
    CLIENT_EnableOnDemandRequests()
    {
        BOOLEAN on_demand_requests = FALSE;

        #ifdef CLIENT_ENABLE_ON_DEMAND_REQUESTS
            on_demand_requests = TRUE;
        #endif

        return on_demand_requests;
    }

STATUS
    CLIENT_GetGridRequestMode(_in_ UBYTE *flag)
    {
        STATUS  status = ERROR;
        UBYTE   SYNC_AND_INBAND_ONLY = (UBYTE)0x11;

        if(flag != NULL)
        {
            #ifdef CLIENT_GRID_RREQUEST_MODE
                *flag = (UBYTE)CLIENT_GRID_RREQUEST_MODE;
            #else
                *flag = SYNC_AND_INBAND_ONLY;
            #endif

            status = OK;
        }

        return status;
    }

/*******************************************************************************
 *  Function Name   : CLIENT_GetTSBufferHighThreshold
 *  Description     : This function gives TS buffer high threshold
 *
 *  Changes     :
 *  Returns     : TS buffer high threshold
 *
 ******************************************************************************/
ULONG CLIENT_GetTSBufferHighThreshold(void)
{
    ULONG threshold =0;

    #ifdef CLIENT_TS_BUFFER_HIGH_THRESHOLD
        threshold = CLIENT_TS_BUFFER_HIGH_THRESHOLD;
    #endif

    return threshold;
}

/*******************************************************************************
 *  Function Name   : CLIENT_GetTSBufferLowThreshold
 *  Description     : This function gives TS buffer low threshold
 *
 *  Changes     :
 *  Returns     : TS buffer low threshold
 *
 ******************************************************************************/
ULONG CLIENT_GetTSBufferLowThreshold(void)
{
    ULONG threshold =0;

    #ifdef CLIENT_TS_BUFFER_LOW_THRESHOLD
        threshold = CLIENT_TS_BUFFER_LOW_THRESHOLD;
    #endif

    return threshold;
}

/*******************************************************************************
 *  Function Name   : CLIENT_GetDefaultServListMode
 *  Description     : This function returns the default service list mode.This value is
 *                    project specific & decided by the CLIENT_DEFAULT_SERVICE_LIST_MODE
 *                    Client Macro. In scenarios like nvram corruption & after clearing
 *                    nvram,"serv_list_mode"will take up the value from Client config
 *                    if the below macro is defined, else it will be zero.
 *
 *  Returns     : Default ServiceList Mode
 *
 ******************************************************************************/
UBYTE CLIENT_GetDefaultServListMode(void)
{
    UBYTE serv_list_mode = 0;

    #ifdef CLIENT_DEFAULT_SERVICE_LIST_MODE
       serv_list_mode = CLIENT_DEFAULT_SERVICE_LIST_MODE;
    #endif

    return serv_list_mode;
}

/*******************************************************************************
 *
 *  Function Name   : CLIENT_IsParentalCheckingReqdInEventChange
 *  Description : To check whether the parental rating checking required for every
 *                      event change with in same service.
 *
 *  Changes     :
 *  Returns     : BOOLEAN
 *                      TRUE - If paretal rating checking require for each event hop.
 *                      FALSE - If parental rating checking not require for each event hop.
 *
******************************************************************************/

BOOLEAN CLIENT_IsParentalCheckingReqdInEventChange(void)
{
    BOOLEAN  ret = FALSE;
#ifdef CLIENT_PARENTAL_CHECKING_REQD_IN_EVENT_CHANGE
    ret = CLIENT_PARENTAL_CHECKING_REQD_IN_EVENT_CHANGE;
#endif
    return ret;
}

/*******************************************************************************
 *
 *  Function Name   : CLIENT_IsParentalRatingNotHandledByCA
 *  Description     : To check whether the parental rating is CA based or SI based.
 *                      For SI based, parental rating information is collected from SI,
 *                      processed in EPGE and notified to EPG as viewing problem.
 *                      For CA based, verifier handles notifying application.
 *
 *  Returns         : BOOLEAN
 *                      TRUE - If SI based paretal rating .
 *                      FALSE - If CA based parental rating.
 *
******************************************************************************/
BOOLEAN
    CLIENT_IsParentalRatingNotHandledByCA(void)
    {
        BOOLEAN ret = FALSE;

        #ifdef CLIENT_PARENTAL_RATING_NOT_HANDLED_BY_CA
           ret = CLIENT_PARENTAL_RATING_NOT_HANDLED_BY_CA;
        #endif

        return ret;
    }

/*******************************************************************************
 *
 *  Function Name   : CLIENT_IsParentalRatingHandledbyMW
 *  Description     : To check whether the parental rating is legacy SI based
 *                    NEW MGW based . This FD should enabled only if
 *                    CLIENT_PARENTAL_RATING_NOT_HANDLED_BY_CA is defined as true
 *
 *  Returns         : BOOLEAN
 *                      TRUE - If SI based paretal rating .
 *                      FALSE - If CA based parental rating.
 *
******************************************************************************/
BOOLEAN CLIENT_IsParentalRatingHandledbyMW(void)
{
    BOOLEAN ret = FALSE;

    #ifdef CLIENT_PARENTAL_HANDLE_BY_MW
       ret = CLIENT_PARENTAL_HANDLE_BY_MW;

/*
     if parental handle by CA is true, then forcefully return false here.
     As they are mutually exclusive and CLIENT_PARENTAL_HANDLE_BY_MW could
     not be true if CLIENT_PARENTAL_RATING_NOT_HANDLED_BY_CA  is defined as TRUE
*/
    if ((ret == TRUE) && (FALSE == CLIENT_IsParentalRatingNotHandledByCA()))
    {
        ret = FALSE;
    }
    #endif

    return ret;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetParentalRatingConfig
 *  Description   : This client API will provide the default configeration
 *                  for MG based parental rating.
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : USHORT default card ID
 *
 ******************************************************************************/
STATUS CLIENT_GetParentalRatingConfig(PARENTAL_RATING_CONFIG *settings)
{
    STATUS status = ERROR;

    #ifdef CLIENT_PARENTAL_RATING_CONFIG
    {
        PARENTAL_RATING_CONFIG client_settings = CLIENT_PARENTAL_RATING_CONFIG;
        if (settings != NULL)
        {
            memcpy(settings, &client_settings, sizeof(PARENTAL_RATING_CONFIG));
            status = OK;
        }
    }
    #endif
    return status;
}
/**************************************************************************************
 *
 *  Function Name   : CLIENT_DefaultEITPFTimeOutForSIParentalHandler
 *  Description     : To get Time (in msec) till which EPGE can wait for EIT-PF acquisition
 *                    to process SI Parental Rating.Default value- 6000 milisecs.The input
 *                    value should be a multiple of 1000 else rounded to nearest integer.
 *
 *  Returns         : ULONG
 *                      Time in miliseconds
 *
****************************************************************************************/
ULONG CLIENT_DefaultEITPFTimeOutForSIParentalHandler(void)
{
    ULONG wait_time = 6000;

    #ifdef CLIENT_DEFAULT_SI_PARENTAL_EITPF_TIMEOUT
        wait_time = CLIENT_DEFAULT_SI_PARENTAL_EITPF_TIMEOUT;
    #endif
   ;
    return (wait_time / NUMBER_OF_MILLISECONDS_PER_SEC );
}

/*******************************************************************************************
 *
 *  Function Name   : CLIENT_IsAVShownOnEITPFTimeOutForSIParentalHandler
 *  Description     : To determine whether video has to be shown if EIT not acquired when client
 *                    defined waiting time elapse. check CLIENT_DEFAULT_SI_PARENTAL_EITPF_TIMEOUT.
 *
 *  Returns         : BOOLEAN
 *                      TRUE - If video has to be shown.
 *                      FALSE - If video not to be shown.
 *
**********************************************************************************************/

BOOLEAN
    CLIENT_IsAVShownOnEITPFTimeOutForSIParentalHandler()
    {
          BOOLEAN ret = FALSE;

          #ifdef CLIENT_SI_PARENTAL_SHOW_AV_ON_EITPF_TIMEOUT
                ret  = CLIENT_SI_PARENTAL_SHOW_AV_ON_EITPF_TIMEOUT;
          #endif

        return ret;
    }

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetDefaultBroadcasterBouquetID
 *  Description   :    This client API will provide the default broadcaster bouquet id when the
 *               smart card is having Bouquet id 0xFF00, which is default DVB SSU Bouquet ID.
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : USHORT default broadcaster bouquet ID
 *
 ******************************************************************************/
USHORT CLIENT_GetDefaultBroadcasterBouquetID (void)
{
    /* Default value to use if not defined, as EPG Engine requires this value */
    USHORT default_val = (0xFFFF);

    #ifdef CLIENT_DEFAULT_BROADCASTER_BOUQUET_ID
        default_val = CLIENT_DEFAULT_BROADCASTER_BOUQUET_ID;
    #endif

    return default_val;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetDefaultCardBouquetID
 *  Description   :    This client API will provide the default card's bouquet id set during manufacture.
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : USHORT default card ID
 *
 ******************************************************************************/
USHORT CLIENT_GetDefaultCardBouquetID (void)
{
    /* Default value to use if not defined, as EPG Engine requires this value */
    USHORT default_val = (0xFF00);
    STATUS rc = ERROR;

#ifdef FEATURE_OPEN_APP_SUPPORT
    rc = GetDefaultCardBouquetIDFromClientcfg(CLIENT_CONFIG_FILE_NAME,&default_val);
#endif /* FEATURE_OPEN_APP_SUPPORT */

#ifdef CLIENT_DEFAULT_CARD_BOUQUET_ID
    if(rc != OK)
    {
        default_val = CLIENT_DEFAULT_CARD_BOUQUET_ID;
    }
#endif

    return default_val;
}


/*******************************************************************************
 *  Function Name   : CLIENT_GetHDMIEServiceAuthorizedBitPos
 *  Description     : This function gives client specified HDMI SERVICE AUTHORIZED Bit Mask.
 *
 *  Changes     :
 *  Parameters  :
 *  Returns     : Return the client specified HDMI SERVICE AUTHORIZED Bit Mask
 *
 ******************************************************************************/
USHORT CLIENT_GetHDMIEServiceAuthorizedBitPos(void)
{
    USHORT bit_mask = 0;

    #ifdef CLIENT_HDMI_SERVICE_AUTHORIZED_BIT_MASK
        bit_mask = CLIENT_HDMI_SERVICE_AUTHORIZED_BIT_MASK;
    #endif

    return bit_mask;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetCGMSAValueToControlCompositeOutput
 *  Description   : This function gives CGMSA value to control Linear and VOD
 *
 *  Parameters    : UBYTE *cgmsa_value
 *  Changes       :
 *  Returns       : Return the client specified CGMSA value
 *
 ******************************************************************************/
STATUS CLIENT_GetCGMSAValueToControlCompositeOutput(_out_ UBYTE *cgmsa_value)
{
    STATUS status = ERROR;

#ifdef CLIENT_GET_CGMSA_VALUE
    *cgmsa_value = CLIENT_GET_CGMSA_VALUE;
    status = OK;
#endif /*CLIENT_GET_CGMSA_VALUE*/

    return status;
}

/*******************************************************************************
 *
 *  Function Name   : CLIENT_GetHDCPCopyProtectionBitPos
 *  Description     : This function gives HDCP Copyprotection bit position
 *
 *  Changes     :
 *  Parameters  : UBYTE *card_hdcp_copy_area
 *  Returns     : Return the client specified HDCP bit position
 *
 ******************************************************************************/
STATUS CLIENT_GetHDCPCopyProtectionBitPos(_out_ UBYTE *card_hdcp_copy_area)
{
    STATUS status = ERROR;

#ifdef CLIENT_HDCP_COPY_PROTECTION_BIT_POS
    *card_hdcp_copy_area = CLIENT_HDCP_COPY_PROTECTION_BIT_POS;
    status = OK;
#endif

    return status;
}

/*******************************************************************************
 *  Function Name   : CLIENT_GetNumOfAlternateLanguageCodes
 *  Description     : This function gives client specified No of Alternate Language
 *
 *  Changes     :
 *  Parameters  : UBYTE *no_of_lang_codes
 *  Returns     : Return the No of Alternate Languages
 *
 ******************************************************************************/
STATUS CLIENT_GetNumOfAlternateLanguageCodes(UBYTE *no_of_lang_codes)
{
    STATUS status = ERROR;
#ifdef CLIENT_ALTERNATE_LANGUAGE_CODES
    const ISO639 actual_lang_code[] = {CLIENT_ACTUAL_LANGUAGE_CODES};

    *no_of_lang_codes = sizeof(actual_lang_code)/sizeof(ISO639);
    status = OK;
#endif
    return status;
}

/*******************************************************************************
 *  Function Name   : CLIENT_GetAlternateLanguageCodes
 *  Description     : This function gives client specified Alternate Language
 *                    Code.
 *
 *  Changes     :
 *  Parameters  : ALTERNATE_LANG_CODES *alternate_lang_codes
 *  Returns     : Return the Status
 *
 ******************************************************************************/
STATUS CLIENT_GetAlternateLanguageCodes(ALTERNATE_LANG_CODES *alternate_lang_codes)
{
    STATUS status = ERROR;
#ifdef CLIENT_ALTERNATE_LANGUAGE_CODES
    const ISO639 actual_lang_code[] = {CLIENT_ACTUAL_LANGUAGE_CODES};
    const ISO639 alternate_lang_code[] = {CLIENT_ALTERNATE_LANGUAGE_CODES};

    memcpy(alternate_lang_codes->actual_lang_code, actual_lang_code,
                    sizeof(actual_lang_code));
    memcpy(alternate_lang_codes->alter_lang_code, alternate_lang_code,
                    sizeof(alternate_lang_code));
    alternate_lang_codes->component_mask = 0;
    status = OK;
#endif
    return status;
}


STATUS CLIENT_GetLinkageDescriptorInfo(_out_ TABLE_TYPE *table_type, _out_ LINKAGE_REF *linkage_ref)
{
    STATUS status = ERROR;

    if (( table_type != NULL) && ( linkage_ref != NULL))
    {
        linkage_ref->bat_nit_id = 0;

#if defined (CLIENT_BAT_LINKAGE_TYPE)
        linkage_ref->linkage_type = (UBYTE)CLIENT_BAT_LINKAGE_TYPE;
        *table_type = BAT;
        status = OK;
#elif defined (CLIENT_NIT_LINKAGE_TYPE)
        linkage_ref->linkage_type = (UBYTE)CLIENT_NIT_LINKAGE_TYPE;
        *table_type = NIT;
        status = OK;
#endif
    }
    return status;
}

/******************************************************************************
* Function Name : CLIENT_GetIgnoreCardMsgStatus
*
* Description   : This function will return the card message ignore type which
*                 was defined for the project. Based on the configuration
*                 defined FTA/All services, the card related messages will be
*                 ignored to notify to EPG.
*
*                 The project can define the below possible values,
*                 IGNORE_CARD_MESSAGES_NONE
*                 IGNORE_CARD_MESSAGES_ON_FTA_SERVICES
*                 IGNORE_CARD_MESSAGES_ON_ALL_SERVICES
*
* Parameters    : _in_ IGNORE_CARD_MESSAGES_CONFIG *card_msg
*
* Returns       : Returns ignore card message type defined for project and status.
*
*******************************************************************************/
STATUS CLIENT_GetIgnoreCardMsgStatus(_out_ IGNORE_CARD_MESSAGES_CONFIG *card_config)
{
    STATUS status = ERROR;

#ifdef IGNORE_CARD_MSGS
    *card_config = IGNORE_CARD_MSGS;
    status = OK;
#endif

    return status;
}

/*********************************************************************
 *  Function Name   : CLIENT_GetHouseKeepingConfiguration
 *  Description     : This function returns activity set for requested set
 *                    index.
 *  Changes         :
 *  Parameters      : _in_ USHORT set_index: index of set requested
 *                  : _out_ HOUSE_KEEPING_ACTIVITY_SET *activity_set: requested
 *                     house keeping activity set
 *
 *  Returns         : STATUS
 *                      ERROR - HOUSEKEEPING feature is not enabled
 *                      OK - Successful.
 *                      ILLEGAL_PARAMETER - Set index > total sets
 *********************************************************************/
STATUS CLIENT_GetHouseKeepingConfiguration(_in_ USHORT set_index,
    _out_ HOUSE_KEEPING_ACTIVITY_SET *activity_set)
{
    STATUS status = ERROR;
#ifdef CLIENT_HOUSE_KEEPING_CONFIGURATION
    UBYTE element_index;
    HOUSE_KEEPING_ACTIVITY_SET  hk_activity_set[] = CLIENT_HOUSE_KEEPING_CONFIGURATION ;
    HOUSE_KEEPING_ACTIVITY *activity;

    if (set_index < (sizeof(hk_activity_set) / sizeof(HOUSE_KEEPING_ACTIVITY_SET)))
    {
        activity_set->start_time = hk_activity_set[set_index].start_time;
        activity_set->end_time = hk_activity_set[set_index].end_time;
        activity_set->num_activities = hk_activity_set[set_index].num_activities;
        activity_set->rule_mask_to_start = hk_activity_set[set_index].rule_mask_to_start;
        activity_set->hk_reason = hk_activity_set[set_index].hk_reason;

        for (element_index = 0; element_index <  activity_set->num_activities;  element_index++)
        {
            activity = &hk_activity_set[set_index].activity[element_index];
            activity_set->activity[element_index].id = activity->id;
            activity_set->activity[element_index].threshold_time = activity->threshold_time;
            activity_set->activity[element_index].rule_mask_to_start = activity->rule_mask_to_start;
        }
        status = OK;
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }
#endif
    return status;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_PerformSGDAfterManualTune
 *  Description   : returns whether SGD need to be triggred on bootup or not
 *
 *  Parameters    : none
 *  Returns       : TRUE
 *                  FALSE
 *
 ******************************************************************************/
BOOLEAN CLIENT_PerformSGDAfterManualTune(void)
{
    BOOLEAN perform_SGD = FALSE;

#ifdef CLIENT_PERFORM_SGD_AFTER_MANUAL_TUNE
        perform_SGD = TRUE;
#endif
    return perform_SGD;
}

/*********************************************************************
 *  Function Name   : CLIENT_GetNumOfHouseKeepingActivitySets
 *  Description     : This function returns number of house keeping activity sets.
 *  Parameters      : void
 *  Returns         : UBYTE
 *                      0 - HOUSEKEEPING feature is not enabled
 *                      > 0 - Successful.
 *********************************************************************/
UBYTE CLIENT_GetNumOfHouseKeepingActivitySets(void)
{
    UBYTE num = 0;

#ifdef CLIENT_NUM_OF_HOUSEKEEPING_ACTIVITY_SETS
    num = CLIENT_NUM_OF_HOUSEKEEPING_ACTIVITY_SETS;
#endif

    return num;
}

/*********************************************************************
 *  Function Name   : CLIENT_IsHDDSpinDownReqdWhileHousekeeping
 *  Description     : This client API tells whether HDD should be spinned down during
 *                          housekeeping activities.
 *  Parameters      : void
 *  Returns         : BOOLEAN
 *                          TRUE - If HDD should be spinned down
 *                          FALSE - If HDD should be active
 *********************************************************************/
BOOLEAN CLIENT_IsHDDSpinDownReqdWhileHousekeeping(void)
{
    BOOLEAN spin_down = TRUE;

#ifdef CLIENT_HDD_SPINDOWN_REQD_WHILE_HOUSEKEEPING
    spin_down  = CLIENT_HDD_SPINDOWN_REQD_WHILE_HOUSEKEEPING;
#endif

    return spin_down;
}

/*******************************************************************************
 *  Function Name   : CLIENT_GetParentalRatingEventCachedEnabled
 *  Description     : This function provides whether Parental Lock per event is
 *                  enabled per feature or not.
 *
 *
 *  Changes     :
 *  Parameters  : void
 *  Returns     : Boolean
 *
 ******************************************************************************/

BOOLEAN CLIENT_GetParentalRatingEventCacheEnabled(void)
{
    BOOLEAN is_event_caching_enabled = FALSE;

#ifdef  CLIENT_PARENTAL_RATING_EVENT_CHACHED_SUPPORTED
        is_event_caching_enabled = CLIENT_PARENTAL_RATING_EVENT_CHACHED_SUPPORTED;
#endif

    return is_event_caching_enabled;
}


/*******************************************************************************
 *  Function Name   : CLIENT_IsSecondaryPinUsedForBlockedChannels
 *  Description     : Function to know whether Secondary Pin is used for
 *                    Blocked Channels.
 *
 *  Changes     :
 *  Parameters  : void
 *  Returns     : Boolean
 *
 ******************************************************************************/

BOOLEAN CLIENT_IsSecondaryPinUsedForBlockedChannels(void)
{
    BOOLEAN is_secondary_pin_used = FALSE;

#ifdef  CLIENT_IS_SECONDARY_PIN_USED_FOR_BLOCKED_CHANNELS
        is_secondary_pin_used = CLIENT_IS_SECONDARY_PIN_USED_FOR_BLOCKED_CHANNELS;
#endif

    return is_secondary_pin_used;
}

/*******************************************************************************
 *  Function Name   : CLIENT_GetMaxParentalRatingValue
 *  Description     : The maximum value of rating used by broadcaster.
 *                    The default value will be 15(age18+).
 *
 *  Returns         : UBYTE max_rating
 *
 ******************************************************************************/
UBYTE CLIENT_GetMaxParentalRatingValue(void)
{
    UBYTE max_rating = 0x0F;

#ifdef CLIENT_MAX_PARENTAL_RATING_VALUE
    max_rating = CLIENT_MAX_PARENTAL_RATING_VALUE;
#endif
    return max_rating;
}

/*******************************************************************************
 *  Function Name   : CLIENT_GetThresholdTimeInStandbyToStartActivity
 *  Description     : Get the time for which STB need to wait in active standby
 *                    before checking for any scheduled activity. Ex wait for
 *                    1 min in standby and then check for any activity.
 *
 *  Parameters  : void
 *  Returns     : ULONG duration in secs
 *
 ******************************************************************************/
ULONG CLIENT_GetThresholdTimeInStandbyToStartActivity(void)
{
    ULONG duration = 0; /*0 as default, no waiting*/
#ifdef CLIENT_THRESHOLD_TIME_TO_START_ACTIVITY_CHECK
    duration = CLIENT_THRESHOLD_TIME_TO_START_ACTIVITY_CHECK;
#endif
return duration;
}

/*******************************************************************************
 *  Function Name   : CLIENT_GetPassiveStandbyWindowDuration
 *  Description     : To get the window duration in which if no activity is
 *                    scheduled, STB can be put in to passive standby.
 *
 *  Changes     :
 *  Parameters  : void
 *  Returns     : ULONG duration in secs
 ******************************************************************************/

ULONG CLIENT_GetPassiveStandbyWindow(void)
{
    ULONG duration = 1*60*60;/*1 hr as Default*/

#ifdef CLIENT_PASSIVE_STANDBY_WINDOW
    duration = CLIENT_PASSIVE_STANDBY_WINDOW;
#endif

    return duration;
}
/*******************************************************************************
 *  Function Name   : CLIENT_GetMaxPassiveStandbyDuration
 *  Description     : To get the maximum duration for which STB can be kept in
 *                    passive standby.
 *
 *  Changes     :
 *  Parameters  : void
 *  Returns     : ULONG duration in secs
 *
 ******************************************************************************/

ULONG CLIENT_GetMaxPassiveStandbyDuration(void)
{
     /*STB will be in passive standby indefinitely and shall wakeup only by user
     * interaction*/
    ULONG duration = 0;

#ifdef CLIENT_MAX_PASSIVE_STANDBY_DURATION
        duration = CLIENT_MAX_PASSIVE_STANDBY_DURATION;
#endif

    return duration;
}

/*******************************************************************************
 *  Function Name   : CLIENT_GetDefaultPassiveStandbyDuration
 *  Description     : To get the default duration for which STB can be kept in
 *                    passive standby. If current time information is not available,
 *                    STB shall be kept in passive standby mode for a default duration.
 *
 *  Changes     :
 *  Parameters  : void
 *  Returns     : ULONG duration in secs
 *
 ******************************************************************************/

ULONG CLIENT_GetDefaultPassiveStandbyDuration(void)
{
    /*For duration 0 STB will be in passive standby indefinitely and shall wakeup
    * only by user interaction*/
    ULONG duration = 0;

#ifdef CLIENT_DEFAULT_PASSIVE_STANDBY_DURATION
    duration = CLIENT_DEFAULT_PASSIVE_STANDBY_DURATION;
#endif

    return duration;
}

/*******************************************************************************
 *  Function Name   : CLIENT_GetSTBWakeUpGuardDuration
 *  Description     : To get the guard duration for STB wakeup. This is to wake
 *                  up STB in advance for any activity to give some duration for
 *                  system to be in initialised state.
 *
 *  Changes     :
 *  Parameters  : void
 *  Returns     : ULONG duration in secs
 *
 ******************************************************************************/
ULONG CLIENT_GetSTBWakeUpGuardDuration(void)
{
    /*Default duration is 1 min*/
    ULONG duration = 1*60;

#ifdef CLIENT_STB_WAKEUP_GUARD_DURATION
        duration = CLIENT_STB_WAKEUP_GUARD_DURATION;
#endif

    return duration;
}

/*******************************************************************************
 *  Function Name   : CLIENT_ConsiderReminderInStandby
 *  Description     : To know whether, in standby mode STB should consider reminders
 *                    for initiating any activity and STB shouldn't enter passive
 *                    standby when reminder events is scheduled in passive standby
 *                    window.If true, STB will consider reminder as one of
 *                    wake up activity.
 *
 *  Changes     :
 *  Parameters  : void
 *  Returns     : BOOLEAN TRUE- STB to consider reminder events for wakeup.
 *                        FALSE - if not.
 *
 ******************************************************************************/
BOOLEAN CLIENT_ConsiderReminderInStandby(void)
{
    BOOLEAN consider_reminder = FALSE;

#ifdef CLIENT_CONSIDER_REMINDER_IN_STANDBY
        consider_reminder = CLIENT_CONSIDER_REMINDER_IN_STANDBY;
#endif

    return consider_reminder;
}

/*******************************************************************************
 *  Function Name   : CLIENT_GetSoftwareDownloadDuration
 *  Description     : To get the software download time duration.
 *
 *  Changes     :
 *  Parameters  : void
 *  Returns     : ULONG duration in secs
 *
 ******************************************************************************/
USHORT CLIENT_GetSoftwareDownloadDuration(void)
{
    USHORT duration = (30 * SECONDS_PER_MINUTE);
#ifdef CLIENT_SOFTWARE_DOWNLOAD_DURATION_IN_SEC
    duration = CLIENT_SOFTWARE_DOWNLOAD_DURATION_IN_SEC;
#endif
    return duration;
}

/*******************************************************************************
*  Function Name : CLIENT_ GetXTVCapabilityMask
*  Description   : function to get the XTV capability masks
*  Parameters  : void
*  Changes      :
*  Returns        : UBYTE  xtv_capability_mask (masks- CA_XTV_SUBSCRIBER_MASK &
*                           CA_VALID_PECM_KEY_AVAILABLE_MASK)
******************************************************************************/

UBYTE CLIENT_GetXTVCapabilityMask(void)
{   /* XTV subscriber mask is returned by default*/
    UBYTE xtv_capability_mask = CA_XTV_SUBSCRIBER_MASK;
#ifdef CLIENT_XTV_CAPABILITY_MASK
    xtv_capability_mask = CLIENT_XTV_CAPABILITY_MASK;
#endif
    return xtv_capability_mask;
}


/*******************************************************************************
 *
 *  Function Name : CLIENT_NumEnhancedKey
 *  Description   : returns the number of enhanced key requested.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : USHORT
 *
 ******************************************************************************/
USHORT CLIENT_NumEnhancedKey(void)
{
    USHORT num_enhanced_key = 0;

    #ifdef CLIENT_LONG_REPEAT_KEY_TABLE
        num_enhanced_key = sizeof (f_enhanced_key_table)/sizeof(ENHANCED_KEY_INFO);
    #endif
    return num_enhanced_key;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_getEnhancedKeyInfo
 *  Description   : Returns the client enhanced key info from the #define at the specified index
 *  Note: In map table key type should be KEY_EVENT_TYPE_REPEAT, KEY_EVENT_TYPE_LONG or
 *  KEY_EVENT_TYPE_NONE
 *
 *  Parameters    : _in_ key_table_index, _out_ key_code, _out_ key_type
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS  CLIENT_getEnhancedKeyInfo(USHORT key_table_index,ULONG *key_code,ULONG *key_type)
{
    STATUS status = ERROR;

#ifdef CLIENT_LONG_REPEAT_KEY_TABLE
    if (key_table_index < sizeof (f_enhanced_key_table)/sizeof(ENHANCED_KEY_INFO))
    {
        *key_code  = f_enhanced_key_table[key_table_index].key_code;
        *key_type = f_enhanced_key_table[key_table_index].key_type;
        status = OK;
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }
#endif
    return status;
}

/*******************************************************************************
 *  Function Name : CLIENT_GetLongKeyDuration
 *  Description   : returns the key hold duration for long key detect.
 *                  if FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR the value of
 *                  CLIENT_LONG_KEY_DURATION should be multiple of
 *                  repeat period in CLIENT_KEY_REPEAT_PERIOD.
 *                  else if FEATURE_LONG_REPEAT_KEY_SUPPORT is defined, user can set
 *                  any value in ms.
 *  Parameters    : None
 *  Returns       : ULONG
 ******************************************************************************/
ULONG CLIENT_GetLongKeyDuration(void)
{
    ULONG key_duration = 0;

    #ifdef CLIENT_LONG_KEY_DURATION
        key_duration = CLIENT_LONG_KEY_DURATION;
    #endif

    return key_duration;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetRepeatKeyLatency
 *  Description   : returns the key latency duration for repeat key.
 *                  Latency period is time duration to detect firt key repeat.
 *  Parameters    :
 *  Changes       :
 *  Returns       : ULONG
 *
 ******************************************************************************/
ULONG CLIENT_GetRepeatKeyLatency(void)
{
    ULONG key_latency = 0;

    #ifdef CLIENT_REPEAT_KEY_LATENCY
        key_latency = CLIENT_REPEAT_KEY_LATENCY;
    #endif
    return key_latency;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetRepeatKeyDuration
 *  Description   : returns the key hold duration for repeat key detect.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : ULONG
 *
 ******************************************************************************/
ULONG CLIENT_GetRepeatKeyDuration(void)
{
    ULONG key_duration = 0;

    #ifdef CLIENT_REPEAT_KEY_DURATION
        key_duration = CLIENT_REPEAT_KEY_DURATION;
    #endif
    return key_duration;
}

/******************************************************************************/
/* Function Name: CLIENT_GetServicePreferredComponents                        */
/*                                                                            */
/* Description  : This function returns project specific preferred CA         */
/*                components based on service type, defined in Client.h.      */
/*                                                                            */
/* Parameters   : svc_type - Service Type                                     */
/*                svc_preferred_comp - Preferred components of given service  */
/*                                                                            */
/* Returns      : STATUS - OK, if Client defines preferred components for     */
/*                             given service type.                            */
/*                       - ERROR, otherwise.                                  */
/******************************************************************************/
STATUS CLIENT_GetServicePreferredComponents(_in_ SERVICE_TYPE svc_type, _out_ APP_CA_SERVICE_PREFERRED_COMPONENTS *svc_preferred_comp)
{
    STATUS status = ERROR;
#ifdef CLIENT_SERVICE_PREFERRED_COMPONENTS
    USHORT svc_type_count = 0;
    USHORT comp_count = 0;
    USHORT max_service_types = 0;

    if (svc_preferred_comp != NULL)
    {
        max_service_types = sizeof(f_client_svc_preferred_components) / sizeof(APP_CA_SERVICE_PREFERRED_COMPONENTS);

        for(svc_type_count = 0; svc_type_count < max_service_types; svc_type_count++)
        {
            if(f_client_svc_preferred_components[svc_type_count].service_type == svc_type)
            {
                svc_preferred_comp->service_type = f_client_svc_preferred_components[svc_type_count].service_type;
                svc_preferred_comp->num_components = f_client_svc_preferred_components[svc_type_count].num_components;
                if(svc_preferred_comp->num_components > MAX_NUM_COMPONENTS)
                {
                    svc_preferred_comp->num_components = MAX_NUM_COMPONENTS;
                }

                for(comp_count = 0; comp_count < svc_preferred_comp->num_components; comp_count++)
                {
                    svc_preferred_comp->ca_component[comp_count] = f_client_svc_preferred_components[svc_type_count].ca_component[comp_count];
                }
                status = OK;
                break;
            }
        }
    }
#endif

    return status;
}

/*******************************************************************************
 *  Function Name   : CLIENT_GetTimeoutForCaCallbackTrigger
 *  Description     : Function to know whether CACallback trigger is required
 *                    or not on signal loss, and if required then delay in
 *                    seconds before trigger the ca callback.
 *
 *  Changes     :
 *  Parameters  : _out_ ULONG* time_out_value
 *
 *  Returns     : STATUS
 *              OK if client has provided time_out_value else ERROR.
 ******************************************************************************/
STATUS
    CLIENT_GetTimeOutForCaCallbackTrigger(_out_ ULONG* time_out_value)
    {
        STATUS status = ERROR;

#ifdef CLIENT_TIMEOUT_FOR_CA_CALLBACK_TRIGGER
        if(time_out_value != NULL)
        {
            *time_out_value = CLIENT_TIMEOUT_FOR_CA_CALLBACK_TRIGGER;
            status = OK;
        }
#endif

        return status;
    }

/*****************************************************************************
*
* Function Name :   CLIENT_GetNetworkSearchInfoCount
* Description   :   Get Network Search Info count for the given network
*
* Parameters    :   IN  : nw_type - Type of network (satellite or terrestrial or
*                        cable)
*                   OUT : nw_info_count - Number of avaialbe networks
*
* Returns       :   STATUS - if not OK, network info is not defied in client
*
*****************************************************************************/
STATUS CLIENT_GetNetworkSearchInfoCount(_in_ NETWORK_TYPE nw_type, _out_ USHORT* nw_info_count)
{
    STATUS status = ERROR;

    switch (nw_type)
    {
#ifdef CLIENT_TERRESTRIAL_NETWORK_INFO
        case NETWORK_TYPE_TERRESTRIAL:
        {
            *nw_info_count = sizeof(f_client_ter_nw_info) / sizeof(TERRESTRIAL_NETWORK_INFO);
            status = OK;
            break;
        }
#endif /* CLIENT_TERRESTRIAL_NETWORK_INFO */

#ifdef CLIENT_ISDB_TERRESTRIAL_NETWORK_INFO
        case NETWORK_TYPE_ISDB_TERRESTRIAL:
        {
            *nw_info_count = sizeof(f_client_isdb_ter_nw_info) / sizeof(ISDB_TERRESTRIAL_NETWORK_INFO);
            status = OK;
            break;
        }
#endif /* CLIENT_ISDB_TERRESTRIAL_NETWORK_INFO */

#ifdef CLIENT_ATSC_TERRESTRIAL_NETWORK_INFO
    case NETWORK_TYPE_ATSC_TERRESTRIAL:
        {
            *nw_info_count = sizeof(f_client_atsc_ter_nw_info) / sizeof(ATSC_TERRESTRIAL_NETWORK_INFO);
            status = OK;

            break;
        }

#endif

        default:
            *nw_info_count = 0;
            break;
    }

    return status;
}

/*****************************************************************************
*
* Function Name :   CLIENT_GetNetworkSearchInfo
* Description   :   Get Network Search Info for the given network and the index
*
* Parameters    :   IN  : nw_type - Type of network (satellite or terrestrial or
*                         cable)
*                   IN  : nw_index - Index in the search network info list
*                   OUT : nw_info_count - Number of avaialbe networks
*
* Returns       :   STATUS - if not OK, network info is not defied in client
*
*****************************************************************************/
STATUS CLIENT_GetNetworkSearchInfo(_in_ NETWORK_TYPE nw_type, _in_ USHORT nw_index, _out_ NETWORK_INFO* nw_info)
{
    STATUS status = ERROR;

    switch (nw_type)
    {
#ifdef CLIENT_TERRESTRIAL_NETWORK_INFO
        case NETWORK_TYPE_TERRESTRIAL:
        {
            USHORT nw_info_count = 0;
            nw_info_count = sizeof(f_client_ter_nw_info) / sizeof(TERRESTRIAL_NETWORK_INFO);
            if ((nw_info != NULL) && (nw_index < nw_info_count))
            {
                nw_info->network_info_type = NETWORK_TYPE_TERRESTRIAL;
                nw_info->network.terrestrial_network_info = f_client_ter_nw_info[nw_index];
                status = OK;
            }
            break;
        }
#endif /* CLIENT_TERRESTRIAL_NETWORK_INFO */

#ifdef CLIENT_ISDB_TERRESTRIAL_NETWORK_INFO
        case NETWORK_TYPE_ISDB_TERRESTRIAL:
        {
            USHORT nw_info_count = 0;
            nw_info_count = sizeof(f_client_isdb_ter_nw_info) / sizeof(ISDB_TERRESTRIAL_NETWORK_INFO);
            if ((nw_info != NULL) && (nw_index < nw_info_count))
            {
                nw_info->network_info_type = NETWORK_TYPE_ISDB_TERRESTRIAL;
                nw_info->network.isdb_terrestrial_network_info = f_client_isdb_ter_nw_info[nw_index];
                status = OK;
            }
            break;
        }
#endif /* CLIENT_TERRESTRIAL_NETWORK_INFO */

#ifdef CLIENT_ATSC_TERRESTRIAL_NETWORK_INFO
        case NETWORK_TYPE_ATSC_TERRESTRIAL:
        {
            USHORT nw_info_count = 0;
            nw_info_count = sizeof(f_client_atsc_ter_nw_info) / sizeof(ATSC_TERRESTRIAL_NETWORK_INFO);
            if ((nw_info != NULL) && (nw_index < nw_info_count))
            {
                nw_info->network_info_type = NETWORK_TYPE_ATSC_TERRESTRIAL;
                nw_info->network.atsc_terrestrial_network_info = f_client_atsc_ter_nw_info[nw_index];
                status = OK;
            }
            break;
        }
#endif /* CLIENT_ATSC_TERRESTRIAL_NETWORK_INFO */

        default:
            break;
    }

    return status;
}



/******************************************************************************/
/* Function Name: CLIENT_GetResolutionsToAcquire                              */
/*                                                                            */
/* Description  : This function returns Number of resoutions to acquire       */
/*                defined in Client.h. NOTE : "Not recomended to enable this  */
/*                feature for themes before analysing the memory impact" as   */
/*                acquiring all files for themes need lot of memory in heap   */
/*                                                                            */
/* Parameters   : NONE                                                        */
/*                                                                            */
/* Returns      : ULONG                                                       */
/*                       Get resolution types to acquire                      */
/******************************************************************************/
ULONG CLIENT_GetResolutionsToAcquire(void)
{
    ULONG resolutions_to_acquire = 0;

#ifdef  CLIENT_RESOLUTIONS_TO_ACQUIRE
    resolutions_to_acquire = CLIENT_RESOLUTIONS_TO_ACQUIRE;
#endif

    return resolutions_to_acquire;
}


/*********************************************************************
 *  Function Name:  CLIENT_GetWhiteListedDeviceList
 *  Description:   Function returns the device info list for the bus
 *  type given as input. Currently it supports bus type as esata and usb.
 *  The caller should update the bus type information.
 *
 *
 *  Changes:
 *  Parameters:     _in_out_ void** device_info
 *                     Caller should update the bus type.Depending upon the
 *                  the bus type the info list and list size is returned.
 *
 *  Returns         : OK if success else ERROR.
 *
 *********************************************************************/
    STATUS CLIENT_GetWhiteListedDeviceList(_in_out_ void** device_info)
     {
        STATUS status = ERROR;
        if(device_info != NULL)
        {
#ifdef CLIENT_WHITE_LISTED_DEVICE_LIST
             if (((DEVICE_INFORMATION *)(*device_info))->bus_type == ENG_BUS_TYPE_USB)
             {
                ((DEVICE_INFORMATION *)(*device_info))->list_size = sizeof(f_DeviceList)/sizeof(USB_DEVICE_INFORMATION);
                ((DEVICE_INFORMATION *)(*device_info))->info_list.usb_device_info = (USB_DEVICE_INFORMATION*) f_DeviceList;
                status = OK;
             }
#endif
#ifdef CLIENT_WHITE_LISTED_ESATA_DEVICE_LIST
            if (((DEVICE_INFORMATION *)(*device_info))->bus_type == ENG_BUS_TYPE_ESATA)
             {

                ((DEVICE_INFORMATION *)(*device_info))->list_size = sizeof(f_EsataDeviceList)/sizeof(ESATA_DEVICE_INFORMATION);
                ((DEVICE_INFORMATION *)(*device_info))->info_list.esata_device_info = (ESATA_DEVICE_INFORMATION*) f_EsataDeviceList;

                status = OK;
             }
#endif
        }
        return status;
    }
LNB_CONFIG_EX* CLIENT_GetLnbListinfo( USHORT *LnbListSize )
    {
        LNB_CONFIG_EX* lnb_config = NULL;
        *LnbListSize =0;
#ifdef CLIENT_MULTIPLE_LNB_TYPES_CONFIG
        lnb_config = f_lnb_config;
        *LnbListSize = sizeof(f_lnb_config)/sizeof(LNB_CONFIG_EX);
#endif
        return lnb_config;
    }

STATUS CLIENT_GetSupportedSATCRDeviceIds(_out_ ULONG *satcr_devices_id_buff)
{
    STATUS status = ERROR;
    UBYTE num_devices = 0;
    UBYTE idx = 0;

#if defined (CLIENT_SATCR_DEVICE_ID_LIST_SUPPORTED)
    ULONG satcr_devices_id[] = CLIENT_SATCR_DEVICE_ID_LIST_SUPPORTED;
    num_devices = NELEMENTS(satcr_devices_id);
#elif defined (CLIENT_SATCR_DEVICES_INFO)
    ULONG satcr_devices_id[] = {SATCR_DEVICE_1,SATCR_DEVICE_2};
    num_devices = 2;
#else
    ULONG satcr_devices_id[] = {SATCR_DEVICE_1};
    num_devices = 1;
#endif

    if((satcr_devices_id_buff != NULL) && (num_devices != 0))
    {
        for(idx = 0; idx < num_devices; idx++)
        {
            satcr_devices_id_buff[idx] = satcr_devices_id[idx];
        }
        status = OK;
    }

    return status;
}



/*********************************************************************
 *  Function Name:  CLIENT_GetMinStorageDeviceCapacity
 *  Description:    This function returns minimum storage device capacity in GB units.
 *
 *  Changes:
 *  Parameters:     VOID
 *
 *  Returns         : USHORT
 *                      min_device_capacity
 *********************************************************************/
 USHORT
    CLIENT_GetMinStorageDeviceCapacity(void)
    {
        USHORT  min_device_capacity = 0;

#ifdef CLIENT_XTVLITE_MIN_DISK_CAPACITY
        min_device_capacity = CLIENT_XTVLITE_MIN_DISK_CAPACITY;
#endif
        return min_device_capacity;
    }

/*********************************************************************
 *  Function Name:  : CLIENT_GetMaxStorageDeviceCapacity
 *  Description:    : This function returns maximum storage device
 *                    capacity in GB units. By default this function
 *                    returns two terabyte as max device capacity.
 *  Changes:
 *  Parameters:     : VOID
 *
 *  Returns         : USHORT
 *                      max_device_capacity
 *********************************************************************/
 USHORT
    CLIENT_GetMaxStorageDeviceCapacity(void)
    {
        USHORT  max_device_capacity = 2*1024;

#ifdef CLIENT_XTVLITE_MAX_DISK_CAPACITY
        max_device_capacity = CLIENT_XTVLITE_MAX_DISK_CAPACITY;
#endif
        return max_device_capacity;
    }

/*********************************************************************
 *  Function Name:  CLIENT_IsGreenListCheckRequired
 *  Description:    This function says either green list check for device
 *      validation is required or not.
 *
 *  Changes:
 *  Parameters:     VOID
 *
 *  Returns         : BOOLEAN
 *                      TRUE - If enabled
 *                      FALSE -If disabled
 *********************************************************************/
BOOLEAN
    CLIENT_IsGreenListCheckRequired(void)
    {
        BOOLEAN ret = FALSE;

#ifdef CLIENT_STORAGE_DEVICE_GREEN_LIST_CHECK_ENABLED
        ret = CLIENT_STORAGE_DEVICE_GREEN_LIST_CHECK_ENABLED;
#endif
        return ret;
    }

/*********************************************************************
 *  Function Name:  CLIENT_GetMinReadThroughput
 *  Description:    This function returns minimum read throughput of storage device.
 *
 *  Changes:
 *  Parameters:     VOID
 *
 *  Returns         : USHORT
 *                      min_read_throughput
 *********************************************************************/
USHORT
    CLIENT_GetMinReadThroughput(void)
    {
        USHORT  min_read_throughput= 0;

#ifdef CLIENT_MIN_RD_THROUGHPUT
        min_read_throughput = CLIENT_MIN_RD_THROUGHPUT;
#endif
        return min_read_throughput;
    }
/*********************************************************************
 *  Function Name:  CLIENT_GetServiceTypeForPFEventFiltering
 *  Description:    This macro is used to ignore the duplicate
 *                  PF notification(EV_NEW_EIT_PF_SUB_TABLE) for the
 *                  same event based on the client specific service types
 *  Changes:
 *  Parameters:     void
 *  Returns         : ULONG
 *                      service type mask
 *********************************************************************/

ULONG
    CLIENT_GetServiceTypeForPFEventFiltering(void)
    {
        ULONG service_for_pf_filtering = SERV_TYPE_MASK_UNKNOWN;
#ifdef CLIENT_SERVICE_TYPE_FOR_PF_EVENT_FILTERING
        service_for_pf_filtering = CLIENT_SERVICE_TYPE_FOR_PF_EVENT_FILTERING;
#endif
        return service_for_pf_filtering;
    }

/*********************************************************************
 *  Function Name:  CLIENT_GetMinWriteThroughput
 *  Description:    This function returns minimum write throughput of storage device.
 *
 *  Changes:
 *  Parameters:     VOID
 *
 *  Returns         : USHORT
 *                      min_write_throughput
 *********************************************************************/
USHORT
    CLIENT_GetMinWriteThroughput(void)
    {
        USHORT  min_write_throughput = 0;

#ifdef CLIENT_MIN_WR_THROUGHPUT
        min_write_throughput = CLIENT_MIN_WR_THROUGHPUT;
#endif
        return min_write_throughput;
    }

/*********************************************************************
 *  Function Name:  CLIENT_GetEitPFEventStartTimeTolerance
 *  Description: Get the tolerance value for EIT start time
 *                  from client.
 *  Changes:
 *  Parameters: VOID
 *
 *  Returns : USHORT (value in  sec)
 *********************************************************************/
USHORT CLIENT_GetEitPFEventStartTimeTolerance(void)
{
    USHORT eitpf_start_time_tolerance = 0;

    #ifdef CLIENT_EITPF_EVENT_START_TIME_TOLERANCE
        eitpf_start_time_tolerance =  CLIENT_EITPF_EVENT_START_TIME_TOLERANCE;
    #endif

    return eitpf_start_time_tolerance;
}


/******************************************************************************/
/* Function Name: CLIENT_IsAVBlockedOnViewingProblem                          */
/*                                                                            */
/* Description  : Function to check if AV has to be blocked, when either Audio*/
/*                or Video component has a viewing problem.                   */
/*                                                                            */
/*                CAUTION: No project should enable AV Blocking on viewing    */
/*                problem, unless CORE is built with COMP_ENABLE_NEW_HANDLING */
/*                feature enabled for that project.                           */
/*                                                                            */
/* Parameters   : NONE                                                        */
/*                                                                            */
/* Returns      : BOOLEAN - TRUE, If AV has to be blocked                     */
/*                          FALSE Otherwise.                                  */
/******************************************************************************/
BOOLEAN CLIENT_IsAVBlockedOnViewingProblem(void)
{
    UBYTE is_AV_blocked = FALSE;

#ifdef CLIENT_BLOCK_AV_ON_VIEWING_PROBLEM
    is_AV_blocked = CLIENT_BLOCK_AV_ON_VIEWING_PROBLEM;
#endif

    return is_AV_blocked;
}

/******************************************************************************/
/* Function Name: CLIENT_IsAVBlockedOnOPPVLowBalExpiry                        */
/*                                                                            */
/* Description  : Function to check if AV has to be blocked on channel tune   */
/*                when OPPV Subscription Exp Date is Elapsed.                 */
/*                                                                            */
/*                NOTE : Project,which need this feature can enable this      */
/*                through client configuration                                */
/*                                                                            */
/* Parameters   : NONE                                                        */
/*                                                                            */
/* Returns      : BOOLEAN - TRUE, If AV has to be blocked                     */
/*                          FALSE Otherwise.                                  */
/******************************************************************************/
BOOLEAN CLIENT_IsAVBlockedOnOPPVLowBalExpiry(void)
{
    UBYTE is_AV_blocked = FALSE;

#ifdef CLIENT_BLOCK_AV_ON_OPPV_LOW_BAL_EXPIRY
    is_AV_blocked = CLIENT_BLOCK_AV_ON_OPPV_LOW_BAL_EXPIRY;
#endif

    return is_AV_blocked;
}

/******************************************************************************
 *  Function Name : CLIENT_GetStartFavouriteChannelNumber
 *  Description   : To get start favourite channel number.
 *  Parameters    : _out_ USHORT *fav_start_chan_num
 *  Changes       :
 *  Returns       : STATUS
******************************************************************************/
STATUS CLIENT_GetStartFavouriteChannelNumber (_out_ USHORT *fav_start_chan_num)
{
    STATUS status = ERROR;
#ifdef CLIENT_FAVOURITE_CHAN_NUM_RANGE
    if (NULL != fav_start_chan_num)
    {
        *fav_start_chan_num = (USHORT)CLIENT_FAVOURITE_CHAN_NUM_RANGE;
        status = OK;
    }
#endif
    return status;
}

/******************************************************************************
 *  Function Name : CLIENT_IsRBDisabledOnStoredServices
 *  Description   : Get the RB state (enabled/disabled) on stored service.
 *                  Stored service represent the services which are scanned and
 *                  stored in NVRAM or FLASH.
 *
 *  Parameters    : NONE
 *  Changes       :
 *  Returns       : BOOLEAN - RB state - Enabled (FALSE) or disabled (TRUE)
******************************************************************************/
BOOLEAN CLIENT_IsRBDisabledOnStoredServices(void)
{
    BOOLEAN is_rb_disabled_on_stored = FALSE;

#ifdef CLIENT_RB_DISABLED_FOR_STORED_SERVICES
    is_rb_disabled_on_stored = CLIENT_RB_DISABLED_FOR_STORED_SERVICES;
#endif

    return is_rb_disabled_on_stored;
}



/******************************************************************************
 *
 *  Function Name : CLIENT_GetVODLinkageServiceType
 *  Description   : Get the Linakge service type to be use to get the cable VOD service group ID.
 *                : For Example for KBW VOD SGD it is 0xA6.
 *  Parameters    :
 *  Changes       :
 *  Returns       : UBYTE linkage service type
******************************************************************************/

UBYTE CLIENT_GetVODLinkageServiceType(void)
{
    UBYTE linkage_srv_type = 0;
    #ifdef CLIENT_VOD_SGD_LINKAGE_SERVICE_TYPE
        linkage_srv_type = CLIENT_VOD_SGD_LINKAGE_SERVICE_TYPE;
    #endif
    return linkage_srv_type;
}

/******************************************************************************
 *
 *  Function Name : CLIENT_GetVODServiceGroupIDMask
 *  Description   : Get the service group discovery mask value to be used to calculate
 *                : VOD service group ID from Barker TS ID.
 *                : For example for GET MSB 13bit of barker TS indicate vod service group id.
 *                : so for GET this mask has to define as 13 in client.h
 *                : This function has to be used in sync with the below client function, but if
 *                : not used, default of VOD_SGD_MASK_TYPE_SHIFTING will be used, for
 *                : backward compatibility
 *  Parameters    :
 *  Changes       :
 *  Returns       : mask value
******************************************************************************/

UBYTE CLIENT_GetVODServiceGroupIDMask(void)
{
    UBYTE srv_group_mask = NUMBER_OF_BITS_IN_VOD_BARKER_TS;
    #ifdef CLIENT_VOD_SGD_MASK
        srv_group_mask = CLIENT_VOD_SGD_MASK;
    #endif
    return srv_group_mask;
}

/******************************************************************************
 *
 *  Function Name : CLIENT_GetVODServiceGroupIDMaskType
 *  Description   : Get the mask which is used to determine how the service group discovery
 *                : used to calculate VOD service group ID from Barker TS ID. For example:
 *                : - VOD_SGD_MASK_TYPE_MASKING if only masking of group id is to be used.
 *                : - VOD_SGD_MASK_TYPE_SHIFTING if only shifting of group id is to be used.
 *                : - (VOD_SGD_MASK_TYPE_SHIFTING | VOD_SGD_MASK_TYPE_MASKING)
 *                :   if both shifting and masking of group id is to be used.
 *                : Default value of VOD_SGD_MASK_TYPE_SHIFTING if CLIENT_VOD_SGD_MASK_TYPE
 *                : not defined in client.h
 *  Parameters    :
 *  Changes       :
 *  Returns       : mask value
******************************************************************************/

UBYTE CLIENT_GetVODServiceGroupIDMaskType(void)
{
    UBYTE srv_group_mask_type = VOD_SGD_MASK_TYPE_SHIFTING;

    #ifdef CLIENT_VOD_SGD_MASK_TYPE
        srv_group_mask_type = CLIENT_VOD_SGD_MASK_TYPE;
    #endif
    return srv_group_mask_type;
}

/******************************************************************************
 *
 *  Function Name : CLIENT_GetVODServiceGroupIDMaskValue
 *  Description   : Get the service group discovery mask value to be used to calculate
 *                : VOD service group ID from Barker TS ID.
 *                : For example for ASTER the CLIENT_VOD_SGD_MASK is defined to 0xFFF0.
 *                : This function has to be used in sync with the above client function.
 *  Parameters    :
 *  Changes       :
 *  Returns       : mask value
******************************************************************************/

ULONG CLIENT_GetVODServiceGroupIDMaskValue(void)
{
    ULONG srv_group_mask = VOD_SGD_DEFAULT_MASK;

    #ifdef CLIENT_VOD_SGD_MASK_VALUE
        srv_group_mask = CLIENT_VOD_SGD_MASK_VALUE;
    #endif
    return srv_group_mask;
}


/******************************************************************************
 *  Function Name : CLIENT_IsSIParentalRatingEnabledForFTAService

 *  Description   :  Function to enable/disable  SI parental rating for FTA services
 *
 *  Parameters    : NONE
 *  Returns       : BOOLEAN  value
******************************************************************************/
BOOLEAN CLIENT_IsSIParentalRatingEnabledForFTAService(void)
{
    BOOLEAN     si_parental_rating_enabled = TRUE;
#ifdef CLIENT_ENABLE_SI_PARENTAL_RATING_FOR_FTA_SERVICE
    si_parental_rating_enabled = CLIENT_ENABLE_SI_PARENTAL_RATING_FOR_FTA_SERVICE;
#endif
    return si_parental_rating_enabled;
}

BOOLEAN CLIENT_IsDVBTableSigningEnabled(void)
{
    BOOLEAN is_enabled = FALSE;

#ifdef CLIENT_ENABLE_DVB_TABLE_SIGNING
    is_enabled = CLIENT_ENABLE_DVB_TABLE_SIGNING;
#endif
    return is_enabled;
}

STATUS CLIENT_GetNITPassphrase(_in_out_ UBYTE *num_of_signature, _out_ NIT_PASSPHRASE *nit_signature_info)
{
    STATUS  status = ERROR;
#ifdef CLIENT_NIT_PASS_PHRASE_LIST
    USHORT  loop_cnt = 0;
    UBYTE   nit_passphrases[EPGE_NV_MAX_PASS_PHRASE_COUNT][CLIENT_MAX_NON_MODIFIABLE_PASS_PHRASE_BYTES + 1] = CLIENT_NIT_PASS_PHRASE_LIST;

    for (loop_cnt = 0;
        loop_cnt < *num_of_signature && loop_cnt < EPGE_NV_MAX_PASS_PHRASE_COUNT;
        loop_cnt++)
    {
        memcpy(&nit_signature_info[loop_cnt].passphrase,
            &nit_passphrases[loop_cnt], CLIENT_MAX_NON_MODIFIABLE_PASS_PHRASE_BYTES);
        nit_signature_info[loop_cnt].passphrase_length = CLIENT_MAX_NON_MODIFIABLE_PASS_PHRASE_BYTES;
    }
    *num_of_signature = loop_cnt;
    status = OK;
#endif

    return status;
}

STATUS CLIENT_GetBATPassphrase(_in_out_ UBYTE *num_of_signature, _out_ BAT_PASSPHRASE *bat_signature_info)
{
    STATUS  status = ERROR;
#ifdef CLIENT_BAT_PASS_PHRASE_LIST
    USHORT  loop_cnt  = 0;
    UBYTE   bat_passphrases[EPGE_NV_MAX_PASS_PHRASE_COUNT][CLIENT_MAX_NON_MODIFIABLE_PASS_PHRASE_BYTES + 1] = CLIENT_BAT_PASS_PHRASE_LIST;

    for (loop_cnt = 0;
        loop_cnt < *num_of_signature && loop_cnt < EPGE_NV_MAX_PASS_PHRASE_COUNT;
        loop_cnt++)
    {
        memcpy(&bat_signature_info[loop_cnt].passphrase,
            &bat_passphrases[loop_cnt], CLIENT_MAX_NON_MODIFIABLE_PASS_PHRASE_BYTES);
        bat_signature_info[loop_cnt].passphrase_length = CLIENT_MAX_NON_MODIFIABLE_PASS_PHRASE_BYTES;
    }
    *num_of_signature = loop_cnt;
    status = OK;
#endif

    return status;
}

STATUS CLIENT_GetPassphraseCardRegionBlockIndex(_out_ UBYTE *region_block_index)
{
    STATUS status = ERROR;
#ifdef CLIENT_PASS_PHRASE_CARD_REGION
    *region_block_index = CLIENT_PASS_PHRASE_CARD_REGION;
    status = OK;
#endif
    return status;
}

/******************************************************************************
 *
 *  Function Name : CLIENT_GetOverlayApplicationData
 *  Description   : Get the default values for the overlay application.
 *                : For example for HD resolution the values are
                  : {12, 14, TRUE, FALSE, {0, 0, 300, 300}}
 *  Parameters    : out : APPMGR_OVERLAY_PROPERTIES : overlay_properties
                  : in  : is_sd_screen : represents whether the resolution is SD/HD
 *  Changes       :
 *  Returns       : STATUS
******************************************************************************/

STATUS CLIENT_GetOverlayApplicationData(_out_ void *overlay_properties, _in_ BOOLEAN is_sd_screen)
{
    STATUS          status              = ERROR;
    if(is_sd_screen)
    {
#ifdef     CLIENT_SD_DEFAULT_OVERLAY_PROPERTIES
        CLIENT_OVERLAY_PROPERTIES  def_overlay_prop = CLIENT_SD_DEFAULT_OVERLAY_PROPERTIES;
        memcpy(overlay_properties, &def_overlay_prop, sizeof(def_overlay_prop));
        status = OK;
#endif
    }
    else
    {
#ifdef     CLIENT_HD_DEFAULT_OVERLAY_PROPERTIES
        CLIENT_OVERLAY_PROPERTIES  def_overlay_prop = CLIENT_HD_DEFAULT_OVERLAY_PROPERTIES;
        memcpy(overlay_properties, &def_overlay_prop, sizeof(def_overlay_prop));
        status = OK;
#endif
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name   : CLIENT_IsOverlayAppUseOffScreenCanvas
 *  Description     : For overlay application in HD need more memory, where few of
 *                    the projects not using offscreen canvas, these function is
 *                    used to remove the memory allocation of offscreen.
 *  Parameters  : none
 *  Changes     :
 *  Returns     : BOOLEAN
 *                  TRUE    -   If offscreen area for overlay application is required.
 *                  FALSE   -   If offscreen area for overlay application is not required.
 ******************************************************************************/
BOOLEAN
    CLIENT_IsOverlayAppUseOffScreenCanvas(void)
{
    BOOLEAN is_off_screen_canvas_required = TRUE;

#ifdef CLIENT_OVERLAY_APP_USE_OFF_SCREEN_CANVAS
    is_off_screen_canvas_required = CLIENT_OVERLAY_APP_USE_OFF_SCREEN_CANVAS;
#endif

    return is_off_screen_canvas_required;
}

/*******************************************************************************
 *  Function Name : CLIENT_GetClassificationKey
 *  Description   : To get the classification Key
 *
 *  Parameters    : _out_ char *classification_key
 *  Changes       :
 *  Returns       :status
 ******************************************************************************/
STATUS CLIENT_GetClassificationKey(_out_ char *classification_key)
{
    STATUS status = ERROR;
    if (classification_key != NULL)
    {
#ifdef CLIENT_CLASSIFICATION_KEY
        strcpy(classification_key, CLIENT_CLASSIFICATION_KEY);
#else
        strcpy(classification_key, "");
#endif
        status = OK;
    }
    return status;
}

/*******************************************************************************
 *  Function Name : CLIENT_GetPosterClassificationKey
 *  Description   : Method to get the poster classification Key
 *
 *  Parameters    : _out_ char* poster_classification_key
 *  Changes       :
 *  Returns       :status
 ******************************************************************************/
STATUS CLIENT_GetPosterClassificationKey(_out_ char *poster_classification_key)
{
    STATUS status = ERROR;

    if (poster_classification_key != NULL)
    {
#ifdef CLIENT_POSTER_CLASSIFICATION_KEY
        strcpy(poster_classification_key, CLIENT_POSTER_CLASSIFICATION_KEY);
#else
        strcpy(poster_classification_key, "");
#endif
        status = OK;
    }
    return status;
}

/*******************************************************************************
 *  Function Name : CLIENT_GetCatalogIDPosition
 *  Description   : To get the start position in the card from where to read
 *                  the catalogue ID
 *
 *  Parameters    : _out_ UBYTE *catalogue_id_position
 *  Changes       :
 *  Returns       :status
 ******************************************************************************/
STATUS CLIENT_GetCatalogIDPosition(_out_ UBYTE *catalogue_id_position)
{
    UBYTE catalogue_id_position_in_card = 0;
    STATUS status = ERROR;

    if (catalogue_id_position != NULL)
    {
#ifdef CLIENT_CATALOGUE_ID_POSITION
        catalogue_id_position_in_card = CLIENT_CATALOGUE_ID_POSITION;
#endif
        *catalogue_id_position = catalogue_id_position_in_card;
        status = OK;
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name   : CLIENT_EnableProximityEnforcement
 *  Description     : This function enable the proximity enforcement feature
 *
 *  Changes     :
 *  Returns     : STATUS - TRUE if proximity enforcement is enable
 *                       - FALSE if proximity enforcement feature is disable
 *
 ******************************************************************************/

BOOLEAN CLIENT_EnableProximityEnforcement(void)
{
    BOOLEAN  enable_proximity_enforcement = FALSE;

#ifdef CLIENT_ENABLE_PROXIMITY_ENFORCEMENT
        enable_proximity_enforcement = CLIENT_ENABLE_PROXIMITY_ENFORCEMENT;
#endif

    return enable_proximity_enforcement;
}

/*********************************************************************
 *  Function Name   :   CLIENT_GetThermalShutdownDelay
 *  Description     :   Returns the delay that need to be introduced before
 *                      resetting the STB during thermal shutdown notification.
 *
 *  Parameters      :   void
 *
 *  Returns         :   USHORT duration(in sec)
 *********************************************************************/
USHORT CLIENT_GetThermalShutdownDelay(void)
{
    USHORT thermal_shutdown_delay = 0;

    #ifdef CLIENT_THERMAL_SHUTDOWN_WAIT_TIME
        thermal_shutdown_delay = (USHORT)CLIENT_THERMAL_SHUTDOWN_WAIT_TIME;
    #endif

    return(thermal_shutdown_delay);
}


/*********************************************************************
 *  Function Name   :   CLIENT_AutoUpdateDefaultEntryPointIndex
 *  Description     :   Returns TRUE - Update the default entry index in NVRAM
                                        on Auto Tune
 *                      FALSE - Do not update the default entry index in NVRAM
                                on Auto Tune
 *
 *  Parameters      :   void
 *
 *  Returns         :   UBYTE Bouquet Offset
 *********************************************************************/
BOOLEAN CLIENT_AutoUpdateDefaultEntryPointIndex(void)
{
    BOOLEAN update_entry_point_index = FALSE;

#ifdef CLIENT_AUTO_UPDATE_DEFAULT_ENTRY_POINT_INDEX
    update_entry_point_index = CLIENT_AUTO_UPDATE_DEFAULT_ENTRY_POINT_INDEX;
#endif

    return update_entry_point_index;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetTimeoutForVolumeLevelPersistence
 *  Description   : Delay in seconds before setting the volume level with Middleware NVRAM
 *              This delay is introduced to avoid the frequent write to NVRAM to persist the
 *              volume level change.
 *  Parameters   : USHORT - time out value
 *  Changes       :
 *  Returns       :STATUS : ERROR -if the timeout value is not defined in client.h and hence the
 *                 volume level will not be persistent
 *                 OK - Otherwise
 ******************************************************************************/
STATUS CLIENT_GetTimeoutForVolumeLevelPersistence(_out_ USHORT *timeout)
{
    STATUS status = ERROR;

#ifdef CLIENT_TIMEOUT_FOR_VOLUME_LEVEL_PERSISTENCE
    *timeout  = CLIENT_TIMEOUT_FOR_VOLUME_LEVEL_PERSISTENCE;
    status = OK;
#endif

    return status;
}

/*********************************************************************
*  Function Name:  CLIENT_IsWhiteListUpdateEnabled
*  Description:    This function says either White List Update for device
*                  validation is required or not.
*
*  Changes:
*  Parameters:     VOID
*
*  Returns         : BOOLEAN
*                      TRUE - If enabled
*                      FALSE -If disabled
*********************************************************************/
BOOLEAN
    CLIENT_IsWhiteListUpdateEnabled (void)
    {
        BOOLEAN ret = FALSE;

#if (defined FEATURE_ALL || defined WIN32)
    /* For MHDK & Cruise control builds */
    #ifdef CLIENT_WHITE_LIST_UPDATE_ENABLED
        ret = CLIENT_WHITE_LIST_UPDATE_ENABLED;
    #endif /* END CLIENT_WHITE_LIST_UPDATE_ENABLED*/
#else
    /* For projects */
#if (defined FEATURE_PLUGGABLE_DEVICE && defined CLIENT_WHITE_LIST_UPDATE_ENABLED)
    ret = CLIENT_WHITE_LIST_UPDATE_ENABLED;
#endif /* FEATURE_PLUGGABLE_DEVICE */
#endif /* End (defined FEATURE_ALL || defined WIN32) */

        return ret;
    }

/*******************************************************************************
*  Function Name : CLIENT_GetSystemStateBasedFrontendTunerInfo
*  Description   : This function is to get the front-end tuner information based
*                  on system state (LIVE/PVR/PDL). LIVE mode tuner info will be set
*                  on boot up with core and PVR tuner info will be set when
*                  system goes into PVR mode and PDL mode tuner info will be set when
*                  system goes to PDL mode(without RB enabled).
*                  Note that this function returns the front end info based on ENGINE_DISK_PVRMODE.
*                  This enum is used distinguish between Full PVR and PDL modes.
*                  Function will first check for macro,
*                  CLIENT_SYSTEMSTATE_BASED_FRONTEND_TUNER_INFO
*                  if not defined then checks for CLIENT_DEGRADEDMODE_FRONTEND_TUNER_INFO.
*
*                  It is preferred to use CLIENT_SYSTEMSTATE_BASED_FRONTEND_TUNER_INFO
*                  macro. CLIENT_DEGRADEDMODE_FRONTEND_TUNER_INFO is supported for
*                  backward compatibility.
*
*                  There will be no default value.
*                  If CLIENT_SYSTEMSTATE_BASED_FRONTEND_TUNER_INFO or
*                  CLIENT_DEGRADEDMODE_FRONTEND_TUNER_INFO is not
*                  defined then Core continues to use EPGE_MAX_NUM_TUNERS defined.
*
*  Parameters    : _out_ USHORT *total_frontend_tuners
*                  _out_ SYSTEMSTATE_FRONTEND_TUNERS_INFO **frontend_tuners_info
*
*  Returns       : STATUS
*                  STATUS OK - Engine sets client defined frontend tuner info with the core.
*                  STATUS ERROR - If CLIENT_SYSTEMSTATE_BASED_FRONTEND_TUNER_INFO
*                  or CLIENT_DEGRADEDMODE_FRONTEND_TUNER_INFO is
*                  not defined.
******************************************************************************/

STATUS
    CLIENT_GetSystemStateBasedFrontendTunerInfo(_out_ USHORT *total_frontend_tuners,
                                        _out_ SYSTEMSTATE_FRONTEND_TUNERS_INFO **frontend_tuners_info)
{
    STATUS status = ERROR;

    if((frontend_tuners_info != NULL) && ( total_frontend_tuners != NULL))
    {
#ifdef CLIENT_SYSTEMSTATE_BASED_FRONTEND_TUNER_INFO
        {
            static SYSTEMSTATE_FRONTEND_TUNERS_INFO client_frontend_tuners_info[] = CLIENT_SYSTEMSTATE_BASED_FRONTEND_TUNER_INFO;
            *frontend_tuners_info = client_frontend_tuners_info;
            *total_frontend_tuners = NELEMENTS(client_frontend_tuners_info);
            status = OK;
        }
#else
#ifdef CLIENT_DEGRADEDMODE_FRONTEND_TUNER_INFO
        {
            USHORT loop_index = 0;
            FRONTEND_TUNERS_INFO temp_frontend_tuners_info[] = CLIENT_DEGRADEDMODE_FRONTEND_TUNER_INFO;
            static SYSTEMSTATE_FRONTEND_TUNERS_INFO client_frontend_tuners_info[MAX_NUM_OF_FRONTEND_TYPES_SUPPORTED] = {0};

            *total_frontend_tuners = NELEMENTS(temp_frontend_tuners_info);
            *total_frontend_tuners = (*total_frontend_tuners > MAX_NUM_OF_FRONTEND_TYPES_SUPPORTED)?
                MAX_NUM_OF_FRONTEND_TYPES_SUPPORTED : *total_frontend_tuners;

            for(loop_index = 0; loop_index < *total_frontend_tuners ; loop_index++)
            {
                client_frontend_tuners_info[loop_index].system_state = ENGINE_SYSTEM_STATE_LIVE;
                client_frontend_tuners_info[loop_index].frontend_tuner_info = temp_frontend_tuners_info[loop_index];
            }

            *frontend_tuners_info = client_frontend_tuners_info;
            status = OK;

        }
#endif
#endif

    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name   : CLIENT_GetSelfDLNAConfiguration
 *  Description     : API to get the DLNA configuration of STB, such as device type.
 *                    Returns DLNA_DEVICE_TYPE_DMP as default value for Device Type.
 *
 *  Note: User Agent is specific to feature and is defined in System
 *     Architecture / NFP. User Agent given in client.h shall be the
 *     consolidated one, prepared based on the feature required for
 *     the specific project.User Agent string will be of the format
 *          <OS-version>, <UPnP-version>,<Product-Id>
 *           Ex: "NDS-Fusion-OS/2.4, UPnP/1.1, Yes MediaShare" for MediaShare
 *               "NDS-Fusion-OS/2.4, UPnP/1.1, Evolution Media Server" for MRDVR
 *  Parameters      : _out_ ENG_DLNA_STB_SELF_CONFIGURATION *config
 *
 *  Returns         : STATUS
 *                      OK - if Project configuration is defined
 *                      ERROR - if undefined
 ******************************************************************************/
STATUS CLIENT_GetSelfDLNAConfiguration(_out_ ENG_DLNA_STB_SELF_CONFIGURATION *config)
{
#ifdef CLIENT_DLNA_STB_SELF_CONFIG
    ENG_DLNA_STB_SELF_CONFIGURATION client_config = CLIENT_DLNA_STB_SELF_CONFIG;

    memcpy(config, &client_config, sizeof(ENG_DLNA_STB_SELF_CONFIGURATION));
#else
    config->device_type = DLNA_DEVICE_TYPE_DMP;
    config->user_agent[0] = '\0';
#endif

    return OK;
}

/*******************************************************************************
 *
 *  Function Name   : CLIENT_GetDLNADevDiscoverySettings
 *  Description     : API to get the DLNA device settings such as description,
 *                    timeout for device discovery etc
 *
 *  Parameters      : _out_ ENG_DLNA_CLIENT_SETTINGS *settings
 *  Note: Please check sizeof NAV_MAX_NUM_OF_DEVICE_FILTERS &
 *        NAV_MAX_DEVICE_FILTER_LEN, to find the max filter string size and
 *        max number of filters supported.
 *        device_discription will be of type
 *                "Yes Media Server","Evolution Media Server STB"
 *
 *  Returns         : STATUS
 *                      OK - if Project configuration is defined
 *                      ERROR - if undefined
 ******************************************************************************/
STATUS CLIENT_GetDLNADevDiscoverySettings(_out_ ENG_DLNA_CLIENT_SETTINGS *settings)
{
    STATUS status = ERROR;

#ifdef CLIENT_DLNA_DEVICE_SETTINGS
    ENG_DLNA_CLIENT_SETTINGS client_settings = CLIENT_DLNA_DEVICE_SETTINGS;

    memcpy(settings, &client_settings, sizeof(ENG_DLNA_CLIENT_SETTINGS));

    status = OK;
#endif
    return status;
}


/*******************************************************************************
* Function Name : CLIENT_GetTableMaskForServiceListUpdation
* Description : Method returns the SI table mask, It's used to send service list update notification.
*                     For ex:-if project depends on BAT and NIT tables to create or to update the
*                                 service list then macro should be defined with value
*                                 SI_EVENT_MASK_BAT | SI_EVENT_MASK_NIT.
*
* Parameters     : none
*
* Returns : ULONG
*******************************************************************************/
ULONG CLIENT_GetTableMaskForServiceListUpdation(void)
{
    ULONG table_mask = SI_EVENT_MASK_BAT | SI_EVENT_MASK_NIT;

#ifdef CLIENT_TABLE_MASK_FOR_SERVICE_LIST_UPDATION
    table_mask = CLIENT_TABLE_MASK_FOR_SERVICE_LIST_UPDATION;
#endif

    return table_mask;
}

void CLIENT_GetNearestDCASearchInfo (_out_ NEAREST_DCA_SEARCH_INFO *nearest_dca_search_info)
{
    #ifdef CLIENT_ENABLE_NEAREST_DCA_SEARCH
        NEAREST_DCA_SEARCH_INFO client_dca_search_info = CLIENT_ENABLE_NEAREST_DCA_SEARCH ;
    #else
        NEAREST_DCA_SEARCH_INFO client_dca_search_info = {FALSE, FALSE} ;
    #endif

    if(nearest_dca_search_info != NULL)
    {
        nearest_dca_search_info->enable_nearest_search = client_dca_search_info.enable_nearest_search;
        nearest_dca_search_info->boundary_check = client_dca_search_info.boundary_check ;
    }
}

/*********************************************************************
*  Function Name:  CLIENT_IsNonCertifiedDeviceAllowedForPVR
*  Description:  This function says whether the validation failed devices can be used for
*                PVR operation or not. If it is not enabled, the device will be removed from XTV
*                and the device cannot be used further for PVR operations.
*
*  Changes:
*  Parameters:     VOID
*
*  Returns         : BOOLEAN
*                      TRUE - If enabled
*                      FALSE -If disabled
*********************************************************************/
BOOLEAN
   CLIENT_IsNonCertifiedDeviceAllowedForPVR (void)
   {
        BOOLEAN ret = FALSE;

#ifdef CLIENT_ALLOW_NON_CERTIFIED_DEVICE_FOR_PVR
    ret = CLIENT_ALLOW_NON_CERTIFIED_DEVICE_FOR_PVR;
#endif /* END CLIENT_ALLOW_NON_CERTIFIED_DEVICE_FOR_PVR */

        return ret;
    }

/*******************************************************************************
 *
 *  Function Name   : CLIENT_GetHttpTsPlaybackBufferRecoveryTime
 *  Description     : API to get the Buffer underflow recovery time (in seconds)
 *                    for HTTP TS playback. Engine would wait for this duration,
 *                    before notifying Application that Buffer underflow is recovered
 *                    after it recieves the same from CORE.
 *                    This mechanism is used to improve the user experience while
 *                    playing high bit rate content through HTTP.
 *
 *  Parameters      : NONE
 *
 *  Returns         : ULONG
 *                    Buffer underflow recovery time.
 ******************************************************************************/
ULONG CLIENT_GetHttpTsPlaybackBufferRecoveryTime(void)
{
    ULONG buffer_recovery_time = 0; /* Seconds */

    #ifdef CLIENT_HTTP_TS_PLAYBACK_BUFFER_RECOVERY_TIME
        buffer_recovery_time = CLIENT_HTTP_TS_PLAYBACK_BUFFER_RECOVERY_TIME;
    #endif

    return buffer_recovery_time;
}

/*******************************************************************************
*  Function Name : CLIENT_GetAdAppInfo
*  Description   : Get Control and resource module information to create MHC OR IP
*                  client for Ads. In Client.h need to specify Application Name,
*                  Application ID, Root PID and Maximum files to open per request
*                  for control & resource module.
*                   for MHC client, eg.,
*                  { "NDSDynamic",      0x1,    0x7A, 3 }
*                  { "NDSDynamicAssets",0x2,    0x7B, 5 }
*                   for IP client, eg.,
*                  { ""http://10.201.210.151:8080/int/epgads/""}
*  Parameters    : _out_ EPGADS_APP_INFO *app_info - To get array of app info.
*  Returns       : OK: Success
*                  ERROR: Failure
********************************************************************************/
STATUS CLIENT_GetAdAppInfo(_out_ EPGE_ADS_APP_INFO *app_info)
{
    STATUS status = ERROR;

#if defined (CLIENT_AD_CONTROL_APP_INFO) && defined (CLIENT_AD_RESOURCE_APP_INFO)
    if (app_info != NULL)
    {
#if (!defined(CLIENT_AD_DATA_SOURCE) || (CLIENT_AD_DATA_SOURCE==AD_DATA_SOURCE_MHC))
        EPGE_ADS_MHC_APP_INFO info[EPGE_ADS_MAX_APP] =
        {CLIENT_AD_CONTROL_APP_INFO, CLIENT_AD_RESOURCE_APP_INFO};
        memcpy(app_info->mhc_info, &info, (sizeof(EPGE_ADS_MHC_APP_INFO) * EPGE_ADS_MAX_APP));

#else
        if (CLIENT_AD_DATA_SOURCE==AD_DATA_SOURCE_IP)
        {
        EPGE_ADS_IP_APP_INFO info[EPGE_ADS_MAX_APP] =
        {CLIENT_AD_CONTROL_APP_INFO, CLIENT_AD_RESOURCE_APP_INFO};
        memcpy(app_info->ip_info, &info, (sizeof(EPGE_ADS_IP_APP_INFO) * EPGE_ADS_MAX_APP));
        }
#endif

        status = OK;
    }
#endif
    return status;
}

/*******************************************************************************
 *  Function Name   : CLIENT_GetAutoGeneratedPinAlgorithmId
 *  Description     : API to get the auto generated pin's algorithm id
 *
 *  Parameters      : None
 *
 *  Returns         : USHORT - Algorithm ID
 ******************************************************************************/
USHORT CLIENT_GetAutoGeneratedPinAlgorithmId(void)
{
    USHORT algo_id = AUTO_GEN_PIN_ALGO_NONE;

#ifdef CLIENT_AUTO_GENERATED_PIN_ALOGORITHM
    algo_id = CLIENT_AUTO_GENERATED_PIN_ALOGORITHM;
#endif

    return algo_id;
}

/*******************************************************************************
 *  Function Name   : CLIENT_GetNITNotificationTimeout
 *  Description     : Get the time delay for enabling PVR mode with XTV
                    : when there is no NIT acquisition
 *  Parameters      : void
 *  Returns         : ULONG delay in secs
 *
 ******************************************************************************/
ULONG CLIENT_GetNITNotificationTimeout(void)
{
    ULONG timeout = 60; /*60secs as default*/
#ifdef CLIENT_NIT_NOTIFICATION_TIME_OUT
    timeout = CLIENT_NIT_NOTIFICATION_TIME_OUT ;
#endif
return timeout;
}

/*******************************************************************************
 *
 *  Function Name   : CLIENT_IsFastChannelZapInInteractiveEnabled
 *  Description     : API to check whether fast channel zap need to be
 *                      disabled for interactive applications. This was added as part of CQULive00881462.
 *  Parameters      : None
 *
 *  Returns         : BOOLEAN
 *                      TRUE - If fast channel zap while Interactive Application is running supported
 *                      False - If fast channel zap while Interactive Application is running not supported
 ******************************************************************************/
BOOLEAN CLIENT_IsFastChannelZapInInteractiveEnabled(void)
{
    BOOLEAN enable_fast_zap_in_interactive = TRUE;

#ifdef CLIENT_ENABLE_FAST_CHANNEL_ZAP_IN_INTERACTIVE
    enable_fast_zap_in_interactive = CLIENT_ENABLE_FAST_CHANNEL_ZAP_IN_INTERACTIVE ;
#endif

    return enable_fast_zap_in_interactive;
}

/*****************************************************************************************************
*  Function Name   : CLIENT_GetStorageDevCapacityForPVR
*  Description     : Get minimum or maximum disk capacity in GB to enable PVR
*                            functionality with review buffer or without review buffer on DVRLite box
*
*  Parameters      : _in_ USHORT bus_type
*                    _in_ STORAGE_DEVICE_CAPACITY device_capacity
*                    _in_ USHORT  functionality
*
*                    _out_ USHORT *capacity
*
*  Returns             : STATUS
*                           - status
*
*****************************************************************************************************/

STATUS CLIENT_GetStorageDevCapacityForPVR(_in_ USHORT bus_type,
    _in_ STORAGE_DEVICE_CAPACITY device_capacity, _in_ PVR_FUNCTIONALITY_TYPE functionality,  _out_ USHORT *capacity)
{
    STATUS status = ERROR;
    *capacity = 0;

    if(functionality == PVR_FUNCTIONALITY_TYPE_WITH_RB)
    {
#ifdef CLIENT_DVRLITE_DISK_CAPACITY_FOR_PVR
        USHORT array_size = 0;

        CLIENT_STORAGE_DEVICE_CAPACITY storage_capacity_pvr[] = CLIENT_DVRLITE_DISK_CAPACITY_FOR_PVR;
        array_size = sizeof(storage_capacity_pvr)/sizeof(CLIENT_STORAGE_DEVICE_CAPACITY);
        status = GetPVRMinMaxStorageCapacity(storage_capacity_pvr, array_size, bus_type, device_capacity, capacity);
#endif
    }
    else
    {
#ifdef CLIENT_DVRLITE_DISK_CAPACITY_FOR_PVR_WITHOUT_RB
        USHORT array_size = 0;

        CLIENT_STORAGE_DEVICE_CAPACITY storage_capacity_pvr[] = CLIENT_DVRLITE_DISK_CAPACITY_FOR_PVR_WITHOUT_RB;
        array_size = sizeof(storage_capacity_pvr)/sizeof(CLIENT_STORAGE_DEVICE_CAPACITY);
        status = GetPVRMinMaxStorageCapacity(storage_capacity_pvr, array_size, bus_type, device_capacity, capacity);
#endif
     }
    return status;
}
#if (defined CLIENT_DVRLITE_DISK_CAPACITY_FOR_PVR || defined CLIENT_DVRLITE_DISK_CAPACITY_FOR_PVR_WITHOUT_RB)
static STATUS GetPVRMinMaxStorageCapacity(CLIENT_STORAGE_DEVICE_CAPACITY *storage_capacity_pvr, USHORT array_size, USHORT bus_type, STORAGE_DEVICE_CAPACITY device_capacity, USHORT *capacity)
{
    STATUS status = ERROR;
    USHORT loop_index = 0;

    for (loop_index = 0; loop_index < array_size; loop_index++)
    {
        if (bus_type == storage_capacity_pvr[loop_index].bus_type)
        {
            *capacity = (device_capacity == STORAGE_DEVICE_CAPACITY_MINIMUN) ? (storage_capacity_pvr[loop_index].min_capacity) : (storage_capacity_pvr[loop_index].max_capacity);
            status = OK;
            break;
        }
    }

    return status;
}
#endif

/*******************************************************************************
*  Function Name   : CLIENT_GetSupportedTrickmodeSpeed
*
*  Description     : This method returns the list of supported trickmode speeds
*                    based on content type.If the macro for CLIENT_SUPPORTED_HD_TRICK_MODE_SPEED
*                    or CLIENT_SUPPORTED_SD_TRICK_MODE_SPEED is not defined .It will return
*                    default trickmode speeds.
*
*
*  Parameters      : _in_ USHORT-content_type
*                    _out_ UBYTE *num_supported_speed
*                    _out_ LONG **supported_speed_list
*
*  Returns         : STATUS
*                      -OK if success, Otherwise ERROR
*
******************************************************************************/
STATUS CLIENT_GetSupportedTrickmodeSpeed(_in_ USHORT content_type, _out_ UBYTE *num_supported_speed, _out_ LONG **supported_speed_list)
{
    STATUS status = ERROR;

/* list of Trickmodes supported for High definition content(HD)*/
#ifdef CLIENT_SUPPORTED_HD_TRICK_MODE_SPEED
   static LONG supported_hd_speed[] = CLIENT_SUPPORTED_HD_TRICK_MODE_SPEED;
#else
   static LONG supported_hd_speed[] = {-30000, -16000, -8000, -4000, 0, 1000, 4000, 8000, 16000, 30000};
#endif

/* List of Trickmodes supported for Standard definition content(SD)*/
#ifdef CLIENT_SUPPORTED_SD_TRICK_MODE_SPEED
   static LONG supported_sd_speed[] = CLIENT_SUPPORTED_SD_TRICK_MODE_SPEED;
#else
   static LONG supported_sd_speed[] = {-30000, -16000, -8000, -4000, 0, 1000, 2000, 4000, 8000, 16000, 30000};
#endif

    if ((num_supported_speed != NULL) && (supported_speed_list != NULL))
    {
        if (content_type == XSTREAM_DEFINITION_TYPE_VIDEO_HD)
        {
            *num_supported_speed = NELEMENTS(supported_hd_speed);
            *supported_speed_list = supported_hd_speed;
        }
        else
        {
            *num_supported_speed = NELEMENTS(supported_sd_speed);
            *supported_speed_list = supported_sd_speed;
        }
        status = OK;
    }
    return status;
}

/*******************************************************************************
 *  Function Name : CLIENT_OverrideCAClearModeOnTrailerPlayback
 *  Description   : If FTA content is blocked and customer wants to allow only
 *                  trailer to be played then this client macro should be set.
 *                  If this macro is defined to TURE then engine sets CA wavier
 *                  for trailer content before start of playback and reset after
 *                  playback.
 *  Parameters    : void
 *  Returns       : BOOLEAN Value.
 ******************************************************************************/
BOOLEAN CLIENT_OverrideCAClearModeOnTrailerPlayback(void)
{
    BOOLEAN waive = FALSE;

#ifdef  CLIENT_OVERRIDE_CA_CLEARMODE_ON_TRAILER_PLAYBACK
    waive = CLIENT_OVERRIDE_CA_CLEARMODE_ON_TRAILER_PLAYBACK;
#endif
    return waive;
}

/**********************************************************************
 *  Function Name  : CLIENT_GetDefaultSearchSourceOrdering
 *
 *  Description    : If CLIENT_DEFAULT_SOURCE_ORDERING is enabled, based on client
 *                        specification,set the default source ordering with GSA, for
 *                        the result to be ordered in that order of preferences.
 *
 *  Parameters     : source_array: Source array in which the results should be ordered.
 *                 : no_of_sources: Number of Sources in the array.
 *
 *  Returns        : void
 *********************************************************************/
void CLIENT_GetDefaultSearchSourceOrdering(_out_ ULONG **source_array, _out_ UBYTE *no_of_sources)
{
   /* For projects */
   /* NOTE: This feature diversity is introduced because of compilation errors
      in HDI platforms. Once fix is completely available from CORE/GSA this
      feature diversity will be removed. */
#if ((defined FEATURE_GLOBAL_SEARCH) && (defined CLIENT_DEFAULT_SEARCH_SOURCE_ORDERING))
    static ULONG f_source_arr[] = CLIENT_DEFAULT_SEARCH_SOURCE_ORDERING;
    *source_array = f_source_arr;
    *no_of_sources = sizeof(f_source_arr)/sizeof(ULONG);
#else
    *source_array = NULL;
    *no_of_sources = 0;
#endif
}

/*******************************************************************************
 *  Function Name : CLIENT_GetFrontPanelDisplayType
 *
 *  Description      : API to get FrontPanelDisplayType.
 *
 *  Parameters      : void
 *
 *  Returns           : display type.
 *                          Possible values:
                 0 is for LED_FRONT_PANEL.
                 1 is for VFD_FRONT_PANEL.
                 0xFF is for FP_TYPE_INVALID.
 ******************************************************************************/
USHORT CLIENT_GetFrontPanelDisplayType(void)
{
    USHORT display_type = FP_TYPE_INVALID;

#if (defined FEATURE_ALL || defined WIN32)
        #ifdef CLIENT_FRONT_PANEL_DISPLAY_TYPE
               display_type = CLIENT_FRONT_PANEL_DISPLAY_TYPE;
        #endif
#else
        display_type = CLIENT_FRONT_PANEL_DISPLAY_TYPE;
#endif

    return display_type;
}

/**********************************************************************
 *  Function Name  : CLIENT_GetSSDFrontPanelDisplayAlignment
 *
 *  Description       : API to get FrontPanelDisplayAlignment.
 *
 *  Parameters       : void
 *
 *  Returns            : TRUE / FALSE.
 *                  TRUE is for reversing the string before sending to Driver.
 *                  FALSE is for sending the string as it is to Driver.
 *********************************************************************/
BOOLEAN CLIENT_GetSSDFrontPanelDisplayAlignment(void)
{
    BOOLEAN led_alignment = FALSE;

#if (defined FEATURE_ALL || defined WIN32)
        #ifdef CLIENT_SSD_FRONT_PANEL_DISPLAY_ALIGNMENT
                led_alignment = CLIENT_SSD_FRONT_PANEL_DISPLAY_ALIGNMENT;
        #endif
#else
        #if (CLIENT_FRONT_PANEL_DISPLAY_TYPE == LED_FRONT_PANEL)
        led_alignment = CLIENT_SSD_FRONT_PANEL_DISPLAY_ALIGNMENT;
        #elif defined CLIENT_SSD_FRONT_PANEL_DISPLAY_ALIGNMENT
     #error "CLIENT_SSD_FRONT_PANEL_DISPLAY_ALIGNMENT should not be defined for display type other than LED_FRONT_PANEL"
        #endif
#endif

    return led_alignment;
}

/*******************************************************************************
*  Function Name        : CLIENT_GetITVExitResetSettings
*  Description          : An interactive application can change any of the system settings without user intervention.
*                         These settings need to be reset on exiting of the interactive application. This macro
*                         contains mask to decide the list of settings to be reset once the ITV application exits.
*  Parameters           : ULONG *
*  Changes              :
*  Returns              : STATUS
******************************************************************************/
STATUS CLIENT_GetITVExitResetSettings(ULONG *settings)
{
    STATUS status = ERROR;
#ifdef CLIENT_RESET_SETTINGS_ON_ITV_EXIT
    *settings = (ULONG)CLIENT_RESET_SETTINGS_ON_ITV_EXIT;
    status    = OK;
#endif
    return status;
}

/***************************************************************************************************************
 *
 *  Function Name : CLIENT_GetServiceListSortingData
 *  Description   : Get the details of service list data that is used for sorting.
 *
 *  Parameters    : _out_ LIST_SORTING_DATA
 *
 * _out_ list_group_mask :- Indicate which all lists are together in sorted data base.
 *  Value LIST_TYPE_MASK_ALL for this mask indicated all BAT +ONS+FAV are together in sorted data base.
 *  Value LIST_TYPE_MASK_NONE for this mask indicated all BAT , ONS and FAV are 3 different sorted data base.
 *  Value (LIST_TYPE_MASK_BROADCASTER_SERVICES | LIST_TYPE_MASK_ONS) or (LIST_TYPE_MASK_FAV) for this mask indicated
 *  that fav is one soretd data base and BAT + ONS is second sorted data base.
 *
 *  _out_ sorting_enable_mask :- Mask which indicate the lists for them sorting is enable.
 *
 *   NOTE: As of engine engine supports ONS+BAT+FAV data base together and FAV separate and ONS_BAT separate database.
 *   Any other mask will lead to status error.
 *
 *  Changes       :
 *  Returns       :STATUS OK, if EPGENGINE_SORTING_SUPPORTED ,otherwise ERROR
 *********************************************************************************************************************/
STATUS CLIENT_GetServiceListSortingData(_out_ LIST_SORTING_DATA *data)
{
    STATUS status = ERROR;

#ifdef EPGENGINE_SORTING_SUPPORTED

#ifdef CLIENT_SERVICE_LIST_DATABASE_SORTING_DETAILS
        LIST_SORTING_DATA client_data  = CLIENT_SERVICE_LIST_DATABASE_SORTING_DETAILS;
#else
        LIST_SORTING_DATA client_data = {LIST_TYPE_MASK_ALL,LIST_TYPE_MASK_ALL};
#endif
    *data = client_data;
    status = OK;
    if ((client_data.list_group_mask != LIST_TYPE_MASK_ALL) &&
        (client_data.list_group_mask != (LIST_TYPE_MASK_BROADCASTER_SERVICES | LIST_TYPE_MASK_ONS))
            && (client_data.list_group_mask != LIST_TYPE_MASK_FAV))
    {
        /* As of now engine implementation is supported only BAT+ONS together and
        FAV as a separate  data base or all BAT+ONS+FAV are together.
        If any project defines any other combinations  apart
        from this then return the status ERROR*/
        status = ERROR;
    }
#endif /*EPGENGINE_SORTING_SUPPORTED*/

    return status;
}

/***************************************************************************************************************
 *
 *  Function Name : CLIENT_IsONSAppendedToBATInNonSingleSortedDataBase
 *  Description   : In case of Non Single Sorted Database and if the sorting is channel number based sorting
 *               then this functions returns whether ONS has to be appended to BAT instead of sorting the ONS along with BAT.
 *               Please  note that this functionality will only work only when  ONS LCN's come after BAT.
 *               If ONS LCN's come before BAT services, then please do not use this Client Macro at all.
 *              The reason this function has come is: In Viasat project, we want the serviceList which has BAT+ONS in sorted by
 *              channel number. When around 2000 ONS were present sorting of 2000ONS + OTT BAT + SAT BAT was taing around 15 seconds.
 *              In viasat case ONS LCN's are PseudoChannelNumber and start from a range above SAT BAT+OTT BAT. So we do not need sorting for
 *              ONS as such. Hence we deciced that we will sort the SAT BAT+OTT BAT and append the ONS to the sorted BAT.
 *  Parameters    : None
 *  Changes       :
 *  Returns       :TRUE if the ONS has to be appended to BAT.  Returns FALSE, if ONS should be appended to BAT.
 *             If ONS is not to be appened to BAT, means then ONS will also be sorted along with BAT.
 *********************************************************************************************************************/
BOOLEAN CLIENT_IsONSAppendedToBATInNonSingleSortedDataBase(void)
{
    BOOLEAN ret_value = FALSE;

#ifdef EPGENGINE_SORTING_SUPPORTED
#ifdef EPGENGINE_CHANNEL_NO_BASED_SORTING_SUPPORTED

#ifdef CLIENT_IS_ONS_APPENDED_TO_BAT_IN_NONSINGLE_SORTED_DATABASE
    ret_value = CLIENT_IS_ONS_APPENDED_TO_BAT_IN_NONSINGLE_SORTED_DATABASE;
#endif

#endif
#endif

    return ret_value;
}

/***************************************************************************************************************
 *
 *  Function Name : CLIENT_IsFavPseudoNumberRangeDifferent
 *  Description   : Assign Pseudo channels for multiple users in different ranges and not reuse the same range again
 *  For Eg. : If there are 4 users and a total of 5 favourites per user are there and if you need the range for all
 *  users to be seperate i.e. 900-904 , 905-909 etc. and not overlap the range 900-904 for all users.
 *  Parameters    : none
 *  Changes       :
 *  Returns       : TRUE - If different ranges are required
 *                  FALSE - If same Pseudo channel range is to be used.
 *********************************************************************************************************************/
BOOLEAN   CLIENT_IsFavPseudoNumberRangeDifferent(void)
    {

        BOOLEAN ret = FALSE;

        #ifdef CLIENT_FAV_PSEUDO_NUM_RANGE_CHANGE
            ret = CLIENT_FAV_PSEUDO_NUM_RANGE_CHANGE;
        #endif

        return ret;
    }


/*******************************************************************************
 *
 *  Function Name   : CLIENT_IsBlackScreenOnFastZapSupported
 *  Description     : This function will say whether black screen on fast zap
 *                    is supported
 *
 *  Parameters      : None
 *
 *  Returns         : TRUE - If black screen on fast zap required
 *                    FALSE - If black screen on fast zap is not required
 ******************************************************************************/

BOOLEAN CLIENT_IsBlackScreenOnFastZapSupported(void)
{
    BOOLEAN black_screen_on_fast_zap = FALSE;

#ifdef CLIENT_ENABLE_BLACK_SCREEN_ON_FAST_ZAP
    black_screen_on_fast_zap = CLIENT_ENABLE_BLACK_SCREEN_ON_FAST_ZAP;
#endif

    return black_screen_on_fast_zap;
}

/*******************************************************************************
 *
 *  Function Name   : CLIENT_IsOTAOSDOnCardRemovalRetained
 *  Description     : This function will say whether OTA OSD should be retained
 *                    when smart card is removed
 *
 *  Parameters      : None
 *
 *  Returns         : TRUE - If OTA OSD should be retained on removal of card
 *                    FALSE - If OTA OSD should not be retained on removal of card
 ******************************************************************************/
BOOLEAN CLIENT_IsOTAOSDOnCardRemovalRetained(void)
{
    BOOLEAN retain_ota_osd = FALSE;

#ifdef CLIENT_RETAIN_OTA_OSD_ON_CARD_REMOVAL
    retain_ota_osd = CLIENT_RETAIN_OTA_OSD_ON_CARD_REMOVAL;
#endif

    return retain_ota_osd;
}


/*******************************************************************************
 *  Function Name : CLIENT_GetMRDVRDeviceDescDoc
 *  Description   : Get MR DVR Device Desc Doc
 *  Parameters    :None
 *  Returns       : UBYTE* string representing Device description document name defined in client.h
 *                  NULL - if the value is not defined
 ******************************************************************************/
UBYTE* CLIENT_GetMRDVRDeviceDescDoc(void)
{
    UBYTE *desc_doc = NULL;

#ifdef CLIENT_MRDVR_DEVICE_DESC_DOC
    desc_doc = f_device_desc_doc;
#endif

    return desc_doc;
}

/*******************************************************************************
 *  Function Name : CLIENT_GetDefaultWebDir
 *  Description   : Get Default Web Directory path
 *  Parameters    :None
 *  Returns       : UBYTE* string representing default web directory path defined in client.h
 *                  NULL - if the value is not defined
 ******************************************************************************/

UBYTE* CLIENT_GetDefaultWebDir(void)
{
    UBYTE *web_dir = NULL;

#ifdef CLIENT_DEFAULT_WEB_DIR
    web_dir = f_default_web_dir;
#endif

    return web_dir;
}

/*******************************************************************************
 *  Function Name   : CLIENT_GetAppStoreActivityTimeOut
 *
 *  Description     : API to get time out value for AppStore activity to complete.
 *
 *  Parameters      : void
 *
 *  Returns         : time out value in seconds.
 *
******************************************************************************/
USHORT CLIENT_GetAppStoreActivityTimeOut(void)
{
    USHORT  time_out_value = 65;
#ifdef CLIENT_APPSTORE_ACTIVITY_TIME_OUT
    time_out_value = CLIENT_APPSTORE_ACTIVITY_TIME_OUT;
#endif
    return time_out_value;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_IsDUSavable
 *  Description   : Function to specify whether DU is persistent or Transient.
 *  Parameters    :None
 *  Returns       : TRUE --> Incase of PersistentDU
*                       FALSE --> Incase of Transient DU
 ******************************************************************************/
BOOLEAN  CLIENT_IsDUSavable(void)
{
    BOOLEAN is_DU_savable = FALSE;

#ifdef CLIENT_DU_SAVABLE
        is_DU_savable = CLIENT_DU_SAVABLE;
#endif

    return is_DU_savable;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetDUIPDownloadDelayRandamisationWindow
 *  Description   : Function to specify delay randamisation window in seconds for DU download through IP.
 *                  Default value is 60 seconds
 *  Parameters    : None
 *  Returns       : randamisation window in seconds for DU download through IP
 ******************************************************************************/

USHORT CLIENT_GetDUIPDownloadDelayRandamisationWindow(void)
{
    USHORT delay_randamisation_window = 60;

#ifdef CLIENT_DU_IP_DOWNLOAD_RANDOMISATION_WINDOW_SEC
        delay_randamisation_window = CLIENT_DU_IP_DOWNLOAD_RANDOMISATION_WINDOW_SEC;
#endif

    return delay_randamisation_window;
}


/*******************************************************************************
 *
 *  Function Name : CLIENT_GetSkinSequence
 *  Description   : Describes the order in which skins(Refer "E_GiM_SKIN_CATEGORY") to be applied in the STB
 *
 *  Parameters    : skin_sequence --> skin order
 *                       number_of_skins --> number of skins supported
 *  Returns       : STATUS
 ******************************************************************************/
STATUS CLIENT_GetSkinSequence(_out_ UBYTE* skin_sequence, _out_ UBYTE* number_of_skins)
{
    STATUS status = ERROR;

#ifdef CLIENT_SKIN_SEQUENCE
    UBYTE sequence[] = CLIENT_SKIN_SEQUENCE;
#else
    UBYTE sequence[] = {SKIN_BASE_THEME};
#endif

    if((skin_sequence != NULL)
        &&(number_of_skins != NULL))
    {
        *number_of_skins = sizeof(sequence)/sizeof(UBYTE);
        memcpy(skin_sequence, sequence, sizeof(sequence));
        status = OK;
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetThemeCatalogGirgitLocators
 *  Description   :  Returns the list of theme catalog locators.
 *
 *  Parameters    : girgit_locator --> list of theme catalog locators
 *                       num_locators --> number of theme catalog locators
 *  Returns       : STATUS
 ******************************************************************************/
STATUS CLIENT_GetThemeCatalogGirgitLocators(GIRGIT_LOCATOR *girgit_locator, UBYTE *num_locators)
{
    STATUS status = ERROR;
    UBYTE iterator = 0;
    UBYTE *girgit_resident_catalog_uri = CLIENT_GetResidentThemeCatalogURL();

#ifdef CLIENT_GIRGIT_THEME_CATALOG_LOCATOR_DSMCC_SERVICE_REF
    GIRGIT_SERVICE_REF serv_ref = CLIENT_GIRGIT_THEME_CATALOG_LOCATOR_DSMCC_SERVICE_REF;
#endif

#ifdef CLIENT_GIRGIT_THEME_CATALOG_LOCATOR_URI_REF
    UBYTE girgit_uri[] = CLIENT_GIRGIT_THEME_CATALOG_LOCATOR_URI_REF;
#endif

    if((girgit_locator != NULL) && (num_locators != NULL))
    {
        girgit_locator[iterator].mode = GIRGIT_LOCATE_MODE_URI_REF;
        girgit_locator[iterator].loc.uri.uriLen = strlen((const char *)girgit_resident_catalog_uri);
        strncpy((char *)girgit_locator[iterator].loc.uri.URI,(const char *)girgit_resident_catalog_uri,girgit_locator[iterator].loc.uri.uriLen);
        iterator++;

#ifdef CLIENT_GIRGIT_THEME_CATALOG_LOCATOR_DSMCC_SERVICE_REF
        girgit_locator[iterator].mode               = GIRGIT_LOCATE_MODE_SERVICE_REF;
        girgit_locator[iterator++].loc.serv_ref     = serv_ref;
#endif

#ifdef CLIENT_GIRGIT_THEME_CATALOG_LOCATOR_URI_REF
        girgit_locator[iterator].mode               = GIRGIT_LOCATE_MODE_URI_REF;
        girgit_locator[iterator].loc.uri.uriLen = strlen(girgit_uri);
        strncpy(girgit_locator[iterator].loc.uri.URI,girgit_uri,girgit_locator[iterator].loc.uri.uriLen);
        iterator++;
#endif

        *num_locators = iterator;
        status = OK;
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetLanguagePackCatalogGirgitLocators
 *  Description   :  Returns the list of LP catalog locators.
 *  ex:mhc://appName/startFileName/dvb://NWID.TSID.SID
 *
 *  Parameters    : girgit_locator --> list of LP catalog locators
 *                       num_locators --> number of LP catalog locators
 *  Returns       : STATUS
 ******************************************************************************/
STATUS CLIENT_GetLanguagePackCatalogGirgitLocators(GIRGIT_LOCATOR *girgit_locator, UBYTE *num_locators)
{
    STATUS status = ERROR;
    UBYTE iterator = 0;

#ifdef CLIENT_GIRGIT_LP_CATALOG_LOCATOR_URI_REF
    UBYTE girgit_uri[] = CLIENT_GIRGIT_LP_CATALOG_LOCATOR_URI_REF;
#endif

    if((girgit_locator != NULL) && (num_locators != NULL))
    {
#ifdef CLIENT_GIRGIT_LP_CATALOG_LOCATOR_URI_REF
        girgit_locator[iterator].mode               = GIRGIT_LOCATE_MODE_URI_REF;
        girgit_locator[iterator].loc.uri.uriLen = strlen(girgit_uri);
        strncpy(girgit_locator[iterator].loc.uri.URI,girgit_uri,girgit_locator[iterator].loc.uri.uriLen);
        iterator++;
#endif

        *num_locators = iterator;
        status = OK;
    }
    return status;
}

/*******************************************************************************
 *  Function Name: CLIENT_GetFixedRBDeviceList
 *  Description     : This function gives list of devices for which RB is restricted. For these devices RB
                           wont be explicitly started. RB will be started only when user initiates RB. The RB
 *                        depth used will be that defined in CLIENT_FIXED_RB_DEPTH else whatever set in NVRAM
 *                        will be used.
 *  Parameters    : _out_ list of devices, _out_ list size
 *  Returns         : Return the Status
 *
 ******************************************************************************/
STATUS CLIENT_GetFixedRBDeviceList (_out_ void** p_devices, _out_ USHORT* list_size)
{
    STATUS status = ERROR;
#if defined (FEATURE_USB_XTVLITE) && defined (CLIENT_FIXED_RB_BUS_TYPES)
    if((NULL != p_devices) && (NULL != list_size))
    {
        *list_size = sizeof(f_fixed_rb_plugin_device)/sizeof(USHORT);
        *p_devices = (USHORT*) f_fixed_rb_plugin_device;
        status = OK;
    }
#endif
    return status;
}

/*******************************************************************************
*  Function Name : CLIENT_GetFixedRBDepth
*  Description      :This function gives the RB depth which can be used to configure the fixed RB depth.
*                     When this macro is enabled the RB is started only if user has initiated RB. Rb is not
*                     explicity started by Engine if the client Macro is defined.Also change of RB depth by user will not be supported.
*
*                        In case of dvrlite the fixed RB depth will be enabled only for the device mentioned in
*                        the CLIENT_FIXED_RB_BUS_TYPES. For other devices the RB depth will be controlled by user
*                        and last stored NVRAM RB depth will be used.
*
*                        In case of PVR the RB depth will be set to CLIENT_FIXED_RB_DEPTH defined value and the value stored in
*                        NVRAM or CLIENT_DEFAULT_RB_DURATION value will be ignored.
*
* Parameters      : _out_ fixed_rb_depth
* Returns           : Return the Status
*
******************************************************************************/
STATUS CLIENT_GetFixedRBDepth (_out_ LONG* fixed_rb_depth)
{
    STATUS status = ERROR;
#ifdef CLIENT_FIXED_RB_DEPTH
    if( NULL != fixed_rb_depth)
    {
        *fixed_rb_depth = CLIENT_FIXED_RB_DEPTH;
        status = OK;
    }
#endif
    return status;
}

/*******************************************************************************
*  Function Name : CLIENT_GetAMSForAppSupportedDataTypes
*  Description      :Customer requested set of use cases needs to be logged
*                    with the backend. This Client macro gives the information
*                    about, on what are all cases the application data need to be
*                    logged with the AMS Engine. For the defined use cases in
*                    this client macro, whenever a change is done by user, the
*                    new and the old data will be logged with AMS Engine.
*
*                   This macro will be defined with the list of masks
*                   corresponding to the required use cases.
*
*                   CLIENT_AMS_FOR_APP_SUPPORTED_EXT1_DATA_TYPES is extended to
*                   support more than 32 bit mask, which should have only with
*                   name EXT1 i.e., AMS_APP_DATA_EXT1_XYZ
*
*  Parameters    : _out_ list of ams_supported_mask, _in_ list size
*  Returns       : Return the Status
*
******************************************************************************/
STATUS CLIENT_GetAMSForAppSupportedDataTypes(_out_ ULONG *ams_supported_mask, _in_ UBYTE size)
{
    STATUS status = ERROR;

#ifdef CLIENT_AMS_FOR_APP_SUPPORTED_DATA_TYPES
    if ((NULL != ams_supported_mask) && (0 < size))
    {
        ams_supported_mask[0] = CLIENT_AMS_FOR_APP_SUPPORTED_DATA_TYPES;
        status = OK;
    }
#endif

#ifdef CLIENT_AMS_FOR_APP_SUPPORTED_EXT1_DATA_TYPES
    if ((NULL != ams_supported_mask) && (1 < size))
    {
        ams_supported_mask[1] = CLIENT_AMS_FOR_APP_SUPPORTED_EXT1_DATA_TYPES;
        status = OK;
    }
#endif

    return status;
}

/*******************************************************************************
 *  Function Name       : CLIENT_EnableAMSForPref2Languages
 *  Description            : To get if AMS logging for Preference 2 languages are enabled or not.
 *  Parameters             : None.
 *  Returns                 :  TRUE if AMS logging for preference 2 languages are enabled, else returns FALSE
 *
 ******************************************************************************/
BOOLEAN CLIENT_EnableAMSForPref2Languages( void )
{
    BOOLEAN ret = FALSE;
#ifdef CLIENT_ENABLE_AMS_FOR_PREF2_LANGUAGES
    ret = CLIENT_ENABLE_AMS_FOR_PREF2_LANGUAGES;
#endif
    return ret;
}

/*******************************************************************************
 *  Function Name: CLIENT_GetRestrictedPVRFeatureDeviceList
 *  Description     : This function gives list of pluggable device bus types and corresponding implicit PVR features
 *                        which are restricted.
 *                         For each device the restricted features can be OR ed to get a unified feature list.
 *  Parameters    : _out_ list of devices, _out_ list size
 *  Returns         : Return the Status
 *
 ******************************************************************************/
STATUS CLIENT_GetRestrictedPVRFeatureDeviceList (_out_ void** p_devices, _out_ USHORT* list_size)
{
    STATUS status = ERROR;
#if defined (FEATURE_USB_XTVLITE) && defined (CLIENT_RESTRICTED_PVR_PLUGGABLE_DEVICE_INFO)
    if ((NULL != p_devices) && (NULL != list_size))
    {
        *list_size = sizeof(f_restricted_pvr_device_info)/sizeof(ENG_RESTRICTED_PVR_DEVICE_INFO);
        *p_devices = (ENG_RESTRICTED_PVR_DEVICE_INFO*) f_restricted_pvr_device_info;
        status = OK;
    }
#endif
    return status;
}

/*******************************************************************************
 *  Function Name : CLIENT_GetLedPreferrenceBasedonServiceType
 *  Description   : Get indicator type based on service type
 *  Parameters    :SVC_INDICATOR_TYPE *svc_indicator
 *  Returns       :STATUS status
 *                 OK - Service type available
 *                 ERROR - Not available
 ******************************************************************************/

STATUS CLIENT_GetLedPreferrenceBasedonServiceType(_out_ ENG_SVC_INDICATOR_TYPE **source_array, _out_ UBYTE *no_of_sources)
{
    STATUS status = ERROR;

#ifdef CLIENT_GLOW_LED_BASED_ON_SERVICE_TYPE

    {
       if((source_array != NULL) && (no_of_sources != NULL))
       {
        *source_array = f_led_indicatory_type;
        *no_of_sources = sizeof(f_led_indicatory_type)/sizeof(ENG_SVC_INDICATOR_TYPE);
         status = OK;
       }
    }
#else
        *source_array = NULL;
        *no_of_sources = 0;
#endif

         return status;
}



/*******************************************************************************
 *  Function Name: CLIENT_GetPDLRemoteBookingInfo
 *  Description     : This function will give the information about the support of PDL remote
 *                    booking and retry. When the EMM is triggered for PDL booking, Engine will
 *                    notify EPG for the PDL booking. EPG will do the booking as usual flow
 *                    of PDL booking and call the engine function with the success or failure
 *                    status. Based on the status, Engine will do the retry.
 *
 *  Parameters    : _out_ pdl_remote_booking_info
 *
 *  Returns       : OK - if this macro is defined and the given pointer is not null.
 *                  ERROR - if this is not.
 *
 * Example        : {1(callback required or not), 10(no. of retry), 300(Delay for each retry in sec)}
 ******************************************************************************/
STATUS CLIENT_GetPDLRemoteBookingInfo(_out_ PDL_REMOTE_BOOKING_INFO *pdl_remote_booking_info)
{
    STATUS status = ERROR;

#ifdef CLIENT_PDL_REMOTE_BOOKING
    PDL_REMOTE_BOOKING_INFO temp_var = CLIENT_PDL_REMOTE_BOOKING;

    if (pdl_remote_booking_info != NULL)
    {
        memcpy(pdl_remote_booking_info, &temp_var, sizeof(PDL_REMOTE_BOOKING_INFO));
        status = OK;
    }
#endif
    return status;
}


/*******************************************************************************
 *  Function Name : CLIENT_GetSatelliteIDsByCountry
 *
 *  Description : Returns the set of satellite ids belogs to perticular country(input param).
 *
 *  Parameters : _in_out_ CLIENT_SATELLITE_IDS *sat_ids
 *
 *  Returns : STATUS
 ******************************************************************************/
STATUS CLIENT_GetSatelliteIDsByCountry(_in_out_ CLIENT_SATELLITE_IDS *sat_ids)
{
    STATUS status = ERROR;

#ifdef CLIENT_SATELLITE_IDS_BY_COUNTRY
    USHORT client_index = 0;
    USHORT country_count = 0;
    CLIENT_SATELLITE_IDS client_sat_ids[] = {CLIENT_SATELLITE_IDS_BY_COUNTRY};

    country_count = sizeof(client_sat_ids)/sizeof(CLIENT_SATELLITE_IDS);

    for(client_index =0; client_index < country_count; client_index++)
    {
        if (memcmp((UBYTE*)&sat_ids->country.country,
                   (UBYTE*)&client_sat_ids[client_index].country, COUNTRY_CODE_MAX_LENGTH) == 0)
        {
            memcpy(sat_ids->satellite_ids, &(client_sat_ids[client_index].satellite_ids),
                (sizeof(USHORT) * EPGE_NV_MAX_LNB_CONFIG));
            status = OK;
            break;
        }
    }
#endif

    return status;
}

/*******************************************************************************
 *  Function Name : CLIENT_GetCARegionBasedPropertyInputData
 *
 *  Description : Function to get region based property input from client data.
 *
 *  Parameters : _in_out_ CA_REGION_BASED_PROPERTY_INPUT_DATA  *data
 *
 *  Returns : STATUS : OK - Client default values available, ERROR - Not defined
 ******************************************************************************/
STATUS CLIENT_GetCARegionBasedPropertyInputData(
    _in_out_ CA_REGION_BASED_PROPERTY_INPUT_DATA *data)
{
    STATUS status = ERROR;

#ifdef CLIENT_CA_REGION_BASED_PROPERTY_INPUT_DATA
    UBYTE num_element= 0;
    UBYTE count = 0;

    static CA_REGION_BASED_PROPERTY_INPUT_DATA client_data[] =
        {CLIENT_CA_REGION_BASED_PROPERTY_INPUT_DATA};

    if (data != NULL)
    {
        num_element = NELEMENTS(client_data);
        for (count = 0; count < num_element; count++)
        {
            if (client_data[count].property_type == data->property_type)
            {
                *data = client_data[count];
                status = OK;
                break;
            }
        }
    }
#endif

    return status;
}

/*******************************************************************************
 *  Function Name : CLIENT_GetImageContentConfiguraion
 *
 *  Description : Function to get image content configuration params.
 *                     config_data - image_prop_type ,retrieval_src_type and image_mask.
 *
 *  Parameters : _in_out_ void* config_data
 *                      _out_ USHORT* no_of_element
 *
 *  Returns : STATUS : OK - Client default values available, ERROR - Not defined
 ******************************************************************************/
STATUS CLIENT_GetImageContentConfiguraion(_in_out_ void** config_data,
_out_ USHORT* no_of_elements)
{
    STATUS status = ERROR;
    if ((config_data != NULL) && (no_of_elements != NULL))
    {
#if (defined FEATURE_ALL || defined WIN32)
        /* For MHDK & Cruise control builds */
    #ifdef CLIENT_IMAGE_CONTENT_CONFIGURATION
        static IMAGE_CONTENT_CONFIGURATION data_config[] = {CLIENT_IMAGE_CONTENT_CONFIGURATION};
        *config_data = (IMAGE_CONTENT_CONFIGURATION*)data_config;
        *no_of_elements = NELEMENTS(data_config);
        status = OK;
    #endif /* END CLIENT_IMAGE_CONTENT_CONFIGURATION*/
#else
    /* For projects */
#if (defined FEATURE_METADATA_IMAGE_CACHING || defined FEATURE_CHANNEL_LOGO)
    static IMAGE_CONTENT_CONFIGURATION config[] = {CLIENT_IMAGE_CONTENT_CONFIGURATION};
    *config_data =(IMAGE_CONTENT_CONFIGURATION *)config;
    *no_of_elements = NELEMENTS(config);

    status = OK;
#endif /* FEATURE_METADATA_IMAGE_CACHING || FEATURE_CHANNEL_LOGO */

#endif /* End (defined FEATURE_ALL || defined WIN32) */
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_NumDLNADeviceDiscoveryConfiguration
 *  Description   : Returns the number of device discovery configurations used
 *
 *  Parameters    :
 *  Returns       : USHORT num_device_configs - Number of device configurations defined in
 *                          CLIENT_DLNA_DEVICE_DISCOVERY_CONFIGURATION
 *
 ******************************************************************************/
USHORT CLIENT_NumDLNADeviceDiscoveryConfiguration(void)
{
    USHORT num_device_configs = 0;

#ifdef CLIENT_DLNA_DEVICE_DISCOVERY_CONFIGURATION
    num_device_configs = sizeof (f_dev_discovery_config)/sizeof(ENG_DLNA_DEVICE_DISCOVERY_CONFIG);
#endif

    return num_device_configs;
}

/*******************************************************************************
 *
 *  Function Name   : CLIENT_GetDLNADeviceDiscoveryConfiguration
 *  Description        : API to get the device discovery configuration.
 *
 *  Parameters        :  UBYTE idx  - Index to the device filter settings array.
 *                       ENG_DLNA_DEVICE_DISCOVERY_CONFIG dev_disc_config - Output param
 *                       to hold the device configuration index, manufacturer name &
 *                       background discovery flag.
 *
 *  Returns             : STATUS
 *                            OK - if Project configuration is defined
 *                            ERROR - if undefined
 ******************************************************************************/
STATUS CLIENT_GetDLNADeviceDiscoveryConfiguration(_in_ UBYTE idx,  _out_ ENG_DLNA_DEVICE_DISCOVERY_CONFIG **dev_disc_config)
{
    STATUS status = ERROR;

#ifdef CLIENT_DLNA_DEVICE_DISCOVERY_CONFIGURATION
    *dev_disc_config = &f_dev_discovery_config[idx];
    status = OK;
#endif

    return status;
}

/*******************************************************************************
 *  Function Name : CLIENT_GetTerrestrialScanPreference
 *  Description   : Get terrestrial home TS scan preference (T,T2,T_T2,T2_T)
 *  Returns       : TERRESTRIAL_SCAN_PREFERENCE
 ******************************************************************************/
TERRESTRIAL_SCAN_PREFERENCE CLIENT_GetTerrestrialScanPreference(void)
{
    TERRESTRIAL_SCAN_PREFERENCE preferred_scan = DVB_T;

    #ifdef CLIENT_TERRESTRIAL_SCAN_PREFERENCE
        preferred_scan = CLIENT_TERRESTRIAL_SCAN_PREFERENCE;
    #endif

    return preferred_scan;
}

/*******************************************************************************
* Function Name : CLIENT_GetMagicPINCode
*
* Description   : A magic PIN code will be defined by the verifier for a project
*                 which can be used to allow a particular action/process without
*                 overriding the user PIN.
*                 For Ex: In IPPV PDL silent purchase scenario, user action will
*                 not be there when doing the purchase(Purchase will be done by
*                 Engine when enough content downloaded to play). So, Magic PIN
*                 code can be used with the purchase action to allow the
*                 purchase which will override the parental limit.
*                 Sample PIN :
*                   #define CLIENT_MAGIC_PIN_CODE {0xab, 0xab, 0xab, 0xab}
*
* Parameters    : _out_ UBYTE **pin_buff - PIN value as array
*                 _out_ UBYTE *pin_length - PIN length
*
* Returns       : Returns the status and magic PIN code, length.
*
*******************************************************************************/
STATUS CLIENT_GetMagicPINCode(_out_ UBYTE **pin_buff, _out_ UBYTE *pin_length)
{
    STATUS  status = ERROR;

#ifdef CLIENT_MAGIC_PIN_CODE
    if ((NULL != pin_buff) && (NULL != pin_length))
    {
        *pin_buff = magic_pin;
        *pin_length = sizeof(magic_pin)/sizeof(UBYTE);
        status = OK;
    }
#endif

    return status;
}

/*******************************************************************************
 *  Function Name: CLIENT_GetHomeTSScanEntryPointSource
 *  Description     : This function gives list of sources from which home TS scan has to happen.
 *                        By default the source is EP_SOURCE_NVRAM. If more than one source is defined
                           then entry points from both sources are combined and given to core for scanning.
 *  Parameters    : _out_ list of sources, _out_ list size
 *  Returns         : Return the Status
 *
 ******************************************************************************/
STATUS CLIENT_GetHomeTSScanEntryPointSource (_out_ USHORT** sources, _out_ USHORT* size)
{
    STATUS status = ERROR;

    if ((NULL != sources) && (NULL != size))
    {
        *size = sizeof(f_homets_scan_entry_point_src)/sizeof(USHORT);
        *sources = f_homets_scan_entry_point_src;
        status = OK;
    }
    return status;
}


/*******************************************************************************
 *  Function Name: CLIENT_GetHomeTSScanValidationTables
 *  Description     : This function gives the tables which are required to be validated for home ts
                           while doing scan. If more than one table need to be validated then the tables has to be
                           ORed.
 *                        e.g. #define CLIENT_HOME_TS_SCAN_VALIDATE_TABLES  STEP_SCAN_SELECT_TABLE_NIT
 *                        #define CLIENT_HOME_TS_SCAN_VALIDATE_TABLES (STEP_SCAN_SELECT_TABLE_NIT | STEP_SCAN_SELECT_TABLE_BAT)
 *
 *  Parameters    : _out_ tables in masked format
 *  Returns         : Return the Status
 *
 ******************************************************************************/
STATUS CLIENT_GetHomeTSScanValidationTables (_out_ USHORT* tables)
{
    STATUS status = ERROR;

    if (NULL != tables)
    {
#ifdef CLIENT_HOME_TS_SCAN_VALIDATE_TABLES
        *tables = CLIENT_HOME_TS_SCAN_VALIDATE_TABLES;
        status = OK;
#endif
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_EnableWifiDeviceOnBootUp
 *  Description   : To know the enable/disable state of WI_FI on boot-up.
 *                  If TRUE enable otherwise disable.
 *
 *  Parameters    : none
 *  Returns       : TRUE/FALSE
 *
 ******************************************************************************/
BOOLEAN CLIENT_EnableWifiDeviceOnBootUp(void)
{
    BOOLEAN wifi_enable = TRUE;
    #ifdef CLIENT_ENABLE_WIFI_DEVICE_ON_BOOT_UP
        wifi_enable = CLIENT_ENABLE_WIFI_DEVICE_ON_BOOT_UP;
    #endif
    return wifi_enable;
}

/*******************************************************************************
* Function Name : CLIENT_GetVersionStringForCatalogueId
*
* Description   :  Version string is required to read catalogue id to get content media list.
*                  If catalogue ID is not known from the card, to retrieve the catalogue ID
*                  from the server ,version string is provided along with region ID.
*                  Version string is an optional field based on client config.
*
*                  If project requires version string to get catalogue id then
*                  CLIENT_VERSION_FOR_CMDC_CATALOGUE_ID will be defined
*                  with required version.
*                   Ex:
*                   #define CLIENT_VERSION_FOR_CMDC_CATALOGUE_ID "0.3"
*
* Parameters    : _out_ UBYTE **version - version string
*
* Returns       : STATUS
*                   OK - if CLIENT_VERSION_FOR_CMDC_CATALOGUE_ID defined.
*                   ERROR - otherwise
*
*******************************************************************************/
STATUS CLIENT_GetVersionStringForCatalogueId(_out_ UBYTE **version)
{
    STATUS status = ERROR;

    if (version != NULL)
    {
#ifdef CLIENT_VERSION_FOR_CMDC_CATALOGUE_ID
        static UBYTE version_string[] = CLIENT_VERSION_FOR_CMDC_CATALOGUE_ID;
        *version = version_string;
        status = OK;
#endif
    }
    return status;
}

/*******************************************************************************
*  Function Name : CLIENT_GetAdvancedBrowserEnablerParam
*  Description      : Advanced browser can be enabled/disabled based on a personal bit.
*                          This api gets the client specific personal bit to be checked to know if
*                          netfront enabler is enabled or not for a user.
*
*  Parameters     : _out_ enabler_param - consisting of region and region bit to be checked
* Returns           : OK if configured, ERROR is no configuration  present
*
******************************************************************************/
STATUS CLIENT_GetAdvancedBrowserEnablerParam(_out_ SYSTEM_REGIONBIT_PARAM *enabler_param)
{
    STATUS status = ERROR;

#ifdef CLIENT_ADVANCED_BROWSER_ENABLER_PARAM
    if(enabler_param != NULL)
    {
        SYSTEM_REGIONBIT_PARAM client_enabler_param = CLIENT_ADVANCED_BROWSER_ENABLER_PARAM;

        memcpy(enabler_param, &client_enabler_param, sizeof(SYSTEM_REGIONBIT_PARAM));

        status = OK;
    }
#endif

    return status;
}

/*******************************************************************************
*  Function Name : CLIENT_GetPersonalBitInfoForFeature
*  Description   : To retrieve the smart card bits used for a feature.
*
*  Parameters    : _in_out_ bit_info - Provides the region_id, start and stop bit positions.
*  Returns       : OK on success and ERROR if this feature isn't defined.
*
*******************************************************************************/
STATUS CLIENT_GetPersonalBitInfoForFeature (_in_out_ FEATURE_PERSONAL_BIT_INFO *bit_info)
{
    STATUS status = ERROR;

#ifdef CLIENT_PERSONAL_BIT_POSITION_VS_FEATURE
    UBYTE size = 0;
    UBYTE count = 0;
    FEATURE_ID feature = FEATURE_ID_NONE;
    FEATURE_PERSONAL_BIT_INFO bit_info_array[] = CLIENT_PERSONAL_BIT_POSITION_VS_FEATURE;

    if (bit_info == NULL)
    {
        return status;
    }

    feature = bit_info->feature_id;

    size = sizeof(bit_info_array) / sizeof(bit_info_array[0]);

    for (count = 0; count < size; count++)
    {
        if (bit_info_array[count].feature_id == feature)
        {
            *bit_info = bit_info_array[count];
            status = OK;

            break;
        }
    }
#endif

    return status;
}

/*******************************************************************************
*  Function Name : CLIENT_GetClearNvramOnKeyPressInfo
*  Description      : This macro gives information whether nvram need to be cleared on long key press.
*                         Parameters like which key need to trigger, which LED to use, how the LED need to be blinked etc are
*                         also provied by this macro.
*                         First param - key code to be used to trigger the same
*                         Second param -nvram areas to clear
*                         Third param - LED to be used for indication during clear operation
*                         Fourth param -Minimum number of times LED has to blink during entire clear operation
*                                   If number of areas to clear is > number of times LED has to blink the maximum
*                                   of these will be used to glow the LED.
*                                   If configured as 10 then it means number of times LED will be ON and OFF will be
*                                   together 10.
*                                   E.g. 2 means --> ON-OFF-ON-OFF and not ONOFF-ONOFF-ONOFF-ONOFF
*                         Fifth param - LED blink duration
*                         Sixth param - How long to glow the LED after clear operation before rebooting STB
*
*  E.g.                  #define CLIENT_CLEAR_NVRAM_ON_LONG_KEY_PRESS EV_IR_KEY_RED, {EPG_AREA_NVRAM, IVG_AREA_NVRAM, DRM_AREA_NVRAM}, INDICATOR_STANDBY, 10, 500, 2000
*  Parameters     : _out_ clear_info - information on which all areas to clear and led indication params
*
* Returns           : OK if configured, ERROR is no configuration  present
*
******************************************************************************/
STATUS CLIENT_GetClearNvramOnKeyPressInfo (_out_ SYSTEM_LONG_KEY_PRESS_NVCLEAR_INFO *clear_info)
{
    STATUS status = ERROR;
#ifdef CLIENT_CLEAR_NVRAM_ON_LONG_KEY_PRESS
    SYSTEM_LONG_KEY_PRESS_NVCLEAR_INFO nvram_clear_info_key_press = CLIENT_CLEAR_NVRAM_ON_LONG_KEY_PRESS;

    if(NULL != clear_info)
    {
        memcpy (clear_info, &nvram_clear_info_key_press, sizeof(SYSTEM_LONG_KEY_PRESS_NVCLEAR_INFO));
        status = OK;
    }
#endif
    return status;
}


/*******************************************************************************
*  Function Name : CLIENT_GetMaxRecordingsSupported
*  Description   : If there is no NvRAM storage for frontend tuner configuration. this function will
*   be called and if this client macro is not defined, XTv to support simultaneous recordings equal to
*  EPGE_MAX_NUM_TUNERS
*   If there is a NvRAM storage for frontend tuner configuration, this Macro is not needed.
*
*  Parameters    : _out_ USHORT *max_recordings
*
*  Returns       : STATUS
*                  STATUS OK -returns Max Simultaneous Recordings
*                  STATUS ERROR -if input parameters are NULL
******************************************************************************/
STATUS CLIENT_GetMaxSimultaneousRecordingsSupported(_out_ USHORT *max_recordings)
{
    STATUS status = ERROR;

    if(max_recordings != NULL)
    {
#ifdef CLIENT_MAX_SIMULTANEOUS_RECORDINGS_SUPPORTED
        *max_recordings = CLIENT_MAX_SIMULTANEOUS_RECORDINGS_SUPPORTED;
#else
        *max_recordings = EPGE_MAX_NUM_TUNERS;
#endif
        status = OK;
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_IsEnhancedKeyEnableOnBootUp
 *  Description   : To know the enable/disable state of enhanced key on boot-up.
 *                  If TRUE enable otherwise disable.
 *
 *  Parameters    : none
 *  Returns       : TRUE/FALSE
 *
******************************************************************************/
BOOLEAN CLIENT_IsEnhancedKeyEnableOnBootUp(void)
{
    BOOLEAN is_enhanced_key_enabled = FALSE;
#ifdef CLIENT_ENABLE_ENHANCED_KEY_ON_BOOT_UP
        is_enhanced_key_enabled = CLIENT_ENABLE_ENHANCED_KEY_ON_BOOT_UP;
#endif
    return is_enhanced_key_enabled;

}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetAutoCompleteConfiguration
 *  Description   : This client API will provide the Autocomplete
 *                  configurations.
 *                  if configured, will provide the configured values
 *                  otherwise will provide the default value i.e.
 *                  AUTOCOMPLETE_SEARCH_MODE_COMPLETE.
 *                  Currently Autocomplete configurations consists of:
 *                    1. AutoComplete Search Modes:
 *                       a. AUTOCOMPLETE_SEARCH_MODE_QUICK
 *                       b. AUTOCOMPLETE_SEARCH_MODE_COMPLETE
 *
 *  Parameters    : void *ac_config
 *
 *  Returns       : OK if configured, ERROR if input is NULL
 *
 ******************************************************************************/
STATUS CLIENT_GetAutoCompleteConfiguration (_out_ void *ac_config)
{
    STATUS status = ERROR;

#ifdef FEATURE_GLOBAL_SEARCH
    if(NULL != ac_config)
    {
#ifdef CLIENT_AUTOCOMPLETE_CONFIGURATION
        AUTOCOMPLETE_CONFIGURATION client_ac_config = CLIENT_AUTOCOMPLETE_CONFIGURATION;
#else
        AUTOCOMPLETE_CONFIGURATION client_ac_config = {AUTOCOMPLETE_SEARCH_MODE_COMPLETE};
#endif /* CLIENT_AUTOCOMPLETE_CONFIGURATION */
        memcpy ((AUTOCOMPLETE_CONFIGURATION *)ac_config,
                &client_ac_config, sizeof(AUTOCOMPLETE_CONFIGURATION));
        status = OK;
    }
#endif /* FEATURE_GLOBAL_SEARCH */

    return status;
}

/*******************************************************************************
 *  Function Name   : CLIENT_GetAnimatedLoadingIconFiles(void)
 *  Description     : Returns the number of files used for animation
 *
 *  Parameters      : file_info--> Out param for getting file name list and number of files.
 *  Returns         : ERROR if the macro is not used. OK if number of files is more than 0
 *
 ******************************************************************************/
STATUS CLIENT_GetAnimatedLoadingIconFiles(_out_ APP_ANIMATED_LOADING_ICON_FILES *file_info)
{

    STATUS status = ERROR;
#ifdef CLIENT_ANIMATED_LOADING_ICON_FILES
    SHORT number_of_files = 0;
    number_of_files = sizeof(f_clientAnimatedLoadingIconFiles)/sizeof(UBYTE *);
    if(number_of_files)
    {
        file_info->files = (UBYTE **)f_clientAnimatedLoadingIconFiles;
        file_info->number_of_files = number_of_files;
        status = OK;
    }
#endif
    return status;
}
/*******************************************************************************
 *
 *  Function Name : CLIENT_GetInteractive_App_Fonts
 *  Description   : To get the list of fonts from Client to be used by Interactive.
 *
 *  Parameters    : font_info - Out param for list of font names and number of fonts.
 *  Returns       : ERROR/OK
 *
******************************************************************************/
STATUS CLIENT_GetInteractive_App_Fonts(_out_ APP_FONTS *font_info)
{
    STATUS status = ERROR;

#ifdef CLIENT_INTERACTIVE_APP_FONTS
    USHORT num_of_fonts = 0;
    num_of_fonts = sizeof(f_iApp_fonts)/sizeof(UBYTE *);
    if(num_of_fonts)
    {
        font_info->font_names = (UBYTE **)f_iApp_fonts;
        font_info->number_of_fonts = num_of_fonts;
        status = OK;

    }
#endif
    return status;

}
/*******************************************************************************
 *
 *  Function Name : CLIENT_GetEPG_App_Fonts
 *  Description   : To get the list of fonts from Client to be used by EPG.
 *
 *  Parameters    : font_info - Out param for list of font names and number of fonts.
 *  Returns       : ERROR/OK
 *
******************************************************************************/
STATUS CLIENT_GetEPG_App_Fonts(_out_ APP_FONTS *font_info)
{
        STATUS status = ERROR;

#ifdef CLIENT_EPG_APP_FONTS
        USHORT num_of_fonts = 0;
        num_of_fonts = sizeof(f_Epg_fonts)/sizeof(UBYTE *);
        if(num_of_fonts)
        {
            font_info->font_names = (UBYTE **)f_Epg_fonts;
            font_info->number_of_fonts = num_of_fonts;
            status = OK;

        }
#endif
        return status;

}


/*******************************************************************************
* Function Name : CLIENT_IsGraphicsPlaneReconfigRequired
* Description   : During ITV (java) transition if screen resolution is HD, graphics planes are
*                 re-created in SD by default. This API will allow the client to disable this step.
*
* Returns       : TRUE when CLIENT_DISABLE_GRAPHICS_PLANES_RECREATE_ON_ITV_TRANSITION
*                 is defined, FALSE otherwise.
*
******************************************************************************/
BOOLEAN CLIENT_IsGraphicsPlaneReconfigRequired(void)
{
    BOOLEAN status = TRUE;

#ifdef CLIENT_DISABLE_GRAPHICS_PLANES_RECREATE_ON_ITV_TRANSITION
    status = FALSE;
#endif

    return status;
}

/*******************************************************************************
*  Function Name : CLIENT_ValidHttpURI
*  Description      : This API gets a client specific http uri if set. This uri would be the only valid
*                           URI for http download of applications
*
*  Parameters     : client_url - allowed URI for the client
* Returns           : OK if configured, ERROR is no configuration  present
*
******************************************************************************/
STATUS CLIENT_ValidHttpURI(UBYTE** client_url)
{
    STATUS status =ERROR;

    if(client_url != NULL)
    {
#ifdef CLIENT_HTTP_URI
        *client_url = CLIENT_HTTP_URI;
        status = OK;
#endif

    }
    return status;
}


/************************************************************************************************************
 *
 *  Function Name : CLIENT_GetResidentThemeCatalogURL
 *  Description   : Returns the resident theme catalog url from the config file specified else from file:/
 *  Parameters    : None
 *  Returns       : Returns the resident theme catalog url
 *
 ***********************************************************************************************************/

 UBYTE *CLIENT_GetResidentThemeCatalogURL(void)
{
    UBYTE *url;

    #ifdef ENABLE_EPG_RELOAD
        FILE *fp;
        STATUS status = ERROR;
        UBYTE line[URL_SIZE];
        USHORT i = 0, j = 0;

        fp = fopen(APPLICATION_CONFIG_FILE,"r");
        if (fp != NULL)
        {
            if (fgets(line, sizeof(line), fp) != NULL)
            {
                if (fgets(line, sizeof(line), fp) != NULL)
                {
                    while (line[i]!='=')
                        i++;
                    i=i+2;
                    while (line[i]!='"')
                        asset_url[j++]=line[i++];
                    asset_url[j]='\0';
                    APIStrCat(asset_url,(const UBYTE*)"/resident_theme_catalog.bin");
                    url = asset_url;
                    status = OK;
                }
            }
            fclose (fp);
        }
        if (status == ERROR)
        {
            url = (UBYTE *)"file:/resident_theme_catalog.bin"; /* File open failed or file is empty, then fetch assets from file: */
        }
    #else
        url = (UBYTE *)"file:/resident_theme_catalog.bin"; /* This is the default url path */
    #endif
    return url;
}
/**********************************************************************************************
 *
 *  Function Name : CLIENT_GetCmafTestAutomationServerAddress
 *  Description   : This function gives the cmaf test automation server ip address which is used to notify
 *                  [1] End of Genie testing to cmaf automation server
 *                  [2] Appmgr notifies cmaf automation server about stb transistion from java to html app
 *  Parameters    : cmafTestAutomationServerAddress -> out parameter which gives the cmaf server ip address
 *  Returns       : OK if cmaf Server Address is configured else ERROR
 *
 **********************************************************************************************/
STATUS CLIENT_GetCmafTestAutomationServerAddress(UBYTE *cmafTestAutomationServerAddress)
{
    STATUS status = ERROR;

#ifdef CLIENT_CMAF_TESTAUTOMATION_SERVER_IPADDRESS
    if(cmafTestAutomationServerAddress != NULL)
    {
        APIStrCpy( cmafTestAutomationServerAddress, CLIENT_CMAF_TESTAUTOMATION_SERVER_IPADDRESS);
        status = OK;
    }
#endif
    return status;
}

/**********************************************************************************************
 *
 *  Function Name : CLIENT_GetDefaultAppUrl
 *  Description   : This function gives the application url
 *  Parameters    : app_url -> out parameter which gives the application url, default is file:/TestApp.fdr
 *  Returns       : OK if application url is valid else ERROR
 *
 **********************************************************************************************/
STATUS CLIENT_GetDefaultAppUrl(UBYTE *app_url)
{
    STATUS status = ERROR;
#if (defined CLIENT_GET_DEFAULET_APP_URL  && defined CLIENT_GET_APP_FDR)
#error "Check client.h! CLIENT_GET_DEFAULET_APP_URL and CLIENT_GET_APP_FDR cannot be used together!"
#endif

#ifdef ENABLE_EPG_RELOAD
/*EPG_RELOAD applicable only for Java (FDR) EPG*/
    {
        FILE *fp;
        UBYTE line[URL_SIZE];
        USHORT i = 0, j = 0;
        UBYTE temp_fdr[MAX_URL_LENGTH] = {0};

        fp = fopen(APPLICATION_CONFIG_FILE,"r");
        if (fp != NULL)
        {
            if (fgets(line, sizeof(line), fp) != NULL)
            {
                while (line[i]!='=')
                    i++;
                i=i+2;
                while (line[i]!='"')
                    app_url[j++]=line[i++];
                app_url[j]='\0';
                status = OK;
            }
            fclose (fp);
        }
        if (status == ERROR)
        {
            status = OK;
            APIStrCpy(app_url,(const UBYTE*)"file:"); /* File open failed or file is empty, then fetch fdr from file: */
        }
        CLIENT_GetAppFDRName(temp_fdr);
        APIStrCat(app_url, (const UBYTE *) temp_fdr);
    }
#else/*ENABLE_EPG_RELOAD*/

#ifdef CLIENT_GET_APP_FDR
    {
        APIStrCpy( app_url, "file:");
        UBYTE temp_fdr[MAX_URL_LENGTH] = {0};
        CLIENT_GetAppFDRName(temp_fdr);
        APIStrCat(app_url, (const UBYTE *) temp_fdr);
        status = OK;
    }
#elif defined CLIENT_GET_DEFAULT_APP_URL
    {
        APIStrCpy( app_url, CLIENT_GET_DEFAULT_APP_URL);
        status = OK;
    }
#else
    {
        APIStrCpy( app_url, (const UBYTE *)"file:/TestApp.fdr");
        status = OK;
    }
#endif

#endif/*ENABLE_EPG_RELOAD*/
    return status;
}

/**********************************************************************************************
 *
 *  Function Name : CLIENT_GetBootUpOSDResolution
 *  Description   : This function gives the bootup display resolution
 *  Parameters    : display_resolution -> out parameter which gives the bootup display resolution value
 *  Returns       : OK if CLIENT_BOOTUP_OSD_RESOLUTION defined else ERROR
 *
 **********************************************************************************************/
STATUS CLIENT_GetBootUpOSDResolution(USHORT *display_resolution)
{
    STATUS status = ERROR;
#ifdef CLIENT_BOOTUP_OSD_RESOLUTION
    *display_resolution = CLIENT_BOOTUP_OSD_RESOLUTION;
    status = OK;
#endif
    return status;
}


/*******************************************************************************
*  Function Name : CLIENT_GetDefaultContextConfiguration
*  Description   : Gets the default context configuration
*  Parameters    :None
*  Returns       :  CLIENT_CONTEXT_CONFIGURATION* - Information related to context
                            configuration
********************************************************************************/
STATUS CLIENT_GetDefaultContextConfiguration(void **context_config,
                                                        USHORT *number_of_contexts)
{
    STATUS status = ERROR;

    if ((NULL != context_config) && (NULL != number_of_contexts))
    {
#ifdef CLIENT_DEFAULT_CONTEXT_CONFIGURATION
        static CLIENT_CONTEXT_CONFIGURATION default_context_config[] = CLIENT_DEFAULT_CONTEXT_CONFIGURATION;
#else
        static CLIENT_CONTEXT_CONFIGURATION default_context_config[] = {{TRUE, {{0,0,0,0}, {0,0,0,0}}, 0, 1, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, 0}};
#endif

    *((CLIENT_CONTEXT_CONFIGURATION **)context_config) = default_context_config;
    *number_of_contexts  = sizeof(default_context_config) / sizeof(CLIENT_CONTEXT_CONFIGURATION);
    status = OK;
    }

    return status;
}

/*******************************************************************************
*  Function Name : CLIENT_EnterPassiveStandByAlwaysOnLongKeyPress
*  Description   : Function to know whether on long key press STB shoould enter
*                  in PSB when PSB settings is disabled by user
*                  If project has defined the macro, then on long key press STB
*                  will not enter in to Passive standby if the PSB setting is disable.
*
*  Parameters    : void
*
*  Returns       : boolean
******************************************************************************/

BOOLEAN CLIENT_EnterPassiveStandByAlwaysOnLongKeyPress (void)
{
    BOOLEAN is_allowed = TRUE;

#ifdef CLIENT_ENTER_PASSIVE_STDBY_ALWAYS_ON_LONG_KEY_PRESS
    is_allowed = CLIENT_ENTER_PASSIVE_STDBY_ALWAYS_ON_LONG_KEY_PRESS ;
#endif
    return is_allowed;
}

/******************************************************************************
* Function Name          : CLIENT_IsFDCADeliveryUpdateRequired
* Description               : Returns client configuration value whether to update the delivery type
*                                 to FDCA on FrontEnd change or not. By default this value will be TRUE.
*                                 If client switch is enabled as TRUE, this function will return value TRUE
*                                 If client switch is not enabled and FEATURE_HYBRID_SERVICE_LIST is
*                                 enabled then this function will return value FALSE.
* Parameters               : none
* Changes                   :
* Returns                    : BOOLEAN
******************************************************************************/
BOOLEAN CLIENT_IsFDCADeliveryUpdateRequired(void)
{
    BOOLEAN is_update_required = TRUE;

#ifdef CLIENT_UPDATE_DELIVERY_TYPE_IN_FDCA
    is_update_required = CLIENT_UPDATE_DELIVERY_TYPE_IN_FDCA;
#elif FEATURE_HYBRID_SERVICE_LIST
    is_update_required = FALSE;
#endif

    return is_update_required;
}

/*******************************************************************************
*  Function Name : CLIENT_GetLedControlConfiguration
*  Description   : Get the LED configuration to glow LED for different states.
*                    FEATURE_ID_WI_FI - WIFI_STATES
*                    FEATURE_ID_IP_ETH - MODEM_CONNECTION
*                    FEATURE_ID_PASSIVE_STANDBY - OPERATING_MODES
*
*                    For Example: #define  LED_CONTROL_CONFIG \
*                       {{FEATURE_ID_WI_FI, TRUE, INDICATOR_USER_2, WIFI_STATE_CONNECTED}, \
*                       {FEATURE_ID_WI_FI, FALSE, INDICATOR_USER_2, WIFI_STATE_CONNECTION_DROP}}
*
*  Constraint    : Defined LED indicator should not be used by other applications.
*                  This FD will support LED On/Off.
*  Parameters    : _out_ led_control_config - Information on which LED can be glowed.
*                  _out_ config_size - number of LED configurations.
*  Returns       : OK on success and ERROR if no configuration defined
*
*******************************************************************************/
STATUS CLIENT_GetLedControlConfiguration(_out_ void **led_control_config,
    _out_ USHORT *config_size)
{
    STATUS status = ERROR;
#ifdef CLIENT_LED_CONTROL_CONFIG
    static LED_CONTROL_CONFIG led_config_array[] = CLIENT_LED_CONTROL_CONFIG;
    if ((led_control_config != NULL) && (config_size != NULL))
    {
        *((LED_CONTROL_CONFIG **)led_control_config) = led_config_array;
        *config_size = NELEMENTS(led_config_array);
        status = OK;
    }
#endif
    return status;
}

/*******************************************************************************
*  Function Name : CLIENT_IgnoreShemaTypeInCookiesForAllApp
*  Description   : Using this client macro the schema checking while writing cookies are disabled.
*This allows any applications, regardless of its type (EPG/ITVE) to update cookie value, without introducing
*a duplicate entry. After enabling this feature, an appliction can modify a cookie set by another application
*and there for this feature should be used judiciously. Enabling this feature will over ride
*IGNORE_SCHEMA_TYPE_FOR_COOKIES which allows only EPG to rewrite cookies
*
*  Parameters    : NONE
*
*  Returns       : TRUE if the cllient macro is enabled. FALSE otherwise
*
******************************************************************************/

BOOLEAN CLIENT_IgnoreShemaTypeInCookiesForAllApps(void)
{
    BOOLEAN ret = FALSE;
    #ifdef CLIENT_IGNORE_SCHEMA_TYPE_FOR_COOKIES_ALLAPP
    ret = TRUE;
    #endif
    return ret;
}
/*******************************************************************************
 *
 *  Function Name : CLIENT_GetBaseStationCount
 *  Description   : returns the maximum number of base station Count Project wants to show in EPG
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : STATUS : Error if the Client Value is not defined
 *                           OK - If the Client Value is Defined
 ******************************************************************************/
STATUS CLIENT_GetBaseStationCount(_out_ UBYTE *client_base_station_count)
{
    STATUS status = ERROR;

#ifdef CLIENT_BASE_STATION_COUNT
    if (NULL != client_base_station_count)
    {
        *client_base_station_count = CLIENT_BASE_STATION_COUNT;
        status = OK;
    }
#endif
    return status;
}

/*******************************************************************************
*  Function Name : CLIENT_GetFrontPanelTimeDisplayFormat
*  Description   : Function to get the default front panel time dispaly format.
*                  If project has not defined default value than default time
*                  dispaly format will be HOURS_FORMAT_24
*                  Project has to deefine one of HOURS_FORMAT_12 or HOURS_FORMAT_24
*                  values
*
*  Parameters    : void
*
*  Returns       : USHORT
*
******************************************************************************/
USHORT CLIENT_GetFrontPanelTimeDisplayFormat(void)
{
    USHORT format = HOURS_FORMAT_24;
#ifdef CLIENT_FRONT_PANEL_TIME_DISPLAY_FORMAT
    format = CLIENT_FRONT_PANEL_TIME_DISPLAY_FORMAT;
#endif
    return format;
}


/*******************************************************************************
 *
 *  Function Name : CLIENT_GetAITConfigParams
 *  Description   : This function gives AIT parameter settings.
 *
 *  Parameters    : _OUT_ AITConfigParams
 *  Changes       :
 *  Returns       : OK
 *                  ERROR
 *
 ******************************************************************************/
STATUS CLIENT_GetAITConfigParams(void *ait_config_params)
{
    STATUS status = ERROR;
#ifdef ENGINE_AIT_SUPPORT_ENABLED
#ifdef CLIENT_AIT_HANDLER_SETTING
    AIT_HANDLING_CONFIG_PARAMS config_params = CLIENT_AIT_HANDLER_SETTING;
#else
    AIT_HANDLING_CONFIG_PARAMS config_params = {1,{NGB_J_XLET_APPLICATION}};
#endif
    memcpy((AIT_HANDLING_CONFIG_PARAMS *)ait_config_params , &config_params, sizeof(AIT_HANDLING_CONFIG_PARAMS));
    status = OK;
#endif
    return status;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetMetadataStorageConfiguration
 *  Description   : lists metadata properties that needs to be stored in XTV Catalog,
 *                  while booking / download.
 *
 *  Parameters    : void *configuration
 *  Changes       :
 *  Returns       : Void
 *
 ******************************************************************************/
void CLIENT_GetMetadataStorageConfiguration(_in_out_ void *configuration)
{
#ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK
    STORAGE_METADATA_CONFIGURATION *config = (STORAGE_METADATA_CONFIGURATION *)configuration;
    #ifdef CLIENT_STORAGE_METADATA_CONTENT_PROPERTIES
        #ifdef ENABLE_EMD_SUPPORT
            static ULONG property_set[] = CLIENT_STORAGE_METADATA_CONTENT_PROPERTIES;
        #else
            static API_MDM_METADATA_PROPERTIES property_set[] = CLIENT_STORAGE_METADATA_CONTENT_PROPERTIES;
        #endif
    #else
        /* Default value should be API_MDM_METADATA_BASE_CONTENT_DATA */
        static API_MDM_METADATA_PROPERTIES property_set[] = {API_MDM_METADATA_BASE_CONTENT_DATA};
    #endif
    ULONG   media_type = (0x0); /* Default value should be Undefined value */
    #ifdef CLIENT_EVENT_MEDIA_TYPE_STORAGE_METADATA
        media_type = CLIENT_EVENT_MEDIA_TYPE_STORAGE_METADATA;
    #endif
    config->media_type = media_type;
    config->properties = property_set;
    config->size = sizeof(property_set)/sizeof(property_set[0]);
#endif
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_IsBrowserKeyEventCachingEnabled
 *  Description   : function to check if legacy browser key caching is configured for the project
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : TRUE, if caching enabled else FALSE
 *
 ******************************************************************************/

BOOLEAN CLIENT_IsBrowserKeyEventCachingEnabled(void)
{
    BOOLEAN enabled = FALSE;

#ifdef CLIENT_CACHE_KEY_EVENT_ON_BROWSER_EXIT
    enabled = CLIENT_CACHE_KEY_EVENT_ON_BROWSER_EXIT;
#endif

    return enabled;

}

/*******************************************************************************
*  Function Name        : CLIENT_GetSIPreferenceForHybridService
*  Description          : Function to get the SI preference for hybrid service. If project has
*                         not configured then default preference will be taken.
*                         i.e., SI_PREFERENCE_CURRENT_DECODING_SERVICE.
*  Parameters           : none
*  Changes              :
*  Returns              : SI_PREFERENCE_FOR_HYBRID_SERVICE
******************************************************************************/
ULONG CLIENT_GetSIPreferenceForHybridService(void)
{
    ULONG si_preference = SI_PREFERENCE_CURRENT_DECODING_SERVICE;

#if ((defined CLIENT_SI_PREFERNCE_FOR_HYBRID_SERVICE) && (defined FEATURE_HYBRID_SERVICE_LIST))
    si_preference = CLIENT_SI_PREFERNCE_FOR_HYBRID_SERVICE;
#endif

    return si_preference;
}

/******************************************************************************
 *  Function Name   : CLIENT_GetSTBFriendlyName
 *  Description     : Function to get the STB friendly name string
 *
 *  NOTE: Old client macro CLIENT_STB_FRIENDLY_NAME_TYPE is deprecated,
 *        instead a new macro CLIENT_STB_FRIENDLY_NAME has to be enabled.
 * Example:
 * #define CLIENT_STB_FRIENDLY_NAME {"ASTRO HDDVR", STB_FRIENDLY_NAME_TYPE_STRING_SERIAL_NUM} or
 * #define CLIENT_STB_FRIENDLY_NAME {NULL, STB_FRIENDLY_NAME_TYPE_SC_ID} or
 * #define CLIENT_STB_FRIENDLY_NAME {NULL, STB_FRIENDLY_NAME_TYPE_STB_ID}
 *
 *  Parameters      : STB_FRIENDLY_NAME_INFO *stb_friendly_name
 *  Changes         :
 *  Returns         : STATUS :  Error - If stb_friendly_name is NULL
 *                              OK - If the Client Value is Defined
******************************************************************************/
STATUS CLIENT_GetSTBFriendlyName(_out_ STB_FRIENDLY_NAME_INFO *stb_friendly_name)
{
    STATUS status = ERROR;

    if (NULL != stb_friendly_name)
    {
#ifdef FEATURE_OPEN_APP_SUPPORT
        status = GetSTBDefaultFriendlyName(CLIENT_CONFIG_FILE_NAME, stb_friendly_name);
#endif /* FEATURE_OPEN_APP_SUPPORT */

        if (OK != status)
        {
#ifdef CLIENT_STB_FRIENDLY_NAME
            STB_FRIENDLY_NAME_INFO friendly_name = CLIENT_STB_FRIENDLY_NAME;
#elif defined CLIENT_STB_FRIENDLY_NAME_TYPE
            STB_FRIENDLY_NAME_INFO friendly_name = {0};
            friendly_name.str = NULL;
            friendly_name.friendly_name_type = CLIENT_STB_FRIENDLY_NAME_TYPE;
#else
            STB_FRIENDLY_NAME_INFO friendly_name = {0};
            friendly_name.str = NULL;
            friendly_name.friendly_name_type = STB_FRIENDLY_NAME_TYPE_STB_ID;
#endif
            *stb_friendly_name = friendly_name;
            status = OK;
        }
    }
    return status;

}

/******************************************************************************
 *  Function Name   : CLIENT_GetWifiAPFriendlyName
 *  Description     : Function to get the Wifi Accesspoint friendly name string
 *
 * Example:
 * #define CLIENT_WIFI_AP_FRIENDLY_NAME {"Skymexico_",WIFI_AP_FRIENDLY_NAME_TYPE_STB_ID} or
 *
 *  Parameters      : WIFI_AP_FRIENDLY_NAME_INFO *wifi_ap_friendly_name
 *  Changes         :
 *  Returns         : STATUS :  Error - If wifi_ap_friendly_name is NULL
 *                              OK - If the Client Value is Defined
******************************************************************************/
STATUS CLIENT_GetWifiAPFriendlyName(_out_ WIFI_AP_FRIENDLY_NAME_INFO *wifi_ap_friendly_name)
{
    STATUS status = ERROR;

    if (NULL != wifi_ap_friendly_name)
    {
#ifdef CLIENT_WIFI_AP_FRIENDLY_NAME
        WIFI_AP_FRIENDLY_NAME_INFO friendly_name = CLIENT_WIFI_AP_FRIENDLY_NAME;
#else
        WIFI_AP_FRIENDLY_NAME_INFO friendly_name = {0};
        friendly_name.str = NULL;
        friendly_name.friendly_name_type = WIFI_AP_FRIENDLY_NAME_TYPE_STB_ID;
#endif
        *wifi_ap_friendly_name = friendly_name;
        status = OK;
    }
    return status;
}

/******************************************************************************
 *  Function Name   : CLIENT_GetWifiInterfaceDetails
 *  Description     : Function to get the Wifi Interface details with respect to Accesspoint
 *
 * Example:
 * #define CLIENT_WIFI_INTERFACE_DETAILS {{"eth2",INTERFACE_WLAN_0,(CLIENT_WIFI_STANDARD_802_11_A | CLIENT_WIFI_STANDARD_802_11_N | CLIENT_WIFI_STANDARD_802_11_AC)},
                                       {"eth3",INTERFACE_WLAN_1,(CLIENT_WIFI_STANDARD_802_11_B | CLIENT_WIFI_STANDARD_802_11_G | CLIENT_WIFI_STANDARD_802_11_N)}
                                       }
 *
 *  Parameters      : UBYTE * wifi_interface_name, WIFI_INTERFACE_DETAILS * interface_details
 *  Changes         :
 *  Returns         : STATUS :  Error - If wifi_interface_name,interface_details is NULL
 *                              OK - If the Client Value is Defined
******************************************************************************/
STATUS CLIENT_GetWifiInterfaceDetails(_in_ UBYTE * wifi_interface_name, _out_ WIFI_INTERFACE_DETAILS * interface_details)
{
    STATUS status = ERROR;

    if ((NULL != wifi_interface_name) && (NULL != interface_details))
    {
#ifdef CLIENT_WIFI_INTERFACE_DETAILS
        WIFI_INTERFACE_DETAILS client_wifi_interface_details[CLIENT_WIFI_MAX_INTERFACE] = CLIENT_WIFI_INTERFACE_DETAILS;
        UBYTE loop = 0;

        for(loop == 0; loop < CLIENT_WIFI_MAX_INTERFACE; loop++)
        {
            if(strcmp(client_wifi_interface_details[loop].interface_name,wifi_interface_name) == 0)
            {
                *interface_details = client_wifi_interface_details[loop];
                status = OK;
                break;
            }
        }
#endif
    }
    return status;
}

/*******************************************************************************
*  Function Name : CLIENT_GetBridgeDefaultWifiInterface
*  Description      : This API get the default wifi interface that present in Bridge zero
*
*  Parameters     : iface_name - interface name
* Returns           : OK if interface present, ERROR is no configuration  present
*
******************************************************************************/
STATUS CLIENT_GetBridgeDefaultWifiInterface(UBYTE * iface_name)
{
    STATUS status =ERROR;

    if(iface_name != NULL)
    {
#ifdef CLIENT_BRIDGE_DEFAULT_WIFI_INTERFACE
        APIStrCpy( iface_name, CLIENT_BRIDGE_DEFAULT_WIFI_INTERFACE);
        status = OK;
#endif
    }
    return status;
}


/*******************************************************************************
*  Function Name        : CLIENT_GetLocalConfigRegionIDSource
*  Description          : Function to get the source of region id to used for localization configuration

*  Parameters           : none
*  Changes              :
*  Returns              : status
******************************************************************************/

STATUS CLIENT_GetLocalConfigRegionIDSource(_out_ REGION_ID_SOURCE *source)
{
    STATUS status = ERROR;

    if (source != NULL)
    {
#ifdef CLIENT_LOCAL_CONFIG_REGION_ID_SOURCE
        *source = CLIENT_LOCAL_CONFIG_REGION_ID_SOURCE;
#else
        *source = REGION_ID_SOURCE_BOUQUET_ID;
#endif
        status = OK;
    }
    return status;
}

#ifdef FEATURE_USER_PRIVATE_DATA_SUPPORT
/*******************************************************************************
*  Function Name : CLIENT_GetStreamContentDataInfo
*  Description   : Function to get the current component's
*    stream content client configuration values.
*
*    Example for audio component type
*    #define STREAM_CONTENT_INFO_DEFS_CONFIG \
*    {AUX_CT_AUDIO, \            Audio component related info
*    {{0x00, \                        Delimiter is '0x00', length based parsing, Delimiter can be ",".
*     0x01, 0x06{ \                   Delimiter Size in bytes, number of content label items
*    {CONTENT_TYPE_TITLE, 0x06},\     number of bytes to skip TITLE
*    {CONTENT_TYPE_ARTIST, 0x07},\    number of bytes to skip ARTIST
*    {CONTENT_TYPE_COMPOSER, 0x05},\  number of bytes to skip COMPOSER
*    {CONTENT_TYPE_ALBUM, 0x06},\     number of bytes to skip ALBUM
*    {CONTENT_TYPE_DMXID, 0x06},\     number of bytes to skip DMXID
*    {CONTENT_TYPE_LABEL, 0x06}\      number of bytes to skip LABEL
*    }} \
*    }}
*
*  Parameters    : CLIENT_STREAM_CONTENT_INFO *Client_Stream_content_Aux_info
*                  AUX_DATA_COMP_TYPE comp_type
*
*  Returns       : OK - success
*                  ERROR
*
******************************************************************************/
STATUS CLIENT_GetStreamContentDataInfo(void *client_stream_content_aux_info,
                                       AUX_DATA_COMP_TYPE comp_type)
{
    STATUS status = ERROR;

#ifdef CLIENT_STREAM_CONTENT_INFO_DEFS_CONFIG
    USHORT comp_size = 0;
    USHORT counter = 0;

    STREAM_CONTENT_INFO client_stream_content_info[] = {CLIENT_STREAM_CONTENT_INFO_DEFS_CONFIG};

    /* Get the number of components the with auxillary private data available
            in stream */
    comp_size = sizeof(client_stream_content_info) / sizeof(STREAM_CONTENT_INFO);

    if((client_stream_content_aux_info != NULL) && (comp_size != 0))
    {
        for(counter =0; counter < comp_size ; counter++)
        {
            if(client_stream_content_info[counter].comp_type == comp_type)
            {
                *((STREAM_CONTENT_INFO*)client_stream_content_aux_info) =
                                                    client_stream_content_info[counter];
                status = OK;
                break;
            }
        }
    }
#endif /* CLIENT_STREAM_CONTENT_INFO_DEFS_CONFIG */

    return status;
}

#endif /* FEATURE_USER_PRIVATE_DATA_SUPPORT */

/************************************************************************************************************
 *
 *  Function Name : CLIENT_GetEPGAssetPlatformId
 *  Description   : Returns the platform Id geenrated by epg designer, for which Resources should be loaded, if defined
 *                  Returns PLATFORM_COMMON if not defined.
 *  Parameters    : None
 *  Returns       : Returns UBYTE epgAssetPlatformId.
 *
 ***********************************************************************************************************/
UBYTE CLIENT_GetEPGAssetPlatformId(void)
{
    UBYTE epgAssetPlatformId = EPG_ASSET_PLATFORM_COMMON;

#ifdef CLIENT_EPG_ASSET_PLATFORM_ID
        epgAssetPlatformId = CLIENT_EPG_ASSET_PLATFORM_ID;
#endif

    return epgAssetPlatformId;
}

/* CQ1728225: Enable HTTP server */
/*******************************************************************************
 *
 *  Function Name : CLIENT_GetHTTPServerClientMode
 *  Description   : function to get HTTP server client mode for the project
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       :     HTTPServer client mode:
                             Alias               1
                            Callback            2
                            Socket management   3
 *
 ******************************************************************************/
ULONG CLIENT_GetHTTPServerClientMode(void)
{
    ULONG mode = 1;

#ifdef CLIENT_HTTPSERVER_CLIENT_MODE
    mode = CLIENT_HTTPSERVER_CLIENT_MODE;
#endif

    return mode;
}

/* CQ1728225: Enable HTTP server */
/*******************************************************************************
 *
 *  Function Name : CLIENT_GetHTTPSeverAliasClientConfiguration
 *  Description   : function to get HTTP Server Alias Client configuration for the project
 *
 *  Parameters    : _out_ void *configuration
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
void CLIENT_GetHTTPSeverAliasClientConfiguration(_out_ void *configuration)
{
#ifdef CLIENT_HTTPSERVER_ALIAS_CLIENT_CONFIGURATION
    HTTPSERVER_CLIENT_ALIAS_CONFIGURATION alias_config = CLIENT_HTTPSERVER_ALIAS_CLIENT_CONFIGURATION;
#else
    HTTPSERVER_CLIENT_ALIAS_CONFIGURATION alias_config = {"127.0.0.1", "/NDS/bin/", 80};
#endif

    memcpy((HTTPSERVER_CLIENT_ALIAS_CONFIGURATION *)configuration, &alias_config, sizeof(HTTPSERVER_CLIENT_ALIAS_CONFIGURATION));
}

/*******************************************************************************
*  Function Name        : CLIENT_GetPPCConfigForEngineInitiatedPurchase
*  Description          : Engine will use this PPC configuration value to initiate the purchase for
*                         Silent Purchase feature(EPGENGINE_CONFIG_PDL_IPPV_PURCHASE_WHEN_PLAYABLE).
*
*                         For Silent purchase, Engine will monitor using this PPC
*                         config value and on PPC notification, Engine will initiate
*                         the purchase. For playing back the PDL Asset, EPG will
*                         monitor with the PPC config value which is defined in CLIENT_PPC_CONFIG.
*
*  Parameters           : void* - config params to initiate the purchase.
*  Changes              :
*  Returns              : STATUS
******************************************************************************/
STATUS CLIENT_GetPPCConfigForEngineInitiatedPurchase(void* ppc_for_purchase)
{
    STATUS  status = ERROR;

#ifdef CLIENT_PPC_CONFIG_FOR_ENGINE_INITIATED_PURCHASE
    PPC_CONFIG_FOR_PURCHASE   ppc_params = CLIENT_PPC_CONFIG_FOR_ENGINE_INITIATED_PURCHASE;
#else
    PPC_CONFIG_FOR_PURCHASE   ppc_params = PPC_CONFIG_FOR_PURCHASING_ASSET;
#endif

    if (ppc_for_purchase != NULL)
    {
        status = OK;
        memcpy(ppc_for_purchase, &ppc_params, sizeof(PPC_CONFIG_FOR_PURCHASE));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetPPCConfigForTrailers
 *  Description   : returns the Default PPC Configuration for trailers. The function CLIENT_GetPPCConfigValueType()
 *                  gives the PPC configuration value type whether in seconds or in percentage.
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : OK
 *                  ERROR
 *
/******************************************************************************/
STATUS CLIENT_GetPPCConfigForTrailers(CLIENT_PPCCONFIG_CONTROL *ppc_config)
{
    STATUS  status = ERROR;

#ifdef CLIENT_PPC_CONFIG_FOR_TRAILERS
    CLIENT_PPCCONFIG_CONTROL ppc_config_def = CLIENT_PPC_CONFIG_FOR_TRAILERS;
#elif defined(CLIENT_PPC_CONFIG)
    CLIENT_PPCCONFIG_CONTROL ppc_config_def = CLIENT_PPC_CONFIG;
#else
    ppc_config = NULL;
    CLIENT_PPCCONFIG_CONTROL ppc_config_def = {0};
#endif


    if (ppc_config != NULL)
    {
        memcpy(ppc_config, &ppc_config_def, sizeof(CLIENT_PPCCONFIG_CONTROL));
        status = OK;
    }

    return status;
}

/**********************************************************************
 *  Function Name  : CLIENT_GetCSBResetFrequency
 *
 *  Description       : API to get cumulative spending balance reset frequency.
 *
 *  Parameters       : None
 *
 *  Returns            : USHORT.
 *                   Returns the frequency at which middleware need to do auto reset of CSB.
 *                   Unit of frequency is months & reset will happen on 1st of the month.
 *********************************************************************/
USHORT CLIENT_GetCSBResetFrequency(void)
{
    USHORT reset_frequency = 0;

#ifdef CLIENT_CSB_RESET_FREQUENCY
    reset_frequency = CLIENT_CSB_RESET_FREQUENCY;
#endif
    return reset_frequency;
}

/*******************************************************************************
*  Function Name        : CLIENT_SwitchbackTime
*  Description          : This is for allowing a default value of time to elapse
                          before switching back to the original channel
*  Parameters           : None
*  Returns              : None
******************************************************************************/

ULONG CLIENT_SwitchbackTime(void)
{
    ULONG default_time = 0;
#ifdef CLIENT_SWITCHBACK_TIME
    default_time = CLIENT_SWITCHBACK_TIME;
#endif
    return default_time;
}
/******************************************************************************
*  Function Name : CLIENT_GetBOVTriggerOffset
*  Description      : This function returns the trigger offset that should be set with XTV at the start of
*                         playback of a HEP asset, if it hasn't been marked as reported.
*
*  Parameters      : _out_ ULONG *trigger_offset - Value of the trigger offset.
*
*  Returns           : OK if the macro is defined; ERROR otherwise.
*
******************************************************************************/
STATUS CLIENT_GetBOVTriggerOffset(_out_ ULONG *trigger_offset)
{
    STATUS status = ERROR;

#ifdef CLIENT_BOV_TRIGGER_OFFSET
    *trigger_offset = CLIENT_BOV_TRIGGER_OFFSET;
    status = OK;
#endif
    return status;
}

/******************************************************************************
*  Function Name : CLIENT_GetTimerDelayForReadingCatalogProperty
*  Description      : This function returns the time for which Engine has to wait after sending the view
*                         report to read the catalog property.
*
*  Parameters      : _out_ ULONG *catalog_read_delay - Delay between reading the view report property.
*
*  Returns           : OK if the macro is defined; ERROR otherwise.
*
******************************************************************************/
STATUS CLIENT_GetTimerDelayForReadingCatalogProperty(_out_ ULONG *catalog_read_delay)
{
    STATUS status = ERROR;

#ifdef CLIENT_BOV_HEP_RESPONSE_TIMEOUT
    *catalog_read_delay = CLIENT_BOV_HEP_RESPONSE_TIMEOUT;
    status = OK;
#endif
    return status;
}

/******************************************************************************
*  Function Name : CLIENT_GetParentalRatingForAdultContent
*  Description      : This function returns the parental rating associated with adult content.
*
*  Parameters      : _out_ UBYTE *parental_rating - Adult content rating.
*
*  Returns           : OK if the macro is defined; ERROR otherwise.
*
******************************************************************************/
STATUS CLIENT_GetParentalRatingForAdultContent(_out_ UBYTE *parental_rating)
{
    STATUS status = ERROR;
    *parental_rating = 0xD; /* By default, the value is 13 */

#ifdef CLIENT_ADULT_CONTENT_RATING
    *parental_rating = CLIENT_ADULT_CONTENT_RATING;
    status = OK;
#endif
    return status;
}

/*******************************************************************************
*  Function Name : CLIENT_GetDVBAlternateCharacterConfig
*  Description   : Some broadcasters like ISDB-Tb used a reserved dvb prefix 0x0E
*                  to denote that the string is to be treated as a character set,
*                  currently only ASCII is supported. The CLIENT_DVB_ALTERNATE_CHARACTER_CONFIG
*                  specifies the configurations for the prefix 0x0E.
*  Parameters    : dvb_prefix - the alternate character configurations*
*  Returns       : OK if alternate config is defined in the client
******************************************************************************/
STATUS CLIENT_GetDVBAlternateCharacterConfig(UBYTE original_dvb_prefix,UBYTE* alternate_dvb_prefix,UBYTE* bytes_to_skip)
{
   STATUS status = ERROR;
#ifdef CLIENT_DVB_ALTERNATE_CHARACTER_CONFIG
    ULONG size = 0;
    ULONG count = 0;
    DVB_PREFIX_ALTERNATE_CONFIG client_dvb_prefix[] = {CLIENT_DVB_ALTERNATE_CHARACTER_CONFIG};
    size = sizeof(client_dvb_prefix)/sizeof(DVB_PREFIX_ALTERNATE_CONFIG);
    for (count = 0; count < size; count++)
    {
        if (client_dvb_prefix[count].original_dvb_prefix == original_dvb_prefix )
        {
            *alternate_dvb_prefix = client_dvb_prefix[count].alternate_dvb_prefix;
            *bytes_to_skip = client_dvb_prefix[count].bytes_to_skip;
            status = OK;
            break;
        }
    }
#endif
    return status;
}

/*******************************************************************************
*  Function Name : CLIENT_GetLVPUpdateInterval
*  Description   : Function to get the LVP update interval level
*
*  Parameters    : USHORT playback_type - Information related to the playback type
*
*  Returns       : ULONG interval duration
*
******************************************************************************/
ULONG CLIENT_GetLVPUpdateInterval(_in_ USHORT playback_type)
{
#ifdef CLIENT_LVP_UPDATE_CONFIG_LIST
    USHORT list_index = 0;
    USHORT size = 0;
#endif
    ULONG interval = 0;

#ifdef CLIENT_LVP_UPDATE_CONFIG_LIST

    CLIENT_LVP_CONFIG lvp_config[] = CLIENT_LVP_UPDATE_CONFIG_LIST;

    if(lvp_config != NULL)
    {
        size = sizeof(lvp_config) / sizeof(CLIENT_LVP_CONFIG);

        for (list_index =0;list_index < size ;list_index++)
        {
         if (lvp_config[list_index].playback_type == PLAYBACK_TYPE_LOCAL &&
                      playback_type == ORIGIN_TYPE_LOCAL)
         {
             interval = lvp_config[list_index].time_inteval;
             break;
         }
         else if(lvp_config[list_index].playback_type == PLAYBACK_TYPE_HOME_NETWORK &&
                      playback_type == ORIGIN_TYPE_HOME_NETWORK)
         {
             interval = lvp_config[list_index].time_inteval;
             break;
         }
         else if(lvp_config[list_index].playback_type == PLAYBACK_TYPE_REMOTE_NETWORK &&
                      playback_type == ORIGIN_TYPE_REMOTE_NETWORK)
         {
             interval = lvp_config[list_index].time_inteval;
             break;
         }
       }
    }

#endif

    return interval;
}
/******************************************************************************
*  Function Name : CLIENT_IsKeyMappingEnabled
*  Description      : indicates if key mapping is needed
*
*  Parameters      : none
*
*  Returns           : returns TRUE if CLIENT_KEY_MAPPING_TABLE defined else FALSE
*
******************************************************************************/
BOOLEAN CLIENT_IsKeyMappingEnabled(void)
{
#ifdef CLIENT_KEY_MAPPING_TABLE
    return TRUE;
#else
    return FALSE;
#endif
}

/******************************************************************************
*  Function Name : CLIENT_GetMappedKeyEvent
*  Description      : given a key event, this function returns the mapped event for
*                       if defined for a project.
*
*  Parameters      : _in_ ULONG event - key event recieved in appmgr
*
*  Returns           : returns the mapped event from client config CLIENT_KEY_MAPPING_TABLE if defined
*                      or returns the input event.
*
******************************************************************************/
ULONG CLIENT_GetMappedKeyEvent(_in_ ULONG event)
{
    ULONG mapped_event = event;
#ifdef CLIENT_KEY_MAPPING_TABLE
    USHORT indx = 0;
    USHORT num_key = sizeof (f_key_table)/sizeof(KEY_MAPPING);
    for(indx =0; indx < num_key;indx++)
    {
        if(f_key_table[indx].actual_key == event)
        {
            mapped_event = f_key_table[indx].mapped_key;
            break;
        }
    }
#endif
    return mapped_event;
}

/******************************************************************************
*  Function Name : CLIENT_GetRestartPlayLatency
*  Description      : Indicates the latency between Broadcast Start time and Restart playback
*                     of the Present/Current event.
*
*  Parameters       : none
*
*  Returns          : returns the Restart latency in Seconds
*
******************************************************************************/
USHORT CLIENT_GetRestartPlayLatency(void)
{
    USHORT restart_latency = 120;   /* Default Value is 2 mins */

#ifdef CLIENT_RESTART_PLAYBACK_LATENCY
        restart_latency = CLIENT_RESTART_PLAYBACK_LATENCY;
#endif
        return restart_latency;
}

#ifdef FEATURE_SECURE_NVRAM_CLEAR
/******************************************************************************
*  Function Name : CLIENT_GetNumOfKeysforSecureNVRAMClear
*  Description      : Indicates the number of keys configured for clearing NVRAM
*
*  Parameters       : num_of_keys
*
*  Returns          : returns status
*
******************************************************************************/
STATUS CLIENT_GetNumOfKeysforSecureNVRAMClear(UBYTE *num_of_keys)
{
    STATUS status = ERROR;
    if (num_of_keys != NULL)
    {
#ifdef CLIENT_NUM_OF_KEYS_FOR_SECURE_NVRAM_CLEAR
        *num_of_keys = CLIENT_NUM_OF_KEYS_FOR_SECURE_NVRAM_CLEAR;
#else
        *num_of_keys = 0;
#endif
        status = OK;
    }

    return status;
}

/******************************************************************************
*  Function Name : CLIENT_GetSecureNVRAMClearKeyInfo
*  Description      : Indicates the keys used for clearing NVRAM
*
*  Parameters       : none
*
*  Returns          : returns status
*
******************************************************************************/
ULONG* CLIENT_GetSecureNVRAMClearKeyInfo(void)
{
    static ULONG *key_info = NULL;
#ifdef CLIENT_SECURE_NVRAM_CLEAR_KEYS
    key_info = f_secure_nvram_clear_key_info;
#endif
    return key_info;
}

/******************************************************************************
*  Function Name : CLIENT_GetLEDInfoforSecureNVRAMClear
*  Description      : Indicates the LEDs used while clearing NVRAM
*
*  Parameters       : num_of_leds, led_info
*
*  Returns          : returns status
*
******************************************************************************/
STATUS CLIENT_GetLEDInfoforSecureNVRAMClear(UBYTE *num_of_leds, UBYTE **led_info)
{
    STATUS status = ERROR;
#ifdef CLIENT_SECURE_NVRAM_CLEAR_LED_INFO
    *led_info = f_secure_nvram_clear_led_info;
    *num_of_leds = (sizeof(f_secure_nvram_clear_led_info)/sizeof(UBYTE));
    status = OK;
#endif
    return status;
}

/******************************************************************************
*  Function Name : CLIENT_GetSecureNVRAMClearKeyWaitTime
*  Description      : Indicates the wait time between successive keys for
*                     secure NVRAM clear
*
*  Parameters       : num_of_leds, led_info
*
*  Returns          : returns status
*
******************************************************************************/
UBYTE CLIENT_GetSecureNVRAMClearKeyWaitTime(void)
{
    UBYTE delay = 0;

#ifdef CLIENT_SECURE_NVRAM_CLEAR_KEY_WAIT_TIME
    delay = CLIENT_SECURE_NVRAM_CLEAR_KEY_WAIT_TIME;
#endif

    return delay;
}

#endif /* FEATURE_SECURE_NVRAM_CLEAR */
/*******************************************************************************
*  Function Name        : CLIENT_IsClientCustomOSDLanguageSupport
*  Description          : AppEngine will use this interface to check whether client
*                         has supported the custom osd language for MENU or not.
*                         if CLIENT_CUSTOMOSD_LANGUAGE_SUPPORT is true
*                         then feature has supported & return TRUE else FALSE.
*  Parameters           : None
*  Changes              :
*  Returns              : BOOLEAN
******************************************************************************/
BOOLEAN CLIENT_IsClientCustomOSDLanguageSupport ( void )
{
    BOOLEAN IsCustomOSD = FALSE;
#ifdef CLIENT_CUSTOMOSD_LANGUAGE_SUPPORT
    IsCustomOSD = CLIENT_CUSTOMOSD_LANGUAGE_SUPPORT;
#endif
    return IsCustomOSD;
}
/******************************************************************************
*  Function Name : CLIENT_GetMosaicAudioSelectionType
*  Description      :This function gives the audio selection type
*                       if defined for a project.
*
*  Parameters      : _out_ void *type
*
*  Returns         : returns OK if CLIENT_MOSAIC_AUDIO_SELECTION_TYPE defined else ERROR
*
******************************************************************************/
STATUS CLIENT_GetMosaicAudioSelectionType(_out_ void *type)
{
   STATUS status = ERROR;

#ifdef CLIENT_MOSAIC_AUDIO_SELECTION_TYPE
      *((MOSIAC_AUDIO_SELECTION_TYPE *)type) = CLIENT_MOSAIC_AUDIO_SELECTION_TYPE;
      status = OK;
#endif

   return status;
}

/******************************************************************************
*  Function Name : CLIENT_GetMosaicNavigationDirection
*  Description      : This function returns the direction type (ex: INCREMENT) for
*                       a given direction (ex:DIR_UP).At the moment only INCREMENT for
*                       RIGHT direction and DECREMENT for LEFT direction is supported.
*
*  Parameters      : _in_ USHORT direction,_out_ void *type
*
*  Returns           : returns OK if we are able to get the direction type
*                      for the given direction else ERROR.
*
******************************************************************************/
STATUS CLIENT_GetMosaicNavigationDirection(_in_ USHORT direction,_out_ void *type)
{
   STATUS status = ERROR;
#ifdef CLIENT_MOSAIC_NAVIGATION_DIRECTION

   USHORT size = 0;
   USHORT list_index = 0;
   MOSAIC_NAVIGATION mosaic_navigation[]= CLIENT_MOSAIC_NAVIGATION_DIRECTION;

   size = sizeof(mosaic_navigation) / sizeof(MOSAIC_NAVIGATION);

   for(list_index = 0; list_index <size; list_index++)
   {
         if (mosaic_navigation[list_index].direction == direction)
         {
             *((MOSIAC_DIRECTION_TYPE *)type) = mosaic_navigation[list_index].type;
             status = OK;
             break;
         }
   }
   #endif

   return status;
}

/******************************************************************************
*  Function Name : CLIENT_PreTuneConfigurationTime
*  Description   : The pretune time to be configured in milliseconds.
*  Parameters    : None
*  Returns       : the pretune configuration time.
******************************************************************************/
ULONG CLIENT_PreTuneConfigurationTime(void)
{
    ULONG preptime = 3*60*1000;
#ifdef CLIENT_PRETUNE_TIME
    preptime = CLIENT_PRETUNE_TIME;
#endif
    return preptime;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetPassiveStandbyMode
 *  Description   : Returns project specific passive standby mode.
 *
 *  Parameters    : None
 *  Returns       : OPERATING_MODES
 *                  Default value is SHUTDOWN_MODE
 *
 ******************************************************************************/
OPERATING_MODES CLIENT_GetPassiveStandbyMode(void)
{
    OPERATING_MODES mode = SHUTDOWN_MODE;
#ifdef CLIENT_PASSIVE_STANDBY_MODE
    mode = CLIENT_PASSIVE_STANDBY_MODE;
#endif
    return mode;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetStandbyJobListOnLongKeyPress
 *  Description   : .
 *
 *  Parameters    : ULONG **maintenance_jobs
 *                  UBYTE *num_jobs
 *
 *  Returns       : OK - if client list is available
 *                  ERROR - in other case.
 *
 ******************************************************************************/
STATUS CLIENT_GetStandbyJobListOnLongKeyPress(_out_ ULONG **maintenance_jobs, _out_ UBYTE *num_jobs)
{
    STATUS status = ERROR;

#ifdef CLIENT_STANDBY_JOBS_ON_LONG_KEY_PRESS
#if !defined CLIENT_PASSIVE_STANDBY_MODE
#error "CLIENT_PASSIVE_STANDBY_MODE should be defined as PASSIVE_STANDBY_MODE"
#endif
     static ULONG job_list[] = CLIENT_STANDBY_JOBS_ON_LONG_KEY_PRESS;
     if ((NULL != maintenance_jobs) && (NULL != num_jobs))
     {
        *maintenance_jobs = job_list;
        *num_jobs = NELEMENTS(job_list);
        status = OK;
     }
#endif

    return status;
}
/*******************************************************************************
*  Function Name  : CLIENT_GetBouquetIDFromCountryCode
*  Description    : This function shall return the default bouquet id
*                         for the country code inputted.
*  Parameters     : _in_ country_code  , _out_ *bouquet_id
*  Changes        :
*  Returns        : USHORT status
******************************************************************************/
STATUS CLIENT_GetBouquetIDFromCountryCode(_in_ COUNTRY_CODE country_code, _out_ USHORT *bouquet_id)
{
    STATUS status = ERROR;
#ifdef CLIENT_COUNTRY_TO_BOUQUETID_MAPPING
    COUNTRY_TO_BOUQUETID_MAPPING *country_bouquet_mapper;
    UBYTE counter =0;
    UBYTE num_of_countries =0;

    GetCountryBouquetIDMapper(&country_bouquet_mapper, &num_of_countries);

    if (bouquet_id != NULL)
    {
        for(counter=0; counter < num_of_countries; counter++)
        {
            if(memcmp((const void *)&country_code,(const void *)&country_bouquet_mapper[counter].country_code_val,sizeof(COUNTRY_CODE))==0)
            {
                /* match found */
                *bouquet_id = country_bouquet_mapper[counter].bouquet_id;
                status = OK;
                break;
            }
        }
    }
#endif
    return status;
}

/*******************************************************************************
*  Function Name  : CLIENT_GetCountryCodeFromBouquetID
*  Description    : This function shall return the country_code
*                         for the bouquet id  inputted.
*  Parameters     : _in_ bouquet_id  , _out_ *country_code
*  Changes        :
*  Returns        : USHORT status
******************************************************************************/
STATUS CLIENT_GetCountryCodeFromBouquetID(_in_ USHORT bouquet_id,_out_ COUNTRY_CODE *country_code)
{
    STATUS status = ERROR;
#ifdef CLIENT_COUNTRY_TO_BOUQUETID_MAPPING
    COUNTRY_TO_BOUQUETID_MAPPING *country_bouquet_mapper;
    UBYTE counter = 0;
    UBYTE num_of_countries = 0;

    GetCountryBouquetIDMapper(&country_bouquet_mapper, &num_of_countries );

    if (country_code != NULL)
    {
        for(counter=0; counter < num_of_countries; counter++)
        {
            if(bouquet_id == country_bouquet_mapper[counter].bouquet_id)
            {
                *country_code = country_bouquet_mapper[counter].country_code_val;
                status = OK;
                break;
            }
        }
    }
#endif
    return status;
}

/*******************************************************************************
*  Function Name  : CLIENT_GetCountryBouquetIDMapper
*  Description    : This function shall return the country_bouquet_mapper
*                         & num_of_bouquet_mapping_index.
*  Parameters     : _out_ *country_bouquet_mapper  , _out_ *num_of_bouquet_mapping_index
*  Changes        :
*  Returns        : void
*******************************************************************************/
#ifdef CLIENT_COUNTRY_TO_BOUQUETID_MAPPING
static void GetCountryBouquetIDMapper(COUNTRY_TO_BOUQUETID_MAPPING **country_bouquet_mapper, UBYTE *num_of_bouquet_mapping_index )
{
#ifdef FEATURE_UNIFIED_PROFILE_SUPPORT
    USHORT installation_mode = INVALID_MODE;

    APIGetInstallationMode(&installation_mode);

    if ( IPMC_OTT_MODE == installation_mode )
    {
        *country_bouquet_mapper = f_country_bouquet_mapper_ipmc;
        *num_of_bouquet_mapping_index = sizeof(f_country_bouquet_mapper_ipmc)/sizeof(COUNTRY_TO_BOUQUETID_MAPPING);
    }
    else
#endif/*FEATURE_UNIFIED_PROFILE_SUPPORT*/
    {
        *country_bouquet_mapper = f_country_bouquet_mapper;
        *num_of_bouquet_mapping_index = sizeof(f_country_bouquet_mapper)/sizeof(COUNTRY_TO_BOUQUETID_MAPPING);
    }
}
#endif/*CLIENT_COUNTRY_TO_BOUQUETID_MAPPING*/

/*******************************************************************************
 *
 *  Function Name   : IsFPDisplayTimeOnBootup
 *  Description     : if Returns OK, on bootup current time need to displayed in LED Front Panel
 *                    otherwise won't be shown
 *
 *  Parameters  :is_fp_display_time_on_bootup
 *  Changes     :is_fp_display_time_on_bootup
 *  Returns     :  return OK,on bootup current time need to displayed in LED Front Panel
                                otherwise current time won't be shown
 *
 ******************************************************************************/
#ifdef FEATURE_OPEN_APP_SUPPORT
static STATUS IsFPDisplayTimeOnBootup ( char *file_name, BOOLEAN *is_fp_display_time_on_bootup )
{
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    if (f_client_cfg_default_is_fp_display_time_on_bootup == CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_BOOLEAN)
    {
        /* Open the client.cfg file */
        ret_val = OpenClientcfgFile(file_name, &file_handle);
        if(OK == ret_val)
        {
            /* Read the Card Bouquet ID */
            if(SYSTEMCONFIG_GetBooleanValue(file_handle,
                    "DEFAULT_FRONTPANEL_CONFIGURATION",
                    "CLIENT_FRONTPANEL_DISPLAY_BOOTUP_TIME_ON_TDT",
                    (bool *)&f_client_cfg_default_is_fp_display_time_on_bootup)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                EPGE_DBG((" [%s] [%d] => #### Error #### unable to read CLIENT_FRONTPANEL_DISPLAY_BOOTUP_TIME_ON_TDT from the config file \n\n",__FUNCTION__,__LINE__));
                f_client_cfg_default_is_fp_display_time_on_bootup = CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_BOOLEAN;
                ret_val = ERROR;
            }
        }
    }

    if (OK == ret_val)
    {
        *is_fp_display_time_on_bootup = (BOOLEAN)f_client_cfg_default_is_fp_display_time_on_bootup;
    }

    return ret_val;
}
#endif

/*******************************************************************************
*  Function Name        : CLIENT_IsThirdPartyIAppsBlocked
*  Description          : AppEngine will use this interface to check whether client
*                         has supported the3rd party iapps to be bloced .
*                         if CLIENT_BLOCK_THIRD_PARTY_IAPPS is true
*                         then feature has supported & return TRUE else FALSE.
*  Parameters           : None
*  Changes              :
*  Returns              : BOOLEAN
******************************************************************************/

BOOLEAN CLIENT_AreThirdPartyIAppsBlocked(void)
{
    BOOLEAN enabled = FALSE;
#ifdef CLIENT_BLOCK_THIRD_PARTY_IAPPS
    enabled = CLIENT_BLOCK_THIRD_PARTY_IAPPS;
#endif
    return enabled;
}

/*******************************************************************************
 *
 *  Function Name  : CLIENT_IsExpiredOppvEntriesSupported
 *  Description    : To get the OPPV entries and disallow past entires,It will support expired entries.
 *
 *  Parameters     :None
 *  Returns        :   BOOLEAN
 *
 ******************************************************************************/
BOOLEAN CLIENT_IsExpiredOppvEntriesSupported(void)
{
    BOOLEAN is_expired_entries_supported = TRUE;
#ifdef CLIENT_EXPIRED_OPPV_ENTRIES_SUPPORTED
    is_expired_entries_supported = CLIENT_EXPIRED_OPPV_ENTRIES_SUPPORTED;
#endif
    return is_expired_entries_supported;
}

/***********************************************************************************
 *
 *  Function Name  : CLIENT_GetPersonalAreaForSkipChannelByCardBit
 *  Description       : To get the Personal Area on Card for storing Skip Channel Info
 *
 *  Parameters       :OUT UBYTE : *card_personal_area: Area Block on Card For storing Skip Channel Info
 *               : Ex: It can be CARD_PERSONAL_AREA_A, CARD_PERSONAL_AREA_B etc as specified by Client
 *  Returns            :  STATUS  : OK if a personal area is reserved for Skip Channel on the card
 *                              : ERROR otherwise
 *
 ***********************************************************************************/
STATUS CLIENT_GetPersonalAreaForSkipChannelByCardBit(_out_ UBYTE *card_personal_area)
{
    STATUS status = ERROR;

#ifdef CLIENT_PERSONAL_AREA_ON_CARD_FOR_SKIP_CHANNEL
    *card_personal_area = CLIENT_PERSONAL_AREA_ON_CARD_FOR_SKIP_CHANNEL;
    status = OK;
#endif

    return status;
}


/*******************************************************************************
 *
 *  Function Name : CLIENT_IsCMDCRegionIDFromUPM
 *  Description   : Returns TRUE if the CMDC Region ID is fetched from UPM; FALSE otherwise.
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : BOOLEAN is_cmdc_region_id_from_upm
 *
 ******************************************************************************/
BOOLEAN CLIENT_IsCMDCRegionIDFromUPM(void)
{
    BOOLEAN is_cmdc_region_id_from_upm = FALSE;

#ifdef CLIENT_CMDC_REGION_ID_FROM_UPM
    is_cmdc_region_id_from_upm = CLIENT_CMDC_REGION_ID_FROM_UPM;
#endif

    return is_cmdc_region_id_from_upm;
}

/*******************************************************************************
*  Function Name  : CLIENT_GetDefaultSubBouquetID
*  Description    : This function shall return the default sub_bouquet_id
*
*  Parameters     : _in_out_ *sub_bouquet_id
*  Changes        :
*  Returns        : STATUS status - Error/OK
******************************************************************************/
STATUS CLIENT_GetDefaultSubBouquetID(UBYTE *sub_bouquet_id)
{
    STATUS status = ERROR;

#ifdef CLIENT_DEFAULT_SUB_BOUQUET_ID
    *sub_bouquet_id = CLIENT_DEFAULT_SUB_BOUQUET_ID;
    status = OK;
#endif

    return status;
}

/*******************************************************************************
*  Function Name  : CLIENT_GetSTBIdPrefixValue
*  Description    : This function shall return the STB ID prefix value if any
*
*  Parameters     : _in_out_ *stb_id_prefix
*  Changes        :
*  Returns        : STATUS status - Error/OK
******************************************************************************/
STATUS CLIENT_GetSTBIdPrefixValue(UBYTE *stb_id_prefix)
{
    STATUS status = ERROR;

#ifdef CLIENT_STBID_PREFIX_VALUE

    memcpy(stb_id_prefix,CLIENT_STBID_PREFIX_VALUE,CLIENT_STBID_MAX_PREFIX_VALUE);
    stb_id_prefix[CLIENT_STBID_MAX_PREFIX_VALUE] = '\0';
    status = OK;
#endif

    return status;
}


/*******************************************************************************
*  Function Name  : CLIENT_GetChipCheckDigitValue
*  Description    : This function shall return whether check digit is used or not
*
*  Parameters     : void
*  Changes        :
*  Returns        : BOOLEAN whether check digit enabled or not
******************************************************************************/
BOOLEAN CLIENT_GetChipCheckDigitIsEnabled(void)
{
    BOOLEAN enabled = FALSE;

#ifdef CLIENT_CHIPID_CHECKDIGIT_ENABLED
     enabled = CLIENT_CHIPID_CHECKDIGIT_ENABLED;
#endif

    return enabled;
}



/*******************************************************************************
*  Function Name  : CLIENT_GetCAServiceIDForHostSelection
*  Description    : This function shall return the ca service id for host selection
*
*  Parameters     : _in_out_ *ca_service_id
*  Changes        :
*  Returns        : STATUS status - Error/OK
******************************************************************************/
STATUS CLIENT_GetCAServiceIDForHostSelection(_out_ USHORT *ca_service_id)
{
    STATUS status = ERROR;

#ifdef CLIENT_CA_SERVICE_ID_FOR_HOST_SELECTION
    *ca_service_id = CLIENT_CA_SERVICE_ID_FOR_HOST_SELECTION;
    status = OK;
#endif

    return status;
}

/*******************************************************************************
*  Function Name  : CLIENT_GetCMDCHostHeader
*  Description    : This function shall return CMDC Host header for given index.
*                        All the required host headers shall be given here, default host header
*                        being at 0th index.
*
*                        CLIENT_MAX_CMDC_HOST_HEADERS must be defined along with CLIENT_CMDC_HOST_HEADERS.
*  Parameters     : _in_ index
*                          _out_ host_name - CMDC Host header
*  Changes      :
*  Returns        : STATUS status - Error/OK
******************************************************************************/
STATUS CLIENT_GetCMDCHostHeader(_out_ UBYTE **host_name, _in_ UBYTE index)
{
    STATUS status = ERROR;

#if (defined CLIENT_CMDC_HOST_HEADERS && defined CLIENT_MAX_CMDC_HOST_HEADERS)
    static const UBYTE* client_cmdc_host[] = CLIENT_CMDC_HOST_HEADERS;

    if (index < CLIENT_MAX_CMDC_HOST_HEADERS)
    {
        *host_name = (UBYTE *)client_cmdc_host[index];
        status = OK;
    }
#endif

    return status;
}

/*******************************************************************************
*  Function Name  : CLIENT_GetHEPHostHeader
*  Description    : This function shall return HEP Host header.
*                        Default host header would be configured in CASM.
*
*  Parameters     : _out_ host_hdr - HEP Host header
*  Changes      :
*  Returns        : STATUS status - Error/OK
******************************************************************************/
STATUS CLIENT_GetHEPHostHeader(_out_ UBYTE **host_hdr)
{
    STATUS status = ERROR;

#ifdef CLIENT_HEP_HOST_HEADER
    static const UBYTE* client_hep_host = CLIENT_HEP_HOST_HEADER;

    *host_hdr = CLIENT_HEP_HOST_HEADER;
    status = OK;
#endif

    return status;
}

/*******************************************************************************
 *  Function Name: CLIENT_GetTSScanValidationTables
 *  Description     : This function gives the tables which are required to be validated for  ts
 *                        while doing scan for a particular frontend. If more than one table need to be validated then
 *                        the tables has to be ORed.
 *                        e.g. #define CLIENT_TS_SCAN_VALIDATE_TABLES  {NETWORK_TYPE_IP,STEP_SCAN_SELECT_TABLE_NIT}
 *
 *  Parameters    : _in_ network_info_type for which network type
 *                       _out_ validation tables on which TS has to be validated
 *
 *  Returns         : Return the Status
 *
 ******************************************************************************/
STATUS CLIENT_GetTSScanValidationTables (_in_ NETWORK_TYPE network_info_type , _out_ USHORT* tables)
{
    STATUS status = ERROR;

#ifdef CLIENT_TS_SCAN_VALIDATE_TABLES
    USHORT count = 0;

    if (NULL != tables)
    {
        for (count = 0; count < (sizeof(f_client_ts_scan_validation_tables)/sizeof(NETWORK_SCAN_VALIDATION_TABLES)); count++)
        {
            if(f_client_ts_scan_validation_tables[count].network_info_type == network_info_type)
            {
                *tables = f_client_ts_scan_validation_tables[count].validation_tables;
                status = OK;
                break;
            }
        }
    }
#endif /* CLIENT_TS_SCAN_VALIDATE_TABLES */

    return status;
}

/*******************************************************************************
*  Function Name : CLIENT_GetPAITProfileID
*  Description   :  Gets the pait profile ID. The default value of the pait
*                   profile is 0xF2. If multiple profiles are required than client macro should
*                   reflect the pait profile to be used by appstore module for version validation.
*                   The pait version using profile ID should be configured in NIT linkage descriptor.
*  Parameters     : _in_ index
*                          _out_ paitProfileID - Pait profile ID to used by appstore for pait version validation.
*  Changes      :
*  Returns        : STATUS status - Error/OK
******************************************************************************/
STATUS CLIENT_GetPAITProfileID(_out_ UBYTE *paitProfileID )
{
    STATUS status = ERROR;
#ifdef CLIENT_PAIT_PROFILE_ID
    *paitProfileID = CLIENT_PAIT_PROFILE_ID;
    status = OK;
#endif
    return status;
}

/***********************************************************************************************
*  Function Name  : CLIENT_GetDefaultConnectionManagerConfig
*  Description    : Returns the default retries and timeout values for connection manager server
*
*  Parameters     : CONNECTION_MANAGER_CONFIG* connManager_config
*  Changes        :
*  Returns        : STATUS
***********************************************************************************************/
STATUS CLIENT_GetDefaultConnectionManagerConfig(CONNECTION_MANAGER_CONFIG* connManager_config)
{
    STATUS status = ERROR;

#ifdef CLIENT_DEFAULT_CONNECTION_MANAGER_CONFIG
    CONNECTION_MANAGER_CONFIG def_connManager_conf = CLIENT_DEFAULT_CONNECTION_MANAGER_CONFIG;
    if(connManager_config != NULL)
    {
        *connManager_config = def_connManager_conf;
        status = OK;
    }
#endif

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_AreUserRestrictionsManagedByMW
 *  Description   : Returns TRUE if User Restriction Managed By Midleware.
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : BOOLEAN are_user_restriction_managed_by_mw
 *
 ******************************************************************************/
BOOLEAN CLIENT_AreUserRestrictionsManagedByMW(void)
{
    BOOLEAN are_user_restriction_managed_by_mw = FALSE;

#ifdef CLIENT_ARE_USER_RESTRICTION_MANAGED_BY_MW
    are_user_restriction_managed_by_mw = CLIENT_ARE_USER_RESTRICTION_MANAGED_BY_MW;
#endif

    return are_user_restriction_managed_by_mw;
}

/*******************************************************************************
 *  Function Name   : CLIENT_GetSENotificationTimeoutValueAlgorithmId
 *  Description     : API to get the SE Notification timeout value  algorithm id
 *
 *  Parameters      : None
 *
 *  Returns         : USHORT - Algorithm ID
 ******************************************************************************/
UBYTE CLIENT_GetSENotificationAlgorithmId(void)
{
    UBYTE algo_id = SE_NOTIFICATION_ALGO_1;
#ifdef CLIENT_SE_NOTIFICATION_ALOGORITHM
    algo_id = CLIENT_SE_NOTIFICATION_ALOGORITHM;
#endif
    return algo_id;
}
/*******************************************************************************
 *  Function Name   : CLIENT_NotiyLowBalanceThresholdState
 *  Description     : API to Send the threshold state notification Whenever a new listener is registered in the following scenarios as per TATASKY
 *                 In crtical threshold ,when the box enters standy and exits standby,low balance OSD notification to be shown
 *              In critical Threshold ,when an interactive application is launched and on exit , low balance OSD notification to be shown.
 *
 *  Parameters      : None
 *
 *  Returns         : BOOLEAN
 ******************************************************************************/
BOOLEAN CLIENT_NotiyLowBalanceThresholdState(void)
{
    UBYTE notify_low_balance_state = FALSE;
#ifdef CLIENT_NOTIFY_LOW_BALANCE_THRESHOLD_STATE
    notify_low_balance_state = CLIENT_NOTIFY_LOW_BALANCE_THRESHOLD_STATE;
#endif
    return notify_low_balance_state;
}

/*******************************************************************************
 *  Function Name   : CLIENT_HandleAccountDeactivationOnLowBalanceOPPVExpiry
 *  Description     : API to Send the Account Deactivation On low balance OPPV Expiry state to Enable transition from OSD4 to OSD6.
 *
 *  Parameters      : None
 *
 *  Returns         : BOOLEAN
 ******************************************************************************/
BOOLEAN CLIENT_HandleAccountDeactivationOnLowBalanceOPPVExpiry(void)
{
    UBYTE deactivate = FALSE;
#ifdef CLIENT_HANDLE_ACCOUNT_DEACTIVATION_ON_LOW_BALANCE_OPPV_EXPIRY
    deactivate = CLIENT_HANDLE_ACCOUNT_DEACTIVATION_ON_LOW_BALANCE_OPPV_EXPIRY;
#endif
    return deactivate;
}

/*******************************************************************************
 *  Function Name   : CLIENT_GetLocalTimeOffsetForLowBalanceEnabler
 *  Description     : API to get the the local time offset to be used for low balance.
 *
 *  Parameters      : None
 *
 *  Returns         : ULONG
 ******************************************************************************/
ULONG CLIENT_GetLocalTimeOffsetForLowBalanceEnabler(void)
{
    ULONG tot = 0;
#ifdef CLIENT_LOCAL_TIME_OFFSET_FOR_LOW_BALANCE_ENABLER
    tot = CLIENT_LOCAL_TIME_OFFSET_FOR_LOW_BALANCE_ENABLER;
#endif
    return tot;
}

/*******************************************************************************************************
*
*  Function Name : CLIENT_IsRemotePDLDeletionHandledInternallyInEngine
*  Description   : Returns the Boolean value TRUE if the remote PDL deletion is handled by MW/Engine
*                  and FALSE if it is handled by Application. If PDL event booking from Companion Devices
*                  is supported, we shall not set the macro used to TRUE as in that case the remote
*                  deletion of PDL events might be handled by EPG and NOT by engine/middleware.
*
*  Parameters    :
*  Changes       :
*  Returns       : BOOLEAN
*
********************************************************************************************************/
BOOLEAN CLIENT_IsRemotePDLDeletionHandledInternallyInEngine(void)
{
    BOOLEAN is_handled_by_engine = FALSE;
#ifdef CLIENT_HANDLE_REMOTE_PDL_DELETION_IN_ENGINE
    is_handled_by_engine = CLIENT_HANDLE_REMOTE_PDL_DELETION_IN_ENGINE;
#endif
    return is_handled_by_engine;
}

STATUS CLIENT_GetCatalogIdCardConfig(_out_ CATALOG_ID_CARD_CONFIG *catalog_id_config)
{
    STATUS status = ERROR;

#ifdef CLIENT_DEFAULT_CATALOG_ID_CARD_CONFIG
    CATALOG_ID_CARD_CONFIG def_catalog_id_config = CLIENT_DEFAULT_CATALOG_ID_CARD_CONFIG;
    if(catalog_id_config != NULL)
    {
        *catalog_id_config = def_catalog_id_config;
        status = OK;
    }
#endif
    return status;
}


/*****************************************************************************
*
* Function Name :   CLIENT_GetPrivateEPGInfoBitMask
* Description   :   Get EPG info bit mask for corresponding mask ID
*                   Eg: For killing xconnection on FCZ context for PPV service define
*                   mask ID ALLOW_NO_BACKGROUND_DECODE_MASK_ID and mask (SDT reserved bits of EPG info desc) as below
*                   #define CLIENT_PRIV_EPG_INFO_BITS_MASK_LIST {{ALLOW_NO_BACKGROUND_DECODE_MASK_ID, 0x80}}
*
* Parameters    :   IN  : info bit
*                   OUT : mask
*
* Returns       :   STATUS -  OK if mask is found, ERROR if no mask found
*
*****************************************************************************/
STATUS CLIENT_GetPrivateEPGInfoBitMask(_in_ PRIV_EPG_INFO_BITS_MASK_ID mask_id, _out_ UBYTE *mask)
{
    STATUS status = ERROR;
#ifdef CLIENT_PRIV_EPG_INFO_BITS_MASK_LIST
    UBYTE size = 0;
    UBYTE list_index = 0;
    CLIENT_PRIV_EPG_INFO_BITS_MASK epg_info[] = CLIENT_PRIV_EPG_INFO_BITS_MASK_LIST;

    if(epg_info != NULL)
    {
        size = sizeof(epg_info) / sizeof(CLIENT_PRIV_EPG_INFO_BITS_MASK);

        for (list_index = 0; list_index < size; list_index++)
        {
            if (epg_info[list_index].mask_id == mask_id)
            {
                *mask = epg_info[list_index].mask;
                status = OK;
                break;
            }
       }
    }
#endif
    return status;
}


/********************************************************************************************************************************
*
*  Function Name : CLIENT_SetSCGWServerInfoOnBoot
*  Description   : Returns the Boolean value TRUE if the secure gateway address & port number is to be applied from NVRAM.
*                  and FALSE if retrieval of securegateway address & port numebr from NVRAM is not allowed.
*
*                   Applicable only if "CLIENT_SET_SCGW_ADDRESS_INFO_ON_BOOT" is defined in client.h
*                   SGW address and Port Number is stored in NVRAM via persistOCTServerInfo().
*
*                   Additional Info:
*                   OCT Table is not available if CMDC SI client is not enabled and if RF is not connected.
*                   CORE_GetSecureGatewayAddr() tries to retrieve secure gateway address from SI and will result in failure.
*  Parameters    : None
*  Changes       :
*  Returns       : BOOLEAN
*
*********************************************************************************************************************************/


BOOLEAN CLIENT_SetSCGWServerInfoOnBoot(void)
{
    BOOLEAN setSCGWInfo = FALSE;

#ifdef CLIENT_SET_SCGW_ADDRESS_INFO_ON_BOOT
    setSCGWInfo = CLIENT_SET_SCGW_ADDRESS_INFO_ON_BOOT;
#endif

    return setSCGWInfo;
}


/*******************************************************************************
*  Function Name : CLIENT_GetCnrInfo
*  Description   : To retrieve the CNR info values defined for the target.
*
*  Parameters    : _out_ cnr_info - Obtains the CNR threshold value,max-
*                   timeout value CNR max and min values.
*  Returns       : OK on success and ERROR if this feature isn't defined.
*
*******************************************************************************/
STATUS CLIENT_GetCnrInfo(_out_ CNR_INFO *cnr_info)
{
    STATUS status = ERROR;

#ifdef CLIENT_CNR_INFO
    if (cnr_info != NULL)
    {
        CNR_INFO client_cnr_info = CLIENT_CNR_INFO;
        *(cnr_info) = client_cnr_info;
        status = OK;
    }
#endif
    return status;
}
/*******************************************************************************
 *  Function Name : CLIENT_GetHttpServerAliasName
 *  Description      : This function gives the client specific name to app storage directory if,
 *  CLIENT_HTTPSERVER_ALIAS_NAME is defined in client.h else it returns the default value.
 *  The maximum name length suported is MAX_ALIAS_NAME_LEN  = 32bytes.
 *  Parameters      : alias_name - Out parameter which contain the directory name
 *  Returns           : STATUS - OK if values are defined
 *                         - ERROR if the values are not defined
 *
 ******************************************************************************/

STATUS CLIENT_GetHttpServerAliasName(UBYTE *alias_name){

    STATUS  status        = ERROR;

    if(alias_name != NULL){
#ifdef CLIENT_HTTPSERVER_ALIAS_NAME
        APIStrCpy( (alias_name) ,(const UBYTE*)CLIENT_HTTPSERVER_ALIAS_NAME);
#else
        APIStrCpy( (alias_name),(const UBYTE*)"/alias");
#endif
        status = OK;
    }

    return status;

}
/*******************************************************************************
*   Function Name   : CLIENT_GetEPGUILook
*   Description     : Function to get value of STB attribute UI look which shall
*                     be used for downloading EPG ads targetted to boxes with
*                     specific UI type.
*
*   Parameters      : void
*
*   Returns         : returns the EPG type
*
******************************************************************************/
UBYTE CLIENT_GetEPGUILook(void)
{
    UBYTE ui_look = 0;

#ifdef CLIENT_EPG_UI_LOOK
    ui_look = CLIENT_EPG_UI_LOOK;
#endif

    return ui_look;
}

/*******************************************************************************
*   Function Name   : CLIENT_GetEPGAssetType
*   Description     : Function to get the EPG asset type supported by the STB.
*                     This is used to determine if resolution changes should
*                     be processed for OWR swimlanes. Returns EPG_ASSET_TYPE_SD_HD
*                     by default if CLIENT_EPG_ASSET_TYPE is not defined.
*
*   Parameters      : void
*
*   Returns         : EPG_ASSET_TYPE - returns the EPG asset type
*
******************************************************************************/
EPG_ASSET_TYPE CLIENT_GetEPGAssetType(void)
{
    EPG_ASSET_TYPE asset_type = EPG_ASSET_TYPE_SD_HD;

#ifdef CLIENT_EPG_ASSET_TYPE
    asset_type = (EPG_ASSET_TYPE)CLIENT_EPG_ASSET_TYPE;
#endif

    return asset_type;
}

/*******************************************************************************
*  Function Name : CLIENT_GetDefaultInteractiveAppContentType
*  Description   :  based on client macro, configure the default content type if url is received without extn e.g., "dsmcc:/3DC5C358/Kids_V_3_14/ return as Java else HTML"
*  Parameters     : None
*  Returns        : ULONG returns the value of contentType
******************************************************************************/
ULONG CLIENT_GetDefaultInteractiveAppContentType(void)
{
APPMGR_CONTENT_TYPE contentType = APPMGR_CONTENT_TYPE_HTML;
#ifdef CLIENT_DEFAULT_INTERACTIVE_APP_CONTENT_TYPE
    contentType = CLIENT_DEFAULT_INTERACTIVE_APP_CONTENT_TYPE;
#endif
    return contentType;
}


/*******************************************************************************
*  Function Name : CLIENT_IsStoreFailedAppInfoEnabled
*  Description   :  returns the value of the client config which indicates whether
    to store the appinfo of the failed app in LDS of appstore.
*  Parameters     : None
*  Returns        : BOOLEAN returns true if enabled, else false
******************************************************************************/
BOOLEAN CLIENT_IsStoreFailedAppInfoEnabled(void)
{
    BOOLEAN is_supported = FALSE;

#ifdef CLIENT_STORE_FAILED_APP_IN_LDS_SUPPORT
    is_supported = CLIENT_STORE_FAILED_APP_IN_LDS_SUPPORT;
#endif

    return is_supported;
}


/*******************************************************************************
*  Function Name : CLIENT_IsLnb22KHzToneEnabled
*  Description   :  returns the value of the client config which indicates whether
    to Lnb22KHzToneEnabled
*  Parameters     : None
*  Returns        : BOOLEAN returns true if enabled, else false
******************************************************************************/
BOOLEAN CLIENT_IsLnb22KHzToneEnabled(void)
{
    BOOLEAN is_supported = TRUE;

#ifdef CLIENT_LNB_22KHZ_TONE_ENABLED
    is_supported = CLIENT_LNB_22KHZ_TONE_ENABLED;
#endif

    return is_supported;
}

/*******************************************************************************
*  Function Name : CLIENT_GetLnbDeviceToDisable22KHzTone
*  Description   : Returns the LNB device value of the client config. 
*  Parameters    : None
*  Returns       : ULONG LNB_DEVICE
******************************************************************************/
ULONG CLIENT_GetLnbDeviceToDisable22KHzTone(void)
{
    ULONG lnb_device = DEVICE_NONE;

#ifdef CLIENT_APPLICABLE_LNB_DEVICE_TO_DISABLE_22KHz_TONE
    lnb_device = CLIENT_APPLICABLE_LNB_DEVICE_TO_DISABLE_22KHz_TONE;
#endif 

    return lnb_device;
}

#ifdef FEATURE_HEP_BILL_ON_VIEW
/*******************************************************************************
*  Function Name : CLIENT_GetHepViewedReportParamList
*  Description   :  Return parmeteres which need to be reported.
*  Parameters    : _in_out_ number_of_params - number of params to report
*                   _out _report_params - viewed report param list
*  Returns        : STATUS - OK if success
*                            ERROR on failure
******************************************************************************/

STATUS CLIENT_GetHepViewedReportParamList(_in_out_ ULONG *number_of_params,
        _out_ CASM_VIEWED_REPORT_REQ_PARAM_TYPE *viewed_params)
{
    STATUS status = ERROR;
#ifdef CLIENT_VIEWED_REPORT_PARAM_LIST
    CASM_VIEWED_REPORT_REQ_PARAM_TYPE hep_report_params[] = CLIENT_VIEWED_REPORT_PARAM_LIST;
#else
    CASM_VIEWED_REPORT_REQ_PARAM_TYPE hep_report_params[] = DEAFULT_VIEWED_REPORT_PARAM_LIST;
#endif
    ULONG param_count = sizeof(hep_report_params)/sizeof(hep_report_params[0]);

    if ((NULL != viewed_params) && (NULL != number_of_params))
    {
        if (*number_of_params > param_count)
        {
            *number_of_params = param_count;
        }
        memcpy(viewed_params, hep_report_params, *number_of_params * sizeof(CASM_VIEWED_REPORT_REQ_PARAM_TYPE));
        status = OK;
    }

    return status;
}
#endif /* FEATURE_HEP_BILL_ON_VIEW */


#ifdef FEATURE_ENABLE_HEP_SUPPORT
/*******************************************************************************
*  Function Name : CLIENT_UpdateCumulativeBalance
*  Description   : It will update cumulative spending limit on successful MW HEP purchase
*  Parameters    : void
*  Returns        : STATUS - OK if defined
*                   ERROR - If Macro not defined
******************************************************************************/
STATUS CLIENT_UpdateCumulativeBalance(void)
{
    STATUS status = ERROR;
#ifdef CLIENT_UPDATE_CUMULATIVE_BALANCE
    status = OK;
#endif
    return status;
}
#endif /*FEATURE_ENABLE_HEP_SUPPORT*/

/*******************************************************************************
*  Function Name : CLIENT_GetDeviceVideoFilterTypes
*  Description   : It updated the filter parameters and returns
*  Parameters    : void
*  Returns        : STATUS - OK if defined
*                   ERROR - If Macro not defined
******************************************************************************/
STATUS CLIENT_GetDeviceVideoFilterTypes(char **videofilter)
{
    STATUS status = ERROR;
#if (defined FEATURE_USB_MEDIAPLAYBACK_SUPPORT && defined CONTENT_FILTER_STRING_VIDEO_TYPES)
    *videofilter = CONTENT_FILTER_STRING_VIDEO_TYPES;
    status = OK;
#endif

    return status;
}

/*******************************************************************************
*  Function Name : CLIENT_GetDeviceAudioFilterTypes
*  Description   : It updated the filter parameters and returns
*  Parameters    : void
*  Returns        : STATUS - OK if defined
*                   ERROR - If Macro not defined
******************************************************************************/
STATUS CLIENT_GetDeviceAudioFilterTypes(char **audiofilter)
{
    STATUS status = ERROR;

#if (defined FEATURE_USB_MEDIAPLAYBACK_SUPPORT && defined CONTENT_FILTER_STRING_AUDIO_TYPES)
    *audiofilter = CONTENT_FILTER_STRING_AUDIO_TYPES;
    status = OK;
#endif

    return status;
}

/*******************************************************************************
*  Function Name : CLIENT_GetDeviceImageFilterTypes
*  Description   : It updated the filter parameters and returns
*  Parameters    : void
*  Returns        : STATUS - OK if defined
*                   ERROR - If Macro not defined
******************************************************************************/
STATUS CLIENT_GetDeviceImageFilterTypes(char **imagefilter)
{
    STATUS status = ERROR;

#if (defined FEATURE_USB_MEDIAPLAYBACK_SUPPORT && defined CONTENT_FILTER_STRING_IMAGE_TYPES)
    *imagefilter = CONTENT_FILTER_STRING_IMAGE_TYPES;
    status = OK;
#endif

    return status;
}

/*******************************************************************************
*  Function Name : CLIENT_GetNumberOfDURetryCount
*  Description   : Get Number of DU retries before ignoring EMM
*  Parameters    : _out_ retrycount
*  Returns        : OK - If Feature defined
*                   ERROR - If Feature not defined
******************************************************************************/
STATUS CLIENT_GetNumberOfDURetryCount(_out_ UBYTE *retrycount )
{
    STATUS status = ERROR;
#ifdef CLIENT_NUMBER_OF_DU_RETRY_COUNT
    *retrycount = CLIENT_NUMBER_OF_DU_RETRY_COUNT;
    status = OK;
#endif
    return status;
}

/*******************************************************************************
 *
 *  Function Name   : CLIENT_IsFPDisplayTimeOnBootUp
 *  Description     : if Returns OK, on bootup current time need to displayed in LED Front Panel
 *                    otherwise won't be shown
 *
 *  Parameters  :is_fp_display_time_on_bootup
 *  Changes     :is_fp_display_time_on_bootup
 *  Returns     :  return OK,on bootup current time need to displayed in LED Front Panel
                                otherwise current time won't be shown
 *
 ******************************************************************************/
STATUS CLIENT_IsFPDisplayTimeOnBootUp(BOOLEAN *is_fp_display_time_on_bootup)
{
    STATUS status = ERROR;

#ifdef FEATURE_OPEN_APP_SUPPORT
    if(is_fp_display_time_on_bootup != NULL)
    {
        status = IsFPDisplayTimeOnBootup(CLIENT_CONFIG_FILE_NAME, is_fp_display_time_on_bootup);
    }
#endif /* FEATURE_OPEN_APP_SUPPORT */

    return status;
}

/*******************************************************************************
*  Function Name : CLIENT_GetNumberOfDURetryCount
*  Description   : Get CA Personal bits details for number of horizontal streaming session
*  Parameters    : _out_ region_block_index
                        _out_ region_bit_location
*  Returns        : OK - If Feature defined
*                   ERROR - If Feature not defined
******************************************************************************/
STATUS CLIENT_GetPersonalAreaForHorizontalStreamingSession(_out_ UBYTE *region_block_index, _out_ USHORT *region_bit_location)
{
    STATUS status = ERROR;

#ifdef CLIENT_HORIZONTAL_SESSION_PERSONAL_BIT_INFO
    HORIZONTAL_SESSION_PERSONAL_BIT_INFO bit_info_param = CLIENT_HORIZONTAL_SESSION_PERSONAL_BIT_INFO;
    *region_block_index = bit_info_param.region_block_index;
    *region_bit_location = bit_info_param.region_bit_location;
    status = OK;
#endif
    return status;
}

/*******************************************************************************
*   Function Name   : CLIENT_GetCivolWatermarkingDynamicData
*   Description     : Function to get the value of Watermarking Dynamic data
*   Parameters      : wm_index - Index to be used for Dynamic update data
*   Returns         : UBYTE - Watermarking dynamic data.
******************************************************************************/
UBYTE* CLIENT_GetCivolWatermarkingDynamicData(_in_ UBYTE wm_index)
{
    UBYTE* wm_index_data = NULL;
#ifdef CLIENT_CIVOL_WATERMARKING_DYNAMIC_DATA
    wm_index_data = f_client_civol_watermarking_dynamic_data[wm_index];
#endif /* CLIENT_CIVOL_WATERMARKING_DYNAMIC_DATA */

    return wm_index_data;
}

/*******************************************************************************
*  Function Name : CLIENT_GetRecommendationMHCAppInfo
*  Description   : Get informaiton reuqired to create MHC client for Recommendations
*                 In Client.h need to specify Application Name,
*                  Application ID, Root PID and Maximum files to open per request
*                  for control & resource module.
*                   for MHC client, eg.,
*                  {"UCGService", 1, 0x7C, 1, NULL}
*  Parameters    : _out_ APPENG_MHC_APP_INFO *app_info - To get app info.
*  Returns       : OK: Success
*                  ERROR: Failure
********************************************************************************/
STATUS CLIENT_GetRecommendationMHCAppInfo(_out_ void *app_info)
{
    STATUS status = ERROR;

#if defined (CLIENT_RECOMMENDATION_MHC_APP_INFO)
    if (app_info != NULL)
    {
        APPENG_MHC_APP_INFO info = CLIENT_RECOMMENDATION_MHC_APP_INFO;

        memcpy(app_info, &info, sizeof(APPENG_MHC_APP_INFO));

        status = OK;
    }
#endif
    return status;
}

/*******************************************************************************
*  Function Name : CLIENT_GetCaServiceMappingMHCAppInfo
*  Description   : Get informaiton reuqired to create MHC client for Ca service mapping
*                 In Client.h need to specify Application Name,
*                  Application ID, Root PID and Maximum files to open per request
*                  for control & resource module.
*                   for MHC client, eg.,
*                  {"UCGService", 1, 0x7D, 1, NULL}
*  Parameters    : _out_ APPENG_MHC_APP_INFO *app_info - To get app info.
*  Returns       : OK: Success
*                  ERROR: Failure
********************************************************************************/
STATUS CLIENT_GetCaServiceMappingMHCAppInfo(_out_ void *app_info)
{
    STATUS status = ERROR;

#if defined (CLIENT_CA_SERVICE_MAPPING_MHC_APP_INFO)
    if (app_info != NULL)
    {
        APPENG_MHC_APP_INFO info = CLIENT_CA_SERVICE_MAPPING_MHC_APP_INFO;

        memcpy(app_info, &info, sizeof(APPENG_MHC_APP_INFO));

        status = OK;
    }
#endif
    return status;
}


/******************************************************************************
*  Function Name    : CLIENT_IsCaSlotStatusChangeAvail
*  Description      : Indicates if verifier implementation for descriptor
*                     SLOT_CHANGE_STATUS_DESCRIPTOR_TAG is available
*
*  Parameters       : none
*
*  Returns          : returns TRUE if CLIENT_CASERVICE_SLOT_CHANGE_STATUS_EVENT_AVAIL
*                     defined else FALSE
*
******************************************************************************/
BOOLEAN CLIENT_IsCaSlotStatusChangeAvail(void)
{
#ifdef CLIENT_CASERVICE_SLOT_CHANGE_STATUS_EVENT_AVAIL
    return TRUE;
#else
    return FALSE;
#endif
}

/*******************************************************************************
*  Function Name : CLIENT_GetDVBServiceFilterMask
*  Description   : Get DVB Service filtered mask
*  Parameters    : service filter mask
*  Returns        : OK - If Feature defined
*                   ERROR - If Feature not defined
******************************************************************************/
STATUS CLIENT_GetOWRDVBServiceFilterMask(_out_ ULONG * servicemask)
{
    STATUS status = ERROR;
#ifdef CLIENT_OWR_DVBSIM_FILTERED_SERVICE_MASK
   *servicemask = CLIENT_OWR_DVBSIM_FILTERED_SERVICE_MASK;
#else
    *servicemask = (SERV_TYPE_MASK_AVC_HD_DIGITAL_TV | SERV_TYPE_MASK_DIGITAL_TV);
#endif
    status = OK;
    return status;
}

#ifdef FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS
STATUS CLIENT_GetSkipChannelBySubscrptionStatusConfig(_out_ SKIP_CH_BY_SUBSCRIPTION_STATUS_CONFIG* skip_config)
{
        STATUS status = ERROR;

#if defined (CLIENT_SKIP_BY_SUBSCRIPTION_CONFIG)
        if (skip_config != NULL)
        {
            SKIP_CH_BY_SUBSCRIPTION_STATUS_CONFIG config = {CLIENT_SKIP_BY_SUBSCRIPTION_CONFIG};

            memcpy(skip_config, &config, sizeof(SKIP_CH_BY_SUBSCRIPTION_STATUS_CONFIG));

            status = OK;
        }
#endif
        return status;
}
#endif

STATUS CLIENT_GetMinPosterDownloadPercentageForOWR(_out_ USHORT *min_percentage)
{
    STATUS status = ERROR;

#ifdef CLIENT_GET_MIN_POSTER_DOWNLOAD_PERCENTAGE_OWR
    if (min_percentage != NULL)
    {
        *min_percentage = CLIENT_GET_MIN_POSTER_DOWNLOAD_PERCENTAGE_OWR;
        status = OK;
    }
#endif

    return status;
}

/*******************************************************************************
*  Function Name : CLIENT_ExtractSeasonAndEpisodeNumber
*  Description   : Function to parse Season and Episode number from
*                  Event Synopsis/Title string
*  Parameters    :_in_ evt_ext_info _out_ season_num _out_ episode_num
*  Returns       : OK: Success
*                  ERROR: Failure
********************************************************************************/
STATUS CLIENT_ExtractSeasonAndEpisodeNumber(_in_ void* evt_ext_info, _out_ ULONG *season_num, _out_ ULONG *episode_num)
{
    STATUS status = ERROR;

#if defined (CLIENT_SEASON_EPISODE_NO_PARSE_CONFIGURATION)
    EXTENDED_EVENT_INFO *ext_info_params = (EXTENDED_EVENT_INFO *)evt_ext_info;
    LPS_EVENT_PROP_PARSE_CONFIG config = CLIENT_SEASON_EPISODE_NO_PARSE_CONFIGURATION;
    UBYTE *token_str= NULL;
    USHORT token_str_len = 0;
    UBYTE season_number_str[] = {0};
    UBYTE *delimiter_text = config.delimiter;
    UBYTE synposis_str[SYNOPSIS_MAX_SIZE + 1] = {0};
    UBYTE title_str[EPGE_NV_MAX_EVENT_NAME_SIZE + 1] = {0};

    if ((NULL == evt_ext_info) || (NULL == season_num) || (NULL == episode_num))
    {
        return status;
    }

    /* Format:  <event title/Synopsis><season number><delimiter><episode_number>
    get the first token i.e Season number */
    switch (config.event_prop_type)
    {
        case LPS_EVENT_PROP_PARSE_TITLE:
        {
            if (NULL != strchr(ext_info_params->event_title, *delimiter_text))
            {
                strncpy(title_str,ext_info_params->event_title, ext_info_params->event_title_length);
                token_str = strtok ((char *)title_str, (const char *)delimiter_text);
            }
            break;
        }
        case LPS_EVENT_PROP_PARSE_SYNOPSIS:
        {
            if (NULL != strchr(ext_info_params->event_synopsis, *delimiter_text))
            {
                strncpy(synposis_str, ext_info_params->event_synopsis, ext_info_params->event_synopsis_length);
                token_str = strtok ((char *)synposis_str, (const char *)delimiter_text);
            }
            break;
        }
        default:
            break;
    }

    /* Parse token */
    if (NULL != token_str)
    {
        while (*token_str != '\0')
        {
            /* Check for digit and space */
            if ( !isdigit(*token_str) || (*token_str == ' '))
            {
            }
            else
            {
                season_number_str[token_str_len] = *token_str;
                token_str_len++;
            }
            token_str++;
        }
        season_number_str[token_str_len] = '\0';
        APPBASE_Atoi(season_number_str, season_num);
        /* Get the second token i.e Episode number */
        if (NULL != (token_str = strtok (NULL, (const char *)delimiter_text)))
        {
            APPBASE_Atoi(token_str, episode_num);
        }
        if ((0!= *season_num) && (0!= *episode_num))
        {
            status = OK;
        }
    }
#endif

    return status;
}

#ifdef FEATURE_OPEN_APP_SUPPORT
/*******************************************************************************
 *
 *  Function Name : GetPureInteractiveExitExtensionFromClientcfg
 *  Description   : returns the config to handle the pure interactive exit scenarios
 *
 *  Parameters    : is_exit_support_pure_interactive
 *                  The is_exit_support_pure_interactive value which box should look for it
 *  Changes       :
 *  Returns       : none
 *                  If client CLIENT_PURE_INTERACTIVE_EXIT_EXTENSION_SUPPORT  is define then
 *                  it returns status OK else ERROR
 ******************************************************************************/
static void GetPureInteractiveExitExtensionFromClientcfg(char *file_name, BOOLEAN *is_exit_support_pure_interactive)
{
    STATUS status = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    static bool is_client_default_read = false;

    if (is_client_default_read == false)
    {
        /* Open the client.cfg file */
        status = OpenClientcfgFile(file_name, &file_handle);
        if (status == OK)
        {
            /* Read the client interactive exit config */
            if (SYSTEMCONFIG_GetBooleanValue(file_handle,
                                             "INTERACTIVE_CMAF_2_0_CONFIGURATION",
                                             "CLIENT_PURE_INTERACTIVE_EXIT_EXTENSION_SUPPORT",
                                             (bool *)&f_client_cfg_is_exit_support_pure_interactive) != SYSTEMCONFIG_STATUS_OK)
            {
                EPGE_DBG(("GetPureInteractiveExitExtensionFromClientcfg: => #### Error #### unable to read CLIENT_PURE_INTERACTIVE_EXIT_EXTENSION_SUPPORT from the config file"));
                status = ERROR;
                *is_exit_support_pure_interactive = FALSE;
            }
        }
        else
        {
            *is_exit_support_pure_interactive = FALSE;
        }
        is_client_default_read = true;
    }

    if (status == OK)
    {
        *is_exit_support_pure_interactive = (BOOLEAN)f_client_cfg_is_exit_support_pure_interactive;
    }
}

/*******************************************************************************
 *
 *  Function Name : GetIsITVSameServiceTuningEnabledFromClientcfg
 *  Description   : returns the config to handle the same service tuning for ITV
 *
 *  Parameters    : is_exit_support_pure_interactive
 *                  The is_exit_support_pure_interactive value which box should look for it
 *  Changes       :
 *  Returns       : none
 *                  If client CLIENT_PURE_INTERACTIVE_EXIT_EXTENSION_SUPPORT  is define then
 *                  it returns status OK else ERROR
 ******************************************************************************/
static void GetIsITVSameServiceTuningEnabledFromClientcfg(char *file_name, BOOLEAN *is_itv_same_service_tuning_supported)
{
    STATUS status = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    bool read_boolean_valaue = false;
    static bool is_client_default_itv_tuning_value_read = false;

    if (is_client_default_itv_tuning_value_read == false)
    {
        /* Open the client.cfg file */
        status = OpenClientcfgFile(file_name, &file_handle);
        if (status == OK)
        {
            /* Read the client interactive exit config */
            if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetBooleanValue(file_handle,
                                             "INTERACTIVE_CMAF_2_0_CONFIGURATION",
                                             "CLIENT_ITV_SAME_SERVICE_TUNING_NEEDED",
                                             (bool *)&read_boolean_valaue))
            {
                EPGE_DBG(("GetIsITVSameServiceTuningEnabledFromClientcfg: => #### Error #### unable to read CLIENT_ITV_SAME_SERVICE_TUNING_NEEDED from the config file"));
                *is_itv_same_service_tuning_supported = f_client_cfg_is_itv_same_service_tuning_supported;
            }
            else
            {
                f_client_cfg_is_itv_same_service_tuning_supported = read_boolean_valaue;
            }
        }
        is_client_default_itv_tuning_value_read = true;
    }

    *is_itv_same_service_tuning_supported = (BOOLEAN)f_client_cfg_is_itv_same_service_tuning_supported;
}

static STATUS GetAppLaunchValidationList(
                            _in_out_ UBYTE                      *num_criteria,
                            _out_    APP_LAUNCH_CRITERIA_TYPE   *launch_criteria)
{
    STATUS                          status = ERROR;
    static APP_LAUNCH_CRITERIA_TYPE criteria_list[APP_LAUNCH_CRITERIA_TYPE_MAX] = {APP_LAUNCH_CRITERIA_TYPE_MAX};
    char                            field_name[DEFAULT_CLIENT_CFG_DATA_SECTION_LEN] = "";
    SYSTEMCONFIG_HANDLE             file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t                        temp_int_val = 0;
    UBYTE                           validation_index = 0;
    static BYTE                     f_validation_count = CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_BYTE;

    /* Read the config */
    if ((CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_BYTE == f_validation_count) &&
        (OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle)))
    {
        if (SYSTEMCONFIG_GetIntegerValue(file_handle,
            "CLIENT_APP_LAUNCH_VALIDATION",
            "VALIDATION_CRITERIA_COUNT",
            (uint32_t *)&temp_int_val) != SYSTEMCONFIG_STATUS_OK)
        {
            EPGE_ERROR_DBG(("GetAppLaunchValidationList: #### Error #### "
                "Unable to read VALIDATION_CRITERIA_COUNT from the config file"));
        }
        else if (temp_int_val > APP_LAUNCH_CRITERIA_TYPE_MAX)
        {
            EPGE_ERROR_DBG(("GetAppLaunchValidationList: #### Error #### "
                "VALIDATION_CRITERIA_COUNT configured more than APP_LAUNCH_CRITERIA_TYPE_MAX"));
        }
        else
        {
            f_validation_count = temp_int_val;
            for (validation_index = 0; validation_index < f_validation_count; validation_index ++)
            {
                (void)snprintf(field_name,
                               DEFAULT_CLIENT_CFG_DATA_SECTION_LEN,
                               "VALIDATION_TYPE_%d",
                               validation_index);
                if (SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "CLIENT_APP_LAUNCH_VALIDATION",
                    field_name,
                    (uint32_t *)&temp_int_val) != SYSTEMCONFIG_STATUS_OK)
                {
                    /* making the config ERROR */
                    f_validation_count = CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_BYTE;
                    criteria_list[0] = APP_LAUNCH_CRITERIA_TYPE_MAX;

                    EPGE_ERROR_DBG(("GetAppLaunchValidationList: #### Error #### "
                        "Unable to read %s from the config file", field_name));
                    break;
                }
                else
                {
                    criteria_list[validation_index] = temp_int_val;
                }
            }
        }
    }

    if (CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_BYTE != f_validation_count)
    {
        status = OK;
        *num_criteria = f_validation_count;
        if (f_validation_count > 0)
        {
            memcpy_s(launch_criteria,
                     (*num_criteria * sizeof(APP_LAUNCH_CRITERIA_TYPE)),
                     criteria_list,
                     (*num_criteria * sizeof(APP_LAUNCH_CRITERIA_TYPE)));
        }
    }
    EPGE_DBG(("GetAppLaunchValidationList: status[%d] num_criteria[%d]",
            status, *num_criteria));
    return status;
}
#endif /* FEATURE_OPEN_APP_SUPPORT */

/*******************************************************************************
 *
 *  Function Name : CLIENT_PureInteractiveExitExtension
 *  Description   :    This client API will enable or disable the default support on pure interactive services.
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : BOOLEAN default FALSE
 *
 ******************************************************************************/
BOOLEAN CLIENT_PureInteractiveExitExtension(void)
{
    /* Default value to use if the feature for pure interactive exit is supported */
    BOOLEAN default_val = FALSE;

#ifdef FEATURE_OPEN_APP_SUPPORT
    GetPureInteractiveExitExtensionFromClientcfg(CLIENT_CONFIG_FILE_NAME, &default_val);
#endif

    return default_val;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_IsITVSameServiceTuningEnabled
 *  Description   :    This client API will enable or disable the same service tuning for ITV.
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : BOOLEAN default FALSE
 *
 ******************************************************************************/
BOOLEAN CLIENT_IsITVSameServiceTuningEnabled(void)
{
    /* Default value to use if the feature for pure interactive exit is supported */
    BOOLEAN default_val = FALSE;

#ifdef FEATURE_OPEN_APP_SUPPORT
    GetIsITVSameServiceTuningEnabledFromClientcfg(CLIENT_CONFIG_FILE_NAME, &default_val);
#endif

    return default_val;
}


/*******************************************************************************
 *
 *  Function Name : CLIENT_IsMultiUserStatisticsEngineSupported
 *  Description   : This client API will enable or disable the multi user Statistics Engine support
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : BOOLEAN default FALSE
 *
 ******************************************************************************/
BOOLEAN CLIENT_IsMultiUserStatisticsEngineSupported(void)
{
#ifdef CLIENT_MULTI_USER_SE_SUPPORT
        return CLIENT_MULTI_USER_SE_SUPPORT;
#else
        return FALSE;
#endif
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetCEMSNITLinkage
 *  Description   : This client API will return the project specific NIT linkage
 *                  type for CEMS if defined in client.h, else returns ERROR
 *
 *  Parameters    : UBYTE *nit_linkage
 *  Changes       :
 *  Returns       : STATUS default ERROR
 *
 ******************************************************************************/
STATUS CLIENT_GetCEMSNITLinkage(_out_ UBYTE *nit_linkage)
{
    STATUS status = ERROR;

#ifdef CLIENT_CEMS_NIT_LINKAGE
    if (nit_linkage != NULL)
    {
        *nit_linkage = CLIENT_CEMS_NIT_LINKAGE;
        status = OK;
    }
#endif

    return status;
}

/* num_criteria and VALIDATION_CRITERIA_COUNT shouldn't be more than APP_LAUNCH_CRITERIA_TYPE_MAX */
STATUS CLIENT_GetAppLaunchValidationList(
                            _in_out_ UBYTE                      *num_criteria,
                            _out_    APP_LAUNCH_CRITERIA_TYPE   *launch_criteria)
{
    STATUS status = ERROR;

#ifdef FEATURE_OPEN_APP_SUPPORT
    if ((NULL != num_criteria) && (NULL != launch_criteria)
        && (*num_criteria <= APP_LAUNCH_CRITERIA_TYPE_MAX))
    {
        status = GetAppLaunchValidationList(num_criteria, launch_criteria);
    }
#endif /* FEATURE_OPEN_APP_SUPPORT */

    return status;
}

/*******************************************************************************
*  Function Name  : CLIENT_GetNetworkMappingInfo
*  Description    : This function shall return Nw mapping information.
*                        i.e., Sat = No of Sat * No of TP per Sat * No of Diseqc.
*
*  Parameters     : _out_ map_info - Nw mapping information
*  Changes      :
*  Returns        : STATUS status - Error/OK
*******************************************************************************/
STATUS CLIENT_GetNetworkMappingInfo(_out_ void *nw_map_config)
{
    STATUS status = ERROR;

#ifdef CLIENT_NETWORK_MAPPING_CONFIG
    NETWORK_MAPPING_INFO temp_nw_map_config = CLIENT_NETWORK_MAPPING_CONFIG;
    if (NULL != nw_map_config)
    {
#ifdef SAFEC_LIB_SUPPORT
        memcpy_s((NETWORK_MAPPING_INFO *)nw_map_config, sizeof(NETWORK_MAPPING_INFO),
            &temp_nw_map_config, sizeof(NETWORK_MAPPING_INFO));
#else /* ! SAFEC_LIB_SUPPORT */
        memcpy((NETWORK_MAPPING_INFO *)nw_map_config,
            &temp_nw_map_config, sizeof(NETWORK_MAPPING_INFO));
#endif /* SAFEC_LIB_SUPPORT */
        status = OK;
    }
#endif

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetPeriodicTimeIntervalForSatelliteSettingsAMSLogging
 *  Description   : This client API will return the project specific periodic time
 *                  interval for satellite settings logging if defined in client.h,
 *                  else returns ERROR
 *
 *  Parameters    : _out_ time_interval
 *                  The time interval used for satellite settings logging
 *  Changes       :
 *  Returns       : STATUS default ERROR
 ******************************************************************************/
STATUS CLIENT_GetPeriodicTimeIntervalForSatelliteSettingsAMSLogging(_out_ ULONG *time_interval)
{
    STATUS status = ERROR;

#ifdef CLIENT_PERIODIC_TIME_INTERVAL_FOR_SATELLITE_SETTINGS_AMS_LOGGING
    *time_interval = CLIENT_PERIODIC_TIME_INTERVAL_FOR_SATELLITE_SETTINGS_AMS_LOGGING;
    status = OK;
#endif

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetWMDefaultTimeCodeValue
 *  Description   : This client API will get watermark default time code value
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : ULONG default time code value
 *
 ******************************************************************************/
ULONG CLIENT_GetWMDefaultTimeCodeValue(void)
{
    ULONG default_time_code = 0;

#ifdef CLIENT_WM_DEFAULT_TIME_CODE_VALUE
    default_time_code = CLIENT_WM_DEFAULT_TIME_CODE_VALUE;
#endif /* CLIENT_WM_DEFAULT_TIME_CODE_VALUE */

    return default_time_code;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetWatermarkErrorReportingSupport
 *  Description   : This client API will get watermark Error reporting support
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : BOOLEAN default FALSE
 *
 ******************************************************************************/
BOOLEAN CLIENT_GetWatermarkErrorReportingSupport(void)
{
    BOOLEAN ret = FALSE;

#ifdef CLIENT_WM_ERROR_REPORTING_SUPPORT
    ret = CLIENT_WM_ERROR_REPORTING_SUPPORT;
#endif /*CLIENT_WM_ERROR_REPORTING_SUPPORT*/

    return ret;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetCaPersonalBitsCfg
 *  Description   : Read CA Personal Bits Config Data
 *
 *  Parameters    :
 *    max_personal_bits_supported : max bits can be read from cfg
 *    personal_bits_count : no of bits read from cfg
 *    property_data_list : data read from cfg
 *  Changes       :
 *  Returns       : OK on Success / ERROR on Failure
 *
 ******************************************************************************/
STATUS CLIENT_GetCaPersonalBitsCfg(_in_ UBYTE max_personal_bits_supported,
                        _out_ UBYTE *personal_bits_count,
                        _out_ CA_PERSONAL_BASED_PROPERTY_CONFIG_DATA *property_data_list)
{
    STATUS               status                = ERROR;
    UBYTE                loop_index            = 0;
    SYSTEMCONFIG_HANDLE  config_handle         = SYSTEMCONFIG_HANDLE_INVALID;
    const UBYTE          ca_personal_section[] = "CLIENT_CARD_PERSONAL_BITS";

    char personal_bit_name[DEFAULT_CLIENT_CFG_DATA_SECTION_LEN]           = {0};
    char personal_bit_block_index[DEFAULT_CLIENT_CFG_DATA_SECTION_LEN]    = {0};
    char personal_bit_start_position[DEFAULT_CLIENT_CFG_DATA_SECTION_LEN] = {0};
    char personal_bit_value[DEFAULT_CLIENT_CFG_DATA_SECTION_LEN]          = {0};
    char personal_bit_def_value[DEFAULT_CLIENT_CFG_DATA_SECTION_LEN]      = {0};

    if (!(max_personal_bits_supported && personal_bits_count && property_data_list))
    {
        status = ILLEGAL_PARAMETER;
        EPGE_ERROR_DBG(("Invalid Params [0x%x]", status));
    }
    else if ( OK != (status = OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &config_handle)))
    {
        EPGE_ERROR_DBG(("Open client.cfg failed status[0x%x]", status));
    }
    else if ( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(config_handle,
                                            (const char *)ca_personal_section,
                                            "CARD_PERSONAL_BITS_COUNT",
                                            (uint32_t *)personal_bits_count))
    {
        EPGE_ERROR_DBG(("Reading MAX_NUM_OF_CARD_PERSONAL_BYTES failed from client.cfg"));
        status = ERROR;
    }
    else if (*personal_bits_count > 0)
    {
        EPGE_DBG(("WARNING: CARD_PERSONAL_BITS_COUNT[%d] CA_PERSONAL_PROPERTY_MAX_VALUE[%d] ",
            *personal_bits_count, max_personal_bits_supported));

        *personal_bits_count = (*personal_bits_count > max_personal_bits_supported) ?
                max_personal_bits_supported : *personal_bits_count;

        for (loop_index = 0; loop_index < *personal_bits_count; loop_index++)
        {
            snprintf(personal_bit_name, sizeof(personal_bit_name),
                                "CARD_PERSONAL_BIT_NAME_%u", loop_index);
            snprintf(personal_bit_block_index, sizeof(personal_bit_block_index),
                                "CARD_PERSONAL_BIT_REGION_%u", loop_index);
            snprintf(personal_bit_start_position, sizeof(personal_bit_start_position),
                                "CARD_PERSONAL_BIT_START_POSITION_%u", loop_index);
            snprintf(personal_bit_value, sizeof(personal_bit_value),
                                "CARD_PERSONAL_BIT_VALUE_%u", loop_index);
            snprintf(personal_bit_def_value, sizeof(personal_bit_def_value),
                                "CARD_PERSONAL_BIT_DEFAULT_VALUE_%u", loop_index);

            status = ERROR;
            if ( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(config_handle,
                                   (const char *)ca_personal_section,
                                   personal_bit_name,
                                   (uint32_t *)&property_data_list[loop_index].property_type))
            {
                EPGE_ERROR_DBG(("ERROR in reading %s from client.cfg index[%d] ",
                            personal_bit_name , loop_index));
                break;
            }
            else if ( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                           (const char *)ca_personal_section,
                                                           personal_bit_block_index,
                                                           (uint32_t *)&property_data_list[loop_index].region_block_index))
            {
                EPGE_ERROR_DBG(("ERROR in reading %s from client.cfg index[%d] ",
                            personal_bit_block_index , loop_index));
                break;
            }
            else if ( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                           (const char *)ca_personal_section,
                                                           personal_bit_start_position,
                                                           (uint32_t *)&property_data_list[loop_index].start_position))
            {
                EPGE_ERROR_DBG(("ERROR in reading %s from client.cfg index[%d] ",
                                personal_bit_start_position , loop_index));
                break;
            }
            else if ( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                           (const char *)ca_personal_section,
                                                           personal_bit_value,
                                                           (uint32_t *)&property_data_list[loop_index].bit_value))
            {
                EPGE_ERROR_DBG(("ERROR in reading %s from client.cfg index[%d] ",
                                personal_bit_value , loop_index));
                break;
            }
            else if ( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                           (const char *)ca_personal_section,
                                                           personal_bit_def_value,
                                                           (uint32_t *)&property_data_list[loop_index].cfg_default_value))
            {
                EPGE_ERROR_DBG(("ERROR in reading %s from client.cfg index[%d] ",
                                personal_bit_def_value , loop_index));
                break;
            }
            else
            {
                status = OK;
                EPGE_DBG(("SUCCESS reading client.cfg index[%d]->[%d][%d][%d][%d][%d]",
                                    loop_index, property_data_list[loop_index].property_type,
                                    property_data_list[loop_index].region_block_index,
                                    property_data_list[loop_index].start_position,
                                    property_data_list[loop_index].bit_value,
                                    property_data_list[loop_index].cfg_default_value));
            }
        }
    }

    /* ILLEGAL_PARAMETER : personal_bits_count / property_data_list can be invalid */
    if(status != OK && status != ILLEGAL_PARAMETER)
    {
        *personal_bits_count = 0;
#ifdef SAFEC_LIB_SUPPORT
        memset_s((void*)property_data_list,
            (rsize_t)sizeof(CA_PERSONAL_BASED_PROPERTY_CONFIG_DATA) * max_personal_bits_supported,
            0, (rsize_t)sizeof(CA_PERSONAL_BASED_PROPERTY_CONFIG_DATA) *max_personal_bits_supported);
#else /* ! SAFEC_LIB_SUPPORT */
        memset((void*)property_data_list, 0,
            (size_t)sizeof(CA_PERSONAL_BASED_PROPERTY_CONFIG_DATA) * max_personal_bits_supported);
#endif /* SAFEC_LIB_SUPPORT */
    }

    EPGE_DBG(("CLIENT_GetCaPersonalBitsCfg: Return Status[%d] ",status));
    return status;
}

STATUS CLIENT_GetFPAnimProperties(_in_out_ FP_ANIM_PROPS *fp_anim_props)
{
    STATUS status = ERROR;

#ifdef CLIENT_GET_FP_ANIM_PROPERTIES
    if (fp_anim_props != NULL)
    {
        FP_ANIM_PROPS fp_client_anim_props = CLIENT_GET_FP_ANIM_PROPERTIES;
        EPGE_DBG(("CLIENT_GetFPAnimProperties : fp_client_anim_props = {%d %d} {%d %d} w %d ht %d %lu\n",
            fp_client_anim_props.start_pos.xPos, fp_client_anim_props.start_pos.yPos,
             fp_client_anim_props.end_pos.xPos, fp_client_anim_props.end_pos.yPos,fp_client_anim_props.width, fp_client_anim_props.height, fp_client_anim_props.anim_duration));
        memcpy(fp_anim_props, &fp_client_anim_props, sizeof(FP_ANIM_PROPS));
        status = OK;
    }
#endif /*CLIENT_GET_FP_ANIM_PROPERTIES*/

    return status;
}

STATUS CLIENT_GetSystemKeyActionConfig(_out_ SYSTEM_KEY_ACTION_CONFIG **key_action_list, _out_ USHORT *num_action)
{
    STATUS status = ERROR;

#ifdef FEATURE_OPEN_APP_SUPPORT
    if ((NULL != key_action_list) && (NULL != num_action))
    {
        status = GetSystemKeyActionConfig(key_action_list, num_action);
    }
#endif

    return status;
}

/*client function read channel segmentation profile app info*/
STATUS CLIENT_GetCSProfileMHCAppInfo(_out_ void *app_info)
{
    STATUS status = ERROR;

#if defined (CLIENT_CS_CAMPAIGN_MHC_APP_INFO) && defined (CLIENT_CS_PROFILE_MHC_APP_INFO)
#if defined (CLIENT_CS_PROFILE_MHC_APP_INFO)
    if (app_info != NULL)
    {
        APPENG_MHC_APP_INFO info = CLIENT_CS_PROFILE_MHC_APP_INFO;
#ifdef SAFEC_LIB_SUPPORT
                memcpy_s(app_info, sizeof(APPENG_MHC_APP_INFO),
                    (void *)&info, sizeof(APPENG_MHC_APP_INFO));
#else /* ! SAFEC_LIB_SUPPORT */
                memcpy(app_info, &info, sizeof(APPENG_MHC_APP_INFO));
#endif /* SAFEC_LIB_SUPPORT */

        status = OK;
    }
#endif /*CLIENT_CS_PROFILE_MHC_APP_INFO*/
#endif
    return status;
}

/*client function read channel segmentation campaign app info*/
STATUS CLIENT_GetCSCampaignMHCAppInfo(_out_ void *app_info)
{
    STATUS status = ERROR;
#if defined (CLIENT_CS_CAMPAIGN_MHC_APP_INFO) && defined (CLIENT_CS_PROFILE_MHC_APP_INFO)
#if defined (CLIENT_CS_CAMPAIGN_MHC_APP_INFO)
    if (app_info != NULL)
    {
        APPENG_MHC_APP_INFO info = CLIENT_CS_CAMPAIGN_MHC_APP_INFO;
#ifdef SAFEC_LIB_SUPPORT
        memcpy_s(app_info, sizeof(APPENG_MHC_APP_INFO),
            (void *)&info, sizeof(APPENG_MHC_APP_INFO));
#else /* ! SAFEC_LIB_SUPPORT */
        memcpy(app_info, &info, sizeof(APPENG_MHC_APP_INFO));
#endif /* SAFEC_LIB_SUPPORT */
        status = OK;
    }
#endif /* CLIENT_CS_CAMPAIGN_MHC_APP_INFO */
#endif
    return status;
}

/***********************************************************************************************
*  Function Name  : CLIENT_GetEPGNvramBufferGenreIndexInfo
*  Description    : Returns the NVRAM offset and number of bytes to be parsed in EPG NVRAM
*                   bufer to get Genre data
*
*  Parameters     : _out_ epgNvramBufferInfo
*  Changes        :
*  Returns        : STATUS
***********************************************************************************************/
STATUS CLIENT_GetEPGNvramBufferGenreIndexInfo(void* epgNvramBufferInfo)
{
    STATUS status = ERROR;

#ifdef CLIENT_EPG_NVRAM_BUFFER_GENRE_INDEX_INFO
    if(epgNvramBufferInfo != NULL)
    {
        EPG_NVRAM_BUFFER_INFO client_epg_nvram_buffer_info = CLIENT_EPG_NVRAM_BUFFER_GENRE_INDEX_INFO;
#ifdef SAFEC_LIB_SUPPORT
        memcpy_s(epgNvramBufferInfo, sizeof(EPG_NVRAM_BUFFER_INFO),
            (void *)&client_epg_nvram_buffer_info, sizeof(EPG_NVRAM_BUFFER_INFO));
#else /* ! SAFEC_LIB_SUPPORT */
        memcpy(epgNvramBufferInfo, &client_epg_nvram_buffer_info, sizeof(EPG_NVRAM_BUFFER_INFO));
#endif /* SAFEC_LIB_SUPPORT */
        status = OK;
    }
#endif /* CLIENT_EPG_NVRAM_BUFFER_GENRE_INDEX_INFO */

    return status;
}
