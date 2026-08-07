/*******************************************************************************
 *           Copyright (c) 2013       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/
/*! \file client_cfg.c
 *  \brief Middleware configuration file
 *
 *  Interface to deal with common middleware client configuration.
 *  The Components which needs access to the M/W client configuration are:
 *  1. Middleware Services components which are Non Common Middleware Services
 *     components like SDBM, Storageutil, LPS...
 *  2. Core Modules
 *
 *  \author Shrinivas Kamath M
 *
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "apitype.h"
#include "apievent.h"
#include "apigui.h"
#include "api_ffs.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apisienq.h"
#include "apiprov.h"
#include "apihdtv.h"
#include "apicc.h"
#include "apiusrio.h"
#include "api_upnp.h"
#include "apidev.h"
#include "apicagen.h"
#include "apicaprv.h"

#include "ucos.h"

#ifdef FEATURE_HMC_NWMGR_SUPPORTED
#include "ipevent.h"
#include "netutils.h"

#include "apihmcnwmgr.h"
#endif
#ifdef ENABLE_SWUPGRADE_SUPPORT
#include "api_dev_swupgrade.h"
#endif

#include "memcfg.h"
#include "locator.h"
#include "psclite_nvram.h"
#include "ca_core.h"

#include "storage_api.h"
#include "apinvram.h"
#ifdef FEATURE_UNIFIED_PLANNER_SUPPORT
#include "ppm_la_cfg.h"
#endif

#ifndef FEATURE_ALL
#include "client.h"
#endif

#include "dbm_svm.h"
#include "ip_util.h"

#ifdef CLIENT_FONT_DEFS_EX
/* If the font configuration (client.h) requires fontStyles to be considered,
   the style definitions needs to be referred from the following header file. */
#include "api_dvci.h"
#endif

#include "apixdbg.h"
#include "coredbg.h"
#include "apibridge.h"
#include "iface_config.h"

#ifdef CPU_MINIMUM_TEMPERATURE_CONTROL
#include "hdiusrio.h"
#endif

#include "systemconfig.h"

#ifdef ENABLE_SAFEC_LIB_SUPPORT
/* safec library */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif /* ENABLE_SAFEC_LIB_SUPPORT */

#ifdef FEATURE_MULTIDRM_SUPPORT
#include "mdrm_api.h"
#endif

#ifdef ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT
#include "hdivideo.h"
#include "dldcore.h"
#include "ndldmgw.h"
#endif /* ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT */

/* For MHDK on Win32 */
#define EXTERN_CLIENT_API
#include "client_cfg.h"

#ifdef FEATURE_APPSTORE
#include "appinfo.h"
#include "appcatalog.h"
#include "acmpaitdata.h"
#endif /* FEATURE_APPSTORE */

#define DEFAULT_IRUNIT_PROTOCOL                     (1) /*Should be greater than zero */
#define INVALID_STARTUP_SERVICE                     (0xFFFF)
#define DEFAULT_TXT_SUB_BG_TRANSPARENCY             (128)
#define INVALID_SLOT_NUMBER         (0xFF)

#ifdef ENABLE_MEDIA_GATEWAY
#define EVOLUTION_MEDIA_SERVER_STRING               "EvolutionMediaGateway"
#else
#define EVOLUTION_MEDIA_SERVER_STRING               "Evolution Media Server"
#endif /* ENABLE_MEDIA_GATEWAY */

#define DEFAULT_IP_UNICAST_URL                      "https://centaur01.astro.com.my/"

/* Video resolution/refresh rate mask parameters */
#define RESOLUTION_MASK       0xF0
#define REFRESH_RATE_MASK     0x0F
#define BIT_TO_SHIFT          (4)
#define SECONDS_PER_MINUTE      (60)
#define CLIENT_DEFAULT_DISCOVERY_TIMEOUT                     (3 * SECONDS_PER_MINUTE) /* 3 Minute */

#define DEFAULT_UPNP_MEDIASERVER_CONFIG_INFO \
    {(UBYTE *)"NDS", \
     (UBYTE *)"UPnP1.1 Compliant Media Server from NDS", \
     (UBYTE *)"Evolution Media Server", \
     (UBYTE *)"1.0", \
     (UBYTE *)EVOLUTION_MEDIA_SERVER_STRING, \
     {{"Evolution Media Client", "NDS"}, \
     2}}


#define DEFAULT_CLIENT_WIFI_AP_CONFIG_PARAMS_INFO\
    { (USHORT)WIFI_STANDARD_802_11_A | WIFI_STANDARD_802_11_N | WIFI_STANDARD_802_11_AC,\
      (UBYTE *)"MGW AP", \
      (ULONG)36,\
      (UBYTE)1,\
      {  (UBYTE) WIFI_ENCRYPTION_WPA | WIFI_ENCRYPTION_WPA2,\
         (UBYTE) WIFI_CIPHER_SUITE_TKIP,\
         (UBYTE) WIFI_CIPHER_SUITE_CCMP | WIFI_CIPHER_SUITE_GCMP,\
         (UBYTE) WIFI_AUTHENTICATION_SUITE_PSK\
      },\
      {  (UBYTE) WIFI_ENCRYPTION_WPA | WIFI_ENCRYPTION_WPA2,\
          .u.WPA = {1,{{9, (UBYTE *)"mgw123456"}}},\
      },\
      { (ULONG) WIFI_WPS_CONFIG_LABEL | WIFI_WPS_CONFIG_DISPLAY | WIFI_WPS_CONFIG_PUSH_BUTTON,\
        (USHORT) WIFI_WPS_STATE_CONFIGURED,\
        (UBYTE) 0,\
        (UBYTE *)"0000",\
        (UBYTE *)"MGW media server",\
        (UBYTE *)"1111",\
        (UBYTE) 4\
      }\
    }

#define INTERFACE_WLAN_0                         (1)
#define INTERFACE_WLAN_1                         (2)
#define INTERFACE_WLAN_0_POWER_ON      (1)
#define BLUETOOTH_RCU_NAME_MAX_LENGTH            (64)       /*!<  Maximum length of Bluetooth Device Name/ Friendly Name. \n  \b Example STB1, Phone1*/
#define RCU_OTA_BIN_DIR_MAX_LENGTH     (64)       /*!<  Maximum length of Bluetooth Remote OTA bin dir name. \n  \b Example /NDS/TP_SW*/


#define DEFAULT_CLIENT_WIFI_PREFERRED_AP_INTERFACE        {INTERFACE_WLAN_0,INTERFACE_WLAN_0_POWER_ON}

/* CLIENT_FONT_DEFS is defined with dummy values for Cruisecontrol compilation purpose */
#ifdef FEATURE_ALL
#define CLIENT_FONT_DEFS {NULL, NULL, 0, 0, 0, 0}
#endif

#define CLIENT_DEFAULT_EMM_REBOOT_WAIT_TIME 5


#define CLIENT_CONFIG_FILE_NAME                 "client.cfg"
#define DEFAULT_CLIENT_CFG_DATA_SECTION_LEN     64
#ifdef FEATURE_OPEN_APP_SUPPORT
#define CLIENT_FONT_DEF_SECTION_NAME "CLIENT_FONT_DEF_"
#define CLIENT_FONT_SECTION_NAME "CLIENT_FONT_"
#define FONT_SECTION_NAME_LENGTH 30
#define FONT_FILE_NAME_LENGTH 80
#define FONT_FACE_NAME_LENGTH 60
#define CLIENT_CFG_INVALID_PARM_VALUE_INT32 -1
#define CLIENT_CFG_INVALID_PARM_VALUE_UINT32 0xFFFF
#define FRONTEND_SECTION_NAME_LENGTH 30

#define CLIENT_USB_WHITELIST_DEVICE_SECTION_NAME "CLIENT_USB_WHITELIST_DEVICE_"
#define CLIENT_NETWORK_DEVICE_PRIORITY_LIST_SECTION_NAME "CLIENT_NETWORK_DEVICE_PRIORITY_LIST_DEVICE_"
#endif /* FEATURE_OPEN_APP_SUPPORT */

#ifndef CLIENT_CFG_DEFAULT_HOME_SCREEN_TIMEOUT
#define CLIENT_CFG_DEFAULT_HOME_SCREEN_TIMEOUT 60
#endif

#ifndef CLIENT_MAX_NUM_OF_EDITABLE_ENTRY_POINT_SLOTS
#define CLIENT_MAX_NUM_OF_EDITABLE_ENTRY_POINT_SLOTS 0
#endif
/* refer struct AUTO_STANDBY_REBOOT_CONFIG for more details */
#define AUTO_STANDBY_REBOOT_SECTION_NAME    "AUTO_STANDBY_REBOOT_CONFIG"
#define BOX_WAIT_TIME_IN_USER_STANDBY       "WAIT_TIME_IN_USER_STANDBY"
#define MINIMUM_STB_RUN_TIME_TO_REBOOT      "MINIMUM_STB_RUN_TIME"
#define MINIMUM_STANDBY_REBOOT_GUARD_TIME   "MINIMUM_REBOOT_GUARD_TIME"
#define MINIMUM_STB_RUN_TIME_CE             "MINIMUM_STB_RUN_TIME_CE"
#define REBOOT_CONFIRMATION_TIMEOUT         "REBOOT_CONFIRMATION_TIMEOUT"

#define AUTO_STANDBY_SECTION_NAME    "AUTO_STANDBY_CONFIG"
#define DEFAULT_TIME_OFFSET_VALUE    "CLIENT_DEFAULT_TIME_OFFSET_MINS"

#define DCSS_FILE_NAME_LENGTH 80
#define DCSS_VALUE_NAME_LENGTH 30

#define CLIENT_RANDOM_DELAY_DURATION        "CLIENT_RANDOM_DELAY_DURATION"

#define AUTO_STANDBY_DEFAULT_SETTINGS_SECTION_NAME  "AUTO_STANDBY_DEFAULT_SETTINGS"

#define DEFAULT_CLOUD_SYNC_FLAG             (E_NV_GSEX_CS_UI_LANG_BIT_MASK |\
                                                E_NV_GSEX_CS_AUDIO_LANG_BIT_MASK | \
                                                E_NV_GSEX_CS_SUBTITLE_LANG_BIT_MASK | \
                                                E_NV_GSEX_CS_SUBTITLE_PRESENT_BIT_MASK | \
                                                E_NV_GSEX_CS_FAVOURITE_CHANNEL_BIT_MASK | \
                                                E_NV_GSEX_CS_BLOCKED_CHANNEL_BIT_MASK | \
                                                E_NV_GSEX_CS_ADULT_FILTER_BIT_MASK | \
                                                E_NV_GSEX_CS_PARENTAL_RATING_BIT_MASK | \
                                                E_NV_GSEX_CS_DEPLOYMENTMODE_BIT_MASK)

/* This part is added to over-write the fonts used in different projects.
This is required for Droid Test framework */
#ifdef DROID_DEBUG

#ifdef CLIENT_FONT_DEFS
#undef CLIENT_FONT_DEFS

extern CORE_FONT STARF22_corefont;

/* Adding more fonts for Netfront Test Automation */
extern  CORE_FONT STARF24_corefont;
extern  CORE_FONT lte50543_corefont;
extern  CORE_FONT tt0180c__corefont;

/*STARF22_corefont is defined in : \MHC_ENGINES\MHC_DROID\application\native\code\font*/
#define CLIENT_FONT_DEFS \
    {&STARF22_corefont,  (UBYTE*)"StarFont",     CHARSET_ANSI,    20, FALSE, TRUE}, \
    {&lte50543_corefont, (UBYTE*)"TradeGothic",  CHARSET_UNICODE, 0,  FALSE, TRUE}, \
    {&tt0180c__corefont, (UBYTE*)"tt0180c_",     CHARSET_UNICODE, 28, FALSE, TRUE}, \
    {&STARF24_corefont,  (UBYTE*)"Star",         CHARSET_ANSI,    28, FALSE, TRUE}, \

#endif /*CLIENT_FONT_DEFS*/

#endif /*DROID_DEBUG*/

#define MAX_NDS_CAS_IDS_WHITE_LIST_SIZE     (20)

#define MAX_PARENTAL_MAPPING_TABLE_SIZE     (10)

#define DEFAULT_MAX_DIGIT_IN_CHANNEL_NUMBER   3

/* This section is to define the Randomization duration for different client */
#define DEFAULT_SOFTWARE_DOWNLOAD_STANDBY_REBOOT_DELAY    1800
#define DEFAULT_FAVOURITE_PERIODIC_CLOUD_SYNC_DELAY       1800
#define DEFAULT_NWM_CTAP_CLOUD_CONNECTIVITY_DELAY         20
#define DEFAULT_NWM_SAC_CONNECTIVITY_DELAY                5
#define DEFAULT_FAVOURITE_DEFAULT_CLOUD_SYNC_DELAY        60
#define DEFAULT_SWDL_BOOTSTRAP_DELAY                      120
#define DEFAULT_SEK_PERIODIC_UPDATE_DELAY                 1800
#define DEFAULT_SEK_IMMEDIATE_UPDATE_DELAY                100
#define DEFAULT_BAT_SYNC_DELAY                            1800
#define DEFAULT_SOFTWARE_DOWNLOAD_SNOOZE_DELAY            1800 /* default random delay used by EMM persistence download snooze timer */
#define DEFAULT_AUTO_STANDBY_DELAY                        0 /* default is 0, to disable Auto standby random delay support */

#define CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_BYTE -1

#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
#define DEFAULT_PREINTOTTAPPS_APP_VERSION_FAILURE_RERTY_COUNT       (3)
#define DEFAULT_PREINTOTTAPPS_APP_VERSION_FAILURE_RETRY_INTERVAL    (5) /* 5 min*/
#define DEFAULT_PREINTOTTAPPS_APP_VERSION_CACHE_INTERVAL            (18*60) /*18 hrs*/
#endif /*FEATURE_PRE_INTEGRATED_OTT_APPS*/

#ifndef ENABLE_SAFEC_LIB_SUPPORT
#define strncpy_s(dest, dmax, src, n)           strncpy(dest, src, n)
#endif

/* Default software download EMM expiry is 72 hours in min */
#define DEFAULT_SOFTWARE_DOWNLOAD_EMM_EXPIRY_DURATION   (72UL * 60UL)

/* Default parental system migration threshold values */
#define DEFAULT_PARENTAL_MIGRATION_OLD_SYSTEM_THRESHOLD      (15)
#define DEFAULT_PARENTAL_MIGRATION_NEW_SYSTEM_THRESHOLD      (17)

#ifndef MAX_CLIENT_CFG_FILE_HANDLE_LIST_SIZE
#define MAX_CLIENT_CFG_FILE_HANDLE_LIST_SIZE             16
#endif

#define INVALID_THREAD_ID                               0xFFU

/*-------------------------P R I V A T E    D A T A    T Y P E S---------------------------------*/
/* Used to store the grace period table from client configuration for IPPV and OPPV services */
typedef struct _GRACE_PERIOD_INFO {
    PPV_TYPE ppv_type;
    ULONG grace_period;
} GRACE_PERIOD_INFO;

#ifdef CLIENT_DEFAULT_IP_TUNING_DATA

typedef struct _CLIENT_IP_ADDRESS {
    UBYTE type;
    ULONG IPv4_Address;
    UBYTE IPv6_Address[IPV6_ADDRESS_LENGTH];
} CLIENT_IP_ADDRESS;

typedef struct
    _CLIENT_IP_DESC {
    UBYTE host_name_desc[MAX_HOST_NAME_LENGTH];
    CLIENT_IP_ADDRESS ip_addr;
} CLIENT_IP_DESC;
#endif

/*If configuration document or OCT support is not there in any of IPTV
project then
  engine needs to configure the default EMM and SI multicast address with core
.*/
#ifdef CLIENT_DEFAULT_MULTICAST_ADDRESS_INFO
typedef struct _CLIENT_IPADDRESS_AND_PORT
{
    CLIENT_IP_ADDRESS ipaddr;
    USHORT port;
}CLIENT_IPADDRESS_AND_PORT;

typedef struct _CLIENT_IP_MULTICAST_GROUP_INFO
{
    CLIENT_IPADDRESS_AND_PORT addr_list[
EPGE_MAX_IP_DEFAULT_MULTICAST_ADDR_LIST_SIZE];
    UBYTE           size;
    UBYTE           index;
}CLIENT_IP_MULTICAST_GROUP_INFO;

typedef struct _CLIENT_IP_MULTICAST_ADDRESS_INFO
{
    USHORT  info_type;
    CLIENT_IP_MULTICAST_GROUP_INFO ip_group_info;
}CLIENT_IP_MULTICAST_ADDRESS_INFO;

#endif /*CLIENT_DEFAULT_MULTICAST_ADDRESS_INFO*/

typedef struct _CATALOG_VIEW_INFO
{
    XFILTER_FUNC_TYPE filter_type;
    XSORT_FUNC_TYPE  sort_type;
} CATALOG_VIEW_INFO;

typedef struct _FOLDER_INFO
{
    BOOLEAN  is_locked;
    UBYTE folder_name[XTAG_MAX_TAG_NAME_LENGTH];
} FOLDER_INFO;

#ifdef CLIENT_HEVC_SERVICE_ALLOWED
    typedef struct _CLIENT_HEVC_SERVICE_CONFIG {
        BOOLEAN hevc_4k_service;
        BOOLEAN hevc_hd_service;
    }CLIENT_HEVC_SERVICE_CONFIG;
#endif

/* structure to hold dvb country code and the corresponding country name */
typedef struct _DVB_COUNTRY_CODE_COUNTRY_NAME
{
    COUNTRY_CODE    country_code;
    UBYTE           country_name[MAX_COUNTRY_NAME_LENGTH];
}DVB_COUNTRY_CODE_COUNTRY_NAME;

/* structure to to read the digital Lnb frequency configuration */
typedef struct _DIGITAL_LNB_FREQ_MAP_TABLE
{
    ULONG freq;
    ULONG lnb;
} DIGITAL_LNB_FREQ_MAP_TABLE;

typedef struct _IVP_PARENTAL_MAPPING_TABLE_
{
    UBYTE ivp_parental_value;
    UBYTE card_parental_value;
} IVP_PARENTAL_MAPPING_TABLE;

typedef struct _IVP_PARENTAL_MIGRATION_MAPPING_TABLE_
{
    UBYTE old_parental_threshold;
    UBYTE new_parental_threshold;
} IVP_PARENTAL_MIGRATION_MAPPING_TABLE;

typedef enum {
    PARENTAL_VALUE_0 = 0,
    PARENTAL_VALUE_9 = 9,
    PARENTAL_VALUE_10 = 10,
    PARENTAL_VALUE_11 = 11,
    PARENTAL_VALUE_12 = 12,
    PARENTAL_VALUE_13 = 13,
    PARENTAL_VALUE_14 = 14,
    PARENTAL_VALUE_15 = 15,
    PARENTAL_VALUE_16 = 16,
    PARENTAL_VALUE_17 = 17,
    PARENTAL_VALUE_18 = 18
} PARENTAL_VALUE;

typedef struct _CLIENT_CFG_FILE_HANDLE_INFO {
    UBYTE thread_id;
    SYSTEMCONFIG_HANDLE cfg_file_handle;
    ULONG cfg_file_handle_last_access_time;
}CLIENT_CFG_FILE_HANDLE_INFO;

/*-----------------------------S T A T I C    V A R I A B L E S----------------------------------*/
static OS_EVENT *f_client_cfg_semaphore = NULL;

#ifdef CLIENT_FONT_DEFS_EX
/* Font configuration defines styles and font family, so using the new structure to hold the data */
static CLIENT_FONT_EX f_ClientFonts[] = {CLIENT_FONT_DEFS_EX};
#elif defined (CLIENT_FONT_DEFS)
static CLIENT_FONT f_ClientFonts[] = {CLIENT_FONT_DEFS};
#endif

#ifdef CLIENT_ITV_EXCLUSIVE_FONT_DEFS_EX
/* Font configuration defines styles and font family, so using the new structure to hold the data */
static CLIENT_FONT_EX f_itv_ClientFonts[] = {CLIENT_ITV_EXCLUSIVE_FONT_DEFS_EX};
#elif defined(CLIENT_ITV_EXCLUSIVE_FONT_DEFS)
static CLIENT_FONT f_itv_ClientFonts[] = {CLIENT_ITV_EXCLUSIVE_FONT_DEFS};
#endif

#ifdef CLIENT_NW_DEV_PRIORITY_LIST
static NW_DEV_PRIORITY_LIST f_nw_dev_priority_list[] = {CLIENT_NW_DEV_PRIORITY_LIST};
#else
static NW_DEV_PRIORITY_LIST *f_nw_dev_priority_list = NULL;
static USHORT f_nw_dev_priority_list_size = 0;
#endif /* CLIENT_NW_DEV_PRIORITY_LIST */

static UBYTE *f_editable_entry_point_list = NULL;

#ifdef CLIENT_SATELLITE_ASTRO_ENTRY_POINTS
const static TRANSPORT_STREAM astro_ts_list1[] = {CLIENT_SATELLITE_ASTRO_ENTRY_POINTS};
#endif

#ifdef CLIENT_SATELLITE_DBS_ENTRY_POINTS
const static TRANSPORT_STREAM net_ts_list1[] = {CLIENT_SATELLITE_DBS_ENTRY_POINTS};
#endif

#ifdef CLIENT_SATELLITE1_TURKSAT_ENTRY_POINTS
const static TRANSPORT_STREAM network_1_ts[] = {CLIENT_SATELLITE1_TURKSAT_ENTRY_POINTS};
#endif

#ifdef CLIENT_CABLE1_STEPZERO_ENTRY_POINTS
static TRANSPORT_STREAM network_1_ts[] = {CLIENT_CABLE1_STEPZERO_ENTRY_POINTS};
#endif

#ifdef CLIENT_SATELLITE2_THOR_ENTRY_POINTS
const static TRANSPORT_STREAM network_2_ts[] = {CLIENT_SATELLITE2_THOR_ENTRY_POINTS};
#endif

#ifdef CLIENT_SATELLITE3_TELSTAR_ENTRY_POINTS
const static TRANSPORT_STREAM network_3_ts[] = {CLIENT_SATELLITE3_TELSTAR_ENTRY_POINTS};
#endif

#ifdef CLIENT_SATELLITE4_SIRIUS_ENTRY_POINTS
const static TRANSPORT_STREAM network_4_ts[] = {CLIENT_SATELLITE4_SIRIUS_ENTRY_POINTS};
#endif

#ifdef CLIENT_SATELLITE5_INTELSAT901_ENTRY_POINTS
const static TRANSPORT_STREAM network_5_ts[] = {CLIENT_SATELLITE5_INTELSAT901_ENTRY_POINTS};
#endif

#ifdef CLIENT_SATELLITE6_HOTBIRD_ENTRY_POINTS
const static TRANSPORT_STREAM network_6_ts[] = {CLIENT_SATELLITE6_HOTBIRD_ENTRY_POINTS};
#endif

#ifdef CLIENT_SATELLITE7_HISPASAT_ENTRY_POINTS
const static TRANSPORT_STREAM network_7_ts[] = {CLIENT_SATELLITE7_HISPASAT_ENTRY_POINTS};
#endif

#ifdef CLIENT_SATELLITE8_HELLASSAT2_ENTRY_POINTS
const static TRANSPORT_STREAM network_8_ts[] = {CLIENT_SATELLITE8_HELLASSAT2_ENTRY_POINTS};
#endif

#ifdef CLIENT_SATELLITE9_EUTELSATW3_ENTRY_POINTS
const static TRANSPORT_STREAM network_9_ts[] = {CLIENT_SATELLITE9_EUTELSATW3_ENTRY_POINTS};
#endif

#ifdef CLIENT_SATELLITE10_EUTELSATW2_ENTRY_POINTS
const static TRANSPORT_STREAM network_10_ts[] = {CLIENT_SATELLITE10_EUTELSATW2_ENTRY_POINTS};
#endif

#ifdef CLIENT_SATELLITE11_EUTELSATW1_ENTRY_POINTS
const static TRANSPORT_STREAM network_11_ts[] = {CLIENT_SATELLITE11_EUTELSATW1_ENTRY_POINTS};
#endif

#ifdef CLIENT_SATELLITE12_EUTELSATSEASAT_ENTRY_POINTS
const static TRANSPORT_STREAM network_12_ts[] = {CLIENT_SATELLITE12_EUTELSATSEASAT_ENTRY_POINTS};
#endif

#ifdef CLIENT_SATELLITE13_ATLANTICBIRD2_ENTRY_POINTS
const static TRANSPORT_STREAM network_13_ts[] = {CLIENT_SATELLITE13_ATLANTICBIRD2_ENTRY_POINTS};
#endif

#ifdef CLIENT_SATELLITE14_ASTRA_ENTRY_POINTS
const static TRANSPORT_STREAM network_14_ts[] = {CLIENT_SATELLITE14_ASTRA_ENTRY_POINTS};
#endif

#ifdef CLIENT_SATELLITE15_ASTRA3A_ENTRY_POINTS
const static TRANSPORT_STREAM network_15_ts[] = {CLIENT_SATELLITE15_ASTRA3A_ENTRY_POINTS};
#endif

#ifdef CLIENT_SATELLITE16_ASTRA2_ENTRY_POINTS
const static TRANSPORT_STREAM network_16_ts[] = {CLIENT_SATELLITE16_ASTRA2_ENTRY_POINTS};
#endif

#ifdef CLIENT_SATELLITE17_ARABSAT_ENTRY_POINTS
const static TRANSPORT_STREAM network_17_ts[] = {CLIENT_SATELLITE17_ARABSAT_ENTRY_POINTS};
#endif

#ifdef CLIENT_SATELLITE18_AMOS_ENTRY_POINTS
const static TRANSPORT_STREAM network_18_ts[] = {CLIENT_SATELLITE18_AMOS_ENTRY_POINTS};
#endif

#ifdef CLIENT_SATELLITE19_OTHER1
const static TRANSPORT_STREAM network_19_ts[] = {CLIENT_SATELLITE19_OTHER1};
#endif

#ifdef CLIENT_SATELLITE20_OTHER2
const static TRANSPORT_STREAM network_20_ts[] = {CLIENT_SATELLITE20_OTHER2};
#endif

#ifdef CLIENT_SATELLITE21_NONE
const static TRANSPORT_STREAM network_21_ts[] = {CLIENT_SATELLITE21_NONE};
#endif

#ifdef CLIENT_SATELLITE22_EUTELSATW3_MDU_TYPE_1_ENTRY_POINTS
const static TRANSPORT_STREAM network_22_ts[] = {CLIENT_SATELLITE22_EUTELSATW3_MDU_TYPE_1_ENTRY_POINTS};
#endif


#ifdef CLIENT_SATELLITE23_EUTELSATW3_MDU_TYPE_2_ENTRY_POINTS
const static TRANSPORT_STREAM network_23_ts[] = {CLIENT_SATELLITE23_EUTELSATW3_MDU_TYPE_2_ENTRY_POINTS};
#endif

/* To supports NILESAT Satellite into third party satellite list*/
#ifdef CLIENT_SATELLITE24_NILESAT_ENTRY_POINTS
const static TRANSPORT_STREAM network_24_ts[] = {CLIENT_SATELLITE24_NILESAT_ENTRY_POINTS};
#endif

#ifdef CLIENT_SATELLITE_25
const static TRANSPORT_STREAM network_25_ts[] = {CLIENT_SATELLITE_25};
#endif

#ifdef CLIENT_SATELLITE_26
const static TRANSPORT_STREAM network_26_ts[] = {CLIENT_SATELLITE_26};
#endif

#ifdef CLIENT_SATELLITE_27
const static TRANSPORT_STREAM network_27_ts[] = {CLIENT_SATELLITE_27};
#endif

#ifdef CLIENT_SATELLITE_28
const static TRANSPORT_STREAM network_28_ts[] = {CLIENT_SATELLITE_28};
#endif

#ifdef CLIENT_SATELLITE_29
const static TRANSPORT_STREAM network_29_ts[] = {CLIENT_SATELLITE_29};
#endif

#ifdef CLIENT_SATELLITE_30
const static TRANSPORT_STREAM network_30_ts[] = {CLIENT_SATELLITE_30};
#endif

#ifdef CLIENT_SATELLITE_31
const static TRANSPORT_STREAM network_31_ts[] = {CLIENT_SATELLITE_31};
#endif

#ifdef CLIENT_SATELLITE_32
const static TRANSPORT_STREAM network_32_ts[] = {CLIENT_SATELLITE_32};
#endif

#ifdef CLIENT_SATELLITE_33
const static TRANSPORT_STREAM network_33_ts[] = {CLIENT_SATELLITE_33};
#endif

#ifdef CLIENT_SATELLITE_34
const static TRANSPORT_STREAM network_34_ts[] = {CLIENT_SATELLITE_34};
#endif

#ifdef CLIENT_SATELLITE_35
const static TRANSPORT_STREAM network_35_ts[] = {CLIENT_SATELLITE_35};
#endif

#ifdef CLIENT_SATELLITE_36
const static TRANSPORT_STREAM network_36_ts[] = {CLIENT_SATELLITE_36};
#endif

#ifdef CLIENT_SATELLITE_37
const static TRANSPORT_STREAM network_37_ts[] = {CLIENT_SATELLITE_37};
#endif

#ifdef CLIENT_SATELLITE_38
const static TRANSPORT_STREAM network_38_ts[] = {CLIENT_SATELLITE_38};
#endif

#ifdef CLIENT_SATELLITE_39
const static TRANSPORT_STREAM network_39_ts[] = {CLIENT_SATELLITE_39};
#endif

#ifdef CLIENT_SATELLITE_40
const static TRANSPORT_STREAM network_40_ts[] = {CLIENT_SATELLITE_40};
#endif

#ifdef CLIENT_SATELLITE_41
const static TRANSPORT_STREAM network_41_ts[] = {CLIENT_SATELLITE_41};
#endif

#ifdef CLIENT_SATELLITE_42
const static TRANSPORT_STREAM network_42_ts[] = {CLIENT_SATELLITE_42};
#endif

#ifdef CLIENT_SATELLITE_43
const static TRANSPORT_STREAM network_43_ts[] = {CLIENT_SATELLITE_43};
#endif

#ifdef CLIENT_SATELLITE_44
const static TRANSPORT_STREAM network_44_ts[] = {CLIENT_SATELLITE_44};
#endif

#ifdef CLIENT_SATELLITE_45
const static TRANSPORT_STREAM network_45_ts[] = {CLIENT_SATELLITE_45};
#endif

/****************************************************************************/

/* home satellite */

#ifdef CLIENT_GTV_EUTELSAT_W3A_ENTRY_POINTS
const static TRANSPORT_STREAM network_GTV_W3A_ts[] = {CLIENT_GTV_EUTELSAT_W3A_ENTRY_POINTS};
#endif

#ifdef CLIENT_GTV_SESAT1_ENTRY_POINTS
const static TRANSPORT_STREAM network_GTV_Sesat_ts[] = {CLIENT_GTV_SESAT1_ENTRY_POINTS};
#endif

#ifdef CLIENT_GTV_EUTELSAT_W4_ENTRY_POINTS
const static TRANSPORT_STREAM network_GTV_W4_ts[] = {CLIENT_GTV_EUTELSAT_W4_ENTRY_POINTS};
#endif

#ifdef CLIENT_GTV_SATELLITE_SIRIUS4_ENTRY_POINTS
const static TRANSPORT_STREAM network_GTV_Sirius4_ts[] = {CLIENT_GTV_SATELLITE_SIRIUS4_ENTRY_POINTS};
#endif

#ifdef CLIENT_GTV_SATELLITE_SIRIUS4A_ENTRY_POINTS
const static TRANSPORT_STREAM network_GTV_Sirius4A_ts[] = {CLIENT_GTV_SATELLITE_SIRIUS4A_ENTRY_POINTS};
#endif

#ifdef CLIENT_GTV_W7_CENTRAL_AFRICA_ENTRY_POINTS
const static TRANSPORT_STREAM network_GTV_W7_Cntrl_Afirca_ts[] = {CLIENT_GTV_W7_CENTRAL_AFRICA_ENTRY_POINTS};
#endif


#ifdef CLIENT_GTV_W7_SOUTH_AFRICA_ENTRY_POINTS
const static TRANSPORT_STREAM network_GTV_W7_South_Afirca_ts[] = {CLIENT_GTV_W7_SOUTH_AFRICA_ENTRY_POINTS};
#endif

#ifdef CLIENT_GTV_HOME_USER_SAT_ENTRY_POINTS
const static TRANSPORT_STREAM network_GTV_Home_User_Sat_ts[] = {CLIENT_GTV_HOME_USER_SAT_ENTRY_POINTS};
#endif

/*----------- User Satellites  defined for FTA from LNB 2,3 & 4-------------- */

/* KBR - added unique entry for three GTV user satellites */
#ifdef CLIENT_GTV_USET_SAT_1
const static TRANSPORT_STREAM network_GTV_FTA_User_Sat1_ts[] = {CLIENT_GTV_USET_SAT_1};
#endif

#ifdef CLIENT_GTV_USET_SAT_2
const static TRANSPORT_STREAM network_GTV_FTA_User_Sat2_ts[] = {CLIENT_GTV_USET_SAT_2};
#endif

#ifdef CLIENT_GTV_USET_SAT_3
const static TRANSPORT_STREAM network_GTV_FTA_User_Sat3_ts[] = {CLIENT_GTV_USET_SAT_3};
#endif

#ifdef PREV_NVRAM_ITEM_DESCR_HATHWAY_CEPG
    const static NVRAM_ITEM_DESCR prev_nvram_descriptor_hathway_cepg[] = {PREV_NVRAM_ITEM_DESCR_HATHWAY_CEPG};
#endif

#ifdef PREV_NVRAM_ITEM_DESCR_DBSSDPVR_CEPG
    const static NVRAM_ITEM_DESCR prev_nvram_descriptor_dbsdpvr_cepg[] = {PREV_NVRAM_ITEM_DESCR_DBSSDPVR_CEPG};
#endif

#ifdef PREV_NVRAM_ITEM_DESCR_HATH_2_5
    const static NVRAM_ITEM_DESCR prev_nvram_descriptor_hath_2_5[] = {PREV_NVRAM_ITEM_DESCR_HATH_2_5};
#endif

#ifdef PREV_NVRAM_ITEM_DESCR_DEN_2_5
    const static NVRAM_ITEM_DESCR prev_nvram_descriptor_den_2_5[] = {PREV_NVRAM_ITEM_DESCR_DEN_2_5};
#endif

#ifdef PREV_NVRAM_ITEM_DESCR_DEN_14_1
    const static NVRAM_ITEM_DESCR prev_nvram_descriptor_den_14_1[] = PREV_NVRAM_ITEM_DESCR_DEN_14_1;
#endif /* PREV_NVRAM_ITEM_DESCR_HATH_14_1 */

#ifdef PREV_NVRAM_ITEM_DESCR_DEN_16_2
    const static NVRAM_ITEM_DESCR prev_nvram_descriptor_den_16_2[]  = PREV_NVRAM_ITEM_DESCR_DEN_16_2;
#endif /* PREV_NVRAM_ITEM_DESCR_DEN_16_2 */

#ifdef PREV_NVRAM_ITEM_DESCR_DEN_16_3
    const static NVRAM_ITEM_DESCR prev_nvram_descriptor_den_16_3[]  = PREV_NVRAM_ITEM_DESCR_DEN_16_3;
#endif /* PREV_NVRAM_ITEM_DESCR_DEN_16_3 */

#ifdef PREV_NVRAM_ITEM_DESCR_DEN_16_4
    const static NVRAM_ITEM_DESCR prev_nvram_descriptor_den_16_4[]  = PREV_NVRAM_ITEM_DESCR_DEN_16_4;
#endif /* PREV_NVRAM_ITEM_DESCR_DEN_16_4 */

#ifdef PREV_NVRAM_ITEM_DESCR_DEN_16_5
    const static NVRAM_ITEM_DESCR prev_nvram_descriptor_den_16_5[]  = PREV_NVRAM_ITEM_DESCR_DEN_16_5;
#endif /* PREV_NVRAM_ITEM_DESCR_DEN_16_5 */

#ifdef PREV_NVRAM_ITEM_DESCR_8_2
    const static NVRAM_ITEM_DESCR prev_nvram_descriptor_8_2[] = {PREV_NVRAM_ITEM_DESCR_8_2};
#endif

#ifdef PREV_NVRAM_ITEM_DESCR_8_3
    const static NVRAM_ITEM_DESCR prev_nvram_descriptor_8_3[] = {PREV_NVRAM_ITEM_DESCR_8_3};
#endif

#ifdef PREV_NVRAM_ITEM_DESCR_8_4
    const static NVRAM_ITEM_DESCR prev_nvram_descriptor_8_4[] = {PREV_NVRAM_ITEM_DESCR_8_4};
#endif

#ifdef PREV_NVRAM_ITEM_DESCR_8_5
    const static NVRAM_ITEM_DESCR prev_nvram_descriptor_8_5[] = {PREV_NVRAM_ITEM_DESCR_8_5};
#endif

/* GET HDZapper mapper start mapper. */
#ifdef PREV_NVRAM_ITEM_DESCR_9_2
    const static NVRAM_ITEM_DESCR prev_nvram_descriptor_9_2[] = {PREV_NVRAM_ITEM_DESCR_9_2};
#endif

#ifdef PREV_NVRAM_ITEM_DESCR_9_3
    const static NVRAM_ITEM_DESCR prev_nvram_descriptor_9_3[] = {PREV_NVRAM_ITEM_DESCR_9_3};
    const static MAPPER_STRUCT_RESIZE_INFO  struct_resize_info_9_3      = STRUCT_RESIZE_INFO_9_3;
#endif

#ifdef PREV_NVRAM_ITEM_DESCR_9_4
    const static NVRAM_ITEM_DESCR           prev_nvram_descriptor_9_4[] = {PREV_NVRAM_ITEM_DESCR_9_4};
    const static MAPPER_STRUCT_RESIZE_INFO  struct_resize_info_9_4      = STRUCT_RESIZE_INFO_9_4;
#endif

/* Number of elements for NVRAM Items NV_DOLBY_DIGITAL_SETTINGS and
NV_AUDIO_CONTROL got changed from 1-2 in E40.0.004 - D41.0.001. */
#ifdef GET_HD_ZAPPER_PREV_NVRAM_ITEM_DESCR_15_1
    const static NVRAM_ITEM_DESCR           prev_nvram_descriptor_15_1[] = {GET_HD_ZAPPER_PREV_NVRAM_ITEM_DESCR_15_1};
#endif

#ifdef GET_HD_ZAPPER_PREV_NVRAM_ITEM_DESCR_16_1
    const static NVRAM_ITEM_DESCR           prev_nvram_descriptor_16_1[] = {GET_HD_ZAPPER_PREV_NVRAM_ITEM_DESCR_16_1};
#endif
/* GET HDZapper mapper  end mapper. */

#ifdef PREV_NVRAM_ITEM_DESCR_14_6
    const static NVRAM_ITEM_DESCR prev_nvram_descriptor_14_6[] = {PREV_NVRAM_ITEM_DESCR_14_6};
#endif

#ifdef PREV_NVRAM_ITEM_DESCR_GET_SDPVR_CEPG
    const static NVRAM_ITEM_DESCR prev_nvram_descriptor_get_sdpvr_cepg[] = {PREV_NVRAM_ITEM_DESCR_GET_SDPVR_CEPG};
#endif

#ifdef PREV_NVRAM_ITEM_DESCR_GTV_COSHIP
    const static NVRAM_ITEM_DESCR prev_nvram_descriptor_gtv_coship[] = {PREV_NVRAM_ITEM_DESCR_GTV_COSHIP};
#endif

#ifdef DBS_PREV_NVRAM_ITEM_DESCR_1_1
    const static NVRAM_ITEM_DESCR prev_nvram_descriptor_DBSZapper_1_1[] = {DBS_PREV_NVRAM_ITEM_DESCR_1_1};
#endif /*DBS_PREV_NVRAM_ITEM_DESCR_1_1*/

#ifdef DBS_HD_ZAPPER_PREV_NVRAM_ITEM_DESCR_14_1
    const static NVRAM_ITEM_DESCR prev_nvram_descriptor_DBSZapper_14_1[] = {DBS_HD_ZAPPER_PREV_NVRAM_ITEM_DESCR_14_1};
#endif /*DBS_HD_ZAPPER_PREV_NVRAM_ITEM_DESCR_14_1*/

#ifdef DBS_HD_ZAPPER_PREV_NVRAM_ITEM_DESCR_14_2
    const static NVRAM_ITEM_DESCR prev_nvram_descriptor_DBSZapper_14_2[] = {DBS_HD_ZAPPER_PREV_NVRAM_ITEM_DESCR_14_2};
#endif /*DBS_HD_ZAPPER_PREV_NVRAM_ITEM_DESCR_14_2*/

#ifdef DBS_HD_ZAPPER_PREV_NVRAM_ITEM_DESCR_14_3
    const static NVRAM_ITEM_DESCR prev_nvram_descriptor_DBSZapper_14_3[] = {DBS_HD_ZAPPER_PREV_NVRAM_ITEM_DESCR_14_3};
#endif /*DBS_HD_ZAPPER_PREV_NVRAM_ITEM_DESCR_14_3*/

#ifdef DBS_HD_ZAPPER_PREV_NVRAM_ITEM_DESCR_14_4
    const static NVRAM_ITEM_DESCR prev_nvram_descriptor_DBSZapper_14_4[] = {DBS_HD_ZAPPER_PREV_NVRAM_ITEM_DESCR_14_4};
#endif /*DBS_HD_ZAPPER_PREV_NVRAM_ITEM_DESCR_14_4*/

#ifdef DBS_HD_PVR_PREV_NVRAM_ITEM_DESCR_1_1
    const static NVRAM_ITEM_DESCR prev_nvram_descriptor_DBSPVR_1_1[] = {DBS_HD_PVR_PREV_NVRAM_ITEM_DESCR_1_1};
#endif /*DBS_HD_PVR_PREV_NVRAM_ITEM_DESCR_1_1*/

#ifdef DBS_HD_PVR_PREV_NVRAM_ITEM_DESCR_1_2
    const static NVRAM_ITEM_DESCR prev_nvram_descriptor_DBSPVR_1_2[] = {DBS_HD_PVR_PREV_NVRAM_ITEM_DESCR_1_2};
#endif /*DBS_HD_PVR_PREV_NVRAM_ITEM_DESCR_1_2 */

#ifdef DBS_HD_PVR_PREV_NVRAM_ITEM_DESCR_2_0
    const static NVRAM_ITEM_DESCR prev_nvram_descriptor_DBSPVR_2_0[] = {DBS_HD_PVR_PREV_NVRAM_ITEM_DESCR_2_0};
#endif /*DBS_HD_PVR_PREV_NVRAM_ITEM_DESCR_2_0 */

#ifdef DBS_HD_PVR_PREV_NVRAM_ITEM_DESCR_2_2
    const static NVRAM_ITEM_DESCR prev_nvram_descriptor_DBSPVR_2_2[] = {DBS_HD_PVR_PREV_NVRAM_ITEM_DESCR_2_2};
#endif /*DBS_HD_PVR_PREV_NVRAM_ITEM_DESCR_2_2 */

#ifdef BHARTI_PREV_NVRAM_ITEM_DESCR_1_1
    const static NVRAM_ITEM_DESCR           bharti_prev_nvram_descriptor_1_1[] = {BHARTI_PREV_NVRAM_ITEM_DESCR_1_1};
    const static MAPPER_STRUCT_RESIZE_INFO  bharti_struct_resize_info_1_1       = BHARTI_STRUCT_RESIZE_INFO_1_1;
#endif

#ifdef BHARTI_PREV_NVRAM_ITEM_DESCR_15_1
    const static NVRAM_ITEM_DESCR           bharti_prev_nvram_descriptor_15_1[] = {BHARTI_PREV_NVRAM_ITEM_DESCR_15_1};
#endif

#ifdef ASTER_ZAPPER_PREV_NVRAM_ITEM_DESCR_3_1
    const static NVRAM_ITEM_DESCR           aster_zapper_prev_nvram_descriptor_3_1[] = {ASTER_ZAPPER_PREV_NVRAM_ITEM_DESCR_3_1};
#endif

#ifdef ASTER_ZAPPER_PREV_NVRAM_ITEM_DESCR_15_1
    const static NVRAM_ITEM_DESCR           aster_zapper_prev_nvram_descriptor_15_1[] = {ASTER_ZAPPER_PREV_NVRAM_ITEM_DESCR_15_1};
    const static MAPPER_STRUCT_RESIZE_INFO  aster_zapper_struct_resize_info_15_1        = ASTER_ZAPPER_STRUCT_RESIZE_INFO_15_1;
#endif

#ifdef ASTER_ZAPPER_PREV_NVRAM_ITEM_DESCR_15_2
    const static NVRAM_ITEM_DESCR           aster_zapper_prev_nvram_descriptor_15_2[] = {ASTER_ZAPPER_PREV_NVRAM_ITEM_DESCR_15_2};
#endif

#ifdef ASTER_ZAPPER_PREV_NVRAM_ITEM_DESCR_15_3
    const static NVRAM_ITEM_DESCR           aster_zapper_prev_nvram_descriptor_15_3[] = {ASTER_ZAPPER_PREV_NVRAM_ITEM_DESCR_15_3};
#endif

#ifdef ASTER_ZAPPER_PREV_NVRAM_ITEM_DESCR_15_4
    const static NVRAM_ITEM_DESCR           aster_zapper_prev_nvram_descriptor_15_4[] = {ASTER_ZAPPER_PREV_NVRAM_ITEM_DESCR_15_4};
    const static MAPPER_STRUCT_RESIZE_INFO  aster_zapper_struct_resize_info_15_4      = ASTER_ZAPPER_STRUCT_RESIZE_INFO_15_4;
#endif

#ifdef ASTER_PVR_PREV_NVRAM_ITEM_DESCR_14_2
    const static NVRAM_ITEM_DESCR           aster_pvr_prev_nvram_descriptor_14_2[] = {ASTER_PVR_PREV_NVRAM_ITEM_DESCR_14_2};
#endif

#ifdef ASTER_PVR_PREV_NVRAM_ITEM_DESCR_14_3
    const static NVRAM_ITEM_DESCR           aster_pvr_prev_nvram_descriptor_14_3[] = {ASTER_PVR_PREV_NVRAM_ITEM_DESCR_14_3};
#endif

#ifdef ASTER_PVR_PREV_NVRAM_ITEM_DESCR_14_4
    const static NVRAM_ITEM_DESCR           aster_pvr_prev_nvram_descriptor_14_4[] = {ASTER_PVR_PREV_NVRAM_ITEM_DESCR_14_4};
    const static MAPPER_STRUCT_RESIZE_INFO  aster_pvr_struct_resize_info_14_4      = ASTER_PVR_STRUCT_RESIZE_INFO_14_4;
#endif

#ifdef DFU_HD_PVR_PREV_NVRAM_ITEM_DESCR_2_1
    const static NVRAM_ITEM_DESCR prev_nvram_descriptor_DFUHDPvr_2_1[] = {DFU_HD_PVR_PREV_NVRAM_ITEM_DESCR_2_1};
#endif

#ifdef DFU_HD_PVR_PREV_NVRAM_ITEM_DESCR_16_3
const static NVRAM_ITEM_DESCR prev_nvram_descriptor_DFUHDPvr_16_3[] = {DFU_HD_PVR_PREV_NVRAM_ITEM_DESCR_16_3};
const static USHORT reset_list_16_3[]                               = CLIENT_ENTRY_POINT_RESET_LIST_16_3;
const static MAPPER_STRUCT_ITEM_ARRAY_INFO  ep_reset_items_16_3     = {&reset_list_16_3, CLIENT_ENTRY_POINT_RESET_LIST_SIZE_16_3};

const static USHORT insert_list_16_4[]                            = CLIENT_ENTRY_POINT_INSERT_LIST_16_4;
const static MAPPER_STRUCT_ITEM_ARRAY_INFO  ep_new_items_16_4     = {&insert_list_16_4, CLIENT_ENTRY_POINT_INSERT_LIST_SIZE_16_4};
#endif

/*GET IPPVR mapper*/
/* NVRAM Structure size for Entry Point is reduced from 125 bytes to 32 bytes. */
#ifdef GET_IP_PVR_PREV_NVRAM_ITEM_DESCR_14_1
    const static NVRAM_ITEM_DESCR           prev_nvram_descriptor_14_1[] = {GET_IP_PVR_PREV_NVRAM_ITEM_DESCR_14_1};
    const static MAPPER_STRUCT_RESIZE_INFO  struct_resize_info_14_1      = GET_IP_PVR_STRUCT_RESIZE_INFO_14_1;
#endif

/*GET IPZapper mapper*/
/* NVRAM Structure size for Entry Point is reduced from 125 bytes to 32 bytes. from E40.0.006 - D41.0.001. */
#ifdef GET_IP_ZAPPER_PREV_NVRAM_ITEM_DESCR_16_1
    const static NVRAM_ITEM_DESCR           prev_nvram_descriptor_16_1[] = {GET_IP_ZAPPER_PREV_NVRAM_ITEM_DESCR_16_1};
    const static MAPPER_STRUCT_RESIZE_INFO  struct_resize_info_16_1      = GET_IP_ZAPPER_STRUCT_RESIZE_INFO_16_1;
#endif

#ifdef SCTV_PREV_NVRAM_ITEM_DESCR_14_2
    const static NVRAM_ITEM_DESCR sctv_prev_nvram_descriptor_14_2[] = {SCTV_PREV_NVRAM_ITEM_DESCR_14_2};
#endif

/*This common nvram descriptor is used to get the project specific values from client.h*/
#ifdef CLIENT_NVRAM_ITEM_DESCR_1
    const static NVRAM_ITEM_DESCR client_nvram_item_descr_1[] = {CLIENT_NVRAM_ITEM_DESCR_1};
#endif

#ifdef CLIENT_NVRAM_ITEM_DESCR_2
    const static NVRAM_ITEM_DESCR client_nvram_item_descr_2[] = {CLIENT_NVRAM_ITEM_DESCR_2};
#endif

#ifdef CLIENT_NVRAM_ITEM_DESCR_3
    const static NVRAM_ITEM_DESCR client_nvram_item_descr_3[] = {CLIENT_NVRAM_ITEM_DESCR_3};
#endif

#ifdef CLIENT_NVRAM_ITEM_DESCR_4
    const static NVRAM_ITEM_DESCR client_nvram_item_descr_4[] = {CLIENT_NVRAM_ITEM_DESCR_4};
#endif

#ifdef CLIENT_NVRAM_ITEM_DESCR_5
    const static NVRAM_ITEM_DESCR client_nvram_item_descr_5[] = {CLIENT_NVRAM_ITEM_DESCR_5};
#endif

#ifdef CLIENT_NVRAM_ITEM_DESCR_6
    const static NVRAM_ITEM_DESCR client_nvram_item_descr_6[] = {CLIENT_NVRAM_ITEM_DESCR_6};
#endif

#ifdef CLIENT_NVRAM_ITEM_DESCR_7
    const static NVRAM_ITEM_DESCR client_nvram_item_descr_7[] = {CLIENT_NVRAM_ITEM_DESCR_7};
#endif

#ifdef CLIENT_NVRAM_ITEM_DESCR_8
    const static NVRAM_ITEM_DESCR client_nvram_item_descr_8[] = {CLIENT_NVRAM_ITEM_DESCR_8};
#endif

#ifdef CLIENT_NVRAM_ITEM_DESCR_9
    const static NVRAM_ITEM_DESCR client_nvram_item_descr_9[] = {CLIENT_NVRAM_ITEM_DESCR_9};
#endif

#ifdef CLIENT_NVRAM_ITEM_DESCR_10
    const static NVRAM_ITEM_DESCR client_nvram_item_descr_10[] = {CLIENT_NVRAM_ITEM_DESCR_10};
#endif

#ifdef CLIENT_NVRAM_ITEM_DESCR_11
    const static NVRAM_ITEM_DESCR client_nvram_item_descr_11[] = {CLIENT_NVRAM_ITEM_DESCR_11};
#endif

#ifdef CLIENT_NVRAM_ITEM_DESCR_12
    const static NVRAM_ITEM_DESCR client_nvram_item_descr_12[] = {CLIENT_NVRAM_ITEM_DESCR_12};
#endif

#ifdef CLIENT_NVRAM_ITEM_DESCR_13
    const static NVRAM_ITEM_DESCR client_nvram_item_descr_13[] = {CLIENT_NVRAM_ITEM_DESCR_13};
#endif

#ifdef CLIENT_NVRAM_ITEM_DESCR_14
    const static NVRAM_ITEM_DESCR client_nvram_item_descr_14[] = {CLIENT_NVRAM_ITEM_DESCR_14};
#endif

#ifdef CLIENT_NVRAM_ITEM_DESCR_15
    const static NVRAM_ITEM_DESCR client_nvram_item_descr_15[] = {CLIENT_NVRAM_ITEM_DESCR_15};
#endif

/*This common resize descriptor is used to get the project specific nvram resize from client.h*/
#ifdef CLIENT_STRUCT_RESIZE_INFO_1
    const static MAPPER_STRUCT_RESIZE_INFO  client_struct_resize_info_1 = CLIENT_STRUCT_RESIZE_INFO_1;
#endif

#ifdef CLIENT_STRUCT_RESIZE_INFO_2
    const static MAPPER_STRUCT_RESIZE_INFO  client_struct_resize_info_2 = CLIENT_STRUCT_RESIZE_INFO_2;
#endif

#ifdef CLIENT_STRUCT_RESIZE_INFO_3
   const static MAPPER_STRUCT_RESIZE_INFO  client_struct_resize_info_3 = CLIENT_STRUCT_RESIZE_INFO_3;
#endif

#ifdef CLIENT_STRUCT_RESIZE_INFO_4
    const static MAPPER_STRUCT_RESIZE_INFO  client_struct_resize_info_4 = CLIENT_STRUCT_RESIZE_INFO_4;
#endif

#ifdef CLIENT_STRUCT_RESIZE_INFO_5
    const static MAPPER_STRUCT_RESIZE_INFO  client_struct_resize_info_5 = CLIENT_STRUCT_RESIZE_INFO_5;
#endif

/* This common insertion descriptors are used to get the project specific entry
   point index where the new EP's need to be inserted */
#ifdef CLIENT_NVRAM_ENTRY_POINT_INSERT_LIST_1
    const static USHORT insert_list_1[] = CLIENT_NVRAM_ENTRY_POINT_INSERT_LIST_1;
    const static MAPPER_STRUCT_ITEM_ARRAY_INFO client_ep_new_items_1 = {&insert_list_1, CLIENT_NVRAM_ENTRY_POINT_INSERT_LIST_SIZE_1};
#endif

#ifdef CLIENT_NVRAM_ENTRY_POINT_INSERT_LIST_2
    const static USHORT insert_list_2[] = CLIENT_NVRAM_ENTRY_POINT_INSERT_LIST_2;
    const static MAPPER_STRUCT_ITEM_ARRAY_INFO client_ep_new_items_2 = {&insert_list_2, CLIENT_NVRAM_ENTRY_POINT_INSERT_LIST_SIZE_2};
#endif

#ifdef CLIENT_NVRAM_ENTRY_POINT_INSERT_LIST_3
    const static USHORT insert_list_3[] = CLIENT_NVRAM_ENTRY_POINT_INSERT_LIST_3;
    const static MAPPER_STRUCT_ITEM_ARRAY_INFO client_ep_new_items_3 = {&insert_list_3, CLIENT_NVRAM_ENTRY_POINT_INSERT_LIST_SIZE_3};
#endif

#ifdef CLIENT_NVRAM_ENTRY_POINT_INSERT_LIST_4
    const static USHORT insert_list_4[] = CLIENT_NVRAM_ENTRY_POINT_INSERT_LIST_4;
    const static MAPPER_STRUCT_ITEM_ARRAY_INFO client_ep_new_items_4 = {&insert_list_4, CLIENT_NVRAM_ENTRY_POINT_INSERT_LIST_SIZE_4};
#endif

#ifdef CLIENT_NVRAM_ENTRY_POINT_INSERT_LIST_5
    const static USHORT insert_list_5[] = CLIENT_NVRAM_ENTRY_POINT_INSERT_LIST_5;
    const static MAPPER_STRUCT_ITEM_ARRAY_INFO client_ep_new_items_5 = {&insert_list_5, CLIENT_NVRAM_ENTRY_POINT_INSERT_LIST_SIZE_5};
#endif

/* Below common nvram reset list info can be used to retrieve the nvram reset settings from client module
to reset specific index of entry point in nvram */
#ifdef CLIENT_NVRAM_ENTRY_POINT_RESET_LIST_1
    const static USHORT reset_list_1[] = CLIENT_NVRAM_ENTRY_POINT_RESET_LIST_1;
    const static MAPPER_STRUCT_ITEM_ARRAY_INFO client_ep_reset_items_1 = {&reset_list_1, CLIENT_NVRAM_ENTRY_POINT_RESET_LIST_SIZE_1};
#endif

#ifdef CLIENT_NVRAM_ENTRY_POINT_RESET_LIST_2
    const static USHORT reset_list_2[] = CLIENT_NVRAM_ENTRY_POINT_RESET_LIST_2;
    const static MAPPER_STRUCT_ITEM_ARRAY_INFO client_ep_reset_items_2 = {&reset_list_2, CLIENT_NVRAM_ENTRY_POINT_RESET_LIST_SIZE_2};
#endif

#ifdef CLIENT_NVRAM_ENTRY_POINT_RESET_LIST_3
    const static USHORT reset_list_3[] = CLIENT_NVRAM_ENTRY_POINT_RESET_LIST_3;
    const static MAPPER_STRUCT_ITEM_ARRAY_INFO client_ep_reset_items_3 = {&reset_list_3, CLIENT_NVRAM_ENTRY_POINT_RESET_LIST_SIZE_3};
#endif

#ifdef CLIENT_NVRAM_ENTRY_POINT_RESET_LIST_4
    const static USHORT reset_list_4[] = CLIENT_NVRAM_ENTRY_POINT_RESET_LIST_4;
    const static MAPPER_STRUCT_ITEM_ARRAY_INFO client_ep_reset_items_4 = {&reset_list_4, CLIENT_NVRAM_ENTRY_POINT_RESET_LIST_SIZE_4};
#endif

#ifdef CLIENT_NVRAM_ENTRY_POINT_RESET_LIST_5
    const static USHORT reset_list_5[] = CLIENT_NVRAM_ENTRY_POINT_RESET_LIST_5;
    const static MAPPER_STRUCT_ITEM_ARRAY_INFO client_ep_reset_items_5 = {&reset_list_5, CLIENT_NVRAM_ENTRY_POINT_RESET_LIST_SIZE_5};
#endif

    /* Below common nvram reset list info can be used to retrieve the nvram reset settings from client module
    to reset specific index of array in nvram */
#ifdef CLIENT_NVRAM_RESET_LIST_INFO_1
    const static USHORT reset_array_list_1[] = CLIENT_RESET_LIST_1;
    const static MAPPER_STRUCT_ITEM_ARRAY_INFO reset_array_info_1 = {&reset_array_list_1, CLIENT_RESET_LIST_SIZE_1};
#endif

#ifndef CLIENT_SE_CONFIG_PARAMS
#define CLIENT_SE_CONFIG_PARAMS \
/*  autofav_list_size, min_threshold_time, idle_time, data_overwrite_duration*/ \
10, 5, 120, 4, \
/*SE_CH_CHANGE_WEIGHTAGE:- weightage_mask, weightage_of_duration, weightage_of_hit, weightage_of_start_time*/ \
{AF_CH_VIEWING_DATA_MASK_ALL, 2, 3, 1}, \
/*SE_CH_CHANGE_WEEK_IMPORTANCE:- size, week_importance,*/ \
{4, {1, 2, 3, 4}}, \
/*min_persist_duration*/ \
5
#endif

#ifndef CLIENT_SE_SERV_SUPRESSION_LIST
#define CLIENT_SE_SERV_SUPRESSION_LIST 0, {{0,0,0}}
#endif
#ifndef CLIENT_SE_SERVICE_TYPE_SUPRESSION_LIST
#define CLIENT_SE_SERVICE_TYPE_SUPRESSION_LIST 0, {0}
#endif
#ifndef CLIENT_SE_GENRE_SUPRESSION_LIST
#define CLIENT_SE_GENRE_SUPRESSION_LIST 0, {0}
#endif

static bool f_se_config_loaded = false;
static STAT_ENG_CONFIG_PARAMS f_client_se_config_param = {0};
static STAT_ENG_SERVICE_SUPPRESSION_LIST f_se_serv_suppression_list = {0};
static STAT_ENG_GENRE_SUPPRESSION_LIST f_se_genre_suppression_list = {0};
static STAT_ENG_SERVICE_TYPE_SUPPRESSION_LIST f_se_service_type_suppression_list = {0};

#ifdef CLIENT_SE_GENRE_COMBINATIONS
static const STAT_ENG_GENRE_COMBOS f_se_all_genres[] = {CLIENT_SE_GENRE_COMBINATIONS};
#endif


#ifdef CLIENT_ONS_PCN_ORDERING_RANGE
static ONS_CLIENT_PCN_ORDERING_RANGE f_ons_client_pcn_range[] = { CLIENT_ONS_PCN_ORDERING_RANGE };
#endif

#ifdef CLIENT_DEFAULT_SATELLITE_TUNING_DATA
SATELLITE_DELIVERY f_SatTuningData[] = { CLIENT_DEFAULT_SATELLITE_TUNING_DATA };
#endif

#ifdef CLIENT_DCSS_CONFIRMATION_TUNING_DATA
SATELLITE_DELIVERY f_SatDCSSConfirmTuningData[] = { CLIENT_DCSS_CONFIRMATION_TUNING_DATA };
#endif

#ifdef CLIENT_AUTO_HW_TEST_SETTINGS
AUTO_HW_TEST_SETTINGS f_Auto_hw_test_settings = CLIENT_AUTO_HW_TEST_SETTINGS;
#endif

#ifdef CLIENT_DEFAULT_CABLE_TUNING_DATA
CABLE_DELIVERY f_CabTuningData[] = { CLIENT_DEFAULT_CABLE_TUNING_DATA };
#endif

#ifdef CLIENT_DEFAULT_IP_TUNING_DATA
IP_DELIVERY f_IPTuningData[] = { CLIENT_DEFAULT_IP_TUNING_DATA };
CLIENT_IP_DESC f_IPDesc[] = { CLIENT_DEFAULT_IP_DESC };
#endif

#ifdef CLIENT_DEFAULT_MULTICAST_HOSTS
MULTICAST_HOST_NAME_PORT f_multicastHostNameAndPort[] = { CLIENT_DEFAULT_MULTICAST_HOSTS };
#endif

#ifdef CLIENT_DEFAULT_SATCR_DEVICE_INFO
SATCR_DEVICE_MODE_PORT f_satcr_device_mode_port[] = { CLIENT_DEFAULT_SATCR_DEVICE_INFO };
#endif

#ifdef CLIENT_DEFAULT_TERRESTRIAL_TUNING_DATA
TERRESTRIAL_DELIVERY f_client_ter_tuning_data[] = { CLIENT_DEFAULT_TERRESTRIAL_TUNING_DATA };
#endif

#ifdef CLIENT_DEFAULT_TERRESTRIAL_2_TUNING_DATA
T2_TERRESTRIAL_DELIVERY f_client_ter_2_tuning_data[] = { CLIENT_DEFAULT_TERRESTRIAL_2_TUNING_DATA };
#endif

#ifdef CLIENT_SUPERLNB_SATELLITE_TUNING_DATA
SATELLITE_DELIVERY f_SatTuningData_superlnb[] = { CLIENT_SUPERLNB_SATELLITE_TUNING_DATA };
#endif

static CLIENT_NETWORK_CONFIG *f_client_default_network_config = NULL;

static CLIENT_NETWORK_INFO *f_client_network_info = NULL;

#ifdef CLIENT_DHCP_VENDOR_CLASS_ID
static DHCP_VENDOR_CLASS_ID_INFO dhcp_VendorClassId[] = {CLIENT_DHCP_VENDOR_CLASS_ID};
#else
static DHCP_VENDOR_CLASS_ID_INFO dhcp_VendorClassId[] = {{0}};
#endif

#ifdef CLIENT_DEFAULT_MULTICAST_ADDRESS_INFO
CLIENT_IP_MULTICAST_ADDRESS_INFO f_Ipmulticast_info[] = { CLIENT_DEFAULT_MULTICAST_ADDRESS_INFO };
#endif /*CLIENT_DEFAULT_MULTICAST_ADDRESS_INFO*/

#ifdef CLIENT_COUNTRY_CODE_COUNTRY_NAME_MAPPER
static DVB_COUNTRY_CODE_COUNTRY_NAME f_client_country_code_country_name_mapper[] = {CLIENT_COUNTRY_CODE_COUNTRY_NAME_MAPPER};
#endif

#ifdef CLIENT_DIGITAL_LNB_NORTH_H_CONFIG
DIGITAL_LNB_FREQ_MAP_TABLE f_client_digitallnb_north_h_config[] = {CLIENT_DIGITAL_LNB_NORTH_H_CONFIG};
#endif
#ifdef CLIENT_DIGITAL_LNB_NORTH_V_CONFIG
DIGITAL_LNB_FREQ_MAP_TABLE f_client_digitallnb_north_v_config[] = {CLIENT_DIGITAL_LNB_NORTH_V_CONFIG};
#endif
#ifdef CLIENT_DIGITAL_LNB_SOUTH_H_CONFIG
DIGITAL_LNB_FREQ_MAP_TABLE f_client_digitallnb_south_h_config[] = {CLIENT_DIGITAL_LNB_SOUTH_H_CONFIG};
#endif
#ifdef CLIENT_DIGITAL_LNB_SOUTH_V_CONFIG
DIGITAL_LNB_FREQ_MAP_TABLE f_client_digitallnb_south_v_config[] = {CLIENT_DIGITAL_LNB_SOUTH_V_CONFIG};
#endif


static SATELLITE_DELIVERY *f_client_cfg_sat_dcss_confirm_Tuning_Data = NULL;
static int32_t f_client_cfg_dcss_sat_max_entry_points = -1;
static int32_t f_client_cfg_dcss_wait_time  = -1;
static int32_t f_client_cfg_dcss_random_wait_time  = -1;
static STORAGE_ODU_REPROGRAM_INFO *f_client_cfg_dcss_default_reprogrm_info = NULL;

static int32_t f_dcss_lnb_reprogram_count = -1;
static int32_t f_dcss_lnb_reprogram_order [DCSS_VENDOR_MAX]  = {-1};

#ifdef CLIENT_WHITE_LISTED_DEVICE_LIST
static CLIENT_USB_DEVICE_INFORMATION f_device_list[] =  {CLIENT_WHITE_LISTED_DEVICE_LIST};
#endif

static CLIENT_CFG_FILE_HANDLE_INFO f_client_cfg_file_handle_info_list[MAX_CLIENT_CFG_FILE_HANDLE_LIST_SIZE]={0};
static int32_t f_client_cfg_dcss_switch_point = -1;
static DCSS_REPROGRAMMING_CONFIGURATION *f_client_cfg_dcss_reprogramming_config = NULL;

#ifdef FEATURE_OPEN_APP_SUPPORT
static SATELLITE_DELIVERY *f_client_cfg_sat_Tuning_Data = NULL;
static UBYTE *f_client_cfg_sat_entry_point_names = NULL;
static LNB_CONFIG_EX        *f_lnb_config_ex = NULL;

static int32_t f_client_cfg_sat_max_entry_points = -1;
static int32_t f_client_cfg_lnb_config_max_indexs = -1;
static USHORT f_client_cfg_ntw_id_count = -1;
static USHORT *f_client_cfg_ntw_ids = NULL;
static int32_t f_client_cfg_startup_entry_point_index = -1;
static int32_t f_client_cfg_test_network_id = -1;
static int32_t f_client_cfg_is_auto_scan_on_startup_enabled = -1;
static int32_t f_client_cfg_is_default_adult_filtering_setting_enabled = -1;
static int32_t f_client_cfg_default_BSLCOMM_tableID = -1;
static bool f_client_cfg_force_sync_flag = false;
static CLOUD_SYNC_FEATURE_MASK f_client_cfg_cloud_sync_feature_mask = CLOUD_SYNC_FEATURE_MASK_ALL;
static int32_t f_client_cfg_local_pvr_enable_status = -1;
static int32_t f_client_cfg_default_is_whitelist_enabled = -1;
static bool f_client_cfg_green_factory_flag = false;

static int32_t f_client_cfg_default_client_font_defs_count = CLIENT_CFG_INVALID_PARM_VALUE_INT32;
static CLIENT_FONT_EX *gClientCfgDynamicFontDefs = NULL;

static int32_t f_client_cfg_default_client_font_count = CLIENT_CFG_INVALID_PARM_VALUE_INT32;
static SUBTITLE_FONTS *gClientCfgDynamic_font_list = NULL;
static int32_t f_client_cfg_default_reboot_wait_time = CLIENT_DEFAULT_EMM_REBOOT_WAIT_TIME;
static SERVICE_CHANNEL_NUM f_client_cfg_default_startup_channel_number = CLIENT_CFG_INVALID_PARM_VALUE_UINT32;

static UBYTE f_client_cfg_num_audio_pref_lang = 0;
static ISO639 *f_client_cfg_audio_pref_lang = NULL;
static UBYTE f_client_cfg_num_subtitle_pref_lang = 0;
static ISO639 *f_client_cfg_subtitle_pref_lang = NULL;
static uint32_t f_client_cfg_acc_bal_display_bit_pos = CLIENT_CFG_INVALID_PARM_VALUE_UINT32;
static uint32_t f_client_cfg_acc_bal_calculate_bit_pos = CLIENT_CFG_INVALID_PARM_VALUE_UINT32;
static char f_client_cfg_rcu_name[BLUETOOTH_RCU_NAME_MAX_LENGTH]={0};
static char f_client_cfg_rcu_ota_bin_dir[RCU_OTA_BIN_DIR_MAX_LENGTH] = { 0 };
static BLUETOOTH_CONFIG f_client_cfg_bluetooth = {0};
static bool f_client_cfg_is_interactive_for_unhandled_viewing_problem_supported = false;
static int32_t f_client_cfg_interactive_exit_viewing_problems = -1;

static CLIENT_USB_DEVICE_INFORMATION f_client_cfg_device_list[MAX_WHITELIST_URL] =  {0};
static int32_t f_client_cfg_eitpf_scheduling_mode = CLIENT_CFG_INVALID_PARM_VALUE_INT32;

static KEY_MAPPING_INFO *f_key_mapping_info_list = NULL;
static BYTE f_client_cfg_key_map_count = -1;

static ULONG *f_virtual_key_event_list = NULL;
static BYTE f_client_cfg_virtual_key_count = -1;

static ULONG *f_itv_exit_key_list = NULL;
static BYTE f_client_cfg_exit_key_count = -1;
static PERSISTENT_AUTO_STANDBY_CONTROL *f_client_cfg_auto_standby_control = NULL;
static BOOLEAN f_is_rcu_sw_update_supported = FALSE;
static BOOLEAN f_rcu_sw_update_roll_fwd_enabled = FALSE;
static uint32_t f_get_discovery_timeout = CLIENT_DEFAULT_DISCOVERY_TIMEOUT;
static FRONTEND_CONFIGURATION *gs_frontend_config;
static uint32_t               gs_no_of_frontends = CLIENT_CFG_INVALID_PARM_VALUE_UINT32;
static USHORT *f_client_cfg_satcr_device_config_index_list = NULL;
static BYTE f_client_cfg_satcr_device_config_count = -1;

/*Timezone related data start*/
static ULONG f_client_cfg_tz_max_supported_country = 0;
static UBYTE f_client_cfg_tz_softlink_path[TIMEZONE_SOFTLINK_LENGTH_MAX+1]  = {0};
static UBYTE f_client_cfg_tz_prefix_path[TIMEZONE_PREFIX_LENGTH_MAX+1] = {0};
static TIME_ZONE_COUNTRY_DATA *f_client_cfg_tz_country_data = NULL;
/*Timezone related data end*/
static uint32_t f_total_no_of_lnb_modes = CLIENT_CFG_INVALID_PARM_VALUE_UINT32;
static uint32_t *f_live_tuner_reserved_lnb_modes = NULL;
static int32_t f_client_cfg_wifi_auto_switch_delay_duration = CLIENT_CFG_INVALID_PARM_VALUE_INT32;
static BOOLEAN f_is_user_profile_enabled = FALSE;
static BOOLEAN f_is_vendor_id_ignored = FALSE;
/* Static variable to store the transient signal lock status configuration */
static BOOLEAN f_is_transient_signal_lock_status_enabled = FALSE;
#endif /* FEATURE_OPEN_APP_SUPPORT */

static BYTE f_client_cfg_nb_ebitable_entry_points = -1;
static int32_t f_client_cfg_home_screen_tmeout = -1;
static BYTE f_client_cfg_nb_netwok_info_points = -1;
static BYTE f_client_default_network_config_size = -1;
static BYTE f_client_cfg_default_lnb_mode = -1;
static int32_t f_client_cfg_default_video_mode = -1;
static BYTE f_client_cfg_parental_mapping_table_size = -1;
static IVP_PARENTAL_MAPPING_TABLE f_client_cfg_parental_mapping_table[MAX_PARENTAL_MAPPING_TABLE_SIZE] = {0};
static UBYTE f_client_cfg_parental_mig_map_table_size = 0xFF;
static IVP_PARENTAL_MIGRATION_MAPPING_TABLE f_client_cfg_parental_mig_map_table[MAX_PARENTAL_MIGRATION_MAPPING_TABLE_SIZE] = {0};
static BYTE f_client_cfg_ons_storage_type = -1;
static BYTE f_client_cfg_default_percentage_volume_level = -1;
static BYTE f_client_cfg_max_nds_cas_id_white_list_size = -1;
#ifdef FEATURE_OPEN_APP_SUPPORT
static USHORT f_client_cfg_nds_cas_id_white_list[MAX_NDS_CAS_IDS_WHITE_LIST_SIZE] = {0};
#elif defined CLIENT_NDS_CAS_WHITE_LIST
static USHORT f_client_cfg_nds_cas_id_white_list[] = CLIENT_NDS_CAS_WHITE_LIST;
#endif
static int32_t f_client_cfg_fta_base_channel_no = -1;
static bool f_client_cfg_secure_video_pipeline_flag = false;
static BOOLEAN f_client_cfg_user_agent_with_stb_identity_flag = FALSE;
static bool f_client_cfg_ttml_fontsize_used = false;
static BOOLEAN f_isSCDDeliverySystemUsed = FALSE;
static BOOLEAN f_isNativeSystemUIEnabled = FALSE;
static BOOLEAN f_isConnectedBlockedChannelImplEnabled = FALSE;
static int32_t f_client_cfg_max_digit_in_channel_number = -1;
static int32_t f_client_cfg_is_notify_services_found_per_ts = -1;
static bool f_client_is_DCSS_LNB_reprogram_scan_required = FALSE;
static BOOLEAN f_client_dolby_status_from_mw = FALSE;
static int32_t f_client_cfg_linkage_type = -1;
static BOOLEAN f_client_wifi_ap_bssid_any = FALSE;
static BOOLEAN f_client_wifi_ap_info_without_mac = FALSE;
static BOOLEAN f_client_voddai_playpreroll_onresume_flag = FALSE;
static bool f_client_is_TS_based_service_filtering_enabled = FALSE;
static int32_t f_client_cfg_lang_enable_value = -1;
static int32_t f_client_cfg_lang_enable_linkage_type = -1;
static int32_t f_client_cfg_BL2_version_with_wifi_mesh_support = 0;
static ULONG f_client_cfg_default_cloud_sync_mask = 0U;
static BOOLEAN f_client_check_prov_update = FALSE;
static BOOLEAN f_is_sw_download_emm_from_persist_enabled = FALSE;
static BOOLEAN f_is_sw_download_emm_from_ram_enabled = FALSE;
#ifdef FEATURE_APPSTORE
static BOOLEAN f_pait_ep_names_read = FALSE;
static BOOLEAN f_pait_tuning_data_read = FALSE;
static STATUS f_acm_ep_read_status = OK;
static STATUS f_acm_tuning_read_status = OK;
#endif /* FEATURE_APPSTORE */


/*--------------------------P R I V A T E    F U N C T I O N S-----------------------------------*/
#ifdef CLIENT_MAX_NETWORK_INFO_POINTS
static BOOLEAN FindClientNetwork(USHORT network_id, USHORT *found_net_index);
#endif

#ifdef CLIENT_FEATURE_LIST_SUPPORTED_IN_CARD_LESS
CLIENT_FEATURE_IN_CARD_LESS  cardless_feature[] = CLIENT_FEATURE_LIST_SUPPORTED_IN_CARD_LESS;
#endif

#ifdef CLIENT_DEFAULT_DOWNLOAD_IP_TUNING_DATA
IP_DELIVERY    f_DldIPTuningData   =  CLIENT_DEFAULT_DOWNLOAD_IP_TUNING_DATA;
CLIENT_IP_DESC f_DldIPDesc         =  CLIENT_DEFAULT_DOWNLOAD_IP_DESC;
#endif

static UBYTE       *f_ipunicast_default_url = NULL;
static USHORT      f_ipunicast_default_version;
static bool        f_ipunicast_params_read = FALSE;

#ifdef CORE_CONFIG_TABLE_ARRAY
/* Config tables for Null Consumer Xconnection on IP frontend*/
#if defined(CLIENT_IPTV_NEWTS_TABLE_ARRAY_NULL)
USHORT IPTV_NEWTS_TABLE_ARRAY_NULL[] = CLIENT_IPTV_NEWTS_TABLE_ARRAY_NULL;
#else
USHORT IPTV_NEWTS_TABLE_ARRAY_NULL[] = {TDT_TABLE,OOB_TABLE, TOT_TABLE, PDT_TABLE};
#endif

#ifdef CLIENT_IPTV_UPDATE_COMMON_TABLE
USHORT IPTV_UPDATE_COMMON_TABLE[] = CLIENT_IPTV_UPDATE_COMMON_TABLE;
#else
USHORT IPTV_UPDATE_COMMON_TABLE[] = {TDT_TABLE, TOT_TABLE, OOB_TABLE, PDT_TABLE};
#endif
#endif /* CORE_CONFIG_TABLE_ARRAY */

/* when ever new client is added should add the corresponding default delay default_client_delay[] */
const static char* f_client_section_name[] ={
    "CLIENT_SOFTWARE_DOWNLOAD_STANDBY_REBOOT_DELAY",
    "CLIENT_FAVOURITE_PERIODIC_CLOUD_SYNC_DELAY",
    "CLIENT_NWM_CTAP_CLOUD_CONNECTIVITY_DELAY",
    "CLIENT_NWM_SAC_CONNECTIVITY_DELAY",
    "CLIENT_FAVOURITE_DEFAULT_CLOUD_SYNC_DELAY",
    "CLIENT_SWDL_BOOTSTRAP_DELAY",
    "CLIENT_SEK_PERIODIC_UPDATE",
    "CLIENT_SEK_IMMEDIATE_UPDATE",
    "CLIENT_BAT_SYNC_DELAY",
    "CLIENT_SOFTWARE_DOWNLOAD_SNOOZE_DELAY",
    "CLIENT_AUTO_STANDBY_DELAY"
};

/* Default delay for each client*/
/* ENUM == CLIENT_ID_FOR_RANDOM_DELAY  is defined with all the CLIENT ID and the same
* enum will be use as an index to fetch the default random duration from below Array.
* This Array will be used ,if project has not define the section "CLIENT_RANDOM_DELAY_DURATION"
* with the section name mention above in "f_client_section_name", or error happen in
* opening of CFG file */

const static int32_t f_default_client_delay[] = {
    DEFAULT_SOFTWARE_DOWNLOAD_STANDBY_REBOOT_DELAY,
    DEFAULT_FAVOURITE_PERIODIC_CLOUD_SYNC_DELAY,
    DEFAULT_NWM_CTAP_CLOUD_CONNECTIVITY_DELAY,
    DEFAULT_NWM_SAC_CONNECTIVITY_DELAY,
    DEFAULT_FAVOURITE_DEFAULT_CLOUD_SYNC_DELAY,
    DEFAULT_SWDL_BOOTSTRAP_DELAY,
    DEFAULT_SEK_PERIODIC_UPDATE_DELAY,
    DEFAULT_SEK_IMMEDIATE_UPDATE_DELAY,
    DEFAULT_BAT_SYNC_DELAY,
    DEFAULT_SOFTWARE_DOWNLOAD_SNOOZE_DELAY,
    DEFAULT_AUTO_STANDBY_DELAY
};

#ifdef HDD_TEMPERATURE_ALARM_CONTROL
USHORT CLIENT_GetHDDTemperatureAlarmThresholdValue(void);
#endif
USHORT CLIENT_GetCpuTemperatureAlarmThresholdValue(void);
#ifdef CPU_MINIMUM_TEMPERATURE_CONTROL
ULONG   CLIENT_GetHDD_CPU_Temperature_CheckWarn_TimeInterval(void);
USHORT CLIENT_GetCPU_ThermalShutdown_BlinkInterval(void);
USHORT CLIENT_GetCpuTemperatureAlarmLowThresholdValue(void);
STATUS  CLIENT_GetCPU_ThermalShutdown_LEDMap(USHORT *pLedMap, USHORT *pNoLED);
#endif

STATUS CLIENT_GetSeriesEpisodeNumberVisibleSeparator(_out_ UBYTE *visible_episode_num_separator);

UBYTE CLIENT_GetDefaultUserVideoPreferenceList(_out_ void *default_preference_list);

UBYTE CLIENT_GetDefaultUserVideoPreference(DISPLAY_RESOLUTION input_resolution);

USHORT CLIENT_GetRecIndicatorBlinkInterval(void);

UBYTE CLIENT_GetDefaultAdultFiteringSetting(void);

STATUS CLIENT_GetSubscriptionMonitoringExcludeCaServiceIdList ( _out_ USHORT **service_ids,
                                                                                       _out_ UBYTE *no_of_service_ids);

/* BLUETOOTH */
STATUS CLIENT_IsValidBluetoothRcuName( _in_ const char *rcu_name);
STATUS CLIENT_GetRcuOtaBinDir( _out_ const char *rcu_ota_bin_dir);
STATUS CLIENT_GetBluetoothConfig(_out_ BLUETOOTH_CONFIG* data);
BOOLEAN CLIENT_RcuSWUpdateOnRollForward(void);
STATUS CLIENT_GetDCSSReprogramData(_in_ DCSS_VENDOR_TYPE   vendor_type,_out_ DCSS_PROGRAM_DATA **reprogram_data);
STATUS CLIENT_GetDefaultDCSSReProgramTuningData(USHORT entry_point_index,DELIVERY_DESC *delivery_desc);
ULONG CLIENT_GetTimeInStandbyToStartDCSS(void);
ULONG CLIENT_GetRandomTimeInStandbyToStartDCSS(void);
STATUS CLIENT_GetDcssReprogrammingConfiguration(_out_ DCSS_REPROGRAMMING_CONFIGURATION *dcss_reprogramming_config);

/*--------------------------P R I V A T E    F U N C T I O N S-----------------------------------*/
static BOOLEAN FindClientNetwork(USHORT network_id, USHORT *found_net_index);

extern ULONG ConvertBCD(ULONG BCD_value);

static void GetSEConfigurations(void);

static void GetNetworkInfoData(void);
static UBYTE GetNetworkInfoSize(void);
static UBYTE GetDefaultNetworkConfigDataSize(void);
static void GetDefaultNetworkConfigData(void);

static STATUS GetParentalMappingTable(void);
static STATUS GetParentalMigrationMappingTable(void);

static STATUS GetFrontEndsCfgFromClientcfg( _out_ FRONTEND_CONFIGURATION **frontend_config, _out_ USHORT *total_frontends);

/* Internal function for dcss */
static STATUS GetDCSSReprogramDataFromClientcfg(DCSS_VENDOR_TYPE vendor_type,DCSS_PROGRAM_DATA **client_dcss_reprogram_data);
static STATUS CreateDCSSReprogramDataFromClientcfg (char *file_name, DCSS_VENDOR_TYPE vendor_type, DCSS_PROGRAM_DATA *reprogram_data);
static STATUS GetSatDCSSTuningParamsFromClientcfg ( char *file_name, USHORT entry_point_index,DELIVERY_DESC *delivery_desc );
static STATUS GetDCSSReprogramTuningDataListSizeFromClientcfg(char * file_name,USHORT * max_entry_points);
static void FreeDCSSReprogDefs (DCSS_PROGRAM_DATA *reprogram_data);
static STATUS GetDCSSWaitTimeFromClientcfg (int *dcss_wait_time);
static STATUS GetDCSSRandomWaitTimeFromClientcfg (int *dcss_random_wait_time);
static STATUS GetDcssSwitchPointFromClientcfg (ULONG *dcss_sw_point);
static STATUS GetDCSSDefaultReprogramStageVersionFromClientcfg(STORAGE_ODU_REPROGRAM_INFO *dcss_reprog_stage_info);
static STATUS GetNDSCasWhiteList(void);
static STATUS GetDcssReprogrammingConfigurationFromClientcfg ( char *file_name, _out_ DCSS_REPROGRAMMING_CONFIGURATION *dcss_reprogramming_config);

static STATUS GetClientCfgHandleIndex ( USHORT *cfg_handle_index );
static STATUS OpenClientcfgFile ( char *file_name,  SYSTEMCONFIG_HANDLE *file_handle );
static STATUS GetMaxDigitInChannelNumberFromClientcfg (char *file_name,USHORT *max_channel_digit);

#ifdef FEATURE_OPEN_APP_SUPPORT
static STATUS GetTestNetworkIdFromClientcfg (char *file_name,USHORT *test_network_id);
static STATUS GetBroadcasterNetworkIdListFromClientcfg (char *file_name,USHORT **nw_ids,UBYTE *no_of_nw_ids);
static STATUS GetDefaultStartupEntryPointIndexsFromClientcfg (char *file_name,USHORT * startup_entry_point_index);
static STATUS GetDefaultTuningDataListSizeFromClientcfg ( char *file_name, USHORT tag, USHORT *max_entry_points );
static STATUS GetSatTuningParamsFromClientcfg ( char *file_name, USHORT entry_point_index,DELIVERY_DESC *delivery_desc );
static STATUS GetServerInfoFromClientcfg (char *file_name, LONG oct_server_type, OCT_SERVER_INFO *temp_serverInfo);
static STATUS GetDefaultLnbConfigListSizeFromClientcfg(char *file_name, USHORT *max_lnb_config);
static STATUS GetLnbConfigDataFromClientcfg( char *file_name, USHORT client_index, LNB_CONFIG_EX *lnb_config_ex);
static STATUS GetAutoScanStartupSupportFromClientcfg (char *file_name,BOOLEAN *is_auto_scan_enabled);
static STATUS GetDefaultAdultFilteringSettingFromClientcfg (char *file_name,UBYTE *is_adult_fitering_enabled);
static STATUS GetEntryPointNameStringFromClientcfg(char *file_name, USHORT entry_point_index, UBYTE **default_entry_point);
static STATUS GetDefaultDeliveryRegionIdFromClientcfg(char *file_name, LNB_DEVICE lnb_mode, USHORT *delivery_region_id);
static STATUS GetDefaultBSLCOMMTableIdFromClientcfg(char *file_name, uint32_t *bslcomm_table_id);
static USHORT CLIENT_GetDynamicFontDefsCount(void);
static STATUS CLIENT_GetDynamicFontDef(USHORT font_index, CLIENT_FONT_EX* client_font);
static STATUS CreateDynamicFontDefs(void);
static STATUS CreateFontDefsFromClientcfg (char *file_name, uint32_t font_defs_count);
static STATUS ReadAndCreateCoreFont (char *config_file_name, SYSTEMCONFIG_HANDLE file_handle, uint32_t fontIndex, CLIENT_FONT_EX *font_defs);
static STATUS FreeDynamicFontDefs (uint32_t loopCount);

static STATUS CreateFontListFromClientcfg (char *file_name, uint32_t font_count, SUBTITLE_FONTS *font_list);
static STATUS FreeDynamicFontList (SUBTITLE_FONTS *font_list, uint32_t loopCount);
static STATUS GetEMMRebootWaitTimeFromClientcfg ( char *file_name, USHORT *bouquet_id );

static STATUS GetAutoStandbyRebootConfigFromClientcfg(AUTO_STANDBY_REBOOT_CONFIG *auto_standby_reboot_config);
static STATUS GetTimeOffsetForIpOperatingModeFromClientCfg(uint32_t *time_offset);
static STATUS GetLocalPVREnabledStatusFromClientCfg(UBYTE *is_local_pvr_enabled);
static STATUS IsStaticPVRWhiteListEnabled ( char *file_name, UBYTE *is_whitelist_enabled );
static STATUS GetDefaultStartupServiceFromClientcfg (char *file_name,SERVICE_CHANNEL_NUM *channel_num);
static STATUS GetPlayerFDConfigurationFromClientcfg (char *file_name,UBYTE fd_id,ULONG *fd_state);


static STATUS GetSEConfigParamsFromClientConfig(void);
static STATUS GetSEServiceTypeSuppressionListFromClientConfig(void);
static STATUS GetSEGenreSuppressionListFromClientConfig(void);
static STATUS GetSEServiceSuppressionListFromClientConfig(void);

static STATUS GetNetworkInfoFromClientcfg(void);
static STATUS GetTSListFromClientConfig(SYSTEMCONFIG_HANDLE file_handle, USHORT network_info_indx, uint32_t ts_list_indx);
static STATUS GetNetworkInfoSizeFromClientcfg(UBYTE *size);
static STATUS GetNetworkConfigDataSizeFromClientcfg(UBYTE *size);
static STATUS GetNetworkConfigDataFromClientcfg(void);
static STATUS GetDefaultAudioPrefLangFromClientConfig(_out_ ISO639 *audio_pref_lang);
static STATUS GetDefaultSubtitlePrefLangFromClientConfig(_out_ ISO639 *subtitle_pref_lang);
static STATUS GetParentalMappingTableSizeFromClientConfig(UBYTE *table_size);
static STATUS GetParentalMappingTableFromClientConfig(UBYTE table_size);
static STATUS GetValidBluetoothRcuNameFromClientConfig( _in_ const char *rcu_name);
static STATUS ExitInteractiveForUnhandledViewingProblemSupported(BOOLEAN *enabled);
static STATUS GetInteractiveExitViewingProblems(ULONG *itv_exit_viewing_problems);
static STATUS GetUSBWhiltelistDeviceListSizeFromClientcfg(UBYTE *size);
static STATUS CreateUSBWhitelistedDeviceFromClientcfg (UBYTE device_count);
static STATUS GetNDSCasWhiteListSizeFromClientConfig(UBYTE *list_size);
static STATUS GetNDSCasWhiteListFromClientConfig(UBYTE list_size);
static STATUS GetPsuedoEitPFSchedulingModeFromClientCfg(char *file_name, ULONG *eitpf_scheduling_mode);
static STATUS GetKeyEventMappingListFromClientcfg (char *file_name,KEY_MAPPING_INFO** key_mapping_info,UBYTE *no_of_key_list);
static STATUS GetVirtualKeyEventListFromClientcfg (char *file_name,ULONG** virtual_key_event_list, UBYTE *no_of_key_list);
static STATUS GetInteractiveExitKeyListFromClientcfg (char *file_name,ULONG** itv_exit_key_list,USHORT *itv_exit_key_count);
static STATUS GetNetworkDevicePriorityListSizeFromClientcfg(UBYTE *network_device_count);
static STATUS CreateNetworkDevicePriorityListFromClientcfg(UBYTE network_device_count);
static STATUS GetNetworkDevicePriorityListFromClientcfg(void);
static STATUS GetDefaultAutoStandbySettingsFromClientcfg(PERSISTENT_AUTO_STANDBY_CONTROL *settings);
static STATUS GetAppBootonSuspendValidationList(_in_out_ UBYTE *num_criteria, _out_    APP_BOOTON_SUSPEND_CRITERIA_TYPE   *launch_criteria);
static STATUS CreateDefaultSATCRInfoIndexListFromClientcfg(void);
static STATUS GetTimeZoneCountryData (SYSTEMCONFIG_HANDLE file_handle, const char* section_name, TIME_ZONE_COUNTRY_DATA *data);
static STATUS GetTimeZoneInfo(_out_ UBYTE **tz_softlink_path, _out_ UBYTE **tz_prefix_path,
                                    _out_ TIME_ZONE_COUNTRY_DATA **timezone_data, _out_ ULONG *max_country);
static STATUS GetLiveTunerReservedLnbModes(_out_ uint32_t *total_lnb_modes, _out_ uint32_t **live_tuner_reserved_lnb_modes);
#endif /* FEATURE_OPEN_APP_SUPPORT */
#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
static STATUS GetSupportedAppList( _out_ UBYTE *num_apps,
                                    _out_ PREINTOTTAPPS_SUPPORTED_APP_INFO supported_app_Name_list[OTTAPPS_MAX_SUPPORTED_APP_NAMES]);
#endif /*FEATURE_PRE_INTEGRATED_OTT_APPS*/
static STATUS GetHoppingTransponderNITLinkage(_out_ UBYTE *nit_linkage);
static STATUS GetDCSSLNBReprogramScanNITLinkage(_out_ UBYTE *linkage_type);
static STATUS GetNITLinkageTypeForOnScreenLangEnable(_out_ UBYTE *linkage_type);
static STATUS GetNoSignalDesDataNITLinkage(_out_ UBYTE *nit_linkage);
static STATUS GetPeriodicRebootDesDataNITLinkage(_out_ UBYTE *nit_linkage);
static STATUS GetFPMonitorDesDataNITLinkage(_out_ UBYTE *nit_linkage);

/******************************************************************************

                            FONTS  RELATED FUNCTION

*******************************************************************************/

/****************************** Function Definitions *******************************/

/*******************************************************************************
 *
 *  Function Name : OpenClientcfgFile
 *  Description   : returns the default tuning data information
 *
 *  Parameters    : file_name, *file_handle
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/

static STATUS OpenClientcfgFile ( char *file_name,  SYSTEMCONFIG_HANDLE *file_handle )
{
    STATUS ret_val = OK;
    USHORT cfg_handle_index = 0;
    UBYTE err = 0;

    do
    {
        if(f_client_cfg_semaphore == NULL)
        {
            f_client_cfg_semaphore = OSSemCreate(1);
            if(f_client_cfg_semaphore == NULL)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OpenClientcfgFile","#### Error #### SYSTEMCONFIG_OpenFile () Failed to create semaphore"));
                ret_val = ERROR;
                break;
            }
        }

        OSSemPend(f_client_cfg_semaphore, OS_NO_TIMEOUT, &err);
        if(GetClientCfgHandleIndex(&cfg_handle_index) != OK)
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OpenClientcfgFile","#### Error #### GetClientCfgHandleIndex () Failed to get slot for [%s]",file_name));
            ret_val = ERROR;
            break;
        }

        /* Check if the file handle is already present if not then open it else just return opened handle */
        if(f_client_cfg_file_handle_info_list[cfg_handle_index].cfg_file_handle == SYSTEMCONFIG_HANDLE_INVALID)
        {
            if ((SYSTEMCONFIG_Init() != SYSTEMCONFIG_STATUS_OK) \
                    || (SYSTEMCONFIG_OpenFile(file_name, &f_client_cfg_file_handle_info_list[cfg_handle_index].cfg_file_handle) != SYSTEMCONFIG_STATUS_OK))
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OpenClientcfgFile","#### Error #### SYSTEMCONFIG_OpenFile () Failed to open file [%s]",file_name));
                f_client_cfg_file_handle_info_list[cfg_handle_index].cfg_file_handle = SYSTEMCONFIG_HANDLE_INVALID;
                f_client_cfg_file_handle_info_list[cfg_handle_index].thread_id = INVALID_THREAD_ID;
                f_client_cfg_file_handle_info_list[cfg_handle_index].cfg_file_handle_last_access_time = 0;
                ret_val = ERROR;
             }
            else
            {
                ret_val = OK;
            }
        }

        if (ret_val == OK)
        {
            *file_handle = f_client_cfg_file_handle_info_list[cfg_handle_index].cfg_file_handle;
            f_client_cfg_file_handle_info_list[cfg_handle_index].cfg_file_handle_last_access_time = OSTimeGet(); /* Update latest time */
        }
    }while(false);

    if(f_client_cfg_semaphore != NULL)
    {
        OSSemPost(f_client_cfg_semaphore);
    }
    return ret_val;
}

static STATUS GetClientCfgHandleIndex(USHORT *cfg_handle_index)
{
    STATUS ret_val = NOT_OK;
    UBYTE current_task_id = 0;
    USHORT cfg_handle_loop = 0;
    static BOOLEAN is_client_cfg_init_done = FALSE;
    ULONG file_handle_access_time = 0;
    USHORT oldest_cfg_handle_index = 0;

    if(is_client_cfg_init_done == FALSE)
    {
        for(cfg_handle_loop = 0; cfg_handle_loop <MAX_CLIENT_CFG_FILE_HANDLE_LIST_SIZE; cfg_handle_loop++)
        {
            f_client_cfg_file_handle_info_list[cfg_handle_loop].cfg_file_handle = SYSTEMCONFIG_HANDLE_INVALID;
            f_client_cfg_file_handle_info_list[cfg_handle_loop].thread_id = INVALID_THREAD_ID;
            f_client_cfg_file_handle_info_list[cfg_handle_loop].cfg_file_handle_last_access_time = 0;
        }
        is_client_cfg_init_done = TRUE;
    }
    current_task_id = OSGetTaskID();

    /* Check whether the call is for the first time for the given task_id to get the index*/
    for(cfg_handle_loop = 0; cfg_handle_loop < MAX_CLIENT_CFG_FILE_HANDLE_LIST_SIZE; cfg_handle_loop++)
    {
        if(current_task_id == f_client_cfg_file_handle_info_list[cfg_handle_loop].thread_id)
        {
            ret_val = OK;
            break;/* the task is already present in the list*/
        }
    }

    /* Check is this a New Thread not present in the list if so allocate a free slot */
    if(cfg_handle_loop == MAX_CLIENT_CFG_FILE_HANDLE_LIST_SIZE)
    {
        for(cfg_handle_loop = 0; cfg_handle_loop <MAX_CLIENT_CFG_FILE_HANDLE_LIST_SIZE; cfg_handle_loop++)
        {
            if(f_client_cfg_file_handle_info_list[cfg_handle_loop].cfg_file_handle == SYSTEMCONFIG_HANDLE_INVALID)
            {
                f_client_cfg_file_handle_info_list[cfg_handle_loop].thread_id = current_task_id;
                ret_val = OK;
                break;
            }
        }
    }

    /* if there is no free index free the last accessed file handler */
    if(ret_val == NOT_OK)
    {
        file_handle_access_time = f_client_cfg_file_handle_info_list[0].cfg_file_handle_last_access_time;
        oldest_cfg_handle_index = 0;
        /* loop from the next one in the list till end */
        for(cfg_handle_loop = 1; cfg_handle_loop < MAX_CLIENT_CFG_FILE_HANDLE_LIST_SIZE; cfg_handle_loop++)
        {
            if(file_handle_access_time > f_client_cfg_file_handle_info_list[cfg_handle_loop].cfg_file_handle_last_access_time )
            {
                file_handle_access_time = f_client_cfg_file_handle_info_list[cfg_handle_loop].cfg_file_handle_last_access_time;
                oldest_cfg_handle_index = cfg_handle_loop;
            }
        }
        /* free the oldest one */
        if(SYSTEMCONFIG_CloseFile(f_client_cfg_file_handle_info_list[oldest_cfg_handle_index].cfg_file_handle) != SYSTEMCONFIG_STATUS_OK)
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetClientCfgHandleIndex","#### Error #### SYSTEMCONFIG_CloseFile () Failed to close the file handle at index %d",oldest_cfg_handle_index));
        }
        else
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetClientCfgHandleIndex","Index Freed %d thread_id %d cfg_file_handle_last_access_time %u",\
                            oldest_cfg_handle_index,f_client_cfg_file_handle_info_list[oldest_cfg_handle_index].thread_id,\
                            f_client_cfg_file_handle_info_list[oldest_cfg_handle_index].cfg_file_handle_last_access_time ));
            f_client_cfg_file_handle_info_list[oldest_cfg_handle_index].cfg_file_handle = SYSTEMCONFIG_HANDLE_INVALID;
            f_client_cfg_file_handle_info_list[oldest_cfg_handle_index].thread_id = current_task_id;
            f_client_cfg_file_handle_info_list[oldest_cfg_handle_index].cfg_file_handle_last_access_time = 0;
            cfg_handle_loop = oldest_cfg_handle_index;
            ret_val = OK;
        }
    }
    /* update the index which is free.*/
    if(ret_val == OK)
    {
        *cfg_handle_index = cfg_handle_loop;
    }
    return ret_val;
}

#ifdef FEATURE_OPEN_APP_SUPPORT
/*******************************************************************************
 *
 *  Function Name : GetTestNetworkIdFromClientcfg
 *  Description   : returns the default Network ID from client.cfg
 *
 *  Parameters    : test_network_id
 *                  The TEST NETWORK ID which box should LOCK
 *  Changes       :
 *  Returns       : STATUS
 *                  If client CLIENT_TEST_NETWORK_ID is define then
 *                  it returns status OK else ERROR
 ******************************************************************************/

static STATUS GetTestNetworkIdFromClientcfg (char *file_name,USHORT *test_network_id)
{
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    if(f_client_cfg_test_network_id == -1)
    {
        ret_val = OpenClientcfgFile(file_name, &file_handle);
        if(ret_val == OK)
        {
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "DEFAULT_TUNING_CONFIGURATION",
                    "CLIENT_TEST_NETWORK_ID",
                    (uint32_t * )&f_client_cfg_test_network_id)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetTestNetworkIdFromClientcfg","#### Error #### unable to read CLIENT_TEST_NETWORK_ID from the config file"));
                ret_val = ERROR;
            }
        }
    }

    if(ret_val == OK)
    {
        *test_network_id = (USHORT) f_client_cfg_test_network_id;
    }

    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : GetBroadcasterNetworkIdListFromClientcfg
 *  Description   : returns the default  BroadcasterNetworkIdList from client.cfg
 *
 *  Parameters    : _out_ USHORT **nw_ids, _out_ UBYTE *no_of_nw_ids
 *  Returns    : void.
 *
 ******************************************************************************/

static STATUS GetBroadcasterNetworkIdListFromClientcfg (char *file_name,USHORT **nw_ids,UBYTE *no_of_nw_ids)
{
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t ntw_id_count = 0;
    USHORT loopcount = 0;
    uint32_t ntw_id = 0;
    char value[DEFAULT_CLIENT_CFG_DATA_SECTION_LEN] = "";

    if(f_client_cfg_ntw_ids == NULL)
    {
        ret_val = OpenClientcfgFile(file_name, &file_handle );
        if(ret_val == OK)
        {
            if (SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "DEFAULT_TUNING_CONFIGURATION",
                    "CLIENT_DEFAULT_BROADCASTER_NETWORK_ID_LIST_COUNT",
                    &ntw_id_count)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetBroadcasterNetworkIdListFromClientcfg","#### Error #### unable to read CLIENT_DEFAULT_BROADCASTER_NETWORK_ID_LIST_COUNT from the config file"));
                ret_val = ERROR;
            }
            else
            {
                f_client_cfg_ntw_id_count = (USHORT) ntw_id_count;

                f_client_cfg_ntw_ids = (USHORT *)APIMalloc(ntw_id_count * sizeof(USHORT));

                if(f_client_cfg_ntw_ids == NULL)
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetBroadcasterNetworkIdListFromClientcfg","#### Error #### APIMalloc failed to allocate memory of size [%d]",( ntw_id_count * sizeof ( USHORT ) )));
                    ret_val = ERROR;
                }
                else
                {
                    for(loopcount=0; loopcount < f_client_cfg_ntw_id_count; loopcount++)
                    {
                        (void)snprintf(value, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN, "CLIENT_DEFAULT_BROADCASTER_NETWORK_ID_%d", loopcount);

                        if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                "DEFAULT_TUNING_CONFIGURATION",
                                value,
                                &ntw_id)
                                != SYSTEMCONFIG_STATUS_OK)
                        {
                            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetBroadcasterNetworkIdListFromClientcfg","#### Error #### unable to read %s from the config file",value));
                            ret_val = ERROR;
                        }
                        else
                        {
                            f_client_cfg_ntw_ids [loopcount] = (USHORT) ntw_id;
                        }
                    }
                }
            }
        }
    }

    if(ret_val == OK)
    {
        if((no_of_nw_ids != NULL) && (nw_ids != NULL))
        {
            *no_of_nw_ids = f_client_cfg_ntw_id_count;
            *nw_ids = f_client_cfg_ntw_ids;
        }
    }
    else
    {
        if (f_client_cfg_ntw_ids != NULL)
        {
            APIFree(f_client_cfg_ntw_ids);
            f_client_cfg_ntw_ids = NULL;
        }
    }

    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : GetDefaultStartupEntryPointIndexsFromClientcfg
 *  Description   : returns the default Startup Entry PointIndexs from client.cfg
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : USHORT
 *
 ******************************************************************************/
static STATUS GetDefaultStartupEntryPointIndexsFromClientcfg (char *file_name, USHORT *startup_entry_point_index)
{
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    if(f_client_cfg_startup_entry_point_index == -1)
    {
        ret_val = OpenClientcfgFile(file_name, &file_handle);
        if(ret_val == OK)
        {
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "DEFAULT_TUNING_CONFIGURATION",
                    "CLIENT_DEFAULT_STARTUP_ENTRY_POINT_INDEX",
                    (uint32_t *) &f_client_cfg_startup_entry_point_index)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDefaultStartupEntryPointIndexsFromClientcfg","#### Error #### unable to read CLIENT_DEFAULT_STARTUP_ENTRY_POINT_INDEX from the config file"));
                ret_val = ERROR;
            }
        }
    }

    if(ret_val == OK)
    {
        *startup_entry_point_index = (USHORT) f_client_cfg_startup_entry_point_index;
    }

    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : GetDefaultTuningDataListSizeFromClientcfg
 *  Description   : returns the default Tuning DataList Size from client.cfg
 *
 *  Parameters    : delivery type tag
 *  Changes       :
 *  Returns       : list size
 *
 ******************************************************************************/

static STATUS GetDefaultTuningDataListSizeFromClientcfg ( char *file_name, USHORT tag, USHORT *max_entry_points )
{
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    char value[DEFAULT_CLIENT_CFG_DATA_SECTION_LEN] = "";

    /* f_client_cfg_sat_max_entry_points == -1 means the value is not loaded from Config file so load it */
    if(f_client_cfg_sat_max_entry_points == -1)
    {
        ret_val = OpenClientcfgFile(file_name, &file_handle);
        if(ret_val == OK)
        {
            switch(tag)
            {
                case SATELLITE_DELIVERY_TAG:
                    strncpy_s (value, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN,"DEFAULT_TUNING_CONFIGURATION", sizeof ("DEFAULT_TUNING_CONFIGURATION"));
                    break;
                case CABLE_DELIVERY_TAG:
                    strncpy_s (value, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN, "DEFAULT_CABLE_TUNING_CONFIGURATION", sizeof ("DEFAULT_CABLE_TUNING_CONFIGURATION"));
                    break;
                case IP_DELIVERY_TAG:
                    strncpy_s (value, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN, "DEFAULT_IP_TUNING_CONFIGURATION", sizeof ("DEFAULT_IP_TUNING_CONFIGURATION"));
                    break;
                case TERRESTRIAL_DELIVERY_TAG:
                     strncpy_s (value, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN, "DEFAULT_TERRESTRIAL_TUNING_CONFIGURATION", sizeof ("DEFAULT_TERRESTRIAL_TUNING_CONFIGURATION"));
                    break;
                case T2_TERRESTRIAL_DELIVERY_TAG:
                    strncpy_s (value, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN, "DEFAULT_TERRESTRIAL_2_TUNING_CONFIGURATION", sizeof ("DEFAULT_TERRESTRIAL_2_TUNING_CONFIGURATION"));
                    break;
                default:
                    break;
            }

            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                        value,
                        "CLIENT_MAX_ENTRY_POINTS",
                        (uint32_t *) &f_client_cfg_sat_max_entry_points)
                        != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDefaultTuningDataListSizeFromClientcfg","#### Error #### unable to read CLIENT_MAX_ENTRY_POINTS from the config file \n\n"));
                ret_val = ERROR;
            }
        }
    }

    if(ret_val == OK)
    {
        *max_entry_points = (USHORT)f_client_cfg_sat_max_entry_points;
    }

    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : GetSatTuningParamsFromClientcfg
 *  Description   : returns the default tuning data information from client.cfg file
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : CABLE_DELIVERY [] / SATELLITE_DELIVERY [] / IP_DELIVERY[]
 *
 ******************************************************************************/

static STATUS GetSatTuningParamsFromClientcfg ( char *file_name, USHORT entry_point_index,DELIVERY_DESC *delivery_desc )
{
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    USHORT max_entry_points = 0;
    uint32_t frequency = 0;
    uint32_t symbol_rate = 0;
    uint32_t orbital_position = 0;
    uint32_t modulation = 0;
    uint32_t FEC_inner = 0;
    uint32_t west_east_flag = 0;
    uint32_t polarisation = 0;
    USHORT loopcount = 0;
    char value[DEFAULT_CLIENT_CFG_DATA_SECTION_LEN] = "";

    /* Check whether we have already loaded the tuning parameters in" f_client_cfg_sat_Tuning_Data" if not then read and load it */
    if(f_client_cfg_sat_Tuning_Data == NULL)
    {
        ret_val = OpenClientcfgFile(file_name, &file_handle);
        if(ret_val == OK)
        {
            ret_val = GetDefaultTuningDataListSizeFromClientcfg(file_name, SATELLITE_DELIVERY_TAG, &max_entry_points);
            if(ret_val == OK)
            {
                f_client_cfg_sat_Tuning_Data = (SATELLITE_DELIVERY *)APIMalloc(max_entry_points * sizeof (SATELLITE_DELIVERY));
                if(f_client_cfg_sat_Tuning_Data == NULL)
                {
                    /* APIMalloc failed */
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetSatTuningParamsFromClientcfg","#### Error #### APIMalloc failed to allocate memory of size [%d]",( max_entry_points * sizeof ( SATELLITE_DELIVERY ) )));
                    ret_val = ERROR;
                }
                else
                {
                    for (loopcount=0; loopcount < max_entry_points; loopcount++)
                    {
                        (void)snprintf(value, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN, "CLIENT_DEFAULT_SATELLITE_TUNING_DATA_FOR_TS_%d", loopcount);

                        if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                              value,
                              "FREQUENCY",
                              &frequency )
                              != SYSTEMCONFIG_STATUS_OK)
                        {
                             CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetSatTuningParamsFromClientcfg","#### Error #### unable to read the FREQUENCY from the config file"));
                             ret_val = ERROR;
                        }
                        else if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                        value,
                                        "SYMBOL_RATE",
                                        &symbol_rate)
                                        != SYSTEMCONFIG_STATUS_OK)
                        {
                             CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetSatTuningParamsFromClientcfg","#### Error #### unable to read the SYMBOL_RATE from the config file"));
                             ret_val = ERROR;
                        }
                        else if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                        value,
                                        "ORBITAL_POSITION",
                                        &orbital_position)
                                        != SYSTEMCONFIG_STATUS_OK)
                        {
                            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetSatTuningParamsFromClientcfg","#### Error #### unable to read the ORBITAL_POSITION from the config file"));
                            ret_val = ERROR;
                        }
                        else if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                        value,
                                        "MODULATION",
                                        &modulation)
                                        != SYSTEMCONFIG_STATUS_OK)
                        {
                            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetSatTuningParamsFromClientcfg","#### Error #### unable to read the MODULATION from the config file"));
                            ret_val = ERROR;
                        }
                        else if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                        value,
                                        "FEC_INNER",
                                        &FEC_inner)
                                        != SYSTEMCONFIG_STATUS_OK)
                        {
                            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetSatTuningParamsFromClientcfg","#### Error #### unable to read the FEC_INNER from the config file"));
                            ret_val = ERROR;
                        }
                        else if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                        value,
                                        "WEST_EAST_FLAG",
                                        &west_east_flag)
                                        != SYSTEMCONFIG_STATUS_OK)
                        {
                            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetSatTuningParamsFromClientcfg","#### Error #### unable to read the WEST_EAST_FLAG from the config file"));
                            ret_val = ERROR;
                        }
                        else if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                        value,
                                        "POLARISATION",
                                        &polarisation)
                                        != SYSTEMCONFIG_STATUS_OK)
                        {
                            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetSatTuningParamsFromClientcfg","#### Error #### unable to read the POLARISATION from the config file"));
                            ret_val = ERROR;
                        }

                        if(ret_val == ERROR)
                        {
                            /* Error in reading the values/keywords so break here */
                            break;
                        }

                        f_client_cfg_sat_Tuning_Data[loopcount].frequency = (ULONG) frequency;
                        f_client_cfg_sat_Tuning_Data[loopcount].symbol_rate = (ULONG) symbol_rate;
                        f_client_cfg_sat_Tuning_Data[loopcount].orbital_position = (USHORT) orbital_position;
                        f_client_cfg_sat_Tuning_Data[loopcount].modulation = (UBYTE) modulation;
                        f_client_cfg_sat_Tuning_Data[loopcount].FEC_inner = (UBYTE) FEC_inner;
                        f_client_cfg_sat_Tuning_Data[loopcount].west_east_flag = (UBYTE) west_east_flag;
                        f_client_cfg_sat_Tuning_Data[loopcount].polarisation = (UBYTE) polarisation;
                   }
               }
            }
        }
    }
    else
    {
        if(GetDefaultTuningDataListSizeFromClientcfg(file_name, SATELLITE_DELIVERY_TAG, &max_entry_points) != OK)
        {
            /* Client.cfg file is not available so read the value from client.h*/
            ret_val = ERROR;
        }
    }

    if(ret_val == OK)
    {
        if(entry_point_index <  max_entry_points)
        {
            delivery_desc->network.satellite = f_client_cfg_sat_Tuning_Data[entry_point_index];
        }
        else
        {
            /* User has provided an entry point out of range so return error */
            ret_val = ERROR;
        }
    }
    else
    {
        /* Error cases, deallocate the resources if any */
        if(f_client_cfg_sat_Tuning_Data != NULL)
        {
            APIFree(f_client_cfg_sat_Tuning_Data);
            f_client_cfg_sat_Tuning_Data = NULL;
        }
    }

    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : GetServerInfoFromClientcfg
 *  Description   : returns the server ip address and port no information from client.cfg file
 *
 *  Parameters    : _in_ config file name[file_name]
                    _in_ server type[oct_server_type]
                    _out_ server ip address and port no[temp_serverInfo]
 *  Returns       : OK /ERROR
 *
 ******************************************************************************/

static STATUS GetServerInfoFromClientcfg (char *file_name, LONG oct_server_type, OCT_SERVER_INFO *temp_serverInfo)
{
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t address_buffer_len = EPGE_NV_MAX_SERVER_ADDRESS_LENGTH;
    uint32_t port_buffer_len = EPGE_NV_MAX_PORT_NUM_LENGTH;
    LONG server_type = 0;
    SYSTEM_STATUS status_str = 0;

    ret_val = OpenClientcfgFile(file_name, &file_handle);
    if(ret_val == OK)
    {
        if((status_str = SYSTEMCONFIG_GetIntegerValue(file_handle,
                "CLIENT_DEFAULT_DRM_SERVER_INFO",
                "DRM_SERVER_TYPE",
                (uint32_t *)&server_type))
                != SYSTEMCONFIG_STATUS_OK)
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetServerInfoFromClientcfg","#### Error #### unable to read DRM_SERVER_TYPE from the config file"));
            ret_val = ERROR;
        }
        else if(server_type == oct_server_type)
        {
            if((status_str = SYSTEMCONFIG_GetStringValue(file_handle,
                    "CLIENT_DEFAULT_DRM_SERVER_INFO",
                    "DRM_SERVER_IP_ADDRESS",
                    (uint32_t *)&address_buffer_len,
                    (char *)temp_serverInfo->serverName))
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetServerInfoFromClientcfg","#### Error #### unable to read DRM_SERVER_IP_ADDRESS from the config file"));
                ret_val = ERROR;
            }
            else if ((status_str = SYSTEMCONFIG_GetStringValue(file_handle,
                    "CLIENT_DEFAULT_DRM_SERVER_INFO",
                    "DRM_SERVER_PORT_NO",
                    (uint32_t *)&port_buffer_len,
                    (char * )temp_serverInfo->portNumber))
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetServerInfoFromClientcfg","#### Error #### unable to read DRM_SERVER_PORT_NO from the config file"));
                ret_val = ERROR;
            }
            else
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetServerInfoFromClientcfg"," ip_address[%s] address_len[%d] port[%s] port_len[%d] \n",
                    temp_serverInfo->serverName, address_buffer_len,
                    temp_serverInfo->portNumber, port_buffer_len));
            }
        }
    }

    return ret_val;
}

static STATUS GetDefaultLnbConfigListSizeFromClientcfg(char *file_name, USHORT *max_lnb_config)
{
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    char value[DEFAULT_CLIENT_CFG_DATA_SECTION_LEN] = "";

    /* f_client_cfg_lnb_config_max_entry_points == -1 means the value is not loaded from Config file so load it */
    if(f_client_cfg_lnb_config_max_indexs == -1)
    {
        ret_val = OpenClientcfgFile(file_name, &file_handle);
        if(ret_val == OK)
        {
            strncpy_s (value, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN,"DEFAULT_TUNING_CONFIGURATION", sizeof ("DEFAULT_TUNING_CONFIGURATION"));

            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                        value,
                        "CLIENT_MAX_LNB_CONFIG_POINTS",
                        (uint32_t *) &f_client_cfg_lnb_config_max_indexs)
                        != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDefaultLnbConfigListSizeFromClientcfg","#### Error #### unable to read CLIENT_MAX_LNB_CONFIG_POINTS from the config file \n\n"));
                ret_val = ERROR;
            }
        }
    }

    if(ret_val == OK)
    {
        *max_lnb_config = (USHORT)f_client_cfg_lnb_config_max_indexs;
    }

    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : GetLnbConfigDataFromClientcfg
 *  Description   : returns the default lnb config information from client.cfg file
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/

static STATUS GetLnbConfigDataFromClientcfg( char *file_name, USHORT client_index, LNB_CONFIG_EX *lnb_config_ex)
{
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t lnb_type = 0;
    uint32_t lo1 = 0;
    uint32_t lo2 = 0;
    uint32_t lo3 = 0;
    uint32_t sw_point = 0;
    uint32_t polarisation_mode = 0;
    uint32_t orbital_position = 0;
    uint32_t west_east_flag = 0;
    uint32_t diseqc_port_mapped = 0;
    uint32_t diseqc_satcr_no = 0;
    USHORT max_lnb_config = 0;
    USHORT loopcount = 0;
    bool invert = false;
    UBYTE lnb_22khz_tone = LNB_22KHZ_TONE_INVALID;

    char value[DEFAULT_CLIENT_CFG_DATA_SECTION_LEN] = "";

    /* Check whether we have already loaded the tuning parameters in" f_lnb_config_ex" if not then read and load it */
    if(f_lnb_config_ex == NULL)
    {
        ret_val = OpenClientcfgFile(file_name, &file_handle);
        if(ret_val == OK)
        {
            ret_val = GetDefaultLnbConfigListSizeFromClientcfg(file_name, &max_lnb_config);

            if(ret_val == OK)
            {
                f_lnb_config_ex = (LNB_CONFIG_EX *)APIMalloc(max_lnb_config * sizeof (LNB_CONFIG_EX));
                if(f_lnb_config_ex == NULL)
                {
                    /* APIMalloc failed */
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetLnbConfigDataFromClientcfg","#### Error #### APIMalloc failed to allocate memory of size [%d]",( max_lnb_config * sizeof ( LNB_CONFIG_EX ) )));
                    ret_val = ERROR;
                }
                else
                {
                    for (loopcount=0; loopcount < max_lnb_config; loopcount++)
                    {
                        (void)snprintf(value, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN, "CLIENT_DEFAULT_LNB_CONFIG_DATA_FOR_LNB_%d", loopcount);

                        if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                              value,
                              "LO1",
                              &lo1 )
                              != SYSTEMCONFIG_STATUS_OK)
                        {
                             CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetLnbConfigDataFromClientcfg","#### Error #### unable to read the LO1 FREQUENCY from the config file"));
                             ret_val = ERROR;
                        }
                        else if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                        value,
                                        "LO2",
                                        &lo2)
                                        != SYSTEMCONFIG_STATUS_OK)
                        {
                             CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetLnbConfigDataFromClientcfg","#### Error #### unable to read the LO2 FREQUENCY from the config file"));
                             ret_val = ERROR;
                        }
                        else if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                        value,
                                        "SW_POINT",
                                        &sw_point)
                                        != SYSTEMCONFIG_STATUS_OK)
                        {
                            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetLnbConfigDataFromClientcfg","#### Error #### unable to read the SW_POINT from the config file"));
                            ret_val = ERROR;
                        }
                        else if(SYSTEMCONFIG_GetBooleanValue(file_handle,
                                        value,
                                        "INVERT",
                                        &invert)
                                        != SYSTEMCONFIG_STATUS_OK)
                        {
                            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetLnbConfigDataFromClientcfg","#### Error #### unable to read the INVERT from the config file"));
                            ret_val = ERROR;
                        }
                        else if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                        value,
                                        "POLARISATION_MODE",
                                        &polarisation_mode)
                                        != SYSTEMCONFIG_STATUS_OK)
                        {
                            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetLnbConfigDataFromClientcfg","#### Error #### unable to read the POLARISATION_MODE from the config file"));
                            ret_val = ERROR;
                        }

                        if(ret_val == ERROR)
                        {
                            /* Error in reading the values/keywords so break here */
                            break;
                        }

                        /* Not mandatory for LNB_CONFIG but mandatory for LNB_CONFIG_EX, so no failure check for now */
                        if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                              value,
                              "LO3",
                              &lo3 )
                              != SYSTEMCONFIG_STATUS_OK)
                        {
                            lo3 = 0;
                             CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetLnbConfigDataFromClientcfg","#### Error #### unable to read the LO3 FREQUENCY from the config file"));
                        }

                        if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                              value,
                              "LNB_TYPE",
                              &lnb_type )
                              != SYSTEMCONFIG_STATUS_OK)
                        {
                            lnb_type = 0;
                            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetLnbConfigDataFromClientcfg","#### Error #### unable to read the LNB_TYPE from the config file"));
                        }

                        if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                              value,
                              "ORBITAL_POSITION",
                              &orbital_position )
                              != SYSTEMCONFIG_STATUS_OK)
                        {
                            orbital_position = 0;
                            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetLnbConfigDataFromClientcfg","#### Error #### unable to read the ORBITAL_POSITION from the config file"));
                        }

                        if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                              value,
                              "WEST_EAST_FLAG",
                              &west_east_flag )
                              != SYSTEMCONFIG_STATUS_OK)
                        {
                            west_east_flag = 0;
                            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetLnbConfigDataFromClientcfg","#### Error #### unable to read the WEST_EAST_FLAG from the config file"));
                        }

                        if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                              value,
                              "DISEQC_PORT_MAPPED",
                              &diseqc_port_mapped )
                              != SYSTEMCONFIG_STATUS_OK)
                        {
                            diseqc_port_mapped = DISEQC_MODE_NONE;
                            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetLnbConfigDataFromClientcfg","#### Error #### unable to read the DISEQC_PORT_MAPPED from the config file"));
                        }

                        if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                              value,
                              "DISEQC_SATCR_NO",
                              &diseqc_satcr_no )
                              != SYSTEMCONFIG_STATUS_OK)
                        {
                            diseqc_satcr_no = 0;
                            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetLnbConfigDataFromClientcfg","#### Error #### unable to read the DISEQC_SATCR_NO from the config file"));
                        }

                        if(SYSTEMCONFIG_GetBooleanValue(file_handle,
                                value,
                                "22KHZ_TONE",
                                &lnb_22khz_tone)
                                != SYSTEMCONFIG_STATUS_OK)
                        {
                            lnb_22khz_tone = LNB_22KHZ_TONE_INVALID;
                            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetLnbConfigDataFromClientcfg","#### Error #### unable to read the 22KHZ_TONE from the config file"));
                        }

                        f_lnb_config_ex[loopcount].lnb_type = (UBYTE) lnb_type;
                        f_lnb_config_ex[loopcount].lo1 = (USHORT) lo1;
                        f_lnb_config_ex[loopcount].lo2 = (USHORT) lo2;
                        f_lnb_config_ex[loopcount].lo3 = (USHORT) lo3;
                        f_lnb_config_ex[loopcount].sw_point = (USHORT) sw_point;
                        f_lnb_config_ex[loopcount].invert = (BOOLEAN) invert;
                        f_lnb_config_ex[loopcount].polarisation_mode = (POLARISATION_MODES) polarisation_mode;
                        f_lnb_config_ex[loopcount].orbital_position = (USHORT) orbital_position;
                        f_lnb_config_ex[loopcount].west_east_flag = (UBYTE) west_east_flag;
                        f_lnb_config_ex[loopcount].diseqc_port_mapped = (UBYTE) diseqc_port_mapped;
                        f_lnb_config_ex[loopcount].diseqc_satcr_no = (UBYTE) diseqc_satcr_no;
                        f_lnb_config_ex[loopcount].lnb_22khz_tone = (LNB_22KHZ_TONE) lnb_22khz_tone;
                   }
               }
            }
        }
    }
    else
    {
        if( GetDefaultLnbConfigListSizeFromClientcfg(file_name, &max_lnb_config) != OK)
        {
            /* Client.cfg file is not available so read the value from client.h*/
            ret_val = ERROR;
        }
    }

    if(ret_val == OK)
    {
        if(client_index <  max_lnb_config)
        {
            memcpy(lnb_config_ex, &f_lnb_config_ex[client_index], sizeof(LNB_CONFIG_EX));
        }
        else
        {
            /* User has provided an client index out of range so return error */
            ret_val = ERROR;
        }
    }
    else
    {
        /* Error cases, deallocate the resources if any */
        if(f_lnb_config_ex != NULL)
        {
            APIFree(f_lnb_config_ex);
            f_lnb_config_ex = NULL;
        }
    }

    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : GetAutoScanStartupSupportFromClientcfg
 *  Description   : returns the CLIENT_AUTO_SCAN_STARTUP_SUPPORTED value from client.cfg
 *
 *  Parameters    : is_auto_scan_enabled
 *
 *  Changes       :
 *  Returns       : STATUS
 *                  If client CLIENT_AUTO_SCAN_STARTUP_SUPPORTED is defined then
 *                  it returns status OK else ERROR
 ******************************************************************************/

static STATUS GetAutoScanStartupSupportFromClientcfg (char *file_name,BOOLEAN *is_auto_scan_enabled)
{
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    if(f_client_cfg_is_auto_scan_on_startup_enabled == -1)
    {
        ret_val = OpenClientcfgFile(file_name, &file_handle);
        if(ret_val == OK)
        {
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "CLIENT_DEFAULT_AUTO_SCAN_STARTUP_SUPPORT",
                    "CLIENT_AUTO_SCAN_STARTUP_SUPPORTED",
                    (uint32_t * )&f_client_cfg_is_auto_scan_on_startup_enabled)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetAutoScanStartupSupportFromClientcfg",
                            "#### Error #### unable to read CLIENT_AUTO_SCAN_STARTUP_SUPPORTED from the config file"));
                ret_val = ERROR;
            }
        }
    }
    if(ret_val == OK)
    {
        *is_auto_scan_enabled = (BOOLEAN) f_client_cfg_is_auto_scan_on_startup_enabled;
    }

    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : GetDefaultAdultFilteringSettingFromClientcfg
 *  Description   : returns the CLIENT_DEFAULT_ADULT_FILTER_SETTING value from client.cfg
 *
 *  Parameters    : is_adult_fitering_enabled
 *
 *  Changes       :
 *  Returns       : STATUS
 *                  If client CLIENT_DEFAULT_ADULT_FILTER_SETTING is defined then
 *                  it returns status OK else ERROR
 ******************************************************************************/
static STATUS GetDefaultAdultFilteringSettingFromClientcfg (char *file_name,UBYTE *is_adult_fitering_enabled)
{
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    if(f_client_cfg_is_default_adult_filtering_setting_enabled == -1)
    {
        ret_val = OpenClientcfgFile(file_name, &file_handle);
        if(ret_val == OK)
        {
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "CLIENT_DEFAULT_ADULT_FILTER_SETTING_STATUS",
                    "CLIENT_DEFAULT_ADULT_FILTER_SETTING",
                    (uint32_t * )&f_client_cfg_is_default_adult_filtering_setting_enabled)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDefaultAdultFilteringSettingFromClientcfg",
                            "#### Error #### unable to read CLIENT_DEFAULT_ADULT_FILTER_SETTING from the config file"));
                ret_val = ERROR;
            }
        }
    }
    if(ret_val == OK)
    {
        *is_adult_fitering_enabled = (UBYTE) f_client_cfg_is_default_adult_filtering_setting_enabled;
    }

    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : GetDefaultDeliveryRegionIdFromClientcfg
 *  Description   : returns the DEFAULT_TUNING_CONFIGURATION:CLIENT_DEFAULT_DELIVERY_REGION_ID value from client.cfg
 *
 *  Parameters    : is_adult_fitering_enabled
 *
 *  Changes       :
 *  Returns       : STATUS
 *                  If client CLIENT_DEFAULT_DELIVERY_REGION_ID is defined then
 *                  it returns status OK else ERROR
 ******************************************************************************/
static STATUS GetDefaultDeliveryRegionIdFromClientcfg (char *file_name, LNB_DEVICE lnb_mode, USHORT *delivery_region_id)
{
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    int32_t client_cfg_delivery_region_id = -1;

    if (OK == (ret_val = OpenClientcfgFile(file_name, &file_handle)))
    {
        if((lnb_mode != SUPER_LNB_DEVICE) && (SYSTEMCONFIG_GetIntegerValue(file_handle,
                "DEFAULT_TUNING_CONFIGURATION",
                "CLIENT_DEFAULT_DELIVERY_REGION_ID",
                (uint32_t * )&client_cfg_delivery_region_id)
                != SYSTEMCONFIG_STATUS_OK))
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDefaultDeliveryRegionIdFromClientcfg",
                        "#### Error #### unable to read DEFAULT_TUNING_CONFIGURATION(CLIENT_DEFAULT_DELIVERY_REGION_ID) from the config file"));
            client_cfg_delivery_region_id = -1;
            ret_val = ERROR;
        }

        if ((lnb_mode == SUPER_LNB_DEVICE) && (SYSTEMCONFIG_GetIntegerValue(file_handle,
                "DEFAULT_TUNING_CONFIGURATION",
                "CLIENT_DCSS_DELIVERY_REGION_ID",
                (uint32_t * )&client_cfg_delivery_region_id)
                != SYSTEMCONFIG_STATUS_OK))
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDefaultDeliveryRegionIdFromClientcfg",
                        "#### Error #### unable to read DEFAULT_TUNING_CONFIGURATION(CLIENT_DCSS_DELIVERY_REGION_ID) from the config file"));
            client_cfg_delivery_region_id = -1;
            ret_val = ERROR;
        }
    }

    if(ret_val == OK)
    {
        *delivery_region_id = (USHORT) client_cfg_delivery_region_id;
    }

    return ret_val;
}

static STATUS GetEntryPointNameStringFromClientcfg(char *file_name, USHORT entry_point_index, UBYTE **default_entry_point)
{
    STATUS ret_val = OK;
    USHORT max_entry_points = 0;
    USHORT loopcount = 0;
    uint32_t buffer_len = EPGE_NV_MAX_SATELLITE_NAME;
    char entry_point_name[EPGE_NV_MAX_SATELLITE_NAME] = {0};
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    char value[DEFAULT_CLIENT_CFG_DATA_SECTION_LEN] = "";

    /* Check whether we have already loaded the tuning parameters in" f_client_cfg_sat_Tuning_Data" if not then read and load it */
    if (NULL == f_client_cfg_sat_entry_point_names)
    {
        ret_val = OpenClientcfgFile(file_name, &file_handle);
        if (OK == ret_val)
        {
            ret_val = GetDefaultTuningDataListSizeFromClientcfg(file_name, SATELLITE_DELIVERY_TAG, &max_entry_points);
            if (OK == ret_val)
            {
                f_client_cfg_sat_entry_point_names = (UBYTE *)APIMalloc(max_entry_points * EPGE_NV_MAX_SATELLITE_NAME);
                if (NULL == f_client_cfg_sat_entry_point_names)
                {
                    /* APIMalloc failed */
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetEntryPointNameStringFromClientcfg","#### Error #### APIMalloc failed to allocate memory of size [%d]",(max_entry_points * EPGE_NV_MAX_SATELLITE_NAME)));
                    ret_val = ERROR;
                }
                else
                {
                    for (loopcount=0; loopcount < max_entry_points; loopcount++)
                    {
                        (void)snprintf(value, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN, "CLIENT_DEFAULT_SATELLITE_TUNING_DATA_FOR_TS_%d", loopcount);

                        if (SYSTEMCONFIG_GetStringValue(file_handle,
                                value,
                                "NAME",
                                &buffer_len,
                                entry_point_name)
                                != SYSTEMCONFIG_STATUS_OK)
                        {
                             CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetEntryPointNameStringFromClientcfg","#### Error #### unable to read the NAME from the config file"));
                             ret_val = ERROR;
                             break; /* Since Name is not found, we need to break and return error */
                        }
                        else
                        {
                            memcpy(&f_client_cfg_sat_entry_point_names[loopcount*EPGE_NV_MAX_SATELLITE_NAME],(UBYTE *)entry_point_name,EPGE_NV_MAX_SATELLITE_NAME);
                            memset(entry_point_name,0,EPGE_NV_MAX_SATELLITE_NAME);
                            buffer_len = EPGE_NV_MAX_SATELLITE_NAME;
                        }
                    }
                }
            }
            else
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetEntryPointNameStringFromClientcfg","#### Error #### GetDefaultTuningDataListSizeFromClientcfg failed"));
            }
        }
    }
    else
    {
        if (OK != GetDefaultTuningDataListSizeFromClientcfg(file_name, SATELLITE_DELIVERY_TAG, &max_entry_points))
        {
            /* Client.cfg file is not available so read the value from client.h*/
            ret_val = ERROR;
        }
    }

    if (OK == ret_val)
    {
        if (entry_point_index <  max_entry_points)
        {
            *default_entry_point = &f_client_cfg_sat_entry_point_names[entry_point_index * EPGE_NV_MAX_SATELLITE_NAME];
        }
        else
        {
            /* User has provided an client index out of range so return error */
            ret_val = ERROR;
        }
    }
    else
    {
        /* Error cases, deallocate the resources if any */
        if (NULL != f_client_cfg_sat_entry_point_names)
        {
            APIFree(f_client_cfg_sat_entry_point_names);
            f_client_cfg_sat_entry_point_names = NULL;
        }
    }

    return ret_val;
}

static STATUS GetDefaultBSLCOMMTableIdFromClientcfg(char *file_name, uint32_t *bslcomm_table_id)
{
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    if(f_client_cfg_default_BSLCOMM_tableID == -1)
    {
        ret_val = OpenClientcfgFile(file_name, &file_handle);
        if(ret_val == OK)
        {
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                            "DEFAULT_DLD_CONFIGURATION",
                                            "CLIENT_DLD_BSLCOMM_TABLE_ID",
                                            (uint32_t * )&f_client_cfg_default_BSLCOMM_tableID) != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDefaultBSLCOMMTableIdFromClientcfg",
                         "#### Error #### unable to read DEFAULT_DLD_CONFIGURATION(CLIENT_DLD_BSLCOMM_TABLE_ID) from the config file"));
                f_client_cfg_default_BSLCOMM_tableID = -1;
                ret_val = ERROR;
            }
        }
    }

    if(ret_val == OK)
    {
        *bslcomm_table_id = (uint32_t)f_client_cfg_default_BSLCOMM_tableID;
    }

    return ret_val;
}

/* Start: Function for DYNAMIC_FONT_LOADING_THROUGH_CLIENT_CFG */
/*******************************************************************************
 *
 *  Function Name : FreeDynamicFontDefs
 *  Description   : Unallocate the memory allocated during dynamic font def creaton by referring client.cfg.
 *
 *  Parameters    : loopCount
 *                  Count of fonts constructed so far
 *  Changes       :
 *  Returns       : STATUS
 *                  If free is successful, then
 *                  it returns status OK else ERROR
 ******************************************************************************/
static STATUS FreeDynamicFontDefs (uint32_t loopCount)
{
    uint32_t i = 0;
    STATUS ret_val = OK;

    if(NULL != gClientCfgDynamicFontDefs)
    {
        for(i = 0; i <= loopCount; i++)
        {
            if(NULL != gClientCfgDynamicFontDefs[i].core_font)
            {
                switch(gClientCfgDynamicFontDefs[i].core_font->font_type)
                {
                    case TYPE_SCHIMA_COMPLEX_FONT:
                    {
                        if(NULL != gClientCfgDynamicFontDefs[i].core_font->font_ptr.schima_font)
                        {
                            if(NULL != gClientCfgDynamicFontDefs[i].core_font->font_ptr.schima_font->font)
                            {
                                free(gClientCfgDynamicFontDefs[i].core_font->font_ptr.schima_font->font);
                                gClientCfgDynamicFontDefs[i].core_font->font_ptr.schima_font->font = NULL;
                            }

                            free(gClientCfgDynamicFontDefs[i].core_font->font_ptr.schima_font);
                            gClientCfgDynamicFontDefs[i].core_font->font_ptr.schima_font = NULL;
                        }

                        break;
                    }

                    case TYPE_PANORAMA_FONT:
                    {
                        if(NULL != gClientCfgDynamicFontDefs[i].core_font->font_ptr.pano_font)
                        {
                            if(NULL != gClientCfgDynamicFontDefs[i].core_font->font_ptr.pano_font->font)
                            {
                                free(gClientCfgDynamicFontDefs[i].core_font->font_ptr.pano_font->font);
                                gClientCfgDynamicFontDefs[i].core_font->font_ptr.pano_font->font = NULL;
                            }

                            free(gClientCfgDynamicFontDefs[i].core_font->font_ptr.pano_font);
                            gClientCfgDynamicFontDefs[i].core_font->font_ptr.pano_font = NULL;
                        }

                        break;
                    }

                    case TYPE_FFS_EXT_FONT:
                    {
                        if(NULL != gClientCfgDynamicFontDefs[i].core_font->font_ptr.ffs_ext_font)
                        {
                            if(NULL != gClientCfgDynamicFontDefs[i].core_font->font_ptr.ffs_ext_font->ffs)
                            {
                                free(gClientCfgDynamicFontDefs[i].core_font->font_ptr.ffs_ext_font->ffs);
                                gClientCfgDynamicFontDefs[i].core_font->font_ptr.ffs_ext_font->ffs = NULL;
                            }

                            free(gClientCfgDynamicFontDefs[i].core_font->font_ptr.ffs_ext_font);
                            gClientCfgDynamicFontDefs[i].core_font->font_ptr.ffs_ext_font = NULL;
                        }

                        break;
                    }

                    default:
                        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"FreeDynamicFontDefs()",
                            "#### Error #### default case : fontType = %d", gClientCfgDynamicFontDefs[i].core_font->font_type));
                        break;
                }

                free(gClientCfgDynamicFontDefs[i].core_font);
                gClientCfgDynamicFontDefs[i].core_font = NULL;
            }

            if(NULL != gClientCfgDynamicFontDefs[i].font_face_name)
            {
                free(gClientCfgDynamicFontDefs[i].font_face_name);
                gClientCfgDynamicFontDefs[i].font_face_name = NULL;
            }

            if(NULL != gClientCfgDynamicFontDefs[i].fontFamily)
            {
                free(gClientCfgDynamicFontDefs[i].fontFamily);
                gClientCfgDynamicFontDefs[i].fontFamily = NULL;
            }
        }//end of for loop

        if(NULL != gClientCfgDynamicFontDefs)
        {
            free(gClientCfgDynamicFontDefs);
            gClientCfgDynamicFontDefs = NULL;
        }
    }

    return ret_val;
}
/*******************************************************************************
 *
 *  Function Name : FreeDynamicFontList
 *  Description   : Unallocate the memory allocated during dynamic font list construction by referring client.cfg.
 *
 *  Parameters    : loopCount
 *                  Count of fonts constructed so far
 *  Changes       :
 *  Returns       : STATUS
 *                  If free is successful, then
 *                  it returns status OK else ERROR
 ******************************************************************************/
static STATUS FreeDynamicFontList (SUBTITLE_FONTS *font_list, uint32_t loopCount)
{
    uint32_t i = 0;
    STATUS ret_val = OK;

    if(NULL != font_list)
    {
        for(i = 0; i <= loopCount; i++)
        {
            if(NULL != font_list[i].language)
            {
                free(font_list[i].language);
                font_list[i].language = NULL;
            }

            //font_list->font is pointing to the core_font structure in gClientCfgDynamicFontDefs, so dont free it. it will be freed as part of freeing gClientCfgDynamicFontDefs
        }//end of for loop

        if(NULL != font_list)
        {
            free(font_list);
            font_list = NULL;
            gClientCfgDynamic_font_list = NULL;
        }
    }

    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : ReadAndCreateCoreFont
 *  Description   : Creates CORE_FONT structure from the font file mentioned in client.cfg.
 *
 *  Parameters    : config_file_name
 *                      config_file_name
 *                : file_handle
 *                      config file_handle
 *                : fontIndex
 *                      index of font in font list
 *                : font_defs
 *                      CLIENT_FONT_EX structure to be populated
 *  Changes       :
 *  Returns       : STATUS
 *                  If successfylly able to create corefont structure,
 *                  it returns status OK else ERROR
 ******************************************************************************/
static STATUS ReadAndCreateCoreFont (char *config_file_name, SYSTEMCONFIG_HANDLE file_handle, uint32_t fontIndex, CLIENT_FONT_EX *font_defs)
{
    STATUS ret_val = ERROR;
    FILE *fp = NULL;
    ULONG font_file_size = 0;
    ULONG font_read_size = 0;
    uint32_t string_length = 0;
    char section_name[FONT_SECTION_NAME_LENGTH];
    char font_file_name[FONT_FILE_NAME_LENGTH] = {0};//eg:/NDS/lib/fonts/

    /* Validate Input */
    if((NULL != font_defs) && (file_handle != SYSTEMCONFIG_HANDLE_INVALID) )
    {
        memset(section_name, 0, FONT_SECTION_NAME_LENGTH);
        sprintf(section_name, CLIENT_FONT_DEF_SECTION_NAME"%d", fontIndex);

        /* Read the subtitle font file name */
        string_length = sizeof(font_file_name);

        if(SYSTEMCONFIG_GetStringValue(file_handle,
                                (const char*) section_name,
                                "FONT_FILE_NAME",
                                (uint32_t *)&string_length, (char *)(font_file_name))
                                != SYSTEMCONFIG_STATUS_OK)
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ReadAndCreateCoreFont()",
                    "#### Error #### unable to read FONT_FILE_NAME from the config file"));

            ret_val = ERROR;
            return ret_val;
        }

        /* Read the font file and create CORE_FONT */
        fp = fopen(font_file_name, "rb");

        if(NULL != fp)
        {
            fseek(fp, 0, SEEK_END);
            font_file_size = ftell(fp);
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ReadAndCreateCoreFont()",
                    "font_file_size = %ld", font_file_size));
            rewind(fp);

            switch(font_defs[fontIndex].core_font->font_type)//NULL check is not needed as this function will be called only if font_defs[fontIndex].core_font != NULL
            {
                case TYPE_SCHIMA_COMPLEX_FONT:
                {
                    font_defs[fontIndex].core_font->font_ptr.schima_font = (SCHIMA_FONT*) malloc (sizeof(SCHIMA_FONT));

                    if(NULL != font_defs[fontIndex].core_font->font_ptr.schima_font)
                    {
                        memset(font_defs[fontIndex].core_font->font_ptr.schima_font, 0, sizeof(SCHIMA_FONT));

                        font_defs[fontIndex].core_font->font_ptr.schima_font->font_size = font_file_size;

                        font_defs[fontIndex].core_font->font_ptr.schima_font->font = malloc(font_file_size);

                        if(NULL != font_defs[fontIndex].core_font->font_ptr.schima_font->font)
                        {
//                            memset(font_defs[fontIndex].core_font->font_ptr.schima_font->font, NULL, sizeof(font_file_size));

                            font_read_size = fread(font_defs[fontIndex].core_font->font_ptr.schima_font->font, 1, font_file_size, fp);
                            if(font_read_size < font_file_size)
                            {
                                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ReadAndCreateCoreFont()",
                                        "#### SCHIMA FONT: Error #### Could not read font file completely....Should we retry ??"));
                            }

                            /* Read the font language_id */
                            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                                (const char*) section_name,
                                                "FONT_LANGUAGE_ID",
                                                (uint32_t *)&(font_defs[fontIndex].core_font->font_ptr.schima_font->language_id))
                                                != SYSTEMCONFIG_STATUS_OK)
                            {
                                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ReadAndCreateCoreFont()",
                                        "#### Error #### unable to read FONT_LANGUAGE_ID From the config file"));
                                ret_val = ERROR;
                            }
                            /* Read the font id */
                            else if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                                (const char*) section_name,
                                                "FONT_ID",
                                                (uint32_t *)&(font_defs[fontIndex].core_font->font_ptr.schima_font->font_id))
                                                != SYSTEMCONFIG_STATUS_OK)
                            {
                                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ReadAndCreateCoreFont()",
                                        "#### Error #### unable to read FONT_ID From the config file"));
                                ret_val = ERROR;
                            }
                            else
                            {
                                /* All font related fields for schima complex font are read successfully. Set pre_data to NULl and status as OK. */
                                //TODO: read pre_data from config file if needed.
                                font_defs[fontIndex].core_font->font_ptr.schima_font->pre_data = NULL;

                                ret_val = OK;
                                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ReadAndCreateCoreFont()",
                                        "#### SUCCESS #### schima_font is created successfully."));
                            }

                        } /* End of NULL != schima_font->font */
                        else
                        {
                            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ReadAndCreateCoreFont()",
                                        "#### Error #### unable to allocate memory for schima_font->font i = %d", fontIndex));

                            ret_val = ERROR;
                        }
                    } /* End of NULL != schima_font */
                    else
                    {
                        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ReadAndCreateCoreFont()",
                                        "#### Error #### unable to allocate memory for schima_font i = %d", fontIndex));

                        ret_val = ERROR;
                    }

                    break;
                }

                case TYPE_PANORAMA_FONT:
                {
                    font_defs[fontIndex].core_font->font_ptr.pano_font = (PANORAMA_FONT*) malloc (sizeof(PANORAMA_FONT));

                    if(NULL != font_defs[fontIndex].core_font->font_ptr.pano_font)
                    {
                        memset(font_defs[fontIndex].core_font->font_ptr.pano_font, 0, sizeof(PANORAMA_FONT));

                        font_defs[fontIndex].core_font->font_ptr.pano_font->font_size = font_file_size;

                        font_defs[fontIndex].core_font->font_ptr.pano_font->font = malloc(font_file_size);

                        if(NULL != font_defs[fontIndex].core_font->font_ptr.pano_font->font)
                        {
//                            memset(font_defs[fontIndex].core_font->font_ptr.pano_font->font, NULL, sizeof(font_file_size));

                            font_read_size = fread(font_defs[fontIndex].core_font->font_ptr.pano_font->font, 1, font_file_size, fp);
                            if(font_read_size < font_file_size)
                            {
                                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ReadAndCreateCoreFont()",
                                        "#### Error #### Could not read font file completely....Should we retry ??"));
                            }

                            /* Read the font id */
                            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                                (const char*) section_name,
                                                "FONT_ID",
                                                (uint32_t *)&(font_defs[fontIndex].core_font->font_ptr.pano_font->font_id))
                                                != SYSTEMCONFIG_STATUS_OK)
                            {
                                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ReadAndCreateCoreFont()",
                                        "#### Error #### unable to read FONT_ID From the config file"));
                                ret_val = ERROR;
                            }
                            /* Read the font language_id */
                            else if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                                (const char*) section_name,
                                                "FONT_LANGUAGE_ID",
                                                (uint32_t *)&(font_defs[fontIndex].core_font->font_ptr.pano_font->language_id))
                                                != SYSTEMCONFIG_STATUS_OK)
                            {
                                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ReadAndCreateCoreFont()",
                                        "#### Error #### unable to read FONT_LANGUAGE_ID From the config file"));
                                ret_val = ERROR;
                            }
                            else
                            {
                                /* All font related fields for pano font are read successfully. */
                                ret_val = OK;
                                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ReadAndCreateCoreFont()",
                                        "#### SUCCESS #### pano_font is created successfully."));
                            }

                        } /* End of NULL != pano_font->font */
                        else
                        {
                            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ReadAndCreateCoreFont()",
                                        "#### Error #### unable to allocate memory for pano_font->font i = %d", fontIndex));

                            ret_val = ERROR;
                        }
                    } /* End of NULL != pano_font */
                    else
                    {
                        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ReadAndCreateCoreFont()",
                                        "#### Error #### unable to allocate memory for pano_font i = %d", fontIndex));

                        ret_val = ERROR;
                    }

                    break;
                }
                case TYPE_FFS_EXT_FONT:
                {
                    font_defs[fontIndex].core_font->font_ptr.ffs_ext_font = (FFS_EXT_FONT *) malloc (sizeof(FFS_EXT_FONT));

                    if(NULL != font_defs[fontIndex].core_font->font_ptr.ffs_ext_font)
                    {
                        memset(font_defs[fontIndex].core_font->font_ptr.ffs_ext_font, 0, sizeof(FFS_EXT_FONT));

                        font_defs[fontIndex].core_font->font_ptr.ffs_ext_font->length = font_file_size;

                        font_defs[fontIndex].core_font->font_ptr.ffs_ext_font->ffs = malloc(font_file_size);

                        if(NULL != font_defs[fontIndex].core_font->font_ptr.ffs_ext_font->ffs)
                        {
                            font_read_size = fread(font_defs[fontIndex].core_font->font_ptr.ffs_ext_font->ffs, 1, font_file_size, fp);
                            if(font_read_size < font_file_size)
                            {
                                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ReadAndCreateCoreFont()",
                                        "#### Error ####  Could not read font file completely....Should we retry ??"));
                            }

                            /* Read the font font_index */
                            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                                (const char*) section_name,
                                                "INDEX",
                                                (uint32_t *)&(font_defs[fontIndex].core_font->font_ptr.ffs_ext_font->font_index))
                                                != SYSTEMCONFIG_STATUS_OK)
                            {
                                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ReadAndCreateCoreFont()",
                                        "#### Error #### unable to read INDEX From the config file"));
                                ret_val = ERROR;
                            }
                            /* Read the font platform_id */
                            else if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                                (const char*) section_name,
                                                "PLATFORM_ID",
                                                (uint32_t *)&(font_defs[fontIndex].core_font->font_ptr.ffs_ext_font->platform_id))
                                                != SYSTEMCONFIG_STATUS_OK)
                            {
                                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ReadAndCreateCoreFont()",
                                        "#### Error #### unable to read PLATFORM_ID From the config file"));
                                ret_val = ERROR;
                            }
                            /* Read the font platform_specific_id */
                            else if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                                (const char*) section_name,
                                                "PLATFORM__SPECIFIC_ID",
                                                (uint32_t *)&(font_defs[fontIndex].core_font->font_ptr.ffs_ext_font->platform_specific_id))
                                                != SYSTEMCONFIG_STATUS_OK)
                            {
                                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ReadAndCreateCoreFont()",
                                        "#### Error #### unable to read PLATFORM__SPECIFIC_ID From the config file"));
                                ret_val = ERROR;
                            }
                            /* Read the font render_mode */
                            else if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                                (const char*) section_name,
                                                "RENDER_MODE",
                                                (uint32_t *)&(font_defs[fontIndex].core_font->font_ptr.ffs_ext_font->render_mode))
                                                != SYSTEMCONFIG_STATUS_OK)
                            {
                                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ReadAndCreateCoreFont()",
                                        "#### Error #### unable to read RENDER_MODE From the config file"));
                                ret_val = ERROR;
                            }
                            else
                            {
                                /* All font related fields for ffs_ext font are read successfully. */
                                ret_val = OK;

                                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ReadAndCreateCoreFont()",
                                        "#### SUCCESS #### ffs_ext_font is created successfully."));

                            }
                        }
                        else
                        {
                            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ReadAndCreateCoreFont()",
                                        "#### Error #### unable to allocate memory for ffs_ext_font->ffs, i = %d", fontIndex));
                            ret_val = ERROR;
                        }
                    }
                    else
                    {
                        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ReadAndCreateCoreFont()",
                                        "#### Error #### unable to allocate memory for ffs_ext_font, i = %d", fontIndex));
                        ret_val = ERROR;
                    }

                    break;
                }
                default:
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ReadAndCreateCoreFont()",
                                        "#### Error #### default case:ERROR Unhandled fontType(%d). Handle this font type.", font_defs[fontIndex].core_font->font_type));
                    ret_val = ERROR;
                    break;
            }

            fclose(fp);
            fp = NULL;
        }
        else
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ReadAndCreateCoreFont()",
                            "#### Error #### unable to open font file"));
            ret_val = ERROR;
            return ret_val;
         }
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ReadAndCreateCoreFont()",
                            "#### Error #### invalid file_handle OR font_defs is NULL."));
        ret_val = ERROR;
    }

    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : CreateFontDefsFromClientcfg
 *  Description   : Creates font defs for subtitle/interactive applications, by referring client.cfg
 *
 *  Parameters    : file_name
 *                     name of config file to be referred
 *                : font_defs_count
 *                     total number of font definitions configured in config file
 *  Changes       :
 *  Returns       : STATUS
 *                  If successfully able to create font defs structure by referring client.cfg,
 *                  it returns status OK else ERROR.
 ******************************************************************************/

static STATUS CreateFontDefsFromClientcfg (char *file_name, uint32_t font_defs_count)
{
    STATUS ret_val = ERROR;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t i = 0;
    uint32_t string_length = 0;
    char font_face_name[FONT_FACE_NAME_LENGTH] = {0};//eg:/NDS/lib/fonts/
    char section_name[FONT_SECTION_NAME_LENGTH];

    if((NULL != gClientCfgDynamicFontDefs) && (font_defs_count > 0) && (NULL != file_name))
    {
        /* Open the client.cfg file */
        ret_val = OpenClientcfgFile(file_name, &file_handle);
        if(ret_val == OK)
        {
            /* Read the font info from client.cfg and create dynamic font defs */
            for(i = 0; i < font_defs_count; i++)
            {
                memset(section_name, 0, FONT_SECTION_NAME_LENGTH);
                sprintf(section_name, CLIENT_FONT_DEF_SECTION_NAME"%d", i);

                /* Allocate memory for core_font */
                gClientCfgDynamicFontDefs[i].core_font = (CORE_FONT*)malloc(sizeof(CORE_FONT));

                if(NULL != gClientCfgDynamicFontDefs[i].core_font)
                {
                    memset(gClientCfgDynamicFontDefs[i].core_font, 0, sizeof(CORE_FONT));

                    /* Read the font charset */
                    if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                        (const char*) section_name,
                                        "FONT_CHARSET",
                                        (uint32_t *)&(gClientCfgDynamicFontDefs[i].core_font->char_set))
                                        != SYSTEMCONFIG_STATUS_OK)
                    {
                        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateFontDefsFromClientcfg()",
                                        "#### Error #### unable to read FONT_CHARSET from the config file"));

                        FreeDynamicFontDefs(i);
                        ret_val = ERROR;
                        return ret_val;
                    }

                    gClientCfgDynamicFontDefs[i].charset = gClientCfgDynamicFontDefs[i].core_font->char_set;

                    /* Read the font type */
                    if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                          (const char*) section_name,
                                           "FONT_TYPE",
                                            (uint32_t *)&(gClientCfgDynamicFontDefs[i].core_font->font_type))
                                            != SYSTEMCONFIG_STATUS_OK)
                    {
                        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateFontDefsFromClientcfg()",
                                        "#### Error #### unable to read FONT_TYPE from the config file"));

                        FreeDynamicFontDefs(i);
                        ret_val = ERROR;
                        return ret_val;
                    }

                    ret_val = ReadAndCreateCoreFont(file_name, file_handle, i, gClientCfgDynamicFontDefs);
                    if(OK != ret_val)
                    {
                        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateFontDefsFromClientcfg()",
                                        "#### Error #### unable to Create CORE_FONT"));
                        FreeDynamicFontDefs(i);
                        ret_val = ERROR;
                        return ret_val;
                    }
                }
                else
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateFontDefsFromClientcfg()",
                                       "#### Error #### unable to allocate memory for gClientCfgDynamicFontDefs[%d].core_font", i));
                    FreeDynamicFontDefs(i);
                    ret_val = ERROR;
                    return ret_val;
                }

                /* Read the font face name */
                string_length = sizeof(font_face_name);

                if(SYSTEMCONFIG_GetStringValue(file_handle,
                                (const char*) section_name,
                                "FONT_FACE_NAME",
                                (uint32_t *)&string_length, (char *)(font_face_name) )
                                != SYSTEMCONFIG_STATUS_OK)
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateFontDefsFromClientcfg()",
                        "#### Error #### unable to read FONT_FACE_NAME from the config file"));

                    FreeDynamicFontDefs(i);
                    ret_val = ERROR;
                    return ret_val;
                }
                else
                {
                    string_length = strlen(font_face_name);

                    gClientCfgDynamicFontDefs[i].font_face_name = (UBYTE*) malloc((sizeof(UBYTE) * string_length) + 1);

                    if(NULL != gClientCfgDynamicFontDefs[i].font_face_name)
                    {
                        memset(gClientCfgDynamicFontDefs[i].font_face_name, 0, ((sizeof(UBYTE) * string_length) + 1));
                        strncpy((char *)(gClientCfgDynamicFontDefs[i].font_face_name), font_face_name, string_length);
                    }
                    else
                    {
                        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateFontDefsFromClientcfg()",
                            "#### Error #### unable to allocate memory for gClientCfgDynamicFontDefs[i].font_face_name. i = %d", i));

                        FreeDynamicFontDefs(i);
                        ret_val = ERROR;
                        return ret_val;
                    }
                }

                /* Read the font point size */
                if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                                (const char*) section_name,
                                                "FONT_POINT_SIZE",
                                                (uint32_t *)&(gClientCfgDynamicFontDefs[i].point_size))
                                                != SYSTEMCONFIG_STATUS_OK)
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateFontDefsFromClientcfg()",
                                       "#### Error #### unable to read FONT_POINT_SIZE From the config file"));
                    FreeDynamicFontDefs(i);
                    ret_val = ERROR;
                    return ret_val;
                }

                /* Read value of font DYNAMIC_REGISTER */
                if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                                (const char*) section_name,
                                                "DYNAMIC_REGISTER",
                                                (uint32_t *)&(gClientCfgDynamicFontDefs[i].dynamicRegister))
                                                != SYSTEMCONFIG_STATUS_OK)
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateFontDefsFromClientcfg()",
                                        "#### Error #### unable to read DYNAMIC_REGISTER From the config file"));
                    FreeDynamicFontDefs(i);
                    ret_val = ERROR;
                    return ret_val;
                }

                /* Read value of font REGISTER_WITH_APP_MGR */
                if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                                (const char*) section_name,
                                                "REGISTER_WITH_APP_MGR",
                                                (uint32_t *)&(gClientCfgDynamicFontDefs[i].registerWithAppMgr))
                                                != SYSTEMCONFIG_STATUS_OK)
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateFontDefsFromClientcfg()",
                                        "#### Error #### unable to read REGISTER_WITH_APP_MGR From the config file"));
                    FreeDynamicFontDefs(i);
                    ret_val = ERROR;
                    return ret_val;
                }

                /* Read value of FONT_STYLE */
                if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                                (const char*) section_name,
                                                "FONT_STYLE",
                                                (uint32_t *)&(gClientCfgDynamicFontDefs[i].fontStyle))
                                                != SYSTEMCONFIG_STATUS_OK)
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateFontDefsFromClientcfg()",
                                        "#### Error #### unable to read FONT_STYLE From the config file"));
                    FreeDynamicFontDefs(i);
                    ret_val = ERROR;
                    return ret_val;
                }

                /* Read font family name */
                string_length = sizeof(font_face_name);

                if(SYSTEMCONFIG_GetStringValue(file_handle,
                                (const char*) section_name,
                                "FONT_FAMILY",
                                (uint32_t *)&string_length, (char *)(font_face_name) )
                                != SYSTEMCONFIG_STATUS_OK)
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateFontDefsFromClientcfg()",
                        "#### Error #### unable to read FONT_FAMILY from the config file"));

                    FreeDynamicFontDefs(i);
                    ret_val = ERROR;
                    return ret_val;
                }
                else
                {
                    string_length = strlen(font_face_name);

                    gClientCfgDynamicFontDefs[i].fontFamily = (UBYTE*) malloc((sizeof(UBYTE) * string_length) + 1);

                    if(NULL != gClientCfgDynamicFontDefs[i].fontFamily)
                    {
                        memset(gClientCfgDynamicFontDefs[i].fontFamily, 0, ((sizeof(UBYTE) * string_length) + 1));
                        strncpy((char *)(gClientCfgDynamicFontDefs[i].fontFamily), font_face_name, string_length);
                    }
                    else
                    {
                        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateFontDefsFromClientcfg()",
                            "#### Error #### unable to allocate memory for gClientCfgDynamicFontDefs[i].fontFamily. i = %d", i));
                        FreeDynamicFontDefs(i);
                        ret_val = ERROR;
                        return ret_val;
                    }
                }
            }//end of for loop
        }//client cfg open successful
        else
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateFontDefsFromClientcfg()",
                                        "#### Error #### unable to open config file.Can't proceed!!!"));

            free(gClientCfgDynamicFontDefs);
            gClientCfgDynamicFontDefs = NULL;
        }
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateFontDefsFromClientcfg()",
                            "#### Error #### Invalid input variable/s. Cant create font defs."));
        free(gClientCfgDynamicFontDefs);
        gClientCfgDynamicFontDefs = NULL;
    }

    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : CreateFontListFromClientcfg
 *  Description   : Creates font list for subtitle/interactive applications, by referring client.cfg
 *
 *  Parameters    : file_name
 *                     name of config file to be referred
 *                : font_count
 *                     total number of fonts configured in config file
 *                : font_list
 *                     List of subtitle fonts availaiable will be updated in this.
 *  Changes       :
 *  Returns       : STATUS
 *                  If successfully able to create subtitle_fonts structure by referring client.cfg,
 *                  it returns status OK else ERROR.
 ******************************************************************************/
static STATUS CreateFontListFromClientcfg (char *file_name, uint32_t font_count, /*USHORT font_section_identifier,*/ SUBTITLE_FONTS *font_list)
{
    STATUS ret_val = ERROR;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t i = 0;
    uint32_t string_length = 0;
    uint32_t reference_index = 0;
    USHORT font_def_count = 0;
    char section_name[FONT_SECTION_NAME_LENGTH];

    if((NULL != font_list) && (font_count > 0) && (NULL != file_name))
    {
        /* Open the client.cfg file */
        ret_val = OpenClientcfgFile(file_name, &file_handle);
        if(ret_val == OK)
        {
            /* Read the font info from client.cfg and coustruct dynamic SUBTITLE_FONTS list */
            for(i = 0; i < font_count; i++)
            {
                memset(section_name, 0, FONT_SECTION_NAME_LENGTH);
                sprintf(section_name, CLIENT_FONT_SECTION_NAME"%d", i);

                string_length = sizeof(ISO639);

                /* Allocate memory for lang */
                font_list[i].language = (ISO639 *)malloc(sizeof(ISO639));

                if(NULL != font_list[i].language)
                {
                    memset(font_list[i].language, 0, sizeof(ISO639));

                    /* Read the font language */
                    if(SYSTEMCONFIG_GetStringValue(file_handle,
                            (const char*) section_name,
                             "FONT_LANG",
                             (uint32_t *)&string_length, (char *)(font_list[i].language))
                            != SYSTEMCONFIG_STATUS_OK)
                    {
                        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateFontListFromClientcfg()",
                                        "#### Error #### unable to read FONT_LANG from the config file"));
                        FreeDynamicFontList(font_list, i);

                        ret_val = ERROR;
                        return ret_val;
                    }
                    else
                    {
                        if( (font_list[i].language->lang[0] == 0) ||
                                    (font_list[i].language->lang[1] == 0) ||
                                    (font_list[i].language->lang[2] == 0) )
                        {
                            free(font_list[i].language);
                            font_list[i].language = NULL;
                        }
                        else
                        {
                            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateFontListFromClientcfg()",
                                        "font_list[i].language = %c%c%c", font_list[i].language->lang[0], font_list[i].language->lang[1], font_list[i].language->lang[2]));
                        }
                    }
                }
                else
                {
                    FreeDynamicFontList(font_list, i);

                    ret_val = ERROR;
                    return ret_val;
                }

                /* Read the font flags */
                if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                            (const char*) section_name,
                            "FONT_FLAGS",
                             (uint32_t *)&(font_list[i].flags))
                             != SYSTEMCONFIG_STATUS_OK)
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateFontListFromClientcfg()",
                                        "#### Error #### unable to read FONT_FLAGS from the config file"));
                    FreeDynamicFontList(font_list, i);
                    ret_val = ERROR;
                    return ret_val;
                }

                /* Read the index of CLIENT_FONT_DEF to refer CORE_FONT structure */
                if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                                (const char*) section_name,
                                                "FONT_DEF_INDEX",
                                                (uint32_t *)&reference_index)
                                                != SYSTEMCONFIG_STATUS_OK)
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateFontListFromClientcfg()",
                                       "#### Error #### unable to read FONT_DEF_INDEX From the config file"));
                    FreeDynamicFontList(font_list, i);
                    ret_val = ERROR;
                    return ret_val;
                }

                font_def_count = CLIENT_GetDynamicFontDefsCount();

                if((font_def_count > 0) && (NULL == gClientCfgDynamicFontDefs))
                {
                    CreateDynamicFontDefs();
                }
                if((reference_index < font_def_count) && (NULL != gClientCfgDynamicFontDefs))
                {
                    font_list[i].font = gClientCfgDynamicFontDefs[reference_index].core_font;
                    font_list[i].point_size = gClientCfgDynamicFontDefs[reference_index].point_size;
                    font_list[i].font_style = gClientCfgDynamicFontDefs[reference_index].fontStyle;
                }
                else
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateFontListFromClientcfg()",
                                       "#### Error #### unable to get core_font/point_size/font_style. font_def_count = %d, reference_index = %d", font_def_count, reference_index));
                    FreeDynamicFontList(font_list, i);
                    ret_val = ERROR;
                    return ret_val;
                }

#if 0//if it is needed to configure different point size for font list, enable below code and configur in client.cfg
                /* Read the subtitle font point size */
                if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                                (const char*) section_name,
                                                "FONT_POINT_SIZE",
                                                (uint32_t *)&(font_list[i].point_size))
                                                != SYSTEMCONFIG_STATUS_OK)
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateFontListFromClientcfg()",
                                       "#### Error #### unable to read FONT_POINT_SIZE From the config file"));
                    FreeDynamicFontList(font_list, i);
                    ret_val = ERROR;
                    return ret_val;
                }

#endif

                /* Read the font scaling factor */
                if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                            (const char*) section_name,
                                            "FONT_SCALING_FACTOR",
                                            (uint32_t *)&(font_list[i].scaling_factor))
                                            != SYSTEMCONFIG_STATUS_OK)
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateFontListFromClientcfg()",
                                    "#### Error #### unable to read FONT_SCALING_FACTOR From the config file"));
                    FreeDynamicFontList(font_list, i);
                    ret_val = ERROR;
                    return ret_val;
                }

                /* Read the font justification */
                if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                                (const char*) section_name,
                                                "JUSTIFICATION",
                                                (uint32_t *)&(font_list[i].justification))
                                                != SYSTEMCONFIG_STATUS_OK)
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateFontListFromClientcfg()",
                                        "#### Error #### unable to read JUSTIFICATION From the config file"));
                    FreeDynamicFontList(font_list, i);
                    ret_val = ERROR;
                    return ret_val;
                }


                /* Read the font replacement map */
                /* TODO: Not reading replacement map as of now. Implement in future if needed. */
                font_list[i].font_map = NULL;

            }//end of for loop
        }//client cfg open successful
        else
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateFontListFromClientcfg()",
                                        "#### Error #### unable to open config file.Can't proceed!!!"));

            free(font_list);
            font_list = NULL;
        }
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateFontListFromClientcfg()",
                            "#### Error #### Invalid input variable/s. Cant create font list."));
    }

    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : CreateDynamicFontDefs
 *  Description   : Creates client font defs from the client.cfg.
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CreateDynamicFontDefs(void)
{
    STATUS ret_val = ERROR;
    USHORT  client_font_defs_count = 0;

    client_font_defs_count = CLIENT_GetDynamicFontDefsCount();
    if(client_font_defs_count > 0)
    {
        if(NULL == gClientCfgDynamicFontDefs)
        {
            gClientCfgDynamicFontDefs = (CLIENT_FONT_EX *) malloc( sizeof(CLIENT_FONT_EX) * client_font_defs_count);

            if( NULL != gClientCfgDynamicFontDefs)
            {
                memset(gClientCfgDynamicFontDefs, 0, ((size_t)(sizeof(CLIENT_FONT_EX) * client_font_defs_count)) );

                ret_val = CreateFontDefsFromClientcfg(CLIENT_CONFIG_FILE_NAME, (uint32_t)client_font_defs_count);
            }
            else
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateDynamicFontDefs()",
                            "#### Error #### malloc for gClientCfgDynamicFontDefs failed. Cant create font defs."));
                ret_val = ERROR;
            }
        }
        else
        {
            /* font defs is already created once. Just use it. */
            ret_val = OK;
        }
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateDynamicFontDefs()",
                "#### Error #### client_font_defs_count from client.cfg is <=0. Can't create client font defs"));
    }

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateDynamicFontDefs()",
                    "#### Exit #### ret_val = %d", ret_val));

   return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetDynamicFontDefsCount
 *  Description   : Number of client font definitions defined in client.cfg
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : USHORT
 *
 ******************************************************************************/
static USHORT  CLIENT_GetDynamicFontDefsCount(void)
{
    STATUS ret_val = ERROR;
    USHORT  client_font_defs_count = 0;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    if(f_client_cfg_default_client_font_defs_count == CLIENT_CFG_INVALID_PARM_VALUE_INT32)
    {
        /* Open the client.cfg file */
        ret_val = OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle);
        if(ret_val == OK)
        {
            /* Read the subtitle font count */
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "CLIENT_FONT_CONFIGURATION",
                    "CLIENT_FONT_DEFS_COUNT",
                    (uint32_t *)&f_client_cfg_default_client_font_defs_count)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetDynamicFontDefsCount()", " => #### Error #### unable to read CLIENT_FONT_COUNT from the config file"));
                f_client_cfg_default_client_font_defs_count = CLIENT_CFG_INVALID_PARM_VALUE_INT32;
                ret_val = ERROR;
            }
        }
    }
    else
    {
        /* f_client_cfg_default_client_font_defs_count is already read once from config file. use it. */
        ret_val = OK;
    }

    if(ret_val == OK)
    {
        client_font_defs_count = (USHORT) f_client_cfg_default_client_font_defs_count;
    }

    return client_font_defs_count;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetDynamicFontDef
 *  Description   : returns the client font definition from client.cfg file at the specified index
 *
 *  Parameters    : font_index, client_font
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CLIENT_GetDynamicFontDef(USHORT font_index, CLIENT_FONT_EX* client_font)
{
    STATUS ret_val = ERROR;
    USHORT  client_font_defs_count = 0;

    client_font_defs_count = CLIENT_GetDynamicFontDefsCount();
    if(client_font_defs_count > 0)
    {
         if((client_font_defs_count > 0) && (NULL == gClientCfgDynamicFontDefs) )
         {
             /* Create gClientCfgDynamicFontDefs. */
             ret_val = CreateDynamicFontDefs();
         }

         if( (NULL != gClientCfgDynamicFontDefs) && (font_index < client_font_defs_count) && (NULL != gClientCfgDynamicFontDefs[font_index].core_font) )
         {
            client_font->core_font          = (gClientCfgDynamicFontDefs[font_index]).core_font;
            client_font->font_face_name     = (gClientCfgDynamicFontDefs[font_index]).font_face_name;
            client_font->charset            = (gClientCfgDynamicFontDefs[font_index]).charset;
            client_font->point_size         = (gClientCfgDynamicFontDefs[font_index]).point_size;
            client_font->dynamicRegister    = (gClientCfgDynamicFontDefs[font_index]).dynamicRegister;
            client_font->registerWithAppMgr = (gClientCfgDynamicFontDefs[font_index]).registerWithAppMgr;
            client_font->fontStyle          = (gClientCfgDynamicFontDefs[font_index]).fontStyle;
            client_font->fontFamily         = (gClientCfgDynamicFontDefs[font_index]).fontFamily;

            ret_val = OK;
        }
        else
        {
            ret_val = ERROR;
        }
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetDynamicFontDef()",
                "client_font_defs_count from client.cfg is <= 0"));
    }

    return ret_val;
}
/* End: DYNAMIC_FONT_LOADING_THROUGH_CLIENT_CFG */

/*******************************************************************************
 *
 *  Function Name : GetEMMRebootWaitTimeFromClientcfg
 *  Description   : returns the Reboot time in seconds from client.cfg
 *
 *  Parameters    : Reboot time in seconds after which box should reboot
 *
 *  Changes       :
 *  Returns       : STATUS
 *                  If client Reboot_Timer_In_Seconds is define then
 *                  it returns status OK else ERROR
 ******************************************************************************/

static STATUS GetEMMRebootWaitTimeFromClientcfg (char *file_name,USHORT *reboot_timer)
{
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    if(f_client_cfg_default_reboot_wait_time == CLIENT_DEFAULT_EMM_REBOOT_WAIT_TIME)
    {
        /* Open the client.cfg file */
        ret_val = OpenClientcfgFile(file_name, &file_handle);
        if(ret_val == OK)
        {
            /* Read the Reboot time */
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "CLIENT_SYSTEM_CONFIGURATION",
                    "CLIENT_REBOOT_EMM_WAIT_TIME",
                    (uint32_t *)&f_client_cfg_default_reboot_wait_time)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetEMMRebootWaitTimeFromClientcfg()", " #### Error #### unable to read CLIENT_REBOOT_EMM_WAIT_TIME from the config file \n\n"));
                f_client_cfg_default_reboot_wait_time = CLIENT_DEFAULT_EMM_REBOOT_WAIT_TIME;
                ret_val = ERROR;
            }
        }
    }

    if(ret_val == OK)
    {
        *reboot_timer = (USHORT) f_client_cfg_default_reboot_wait_time;
    }

    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : GetPlayerFDConfigurationFromClientcfg
 *  Description   : returns Player FD configuration from client.cfg
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       : STATUS
 *                  If clear mode support found in client.cfg,
 *                  it returns status OK else ERROR
 ******************************************************************************/
static STATUS GetPlayerFDConfigurationFromClientcfg (char *file_name,UBYTE fd_id,ULONG *fd_state)
{
    STATUS ret_val = OK;
    bool clear_state = false;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    /* Open the client.cfg file */
    ret_val = OpenClientcfgFile(file_name, &file_handle);
    if(ret_val == OK)
    {
        /* Read the default startup channel number */
        if(SYSTEMCONFIG_GetBooleanValue(file_handle,
                    "CLIENT_PLAYER_FD_CONFIGURATION",
                    "PLAYER_CLEARMODE_SUPPORT",
                    &clear_state)
                    != SYSTEMCONFIG_STATUS_OK)
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetPlayerFDConfigurationFromClientcfg()", " #### Error #### unable to read player FD config from the config file \n\n"));
            ret_val = ERROR;
        }
        else
        {
            *fd_state = clear_state;
        }
    }

    return ret_val;
}


/*******************************************************************************
 *
 *  Function Name : GetDefaultStartupServiceFromClientcfg
 *  Description   : returns the default startup channel lcn value from client.cfg
 *
 *  Parameters    : Default startup channel number.
 *
 *  Changes       :
 *  Returns       : STATUS
 *                  If default startup channel number found in client.cfg,
 *                  it returns status OK else ERROR
 ******************************************************************************/

static STATUS GetDefaultStartupServiceFromClientcfg (char *file_name,SERVICE_CHANNEL_NUM *channel_num)
{
    STATUS ret_val = OK;
    uint32_t default_channel_number = 0;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    if(f_client_cfg_default_startup_channel_number == CLIENT_CFG_INVALID_PARM_VALUE_UINT32)
    {
        /* Open the client.cfg file */
        ret_val = OpenClientcfgFile(file_name, &file_handle);
        if(ret_val == OK)
        {
            /* Read the default startup channel number */
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "DEFAULT_TUNING_CONFIGURATION",
                    "CLIENT_DEFAULT_STARTUP_CHANNEL_NUM",
                    &default_channel_number)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDefaultStartupServiceFromClientcfg()", " #### Error #### unable to read CLIENT_DEFAULT_STARTUP_CHANNEL_NUM from the config file \n\n"));
                f_client_cfg_default_startup_channel_number = CLIENT_CFG_INVALID_PARM_VALUE_UINT32;
                ret_val = ERROR;
            }
            else
            {
                f_client_cfg_default_startup_channel_number = (USHORT) default_channel_number;
            }
        }
    }

    if(ret_val == OK)
    {
        *channel_num = (USHORT) f_client_cfg_default_startup_channel_number;
    }

    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : GetAutoStandbyRebootConfigFromClientcfg
 *
 *  Description   : Function to get auto standby reboot configuration value from client.cfg
 *
 *  Parameters    : standbyConfigInfo - fill all the auto standby reboot config into this buffer
 *
 *  Changes       :
 *  Returns       : STATUS
 *                  OK - cfg read and data fill success
 *                  ERROR - failed to read/ fill auto standby reboot releated config
 ******************************************************************************/
static STATUS GetAutoStandbyRebootConfigFromClientcfg(AUTO_STANDBY_REBOOT_CONFIG *auto_standby_reboot_config)
{
    STATUS  ret_val = ERROR;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    do
    {
        if(NULL == auto_standby_reboot_config)
        {
            CORE_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "GetAutoStandbyRebootConfigFromClientcfg", "arg:autoStandbyRebootConfig is null"));
            break;
        }

        if(ret_val = OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle) != OK)
        {
            CORE_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "GetAutoStandbyRebootConfigFromClientcfg","#### Error #### OpenClientcfgFile () Failed to open file %s\n",
                                    CLIENT_CONFIG_FILE_NAME));
            file_handle = SYSTEMCONFIG_HANDLE_INVALID;
            break;
        }

        if(SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(
                                                    file_handle,
                                                    AUTO_STANDBY_REBOOT_SECTION_NAME,
                                                    BOX_WAIT_TIME_IN_USER_STANDBY,
                                                    &(auto_standby_reboot_config->min_wait_time_in_user_standby)))
        {
            CORE_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"GetAutoStandbyRebootConfigFromClientcfg", "Failed to read WAIT_TIME_IN_STANDBY_USER value from cfg file"));
            break;
        }

        if(SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(
                                                    file_handle,
                                                    AUTO_STANDBY_REBOOT_SECTION_NAME,
                                                    MINIMUM_STB_RUN_TIME_TO_REBOOT,
                                                    &(auto_standby_reboot_config->min_stb_run_time)))
        {
            CORE_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"GetAutoStandbyRebootConfigFromClientcfg", "Failed to read MINIMUM_STB_RUN_TIME value from cfg file"));
            break;
        }

        if(SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(
                                                    file_handle,
                                                    AUTO_STANDBY_REBOOT_SECTION_NAME,
                                                    MINIMUM_STANDBY_REBOOT_GUARD_TIME,
                                                    &(auto_standby_reboot_config->min_guard_time_in_standby_reboot)))
        {
            CORE_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"GetAutoStandbyRebootConfigFromClientcfg","Failed to read MINIMUM_STANDBY_REBOOT_GUARD_TIME value from cfg file"));
            break;
        }

        /* MINIMUM_STB_RUN_TIME_CE is optional */
       SYSTEMCONFIG_GetIntegerValue(
                	file_handle,
                    AUTO_STANDBY_REBOOT_SECTION_NAME,
                    MINIMUM_STB_RUN_TIME_CE,
                    &(auto_standby_reboot_config->min_stb_run_time_CE));

        /* REBOOT_CONFIRMATION_TIMEOUT is optional */
       SYSTEMCONFIG_GetIntegerValue(
                    file_handle,
                    AUTO_STANDBY_REBOOT_SECTION_NAME,
                    REBOOT_CONFIRMATION_TIMEOUT,
                    &(auto_standby_reboot_config->reboot_confirmation_timeout));

        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetAutoStandbyRebootConfigFromClientcfg",
                        "cfg read value in secs. user_standby:%u stb time reboot:%u reboot guard time:%u CE reboot time:%u reboot confirm timeout:%u",
                        auto_standby_reboot_config->min_wait_time_in_user_standby,
                        auto_standby_reboot_config->min_stb_run_time,
                        auto_standby_reboot_config->min_guard_time_in_standby_reboot,
                        auto_standby_reboot_config->min_stb_run_time_CE,
                        auto_standby_reboot_config->reboot_confirmation_timeout));

        /* mark return value as true if all cfg read success */
        ret_val = OK;
    }while(false);

    return(ret_val);
}

/*******************************************************************************
 *
 *  Function Name : GetTimeOffsetForIpOperatingModeFromClientCfg
 *
 *  Description   : Function to get time offset value for Unicast mode from client.cfg
 *
 *  Parameters    : time_offset - fill time offset value for Unicast mode / IP Operating
 *                  Mode into this buffer
 *
 *  Changes       :
 *  Returns       : STATUS
 *                  OK - cfg read and data fill success
 *                  ERROR - failed to read/ fill time offset config
 ******************************************************************************/
static STATUS GetTimeOffsetForIpOperatingModeFromClientCfg(uint32_t *time_offset)
{
    STATUS  ret_val = ERROR;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    do
    {
        if(NULL == time_offset)
        {
            CORE_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "GetTimeOffsetForIpOperatingModeFromClientCfg", "arg:time_offset is null"));
            break;
        }

        if(OK != OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
        {
            CORE_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "GetTimeOffsetForIpOperatingModeFromClientCfg","#### Error #### OpenClientcfgFile () Failed to open file %s\n",
                                    CLIENT_CONFIG_FILE_NAME));
            file_handle = SYSTEMCONFIG_HANDLE_INVALID;
            ret_val = ERROR;
            break;
        }

        if(SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(
                                                    file_handle,
                                                    AUTO_STANDBY_SECTION_NAME,
                                                    DEFAULT_TIME_OFFSET_VALUE,
                                                    time_offset))
        {
            CORE_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"GetTimeOffsetForIpOperatingModeFromClientCfg", "Failed to read CLIENT_DEFAULT_TIME_OFFSET_MINS value from cfg file"));
            ret_val = ERROR;
            break;
        }

        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetTimeOffsetForIpOperatingModeFromClientCfg",
                        "cfg read value in mins time_offset:%u", *time_offset));

        /* mark return value as true if all cfg read success */
        ret_val = OK;
    }while(false);

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetTimeOffsetForIpOperatingModeFromClientCfg",
                    "returns : %d", ret_val));

    return(ret_val);
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetForceSyncConfig
 *  Description   : returns the CLIENT_BLOCKED_SERVICES_FORCE_SYNC_FLAG value from client.cfg
 *
 *  Parameters    : void
 *
 *  Changes       :
 *  Returns       : True : If CLIENT_BLOCKED_SERVICES_FORCE_SYNC_FLAG is defined true.
 *                  False: If client CLIENT_BLOCKED_SERVICES_FORCE_SYNC_FLAG is defined False or not defined.
 ******************************************************************************/
BOOLEAN CLIENT_GetForceSyncConfig (void)
{
    static bool is_blocked_service_force_sync_flag_read = false;

    if(is_blocked_service_force_sync_flag_read == false)
    {
        SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

        if (OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
        {
            if(SYSTEMCONFIG_GetBooleanValue(file_handle,
                    "CLIENT_DEFAULT_CLOUD_SYNC_FIELD_FLAG",
                    "CLIENT_FORCE_SYNC_FLAG",
                    &f_client_cfg_force_sync_flag)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                f_client_cfg_force_sync_flag= false;
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetForceSyncConfig",
                            "#### Error #### unable to read CLIENT_BLOCKED_SERVICES_FORCE_SYNC_FLAG from the config file"));
            }
        }
        is_blocked_service_force_sync_flag_read = true;
    }
    return f_client_cfg_force_sync_flag;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetGreenFactoryImageSetting
 *  Description   : returns the value set in GREENFACTORY_IMAGE or false if it is not defined
 *
 *  Parameters    : void
 *
 *  Changes       :
 *  Returns       : True : If GREENFACTORY_IMAGE is defined true.
 *                  False: If GREENFACTORY_IMAGE is defined False or not defined.
 ******************************************************************************/
BOOLEAN CLIENT_GetGreenFactoryConfig(void)
{
    static bool is_green_factory_image_flag_read = false;

#ifdef ENABLE_GREENFACTORY_IMAGE
    return true;
#endif

    if(is_green_factory_image_flag_read == false)
    {
        SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

        if (OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
        {
            if(SYSTEMCONFIG_GetBooleanValue(file_handle,
                    "GREENFACTORY_SETTINGS",
                    "GREENFACTORY_IMAGE",
                    &f_client_cfg_green_factory_flag)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                f_client_cfg_green_factory_flag = false;
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetGreenFactoryConfig",
                            "#### Error #### unable to read GREENFACTORY_IMAGE from the config file"));
            }
        }
        is_green_factory_image_flag_read = true;
    }
    return f_client_cfg_green_factory_flag;
}


/*******************************************************************************
 *
 *  Function Name : CLIENT_GetCloudSyncFeatureMask
 *  Description   : returns whether the cloud sync feature mask which has to be enabled from client.cfg
 *
 *  Parameters    : void
 *
 *  Changes       :
 *  Returns       : CLOUD_SYNC_FEATURE_MASK_NONE : If CLIENT_CLOUD_SYNC_FEATURE_MASK is defined as 0.
 *                  CLOUD_SYNC_FEATURE_MASK_ALL : If CLIENT_CLOUD_SYNC_FEATURE_MASK is defined as 255.
 ******************************************************************************/
CLOUD_SYNC_FEATURE_MASK CLIENT_GetCloudSyncFeatureMask (void)
{
    static bool is_sync_flag_read = false;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    if(is_sync_flag_read == false)
    {
        if (OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
        {
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "CLIENT_DEFAULT_CLOUD_SYNC_FIELD_FLAG",
                    "CLIENT_CLOUD_SYNC_FEATURE_MASK",
                    &f_client_cfg_cloud_sync_feature_mask)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                f_client_cfg_cloud_sync_feature_mask= CLOUD_SYNC_FEATURE_MASK_ALL;
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetCloudSyncFeatureMask",
                            "#### Error #### unable to read CLIENT_CLOUD_SYNC_FEATURE_MASK from the config file"));
            }
        }
        is_sync_flag_read = true;
    }
    return f_client_cfg_cloud_sync_feature_mask;
}

/*******************************************************************************
 *
 *  Function Name  : GetLocalPVREnabledStatusFromClientCfg
 *  Description    : returns CLIENT_LOCAL_PVR_ENABLED_STATUS value from client.cfg.
 *                   Default value is 1. 1, if preferred booking target is local.
 *                   0, if preferred booking target is cloud
 *
 *  Parameters     : [_out_] is_local_pvr_enabled. 1, if preferred booking target is local.
 *                   0, if preferred booking target is cloud
 *  Changes        :
 *  Returns        : OK/ERROR
 *
 ******************************************************************************/
static STATUS GetLocalPVREnabledStatusFromClientCfg(UBYTE *is_local_pvr_enabled)
{
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    if(f_client_cfg_local_pvr_enable_status == -1)
    {
        ret_val = OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle);
        if(ret_val == OK)
        {
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "CLIENT_DEFAULT_PREFERRED_BOOKING_TARGET_CONFIG",
                    "CLIENT_LOCAL_PVR_ENABLED_STATUS",
                    (uint32_t * )&f_client_cfg_local_pvr_enable_status)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetLocalPVREnabledStatusFromClientCfg",
                            "#### Error #### unable to read CLIENT_DEFAULT_PREFERRED_BOOKING_TARGET_CONFIG from the config file"));
                ret_val = ERROR;
            }
        }
    }
    if(ret_val == OK)
    {
        *is_local_pvr_enabled = (UBYTE) f_client_cfg_local_pvr_enable_status;
    }

    return ret_val;

}

static STATUS IsStaticPVRWhiteListEnabled ( char *file_name, UBYTE *is_whitelist_enabled )
{
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    if (f_client_cfg_default_is_whitelist_enabled == -1)
    {
        /* Open the client.cfg file */
        ret_val = OpenClientcfgFile(file_name, &file_handle);
        if(OK == ret_val)
        {
            /* Read the Card Bouquet ID */
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "DEFAULT_STATIC_PVR_CONFIGURATION",
                    "CLIENT_WHITELIST_ENABLED_STATUS",
                    (uint32_t *)&f_client_cfg_default_is_whitelist_enabled)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"IsStaticPVRWhiteListEnabled",
                            "#### Error #### unable to read DEFAULT_STATIC_PVR_CONFIGURATION from the config file"));
                f_client_cfg_default_is_whitelist_enabled = -1;
                ret_val = ERROR;
            }
        }
    }

    if (OK == ret_val)
    {
        *is_whitelist_enabled = (UBYTE)f_client_cfg_default_is_whitelist_enabled;
    }

    return ret_val;
}

static STATUS GetSEServiceSuppressionListFromClientConfig(void)
{
    STATUS ret_val = ERROR;
    SYSTEM_STATUS config_status = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    UBYTE cnt=0U;
    uint32_t config_value = 0U;
    char value[DEFAULT_CLIENT_CFG_DATA_SECTION_LEN] = "";

    /* Open the client.cfg file */
    if(OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
    {
        do{
            if((config_status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "CLIENT_SE_SERVICE_SUPRESSION_LIST",
                    "SE_SERVICE_SUPRESSION_LIST_SIZE",
                    &config_value))
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"GetSEServiceSuppressionListFromClientConfig",
                            "#### INFO #### unable to read SE_SERVICE_SUPRESSION_LIST_SIZE from the config file"));
                break;
            }
            else
            {
                f_se_serv_suppression_list.size = (UBYTE)config_value;
            }

            if(f_se_serv_suppression_list.size > MAX_SE_SUPPRESSED_SERVICES)
            {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetSEServiceSuppressionListFromClientConfig",
                            "#### WARN #### SE_SERVICE_SUPRESSION_LIST_SIZE exceeds limit[%d]", MAX_SE_SUPPRESSED_SERVICES));
                break;
            }

            for(cnt = 0; cnt< f_se_serv_suppression_list.size; cnt++)
            {
                (void)snprintf(value, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN, "SE_SUPPRESSED_SERVICES_%d_SERVICE_ID", cnt);
                if((config_status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                        "CLIENT_SE_SERVICE_SUPRESSION_LIST",
                        value,
                        &config_value))
                        != SYSTEMCONFIG_STATUS_OK)
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetSEServiceSuppressionListFromClientConfig",
                            "#### Error #### SE_SUPPRESSED_SERVICES_%d_SERVICE_ID from the config file", cnt));
                    break;
                }
                else
                {
                    f_se_serv_suppression_list.se_service_ref[cnt].service_id = (USHORT)config_value;
                }

                (void)snprintf(value, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN, "SE_SUPPRESSED_SERVICES_%d_TS_ID", cnt);
                if((config_status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                        "CLIENT_SE_SERVICE_SUPRESSION_LIST",
                        value,
                        &config_value))
                        != SYSTEMCONFIG_STATUS_OK)
                {
                    CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetSEServiceSuppressionListFromClientConfig",
                            "#### WARN #### unable to read SE_SUPPRESSED_SERVICES_%d_TS_ID from the config file", cnt));
                    break;
                }
                else
                {
                    f_se_serv_suppression_list.se_service_ref[cnt].transport_stream_id = (USHORT)config_value;
                }

                (void)snprintf(value, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN, "SE_SUPPRESSED_SERVICES_%d_ON_ID", cnt);
                if((config_status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                        "CLIENT_SE_SERVICE_SUPRESSION_LIST",
                        value,
                        &config_value))
                        != SYSTEMCONFIG_STATUS_OK)
                {
                    CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetSEServiceSuppressionListFromClientConfig",
                            "#### WARN #### unable to read SE_SUPPRESSED_SERVICES_%d_ON_ID from the config file", cnt));
                    break;
                }
                else
                {
                    f_se_serv_suppression_list.se_service_ref[cnt].original_network_id = (USHORT)config_value;
                }
            }

            if(config_status == SYSTEMCONFIG_STATUS_OK)
            {
                ret_val = OK;
            }
        }while(FALSE);
    }

    return ret_val;
}

static STATUS GetSEGenreSuppressionListFromClientConfig(void)
{
    STATUS ret_val = ERROR;
    SYSTEM_STATUS config_status = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    UBYTE cnt=0U;
    uint32_t config_value = 0U;
    char value[DEFAULT_CLIENT_CFG_DATA_SECTION_LEN] = "";

    /* Open the client.cfg file */
    if(OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
    {
        do{
            if((config_status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "CLIENT_SE_GENRE_SUPRESSION_LIST",
                    "SE_GENRE_SUPRESSION_LIST_SIZE",
                    &config_value))
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"GetSEGenreSuppressionListFromClientConfig",
                            "#### INFO #### unable to read SE_GENRE_SUPRESSION_LIST_SIZE from the config file"));
                break;
            }
            else
            {
                f_se_genre_suppression_list.size = (UBYTE)config_value;
            }

            if(f_se_genre_suppression_list.size > MAX_SE_SUPPRESSED_GENRES)
            {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetSEGenreSuppressionListFromClientConfig",
                            "#### WARN #### SE_GENRE_SUPRESSION_LIST_SIZE exceeds limit[%d]", MAX_SE_SUPPRESSED_GENRES));
                break;
            }

            for(cnt = 0; cnt< f_se_genre_suppression_list.size; cnt++)
            {
                (void)snprintf(value, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN, "SE_SUPPRESSED_GENRE_%d", cnt);
                if((config_status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                        "CLIENT_SE_GENRE_SUPRESSION_LIST",
                        value,
                        &config_value))
                        != SYSTEMCONFIG_STATUS_OK)
                {
                    CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetSEGenreSuppressionListFromClientConfig",
                            "#### WARN #### unable to read SE_SUPPRESSED_GENRE_%d from the config file", cnt));
                    break;
                }
                else
                {
                    f_se_genre_suppression_list.genre[cnt] = (UBYTE)config_value;
                }
            }

            if(config_status == SYSTEMCONFIG_STATUS_OK)
            {
                ret_val = OK;
            }
        }while(FALSE);
    }

    return ret_val;
}

static STATUS GetSEServiceTypeSuppressionListFromClientConfig(void)
{
    STATUS ret_val = ERROR;
    SYSTEM_STATUS config_status = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    UBYTE cnt=0U;
    uint32_t config_value = 0U;
    char value[DEFAULT_CLIENT_CFG_DATA_SECTION_LEN] = "";

    /* Open the client.cfg file */
    if(OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
    {
        do{
            if((config_status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "CLIENT_SE_SERVICE_TYPE_SUPRESSION_LIST",
                    "SE_SERVICE_TYPE_SUPRESSION_LIST_SIZE",
                    &config_value))
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"GetSEServiceTypeSuppressionListFromClientConfig",
                            "#### INFO #### unable to read SE_SERVICE_TYPE_SUPRESSION_LIST_SIZE from the config file"));
                break;
            }
            else
            {
                f_se_service_type_suppression_list.size = (UBYTE)config_value;
            }

            if(f_se_service_type_suppression_list.size > MAX_SE_SUPPRESSED_SERVICE_TYPES)
            {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetSEServiceTypeSuppressionListFromClientConfig",
                            "#### WARN #### SE_SERVICE_TYPE_SUPRESSION_LIST_SIZE exceeds limit[%d]", MAX_SE_SUPPRESSED_SERVICE_TYPES));
                break;
            }

            for(cnt = 0; cnt< f_se_service_type_suppression_list.size; cnt++)
            {
                (void)snprintf(value, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN, "SE_SUPPRESSED_SERVICE_TYPE_%d", cnt);
                if((config_status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                        "CLIENT_SE_SERVICE_TYPE_SUPRESSION_LIST",
                        value,
                        &config_value))
                        != SYSTEMCONFIG_STATUS_OK)
                {
                    CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetSEServiceTypeSuppressionListFromClientConfig",
                            "#### WARN #### unable to read SE_SUPPRESSED_SERVICE_TYPE_%d from the config file", cnt));
                    break;
                }
                else
                {
                    f_se_service_type_suppression_list.service_type[cnt] = (UBYTE)config_value;
                }
            }

            if(config_status == SYSTEMCONFIG_STATUS_OK)
            {
                ret_val = OK;
            }
        }while(FALSE);
    }

    return ret_val;
}

static STATUS GetSEConfigParamsFromClientConfig(void)
{
    STATUS ret_val = ERROR;
    SYSTEM_STATUS config_status = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    UBYTE cnt=0U;
    uint32_t config_value = 0U;
    char value[DEFAULT_CLIENT_CFG_DATA_SECTION_LEN] = "";

    /* Open the client.cfg file */
    if(OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
    {
        do{
            if((config_status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "CLIENT_SE_CONFIG_PARAMS",
                    "SE_AUTO_FAV_LIST_SIZE",
                    &config_value))
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"GetSEConfigParamsFromClientConfig",
                            "#### INFO #### unable to read SE_AUTO_FAV_LIST_SIZE from the config file"));
                break;
            }
            else
            {
                f_client_se_config_param.autofav_list_size = (USHORT)config_value;
            }

            if((config_status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "CLIENT_SE_CONFIG_PARAMS",
                    "SE_MIN_THRESHOLD_TIME",
                    &config_value))
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetSEConfigParamsFromClientConfig",
                            "#### WARN #### unable to read SE_MIN_THRESHOLD_TIME from the config file"));
                break;
            }
            else
            {
                f_client_se_config_param.min_threshold_time = (ULONG)config_value;
            }

            if((config_status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "CLIENT_SE_CONFIG_PARAMS",
                    "SE_IDLE_TIME",
                    &config_value))
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetSEConfigParamsFromClientConfig",
                            "#### WARN #### unable to read SE_IDLE_TIME from the config file"));
                break;
            }
            else
            {
                f_client_se_config_param.idle_time = (ULONG)config_value;
            }

            if((config_status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "CLIENT_SE_CONFIG_PARAMS",
                    "SE_OVERWRITE_DURATION",
                    &config_value))
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetSEConfigParamsFromClientConfig",
                            "#### WARN #### unable to read SE_OVERWRITE_DURATION from the config file"));
                break;
            }
            else
            {
                f_client_se_config_param.data_overwrite_duration = (UBYTE)config_value;
            }

            if((config_status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "CLIENT_SE_CONFIG_PARAMS",
                    "SE_CHNL_CHNG_WEIGHTAGE_MASK",
                    &config_value))
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetSEConfigParamsFromClientConfig",
                            "#### WARN #### unable to read SE_CHNL_CHNG_WEIGHTAGE_MASK from the config file"));
                break;
            }
            else
            {
                f_client_se_config_param.channel_change_weightage.weightage_mask = (UBYTE)config_value;
            }

            if((config_status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "CLIENT_SE_CONFIG_PARAMS",
                    "SE_WEIGHTAGE_OF_DURATION",
                    &config_value))
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetSEConfigParamsFromClientConfig",
                            "#### WARN #### unable to read SE_WEIGHTAGE_OF_DURATION from the config file"));
                break;
            }
            else
            {
                f_client_se_config_param.channel_change_weightage.weightage_of_duration = (UBYTE)config_value;
            }

            if((config_status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "CLIENT_SE_CONFIG_PARAMS",
                    "SE_WEIGHTAGE_OF_HIT",
                    &config_value))
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetSEConfigParamsFromClientConfig",
                            "#### WARN #### unable to read SE_WEIGHTAGE_OF_HIT from the config file"));
                break;
            }
            else
            {
                f_client_se_config_param.channel_change_weightage.weightage_of_hit = (UBYTE)config_value;
            }

            if((config_status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "CLIENT_SE_CONFIG_PARAMS",
                    "SE_WEIGHTAGE_OF_START_TIME",
                    &config_value))
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetSEConfigParamsFromClientConfig",
                            "#### WARN #### unable to read SE_WEIGHTAGE_OF_START_TIME from the config file"));
                break;
            }
            else
            {
                f_client_se_config_param.channel_change_weightage.weightage_of_start_time = (UBYTE)config_value;
            }

            if((config_status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "CLIENT_SE_CONFIG_PARAMS",
                    "SE_MIN_PERSIST_DURATION",
                    &config_value))
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetSEConfigParamsFromClientConfig",
                            "#### WARN #### unable to read SE_MIN_PERSIST_DURATION from the config file"));
                break;
            }
            else
            {
                f_client_se_config_param.min_persist_duration = (UBYTE)config_value;
            }

            if((config_status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "CLIENT_SE_CONFIG_PARAMS",
                    "SE_WEEK_IMPORTANCE_SIZE",
                    &config_value))
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetSEConfigParamsFromClientConfig",
                            "#### WARN #### unable to read SE_WEEK_IMPORTANCE_SIZE from the config file"));
                break;
            }
            else
            {
                f_client_se_config_param.stat_eng_week_imp.size = (UBYTE)config_value;
            }

            if(f_client_se_config_param.stat_eng_week_imp.size > EPGE_NV_MAX_AUTO_FAV_WEEKS)
            {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetSEConfigParamsFromClientConfig",
                            "#### WARN #### SE_WEEK_IMPORTANCE_SIZE exceeds limit[%d]", EPGE_NV_MAX_AUTO_FAV_WEEKS));
                break;
            }

            for(cnt = 0; cnt < f_client_se_config_param.stat_eng_week_imp.size; cnt++)
            {
                (void)snprintf(value, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN, "SE_IMPORTANCE_OF_WEEK_%d", cnt);
                if((config_status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                        "CLIENT_SE_CONFIG_PARAMS",
                        value,
                        &config_value))
                        != SYSTEMCONFIG_STATUS_OK)
                {
                    CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetSEConfigParamsFromClientConfig",
                            "#### WARN #### unable to read SE_IMPORTANCE_OF_WEEK_%d from the config file", cnt));
                    break;
                }
                else
                {
                    f_client_se_config_param.stat_eng_week_imp.week_importance[cnt] = (UBYTE)config_value;
                }
            }

            if(config_status == SYSTEMCONFIG_STATUS_OK)
            {
                ret_val = OK;
            }
        }while(FALSE);
    }

    return ret_val;
}

static STATUS GetNetworkInfoSizeFromClientcfg(UBYTE *size)
{
    STATUS ret_val = ERROR;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t nb_network_info = 0U;

    if(OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
    {
        if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                "CLIENT_NETWORK_INFO",
                "NB_NETWORK_INFO_POINTS",
                (uint32_t * )&nb_network_info)
                != SYSTEMCONFIG_STATUS_OK)
        {
            CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetNetworkInfoSizeFromClientcfg","#### Error #### unable to read NB_NETWORK_INFO_POINTS from the config file"));
        }
        else
        {
            *size = (UBYTE)nb_network_info;
            ret_val = OK;
        }
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetNetworkInfoSizeFromClientcfg","#### Error #### unable to open the config file"));
    }

    return ret_val;
}

static STATUS GetTSListFromClientConfig(SYSTEMCONFIG_HANDLE file_handle,
                                            USHORT network_info_indx,
                                            uint32_t ts_list_indx)
{
    STATUS ret_val = OK;
    uint32_t value = 0U;
    char section_name[DEFAULT_CLIENT_CFG_DATA_SECTION_LEN] = "";
    char field_name[DEFAULT_CLIENT_CFG_DATA_SECTION_LEN] = "";
    uint32_t buffer_len = EPGE_NV_MAX_SATELLITE_NAME;
    char ts_name[EPGE_NV_MAX_SATELLITE_NAME] = "";
    USHORT indx = 0U;

    do
    {
        (void)snprintf(section_name, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN, "TRANSPONDER_LIST_SATELLITE_%d", ts_list_indx);

        for(indx = 0U; indx < f_client_network_info[network_info_indx].num_transponder; indx++)
        {
            f_client_network_info[network_info_indx].ts_list[indx].ts_delivery_descriptor.tag = 0U;

            (void)snprintf(field_name, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN, "TS_%d_NAME", indx);
            buffer_len = EPGE_NV_MAX_SATELLITE_NAME;
            if (SYSTEMCONFIG_GetStringValue(file_handle,
                    section_name,
                    field_name,
                    &buffer_len,
                    ts_name)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                 CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetTSListFromClientConfig","#### Error #### unable to read [%s][%s] from config file",section_name, field_name ));
                 ret_val = ERROR;
                 break;
            }
            else
            {
#ifdef ENABLE_SAFEC_LIB_SUPPORT
                strncpy_s((char *) f_client_network_info[network_info_indx].ts_list[indx].ts_name,
                        EPGE_NV_MAX_SATELLITE_NAME,
                        (const char *) ts_name,
                        strnlen_s((const char *)ts_name, EPGE_NV_MAX_SATELLITE_NAME));
#else
                strncpy((char *) f_client_network_info[network_info_indx].ts_list[indx].ts_name,
                        (const char *) ts_name,
                        EPGE_NV_MAX_SATELLITE_NAME);
#endif /*ENABLE_SAFEC_LIB_SUPPORT*/
            }

            (void)snprintf(field_name, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN, "TS_%d_TS_ID", indx);
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                  section_name,
                  field_name,
                  (uint32_t * )&value )
                  != SYSTEMCONFIG_STATUS_OK)
            {
                 CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetTSListFromClientConfig","#### Error #### unable to read [%s][%s] from config file",section_name, field_name ));
                 ret_val = ERROR;
                 break;
            }
            else
            {
                f_client_network_info[network_info_indx].ts_list[indx].ts_tid = (USHORT)value;
            }

            (void)snprintf(field_name, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN, "TS_%d_NETWORK_ID", indx);
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                  section_name,
                  field_name,
                  (uint32_t * )&value )
                  != SYSTEMCONFIG_STATUS_OK)
            {
                 CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetTSListFromClientConfig","#### Error #### unable to read [%s][%s] from config file",section_name, field_name ));
                 ret_val = ERROR;
                 break;
            }
            else
            {
                f_client_network_info[network_info_indx].ts_list[indx].ts_nid = (USHORT)value;
            }

            (void)snprintf(field_name, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN, "TS_%d_FREQUENCY", indx);
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                  section_name,
                  field_name,
                  (uint32_t * )&value )
                  != SYSTEMCONFIG_STATUS_OK)
            {
                 CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetTSListFromClientConfig","#### Error #### unable to read the FREQUENCY from the config file"));
                 ret_val = ERROR;
                 break;
            }
            else
            {
                f_client_network_info[network_info_indx].ts_list[indx].ts_delivery_descriptor.network.satellite.frequency = value;
            }

            (void)snprintf(field_name, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN, "TS_%d_SYMBOL_RATE", indx);
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                            section_name,
                            field_name,
                            (uint32_t * )&value)
                            != SYSTEMCONFIG_STATUS_OK)
            {
                 CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetTSListFromClientConfig","#### Error #### unable to read [%s][%s] from config file",section_name, field_name ));
                 ret_val = ERROR;
                 break;
            }
            else
            {
                f_client_network_info[network_info_indx].ts_list[indx].ts_delivery_descriptor.network.satellite.symbol_rate = value;
            }

            (void)snprintf(field_name, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN, "TS_%d_ORBITAL_POSITION", indx);
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                            section_name,
                            field_name,
                            (uint32_t * )&value)
                            != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetTSListFromClientConfig","#### Error #### unable to read [%s][%s] from config file",section_name, field_name ));
                ret_val = ERROR;
                break;
            }
            else
            {
                f_client_network_info[network_info_indx].ts_list[indx].ts_delivery_descriptor.network.satellite.orbital_position = (USHORT)value;
            }

            (void)snprintf(field_name, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN, "TS_%d_MODULATION", indx);
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                            section_name,
                            field_name,
                            (uint32_t * )&value)
                            != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetTSListFromClientConfig","#### Error #### unable to read the MODULATION from the config file"));
                ret_val = ERROR;
                break;
            }
            else
            {
                f_client_network_info[network_info_indx].ts_list[indx].ts_delivery_descriptor.network.satellite.modulation = (UBYTE)value;
            }

            (void)snprintf(field_name, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN, "TS_%d_FEC_INNER", indx);
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                            section_name,
                            field_name,
                            (uint32_t * )&value)
                            != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetTSListFromClientConfig","#### Error #### unable to read the FEC_INNER from the config file"));
                ret_val = ERROR;
                break;
            }
            else
            {
                f_client_network_info[network_info_indx].ts_list[indx].ts_delivery_descriptor.network.satellite.FEC_inner= (UBYTE)value;
            }

            (void)snprintf(field_name, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN, "TS_%d_WEST_EAST_FLAG", indx);
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                            section_name,
                            field_name,
                            (uint32_t * )&value)
                            != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetTSListFromClientConfig","#### Error #### unable to read the WEST_EAST_FLAG from the config file"));
                ret_val = ERROR;
                break;
            }
            else
            {
                f_client_network_info[network_info_indx].ts_list[indx].ts_delivery_descriptor.network.satellite.west_east_flag = (UBYTE)value;
            }

            (void)snprintf(field_name, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN, "TS_%d_POLARISATION", indx);
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                            section_name,
                            field_name,
                            (uint32_t * )&value)
                            != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetTSListFromClientConfig","#### Error #### unable to read [%s][%s] from config file",section_name, field_name ));
                ret_val = ERROR;
                break;
            }
            else
            {
                f_client_network_info[network_info_indx].ts_list[indx].ts_delivery_descriptor.network.satellite.polarisation = (UBYTE)value;
            }
        }
    }while(false);

    return ret_val;
}

static STATUS GetNetworkInfoFromClientcfg(void)
{
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    char section_name[DEFAULT_CLIENT_CFG_DATA_SECTION_LEN] = "";
    uint32_t buffer_len = EPGE_NV_MAX_SATELLITE_NAME;
    char satellite_name[EPGE_NV_MAX_SATELLITE_NAME] = "";
    USHORT indx = 0U;
    uint32_t value = 0U;
    uint32_t ts_list_indx = 0U;
    size_t size = 0U;

    ret_val = OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle);
    if(OK == ret_val)
    {
        for(indx = 0U; indx < f_client_cfg_nb_netwok_info_points; indx++)
        {
            (void)snprintf(section_name, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN, "CLIENT_NETWORK_SATELLITE_INFO_%d", indx);
            buffer_len = EPGE_NV_MAX_SATELLITE_NAME;
            if (SYSTEMCONFIG_GetStringValue(file_handle,
                    section_name,
                    "NAME",
                    &buffer_len,
                    satellite_name)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                 CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetNetworkInfoFromClientcfg","#### Error #### unable to read the NAME from the config file"));
                 ret_val = ERROR;
                 break;
            }
            else
            {
#ifdef ENABLE_SAFEC_LIB_SUPPORT
                strncpy_s((char *) f_client_network_info[indx].network_name,
                        EPGE_NV_MAX_SATELLITE_NAME,
                        (const char *) satellite_name,
                        strnlen_s((const char *)satellite_name, EPGE_NV_MAX_SATELLITE_NAME));
#else
                strncpy((char *) f_client_network_info[indx].network_name,
                        (const char *) satellite_name,
                        EPGE_NV_MAX_SATELLITE_NAME));
#endif /*ENABLE_SAFEC_LIB_SUPPORT*/
            }

            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                    section_name,
                    "NB_TRANSPONDERS",
                    (uint32_t * )&value)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetNetworkInfoFromClientcfg","#### Error #### unable to read NB_TRANSPONDERS from the config file"));
                ret_val = ERROR;
                break;
            }
            else
            {
                f_client_network_info[indx].num_transponder = (USHORT)value;
            }

            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                    section_name,
                    "NETWORK_ID",
                    (uint32_t * )&value)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetNetworkInfoFromClientcfg","#### Error #### unable to read NETWORK_ID from the config file"));
                ret_val = ERROR;
                break;
            }
            else
            {
                f_client_network_info[indx].network_id = (USHORT)value;
            }

            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                    section_name,
                    "DELIVERY_TAG",
                    (uint32_t * )&value)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetNetworkInfoFromClientcfg","#### Error #### unable to read DELIVERY_TAG from the config file"));
                ret_val = ERROR;
                break;
            }
            else
            {
                f_client_network_info[indx].tuning_data.tag = (USHORT)value;
            }

            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                  section_name,
                  "FREQUENCY",
                  (uint32_t * )&value )
                  != SYSTEMCONFIG_STATUS_OK)
            {
                 CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetNetworkInfoFromClientcfg","#### Error #### unable to read the FREQUENCY from the config file"));
                 ret_val = ERROR;
                 break;
            }
            else
            {
                f_client_network_info[indx].tuning_data.network.satellite.frequency = value;
            }

            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                            section_name,
                            "SYMBOL_RATE",
                            (uint32_t * )&value)
                            != SYSTEMCONFIG_STATUS_OK)
            {
                 CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetNetworkInfoFromClientcfg","#### Error #### unable to read the SYMBOL_RATE from the config file"));
                 ret_val = ERROR;
                 break;
            }
            else
            {
                f_client_network_info[indx].tuning_data.network.satellite.symbol_rate = value;
            }

            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                            section_name,
                            "ORBITAL_POSITION",
                            (uint32_t * )&value)
                            != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetNetworkInfoFromClientcfg","#### Error #### unable to read the ORBITAL_POSITION from the config file"));
                ret_val = ERROR;
                break;
            }
            else
            {
                f_client_network_info[indx].tuning_data.network.satellite.orbital_position = (USHORT)value;
            }

            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                            section_name,
                            "MODULATION",
                            (uint32_t * )&value)
                            != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetNetworkInfoFromClientcfg","#### Error #### unable to read the MODULATION from the config file"));
                ret_val = ERROR;
                break;
            }
            else
            {
                f_client_network_info[indx].tuning_data.network.satellite.modulation = (UBYTE)value;
            }

            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                            section_name,
                            "FEC_INNER",
                            (uint32_t * )&value)
                            != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetNetworkInfoFromClientcfg","#### Error #### unable to read the FEC_INNER from the config file"));
                ret_val = ERROR;
                break;
            }
            else
            {
                f_client_network_info[indx].tuning_data.network.satellite.FEC_inner = (UBYTE)value;
            }

            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                            section_name,
                            "WEST_EAST_FLAG",
                            (uint32_t * )&value)
                            != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetNetworkInfoFromClientcfg","#### Error #### unable to read the WEST_EAST_FLAG from the config file"));
                ret_val = ERROR;
                break;
            }
            else
            {
                f_client_network_info[indx].tuning_data.network.satellite.west_east_flag = (UBYTE)value;
            }

            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                            section_name,
                            "POLARISATION",
                            (uint32_t * )&value)
                            != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetNetworkInfoFromClientcfg","#### Error #### unable to read the POLARISATION from the config file"));
                ret_val = ERROR;
                break;
            }
            else
            {
                f_client_network_info[indx].tuning_data.network.satellite.polarisation = (UBYTE)value;
            }

            if(f_client_network_info[indx].num_transponder > 0U)
            {
                if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                        section_name,
                        "TRANSPONDER_LIST_INDEX",
                        (uint32_t * )&ts_list_indx)
                        != SYSTEMCONFIG_STATUS_OK)
                {
                    CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetNetworkInfoFromClientcfg","#### Error #### unable to read NB_SATELLITES from the config file"));
                    ret_val = ERROR;
                    break;
                }
                else
                {
                    size = f_client_network_info[indx].num_transponder* sizeof(TRANSPORT_STREAM);
                    f_client_network_info[indx].ts_list = (TRANSPORT_STREAM*)APIMalloc(size);
                    if(f_client_network_info[indx].ts_list != NULL)
                    {
#ifdef ENABLE_SAFEC_LIB_SUPPORT
                        memset_s(f_client_network_info[indx].ts_list, size, 0, size);
#else
                        memset(f_client_network_info[indx].ts_list, 0, size);
#endif /*ENABLE_SAFEC_LIB_SUPPORT*/
                        if((ret_val = GetTSListFromClientConfig(file_handle, indx, ts_list_indx)) != OK)
                        {
                            CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetNetworkInfoFromClientcfg","#### Error #### GetTSListFromClientConfig failed"));
                            APIFree(f_client_network_info[indx].ts_list);
                            f_client_network_info[indx].ts_list = NULL;
                            f_client_network_info[indx].num_transponder = 0U;
                            break;
                        }
                    }
                    else
                    {
                        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetNetworkInfoFromClientcfg","#### Error #### Memory allocation failed"));
                        ret_val = ERROR;
                        break;
                    }
                }
            }
        }
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetNetworkInfoFromClientcfg","#### Error #### Not able to open config file"));
    }
    return ret_val;
}

static STATUS GetNetworkConfigDataSizeFromClientcfg(UBYTE *size)
{
    STATUS ret_val = ERROR;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t nb_items = 0U;

    if(OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
    {
        if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                "DEFAULT_NETWORK_CONFIG_DATA",
                "NB_DEFAULT_NETWORK_DATA",
                (uint32_t * )&nb_items)
                != SYSTEMCONFIG_STATUS_OK)
        {
            CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetNetworkConfigDataSizeFromClientcfg","#### Error #### unable to read NB_ITEMS from the config file"));
        }
        else
        {
            *size = (UBYTE)nb_items;
            ret_val = OK;
        }
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetNetworkConfigDataSizeFromClientcfg","#### Error #### unable to open the config file"));
    }

    return ret_val;
}

static STATUS GetNetworkConfigDataFromClientcfg(void)
{
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    char field_name[DEFAULT_CLIENT_CFG_DATA_SECTION_LEN] = "";
    USHORT indx = 0U;
    uint32_t value = 0U;

    ret_val = OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle);
    if(OK == ret_val)
    {
        for(indx = 0U; indx < f_client_default_network_config_size; indx++)
        {
            (void)snprintf(field_name, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN, "LNB_%d_NETWORK_SATELLITE_INFO_INDEX", indx);
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                            "DEFAULT_NETWORK_CONFIG_DATA",
                            field_name,
                            (uint32_t * )&value)
                            != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetNetworkConfigDataFromClientcfg","#### Error #### unable to read %s from the config file", field_name));
                ret_val = ERROR;
                break;
            }
            /* It is made sure that the f_client_network_info is updated already*/
            else if(value >= f_client_cfg_nb_netwok_info_points)
            {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetNetworkConfigDataFromClientcfg","#### Error #### Invalid index [%d] NetworkInfo size[%d]", value, f_client_cfg_nb_netwok_info_points));
                /* Fallback to 0th index*/
                value = 0U;
            }
            f_client_default_network_config[indx].network_info_index = (UBYTE)value;
            f_client_default_network_config[indx].tuning_data = f_client_network_info[value].tuning_data;
        }
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetNetworkConfigDataFromClientcfg","#### Error #### unable to open the config file"));
        ret_val = ERROR;
    }

    return ret_val;
}

static STATUS GetDefaultAudioPrefLangFromClientConfig(_out_ ISO639 *audio_pref_lang)
{
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    char section_name[FONT_SECTION_NAME_LENGTH];
    uint32_t string_length = 0;
    uint32_t num_pref_language = 0;
    USHORT lang_index = 0;

    if (NULL == audio_pref_lang)
    {
        return ERROR;
    }

    if (NULL == f_client_cfg_audio_pref_lang)
    {
        ret_val = OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle);
        if (OK == ret_val)
        {
            if (SYSTEMCONFIG_GetIntegerValue(file_handle,
                            "CLIENT_DEFAULT_AUDIO_PREF_LANG",
                            "NUM_PREF_LANG",
                            (uint32_t *)&num_pref_language)
                            != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetDefaultAudioPrefLangFromClientConfig",
                    "#### Error #### unable to read NUM_PREF_LANG from the config file"));
                ret_val = ERROR;
            }

            if (OK == ret_val)
            {
                f_client_cfg_audio_pref_lang = (ISO639 *)APIMalloc(num_pref_language * sizeof(ISO639));
            }

            if (NULL != f_client_cfg_audio_pref_lang)
            {
                f_client_cfg_num_audio_pref_lang = num_pref_language;
                memzero_s(f_client_cfg_audio_pref_lang, (num_pref_language * sizeof(ISO639)));

                for (lang_index = 0; lang_index < num_pref_language; lang_index ++)
                {
                    snprintf(section_name, FONT_SECTION_NAME_LENGTH, "AUDIO_LANG_%d", lang_index);
                    string_length = sizeof(ISO639);

                    /* Read the default audio language */
                    if (SYSTEMCONFIG_GetStringValue(file_handle,
                            (const char*) "CLIENT_DEFAULT_AUDIO_PREF_LANG",
                             section_name,
                             (uint32_t *)&string_length, (char *)f_client_cfg_audio_pref_lang[lang_index].lang)
                            != SYSTEMCONFIG_STATUS_OK)
                    {
                        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDefaultAudioPrefLangFromClientConfig()",
                                        "#### Error #### unable to read CLIENT_DEFAULT_AUDIO_PREF_LANG, %s from the config file", section_name));
                        ret_val = ERROR;
                        break;
                    }
                }
            }
            else
            {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetDefaultAudioPrefLangFromClientConfig","#### Error #### failed to allocate"));
                ret_val = ERROR;
            }
        }
        else
        {
            CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetDefaultAudioPrefLangFromClientConfig","#### Error #### unable to open the config file"));
            ret_val = ERROR;
        }
    }

    /* Copy the values from cache */
    if (OK == ret_val)
    {
        memcpy_s(audio_pref_lang, f_client_cfg_num_audio_pref_lang * sizeof(ISO639),
            f_client_cfg_audio_pref_lang, f_client_cfg_num_audio_pref_lang * sizeof(ISO639));
    }
    return ret_val;
}

static STATUS GetDefaultSubtitlePrefLangFromClientConfig(_out_ ISO639 *subtitle_pref_lang)
{
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    char section_name[FONT_SECTION_NAME_LENGTH];
    uint32_t string_length = 0;
    uint32_t num_pref_language = 0;
    USHORT lang_index = 0;

    if (NULL == subtitle_pref_lang)
    {
        return ERROR;
    }

    if (NULL == f_client_cfg_subtitle_pref_lang)
    {
        ret_val = OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle);
        if (OK == ret_val)
        {
            if (SYSTEMCONFIG_GetIntegerValue(file_handle,
                            "CLIENT_DEFAULT_SUBTITLE_PREF_LANG",
                            "NUM_PREF_LANG",
                            (uint32_t *)&num_pref_language)
                            != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetDefaultSubtitlePrefLangFromClientConfig",
                    "#### Error #### unable to read NUM_PREF_LANG from the config file"));
                ret_val = ERROR;
            }

            if (OK == ret_val)
            {
                f_client_cfg_subtitle_pref_lang = (ISO639 *)APIMalloc(num_pref_language * sizeof(ISO639));
            }

            if (NULL != f_client_cfg_subtitle_pref_lang)
            {
                f_client_cfg_num_subtitle_pref_lang = num_pref_language;
                memzero_s(f_client_cfg_subtitle_pref_lang, (num_pref_language * sizeof(ISO639)));

                for (lang_index = 0; lang_index < num_pref_language; lang_index ++)
                {
                    snprintf(section_name, FONT_SECTION_NAME_LENGTH, "SUBT_LANG_%d", lang_index);
                    string_length = sizeof(ISO639);

                    /* Read the default subtitle language */
                    if (SYSTEMCONFIG_GetStringValue(file_handle,
                            (const char*) "CLIENT_DEFAULT_SUBTITLE_PREF_LANG",
                             section_name,
                             (uint32_t *)&string_length, (char *)f_client_cfg_subtitle_pref_lang[lang_index].lang)
                            != SYSTEMCONFIG_STATUS_OK)
                    {
                        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDefaultSubtitlePrefLangFromClientConfig()",
                                        "#### Error #### unable to read CLIENT_DEFAULT_SUBTITLE_PREF_LANG, %s from the config file", section_name));
                        ret_val = ERROR;
                        break;
                    }
                }
            }
            else
            {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetDefaultSubtitlePrefLangFromClientConfig","#### Error #### failed to allocate"));
                ret_val = ERROR;
            }
        }
        else
        {
            CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetDefaultSubtitlePrefLangFromClientConfig","#### Error #### unable to open the config file"));
            ret_val = ERROR;
        }
    }

    /* Copy the values from cache */
    if (OK == ret_val)
    {
        memcpy_s(subtitle_pref_lang, f_client_cfg_num_subtitle_pref_lang * sizeof(ISO639),
            f_client_cfg_subtitle_pref_lang, f_client_cfg_num_subtitle_pref_lang * sizeof(ISO639));
    }
    return ret_val;
}

static STATUS GetDefaultVideoModeFromClientConfig(UBYTE *video_mode)
{
    STATUS ret_val = ERROR;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t mode = 0U;

    if(OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
    {
        if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                "CLIENT_OUTPUT_CONFIG_DATA",
                "DEFAULT_VIDEO_MODE",
                (uint32_t * )&mode)
                != SYSTEMCONFIG_STATUS_OK)
        {
            CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetDefaultVideoModeFromClientConfig","#### Error #### unable to read DEFAULT_VIDEO_MODE from the config file"));
        }
        else
        {
            *video_mode = (UBYTE)mode;
            ret_val = OK;
        }
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetDefaultVideoModeFromClientConfig","#### Error #### unable to open the config file"));
    }
    return ret_val;
}

static STATUS GetParentalMappingTableSizeFromClientConfig(UBYTE *table_size)
{
    STATUS ret_val = ERROR;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t size = 0U;

    if(OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
    {
        if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                "CLIENT_PARENTAL_MAPPING_DATA",
                "PARENTAL_MAPPING_TABLE_SIZE",
                (uint32_t * )&size)
                != SYSTEMCONFIG_STATUS_OK)
        {
            CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetParentalMappingTableSizeFromClientConfig","#### Error #### unable to read PARENTAL_MAPPING_TABLE_SIZE from the config file"));
        }
        else if(size > MAX_PARENTAL_MAPPING_TABLE_SIZE)
        {
            CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetParentalMappingTableSizeFromClientConfig","#### Error #### Invalid PARENTAL_MAPPING_TABLE_SIZE: [%d] Max[%d]", size, MAX_PARENTAL_MAPPING_TABLE_SIZE));
        }
        else
        {
            *table_size = (UBYTE)size;
            ret_val = OK;
        }
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetParentalMappingTableSizeFromClientConfig","#### Error #### unable to open the config file"));
    }
    return ret_val;
}

static STATUS GetParentalMappingTableFromClientConfig(UBYTE table_size)
{
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t table_index = 0U;
    char field_name[DEFAULT_CLIENT_CFG_DATA_SECTION_LEN] = "";
    uint32_t rating = 0U;

    if(OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
    {
        for(table_index = 0U; table_index < table_size; table_index++)
        {
            (void)snprintf(field_name, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN, "IVP_PARENTAL_RATING_%d", table_index);
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "CLIENT_PARENTAL_MAPPING_DATA",
                    field_name,
                    (uint32_t * )&rating)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetParentalMappingTableFromClientConfig","#### Error #### unable to read %s from the config file", field_name));
                ret_val = ERROR;
            }
            else
            {
                f_client_cfg_parental_mapping_table[table_index].ivp_parental_value = (UBYTE)rating;
            }

            (void)snprintf(field_name, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN, "CARD_PARENTAL_RATING_%d", table_index);
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "CLIENT_PARENTAL_MAPPING_DATA",
                    field_name,
                    (uint32_t * )&rating)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetParentalMappingTableFromClientConfig","#### Error #### unable to read %s from the config file", field_name));
                ret_val = ERROR;
            }
            else
            {
                f_client_cfg_parental_mapping_table[table_index].card_parental_value = (UBYTE)rating;
            }
        }
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetParentalMappingTableFromClientConfig","#### Error #### unable to open the config file"));
        ret_val = ERROR;
    }
    return ret_val;
}
static STATUS GetValidBluetoothRcuNameFromClientConfig( _in_ const char *rcu_name)
{
    STATUS status = NOT_OK;
    SYSTEMCONFIG_HANDLE client_cfg_Handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t string_length = BLUETOOTH_RCU_NAME_MAX_LENGTH;
    char rcu_configured_name[BLUETOOTH_RCU_NAME_MAX_LENGTH]={0};
    int32_t str_cmp_result = 0;

    do
    {
        if(strlen(f_client_cfg_rcu_name)== 0)
        {
            if(OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &client_cfg_Handle))
            {
                if(SYSTEMCONFIG_GetStringValue(client_cfg_Handle,
                            "BLUETOOTH_RCU_CONFIGURATION",
                            "BLUETOOTH_RCU_NAME",
                            (uint32_t*)&string_length,
                            (char*)rcu_configured_name)!= SYSTEMCONFIG_STATUS_OK)
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetValidBluetoothRcuNameFromClientConfig","#### Error #### unable to read BLUETOOTH_RCU_NAME from the config file"));
                    break;
                }
                strcpy_s(f_client_cfg_rcu_name,BLUETOOTH_RCU_NAME_MAX_LENGTH,rcu_configured_name);
            }
        }
        if(strlen(f_client_cfg_rcu_name) > 0)
        {
            strcmp_s((const char*)rcu_name,BLUETOOTH_RCU_NAME_MAX_LENGTH,f_client_cfg_rcu_name,&str_cmp_result);
            if(str_cmp_result == 0)
            {
                status = OK;
            }
        }
    }while(0);
    return status;
}

/* Returns whether ITV needs to be exited or not on unhandled viewing problems
 * (value from client.cfg) */
static STATUS ExitInteractiveForUnhandledViewingProblemSupported (BOOLEAN *enabled)
{
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    static bool is_interactive_for_unhandled_viewing_problem_read = false;

    if(is_interactive_for_unhandled_viewing_problem_read == false)
    {
        if (ret_val == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
        {
            if(SYSTEMCONFIG_GetBooleanValue(file_handle,
                    "CLIENT_EXIT_INTERACTIVE_CONFIG_FOR_VIEWING_PROBLEM",
                    "CLIENT_EXIT_INTERACTIVE_FOR_UNHANDLED_VIEWING_PROBLEM",
                    &f_client_cfg_is_interactive_for_unhandled_viewing_problem_supported)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                f_client_cfg_is_interactive_for_unhandled_viewing_problem_supported= false;
                ret_val = ERROR;
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ExitInteractiveForUnhandledViewingProblemSupported",
                            "#### Error #### unable to read CLIENT_EXIT_INTERACTIVE_CONFIG_FOR_VIEWING_PROBLEM from the config file"));
            }
        }
        is_interactive_for_unhandled_viewing_problem_read = true;
    }

    if(ret_val == OK)
    {
        *enabled = f_client_cfg_is_interactive_for_unhandled_viewing_problem_supported;
    }
    return ret_val;
}

/* Returns viewing problems for which ITV has to be exited (value from client.cfg) */
static STATUS GetInteractiveExitViewingProblems(ULONG *itv_exit_viewing_problems)
{
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    if(f_client_cfg_interactive_exit_viewing_problems == -1)
    {
        ret_val = OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle);
        if(ret_val == OK)
        {
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "CLIENT_EXIT_INTERACTIVE_CONFIG_FOR_VIEWING_PROBLEM",
                    "CLIENT_INTERACTIVE_EXIT_VIEWING_PROBLEMS",
                    (uint32_t *)&f_client_cfg_interactive_exit_viewing_problems)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetInteractiveExitViewingProblems",
                    "#### Error #### unable to read CLIENT_INTERACTIVE_EXIT_VIEWING_PROBLEMS from the config file"));
                f_client_cfg_interactive_exit_viewing_problems = -1;
                ret_val = ERROR;
            }
        }
    }

    if(ret_val == OK)
    {
        *itv_exit_viewing_problems = (ULONG) f_client_cfg_interactive_exit_viewing_problems;
    }
    return ret_val;
}

static STATUS GetUSBWhiltelistDeviceListSizeFromClientcfg(UBYTE *size)
{
    STATUS ret_val = ERROR;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t nb_items = 0U;

    if(OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
    {
        if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                "CLIENT_USB_WHITELIST_CONFIGURATION",
                "CLIENT_USB_WHITELIST_DEVICE_COUNT",
                (uint32_t * )&nb_items)
                != SYSTEMCONFIG_STATUS_OK)
        {
            CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                "GetUSBWhiltelistDeviceListSizeFromClientcfg",
                "#### Error #### unable to read NB_ITEMS from the config file"));
        }
        else
        {
            *size = (UBYTE)nb_items;
            ret_val = OK;
        }
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetNetworkConfigDataSizeFromClientcfg","#### Error #### unable to open the config file"));
    }

    return ret_val;
}

static STATUS CreateUSBWhitelistedDeviceFromClientcfg (UBYTE device_count)
{
    char section_name[DEFAULT_CLIENT_CFG_DATA_SECTION_LEN]={0};
    STATUS ret_val = ERROR;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t loop_count = 0;
    uint32_t vendor_id = 0;
    uint32_t product_id = 0;

    if( (device_count > 0))
    {
        /* Open the client.cfg file */
        ret_val = OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle);

        if(ret_val == OK)
        {
            /* Read the font info from client.cfg and coustruct dynamic SUBTITLE_FONTS list */
            for(loop_count = 0; loop_count < device_count; loop_count++)
            {
#ifdef ENABLE_SAFEC_LIB_SUPPORT
                memset_s(section_name, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN, 0, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN);
#else
                memset(section_name, 0, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN);
#endif /*ENABLE_SAFEC_LIB_SUPPORT*/
                (void)sprintf(section_name, CLIENT_USB_WHITELIST_DEVICE_SECTION_NAME"%d", loop_count);

                /* Read the vendor_id */
                if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                            (const char*) section_name,
                            "VENDOR_ID",
                             (uint32_t *)&vendor_id)
                             != SYSTEMCONFIG_STATUS_OK)
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateUSBWhitelistedDeviceFromClientcfg()",
                                        "#### Error #### unable to read VENDOR_ID from the config file"));
                    ret_val = ERROR;
                    return ret_val;
                }
                else
                {
                   f_client_cfg_device_list[loop_count].vendor_id = vendor_id;
                }

                /* Read the product_id */
                if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                                (const char*) section_name,
                                                "PRODUCT_ID",
                                                (uint32_t *)&product_id)
                                                != SYSTEMCONFIG_STATUS_OK)
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateUSBWhitelistedDeviceFromClientcfg()",
                                       "#### Error #### unable to read PRODUCT_ID From the config file"));
                    ret_val = ERROR;
                    return ret_val;
                }
                else
                {
                    f_client_cfg_device_list[loop_count].product_id = product_id;
                }
            }
        }
        else
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateUSBWhitelistedDeviceFromClientcfg()",
                                        "#### Error #### unable to open config file.Can't proceed!!!"));

        }
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateUSBWhitelistedDeviceFromClientcfg()",
                            "#### Error #### Invalid input variable/s. Cant create font list."));
    }
    return ret_val;
}

static STATUS GetNDSCasWhiteListSizeFromClientConfig(UBYTE *list_size)
{
    STATUS ret_val = ERROR;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t size = 0U;

    if(OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
    {
        if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                "CLIENT_NDS_CAM_SUPPORT",
                "CLIENT_WHITELIST_NDS_CAS_IDS_LIST_COUNT",
                (uint32_t * )&size)
                != SYSTEMCONFIG_STATUS_OK)
        {
            CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetNDSCasWhiteListSizeFromClientConfig","#### Error #### unable to read CLIENT_WHITELIST_NDS_CAS_IDS_LIST_COUNT from the config file"));
        }
        else if(size > MAX_NDS_CAS_IDS_WHITE_LIST_SIZE)
        {
            CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetNDSCasWhiteListSizeFromClientConfig","#### Error #### Invalid CLIENT_WHITELIST_NDS_CAS_IDS_LIST_COUNT: [%d] Max[%d]", size, MAX_NDS_CAS_IDS_WHITE_LIST_SIZE));
        }
        else
        {
            *list_size = (UBYTE)size;
            ret_val = OK;
        }
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetNDSCasWhiteListSizeFromClientConfig","#### Error #### unable to open the config file"));
    }
    return ret_val;
}

static STATUS GetNDSCasWhiteListFromClientConfig(UBYTE list_size)
{
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t list_index = 0U;
    char field_name[DEFAULT_CLIENT_CFG_DATA_SECTION_LEN] = "";
    uint32_t nds_cas_id = 0U;

    if(OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
    {
        for(list_index = 0U; list_index < list_size; list_index++)
        {
            (void)snprintf(field_name, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN, "WHITE_LIST_NDS_CAS_ID_%d", list_index);
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "CLIENT_NDS_CAM_SUPPORT",
                    field_name,
                    (uint32_t * )&nds_cas_id)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetNDSCasWhiteListFromClientConfig","#### Error #### unable to read %s from the config file", field_name));
                ret_val = ERROR;
                break;
            }
            else
            {
                f_client_cfg_nds_cas_id_white_list[list_index] = (USHORT)nds_cas_id;
            }
        }
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetNDSCasWhiteListFromClientConfig","#### Error #### unable to open the config file"));
        ret_val = ERROR;
    }
    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : GetPsuedoEitPFSchedulingModeFromClientCfg
 *  Description   : returns the PSEUDO_EITPF_SCHEDULING_MODE value from client.cfg
 *
 *  Parameters    : file_name, eitpf_scheduling_mode
 *
 *  Changes       : f_client_cfg_eitpf_scheduling_mode
 *  Returns       : STATUS
 *                  If CLIENT_PSEUDO_EITPF_SCHEDULING_MODE is defined then
 *                  it returns status OK else ERROR
 ******************************************************************************/
static STATUS GetPsuedoEitPFSchedulingModeFromClientCfg(char *file_name, ULONG *eitpf_scheduling_mode)
{
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    if(f_client_cfg_eitpf_scheduling_mode == CLIENT_CFG_INVALID_PARM_VALUE_INT32)
    {
        ret_val = OpenClientcfgFile(file_name, &file_handle);
        if(ret_val == OK)
        {
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                   "CLIENT_PSEUDO_EITPF_SCHEDULING_MODE",
                   "PSEUDO_EITPF_SCHEDULING_MODE",
                   (uint32_t * )&f_client_cfg_eitpf_scheduling_mode)
                   != SYSTEMCONFIG_STATUS_OK)
            {
               CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetPsuedoPFSchedulingMode",
                           "#### Error #### unable to read CLIENT_PSEUDO_EITPF_SCHEDULING_MODE from the config file"));
               f_client_cfg_eitpf_scheduling_mode = ENABLE_EITPF_BASED_ON_SDT_FLAG;
               ret_val = ERROR;
            }
        }
    }
    if(ret_val == OK)
    {
        *eitpf_scheduling_mode = f_client_cfg_eitpf_scheduling_mode;
    }

    return ret_val;
}

static STATUS GetKeyEventMappingListFromClientcfg (char *file_name,
    KEY_MAPPING_INFO** key_mapping_info, UBYTE *no_of_key_list)
{
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t key_map_count = 0;
    USHORT loopcount = 0;
    uint32_t key_event = 0;
    uint32_t key_value = 0;

    char value[DEFAULT_CLIENT_CFG_DATA_SECTION_LEN] = "";

    if (f_client_cfg_key_map_count == -1)
    {
        ret_val = OpenClientcfgFile(file_name, &file_handle );
        if(ret_val == OK)
        {
            if (SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "CLIENT_KEY_EVENT_MAPPING_CONFIGURATION",
                    "CLIENT_KEY_EVENT_MAPPING_COUNT",
                    &key_map_count)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetKeyEventMappingListFromClientcfg",
                    "#### Error #### unable to read CLIENT_KEY_STRING_MAPPING_COUNT from the config file"));
                f_client_cfg_key_map_count = 0;
                ret_val = ERROR;
            }
            else
            {
		f_client_cfg_key_map_count = (UBYTE) key_map_count;

                f_key_mapping_info_list = (KEY_MAPPING_INFO *)APIMalloc(key_map_count * sizeof(KEY_MAPPING_INFO));

                if(f_key_mapping_info_list == NULL)
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetKeyEventMappingListFromClientcfg",
                        "#### Error #### APIMalloc failed to allocate memory of size [%d]",
                        ( key_map_count * sizeof ( KEY_MAPPING_INFO ) )));
                    ret_val = ERROR;
                }
                else
                {
                    for(loopcount=0; loopcount < f_client_cfg_key_map_count; loopcount++)
                    {
                        (void)snprintf(value, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN, "CLIENT_KEY_EVENT_MAPPING_%d", loopcount);

                        if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                value,
                                "KEY_EVENT",
                                &key_event)
                                != SYSTEMCONFIG_STATUS_OK)
                        {
                            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetKeyEventMappingListFromClientcfg",
                                "#### Error #### unable to read %s from the config file",value));
                            ret_val = ERROR;
                        }
                        else
                        {
                            f_key_mapping_info_list[loopcount].key_event = key_event;
                        }

                        if(SYSTEMCONFIG_GetIntegerValue(file_handle,
		                value,
		                "KEY_VALUE",
		                &key_value)
		                != SYSTEMCONFIG_STATUS_OK)
                        {
                            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetKeyEventMappingListFromClientcfg",
                                "#### Error #### unable to read %s from the config file",value));
                            ret_val = ERROR;
                        }
                        else
                        {
                            f_key_mapping_info_list[loopcount].key_value = (UBYTE) key_value;
                        }
                    }
                }
            }
        }
    }
    else if (f_client_cfg_key_map_count == 0)
    {
        ret_val = ERROR;
    }

    if(ret_val == OK)
    {
        if ((f_client_cfg_key_map_count > 0) && (f_key_mapping_info_list != NULL))
        {
            *key_mapping_info = f_key_mapping_info_list;
            *no_of_key_list = f_client_cfg_key_map_count;
        }
    }
    else
    {
        if (f_key_mapping_info_list != NULL)
        {
            APIFree(f_key_mapping_info_list);
            f_key_mapping_info_list = NULL;
        }
    }

    return ret_val;
}

static STATUS GetVirtualKeyEventListFromClientcfg (char *file_name,
    ULONG** virtual_key_event_list, UBYTE *no_of_key_list)
{
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t key_event_count = 0;
    USHORT loopcount = 0;
    uint32_t key_event = 0;

    char value[DEFAULT_CLIENT_CFG_DATA_SECTION_LEN] = "";

    if (f_client_cfg_virtual_key_count == -1)
    {
        ret_val = OpenClientcfgFile(file_name, &file_handle );
        if(ret_val == OK)
        {
            if (SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "CLIENT_VIRTUAL_KEY_EVENT_CONFIGURATION",
                    "CLIENT_VIRTUAL_KEY_EVENT_COUNT",
                    &key_event_count)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetVirtualKeyEventListFromClientcfg",
                    "#### Error #### unable to read CLIENT_VIRTUAL_KEY_EVENT_COUNT from the config file"));
                f_client_cfg_virtual_key_count = 0;
                ret_val = ERROR;
            }
            else
            {
                f_client_cfg_virtual_key_count = (UBYTE) key_event_count;

                f_virtual_key_event_list = (ULONG *)APIMalloc(key_event_count * sizeof(ULONG));

                if(f_virtual_key_event_list == NULL)
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetVirtualKeyEventListFromClientcfg",
                        "#### Error #### APIMalloc failed to allocate memory of size [%d]",
                        ( key_event_count * sizeof ( ULONG ) )));
                    ret_val = ERROR;
                }
                else
                {
                    for(loopcount=0; loopcount < f_client_cfg_virtual_key_count; loopcount++)
                    {
                        (void)snprintf(value, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN, "CLIENT_VIRTUAL_KEY_EVENT_%d", loopcount);

                        if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                value,
                                "KEY_EVENT",
                                &key_event)
                                != SYSTEMCONFIG_STATUS_OK)
                        {
                            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetVirtualKeyEventListFromClientcfg",
                                "#### Error #### unable to read %s from the config file",value));
                            ret_val = ERROR;
                        }
                        else
                        {
                            f_virtual_key_event_list[loopcount] = key_event;
                        }
                    }
                }
            }
        }
    }
    else if (f_client_cfg_virtual_key_count == 0)
    {
        ret_val = ERROR;
    }

    if(ret_val == OK)
    {
        if ((f_client_cfg_virtual_key_count > 0) && (f_virtual_key_event_list != NULL))
        {
            *virtual_key_event_list = f_virtual_key_event_list;
            *no_of_key_list = f_client_cfg_virtual_key_count;
        }
    }
    else
    {
        if (f_virtual_key_event_list != NULL)
        {
            APIFree(f_virtual_key_event_list);
            f_virtual_key_event_list = NULL;
        }
    }

    return ret_val;
}

static STATUS GetInteractiveExitKeyListFromClientcfg (char *file_name,ULONG** itv_exit_key_list,USHORT *itv_exit_key_count)
{
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t key_count = 0;
    USHORT loopcount = 0;
    uint32_t key_event = 0;

    char value[DEFAULT_CLIENT_CFG_DATA_SECTION_LEN] = "";

    if(f_client_cfg_exit_key_count == -1)
    {
        ret_val = OpenClientcfgFile(file_name, &file_handle );
        if(ret_val == OK)
        {
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "CLIENT_INTERACTIVE_EXIT_KEY_CONFIGURATION",
                    "CLIENT_INTERACTIVE_EXIT_KEY_COUNT",
                    &key_count)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetInteractiveExitKeyListFromClientcfg","#### Error #### unable to read CLIENT_INTERACTIVE_EXIT_KEY_COUNT from the config file"));
                f_client_cfg_exit_key_count = 0;
                ret_val = ERROR;
            }
            else
            {
                f_client_cfg_exit_key_count = (UBYTE) key_count;

                f_itv_exit_key_list = (ULONG *)APIMalloc(key_count * sizeof(ULONG));

                if(f_itv_exit_key_list == NULL)
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetInteractiveExitKeyListFromClientcfg","#### Error #### APIMalloc failed to allocate memory of size [%d]",( key_count * sizeof ( ULONG ) )));
                    ret_val = ERROR;
                }
                else
                {
                    for(loopcount=0; loopcount < f_client_cfg_exit_key_count; loopcount++)
                    {
                        (void)snprintf(value, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN, "CLIENT_INTERACTIVE_EXIT_KEY_%d", loopcount);

                        if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                value,
                                "KEY_EVENT",
                                &key_event)
                                != SYSTEMCONFIG_STATUS_OK)
                        {
                            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetInteractiveExitKeyListFromClientcfg","#### Error #### unable to read %s from the config file",value));
                            ret_val = ERROR;
                        }
                        else
                        {
                            f_itv_exit_key_list[loopcount] = key_event;
                        }
                    }
                }
            }
        }
    }
    else if (f_client_cfg_exit_key_count == 0)
    {
        ret_val = ERROR;
    }


    if(ret_val == OK)
    {
        if((f_client_cfg_exit_key_count > 0) && (f_itv_exit_key_list != NULL))
        {
            *itv_exit_key_list = f_itv_exit_key_list;
            *itv_exit_key_count = f_client_cfg_exit_key_count;
        }
    }
    else
    {
        if (f_itv_exit_key_list != NULL)
        {
            APIFree(f_itv_exit_key_list);
            f_itv_exit_key_list = NULL;
        }
    }

    return ret_val;
}
/*******************************************************************************
 *
 *  Function Name : GetNetworkDevicePriorityListSizeFromClientcfg
 *  Description   : Gets the CLIENT_NETWORK_DEVICE_PRIORITY_LIST_COUNT value from client.cfg
 *
 *  Parameters    : *size filled with NW device priority list count.
 *
 *  Changes       : NA
 *  Returns       : STATUS
 *                  If CLIENT_NETWORK_DEVICE_PRIORITY_LIST_COUNT is present then
 *                  it returns status OK else ERROR
 ******************************************************************************/
static STATUS GetNetworkDevicePriorityListSizeFromClientcfg(UBYTE *network_device_count)
{
    STATUS ret_val = ERROR;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t nb_items = 0U;

    if(OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
    {
        if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                "CLIENT_NETWORK_DEVICE_PRIORITY_LIST_CONFIGURATION",
                "CLIENT_NETWORK_DEVICE_PRIORITY_LIST_COUNT",
                (uint32_t * )&nb_items) != SYSTEMCONFIG_STATUS_OK)
        {
            CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                "GetNetworkDevicePriorityListSizeFromClientcfg",
                "#### Error #### unable to read NB_ITEMS from the config file"));
        }
        else
        {
            *network_device_count = (UBYTE)nb_items;
            ret_val = OK;
        }
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetNetworkDevicePriorityListSizeFromClientcfg","#### Error #### unable to open the config file"));
    }

    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : CreateNetworkDevicePriorityListFromClientcfg
 *  Description   : reads the NETWORK device priority list from client.cfg
 *
 *  Parameters    : Size of NW device priority list to read from client.cfg
 *
 *  Changes       : f_nw_dev_priority_list
 *  Returns       : STATUS
 *                  If CLIENT_NETWORK_DEVICE_PRIORITY_LIST  is present read
 *                  it returns status OK else ERROR
 ******************************************************************************/
static STATUS CreateNetworkDevicePriorityListFromClientcfg(UBYTE network_device_count)
{
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    char section_name[DEFAULT_CLIENT_CFG_DATA_SECTION_LEN] = {0};
    STATUS ret_val = OK;
    uint32_t loop_count = 0;
    uint32_t nw_device_type = 0;
    uint32_t nw_device_priority = 0;

    if(network_device_count > 0)
    {
        /* Open the client.cfg file */
        ret_val = OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle);

        if(ret_val == OK)
        {
            /* Read the network device priority list */
            for(loop_count = 0; loop_count < network_device_count; loop_count++)
            {
                memset_s(section_name, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN, 0, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN);
                (void)sprintf(section_name, CLIENT_NETWORK_DEVICE_PRIORITY_LIST_SECTION_NAME"%d", loop_count);

                /* Read the network device type */
                if(SYSTEMCONFIG_GetIntegerValue(file_handle, (const char*)section_name,
                            "NW_DEVICE_TYPE", (uint32_t *)&nw_device_type)
                             != SYSTEMCONFIG_STATUS_OK)
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateNetworkDevicePriorityListFromClientcfg()",
                                        "#### Error #### unable to read NW_DEVICE_TYPE from the config file"));
                    ret_val = ERROR;
                    break;
                }
                else if (nw_device_type >= MAX_NW_DEVICES)
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateNetworkDevicePriorityListFromClientcfg()",
                                        "#### Error #### nw_device_type from the config is [%d] is Invalid",nw_device_type));
                    ret_val = ERROR;
                    break;
                }
                else
                {
                    f_nw_dev_priority_list[loop_count].nw_device_type = (NW_DEV_TYPE)nw_device_type;
                }

                /* Read the network device priority */
                if(SYSTEMCONFIG_GetIntegerValue(file_handle, (const char*) section_name,
                                                "NW_DEVICE_PRIORITY", (uint32_t *)&nw_device_priority)
                                                != SYSTEMCONFIG_STATUS_OK)
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateNetworkDevicePriorityListFromClientcfg()",
                                       "#### Error #### unable to read NW_DEVICE_PRIORITY From the config file"));
                    ret_val = ERROR;
                    break;
                }
                else
                {
                    f_nw_dev_priority_list[loop_count].priority = nw_device_priority;
                }
            }
        }
        else
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateNetworkDevicePriorityListFromClientcfg()",
                                        "#### Error #### unable to open config file.Can't proceed!!!"));

        }
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateNetworkDevicePriorityListFromClientcfg()",
                            "#### Error #### Invalid input variable/s. Cant create Network Device Priority list."));
    }
    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : GetNetworkDevicePriorityListFromClientcfg
 *  Description   : reads the NETWORK device priority list
 *
 *  Parameters    : void
 *
 *  Changes       : f_nw_dev_priority_list & f_nw_dev_priority_list_size
 *  Returns       : STATUS
 *                  If CLIENT_NETWORK_DEVICE_PRIORITY_LIST  is present read
 *                  it returns status OK else ERROR
 ******************************************************************************/
static STATUS GetNetworkDevicePriorityListFromClientcfg(void)
{
    STATUS status = ERROR;
#ifndef CLIENT_NW_DEV_PRIORITY_LIST
    USHORT  network_device_count = 0;
    errno_t rc = EOK;

    if( (f_nw_dev_priority_list_size == 0) &&
         (f_nw_dev_priority_list == NULL) )
    {
        /*Read value from cfg file*/
        status = GetNetworkDevicePriorityListSizeFromClientcfg(&network_device_count);
        if((network_device_count > 0) && (OK == status) )
        {
            f_nw_dev_priority_list = (NW_DEV_PRIORITY_LIST *)APIMalloc(sizeof(NW_DEV_PRIORITY_LIST)*network_device_count);

            if(f_nw_dev_priority_list == NULL)
            {
                /* APIMalloc failed */
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetNetworkDevicePriorityListFromClientcfg",
                "#### Error #### APIMalloc failed to allocate memory of size [%d]",
                ( network_device_count * sizeof ( NW_DEV_PRIORITY_LIST ) )));
                status = ERROR;
            }
            else
            {
                rc = memzero_s(f_nw_dev_priority_list,((size_t)(sizeof(NW_DEV_PRIORITY_LIST)*network_device_count)));
                if (rc != EOK)
                {
                   CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetNetworkDevicePriorityListFromClientcfg",
                   "#### Error #### memzero_s failed"));
                   status = ERROR;
                }
                else if(OK != (status = CreateNetworkDevicePriorityListFromClientcfg(network_device_count)))
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetNetworkDevicePriorityListFromClientcfg",
                    "#### Error #### CreateNetworkDevicePriorityListFromClientcfg failed to read config"));
                    status = ERROR;
                }
                else
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetNetworkDevicePriorityListFromClientcfg","Success"));
                    status = OK;
                }
            }

            if(status == ERROR)
            {
                /* Free the memory in case config read failed */
                if(f_nw_dev_priority_list != NULL)
                {
                    APIFree(f_nw_dev_priority_list);
                    f_nw_dev_priority_list = NULL;
                }
            }
            else
            {
                f_nw_dev_priority_list_size = network_device_count;
            }
        }
        else
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetNetworkDevicePriorityListFromClientcfg",
                    "#### Error #### network_device_count from client.cfg is <=0. Can't create NW device list"));
            status = ERROR;
        }
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetNetworkDevicePriorityListFromClientcfg","Return Success"));
        status = OK;
    }
#endif /*CLIENT_NW_DEV_PRIORITY_LIST*/

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetNetworkDevicePriorityListFromClientcfg",
                    "#### Exit #### status = %d", status));

    return status;
}

static STATUS GetDefaultAutoStandbySettingsFromClientcfg(PERSISTENT_AUTO_STANDBY_CONTROL *settings)
{
    STATUS              ret_val = ERROR;
    uint32_t            int_val = 0;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    do
    {
        if (NULL != f_client_cfg_auto_standby_control)
        {
            /* Config read already */
            ret_val = OK;
            break;
        }

        if (OK != OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
        {
            CORE_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "GetDefaultAutoStandbySettingsFromClientcfg",
                    "#### Error #### OpenClientcfgFile () Failed to open file "
                    CLIENT_CONFIG_FILE_NAME));
            file_handle = SYSTEMCONFIG_HANDLE_INVALID;
            break;
        }

        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(file_handle,
                AUTO_STANDBY_DEFAULT_SETTINGS_SECTION_NAME, "MODE", &int_val))
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDefaultAutoStandbySettingsFromClientcfg()",
                   "#### Error #### unable to read MODE in "
                   AUTO_STANDBY_DEFAULT_SETTINGS_SECTION_NAME" From the config file"));
            ret_val = ERROR;
            break;
        }

        /* Allocate after first config read */
        if (NULL == (f_client_cfg_auto_standby_control =
            (PERSISTENT_AUTO_STANDBY_CONTROL *)APIMalloc(sizeof(PERSISTENT_AUTO_STANDBY_CONTROL))))
        {
            CORE_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "GetDefaultAutoStandbySettingsFromClientcfg",
                        "#### Error #### Failed to allocate memory"));
            break;
        }

        memset_s(f_client_cfg_auto_standby_control,
                sizeof(PERSISTENT_AUTO_STANDBY_CONTROL),
                0,
                sizeof(PERSISTENT_AUTO_STANDBY_CONTROL));

        f_client_cfg_auto_standby_control->autoStandbyMode = int_val;

        int_val = 0;
        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(file_handle,
                AUTO_STANDBY_DEFAULT_SETTINGS_SECTION_NAME, "OPERATING_START_TIME", &int_val))
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDefaultAutoStandbySettingsFromClientcfg()",
                   "#### Error #### unable to read OPERATING_START_TIME in "
                   AUTO_STANDBY_DEFAULT_SETTINGS_SECTION_NAME" From the config file"));
            ret_val = ERROR;
            break;
        }

        f_client_cfg_auto_standby_control->operatingStartTime = int_val;

        int_val = 0;
        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(file_handle,
                AUTO_STANDBY_DEFAULT_SETTINGS_SECTION_NAME, "OPERATING_END_TIME", &int_val))
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDefaultAutoStandbySettingsFromClientcfg()",
                   "#### Error #### unable to read OPERATING_END_TIME in "
                   AUTO_STANDBY_DEFAULT_SETTINGS_SECTION_NAME" From the config file"));
            ret_val = ERROR;
            break;
        }

        f_client_cfg_auto_standby_control->operatingEndTime = int_val;

        int_val = 0;
        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(file_handle,
                AUTO_STANDBY_DEFAULT_SETTINGS_SECTION_NAME, "INACTIVE_PERIOD", &int_val))
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDefaultAutoStandbySettingsFromClientcfg()",
                   "#### Error #### unable to read INACTIVE_PERIOD in "
                   AUTO_STANDBY_DEFAULT_SETTINGS_SECTION_NAME" From the config file"));
            ret_val = ERROR;
            break;
        }

        f_client_cfg_auto_standby_control->inactivePeriod = int_val;

        int_val = 0;
        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(file_handle,
                AUTO_STANDBY_DEFAULT_SETTINGS_SECTION_NAME, "WARNING_PERIOD", &int_val))
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDefaultAutoStandbySettingsFromClientcfg()",
                   "#### Error #### unable to read WARNING_PERIOD in "
                   AUTO_STANDBY_DEFAULT_SETTINGS_SECTION_NAME" From the config file"));
            ret_val = ERROR;
            break;
        }

        f_client_cfg_auto_standby_control->warningPeriod = int_val;
        ret_val = OK;
    } while(FALSE);

    if (OK == ret_val)
    {
        settings->autoStandbyMode = f_client_cfg_auto_standby_control->autoStandbyMode;
        settings->operatingStartTime = f_client_cfg_auto_standby_control->operatingStartTime;
        settings->operatingEndTime = f_client_cfg_auto_standby_control->operatingEndTime;
        settings->inactivePeriod = f_client_cfg_auto_standby_control->inactivePeriod;
        settings->warningPeriod = f_client_cfg_auto_standby_control->warningPeriod;
    }
    else
    {
        /* Free in case of ERROR */
        if (NULL != f_client_cfg_auto_standby_control)
        {
            APIFree(f_client_cfg_auto_standby_control);
            f_client_cfg_auto_standby_control = NULL;
        }
    }
    return ret_val;
}

static STATUS GetAppBootonSuspendValidationList(
                            _in_out_ UBYTE                      *num_criteria,
                            _out_    APP_BOOTON_SUSPEND_CRITERIA_TYPE   *launch_criteria)
{
    STATUS                          status = ERROR;
    static APP_BOOTON_SUSPEND_CRITERIA_TYPE criteria_list[APP_BOOTON_SUSPEND_CRITERIA_TYPE_MAX] = {APP_BOOTON_SUSPEND_CRITERIA_TYPE_MAX};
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
            "CLIENT_APP_BOOTON_SUSPEND_VALIDATION",
            "VALIDATION_CRITERIA_COUNT",
            (uint32_t *)&temp_int_val) != SYSTEMCONFIG_STATUS_OK)
        {
            CORE_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"GetAppBootonSuspendValidationList"," #### Error #### "
                "Unable to read VALIDATION_CRITERIA_COUNT from the config file"));
        }
       else if ((temp_int_val > APP_BOOTON_SUSPEND_CRITERIA_TYPE_MAX) || (temp_int_val < 0))
        {
            CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetAppBootonSuspendValidationList"," #### Error #### "
                "VALIDATION_CRITERIA_COUNT configured more than APP_BOOTON_SUSPEND_CRITERIA_TYPE_MAX"));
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
                    "CLIENT_APP_BOOTON_SUSPEND_VALIDATION",
                    field_name,
                    (uint32_t *)&temp_int_val) != SYSTEMCONFIG_STATUS_OK)
                {
                    /* making the config ERROR */
                    f_validation_count = CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_BYTE;
                    criteria_list[0] = APP_BOOTON_SUSPEND_CRITERIA_TYPE_MAX;

                    CORE_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"GetAppBootonSuspendValidationList"," #### Error #### "
                        "Unable to read %s from the config file", field_name));
                    break;
                }
                else
                {
                    criteria_list[validation_index] = temp_int_val;
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetAppBootonSuspendValidationList","criteria_list[%d]:%d ",validation_index,
                            criteria_list[validation_index]));
                }
            }
        }
    }

    if (CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_BYTE != f_validation_count)
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetAppLaunchValidationList:", " f_validation_count : %d ",
                f_validation_count));

        status = OK;
        *num_criteria = f_validation_count;
        if (f_validation_count > 0)
        {
            memcpy_s(launch_criteria,
                     (*num_criteria * sizeof(APP_BOOTON_SUSPEND_CRITERIA_TYPE)),
                     criteria_list,
                     (*num_criteria * sizeof(APP_BOOTON_SUSPEND_CRITERIA_TYPE)));
        }
    }
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetAppBootonSuspendValidationList:"," status: [%d] num_criteria : [%d]",
            status, *num_criteria));
    return status;
}

static STATUS CreateDefaultSATCRInfoIndexListFromClientcfg(void)
{
    STATUS                  ret_val = OK;
    char                    field_name[DEFAULT_CLIENT_CFG_DATA_SECTION_LEN] = "";
    SYSTEMCONFIG_HANDLE     file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t                temp_int_val = 0;
    USHORT                  loop_count = 0;

    if(OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
    {
        if (SYSTEMCONFIG_GetIntegerValue(file_handle,
            "DEFAULT_SATCR_DEVICE_INFO",
            "SATCR_DEVICE_CONFIG_COUNT",
            (uint32_t *)&temp_int_val)
            != SYSTEMCONFIG_STATUS_OK)
        {
            CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"CreateDefaultSATCRInfoIndexListFromClientcfg",
                "#### Error #### unable to read SATCR_DEVICE_CONFIG_COUNT from the config file"));
            ret_val = ERROR;
        }
        else
        {
            f_client_cfg_satcr_device_config_count = temp_int_val;
            temp_int_val = 0;
        }
        if(f_client_cfg_satcr_device_config_count > 0)
        {
            f_client_cfg_satcr_device_config_index_list = (USHORT *)APIMalloc(f_client_cfg_satcr_device_config_count * sizeof(USHORT));
            if(f_client_cfg_satcr_device_config_index_list == NULL)
            {
                /* APIMalloc failed */
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateDefaultSATCRInfoIndexListFromClientcfg",
                        "#### Error #### APIMalloc failed to allocate memory of size [%d]",(f_client_cfg_satcr_device_config_count * sizeof(USHORT))));
                f_client_cfg_satcr_device_config_count = 0;
                ret_val = ERROR;
            }
            else
            {
                for (loop_count = 0; loop_count < f_client_cfg_satcr_device_config_count; loop_count++)
                {
                    (void)snprintf(field_name,
                                   DEFAULT_CLIENT_CFG_DATA_SECTION_LEN,
                                   "SATCR_DEVICE_%d_DEFAULT_INFO_INDEX",
                                   loop_count);
                    if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                        "DEFAULT_SATCR_DEVICE_INFO",field_name,
                        (uint32_t *)&temp_int_val) == SYSTEMCONFIG_STATUS_OK)
                    {
                        f_client_cfg_satcr_device_config_index_list[loop_count] = temp_int_val;
                    }
                    else
                    {
                        /*If not set in client config it is an error.*/
                        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateDefaultSATCRInfoIndexListFromClientcfg",
                                    "#### Error #### unable to read SATCR DEVICE config from file for index %d",loop_count));
                        APIFree(f_client_cfg_satcr_device_config_index_list);
                        f_client_cfg_satcr_device_config_index_list = NULL;
                        f_client_cfg_satcr_device_config_count = 0;
                        ret_val = ERROR;
                        break;
                    }
                }
            }
        }
    }
    return ret_val;
}

static STATUS GetLiveTunerReservedLnbModes(_out_ uint32_t *total_lnb_modes, _out_ uint32_t **live_tuner_reserved_lnb_modes)
{
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    char section_name[DEFAULT_CLIENT_CFG_DATA_SECTION_LEN] = "";
    USHORT num_lnb_modes = 0;
    USHORT lnb_index = 0;
    uint32_t lnb_mode = 0;

    if ((NULL == total_lnb_modes) || (NULL == live_tuner_reserved_lnb_modes))
    {
        return ERROR;
    }

    if (NULL == f_live_tuner_reserved_lnb_modes)
    {
        if(OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
        {
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                            "CLIENT_LIVE_TUNER_RESERVED_SUPPORTED_LNB_MODES",
                            "NUM_LNB_SUPPORTED",
                            (uint32_t *) &num_lnb_modes)
                            != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetLiveTunerReservedLnbModes",
                    "#### Error #### unable to read CLIENT_LIVE_TUNER_RESERVED_SUPPORTED_LNB_MODES for NUM_LNB_SUPPORTED from the config file"));
                ret_val = ERROR;
            }
            else
            {
                f_live_tuner_reserved_lnb_modes = (uint32_t*) APIMalloc(sizeof(uint32_t ) * num_lnb_modes);

                if (f_live_tuner_reserved_lnb_modes != NULL)
                {
                    f_total_no_of_lnb_modes = num_lnb_modes;
#ifdef ENABLE_SAFEC_LIB_SUPPORT
                    memset_s(f_live_tuner_reserved_lnb_modes, (f_total_no_of_lnb_modes * sizeof(uint32_t)), 0, (
                        f_total_no_of_lnb_modes * sizeof(uint32_t)));
#else
                    memset(f_live_tuner_reserved_lnb_modes, 0, (f_total_no_of_lnb_modes * sizeof(uint32_t)));
#endif /*ENABLE_SAFEC_LIB_SUPPORT*/

                    for (lnb_index = 0; lnb_index < num_lnb_modes; lnb_index ++)
                    {
#ifdef ENABLE_SAFEC_LIB_SUPPORT
                        memset_s(section_name, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN, 0, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN);
#else
                        memset(section_name, 0, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN);
#endif /*ENABLE_SAFEC_LIB_SUPPORT*/
                        snprintf(section_name, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN, "LNB_MODE_%d", lnb_index);

                        if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                            "CLIENT_LIVE_TUNER_RESERVED_SUPPORTED_LNB_MODES",
                            section_name,
                            &lnb_mode) != SYSTEMCONFIG_STATUS_OK)
                        {
                            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetLiveTunerReservedLnbModes",
                                "#### Error #### unable to read [%s] from the config file", section_name));
                            ret_val = ERROR;
                            break;
                        }
                        f_live_tuner_reserved_lnb_modes[lnb_index] = lnb_mode;
                    }
                }
            }
        }
    }

    if(ret_val == OK)
    {
        if((total_lnb_modes != NULL) && (live_tuner_reserved_lnb_modes != NULL))
        {
            *total_lnb_modes = f_total_no_of_lnb_modes;
            *live_tuner_reserved_lnb_modes = f_live_tuner_reserved_lnb_modes;
        }
    }
    else
    {
        if (f_live_tuner_reserved_lnb_modes != NULL)
        {
            APIFree(f_live_tuner_reserved_lnb_modes);
            f_live_tuner_reserved_lnb_modes = NULL;
        }
    }

    return ret_val;
}
static STATUS GetTimeZoneCountryData (SYSTEMCONFIG_HANDLE file_handle, const char *section_name, TIME_ZONE_COUNTRY_DATA *data)
{
    uint32_t     country_code_len      = TIMEZONE_ISO3166_ALPHA3_MAX;
    char         country_code [TIMEZONE_ISO3166_ALPHA3_MAX+1]  = { 0 };
    uint32_t     time_zone_len      = TIMEZONE_LENGTH_MAX;
    char         time_zone [TIMEZONE_LENGTH_MAX+1]  = { 0 };
    uint32_t     time_zone_offset_len = TIMEZONE_OFFSET_LENGTH_MAX;
    char         time_zone_offset [TIMEZONE_OFFSET_LENGTH_MAX + 1]  = {0};
    STATUS       status = ERROR;

    if (SYSTEMCONFIG_GetStringValue(file_handle,
                                   section_name,
                                   "TZ_COUNTRY_CODE",
                                   &country_code_len,
                                   country_code) != SYSTEMCONFIG_STATUS_OK)
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"section_name[%s]",
                    "#### Error #### unable to read TZ_COUNTRY_CODE from the config file", section_name));
    }
    else
    {
        if (SYSTEMCONFIG_GetStringValue(file_handle,
                                       section_name,
                                       "TZ_VALUE",
                                       &time_zone_len,
                                       time_zone) != SYSTEMCONFIG_STATUS_OK)
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"section_name[%s]",
                        "#### Error #### unable to read TZ_VALUE from the config file", section_name));
        }
        else
        {
            if (SYSTEMCONFIG_GetStringValue(file_handle,
                                       section_name,
                                       "TZ_OFFSET",
                                       &time_zone_offset_len,
                                       time_zone_offset) != SYSTEMCONFIG_STATUS_OK)
            {
                /* TZ_OFFSET is optional */
                time_zone_offset_len = 0;
                time_zone_offset[0] = '\0';
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"section_name[%s]",
                            "#### Warning #### unable to read TZ_OFFSET from the config file", section_name));
            }
#ifdef ENABLE_SAFEC_LIB_SUPPORT
            strncpy_s((char *) data->country_code,
                        sizeof(data->country_code),
                        (const char *) country_code,
                        country_code_len);

            strncpy_s((char *) data->time_zone_value,
                        sizeof(data->time_zone_value),
                        (const char *) time_zone,
                        time_zone_len);

            strncpy_s((char *) data->time_zone_offset,
                        sizeof(data->time_zone_offset),
                        (const char *) time_zone_offset,
                        time_zone_offset_len);
#else
            strncpy((char *) data->country_code,
                    (const char *) country_code,
                    country_code_len);

            strncpy((char *) data->time_zone_value,
                    (const char *) time_zone,
                    time_zone_len);

            strncpy((char *) data->time_zone_offset,
                    (const char *) time_zone_offset,
                    time_zone_offset_len);
#endif /*ENABLE_SAFEC_LIB_SUPPORT*/
            status = OK;
        }
    }
    return status;
}

static STATUS GetTimeZoneInfo(_out_ UBYTE **tz_softlink_path, _out_ UBYTE **tz_prefix_path,
                                _out_ TIME_ZONE_COUNTRY_DATA **timezone_data, _out_ ULONG *max_country)
{
    STATUS status = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    ULONG length = TIMEZONE_SOFTLINK_LENGTH_MAX;
    ULONG country_info_mem_size = 0;
    ULONG loop_count = 0;
    char section_name[DEFAULT_CLIENT_CFG_DATA_SECTION_LEN+1] = {0};

    do
    {
        if (0 == f_client_cfg_tz_max_supported_country )
        {
            if (OK != OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetTimeZoneInfo",
                            "#### Error #### unable to read CLIENT_CONFIG_FILE_NAME"));
                status = ERROR;
                break;
            }

            if (SYSTEMCONFIG_GetStringValue(file_handle,
                                           "CLIENT_TIMEZONE_CONFIGURATION",
                                           "TZ_SOFTLINK_PATH_IN_KERNEL",
                                           &length,
                                           f_client_cfg_tz_softlink_path) != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetTimeZoneInfo",
                            "#### Error #### unable to read TZ_SOFTLINK_PATH_IN_KERNEL from the config file"));
                status = ERROR;
                f_client_cfg_tz_softlink_path[0] = '\0';
                break;
            }

            length = TIMEZONE_PREFIX_LENGTH_MAX;
            if (SYSTEMCONFIG_GetStringValue(file_handle,
                                             "CLIENT_TIMEZONE_CONFIGURATION",
                                             "TZ_PREFIX_IN_KERNEL_DATABASE",
                                             &length,
                                             f_client_cfg_tz_prefix_path) != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetTimeZoneInfo",
                            "#### Error #### unable to read TZ_PREFIX_IN_KERNEL_DATABASE from the config file"));
                status = ERROR;
                f_client_cfg_tz_prefix_path[0] = '\0';
                break;
            }

            if (SYSTEMCONFIG_GetIntegerValue(file_handle,
                                               "CLIENT_TIMEZONE_CONFIGURATION",
                                               "TZ_MAX_SUPPORTED_COUNTRY",
                                               (uint32_t *)&f_client_cfg_tz_max_supported_country) != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetTimeZoneInfo",
                            "#### Error #### unable to read TZ_MAX_SUPPORTED_COUNTRY from the config file"));
                f_client_cfg_tz_max_supported_country = 0;
                status = ERROR;
                break;
            }

            /* Below handling is when  max countries is passed as 0 from client_cfg.h  */
            if (f_client_cfg_tz_max_supported_country == 0)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetTimeZoneInfo",
                            "#### Error #### max_supported-country is passed as 0 from client config itself" ));
                status = ERROR;
                break;
            }

            country_info_mem_size = f_client_cfg_tz_max_supported_country * sizeof(TIME_ZONE_COUNTRY_DATA);
            f_client_cfg_tz_country_data = (TIME_ZONE_COUNTRY_DATA *)APIMalloc(country_info_mem_size);
            if (f_client_cfg_tz_country_data == NULL)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetTimeZoneInfo",
                            "#### Error #### APIMalloc failed to allocate memory of size [%d]",
                            country_info_mem_size));
                status = ERROR;
                f_client_cfg_tz_max_supported_country = 0;
                break;
            }

            memset_s(f_client_cfg_tz_country_data, country_info_mem_size, 0, country_info_mem_size);
            for (loop_count = 0; loop_count < f_client_cfg_tz_max_supported_country; loop_count++)
            {
                memset_s(section_name, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN, 0,
                            DEFAULT_CLIENT_CFG_DATA_SECTION_LEN);
                snprintf(section_name, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN,
                            "TZ_COUNTRY_DATA_%d", loop_count);
                status = GetTimeZoneCountryData(file_handle, section_name,
                                                &f_client_cfg_tz_country_data[loop_count]);
                if (status != OK)
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"section_name[%s]",
                                "#### Error #### unable to read value from config file", section_name));
                    f_client_cfg_tz_max_supported_country = 0;
                    APIFree(f_client_cfg_tz_country_data);
                    f_client_cfg_tz_country_data = NULL;
                    break;
                }
            }
        }
    } while (false);

    if ((status == OK) && (0 != f_client_cfg_tz_max_supported_country))
    {
        *max_country = f_client_cfg_tz_max_supported_country;
        *timezone_data = f_client_cfg_tz_country_data;
        *tz_softlink_path = f_client_cfg_tz_softlink_path;
        *tz_prefix_path = f_client_cfg_tz_prefix_path;
    }
    return status;
}

#else

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetGreenFactoryImageSetting
 *  Description   : returns the value set in GREENFACTORY_IMAGE or false if it is not defined
 *
 *  Parameters    : void
 *
 *  Changes       :
 *  Returns       : False: as GREENFACTORY IMAGE is not applicable for these targets
 ******************************************************************************/
BOOLEAN CLIENT_GetGreenFactoryConfig(void)
{
    return false;
}
#endif /* FEATURE_OPEN_APP_SUPPORT */

static STATUS GetParentalMappingTable(void)
{
    STATUS status = ERROR;
    UBYTE table_size = 0U;
    UBYTE indx = 0U;
    size_t size = 0U;
 #if defined (CLIENT_IVP_PARENTAL_MAPPING_TABLE_SIZE) && defined (CLIENT_IVP_PARENTAL_MAPPING_TABLE_VALUE)
    IVP_PARENTAL_MAPPING_TABLE client_parental_map_table[] = CLIENT_IVP_PARENTAL_MAPPING_TABLE_VALUE;
#endif

    f_client_cfg_parental_mapping_table_size = 0;
#ifdef FEATURE_OPEN_APP_SUPPORT
    if(OK != (status = GetParentalMappingTableSizeFromClientConfig(&table_size)))
    {
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetParentalMappingTable","#### Error #### GetParentalMappingTableSizeFromClientConfig() failed"));
    }
    else
    {
        if(table_size > 0U)
        {
            if(OK != (status = GetParentalMappingTableFromClientConfig(table_size)))
            {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetParentalMappingTable","#### Error #### GetParentalMappingTableFromClientConfig() failed"));
            }
            else
            {
                f_client_cfg_parental_mapping_table_size = table_size;
            }
        }
    }
#endif

#if defined (CLIENT_IVP_PARENTAL_MAPPING_TABLE_SIZE) && defined (CLIENT_IVP_PARENTAL_MAPPING_TABLE_VALUE)
    if(status != OK)
    {
        f_client_cfg_parental_mapping_table_size = CLIENT_IVP_PARENTAL_MAPPING_TABLE_SIZE;
        for(indx = 0U; indx < CLIENT_IVP_PARENTAL_MAPPING_TABLE_SIZE; indx++)
        {
            f_client_cfg_parental_mapping_table[indx] = client_parental_map_table[indx];
        }
        status = OK;
    }
#endif
    return status;
}

static STATUS GetParentalMigrationMappingTable(void)
{
    STATUS status = ERROR;
    UBYTE mig_count = 0U;
    UBYTE index = 0U;
    char old_threshold[DEFAULT_CLIENT_CFG_DATA_SECTION_LEN] = {0};
    char new_threshold[DEFAULT_CLIENT_CFG_DATA_SECTION_LEN] = {0};
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    if (f_client_cfg_parental_mig_map_table_size == 0xFF)
    {
        if (OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
        {
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "CLIENT_PARENTAL_RATING_MIGRATION_CONFIG",
                    "CLIENT_PARENTAL_RATING_MIGRATION_COUNT",
                    &mig_count)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetParentalMigrationMappingTable",
                            "#### Error #### unable to read CLIENT_PARENTAL_RATING_MIGRATION_COUNT from the config file"));
            }
            else
            {
                f_client_cfg_parental_mig_map_table_size = mig_count;
            }
        }
    }

    if (f_client_cfg_parental_mig_map_table_size > 0 && f_client_cfg_parental_mig_map_table_size <= MAX_PARENTAL_MIGRATION_MAPPING_TABLE_SIZE)
    {
        for (index = 0; index < f_client_cfg_parental_mig_map_table_size; ++index)
        {
            snprintf(old_threshold, sizeof(old_threshold),
                                "CLIENT_PARENTAL_RATING_MIGRATION_OLD_SYSTEM_THRESHOLD_%u", index);
            snprintf(new_threshold, sizeof(new_threshold),
                                "CLIENT_PARENTAL_RATING_MIGRATION_NEW_SYSTEM_THRESHOLD_%u", index);

            if (SYSTEMCONFIG_GetIntegerValue(file_handle,
                       "CLIENT_PARENTAL_RATING_MIGRATION_CONFIG",
                       old_threshold,
                       (uint32_t *)&f_client_cfg_parental_mig_map_table[index].old_parental_threshold)
                       != SYSTEMCONFIG_STATUS_OK)
            {
                status = ERROR;
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetParentalMigrationMappingTable",
                            "#### Error #### unable to read %s from the config file", old_threshold));
                break;
            }
            else if (SYSTEMCONFIG_GetIntegerValue(file_handle,
                       "CLIENT_PARENTAL_RATING_MIGRATION_CONFIG",
                       new_threshold,
                       (uint32_t *)&f_client_cfg_parental_mig_map_table[index].new_parental_threshold)
                       != SYSTEMCONFIG_STATUS_OK)
            {
                status = ERROR;
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetParentalMigrationMappingTable",
                            "#### Error #### unable to read %s from the config file", new_threshold));
                break;
            }
            else
            {
                status = OK;
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetParentalMigrationMappingTable",
                                    "SUCCESS reading client.cfg index[%d]->[%d][%d]",
                                    index,
                                    f_client_cfg_parental_mig_map_table[index].old_parental_threshold,
                                    f_client_cfg_parental_mig_map_table[index].new_parental_threshold));
            }
        }
    }

    if(status != OK)
    {
        /* Failed to get migration table. Rest the global values */
        f_client_cfg_parental_mig_map_table_size = 0xFF;
#ifdef SAFEC_LIB_SUPPORT
        memset_s((void*)f_client_cfg_parental_mig_map_table,
            (rsize_t)sizeof(IVP_PARENTAL_MIGRATION_MAPPING_TABLE) * MAX_PARENTAL_MIGRATION_MAPPING_TABLE_SIZE,
            0, (rsize_t)sizeof(IVP_PARENTAL_MIGRATION_MAPPING_TABLE) * MAX_PARENTAL_MIGRATION_MAPPING_TABLE_SIZE);
#else /* ! SAFEC_LIB_SUPPORT */
        memset((void*)f_client_cfg_parental_mig_map_table, 0,
            (size_t)sizeof(IVP_PARENTAL_MIGRATION_MAPPING_TABLE) * MAX_PARENTAL_MIGRATION_MAPPING_TABLE_SIZE);
#endif /* SAFEC_LIB_SUPPORT */
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetParentalMigrationMappingTable",
                            "#### Error #### unable to read Parental migration from the config file"));
    }

    return status;
}

static UBYTE GetDefaultNetworkConfigDataSize(void)
{
    UBYTE size = 0U;

#ifdef CLIENT_DEFAULT_NETWORK_CONFIG_DATA
#ifdef EPGE_NV_MAX_NETWORK_CONFIG
    size = EPGE_NV_MAX_NETWORK_CONFIG;
#else
    /* CLIENT_DEFAULT_NETWORK_CONFIG_DATA is defined.
    So atleast 1 default value set expected.*/
    size = 1;
#endif /*EPGE_NV_MAX_NETWORK_CONFIG*/
#elif FEATURE_OPEN_APP_SUPPORT
    if(OK != GetNetworkConfigDataSizeFromClientcfg(&size))
    {
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetNetworkConfigDataFromClientcfg","#### Error #### GetNetworkConfigDataSizeFromClientcfg() failed"));
    }
#endif /*CLIENT_DEFAULT_NETWORK_CONFIG_DATA*/
    return size;
}


static void GetDefaultNetworkConfigData(void)
{
    STATUS status = ERROR;
    size_t size = 0U;
#ifdef CLIENT_DEFAULT_NETWORK_CONFIG_DATA
    static CLIENT_NETWORK_CONFIG def_network_config[] = { CLIENT_DEFAULT_NETWORK_CONFIG_DATA };
#endif

    /* Check whether reading first time*/
    if(f_client_default_network_config_size == -1)
    {
        f_client_default_network_config_size = GetDefaultNetworkConfigDataSize();

        if(f_client_default_network_config_size > 0)
        {
#ifdef CLIENT_DEFAULT_NETWORK_CONFIG_DATA
            f_client_default_network_config = def_network_config;
            status = OK;
#elif FEATURE_OPEN_APP_SUPPORT
            size = f_client_default_network_config_size * sizeof(CLIENT_NETWORK_CONFIG);
            f_client_default_network_config = (CLIENT_NETWORK_CONFIG*)APIMalloc(size);
            if(f_client_default_network_config != NULL)
            {
#ifdef ENABLE_SAFEC_LIB_SUPPORT
                memset_s(f_client_default_network_config, size, 0, size);
#else
                memset(f_client_default_network_config, 0, size);
#endif /*ENABLE_SAFEC_LIB_SUPPORT*/

                /*Get the NetworkInfoData, so that we can use its tuning data*/
                if(f_client_cfg_nb_netwok_info_points == -1)
                {
                    GetNetworkInfoData();
                }
                if(f_client_cfg_nb_netwok_info_points > 0)
                {
                    status = GetNetworkConfigDataFromClientcfg();
                }
                else
                {
                    CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetDefaultNetworkConfigData","#### Error #### unable to read client info from cfg"));
                }
                if(status != OK)
                {
                    APIFree(f_client_default_network_config);
                    f_client_default_network_config = NULL;
                }
            }
            else
            {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetDefaultNetworkConfigData","#### Error #### memory allocation failed"));
            }
#else
            CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetDefaultNetworkConfigData","#### Error #### client info data not available in cfg and as define"));
#endif
        }

        if(status != OK)
        {
            f_client_default_network_config_size = 0;
        }
    }
}

static UBYTE GetNetworkInfoSize(void)
{
    UBYTE nb_network_info = 0U;
#ifdef CLIENT_MAX_NETWORK_INFO_POINTS
    nb_network_info = CLIENT_MAX_NETWORK_INFO_POINTS;
#elif FEATURE_OPEN_APP_SUPPORT
    if(OK != GetNetworkInfoSizeFromClientcfg(&nb_network_info))
    {
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetNetworkInfoSize","#### Error #### GetNetworkInfoSizeFromClientcfg() failed"));
    }
#endif /*CLIENT_MAX_NETWORK_INFO_POINTS*/

    return nb_network_info;
}

static void GetNetworkInfoData(void)
{
    STATUS status = ERROR;
    UBYTE indx = 0U;
    size_t size = 0U;
#ifdef CLIENT_MAX_NETWORK_INFO_POINTS
    static CLIENT_NETWORK_INFO network_info[CLIENT_MAX_NETWORK_INFO_POINTS] = {
#ifdef CLIENT_NETWORK_INFO_DATA
        CLIENT_NETWORK_INFO_DATA
#else
        {{0}}
#endif
    };
#endif

    if(f_client_cfg_nb_netwok_info_points == -1)
    {
        f_client_cfg_nb_netwok_info_points = GetNetworkInfoSize();

        if(f_client_cfg_nb_netwok_info_points > 0)
        {
#ifdef CLIENT_MAX_NETWORK_INFO_POINTS
            f_client_network_info = network_info;
            status = OK;
#elif FEATURE_OPEN_APP_SUPPORT
            size = f_client_cfg_nb_netwok_info_points * sizeof(CLIENT_NETWORK_INFO);
            f_client_network_info = (CLIENT_NETWORK_INFO*)APIMalloc(size);
            if(f_client_network_info != NULL)
            {
#ifdef ENABLE_SAFEC_LIB_SUPPORT
                memset_s(f_client_network_info, size, 0, size);
#else
                memset(f_client_network_info, 0, size);
#endif /*ENABLE_SAFEC_LIB_SUPPORT*/
                status = GetNetworkInfoFromClientcfg();
                if(status != OK)
                {
                    APIFree(f_client_network_info);
                    f_client_network_info = NULL;
                    CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"GetNetworkInfoData","#### Error #### unable to read client info"));
                }
            }
            else
            {
                /*memory allocation failed*/
                CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"GetNetworkInfoFromClientcfg","#### Error #### unable to allocate memory"));
            }
#else
            CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"GetNetworkInfoFromClientcfg","#### Error #### unable to allocate memory"));
#endif
        }
        if(status != OK)
        {
            f_client_cfg_nb_netwok_info_points = 0;
        }
    }
}

static void GetSEConfigurations(void)
{

#ifdef FEATURE_OPEN_APP_SUPPORT
    if(GetSEConfigParamsFromClientConfig() != OK)
    {
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetSEConfigurations",
                            "#### WARN #### unable to read SE_CONFIG_PARAMS from the config file. Using default"));
        f_client_se_config_param = (STAT_ENG_CONFIG_PARAMS){CLIENT_SE_CONFIG_PARAMS};
    }
    if(GetSEServiceTypeSuppressionListFromClientConfig() != OK)
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetSEConfigurations",
                            "#### WARN #### unable to read SERVICE_TYPE_SUPRESSION_LIST from the config file. Using default"));
        f_se_service_type_suppression_list = (STAT_ENG_SERVICE_TYPE_SUPPRESSION_LIST){CLIENT_SE_SERVICE_TYPE_SUPRESSION_LIST};
    }
    if(GetSEGenreSuppressionListFromClientConfig() != OK)
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetSEConfigurations",
                            "#### WARN #### unable to read GENRE_SUPRESSION_LIST from the config file. Using default"));
        f_se_genre_suppression_list = (STAT_ENG_GENRE_SUPPRESSION_LIST){CLIENT_SE_GENRE_SUPRESSION_LIST};
    }
    if(GetSEServiceSuppressionListFromClientConfig() != OK)
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetSEConfigurations",
                            "#### WARN #### unable to read SERVICE_SUPRESSION_LIST from the config file. Using default"));
        f_se_serv_suppression_list = (STAT_ENG_SERVICE_SUPPRESSION_LIST){CLIENT_SE_SERV_SUPRESSION_LIST};
    }
#else
    f_client_se_config_param = (STAT_ENG_CONFIG_PARAMS){CLIENT_SE_CONFIG_PARAMS};
    f_se_serv_suppression_list = (STAT_ENG_SERVICE_SUPPRESSION_LIST){CLIENT_SE_SERV_SUPRESSION_LIST};
    f_se_genre_suppression_list = (STAT_ENG_GENRE_SUPPRESSION_LIST){CLIENT_SE_GENRE_SUPRESSION_LIST};
    f_se_service_type_suppression_list = (STAT_ENG_SERVICE_TYPE_SUPPRESSION_LIST){CLIENT_SE_SERVICE_TYPE_SUPRESSION_LIST};
#endif /*FEATURE_OPEN_APP_SUPPORT*/
}

static STATUS GetNDSCasWhiteList(void)
{
    STATUS status = ERROR;
    UBYTE list_size = 0U;

    if(f_client_cfg_max_nds_cas_id_white_list_size == -1)
    {
        f_client_cfg_max_nds_cas_id_white_list_size = 0;
#ifdef FEATURE_OPEN_APP_SUPPORT
        if(OK != (status = GetNDSCasWhiteListSizeFromClientConfig(&list_size)))
        {
            CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetNDSCasWhiteList","#### Error #### GetNDSCasWhiteListSizeFromClientConfig() failed"));
        }
        else
        {
            if(list_size > 0U)
            {
                if(OK != (status = GetNDSCasWhiteListFromClientConfig(list_size)))
                {
                    CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetNDSCasWhiteList","#### Error #### GetNDSCasWhiteListFromClientConfig() failed"));
                }
                else
                {
                    f_client_cfg_max_nds_cas_id_white_list_size = (BYTE)list_size;
                }
            }
        }
#endif /*FEATURE_OPEN_APP_SUPPORT*/
    }
    return status;
}


/*******************************************************************************
 *
 *  Function Name : GetMaxDigitInChannelNumberFromClientcfg
 *  Description   : returns the CLIENT_MAX_DIGIT_CHANNEL_NUMBER value from client.cfg
 *
 *  Parameters    : max_channel_digit
 *
 *  Changes       :
 *  Returns       : STATUS
 *                  If client CLIENT_MAX_DIGIT_CHANNEL_NUMBER is defined then
 *                  it returns status OK else ERROR
 ******************************************************************************/
static STATUS GetMaxDigitInChannelNumberFromClientcfg (char *file_name,USHORT *max_channel_digit)
{
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    if(f_client_cfg_max_digit_in_channel_number == -1)
    {
        ret_val = OpenClientcfgFile(file_name, &file_handle);
        if(ret_val == OK)
        {
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "CLIENT_MAX_DIGIT_CHANNEL_NUMBER_CONFIG",
                    "CLIENT_MAX_DIGIT_CHANNEL_NUMBER",
                    (uint32_t * )&f_client_cfg_max_digit_in_channel_number)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetMaxDigitInChannelNumberFromClientcfg",
                            "#### Error #### unable to read CLIENT_MAX_DIGIT_CHANNEL_NUMBER from the config file"));
                ret_val = ERROR;
            }
        }
    }
    if(ret_val == OK)
    {
        *max_channel_digit = (USHORT) f_client_cfg_max_digit_in_channel_number;
    }

    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : GetHoppingTransponderNITLinkage
 *  Description   : This client API will return the project specific NIT linkage
 *                  type for Hopping Transponder if defined in client.h, else returns ERROR
 *
 *  Parameters    : UBYTE *nit_linkage
 *  Changes       :
 *  Returns       : STATUS default ERROR
 *
 ******************************************************************************/
static STATUS GetHoppingTransponderNITLinkage(_out_ UBYTE *nit_linkage)
{
    STATUS status = ERROR;

#ifdef CLIENT_HOPPING_TRANSPONDER_NIT_LINKAGE
    if (nit_linkage != NULL)
    {
        *nit_linkage = CLIENT_HOPPING_TRANSPONDER_NIT_LINKAGE;
        status = OK;
    }
#endif

    return status;
}

/******************************************************************************
 *
 *  Function Name   : GetDCSSLNBReprogramScanNITLinkage
 *  Description     : This function returns linkage type belongs to DCSS LNB
 *                    reprogramming.
 *
 *  Changes     :
 *  Parameters  : linkage_type - pointer to UBYTE variable
 *  Returns     : STATUS - OK on success; ERROR otherwise
 *
 ******************************************************************************/
static STATUS GetDCSSLNBReprogramScanNITLinkage(_out_ UBYTE *linkage_type)
{
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    if(f_client_cfg_linkage_type == -1)
    {
        ret_val = OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle);
        if(ret_val == OK)
        {
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "DCSS_LNB_REPRPGRAM_SCAN_DATA",
                    "NIT_LINKAGE_TYPE",
                    (uint32_t * )&f_client_cfg_linkage_type)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDCSSLNBReprogramScanNITLinkage","#### Error #### unable to read NIT_LINKAGE_TYPE"));
                ret_val = ERROR;
            }
        }
    }

    if(ret_val == OK)
    {
        *linkage_type = (UBYTE) f_client_cfg_linkage_type;
    }

    return ret_val;
}

/******************************************************************************
 *
 *  Function Name   : GetNITLinkageTypeForOnScreenLangEnable
 *  Description     : This function returns linkage type belongs to
 *                    supported on screen langueages.
 *
 *  Changes     :
 *  Parameters  : linkage_type - pointer to UBYTE variable
 *  Returns     : STATUS - OK on success; ERROR otherwise
 *
 ******************************************************************************/
static STATUS GetNITLinkageTypeForOnScreenLangEnable(_out_ UBYTE *linkage_type)
{
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    if(f_client_cfg_lang_enable_linkage_type == -1)
    {
        ret_val = OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle);
        if(ret_val == OK)
        {
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "ON_SCREEN_LANGUAGE_ENABLE",
                    "NIT_LINKAGE_TYPE",
                    (uint32_t * )&f_client_cfg_lang_enable_linkage_type)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                ret_val = ERROR;
            }
        }
    }

    if(ret_val == OK)
    {
        *linkage_type = (UBYTE) f_client_cfg_lang_enable_linkage_type;
    }

    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : GetNoSignalDesDataNITLinkage
 *  Description   : This client API will return the project specific NIT linkage
 *                  type for no signal QR code ASCII data if defined in client.h,
 *                  else returns ERROR
 *
 *  Parameters    : UBYTE *nit_linkage
 *  Changes       :
 *  Returns       : STATUS default ERROR
 *
 ******************************************************************************/
static STATUS GetNoSignalDesDataNITLinkage(_out_ UBYTE *nit_linkage)
{
    STATUS status = ERROR;

#ifdef CLIENT_NOSIGNAL_DATA_NIT_LINKAGE_TYPE
    if (nit_linkage != NULL)
    {
        *nit_linkage = CLIENT_NOSIGNAL_DATA_NIT_LINKAGE_TYPE;
        status = OK;
    }
#endif

    return status;
}

/*******************************************************************************
 *
 *  Function Name : GetPeriodicRebootDesDataNITLinkage
 *  Description   : This client API will return the project specific NIT linkage
 *                  type for periodic reboot data if defined in client.h,
 *                  else returns ERROR
 *
 *  Parameters    : UBYTE *nit_linkage
 *  Changes       :
 *  Returns       : STATUS default ERROR
 *
 ******************************************************************************/
static STATUS GetPeriodicRebootDesDataNITLinkage(_out_ UBYTE *nit_linkage)
{
    STATUS status = ERROR;

#ifdef CLIENT_PERIODICREBOOT_DATA_NIT_LINKAGE_TYPE
    if (nit_linkage != NULL)
    {
        *nit_linkage = CLIENT_PERIODICREBOOT_DATA_NIT_LINKAGE_TYPE;
        status = OK;
    }
#endif

    return status;
}

/*******************************************************************************
 *
 *  Function Name : GetFPMonitorDesDataNITLinkage
 *  Description   : This client API will return the project specific NIT linkage
 *                  type for FP monitoring (Anti-Piracy stream check) if defined
 *                  in client.h, else returns ERROR
 *
 *  Parameters    : UBYTE *nit_linkage
 *  Changes       :
 *  Returns       : STATUS default ERROR
 *
 ******************************************************************************/
static STATUS GetFPMonitorDesDataNITLinkage(_out_ UBYTE *nit_linkage)
{
    STATUS status = ERROR;

#ifdef CLIENT_FP_MONITOR_NIT_LINKAGE
    if (nit_linkage != NULL)
    {
        *nit_linkage = CLIENT_FP_MONITOR_NIT_LINKAGE;
        status = OK;
    }
#endif /* CLIENT_FP_MONITOR_FOR_AP_NIT_LINKAGE */

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetEMMRebootWaitTime
 *  Description   :    This client API will provide the default reboot time after sending reset EMM.
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : USHORT default reboot time
 *
 ******************************************************************************/
USHORT CLIENT_GetEMMRebootWaitTime (void)
{
    /* Default value to use if not defined, as EPG Engine requires this value */
    USHORT default_val = CLIENT_DEFAULT_EMM_REBOOT_WAIT_TIME;
    STATUS rc = ERROR;

#ifdef FEATURE_OPEN_APP_SUPPORT
    rc = GetEMMRebootWaitTimeFromClientcfg(CLIENT_CONFIG_FILE_NAME,&default_val);
#endif /* FEATURE_OPEN_APP_SUPPORT */

#ifdef CLIENT_REBOOT_EMM_WAIT_TIME
    if(rc != OK)
    {
        default_val = CLIENT_REBOOT_EMM_WAIT_TIME;
    }
#endif

    return default_val;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetDynamicFontList
 *  Description   : returns client fonts list from the client.cfg.
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : SUBTITLE_FONTS  *
 *
 ******************************************************************************/
SUBTITLE_FONTS  *CLIENT_GetDynamicFontList(void)
{
    STATUS ret_val = ERROR;
    USHORT  client_font_count = 0;

#ifdef FEATURE_OPEN_APP_SUPPORT
    client_font_count = CLIENT_GetNumDynamicFontsInList();

    if(client_font_count > 0)
    {
        if(NULL == gClientCfgDynamic_font_list)
        {
            gClientCfgDynamic_font_list = (SUBTITLE_FONTS *) malloc((sizeof(SUBTITLE_FONTS) * client_font_count));

            if(NULL != gClientCfgDynamic_font_list)
            {
                memset(gClientCfgDynamic_font_list, 0, ((size_t)(sizeof(SUBTITLE_FONTS) * client_font_count)) );

                ret_val = CreateFontListFromClientcfg(CLIENT_CONFIG_FILE_NAME, (uint32_t)client_font_count, gClientCfgDynamic_font_list);
            }
            else
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetDynamicFontList()",
                            "#### Error #### malloc for gClientCfgDynamic_font_list failed. Cant create font list."));
                ret_val = ERROR;
            }
        }
        else
        {
            /* font_list is already created once. Just use it. */
            ret_val = OK;
        }
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetDynamicFontList()",
                "#### Error #### client_font_count from client.cfg is <=0. Can't create client font list"));
    }

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetDynamicFontList()",
                    "#### Exit #### ret_val = %d", ret_val));

   return gClientCfgDynamic_font_list;
#else
   return NULL;
#endif
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetNumDynamicFontsInList
 *  Description   : Number of fonts in the client font list from client.cfg
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : USHORT
 *
 ******************************************************************************/
USHORT  CLIENT_GetNumDynamicFontsInList(void)
{
    STATUS ret_val = ERROR;
    USHORT  client_font_count = 0;
#ifdef FEATURE_OPEN_APP_SUPPORT
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    if(f_client_cfg_default_client_font_count == CLIENT_CFG_INVALID_PARM_VALUE_INT32)
    {
        /* Open the client.cfg file */
        ret_val = OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle);
        if(ret_val == OK)
        {
            /* Read the subtitle font count */
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "CLIENT_FONT_CONFIGURATION",
                    "CLIENT_FONT_COUNT",
                    (uint32_t *)&f_client_cfg_default_client_font_count)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetNumDynamicFontsInList()", " => #### Error #### unable to read CLIENT_FONT_COUNT from the config file"));
                f_client_cfg_default_client_font_count = CLIENT_CFG_INVALID_PARM_VALUE_INT32;
                ret_val = ERROR;
            }
        }
    }
    else
    {
        /* f_client_cfg_default_client_font_count is already read once from config file. use it. */
        ret_val = OK;
    }

    if(ret_val == OK)
    {
        client_font_count = (USHORT) f_client_cfg_default_client_font_count;
    }
#endif

    return client_font_count;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_NumClientFonts
 *  Description   : returns the number of client fonts used
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : USHORT
 *
 ******************************************************************************/
USHORT CLIENT_NumClientFonts(void)
{
    USHORT num_client_fonts = 0;
    USHORT num_client_dynamic_fonts = 0;

#ifdef FEATURE_OPEN_APP_SUPPORT
    num_client_dynamic_fonts = CLIENT_GetDynamicFontDefsCount();

    if(0 == num_client_dynamic_fonts)
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_NumClientFonts()",
                "client_font_defs_count from client.cfg is 0."));
    }
#endif

    #ifdef CLIENT_FONT_DEFS_EX
        num_client_fonts = sizeof (f_ClientFonts)/sizeof(CLIENT_FONT_EX);
    #elif defined (CLIENT_FONT_DEFS)
        num_client_fonts = sizeof (f_ClientFonts)/sizeof(CLIENT_FONT);
    #endif

    num_client_fonts = num_client_fonts + num_client_dynamic_fonts;

    return num_client_fonts;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetClientFont
 *  Description   : returns the client font from the #define at the specified index
 *
 *  Parameters    : font_index, client_font
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS  CLIENT_GetClientFont(USHORT font_index, CLIENT_FONT_EX* client_font)
{
    STATUS rc = ERROR;
    USHORT num_client_fonts = 0;
    USHORT total_num_client_fonts = CLIENT_NumClientFonts();

    #ifdef CLIENT_FONT_DEFS_EX
        num_client_fonts = sizeof (f_ClientFonts)/sizeof(CLIENT_FONT_EX);
    #elif defined (CLIENT_FONT_DEFS)
        num_client_fonts = sizeof (f_ClientFonts)/sizeof(CLIENT_FONT);
    #endif

    if (font_index+1 <= num_client_fonts)
    {
#if ( defined(CLIENT_FONT_DEFS_EX) || (defined (CLIENT_FONT_DEFS)) )
        client_font->charset            = (&f_ClientFonts[font_index])->charset;
        client_font->core_font          = (&f_ClientFonts[font_index])->core_font;
        client_font->dynamicRegister    = (&f_ClientFonts[font_index])->dynamicRegister;
        client_font->font_face_name     = (&f_ClientFonts[font_index])->font_face_name;
        client_font->point_size         = (&f_ClientFonts[font_index])->point_size;
        client_font->registerWithAppMgr = (&f_ClientFonts[font_index])->registerWithAppMgr;
     #ifdef CLIENT_FONT_DEFS_EX
        client_font->fontStyle          = (&f_ClientFonts[font_index])->fontStyle;
        client_font->fontFamily         = (&f_ClientFonts[font_index])->fontFamily;
     #else
        /* Configuration is based on old structure and
           hence need to define default values for fontStyle and fontFamily */
        client_font->fontStyle          =  0;
        client_font->fontFamily         = (&f_ClientFonts[font_index])->font_face_name;
     #endif

        rc = OK;
#endif
    }
#ifdef FEATURE_OPEN_APP_SUPPORT
    else if(font_index+1 <= total_num_client_fonts)
    {
        font_index = font_index - num_client_fonts;
        rc = CLIENT_GetDynamicFontDef(font_index, client_font);
    }
#endif
    return rc;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetIsRollBackBackupInFFSRequired
 *  Description   : returns the CLIENT_ROLLBACK_BACKUP_IN_FFS_SUPPORT value from client.cfg
 *
 *  Parameters    : void
 *
 *  Changes       :
 *  Returns       : True : If client CLIENT_ROLLBACK_BACKUP_IN_FFS is defined else
 *                  False: If client CLIENT_ROLLBACK_BACKUP_IN_FFS is defined False or not defined
 ******************************************************************************/
BOOLEAN CLIENT_IsRollBackBackupInFFSRequired (void)
{
    STATUS ret_val = OK;
    bool is_rollback_backup_in_ffs_enabled = false;


#ifdef FEATURE_OPEN_APP_SUPPORT
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    ret_val = OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle);
    if (ret_val == OK)
    {
        if(SYSTEMCONFIG_GetBooleanValue(file_handle,
                "CLIENT_ROLLBACK_BACKUP_IN_FFS_SUPPORT",
                "CLIENT_ROLLBACK_BACKUP_IN_FFS",
                &is_rollback_backup_in_ffs_enabled)
                != SYSTEMCONFIG_STATUS_OK)
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_IsRollBackBackupInFFSRequired",
                        "#### Error #### unable to read CLIENT_ROLLBACK_BACKUP_IN_FFS from the config file"));
        }
    }
#endif /* FEATURE_OPEN_APP_SUPPORT */

    return is_rollback_backup_in_ffs_enabled;
}



/*******************************************************************************
 *
 *  Function Name : CLIENT_GetDefaultMDRMServerInfo
 *  Description   : returns the server ip address and port no information from client.cfg file
 *
 *  Parameters    : _in_ config file name[file_name]
                    _out_ server ip address and port no[temp_serverInfo]
 *  Returns       : OK /ERROR
 *
 ******************************************************************************/

STATUS CLIENT_GetDefaultMDRMServerInfo ( void *serverInfo)
{
    STATUS ret_val = NOT_OK;
#if defined (FEATURE_OPEN_APP_SUPPORT) && defined (FEATURE_MULTIDRM_SUPPORT)
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t address_buffer_len = EPGE_NV_MAX_SERVER_ADDRESS_LENGTH;
    SYSTEM_STATUS status_str = 0;
    char *file_name = CLIENT_CONFIG_FILE_NAME;
    UBYTE config_info_idx = 0;
    MDRM_API_CONFIG_INFO * config_info = (MDRM_API_CONFIG_INFO *)serverInfo;

    ret_val = OpenClientcfgFile(file_name, &file_handle);
    if(ret_val == OK)
    {
        status_str = SYSTEMCONFIG_GetStringValue(file_handle,
                    "CLIENT_DEFAULT_MDRM_SERVER_INFO",
                    "MDRM_SERVER_URL",
                    (uint32_t *)&address_buffer_len,
                    (char *)(config_info->config_params[config_info_idx].params.server_url ));
         if (status_str == SYSTEMCONFIG_STATUS_OK)
         {
            config_info->config_params[config_info_idx].config_type = MDRM_API_CONFIG_PARAM_TYPE_SERVER_URL;
            config_info->num_of_configs = config_info_idx + 1;
            ret_val = OK;
         }
    }

#endif
    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_InitialiseDefaultFolders
 *  Description   : Initialises the default values to folders.

 *
 *  Parameters    : folder - the configurable properties of a folder
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CLIENT_InitialiseDefaultFolders(void **folder)
{
    STATUS status = ERROR;

    #ifdef CLIENT_DEFAULT_FOLDER_CONFIG
    static FOLDER_INFO folder_property[]= {CLIENT_DEFAULT_FOLDER_CONFIG};
    if (folder != NULL)
    {
        *((FOLDER_INFO**)folder) = folder_property;
        status = OK;
    }
    #endif

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetDefaultFavUserName
 *  Description   : returns Name of the User at given index.
 *
 *  Parameters    : user_index- Index of the User in NVRAM
 *                          user_name - Name of the user
 *  Changes       :
 *  Returns       : OK
 *                       ERROR
 *
 ******************************************************************************/
STATUS CLIENT_GetDefaultFavUserName(_in_ USHORT user_index,
    _out_ UBYTE *user_name)
{
    STATUS status = ERROR;

#ifdef CLIENT_FAV_USER_NAMES
    const static UBYTE fav_users[EPGE_NV_MAX_NUM_USERS][EPGE_NV_MAX_USER_NAME] =
        CLIENT_FAV_USER_NAMES;
#endif

    if (user_name != NULL && user_index < EPGE_NV_MAX_NUM_USERS)
    {
#ifdef CLIENT_FAV_USER_NAMES
        strncpy((char *) user_name, (const char *) fav_users[user_index],
                EPGE_NV_MAX_USER_NAME);
#else
        strcpy((char *) user_name, "USER");
#endif
        status = OK;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_DefaultStartupEntryPointIndex
 *  Description   : returns the default startup entry point index pointing to the
 *                  entry point list that holds the tuning data information
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : USHORT
 *
 ******************************************************************************/
USHORT CLIENT_DefaultStartupEntryPointIndex(void)
{
    /* Default value to use if not defined, as EPG Engine requires this value */
    USHORT startup_entry_point_index = 0;
    STATUS rc = ERROR;

#ifdef FEATURE_APPSTORE
    rc = MhcAcmApiPaitGetDefaultEntryPointIndex(&startup_entry_point_index);
#endif /* FEATURE_APPSTORE */

    if (rc != OK)
    {
#ifdef FEATURE_OPEN_APP_SUPPORT
        rc = GetDefaultStartupEntryPointIndexsFromClientcfg (CLIENT_CONFIG_FILE_NAME,&startup_entry_point_index);
#endif /* FEATURE_OPEN_APP_SUPPORT */

#ifdef CLIENT_DEFAULT_STARTUP_ENTRY_POINT_INDEX
        if (rc != OK)
        {
            startup_entry_point_index = CLIENT_DEFAULT_STARTUP_ENTRY_POINT_INDEX;
        }
#endif
    }

    return startup_entry_point_index;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_EntryPointType
 *  Description   : returns the delivery tag of the current entry point
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : USHORT
 *
 ******************************************************************************/
USHORT CLIENT_EntryPointType(void)
{
    USHORT entry_point_type = SATELLITE_DELIVERY_TAG;

#ifdef CLIENT_SATELLITE_BOX
    entry_point_type = SATELLITE_DELIVERY_TAG;

#elif defined CLIENT_CABLE_BOX
    entry_point_type = CABLE_DELIVERY_TAG;

#elif defined CLIENT_IP_BOX
    entry_point_type = IP_DELIVERY_TAG;

#elif defined CLIENT_TERRESTRIAL_BOX
#if defined (CLIENT_DEFAULT_TERRESTRIAL_TUNING_DATA) && defined(CLIENT_DEFAULT_TERRESTRIAL_2_TUNING_DATA)
    {
#error "Only one of the CLIENT_DEFAULT_TERRESTRIAL_TUNING_DATA or CLIENT_DEFAULT_TERRESTRIAL_2_TUNING_DATA should be defined"
    }
#endif

#ifdef CLIENT_DEFAULT_TERRESTRIAL_TUNING_DATA
    entry_point_type = TERRESTRIAL_DELIVERY_TAG;

#elif defined CLIENT_DEFAULT_TERRESTRIAL_2_TUNING_DATA
    entry_point_type = T2_TERRESTRIAL_DELIVERY_TAG;

#endif /* CLIENT_DEFAULT_TERRESTRIAL_TUNING_DATA */
#endif /* CLIENT_SATELLITE_BOX */

    return entry_point_type;
}

#ifdef FEATURE_APPSTORE
/* Test helper functions to reset PAIT cache flags for test isolation */
void CLIENT_SetPaitEpNamesRead(BOOLEAN value)
{
    f_pait_ep_names_read = value;
}

void CLIENT_SetPaitTuningDataRead(BOOLEAN value)
{
    f_pait_tuning_data_read = value;
}

void CLIENT_SetAcmEpReadStatus(STATUS value)
{
    f_acm_ep_read_status = value;
}

void CLIENT_SetAcmTuningDataReadStatus(STATUS value)
{
    f_acm_tuning_read_status = value;
}

void CLIENT_ResetPaitTransponderListFetchState(void)
{
    CLIENT_SetPaitEpNamesRead(FALSE);
    CLIENT_SetPaitTuningDataRead(FALSE);
    CLIENT_SetAcmEpReadStatus(OK);
    CLIENT_SetAcmTuningDataReadStatus(OK);
}
#endif /* FEATURE_APPSTORE */

/*******************************************************************************
 *
 *  Function Name : CLIENT_DefaultEntryPointName
 *  Description   : returns the entry point name pointing to the given index  at
 *                  the entry point list
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : UBYTE []
 *
 ******************************************************************************/
UBYTE *CLIENT_DefaultEntryPointName(USHORT entry_point_index)
{
    UBYTE *default_entry_point = NULL;
    BOOLEAN    is_super_lnb_active = FALSE;
    STATUS status = ERROR;
#ifdef FEATURE_APPSTORE
    static UBYTE pait_ep_names[EPGE_NV_MAX_ENTRY_POINTS * EPGE_NV_MAX_SATELLITE_NAME];
    static USHORT ep_count = EPGE_NV_MAX_ENTRY_POINTS;
    PAIT_TRNSPONDER_PARSE_STATUS pait_ep_status =
        PAIT_TRNSPONDER_PARSE_STATUS_SUCCESS;
    STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO tp_version_info = {0};
    STATUS put_status;
#endif /* FEATURE_APPSTORE */

#ifdef FEATURE_APPSTORE
    /*
     * f_pait_ep_names_read used to avoid fetching data from MHC_ACM component every time
     * CLIENT_DefaultEntryPointName called for different entry_point_index. 
     * Read once cache it, use it subsequently
     *
     * (ERROR != f_acm_ep_read_status) condition is used to avoid calling 
     * MhcAcmApiPaitGetDefaultEntryPointName(), if it has returned error in first attempt. 
     *
     * (ERROR != f_acm_tuning_read_status) to prevent calling MhcAcmApiPaitGetDefaultEntryPointName()
     * in case MhcAcmApiPaitGetDefaultTuningData() was failed in CLIENT_getDefaultTuningData()
     */
    if (!f_pait_ep_names_read && (ERROR != f_acm_ep_read_status) &&
        (ERROR != f_acm_tuning_read_status))
    {
        if (OK == STORAGE_IsSuperLNBModeActive(&is_super_lnb_active))
        {
            memset(pait_ep_names, 0, sizeof(pait_ep_names));
            pait_ep_status = MhcAcmApiPaitGetDefaultEntryPointName(
                is_super_lnb_active,
                ep_count,
                pait_ep_names);

            f_acm_ep_read_status =
                (pait_ep_status == PAIT_TRNSPONDER_PARSE_STATUS_SUCCESS)
                ? OK : ERROR;

            if (f_acm_ep_read_status == OK)
            {
                CLIENT_SetPaitEpNamesRead(TRUE);
            }
            else
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "CLIENT_DefaultEntryPointName",
                    "MhcAcmApiPaitGetDefaultEntryPointName No PAIT data"));
            }

            /* Store parse status in NVRAM regardless of success/failure */
            if (OK == STORAGE_API_GetPAITTransponderListVersionInfo(
                    &tp_version_info))
            {
                if (tp_version_info.parse_status != (UBYTE)pait_ep_status)
                {
                    tp_version_info.parse_status = (UBYTE)pait_ep_status;
                    put_status = STORAGE_API_PutPAITTransponderListVersionInfo(
                        &tp_version_info);
                    if (OK != put_status)
                    {
                        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                        "CLIENT_DefaultEntryPointName",
                            "PutPAITTransponderListVersionInfo failed"));
                    }
                }
            }
        }
    }

    if (f_pait_ep_names_read && (entry_point_index < ep_count))
    {
        return &pait_ep_names[entry_point_index * EPGE_NV_MAX_SATELLITE_NAME];
    }
#endif /* FEATURE_APPSTORE */

#ifdef FEATURE_OPEN_APP_SUPPORT
    /* Name of the transponder will be part of Tuning data details */
    status = GetEntryPointNameStringFromClientcfg(CLIENT_CONFIG_FILE_NAME, entry_point_index, &default_entry_point);
#endif /* FEATURE_OPEN_APP_SUPPORT */

    if (status != OK)
    {
        status = STORAGE_IsSuperLNBModeActive(&is_super_lnb_active);
        if ((OK == status) && (TRUE == is_super_lnb_active))
        {
#ifdef CLIENT_SUPERLNB_ENTRY_POINTS_NAME_STRING
            static const UBYTE clientEntryPoints_NameString[][EPGE_NV_MAX_SATELLITE_NAME] =
            { CLIENT_SUPERLNB_ENTRY_POINTS_NAME_STRING };

            if (entry_point_index <
            (sizeof(clientEntryPoints_NameString) /
            SAFE_ARRAY_SIZE(EPGE_NV_MAX_SATELLITE_NAME)))
            {
                default_entry_point =
                (UBYTE *) clientEntryPoints_NameString[entry_point_index];
            }
#elif defined CLIENT_DEFAULT_ENTRY_POINTS_NAME_STRING
            static const UBYTE clientEntryPoints_NameString[][EPGE_NV_MAX_SATELLITE_NAME] =
            { CLIENT_DEFAULT_ENTRY_POINTS_NAME_STRING };

            if (entry_point_index <
            (sizeof(clientEntryPoints_NameString) /
            SAFE_ARRAY_SIZE(EPGE_NV_MAX_SATELLITE_NAME)))
            {
                default_entry_point =
                (UBYTE *) clientEntryPoints_NameString[entry_point_index];
            }
#endif
        }
        else
        {
#ifdef CLIENT_DEFAULT_ENTRY_POINTS_NAME_STRING
            static const UBYTE clientEntryPoints_NameString[][EPGE_NV_MAX_SATELLITE_NAME] =
                { CLIENT_DEFAULT_ENTRY_POINTS_NAME_STRING };

            if (entry_point_index <
                (sizeof(clientEntryPoints_NameString) /
                 SAFE_ARRAY_SIZE(EPGE_NV_MAX_SATELLITE_NAME)))
            {
                default_entry_point =
                    (UBYTE *) clientEntryPoints_NameString[entry_point_index];
            }
#endif
        }
    }
    return default_entry_point;
}

UBYTE CLIENT_GetMaxNumOfEditableEntryPointSlots(void)
{
    uint32_t slots = CLIENT_MAX_NUM_OF_EDITABLE_ENTRY_POINT_SLOTS;
#ifdef FEATURE_OPEN_APP_SUPPORT
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
#endif

    if(f_client_cfg_nb_ebitable_entry_points == -1)
    {
#ifdef FEATURE_OPEN_APP_SUPPORT
        /* Open the client.cfg file */
        if(OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
        {
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "EDITABLE_ENTRY_POINT_CONFIGURATION",
                    "NB_EDITABLE_ENTRY_POINTS",
                    (uint32_t *) &slots)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetMaxNumOfEditableEntryPointSlots","#### Error #### unable to read NB_EDITABLE_ENTRY_POINTS from the config file"));
                slots = CLIENT_MAX_NUM_OF_EDITABLE_ENTRY_POINT_SLOTS;
            }
        }
#endif
        f_client_cfg_nb_ebitable_entry_points = slots;
    }

    return (UBYTE)f_client_cfg_nb_ebitable_entry_points;
}


UBYTE *CLIENT_GetEditableEntryPointIndexList(void)
{
    UBYTE indx = 0;
    uint32_t value = 0;
#ifdef FEATURE_OPEN_APP_SUPPORT
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    char field[DEFAULT_CLIENT_CFG_DATA_SECTION_LEN] = "";
#endif
#ifdef CLIENT_EDITABLE_ENTRY_POINT_INDEX_LIST
    UBYTE editable_entries[] = {CLIENT_EDITABLE_ENTRY_POINT_INDEX_LIST};
#endif

    if(f_editable_entry_point_list == NULL)
    {
        if(CLIENT_GetMaxNumOfEditableEntryPointSlots() != 0)
        {
            f_editable_entry_point_list = (UBYTE *)APIMalloc(f_client_cfg_nb_ebitable_entry_points* sizeof(UBYTE));

            if(f_editable_entry_point_list != NULL)
            {
                memset(f_editable_entry_point_list, 0, (size_t)(f_client_cfg_nb_ebitable_entry_points* sizeof(UBYTE)));
#ifdef FEATURE_OPEN_APP_SUPPORT
                /* Open the client.cfg file */
                if(OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
                {
                    for(indx = 0; indx < f_client_cfg_nb_ebitable_entry_points; indx++)
                    {
                        (void)snprintf(field, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN, "EDITABLE_ENTRY_POINT_INDEX_%d", indx);

                        if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                "EDITABLE_ENTRY_POINT_CONFIGURATION",
                                field,
                                (uint32_t *) &value)
                                != SYSTEMCONFIG_STATUS_OK)
                        {
                            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetEditableEntryPointIndexList","#### Error #### unable to read editable entry point from the config file"));
                            break;
                        }
                        else
                        {
                            f_editable_entry_point_list[indx] = (UBYTE)value;
                        }
                    }
                }
#endif
#ifdef CLIENT_EDITABLE_ENTRY_POINT_INDEX_LIST
                /* If entries were not present in client.cfg, use values from CLIENT_EDITABLE_ENTRY_POINT_INDEX_LIST.*/
                if(indx != f_client_cfg_nb_ebitable_entry_points)
                {
                    for(indx = 0; indx < f_client_cfg_nb_ebitable_entry_points; indx++)
                    {
                        f_editable_entry_point_list[indx] = editable_entries[indx];
                    }
                }
#endif
            }
            else
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetEditableEntryPointIndexList","#### Error #### not able to allocate memory"));
            }
        }
    }

    return f_editable_entry_point_list;
}


/*******************************************************************************
 *
 *  Function Name : CLIENT_DefaultRegionId
 *  Description   : returns the default region ID set by the application.
 *                  This region ID is used to know which NIT actual to be picked
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
USHORT CLIENT_DefaultRegionId(void)
{
    /* Default value to use if not defined, as EPG Engine requires this value */
    USHORT def_region_id = 0;

#ifdef CLIENT_DEFAULT_REGION_ID
    def_region_id = CLIENT_DEFAULT_REGION_ID;
#endif

    return def_region_id;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_IsOverrideCardRegionID
 *  Description   : To know that project supports user to select time offset/region
 *                  If TRUE then, then NVRAM_REGION_INFO is allocated.
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : TRUE/FALSE
 *
 ******************************************************************************/
BOOLEAN CLIENT_IsOverrideCardRegionID(void)
{
    BOOLEAN is_supported = FALSE;

#ifdef CLIENT_OVERRIDE_REGIONID_FROM_CARD
    is_supported = CLIENT_OVERRIDE_REGIONID_FROM_CARD;
#endif

    return is_supported;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetCountryCode
 *  Description   : returns the default country code.
 *                  This country code value along with the region ID sent by application
 *                  are used to choose right TOT
 *
 *  Parameters    : COUNTRY_CODE *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CLIENT_GetCountryCode(COUNTRY_CODE *country_code)
{
    STATUS status = ERROR;

#ifdef CLIENT_OVERRIDE_REGIONID_FROM_CARD
    COUNTRY_CODE code = { CLIENT_COUNTRY_CODE };
    *country_code = code;
    status = OK;
#endif

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetOverriddenRegionId
 *  Description   : returns the Region_ID defined by
 *                  CLIENT_OVERRIDDEN_REGIONID_FROM_CARD in client.h
 *
 *                  CLIENT_OVERRIDE_REGIONID_FROM_CARD flag when set overwrites
 *                  the values of country and region_id from card with the
 *                  values defined by CLIENT_COUNTRY_CODE and
 *                  CLIENT_OVERRIDDEN_REGIONID_FROM_CARD.
 *                  The card's (or these values when overridden) controls the
 *                  acquisition of
 *                      - TOT
 *                      - Currency and Pricing Table
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : USHORT
 *
 *  Note          : There is another "CLIENT_DEFAULT_REGION_ID" in
 *                  NVRAM_GENERAL_SETTINGS section which is used only for tuning
 *                  regions. It affects getting tuning parameters from NIT "only"
 ******************************************************************************/
USHORT CLIENT_GetOverriddenRegionId(void)
{
    /* Default value to use if not defined */
    USHORT overridden_region_id = 0xFF;

#ifdef CLIENT_OVERRIDDEN_REGIONID_FROM_CARD
    overridden_region_id = CLIENT_OVERRIDDEN_REGIONID_FROM_CARD;
#endif

    return overridden_region_id;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_DefaultLocalTimeOffsetMins
 *  Description   : returns the default local time offset in mins  set
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
SHORT CLIENT_DefaultLocalTimeOffsetMins(void)
{
    /* Default value to use if not defined, as EPG Engine requires this value */
    SHORT def_local_time_offset = 0;

#ifdef CLIENT_DEFAULT_LOCAL_TIME_OFFSET_MINS
    def_local_time_offset = CLIENT_DEFAULT_LOCAL_TIME_OFFSET_MINS;
#endif

    return def_local_time_offset;
}

USHORT CLIENT_GetPrimaryBroadcasterNetworkId(void)
{
    STATUS status = ERROR;
    USHORT network_id = 0;
    USHORT *client_nw_ids = NULL;
    UBYTE no_of_nw_ids = 0;

    status = CLIENT_GetBroadcasterNetworkIdList(&client_nw_ids, &no_of_nw_ids);
    if ((status == OK) && (no_of_nw_ids != 0))
    {
        network_id = client_nw_ids[0];
    }

    return network_id;
}

/*********************************************************************
 *  Function Name:  CLIENT_IsOpenBATFilteringEnabled
 *  Description:       Open BAT Service Filtering is the way of filtering the services
 *                without using bouquet id of smart card or Application bouquet id.
 *                stream bouquet id will be used for filtering which will come as a part of payload.
 *                This function returns TRUE/FALSE if  CLIENT_OPEN_BAT_SERVICE_FILTERING
 *                is TRUE/FALSE respectively.
 *
 *
 *  Changes:
 *  Parameters:     VOID
 *
 *  Returns         : BOOLEAN
 *                      TRUE - If enabled
 *                      FALSE -If disabled
 *********************************************************************/
BOOLEAN CLIENT_IsOpenBATFilteringEnabled(void)
{
    BOOLEAN enabled = FALSE;
#ifdef CLIENT_OPEN_BAT_SERVICE_FILTERING
    enabled = CLIENT_OPEN_BAT_SERVICE_FILTERING;
#endif
    return enabled;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_IsReminderAcceptByDefaultEnabled
 *  Description   : returns the ACCEPT_REMINDER_BY_DEFAULT value from client.cfg
 *
 *  Parameters    : void
 *
 *  Changes       :
 *  Returns       : True : If client ACCEPT_REMINDER_BY_DEFAULT is defined else
 *                  False: If client ACCEPT_REMINDER_BY_DEFAULT is defined False or not defined
 ******************************************************************************/
BOOLEAN CLIENT_IsReminderAcceptByDefaultEnabled (void)
{
    static UBYTE f_is_reminder_accept_by_default = 0xFF;
#ifdef FEATURE_OPEN_APP_SUPPORT
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    if (f_is_reminder_accept_by_default == 0xFF)
    {
        /*Default Behaviour*/
        f_is_reminder_accept_by_default = TRUE;

        ret_val = OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle);
        if (ret_val == OK)
        {
            if(SYSTEMCONFIG_GetBooleanValue(file_handle,
                    "CLIENT_DEFAULT_REMINDER_CONFIGURATION",
                    "CLIENT_ACCEPT_REMINDER_BY_DEFAULT",
                    (bool *)&f_is_reminder_accept_by_default)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_IsReminderAcceptByDefaultEnabled",
                            "#### Error #### unable to read CLIENT_DEFAULT_REMINDER_CONFIGURATION from the config file"));
            }
        }
    }
#endif /* FEATURE_OPEN_APP_SUPPORT */

    return (BOOLEAN)f_is_reminder_accept_by_default;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_IsConnectedBlockedChannelImplEnabled
 *  Description   : returns the CLIENT_CONNECTED_BLOCKED_CHANNEL_IMPL_ENABLED value
 *                  from client.cfg.
 *                  This flag specifies whether new blocked channel implementation for
 *                  multi-user profile is enabled for connected mode where QML will
 *                  notify the blocked channel list for active user profile to middleware.
 *                  Middleware will use this list to raise blocked event.
 *
 *  Parameters    : void
 *
 *  Changes       :
 *  Returns         : BOOLEAN
 *                      TRUE - If enabled
 *                      FALSE -If disabled
 ******************************************************************************/
BOOLEAN CLIENT_IsConnectedBlockedChannelImplEnabled (void)
{
    static bool is_connected_blk_channel_client_config_read  = FALSE;
    BOOLEAN is_enabled = FALSE;
#ifdef FEATURE_OPEN_APP_SUPPORT
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    if(is_connected_blk_channel_client_config_read == FALSE)
        {
            if (OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
            {
                if(SYSTEMCONFIG_GetBooleanValue(file_handle,
                        "CLIENT_CONNECTED_BLOCKED_CHANNEL_IMPL_CONFIG",
                        "CLIENT_CONNECTED_BLOCKED_CHANNEL_IMPL_ENABLED",
                        &is_enabled)
                        != SYSTEMCONFIG_STATUS_OK)
                {
                    is_enabled = FALSE;
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_IsConnectedBlockedChannelImplEnabled",
                                "#### Error #### unable to read CLIENT_CONNECTED_BLOCKED_CHANNEL_IMPL_ENABLED from the config file"));
                }
            }
            f_isConnectedBlockedChannelImplEnabled = is_enabled;
            is_connected_blk_channel_client_config_read = TRUE;
        }
#endif /* FEATURE_OPEN_APP_SUPPORT */
    return f_isConnectedBlockedChannelImplEnabled;
}

/******************************************************************************
 *  Function Name : CLIENT_GetBroadcasterNetworkIdList
 *  Description   : Get the broadcaster network id list.
 *                       Ex:- CLIENT_DEFAULT_BROADCASTER_NETWORK_ID_LIST {86, 85}.
 *
 *  Parameters    : _out_ USHORT **nw_ids, _out_ UBYTE *no_of_nw_ids
 *  Returns       : void.
******************************************************************************/
STATUS CLIENT_GetBroadcasterNetworkIdList(_out_ USHORT **nw_ids,
    _out_ UBYTE *no_of_nw_ids)
{

    STATUS status = ERROR;

#ifdef FEATURE_OPEN_APP_SUPPORT
    status = GetBroadcasterNetworkIdListFromClientcfg (CLIENT_CONFIG_FILE_NAME,nw_ids,no_of_nw_ids);
#endif /* FEATURE_OPEN_APP_SUPPORT */

     if (status != OK)
    {
#ifdef CLIENT_DEFAULT_BROADCASTER_NETWORK_ID_LIST
        /*The size of the network id list should be less than or equal to
           "MAX_NUM_NETWORK_IDS"(which is defined in core) */
        static USHORT client_nw_ids[] = CLIENT_DEFAULT_BROADCASTER_NETWORK_ID_LIST;

#elif defined CLIENT_DEFAULT_BROADCASTER_NETWORK_ID
        static USHORT client_nw_ids[] = { CLIENT_DEFAULT_BROADCASTER_NETWORK_ID };

#endif

#if (defined CLIENT_DEFAULT_BROADCASTER_NETWORK_ID_LIST || defined CLIENT_DEFAULT_BROADCASTER_NETWORK_ID)
         if ((no_of_nw_ids != NULL) && (nw_ids != NULL))
         {
             *no_of_nw_ids = NELEMENTS(client_nw_ids);
             *nw_ids = client_nw_ids;
             status = OK;
         }
#endif
     }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetTestNetworkId
 *  Description   : If the Test Network ID is defined then the box will lock for
 *                  the test network and the broadcaster network also.
 *
 *  Parameters    : test_network_id
 *                  The TEST NETWORK ID which box should LOCK
 *  Changes       :
 *  Returns       : STATUS
 *                  If client CLIENT_TEST_NETWORK_ID is define then
 *                  it returns status OK else ERROR
 ******************************************************************************/
STATUS CLIENT_GetTestNetworkId(USHORT *test_network_id)
{
    STATUS status = ERROR;
#ifdef FEATURE_OPEN_APP_SUPPORT
    status = GetTestNetworkIdFromClientcfg (CLIENT_CONFIG_FILE_NAME,test_network_id);
#endif /* FEATURE_OPEN_APP_SUPPORT */

#ifdef CLIENT_TEST_NETWORK_ID
     if (status != OK)
     {
         if (test_network_id != NULL)
         {
             *test_network_id = CLIENT_TEST_NETWORK_ID;
             status = OK;
         }
     }
#endif
    return status;
}

STATUS CLIENT_GetClientLnbConfigByIndex(_in_ USHORT client_index,
    _out_ LNB_CONFIG_EX *lnb_config)
{
    STATUS rc = ERROR;

#ifdef FEATURE_OPEN_APP_SUPPORT
    rc = GetLnbConfigDataFromClientcfg (CLIENT_CONFIG_FILE_NAME,client_index,lnb_config);
#endif /* FEATURE_OPEN_APP_SUPPORT */
    if (rc != OK)
    {
#ifdef CLIENT_DEFAULT_LNB_CONFIG_DATA_EX
        USHORT client_max_lnb_config_ex = 1;
        LNB_CONFIG_EX lnb_config_def_ex[] = { CLIENT_DEFAULT_LNB_CONFIG_DATA_EX };
#ifdef EPGE_NV_MAX_LNB_CONFIG
        client_max_lnb_config_ex = EPGE_NV_MAX_LNB_CONFIG;
#endif
        if ((lnb_config != NULL) && (client_index < client_max_lnb_config_ex))
        {
             *lnb_config = lnb_config_def_ex[client_index];
              rc = OK;
        }
#else
#ifdef CLIENT_DEFAULT_LNB_CONFIG_DATA
        USHORT client_max_lnb_config = 1;
        LNB_CONFIG lnb_config_def[] = { CLIENT_DEFAULT_LNB_CONFIG_DATA };

#ifdef EPGE_NV_MAX_LNB_CONFIG
        client_max_lnb_config = EPGE_NV_MAX_LNB_CONFIG;
#endif

        if ((lnb_config != NULL) && (client_index < client_max_lnb_config))
        {
            lnb_config->lo1                = lnb_config_def[client_index].lo1;
            lnb_config->lo2                = lnb_config_def[client_index].lo2;
            lnb_config->sw_point           = lnb_config_def[client_index].sw_point;
            lnb_config->invert             = lnb_config_def[client_index].invert;
            lnb_config->polarisation_mode  = lnb_config_def[client_index].polarisation_mode;
            lnb_config->lnb_22khz_tone = LNB_22KHZ_TONE_INVALID;
            rc = OK;
        }
#endif
#endif
    }
    return rc;
}

STATUS CLIENT_GetClientNetworkConfigByIndex(_in_ USHORT client_index,
    _out_ CLIENT_NETWORK_CONFIG *client_network_config)
{
    STATUS status = ERROR;

    if(client_network_config != NULL)
    {
        if(f_client_default_network_config_size == -1)
        {
            GetDefaultNetworkConfigData();
        }

        if (client_index < f_client_default_network_config_size)
        {
            *client_network_config = f_client_default_network_config[client_index];
            status = OK;
        }
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"CLIENT_GetClientNetworkConfigByIndex","#### Error #### Input param is NULL"));
    }

    return status;
}


static BOOLEAN FindClientNetwork(USHORT network_id, USHORT *found_net_index)
{
    BOOLEAN found = FALSE;
    USHORT client_index = 0;

    if(f_client_cfg_nb_netwok_info_points == -1)
    {
        GetNetworkInfoData();
    }

    for (client_index = 0; client_index < f_client_cfg_nb_netwok_info_points;
         client_index++)
    {
        if (f_client_network_info[client_index].network_id == network_id)
        {
            found = TRUE;
            *found_net_index = client_index;
        }
    }
    return found;
}

/******************************************************************************
 *  Function Name : CLIENT_GetNetworkConfigListSize
 *  Description   : Get the size of network Info.
 *  Returns       : Number of entries in network Info.
******************************************************************************/
USHORT CLIENT_GetNetworkConfigListSize(void)
{
    if(f_client_cfg_nb_netwok_info_points == -1)
    {
        GetNetworkInfoData();
    }
    return (USHORT)f_client_cfg_nb_netwok_info_points;
}

STATUS CLIENT_GetNetworkInfoConfig(CLIENT_NETWORK_INFO **info,
    USHORT *no_of_configs)
{
    STATUS status = ERROR;

    if ((NULL != info) && (NULL != no_of_configs))
    {
        if(f_client_cfg_nb_netwok_info_points == -1)
        {
            GetNetworkInfoData();
        }
        *no_of_configs = f_client_cfg_nb_netwok_info_points;
        *info = f_client_network_info;
        status = OK;
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"CLIENT_GetNetworkInfoConfig","#### Error #### Input param is NULL"));
    }

    return status;
}

STATUS CLIENT_GetClientNetworkInfo(_in_ USHORT network_id,
    _out_ CLIENT_NETWORK_INFO *info)
{
    STATUS status = ERROR;

    BOOLEAN found = FALSE;
    USHORT client_index = 0;
    USHORT dd_index = 0;
    USHORT front_end = CLIENT_EntryPointType();
    CLIENT_NETWORK_INFO *data = NULL;
    DELIVERY_DESC *dd = NULL;

    if(info != NULL)
    {
        if(f_client_cfg_nb_netwok_info_points == -1)
        {
            GetNetworkInfoData();
        }

        found = FindClientNetwork(network_id, &client_index);
        if (found == TRUE)
        {
            status = OK;
            data = &(f_client_network_info[client_index]);
            info->tuning_data = data->tuning_data;
            info->network_id = data->network_id;
            APIStrnCpy(info->network_name, data->network_name,
                       EPGE_NV_MAX_SATELLITE_NAME);
            info->num_transponder = data->num_transponder;
            /*Inspite of below implementation, keeping this assignment to not to force
               satellite projects to define client macro
             */
            info->ts_list = data->ts_list;

            for (dd_index = 0; dd_index < info->num_transponder; dd_index++)
            {
                dd = &(info->ts_list[dd_index].ts_delivery_descriptor);

                switch (front_end)
                {
                case SATELLITE_DELIVERY_TAG:
                    {
#ifdef CLIENT_SATELLITE_DELIVERY_DESC_LIST
                        SATELLITE_DELIVERY sat_delivery[] =
                            { CLIENT_SATELLITE_DELIVERY_DESC_LIST };

                        /*NOTE:
                           In DELIVERY_DESC union, satellite is the biggest(as of now) and by
                           default, memory will be allocated for that.Also defining delivery
                           desc seperately for satellite needs changes across many projects
                           in client.h. Hence returning OK by default for satellite here */
                        /*
                           dd->network.satellite.frequency = sat_delivery[dd_index].frequency;
                           dd->satellite.symbol_rate = sat_delivery[dd_index].symbol_rate;
                           dd->network.satellite.orbital_position= sat_delivery[dd_index].orbital_position;
                           dd->network.satellite.modulation = = sat_delivery[dd_index].modulation;
                           dd->network.satellite.FEC_inner = sat_delivery[dd_index].FEC_inner;
                           dd->network.satellite.west_east_flag = sat_delivery[dd_index].west_east_flag;
                           dd->network.satellite.polarisation = = sat_delivery[dd_index].polarisation;
                         */
#endif
                    }
                    break;
                case CABLE_DELIVERY_TAG:
                    {
#ifdef CLIENT_CABLE_DELIVERY_DESC_LIST
                        CABLE_DELIVERY cable_delivery[] =
                            { CLIENT_CABLE_DELIVERY_DESC_LIST };

                        dd->network.cable.frequency =
                            cable_delivery[dd_index].frequency;
                        dd->network.cable.symbol_rate =
                            cable_delivery[dd_index].symbol_rate;
                        dd->network.cable.modulation =
                            cable_delivery[dd_index].modulation;
                        dd->network.cable.FEC_inner =
                            cable_delivery[dd_index].FEC_inner;
                        dd->network.cable.FEC_outer =
                            cable_delivery[dd_index].FEC_outer;
#endif
                    }
                    break;
                case TERRESTRIAL_DELIVERY_TAG:
                    {
#ifdef CLIENT_TERRESTRIAL_DELIVERY_DESC_LIST
                        TERRESTRIAL_DELIVERY ter_delivery[] =
                            { CLIENT_TERRESTRIAL_DELIVERY_DESC_LIST };

                        dd->network.terrestrial.frequency =
                            ter_delivery[dd_index].frequency;
                        dd->network.terrestrial.bandwidth =
                            ter_delivery[dd_index].bandwidth;
                        dd->network.terrestrial.hierarchy_info =
                            ter_delivery[dd_index].hierarchy_info;
                        dd->network.terrestrial.code_rate_lo =
                            ter_delivery[dd_index].code_rate_lo;
                        dd->network.terrestrial.code_rate_hi =
                            ter_delivery[dd_index].code_rate_hi;
                        dd->network.terrestrial.constellation =
                            ter_delivery[dd_index].constellation;
                        dd->network.terrestrial.guard_interval =
                            ter_delivery[dd_index].guard_interval;
                        dd->network.terrestrial.transmission_mode =
                            ter_delivery[dd_index].transmission_mode;
                        dd->network.terrestrial.other_frequency_flag =
                            ter_delivery[dd_index].other_frequency_flag;
#endif
                    }
                    break;
                default:
                    break;
                }
            }
        }
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"CLIENT_GetClientNetworkInfo","#### Error #### Input param is NULL"));
    }

    return status;
}

/*******************************************************************************
*
*  Function Name : CLIENT_GetSatelliteName
*  Description   : Function to get Satellite name for the service with the given tuning data.
*
*  Parameters    : IN      DELIVERY_DESC tuning_data - Tuning data of the required satellite.
*                         OUT   UBYTE* satellite_name  -  Name of the required satellite.
*  Changes       :
*  Returns       : STATUS - returns OK if able to find the satellite with given tuning data in Client data,
*                                     else returns ERROR.
*
******************************************************************************/
STATUS CLIENT_GetSatelliteName(_in_ DELIVERY_DESC tuning_data,
    _out_ UBYTE *satellite_name)
{
    STATUS status = ERROR;

    NVRAM_LNB_CONFIG nv_lnb_config = {0};
    ULONG signal_freq = 0;
    ULONG lo1 = 0;
    ULONG lo2 = 0;
    USHORT network_index = 0;
    CLIENT_NETWORK_INFO network_info = {0};
    NVRAM_NETWORK_INFO nv_network_info = {0};
    NVRAM_NETWORK_CONFIG nv_network_config = {0};

    if (satellite_name != NULL)
    {
        if(f_client_cfg_nb_netwok_info_points == -1)
        {
            GetNetworkInfoData();
        }

        for (network_index = 0; network_index < f_client_cfg_nb_netwok_info_points; network_index++)
        {
            STORAGE_API_GetNetworkInfo(&nv_network_info, network_index);
            STORAGE_API_GetNetworkConfig(&nv_network_config, nv_network_info.index);

            if ((tuning_data.network.satellite.west_east_flag ==
                 nv_network_config.tuning_data.network.satellite.west_east_flag)
                && (tuning_data.network.satellite.orbital_position ==
                    nv_network_config.tuning_data.network.satellite.orbital_position))
            {
                signal_freq = ConvertBCD(tuning_data.network.satellite.frequency);

                /*Check which LNB is used to tune to the signal frequency & extract its network id*/
                if(STORAGE_API_GetLNBConfig(&nv_lnb_config,nv_network_info.index) == OK)
                {
                    /*Frequencies are of the form MHz and also Macros for Min & Max RF are in KHz,
                      So need to convert the frequencies to KHZ*/
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
                    lo1 = nv_lnb_config.lo1 * 1000;
                    lo2 = nv_lnb_config.lo2 * 1000;
#else
                    lo1 = nv_lnb_config.lnb.lo1 * 1000;
                    lo2 = nv_lnb_config.lnb.lo2 * 1000;
#endif /* FEATURE_EPGE_NVRAM_TLV_FORMAT */

                    if((APICheckForValidIF(lo1, (signal_freq * 10)) == OK) ||
                       ((lo1 != lo2) &&
                       (APICheckForValidIF(lo2, (signal_freq * 10)) == OK)))
                    {
                        CLIENT_GetClientNetworkInfo(nv_network_config.network_id,&network_info);
                        APIStrnCpy(satellite_name,network_info.network_name,
                                   EPGE_NV_MAX_SATELLITE_NAME);
                        status = OK;
                        break;
                    }
                }
            }
        }
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"CLIENT_GetSatelliteName","#### Error #### Input param is NULL"));
    }
    return status;
}

STATUS CLIENT_GetClientNetworkInfoByIndex(_in_ USHORT client_index,
    _out_ CLIENT_NETWORK_INFO *info)
{
    STATUS status = ERROR;

    CLIENT_NETWORK_INFO *data = NULL;

    if(info != NULL)
    {
        if(f_client_cfg_nb_netwok_info_points == -1)
        {
            GetNetworkInfoData();
        }
        if (client_index < f_client_cfg_nb_netwok_info_points)
        {
            data = &(f_client_network_info[client_index]);
            info->tuning_data = data->tuning_data;
            info->network_id = data->network_id;
            APIStrnCpy(info->network_name, data->network_name,
                       EPGE_NV_MAX_SATELLITE_NAME);
            info->num_transponder = data->num_transponder;
            info->ts_list = data->ts_list;
            status = OK;
        }
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"CLIENT_GetClientNetworkInfoByIndex","#### Error #### Input param is NULL"));
    }
    return status;
}

USHORT CLIENT_GetClientDiseqCModeByIndex(_in_ USHORT client_index,
    _out_ DISEQC_MODE *diseqc_mode)
{
    STATUS status = ERROR;
    LNB_CONFIG_EX lnb_config;
#ifdef FEATURE_OPEN_APP_SUPPORT
    status = GetLnbConfigDataFromClientcfg (CLIENT_CONFIG_FILE_NAME,client_index,&lnb_config);
    if(status == OK)
    {
        *diseqc_mode = lnb_config.diseqc_port_mapped;
    }
#endif
    if(status != OK)
    {
#ifdef CLIENT_DEFAULT_DISEQC_MODE
        USHORT client_max_network_info = 0;
        DISEQC_MODE def_diseqc_mode[] = CLIENT_DEFAULT_DISEQC_MODE;

#ifdef EPGE_NV_MAX_NETWORK_INFO
        client_max_network_info = EPGE_NV_MAX_NETWORK_INFO;
#endif

        if ((diseqc_mode != NULL) && (client_index < client_max_network_info))
        {
            *diseqc_mode = def_diseqc_mode[client_index];
            status = OK;
        }
#endif
    }
    return status;
}

/*******************************************************************************
*
*  Function Name : CLIENT_GetClientNetworkInfoByNetworkID
*  Description   : Function to get network Info by giving network ID.
*
*  Parameters    : IN      USHORT network_id - Network ID of the required satellite.
*                         OUT   CLIENT_NETWORK_INFO *info  -  Network Info.
*  Returns       : STATUS - returns OK if able to find the network Info of the given network ID passed,
*                                     else returns ERROR.
*
******************************************************************************/
STATUS CLIENT_GetClientNetworkInfoByNetworkID(_in_ USHORT network_id,
    _out_ CLIENT_NETWORK_INFO *info)
{
    STATUS status = ERROR;
    USHORT indx = 0U;

    if(info != NULL)
    {
        if(f_client_cfg_nb_netwok_info_points == -1)
        {
            GetNetworkInfoData();
        }

        for(indx = 0U; indx < f_client_cfg_nb_netwok_info_points; indx++)
        {
            if(f_client_network_info[indx].network_id == network_id)
            {
                info->tuning_data = f_client_network_info[indx].tuning_data;
                info->network_id = f_client_network_info[indx].network_id;
#ifdef ENABLE_SAFEC_LIB_SUPPORT
                strncpy_s(info->network_name,
                            EPGE_NV_MAX_SATELLITE_NAME,
                            (const char *)f_client_network_info[indx].network_name,
                            strnlen_s((const char *)f_client_network_info[indx].network_name, EPGE_NV_MAX_SATELLITE_NAME));
#else
                strncpy(info->network_name,
                            (const char *)f_client_network_info[indx].network_name,
                            EPGE_NV_MAX_SATELLITE_NAME);
#endif /*ENABLE_SAFEC_LIB_SUPPORT*/
                info->num_transponder = f_client_network_info[indx].num_transponder;
                info->ts_list = f_client_network_info[indx].ts_list;
                status = OK;
                break;
            }
        }
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"CLIENT_GetClientNetworkInfoByNetworkID","#### Error #### Input param is NULL"));
    }

    return status;
}

/*******************************************************************************
 *  Function Name : CLIENT_GetOCTConfigParam
 *  Description   : If OCT acquisition is enabled, it will give the OCT confi param
 *
 *  Parameters    : OOB_CONFIG_PARAM - an out parameter, to get the boolean values
 *                                     of the structure members
 *  Changes       :
 *  Returns       : STATUS  OK, if OCT enabled.  Else, ERROR.
 *
 ******************************************************************************/
STATUS CLIENT_GetOCTConfigParam(OOB_CONFIG_PARAM *oob_config_param)
{
    STATUS status = ERROR;

    if (oob_config_param != NULL)
    {
#ifdef CLIENT_OCT_CONFIG
        OOB_CONFIG_PARAM local_oob_config_param = CLIENT_OCT_CONFIG;

        memcpy(oob_config_param,
               &local_oob_config_param, sizeof(OOB_CONFIG_PARAM));

        status = OK;
#endif
    }
    return status;
}

LONG CLIENT_GetOtherNetworkServicesStorage(void)
{
    STATUS status = ERROR;
#ifdef FEATURE_OPEN_APP_SUPPORT
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t storage_type = 0U;
#endif

    if(f_client_cfg_ons_storage_type == -1)
    {
        f_client_cfg_ons_storage_type = OTHER_NETWORK_SERVICES_STORAGE_TYPE_NONE;
#ifdef FEATURE_OPEN_APP_SUPPORT
        /* Open the client.cfg file */
        if(OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
        {
            /* Read storage type */
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "CLIENT_OTHER_NETWORK_SCAN_STORAGE_TYPE",
                    "OTHER_NETWORK_SCAN_STORAGE_TYPE",
                    (uint32_t *)&storage_type)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetOtherNetworkServicesStorage()", " #### Error #### unable to read OTHER_NETWORK_SCAN_STORAGE_TYPE from the config file \n\n"));
            }
            else
            {
                f_client_cfg_ons_storage_type = storage_type;
                status = OK;
            }
        }
#endif

#ifdef OTHER_NETWORK_SERVICES_PERSISTENT_STORAGE
        if(status != OK)
        {
            switch (OTHER_NETWORK_SERVICES_PERSISTENT_STORAGE)
            {
            case ONS_IN_NVRAM:
                f_client_cfg_ons_storage_type = OTHER_NETWORK_SERVICES_STORAGE_TYPE_NVRAM;
                break;

            case ONS_IN_FLASH:
                f_client_cfg_ons_storage_type = OTHER_NETWORK_SERVICES_STORAGE_TYPE_FLASH;
                break;

            default:
                f_client_cfg_ons_storage_type = OTHER_NETWORK_SERVICES_STORAGE_TYPE_NONE;
                break;
            }
        }
#endif
    }

    return (LONG)f_client_cfg_ons_storage_type;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_DefaultBannerTimeoutSecs
 *  Description   : returns the default time out for banners in secs
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : USHORT
 *
 ******************************************************************************/
USHORT CLIENT_DefaultBannerTimeoutSecs(void)
{
    /* Default value to use if not defined, as EPG Engine requires this value */
    USHORT def_banner_timeout = 3;

#ifdef CLIENT_DEFAULT_BANNER_TIMEOUT_SECS
    def_banner_timeout = CLIENT_DEFAULT_BANNER_TIMEOUT_SECS;
#endif

    return def_banner_timeout;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_DefaultBookedProgramAlertTime
 *  Description   : returns the default booked program alert time
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : USHORT
 *
 ******************************************************************************/
USHORT CLIENT_DefaultBookedProgramAlertTime(void)
{
    /* Default value to use if not defined, as EPG Engine requires this value */
    USHORT def_booked_prog_alert_time = 300;

#ifdef CLIENT_DEFAULT_BOOKED_PROGRAM_ALERT_TIME
    def_booked_prog_alert_time = CLIENT_DEFAULT_BOOKED_PROGRAM_ALERT_TIME;
#endif

    return def_booked_prog_alert_time;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_DefaultAutoTuneOption
 *  Description   : returns the default auto tune option
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : UBYTE
 *
 ******************************************************************************/
UBYTE CLIENT_DefaultAutoTuneOption(void)
{
    /* Default value to use if not defined, as EPG Engine requires this value */
    UBYTE def_auto_tune_option = 0;

#ifdef CLIENT_DEFAULT_AUTO_TUNE_OPTION
    def_auto_tune_option = CLIENT_DEFAULT_AUTO_TUNE_OPTION;
#endif

    return def_auto_tune_option;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_DefaultNoSubtitlesOnSameAudioOption
 *  Description   : returns whether the default subtitle on same audio option is set
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : UBYTE
 *
 ******************************************************************************/
UBYTE CLIENT_DefaultNoSubtitlesOnSameAudioOption(void)
{
    /* Default value to use if not defined, as EPG Engine requires this value */
    UBYTE def_no_subtitles = FALSE;

#ifdef CLIENT_DEFAULT_NO_SUBTITLES_ON_SAME_AUDIO_OPTION
    def_no_subtitles = CLIENT_DEFAULT_NO_SUBTITLES_ON_SAME_AUDIO_OPTION;
#endif

    return def_no_subtitles;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_DefaultUrgentMailOn
 *  Description   : returns whether the default urgent mail is set on/off
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : UBYTE
 *
 ******************************************************************************/
UBYTE CLIENT_DefaultUrgentMailOn(void)
{
    /* Default value to use if not defined, as EPG Engine requires this value */
    UBYTE urgent_mail_on = FALSE;

#ifdef CLIENT_DEFAULT_URGENT_MAIL_ON
    urgent_mail_on = CLIENT_DEFAULT_URGENT_MAIL_ON;
#endif

    return urgent_mail_on;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_DefaultPercentageVolLevel
 *  Description   : returns the default percentage vol level
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : BYTE
 *
 ******************************************************************************/
BYTE CLIENT_DefaultPercentageVolLevel(void)
{
    /* Default value to use if not defined, as EPG Engine requires this value */
    uint32_t def_percentage_vol = 0U;

#ifdef FEATURE_OPEN_APP_SUPPORT
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
#endif

    if(f_client_cfg_default_percentage_volume_level == -1)
    {
#ifdef FEATURE_OPEN_APP_SUPPORT
        /* Open the client.cfg file */
        if(OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
        {
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "CLIENT_DEFAULT_AUDIO_CONFIGURATION",
                    "DEFAULT_PERCENTAGE_VOLUME_LEVEL",
                    (uint32_t *) &def_percentage_vol)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"CLIENT_DefaultPercentageVolLevel","#### Error #### unable to read DEFAULT_PERCENTAGE_VOLUME_LEVEL from the config file"));
                def_percentage_vol = 0U;
            }
        }
#endif
#ifdef CLIENT_DEFAULT_PERCENTAGE_VOLUME_LEVEL
        if(def_percentage_vol == 0U)
        {
            def_percentage_vol = CLIENT_DEFAULT_PERCENTAGE_VOLUME_LEVEL;
        }
#endif
        f_client_cfg_default_percentage_volume_level = (BYTE)def_percentage_vol;
    }
    return f_client_cfg_default_percentage_volume_level;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_getDefaultAudioPrefLang
 *  Description   : returns the default audio pref lang
 *
 *  Parameters    : audio_pref_lang
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CLIENT_getDefaultAudioPrefLang(ISO639 *audio_pref_lang)
{
    STATUS rc = ERROR;

#ifdef FEATURE_OPEN_APP_SUPPORT
    rc = GetDefaultAudioPrefLangFromClientConfig(audio_pref_lang);
#endif /* FEATURE_OPEN_APP_SUPPORT */

    if ((rc != OK) && (audio_pref_lang != NULL))
    {
        {
#ifdef CLIENT_DEFAULT_AUDIO_PREF1_LANG
            ISO639 audio_pref1_lang = { CLIENT_DEFAULT_AUDIO_PREF1_LANG };

            audio_pref_lang[0].lang[0] = audio_pref1_lang.lang[0];
            audio_pref_lang[0].lang[1] = audio_pref1_lang.lang[1];
            audio_pref_lang[0].lang[2] = audio_pref1_lang.lang[2];
#else
            audio_pref_lang[0].lang[0] = 0;
            audio_pref_lang[0].lang[1] = 0;
            audio_pref_lang[0].lang[2] = 0;
#endif
        }

        {
#ifdef CLIENT_DEFAULT_AUDIO_PREF2_LANG
            ISO639 audio_pref2_lang = { CLIENT_DEFAULT_AUDIO_PREF2_LANG };

            audio_pref_lang[1].lang[0] = audio_pref2_lang.lang[0];
            audio_pref_lang[1].lang[1] = audio_pref2_lang.lang[1];
            audio_pref_lang[1].lang[2] = audio_pref2_lang.lang[2];
#else
            audio_pref_lang[1].lang[0] = 0;
            audio_pref_lang[1].lang[1] = 0;
            audio_pref_lang[1].lang[2] = 0;
#endif
        }

        {
#ifdef CLIENT_DEFAULT_AUDIO_PREF3_LANG
            ISO639 audio_pref3_lang = { CLIENT_DEFAULT_AUDIO_PREF3_LANG };

            audio_pref_lang[2].lang[0] = audio_pref3_lang.lang[0];
            audio_pref_lang[2].lang[1] = audio_pref3_lang.lang[1];
            audio_pref_lang[2].lang[2] = audio_pref3_lang.lang[2];
#else
            audio_pref_lang[2].lang[0] = 0;
            audio_pref_lang[2].lang[1] = 0;
            audio_pref_lang[2].lang[2] = 0;
#endif
        }
        rc = OK;
    }
    return rc;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_getDefaultSubtitlePref1Lang
 *  Description   : returns the default subtitle language preference
 *
 *  Parameters    : subtitle_pref_lang
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CLIENT_getDefaultSubtitlePrefLang(ISO639 *subtitle_pref_lang)
{
    STATUS rc = ERROR;

#ifdef FEATURE_OPEN_APP_SUPPORT
    rc = GetDefaultSubtitlePrefLangFromClientConfig(subtitle_pref_lang);
#endif /* FEATURE_OPEN_APP_SUPPORT */

    if ((rc != OK) && (subtitle_pref_lang != NULL))
    {
        {
#ifdef CLIENT_DEFAULT_SUBTITLE_PREF1_LANG
            ISO639 subtitle_pref1_lang = { CLIENT_DEFAULT_SUBTITLE_PREF1_LANG };

            subtitle_pref_lang[0].lang[0] = subtitle_pref1_lang.lang[0];
            subtitle_pref_lang[0].lang[1] = subtitle_pref1_lang.lang[1];
            subtitle_pref_lang[0].lang[2] = subtitle_pref1_lang.lang[2];
#else
            subtitle_pref_lang[0].lang[0] = 0;
            subtitle_pref_lang[0].lang[1] = 0;
            subtitle_pref_lang[0].lang[2] = 0;
#endif
        }

        {
#ifdef CLIENT_DEFAULT_SUBTITLE_PREF2_LANG
            ISO639 subtitle_pref2_lang = { CLIENT_DEFAULT_SUBTITLE_PREF2_LANG };

            subtitle_pref_lang[1].lang[0] = subtitle_pref2_lang.lang[0];
            subtitle_pref_lang[1].lang[1] = subtitle_pref2_lang.lang[1];
            subtitle_pref_lang[1].lang[2] = subtitle_pref2_lang.lang[2];
#else
            subtitle_pref_lang[1].lang[0] = 0;
            subtitle_pref_lang[1].lang[1] = 0;
            subtitle_pref_lang[1].lang[2] = 0;
#endif
        }

        {
#ifdef CLIENT_DEFAULT_SUBTITLE_PREF3_LANG
            ISO639 subtitle_pref3_lang = { CLIENT_DEFAULT_SUBTITLE_PREF3_LANG };

            subtitle_pref_lang[2].lang[0] = subtitle_pref3_lang.lang[0];
            subtitle_pref_lang[2].lang[1] = subtitle_pref3_lang.lang[1];
            subtitle_pref_lang[2].lang[2] = subtitle_pref3_lang.lang[2];
#else
            subtitle_pref_lang[2].lang[0] = 0;
            subtitle_pref_lang[2].lang[1] = 0;
            subtitle_pref_lang[2].lang[2] = 0;
#endif
        }
        rc = OK;
    }
    return rc;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetSubtitleAtomicRenderingConfig
 *  Description   : returns the Subtitle Atomic Rendering Configuration
 *
 *  Parameters    : 'time_out' in system ticks - Timeout for atomic rendering
 *  Changes       :
 *  Returns       : Atomic rendering enable status
 *
 ******************************************************************************/
BOOLEAN CLIENT_GetSubtitleAtomicRenderingConfig(
    _out_ USHORT *time_out)
{
    BOOLEAN ret = FALSE;

#ifdef CLIENT_ENABLE_SUBTITLE_ATOMIC_RENDERING
    CLIENT_SUBTITLE_RENDERING_CONFG config = CLIENT_ENABLE_SUBTITLE_ATOMIC_RENDERING;
    ret = config.is_atomic_rendering;
    *time_out = config.time_out;
#endif

    return ret;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_DefaultAspectRatio
 *  Description   : returns the default TV Aspect ratio
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : TV_ASPECT_RATIOS
 *
 ******************************************************************************/
TV_ASPECT_RATIOS CLIENT_DefaultAspectRatio(void)
{
    TV_ASPECT_RATIOS def_aspect_ratio = TV_4_3;

#ifdef CLIENT_DEFAULT_ASPECT_RATIO
    def_aspect_ratio = CLIENT_DEFAULT_ASPECT_RATIO;
#endif

    return def_aspect_ratio;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_getDefaultBoxLang
 *  Description   : returns the default Box language
 *
 *  Parameters    : def_box_lang
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CLIENT_getDefaultBoxLang(ISO639 *def_box_lang)
{
    STATUS rc = ERROR;

#ifdef CLIENT_DEFAULT_BOX_LANG
    ISO639 def_lang = { CLIENT_DEFAULT_BOX_LANG };

    def_box_lang->lang[0] = def_lang.lang[0];
    def_box_lang->lang[1] = def_lang.lang[1];
    def_box_lang->lang[2] = def_lang.lang[2];

    rc = OK;
#endif

    return rc;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetDefaultCustomOSDSettings
 *  Description   : Return the project defined default language. If project has
 *                  not defined then "eng" will be returned
 *  Example macro defination : #define CLIENT_DEFAULT_CUSTOM_OSD_LANG  {'e','n','g' }
 *
 *  Parameters    : ISO639* def_lang
 *  Changes       :
 *  Returns       : OK
 *
 ******************************************************************************/
STATUS CLIENT_GetDefaultCustomOSDSettings(_out_ ISO639 *default_lang)
{
    STATUS rc = ERROR;
    if (default_lang != NULL)
    {
#ifdef CLIENT_DEFAULT_CUSTOM_OSD_LANG
        ISO639 lang = { CLIENT_DEFAULT_CUSTOM_OSD_LANG };
        *default_lang = lang;
#else
        ISO639 lang = { "eng" };
        *default_lang = lang;
#endif
        rc = OK;
    }
    return rc;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetDefaultEPGPrefLang
 *  Description   : Return the project defined default secondary epg language. If project has
 *                  not defined then "eng" will be returned. Its defined for Videocon.
 *  Example macro defination : #define CLIENT_DEFAULT_SECONDARY_EPG_LANG  {'h','i','n' }
 *
 *  Parameters    : _out_ ISO639* def_lang - where client defined epg lang is copied
 *                  : _in_out_ UBYTE* no_of_pref_lang - where number of client preference epg lang is copied
 *  Changes       :
 *  Returns       : OK
 *
 ******************************************************************************/
STATUS CLIENT_GetDefaultEPGPrefLang(_out_ ISO639 *default_epg_pref_lang, _in_out_ UBYTE* no_of_pref_lang)
{
    STATUS rc = ERROR;
#ifdef CLIENT_DEFAULT_EPG_PREF_LANG
    UBYTE no_of_client_pref_lang = 0;
    UBYTE count = 0;

    if (default_epg_pref_lang != NULL && no_of_pref_lang != NULL)
    {
        ISO639 client_def_pref_lang[] = { CLIENT_DEFAULT_EPG_PREF_LANG };

    no_of_client_pref_lang = sizeof(client_def_pref_lang)/sizeof(ISO639);

    if (*no_of_pref_lang > no_of_client_pref_lang )
    {
        *no_of_pref_lang = no_of_client_pref_lang;
    }

        for ( count = 0; count < *no_of_pref_lang; count++ )
        {
            default_epg_pref_lang[count] =client_def_pref_lang[count];
        }

        rc = OK;
    }
#endif
    return rc;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_getDefaultLnbConfig
 *  Description   : returns the default LNB Configuration settings
 *
 *  Parameters    : lnb_config
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CLIENT_getDefaultLnbConfig(LNB_CONFIG *lnb_config)
{
    STATUS rc = ERROR;

#ifdef CLIENT_DEFAULT_LNB_CONFIG
    LNB_CONFIG lnb_config_def = CLIENT_DEFAULT_LNB_CONFIG;

    lnb_config->invert = lnb_config_def.invert;
    lnb_config->lo1 = lnb_config_def.lo1;
    lnb_config->lo2 = lnb_config_def.lo2;
    lnb_config->polarisation_mode = lnb_config_def.polarisation_mode;
    lnb_config->sw_point = lnb_config_def.sw_point;

    rc = OK;
#endif

    return rc;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_DefaultUHFChannel
 *  Description   : returns the default UHF Channel
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : UBYTE
 *
 ******************************************************************************/
UBYTE CLIENT_DefaultUHFChannel(void)
{
    UBYTE uhf_channel = 0;
#ifdef CLIENT_DEF_UHF_CHAN
    uhf_channel = CLIENT_DEF_UHF_CHAN;
#endif
    return uhf_channel;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_DefaultUHFBandPlan
 *  Description   : returns the default LNB Configuration settings
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : CHANNEL_MODE
 *
 ******************************************************************************/
CHANNEL_MODE CLIENT_DefaultUHFBandPlan(void)
{
    CHANNEL_MODE uhf_band_plan = CHI_UHF;

#ifdef CLIENT_UHF_BAND_PLAN
    uhf_band_plan = CLIENT_UHF_BAND_PLAN;
#endif

    return uhf_band_plan;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_DefaultLineStd()
 *  Description   : returns the default Line Standard(For PAL=dls_625_line,
 *                  for NTSC Based system=dls_525_line)
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : DEF_LINE_STD
 *
 ******************************************************************************/
DEF_LINE_STD CLIENT_DefaultLineStd(void)
{
    DEF_LINE_STD def_standard = dls_625_line;

#ifdef LINE_STANDARD_525
    def_standard = dls_525_line;
#endif

    return def_standard;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_DefaultVideoStandardType()
 *  Description   :
 *
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : VIDEO_STANDARDS
 *
 ******************************************************************************/
VIDEO_STANDARDS CLIENT_DefaultVideoStandardType(void)
{

    VIDEO_STANDARDS video_standard_type = CS_PAL_I;

#ifdef LINE_STANDARD_525
    video_standard_type = CS_NTSC_M;
#endif

#ifdef CLIENT_VIDEO_STANDARD_TYPE
    video_standard_type = CLIENT_VIDEO_STANDARD_TYPE;
#endif

    return video_standard_type;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetTeletextDefaultTransparencyLevel
 *  Description   : Returns the default teletext transparency level.
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : ULONG
 *
 ******************************************************************************/
ULONG CLIENT_GetTeletextDefaultTransparencyLevel(void)
{
    ULONG transparency_level = 0xFF;

#ifdef CLIENT_TELETEXT_DEFAULT_TRANSPARENCY_LEVEL
    transparency_level = CLIENT_TELETEXT_DEFAULT_TRANSPARENCY_LEVEL;
#endif

    return transparency_level;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetDeletionMode
 *  Description   : returns the deletion mode from the #define specified.

 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : LONG
 *
 ******************************************************************************/
LONG CLIENT_GetDeletionMode(void)
{
    LONG mode = 1;

#ifdef CLIENT_DEFAULT_DELETION_MODE
    mode = CLIENT_DEFAULT_DELETION_MODE;
#endif

    return mode;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetReviewBufferDuration
 *  Description   : returns the rb file duration from the #define specified.

 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : LONG
 *
 ******************************************************************************/
LONG CLIENT_GetReviewBufferDuration(void)
{
    LONG bit_rate = 1800000;

#ifdef CLIENT_DEFAULT_RB_DURATION
    bit_rate = CLIENT_DEFAULT_RB_DURATION;
#endif

    return bit_rate;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetStartRecordGuardTime
 *  Description   : returns the start record guard from the #define specified.

 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : LONG
 *
 ******************************************************************************/
LONG CLIENT_GetStartRecordGuardTime(void)
{
    LONG guard_time = 120;

#ifdef CLIENT_DEFAULT_RECORD_START_TIME
    guard_time = CLIENT_DEFAULT_RECORD_START_TIME;
#endif

    return guard_time;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetEndRecordGuardTime
 *  Description   : returns the end guard time from the #define specified.

 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : LONG
 *
 ******************************************************************************/
LONG CLIENT_GetEndRecordGuardTime(void)
{
    LONG guard_time = 300;

#ifdef CLIENT_DEFAULT_RECORD_END_TIME
    guard_time = CLIENT_DEFAULT_RECORD_END_TIME;
#endif

    return guard_time;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetRBStartTime
 *  Description   : returns the RB start time from the #define specified.

 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : USHORT
 *
 ******************************************************************************/
USHORT CLIENT_GetRBStartTime(void)
{
    USHORT start_time = 10;

#ifdef CLIENT_DEFAULT_RB_START_TIME
    start_time = CLIENT_DEFAULT_RB_START_TIME;
#endif

    return start_time;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetRecordAllowedLatency
 *  Description   : returns the Record allowed latency from #define specified.
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : USHORT
 *
 ******************************************************************************/
LONG CLIENT_GetRecordAllowedLatency(void)
{
    LONG latency_time = 120 * 1000;

#ifdef CLIENT_DEFAULT_RECORD_ALLOWED_LATENCY
    latency_time = CLIENT_DEFAULT_RECORD_ALLOWED_LATENCY;
#endif

    return latency_time;
}

USHORT CLIENT_GetTunerConflictTimeout(void)
{
    USHORT timeout = 60;

#ifdef CLIENT_DEFAULT_TUNER_CONFLICT_TIMEOUT
    timeout = CLIENT_DEFAULT_TUNER_CONFLICT_TIMEOUT;
#endif

    return timeout;
}

USHORT CLIENT_GetDiskConflictManualModeTimeout(void)
{
    USHORT timeout = 180;

#ifdef CLIENT_DEFAULT_DISK_CONFLICT_MANUAL_MODE_TIMEOUT
    timeout = CLIENT_DEFAULT_DISK_CONFLICT_MANUAL_MODE_TIMEOUT;
#endif

    return timeout;
}

USHORT CLIENT_GetDiskConflictWarningModeTimeout(void)
{
    USHORT timeout = 60;

#ifdef CLIENT_DEFAULT_DISK_CONFLICT_WARNING_MODE_TIMEOUT
    timeout = CLIENT_DEFAULT_DISK_CONFLICT_WARNING_MODE_TIMEOUT;
#endif

    return timeout;
}

UBYTE *CLIENT_GetDefaultEpgBuffer(void)
{
#ifdef CLIENT_DEFAULT_EPG_BUFFER
    static UBYTE default_epg_buffer[] = CLIENT_DEFAULT_EPG_BUFFER;
#else
    static UBYTE default_epg_buffer[20] = { 0 };
#endif

    return default_epg_buffer;
}

VIDEO_STOP_MODES CLIENT_GetVideoStopMode(void)
{

    VIDEO_STOP_MODES video_stop_mode = FZ_FRAME;

#ifdef CLIENT_VIDEO_STOP_MODE
    video_stop_mode = CLIENT_VIDEO_STOP_MODE;
#endif

    return video_stop_mode;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_IsAudioTypePrefOverLanguage
 *  Description   : returns TRUE if the default Audio preference
 *                  is Type
 *  Parameters    : none
 *  Changes       :
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
BOOLEAN CLIENT_IsAudioTypePrefOverLanguage(void)
{
    BOOLEAN audio_pref = FALSE;

#ifdef CLIENT_DEFAULT_AUDIO_PREFERENCE_BY_TYPE
    audio_pref = CLIENT_DEFAULT_AUDIO_PREFERENCE_BY_TYPE;
#endif

    return audio_pref;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetSatelliteTuningMode
 *  Description   : returns
 *          ENABLE_SAT_GENERIC_TUNING_WITHOUT_LNB - For projects that don�t use LNB, but have Sat_Generic Tuning
 *          ENABLE_SAT_GENERIC_TUNING_WITH_LNB - For projects that use LNB and have Sat_Generic Tuning
 *          DISABLE_SAT_GENERIC_TUNING - To disable Sat_Generic Tuning. This will be the default case
 *  Parameters    : none
 *  Changes       :
 *  Returns       : SAT_GENERIC_TUNING_MODE
 *
 ******************************************************************************/
SAT_GENERIC_TUNING_MODE CLIENT_GetSatelliteTuningMode(void)
{
    SAT_GENERIC_TUNING_MODE tuning_mode = DISABLE_SAT_GENERIC_TUNING;

#ifdef CLIENT_SATELLITE_TUNING_MODE
    tuning_mode = CLIENT_SATELLITE_TUNING_MODE;
#endif

    return tuning_mode;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetDefaultSiLanguagePref
 *  Description   : returns {'0', '0', '0'} if the preferred SI language
 *                  is Enabled
 *  Parameters    : none
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CLIENT_GetDefaultSiLanguagePref(_out_ ISO639 *arg_default_si_lang)
{
    STATUS rc = ERROR;

#ifdef CLIENT_DEFAULT_SI_LANGUAGE_PREFERENCE

    ISO639 local_arg_default_si_lang = { CLIENT_DEFAULT_SI_LANG_DATA };

    (*arg_default_si_lang).lang[0] = local_arg_default_si_lang.lang[0];
    (*arg_default_si_lang).lang[1] = local_arg_default_si_lang.lang[1];
    (*arg_default_si_lang).lang[2] = local_arg_default_si_lang.lang[2];

    rc = OK;
#else

    (*arg_default_si_lang).lang[0] = 'e';
    (*arg_default_si_lang).lang[1] = 'n';
    (*arg_default_si_lang).lang[2] = 'g';

#endif /* CLIENT_DEFAULT_SI_LANGUAGE_PREFERENCE */

    return rc;
}

void* CLIENT_GetBissWord(USHORT biss_word_index)
{
    BISS_CONFIG *biss_words = NULL;

#if defined CLIENT_BISS_SUPPORT && defined CLIENT_BISS_SESSION_WORDS
    static BISS_CONFIG bissSessionWords[EPGE_NV_MAX_BISS_WORDS] =
        { CLIENT_BISS_SESSION_WORDS };

    if (biss_word_index < EPGE_NV_MAX_BISS_WORDS)
    {
        biss_words = &bissSessionWords[biss_word_index];
    }
#endif

    return (void*)biss_words;
}
/*******************************************************************************
 *
 *  Function Name  : CLIENT_IsFirstTimeInstallationNeeded
 *  Description    : returns CLIENT_IS_FIRST_TIME_INSTALLATION_REQUIRED value from client.h. Default value is TRUE.
 *
 *  Parameters     :
 *  Changes        :
 *  Returns        : TRUE /FALSE
 *
 ******************************************************************************/

BOOLEAN CLIENT_IsFirstTimeInstallationNeeded(void)
{
    BOOLEAN fti_needed = TRUE;
#ifdef CLIENT_IS_FIRST_TIME_INSTALLATION_REQUIRED
    fti_needed = CLIENT_IS_FIRST_TIME_INSTALLATION_REQUIRED;
#endif
    return fti_needed;
}

/*******************************************************************************
 *
 *  Function Name  : CLIENT_Multi_Digital_Audio_Ports_Supported
 *  Description    : returns the DOLBY_DIGITAL and Audio Control Settings on
 *              multiple digital audio ports supported or not
 *
 *  Parameters     :
 *  Changes        :
 *  Returns        : TRUE /FALSE
 *
 ******************************************************************************/
BOOLEAN CLIENT_Multi_Digital_Audio_Ports_Supported(void)
{
    BOOLEAN enable = FALSE;

#ifdef CLIENT_MULTI_DIGITAL_AUDIO_PORTS_SUPPORTED
    enable = CLIENT_MULTI_DIGITAL_AUDIO_PORTS_SUPPORTED;
#endif

    return enable;
}

/* This Function is used to get the audio delay from CLIENT.h */
UBYTE CLIENT_GetIEC958AudioDelay(void)
{
    UBYTE audio_delay = 0;

#ifdef CLIENT_GET_AUDIO_DELAY
    audio_delay = CLIENT_GET_AUDIO_DELAY;
#endif

    return audio_delay;
}

UBYTE CLIENT_GetHDMIAudioDelay(void)
{
    UBYTE audio_delay = 0;

#ifdef CLIENT_DEFAULT_HDMI_AUDIO_DELAY
    audio_delay = CLIENT_DEFAULT_HDMI_AUDIO_DELAY;
#endif

    return audio_delay;
}

void CLIENT_IsSubtitleEnabledStatus(BOOLEAN *subtitle)
{
    *subtitle = TRUE;

#ifdef CLIENT_DVB_SUBTITLE_ENABLED
    *subtitle = CLIENT_DVB_SUBTITLE_ENABLED;
#endif
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetDefaultIRUnitProtocol
 *  Description   : Updates the default IR Unitprotocol from the client.h file
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : UBYTE (the default protocol value)
 *
 ******************************************************************************/
UBYTE CLIENT_GetDefaultIRUnitProtocol(void)
{
    UBYTE ir_unit_protocol = DEFAULT_IRUNIT_PROTOCOL;

#ifdef CLIENT_DEFAULT_IRUNIT_PROTOCOL
    ir_unit_protocol = CLIENT_DEFAULT_IRUNIT_PROTOCOL;
#endif

    return ir_unit_protocol;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_getDefaultCALanguage
 *  Description   : returns the default CA language
 *
 *  Parameters    : CA_ISO639 language id
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CLIENT_getDefaultCALanguage(ISO639 *ca_lang)
{
#ifdef CLIENT_DEFAULT_CA_LANG
    ISO639 def_calang = { CLIENT_DEFAULT_CA_LANG };

    ca_lang->lang[0] = def_calang.lang[0];
    ca_lang->lang[1] = def_calang.lang[1];
    ca_lang->lang[2] = def_calang.lang[2];
#else
    ca_lang->lang[0] = 'e';
    ca_lang->lang[1] = 'n';
    ca_lang->lang[2] = 'g';
#endif                          /*CLIENT_DEFAULT_CA_LANG */

    return OK;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_IsMultipleGoForSubtitleEnabled
 *  Description   : Returns whether need to enable/disable the multiple graphic
 *                  object for subtitile option in core or not
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : BOOLEAN enable/disable
 *
 ******************************************************************************/
BOOLEAN CLIENT_IsMultipleGoForSubtitleEnabled(void)
{
    BOOLEAN enable_status = FALSE;

#ifdef CLIENT_ENABLE_MULTIPLE_GO_FOR_SUBTITLE
    enable_status = CLIENT_ENABLE_MULTIPLE_GO_FOR_SUBTITLE;
#endif

    return enable_status;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_IsIPConfigSupportEnabled
 *  Description   : returns TRUE if the IP Config support is enabled
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : TRUE
 *                  FALSE
 *
 ******************************************************************************/
BOOLEAN CLIENT_IsIPConfigSupportEnabled(void)
{
    BOOLEAN enable = FALSE;

#ifdef CLIENT_IP_CONFIG_SUPPORT
    enable = CLIENT_IP_CONFIG_SUPPORT;
#endif

    return enable;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_DefaultIPConfiguration
 *  Description   : returns the Default IP Configuration
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : OK
 *                  ERROR
 *
 ******************************************************************************/
STATUS CLIENT_DefaultIPConfig(CLIENT_IPCONFIG_CONTROL *ip_config)
{
    STATUS status = ERROR;

#ifdef CLIENT_IP_CONFIG
    if (ip_config != NULL)
    {
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
        CLIENT_IPCONFIG_CONTROL ip_config_def[MAX_NUM_COEXISTING_INTERFACES] = CLIENT_IP_CONFIG;
        memcpy(ip_config, &ip_config_def, (sizeof(CLIENT_IPCONFIG_CONTROL) *MAX_NUM_COEXISTING_INTERFACES) );
#else
        CLIENT_IPCONFIG_CONTROL ip_config_def[EPGE_NV_IP_CONFIG] = CLIENT_IP_CONFIG;
        memcpy(ip_config, &ip_config_def, (sizeof(CLIENT_IPCONFIG_CONTROL) *EPGE_NV_IP_CONFIG) );
#endif
        status = OK;
    }
#endif

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetReturnpathDetails
 *  Description   :     This function gives the return path configuration.
 *
 *  Parameters    : _OUT_ RETURN_PATH_CFG_STRUCT
 *  Changes       :
 *  Returns       : OK
 *                  ERROR
 *
 ******************************************************************************/
STATUS CLIENT_GetReturnpathDetails(RETURN_PATH_CFG_STRUCT *cfg)
{
    #ifdef CLIENT_RETURN_PATH_DETAILS
        RETURN_PATH_CFG_STRUCT  return_path_cfg = CLIENT_RETURN_PATH_DETAILS;
        if(cfg != NULL)
        {
            memcpy(cfg , &return_path_cfg, sizeof(RETURN_PATH_CFG_STRUCT));
        }
    #else
        RETURN_PATH_CFG_STRUCT return_path_cfg = {RPATH_MASK_INT_PSTN, /*configure the Internal PSTN Modem interface */
                                                    "12",         /* dialing number */
                                                    4,          /* number of retries when modem fails to connect */
                                                    5,          /* delay between redial attempts (secs) */
                                                    0,          /* modem link inactivity timeout (secs) */
                                                    0,          /*access mode*/
                                                    0,          /* kbits/sec */
                                                    CS_NONE,     /*Cable standard*/
                                                    0,          /*fdc frequency*/
                                                    CFR_UNKNOWN, /*symbol rate*/
                                                    0,             /*baud rate*/
                                                    {"user","password"}};/* logon username and password */
        if(cfg != NULL)
        {
            memcpy(cfg , &return_path_cfg, sizeof(RETURN_PATH_CFG_STRUCT));
        }
    #endif

    return OK;
}

STATUS CLIENT_GetReturnpathAvailabilityDetails(RETURN_PATH_CFG_STRUCT *cfg)
{
    #ifdef CLIENT_RETURN_PATH_DETAILS
        RETURN_PATH_CFG_STRUCT  return_path_cfg = CLIENT_RETURN_PATH_DETAILS;
        if(cfg != NULL)
        {
            memcpy(cfg , &return_path_cfg, sizeof(RETURN_PATH_CFG_STRUCT));
        }
     #endif

    return OK;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetDefaultTtxtSubtitleTransparency
 *  Description   : Returns the default transparency level for the
 *                  teletext subtitle
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : ULONG Transparency level
 *
 ******************************************************************************/
ULONG CLIENT_GetDefaultTtxtSubtitleTransparency(void)
{
    /* Transperancy for teletext subtitle background.
     * Valid rage 0-255 and Default is 128 ie., 50%
     */
    ULONG trans_level = DEFAULT_TXT_SUB_BG_TRANSPARENCY;

#ifdef CLIENT_DEFAULT_TTXT_SUBTITLE_TRANS_LEVEL
    trans_level = CLIENT_DEFAULT_TTXT_SUBTITLE_TRANS_LEVEL;
#endif

    return trans_level;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_IsUpdateAudioControlSettingsRequired
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : TRUE
 *                  FALSE
 *
 ******************************************************************************/
BOOLEAN CLIENT_IsUpdateAudioControlSettingsRequired(void)
{
    BOOLEAN update_required = FALSE;

#ifdef CLIENT_UPDATE_NVRAM_AUDIOCONTROL_SETTINGS
    update_required = CLIENT_UPDATE_NVRAM_AUDIOCONTROL_SETTINGS;
#endif

    return update_required;
}

STATUS CLIENT_getPPVPasswordStatus(_out_ UBYTE *PPV_password_on)
{
    STATUS status = ERROR;
#ifdef CLIENT_GET_PPV_PASSWORD_STATUS
    *PPV_password_on = CLIENT_GET_PPV_PASSWORD_STATUS;
    status = OK;
#else
    *PPV_password_on = 0;
#endif
    return status;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetDefaultPinStatus
 *  Description   : To get the default pin status of each use case.
 *                         This need to be defined by EPG.
 *
 *  Parameters    : _out_ UBYTE *default_pin_status: mask value of each pin status for
 *                          each use case.
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CLIENT_GetDefaultPinStatus(_out_ UBYTE *default_pin_status)
{
    STATUS status = OK;

#ifdef CLIENT_DEFAULT_PIN_STATUS
    *default_pin_status = CLIENT_DEFAULT_PIN_STATUS;
#else
    *default_pin_status = 0xFF;
#endif

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_IsNDSCasWhiteListEnabled
 *  Description   : To get the NDS CAS White List Enabled status from client.cfg.
 *                         This is needed by casm to enable NDS white Listed CAS.
 *
 *  Parameters      : None
 *  Returns         : BOOLEAN
 *                  TRUE  If NDS CAS White List is enabled.
 *                  FALSE If NDS CAS White List is disabled.
 *
 ******************************************************************************/
BOOLEAN CLIENT_IsNDSCasWhiteListEnabled(void)
{
    static BOOLEAN is_nds_cas_white_list_enabled = FALSE;
    STATUS ret_val = NOT_OK;
    static bool is_client_config_read  = FALSE;
#ifdef FEATURE_OPEN_APP_SUPPORT
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
#endif

    if(is_client_config_read == FALSE)
    {
#ifdef FEATURE_OPEN_APP_SUPPORT
        ret_val = OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle);
        if (ret_val == OK)
        {
            if(SYSTEMCONFIG_GetBooleanValue(file_handle,
                    "CLIENT_NDS_CAM_SUPPORT",
                    "CLIENT_NDS_CAS_WHITE_LIST_ENABLED",
                    &is_nds_cas_white_list_enabled)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_IsNDSCasWhiteListEnabled",
                            "#### Error #### unable to read CLIENT_NDS_CAS_WHITE_LIST_ENABLED from the config file"));
                is_nds_cas_white_list_enabled = FALSE;/* If Status read is failed, reseting is_nds_cas_whitelist_enabled to FALSE*/
            }
        }
#else
#ifdef CLIENT_NDS_CAS_WHITE_LIST_ENABLED
        is_nds_cas_white_list_enabled = CLIENT_NDS_CAS_WHITE_LIST_ENABLED;
#endif /*CLIENT_NDS_CAS_WHITE_LIST_ENABLED*/
#endif /*FEATURE_OPEN_APP_SUPPORT*/
        is_client_config_read = TRUE;
    }
    return is_nds_cas_white_list_enabled;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetNDSCasWhiteList
 *  Description   : To get the NDS CAS White List IDS.
 *                  This is needed by casm to enable NDS white Listed CAM.
 *
 *  Parameters      : _out_ USHORT *nds_cas_white_list - NDS CAS white list array.
 *                  : _in_out USHORT* size - Size of the white list array.
 *                                         - Size of the Update list.
 *  Returns       : STATUS - OK- If NDS CAS White List is present.
 *                           Error- If NDS CAS White List is not present.
 *
 ******************************************************************************/
STATUS CLIENT_GetNDSCasWhiteList(_out_ USHORT *nds_cas_white_list,
                                    _in_out_ USHORT* size)
{
    STATUS status = OK;
    USHORT list_index = 0U;

    if((nds_cas_white_list && size) && (*size > 0))
    {
#if defined(FEATURE_OPEN_APP_SUPPORT) || defined(CLIENT_NDS_CAS_WHITE_LIST)
        if(f_client_cfg_max_nds_cas_id_white_list_size == -1)
        {
#ifdef FEATURE_OPEN_APP_SUPPORT
            status = GetNDSCasWhiteList();
#else
            f_client_cfg_max_nds_cas_id_white_list_size = sizeof(f_client_cfg_nds_cas_id_white_list)/ sizeof(USHORT);
#endif
        }
        /* if read from config file is successful then updtae the list and return the cas id list */
        if(status == OK)
        {
            if ((f_client_cfg_max_nds_cas_id_white_list_size > 0) && (*size >= f_client_cfg_max_nds_cas_id_white_list_size ))
            {
                for(list_index = 0U; list_index < f_client_cfg_max_nds_cas_id_white_list_size; list_index++)
                {
                    nds_cas_white_list[list_index] = f_client_cfg_nds_cas_id_white_list[list_index];
                }
                *size = (USHORT)f_client_cfg_max_nds_cas_id_white_list_size;
            }
            else
            {
                *size = 0U;
                status = ERROR;
            }
        };
#endif /*defined(FEATURE_OPEN_APP_SUPPORT) || defined(CLIENT_NDS_CAS_WHITE_LIST)*/
    }

    return status;
}

BOOLEAN CLIENT_NdsCardRequiredForCam(void)
{
    static BOOLEAN card_required = TRUE;
    STATUS ret_val = NOT_OK;
#ifdef FEATURE_OPEN_APP_SUPPORT
    static bool is_client_config_read  = FALSE;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    if(is_client_config_read == FALSE)
    {
        if (OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
        {
            if(SYSTEMCONFIG_GetBooleanValue(file_handle,
                    "CLIENT_NDS_CAM_SUPPORT",
                    "CLIENT_NDS_CARD_REQUIRED_FOR_CAM",
                    &card_required)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_NdsCardRequiredForCam",
                            "#### Error #### unable to read CLIENT_NDS_CARD_REQUIRED_FOR_CAM from the config file"));
            }
            else
            {
                ret_val = OK;
            }
        }
        is_client_config_read = TRUE;
    }
#endif /* FEATURE_OPEN_APP_SUPPORT */

#ifdef CLIENT_NDS_CARD_REQUIRED_FOR_CAM
    if(ret_val != OK)
    {
        card_required = CLIENT_NDS_CARD_REQUIRED_FOR_CAM;
    }
#endif /*CLIENT_NDS_CARD_REQUIRED_FOR_CAM*/
    return card_required;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetDefaultPPVExpirationDuration
 *  Description   : returns the Expiration date of PPV Event in Hours.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : ULONG expiration_date(Hours)
 *
 ******************************************************************************/
ULONG CLIENT_GetDefaultPPVExpirationDuration(void)
{
    ULONG expiration_date = 72; /* Three Days */

#ifdef CLIENT_Default_PPV_EXPIRATION_DURATION
    expiration_date = CLIENT_Default_PPV_EXPIRATION_DURATION;
#endif

    return expiration_date;
}

UBYTE CLIENT_GetDefaultIEC958OutputPref(void)
{
    UBYTE audiooutputpref = DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF;

#ifdef CLIENT_DEFAULT_IEC958_OUTPUT_PREF
    audiooutputpref = CLIENT_DEFAULT_IEC958_OUTPUT_PREF;
#endif

    return audiooutputpref;
}

UBYTE CLIENT_GetDefaultHDMIOutputPref(void)
{
    UBYTE audiooutputpref = DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF;

#ifdef CLIENT_DEFAULT_HDMI_OUTPUT_PREF
    audiooutputpref = CLIENT_DEFAULT_HDMI_OUTPUT_PREF;
#endif

    return audiooutputpref;
}

UBYTE CLIENT_GetDefaultDolbydigitalEnableStatus()
{
    UBYTE enablestatus = DD_NOT_PREFERRED;

#ifdef CLIENT_DEFAULT_DOLBYDIGITAL_ENABLE_STATUS
    enablestatus = CLIENT_DEFAULT_DOLBYDIGITAL_ENABLE_STATUS;
#endif

    return enablestatus;
}

UBYTE CLIENT_GetDefaultDolbydigitalOutputmode(void)
{
    UBYTE opmode = 0;

#ifdef CLIENT_DEFAULT_DOLBYDIGITAL_OPMODE
    opmode = CLIENT_DEFAULT_DOLBYDIGITAL_OPMODE;
#endif

    return opmode;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetUserPropertyList
 *  Description   : This function reads the user profile info from client configuration and
 *                  returns number of user property and user profile info
 *
 *  Parameters    : _in_out_ UBYTE* num_user_property - number of property
                    _in_out_ void ** user_profile - profile info
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
STATUS CLIENT_GetUserPropertyList(_in_out_ UBYTE *num_user_property,
    _in_out_ void **user_profile)
{
    STATUS status = ERROR;

#ifdef CLIENT_NVRAM_USER_PROFILE_PROPERTY_LIST_ORDER
    static PROFILE_PROPERTY_INFO profile_list[] = CLIENT_NVRAM_USER_PROFILE_PROPERTY_LIST_ORDER;

    if ((num_user_property != NULL) && ((user_profile) != NULL))
    {
        *num_user_property = NELEMENTS(profile_list);
        *((PROFILE_PROPERTY_INFO**)user_profile) = (PROFILE_PROPERTY_INFO *) profile_list;
        status = OK;
    }
#endif

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetUserMaxServiceBoundary
 *  Description   : This function reads the user info from client configuration and
 *                  returns number of user list and max limit of service number
 *
 *  Parameters    : _in_out_ UBYTE* num_user_list - number of user list
                    _in_out_ USER_NVRAM_MAX_SERVICE_BOUNDARY** user_service_boundary - user info
 *  Changes       :
 *  Returns       : OK/ERROR for SUCCESS/FAILURE
 *
 ******************************************************************************/
STATUS CLIENT_GetUserMaxServiceBoundary(_in_out_ UBYTE *num_user_list,
    _in_out_ USER_NVRAM_MAX_SERVICE_BOUNDARY **user_service_boundary)

{
    STATUS status = ERROR;

#ifdef CLIENT_NVRAM_USER_MAX_SERVICE_BOUNDARY
    static USER_NVRAM_MAX_SERVICE_BOUNDARY service_boundary[] =
        { CLIENT_NVRAM_USER_MAX_SERVICE_BOUNDARY };

    if ((num_user_list != NULL) && (user_service_boundary != NULL))
    {
        *num_user_list = NELEMENTS(service_boundary);
        *user_service_boundary = (USER_NVRAM_MAX_SERVICE_BOUNDARY *) service_boundary;
        status = OK;
    }
#endif

    return status;
}

#ifndef FEATURE_EPGE_NVRAM_TLV_FORMAT

void CLIENT_GetNVRAMMapperDetails(_out_ UBYTE *mapper_elements,
    _out_ void **nvram_mapper)
{
#ifdef NVRAM_MAPPER
    static MAPPER mapper[] = NVRAM_MAPPER;
#else
    static MAPPER *mapper = NULL;
#endif
    if ((nvram_mapper != NULL) && (mapper_elements != NULL))
    {
        *mapper_elements = NELEMENTS(mapper);
        *((MAPPER **)nvram_mapper) = (MAPPER *) mapper;
    }
}

STATUS CLIENT_GetNVRAMIdOrder(USHORT *no_of_itemids,
    void **nvram_item_id)
{
    STATUS status = ERROR;

#ifdef NVRAM_ID_ORDER
    static NVRAM_ITEM_ID nvram_id[] = NVRAM_ID_ORDER;
    status = OK;
#else
    static NVRAM_ITEM_ID nvram_id[] = { 0 };
#endif

    *no_of_itemids = NELEMENTS(nvram_id);
    *((NVRAM_ITEM_ID **)nvram_item_id) = nvram_id;

    return status;
}

/* Version of NVRAM to update for user */
UBYTE CLIENT_GetNvramUpdateParamsVersion(void)
{
    UBYTE nvram_update_version = 0x1;

#ifdef CLIENT_UPDATE_NVRAM_PARAMS_VERSION
    nvram_update_version = CLIENT_UPDATE_NVRAM_PARAMS_VERSION;
#endif

    return nvram_update_version;
}

#endif /* FEATURE_EPGE_NVRAM_TLV_FORMAT */

STATUS CLIENT_GetXTVEventPrivateDataItemOrder(USHORT *num_of_item,
    USHORT **xtv_private_item_id)
{
    STATUS status = ERROR;

#ifdef XTV_EVENT_PRIVATE_DATA_ITEM_ORDER
    static USHORT client_xtv_private_item_id[] =
        XTV_EVENT_PRIVATE_DATA_ITEM_ORDER;

    if (NULL != xtv_private_item_id && NULL != num_of_item)
    {
        *xtv_private_item_id = client_xtv_private_item_id;
        *num_of_item = NELEMENTS(client_xtv_private_item_id);
        status = OK;
    }
#endif /*XTV_EVENT_PRIVATE_DATA_ITEM_ORDER */
    return status;
}

UBYTE CLIENT_GetClientDefaultEDIDMode(void)
{
    UBYTE mode = 1;
#ifdef CLIENT_DEFAULT_EDID_MODE
    mode = CLIENT_DEFAULT_EDID_MODE;
#endif
    return mode;
}


STATUS CLIENT_GetClientDefaultScartScreenFormat(SCART_PIN8_LEVELS *vcr_pin8_level,
    SCART_PIN8_LEVELS *tv_pin8_level)
{
    *vcr_pin8_level = PIN_8_INACTIVE;
    *tv_pin8_level = PIN_8_INACTIVE;

#ifdef CLIENT_DEFAULT_VCR_SCREEN_FORMAT
    *vcr_pin8_level = CLIENT_DEFAULT_VCR_SCREEN_FORMAT;
#endif

#ifdef CLIENT_DEFAULT_TV_SCREEN_FORMAT
    *tv_pin8_level = CLIENT_DEFAULT_TV_SCREEN_FORMAT;
#endif

    return OK;
}

STATUS CLIENT_GetClientDefaultScartVideoFormat(SCART_VIDEO_FORMATS *vcr_video_format,
    SCART_VIDEO_FORMATS *tv_video_format)
{
    *tv_video_format = V_COMPOSITE_AND_RGB;
    *vcr_video_format = V_COMPOSITE_AND_RGB;

#ifdef CLIENT_DEFAULT_VCR_VIDEO_FORMAT
    *vcr_video_format = CLIENT_DEFAULT_VCR_VIDEO_FORMAT;
#endif

#ifdef CLIENT_DEFAULT_TV_VIDEO_FORMAT
    *tv_video_format = CLIENT_DEFAULT_TV_VIDEO_FORMAT;
#endif

    return OK;
}

LONG CLIENT_GetLivePriority(void)
{
    LONG live_priority = 5;     /* E_XPRIORITY_MID = 5 */

#ifdef CLIENT_DEFAULT_LIVE_PRIORITY
    live_priority = CLIENT_DEFAULT_LIVE_PRIORITY;
#endif

    return live_priority;
}

ULONG CLIENT_GetDownloadSpoofing_OUI_SSU_ProviderValue(void)
{
    /* if DownloadSpoofValue == 0, means that DOWNLOAD_SPOOFING feature will not be enabled */
    ULONG DownloadSpoofValue = 0;

    /* Define this macro NDS_OUI_FOR_SSU  to (0x000DF9) in client.h */

#ifdef NDS_OUI_FOR_SSU

    DownloadSpoofValue = NDS_OUI_FOR_SSU;

#endif /* NDS_OUI_FOR_SSU */

    return DownloadSpoofValue;
}

TABLE_TYPE_LINKAGE_DESC CLIENT_GetDownloadSpoofing_OUI_SSU_Table_Type(void)
{
    TABLE_TYPE_LINKAGE_DESC ssu_table_type_supported = TABLE_TYPE_NIT;

    /* Define this macro CLIENT_DEFAULT_NDS_SSU_TABLE_TYPE  in client.h, for specifying the supported table type for Download Spoofing. */

#ifdef CLIENT_DEFAULT_NDS_SSU_TABLE_TYPE

    ssu_table_type_supported = CLIENT_DEFAULT_NDS_SSU_TABLE_TYPE;

#endif /* CLIENT_DEFAULT_NDS_SSU_TABLE_TYPE */

    return ssu_table_type_supported;
}

ULONG CLIENT_GetUserExplicitEventBookingPriority(void)
{
    ULONG booking_priority = 5;

#ifdef CLIENT_USER_EXPLICIT_EVENT_BOOKING_PRIORITY
    booking_priority = CLIENT_USER_EXPLICIT_EVENT_BOOKING_PRIORITY;
#endif

    return booking_priority;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetDefaultRecurringBookingPriority
 *  Description   : returns the Default default prioritiy fo series booking
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : ULONG priority
 *
 ******************************************************************************/
ULONG CLIENT_GetDefaultRecurringBookingPriority(void)
{
    ULONG priority = 0xb0000000;

#ifdef CLIENT_DEFAULT_RECURRING_BOOKING_PRIORITY
    priority = CLIENT_DEFAULT_RECURRING_BOOKING_PRIORITY;
#endif

    return priority;
}

USHORT CLIENT_GetActiveHDPort(void)
{
    USHORT active_port = 4;     /* Default is SD port */

#ifdef CLIENT_HD_ACTIVE_PORT
    active_port = CLIENT_HD_ACTIVE_PORT;
#endif

    return active_port;
}

void CLIENT_GetScreenOffset(_out_ USHORT *vertical_offset,
    _out_ USHORT *horizontal_offset)
{
    *vertical_offset = 0;
    *horizontal_offset = 0;

#ifdef CLIENT_SCREEN_VERTICAL_OFFSET
    *vertical_offset = CLIENT_SCREEN_VERTICAL_OFFSET;
#endif

#ifdef CLIENT_SCREEN_HORIZONTAL_OFFSET
    *horizontal_offset = CLIENT_SCREEN_HORIZONTAL_OFFSET;
#endif
}

UBYTE CLIENT_GetDefaultVideoMode(void)
{
    STATUS status = ERROR;
    UBYTE video_mode = 0;

    if(f_client_cfg_default_video_mode == -1)
    {
#ifdef FEATURE_OPEN_APP_SUPPORT
        status = GetDefaultVideoModeFromClientConfig(&video_mode);
#endif /*FEATURE_OPEN_APP_SUPPORT*/

        if(OK != status)
        {
#ifdef CLIENT_DEFAULT_VIDEO_MODE
            video_mode = CLIENT_DEFAULT_VIDEO_MODE;
#endif /*CLIENT_DEFAULT_VIDEO_MODE*/
        }
        f_client_cfg_default_video_mode = video_mode;
    }
    return (UBYTE)f_client_cfg_default_video_mode;
}

UBYTE CLIENT_GetHdAspectRatio(void)
{
    UBYTE aspect_ratio = 0;     /* for 4:3 */

#ifdef CLIENT_HD_ASPECT_RATIO
    aspect_ratio = CLIENT_HD_ASPECT_RATIO;
#endif

    return aspect_ratio;
}

BOOLEAN CLIENT_IsWaitForFastLoadCompleteOnBootUp(void)
{
    BOOLEAN is_wait = FALSE;

#ifdef CLIENT_BLOCK_LIVE_ON_BOOTUP_DURING_SI_FAST_LOAD
    is_wait = CLIENT_BLOCK_LIVE_ON_BOOTUP_DURING_SI_FAST_LOAD;
#endif

    return is_wait;
}

BOOLEAN CLIENT_IsNotifyFastLoadCompleteOnBootUp(void)
{
    BOOLEAN is_notify = FALSE;

#ifdef CLIENT_NOTIFY_EIT_FAST_LOAD_COMPLETE
    is_notify = CLIENT_NOTIFY_EIT_FAST_LOAD_COMPLETE;
#endif

    return is_notify;
}

STATUS CLIENT_FastLoadCompleteDays(EIT_SCHED_DAYS *fast_load_days)
{
    STATUS status = NOT_OK;

#ifdef CLIENT_DEFAULT_FAST_LOAD_DAYS
    if(fast_load_days != NULL)
    {
        *fast_load_days = CLIENT_DEFAULT_FAST_LOAD_DAYS;
        status = OK;
    }
#endif
    return status;
}

UBYTE CLIENT_GetHdDisplayFormat(void)
{
    UBYTE display_format = 0;   /* for 4:3 */

#ifdef CLIENT_HD_DISPLAY_FORMAT
    display_format = CLIENT_HD_DISPLAY_FORMAT;
#endif

    return display_format;
}

BOOLEAN CLIENT_IsHDSupported(void)
{
    BOOLEAN isSupported = FALSE;

#ifdef CLIENT_HD_SUPPORT
    isSupported = CLIENT_HD_SUPPORT;
#endif

    return isSupported;
}

USHORT CLIENT_GetFTABaseChannelNumber(void)
{
    STATUS status = ERROR;
#ifdef FEATURE_OPEN_APP_SUPPORT
    uint32_t base_ch_no = 0U;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
#endif

    if(f_client_cfg_fta_base_channel_no == -1)
    {
        f_client_cfg_fta_base_channel_no = 0;
#ifdef FEATURE_OPEN_APP_SUPPORT
        /* Open the client.cfg file */
        if(OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
        {
            /* Read base channel */
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "CLIENT_OTHER_NETWORK_SCAN_BASE_CHANNEL",
                    "CLIENT_OTHER_NETWORK_SCAN_BASE_CHANNEL_NO",
                    (uint32_t *)&base_ch_no)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetFTABaseChannelNumber()", " #### Error #### unable to read CLIENT_OTHER_NETWORK_SCAN_BASE_CHANNEL_NO from the config file \n\n"));
            }
            else
            {
                f_client_cfg_fta_base_channel_no = (int32_t)base_ch_no;
                status = OK;
            }
        }
#endif /*FEATURE_OPEN_APP_SUPPORT*/

#ifdef CLIENT_FTA_BASE_CHANNEL_NO
        if(status != OK)
        {
            f_client_cfg_fta_base_channel_no = CLIENT_FTA_BASE_CHANNEL_NO;
        }
#endif /*CLIENT_FTA_BASE_CHANNEL_NO*/
    }

    return (USHORT)f_client_cfg_fta_base_channel_no;
}

BOOLEAN CLIENT_GetDefaultIRReceiverControlStatus(void)
{
    BOOLEAN irReceiverControl = FALSE;

#ifdef CLIENT_DEFAULT_IR_RECEIVER_CONTROL
    irReceiverControl = CLIENT_DEFAULT_IR_RECEIVER_CONTROL;
#endif

    return irReceiverControl;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetInteractiveExitKey
 *  Description   : Gets the client mapped special event status to exit
 *                  interactive application
 *
 *  Parameters    : _out_   ULONG   events list
 *                  _out_   USHORT  events count
 *  Changes       :
 *  Returns       : OK
 *                  ERROR
 *
 ******************************************************************************/
STATUS CLIENT_GetInteractiveExitKey(_out_ ULONG **itv_exit_event_list,
    _out_ USHORT *itv_exit_key_count)
{
    STATUS status = ERROR;

#ifdef FEATURE_OPEN_APP_SUPPORT
    status = GetInteractiveExitKeyListFromClientcfg(CLIENT_CONFIG_FILE_NAME,itv_exit_event_list,itv_exit_key_count);
#endif

    if(OK != status)
    {
#ifdef CLIENT_INTERACTIVE_EXIT_KEY
        static ULONG client_itv_exit_events[] = CLIENT_INTERACTIVE_EXIT_KEY;

        *itv_exit_key_count = sizeof(client_itv_exit_events) / sizeof(ULONG);
        *itv_exit_event_list = client_itv_exit_events;
        status = OK;
#endif
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetITVExitMultikey
 *  Description   : Gets the client mapped Multi key combination to exit
 *                  interactive application. In Client.h key should be masked as
 *                  { \
 *                      (FP_LEFT | FP_RIGHT), \
 *                      (FP_LEFT | FP_RIGHT | FP_UP | FP_DOWN), \
 *                  } \
 *
 *  Parameters    : _out_ ULONG **itv_exit_multikey_list - Combination of Multi Key list
 *                  _out_ USHORT *itv_exit_multikey_count - Key combination count
 *  Changes       :
 *  Returns       : OK
 *                  ERROR
 *
 ******************************************************************************/
STATUS CLIENT_GetITVExitMultikey(_out_ ULONG **itv_exit_multikey_list,
    _out_ USHORT *itv_exit_multikey_count)
{
    STATUS status = ERROR;

#if defined(CLIENT_INTERACTIVE_EXIT_KEY) && defined(CLIENT_INTERACTIVE_EXIT_MULTI_KEY)
    static ULONG const client_itv_exit_multikey[] =
        CLIENT_INTERACTIVE_EXIT_MULTI_KEY;

    *itv_exit_multikey_count =
        sizeof(client_itv_exit_multikey) / sizeof(ULONG);
    *itv_exit_multikey_list = (ULONG *) client_itv_exit_multikey;
    status = OK;
#endif

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetCableVODvendorType
 *  Description   : Other n/w id for GET Cable VOD
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : USHORT
 *
 ******************************************************************************/
USHORT CLIENT_GetNITCableVODotherNetworkId(void)
{
    USHORT nw_id = 0;

#if (defined FEATURE_ALL || defined WIN32)

    /* For MHDK & Cruise control builds */
#ifdef CLIENT_NIT_CABLE_VOD_OTHER_NETWORK_ID
    nw_id = CLIENT_NIT_CABLE_VOD_OTHER_NETWORK_ID;
#endif

#else
    /* For vod projects */
#if ((defined FEATURE_CABLE_VOD) || (defined FEATURE_IP_VOD) || (defined FEATURE_IP_MS_VOD))
    /* ULive00895397- Changes required for BAT update during VOD Playback. */
    nw_id = CLIENT_NIT_CABLE_VOD_OTHER_NETWORK_ID;
#endif

#endif
    return nw_id;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetDefaultExpirationTime
 *  Description   : returns the expiration time of the subscription push event from end
 *                         time of the event. (in seconds)
 *
 *  Parameters    :
 *  Returns       : ULONG - expiry time in seconds from end of the event.
 *
 *  Note          : '0' value is considered as event never expires.
 ******************************************************************************/
ULONG CLIENT_GetDefaultExpirationTime(void)
{
    ULONG expiration_time = 0;  /* XCATALOG_EXP_DATE_DEFAULT (0) and event never expires */

#ifdef CLIENT_PUSH_EXPIRATION_TIME
    expiration_time = CLIENT_PUSH_EXPIRATION_TIME;
#endif

    return expiration_time;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetDefaultPPVPushExpirationTime
 *  Description   : returns the expiration time of the PPV push event. (in seconds).
 *                         This should not be used for subscription events.
 *  Parameters    :
 *  Returns       : ULONG - expiry time in seconds from end of the event.
 *
 *  Note          : '0' value is considered as event never expires.
 *                      Project which define CLIENT_DEFAULT_PPV_PUSH_EXPIRATION_TIME, need to
 *                      ensure that the content bit is set properly from the Headend.
 ******************************************************************************/
ULONG CLIENT_GetDefaultPPVPushExpirationTime(void)
{
    ULONG expiration_time = 0;

    expiration_time = CLIENT_GetDefaultExpirationTime();

#ifdef CLIENT_DEFAULT_PPV_PUSH_EXPIRATION_TIME
    expiration_time = CLIENT_DEFAULT_PPV_PUSH_EXPIRATION_TIME;
#endif

    return expiration_time;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetHDDSpinDownDeviceID
 *  Description   : returns the device ID which need to be register for HDD spin
 *                  down feature
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : LONG device_id
 *
 ******************************************************************************/
LONG CLIENT_GetHDDSpinDownDeviceID(void)
{
    LONG device_id = E_DEVICEMAN_DEVICE_DISK1;

    #ifdef CLIENT_HDD_SPIN_DOWN_DEVICE_ID
        device_id = CLIENT_HDD_SPIN_DOWN_DEVICE_ID;
    #endif

    return device_id;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_IsIPConfigSupportEnabled
 *  Description   : returns TRUE if the PPC Config support is enabled
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : TRUE
 *                  FALSE
 *
 ******************************************************************************/
BOOLEAN CLIENT_IsPPCConfigSupportEnabled(void)
{
    BOOLEAN enable = FALSE;

#ifdef CLIENT_PPC_CONFIG_SUPPORT
    enable = CLIENT_PPC_CONFIG_SUPPORT;
#endif

    return enable;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_DefaultPPCConfig
 *  Description   : returns the Default PPC Configuration. The function CLIENT_GetPPCConfigValueType()
 *                  gives the PPC configuration value type whether in seconds or in percentage.
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : OK
 *                  ERROR
 *
 ******************************************************************************/
STATUS CLIENT_GetDefaultPPCConfig(CLIENT_PPCCONFIG_CONTROL *ppc_config)
{
    STATUS status = ERROR;

#ifdef CLIENT_PPC_CONFIG
    if (ppc_config != NULL)
    {
        CLIENT_PPCCONFIG_CONTROL ppc_config_def = CLIENT_PPC_CONFIG;
        memcpy(ppc_config, &ppc_config_def, sizeof(CLIENT_PPCCONFIG_CONTROL));
        status = OK;
    }
#endif

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetDefaultAutoStandbySettings
 *  Description   : returns default auto standby mode
 *  Parameters    :_out_ void *settings
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CLIENT_GetDefaultAutoStandbySettings(
    _out_ void *settings)
{
    STATUS status = ERROR;
    PERSISTENT_AUTO_STANDBY_CONTROL * temp_settings = NULL;

    if (settings != NULL)
    {
        temp_settings = (PERSISTENT_AUTO_STANDBY_CONTROL *)settings;

#ifdef FEATURE_OPEN_APP_SUPPORT
        status = GetDefaultAutoStandbySettingsFromClientcfg(temp_settings);
#endif /* FEATURE_OPEN_APP_SUPPORT */

        if (OK != status)
        {
#ifdef CLIENT_DEFAULT_AUTO_STANDBY_SETTINGS
            {
                PERSISTENT_AUTO_STANDBY_CONTROL default_settings =
                    CLIENT_DEFAULT_AUTO_STANDBY_SETTINGS;

                temp_settings->autoStandbyMode = default_settings.autoStandbyMode;
                temp_settings->operatingStartTime = default_settings.operatingStartTime;
                temp_settings->operatingEndTime = default_settings.operatingEndTime;
                temp_settings->inactivePeriod = default_settings.inactivePeriod;
                temp_settings->warningPeriod = default_settings.warningPeriod;
            }
#else
            {
                temp_settings->autoStandbyMode = 0;      /* Disabled */
                temp_settings->operatingStartTime = 2100;        /* 09:00 PM */
                temp_settings->operatingEndTime = 600;   /* 06:00 AM */
                temp_settings->inactivePeriod = 120;     /* 120 minutes, i.e 2 hours */
                temp_settings->warningPeriod = 2;        /* 2 minutes */
            }
#endif /* CLIENT_DEFAULT_AUTO_STANDBY_SETTINGS */
            status = OK;
        }
    }
    return status;
}

USHORT CLIENT_GetFlashRecordWriteThreshold(void)
{
    USHORT threshold_value = 0;

#ifdef FLASH_RECORD_WRITE_THRESHOLD
    threshold_value = FLASH_RECORD_WRITE_THRESHOLD;
#endif

    return threshold_value;
}

/* FFS FTA File Version */
UBYTE CLIENT_GetFFSFTAFileVersion(void)
{
    UBYTE ffs_fta_file_version = 0x1;

#ifdef CLIENT_FFS_FTA_FILE_VERSION
    ffs_fta_file_version = CLIENT_FFS_FTA_FILE_VERSION;
#endif

    return ffs_fta_file_version;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_IsAutoScanOnStartupEnabled
 *  Description   : returns whether Auto scan at boot time is enabled or not.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : ULONG priority
 *
 ******************************************************************************/
BOOLEAN CLIENT_IsAutoScanOnStartupEnabled(void)
{
    BOOLEAN step_scaning = FALSE;
    STATUS status = ERROR;
#ifdef FEATURE_OPEN_APP_SUPPORT
    status = GetAutoScanStartupSupportFromClientcfg (CLIENT_CONFIG_FILE_NAME,&step_scaning);
#endif /* FEATURE_OPEN_APP_SUPPORT */

#ifdef CLIENT_AUTO_SCAN_STARTUP_SUPPORTED
    if (status != OK)
    {
     step_scaning = CLIENT_AUTO_SCAN_STARTUP_SUPPORTED;
    }
#endif
    return step_scaning;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_IsAutoFECEnabled
 *  Description   : Returns the auto FEC mode.
 *                      Defining the macro will have effect only for satellite front end.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : TRUE -- If Auto FEC mode is enabled
 *                  FALSE -- If Auto FEC mode is disabled
 *
 ******************************************************************************/
BOOLEAN CLIENT_IsAutoFECEnabled(void)
{
    BOOLEAN ret = FALSE;

#ifdef CLIENT_AUTO_FEC_ENABLED
    ret = CLIENT_AUTO_FEC_ENABLED;
#endif

    return ret;
}

/*******************************************************************************
 *
 *  Function Name  : CLIENT_XTV_General_Settings_Supported
 *  Description    : returns the TV_General_Settings support in NVRAM
 *
 *  Parameters     :
 *  Changes        :
 *  Returns        : TRUE -- If XTV_General_Settings to be stored in NVRAM
 *                  FALSE -- If XTV_General_Settings not to be stored in NVRAM
 *
 ******************************************************************************/
BOOLEAN CLIENT_XTV_General_Settings_Supported(void)
{
    BOOLEAN enable = TRUE;

#ifdef CLIENT_XTV_GENERAL_SETTINGS_SUPPORTED
    enable = CLIENT_XTV_GENERAL_SETTINGS_SUPPORTED;
#endif

    return enable;
}

/*******************************************************************************
 *
 *  Function Name  : CLIENT_Dolby_Digital_Settings_Supported
 *  Description    : returns the DOLBY_DIGITAL_Settings support in NVRAM
 *
 *  Parameters     :
 *  Changes        :
 *  Returns        : TRUE -- If DOLBY_DIGITAL_Settings to be stored in NVRAM
 *                  FALSE -- If DOLBY_DIGITAL_Settings not to be stored in NVRAM
 *
 ******************************************************************************/
BOOLEAN CLIENT_Dolby_Digital_Settings_Supported(void)
{
    BOOLEAN enable = TRUE;

#ifdef CLIENT_DOLBY_DIGITAL_SETTINGS_SUPPORTED
    enable = CLIENT_DOLBY_DIGITAL_SETTINGS_SUPPORTED;
#endif

    return enable;
}

/*******************************************************************************
 *
 *  Function Name  : CLIENT_HD_Settings_Supported
 *  Description    : returns the HD_Settings support in NVRAM
 *
 *  Parameters     :
 *  Changes        :
 *  Returns        : TRUE -- If HD_Settings to be stored in NVRAM
 *                  FALSE -- If HD_Settings not to be stored in NVRAM
 *
 ******************************************************************************/
BOOLEAN CLIENT_HD_Settings_Supported(void)
{
    BOOLEAN enable = TRUE;

#ifdef CLIENT_HD_SETTINGS_SUPPORTED
    enable = CLIENT_HD_SETTINGS_SUPPORTED;
#endif

    return enable;
}

/*******************************************************************************
 *
 *  Function Name  : CLIENT_Audio_Control_Supported
 *  Description    : returns the Audio_Control support in NVRAM
 *
 *  Parameters     :
 *  Changes        :
 *  Returns        : TRUE -- If Audio Control to be stored in NVRAM
 *                  FALSE -- If Audio Control not to be stored in NVRAM
 *
 ******************************************************************************/
BOOLEAN CLIENT_Audio_Control_Supported(void)
{
    BOOLEAN enable = TRUE;

#ifdef CLIENT_AUDIO_CONTROL_SUPPORTED
    enable = CLIENT_AUDIO_CONTROL_SUPPORTED;
#endif

    return enable;
}

/*******************************************************************************
 *
 *  Function Name  : CLIENT_SCART_Settings_Supported
 *  Description    : returns the SCART_Settings support in NVRAM
 *
 *  Parameters     :
 *  Changes        :
 *  Returns        : TRUE -- If SCART_Settings to be stored in NVRAM
 *                  FALSE -- If SCART_Settings not to be stored in NVRAM
 *
 ******************************************************************************/
BOOLEAN CLIENT_SCART_Settings_Supported(void)
{
    BOOLEAN enable = TRUE;

#ifdef CLIENT_SCART_SETTINGS_SUPPORTED
    enable = CLIENT_SCART_SETTINGS_SUPPORTED;
#endif

    return enable;
}

/*******************************************************************************
 *
 *  Function Name   : CLIENT_IsSignedNITEnable
 *  Description : This function return the client configuration
 *                 status for authorize NIT.
 *
 *  Parameters  : void
 *  Changes     :
 *  Returns     :TRUE  -- signed NIT feature was enabled and also the engine have to register the signature with core.
 *               FALSE -- signed NIT was not enabled & no need to register any signature with core.
 *
 ******************************************************************************/
BOOLEAN CLIENT_IsSignedNITEnable(void)
{
    BOOLEAN ret = FALSE;
#ifdef CLIENT_SIGNED_NIT_ENABLE
    ret = CLIENT_SIGNED_NIT_ENABLE;
#endif
    return ret;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_MDUSateliteDeliveryForFTAEnabled
 *  Description   : function to enable or desable MDU Support in project.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : return true if MDU is supported else false
 *
 ******************************************************************************/
BOOLEAN CLIENT_MDUSateliteDeliveryForFTAEnabled(void)
{
    BOOLEAN mdu_enabled = FALSE;

#ifdef CLIENT_MDU_SATELITE_DELIVERY_FOR_FTA_ENABLED
    mdu_enabled = CLIENT_MDU_SATELITE_DELIVERY_FOR_FTA_ENABLED;
#endif

    return mdu_enabled;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_IsRegionIdFromCardSupported
 *  Description   : function to check region id from card support in project.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : return true if region id from card is supported else false
 *
 ******************************************************************************/
BOOLEAN CLIENT_IsRegionIdFromCardSupported(void)
{
    BOOLEAN region_id_from_card_supported = FALSE;

#ifdef CLIENT_REGION_ID_FROM_CARD_SUPPORTED
    region_id_from_card_supported = CLIENT_REGION_ID_FROM_CARD_SUPPORTED;
#endif

    return region_id_from_card_supported;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_NDSHybridModulaionForDVBS2Enabeld
 *  Description   : Function to enable or desable DVBS2 support for FTA
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : return true if project supports DVBS2 else false.
 *
 ******************************************************************************/
BOOLEAN CLIENT_NDSHybridModulaionForDVBS2Enabled(void)
{
    BOOLEAN nds_modulation_enabled = FALSE;

#ifdef CLIENT_NDS_HYBRID_MODULATION_FOR_DVBS2_ENABLED
    nds_modulation_enabled = CLIENT_NDS_HYBRID_MODULATION_FOR_DVBS2_ENABLED;
#endif

    return nds_modulation_enabled;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_MDUDefaultSateliteDeliveryRegionID
 *  Description   : Function for Satellite Delivery Region ID
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : returns region id
 *
 ******************************************************************************/
USHORT CLIENT_MDUDefaultSateliteDeliveryRegionID(void)
{
    USHORT mdu_region_id = 0;

#ifdef CLIENT_MDU_SATELITE_DELIVERY_REGION_ID
    mdu_region_id = CLIENT_MDU_SATELITE_DELIVERY_REGION_ID;
#endif

    return mdu_region_id;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetDefaultCallerIDDisplayDuration
 *  Description   : returns default caller id display duration specified inclient.h
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : UBYTE
 *
 ******************************************************************************/
UBYTE CLIENT_GetDefaultCallerIDDisplayDuration(void)
{
    UBYTE caller_id_dispay_duration = 0;

#ifdef CLIENT_CALLER_ID_DISPLAY_DURATION
    caller_id_dispay_duration = CLIENT_CALLER_ID_DISPLAY_DURATION;
#endif

    return caller_id_dispay_duration;

}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetMaxAllowedBookmarks
 *  Description   : returns the maximum number of bookmarks allowed for a
 *                  recorded event. Default value is 10 if EPG hasnot set it
 *                  explicitly.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : maximum allowed user skip-points.
 *
 ******************************************************************************/
ULONG CLIENT_GetMaxAllowedBookmarks(void)
{
    ULONG max_bookmarks = 10;

#ifdef CLIENT_MAX_BOOKMARKS
    max_bookmarks = CLIENT_MAX_BOOKMARKS;
#endif

    return max_bookmarks;
}

/*******************************************************************************
 *
 *  Function Name  :CLIENT_DefaultVideoDisplayMode
 *  Description     : returns the default video display mode specified by the client
 *
 *  Parameters  :
 *  Changes     :
 *  Returns     : display_mode
 *
 ******************************************************************************/
USHORT CLIENT_GetDefaultVideoDisplayMode(void)
{
    USHORT display_mode = 0;    /* HORIZ_EXPANSION */

#ifdef CLIENT_VIDEO_DISPLAY_MODE
    display_mode = CLIENT_VIDEO_DISPLAY_MODE;
#endif

    return display_mode;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_DisableSubtitlesInDefaultLanguage
 *  Description   : returns TRUE if the customer wants to disable subtitles in default language
 *                  FALSE otherwise.
 *
 *  Parameters    :
 *  Changes    :
 *  Returns    : TRUE/FALSE
 *
 ******************************************************************************/
BOOLEAN CLIENT_DisableSubtitlesInDefaultLanguage(void)
{
    BOOLEAN ret = FALSE;

#ifdef CLIENT_DISABLE_SUBTITLES_IN_DEFAULT_LANGUAGE
    ret = CLIENT_DISABLE_SUBTITLES_IN_DEFAULT_LANGUAGE;
#endif

    return ret;
}

/*******************************************************************************
 *
 *  Function Name   : CLIENT_GetSoftwareDownloadStandbyWaitTime
 *  Description : This function to wait in standby mode before going for
 *                  automatic download.
 *  Changes     :
 *  Returns     : seconds to wait in standby for software download.
 *
 ******************************************************************************/
ULONG CLIENT_GetSoftwareDownloadStandbyWaitTime(void)
{
    ULONG ret = 60;

#ifdef CLIENT_SOFTWARE_DOWNLOAD_STANDBY_WAIT_TIME
    ret = CLIENT_SOFTWARE_DOWNLOAD_STANDBY_WAIT_TIME;
#endif

    return ret;
}

/*******************************************************************************
 *
 *  Function Name   : CLIENT_GetXTVSuppressionExpiryTimeInSecs
 *  Description     : This function gives the client specific expiry time for a event in suppression database.
 *                The time for which the deleted event will be in suppression database so that it won't
 *                be rebooked.
 *  Changes     :
 *  Returns     : ULONG -expiry time in seconds. The default value is kept as 28 days.
 *
 ******************************************************************************/
ULONG CLIENT_GetXTVSuppressionExpiryTimeInSecs(void)
{
    ULONG expiry_time = 24 * 60 * 60 * 28;

#ifdef CLIENT_SUPPRESSION_EXPIRY_SECONDS
    expiry_time = CLIENT_SUPPRESSION_EXPIRY_SECONDS;
#endif

    return expiry_time;
}

/*******************************************************************************
*
*   Function Name   :   CLIENT_IsBoxInfoEnabled
*   Description         :   returns the box info(will have sw version and nvram version details) enabled status
*
*   Parameters      :
*   Changes             :
*   Returns             :   TRUE -- If box info is enabled
*                       FALSE -- If box info is disabled
*
******************************************************************************/
BOOLEAN CLIENT_IsBoxInfoEnabled(void)
{
    BOOLEAN ret = FALSE;

#ifdef CLIENT_BOX_INFO_ENABLED
    ret = CLIENT_BOX_INFO_ENABLED;
#endif
    return ret;
}

/*******************************************************************************
 *
 *  Function Name   : CLIENT_GetMaxAllowedNumPushEvents
 *  Description     : This function returns the number of allowed events per XPush signup
 *
 *  Changes     :
 *  Returns     :  Num allowed events per xPush signup.
 *
 ******************************************************************************/
ULONG CLIENT_GetMaxAllowedNumPushEvents(void)
{
    ULONG max_events = 50;      /* Default value: 50 events per signup */

#ifdef CLIENT_MAX_NUM_CONTENT_PUSH
    max_events = CLIENT_MAX_NUM_CONTENT_PUSH;
#endif

    return max_events;
}

/*******************************************************************************
 *  Function Name   : CLIENT_GetInvalidPseudoChannelNumber
 *  Description     : Function gives the client specific first invalid
 *                      pseudo channel number.
 *
 *  Changes         :
 *  Returns         : USHORT - Invalid pseudo channel number
 *
 ******************************************************************************/
USHORT CLIENT_GetInvalidPseudoChannelNumber(void)
{
    USHORT channel_no = 1000;

#ifdef CLIENT_INVALID_PSEDUO_CHANNEL_NUMBER
    channel_no = CLIENT_INVALID_PSEDUO_CHANNEL_NUMBER;
#endif

    return channel_no;
}

UBYTE CLIENT_GetDefaultLNBMode(void)
{
    uint32_t value = 0U;
#ifdef FEATURE_OPEN_APP_SUPPORT
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
#endif

    if(f_client_cfg_default_lnb_mode == -1)
    {
#ifdef CLIENT_DEFAULT_LNB_MODE
        f_client_cfg_default_lnb_mode = CLIENT_DEFAULT_LNB_MODE;
#else
        f_client_cfg_default_lnb_mode = 0U;
#endif

#ifdef FEATURE_OPEN_APP_SUPPORT
        if(OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
        {
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                            "DEFAULT_TUNING_CONFIGURATION",
                            "CLIENT_DEFAULT_LNB_MODE",
                            (uint32_t *) &value)
                            != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetDefaultLNBMode","#### Error #### unable to read CLIENT_DEFAULT_LNB_MODE from the config file"));
            }
            else
            {
                f_client_cfg_default_lnb_mode = (BYTE)value;
            }
        }
#endif /*FEATURE_OPEN_APP_SUPPORT*/
    }

    return (UBYTE)f_client_cfg_default_lnb_mode;
}

STATUS CLIENT_GetDefaultSwitchModes(_out_ CLIENT_SWITCH_MODES **modes, _out_ USHORT *total_modes)
{
    STATUS status = ERROR;

    if ((NULL != modes) && (NULL != total_modes))
    {
#ifdef CLIENT_SWITCH_MODE_CONFIGURATION
        static CLIENT_SWITCH_MODES client_config[] =
            CLIENT_SWITCH_MODE_CONFIGURATION;

        *total_modes = NELEMENTS(client_config);
        *modes = client_config;
        status = OK;
#endif
    }

    return status;
}


#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
STATUS CLIENT_GetUserNvramResetItemList(void *reset_item_list)
{
    UBYTE item_index = 0;
    STATUS status = ERROR;
#ifdef CLIENT_USER_NVRAM_ITEM_LIST
    NVRAM_RESET_SETTINGS reset_Items[E_NV_MAX_ITEM] =
        CLIENT_USER_NVRAM_ITEM_LIST;
#else
    NVRAM_RESET_SETTINGS reset_Items[E_NV_MAX_ITEM] =
        { {E_NV_GENERAL_SETTINGS, E_NV_ALL_FIELD_MASK},
          {E_NV_ACTIVE_USER, E_NV_ALL_FIELD_MASK},
          {E_NV_XTV_GENERAL_SETTINGS, E_NV_ALL_FIELD_MASK},
          {E_NV_DOLBY_DIGITAL_SETTINGS, E_NV_ALL_FIELD_MASK},
          {E_NV_LAST_TUNED_CHANNEL, E_NV_ALL_FIELD_MASK},
          {E_NV_ENTRY_POINT, E_NV_ALL_FIELD_MASK},
          {E_NV_BLOCKED_CHANNEL, E_NV_ALL_FIELD_MASK},
          {E_NV_FAVORITE_CHANNEL, E_NV_ALL_FIELD_MASK},
          {E_NV_EPG_BUFFER, E_NV_ALL_FIELD_MASK},
          {E_NV_LNB_CONFIG, E_NV_ALL_FIELD_MASK},
          {E_NV_NETWORK_CONFIG, E_NV_ALL_FIELD_MASK},
          {E_NV_NETWORK_INFO, E_NV_ALL_FIELD_MASK},
          {E_NV_OTHER_NETWORK_SERVICE_INFO, E_NV_ALL_FIELD_MASK},
          {E_NV_SCART_SETTINGS, E_NV_ALL_FIELD_MASK},
          {E_NV_HD_SETTINGS, E_NV_ALL_FIELD_MASK},
          {E_NV_SATCR_CONFIG, E_NV_ALL_FIELD_MASK},
          {E_NV_AUDIO_CONTROL, E_NV_ALL_FIELD_MASK},
          {E_NV_IPCONFIG_CONTROL, E_NV_ALL_FIELD_MASK},
          {E_NV_AUTO_STANDBY_SETTINGS, E_NV_ALL_FIELD_MASK},
          {E_NV_REMOTE_BOOKING, E_NV_ALL_FIELD_MASK},
          {E_NV_PPCCONFIG_PARAMS, E_NV_ALL_FIELD_MASK},
          {E_NV_BISS_CONFIG, E_NV_ALL_FIELD_MASK},
          {E_NV_CALLER_ID, E_NV_ALL_FIELD_MASK},
          {E_NV_CORE_MODEM_SETTINGS, E_NV_ALL_FIELD_MASK},
          {E_NV_HOME_TS_REF, E_NV_ALL_FIELD_MASK},
          {E_NV_SECONDARY_PIN_CONTROL, E_NV_ALL_FIELD_MASK},
          {E_NV_STORAGE_DEVICE_INFO, E_NV_ALL_FIELD_MASK},
          {E_NV_SCREENSAVER_SETTINGS, E_NV_ALL_FIELD_MASK},
          {E_NV_STORAGE_DEVICE_CONTROL, E_NV_ALL_FIELD_MASK},
          {E_NV_FRONT_END_TYPE, E_NV_ALL_FIELD_MASK},
          {E_NV_PSB_SETTINGS, E_NV_ALL_FIELD_MASK},
          {E_NV_AUTOFAV_SUPPRESSED_SVCS, E_NV_ALL_FIELD_MASK},
          {E_NV_AUTOFAV_SUPPRESSED_GENRES, E_NV_ALL_FIELD_MASK},
          {E_NV_REGION_INFO, E_NV_ALL_FIELD_MASK},
          {E_NV_USER_PROFILE, E_NV_ALL_FIELD_MASK},
          {E_NV_MEDIA_CONTROL, E_NV_ALL_FIELD_MASK},
          {E_NV_EPG_SRV_LIST_INFO, E_NV_ALL_FIELD_MASK},
          {E_NV_GLOBAL_SEARCH_HISTORY, E_NV_ALL_FIELD_MASK},
          {E_NV_PROFILE_SERVICE_LIST, E_NV_ALL_FIELD_MASK},
          {E_NV_AUTOFAV_CONFIG, E_NV_ALL_FIELD_MASK},
          {E_NV_WIFI_INFORMATION, E_NV_ALL_FIELD_MASK},
          {E_NV_UPNP_DEVICE_SETTINGS, E_NV_ALL_FIELD_MASK},
          {E_NV_WISH_LIST, E_NV_ALL_FIELD_MASK},
          {E_NV_RETURNPATH_CONFIG, E_NV_ALL_FIELD_MASK},
          {E_NV_GENERAL_SETTINGS_EX, ~(E_NV_GSEX_GEN_PURPOSE_FLAGS_FIELD_MASK)},
          {E_NV_CUG_EPG_INFO, E_NV_ALL_FIELD_MASK},
          {E_NV_SERVER_URL_INFO, E_NV_ALL_FIELD_MASK},
          {E_NV_FRONTEND_CONFIGURATION, E_NV_ALL_FIELD_MASK},
          {E_NV_CUSTOM_OSD_SETTINGS, E_NV_ALL_FIELD_MASK},
          {E_NV_ACTIVE_VIDEO_OUTPUT_PORT, E_NV_ALL_FIELD_MASK},
          {E_NV_PLAYBACK_CONTROL, E_NV_ALL_FIELD_MASK},
          {E_NV_SYSTEM_SETTINGS, E_NV_ALL_FIELD_MASK},
          {E_NV_LNB_CONNECTION_CONFIG, E_NV_ALL_FIELD_MASK},
          {E_NV_CUSTOM_SERVICE, E_NV_ALL_FIELD_MASK},
          {E_NV_BOX_PURCHASE_MODE, E_NV_ALL_FIELD_MASK},
          {E_NV_SD_OSD_SAFE_AREA, E_NV_ALL_FIELD_MASK},
          {E_NV_REMINDER_ATTRIBUTES, E_NV_ALL_FIELD_MASK},
          {E_NV_TIME_BASED_BLOCK_CONFIG, E_NV_ALL_FIELD_MASK},
          {E_NV_SKIPPED_CHANNEL, E_NV_ALL_FIELD_MASK},
          {E_NV_DYNAMIC_FONT_DOWNLOAD_CONFIG, E_NV_ALL_FIELD_MASK},
          {E_NV_MEDIASERVER_SETTINGS, E_NV_ALL_FIELD_MASK},
          {E_NV_NETWORK_CONNECTION_PATH, E_NV_ALL_FIELD_MASK},
          {E_NV_STARTUP_SERVICE_ENABLE_STATUS, E_NV_ALL_FIELD_MASK},
          {E_NV_BOOTUP_AD_CONFIG, E_NV_ALL_FIELD_MASK},
          {E_NV_PIP_SETTINGS, E_NV_ALL_FIELD_MASK},
          {E_NV_SATCR_EXTENDED_SETTINGS,  E_NV_ALL_FIELD_MASK},
          {E_NV_INSTALLATION_MODE, E_NV_ALL_FIELD_MASK},
          {E_NV_ADULT_FILTERING_SETTINGS, E_NV_ALL_FIELD_MASK},
          {E_NV_BLOCKED_SERVICE_CATEGORY, E_NV_ALL_FIELD_MASK},
          {E_NV_WIFI_AP_SETTINGS, E_NV_ALL_FIELD_MASK},
          {E_NV_LOCAL_PVR_INFO, E_NV_ALL_FIELD_MASK},
          {E_NV_DAI_INFO, E_NV_ALL_FIELD_MASK},
          /* Primary storage is IVG NVRAM. This is secondary storage to identify a change,
             So on user NVRAM clear it needs to consider as changed to force the Wynk login.*/
          {E_NV_RTN_INFO, E_NV_ALL_FIELD_MASK},
          {E_NV_OAUTH_INFO,E_NV_ALL_FIELD_MASK}
       };
#endif /* CLIENT_USER_NVRAM_ITEM_LIST */

    if (reset_item_list != NULL)
    {
        for (item_index = 0; item_index < E_NV_MAX_ITEM; item_index++)
        {
            *((NVRAM_RESET_SETTINGS *)reset_item_list + item_index) = reset_Items[item_index];
        }
        status = OK;
    }
    return status;
}

#else

/*******************************************************************************
 *  Function Name   : CLIENT_GetUserNvramResetItemList
 *  Description     : This function gives client specified NVRAM reset items.
 *
 *  Changes     :
 *  Parameters      : returns client specified NVRAM reset item list.
 *  Returns     : Return the status
 *
 ******************************************************************************/
STATUS CLIENT_GetUserNvramResetItemList(void *reset_item_list)
{
    UBYTE item_index = 0;
    STATUS status = ERROR;
#ifdef CLIENT_USER_NVRAM_ITEM_LIST
    NVRAM_RESET_SETTINGS reset_Items[NV_MAX_ITEM] = CLIENT_USER_NVRAM_ITEM_LIST;
#else
    NVRAM_RESET_SETTINGS reset_Items[NV_MAX_ITEM] =
        { {NV_GENERAL_SETTINGS, NV_ALL_FIELD_MASK},
          {NV_ACTIVE_USER, NV_ALL_FIELD_MASK},
          {NV_XTV_GENERAL_SETTINGS, NV_ALL_FIELD_MASK},
          {NV_DOLBY_DIGITAL_SETTINGS, NV_ALL_FIELD_MASK},
          {NV_LAST_TUNED_CHANNEL, NV_ALL_FIELD_MASK},
          {NV_ENTRY_POINT, NV_ALL_FIELD_MASK},
          {NV_BLOCKED_CHANNEL, NV_ALL_FIELD_MASK},
          {NV_FAVORITE_CHANNEL, NV_ALL_FIELD_MASK},
          {NV_EPG_BUFFER, NV_ALL_FIELD_MASK},
          {NV_LNB_CONFIG, NV_ALL_FIELD_MASK},
          {NV_NETWORK_CONFIG, NV_ALL_FIELD_MASK},
          {NV_NETWORK_INFO, NV_ALL_FIELD_MASK},
          {NV_OTHER_NETWORK_SERVICE_INFO, NV_ALL_FIELD_MASK},
          {NV_SCART_SETTINGS, NV_ALL_FIELD_MASK},
          {NV_HD_SETTINGS, NV_ALL_FIELD_MASK},
          {NV_SATCR_CONFIG, NV_ALL_FIELD_MASK},
          {NV_AUDIO_CONTROL, NV_ALL_FIELD_MASK},
          {NV_IPCONFIG_CONTROL, NV_ALL_FIELD_MASK},
          {NV_AUTO_STANDBY_SETTINGS, NV_ALL_FIELD_MASK},
          {NV_REMOTE_BOOKING, NV_ALL_FIELD_MASK},
          {NV_PPCCONFIG_PARAMS, NV_ALL_FIELD_MASK},
          {NV_LNB_CONFIGEX, NV_ALL_FIELD_MASK},
          {NV_BISS_CONFIG, NV_ALL_FIELD_MASK},
          {NV_CALLER_ID, NV_ALL_FIELD_MASK},
          {NV_CORE_MODEM_SETTINGS, NV_ALL_FIELD_MASK},
          {NV_HOME_TS_REF, NV_ALL_FIELD_MASK},
          {NV_SECONDARY_PIN_CONTROL, NV_ALL_FIELD_MASK},
          {NV_STORAGE_DEVICE_INFO, NV_ALL_FIELD_MASK},
          {NV_SCREENSAVER_SETTINGS, NV_ALL_FIELD_MASK},
          {NV_STORAGE_DEVICE_CONTROL, NV_ALL_FIELD_MASK},
          {NV_FRONT_END_TYPE, NV_ALL_FIELD_MASK},
          {NV_PSB_SETTINGS, NV_ALL_FIELD_MASK},
          {NV_AUTOFAV_SUPPRESSED_SVCS, NV_ALL_FIELD_MASK},
          {NV_AUTOFAV_SUPPRESSED_GENRES, NV_ALL_FIELD_MASK},
          {NV_REGION_INFO, NV_ALL_FIELD_MASK},
          {NV_USER_PROFILE, NV_ALL_FIELD_MASK},
          {NV_MEDIA_CONTROL, NV_ALL_FIELD_MASK},
          {NV_EPG_SRV_LIST_INFO, NV_ALL_FIELD_MASK},
          {NV_GLOBAL_SEARCH_HISTORY, NV_ALL_FIELD_MASK},
          {NV_PROFILE_SERVICE_LIST, NV_ALL_FIELD_MASK},
          {NV_AUTOFAV_CONFIG, NV_ALL_FIELD_MASK},
          {NV_WIFI_INFORMATION, NV_ALL_FIELD_MASK},
          {NV_RETURNPATH_CONFIG, NV_ALL_FIELD_MASK},
          {NV_SYSTEM_SETTINGS, NV_ALL_FIELD_MASK},
          {NV_REMINDER_ATTRIBUTES, NV_ALL_FIELD_MASK},
          {NV_SATCR_EXTENDED_SETTINGS, NV_ALL_FIELD_MASK},
          {NV_ADULT_FILTERING_SETTINGS, NV_ALL_FIELD_MASK},
          {NV_LOCAL_PVR_INFO, NV_ALL_FIELD_MASK},
        };
#endif /* CLIENT_USER_NVRAM_ITEM_LIST */

    if (reset_item_list != NULL)
    {
        for (item_index = 0; item_index < NV_MAX_ITEM; item_index++)
        {
            *((NVRAM_RESET_SETTINGS *)reset_item_list + item_index) = reset_Items[item_index];
        }
        status = OK;
    }
    return status;
}
#endif

ULONG CLIENT_MonitorSITableLoadStatusWhileScanning(void)
{
    ULONG ret = (SI_EVENT_MASK_BAT |
                 SI_EVENT_MASK_SDT |
                 SI_EVENT_MASK_NIT |
                 SI_EVENT_MASK_EIT_PF |
                 SI_EVENT_MASK_EIT_SCH |
                 SI_EVENT_MASK_PDT |
                 SI_EVENT_MASK_EIT_REF |
                 SI_EVENT_MASK_AZ_LIST_SEARCH_RESULT_READY |
                 SI_EVENT_MASK_TDT | SI_EVENT_MASK_NIT_SUB_TABLE_SIGN_FAILED);

#ifdef CLIENT_PROCESS_SI_TABLE_WHILE_SCANNING
    ret = CLIENT_PROCESS_SI_TABLE_WHILE_SCANNING;
#endif

    return ret;
}

BOOLEAN CLIENT_IsPostProcessingRequiredForCableScan(void)
{
    BOOLEAN ret_value = FALSE;

#ifdef CLIENT_ENABLE_POST_PROCESSING_AFTER_CABLESCAN
    ret_value = CLIENT_ENABLE_POST_PROCESSING_AFTER_CABLESCAN;
#endif

    return ret_value;
}

BOOLEAN CLIENT_IsDynamicUpdationOfHomeTSRefEnabled(void)
{
    BOOLEAN ret_value = FALSE;

#ifdef CLIENT_ENABLE_DYNAMIC_UPDATION_OF_HOME_TS_REF
    ret_value = CLIENT_ENABLE_DYNAMIC_UPDATION_OF_HOME_TS_REF;
#endif
    return ret_value;
}

/*******************************************************************************
 *  Function Name   : CLIENT_IsSIAcquisitionSupportedForOtherNetwork
 *  Description     : This function tells if SI (EIT-SCH / EIT-PF) is acquired
 *                    for stored Other Network Services.
 *
 *  Parameters      : None.
 *  Returns         : BOOLEAN: TURE, if SI is acquired.
 *                             FALSE, otherwise.
 *
 ******************************************************************************/
BOOLEAN CLIENT_IsSIAcquisitionSupportedForOtherNetwork(void)
{
    BOOLEAN ret_value = FALSE;

#ifdef CLIENT_ENABLE_SI_ACQUISITION_FOR_OTHER_NETWORK
    ret_value = CLIENT_ENABLE_SI_ACQUISITION_FOR_OTHER_NETWORK;
#endif
    return ret_value;
}

/*******************************************************************************
 *  Function Name   : CLIENT_IsPushInteractivePinProtected
 *  Description     : It returns true/false whether the pin protected for
 *                    Push Interactive (PUSH signup on service type SRVC_TYPE_RECORDABLE_INTERACTIVE)
 *                    enabled or not
 *
 *  Parameters      : none
 *
 *  Returns         : BOOLEAN: TURE, if macro defined
 *                             FALSE, otherwise.
 *
 ******************************************************************************/
BOOLEAN CLIENT_IsPinProtectedForInteractiveXpush(void)
{
    BOOLEAN enabled = FALSE;

#ifdef CLIENT_ENABLE_PUSH_INTERACTIVE_PIN_PROTECTED

    enabled = CLIENT_ENABLE_PUSH_INTERACTIVE_PIN_PROTECTED;

#endif /* CLIENT_ENABLE_PUSH_INTERACTIVE_PIN_PROTECTED */

    return enabled;
}

/*******************************************************************************
 *  Function Name   : CLIENT_GetDefaultPinControl
 *  Description     : This function gives client specifiec Pin Control for
 *                    Pin entry blocking functionality.
 *
 *  Changes         :
 *  Parameters      : returns num of tries left and num of time left.
 *  Returns         : Return the status
 *
 ******************************************************************************/
STATUS CLIENT_GetDefaultPinControl(_out_ UBYTE *triesleft, _out_ UBYTE *timeleft)
{
    STATUS status = ERROR;

#ifdef CLIENT_DEFAULT_PIN_CONTROL
    if (NULL != triesleft && NULL != timeleft)
    {
        UBYTE default_pin_control[] = CLIENT_DEFAULT_PIN_CONTROL;
        *triesleft = default_pin_control[0];
        *timeleft = default_pin_control[1];

        status = OK;
    }
#endif

    return status;
}

/*******************************************************************************
 *  Function Name   : CLIENT_IsBATServicesSubsetOfOtherNetwork
 *  Description     : This function indicates whether BAT services are included in stored other
 *                network services or not.
 *
 *  Changes     :
 *  Parameters  :
 *  Returns     : Return TRUE/FALSE based on client specification
 *
 ******************************************************************************/
BOOLEAN CLIENT_IsBATServicesSubsetOfOtherNetwork(void)
{
    BOOLEAN ret_value = FALSE;

#ifdef CLIENT_BAT_SERVICES_INCLUDED_IN_OTHER_NETWORK
    ret_value = CLIENT_BAT_SERVICES_INCLUDED_IN_OTHER_NETWORK;
#endif
    return ret_value;
}

/*********************************************************************
 *  Function Name:  CLIENT_IsUserMonitoringEnabled
 *  Description:    This function will return ture if this feature is
 *                  enabled. Otherwise it will return false.
 *
 *  Changes:
 *  Parameters:     VOID
 *
 *  Returns         : BOOLEAN
 *                      TRUE - If enabled
 *                      FALSE -If disabled
 *********************************************************************/
BOOLEAN CLIENT_IsUserMonitoringEnabled(void)
{
    BOOLEAN enabled = TRUE;

#ifdef CLIENT_USER_MONITORING_ENABLED
    enabled = CLIENT_USER_MONITORING_ENABLED;
#endif

    return enabled;
}

/*********************************************************************
 *  Function Name   : CLIENT_GetPinControlTypeOrder
 *  Description     : This function will return the client specific item order
 *                      of secondary pin control.
 *  Changes         :
 *  Parameters      : USHORT *no_of_items
 *                          void **item_id
 *
 *  Returns         : STATUS
 *********************************************************************/
STATUS CLIENT_GetPinControlTypeOrder(_out_ USHORT *no_of_items,
    _out_ void **item_type)
{
    STATUS status = ERROR;

#ifdef CLIENT_PIN_CONTROL_TYPE_ORDER
    static PIN_CONTROL_TYPE pin_ctr_type_order[] =
        CLIENT_PIN_CONTROL_TYPE_ORDER;
    *no_of_items = NELEMENTS(pin_ctr_type_order);
    *((PIN_CONTROL_TYPE **)item_type) = pin_ctr_type_order;
    status = OK;
#elif defined (CLIENT_PIN_CONTROL_PERSISTENT)
/* This define is used in other projects, thus required to maintain backward
   compatability */
    static PIN_CONTROL_TYPE pin_ctr_type_order[] = { PIN_TYPE_CARD };
    *no_of_items = NELEMENTS(pin_ctr_type_order);
    *((PIN_CONTROL_TYPE **)item_type) = pin_ctr_type_order;
    status = OK;
#endif

    return status;
}

/*********************************************************************
 *  Function Name   : CLIENT_GetSecondaryPinControlItemOrder
 *  Description     : This function will return the client specific item order
 *                      of secondary pin control.
 *  Changes         :
 *  Parameters      : USHORT *no_of_itemids
 *                          void **item_id
 *
 *  Returns         : STATUS
 *********************************************************************/
STATUS CLIENT_GetSecondaryPinControlItemOrder(_out_ USHORT *no_of_itemids,
    _out_ void **item_id)
{
    STATUS status = ERROR;

#ifdef CLIENT_SECONDARY_PIN_CONTROL_ITEM_ORDER
    static PIN_CONTROL_ITEM_ID pin_ctr_tem_order[] =
        CLIENT_SECONDARY_PIN_CONTROL_ITEM_ORDER;
    *no_of_itemids = NELEMENTS(pin_ctr_tem_order);
    *((PIN_CONTROL_ITEM_ID **)item_id) = pin_ctr_tem_order;
    status = OK;
#endif

    return status;
}

/*********************************************************************
 *  Function Name   : CLIENT_IsXtvSupportReqInCardLess
 *  Description     : This function will return the feature enable/disable status
 *                    for xtv support in card less scenario.
 *  Changes         :
 *  Parameters      : VOID
 *
 *  Returns         : BOOLEAN
 *                      TRUE - If it is enabled
 *                      FALSE - If it is disabled.
 *********************************************************************/
BOOLEAN CLIENT_IsXtvSupportReqInCardlessOp(void)
{
    BOOLEAN status = FALSE;

/* Even though the name says that XTV support required in cardless, It is used
to check the cardless feature availablity as of now.*/

#ifdef CLIENT_XTV_SUPPORT_REQ_IN_CARD_LESS
    status = CLIENT_XTV_SUPPORT_REQ_IN_CARD_LESS;
#endif

    return status;
}

/*******************************************************************************
 *  Function Name   : CLIENT_GetBroadcasterHiddenLCN
 *  Description     : This function provides the hidden LCN. Any pseudo channel number > this
 *                will be removed from BAT.
 *
 *  Changes     :
 *  Parameters  : _out_ USHORT *lcn
 *  Returns     : Return Status
 *
 ******************************************************************************/
STATUS CLIENT_GetBroadcasterHiddenLCN(_out_ USHORT *lcn)
{
    STATUS status = ERROR;

    if (NULL != lcn)
    {
#ifdef CLIENT_DEFAULT_HIDDEN_LCN_START_NUMBER
        *lcn = CLIENT_DEFAULT_HIDDEN_LCN_START_NUMBER;
#endif
        status = OK;
    }

    return status;
}

/*******************************************************************************
 * Function Name : CLIENT_GetOtherNetworkServicesPCNOrderingRange
 *
 * Description : Method returns PCN ordring range and type(for which PCN ordering range
 *                     has been defined). *
 *
 * Parameters : _in_ USHORT range_idx,
 *                    _out_ ONS_CLIENT_PCN_ORDERING_RANGE **pcn_range,
 *                    _out_ ONS_CLIENT_PCN_ORDERING_TYPE *type
 *
 * Returns : STATUS OK if client has provided requested ordering type's PCN range.
 ******************************************************************************/
STATUS CLIENT_GetOtherNetworkServicesPCNOrderingRange(_in_ USHORT range_idx,
    _out_ ONS_CLIENT_PCN_ORDERING_RANGE **pcn_range,
    _out_ ONS_CLIENT_PCN_ORDERING_TYPE *type)
{
    STATUS status = ERROR;

#if (defined CLIENT_ONS_PCN_ORDERING_RANGE) && (defined CLIENT_ONS_PCN_ORDERING_TYPE)
    if (range_idx <
        sizeof(f_ons_client_pcn_range) / sizeof(ONS_CLIENT_PCN_ORDERING_RANGE))
    {
        *pcn_range = &f_ons_client_pcn_range[range_idx];
        *type = CLIENT_ONS_PCN_ORDERING_TYPE;
        status = OK;
    }
#elif defined CLIENT_ONS_PCN_ORDERING_RANGE
    if (range_idx <
        sizeof(f_ons_client_pcn_range) / sizeof(ONS_CLIENT_PCN_ORDERING_RANGE))
    {
        *pcn_range = &f_ons_client_pcn_range[range_idx];
        *type = ONS_CLIENT_PCN_ORDERING_TYPE_SERVICE_TYPE;
        status = OK;
    }
#endif

    return status;
}

STATUS CLIENT_GetONSPCNOrderingRangeEx(ONS_CLIENT_PCN_ORDERING_RANGE **pcn_range,
    _out_ UBYTE *arr_size, _out_ ONS_CLIENT_PCN_ORDERING_TYPE *type)
{
    STATUS status = ERROR;

#ifdef CLIENT_ONS_PCN_ORDERING_RANGE
    if ((NULL != pcn_range) && (NULL != arr_size) && (NULL != type))
    {
        *arr_size = sizeof(f_ons_client_pcn_range) /
                        sizeof(ONS_CLIENT_PCN_ORDERING_RANGE);

        *pcn_range = &f_ons_client_pcn_range;
#ifdef CLIENT_ONS_PCN_ORDERING_TYPE
        *type = CLIENT_ONS_PCN_ORDERING_TYPE;
#else
        *type = ONS_CLIENT_PCN_ORDERING_TYPE_SERVICE_TYPE;
#endif
        status = OK;
    }
#endif

    return status;
}

/*******************************************************************************
 *  Function Name   : CLIENT_GetOCTServerClientIndex
 *  Description     : To get index of the server type stored in NVRAM.
 *
 *  Parameters      : LONG oct_server_type
 *                    UBYTE *client_server_index
 *  Returns         : On success - OK
 *                    otherwise  - ERROR
 *
 ******************************************************************************/
STATUS CLIENT_GetOCTServerClientIndex(LONG oct_server_type,
    UBYTE *client_server_index)
{
    STATUS status = ERROR;

#ifdef CLIENT_OCT_SERVER_INFO_ORDER
    USHORT i = 0;
    OCT_SERVER_TYPE server_type[] = CLIENT_OCT_SERVER_INFO_ORDER;

    for (i = 0; i < (sizeof(server_type) / sizeof(OCT_SERVER_TYPE)); i++)
    {
        if (server_type[i] == ((OCT_SERVER_TYPE)oct_server_type))
        {
            *client_server_index = i;
            status = OK;
            break;
        }
    }
#endif

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetServerPortOffset
 *  Description   : This client API will provide the offset value
 *                  Which will be added with the port number read from OCT table
 *                  this port number is set with CMDC/CORE for CMDC server Address
 *                  CMDC server reuses the SCGW server IP Address as CMDC IP Address
 *
 *  Parameters    : OCT_SERVER_TYPE oct_server_type
 *                : USHORT *offset
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CLIENT_GetServerPortOffset (_in_ OCT_SERVER_TYPE oct_server_type, _out_ USHORT *offset)
{
    STATUS status = ERROR;
#ifdef CLIENT_OCT_SERVER_INFO_ORDER
    #ifdef CLIENT_SERVER_PORT_OFFSET
        OCT_SERVER_TYPE server_type[] = CLIENT_OCT_SERVER_INFO_ORDER;
        USHORT offset_val[] = CLIENT_SERVER_PORT_OFFSET;
        USHORT server_index = 0;
        for (server_index = 0; server_index < (sizeof(server_type)/sizeof(OCT_SERVER_TYPE)); server_index++)
        {
            if (server_type[server_index] == oct_server_type)
            {
                *offset = offset_val[server_index];
                status = OK;
                break;
            }
        }
    #endif
#endif
    return status;
}

/*******************************************************************************
 *  Function Name   : CLIENT_GetDefaultOCTServerInfo
 *  Description     : To get default server info.
 *
 *  Parameters      : LONG serverInfo
 *                    void *serverInfo
 *  Returns         : On success - OK
 *                    otherwise  - ERROR
 *
 ******************************************************************************/
STATUS CLIENT_GetDefaultOCTServerInfo(LONG oct_server_type,
    void *serverInfo)
{
    STATUS status = ERROR;
    OCT_SERVER_INFO * temp_serverInfo = NULL;

    if (serverInfo != NULL)
    {
        temp_serverInfo = (OCT_SERVER_INFO *)serverInfo;

#ifdef FEATURE_OPEN_APP_SUPPORT
       if(oct_server_type == SERVER_TYPE_SAC_SCGW)
       {
           status = GetServerInfoFromClientcfg(CLIENT_CONFIG_FILE_NAME, oct_server_type, temp_serverInfo);
       }
#endif /* FEATURE_OPEN_APP_SUPPORT */
        if(status != OK)
        {
#ifdef CLIENT_OCT_SERVER_INFO_ORDER
#ifdef CLIENT_DEFAULT_OCT_SERVERS_INFO
            UBYTE client_server_index = SERVER_TYPE_INVALID;
            OCT_SERVER_INFO server_info[] = CLIENT_DEFAULT_OCT_SERVERS_INFO;

            status =
                CLIENT_GetOCTServerClientIndex(oct_server_type,
                                               &client_server_index);
            if (status == OK)
            {
                memcpy(temp_serverInfo->serverName,
                       (const UBYTE *) server_info[client_server_index].serverName,
                       sizeof(server_info[client_server_index].serverName));
                memcpy(temp_serverInfo->portNumber,
                       (const UBYTE *) server_info[client_server_index].portNumber,
                       sizeof(server_info[client_server_index].portNumber));
            }
#endif /* CLIENT_DEFAULT_OCT_SERVERS_INFO */
#endif /* CLIENT_OCT_SERVER_INFO_ORDER */
        }
    }

    return status;
}

/*******************************************************************************
 *  Function Name   : CLIENT_EnableVolumeCompensation
 *  Description     : This function provides whether volume compensation feature is enabled or not
 *
 *  Changes     :
 *  Parameters  : void
 *  Returns     : Boolean
 *
 ******************************************************************************/
BOOLEAN CLIENT_IsVolumeCompensationEnabled(void)
{
    BOOLEAN ret = FALSE;

#ifdef CLIENT_VOLUME_COMPENSATION_ENABLED
    ret = CLIENT_VOLUME_COMPENSATION_ENABLED;
#endif

    return ret;
}

/*******************************************************************************
 *  Function Name   : CLIENT_IsSoftwareDownloadNotificationReq
 *  Description     : To get the maximum duration for which STB can be kept in
 *                    passive standby.
 *
 *
 *  Changes     :
 *  Parameters  : void
 *  Returns     : BOOLEAN
 ******************************************************************************/
BOOLEAN CLIENT_IsSoftwareDownloadNotificationReq(void)
{
    BOOLEAN status = FALSE;

#ifdef CLIENT_IS_SW_DWLD_NOTIFICATION_REQ
    status = CLIENT_IS_SW_DWLD_NOTIFICATION_REQ;
#endif

    return status;
}

/*****************************************************************************
*
* Function Name :   CLIENT_GetONSFlashStorageContentTag
* Description   :   Get the content tag for the storage type flash which
*                   specifies the type of the information stored in flash for
*                   a stored other network service
*
* Parameters    :   None
*
* Returns       :   ONS_CONTENT_TAG - Content Tag
*
*****************************************************************************/
ONS_CONTENT_TAG CLIENT_GetONSFlashStorageContentTag(void)
{
    ONS_CONTENT_TAG content_tag = ONS_CONTENT_TAG_1;

#ifdef CLIENT_ONS_FLASH_STORAGE_CONTENT_TAG
    content_tag = CLIENT_ONS_FLASH_STORAGE_CONTENT_TAG;
#endif

    return content_tag;
}

/*********************************************************************
 *  Function Name:  CLIENT_IsStorageDeviceInfoEnabled
 *  Description:    This function says that storage device info stored in NVRAM or not.
 *
 *  Changes:
 *  Parameters:     VOID
 *
 *  Returns         : BOOLEAN
 *                      TRUE - If enabled
 *                      FALSE -If disabled
 *********************************************************************/
BOOLEAN CLIENT_IsStorageDeviceInfoEnabled(void)
{
    BOOLEAN ret = FALSE;

#ifdef CLIENT_STORAGE_DEVICE_INFO_ENABLED
    ret = CLIENT_STORAGE_DEVICE_INFO_ENABLED;
#endif
    return ret;
}

/**************************************************************************
 *  Function Name   :  CLIENT_IsUserProfileEnabled
 *  Description     :  This function says that UserMultiProfile info stored
 *                     in NVRAM or not.
 *  Changes         :
 *  Parameters      :     VOID
 *
 *  Returns         : BOOLEAN
 *                      TRUE - If enabled
 *                      FALSE -If disabled
 *************************************************************************/
BOOLEAN CLIENT_IsUserProfileEnabled(void)
{
    BOOLEAN is_enabled = FALSE;

#ifdef FEATURE_OPEN_APP_SUPPORT
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    static bool is_client_config_read  = FALSE;

    if (is_client_config_read == FALSE)
    {
        if (OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
        {
            if (SYSTEMCONFIG_GetBooleanValue(file_handle,
                    "CLIENT_USER_PROFILE_SUPPORT",
                    "MULTI_USER_PROFILE_ENABLED",
                    &is_enabled)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                is_enabled = FALSE;
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_IsUserProfileEnabled",
                            "#### Error #### unable to read MULTI_USER_PROFILE_ENABLED from the config file"));
            }
        }
        is_client_config_read = TRUE;
        f_is_user_profile_enabled = is_enabled;
    }
    else
    {
        is_enabled = f_is_user_profile_enabled;
    }
#elif defined CLIENT_USER_PROFILE_SUPPORTED
#if !defined CLIENT_NVRAM_USER_PROFILE_PROPERTY_LIST_ORDER || !defined  EPGE_NV_MAX_PROFILE_CONFIG_BYTES
#error "CLIENT_NVRAM_USER_PROFILE_PROPERTY_LIST_ORDER and EPGE_NV_MAX_PROFILE_CONFIG_BYTES should be defined for user profile"
#endif
    is_enabled = CLIENT_USER_PROFILE_SUPPORTED;
#endif

    return is_enabled;
}

/*********************************************************************
 *  Function Name   :   CLIENT_GetActiveToPassiveStandbyDuration
 *  Description     :   Get the min time duration for which STB shall
 *                      wait before entering into passive standby mode.
 *
 *  Changes         :
 *  Parameters      :   void
 *
 *  Returns         :   ULONG duration(in sec)
 *********************************************************************/
ULONG CLIENT_GetActiveToPassiveStandbyDuration(void)
{
    ULONG duration = 0;

#ifdef CLIENT_ACTIVE_TO_PASSIVE_STANDBY_DURATION
    duration = CLIENT_ACTIVE_TO_PASSIVE_STANDBY_DURATION;
#endif

#ifdef CLIENT_IDLE_DURATION_BEFORE_ENTERING_PASSIVE_STANDBY
#error "This macro has been replaced with CLIENT_ACTIVE_TO_PASSIVE_STANDBY_DURATION "
#endif

    return duration;
}

/***********************************************************************
 *  Function Name   : CLIENT_IsPassiveStandbyEnabled
 *  Description     : API to know whether passive standby is enabled by default
 *                    or not.
 *  Changes         :
 *  Parameters      : void
 *
 *  Returns         : BOOLEAN
 *                      TRUE - If enabled
 *                      FALSE -If not enabled
 ***********************************************************************/
BOOLEAN CLIENT_IsPassiveStandbyEnabled(void)
{
    BOOLEAN ret = TRUE;

#ifdef CLIENT_DEFUALT_PASSIVE_STANDBY_ENABLED
    ret = CLIENT_DEFUALT_PASSIVE_STANDBY_ENABLED;
#endif

    return ret;
}

/*******************************************************************************
 *  Function Name:  CLIENT_GetDefaultScreenSaverSettings
 *  Description:    This function returns default screen saver settings.
 *
 *  Parameters: scr_saver_settings : Client default screen saver settings returned.
 *
 ******************************************************************************/
void CLIENT_GetDefaultScreenSaverSettings(
    _out_ APPMGR_SCREENSAVER_SETTINGS *scr_saver_settings)
{
#ifdef CLIENT_DEFAULT_SCREENSAVER_SETTINGS
    APPMGR_SCREENSAVER_SETTINGS def_scr_saver_settings =
        CLIENT_DEFAULT_SCREENSAVER_SETTINGS;
#else
    APPMGR_SCREENSAVER_SETTINGS def_scr_saver_settings = { TRUE, 10, 0 };
#endif

    /* scr_saver_settings is not checked for NULL, as it is used in AppEngine only,
       and is expected not to call with NULL. */
    memcpy(scr_saver_settings, &def_scr_saver_settings,
           sizeof(APPMGR_SCREENSAVER_SETTINGS));
}

/******************************************************************************
 *  Function Name : CLIENT_getDefaultMuticastAddressList
 *  Description   : returns the default multicast addresses information
 *                 If configuration document or OCT support is not there in any of IPTV project then
 *                 engine needs to configure the default EMM and SI multicast address with core.
 *  Parameters    : address_index
 *  Changes       :
 *  Returns       : PROVISION_INFORMATION [] ,prov_info_type
 *
 *****************************************************************************/
STATUS CLIENT_getDefaultMuticastAddressList(_in_ USHORT multicast_info_index,
    _out_ USHORT *prov_info_type, _out_ PROVISION_INFORMATION *prov_info)
{
    STATUS status = ERROR;
#ifdef CLIENT_DEFAULT_MULTICAST_ADDRESS_INFO
    USHORT address_index = 0;
    if (multicast_info_index <=
        sizeof(f_Ipmulticast_info) / sizeof(CLIENT_IP_MULTICAST_ADDRESS_INFO))
    {
        status = OK;

        *prov_info_type = f_Ipmulticast_info[multicast_info_index].info_type;

        prov_info->ip_info_list.index =
            f_Ipmulticast_info[multicast_info_index].ip_group_info.index;
        prov_info->ip_info_list.size =
            f_Ipmulticast_info[multicast_info_index].ip_group_info.size;

        prov_info->ip_info_list.addr_list =
            &(f_Ipmulticast_info[multicast_info_index].ip_group_info.addr_list);

        for (address_index = 0;
             address_index < EPGE_MAX_IP_DEFAULT_MULTICAST_ADDR_LIST_SIZE;
             address_index++)
        {
            prov_info->ip_info_list.addr_list[address_index].port =
                f_Ipmulticast_info[multicast_info_index].ip_group_info.addr_list[address_index].port;
            prov_info->ip_info_list.addr_list[address_index].ipaddr.type =
                f_Ipmulticast_info[multicast_info_index].ip_group_info.addr_list[address_index].ipaddr.type;

            if (prov_info->ip_info_list.addr_list[address_index].ipaddr.type ==
                IPV4_ADDRESS_TYPE)
            {
                prov_info->ip_info_list.addr_list[address_index].ipaddr.address.
                    IPv4_Address =
                    f_Ipmulticast_info[multicast_info_index].ip_group_info.addr_list[address_index].ipaddr.IPv4_Address;
            }
            else if (prov_info->ip_info_list.addr_list[address_index].ipaddr.
                     type == IPV6_ADDRESS_TYPE)
            {
                memcpy(&(prov_info->ip_info_list.addr_list[address_index].ipaddr.address.IPv6_Address[0]),
                       &(f_Ipmulticast_info[multicast_info_index].ip_group_info.addr_list[address_index].ipaddr.IPv6_Address[0]),
                       sizeof(UBYTE) * IPV6_ADDRESS_LENGTH);
            }
            else
            {
                status = ERROR;
            }
        }
    }
#endif

    return status;
}

/******************************************************************************
 *  Function Name : CLIENT_getNumOfDefaultMulticastAddress
 *  Description   : returns the default multicast addresses count
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : count
******************************************************************************/
USHORT CLIENT_getNumOfDefaultMulticastAddress(void)
{
    USHORT address_count = 0;

#ifdef CLIENT_DEFAULT_MULTICAST_ADDRESS_INFO
    address_count =
        sizeof(f_Ipmulticast_info) / sizeof(CLIENT_IP_MULTICAST_ADDRESS_INFO);
#endif

    return address_count;
}

/******************************************************************************
 *  Function Name : CLIENT_GetDefaultValidationMode
                    To enable validation check CLIENT_DEFAULT_VALIDATION_MODE should be 1,
                    else to disable CLIENT_DEFAULT_VALIDATION_MODE should be 0.
 *  Description   : returns the default Validation mode.
 *
 *  Parameters    : NONE
 *  Changes       :
 *  Returns       : UBYTE - Validation Mode.
******************************************************************************/
UBYTE CLIENT_GetDefaultValidationMode(void)
{
    UBYTE validation_mode = 0;

#ifdef CLIENT_DEFAULT_VALIDATION_MODE
    validation_mode = CLIENT_DEFAULT_VALIDATION_MODE;
#endif

    return validation_mode;
}

/******************************************************************************
 *  Function Name : CLIENT_GetDefaultFrontEndType
 *  Description   : Get the default front end type,gets the multiple values as
 *                  well when box needs support multiple frontends as default.
 *                  Hybrid frontend can be defined as
 *                  CLIENT_DEFAULT_FRONT_END_TYPE {SATELLITE_FRONTEND,IP_FRONTEND}.
 *
 *  Parameters    : _out_ UBYTE *num_front_end , _out_ ULONG **default_front_end_type
 *  Returns       : void.
******************************************************************************/
void CLIENT_GetDefaultFrontEndType(_out_ UBYTE *num_front_end,
    _out_ ULONG **default_front_end_type)
{
#ifdef CLIENT_DEFAULT_FRONT_END_TYPE
    static ULONG front_end_type[] = CLIENT_DEFAULT_FRONT_END_TYPE;
#else
    /*Old behaviour is being retained i.e when client macro is not defined this
       will return SATELLITE_FRONTEND as default frontend type */
    static ULONG front_end_type[] = { SATELLITE_FRONTEND };
#endif
    if ((num_front_end != NULL) && (default_front_end_type != NULL))
    {
        *num_front_end = NELEMENTS(front_end_type);
        *default_front_end_type = front_end_type;
    }
}

/******************************************************************************
 *  Function Name : CLIENT_GetDefaultInstallationMode
 *  Description   : Get the default Installation Mode,gets the default intsallation
 *                  mode in which the box will boot up.
 *                  Hybrid Installation can be defined as
 *                  CLIENT_DEFAULT_INSTALLATION_MODE HYBRID_MODE.
 *
 *  Parameters    : NONE
 *  Returns       : USHORT - Default Installation Mode.
******************************************************************************/
USHORT CLIENT_GetDefaultInstallationMode(void)
{
#ifdef CLIENT_DEFAULT_INSTALLATION_MODE
    static USHORT installation_mode = CLIENT_DEFAULT_INSTALLATION_MODE;
#else
    static USHORT installation_mode = INVALID_MODE;
#endif

    return installation_mode;
}

/******************************************************************************
 *  Function Name : CLIENT_GetDhcpVendorClassId
 *  Description   : Gets the vendor class id set for
 *                  each installation mode.
 *                  DHCP Vendor class ID can be defined as
 *                  CLIENT_DEFAULT_INSTALLATION_MODE {IP_MODE,"NDS:METRO:STB"}
 *
 *  Parameters    : NONE
 *  Returns       : USHORT - Default Installation Mode.
******************************************************************************/
void CLIENT_GetDhcpVendorClassId(_out_ DHCP_VENDOR_CLASS_ID_INFO *dhcpVendorClassId,_in_ USHORT installation_mode)
{
    UBYTE index = 0;
    UBYTE num_iface_index = 0;

    for ( index = 0; index < (sizeof(dhcp_VendorClassId)/sizeof(DHCP_VENDOR_CLASS_ID_INFO)); ++index )
    {
        if (dhcp_VendorClassId[index].installationMode == installation_mode )
        {
            for ( num_iface_index=0;num_iface_index<MAX_NUM_COEXISTING_NW_INTERFACES;++num_iface_index)
            {
                strcpy(dhcpVendorClassId->dhcp_Vendor_class_id[num_iface_index],dhcp_VendorClassId[index].dhcp_Vendor_class_id[num_iface_index]);
                strcpy(dhcpVendorClassId->nw_iface_name[num_iface_index],dhcp_VendorClassId[index].nw_iface_name[num_iface_index]);
            }

        }
    }
}


/******************************************************************************
 *  Function Name : CLINET_IsFavouriteLCNSupportEnabled
 *  Description   : To check whether favourite LCN support is enabled or not.
 *  Parameters    : NONE
 *  Changes       :
 *  Returns       : TRUE - Enabled.
 *                  FALSE - Disabled.
******************************************************************************/
BOOLEAN CLIENT_IsFavouriteLCNSupportEnabled(void)
{
    BOOLEAN is_enabled = FALSE;

#ifdef CLIENT_FAVOURITE_CHAN_NUM_RANGE
    is_enabled = TRUE;
#endif

    return is_enabled;
}

BOOLEAN CLIENT_IsDynamicNITSigningEnabled(void)
{
    BOOLEAN is_enabled = FALSE;

#ifdef CLIENT_PASS_PHRASE_APPLICABLE_TABLE_TYPES
    if (CLIENT_PASS_PHRASE_APPLICABLE_TABLE_TYPES & NIT_TABLE_SIGNING)
    {
        is_enabled = TRUE;
    }
#endif

    return is_enabled;
}

BOOLEAN CLIENT_IsDynamicBATSigningEnabled(void)
{
    BOOLEAN is_enabled = FALSE;

#ifdef CLIENT_PASS_PHRASE_APPLICABLE_TABLE_TYPES
    if (CLIENT_PASS_PHRASE_APPLICABLE_TABLE_TYPES & BAT_TABLE_SIGNING)
    {
        is_enabled = TRUE;
    }
#endif

    return is_enabled;
}

STATUS CLIENT_GetNITPassphraseByteIndexOfCard(_in_out_ UBYTE *num_of_list, _out_ CARD_BYTE_INDEX *card_byte_index)
{
    STATUS  status = ERROR;
#ifdef CLIENT_NIT_PASS_PHRASE_BYTE_INDEX_IN_CARD
    UBYTE   loop_cnt  = 0;
    UBYTE   nit_card_byte_index[EPGE_NV_MAX_PASS_PHRASE_COUNT][EPGE_NV_MAX_PASS_PHRASE_COUNT] = CLIENT_NIT_PASS_PHRASE_BYTE_INDEX_IN_CARD;

    for (loop_cnt = 0;
        loop_cnt < *num_of_list && loop_cnt < EPGE_NV_MAX_PASS_PHRASE_COUNT;
        loop_cnt++)
    {
        memcpy(card_byte_index[loop_cnt].byte_index,
            &nit_card_byte_index[loop_cnt], EPGE_NV_MAX_MODIFIABLE_PASS_PHRASE_BYTES);
    }

    *num_of_list = loop_cnt;
    status = OK;
#endif

    return status;
}

STATUS CLIENT_GetBATPassphraseByteIndexOfCard(_in_out_ UBYTE *num_of_list, _out_ CARD_BYTE_INDEX *card_byte_index)
{
    STATUS  status = ERROR;
#ifdef CLIENT_BAT_PASS_PHRASE_BYTE_INDEX_IN_CARD
    UBYTE   loop_cnt  = 0;
    UBYTE   bat_card_byte_index[EPGE_NV_MAX_PASS_PHRASE_COUNT][EPGE_NV_MAX_PASS_PHRASE_COUNT] = CLIENT_BAT_PASS_PHRASE_BYTE_INDEX_IN_CARD;

    for (loop_cnt = 0;
        loop_cnt < *num_of_list && loop_cnt < EPGE_NV_MAX_PASS_PHRASE_COUNT;
        loop_cnt++)
    {
        memcpy(card_byte_index[loop_cnt].byte_index,
            &bat_card_byte_index[loop_cnt], EPGE_NV_MAX_MODIFIABLE_PASS_PHRASE_BYTES);
    }

    *num_of_list = loop_cnt;
    status = OK;
#endif

    return status;
}

/******************************************************************************
 *  Function Name : CLIENT_GetDVBCharSetPrefix
 *  Description   : Get the DVB Charset prefix to be set with core.
 *                  It will prepend the prefix to all the SI data
 *  Parameters    : UBYTE *char_set
 *  Changes       :
 *  Returns       : STATUS - OK- if Defult DVB charset prefix is defined.
 *                           Error- if Defult DVB charset prefix is not defined.
******************************************************************************/
STATUS CLIENT_GetDVBCharSetPrefix(_out_ UBYTE *char_set)
{
    STATUS status = ERROR;
#ifdef CLIENT_DEFAULT_DVB_CHARSET_PREFIX
    *char_set = CLIENT_DEFAULT_DVB_CHARSET_PREFIX;
    status = OK;
#endif
    return status;
}

/******************************************************************************
 *
 *  Function Name : CLIENT_ DisablePrivateDataSpecifier
 *  Description   : returns TRUE if private data specifier needs to be disabled with
 *                  CORE else returns FALSE.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : TRUE/FALSE
 *
******************************************************************************/
BOOLEAN CLIENT_DisablePrivateDataSpecifier(void)
{
    BOOLEAN disabled = FALSE;
#ifdef CLIENT_DISABLE_PRIVATE_DATA_SPECIFIER
    disabled = CLIENT_DISABLE_PRIVATE_DATA_SPECIFIER;
#endif
    return disabled;
}

/******************************************************************************
 *  Function Name : CLIENT_GetCommonServiceGenreValue
 *
 *  Description   :  Query the client specific common service genre values.
 *                   Note: By default, the value will be 0x01.
 *
 *  Parameters    : ULONG *genre_value
 *
 *  Returns       : STATUS - OK- if common service genre value is defined.
 *                           Error- if common service genre value is not defined.
******************************************************************************/
STATUS CLIENT_GetCommonServiceGenreValue(_out_ ULONG *genre_value)
{
    STATUS status = ERROR;
#ifdef CLIENT_COMMON_SERV_GENRE_VALUE
    status = OK;
    *genre_value = CLIENT_COMMON_SERV_GENRE_VALUE;
#else
    *genre_value = SERV_GENRE_TYPE_COMMON;
#endif
    return status;
}

/******************************************************************************
 *
 *  Function Name : CLIENT_GetGenreDescriptorTag
 *  Description :  Query the client specific genre descriptor tag.
 *                       For NDS Head end the Genre Descriptor Tag value is 0XCC
 *                       For Embratel Head end the Genre Descriptor Tag value is 0X54
 *          Note: The default value will be 0xCC, NDS Head End.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : UBYTE
 *
******************************************************************************/
UBYTE CLIENT_GetGenreDescriptorTag(void)
{
    UBYTE genre_tag = 0XCC;
#ifdef CLIENT_GENRE_DESC_TAG
    genre_tag = CLIENT_GENRE_DESC_TAG;
#endif
    return genre_tag;
}

/************************************************************************/
/* Function Name: CLIENT_GetSEConfigParams                              */
/*                                                                      */
/* Description  : This function returns project specific values for     */
/*                Statistics Engine configuration, defined in Client.h. */
/*                                                                      */
/* Parameters   : se_config_params: Statistics Engine configuration.    */
/*                                                                      */
/* Returns      : STATUS    - OK                                        */
/*                                                                      */
/************************************************************************/
STATUS CLIENT_GetSEConfigParams(STAT_ENG_CONFIG_PARAMS *se_config_params)
{
    STATUS status = OK;

    memset(se_config_params, 0, ((size_t)(sizeof(STAT_ENG_CONFIG_PARAMS))) );
    if(!f_se_config_loaded)
    {
        GetSEConfigurations();
        f_se_config_loaded = true;
    }
    *se_config_params = f_client_se_config_param;

    return status;
}

/************************************************************************/
/* Function Name: CLIENT_GetSEServiceSuppressionList                    */
/*                                                                      */
/* Description  : This function returns project specific values for     */
/*                Statistics Engine service suppression lists  as       */
/*................defined in Client.h. .................................*/
/*................NOTE:size = 0 implies no suppression list is defined .*/
/*                                                                      */
/* Parameters   : se_config_params: Statistics Engine configuration.    */
/*                                                                      */
/* Returns      : STATUS    - OK                                        */
/*                                                                      */
/************************************************************************/
STATUS CLIENT_GetSEServiceSuppressionList(STAT_ENG_SERVICE_SUPPRESSION_LIST *se_service_suppression_list)
{
    STATUS status = OK;

    if(!f_se_config_loaded)
    {
        GetSEConfigurations();
        f_se_config_loaded = true;
    }

    *se_service_suppression_list = f_se_serv_suppression_list;

    return status;
}

/************************************************************************/
/* Function Name: CLIENT_GetSEGenreSuppressionList                      */
/*                                                                      */
/* Description  : This function returns project specific values for     */
/*                Statistics Engine genre suppression lists  as         */
/*................defined in Client.h...................................*/
/*................NOTE:size = 0 implies no suppression list is defined .*/
/*                                                                      */
/* Parameters   : se_config_params: Statistics Engine configuration.    */
/*                                                                      */
/* Returns      : STATUS    - OK                                        */
/*                                                                      */
/************************************************************************/
STATUS CLIENT_GetSEGenreSuppressionList(STAT_ENG_GENRE_SUPPRESSION_LIST *se_genre_suppression_list)
{
    STATUS status = OK;

    if(!f_se_config_loaded)
    {
        GetSEConfigurations();
        f_se_config_loaded = true;
    }

    *se_genre_suppression_list = f_se_genre_suppression_list;

    return status;
}

/************************************************************************/
/* Function Name: CLIENT_GetSEServiceTypeSuppressionList                      */
/*                                                                      */
/* Description  : This function returns project specific values for     */
/*                Statistics Engine service type suppression lists  as         */
/*................defined in Client.h...................................*/
/*................NOTE:size = 0 implies no suppression list is defined .*/
/*                                                                      */
/* Parameters   : se_config_params: Statistics Engine configuration.    */
/*                                                                      */
/* Returns      : STATUS    - OK                                        */
/*                                                                      */
/************************************************************************/
STATUS CLIENT_GetSEServiceTypeSuppressionList(STAT_ENG_SERVICE_TYPE_SUPPRESSION_LIST *se_service_type_suppression_list)
{
    STATUS status = OK;

    if(!f_se_config_loaded)
    {
        GetSEConfigurations();
        f_se_config_loaded = true;
    }

    *se_service_type_suppression_list = f_se_service_type_suppression_list;

    return status;
}

/****************************************************************************/
/* Function Name: CLIENT_GetSEAllGenreCombinations                          */
/*                                                                          */
/* Description  : This function returns project specific values for         */
/*                all possible valid genre combinations                     */
/*................defined in Client.h                                       */
/*                NOTE:status = ERROR implies genre combos are NOT defined  */
/*                                                                          */
/* Parameters   : se_all_genre_combos: Holds all the combos as in client.h  */
/*                size : Array size                                         */
/*                                                                          */
/* Returns      : STATUS    - OK/ERROR                                      */
/*                                                                          */
/****************************************************************************/
STATUS CLIENT_GetSEAllGenreCombinations(STAT_ENG_GENRE_COMBOS *se_all_genre_combos, UBYTE *size)
{
    STATUS status = ERROR;
#ifdef CLIENT_SE_GENRE_COMBINATIONS
    UBYTE main_genres_count, sub_genres_count = 0;

    *size = NELEMENTS(f_se_all_genres);

    for(main_genres_count=0; main_genres_count<*size;main_genres_count++)
    {
        se_all_genre_combos[main_genres_count].main_genre = f_se_all_genres[main_genres_count].main_genre;
        se_all_genre_combos[main_genres_count].no_of_subgenres = f_se_all_genres[main_genres_count].no_of_subgenres;

        for(sub_genres_count=0; sub_genres_count<f_se_all_genres[main_genres_count].no_of_subgenres;sub_genres_count++)
        {
            se_all_genre_combos[main_genres_count].subgenres[sub_genres_count] = f_se_all_genres[main_genres_count].subgenres[sub_genres_count];
        }
    }
    status =OK;
#endif
    return status;
}

/****************************************************************************/
/* Function Name: CLIENT_GetAllSDTAcquisitionTimeout                        */
/*                                                                          */
/* Description  : This function returns project specific value for          */
/*                timeout from Client.h defined to acquire all              */
/*                SDTs as per NIT                                           */
/*                                                                          */
/* Parameters   : None                                                      */
/*                                                                          */
/* Returns      : ULONG    - value of timeout in seconds                    */
/*                                                                          */
/****************************************************************************/
ULONG CLIENT_GetAllSDTAcquisitionTimeout(void)
{
    ULONG timeout = 60;

#ifdef CLIENT_SE_ALL_SDT_ACQUISITION_TIMEOUT
    timeout = CLIENT_SE_ALL_SDT_ACQUISITION_TIMEOUT;
#endif

    return timeout;
}

/************************************************************************/
/* Function Name: CLIENT_GetAutoFavSuppressedServiceTypes               */
/*                                                                      */
/* Description  : This function returns Service Types that are not to   */
/*                be considered for Auto Favourites.                    */
/*                                                                      */
/* Parameters   : supp_svc_types: Suppressed Service Types for Auto Fav.*/
/*                                                                      */
/* Returns      : STATUS    - OK                                        */
/*                                                                      */
/************************************************************************/
STATUS CLIENT_GetAutoFavSuppressedServiceTypes(
    _out_ AUTOFAV_SUPPRESSED_SVC_TYPES *supp_svc_types)
{
    STATUS status = OK;

#ifdef CLIENT_AUTOFAV_SUPPRESSED_SVC_TYPES
    AUTOFAV_SUPPRESSED_SVC_TYPES client_autofav_supp_svc_types =
        CLIENT_AUTOFAV_SUPPRESSED_SVC_TYPES;
    *supp_svc_types = client_autofav_supp_svc_types;
#else
    supp_svc_types->num_svc_types = 0;
#endif

    return status;
}

/******************************************************************************
 *  Function Name : CLIENT_GetSubtitleTypePreference

 *  Description   :  Function to get the Subtitle
 *
 *  Parameters    : NONE
 *  Returns       : SUBTITLE_TYPE_PREF  value
******************************************************************************/
SUBTITLE_TYPE_PREF CLIENT_GetSubtitleTypePreference(void)
{
    SUBTITLE_TYPE_PREF sub_type_pref = SUB_TYPE_PREF_NOT_SET;
#ifdef CLIENT_SUBTITLE_TYPE_PREFERENCE
    sub_type_pref = CLIENT_SUBTITLE_TYPE_PREFERENCE;
#endif
    return sub_type_pref;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetTargetedPushGroupNameSource
 *  Description   : returns the Group name source for targeted Xpush
 *  Parameters    : none
 *  Changes       :
 *  Returns       : PUSH_GROUP_NAME_SOURCE value
 *
 ******************************************************************************/
PUSH_GROUP_NAME_SOURCE CLIENT_GetTargetedPushGroupNameSource(void)
{
    PUSH_GROUP_NAME_SOURCE name_source = PUSH_GROUP_NAME_SOURCE_EMM;

#ifdef CLIENT_TARGETTED_PUSH_GROUP_NAME_SOURCE
    name_source = CLIENT_TARGETTED_PUSH_GROUP_NAME_SOURCE;
#endif

    return name_source;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_DefaultReturnPathConfiguration
 *  Description   : returns the Default ReturnPath Configuration
 *
 *  Parameters    : void *rpath_config
 *  Changes       :
 *  Returns       : OK
 *                  ERROR
 *
 ******************************************************************************/
STATUS CLIENT_DefaultReturnPathConfiguration(
    _out_ void *rpath_config)
{
    STATUS status = ERROR;

#ifdef CLIENT_RETURNPATH_CONFIG
    PERSISTENT_RETURNPATH_CONFIG* temp_rpath_config = NULL;
    if (rpath_config != NULL)
    {
        temp_rpath_config = (PERSISTENT_RETURNPATH_CONFIG *)rpath_config;
        PERSISTENT_RETURNPATH_CONFIG client_default_rpath_config =
            CLIENT_RETURNPATH_CONFIG;
        temp_rpath_config->port_index = client_default_rpath_config.port_index;
        temp_rpath_config->device_type = client_default_rpath_config.device_type;
        status = OK;
    }
#endif

    return status;
}

/*******************************************************************************
 *  Function Name   : CLIENT_IsEITScheduleNotificationDisabled
 *  Description     : To know if CORE should post EV_NEW_EIT_SCH_SUB_TABLE.
 *                    Based on this Client configuration CORE would be informed
 *                    whether to post this event to Application or not.
 *
 *  Parameters      : NONE
 *
 *  Returns         : BOOLEAN
 *                      TRUE    -   If disabled
 *                      FALSE   -   If enabled.
 ******************************************************************************/
BOOLEAN CLIENT_IsEITScheduleNotificationDisabled(void)
{
    BOOLEAN is_eit_sch_disabled = TRUE;

#ifdef CLIENT_DISABLE_EIT_SCH_NOTIFICATION
    is_eit_sch_disabled = CLIENT_DISABLE_EIT_SCH_NOTIFICATION;
#endif

    return is_eit_sch_disabled;
}

/*******************************************************************************
*  Function Name : CLIENT_GetUnsubscribedTableInformation
*  Description   : The below function is used to get the table masks for
*   unsubscribing table acquisition notification from core.For example
*   projects needs to unsubscribing table acquisition notification
*   only for SDT or SDT and EITSC should be defined as below
*
*  SDT only :
*  table_info = UNSUBSCRIBE_TABLE_ACQ_NOTIFICATION_SDT
*  SDT and EITSC:
*  table_info = (UNSUBSCRIBE_TABLE_ACQ_NOTIFICATION_SDT  |
*                 UNSUBSCRIBE_TABLE_ACQ_NOTIFICATION_EITSC)
*
*  Parameters    : none
*  Changes       :
*  Returns       : table mask value
*
******************************************************************************/
ULONG CLIENT_GetUnsubscribedTableInformation(void)
{
    ULONG table_info = UNSUBSCRIBE_TABLE_ACQ_NOTIFICATION_NONE;

#ifdef CLIENT_UNSUBSCRIBE_TABLE_ACQ_INFORMATION
    table_info = CLIENT_UNSUBSCRIBE_TABLE_ACQ_INFORMATION;
#endif

    return table_info;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetDefaultBackgroundColour
 *  Description   : returns the Default back ground color configuration
 *
 *  Parameters    : colour_config   Pointer to the OSDYUVCOLOUR structure.
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void CLIENT_GetDefaultBackgroundColour(_out_ OSDYUVCOLOUR *colour_config)
{
#ifdef CLIENT_DEFAULT_BACKGROUND_COLOUR
    OSDYUVCOLOUR bg_colour = CLIENT_DEFAULT_BACKGROUND_COLOUR;
#else
    OSDYUVCOLOUR bg_colour = { 24, 128, 128, 0xD8 };    /* light grey. */
#endif

    *colour_config = bg_colour;
}

/*******************************************************************************
 *
 *  Function Name   : CLIENT_IsKeepDisplayFormatInPIGWindow
 *  Description     : Projects can configure whether Display format has to be applied in PIG window
 *  Parameters      : none
 *  Changes         :
 *  Returns         : BOOLEAN
 *                  TRUE    -   If Display format has to be enabled/applied in PIG window
 *                  FALSE   -   If Display format should not be applied in PIG window
 ******************************************************************************/
BOOLEAN CLIENT_IsKeepDisplayFormatInPIGWindow(void)
{
    BOOLEAN is_keep_display_format_in_PIG = FALSE;

#ifdef CLIENT_ENABLE_DISPLAY_FORMAT_FOR_MINIMIZED_VIDEO_WITHIN_EPG
    is_keep_display_format_in_PIG =
        CLIENT_ENABLE_DISPLAY_FORMAT_FOR_MINIMIZED_VIDEO_WITHIN_EPG;
#endif

    return is_keep_display_format_in_PIG;
}

/*******************************************************************************
 *  Function Name : CLIENT_GetStaticRecordedProgramCatalogInfo
 *  Description   : returns the filter and sort data for the static recorded
 *                  program catalog creation. E.g:
 *                  CLIENT_STATIC_RECORDED_PROG_CATALOG_INFO {E_XFILTER_RECORDED_DOWNLOADED,
 *                  XSORT_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START}
 *
 *  Parameters    : _out_ filter_type, _out_ sort_type
 *  Changes       :
 *  Returns       : void
 ******************************************************************************/
void CLIENT_GetStaticRecordedProgramCatalogInfo(_out_ int *filter_type,
    _out_ int *sort_type)
{
#ifdef CLIENT_STATIC_RECORDED_PROG_CATALOG_INFO
    CATALOG_VIEW_INFO recorded_catalog =
        CLIENT_STATIC_RECORDED_PROG_CATALOG_INFO;
    *filter_type = recorded_catalog.filter_type;
    *sort_type = recorded_catalog.sort_type;
#else
    *filter_type = E_XFILTER_RECORDED;
    *sort_type = E_XSORT_TIME;
#endif
}

/*********************************************************************
 *  Function Name   :   CLIENT_GetDefaultVODAssetEncodingType
 *  Description     :   Returns the default encoding type supported by STB for
 *                      VOD Asset.
 *  Reason          :   Engine expects strings to be in UNICODE format from EPG
 *                      while booking an VOD event and converts it to DVB string
 *                      to store in persistent memory.
 *                      In case asset name is of Latin (2/5/7) charset, and if it
 *                      has only chars those are shared by other latin charset.
 *                      It is difficult to find the proper charset of the string.
 *                      This is the reason why this macro should be defined for the
 *                      projects who are using Latin (2/5/7) charset for VOD asset.
 *
 *  Parameters      :   void
 *
 *  Returns         :   USHORT encoding type
 *********************************************************************/
USHORT CLIENT_GetDefaultVODAssetEncodingType(void)
{
    USHORT encoding_type = CHARSET_ANSI;

#ifdef CLIENT_DEFAULT_VOD_ASSET_ENCODING_TYPE
    encoding_type = CLIENT_DEFAULT_VOD_ASSET_ENCODING_TYPE;
#endif

    return encoding_type;
}

/*********************************************************************
 *  Function Name   :   CLIENT_EMMBasedBouquetOffset
 *  Description     :   Returns the EMM based Bouquet offset.
 *
 *  Parameters      :   void
 *
 *  Returns         :   UBYTE Bouquet Offset
 *********************************************************************/
UBYTE CLIENT_EMMBasedBouquetOffset(void)
{
    UBYTE bouquet_offset = 0xFF;

#ifdef CLIENT_EMM_BASED_DEFAULT_BOUQUET_OFFSET
    bouquet_offset = 0x01 << CLIENT_EMM_BASED_DEFAULT_BOUQUET_OFFSET;
#endif

    return bouquet_offset;
}

/**********************************************************************
 *  Function Name  : CLIENT_GetPsuedoPFSchedulingMode
 *
 *  Description    : If CLIENT_PSEUDO_PF_ENABLE is enabled, based on client
 *                        specification,set the EIT pseudo  PF generation mode
 *                          The possible values for the client macro are:
 *                          ENABLE_EITPF_BASED_ON_SDT_FLAG,
 *                          DISABLE_EITPF_SCHEDULING,
 *                          ENABLE_EITPF_SCHEDULING_ALWAYS
 *
 *  Returns        : eitpf_scheduling_mode
 *********************************************************************/
ULONG CLIENT_GetPsuedoPFSchedulingMode(void)
{
    /* Default value to use if not defined is ENABLE_EITPF_BASED_ON_SDT_FLAG */
    ULONG eitpf_scheduling_mode = 0;
    STATUS status = ERROR;

#ifdef FEATURE_OPEN_APP_SUPPORT
    status = GetPsuedoEitPFSchedulingModeFromClientCfg(CLIENT_CONFIG_FILE_NAME, &eitpf_scheduling_mode);
#endif /* FEATURE_OPEN_APP_SUPPORT */

#ifdef CLIENT_PSEUDO_EITPF_SCHEDULING_MODE
    if(status != OK)
    {
        eitpf_scheduling_mode = CLIENT_PSEUDO_EITPF_SCHEDULING_MODE;
    }
#endif
    return eitpf_scheduling_mode;
}

/******************************************************************************
 *
 *  Function Name : CLIENT_GetGracePeriodDuration
 *  Description   : Retrives the grace period for IPPV and OPPV services
 *                  Example: To set IPPV garce period with 6 hours and OPPV
 *                  grace period with 0 hours  CLIENT_PPV_GRACE_PERIOD_DURATION
 *                  need to be defined as follows:
 *                  {{PPV_TYPE_OPPV,0},{PPV_TYPE_IPPV,21600}}. The time need
 *                  to be in seconds. So 6 hours will become 21600 seconds.
 *  Parameters    : ippv_grace_period : Holds the IPPV grace period in milli seconds
 *                  oppv_grace_period : Holds the OPPV grace period in milli seconds
 *  Changes       :
 *  Returns       : STATUS - OK: Success or ERROR: Failure
******************************************************************************/
STATUS CLIENT_GetGracePeriodDuration(ULONG *ippv_grace_period,
    ULONG *oppv_grace_period)
{
    STATUS status = ERROR;
    USHORT number_of_elements = 0;
    USHORT ppv_index = 0;

#ifdef CLIENT_PPV_GRACE_PERIOD_DURATION
    GRACE_PERIOD_INFO grace_period_def[] = CLIENT_PPV_GRACE_PERIOD_DURATION;
#else
    GRACE_PERIOD_INFO grace_period_def[] = { {PPV_TYPE_OPPV, 0}
    , {PPV_TYPE_IPPV, 21600}
    }; /* By default 6 hours for IPPV */
#endif /* CLIENT_PPV_GRACE_PERIOD_DURATION */

    number_of_elements = sizeof(grace_period_def) / sizeof(GRACE_PERIOD_INFO);

    if ((ippv_grace_period != NULL) && (oppv_grace_period != NULL))
    {
        for (ppv_index = 0; ppv_index < number_of_elements; ppv_index++)
        {
            if (grace_period_def[ppv_index].ppv_type == PPV_TYPE_OPPV)
            {
                *oppv_grace_period =
                    (grace_period_def[ppv_index].grace_period) * 1000;
                status = OK;
            }
            if (grace_period_def[ppv_index].ppv_type == PPV_TYPE_IPPV)
            {
                *ippv_grace_period =
                    (grace_period_def[ppv_index].grace_period) * 1000;
                status = OK;
            }
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name   : CLIENT_GetDefaultSlideShowDelay
 *  Description     : API to get the default delay duration for slide show of the images.
 *
 *  Returns         : UBYTE - Delay duration
*   NOTE: 3secs is kept as default delay duration
 ******************************************************************************/
UBYTE CLIENT_GetDefaultSlideShowDelay(void)
{
    UBYTE delay = 3;

#ifdef CLIENT_DEFAULT_SLIDE_SHOW_DELAY
    delay = CLIENT_DEFAULT_SLIDE_SHOW_DELAY;
#endif
    return delay;
}

/*******************************************************************************
 *  Function Name : CLIENT_GetBootUpAdIframeZoneID
 *  Description   : This function gives zone id for Boot Up Iframe.
 *  Parameters    : void
 *  Returns       : Zone ID for Boot Up Iframe.
 ******************************************************************************/
USHORT CLIENT_GetBootUpAdIframeZoneID(void)
{
    USHORT zone_id = 0xFFFF;
#ifdef CLIENT_BOOT_UP_AD_IFRAME_ZONE_ID
    zone_id = CLIENT_BOOT_UP_AD_IFRAME_ZONE_ID;
#endif
    return zone_id;
}

/*******************************************************************************
 *  Function Name : CLIENT_GetBootUpAdVideoZoneID
 *  Description   : This function gives zone id for Boot Up Video ad.
 *  Parameters    : void
 *  Returns       : Zone ID for Boot Up Video ad.
 ******************************************************************************/
USHORT CLIENT_GetBootUpAdVideoZoneID(void)
{
    USHORT zone_id = 0xFFFF;
#ifdef CLIENT_BOOT_UP_AD_VIDEO_ZONE_ID
    zone_id = CLIENT_BOOT_UP_AD_VIDEO_ZONE_ID;
#endif
    return zone_id;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetDefaultEPGServiceListInfo
 *  Description   : API to get the default configuration for epg service list information.
 *                : This same default configuration will be used for all the EPG service info lists.
 *                : Project should define one configuration that will be same for all.
 *
 *  Parameters    : void *srv_list_info
 *  Changes       :
 *  Returns       :void
 ******************************************************************************/
void CLIENT_GetDefaultEPGServiceListInfo(
    _out_ void *srv_list_info)
{

#ifdef CLIENT_DEFAULT_EPG_SERVICE_LIST_INFO
    EPG_SERVICE_LIST_INFO client_srv_list_info =
        CLIENT_DEFAULT_EPG_SERVICE_LIST_INFO;
#else
    EPG_SERVICE_LIST_INFO client_srv_list_info = { 0, 0 };
#endif

    *((EPG_SERVICE_LIST_INFO *)srv_list_info) = client_srv_list_info;
}

/*******************************************************************************
*  Function Name   : CLIENT_GetDefaultStartupService
*  Description     : Get default start up service number
*
*  Parameters      : NONE
*
*  Returns         : SERVICE_CHANNEL_NUM
*                      - channel number
*
******************************************************************************/
SERVICE_CHANNEL_NUM CLIENT_GetDefaultStartupService(void)
{
    SERVICE_CHANNEL_NUM channel_num = INVALID_STARTUP_SERVICE;
    STATUS rc = ERROR;

#ifdef FEATURE_OPEN_APP_SUPPORT
    rc = GetDefaultStartupServiceFromClientcfg(CLIENT_CONFIG_FILE_NAME,&channel_num);
#endif /* FEATURE_OPEN_APP_SUPPORT */

#ifdef CLIENT_DEFAULT_STARTUP_CHANNEL_NUM
    if(rc != OK)
    {
        channel_num = CLIENT_DEFAULT_STARTUP_CHANNEL_NUM;
    }
#endif

    return channel_num;
}

/**********************************************************************
 *  Function Name  : CLIENT_IsSearchHistoryStoredInNVRAM
 *
 *  Description    : If CLIENT_SEARCH_HISTORY_IN_NVRAM is enabled, search history
 *                   will be stored in NVRAM, else in RAM.
 *
 *  Parameters     : void
 *  Returns        : BOOLEAN = TRUE or FALSE
 *********************************************************************/
BOOLEAN CLIENT_IsSearchHistoryStoredInNVRAM(void)
{
    BOOLEAN is_persist = FALSE;

    /* For projects */
#ifdef CLIENT_SEARCH_HISTORY_IN_NVRAM
    is_persist = CLIENT_SEARCH_HISTORY_IN_NVRAM;
#endif

    return is_persist;
}

/*******************************************************************************
 *  Function Name : CLIENT_GetDefaultSubscriptionExpirationInfo
 *  Description   : Get default Configuration
 *  Parameters    : _out_ CLIENT_DEFAULT_SUBSCRIPTION_EXPIRATION_INFO
 *  Returns       : STATUS status
 *                  OK - Client default values available
 *                  ERROR - Not available
 ******************************************************************************/
STATUS CLIENT_GetDefaultSubscriptionExpirationConfig(
    _out_ CLIENT_DEFAULT_SE_CONFIG *expiration_config)
{
    STATUS status = ERROR;

#ifndef CLIENT_DEFAULT_SUBSCRIPTION_EXPIRATION_CONFIG
    CLIENT_DEFAULT_SE_CONFIG client_info = { 0 };
#else
    CLIENT_DEFAULT_SE_CONFIG client_info =
        CLIENT_DEFAULT_SUBSCRIPTION_EXPIRATION_CONFIG;
    status = OK;
#endif
    *expiration_config = client_info;

    return status;
}

/*******************************************************************************
 *
 *  Function Name   : CLIENT_GetDefaultAudioRouting
 *  Description     : API to get the default Audio Routing.
 *
 *  Returns         : UBYTE - Default audio routing
 ******************************************************************************/
UBYTE CLIENT_GetDefaultAudioRouting(void)
{
    UBYTE routingvalue = 0xff;

#ifdef CLIENT_DEFAULT_AUDIO_ROUTING
    routingvalue = CLIENT_DEFAULT_AUDIO_ROUTING;
#endif

    return routingvalue;
}

/*******************************************************************************
 *
 *  Function Name   : CLIENT_GetDefaultTVType
 *  Description        : API to get the default TV Type.This client macro is used in the reset the
 *                           default value  of the nvram. The nvram slot is used to know the last user
 *                           setup done for SD or HD.The client.h value will reflect the default screen
 *                           to be displayed in the screen.
 *  Returns             : UBYTE - Default Tv Type
 ******************************************************************************/
UBYTE CLIENT_GetDefaultTVType(void)
{
    UBYTE tv_type = 0x00;       /* For SD */

#ifdef CLIENT_DEFAULT_TV_TYPE
    tv_type = CLIENT_DEFAULT_TV_TYPE;
#endif

    return tv_type;
}

/*******************************************************************************
* Function Name  : CLIENT_GetWifiConnectionRetriesConfiguration
* Description    : Retries config - Gives no of WIFI connection retry if connection
*                  Drop or Timeout occurs during Wifi access point connection.
*
* Parameters     : wifi_connectio_config - out
* Returns        : Return the Status
*
******************************************************************************/
STATUS CLIENT_GetWifiConnectionRetriesConfiguration(
    _out_ CLIENT_WIFI_CONNECTION_CONFIG * wifi_connection_config)
{
    STATUS  status = ERROR;

#ifndef CLIENT_WIFI_CONNECTION_CONFIGURATION
    CLIENT_WIFI_CONNECTION_CONFIG config = { 0, 0 };
#else
    CLIENT_WIFI_CONNECTION_CONFIG config = CLIENT_WIFI_CONNECTION_CONFIGURATION;
    status = OK;
#endif

    wifi_connection_config->time_out = config.time_out;
    wifi_connection_config->retries = config.retries;

    return status;
}

/*******************************************************************************
* Function Name  : CLIENT_GetWifiTimeOutValues
* Description    : Get timeouts of various wifi operations.
*
* Parameters     : time_out_type - SCAN/CONNECT/WPS_REGISTRATION
* Returns        : timeout corresponding to (time_out_type)
*
******************************************************************************/
STATUS CLIENT_GetWifiTimeOutValues(_in_out_ CLIENT_WIFI_TIMEOUT_CONFIG *timeout_config)
{
    STATUS status = ERROR;
    UBYTE size = 0;
    UBYTE timeout_index = 0;

#ifdef CLIENT_WIFI_TIMEOUT_TYPE_AND_DURATION
    CLIENT_WIFI_TIMEOUT_CONFIG config [] = {CLIENT_WIFI_TIMEOUT_TYPE_AND_DURATION};
#else
    CLIENT_WIFI_TIMEOUT_CONFIG config [] = {{0,0},{0,0},{0,0}};
#endif
    size = sizeof(config)/ sizeof(CLIENT_WIFI_TIMEOUT_CONFIG);
    for (timeout_index = 0; timeout_index < size; timeout_index++)
    {
        if (config[timeout_index].timeout_type == timeout_config->timeout_type)
        {
            timeout_config->timeout = config[timeout_index].timeout;
            status = OK;
            break;
        }
    }

    return status;
}

/*******************************************************************************
*  Function Name : CLIENT_GetDefaultPrepaidServiceExpirationConfig
*  Description   : API gets the default configuration of Prepaid Service
*                  Expiration for a particular project, and will be overridden when
*                  EMM is received. It contains the start time of the feature, number
*                  of days from the current date to the expiration  date,
*                  days to wait before again displaying the on-screen
*                  notification and number of seconds to keep the OSD after
*                  the information banner has disappeared.
*                  Example data:
*                   start_date --> 0xFFFFFFFF (Feature not supported) / defined
*                       time to start the feature.
*                   threshold_days --> 3 - If the difference between the current date to the
*                       expiration date is three then notification will sent to EPG
*                   timeout --> 5 - Notification OSD timeout
*                   periodicity --> Days to wait before again sending the notification
*  Parameters    : _out_ CLIENT_DEFAULT_PS_CONFIG
*  Returns       : STATUS status
*                   OK - Client default values available
*                   ERROR - Not defined
******************************************************************************/
STATUS CLIENT_GetDefaultPrepaidServiceExpirationConfig(
    _out_ CLIENT_DEFAULT_PS_CONFIG *expiration_config)
{
    STATUS status = ERROR;

#ifndef CLIENT_DEFAULT_PREPAID_SERVICE_EXPIRATION_CONFIG
    CLIENT_DEFAULT_PS_CONFIG client_info = { 0xFFFFFFFF, 0, 0, 0 };
#else
    CLIENT_DEFAULT_PS_CONFIG client_info =
        CLIENT_DEFAULT_PREPAID_SERVICE_EXPIRATION_CONFIG;
    status = OK;
#endif /* CLIENT_DEFAULT_PREPAID_SERVICE_EXPIRATION_CONFIG */

    if (NULL != expiration_config)
    {
        *expiration_config = client_info;
    }

    return status;
}

/*******************************************************************************
*  Function Name : CLIENT_GetSATCRDevicesInfo
*  Description   : This function will give the information about supported SATCR
*                  devices from the defined macro CLIENT_SATCR_DEVICES_INFO if it
*                  is defined in client.h. Otherwise this function will try to get
*                  the information from the macros CLIENT_MAX_SATCR_USERBAND,
*                  CLIENT_DEFAULT_USERBAND_FREQUENCIES,
*                  CLIENT_DEFAULT_SATCR_USERBAND_FREQUENCY_TO_TUNER_MAP
*                  which are  already in use for this purpose.
*                  If none of these macros are defined then this function will return ERROR.
*
*                  CLIENT_MAX_SATCR_USERBAND, CLIENT_DEFAULT_USERBAND_FREQUENCIES and
*                  CLIENT_DEFAULT_SATCR_USERBAND_FREQUENCY_TO_TUNER_MAP are deprecated.
*                  Projects need to define the new client macro CLIENT_SATCR_DEVICES_INFO
*                  for SATCR devices.
*
*  Parameters    : _out_ SATCR_DEVICE_INFO** - Information related to the SATCR devices.
*                  _in_ USHORT* - Number fo the SATCR devices supported.
*
*  Returns       : Returns the status.
*                  TRUE - If any of the macro is defined.
*                  FALSE - If none of the macro is defined.
********************************************************************************/
STATUS CLIENT_GetSATCRDevicesInfo(_out_ SATCR_DEVICE_INFO **satcr_info,
    _in_ USHORT *num_devices)
{
    STATUS status = ERROR;

#ifdef CLIENT_SATCR_DEVICES_NETWORK_INFO
    static SATCR_DEVICE_INFO info[] = CLIENT_SATCR_DEVICES_NETWORK_INFO;
    *satcr_info = (SATCR_DEVICE_INFO *) info;
    *num_devices = NELEMENTS(info);
    status = OK;
#elif (defined CLIENT_SATCR_DEVICES_INFO)
    USHORT idx = 0;
    SATCR_DEVICE_CONFIG temp_info[] = CLIENT_SATCR_DEVICES_INFO;
    static SATCR_DEVICE_INFO info[NELEMENTS(temp_info)] = {0};

    *num_devices = NELEMENTS(temp_info);

    for(idx = 0; idx < *num_devices; idx++)
    {
        info[idx].client_network_idx = INVALID_SLOT_NUMBER;
        info[idx].maximum_user_band = temp_info[idx].maximum_user_band;
        memcpy(info[idx].user_band_freq, temp_info[idx].user_band_freq, (sizeof(LONG)*MAX_USERBAND));
        memcpy(info[idx].freq_to_tuner_map, temp_info[idx].freq_to_tuner_map, (sizeof(USHORT)*MAX_USERBAND));
    }
    *satcr_info = info;
    status = OK;
#elif (defined CLIENT_MAX_SATCR_USERBAND && defined CLIENT_DEFAULT_USERBAND_FREQUENCIES)
    static SATCR_DEVICE_INFO info =
        { CLIENT_MAX_SATCR_USERBAND, CLIENT_DEFAULT_USERBAND_FREQUENCIES, {0} };
#ifdef CLIENT_DEFAULT_SATCR_USERBAND_FREQUENCY_TO_TUNER_MAP
    USHORT freq_to_tuner_map[MAX_USERBAND] =
        CLIENT_DEFAULT_SATCR_USERBAND_FREQUENCY_TO_TUNER_MAP;

    memcpy(info.freq_to_tuner_map, freq_to_tuner_map, MAX_USERBAND);
        info.client_network_idx = INVALID_SLOT_NUMBER;
#endif
    *satcr_info = &info;
    *num_devices = 1;
    status = OK;
#endif

    return status;
}


/*******************************************************************************
*  Function Name : CLIENT_GetSATCRActualUserBandSequence
*  Description   : This function will return actual user band sequences defined
*                  for SatCR from the defined macro
*                  CLIENT_SATCR_USER_BAND_ACTUAL_SEQUENCE if it is defined in
*                  client.h. If CLIENT_SATCR_USER_BAND_ACTUAL_SEQUENCE macro is
*                  not defined then this function will return ERROR.
*
*  Parameters    : _out_ LONG * - Actual User Band sequence.
*
*  Returns       : Returns the status.
*                  OK - If CLIENT_SATCR_USER_BAND_ACTUAL_SEQUENCE macro is defined.
*                  ERROR - If CLIENT_SATCR_USER_BAND_ACTUAL_SEQUENCE macro is not defined.
********************************************************************************/
STATUS CLIENT_GetSATCRActualUserBandSequence(_out_ ULONG *actualUBSequence)
{
    STATUS status = ERROR;
#ifdef CLIENT_SATCR_USER_BAND_ACTUAL_SEQUENCE
    ULONG temp_info[] = CLIENT_SATCR_USER_BAND_ACTUAL_SEQUENCE;
    USHORT idx = 0;

    for(idx =0; idx < MAX_USERBAND; idx++)
    {
        actualUBSequence[idx] = temp_info[idx];
    }
    status = OK;
#endif

    return status;
}


/*******************************************************************************
* Function Name : CLIENT_GetClosedCaptionFonts
*
* Description   : This function will return the fonts defined for supporting
*                 closed caption 708-B. As per the closed captioning 708-B
*                 specification, we need to support fs0_Default, fs1_MonoSerifs,
*                 fs2_PropSerifs, fs3_Mono, fs4_Prop, fs5_Casual, fs6_Cursive,
*                 and fs7_SmallCaps font styles.
*
*                 Project can use any type of fonts either Bitmap fonts or
*                 Panorama. Project should define all fonts even some style not
*                 required. If some of style not required then default font
*                 can be specified.
*
* Parameters    : CLIENT_FONT_EX **cc_fonts
*                 USHORT *num_fonts
*
* Returns       : Returns the status, closed caption fonts defined by project.
*
*******************************************************************************/
STATUS CLIENT_GetClosedCaptionFonts(_out_ CLIENT_FONT_EX **cc_fonts,
            _out_ USHORT *num_fonts)
{
    STATUS status = ERROR;

#ifdef CLIENT_CC_FONTS
    const static CLIENT_FONT_EX cc_font_list[] = {CLIENT_CC_FONTS};

    if ((NULL != cc_fonts) && (NULL != num_fonts))
    {
        *cc_fonts = (CLIENT_FONT_EX *)cc_font_list;
        *num_fonts = sizeof(cc_font_list)/sizeof(cc_font_list[0]);

        if (*num_fonts == MAX_CLOSE_CAPTION_FONTS)
        {
            status = OK;
        }
    }
#endif

    return status;
}

/*******************************************************************************
* Function Name : CLIENT_GetFDCAPreferredDeliveryTag
*
* Description   : This function will return the preferred delivery tag for FDCA set
*                 by the project.
*
* Parameters    : _out_ UBYTE *pref_delivery_tag
*
* Returns       : void.
*
*******************************************************************************/
void CLIENT_GetFDCAPreferredDeliveryTag(_out_ UBYTE *pref_delivery_tag)
{
#ifdef CLIENT_FDCA_PREFERRED_DELIVERY_TAG
    *pref_delivery_tag = CLIENT_FDCA_PREFERRED_DELIVERY_TAG;
#endif
}

/*******************************************************************************
* Function Name : CLIENT_GetSubtitlePreferenceOrder
*
* Description   : This function will return the order of the Subtitle/Closed
*                 caption selection when the user preference set as
*                 PREFERENCE_SUBTITLE_AND_CC by the user. This can be used when
*                 the project want to set the priority of closed caption over
*                 subtitle vice versa.
*
*                 Once it found STANDARD_NONE in the preference list then it
*                 breaks and won't consider rest. Also keep STANDARD_CC608 at
*                 last preference because we cannot determine the presence of
*                 CC608 availability on stream.
*
* Parameters    : SUBTITLE_STANDARD **lang_std
*                 USHORT *num_item
*
* Returns       : Returns language standard order defined in the project.
*
*******************************************************************************/
STATUS CLIENT_GetSubtitlePreferenceOrder(_out_ SUBTITLE_STANDARD **lang_std,
    _out_ USHORT *num_item)
{
    STATUS status = ERROR;

#ifdef CLIENT_SUBTITLE_CC_PREFERENCE_ORDER
    const static SUBTITLE_STANDARD subtitle_pref_order[] =
        CLIENT_SUBTITLE_CC_PREFERENCE_ORDER;
#else
    /* Default preference will be taken as DVB subtitle and Teletext subtitle */
    const static SUBTITLE_STANDARD subtitle_pref_order[] =
        { STANDARD_DVB_SUBTITLE, STANDARD_TXT_SUBTITLE };
#endif

    *lang_std = (SUBTITLE_STANDARD *) subtitle_pref_order;
    *num_item =
        sizeof(subtitle_pref_order) / sizeof(subtitle_pref_order[0]);
    status = OK;

    return status;
}

/*******************************************************************************
* Function Name : CLIENT_GetDefaultUserSubtitlePreference
*
* Description   : This function returns the default user preference set for the
*                 subtitle/closed caption selection. This preference value will
*                 be used to decide the selection of subtitle/closed caption
*                 for decoding after switch to the service. Possible values are
*                 PREF_ENABLE_NONE, PREF_ENABLE_SUBTITLE, PREF_ENABLE_CLOSED_CAPTION,
*                 PREF_ENABLE_SUB_CLOSED_CAPTION
*
* Parameters    : None
*
* Returns       : Returns the user subtitle preference.
*
*******************************************************************************/
ULONG CLIENT_GetDefaultUserSubtitlePreference(void)
{
    ULONG subt_preference = 0;

#ifdef CLIENT_DEFAULT_USER_SUBTITLE_CC_PREFERENCE
    subt_preference = CLIENT_DEFAULT_USER_SUBTITLE_CC_PREFERENCE;
#endif

    return subt_preference;
}

/*******************************************************************************
 *  Function Name : CLIENT_GetPlayerFDConfiguration
 *  Description   : API to get player specific FD configuration
 *  Parameters    : _in_ UBYTE fd_id, _out_ ULONG *fd_state
 *  Returns       : STATUS status
 *                  OK - Player FD configuration value available
 *                  ERROR - Not available
 ******************************************************************************/
STATUS CLIENT_GetPlayerFDConfiguration(_in_ UBYTE fd_id, _out_ ULONG *fd_state)
{
    STATUS status = ERROR;

#ifdef FEATURE_OPEN_APP_SUPPORT
	status = GetPlayerFDConfigurationFromClientcfg(CLIENT_CONFIG_FILE_NAME,fd_id,fd_state);
#endif

#ifdef CLIENT_PLAYER_FD_CONFIGURATION
	if(status != OK)
	{
	    CLIENT_PLAYER_FD_INFO fd_macro_info[] = CLIENT_PLAYER_FD_CONFIGURATION;

	    if( (fd_id < (sizeof(fd_macro_info) / sizeof(CLIENT_PLAYER_FD_INFO)))
	        && (fd_state != NULL) )
	    {
	        *fd_state = fd_macro_info[fd_id].feature_state;
	        status = OK;
	    }
	}
#endif /* CLIENT_PLAYER_FD_CONFIGURATION */

    return status;
}

/*******************************************************************************
 *  Function Name   : CLIENT_GetDefaultPDLPlaybackSetting
 *
 *  Description     : API to get the default PDL playback setting. This has been introduced so that the
 *                          interactive application can be killed when there is a PPC event (when there is enough
 *                          PDL content downloaded to playback) and the mode to be defined for the same is
 *                          REMIND_WHEN_READY_TO_PLAY. If a project has not defined any mode to playback
 *                          the downloaded PDL asset then the default mode will be AUTO for which the
 *                          interactive wiill not exit.
 *
 *  Parameters      : void
 *
 *  Returns         : pdl_playback_setting.
 *
******************************************************************************/
UBYTE CLIENT_GetDefaultPDLPlaybackSetting(void)
{
    UBYTE pdl_playback_setting = 0x01;

#ifdef CLIENT_PDL_PLAYBACK_SETTING
    pdl_playback_setting = CLIENT_PDL_PLAYBACK_SETTING;
#endif

    return pdl_playback_setting;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_DefaultTuningData
 *  Description   : returns the default tuning data information
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : CABLE_DELIVERY [] / SATELLITE_DELIVERY [] / IP_DELIVERY[]
 *
 ******************************************************************************/
STATUS CLIENT_getDefaultTuningData(USHORT entry_point_index,
    DELIVERY_DESC *delivery_desc)
{
    STATUS rc = ERROR;
    BOOLEAN is_super_lnb_active = FALSE;
    STATUS status = ERROR;
#ifdef FEATURE_APPSTORE
    static SATELLITE_DELIVERY pait_tuning_data[EPGE_NV_MAX_ENTRY_POINTS];
    static USHORT ep_count = EPGE_NV_MAX_ENTRY_POINTS;
    PAIT_TRNSPONDER_PARSE_STATUS pait_parse_status =
        PAIT_TRNSPONDER_PARSE_STATUS_SUCCESS;
    STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO tp_version_info = {0};
    STATUS put_status;
#endif /* FEATURE_APPSTORE */

#ifdef FEATURE_APPSTORE
    /*
     * f_pait_tuning_data_read used to avoid fetching data from MHC_ACM component every time
     * CLIENT_DefaultEntryPointName called for different entry_point_index. 
     * Read once cache it, use it subsequently
     *
     * (ERROR != f_acm_tuning_read_status) condition is used to avoid calling 
     * MhcAcmApiPaitGetDefaultEntryPointName(), if it has returned error in first attempt.
     *
     * (ERROR != f_acm_ep_read_status) to prevent calling MhcAcmApiPaitGetDefaultTuningData()
     * in case MhcAcmApiPaitGetDefaultEntryPointName() was failed in CLIENT_DefaultEntryPointName()
     */
    if (!f_pait_tuning_data_read && (ERROR != f_acm_tuning_read_status) &&
        (ERROR != f_acm_ep_read_status))
    {
        if (OK == STORAGE_IsSuperLNBModeActive(&is_super_lnb_active))
        {
            memset(pait_tuning_data, 0, sizeof(pait_tuning_data));
            pait_parse_status = MhcAcmApiPaitGetDefaultTuningData(
                is_super_lnb_active,
                ep_count,
                pait_tuning_data);

            f_acm_tuning_read_status =
                (pait_parse_status == PAIT_TRNSPONDER_PARSE_STATUS_SUCCESS)
                ? OK : ERROR;

            if (f_acm_tuning_read_status == OK)
            {
                CLIENT_SetPaitTuningDataRead(TRUE);
            }
            else
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                          "CLIENT_getDefaultTuningData",
                          "MhcAcmApiPaitGetDefaultTuningData No PAIT data"));
            }

            /* Store parse status in NVRAM regardless of success/failure */
            if (OK == STORAGE_API_GetPAITTransponderListVersionInfo(
                    &tp_version_info))
            {
                if (tp_version_info.parse_status != (UBYTE)pait_parse_status)
                {
                    tp_version_info.parse_status = (UBYTE)pait_parse_status;
                    put_status = STORAGE_API_PutPAITTransponderListVersionInfo(
                        &tp_version_info);

                    if (OK != put_status)
                    {
                        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                  "CLIENT_getDefaultTuningData",
                                  "PutPAITTransponderListVersionInfo failed"));
                    }
                }
            }
        }
    }

    if (f_pait_tuning_data_read && (entry_point_index < ep_count))
    {
        delivery_desc->network.satellite = pait_tuning_data[entry_point_index];
        return OK;
    }
#endif /* FEATURE_APPSTORE */

    switch (delivery_desc->tag)
    {
    case SATELLITE_DELIVERY_TAG:
#ifdef FEATURE_OPEN_APP_SUPPORT
        rc = GetSatTuningParamsFromClientcfg (CLIENT_CONFIG_FILE_NAME,entry_point_index,delivery_desc);
#endif /* FEATURE_OPEN_APP_SUPPORT */
       status = STORAGE_IsSuperLNBModeActive(&is_super_lnb_active);
        if ((OK == status) && (TRUE == is_super_lnb_active))
        {
#ifdef CLIENT_SUPERLNB_SATELLITE_TUNING_DATA
        if (rc != OK)
        {
           if ((entry_point_index <=
           sizeof(f_SatTuningData_superlnb) / sizeof(SATELLITE_DELIVERY)))
           {
              delivery_desc->network.satellite =
              f_SatTuningData_superlnb[entry_point_index];
              rc = OK;
           }
        }
#elif defined  CLIENT_DEFAULT_SATELLITE_TUNING_DATA
        if (rc != OK)
        {
            if ((entry_point_index <=
            sizeof(f_SatTuningData) / sizeof(SATELLITE_DELIVERY)))
            {
               delivery_desc->network.satellite =
               f_SatTuningData[entry_point_index];
               rc = OK;
            }
        }
#endif
        }
        else
        {
#ifdef CLIENT_DEFAULT_SATELLITE_TUNING_DATA
        if (rc != OK)
        {
                if ((entry_point_index <=
                    sizeof(f_SatTuningData) / sizeof(SATELLITE_DELIVERY)))
                {
                        delivery_desc->network.satellite =
                        f_SatTuningData[entry_point_index];
                        rc = OK;
                }
        }
#endif
      }
        break;


#ifdef CLIENT_DEFAULT_CABLE_TUNING_DATA
    case CABLE_DELIVERY_TAG:
        if (entry_point_index <
            sizeof(f_CabTuningData) / sizeof(CABLE_DELIVERY))
        {
            delivery_desc->network.cable = f_CabTuningData[entry_point_index];
            rc = OK;
        }
        break;
#endif

#ifdef CLIENT_DEFAULT_IP_TUNING_DATA
    case IP_DELIVERY_TAG:
        if (entry_point_index < sizeof(f_IPTuningData) / sizeof(IP_DELIVERY))
        {
            rc = OK;
            delivery_desc->network.ip = f_IPTuningData[entry_point_index];

            if (delivery_desc->network.ip.address_type ==
                ADDRESS_TYPE_DOMAIN_NAME)
            {
                memcpy(&(delivery_desc->network.ip.address.host_name[0]),
                       &(f_IPDesc[entry_point_index].host_name_desc),
                       sizeof(UBYTE) * MAX_HOST_NAME_LENGTH);
            }
            else if (delivery_desc->network.ip.address_type ==
                     ADDRESS_TYPE_IP_ADDRESS)
            {
                delivery_desc->network.ip.address.ip_address.type =
                    f_IPDesc[entry_point_index].ip_addr.type;

                if (delivery_desc->network.ip.address.ip_address.type ==
                    IPV4_ADDRESS_TYPE)
                {
                    delivery_desc->network.ip.address.ip_address.address.IPv4_Address =
                        f_IPDesc[entry_point_index].ip_addr.IPv4_Address;
                }
                else if (delivery_desc->network.ip.address.ip_address.type ==
                         IPV6_ADDRESS_TYPE)
                {
                    memcpy(&(delivery_desc->network.ip.address.ip_address.address.IPv6_Address[0]),
                           &(f_IPDesc[entry_point_index].ip_addr.IPv6_Address[0]),
                           sizeof(UBYTE) * IPV6_ADDRESS_LENGTH);
                }
            }
            else
            {
                rc = ERROR;
            }
        }
        break;
#endif

#ifdef CLIENT_DEFAULT_TERRESTRIAL_TUNING_DATA
    case TERRESTRIAL_DELIVERY_TAG:
        if (entry_point_index <
            sizeof(f_client_ter_tuning_data) / sizeof(TERRESTRIAL_DELIVERY))
        {
            delivery_desc->network.terrestrial =
                f_client_ter_tuning_data[entry_point_index];
            rc = OK;
        }
        break;
#endif

#ifdef CLIENT_DEFAULT_TERRESTRIAL_2_TUNING_DATA
    case T2_TERRESTRIAL_DELIVERY_TAG:
        if (entry_point_index <
            sizeof(f_client_ter_2_tuning_data) / sizeof(T2_TERRESTRIAL_DELIVERY))
        {
            delivery_desc->network.t2_terrestrial =
                f_client_ter_2_tuning_data[entry_point_index];
            rc = OK;
        }
        break;
#endif
    default:
        break;
    }

    return rc;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_getDefaultTuningDataListSize
 *  Description   : returns the number of entires in the default tuning data information
 *
 *  Parameters    : delivery type tag
 *  Changes       :
 *  Returns       : list size
 *
 ******************************************************************************/
USHORT CLIENT_getDefaultTuningDataListSize(USHORT tag)
{
    USHORT size = 0;
    STATUS status = ERROR;
    STATUS status_superlnb = ERROR;
    BOOLEAN is_super_lnb_active = FALSE;

    switch (tag)
    {
    case SATELLITE_DELIVERY_TAG:
#ifdef FEATURE_OPEN_APP_SUPPORT
        status = GetDefaultTuningDataListSizeFromClientcfg (CLIENT_CONFIG_FILE_NAME, tag, &size);
#endif /* FEATURE_OPEN_APP_SUPPORT */
       status_superlnb = STORAGE_IsSuperLNBModeActive(&is_super_lnb_active);
       if ((OK == status_superlnb) && (TRUE == is_super_lnb_active))
       {
    #ifdef CLIENT_SUPERLNB_SATELLITE_TUNING_DATA
         if (status != OK)
         {
           size = sizeof(f_SatTuningData_superlnb) / sizeof(SATELLITE_DELIVERY);
         }
    #elif defined CLIENT_DEFAULT_SATELLITE_TUNING_DATA
         if (status != OK)
         {
            size = sizeof(f_SatTuningData) / sizeof(SATELLITE_DELIVERY);
         }
    #endif
       }
       else
       {
    #ifdef CLIENT_DEFAULT_SATELLITE_TUNING_DATA
            if (status != OK)
            {
                    size = sizeof(f_SatTuningData) / sizeof(SATELLITE_DELIVERY);
            }
    #endif
        }
        break;

#ifdef CLIENT_DEFAULT_CABLE_TUNING_DATA
    case CABLE_DELIVERY_TAG:
        size = sizeof(f_CabTuningData) / sizeof(CABLE_DELIVERY);
        break;
#endif

#ifdef CLIENT_DEFAULT_IP_TUNING_DATA
    case IP_DELIVERY_TAG:
        size = sizeof(f_IPTuningData) / sizeof(IP_DELIVERY);
        break;
#endif

#ifdef CLIENT_DEFAULT_TERRESTRIAL_TUNING_DATA
    case TERRESTRIAL_DELIVERY_TAG:
        size = sizeof(f_client_ter_tuning_data) / sizeof(TERRESTRIAL_DELIVERY);
        break;
#endif

#ifdef CLIENT_DEFAULT_TERRESTRIAL_2_TUNING_DATA
    case T2_TERRESTRIAL_DELIVERY_TAG:
        size = sizeof(f_client_ter_2_tuning_data) /
                    sizeof(T2_TERRESTRIAL_DELIVERY);
        break;
#endif
    default:
        break;
    }

    return size;
}



/*******************************************************************************
 *  Function Name : CLIENT_GetWifiAPConfigParams
 *
 *  Description : Function to get the values for Wifi Access point configuraion Params
 *                to host the Access point with the default settings.
 *
 *  Parameters : _out_ CLIENT_WIFI_AP_CONFIG_PARAMS* wifi_ap_config_params
 *
 *  Returns : STATUS : ERROR - if invalid input params, else OK
 ******************************************************************************/
STATUS CLIENT_GetWifiAPConfigParams(_out_ CLIENT_WIFI_AP_CONFIG_PARAMS *wifi_ap_config_params)
{
    STATUS status = ERROR;

#ifdef CLIENT_WIFI_AP_CONFIG_PARAMS_INFO
    CLIENT_WIFI_AP_CONFIG_PARAMS params = CLIENT_WIFI_AP_CONFIG_PARAMS_INFO;
#else
    CLIENT_WIFI_AP_CONFIG_PARAMS params = DEFAULT_CLIENT_WIFI_AP_CONFIG_PARAMS_INFO;
#endif /* CLIENT_WIFI_AP_CONFIG_PARAMS_INFO */

    if (NULL != wifi_ap_config_params)
    {
        *wifi_ap_config_params = params;
        status = OK;
    }

    return status;
}

/*******************************************************************************
 *  Function Name : CLIENT_GetWifiAPPreference
 *
 *  Description : Function to get the preferred WIFI interface to host as Access point.
 *
 *  Parameters : _out_ UBYTE *interface
 *
 *  Returns : STATUS : ERROR - if invalid input params, else OK
 ******************************************************************************/
STATUS CLIENT_GetWifiAPPreference(_out_ CLIENT_WIFI_AP_PREFERENCE *ap_pref)
{
    STATUS status = ERROR;

#ifdef CLIENT_WIFI_PREFERRED_AP_INTERFACE
    CLIENT_WIFI_AP_PREFERENCE pref = CLIENT_WIFI_PREFERRED_AP_INTERFACE;
#else
    CLIENT_WIFI_AP_PREFERENCE pref = DEFAULT_CLIENT_WIFI_PREFERRED_AP_INTERFACE;
#endif /* CLIENT_WIFI_PREFERRED_AP_INTERFACE */

    if (NULL != ap_pref)
    {
        *ap_pref = pref;
        status = OK;
    }

    return status;
}



/*******************************************************************************
 *  Function Name : CLIENT_GetUpnpMediaServerConfigInfo
 *
 *  Description : Function to get the values for Upnp Mediaserver properties of
 *                manufacturer name, model description, model name, model number.
 *                For Ex: please refer DEFAULT_UPNP_MEDIASERVER_CONFIG_INFO
 *
 *  Parameters : _out_ CLIENT_UPNP_MEDIASERVER_PROPERTIES* properties_data
 *
 *  Returns : STATUS : ERROR - if invalid input params, else OK
 ******************************************************************************/
STATUS CLIENT_GetUpnpMediaServerConfigInfo(_out_ CLIENT_UPNP_MEDIASERVER_PROPERTIES *props_data)
{
    STATUS status = ERROR;

#ifdef CLIENT_UPNP_MEDIASERVER_CONFIG_INFO
    CLIENT_UPNP_MEDIASERVER_PROPERTIES prop = CLIENT_UPNP_MEDIASERVER_CONFIG_INFO;
#else
    CLIENT_UPNP_MEDIASERVER_PROPERTIES prop = DEFAULT_UPNP_MEDIASERVER_CONFIG_INFO;
#endif /* CLIENT_UPNP_MEDIASERVER_CONFIG_INFO */

    if (NULL != props_data)
    {
        *props_data = prop;
        status = OK;
    }

    return status;
}

/*******************************************************************************
 *  Function Name : CLIENT_GetMRDVRDeviceSTBFeatureList
 *  Description   : Get MR DVR Device feature list
 *  Parameters    : None
 *  Returns       : UBYTE* string representing Device description document name defined in client.h
 *                  NULL - if the value is not defined
 ******************************************************************************/
STATUS CLIENT_GetMRDVRDeviceSTBFeatureList(_out_ UBYTE** feature_list )
{
    STATUS status = ERROR;

#ifdef CLIENT_MRDVR_DEVICE_STB_FEATURE_LIST
    static UBYTE *f_device_feature_list = CLIENT_MRDVR_DEVICE_STB_FEATURE_LIST;
    if(feature_list != NULL)
    {
        *feature_list = f_device_feature_list;
        status = OK;
    }
#endif

    return status;
}

/*******************************************************************************
 *  Function Name : CLIENT_GetUpnpDeviceModelDescSuffix
 *
 *  Description : Function to get the configured suffix if any for the model
 *                description
 *
 *  Parameters : _out_ CLIENT_UPNP_DEVICE_MODEL_DESC_SUFFIX_TYPE* suffix_id
 *
 *  Returns : STATUS : ERROR - if invalid input params or config not defined, else OK
 ******************************************************************************/
STATUS CLIENT_GetUpnpDeviceModelDescSuffix(_out_ CLIENT_UPNP_DEVICE_MODEL_DESC_SUFFIX_TYPE *suffix_id)
{
    STATUS status = ERROR;

#ifdef CLIENT_UPNP_DEVICE_MODEL_DESC_SUFFIX
    if((CLIENT_UPNP_DEVICE_MODEL_DESC_SUFFIX < UPNP_DEVICE_MODEL_DESC_SUFFIX_MAX_ID) && (suffix_id))
    {
        *suffix_id = CLIENT_UPNP_DEVICE_MODEL_DESC_SUFFIX;
        status = OK;
    }
#endif

    return status;
}

/*******************************************************************************
 *  Function Name   : CLIENT_GetDefaultServerURLConfig
 *  Description     : To get default server URL configuration.
 *  Eg.
 *  #define CLIENT_SERVER_URL_CONFIG \
 *        {{SERVER_TYPE_APPLICATION_SERVER, "DefaultURL1"},   \
 *        {DEFAULT_SERVER_TYPE_2, "defaultURL2"}}
 *
 *  Parameters      : _OUT_ void ** server_url_config reference
                      _OUT_ USHORT * config_size - no of elements in the configuration
 *  Returns         : On success - OK
 *                    otherwise  - ERROR
 *
 ******************************************************************************/
STATUS CLIENT_GetDefaultServerURLConfig(_out_ void **server_url_config,
                                        _out_ USHORT *config_size)
{
    STATUS status = ERROR;

#ifdef CLIENT_SERVER_URL_CONFIG
    static SERVER_URL_INFO client_server_url_info[] = CLIENT_SERVER_URL_CONFIG;
    if ((server_url_config != NULL) && (config_size != NULL))
    {
        *((SERVER_URL_INFO **)server_url_config) = client_server_url_info;
        *config_size = NELEMENTS(client_server_url_info);
        status = OK;
    }
#endif

    return status;
}

/*******************************************************************************
*  Function Name : CLIENT_GetFrontEndsConfiguration
*  Description   :  This returns front end configuration per front end type (#FRONTEND_TYPE) .
*               These values will be set with Core & XTv.
*               Configuration per frontend includes
*                1. Front end type
*                2. Maximum number of tuners ( active tuners + passive tuners )
*                3. Maximum number of active tuners support from project
*                3. Maximum number of simultaneous recordings support from project
*                4. Maximum number of passive tuners support from project
*
*               Configuration fields in Macro comes in below order
*               {{front end type, Maximum number of tuners per frontend}, active tuners per frontend,
*                  number of Simultaneous recordings per frontend, passive tuners per frontend }
*
*  Parameters    : _out_ FRONTEND_CONFIGURATION **frontend_config
*               _out_ USHORT *total_frontends
*
*  Returns       : STATUS
*                  STATUS OK - returns successfully front end configuration per front end type
*                  STATUS ERROR -if input parameters are NULL
* NOTE :
 CLIENT_FRONTEND_TUNER_CONFIGURATION is mandatory for the below projects mentioned
 because EPG needs this info for conflict handling and Engine uses  on bootup to set values wit Core & XTv
 1. Project + Dynamic Tuner Management feature [ DTM ]
 2. Active & Passive tuner support in Projects i.e. Project has 3 tuners but only 2 tuners are actively used
 3. Projects which supports recordings less than total number of active tuners

 Also refer - CLIENT_MAX_SIMULTANEOUS_RECORDINGS_SUPPORTED
******************************************************************************/
STATUS CLIENT_GetFrontEndsConfiguration(
    _out_ FRONTEND_CONFIGURATION **frontend_config,
    _out_ USHORT *total_frontends)
{
    STATUS status = ERROR;
#ifdef CLIENT_FRONTEND_TUNER_CONFIGURATION
    uint8_t fe_loop = 0;
#endif // CLIENT_FRONTEND_TUNER_CONFIGURATION

    if ((NULL != frontend_config) && (NULL != total_frontends))
    {
#ifdef FEATURE_OPEN_APP_SUPPORT
        status = GetFrontEndsCfgFromClientcfg(frontend_config, total_frontends);
#endif // FEATURE_OPEN_APP_SUPPORT

#ifdef CLIENT_FRONTEND_TUNER_CONFIGURATION
        if(status != OK)
        {
            static FRONTEND_CONFIGURATION client_config[] =
                CLIENT_FRONTEND_TUNER_CONFIGURATION;

            /* since new field "live_tuner_reserved" added in the structure, we need to initialize it here. It will be very
               difficult to change in client.h for every project.
             */
            for(;fe_loop < (uint8_t)NELEMENTS(client_config); fe_loop++)
            {
                client_config[fe_loop].is_live_tuner_reserved = 0;
            }

            *total_frontends = NELEMENTS(client_config);
            *frontend_config = client_config;

            status = OK;
        }
#endif // CLIENT_FRONTEND_TUNER_CONFIGURATION
    }

    return status;
}

/*******************************************************************************
 *  Function Name   : CLIENT_GetLiveTunerReservedLnbModes
 *  Description     : To get lnb modes for which live tuner needs to be reserved
 *
 *  Parameters      : _OUT_ uint32_t * total_lnb_modes number of supported lnbs
                      _OUT_ uint32_t ** live_tuner_reserved_lnb_modes - lnb modes
 *  Returns         : On success - OK
 *                    otherwise  - ERROR
 *
 ******************************************************************************/
STATUS CLIENT_GetLiveTunerReservedLnbModes(_out_ uint32_t *total_lnb_modes, _out_ uint32_t **live_tuner_reserved_lnb_modes)
{
    STATUS ret_val = ERROR;

#ifdef FEATURE_OPEN_APP_SUPPORT
    ret_val = GetLiveTunerReservedLnbModes(total_lnb_modes, live_tuner_reserved_lnb_modes);
#endif /*FEATURE_OPEN_APP_SUPPORT*/

    return ret_val;
}

/*******************************************************************************
*  Function Name : ClientDisableLiveStreamingFor2TunerMode
*  Description   :  This disables live streaming based on number of front end tuners
*
*  Parameters    :None
*  Returns       : BOOLEAN
*                  TRUE If configuration is disabled
*                  FALSE If configuration is not disabled
* NOTE :
 CLIENT_DISABLE_LIVE_STREAMING_BASED_ON_NUM_TUNERS is required for the projects which needs to disable live streaming to CD if STB is set in 2 tuner mode

 Also refer -CLIENT_DISABLE_LIVE_STREAMING_BASED_ON_NUM_TUNERS
******************************************************************************/

BOOLEAN ClientDisableLiveStreamingFor2TunerMode(void)
{
    BOOLEAN ret_value = FALSE;
#ifdef CLIENT_DISABLE_LIVE_STREAMING_BASED_ON_NUM_TUNERS
    ret_value =
        CLIENT_DISABLE_LIVE_STREAMING_BASED_ON_NUM_TUNERS;
#endif
    return ret_value;
}

/*******************************************************************************
 *  Function Name   : CLIENT_IsEITEnabledForThirdPartyServicesInBouquet
 *  Description     : This function tells if EIT (EIT-SCH / EIT-PF) need to be acquired
 *                    for other n/w services which are listed in bouquet
 *
 *  Parameters      : None.
 *  Returns         : BOOLEAN: TRUE, if EIT need to be acquired.
 *                             FALSE, otherwise.
 *
 ******************************************************************************/
BOOLEAN CLIENT_IsEITEnabledForThirdPartyServicesInBouquet(void)
{
    BOOLEAN ret_value = TRUE;

#ifdef CLIENT_ENABLE_EIT_ACQUISITION_FOR_THIRD_PARTY_SERVICES_IN_BOUQUET
    ret_value =
        CLIENT_ENABLE_EIT_ACQUISITION_FOR_THIRD_PARTY_SERVICES_IN_BOUQUET;
#endif

    return ret_value;
}

/*******************************************************************************
 *  Function Name   : CLIENT_GetApplicationMenuConfig
 *  Description     : Function to get project defined menu configuration
 *  Client macro ex : #define CLIENT_APPLICATION_MENU_CONFIG {1,5,{1,4,7,9,10}}
 *
 *  Parameters      : menu_config.
 *  Returns         : OK if client maco is defined, otherwise error
 *
 *
 ******************************************************************************/
STATUS CLIENT_GetApplicationMenuConfig(_out_ APP_MENU_BLOCK_DEFAULT_CONFIG *menu_config)
{
    STATUS status = ERROR;
#ifdef CLIENT_APPLICATION_MENU_CONFIG
    APP_MENU_BLOCK_DEFAULT_CONFIG block_config = CLIENT_APPLICATION_MENU_CONFIG;
    if (NULL != menu_config)
    {
        *menu_config = block_config;
        status = OK;
    }
#endif

    return status;
}

/*******************************************************************************
*  Function Name : CLIENT_GetActiveOutputPortConfig
*  Description   : Function to get the default active video output ports.
*                  If project has not defined default value than all the ports wil
*                  be enabled by default.
*
*  Parameters    : _in_ USHORT pointer
*                  Default active port list
*
*  Returns       : void
*
******************************************************************************/
void CLIENT_GetActiveOutputPortConfig(_out_ USHORT *default_active_ports)
{
#ifdef CLIENT_ACTIVE_OUTPUT_PORT_CONFIG
    *default_active_ports = CLIENT_ACTIVE_OUTPUT_PORT_CONFIG;
#else
    *default_active_ports = 0xFFFF;
#endif
}

/*******************************************************************************
*  Function Name : CLIENT_GetDefaultLNBConnectionConfig
*  Description   : Function to get the LNB Connection configuration.
*
*  Parameters    : _out_ void* connection_config
*
*  Returns       : OK/ERROR
*
******************************************************************************/
STATUS CLIENT_GetDefaultLNBConnectionConfig(_out_ void* connection_config)
{
    STATUS status = ERROR;

#ifdef CLIENT_DEFAULT_LNB_CONNECTION_CONFIG
    STORAGE_LNB_CONNECTION_CONFIG_INFO* temp_connection_config = NULL;
    if(connection_config != NULL)
    {
        temp_connection_config = (STORAGE_LNB_CONNECTION_CONFIG_INFO*)connection_config;
        STORAGE_LNB_CONNECTION_CONFIG_INFO conn_config = CLIENT_DEFAULT_LNB_CONNECTION_CONFIG;
        temp_connection_config->connection_type = conn_config.connection_type;
        temp_connection_config->are_tuners_looped = conn_config.are_tuners_looped;
        status = OK;
    }
#endif
    return status;
}

#ifdef CLOSED_CAPTIONS_USED
/* ULive01163494:CLONE of 1288956: Configuring the Closed Caption display params
********************************************************************************
* Function Name : CLIENT_GetClosedCaptionConfigParams
*
* Description   : This function will get the closed caption config params. If
*                 any of the params is not required then project need to define
*                 the corresponding member as AUTO.
*                 Syntax:
*                  #define CLIENT_CLOSED_CAPTION_CONFIG_PARAMS {
*                       APICC_PEN_SIZE<ePenSize>,
*                       APICC_FONT<eCurrentFont>,
*                       APICC_COLOUR<eBackgroundColour>,
*                       APICC_COLOUR<eForegroundColour>,
*                       APICC_COLOUR<eWindowColour>,
*                       APICC_OPACITY<eBackgroundOpacity>,
*                       APICC_OPACITY<eForegroundOpacity>,
*                       APICC_OPACITY<eWindowOpacity>,
*                       APICC_BORDER_STYLE<eBorderStyle>}
*                   For an Example:
*                   #define CLIENT_CLOSED_CAPTION_CONFIG_PARAMS {
*                       APICC_PEN_SIZE_AUTO, APICC_FONT_AUTO, APICC_COLOUR_AUTO,
*                       APICC_COLOUR_AUTO, APICC_COLOUR_AUTO, APICC_OPACITY_AUTO,
*                       APICC_OPACITY_AUTO, APICC_OPACITY_AUTO, APICC_BORDER_AUTO}
*
* Parameters    : _out_ void *cc_params
*
* Returns       : Returns the config params defined for the project and status.
*
*******************************************************************************/
STATUS CLIENT_GetClosedCaptionConfigParams(_out_ void *cc_params)
{
    STATUS status = ERROR;

#ifdef CLIENT_CLOSED_CAPTION_CONFIG_PARAMS
    APICC_CONFIG_PARAMS cc_config_param = CLIENT_CLOSED_CAPTION_CONFIG_PARAMS;

    if (NULL != cc_params)
    {
        memcpy(cc_params ,&cc_config_param, sizeof(APICC_CONFIG_PARAMS));
        status = OK;
    }
#endif

    return status;
}

/*******************************************************************************
* Function Name : CLIENT_isCCInsertionOnVBIEnabled
*
* Description   :. enable/disable Closed Caption data reinsertion on VBI(vertical blank interval) lines.
*
* Parameters    : void
*
* Returns       : Returns the value(TRUE/FALSE) defined for the project. Default
*                 it returns FALSE.
*
*******************************************************************************/

BOOLEAN CLIENT_isCCInsertionOnVBIEnabled(void)
{
    BOOLEAN ret = FALSE;

#ifdef CLIENT_ENABLE_CC_REINSERTION_ON_VBI
    ret = CLIENT_ENABLE_CC_REINSERTION_ON_VBI;
#endif

    return ret;
}
#endif /* CLOSED_CAPTIONS_USED */

/*******************************************************************************
 *
 *  Function Name : CLIENT_IsADAcquisitionRequiredOnBootUp
 *  Description   : To know whether the AD Acquisition required on boot-up or not..
 *                  If TRUE acquisition required otherwise not required to acquire.
 *
 *  Parameters    : none
 *  Returns       : TRUE/FALSE
 *
******************************************************************************/
BOOLEAN CLIENT_IsADAcquisitionRequiredOnBootUp(void)
{
    BOOLEAN acquisition_required = FALSE;

#ifdef CLIENT_AD_ACQUISITION_REQUIRED_ON_BOOT_UP
        acquisition_required = CLIENT_AD_ACQUISITION_REQUIRED_ON_BOOT_UP;
#endif

    return acquisition_required;
}


/*******************************************************************************
*  Function Name : CLIENT_GetFrontPanelDisplaySetting
*  Description   : Function to get the front panel display setting.
*                  If project has not defined a value then by default it is enabled
*
*  Parameters    : None
*
*  Returns       : Front panel display status
*
******************************************************************************/
UBYTE CLIENT_GetFrontPanelDisplaySetting(void)
{
    UBYTE fp_display = 0x01;
#ifdef CLIENT_FRONT_PANEL_CONFIG
    fp_display = CLIENT_FRONT_PANEL_CONFIG;
#endif
    return fp_display;
}

/*******************************************************************************
*  Function Name : CLIENT_GetUserInactiveTime
*  Description   : Function to get the time beyond which if there is no user action,
                   the system is considered to be in inactive state.
*                  If project has not defined a value then by default it is 0
*
*  Parameters    : None
*
*  Returns       : Front panel display status
*
******************************************************************************/
ULONG CLIENT_GetUserInactiveTime(void)
{
    ULONG idle_time = 0;
#ifdef CLIENT_USER_INACTIVE_TIME
    idle_time = CLIENT_USER_INACTIVE_TIME;
#endif
    return idle_time;
}

/*******************************************************************************
*  Function Name    : CLIENT_GetStandbyModeLuminosity
*  Description      : Function to get the luminosity value for STB standby state
*                     If project has not defined a value then by default it is 100%
*
*  Parameters       : None
*
*  Returns          : Front panel display status
*
******************************************************************************/
ULONG CLIENT_GetStandbyModeLuminosity(void)
{
    ULONG luminosity = LUMINOSITY_LEVEL_HIGH;
#ifdef CLIENT_STANDBY_MODE_LUMINOSITY
    luminosity = CLIENT_STANDBY_MODE_LUMINOSITY;
#endif
    return luminosity;
}

/*******************************************************************************
*  Function Name    : CLIENT_GetInactiveModeLuminosity
*  Description      : Function to get the luminosity value for STB inactive(no user activity post
*                     CLIENT_USER_INACTIVE_TIME defined time) state.
*                     If project has not defined a value then by default it is 100%
*
*  Parameters       : None
*
*  Returns          : Front panel display status
*
******************************************************************************/
ULONG CLIENT_GetInactiveModeLuminosity(void)
{
    ULONG luminosity = LUMINOSITY_LEVEL_HIGH;
#ifdef CLIENT_INACTIVE_MODE_LUMINOSITY
    luminosity = CLIENT_INACTIVE_MODE_LUMINOSITY;
#endif
    return luminosity;
}

/*******************************************************************************
*  Function Name    : CLIENT_GetActiveModeLuminosity
*  Description      : Function to get the luminolsity value in STB active state.
*                     If project has not defined a value then by default it is 100%
*
*  Parameters       : None
*
*  Returns          : Front panel display status
*
******************************************************************************/
ULONG CLIENT_GetActiveModeLuminosity(void)
{
    ULONG luminosity = LUMINOSITY_LEVEL_HIGH;
#ifdef CLIENT_ACTIVE_MODE_LUMINOSITY
    luminosity = CLIENT_ACTIVE_MODE_LUMINOSITY;
#endif
    return luminosity;
}

void *CLIENT_GetCustomService(UBYTE indx)
{
    CUSTOM_SERVICE *custom_serv = NULL;

#ifdef CLIENT_CUSTOM_SERVICES
        static CUSTOM_SERVICE custom_srv[SAFE_ARRAY_SIZE(EPGE_NV_MAX_CUSTOM_SERVICES)]
            = {CLIENT_CUSTOM_SERVICES};

        if (indx < EPGE_NV_MAX_CUSTOM_SERVICES)
        {
            custom_serv = &custom_srv[indx];
        }
#endif
    return (void *)custom_serv;
}

UBYTE CLIENT_GetBoxPurchaseMode(void)
{
    UBYTE purchase_mode = 0;

#ifdef CLIENT_DEFAULT_BOX_PURCHASE_MODE
    purchase_mode = CLIENT_DEFAULT_BOX_PURCHASE_MODE;
#endif

    return purchase_mode;

}

UBYTE CLIENT_GetServListAcqstnTimeout(void)
{
    UBYTE delay = 10; /* Delay is in seconds */

#ifdef CLIENT_SERV_LIST_ACQ_TIMEOUT
    delay = CLIENT_SERV_LIST_ACQ_TIMEOUT;
#endif

    return delay;
}



/******************************************************************************
 *  Function Name : CLIENT_GetResetFavoriteUserID
 *
 *  Description : returns the User ID for favorite channel to reset.
 *                     Ex: In GET while miragting from single user(set favorite with ALL_USER) to multi user
                              and currently they are using USER_ID_0. Need to be reset  from user ID ALL_USER to USER_ID_0.
                              so, this function will get the favorite user id from client.h.
 *  Parameters    : NONE
 *
 *  Returns       : UBYTE - user_id
******************************************************************************/
UBYTE CLIENT_GetResetFavoriteUserID(void)
{
    UBYTE user_id = (UBYTE) ILLEGAL_USER_ID;

#ifdef CLIENT_RESET_FAVORITE_USERID
    user_id = CLIENT_RESET_FAVORITE_USERID;
#endif

    return user_id;
}

/*******************************************************************************
*  Function Name : CLIENT_GetAdDataSource
*  Description   : Function to get the data acquisition medium selected for the project.
*
*  Parameters    : None
*
*  Returns       : Type of Medium
*
******************************************************************************/
AD_DATA_SOURCE CLIENT_GetAdDataSource(void)
{
    AD_DATA_SOURCE medium = AD_DATA_SOURCE_MHC;
#ifdef CLIENT_AD_DATA_SOURCE
    medium = CLIENT_AD_DATA_SOURCE;
#endif
    return medium;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_UseBouquetOffsetForIPMode
 *  Description   :     Specify whether bouquet offset need to be added for pure IP mode.
 *                          Default is TRUE.
 *
 *  Parameters    :   none
 *
 *  Returns       :     BOOLEAN
 *
 *******************************************************************************/
BOOLEAN CLIENT_UseBouquetOffsetForIPMode (void)
{
    /* Default value to use if not defined, as EPG Engine requires this value */
    BOOLEAN use_offset = TRUE;

#ifdef CLIENT_USE_BOUQUET_OFFSET_FOR_IP_MODE
    use_offset = CLIENT_USE_BOUQUET_OFFSET_FOR_IP_MODE;
#endif

    return use_offset;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_UseBouquetOffsetForIPMCOTTMode
 *  Description   :    Returns the Hybrid Bouquet offset value defined in the client.h
 *
 *
 *  Parameters    :   none
 *
 *  Returns       :     USHORT - client defined offset value
 *
 *******************************************************************************/
USHORT CLIENT_GetBouquetOffsetForIPMCOTTMode (void)
{
    USHORT bouqet_offset = 0;
#ifdef CLIENT_BOUQUET_OFFSET_FOR_HYBRID
    bouqet_offset =  CLIENT_BOUQUET_OFFSET_FOR_HYBRID;
#endif
    return bouqet_offset;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetBouquetOffsetForHybrid
 *  Description   :    Returns the Bouquet offset value which is used by EPG Enginesto obtain the
 *                          Bouqet ID. In the current design Engine NVRAM area we can store only one
 *                          bouquet ID, so when the system is in hybrid mode we need to add this offset
 *                          to main bouqute ID and need to set both bouquet ids with CORE.
 *
 *  Parameters    :   none
 *
 *  Returns       :     USHORT
 *
 *******************************************************************************/
USHORT CLIENT_GetBouquetOffsetForHybrid (void)
{
    /* Default value to use if not defined, as EPG Engine requires this value */
    USHORT bouqet_offset = 0;

#if (defined FEATURE_ALL || defined WIN32)
    /* For MHDK & Cruise control builds */
    #ifdef CLIENT_BOUQUET_OFFSET_FOR_HYBRID
        bouqet_offset = CLIENT_BOUQUET_OFFSET_FOR_HYBRID;
    #endif /* END CLIENT_BOUQUET_OFFSET_FOR_HYBRID*/
#else
/* APIGetInstallationMode is expected to return ILLEGAL_FEATURE if the feature is not defined*/
#if(defined FEATURE_HYBRID_SERVICE_LIST || defined ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY)
    #ifdef CLIENT_BOUQUET_OFFSET_FOR_HYBRID
        bouqet_offset = CLIENT_BOUQUET_OFFSET_FOR_HYBRID;
    #endif /* END CLIENT_BOUQUET_OFFSET_FOR_HYBRID*/
#endif /* FEATURE_HYBRID_SERVICE_LIST || ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY */
#endif /* End (defined FEATURE_ALL || defined WIN32) */

    return bouqet_offset;
}

#ifdef ENABLE_USER_PRIVATE_DATA_SUPPORT
/* Get the user private data stream type value,
        for getting the user private data PID */
ULONG CLIENT_GetStreamAuxPrivateDataTimeout(void)
{
    ULONG TimeOut = 0x00;

#ifdef CLIENT_USER_PRIVATE_DATA_COLLECTION_CONFIG
    USER_PRIVATE_DATA_COLLECTION_CONFIG user_private_data_config = CLIENT_USER_PRIVATE_DATA_COLLECTION_CONFIG;

    TimeOut = user_private_data_config.PDTTimeOut;
#endif /* CLIENT_USER_PRIVATE_DATA_COLLECTION_CONFIG */

    return TimeOut;
}

/* Get the user private data stream type value,
        for getting the user private data PID */
UBYTE CLIENT_GetStreamAuxPrivateDataTableId(void)
{
    UBYTE Table_id = 0xFF;

#ifdef CLIENT_USER_PRIVATE_DATA_COLLECTION_CONFIG
    USER_PRIVATE_DATA_COLLECTION_CONFIG user_private_data_config = CLIENT_USER_PRIVATE_DATA_COLLECTION_CONFIG;

    Table_id = user_private_data_config.TableId;
#endif /* CLIENT_USER_PRIVATE_DATA_COLLECTION_CONFIG */

    return Table_id;
}

/* Get the stream type value in which the Auxillary private data pid is transmitted */
UBYTE CLIENT_GetAuxPrivateDataStreamType(void)
{
    UBYTE PrivateDataStreamVal = 0xFF;

#ifdef CLIENT_USER_PRIVATE_DATA_COLLECTION_CONFIG
    USER_PRIVATE_DATA_COLLECTION_CONFIG user_private_data_config = CLIENT_USER_PRIVATE_DATA_COLLECTION_CONFIG;

    PrivateDataStreamVal = user_private_data_config.StreamType;
#endif /* CLIENT_USER_PRIVATE_DATA_COLLECTION_CONFIG */

    return PrivateDataStreamVal;
}
#endif /* ENABLE_USER_PRIVATE_DATA_SUPPORT */

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetDefaultReminderAttributes
 *  Description   : Return the project defined default reminder attribute values
 *                  If project has not defined then the default vaules will be
 *                  consider_conflict_interval as 1(enabled),
 *                  conflict_interval as 5mins(300 seconds).
 *
 *  Example macro defination :
 *      #define CLIENT_DEFAULT_REMINDER_ATTRIBUTES_DATA  {1, 300 }
 *
 *  Parameters    : void *reminder_attributes
 *  Returns       : OK
 *
 ******************************************************************************/
void CLIENT_GetDefaultReminderAttributes(
    _out_ void *reminder_attributes)
{
    STORAGE_NVRAM_REMINDER_ATTRIBUTES *temp_reminder_attributes = NULL;
    if(reminder_attributes != NULL)
    {
        temp_reminder_attributes = (STORAGE_NVRAM_REMINDER_ATTRIBUTES *)reminder_attributes;

#ifdef CLIENT_DEFAULT_REMINDER_ATTRIBUTES_DATA
        STORAGE_NVRAM_REMINDER_ATTRIBUTES default_reminder_attributes = CLIENT_DEFAULT_REMINDER_ATTRIBUTES_DATA;
        temp_reminder_attributes->consider_conflict_interval = default_reminder_attributes.consider_conflict_interval;
        temp_reminder_attributes->conflict_interval = default_reminder_attributes.conflict_interval;
#else
        temp_reminder_attributes->consider_conflict_interval = 1;
        temp_reminder_attributes->conflict_interval = 300;
#endif
    }
}

/*******************************************************************************
 *  Function Name : CLIENT_GetDefaultTimeBasedMasterBlockConfig
 *  Description   : Function to get the default Time base master lock config value.
 *                  If project has not defined default value then module will
 *                  be disable by default.
 *  Returns       : returns default time based config, status
 ******************************************************************************/

STATUS CLIENT_GetDefaultTimeBasedMasterBlockConfig(_out_ void *time_based_block_config)
{
    STATUS status = ERROR;

    if (time_based_block_config != NULL)
    {
        #ifdef CLIENT_DEFAULT_TIME_BASED_MASTER_BLOCK_CONFIG
        {
            const STORAGE_TIME_BASED_BLOCK_CONFIG default_setting = CLIENT_DEFAULT_TIME_BASED_MASTER_BLOCK_CONFIG;

            ((STORAGE_TIME_BASED_BLOCK_CONFIG *)time_based_block_config)->enabled = default_setting.enabled;
            ((STORAGE_TIME_BASED_BLOCK_CONFIG *)time_based_block_config)->block_mode = default_setting.block_mode;
            ((STORAGE_TIME_BASED_BLOCK_CONFIG *)time_based_block_config)->recurrence_mode = default_setting.recurrence_mode;
            ((STORAGE_TIME_BASED_BLOCK_CONFIG *)time_based_block_config)->repeat_days = default_setting.repeat_days;
            ((STORAGE_TIME_BASED_BLOCK_CONFIG *)time_based_block_config)->start_time = default_setting.start_time;
            ((STORAGE_TIME_BASED_BLOCK_CONFIG *)time_based_block_config)->end_time = default_setting.end_time;

            status = OK;
        }
        #endif
        }

    return status;
}

/*******************************************************************************
 *  Function Name : CLIENT_GetDefaultTimeBasedServiceBlockConfig
 *  Description   : Function to get the default Time base service lock config value.
 *                  If project has not defined default value then module will
 *                  be disable by default.
 *  Returns       : returns default time based config, status
 ******************************************************************************/

STATUS CLIENT_GetDefaultTimeBasedServiceBlockConfig(_out_ void *time_based_block_config)
{
    STATUS status = ERROR;

    if (time_based_block_config != NULL)
    {
        #ifdef CLIENT_DEFAULT_TIME_BASED_SERVICE_BLOCK_CONFIG
        {
            const STORAGE_TIME_BASED_BLOCK_CONFIG default_setting = CLIENT_DEFAULT_TIME_BASED_SERVICE_BLOCK_CONFIG;

            ((STORAGE_TIME_BASED_BLOCK_CONFIG *)time_based_block_config)->enabled = default_setting.enabled;
            ((STORAGE_TIME_BASED_BLOCK_CONFIG *)time_based_block_config)->block_mode = default_setting.block_mode;
            ((STORAGE_TIME_BASED_BLOCK_CONFIG *)time_based_block_config)->recurrence_mode = default_setting.recurrence_mode;
            ((STORAGE_TIME_BASED_BLOCK_CONFIG *)time_based_block_config)->repeat_days = default_setting.repeat_days;
            ((STORAGE_TIME_BASED_BLOCK_CONFIG *)time_based_block_config)->start_time = default_setting.start_time;
            ((STORAGE_TIME_BASED_BLOCK_CONFIG *)time_based_block_config)->end_time = default_setting.end_time;
            status = OK;
        }
        #endif
    }

    return status;
}

/*******************************************************************************
 *  Function Name : CLIENT_GetSeriesDelimeter
 *  Description   : Return the project defined series delimiter values.
 *      Here a delimiter will be used to separate a series/group name,
 *      chapter number and episode name.
 *
 *      A client macro will be introduced for projects to specify the delimiters
 *      to be used. There will be 3 delimiters namely,
 *      1.  Group_name_start_delimiter
 *      2.  Chapter_number_start_delimiter
 *      3.  Episode_name_start_delimiter
 *
 *  Example macro defination :
 *      #define CLIENT_SERIES_DELIMITERS  {0x8C, 0x8D, 0x8E}
 *                       OR
 *      #define CLIENT_SERIES_DELIMITERS  {0x00, 0x8D, 0x8E}
 *                       OR
 *      #define CLIENT_SERIES_DELIMITERS  {0x00, 0x00, 0x8E}
 *
 * By default it will be considered that the project has not defined delimiters.
 *  Parameters    : _out_ SERIES_DELIMITERS *delimiters
 *  Returns       : OK - If project has defined delimiters,
 *                  ERROR - otherwise.
 *
 ******************************************************************************/
STATUS CLIENT_GetSeriesDelimeter(_out_ SERIES_DELIMITERS *delimiters)
{
    STATUS status = ERROR;

    if (delimiters != NULL)
    {
#ifdef CLIENT_SERIES_DELIMITERS
        static SERIES_DELIMITERS temp_delimiters = CLIENT_SERIES_DELIMITERS;

        delimiters->group_name = temp_delimiters.group_name;
        delimiters->chapter_number = temp_delimiters.chapter_number;
        delimiters->episode_name = temp_delimiters.episode_name;
        status = OK;
#endif
    }
    return status;
}

/*******************************************************************************
*
*  Function Name : CLIENT_GetSeriesEpisodeNumberVisibleSeparator
*  Description   :Returns the project defined separator if project defines
*   CLIENT_SERIES_VISIBLE_EPISODE_NUMBER_SEPATOR and OK, otherwise returns ERROR
*
*  Parameters  : _out_ visible_episode_num_separator -returns the project defined separator
*
*  Returns       : OK - If project has defined delimiters,
*                       ERROR - otherwise.
*
  *******************************************************************************/
  STATUS CLIENT_GetSeriesEpisodeNumberVisibleSeparator(_out_ UBYTE *visible_episode_num_separator)
{
    STATUS status = ERROR;

    if (visible_episode_num_separator != NULL)
    {
#ifdef CLIENT_SERIES_VISIBLE_EPISODE_NUMBER_SEPARATOR
        *visible_episode_num_separator = CLIENT_SERIES_VISIBLE_EPISODE_NUMBER_SEPARATOR;
        status = OK;
#endif
    }
    return status;
}

/*******************************************************************************
  *
  *  Function Name : CLIENT_GetCountForServiceRemoval
  *  Description   : Returns the limit "n" for the service to be persisted in the service list if it is not
  *                  found in the 'm' consecutive scans/downloads.
  *
  *  Parameters    : none
  *
  *  Returns       : USHORT count
  *
  *******************************************************************************/
 USHORT CLIENT_GetCountForServiceRemoval(void)
 {
    USHORT count = 3; /* By default,if the service is not found "3" times in scan or servist list dwnld,
    then only remove the service from the service list */

#ifdef CLIENT_COUNT_FOR_SERVICE_REMOVAL
    count = CLIENT_COUNT_FOR_SERVICE_REMOVAL;
#endif

    return count;
 }

/*******************************************************************************
*  Function Name : CLIENT_GetSoftwareDownloadBookingPriority
*  Description   : Function to get the Booking priority from client for software
*                  dowanload.
*
*  Parameters    : void
*
*  Returns       : ULONG priority from client
*
*******************************************************************************/
ULONG CLIENT_GetSoftwareDownloadBookingPriority (void)
{
    ULONG    booking_priority = 7;

    #ifdef CLIENT_MANDATORY_SOFTWARE_DOWNLOAD_BOOKING_PRIORITY
        booking_priority = CLIENT_MANDATORY_SOFTWARE_DOWNLOAD_BOOKING_PRIORITY;
    #endif

    return booking_priority;
}

/*******************************************************************************
*  Function Name : CLIENT_GetReviewBufferPriority
*  Description   : Function to get the RB priority from client
*
*  Parameters    : void
*
*  Returns       : ULONG priority from client
*
*******************************************************************************/
ULONG CLIENT_GetReviewBufferPriority (void)
{
    ULONG    booking_priority = 0;

    #ifdef REVIEW_BUFFER_EVENT_BOOKING_PRIORITY
        booking_priority = REVIEW_BUFFER_EVENT_BOOKING_PRIORITY;
    #endif

    return booking_priority;
}

/*******************************************************************************
*  Function Name : CLIENT_GetReviewBufferPriority
*  Description   : Function to get the remote booking priority from client
*
*  Parameters    : void
*
*  Returns       : ULONG priority from client
*
*******************************************************************************/
ULONG CLIENT_GetRemoteBookingPriority (void)
{
    ULONG    booking_priority = 5;

    #ifdef CLIENT_REMOTE_BOOKING_PRIORITY
        booking_priority = CLIENT_REMOTE_BOOKING_PRIORITY;
    #endif

    return booking_priority;
}

/*******************************************************************************
 *  Function Name : CLIENT_GetSupportedPVRCapabalities
 *  Description   : Returns the supported PVR capabilities.
 *                       Currently supported PVR capabalities are SCHEDULE_RECORD,MANUAL_RECORD,
 *                       SCHEDULE_SERIES,CONTENT_DOWNLOAD,VOD.
 *                       If the project does not define anything by default will return MASK_ALL.
 * NOTE: Currently this macro is supported  only for Companion device and it can be extended
 *           in future for other features.
 *
 *  Parameters    : void
 *  Returns       : ULONG
 *
 ******************************************************************************/
ULONG CLIENT_GetSupportedPVRCapabalities(void)
{
    ULONG pvr_capabilities = PVR_CAPABILITY_SUPPORTED_MASK_ALL ;

#ifdef CLIENT_SUPPORTED_PVR_CAPABILITIES
    pvr_capabilities = CLIENT_SUPPORTED_PVR_CAPABILITIES;
#endif

    return pvr_capabilities;
}


/*********************************************************************
 *  Function Name   : CLIENT_GetSecondaryPinControl
 *  Description     : This function will give the client default secondary pin
 *                      control information.
 *  Changes         :
 *  Parameters      : _in_ USHORT nv_index
 *                    _out_ CLIENT_SECONDARY_PIN_CONTROL_INFO *client_pin_info
 *
 *  Returns         : STATUS
 *********************************************************************/
STATUS CLIENT_GetSecondaryPinControl(_in_ USHORT item_index,
    _out_ void *client_pin_info)
{
    STATUS status = ERROR;
#ifdef CLIENT_SECONDARY_PIN_CONTROL
    USHORT num_elements = 0;
    CLIENT_SECONDARY_PIN_CONTROL_INFO loc_client_pin_info[] = CLIENT_SECONDARY_PIN_CONTROL;

    num_elements = NELEMENTS(loc_client_pin_info);
    if(item_index < num_elements)
    {
        *((CLIENT_SECONDARY_PIN_CONTROL_INFO*)client_pin_info) =
            loc_client_pin_info[item_index];
        status = OK;
    }
#endif

    return status;
}

/*******************************************************************************
*  Function Name : CLIENT_GetContentTransferThreshold
*  Description   : Function to get the default content transfer threshold value
*                  This specifies the value in percentage after which data
*                  should be transferred from internal disk to external disk
*                  be enabled by default. This is currently used for
*                  FEATURE_HDD_EXTENDER_SUPPORT feature
*
*  Parameters    : NONE
*
*  Returns       : UBYTE transfer_threshold
*
******************************************************************************/
UBYTE CLIENT_GetContentTransferThreshold(void)
{
    UBYTE transfer_threshold = 60;

#ifdef CLIENT_DEFAULT_CONTENT_TRANSFER_THRESHOLD
        transfer_threshold = CLIENT_DEFAULT_CONTENT_TRANSFER_THRESHOLD;
#endif

    return transfer_threshold;
}

/*******************************************************************************
 *  Function Name: CLIENT_GetDefaultEnabledUpnpServices
 *  Description     : This function gives default upnp services has to be enabled.
 *                     The services can be OR ed to initialize can refer api_upnp.h.
 *  Returns         : Return the default services to be enabled
 *
 ******************************************************************************/
ULONG CLIENT_GetDefaultEnabledUpnpServices(void)
{
    /* Need to use UPNP_SERVICES_ALL_SERVICES to enable all services */
    ULONG default_services = 0x000000FF;

    #ifdef CLIENT_DEFAULT_ENABLED_UPNP_DEVICE_SERVICES
        default_services = CLIENT_DEFAULT_ENABLED_UPNP_DEVICE_SERVICES;
    #endif

    return default_services;
}

/*******************************************************************************
 *  Function Name: CLIENT_GetDefaultBTAdapterFriendlyName
 *  Description     : This function gives default friendly name to be used for
 *                     bluetooth adapter.
 *  Returns         : STATUS OK on success, ERROR on failure
 *
 ******************************************************************************/
STATUS CLIENT_GetDefaultBTAdapterFriendlyName(_out_ UBYTE *friendly_name)
{
    STATUS status = ERROR;
    const UBYTE default_friendly_name[EPGE_NV_MAX_FRIENDLY_NAME_SIZE] = "STB_BT_DEVICE";

    if (friendly_name != NULL)
    {
#ifdef CLIENT_DEFAULT_BT_ADAPTER_FRIENDLY_NAME
        APIStrnCpy(friendly_name,CLIENT_DEFAULT_BT_ADAPTER_FRIENDLY_NAME,
                                   EPGE_NV_MAX_FRIENDLY_NAME_SIZE);
#else
        APIStrnCpy(friendly_name,default_friendly_name,
                                   EPGE_NV_MAX_FRIENDLY_NAME_SIZE);
#endif
        status = OK;
    }

   return status;
}

/*******************************************************************************
 *  Function Name: CLIENT_GetDefaultBTAutoConnectStatus
 *  Description     : This function will tell you whether auto connect feature is enabled or not.
 *  Returns         : true - enabled, false - disabled
 *
 ******************************************************************************/
BOOLEAN CLIENT_GetDefaultBTAutoConnectStatus(void)
{
    BOOLEAN ret_status = false;

#ifdef CLIENT_ENABLE_BLUETOOTH_AUTO_CONNECT
    ret_status = CLIENT_ENABLE_BLUETOOTH_AUTO_CONNECT;
#endif

    return ret_status;
}

/*******************************************************************************
 *  Function Name   : CLIENT_GetOCTServerClientOrder
 *  Description     : To get oct server list.
 *
 *  Parameters      : OCT_SERVER_TYPE **oct_server_order
 *  Returns         : On success - OK
 *                    otherwise  - ERROR
 *
 ******************************************************************************/

STATUS CLIENT_GetOCTServerClientOrder(void**oct_server_order)
{
    STATUS status = ERROR;

#ifdef CLIENT_OCT_SERVER_INFO_ORDER
    static OCT_SERVER_TYPE server_order[] = CLIENT_OCT_SERVER_INFO_ORDER;
    status = OK;
#else
    static OCT_SERVER_TYPE server_order[] = {0};
#endif

    *((OCT_SERVER_TYPE**)oct_server_order) = server_order;

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetDefaultJumpOffsetDuration
 *  Description   : This function is used for default NVRAM initialization. The macro
 *  EPGE_NV_PLAYBACK_CONTROL_SETTINGS needs to be enabled to allocate slot
 *  for JumpOffsetDuration.
 *  This value will be stored in seconds.
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : USHORT
 *
 ******************************************************************************/
USHORT CLIENT_GetDefaultJumpOffsetDuration (void)
{
    /* Default value to use if not defined, as EPG Engine requires this value */
    USHORT def_jump_offset_duration = 30;

    #ifdef CLIENT_DEFAULT_JUMP_OFFSET_DURATION_SECS
        def_jump_offset_duration = CLIENT_DEFAULT_JUMP_OFFSET_DURATION_SECS;
    #endif

    return def_jump_offset_duration;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetDefaultTrickplayBannerTimeout
 *  Description   : This function is used for default NVRAM initialization. The macro
 *  EPGE_NV_PLAYBACK_CONTROL_SETTINGS needs to be enabled to allocate slot
 *  for TrickplayBannerTimeout.
 *  This value will be stored in seconds.
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : USHORT
 *
 ******************************************************************************/
USHORT CLIENT_GetDefaultTrickplayBannerTimeout (void)
{
    /* Default value to use if not defined, as EPG Engine requires this value */
    USHORT def_trickplay_banner_timeout = 3;

    #ifdef CLIENT_DEFAULT_TRICKPLAY_BANNER_TIMEOUT_SECS
        def_trickplay_banner_timeout = CLIENT_DEFAULT_TRICKPLAY_BANNER_TIMEOUT_SECS;
    #endif

    return def_trickplay_banner_timeout;
}

/*********************************************************************
 *  Function Name      : CLIENT_GetDefaultDDOutputPreferred
 *  Description        : Returns default DD output Preferred
 *  Parameters         : Empty.
 *
 *  Returns            : UBYTE - Client preferred DD audio preference
 *********************************************************************/
UBYTE CLIENT_GetDefaultDDOutputPreferred(void)
{
    UBYTE default_DD_output_pref = DD_NOT_PREFERRED;
#ifdef CLIENT_DEFAULT_DD_OUTPUT_TYPE
    default_DD_output_pref = CLIENT_DEFAULT_DD_OUTPUT_TYPE;
#endif
    return default_DD_output_pref;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetDefaultSessionSettings
 *  Description   : It is used to get the default session values
 *
 *  Prototype macro definition:
 *  #define CLIENT_SESSION_SETTINGS  {Session start type,Queue option,Max transcode,Max transfer}
 *  Example macro definition:
 *  #define CLIENT_SESSION_SETTINGS  {0,0,1,1}
 *
 *  Parameters    : CLIENT_SESSION_SETTINGS *settings
 *  Returns       : returns OK if success, otherwise ERROR
 *
 *******************************************************************************/
STATUS CLIENT_GetDefaultSessionSettings (CLIENT_SESSION_SETTINGS *settings)
{
    STATUS status = ERROR;

    if (settings != NULL)
    {
#ifdef CLIENT_DEFAULT_SESSION_SETTINGS
        {
            CLIENT_SESSION_SETTINGS default_settings = CLIENT_DEFAULT_SESSION_SETTINGS;
            settings->start_type = default_settings.start_type;
            settings->queue_option = default_settings.queue_option;
            settings->max_active_transcode_session = default_settings.max_active_transcode_session;
            settings->max_active_transfer_session = default_settings.max_active_transfer_session;
        }
#else
        {
            settings->start_type = 0;/* session start immediately.*/
            settings->queue_option = 0;/* added to the bottom of the session queue */
            settings->max_active_transcode_session = 1;
            settings->max_active_transfer_session = 1;
        }
#endif
        status = OK;
    }

    return status;
}

/*******************************************************************************
*  Function Name : CLIENT_GetDbRefreshInfoOnBraodcasterUpdate
*  Description      : In order to refresh and defragment service list (favorite/profile)
*                   on Service list update. Defragment will be done only for
*                   Favourite database and this will be done only if project
*                   supports Favourite LCN.
*                   Note: Defragmentation will change FAV LCN.
*
*  Parameters : _out_ DB_REFRESH_INFO** db_refresh_info
*                      _out_ USHORT* num_elements

* Returns           : STATUS status
*                   OK -when Client macro is defined
*                   ERROR - otherwise
*
******************************************************************************/
STATUS CLIENT_GetDbRefreshInfoOnBraodcasterUpdate(_out_ DB_REFRESH_INFO **db_refresh_info,
                                                    _out_ USHORT *num_elements)
{
    STATUS status = ERROR;
    if ((db_refresh_info != NULL) && (num_elements != NULL))
    {
#ifdef CLIENT_DB_REFRESH_ON_BROADCASTER_SERVICELIST_UPDATE
        static DB_REFRESH_INFO client_info[] = {CLIENT_DB_REFRESH_ON_BROADCASTER_SERVICELIST_UPDATE};
        *db_refresh_info = client_info;
        *num_elements = NELEMENTS(client_info);
        status = OK;
#endif
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetEITSource
 *  Description   : Initialises the EIT source. By default the source will be BAT.
 *  Parameters    : None
 *  Returns       :
 *
 ******************************************************************************/
EIT_SOURCE CLIENT_GetEITSource(void)
{
        EIT_SOURCE source = EIT_SOURCE_BAT;
        #ifdef CLIENT_ENABLE_SI_ACQUISITION_FOR_OTHER_NETWORK
        source = EIT_SOURCE_FLASH;
        #endif
        #ifdef CLIENT_EIT_SOURCE
        source |= CLIENT_EIT_SOURCE;
        #endif
        return source;
}


/*******************************************************************************
*  Function Name        : CLIENT_GetDRMASAC4ListenerPortNumber
*  Description          : API used to get the port number for opening the SAC4
*                         session. This session will be used by Navigator to
*                         identify the dicovered device is in house hold or not.
*                         Also this can be used to encrypt and decrypt data send
*                         to server/client.
*  Parameters           : none
*  Returns              : STATUS
*                         OK - if Project configuration is defined
*                         ERROR - if undefined
******************************************************************************/
STATUS CLIENT_GetDRMASAC4ListenerPortNumber(USHORT *port_num)
{ /*ULive01944999*/
    STATUS status = ERROR;

#ifdef CLIENT_DRM_SAC4_LISTENER_PORT_NUMBER
    *port_num = CLIENT_DRM_SAC4_LISTENER_PORT_NUMBER;
    status = OK;
#endif

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetDefaultPDLSettings
 *  Description   : To get default PDL settings
 *                  This API is used to get default PDL settings for projects with
 *                  FEATURE_UNIFIED_PLANNER_SUPPORT enabled. Earlier, these settings
 *                  were maintained in EPG. With PPM, these settings were moved here.
 *  Prototype macro definition:
 *  #define CLIENT_DEFAULT_PDL_SETTINGS  {Min download notification frequency time,
 *                                        Max download notification frequency time,
 *                                        Playback mode, PDL download list size,
 *                                        Retry failed flag}
 *  Example macro definition:
 *  #define CLIENT_DEFAULT_PDL_SETTINGS  {2000, 10000, 0, 10, 0}
 *
 *  Parameters    : CLIENT_SESSION_SETTINGS *pdl_settings
 *  Returns       : returns OK if success, otherwise ERROR
 *
 *******************************************************************************/
STATUS CLIENT_GetDefaultPDLSettings(_out_ void *pdl_settings)
{
    STATUS status = ERROR;

#ifdef FEATURE_UNIFIED_PLANNER_SUPPORT

    if (NULL != pdl_settings)
    {
#ifdef CLIENT_DEFAULT_PDL_SETTINGS
        CLIENT_PDL_SETTINGS client_pdl_settings = CLIENT_DEFAULT_PDL_SETTINGS;
#else
        CLIENT_PDL_SETTINGS client_pdl_settings = {2000, 10000, 0, 10, 0};
#endif
        memcpy(pdl_settings, &client_pdl_settings, sizeof(CLIENT_PDL_SETTINGS));
        status = OK;
    }

#endif /* FEATURE_UNIFIED_PLANNER_SUPPORT */

    return status;
}

/*******************************************************************************
 *  Function Name   : CLIENT_GetPushPsuedoChannelNumbers
 *  Description        : Function gives the client specific push psudeo channel start range.
 *                             Engine considers a service as XPSUH service if its
 *                            psudeo channel number is >= CLIENT_PUSH_CHANNEL_NO.
 *
 *  Changes         :
 *  Returns         : USHORT - push channel no
 *
 *
 ******************************************************************************/

SERVICE_CHANNEL_NUM CLIENT_GetPushPsuedoChannelNumber(void)
{
    /* Default value to use if not defined, as EPG Engine requires this value */
    SERVICE_CHANNEL_NUM push_channel_no  = 0;

#if (defined FEATURE_ALL || defined WIN32)

   /* For MHDK & Cruise control builds */
    #ifdef CLIENT_PUSH_CHANNEL_NO
        push_channel_no = CLIENT_PUSH_CHANNEL_NO;
#endif /*END CLIENT_PUSH_CHANNEL_NO*/
#else

   /* For projects */
#ifdef XPUSH_USED

  /*ULive00674650 any of the projects that supports FEATURE_XPUSH have to configure
       the value of CLIENT_PUSH_CHANNEL_NO as an xpsuh service can be identified through
       the pseudo channel number only.*/
    push_channel_no = CLIENT_PUSH_CHANNEL_NO;
#endif /* End XPUSH_USED */

#endif /* End (defined FEATURE_ALL || defined WIN32) */

    return push_channel_no;
}


/*******************************************************************************
 *  Function Name   : CLIENT_GetServiceTuneBlockParam
 *  Description     : This function gives client specifiec service tune block
 *                     parameter.
 *
 *  Parameters      : SERVICE_TUNE_BLOCK_PARAMS *serv_tune_block_param
 *                    Description of each members are below:
 *                    USHORT: region_block_index - defines region block index
 *
 *                    USHORT: personal_bit_value - defines personal bit value
 *
 *                    SERVICE_CACHE_TYPE_MASK:service_cache_type_mask defines service
 *                            cache type belongs to FTA or DVB
 *
 *                    SERVICE_TYPE_MASK- service_type_mask defines service type
 *
 *
 *  Returns         : Returns the status
 *
 ******************************************************************************/

STATUS
    CLIENT_GetServiceTuneBlockParam(SERVICE_TUNE_BLOCK_PARAMS *serv_tune_block_param)
    {
        STATUS status                                   = ERROR;

        if(serv_tune_block_param != NULL)
        {
#ifdef CLIENT_UNSUPPORTED_SERVICE_TYPE_MASK
            serv_tune_block_param->service_type_mask = CLIENT_UNSUPPORTED_SERVICE_TYPE_MASK;
            status = OK;
#endif /* end of CLIENT_UNSUPPORTED_SERVICE_TYPE_MASK */

#ifdef CLIENT_SERVICE_TUNE_BLOCK_BASED_ON_PERSONAL_BIT
            {
                SERVICE_TUNE_BLOCK_PARAMS tune_block_param = CLIENT_SERVICE_TUNE_BLOCK_BASED_ON_PERSONAL_BIT;

                serv_tune_block_param->personal_bit_value           = tune_block_param.personal_bit_value;
                serv_tune_block_param->region_block_index           = tune_block_param.region_block_index;
                serv_tune_block_param->service_cache_type_mask      = tune_block_param.service_cache_type_mask;
                serv_tune_block_param->service_type_mask            = tune_block_param.service_type_mask;
                status = OK;
            }
#endif /* end of CLIENT_SERVICE_TUNE_BLOCK_BASED_ON_PERSONAL_BIT */

        }
        return status;
    }

/*******************************************************************************
*  Function Name : CLIENT_GetServiceTypeOfDataService
*  Description   : Function to get the service type of data service
*
*  Parameters    : None
*
*  Returns       : service type of data service
*
******************************************************************************/
UBYTE CLIENT_GetServiceTypeOfDataService(void)
{
    UBYTE service_type_data_service = INVALID_SERVICE_TYPE;
#ifdef ENABLE_DATA_SERVICE
#ifdef CLIENT_SERVICE_TYPE_FOR_DATA_SERVICE
    service_type_data_service = CLIENT_SERVICE_TYPE_FOR_DATA_SERVICE;
#endif
#endif /* ENABLE_DATA_SERVICE */
    return service_type_data_service;
}

/*******************************************************************************
*  Function Name : CLIENT_GetFeatureAuthorizationInfo
*  Description   : This methods gets the information required to authorize features.
*                  It gives the information about what needs to be validated for
*                  a particular feature.
*                  for ex:
*                  CLIENT_FEATURE_AUTHORIZATION_INFO {FEATURE_ID_COMPANION_DEVICE,
*                            FEATURE_AUTHORIZATION_TYPE_CA_PERSONAL_BITS,
*                            {CARD_PERSONAL_AREA_A, 204, TRUE}}
*                  Function will first check for macro,
*                  CLIENT_FEATURE_AUTHORIZATION_INFO, if not defined then checks
*                  for CLIENT_PERSONAL_BIT_POSITION_VS_FEATURE.
*
*                  It is preferred to use CLIENT_FEATURE_AUTHORIZATION_INFO
*                  macro. CLIENT_PERSONAL_BIT_POSITION_VS_FEATURE is supported for
*                  backward compatibility.
*
*  Parameters    : _in_out_ FEATURE_AUTHORIZATION_INFO* - The feature_Id,
*                           and its corresponding validation data.
*  Returns       : OK on success and ERROR if this feature isn't defined.
*
*******************************************************************************/
STATUS CLIENT_GetFeatureAuthorizationInfo(_in_out_
                                 FEATURE_AUTHORIZATION_INFO *authorization_info)
{
    STATUS status = ERROR;
#if (defined CLIENT_FEATURE_AUTHORIZATION_INFO || defined CLIENT_PERSONAL_BIT_POSITION_VS_FEATURE)
    UBYTE arr_size = 0;
    UBYTE count = 0;
#endif

    if (authorization_info != NULL)
    {
#ifdef CLIENT_FEATURE_AUTHORIZATION_INFO
        FEATURE_AUTHORIZATION_INFO auth_info_array[] = CLIENT_FEATURE_AUTHORIZATION_INFO;

        arr_size = NELEMENTS(auth_info_array);

        for (count = 0; count < arr_size; count++)
        {
            if (auth_info_array[count].feature_id == authorization_info->feature_id)
            {
                *authorization_info = auth_info_array[count];
                status = OK;
                break;
            }
        }
#else
#ifdef CLIENT_PERSONAL_BIT_POSITION_VS_FEATURE
        FEATURE_PERSONAL_BIT_INFO bit_info_array[] = CLIENT_PERSONAL_BIT_POSITION_VS_FEATURE;

        arr_size = NELEMENTS(bit_info_array);

        for (count = 0; count < arr_size; count++)
        {
            if (bit_info_array[count].feature_id == authorization_info->feature_id)
            {
                authorization_info->authorization_type = FEATURE_AUTHORIZATION_TYPE_CA_PERSONAL_BITS;
                authorization_info->data.ca_per_bit_info.region_id = bit_info_array[count].region_id;
                authorization_info->data.ca_per_bit_info.bit_position = bit_info_array[count].start_bit_position;
                authorization_info->data.ca_per_bit_info.authorization_flag = TRUE;
                status = OK;
                break;
            }
        }
#endif
#endif
    }
    return status;
}

/*******************************************************************************
 *  Function Name   : CLIENT_GetBlockedPushServiceTypeMask
 *
 *  Description     : This function gives the list of service type mask that are
 *                    bloked for XPUSH signup booking to be done.
 *
 *
 *  Returns         : SERVICE_TYPE_MASK - service_type_mask defines service type
 *
 ******************************************************************************/
SERVICE_TYPE_MASK CLIENT_GetPushBlockedServiceTypeMask(void)
{
    SERVICE_TYPE_MASK service_type_mask = SERV_TYPE_MASK_UNKNOWN;

#ifdef CLIENT_PUSH_NOT_ALLOWED_SERVICE_TYPE_MASKS
        service_type_mask = CLIENT_PUSH_NOT_ALLOWED_SERVICE_TYPE_MASKS;
#endif /* CLIENT_PUSH_NOT_ALLOWED_SERVICE_TYPE_MASKS */

    return service_type_mask;
}

/*******************************************************************************
 *  Function Name   : CLIENT_GetJitWindow
 *
 *  Description     :
 *
 *
 *  Returns         : ULONG -
 *
 ******************************************************************************/
ULONG CLIENT_GetJitWindow(void)
{
    /* Default value to use if not defined, as EPG Engine requires this value */
    ULONG jit_window  = 0;

    /* CLIENT_JIT_WINDOW_DURATION should be only defined in client.h.
       If its value is not (6* 60* 60) as it is the default value set always  */
    #ifdef CLIENT_JIT_WINDOW_DURATION
        jit_window = CLIENT_JIT_WINDOW_DURATION;
    #endif

    return jit_window;
}

/*******************************************************************************
 *  Function Name   : CLIENT_GetQuickSearchDuration
 *
 *  Description     :
 *
 *
 *  Returns         : ULONG -
 *
 ******************************************************************************/
ULONG CLIENT_GetQuickSearchDuration(void)
{
    /* Default value to use if not defined, as EPG Engine requires this value */
    ULONG quick_searc_dur  = 0;

    /* CLIENT_QUICK_SEARCH_DURATION should be only defined in client.h.
       If its value is not (30* 60) as it is the default value set always  */
    #ifdef CLIENT_QUICK_SEARCH_DURATION
        quick_searc_dur = CLIENT_QUICK_SEARCH_DURATION;
    #endif

    return quick_searc_dur;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_IsXPUSHStartTimeBasedDeletionSupported
 *  Description   : To know whether the project supports Start time based deletion or not
 *  Parameters    : None
 *  Returns       : BOOLEAN
                         TRUE : Start time based deletion supported.
                         FALSE: Start time based deletion not supported.
 *
 ******************************************************************************/
BOOLEAN CLIENT_IsXPUSHStartTimeBasedDeletionSupported(void)
{
    BOOLEAN is_supported = FALSE;

#ifdef CLIENT_XPUSH_START_TIME_BASED_DELETION_SUPPORT
    is_supported = CLIENT_XPUSH_START_TIME_BASED_DELETION_SUPPORT;
#endif

    return is_supported;
}

/*******************************************************************************
*  Function Name : CLIENT_GetCAExpiryDateTypesSupported
*  Description   : Function to get the expiry dates type to be set for OPPV events.
*                  If only MED needs to be set then the value of
*                  CLIENT_CA_OPPV_EXPIRY_DATES_SUPPORTED_MASK should be 0x0001.
*                  If only FED needs to be set then the value should be 0x0002.
*                  If both are required then the value should be 0x0003.
*
*  Parameters    : ULONG *expiry_dates_types
*                  Bit mask based on which the expiry dates for OPPV events will
*                  be set with XTV
*
*  Returns       : Returns the status
*
******************************************************************************/
STATUS CLIENT_GetCAExpiryDateTypesSupported(ULONG *expiry_dates_types)
{
    STATUS status = ERROR;

#ifdef CLIENT_CA_OPPV_EXPIRY_DATES_SUPPORTED_MASK
    *expiry_dates_types = CLIENT_CA_OPPV_EXPIRY_DATES_SUPPORTED_MASK;
    status = OK;
#endif

    return status;
}

/*******************************************************************************
*  Function Name : CLIENT_GetLinearEventsExpiryDateTypesSupported
*  Description   : Function to get the expiry dates type to be set for GRID events.
*                  If only MED needs to be set then the value of
*                  CLIENT_LINEAR_EVENTS_EXPIRY_DATES_SUPPORTED_MASK should be 0x0001.
*                  If only FED needs to be set then the value should be 0x0002.
*                  If both are required then the value should be 0x0003.
*
*  Parameters    : ULONG *expiry_dates_types
*                  Bit mask based on which the expiry dates for subscription events will
*                  be set with XTV
*
*  Returns       : Returns the status
*
******************************************************************************/
STATUS CLIENT_GetLinearEventsExpiryDateTypesSupported(ULONG *expiry_dates_types)
{
    STATUS status = ERROR;

#ifdef CLIENT_LINEAR_EVENTS_EXPIRY_DATES_SUPPORTED_MASK
    *expiry_dates_types = CLIENT_LINEAR_EVENTS_EXPIRY_DATES_SUPPORTED_MASK;
    status = OK;
#endif

    return status;
}

/*********************************************************************
 *  Function Name   : CLIENT_GetCardlessOpFeatureSupportList
 *  Description     : This function will return the feature list with cardless
 *                    operation supported mode.
 *  Changes         :
 *  Parameters      : Out - feature_list
 *                    Out - feature_list count
 *
 *  Returns         : STATUS
 *                      ERROR - Feature list is not defines.
 *                          Components need to take default action
 *                      OK - It return valid feature list
 *********************************************************************/
STATUS CLIENT_GetCardlessOpFeatureSupportList(CLIENT_FEATURE_IN_CARD_LESS **feature_list,
                                                USHORT *no_of_configs )
{
    STATUS status = ERROR;

#ifdef CLIENT_FEATURE_LIST_SUPPORTED_IN_CARD_LESS
    if ((NULL != feature_list) && (NULL != no_of_configs))
    {
        *no_of_configs =
                sizeof(cardless_feature) / sizeof(CLIENT_FEATURE_IN_CARD_LESS);
        *feature_list = cardless_feature;

        status = OK;
    }
#endif

    return status;
}

/*******************************************************************************
 *
 *  Function Name : GetUnicastSwdldParamsFromClientcfg
 *  Description   : reads the Unicast download param values from the config if not read already
 *
 *  Parameters    : void
 *
 *  Changes       :
 *  Returns       : void
 ******************************************************************************/
static void GetUnicastSwdldParamsFromClientcfg(void)
{
    if (f_ipunicast_params_read == FALSE)
    {
        SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
        uint32_t      url_length = (uint32_t) UNICAST_URL_LENGTH;
        size_t          size = UNICAST_URL_LENGTH * sizeof(UBYTE);

        if (OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
        {
            f_ipunicast_default_url = (UBYTE *)APIMalloc(size);
            if (f_ipunicast_default_url != NULL)
            {
#ifdef ENABLE_SAFEC_LIB_SUPPORT
                memset_s(f_ipunicast_default_url, size, 0, size);
#else
                memset(f_client_network_info, 0, size);
#endif /*ENABLE_SAFEC_LIB_SUPPORT*/

                if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(file_handle,
                                                                          "IP_SWDOWNLOAD_PARAMETERS",
                                                                          "SWDLD_CTRL_FILE_PATH",
                                                                          &url_length,
                                                                          (char*) f_ipunicast_default_url))
                {
                    /* Take some default value instead */
                    strncpy_s(f_ipunicast_default_url, UNICAST_URL_LENGTH, DEFAULT_IP_UNICAST_URL, strlen(DEFAULT_IP_UNICAST_URL));
                }
            }
        }

        if (SYSTEMCONFIG_STATUS_OK != (SYSTEMCONFIG_GetIntegerValue(file_handle,
                                                                      "IP_SWDOWNLOAD_PARAMETERS",
                                                                      "SWDLD_SWVERSION",
                                                                      &f_ipunicast_default_version)))
        {
            f_ipunicast_default_version = 0xFFFF;
        }

        f_ipunicast_params_read = TRUE;
    }
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetUnicastDefaultSwdldVersion
 *  Description   : Fetch the default URL for control file and return it on request
 *
 *  Parameters    : O/P parameter : Unicast IP default sw version
 *  Changes       :
 *  Returns       : STATUS OK/ERROR.
 *
 ******************************************************************************/
STATUS CLIENT_GetUnicastDefaultSwdldVersion(USHORT   *version)
{
    STATUS rc = OK;

    GetUnicastSwdldParamsFromClientcfg();
    *version = f_ipunicast_default_version;

    return rc;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetUnicastDefaultSwdldCtrlFilePath
 *  Description   : Fetch the default URL for control file and return it on request
 *
 *  Parameters    : O/P parameter : Unicast IP download URL.
 *  Changes       :
 *  Returns       : STATUS OK/ERROR.
 *
 ******************************************************************************/
STATUS CLIENT_GetUnicastDefaultSwdldCtrlFilePath(UBYTE **dld_url)
{
    STATUS rc = OK;


    GetUnicastSwdldParamsFromClientcfg();
    *dld_url = f_ipunicast_default_url;

    return rc;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetDownloadTuningData
 *  Description   : So far we were updating the SI multicast IP address into FDCA, which was not correct.
 *                : we are suppose to update the download tuning parameter into FDCA. Hence, added new client
 *                : interface (CLIENT_GetDownloadTuningData) to return the download tuning paramter.
 *
 *  Parameters    : I/P parameter : entry_point_index - For returning the delivery descriptor corresponds to the
 *                                  specified entry point.
 *
 *                  O/P parameter : delivery_desc - IP download delivery descriptor.
 *  Changes       :
 *  Returns       : STATUS OK/ERROR.
 *
 ******************************************************************************/
STATUS CLIENT_GetDownloadTuningData(_in_ USHORT entry_point_index, _out_ DELIVERY_DESC *delivery_desc)
{
    STATUS rc = ERROR;

    if (NULL == delivery_desc)
    {
        return rc;
    }
    switch (delivery_desc->tag)
    {
        case IP_DELIVERY_TAG:
#ifdef CLIENT_DEFAULT_DOWNLOAD_IP_TUNING_DATA
        {
            rc = OK;
            delivery_desc->network.ip = f_DldIPTuningData;
            if (delivery_desc->network.ip.address_type == ADDRESS_TYPE_DOMAIN_NAME)
            {
                memcpy(&(delivery_desc->network.ip.address.host_name[0]),
                       &(f_DldIPDesc.host_name_desc),
                           sizeof(UBYTE) * MAX_HOST_NAME_LENGTH);
            }
            else if (delivery_desc->network.ip.address_type ==
                     ADDRESS_TYPE_IP_ADDRESS)
            {
                delivery_desc->network.ip.address.ip_address.type =
                    f_DldIPDesc.ip_addr.type;

                if (delivery_desc->network.ip.address.ip_address.type ==
                    IPV4_ADDRESS_TYPE)
                {
                    delivery_desc->network.ip.address.ip_address.address.IPv4_Address =
                        f_DldIPDesc.ip_addr.IPv4_Address;
                }
                else if (delivery_desc->network.ip.address.ip_address.type ==
                         IPV6_ADDRESS_TYPE)
                {
                    memcpy(&(delivery_desc->network.ip.address.ip_address.address.IPv6_Address[0]),
                           &(f_DldIPDesc.ip_addr.IPv6_Address[0]),
                           sizeof(UBYTE) * IPV6_ADDRESS_LENGTH);
                }
            }
            else
            {
                rc = ERROR;
            }
        }
#elif defined CLIENT_DEFAULT_IP_TUNING_DATA
        rc = CLIENT_getDefaultTuningData(entry_point_index, delivery_desc);
#endif
            break;
        default:
            break;
    }
    return rc;
}
/*********************************************************************
 *  Function Name   : CLIENT_GetEDIDDefaultAudioPreference
 *  Description        : Returns default audio supported by TV if the EDID acquisition
 *                      fails on HDMI port
 *  Parameters       : Empty.
 *
 *  Returns            : UBYTE - Default EDID audio preference
 *********************************************************************/
UBYTE CLIENT_GetEDIDDefaultAudioPreference(void)
{
    UBYTE default_audio_pref = DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF;
#ifdef CLIENT_EDID_DEFAULT_AUDIO_PREFERNCE
    default_audio_pref = CLIENT_EDID_DEFAULT_AUDIO_PREFERNCE;
#endif
    return default_audio_pref;
}

/*********************************************************************
 *  Function Name   : CLIENT_GetEdidAudioPreference
 *  Description     : This function will return the EDID Audio Preference List.
 *  Changes         :
 *  Parameters      : Out - pref_list
 *
 *  Returns         : STATUS
 *                      ERROR - Feature list is not defines.
 *                      OK - It return valid feature list
 *  eg. #define CLIENT_EDID_AUDIO_PREFERENCE     {                \
 *  DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PLUS_PREF,     \
 *  DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PREF,              \
 *  DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF                   \
 * }
 *********************************************************************/
STATUS CLIENT_GetEdidAudioPreference(_out_ UBYTE *pref_list)
{
    STATUS status = ERROR;
#ifdef CLIENT_EDID_AUDIO_PREFERENCE
    USHORT size = 0;
    USHORT list_index = 0;
    const UBYTE edid_audio_pref[] = CLIENT_EDID_AUDIO_PREFERENCE;
    size = sizeof(edid_audio_pref) / sizeof(UBYTE);
    if(pref_list != NULL)
    {
        for(list_index = 0; list_index <size; list_index++)
        {
            pref_list[list_index]=edid_audio_pref[list_index];
        }
        status = OK;
    }
#endif
    return status;
}

/*******************************************************************************
*  Function Name : CLIENT_GetEdidAudioPrefListSize
*  Description   : Function to get the EDID Audio Preference List Size.
*
*  Parameters    : None
*
*  Returns       : (UBYTE) size
*
******************************************************************************/
UBYTE CLIENT_GetEdidAudioPrefListSize(void)
{
    UBYTE pref_list_size = 0;   /* Default Value is 0 */
#ifdef CLIENT_EDID_AUDIO_PREFERENCE
    const UBYTE edid_audio_pref[] = CLIENT_EDID_AUDIO_PREFERENCE;
    pref_list_size = sizeof(edid_audio_pref) / sizeof(UBYTE);
#endif
    return pref_list_size;
}

/*********************************************************************
 *  Function Name   : CLIENT_GetDefaultUserVideoPreferenceList
 *  Description     : This function will update the clients default preferred list with video resolutions
 *                           & returns the updated list size.
 *  Parameters      : Out - default_preference_list pointer.
 *
 *  Returns         : UBYTE - user default preference list size
 *********************************************************************/
UBYTE CLIENT_GetDefaultUserVideoPreferenceList(_out_ void *default_preference_list)
{
    UBYTE default_pref_list_size = 0;

    VIDEO_MODE *video_mode = (VIDEO_MODE*)default_preference_list;

#ifdef CLIENT_DEFAULT_USER_PREF_VIDEO_MODE
    UBYTE count = 0;

    /* Determine the list size first */
    UBYTE res[] = {CLIENT_DEFAULT_USER_PREF_VIDEO_MODE};

    if (default_preference_list != NULL)
    {
        default_pref_list_size = sizeof(res)/sizeof(UBYTE);

        for(count = 0 ; count < default_pref_list_size; count++)
        {
            video_mode[count].resolution    =  ((res[count] & RESOLUTION_MASK) >> BIT_TO_SHIFT);
            video_mode[count].refresh_rate  =  (res[count] & REFRESH_RATE_MASK);
        }
    }
#endif

    return (default_pref_list_size);

}

/*********************************************************************
 *  Function Name   : CLIENT_GetEDIDResolutionPreferenceList
 *  Description     : This function will update the clients preferred list with video resolutions
 *                           & returns the updated list size.
 *  Parameters      : Out - edid_preference_list pointer.
 *
 *  Returns         : UBYTE - preference list size
 *********************************************************************/
UBYTE CLIENT_GetEDIDResolutionPreferenceList(_out_ void *edid_preference_list)
{
    UBYTE preference_list_size = 0;

    VIDEO_MODE *video_mode = (VIDEO_MODE*)edid_preference_list;

#ifdef CLIENT_EDID_RESOLUTION_PRIORITY_IN_AUTO_MODE
    UBYTE count = 0;

    /* Determine the list size first */
    UBYTE res[] = {CLIENT_EDID_RESOLUTION_PRIORITY_IN_AUTO_MODE};

    if (edid_preference_list != NULL)
    {
        preference_list_size = sizeof(res)/sizeof(UBYTE);

        for(count = 0 ; count < preference_list_size; count++)
        {
            video_mode[count].resolution    =  ((res[count] & RESOLUTION_MASK) >> BIT_TO_SHIFT);
            video_mode[count].refresh_rate  =  (res[count] & REFRESH_RATE_MASK);
        }
    }
#endif

    return (preference_list_size);

}


/*********************************************************************
 *  Function Name   : CLIENT_GetSwUpgradeSourceInfo
 *  Description     : This function will fetch the swupgrade source - file path
 *
 *  Parameters      : [OUT]file_path -  file path string
 *
 *  Returns         : ERROR - source info list is not defined.
 *                    OK - If return valid source info
 *********************************************************************/
STATUS CLIENT_GetSwUpgradeSourceInfo(_out_ void *upgrade_source_info)
{
    STATUS status = ERROR;
#ifdef CLIENT_SWUPGRADE_SOURCE_INFO
    SW_UPGRADE_SRC_INFO *upgrade_src_info = (SW_UPGRADE_SRC_INFO*) upgrade_source_info;
    SW_UPGRADE_SRC_INFO client_upgrade_src_info = CLIENT_SWUPGRADE_SOURCE_INFO;

    if (upgrade_src_info != NULL)
    {
        switch (client_upgrade_src_info.src_type)
        {
            case SW_UPGRADE_SRC_TYPE_FILE:
            {
                USHORT file_path_len = 0;
                UBYTE *client_file_path = client_upgrade_src_info.data.file_path;
                UBYTE *dest_file_path   = upgrade_src_info->data.file_path;

                file_path_len = strlen(client_upgrade_src_info.data.file_path);

                if(file_path_len >= SW_UPGRADE_SRC_FILE_PATH_MAX_LEN)
                {
                    file_path_len = SW_UPGRADE_SRC_FILE_PATH_MAX_LEN - 1;
                }

                strncpy((char*)dest_file_path, client_file_path, file_path_len);
                ((char*)dest_file_path)[file_path_len] = '\0';

                upgrade_src_info->src_type = client_upgrade_src_info.src_type;
                status = OK;
            }
            break;

            default:
            break;
        }
    }
#endif
    return status;
}

/*********************************************************************
 *  Function Name   : CLIENT_GetEDIDRefreshRatePreferenceList
 *  Description     :  This function will update the clients preferred list with refresh rate
 *                           & returns the updated list size.
 *  Parameters      : Out - edid_preference_list pointer.
 *
 *  Returns         : UBYTE - preference list size
 *********************************************************************/
UBYTE CLIENT_GetEDIDRefreshRatePreferenceList(_out_ void *edid_ref_rate_preference_list)
{
    UBYTE preference_list_size = 0;

    REFRESH_RATE *refresh_rate = (REFRESH_RATE*)edid_ref_rate_preference_list;

#ifdef CLIENT_EDID_REFRESH_RATE_IN_AUTO_REFRESH_SELECT
    UBYTE count = 0;

    /* Determine the list size first */
    UBYTE res[] = {CLIENT_EDID_REFRESH_RATE_IN_AUTO_REFRESH_SELECT};

    if (edid_ref_rate_preference_list != NULL)
    {
        preference_list_size = sizeof(res)/sizeof(UBYTE);

        for(count = 0 ; count < preference_list_size; count++)
        {
            refresh_rate[count]    =  res[count];
        }
    }
#endif

    return (preference_list_size);

}


/*********************************************************************
 *  Function Name   : CLIENT_GetDefaultUserVideoPreference
 *  Description     : Returns default video mode supported by TV based on the user
 *                       selected resolution
 *  Parameters      : input_resolution - user selected resolution
 *
 *  Returns         : UBYTE - Default video mode
 *********************************************************************/
UBYTE CLIENT_GetDefaultUserVideoPreference(DISPLAY_RESOLUTION input_resolution)
{
    UBYTE default_pref_list_size = 0;
    UBYTE video_mode = 0;
    BOOLEAN match_found = FALSE;

#ifdef CLIENT_DEFAULT_USER_PREF_VIDEO_MODE
    UBYTE count = 0;

    UBYTE res[] = {CLIENT_DEFAULT_USER_PREF_VIDEO_MODE};

    if((input_resolution >= DR_PASS_THROUGH) && (input_resolution <= MAX_DISPLAY_RESOLUTIONS))
    {
        /* Determine the list size first */
        UBYTE res[] = {CLIENT_DEFAULT_USER_PREF_VIDEO_MODE};

        default_pref_list_size = sizeof(res)/sizeof(UBYTE);

        for(count = 0 ; count < default_pref_list_size; count++)
        {
            if(input_resolution  ==  ((res[count] & RESOLUTION_MASK) >> BIT_TO_SHIFT))
            {
                match_found = TRUE;
                video_mode = res[count];
            }
        }
    }
#endif

    if (match_found != TRUE)
    {
#ifdef CLIENT_EDID_DEFAULT_VIDEO_MODE
        video_mode = CLIENT_EDID_DEFAULT_VIDEO_MODE;
#endif
    }
    return video_mode;
}

/*********************************************************************
 *  Function Name   : CLIENT_GetEDIDDefaultVideoPreference
 *  Description        : Returns default video mode supported by TV if CLIENT_EDID_DEFAULT_VIDEO_MODE.
 *                           is enabled
 *  Parameters       : Empty.
 *
 *  Returns            : UBYTE - Default video mode
 *********************************************************************/
UBYTE CLIENT_GetEDIDDefaultVideoPreference(void)
{
    UBYTE video_mode = 0;

#ifdef CLIENT_EDID_DEFAULT_VIDEO_MODE
    video_mode = CLIENT_EDID_DEFAULT_VIDEO_MODE;
#endif

    return video_mode;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_NumITVClientFonts
 *  Description   : returns the number of ITV client fonts used
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : USHORT
 *
 ******************************************************************************/
USHORT CLIENT_NumITVClientFonts(void)
{
    USHORT num_client_fonts = 0;

    #ifdef CLIENT_ITV_EXCLUSIVE_FONT_DEFS_EX
        num_client_fonts = sizeof (f_itv_ClientFonts)/sizeof(CLIENT_FONT_EX);
    #elif defined(CLIENT_ITV_EXCLUSIVE_FONT_DEFS)
        num_client_fonts = sizeof (f_itv_ClientFonts)/sizeof(CLIENT_FONT);
    #endif

    return num_client_fonts;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetITVClientFont
 *  Description   : returns the ITV client font from the #define at the specified index
 *
 *  Parameters    : font_index, client_font
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS  CLIENT_GetITVClientFont(USHORT font_index, CLIENT_FONT_EX* client_font)
{
    STATUS rc = ERROR;
#if (defined CLIENT_ITV_EXCLUSIVE_FONT_DEFS_EX || defined CLIENT_ITV_EXCLUSIVE_FONT_DEFS)
#ifdef CLIENT_ITV_EXCLUSIVE_FONT_DEFS_EX
    if (font_index+1 <= sizeof (f_itv_ClientFonts)/sizeof(CLIENT_FONT_EX))
#else
    if (font_index+1 <= sizeof (f_itv_ClientFonts)/sizeof(CLIENT_FONT))
#endif
    {
        client_font->charset            = (&f_itv_ClientFonts[font_index])->charset;
        client_font->core_font          = (&f_itv_ClientFonts[font_index])->core_font;
        client_font->dynamicRegister    = (&f_itv_ClientFonts[font_index])->dynamicRegister;
        client_font->font_face_name     = (&f_itv_ClientFonts[font_index])->font_face_name;
        client_font->point_size         = (&f_itv_ClientFonts[font_index])->point_size;
        client_font->registerWithAppMgr = (&f_itv_ClientFonts[font_index])->registerWithAppMgr;
     #ifdef CLIENT_ITV_EXCLUSIVE_FONT_DEFS_EX
        client_font->fontStyle          = (&f_itv_ClientFonts[font_index])->fontStyle;
        client_font->fontFamily         = (&f_itv_ClientFonts[font_index])->fontFamily;
     #else
        /* Configuration is based on old structure and
           hence need to define default values for fontStyle and fontFamily */
        client_font->fontStyle          =  0;
        client_font->fontFamily         = (&f_itv_ClientFonts[font_index])->font_face_name;
     #endif

        rc = OK;
    }
#endif/* CLIENT_ITV_EXCLUSIVE_FONT_DEFS_EX, CLIENT_ITV_EXCLUSIVE_FONT_DEFS*/
    return rc;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetNetworkDevicePriorityList
 *  Description   : This will provide the default priority list of the network
 *                  devices which are defined by project.
 *  Parameters    : [out] NW_DEV_PRIORITY_LIST *nw_device_priority
 *                        [out] USHORT priority_array_size
 *  Returns       : STATUS
 *                       OK : If CLIENT_NW_DEV_PRIORITY_LIST is defined.
 *                       NOT_OK : If CLIENT_NW_DEV_PRIORITY_LIST is not defined.
 *
 ******************************************************************************/
STATUS CLIENT_GetNetworkDevicePriorityList(NW_DEV_PRIORITY_LIST **nw_device_priority, USHORT *priority_array_size)
{
    STATUS status = ERROR;

#ifdef CLIENT_NW_DEV_PRIORITY_LIST
    *nw_device_priority = f_nw_dev_priority_list;
    *priority_array_size = sizeof(f_nw_dev_priority_list)/sizeof(NW_DEV_PRIORITY_LIST);
     status = OK;
#else
    *nw_device_priority = NULL;
#ifdef FEATURE_OPEN_APP_SUPPORT
    if( (status == ERROR) &&
        (GetNetworkDevicePriorityListFromClientcfg() == OK))
    {
        *nw_device_priority = f_nw_dev_priority_list;
        *priority_array_size = f_nw_dev_priority_list_size;
        status = OK;
    }
#endif

#endif
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetNetworkDevicePriorityList()",
                    "#### Exit #### status = %d", status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetIptvCommonTableList
 *  Description   : This will provide the DVB tables to be scheduled for IPTV.
 *                  This shall take it from client.h if IPTV_UPDATE_COMMON_TABLE is defined
 *                  Default value shall be defined if it is not defined in client.h
 *  Parameters    : [out] USHORT **table_array_ptr
 *                  [out] USHORT *table_array_size
 *  Returns       : STATUS
 *                       OK : If CORE_CONFIG_TABLE_ARRAY is defined.
 *                       NOT_OK : If CORE_CONFIG_TABLE_ARRAY is not defined.
 *
 ******************************************************************************/
STATUS CLIENT_GetIptvCommonTableList(USHORT **table_array_ptr, USHORT *table_array_size)
{
    STATUS status = ERROR;

#ifdef CORE_CONFIG_TABLE_ARRAY
    *table_array_ptr = IPTV_UPDATE_COMMON_TABLE;
    *table_array_size = sizeof(IPTV_UPDATE_COMMON_TABLE)/sizeof(USHORT);
    status = OK;
#endif

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetIptvNewTsNullConsumerTableList
 *  Description   : This will provide the DVB tables to be scheduled for IP null consumer.
 *                  This shall take it from client.h if IPTV_NEWTS_TABLE_ARRAY_NULL is defined
 *                  Default value shall be defined if it is not defined in client.h
 *  Parameters    : [out] USHORT **table_array_ptr
 *                  [out] USHORT *table_array_size
 *  Returns       : STATUS
 *                       OK : If CORE_CONFIG_TABLE_ARRAY is defined.
 *                       NOT_OK : If CORE_CONFIG_TABLE_ARRAY is not defined.
 *
 ******************************************************************************/
STATUS CLIENT_GetIptvNewTsNullConsumerTableList(USHORT **table_array_ptr, USHORT *table_array_size)
{
    STATUS status = ERROR;

#ifdef CORE_CONFIG_TABLE_ARRAY
    *table_array_ptr = IPTV_NEWTS_TABLE_ARRAY_NULL;
    *table_array_size = sizeof(IPTV_NEWTS_TABLE_ARRAY_NULL)/sizeof(USHORT);
    status = OK;
#endif

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetDeviceIDTypeForHECommunication
 *  Description      : Returns the Client device ID type. This is a project configuration & either
 *                          the processed STB ID or CHIP ID can be used. The CLIENT_DEVICE_ID_TYPE
 *                          needs to be defined in client.h or else by default the STB ID will be used to
 *                          register the household.
 *  Parameters     : device_id_type
 *  Changes         :
 *  Returns           : STATUS - OK for successful validation; ERROR otherwise
 *
 ******************************************************************************/

STATUS  CLIENT_GetDeviceIDTypeForHECommunication(DEVICE_ID_TYPE *device_id_type)
{
    STATUS rc = ERROR;

    if (device_id_type != NULL)
    {
        if (DEVICE_ID_TYPE_NONE == *device_id_type)
        {
#ifdef CLIENT_DEVICE_ID_TYPE
            *device_id_type = CLIENT_DEVICE_ID_TYPE;
#else
            *device_id_type = DEVICE_ID_TYPE_STB;
#endif
            rc = OK;
        }
    }
    return rc;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetLongKeyPressDuration
 *  Description   : Reads the key holding duration from client configuration
 *                  after which the corresponding action to be taken
 *
 *  Parameters    : duration - pointer to ULONG in seconds
 *  Changes       :
 *  Returns       : STATUS - OK on success ; ERROR otherwise
 *
 ******************************************************************************/
STATUS CLIENT_GetLongKeyPressDuration(ULONG* duration)
{
    STATUS status = ERROR;

#ifdef CLIENT_LONG_KEY_PRESS_DURATION
    if (duration != NULL)
    {
        *duration = CLIENT_LONG_KEY_PRESS_DURATION ;
        status = OK;
    }
#endif
    return status;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetLongKeyPressConfig
 *  Description   : Reads repeat key config info and and its size
 *
 *  Parameters    : key_action_info - pointer to LONG_KEY_ACTION_INFO pointer
 *                  count - ULONG *
 *  Changes       :
 *  Returns       : STATUS - OK on success; ERROR otherwise
 *
 ******************************************************************************/
STATUS CLIENT_GetLongKeyPressConfig(LONG_KEY_ACTION_INFO** key_action_info, ULONG* count)
{
    STATUS status = ERROR;

#ifdef CLIENT_LONG_KEY_ACTION_INFO
    static LONG_KEY_ACTION_INFO action_info[] = CLIENT_LONG_KEY_ACTION_INFO;

    if ((key_action_info != NULL) && (count != NULL))
    {
        *key_action_info    = action_info;
        *count = sizeof(action_info)/sizeof(LONG_KEY_ACTION_INFO);
        status = OK;
    }
#endif
    return status;

}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetDeviceIDTypeForRNCCPEIDConfig
 *  Description   : Provides the type of the device which shall be used
 *                  CPE ID configuration in RNC component
 *
 *  Parameters    : device_id_type *
 *  Changes       :
 *  Returns       : STATUS - OK for successful validation; ERROR otherwise
 *
 ******************************************************************************/
STATUS  CLIENT_GetDeviceIDTypeForRNCCPEIDConfig(DEVICE_ID_TYPE *device_id_type)
{
    STATUS rc = ERROR;

    if (device_id_type != NULL)
    {
#ifdef CLIENT_RNC_CPE_DEVICE_ID_TYPE
        *device_id_type = CLIENT_RNC_CPE_DEVICE_ID_TYPE;
        rc = OK;
#endif
    }
    return rc;
}

/*******************************************************************************
*  Function Name : CLIENT_GetCountryNameFromDVBCountryCode
*  Description   : Function to get the country name corresponding to country code.
*
*  Parameters    : [in ] country_code
*                         [out] country_name
*
*  Returns       : STATUS
*
******************************************************************************/
STATUS CLIENT_GetCountryNameFromDVBCountryCode(_in_ COUNTRY_CODE *country_code, _out_ UBYTE *country_name)
{
    STATUS ret_status = ERROR;
#ifdef CLIENT_COUNTRY_CODE_COUNTRY_NAME_MAPPER
    USHORT count = 0;

    if ((NULL != country_code) && (NULL != country_name))
    {
        for (count = 0; count < (sizeof(f_client_country_code_country_name_mapper)/sizeof(DVB_COUNTRY_CODE_COUNTRY_NAME)); count++)
        {
            if (memcmp(&f_client_country_code_country_name_mapper[count].country_code, country_code, sizeof(COUNTRY_CODE)) == 0)
            {
                memcpy(country_name,&f_client_country_code_country_name_mapper[count].country_name, MAX_COUNTRY_NAME_LENGTH);
                ret_status = OK;
                break;
            }
        }
    }
#endif /* CLIENT_COUNTRY_CODE_COUNTRY_NAME_MAPPER */
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : CLIENT_IsListPostionUpdateRequireOnBootup
 *  Description   : To know whether the project requires list postion update based on the list order for download list or not.
 *  Parameters    : None
 *  Returns       : BOOLEAN
                         TRUE : list postion update supported.
                         FALSE: list postion update not supported.
 *
 ******************************************************************************/
BOOLEAN CLIENT_IsListPostionUpdateRequireOnBootup(void)
{
    BOOLEAN is_supported = FALSE;

#ifdef CLIENT_UPDATE_MSP_LIST_POSITION_ON_START
    is_supported = CLIENT_UPDATE_MSP_LIST_POSITION_ON_START;
#endif

    return is_supported;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_IsDefaultServiceTriplet
 *  Description   : To know whether the project stores default channel as service triplet
 *  Parameters    : None
 *  Returns       : BOOLEAN
                         TRUE : if default service is stored as service triplet
                         FALSE:  if default service is not stored as service triplet
 *
 ******************************************************************************/

BOOLEAN CLIENT_IsStartupServStoredAsTriplet(void)
{
    BOOLEAN default_service_triplet = FALSE;

#ifdef CLIENT_STORE_DEFAULT_SERVICE_TRIPLET
     default_service_triplet = TRUE;
#endif

    return default_service_triplet;
}

/*******************************************************************************
 *  Function Name   : CLIENT_GetDefaultPRMServerInfo
 *  Description        : To get default PRM server info.
 *
 *  Parameters       : serverInfo - of type OCT_SERVER_INFO
 *  Returns             : STATUS: OK - On success
 *                                          ERROR - otherwise
 *
 ******************************************************************************/
STATUS CLIENT_GetDefaultPRMServerInfo(OCT_SERVER_INFO *serverInfo)
{
    STATUS status = ERROR;
#ifdef ENABLE_ABR_SESSION_MANAGEMENT
    if (NULL != serverInfo)
    {
#ifdef CLIENT_DEFAULT_PRM_SERVER_INFO
        OCT_SERVER_INFO server_info = CLIENT_DEFAULT_PRM_SERVER_INFO;
        memcpy(serverInfo->serverName,(const UBYTE *) server_info.serverName,
               sizeof(server_info.serverName));
        memcpy(serverInfo->portNumber, (const UBYTE *) server_info.portNumber,
               sizeof(server_info.portNumber));
        status = OK;
#endif /* CLIENT_DEFAULT_PRM_SERVER_INFO */
    }
#endif  /* ENABLE_ABR_SESSION_MANAGEMENT */
    return status;
}

/******************************************************************************
 *  Function Name : CLIENT_GetDefaultFETypeBasedOnConnectionType
 *  Description   : Get the default front end Source based on Source Connection
 *
 *  Parameters    : _in_ SOURCE_CONNECTION_TYPE  source_connection , _out_ FRONTEND_TYPE *front_end_source
 *  Returns       : Status.
******************************************************************************/
STATUS CLIENT_GetDefaultFETypeBasedOnConnectionType(_in_ SOURCE_CONNECTION_TYPE source_connection, _out_ FRONTEND_TYPE* front_end_source)
{
    STATUS  status = ERROR;
#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
#ifdef CLIENT_DEFAULT_FRONT_END_CONNECTION_TYPE
    FRONTEND_SOURCE_CONFIG front_end_source_config[] = CLIENT_DEFAULT_FRONT_END_CONNECTION_TYPE;
    UBYTE front_end_source_count= NELEMENTS(front_end_source_config);
    UBYTE count;
#endif

    if(front_end_source != NULL)
    {
        *front_end_source = INVALID_FRONTEND;
#ifdef CLIENT_DEFAULT_FRONT_END_CONNECTION_TYPE
        for(count = 0; count < front_end_source_count; count++)
        {
            if(source_connection == front_end_source_config[count].source_connection_type)
            {
                *front_end_source = front_end_source_config[count].front_end_type;
                status = OK;
                break;
            }
        }
#endif
    }
#endif /* ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY */
    return status;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetSkipChannelStartBitOnCardRegion
 *  Description   : To Get the Start Bit in the Card Personal Region for Skip Channel Info
 *  Parameters    : None
 *  Returns       : UBYTE skip_start_bit
 *
 ******************************************************************************/
UBYTE CLIENT_GetSkipChannelStartBitOnCardRegion(void)
{
    UBYTE skip_start_bit = 0;
#ifdef CLIENT_SKIP_CHANNEL_START_BIT_ON_CARD_REGION
    skip_start_bit = CLIENT_SKIP_CHANNEL_START_BIT_ON_CARD_REGION;
#endif

    return skip_start_bit;
}

/*******************************************************************************************
 *
 *  Function Name : CLIENT_IsEITAcquisitionEnabledFromSource
 *  Description   : To check whether eit acquistion has been enabled for the specified source
 *  Parameters    : eit_source
 *  Returns       : BOOLEAN eit acquistion is enabled/disabled for specified eit source
 *
 ********************************************************************************************/

BOOLEAN CLIENT_IsEITAcquisitionEnabledFromSource(EIT_ACQUISITION_SOURCE eit_source)
{
    BOOLEAN return_value = TRUE;
#ifdef CLIENT_EIT_ACQUISITION_SOURCE
    if(!(CLIENT_EIT_ACQUISITION_SOURCE & eit_source))
    {
        return_value = FALSE;
    }
#endif
    return (return_value);
}


/*******************************************************************************
 *
 *  Function Name : CLIENT_GetTotalNumOfSkipBitsOnCardRegion
 *  Description   : To Get the Total Num of Skip Channel Bits in the Card Personal Area
 *  Parameters    : None
 *  Returns       : UBYTE total_num_skip_bits
 *
 ******************************************************************************/
UBYTE CLIENT_GetTotalNumOfSkipBitsOnCardRegion(void)
{
    UBYTE total_num_skip_bits = 0;
#ifdef CLIENT_SKIP_CHANNEL_NUMBER_OF_BITS_ON_CARD
    total_num_skip_bits = CLIENT_SKIP_CHANNEL_NUMBER_OF_BITS_ON_CARD;
#endif
    return total_num_skip_bits;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetDefaultStartUpServEnableStatus
 *  Description   : returns the default Startup Service Enable Status
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : UBYTE
 *
 ******************************************************************************/
UBYTE CLIENT_GetDefaultStartUpServEnableStatus(void)
{
    UBYTE def_enable_status = 0;

#ifdef CLIENT_DEFAULT_STARTUP_SERV_ENABLE_STATUS
    def_enable_status = (UBYTE) CLIENT_DEFAULT_STARTUP_SERV_ENABLE_STATUS;
#endif

    return def_enable_status;
}
/*******************************************************************************
 *
 *  Function Name   : CLIENT_IsHEVCServiceAllowed
 *  Description     : This function returns if the 4K, HD HEVC service decoding is supported on a particular Box.
 *
 *  Changes     :
 *  Returns     :  STATUS - OK if values are defined
 *                        - ERROR if the values are not defined
 *                 hevc4kAllowed = TRUE  - If 4K service is allowed, hevc4kAllowed = FALSE - If 4K service is not allowed.
 *                 hevcHDAllowed = TRUE  - If HD service is allowed, hevcHDAllowed = FALSE - If HD service is not allowed.
 *
 ******************************************************************************/

STATUS CLIENT_IsHEVCServiceAllowed(BOOLEAN *hevc4kAllowed, BOOLEAN *hevcHDAllowed)
{
    STATUS status = ERROR;

    #ifdef CLIENT_HEVC_SERVICE_ALLOWED

    CLIENT_HEVC_SERVICE_CONFIG def_hevc_service_allowed[] = {CLIENT_HEVC_SERVICE_ALLOWED};
    if(hevc4kAllowed != NULL)
    {
        *hevc4kAllowed = def_hevc_service_allowed->hevc_4k_service;
    }
    if(hevcHDAllowed != NULL)
    {
        *hevcHDAllowed = def_hevc_service_allowed->hevc_hd_service;
    }
    status = OK;

    #endif
    return status;
}

STATUS CLIENT_GetPrimeTimeDefaultConfiguration(PRIMETIME_CONFIGURATION *primetime_config)
{
    STATUS status = ERROR;

    /* ERROR would be returned of the default configuration is not defined in Client.h.
            Default values are not defined here, as Channel numbers would be specific to project..*/
#ifdef CLIENT_DEFAULT_PRIMETIME_CONFIG
    PRIMETIME_CONFIGURATION def_primetime_config = CLIENT_DEFAULT_PRIMETIME_CONFIG;

    *primetime_config = def_primetime_config;
    status = OK;
#endif

    return status;
}

/*******************************************************************************
*  Function Name : CLIENT_GetIsPPVRecordFromCDAllowed
*  Description   : Function to get the PPV booking decision from client
*
*  Parameters    : void
*
*  Returns       : BOOLEAN property from client
*
*******************************************************************************/
BOOLEAN CLIENT_GetIsPPVRecordFromCDAllowed (void)
{
    BOOLEAN    isPPVRecordAllowed = TRUE;

#ifdef SMARTCARD_IPPV_RECORD_ALLOWED_FROM_CD
    isPPVRecordAllowed = SMARTCARD_IPPV_RECORD_ALLOWED_FROM_CD;
#endif

    return isPPVRecordAllowed;
}

/*******************************************************************************
*  Function Name : CLIENT_GetIsPPVReminderFromCDAllowed
*  Description   : Function to get the PPV remind booking decision from client
*
*  Parameters    : void
*
*  Returns       : BOOLEAN property from client
*
*******************************************************************************/
BOOLEAN CLIENT_GetIsPPVReminderFromCDAllowed (void)
{
    BOOLEAN    is_ppv_remind_allowed = TRUE;

#ifdef CLIENT_IPPV_REMINDER_ALLOWED_FROM_CD
    is_ppv_remind_allowed = CLIENT_IPPV_REMINDER_ALLOWED_FROM_CD;
#endif

    return is_ppv_remind_allowed;
}


/*******************************************************************************
*  Function Name : CLIENT_GetDefaultBootupAdDuration
*  Description   : Function to get the default duration for Bootup Ad
*
*  Parameters    : void
*
*  Returns       : Duration in seconds
*
*******************************************************************************/
UBYTE CLIENT_GetDefaultBootupAdDuration(void)
{
    UBYTE def_ad_duration = 0;

#ifdef CLIENT_DEFAULT_BOOTUP_AD_DURATION
    def_ad_duration = (UBYTE) CLIENT_DEFAULT_BOOTUP_AD_DURATION;
#endif

    return def_ad_duration;
}


/*******************************************************************************
*  Function Name : CLIENT_IsPPVSeriesHistorySaved
*  Description   : Function to get the PPV history saving decision from client
*
*  Parameters    : ppv series id
*
*  Returns       : BOOLEAN property from client
*
*******************************************************************************/
BOOLEAN CLIENT_IsPPVHistoryAllowedForSeriesId (USHORT ppv_series_id)
{
    BOOLEAN status = TRUE;

#ifdef CLIENT_EXCLUDED_PPV_SERIES_IDS_FOR_PURCHASE_HISTORY
    USHORT exclued_series_id[] = CLIENT_EXCLUDED_PPV_SERIES_IDS_FOR_PURCHASE_HISTORY;
    int listsize =  sizeof(exclued_series_id)/sizeof(USHORT);
    int series_index = 0;
    for(series_index = 0; series_index < listsize; series_index++)
    {
        if(ppv_series_id == exclued_series_id[series_index])
        {
            status = FALSE;
            break;
        }
    }

#endif

    return status;
}

/*******************************************************************************
*  Function Name : CLIENT_GetRecIndicatorBlinkInterval
*  Description   : Function to get the rec led blink interval
*
*  Parameters    : void
*
*  Returns       : Duration
*
*******************************************************************************/
USHORT CLIENT_GetRecIndicatorBlinkInterval(void)
{
    USHORT rec_blink_duration = 100;

#ifdef CLIENT_CONFIG_REC_INDICATOR_BLINK_INTERVAL
    rec_blink_duration = (USHORT) CLIENT_CONFIG_REC_INDICATOR_BLINK_INTERVAL;
#endif /* LED_BLINK_SUPPORT */

    return rec_blink_duration;
}

/*******************************************************************************
*  Function Name : CLIENT_GetIsReadDeviceDescSuffixFromBCA
*  Description   : Function to get the decision if or not to read the
*                        description suffix from BCA.
*
*  Parameters    : void
*
*  Returns       : BOOLEAN property from the client
*
*******************************************************************************/
BOOLEAN CLIENT_GetIsReadDeviceDescSuffixFromBCA (void)
{
    BOOLEAN    is_read_device_desc_suffix_from_bca = FALSE;

#ifdef CLIENT_READ_MODEL_DESC_SUFFIX_FROM_BCA
    is_read_device_desc_suffix_from_bca = CLIENT_READ_MODEL_DESC_SUFFIX_FROM_BCA;
#endif

    return is_read_device_desc_suffix_from_bca;
}

STATUS CLIENT_GetNVRAMAreaTypeRemoveList(
                                    _out_ USHORT *no_of_items,
                                    _out_ void **remove_list)
{
    STATUS status = ERROR;

#ifdef CLIENT_REMOVE_NVRAM_AREA_TYPE
    static NVRAM_AREA_TYPE area_list[] = CLIENT_REMOVE_NVRAM_AREA_TYPE;
    *no_of_items = NELEMENTS(area_list);
    *((NVRAM_AREA_TYPE **)remove_list) = area_list;
    status = OK;
#endif

    return status;
}

/*******************************************************************************
*  Function Name : CLIENT_GetDefaultParentalRating
*  Description   : Function to get the Default parental rating it is required
                    When rating is not stored in card
*
*  Parameters    : void
*
*  Returns       : Duration
*
*******************************************************************************/
UBYTE CLIENT_GetDefaultParentalRating(void)
{
    UBYTE default_parenmtal_Rating = 10;

#ifdef CLIENT_DEFAULT_PARENTAL_RATING
    default_parenmtal_Rating = CLIENT_DEFAULT_PARENTAL_RATING;
#endif /* LED_BLINK_SUPPORT */

    return default_parenmtal_Rating;
}

/*******************************************************************************
*  Function Name : CLIENT_GetDefaultSatCrUBConfigSet
*  Description   : Function to get the Default satCrUBConfigSet
* from client.h  by default LNBMODE.SATCR_CONFIG_UB_SET_1 is set
*  Parameters    : void
*
*  Returns       : satCrUBConfigSet
*
*******************************************************************************/
UBYTE CLIENT_GetDefaultSatCrUBConfigSet(void)
{
    UBYTE default_satCrUBConfigSet = 0;

#ifdef CLIENT_DEFAULT_SATCR_UB_CONFIG_SET
    default_satCrUBConfigSet = CLIENT_DEFAULT_SATCR_UB_CONFIG_SET;
#endif
    return default_satCrUBConfigSet;
}

/*******************************************************************************
*  Function Name : CLIENT_GetDefaultNoSignalDescData
*  Description   : Function to get the no signal Default descriptor data
*                  for QR code support from client.h
*  Parameters      : UBYTE default_len
*                    UBYTE *default_desc_data
*
*  Returns     :  STATUS - OK if values are defined
*                        - ERROR if the values are not defined
*                 default_len default lenght of the QR data ASCII code
*                 default_desc_data default QR code ASCII data
*
*******************************************************************************/
STATUS CLIENT_GetDefaultNoSignalDescData(UBYTE *default_len,
                                                        UBYTE *default_desc_data)
{
    STATUS status = ERROR;
    UBYTE desc_indx = 0;

#ifdef CLIENT_DEFAULT_NOSIGNAL_DESC_DATA
      const STORAGE_NOSIGNAL_DESC_DATA nosignal_desc_data[] = CLIENT_DEFAULT_NOSIGNAL_DESC_DATA;
      *default_len = nosignal_desc_data->desc_data_length;
      for (desc_indx; desc_indx < nosignal_desc_data->desc_data_length; desc_indx++)
      {
          default_desc_data[desc_indx] = nosignal_desc_data->desc_data[desc_indx];
      }
      status = OK;
#endif

    return status;
}


/*******************************************************************************
*  Function Name : CLIENT_GetDNSResolverAddress
*  Description       : Function to get the client defined dns server adderss
*                            If this is not defined in the client.h, then dafault value is 0
*
*  Parameters      : UBYTE no_of_items
*                            void **dns_address
*
*  Returns            : none
*
*******************************************************************************/
void CLIENT_GetDNSResolverAddress(_out_ UBYTE *no_of_items, _out_ void **dns_address)
{
#ifdef CLIENT_DNS_RESOLVER_ADDRESS
    static IP_CLIENT_SPECIFIED_DNS_DEATILS address_details[] = CLIENT_DNS_RESOLVER_ADDRESS;
    *no_of_items = (UBYTE *)NELEMENTS(address_details);
    *((IP_CLIENT_SPECIFIED_DNS_DEATILS **)dns_address) = address_details;
#endif
}

/*******************************************************************************
 *  Function Name   : CLIENT_GetTimerDelayForPullEmm
 *  Description     : This function gives the client specific value for
 *                    pull emm delay
 *
 *  Parameters      : None
 *
 * Returns         : The delay in seconds
 *
 ******************************************************************************/

ULONG CLIENT_GetTimerDelayForPullEmm(void)
{
    ULONG delay = 0;

#ifdef PULL_EMM_USER_DELAY_SECONDS
    delay = PULL_EMM_USER_DELAY_SECONDS;
#else
    delay = 4;
#endif

    return delay;
}

/*******************************************************************************
*  Function Name : CLIENT_GetDefaultRecommendationSettings
*  Description   : Function to get the client defined default recommendation
*                   Settings value.
*
*  Parameters    : STORAGE_RECOMMENDATION_SETTINGS *recommendation_settings
*
*  Returns       : STATUS
*                       OK : If CLIENT_DEFAULT_RECOMMENDATION_SETTINGS is defined.
*                       ERROR : If CLIENT_DEFAULT_RECOMMENDATION_SETTINGS is not defined.
*
*******************************************************************************/
STATUS CLIENT_GetDefaultRecommendationSettings(_out_ STORAGE_RECOMMENDATION_SETTINGS *recommendation_settings)
{
    STATUS status = ERROR;

#ifdef CLIENT_DEFAULT_RECOMMENDATION_SETTINGS
    STORAGE_RECOMMENDATION_SETTINGS recommend_settings = CLIENT_DEFAULT_RECOMMENDATION_SETTINGS;

    if (NULL != recommendation_settings)
    {
        *recommendation_settings = recommend_settings;
        status = OK;
    }
#endif
    return status;
}

/*******************************************************************************
*  Function Name : CLIENT_GetDefaultEULASettings
*  Description   : Function to get the client defined default End User License Agreement
*                   Settings value.
*
*  Parameters    : USHORT client_index, EULA_STATUS *eula_status
*
*  Returns       : STATUS
*                       OK : If CLIENT_DEFAULT_EULA_SETTINGS is defined.
*                       ERROR : If CLIENT_DEFAULT_EULA_SETTINGS is not defined or client_index >= EPGE_NV_NUM_EULA_SETTINGS
*
*******************************************************************************/
STATUS CLIENT_GetDefaultEULASettings(_in_ USHORT client_index, _out_ EULA_STATUS *eula_status)
{
    STATUS status = ERROR;

#ifdef CLIENT_DEFAULT_EULA_SETTINGS
    STORAGE_EULA_SETTINGS eula_settings[] = CLIENT_DEFAULT_EULA_SETTINGS;
    if ((NULL != eula_status) && (EPGE_NV_NUM_EULA_SETTINGS > client_index))
    {
        *eula_status = eula_settings[client_index].eula_status;
        status = OK;
    }
#endif
    return status;
}


/*******************************************************************************
*  Function Name : CLIENT_GetEULASettingsIndex
*  Description   : Function to get the client index for EULA settings from Client.
*
*  Parameters    : EULA_TYPE eula_type, USHORT client_index
*
*  Returns       : STATUS
*                       OK : If CLIENT_DEFAULT_EULA_SETTINGS is defined.
*                       ERROR : If CLIENT_DEFAULT_EULA_SETTINGS is not defined. or eula_type is not present.
*
*******************************************************************************/
STATUS CLIENT_GetEULASettingsIndex(_in_ EULA_TYPE eula_type, _out_ USHORT *client_index)
{
    STATUS status = ERROR;

#ifdef CLIENT_DEFAULT_EULA_SETTINGS
    STORAGE_EULA_SETTINGS eula_settings[] = CLIENT_DEFAULT_EULA_SETTINGS;
    USHORT client_eula_index = 0;
    if (NULL != client_index)
    {
        for (client_eula_index = 0; client_eula_index < NELEMENTS(eula_settings); client_eula_index ++)
        {
            if (eula_type == eula_settings[client_eula_index].eula_type)
            {
                *client_index = client_eula_index;
                status = OK;
                break;
            }
        }
    }
#endif
    return status;
}

#ifdef HDD_TEMPERATURE_ALARM_CONTROL
/*******************************************************************************
 * *  Function Name : CLIENT_GetHDDTemperatureAlarmThresholdValue
 * *  Description   : Function to get the client defined default HDD temperature
 * *                  alarm threshold value.
 * *
 * *  Parameters    : None
 * *
 * *  Returns       : Returns the client defined default HDD temperature
 * *           alarm threshold value.
 * *
 * *******************************************************************************/
USHORT CLIENT_GetHDDTemperatureAlarmThresholdValue(void)
{
   return HDD_TEMPERATURE_ALARM_THRESHOLD_VALUE;
}
#endif /*HDD_TEMPERATURE_ALARM_CONTROL*/

/*******************************************************************************
*  Function Name : CLIENT_GetCpuTemperatureAlarmThresholdValue
*  Description   : Function to get the client defined default CPU temperature
*                  alarm threshold value.
*
*  Parameters    : None
*
*  Returns       : Returns the client defined default CPU temperature
*           alarm threshold value.
*
*******************************************************************************/
USHORT CLIENT_GetCpuTemperatureAlarmThresholdValue(void)
{
        USHORT temp_value = 0;
#if (defined CPU_MINIMUM_TEMPERATURE_CONTROL && defined CPU_TEMPERATURE_ALARM_THRESHOLD_VALUE)
        temp_value = CPU_TEMPERATURE_ALARM_THRESHOLD_VALUE;
#endif

        return temp_value;
}

#ifdef CPU_MINIMUM_TEMPERATURE_CONTROL

/*******************************************************************************
*  Function Name : CLIENT_GetHDD_CPU_Temperature_CheckWarn_TimeInterval
*  Description   : Function to get the client defined check interval of the temerature of CPU and HDD
* The defualt value is retained as the 5 Sec (5*TIMER_TICKS_PER_SEC) 5 *50
*  Parameters    : None
*
*  Returns       : Returns the client defined default HDD and CPU Temperature Monitoring time
*
*******************************************************************************/
ULONG CLIENT_GetHDD_CPU_Temperature_CheckWarn_TimeInterval(void)
{
        ULONG temp_value =(5U * 50);

#ifdef CPU_HDD_TEMPERATURE_MONITOR_INTERVAL_VALUE
        temp_value = CPU_HDD_TEMPERATURE_MONITOR_INTERVAL_VALUE;
#endif
        return temp_value;
}


/*******************************************************************************
*  Function Name : CLIENT_GetCPU_ThermalShutdown_BlinkInterval
*  Description   : Function to get the client defined default LED Blink Interval
*
*  Parameters    : None
*
*  Returns       : Returns the client defined default LED Blink Interval
*
*******************************************************************************/
USHORT CLIENT_GetCPU_ThermalShutdown_BlinkInterval(void)
{
        USHORT temp_value =10;
#ifdef CPU_TEMPERATURE_BLINK_INTERVAL_VALUE
        temp_value = CPU_TEMPERATURE_BLINK_INTERVAL_VALUE;
#endif
        return temp_value;
}

/*******************************************************************************
*  Function Name : CLIENT_GetCPU_ThermalShutdown_LEDMap
*  Description   : Function to get the client defined default LED's to Bilink
*
*  Parameters    : None
*
*  Returns       : Returns the client defined default LED's for Blinking
*
*******************************************************************************/
STATUS CLIENT_GetCPU_ThermalShutdown_LEDMap(USHORT *pLedMap, USHORT *pNoLED)
{
        STATUS status = ERROR;

#ifdef CLIENT_CPU_THERMAL_SHUTDOWN_LED_MAP
        UBYTE   count = 0;
        USHORT client_led_map[] = CLIENT_CPU_THERMAL_SHUTDOWN_LED_MAP;
        if(pLedMap != NULL)
        {
            *pNoLED = NELEMENTS(client_led_map);
            for(count = 0; count < *pNoLED; count++)
            {
                *(pLedMap+count) = client_led_map[count];
            }
            status = OK;
        }
#endif
        return status;
}


/*******************************************************************************
*  Function Name : CLIENT_GetCpuTemperatureAlarmLowThresholdValue
*  Description   : Function to get the client defined default CPU temperature
*                  alarm lower threshold value.
*
*  Parameters    : None
*
*  Returns       : Returns the client defined default CPU temperature
*  alarm lower threshold value.
*
*******************************************************************************/
USHORT CLIENT_GetCpuTemperatureAlarmLowThresholdValue(void)
{
        USHORT temp_value = 0;
#ifdef CPU_TEMPERATURE_ALARM_LOW_THRESHOLD_VALUE
        temp_value = CPU_TEMPERATURE_ALARM_LOW_THRESHOLD_VALUE;
#endif
        return temp_value;
}

#endif

/*******************************************************************************
*  Function Name : CLIENT_GetDefaultRecommendationSettings
*  Description   : Function to get the client defined default recommendation
*                   Settings value.
*
*  Parameters    : STORAGE_MOCA_SETTINGS *moca_settings
*
*  Returns       : STATUS
*                       OK : If CLIENT_DEFAULT_MOCA_SETTINGS is defined.
*                       ERROR : If CLIENT_DEFAULT_MOCA_SETTINGS is not defined.
*
*******************************************************************************/
STATUS CLIENT_GetDefaultMOCASettings(_out_ STORAGE_MOCA_SETTINGS *moca_settings)
{
    STATUS status = ERROR;
#ifdef CLIENT_DEFAULT_MOCA_SETTINGS
    STORAGE_MOCA_SETTINGS moca_def_settings = CLIENT_DEFAULT_MOCA_SETTINGS;

    if (NULL != moca_settings)
    {
        *moca_settings = moca_def_settings;
        status = OK;
    }
#endif
    return status;
}

/*******************************************************************************
*  Function Name : CLIENT_GetCryptoSeedKeyPair
*  Description   : Function to get the client defined seed and key pair for Encryption and Decryption
*
*  Parameters    : CLIENT_CRYPTO_SEED_KEY_PAIR *moca_seed_key_pair
*
*  Returns       : STATUS
*                       OK : If CLIENT_MOCA_SEED or CLIENT_MOCA_KEY is defined.
*                       ERROR : If CLIENT_MOCA_SEED or CLIENT_MOCA_KEY is not defined.
*
*******************************************************************************/
STATUS CLIENT_GetCryptoSeedKeyPair(_in_out_ CLIENT_CRYPTO_SEED_KEY_PAIR *client_seed_key_pair)
{
    STATUS status = ERROR;

#if defined CLIENT_MOCA_SEED && defined CLIENT_MOCA_KEY
    static UBYTE moca_seed_arr[] = CLIENT_MOCA_SEED;
    static UBYTE moca_key_arr[] = CLIENT_MOCA_KEY;
#endif

    if (client_seed_key_pair != NULL)
    {
#if defined CLIENT_MOCA_SEED && defined CLIENT_MOCA_KEY
        if (client_seed_key_pair->type == CRYPTO_SEED_KEY_PAIR_TYPE_MOCA)
        {
            client_seed_key_pair->seed_length = sizeof(moca_seed_arr)/sizeof(moca_seed_arr[0]);
            client_seed_key_pair->seed_data = moca_seed_arr;
            client_seed_key_pair->key_length = sizeof(moca_key_arr)/sizeof(moca_key_arr[0]);
            client_seed_key_pair->key_data = moca_key_arr;
            status = OK;
        }
#endif
    }
    return status;
}


/*******************************************************************************
*  Function Name : CLIENT_GetDefaultNUANCESettings
*  Description   : Function to get the client defined default NUANCE Settings value.
*
*  Parameters    : STORAGE_NUANCE_SETTINGS *nuance_settings
*
*  Returns       : STATUS
*                       OK : If CLIENT_DEFAULT_NUANCE_SETTINGS is defined.
*                       ERROR : If CLIENT_DEFAULT_NUANCE_SETTINGS is not defined.
*
*******************************************************************************/
STATUS CLIENT_GetDefaultNUANCESettings(_out_ STORAGE_NUANCE_SETTINGS *nuance_settings)
{
    STATUS status = ERROR;

#ifdef CLIENT_DEFAULT_NUANCE_SETTINGS
    STORAGE_NUANCE_SETTINGS nuance_auth_settings = CLIENT_DEFAULT_NUANCE_SETTINGS;

    if (NULL != nuance_settings)
    {
        *nuance_settings = nuance_auth_settings;
        status = OK;
    }
#endif
    return status;
}

/*******************************************************************************
*  Function Name : CLIENT_IsEditableEntryPoint
*  Description   : Function to check if entryPoint is editable.
*
*  Parameters    : USHORT entry_point_index
*
*  Returns       : TRUE/FALSE
*
*******************************************************************************/
BOOLEAN CLIENT_IsEditableEntryPoint(USHORT entry_point_index)
{
    BOOLEAN is_editable = FALSE;
    USHORT loop_index = 0;
    UBYTE client_editable_list_count = CLIENT_GetMaxNumOfEditableEntryPointSlots();
    UBYTE *client_editable_list = CLIENT_GetEditableEntryPointIndexList();

    if ((client_editable_list != NULL) && (client_editable_list_count > 0))
    {
        for (loop_index = 0; loop_index < client_editable_list_count; loop_index++)
        {
                if (client_editable_list[loop_index] == entry_point_index)
                {
                     is_editable = TRUE;
                     break;
                }
        }
    }
    return is_editable;
}


/*******************************************************************************
*  Function Name : CLIENT_GetDefaultAdultFiteringSetting
*  Description   : Function to get the Default adult filtering setting
* from client.cfg  by default CLIENT_DEFAULT_ADULT_FILTER_SETTING is set
*  Parameters    : void
*
*  Returns       : is_adult_fitering_enabled
*
*******************************************************************************/
UBYTE CLIENT_GetDefaultAdultFiteringSetting(void)
{
    UBYTE is_adult_fitering_enabled = TRUE;
    STATUS status = ERROR;

#ifdef FEATURE_OPEN_APP_SUPPORT
    status = GetDefaultAdultFilteringSettingFromClientcfg (CLIENT_CONFIG_FILE_NAME,&is_adult_fitering_enabled);
#endif /* FEATURE_OPEN_APP_SUPPORT */

#ifdef CLIENT_DEFAULT_ADULT_FILTER_SETTING
    if (status != OK)
    {
     is_adult_fitering_enabled = CLIENT_DEFAULT_ADULT_FILTER_SETTING;
    }
#endif
    return is_adult_fitering_enabled;
}

/*******************************************************************************
 *
 *  Function Name  : CLIENT_GetLocalPVREnabledStatus
 *  Description    : Function to get the Default preferred booking target
 * from client.cfg  by default CLIENT_LOCAL_PVR_ENABLED_STATUS is set
 *
 *  Parameters     : void
 *  Changes        :
 *  Returns        : is_local_pvr_enabled - 1, if preferred booking target is local
 *                   is_local_pvr_enabled - 0, if preferred booking target is cloud
 *
 ******************************************************************************/
UBYTE CLIENT_GetLocalPVREnabledStatus(void)
{
    UBYTE is_local_pvr_enabled = TRUE;
    STATUS status = ERROR;

#ifdef FEATURE_OPEN_APP_SUPPORT
    status = GetLocalPVREnabledStatusFromClientCfg(&is_local_pvr_enabled);
#endif /* FEATURE_OPEN_APP_SUPPORT */

    return is_local_pvr_enabled;
}

/*******************************************************************************
 *
 *  Function Name   : CLIENT_IsStaticPVRWhiteListEnabled
 *  Description     : if Returns OK, if whitelist of pluggable device is enabled
 *                    in the STATIC PVR release for IVP projects
 *
 *  Parameters  :is_whitelist_enabled Boolean OUT parameter
 *  Changes     :is_whitelist_enabled
 *  Returns     :  return OK,on bootup current time need to displayed in LED Front Panel
                                otherwise current time won't be shown
 *
 ******************************************************************************/
STATUS CLIENT_IsStaticPVRWhiteListEnabled(_out_ UBYTE *is_whitelist_enabled)
{
    STATUS status = ERROR;

#ifdef FEATURE_OPEN_APP_SUPPORT
    if(is_whitelist_enabled != NULL)
    {
        status = IsStaticPVRWhiteListEnabled(CLIENT_CONFIG_FILE_NAME, is_whitelist_enabled);
    }
#endif /* FEATURE_OPEN_APP_SUPPORT */

    return status;
}

/*******************************************************************************
 *
 *  Function Name : Client_MaxDigitInChannelNumber
 *  Description   : returns the maximum number of digits in channel number
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : UBYTE : Number of digits
 ******************************************************************************/
USHORT Client_MaxDigitInChannelNumber(void)
{
    USHORT max_channel_digit = DEFAULT_MAX_DIGIT_IN_CHANNEL_NUMBER;
    STATUS status = ERROR;

    status = GetMaxDigitInChannelNumberFromClientcfg (CLIENT_CONFIG_FILE_NAME, &max_channel_digit);

#ifdef CLIENT_MAX_DIGIT_CHANNEL_NUMBER
    if (status != OK)
    {
        max_channel_digit  = CLIENT_MAX_DIGIT_CHANNEL_NUMBER;
    }
#endif

    return max_channel_digit;
}

#ifdef ENABLE_GENERIC_QR_CODE_ENCODE
/*******************************************************************************
 *
 *  Function Name : CLIENT_GetDefaultQRECCValue
 *  Description   : To get the default ECC value to be used for QR encode.
 *                         This need to be defined in client configuration.
 *
 *  Parameters    : _out_ UBYTE *default_ecc_value: default Error correction value
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CLIENT_GetDefaultQrEccValue(_out_ UBYTE *default_ecc_value)
{
    STATUS status = OK;

#ifdef CLIENT_DEFAULT_ECC_VALUE
    *default_ecc_value = CLIENT_DEFAULT_ECC_VALUE;
#else
    *default_ecc_value = 1;/* This is the Error Level L Approx 7% of error correction capability */
#endif

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetDefaultQRVerValue
 *  Description   : To get the default pin status of each use case.
 *                         This need to be defined by EPG.
 *
 *  Parameters    : None
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
USHORT CLIENT_GetDefaultQRVerValue(void)
{
    USHORT version = 0;

#ifdef CLIENT_DEFAULT_QR_VER
    version = CLIENT_DEFAULT_QR_VER;
#endif

    return version;
}
#endif /* ENABLE_GENERIC_QR_CODE_ENCODE*/

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetDeafultAutoHWTestSettings
 *  Description   : To get the default auto hardware test settings from client.h
 *
 *
 *  Parameters    : Pointer reference to AUTO_HW_TEST_SETTINGS structure
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CLIENT_GetDeafultAutoHWTestSettings(AUTO_HW_TEST_SETTINGS* auto_hw_test_settings)
{
    STATUS status = ERROR;

#ifdef CLIENT_AUTO_HW_TEST_SETTINGS

    strcpy(auto_hw_test_settings->file_path,f_Auto_hw_test_settings.file_path);
    strcpy(auto_hw_test_settings->file_text,f_Auto_hw_test_settings.file_text);
    strcpy(auto_hw_test_settings->mode,f_Auto_hw_test_settings.mode);
    auto_hw_test_settings->delay = f_Auto_hw_test_settings.delay;
    status = OK;

#endif

    return status;
}

/*******************************************************************************
*  Function Name : ClientEnableFavouriteListAMSLoggingOnBootup
*  Description   :  This enables AMS logging of Favourite list during STB boot
*
*  Parameters    :None
*  Returns       : BOOLEAN
*                  TRUE If configuration is enabled
*                  FALSE If configuration is disabled
* NOTE :
 CLIENT_ENABLE_AMS_LOGGING_FAVOURITE_LIST_ON_BOOT is required for enabling AMS logging for favourite list on STB boot

 Also refer -CLIENT_ENABLE_AMS_LOGGING_FAVOURITE_LIST_ON_BOOT
******************************************************************************/

BOOLEAN ClientEnableFavouriteListAMSLoggingOnBootup(void)
{
    BOOLEAN ret_value = FALSE;
#ifdef CLIENT_ENABLE_AMS_LOGGING_FAVOURITE_LIST_ON_BOOT
    ret_value =
        CLIENT_ENABLE_AMS_LOGGING_FAVOURITE_LIST_ON_BOOT;
#endif
    return ret_value;
}

STATUS Client_GetDefaultMulticastHosts(_out_ MULTICAST_HOST_NAME_PORT *multicastHostNameAndPortInfo)
{
    STATUS status = ERROR;
# ifdef CLIENT_DEFAULT_MULTICAST_HOSTS
    int index = 0;
    unsigned int length = 0;
    length = sizeof(f_multicastHostNameAndPort)/sizeof(f_multicastHostNameAndPort[0]);
    for (index = 0; index < length; index ++)
    {
        multicastHostNameAndPortInfo[index] = f_multicastHostNameAndPort[index];
    }
    status = OK;
#endif
    return status;
}

STATUS Client_GetDefaultSATCRDeviceInfo(_in_ USHORT satcr_device_mode, _out_ USHORT *satcr_device_port_no)
{
    STATUS status = ERROR;
#ifdef CLIENT_DEFAULT_SATCR_DEVICE_INFO
    int index = 0;
    unsigned int length = 0;
    length = sizeof(f_satcr_device_mode_port)/sizeof(f_satcr_device_mode_port[0]);
    for (index = 0; index < length; index ++)
    {
        if (satcr_device_mode == f_satcr_device_mode_port[index].satcr_device_mode)
        {
            *satcr_device_port_no = f_satcr_device_mode_port[index].satcr_device_port_no;
             status = OK;
            break;
        }
    }
#endif
    return status;
}


/*******************************************************************************
*  Function Name : CLIENT_GetIpcSwDownloadConfig
*  Description   : Get software download application container details , linkage descriptor type. This
*                   configuration comes from the headend  Eg.
*                  ({"ITV_DEFAULT", 1, 510, 1},0}
*  Parameters    : _out_ DLDMGWMHC_CONFIG  - Filled ipc software download configuraiton
*  Returns       : OK: Success
*                  ERROR: Failure
********************************************************************************/
#ifdef ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT
STATUS CLIENT_GetIpcSwDownloadConfig(_out_ DLDMGWMHC_CONFIG *dldmgwmhc_config)
{
    STATUS status = ERROR;

#ifdef CLIENT_IPC_SW_DLD_CONFIG
    DLDMGWMHC_CONFIG client_dldmgwmhc_config = CLIENT_IPC_SW_DLD_CONFIG;

    if (dldmgwmhc_config != NULL)
    {
        memcpy((DLDMGWMHC_CONFIG *)dldmgwmhc_config, &client_dldmgwmhc_config, sizeof(DLDMGWMHC_CONFIG));
        status = OK;
    }
#endif
    return status;
}
#endif

/*******************************************************************************
*  Function Name : CLIENT_GetDefaultDeliveryRegionId
*  Description   : Function to get the Default delivery region id
* from client.cfg
*  Parameters    : void
*
*  Returns       : is_adult_fitering_enabled
*
*******************************************************************************/
USHORT CLIENT_GetDefaultDeliveryRegionId(LNB_DEVICE lnb_mode)
{
    USHORT delivery_region_id = 0;

#ifdef FEATURE_OPEN_APP_SUPPORT
    if (OK != GetDefaultDeliveryRegionIdFromClientcfg(CLIENT_CONFIG_FILE_NAME,lnb_mode,&delivery_region_id))
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetDefaultDeliveryRegionId",
                    "#### Error #### Reading from client config file failed"));
    }
#endif /* FEATURE_OPEN_APP_SUPPORT */

    return delivery_region_id;
}


/*******************************************************************************
*  Function Name : CLIENT_GetDefaultBSLCOMMTableId
*  Description   : Function to get the Default bslcomm table id
* from client.cfg
*  Parameters    : void
*
*  Returns       : defualt bslcomm table id
*
*******************************************************************************/
ULONG CLIENT_GetDefaultBSLCOMMTableId()
{
    uint32_t bslcomm_table_id = 0x0B;

#ifdef FEATURE_OPEN_APP_SUPPORT
    if (OK != GetDefaultBSLCOMMTableIdFromClientcfg(CLIENT_CONFIG_FILE_NAME,&bslcomm_table_id))
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetDefaultBSLCOMMTableId",
                    "#### Error #### Reading from client config file failed"));
    }
#endif /* FEATURE_OPEN_APP_SUPPORT */

    return (ULONG)bslcomm_table_id;
}

/*******************************************************************************
*  Function Name : Client_AutoStandRebootConfig
*  Description   : Function to get auto standby reboot configuration value from client.cfg
*  Parameters    : autoStandbyRebootConfig - fill all the auto standby reboot config into this buffer
*  Returns       : OK - cfg read and data fill success
*                  ERROR - failed to read/ fill auto standby reboot releated config
*******************************************************************************/
STATUS Client_AutoStandRebootConfig(AUTO_STANDBY_REBOOT_CONFIG *auto_standby_reboot_config)
{
    STATUS ret_val = ERROR;

#ifdef FEATURE_OPEN_APP_SUPPORT
    ret_val = GetAutoStandbyRebootConfigFromClientcfg(auto_standby_reboot_config);
    if (OK != ret_val)
    {
        CORE_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"GetAutoStandbyRebootConfigFromClientcfg",
                    "#### Error #### Reading from client config file failed"));
    }
#endif /* FEATURE_OPEN_APP_SUPPORT */
    return ret_val;
}

/*******************************************************************************
*  Function Name : Client_GetTimeOffsetForIpOperatingMode
*  Description   : Function to get time offset value from client.cfg for Unicast Mode
*  Parameters    : void - fill all the timeoffset value into this buffer
*  Returns       : time_offset value to set in the IP Operating Mode (Unicast Mode).
                   0 - If not configured in the client cfg.
*******************************************************************************/
uint32_t Client_GetTimeOffsetForIpOperatingMode(void)
{
    uint32_t time_offset = 0;

#ifdef FEATURE_OPEN_APP_SUPPORT
    if (OK != GetTimeOffsetForIpOperatingModeFromClientCfg(&time_offset))
    {
        CORE_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"GetTimeOffsetForIpOperatingModeFromClientCfg",
                    "#### Error #### Reading from client config file failed"));
    }
#endif /* FEATURE_OPEN_APP_SUPPORT */
    return time_offset;
}

/******************************************************************************
 *  Function Name : CLIENT_GetSubscriptionMonitoringExcludeCaServiceIdList
 *  Description   : Get the subscription monitoring exclude ca service ID list.
 *                       Ex:- CLIENT_SUBSCRIPTION_MONITORING_EXCLUDE_CA_SERVICE_ID_LIST { 0x00F3 }.
 *
 *  Parameters    : _out_ USHORT **service_ids, _out_ UBYTE *no_of_service_ids
 *  Returns       : STATUS - ERROR , OK.
******************************************************************************/
STATUS CLIENT_GetSubscriptionMonitoringExcludeCaServiceIdList ( _out_ USHORT **service_ids,
                                                                                       _out_ UBYTE *no_of_service_ids)
{
    STATUS status = ERROR;

#ifdef CLIENT_SUBSCRIPTION_MONITORING_EXCLUDE_CA_SERVICE_ID_LIST
    static USHORT client_service_ids[] = CLIENT_SUBSCRIPTION_MONITORING_EXCLUDE_CA_SERVICE_ID_LIST;

    if ((service_ids != NULL) && (no_of_service_ids != NULL))
    {
        *no_of_service_ids = NELEMENTS(client_service_ids);
        *service_ids = client_service_ids;
        status = OK;
    }
#endif

    return status;
}
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
/*******************************************************************************
*  Function Name : CLIENT_GetDefaultIfaceStatusList
*  Description   : Gets the default network interfaces configuration
*  Parameters    : None
*  Returns       : HMC_NWMGR_NETWORK_INTERFACE_STATUS* - Information related to network interfaces
******************************************************************************/
STATUS CLIENT_GetDefaultNwIfaceStatusList(void **iface_config,USHORT *num_of_iface)
{
    STATUS status = ERROR;

#ifdef CLIENT_HMC_NWMGR_NETWORK_INTERFACE_STAT_LIST
    static HMC_NWMGR_NETWORK_INTERFACE_STATUS default_iface_list[] = CLIENT_HMC_NWMGR_NETWORK_INTERFACE_STAT_LIST;

    if ((NULL != iface_config) && (NULL != num_of_iface))
    {
        *((HMC_NWMGR_NETWORK_INTERFACE_STATUS **)iface_config) = default_iface_list;
        *num_of_iface  = sizeof(default_iface_list) / sizeof(HMC_NWMGR_NETWORK_INTERFACE_STATUS);
        status = OK;
    }
#endif

    return status;
}

/*******************************************************************************
*  Function Name : CLIENT_GetDefaultMGWStaticIPNWParams
*  Description   : Gets the default Media Gateway Static IP network parameters
*  Parameters    : None
*  Returns       : NETWORK_PARAMETERS* - static IP network parameters
******************************************************************************/
STATUS CLIENT_GetDefaultMGWStaticIPNWParams(NETWORK_PARAMETERS *net_param)
{
    STATUS status = ERROR;

#ifdef CLIENT_HMC_NWMGR_STATIC_IP_NETWORK_PARAMS
    NETWORK_PARAMETERS network_params = CLIENT_HMC_NWMGR_STATIC_IP_NETWORK_PARAMS;

    if (net_param != NULL)
    {
        memcpy(net_param, &network_params, sizeof(NETWORK_PARAMETERS));
        status = OK;
    }
#endif

    return status;
}

#endif

ULONG CLIENT_GetDigitalLnbValues(ULONG signal_frequency,UBYTE lnb_type,UBYTE polarisation)
{
    ULONG local_osc = 0;

#if (defined(CLIENT_DIGITAL_LNB_NORTH_H_CONFIG) || defined(CLIENT_DIGITAL_LNB_NORTH_V_CONFIG) || \
    defined(CLIENT_DIGITAL_LNB_SOUTH_H_CONFIG) || defined(CLIENT_DIGITAL_LNB_SOUTH_V_CONFIG))

    USHORT index = 0;
    USHORT no_of_entries= 0;
    ULONG lnb = 0;

    if(LNB_TYPE_DIGITAL_NORTH == lnb_type)
    {
        if(polarisation == DVB_POLARISATION_H)
        {
            no_of_entries = (sizeof(f_client_digitallnb_north_h_config)/sizeof(DIGITAL_LNB_FREQ_MAP_TABLE));
            for (index = 0;index < no_of_entries;index++)
            {
                if(signal_frequency == f_client_digitallnb_north_h_config[index].freq)
                {
                    lnb = f_client_digitallnb_north_h_config[index].lnb;
                    break;
                }
            }

        }
        else if(polarisation == DVB_POLARISATION_V)
        {
            no_of_entries = (sizeof(f_client_digitallnb_north_v_config)/sizeof(DIGITAL_LNB_FREQ_MAP_TABLE));
            for(index = 0;index < no_of_entries;index++)
            {
                if(signal_frequency == f_client_digitallnb_north_v_config[index].freq)
                {
                    lnb = f_client_digitallnb_north_v_config[index].lnb;
                    break;
                }
            }
        }
    }
    else if(LNB_TYPE_DIGITAL_SOUTH == lnb_type)
    {
        if(polarisation == DVB_POLARISATION_H)
        {
            no_of_entries = (sizeof(f_client_digitallnb_south_h_config)/sizeof(DIGITAL_LNB_FREQ_MAP_TABLE));
            for (index = 0;index < no_of_entries;index++)
            {
                if(signal_frequency == f_client_digitallnb_south_h_config[index].freq)
                {
                    lnb = f_client_digitallnb_south_h_config[index].lnb;
                    break;
                }
            }
        }
        else if(polarisation == DVB_POLARISATION_V)
        {
            no_of_entries = (sizeof(f_client_digitallnb_south_v_config)/sizeof(DIGITAL_LNB_FREQ_MAP_TABLE));
            for (index = 0;index < no_of_entries;index++)
            {
                if(signal_frequency == f_client_digitallnb_south_v_config[index].freq)
                {
                    lnb = f_client_digitallnb_south_v_config[index].lnb;
                    break;
                }
            }
        }
    }

    local_osc = lnb*1000;
#endif
    return local_osc;
}

/*******************************************************************************
*  Function Name : CLIENT_GetConfiguredNetworkInterfacesForHBM(HBM -> HeartBeatMonitoring)
*  Description   : Function to get configured network interfaces
*  Parameters    : _out_ UBYTE *no_of_interfaces, _out_ USHORT ***interfaceList
*  Returns       : none
*******************************************************************************/

void CLIENT_GetConfiguredNetworkInterfacesForHBM(_out_ UBYTE *no_of_interfaces, _out_ UBYTE ***interfaceList)
{
#ifdef CLIENT_NETWORK_INTERFACE_FOR_HBM
    static UBYTE *supported_network_interfaces[] = CLIENT_NETWORK_INTERFACE_FOR_HBM;
#else
    static UBYTE *supported_network_interfaces[] = {DEFAULT_ETHERNET_INTERFACE};
#endif

    *no_of_interfaces = sizeof(supported_network_interfaces)/sizeof(UBYTE *);
    *interfaceList = supported_network_interfaces;
}

/*******************************************************************************
* Function Name :CLIENT_ISvalidRcuName
* Inputs:		 rcu_name
* Ouputs:		 None
* Returns:		 OK/NOT_OK
* Description:   Gets the name of rcu parameters
*******************************************************************************/

STATUS CLIENT_IsValidBluetoothRcuName( _in_ const char *rcu_name)
{
    STATUS status = NOT_OK;
    UBYTE index = 0;

#ifdef FEATURE_OPEN_APP_SUPPORT
    status = GetValidBluetoothRcuNameFromClientConfig(rcu_name);
#endif
    if(status != OK)
    {
#ifdef CLIENT_BLUETOOTH_RCU_NAME
        const UBYTE name[][BLUETOOTH_RCU_NAME_MAX_LENGTH] = {CLIENT_BLUETOOTH_RCU_NAME};
        for (index = 0; index < sizeof(name)/BLUETOOTH_RCU_NAME_MAX_LENGTH ; index++)
        {
            if(strcmp(rcu_name,(const char*)name[index]) == 0)
            {
                status =OK;
                break;
            }
        }
#endif
    }
    return status;
}

/*******************************************************************************
* Function Name : CLIENT_GetRcuOtaBinDir
* Inputs        : None
* Outputs       : rcu_ota_bin_dir
* Returns       : OK/NOT_OK
* Description   : Gets the RCU OTA binary file directory
*******************************************************************************/
STATUS CLIENT_GetRcuOtaBinDir( _out_ const char *rcu_ota_bin_dir)
{
    STATUS              status            = NOT_OK;
    SYSTEMCONFIG_HANDLE client_cfg_Handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t            string_length     = BLUETOOTH_RCU_NAME_MAX_LENGTH;
    int32_t             str_cmp_result    = 0;

 #ifdef FEATURE_OPEN_APP_SUPPORT
    do
    {
        if(rcu_ota_bin_dir == NULL)
        {
           break;
        }

        if(strnlen_s(f_client_cfg_rcu_ota_bin_dir, RCU_OTA_BIN_DIR_MAX_LENGTH)== 0)
        {
            if(OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &client_cfg_Handle))
            {
                if(SYSTEMCONFIG_GetStringValue(client_cfg_Handle,
                            "RCU_OTA_CONFIGURATION",
                            "BIN_DIRECTORY",
                            (uint32_t*)&string_length,
                            (char*)rcu_ota_bin_dir) != SYSTEMCONFIG_STATUS_OK)
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CLIENT_GetRcuOtaBinDir","#### Error #### unable to read BIN_DIRECTORY from the config file"));
                    break;
                }
                strcpy_s(f_client_cfg_rcu_ota_bin_dir, RCU_OTA_BIN_DIR_MAX_LENGTH, rcu_ota_bin_dir);
                status = OK;
            }
        }
        else if(strnlen_s(f_client_cfg_rcu_ota_bin_dir, RCU_OTA_BIN_DIR_MAX_LENGTH) > 0)
        {
            strcpy_s(rcu_ota_bin_dir, RCU_OTA_BIN_DIR_MAX_LENGTH, f_client_cfg_rcu_ota_bin_dir);
            status = OK;
        }
    } while(0);
#endif
    return status;
}

/*******************************************************************************
* Function Name : CLIENT_GetBluetoothConfig
* Inputs        : None
* Outputs       : data
* Returns       : OK/NOT_OK
* Description   : Gets the Ble Storage config data
*******************************************************************************/
STATUS CLIENT_GetBluetoothConfig(_out_ BLUETOOTH_CONFIG* data)
{
    STATUS              status            = NOT_OK;
    SYSTEMCONFIG_HANDLE client_cfg_Handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t            string_length     = BLUETOOTH_STORAGE_PATH_LENGTH;
    int32_t             str_cmp_result    = 0;
    static bool         is_client_config_read  = FALSE;
#ifdef FEATURE_OPEN_APP_SUPPORT
    do
    {
        if(data == NULL)
        {
            break;
        }
        if(FALSE == is_client_config_read)
        {
            if(OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &client_cfg_Handle))
            {
                if(SYSTEMCONFIG_GetIntegerValue(client_cfg_Handle,
                        "BLUETOOTH_CONFIGURATION",
                        "BLUEZ_5_XX_SCAN_START_DELAY",
                        &f_client_cfg_bluetooth.bluez_scan_start_delay)
                        != SYSTEMCONFIG_STATUS_OK)
                {
                    f_client_cfg_bluetooth.bluez_scan_start_delay= 0; /*Default :: no delay before scan*/
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetBluetoothConfig",
                                "#### Error #### unable to read BLUETOOTH_CONFIGURATION:BLUEZ_5_XX_SCAN_START_DELAY from the config file"));
                }
                if(SYSTEMCONFIG_GetBooleanValue(client_cfg_Handle,
                        "BLUETOOTH_CONFIGURATION",
                        "STORAGE_DELETION_ENABLE",
                        &f_client_cfg_bluetooth.storage_deletion_enabled)
                        != SYSTEMCONFIG_STATUS_OK)
                {
                    f_client_cfg_bluetooth.storage_deletion_enabled = FALSE;
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetBluetoothConfig",
                                "#### Error #### unable to read BLUETOOTH_CONFIGURATION:STORAGE_DELETION_ENABLE from the config file"));
                    break;
                }
                if(SYSTEMCONFIG_GetStringValue(client_cfg_Handle,
                            "BLUETOOTH_CONFIGURATION",
                            "STORAGE_PATH",
                            (uint32_t*)&string_length,
                            (char*)f_client_cfg_bluetooth.storage_path) != SYSTEMCONFIG_STATUS_OK)
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CLIENT_GetBluetoothConfig","#### Error #### unable to read STORAGE PATH from the config file"));
                    break;
                }
                is_client_config_read = TRUE;
            }
        }
        strcpy_s(data->storage_path,BLUETOOTH_STORAGE_PATH_LENGTH,f_client_cfg_bluetooth.storage_path);
        data->storage_deletion_enabled = f_client_cfg_bluetooth.storage_deletion_enabled;
        data->bluez_scan_start_delay = f_client_cfg_bluetooth.bluez_scan_start_delay;
        status = OK;
    }while(0);
#endif
    return status;
}

/*******************************************************************************
* Function Name : CLIENT_RcuSWUpdateOnRollForward
* Inputs        : None
* Outputs       : None
* Returns       : TRUE/FALSE
* Description   : Check if RCU upgrade on Roll Forward is enabled or not
*******************************************************************************/
BOOLEAN CLIENT_RcuSWUpdateOnRollForward()
{
    static bool is_client_config_read  = FALSE;
    BOOLEAN is_enabled = FALSE;

#ifdef FEATURE_OPEN_APP_SUPPORT
    if (is_client_config_read == FALSE)
    {
        SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
        if (OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
        {
            if(SYSTEMCONFIG_GetBooleanValue(file_handle,
                    "RCU_OTA_CONFIGURATION",
                    "RCU_OTA_UPGRADE_ROLL_FORWARD",
                    &is_enabled)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                is_enabled = FALSE;
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_RcuSWUpdateOnRollForward",
                            "#### Error #### unable to read RCU_OTA_CONFIGURATION from the config file"));
            }
        }
        is_client_config_read = TRUE;
        f_rcu_sw_update_roll_fwd_enabled = is_enabled;
    }
    else
    {
        is_enabled = f_rcu_sw_update_roll_fwd_enabled;
    }
#endif
    return is_enabled;
}

/*******************************************************************************
*  Function Name : CLIENT_GetNumInvalidTranspondersInNIT
*  Description   : Get num of invalid  transponder
*  Parameters    :
*  Returns        : num of invalid transponder - If Feature defined
*                   0 - If Feature not defined
******************************************************************************/
ULONG CLIENT_GetNumInvalidTranspondersInNIT(void)
{
    ULONG transponder =0;
#ifdef  CLIENT_NUM_INVALID_TRANSPONDERS_IN_NIT
   transponder =  CLIENT_NUM_INVALID_TRANSPONDERS_IN_NIT;
#else
   transponder = 0;
#endif
   return transponder;
}

/******************************************************************************
*  Function Name    : CLIENT_IsSkipChannelByAuthStatusFromMasterSource
*  Description      : Indicates if all changes of FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS
*                     FD to be applied to all EPG lists by skipping from master source insdbm
*
*  Parameters       : none
*
*  Returns          : returns SKIP_CHANNEL_BY_AUTH_APPLICABLE_TO_ALL_EPG_LISTS if
*                     defined else TRUE by default.
*
******************************************************************************/
BOOLEAN CLIENT_IsSkipChannelByAuthStatusFromMasterSource(void)
{
#ifdef CLIENT_SKIP_CHANNEL_BY_AUTH_FROM_MASTER_SOURCE
    return CLIENT_SKIP_CHANNEL_BY_AUTH_FROM_MASTER_SOURCE;
#else
    return TRUE;
#endif
}

/*******************************************************************************
 *  Function Name   : CLIENT_IsSecureVideoPipelineEnabled
 *  Description     : This function provides whether secure video pipeline is enbaled or not
 *
 *  Changes     :
 *  Parameters  : void
 *  Returns     : Boolean
 *
 ******************************************************************************/
BOOLEAN CLIENT_IsSecureVideoPipelineEnabled(void)
{
    static bool is_secure_video_pipeline_flag_read = false;

    if(is_secure_video_pipeline_flag_read == false)
    {
        SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

        if (OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
        {
            if(SYSTEMCONFIG_GetBooleanValue(file_handle,
                    "CLIENT_SECURE_VIDEO_PIPELINE_FLAG",
                    "CLIENT_SECURE_VIDEO_PIPELINE_SUPPORTED",
                    &f_client_cfg_secure_video_pipeline_flag)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                f_client_cfg_secure_video_pipeline_flag= false;
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_IsSecureVideoPipelineEnabled",
                            "#### Error #### unable to read CLIENT_SECURE_VIDEO_PIPELINE_SUPPORTED flag from the config file"));
            }
        }
        is_secure_video_pipeline_flag_read = true;
    }
    return f_client_cfg_secure_video_pipeline_flag;

}

/*******************************************************************************
 *  Function Name   : CLIENT_IsUserAgentWithSTBIdentityEnabled
 *  Description     : This function provides whether http user agent with STB Identity is
 *                    enabled or not.
 *
 *  Changes     :
 *  Parameters  : void
 *  Returns     : Boolean
 *
 ******************************************************************************/
BOOLEAN CLIENT_IsUserAgentWithSTBIdentityEnabled(void)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    if (OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
    {
        if(SYSTEMCONFIG_GetBooleanValue(file_handle,
                "CLIENT_HTTP_OPTIONS",
                "CLIENT_USER_AGENT_WITH_STB_IDENTITY_SUPPORTED",
                &f_client_cfg_user_agent_with_stb_identity_flag)
                != SYSTEMCONFIG_STATUS_OK)
        {
            f_client_cfg_user_agent_with_stb_identity_flag = FALSE;
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_IsUserAgentWithSTBIdentityEnabled",
                        "#### Error #### unable to read CLIENT_USER_AGENT_WITH_STB_IDENTITY_SUPPORTED flag from the config file"));
        }
    }
#endif /* FEATURE_OPEN_APP_SUPPORT */
    return f_client_cfg_user_agent_with_stb_identity_flag;
}

BOOLEAN CLIENT_IsPreRollADToBePlayedOnResume(void)
{
    static bool is_playprerollad_on_resume_flag_read = false;

    if(is_playprerollad_on_resume_flag_read == false)
    {
        SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

        if (OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
        {
            if(SYSTEMCONFIG_GetBooleanValue(file_handle,
                    "CLIENT_PLAY_PREROLLAD_ONRESUME_FLAG",
                    "CLIENT_PLAYPREROLLAD_ONRESUME_FLAG_SUPPORTED",
                    &f_client_voddai_playpreroll_onresume_flag)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                f_client_voddai_playpreroll_onresume_flag = false;
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_IsPreRollADToBePlayedOnResume",
                            "#### Error #### unable to read CLIENT_PLAYPREROLLAD_ONRESUME_FLAG_SUPPORTED flag from the config file"));
            }
        }
        is_playprerollad_on_resume_flag_read = true;
    }
    return f_client_voddai_playpreroll_onresume_flag;

}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetDefaultCurrencyCode
 *  Description   :This function is used to get the default currency code
 *
 *
 *  Parameters    : currency_code: 3 byte currency code [in]
 *  Returns       : STATUS : OK - if default currency code is found in client.h.
 *                           ERROR - if currency code is not found in client.h.
 *
 ******************************************************************************/
STATUS CLIENT_GetDefaultCurrencyCode(_out_ CLIENT_CURRENCY_CODE *currency_code)
{
    STATUS ret_status = ERROR;
#ifdef CLIENT_DEFAULT_CURRENCY_CODE
    if (NULL != currency_code)
    {
        memcpy(currency_code->currency,CLIENT_DEFAULT_CURRENCY_CODE, CURRENCY_CODE_STR_LEN);
        ret_status = OK;
    }
#endif
    return ret_status;
}

/*******************************************************************************
 *  Function Name   : CLIENT_GetDefaultEPGTransparencyLevelSetting
 *  Description     : API to get the default EPG transparency level setting
 *  Parameters      : void
 *  Returns         :  epg_transparency_level
******************************************************************************/
UBYTE CLIENT_GetDefaultEPGTransparencyLevel(void)
{
    UBYTE epg_transparency_level = 0;
#ifdef CLIENT_EPG_TRANSPARENCY_LEVEL
    epg_transparency_level = CLIENT_EPG_TRANSPARENCY_LEVEL;
#endif
    return epg_transparency_level;
}

/*******************************************************************************
 *  Function Name   : CLIENT_GetDefaultHomeScreenTimeout
 *  Description     : This function returns the home screen timeout
 *
 *  Changes     :
 *  Parameters  : void
 *  Returns     : USHORT
 *
 ******************************************************************************/
USHORT CLIENT_GetDefaultHomeScreenTimeout(void)
{
    /* default hub timeout in sec*/
    int32_t timeout = CLIENT_CFG_DEFAULT_HOME_SCREEN_TIMEOUT;
#ifdef FEATURE_OPEN_APP_SUPPORT
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
#endif

    if(f_client_cfg_home_screen_tmeout == -1)
    {
#ifdef FEATURE_OPEN_APP_SUPPORT
        /* Open the client.cfg file */
        if(OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
        {
            /* Read the home screen timeout */
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "CLIENT_DEFAULT_SCREEN_TIMEOUT_FIELD",
                    "CLIENT_DEFAULT_HOME_SCREEN_TIMEOUT",
                    (uint32_t *)&timeout)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetDefaultHomeScreenTimeout()", " #### Error #### unable to read CLIENT_DEFAULT_HOME_SCREEN_TIMEOUT from the config file \n\n"));
                timeout = CLIENT_CFG_DEFAULT_HOME_SCREEN_TIMEOUT;
            }
        }
#endif /*FEATURE_OPEN_APP_SUPPORT*/
        f_client_cfg_home_screen_tmeout = timeout;
    }
    return (USHORT)f_client_cfg_home_screen_tmeout;
}

/*******************************************************************************
 *  Function Name : GetDCSSReprogramDataFromClientcfg
 *  Description   : returns client fonts list from the client.cfg.
 *
 *  Parameters    : none
 *  Changes     :
 *  Returns       : DCSS_PROGRAM_DATA  *
 *
 ******************************************************************************/
static STATUS GetDCSSReprogramDataFromClientcfg(DCSS_VENDOR_TYPE vendor_type,DCSS_PROGRAM_DATA **client_dcss_reprogram_data)
{
    STATUS ret_val = ERROR;

    DCSS_PROGRAM_DATA *dcss_reprogram_data = NULL;
#ifdef ENABLE_SAFEC_LIB_SUPPORT
    errno_t rc = EOK;
#endif
    if(NULL == dcss_reprogram_data)
    {
        dcss_reprogram_data = (DCSS_PROGRAM_DATA *) APIMalloc((sizeof(DCSS_PROGRAM_DATA)));
        if(NULL != dcss_reprogram_data)
        {
#ifdef ENABLE_SAFEC_LIB_SUPPORT
            rc = memzero_s(dcss_reprogram_data,((size_t)(sizeof(DCSS_PROGRAM_DATA))) );
            if (rc != EOK)
            {
               ret_val = ERROR;
            }
            else
            {
#else
            memset(dcss_reprogram_data,0, sizeof(DCSS_PROGRAM_DATA));
#endif
               CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDCSSReprogramDataFromClientcfg()",
                            "### CreateDCSSReprogramDataFromClientcfg Success"));
            ret_val = CreateDCSSReprogramDataFromClientcfg(CLIENT_CONFIG_FILE_NAME, vendor_type, dcss_reprogram_data);
            if(ret_val != ERROR)
            {
               CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDCSSReprogramDataFromClientcfg()",
                            "### CreateDCSSReprogramDataFromClientcfg Success"));
              *client_dcss_reprogram_data = dcss_reprogram_data;
            }
#ifdef ENABLE_SAFEC_LIB_SUPPORT
         }
#endif
        }
        else
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDCSSReprogramDataFromClientcfg()",
                            "#### Error #### malloc for GetDCSSReprogramDataFromClientcfg failed."));
            ret_val = ERROR;
         }
    }
    else
    {
        ret_val = OK;
    }
    /* freeing memory which allocted */
    if (dcss_reprogram_data != NULL)
    {
        APIFree(dcss_reprogram_data);
    }
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDCSSReprogramDataFromClientcfg()",
                    "#### Exit #### ret_val = %d", ret_val));
    return ret_val;

}

/*******************************************************************************
 *  Function Name : CreateDCSSReprogramDataFromClientcfg
 *  Description   : To fetch the reprogramming data from cleint.cfg file
 *  Parameters    : DCSS_PROGRAM_DATA*
 *  Changes     :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CreateDCSSReprogramDataFromClientcfg (char *file_name, DCSS_VENDOR_TYPE vendor_type, DCSS_PROGRAM_DATA *reprogram_data)
{
    STATUS ret_val = ERROR;

    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    char value[DEFAULT_CLIENT_CFG_DATA_SECTION_LEN] = "";
    char dcss_file_name[DCSS_FILE_NAME_LENGTH] = {0};
    FILE *fp = NULL;
    ULONG dcss_file_size = 0;
    ULONG dcss_read_size = 0;
    uint32_t string_length = 0;
    DCSS_REPROGRAMMING_CONFIGURATION dcss_reprogramming_config = {0};
#ifdef ENABLE_SAFEC_LIB_SUPPORT
    errno_t err_status = EINVAL;
#endif
    if(NULL != reprogram_data )
    {
       ret_val = OpenClientcfgFile(file_name, &file_handle);
       if((ret_val == OK) && (file_handle != SYSTEMCONFIG_HANDLE_INVALID))
       {
#ifdef ENABLE_SAFEC_LIB_SUPPORT
          err_status = memzero_s(value,DCSS_VALUE_NAME_LENGTH);
          if (err_status == EOK)
#else
          memset(value,0,DCSS_VALUE_NAME_LENGTH);
	  if ( ret_val == OK)
#endif
          {
              if(vendor_type == DCSS_VENDOR_INVERTO)
              {
                  ret_val= CLIENT_GetDcssReprogrammingConfiguration(&dcss_reprogramming_config);
                  if (dcss_reprogramming_config.inverto_lnb_type == DCSS_INVERTO_MXL)
                  {
                      reprogram_data->sub_lnb_type = DCSS_INVERTO_MXL;
                      (void)snprintf(value, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN, "DCSS_REPROGRAM_DATA_FOR_VENDOR_%d_%d", vendor_type, DCSS_INVERTO_MXL);
                   }
                   else
                   {
                       (void)snprintf(value, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN, "DCSS_REPROGRAM_DATA_FOR_VENDOR_%d", vendor_type);
                   }
               }
               else
               {
                   (void)snprintf(value, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN, "DCSS_REPROGRAM_DATA_FOR_VENDOR_%d", vendor_type);
                }
          string_length = sizeof(dcss_file_name);

         if(SYSTEMCONFIG_GetStringValue(file_handle,
                  (const char*) value,
                   "DCSS_FILE_NAME",
                  (uint32_t *)&string_length, (char *)(dcss_file_name))
                    != SYSTEMCONFIG_STATUS_OK)
         {
             CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateDCSSReprogramDataFromClientcfg()",
                 "#### Error #### unable to  read DCSS_FILE_NAME:%s from the config file",value));
             ret_val = ERROR;
             FreeDCSSReprogDefs(reprogram_data);
             return ret_val;
         }
         /* Read the reprogramming data from file */
        fp = fopen(dcss_file_name, "r");
        if(NULL != fp)
        {
           fseek(fp, 0, SEEK_END);
           dcss_file_size = ftell(fp);
           CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateDCSSReprogramDataFromClientcfg()",
                     "dcss_file_size = %ld", dcss_file_size));
           rewind(fp);
           reprogram_data->config_data    =  APIMalloc(dcss_file_size);
           if (reprogram_data->config_data != NULL)
           {
              dcss_read_size = fread(reprogram_data->config_data , 1, dcss_file_size, fp);
              if(dcss_read_size < dcss_file_size)
              {
                  CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateDCSSReprogramDataFromClientcfg()",
                  "#### SCHIMA DCSS: Error #### Could not read dcss file completely....Should we retry ??"));
              }
              if(SYSTEMCONFIG_GetIntegerValue(file_handle,\
               (const char*) value,\
                "DCSS_CONFIG_VESION",\
                (uint32_t *)&(reprogram_data->config_version))
                != SYSTEMCONFIG_STATUS_OK)
              {
                 CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateDCSSReprogramDataFromClientcfg","#### Error #### unable to read  from the config file"));
                 FreeDCSSReprogDefs(reprogram_data);
                 fclose(fp);
                 ret_val = ERROR;
              }
              else if( SYSTEMCONFIG_GetIntegerValue(file_handle,\
                    (const char*) value,\
                    "DCSS_CONFIG_DATA_NUM_BYTES",\
                    (uint32_t *)&(reprogram_data->config_data_num_bytes))
                    != SYSTEMCONFIG_STATUS_OK)
              {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateDCSSReprogramDataFromClientcfg","#### Error #### unable to read DCSS_ZINWELL_CONFIG_DATA_NUM_BYTES from the config file"));
                FreeDCSSReprogDefs(reprogram_data);
                fclose(fp);
                ret_val = ERROR;
              }
              else if (SYSTEMCONFIG_GetIntegerValue(file_handle,\
                    (const char*) value,\
                    "DCSS_VENDOR_TYPE",\
                    (uint32_t *)&(reprogram_data->odu_vendor_type))
                    != SYSTEMCONFIG_STATUS_OK)
              {
                 CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateDCSSReprogramDataFromClientcfg","#### Error #### unable to read DCSS_VENDOR_TYPE from the config file"));
                 FreeDCSSReprogDefs(reprogram_data);
                 fclose(fp);
                 ret_val = ERROR;
              }
              else
              {
                 CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CreateDCSSReprogramDataFromClientcfg","Success"));
                 fclose(fp);
                 fp = NULL;
                  }
              }
           }
        }
     }
   }
    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : GetSatDCSSTuningParamsFromClientcfg
 *  Description   : returns the default tuning data information from client.cfg file
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : CABLE_DELIVERY [] / SATELLITE_DELIVERY [] / IP_DELIVERY[]
 *
 ******************************************************************************/

static STATUS GetSatDCSSTuningParamsFromClientcfg ( char *file_name, USHORT entry_point_index,DELIVERY_DESC *delivery_desc )
{
    STATUS ret_val = ERROR;

    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    USHORT max_entry_points = 0;
    uint32_t frequency = 0;
    uint32_t symbol_rate = 0;
    uint32_t orbital_position = 0;
    uint32_t modulation = 0;
    uint32_t FEC_inner = 0;
    uint32_t west_east_flag = 0;
    uint32_t polarisation = 0;
    USHORT loop_count = 0;
    char value[DEFAULT_CLIENT_CFG_DATA_SECTION_LEN] = "";

    /* Check whether we have already loaded the tuning parameters in" f_client_cfg_sat_Tuning_Data" if not then read and load it */
    if(f_client_cfg_sat_dcss_confirm_Tuning_Data == NULL)
    {
        ret_val = OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle);
        if(ret_val == OK)
        {
            ret_val = GetDCSSReprogramTuningDataListSizeFromClientcfg(file_name, &max_entry_points);
            if(ret_val == OK)
            {
                f_client_cfg_sat_dcss_confirm_Tuning_Data = (SATELLITE_DELIVERY *)APIMalloc(max_entry_points * sizeof (SATELLITE_DELIVERY));
                if(f_client_cfg_sat_dcss_confirm_Tuning_Data == NULL)
                {
                    /* APIMalloc failed */
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetSatTuningParamsFromClientcfg","#### Error #### APIMalloc failed to allocate memory of size [%d]",( max_entry_points * sizeof ( SATELLITE_DELIVERY ) )));
                    ret_val = ERROR;
                }
                else
                {
                    for (loop_count=0; loop_count < max_entry_points; loop_count++)
                    {
                        (void)snprintf(value, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN, "CLIENT_DCSS_SATELLITE_TUNING_DATA_FOR_TS_%d", loop_count);

                        if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                              value,
                              "FREQUENCY",
                              &frequency )
                              != SYSTEMCONFIG_STATUS_OK)
                        {
                             CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetSatDCSSTuningParamsFromClientcfg","#### Error #### unable to read the FREQUENCY from the config file"));
                             ret_val = ERROR;
                        }
                        else if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                        value,
                                        "SYMBOL_RATE",
                                        &symbol_rate)
                                        != SYSTEMCONFIG_STATUS_OK)
                        {
                             CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetSatDCSSTuningParamsFromClientcfg","#### Error #### unable to read the SYMBOL_RATE from the config file"));
                             ret_val = ERROR;
                        }
                        else if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                        value,
                                        "ORBITAL_POSITION",
                                        &orbital_position)
                                        != SYSTEMCONFIG_STATUS_OK)
                        {
                            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetSatDCSSTuningParamsFromClientcfg","#### Error #### unable to read the ORBITAL_POSITION from the config file"));
                            ret_val = ERROR;
                        }
                        else if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                        value,
                                        "MODULATION",
                                        &modulation)
                                        != SYSTEMCONFIG_STATUS_OK)
                        {
                            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetSatDCSSTuningParamsFromClientcfg","#### Error #### unable to read the MODULATION from the config file"));
                            ret_val = ERROR;
                        }
                        else if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                        value,
                                        "FEC_INNER",
                                        &FEC_inner)
                                        != SYSTEMCONFIG_STATUS_OK)
                        {
                            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetSatDCSSTuningParamsFromClientcfg","#### Error #### unable to read the FEC_INNER from the config file"));
                            ret_val = ERROR;
                        }
                        else if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                        value,
                                        "WEST_EAST_FLAG",
                                        &west_east_flag)
                                        != SYSTEMCONFIG_STATUS_OK)
                        {
                            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetSatDCSSTuningParamsFromClientcfg","#### Error #### unable to read the WEST_EAST_FLAG from the config file"));
                            ret_val = ERROR;
                        }
                        else if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                        value,
                                        "POLARISATION",
                                        &polarisation)
                                        != SYSTEMCONFIG_STATUS_OK)
                        {
                            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetSatDCSSTuningParamsFromClientcfg","#### Error #### unable to read the POLARISATION from the config file"));
                            ret_val = ERROR;
                        }

                        if(ret_val == ERROR)
                        {
                            /* Error in reading the values/keywords so break here */
                            break;
                        }

                        f_client_cfg_sat_dcss_confirm_Tuning_Data[loop_count].frequency = (ULONG) frequency;
                        f_client_cfg_sat_dcss_confirm_Tuning_Data[loop_count].symbol_rate = (ULONG) symbol_rate;
                        f_client_cfg_sat_dcss_confirm_Tuning_Data[loop_count].orbital_position = (USHORT) orbital_position;
                        f_client_cfg_sat_dcss_confirm_Tuning_Data[loop_count].modulation = (UBYTE) modulation;
                        f_client_cfg_sat_dcss_confirm_Tuning_Data[loop_count].FEC_inner = (UBYTE) FEC_inner;
                        f_client_cfg_sat_dcss_confirm_Tuning_Data[loop_count].west_east_flag = (UBYTE) west_east_flag;
                        f_client_cfg_sat_dcss_confirm_Tuning_Data[loop_count].polarisation = (UBYTE) polarisation;
                   }
               }
            }
        }
    }
    else
    {
        if(GetDCSSReprogramTuningDataListSizeFromClientcfg(file_name, &max_entry_points) != OK)
        {
            /* Client.cfg file is not available so read the value from client.h*/
            ret_val = ERROR;
        }
    }

    if(ret_val == OK)
    {
        if(entry_point_index <  max_entry_points)
        {
            delivery_desc->network.satellite = f_client_cfg_sat_dcss_confirm_Tuning_Data[entry_point_index];

            if(f_client_cfg_sat_dcss_confirm_Tuning_Data != NULL)
            {
                 APIFree(f_client_cfg_sat_dcss_confirm_Tuning_Data);
                 f_client_cfg_sat_dcss_confirm_Tuning_Data = NULL;
            }
        }
        else
        {
            /* User has provided an entry point out of range so return error */
            ret_val = ERROR;
        }
    }
    else
    {
        /* Error cases, deallocate the resources if any */
        if(f_client_cfg_sat_dcss_confirm_Tuning_Data != NULL)
        {
            APIFree(f_client_cfg_sat_dcss_confirm_Tuning_Data);
            f_client_cfg_sat_dcss_confirm_Tuning_Data = NULL;
        }
    }

    return ret_val;
}


/*******************************************************************************
 *  Function Name : GetDCSSReprogramTuningDataListSizeFromClientcfg
 *  Description   : returns the default Tuning DataList Size from client.cfg
 *
 *  Parameters    : delivery type tag
 *  Changes       :
 *  Returns       : list size
 *
 ******************************************************************************/

static STATUS GetDCSSReprogramTuningDataListSizeFromClientcfg(char * file_name,USHORT * max_entry_points)
{
    STATUS ret_val = ERROR;

    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    /* f_client_cfg_sat_max_entry_points == -1 means the value is not loaded from Config file so load it */
    if(f_client_cfg_dcss_sat_max_entry_points == -1)
    {
        ret_val = OpenClientcfgFile(file_name, &file_handle);
        if(ret_val == OK)
        {

            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                        "DEFAULT_DCSS_TUNING_CONFIGURATION",
                        "CLIENT_DCSS_MAX_ENTRY_POINTS",
                        (uint32_t *) &f_client_cfg_dcss_sat_max_entry_points)
                        != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDefaultTuningDataListSizeFromClientcfg","#### Error #### unable to read CLIENT_MAX_ENTRY_POINTS from the config file \n\n"));
                ret_val = ERROR;
                f_client_cfg_dcss_sat_max_entry_points = -1;
            }
        }
    }
    else
    {
       ret_val = OK;
    }

    if(ret_val == OK)
    {
        *max_entry_points = (USHORT)f_client_cfg_dcss_sat_max_entry_points;
    }

    return ret_val;
}

/*******************************************************************************
 *  Function Name : GetLnbReprogramCountFromClientcfg
 *  Description   : returns the lnb count from client.cfg
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : lnb_count
 *
 ******************************************************************************/

static STATUS GetLnbReprogramCountFromClientcfg (char * file_name, UBYTE * lnb_count)
{
    STATUS ret_val = ERROR;

    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    /* -1 == f_dcss_lnb_reprogram_count means the value is not loaded from Config file so load it */
    if(-1 == f_dcss_lnb_reprogram_count)
    {
        ret_val = OpenClientcfgFile(file_name, &file_handle);
        if(ret_val == OK)
        {
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                        "CLIENT_DCSS_REPROGRAMMMING_CONFIGURATION",
                        "LNB_REPROGRAM_COUNT",
                        (uint32_t *) &f_dcss_lnb_reprogram_count)
                        != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetLnbReprogramCountFromClientcfg","#### Error #### unable to read LNB_REPROGRAM_COUNT from the config file \n\n"));
                ret_val = ERROR;
                f_dcss_lnb_reprogram_count = -1;
            }
        }
    }
    else
    {
       ret_val = OK;
    }

    if(ret_val == OK)
    {
        *lnb_count = f_dcss_lnb_reprogram_count;
    }

    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : GetLnbReprogramOrderFromClientcfg
 *  Description   : returns the reprogram Lnb count and order from client.cfg file
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : lnb count and order
 *
 ******************************************************************************/

static STATUS GetLnbReprogramOrderFromClientcfg ( char *file_name, UBYTE *lnb_count, ULONG *lnb_order )
{
    STATUS ret_val = ERROR;

    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    USHORT loop_count = 0;
    char value[DEFAULT_CLIENT_CFG_DATA_SECTION_LEN] = "";

    /* Check whether we have already loaded the tuning parameters in" f_client_cfg_sat_Tuning_Data" if not then read and load it */
    if(-1 == f_dcss_lnb_reprogram_order[0])
    {
        ret_val = OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle);
        if(ret_val == OK)
        {
            ret_val = GetLnbReprogramCountFromClientcfg(file_name, lnb_count);
            if(ret_val == OK)
            {
                for (loop_count=0; loop_count < *lnb_count; loop_count++)
                {
                    (void)snprintf(value, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN, "LNB_REPROGRAM_ORDER_%d", loop_count);

                    if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                "CLIENT_DCSS_REPROGRAMMMING_CONFIGURATION",
                                value,
                                (uint32_t *) &f_dcss_lnb_reprogram_order[loop_count])
                                != SYSTEMCONFIG_STATUS_OK)
                    {
                         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetLnbReprogramOrderFromClientcfg", \
						          "#### Error #### unable to read the lnb order from the config file"));
                         ret_val = ERROR;
                    }

                    if(ret_val == ERROR)
                    {
                        /* Error in reading the values/keywords so break here */
                        break;
                    }
               }
            }
        }
    }
    else
    {
        ret_val = OK;
    }

    if (ret_val == OK)
    {
        if(GetLnbReprogramCountFromClientcfg(file_name, lnb_count) == OK)
        {
            for (loop_count=0; loop_count < *lnb_count; loop_count++)
            {
                lnb_order[loop_count] = f_dcss_lnb_reprogram_order[loop_count];
            }
        }
        else
        {
            /* Client.cfg file is not available so read the value from client.h*/
            ret_val = ERROR;
        }
    }
    return ret_val;
}
/*******************************************************************************
 *
 *  Function Name : GetDCSSDefaultReprogramStageVersionFromClientcfg
 *  Description   : returns the default dcss reprogm version, vendor type and dcss stage version details
 *  Parameters    : [out] dcss_reprog_stage_info
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/

static STATUS GetDCSSDefaultReprogramStageVersionFromClientcfg (STORAGE_ODU_REPROGRAM_INFO *dcss_reprog_stage_info)
{
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t dcss_data_version = 0;
    uint32_t odu_vendor_type = 0;
    uint32_t dcss_last_successful_stage_version = 0;

    /* Check whether we have already loaded the dcss_reprog_stage_info in" f_client_cfg_dcss_default_reprogrm_info" if not then read and load it */
    if(f_client_cfg_dcss_default_reprogrm_info == NULL)
    {
        ret_val = OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle);
        if(ret_val == OK)
        {
           f_client_cfg_dcss_default_reprogrm_info = (STORAGE_ODU_REPROGRAM_INFO *)APIMalloc(sizeof(STORAGE_ODU_REPROGRAM_INFO));
           if(f_client_cfg_dcss_default_reprogrm_info == NULL)
           {
              /* APIMalloc failed */
              CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDCSSDefaultReprogramStageVersionFromClientcfg","#### Error #### APIMalloc failed"));
              ret_val = ERROR;
           }
           else
           {
                if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                        "DCSS_DEFAULT_REPROGRAM_INFO",
                                        "DCSS_VENDOR_TYPE",
                                        &odu_vendor_type)
                                        != SYSTEMCONFIG_STATUS_OK)
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDCSSDefaultReprogramStageVersionFromClientcfg","#### Error #### unable to read the odu_vendor_type from the config file"));
                    /* odu_vendor_type is mandatory parameter */
                    ret_val = ERROR;
                }
                else if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                              "DCSS_DEFAULT_REPROGRAM_INFO",
                              "DCSS_DATA_VERSION",
                              &dcss_data_version)
                              != SYSTEMCONFIG_STATUS_OK)
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDCSSDefaultReprogramStageVersionFromClientcfg","#### Error #### unable to read the dcss_data_version from the config file"));
                    ret_val = OK;
                    /* dcss_data_version optional parameter */
                    dcss_data_version = 0;
                }
                if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                        "DCSS_DEFAULT_REPROGRAM_INFO",
                                        "DCSS_LAST_SUCCESSFUL_STAGE_VERSION",
                                        &dcss_last_successful_stage_version)
                                        != SYSTEMCONFIG_STATUS_OK)
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDCSSDefaultReprogramStageVersionFromClientcfg","#### Error #### unable to read the dcss_last_successful_stage_version from the config file"));
                    ret_val = OK;
                    /* dcss_last_successful_stage_version optional parameter */
                    dcss_last_successful_stage_version = 0;
                }
                if(ret_val == OK)
                {
                   f_client_cfg_dcss_default_reprogrm_info->dcss_data_version = (UBYTE) dcss_data_version;
                   f_client_cfg_dcss_default_reprogrm_info->odu_vendor_type = (UBYTE) odu_vendor_type;
                   f_client_cfg_dcss_default_reprogrm_info->dcss_last_successful_stage_version = (UBYTE) dcss_last_successful_stage_version;
                }
            }
        }
    }
    if(ret_val == OK)
    {
       dcss_reprog_stage_info->dcss_data_version = f_client_cfg_dcss_default_reprogrm_info->dcss_data_version ;
       dcss_reprog_stage_info->odu_vendor_type = f_client_cfg_dcss_default_reprogrm_info->odu_vendor_type;
       dcss_reprog_stage_info->dcss_last_successful_stage_version = f_client_cfg_dcss_default_reprogrm_info->dcss_last_successful_stage_version;
    }
    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_getDCSSReProgramLnbOrder
 *  Description   : returns the lnb count and order
 *
 *  Parameters    : [out]lnb_count, [out] lnb_order
 *  Changes       :
 *  Returns       :  Status
 *
 ******************************************************************************/
STATUS CLIENT_getDCSSReProgramLnbOrder(UBYTE * lnb_count, ULONG * lnb_order)
{
    STATUS status = ERROR;

    if ((lnb_count != NULL) && (lnb_order != NULL))
    {
        status = GetLnbReprogramOrderFromClientcfg(CLIENT_CONFIG_FILE_NAME, lnb_count, lnb_order);
        if (status != ERROR)
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_getDCSSReProgramLnbOrder","Sucessfully read from the config file \n\n"));
        }
        else
        {
            status = ERROR;
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_getDefaultDCSSReProgramStageVersion
 *  Description   : returns the default reprogram stage details
 *
 *  Parameters    : [out] dcss_reprog_stage_info
 *  Changes       :
 *  Returns       :  Status
 *
 ******************************************************************************/
STATUS CLIENT_getDefaultDCSSReProgramStageVersion(_out_ STORAGE_ODU_REPROGRAM_INFO *dcss_reprog_stage_info)
{
    STATUS status = ERROR;

    if (dcss_reprog_stage_info != NULL)
    {
       status = GetDCSSDefaultReprogramStageVersionFromClientcfg (dcss_reprog_stage_info);
       if (status != OK)
       {
          CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_getDefaultDCSSReProgramStageVersion","Failed read from the config file"));
       }
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_getDefaultDCSSReProgramTuningData
 *  Description   : returns the default tuning data information
 *
 *  Parameters    : [in]entrypoint index,[out] delivery_desc
 *  Changes       :
 *  Returns       :  Status
 *
 ******************************************************************************/
STATUS CLIENT_getDefaultDCSSReProgramTuningData(USHORT entry_point_index,
    DELIVERY_DESC *delivery_desc)
{
    BOOLEAN is_super_lnb_active = FALSE;
    STATUS status = ERROR;

    if ((delivery_desc != NULL) || (entry_point_index  > 0))
    {
       status = GetSatDCSSTuningParamsFromClientcfg (CLIENT_CONFIG_FILE_NAME,entry_point_index,delivery_desc);
       if (status != ERROR)
       {
          CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_getDefaultDCSSReProgramTuningData","Sucessfully read from the config file \n\n"));
       }
       else
       {
          status = ERROR;
       }
     }

return status;
}

/*******************************************************************************
 *
 *  Function Name : GetDCSSWaitTimeFromClientcfg
 *  Description   : returns the wait time to start reprogramming from client.cfg
 *
 *  Parameters    : dcss_wait_time
 *
 *  Changes       :
 *  Returns       : STATUS
 *                  it returns status OK else ERROR
 ******************************************************************************/

static STATUS GetDCSSWaitTimeFromClientcfg (int *dcss_wait_time)
{
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    if(f_client_cfg_dcss_wait_time == -1)
    {
        ret_val = OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle);
        if(ret_val == OK)
        {
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "CLIENT_DCSS_TIME_CONFIGURATION",
                    "CLIENT_DCSS_WAIT_TIME",
                    (uint32_t * )&f_client_cfg_dcss_wait_time)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDCSSWaitTimeFromClientcfg",
                            "#### Error #### unable to read wait time from the config file"));
                ret_val = ERROR;
            }
        }
    }
    if(ret_val == OK)
    {
        *dcss_wait_time =  f_client_cfg_dcss_wait_time;
    }
    return ret_val;
}

/********************************************************************************
 *
 *  Function Name : CLIENT_GetDCSSReprogramData
 *  Description   : returns the client zinwell or inverto or GI DCSS data from the
 *                  #define specified.
 *
 *  Parameters    : [in]vendor_type
 *  Changes       :
 *  Returns       : DCSS_PROGRAM_DATA  *
 *
 *******************************************************************************/
STATUS CLIENT_GetDCSSReprogramData(_in_ DCSS_VENDOR_TYPE   vendor_type,_out_ DCSS_PROGRAM_DATA **reprogram_data)
{
    STATUS status = ERROR;
    DCSS_PROGRAM_DATA *client_reprogram_data = {NULL};

    if(reprogram_data != NULL)
    {
       if (vendor_type == DCSS_VENDOR_ZINWELL)
       {

           status =  GetDCSSReprogramDataFromClientcfg(DCSS_VENDOR_ZINWELL,&client_reprogram_data);
           *reprogram_data =  client_reprogram_data;

        }
        else if (vendor_type == DCSS_VENDOR_INVERTO)
        {

            status =  GetDCSSReprogramDataFromClientcfg(DCSS_VENDOR_INVERTO,&client_reprogram_data);
            *reprogram_data =  client_reprogram_data;

         }
         else if(vendor_type == DCSS_VENDOR_GI)
         {

             status =  GetDCSSReprogramDataFromClientcfg(DCSS_VENDOR_GI,&client_reprogram_data);
             *reprogram_data =  client_reprogram_data;
         }
         else
         {
             CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetDCSSReprogramData",
                            "#### Error #### Invalid parameter"));
             status = ERROR;
          }

    }
    else
    {
       CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetDCSSReprogramData",
                            "#### Error #### Invalid parameter"));
          status = ERROR;
     }
return status;
}

/*******************************************************************************
 *  Function Name   : CLIENT_GetTimeInStandbyToStartDCSS
 *  Description     : Get the time for which STB need to wait in active standby
 *                    before checking for any scheduled activity. Ex wait for
 *                    10 min in standby and then check for any activity.
 *
 *  Parameters  : void
 *  Returns     : ULONG duration in secs
 *
 ******************************************************************************/
ULONG CLIENT_GetTimeInStandbyToStartDCSS(void)
{
    ULONG duration = 0;
    ULONG dcss_wait_time = 0;
    STATUS status = ERROR;

    status = GetDCSSWaitTimeFromClientcfg(&dcss_wait_time);
    if (status != ERROR)
    {
        duration = dcss_wait_time;
    }

return duration;
}

/*******************************************************************************
 *  Function Name   : CLIENT_GetRandomTimeInStandbyToStartDCSS
 *  Description     : Get the random time for which STB need to wait in active standby
 *                    before checking for any scheduled activity.
 *  Parameters  : void
 *  Returns     : ULONG duration in secs
 *
 ******************************************************************************/
ULONG CLIENT_GetRandomTimeInStandbyToStartDCSS(void)
{
    ULONG duration = 0;
    ULONG dcss_random_wait_time = 0;
    STATUS status = ERROR;

    status = GetDCSSRandomWaitTimeFromClientcfg(&dcss_random_wait_time);
    if (status != ERROR)
    {
       duration = dcss_random_wait_time;
    }

return duration;
}

/*******************************************************************************
 *
 *  Function Name : GetDCSSRandomWaitTimeFromClientcfg
 *  Description   : returns the random wait time to start reprogramming from client.cfg
 *
 *  Parameters    : dcss_wait_time
 *
 *  Changes       :
 *  Returns       : STATUS
 *                  it returns status OK else ERROR
 ******************************************************************************/

static STATUS GetDCSSRandomWaitTimeFromClientcfg (int *dcss_random_wait_time)
{
    STATUS ret_val = ERROR;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    if(f_client_cfg_dcss_random_wait_time == -1)
    {
        ret_val = OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle);
        if(ret_val == OK)
        {
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "CLIENT_DCSS_TIME_CONFIGURATION",
                    "CLIENT_DCSS_RANDOM_WAIT_TIME",
                    (uint32_t * )&f_client_cfg_dcss_random_wait_time)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDCSSRandomWaitTimeFromClientcfg",
                            "#### Error #### unable to read wait time from the config file"));
                ret_val = ERROR;
                f_client_cfg_dcss_random_wait_time = -1;
            }
        }
    }
    else
    {
       ret_val = OK;
    }
    if(ret_val == OK)
    {
        *dcss_random_wait_time =  f_client_cfg_dcss_random_wait_time;
    }

    return ret_val;
}


/*******************************************************************************
 *
 *  Function Name : FreeDCSSReprogDefs
 *  Description   : Unallocate the memory which allocated during dcss reprogramming
 *
 *  Parameters    : reprogram_data *
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static void FreeDCSSReprogDefs (DCSS_PROGRAM_DATA *reprogram_data)
{

    if(NULL != reprogram_data)
    {
       if(NULL != reprogram_data->config_data)
       {
           APIFree(reprogram_data->config_data);
           reprogram_data->config_data = NULL;
       }
       APIFree(reprogram_data);
       reprogram_data = NULL;
     }

}
/*******************************************************************************
 *
 *  Function Name  : GetDcssSwitchPointFromClientcfg
 *  Description    : returns Switch Point value from client.cfg.
 *
 *  Parameters     : [_out_] dcss_sw_point
 *  Changes        :
 *  Returns        : OK/ERROR
 *
 ******************************************************************************/
 static STATUS GetDcssSwitchPointFromClientcfg (ULONG *dcss_sw_point)
{
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    char value[DEFAULT_CLIENT_CFG_DATA_SECTION_LEN] = "";
    USHORT index = 0;

    if(f_client_cfg_dcss_switch_point == -1)
    {
        ret_val = OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle);
        if(ret_val == OK)
        {
            (void)snprintf(value, DEFAULT_CLIENT_CFG_DATA_SECTION_LEN, "CLIENT_DEFAULT_LNB_CONFIG_DATA_FOR_LNB_%d", index);

            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                    value,
                    "DCSS_SWITCH_POINT",
                    (uint32_t * )&f_client_cfg_dcss_switch_point)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDcssSwitchPointFromClientcfg","#### Error #### unable to read DCSS_SWITCH_POINT from the config file"));
                f_client_cfg_dcss_switch_point = -1;
                ret_val = ERROR;
            }
        }
    }

    if(ret_val == OK)
    {
        *dcss_sw_point = (ULONG) f_client_cfg_dcss_switch_point;
    }

    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetUserDefinedDcssSwitchPoint
 *  Description   : Function to get the client defined dcss switch point
 *                  If this is not defined, then default value is 0 will be return
 *                  user should avoid to assign vlaue 0
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : returns switch point
 *                  If client CLIENT_DCSS_SWITCH_POINT is defined then
 *                  it returns non zero value else returns 0
 *
 ******************************************************************************/
ULONG CLIENT_GetUserDefinedDcssSwitchPoint(void)
{
    ULONG sw_point = 0;
    STATUS status = ERROR;
    BOOLEAN is_super_lnb_active = FALSE;

    status = STORAGE_IsSuperLNBModeActive(&is_super_lnb_active);
    if ((OK == status) && (TRUE == is_super_lnb_active))
    {
        status = GetDcssSwitchPointFromClientcfg(&sw_point);
        if (OK != status)
        {
            CORE_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"GetDcssSwitchPointFromClientcfg",
                        "#### Error #### Reading from client config file failed"));
        }
    }
    return sw_point;
}

STATUS CLIENT_GetDefaultSubscriberUri(_out_ UBYTE *uri_str, _in_ ULONG uri_length)
{
    STATUS ret_val = ERROR;
#ifdef FEATURE_OPEN_APP_SUPPORT
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    SYSTEM_STATUS status_str = 0;
    uint32_t default_uri_length = uri_length;

    if ((NULL != uri_str) && (default_uri_length > 0))
    {
        ret_val = OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle);
        if(ret_val == OK)
        {
            if((status_str = SYSTEMCONFIG_GetStringValue(file_handle,
                    "CLIENT_DEFAULT_SUBSCRIBER_URI",
                    "SUBSCRIBER_URI",
                    (uint32_t *)&default_uri_length,
                    (char *)uri_str)) != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"CLIENT_GetDefaultSubscriberUri",
                            "#### Error #### unable to read SUBSCRIBER_URI from the config file"));
                ret_val = ERROR;
            }
        }
    }
#endif
    return ret_val;
}

STATUS CLIENT_GetDefaultStbId(_out_ UBYTE *stb_id, _in_ ULONG length)
{
    STATUS ret_val = ERROR;
#ifdef FEATURE_OPEN_APP_SUPPORT
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    SYSTEM_STATUS status_str = 0;
    uint32_t default_stb_id_length = length;

    if ((NULL != stb_id) && (default_stb_id_length > 0))
    {
        ret_val = OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle);
        if(ret_val == OK)
        {
            if((status_str = SYSTEMCONFIG_GetStringValue(file_handle,
                    "CLIENT_DEFAULT_STB_ID",
                    "DEFAULT_STB_ID",
                    (uint32_t *)&default_stb_id_length,
                    (char *)stb_id)) != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"CLIENT_GetDefaultStbId",
                            "#### Error #### unable to read DEFAULT_STB_ID from the config file"));
                ret_val = ERROR;
            }
        }
    }
#endif
    return ret_val;
}

/********************************************************************************
 * Function Name  : CLIENT_getActionDelayDuration
 *
 * Description    : Function to get client delay duration  from cloud_sync.cfg.
 * If CFG file not open or CLIENT_RANDOM_DELAY_DURATION entry not found then duration
 * will be read form Default Array "f_default_client_delay". And the same client Id
 * which is passed will be use as index to read the duration.
 * client ID define in CLIENT_ID_FOR_RANDOM_DELAY and the duration Array mapping is one
 * to one.
 *
 * Parameters     : client_id, client_config_delay_duration
 *
 * Returns        : STATUS
 *                  OK - cfg read and data fill success
 *                  ERROR - failed to read/ fill client delay duration
 ****************************************************************************/

STATUS CLIENT_getActionDelayDuration(_in_ CLIENT_ID_FOR_RANDOM_DELAY client_id, _out_ uint32_t *client_config_delay_duration)
{
    STATUS ret_val = ERROR;
#ifdef FEATURE_OPEN_APP_SUPPORT
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    if(client_id < CLIENT_ID_INVALID && client_id >= 0 && client_config_delay_duration != NULL)
    {
        *client_config_delay_duration = 0;
        if(OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
        {
            if(SYSTEMCONFIG_GetIntegerValue(file_handle, CLIENT_RANDOM_DELAY_DURATION, f_client_section_name[client_id],
                 (uint32_t *)client_config_delay_duration) == SYSTEMCONFIG_STATUS_OK)
            {
                 ret_val = OK;
            }
        }
        if(ret_val != OK)
        {
              /*if CFG file not open or section is not found than update default value */
             *client_config_delay_duration = f_default_client_delay[client_id];
             CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SYSTEMCONFIG_GetIntegerValue()", "#### Error #### Unable to read CLIENT_ACTION_DELAY_DURATION now read default value "));
             ret_val = OK;
        }
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_getActionDelayDuration()", "#### Error #### Invalide index"));
    }
#endif

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_getActionDelayDuration()","client_config_delay_duration %u ,ret_val %d ,client_id %d",*client_config_delay_duration,ret_val,client_id));
    return ret_val;
}


/*******************************************************************************
*  Function Name : CLIENT_GetNVRAMInitRetryCount
*  Description   : If any failure in NVARM intialisation,retry init to recover before clearing NVRAM.
*  Parameters    :
*  Returns        : retry_count - If Feature defined
*                   0 - If Feature not defined
******************************************************************************/
UBYTE CLIENT_GetNVRAMInitRetryCount(void)
{
    UBYTE retry_count = 0;

#ifdef  CLIENT_NUM_NVRAM_INIT_RETRY_COUNT
   retry_count = CLIENT_NUM_NVRAM_INIT_RETRY_COUNT;
#endif

   return retry_count;
}

STATUS CLIENT_GetAccountBalanceBitPositions(
    _out_ UBYTE *display_bit_pos, _out_ UBYTE *calculate_bit_pos)
{
    STATUS ret_val = ERROR;
#ifdef FEATURE_OPEN_APP_SUPPORT
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t display_bit = 0;
    uint32_t calculate_bit = 0;

    if ((NULL != display_bit_pos) && (NULL != calculate_bit_pos))
    {
        /* Open the client.cfg file */
        ret_val = OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle);
        if(ret_val == OK)
        {
            if(f_client_cfg_acc_bal_display_bit_pos == CLIENT_CFG_INVALID_PARM_VALUE_UINT32)
            {
                /* Read the display bit position */
                if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                        "CLIENT_ACCOUNT_BALANCE_BITS_INFO",
                        "ACCOUNT_BALANCE_DISPLAY_BIT_POS",
                        &display_bit)
                        != SYSTEMCONFIG_STATUS_OK)
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetAccountBalanceBitPositions",
                        "#### Error #### unable to read ACCOUNT_BALANCE_DISPLAY_BIT_POS from the config file"));
                    f_client_cfg_acc_bal_display_bit_pos = CLIENT_CFG_INVALID_PARM_VALUE_UINT32;
                    ret_val = ERROR;
                }
                else
                {
                    f_client_cfg_acc_bal_display_bit_pos = display_bit;
                }
            }

            if(f_client_cfg_acc_bal_calculate_bit_pos == CLIENT_CFG_INVALID_PARM_VALUE_UINT32)
            {
                /* Read the calculate bit position */
                if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                        "CLIENT_ACCOUNT_BALANCE_BITS_INFO",
                        "ACCOUNT_BALANCE_CALCULATE_BIT_POS",
                        &calculate_bit)
                        != SYSTEMCONFIG_STATUS_OK)
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetAccountBalanceCalculationBitPos",
                        "#### Error #### unable to read ACCOUNT_BALANCE_CALCULATE_BIT_POS from the config file"));
                    f_client_cfg_acc_bal_calculate_bit_pos = CLIENT_CFG_INVALID_PARM_VALUE_UINT32;
                    ret_val = ERROR;
                }
                else
                {
                    f_client_cfg_acc_bal_calculate_bit_pos = calculate_bit;
                }

            }
        }

        if(ret_val == OK)
        {
            *display_bit_pos = (UBYTE)f_client_cfg_acc_bal_display_bit_pos;
            *calculate_bit_pos = (UBYTE)f_client_cfg_acc_bal_calculate_bit_pos;
        }
    }
#endif
    return ret_val;
}

/******************************************************************************
*  Function Name    : CLIENT_GetIvpParentalMappingTable
*  Description      : This function returns the ivp/card parental mapping table values
*
*  Parameters       : _out_ USHORT *ivp_pr_value - ivp parental mapping table values
*                   :_out_ USHORT *card_pr_value - card parental mapping table values
*                   : _in_out USHORT* size - size of parental map array
*
*  Returns          : ERROR if params are invalid,.OK otherwise
*
******************************************************************************/

STATUS CLIENT_GetIvpParentalMappingTable(
                                    _out_ USHORT *ivp_pr_value,
                                    _out_ USHORT *card_pr_value,
                                    _in_out_ USHORT* size)
{
    STATUS status = OK;
    USHORT map_index = 0;

    if(ivp_pr_value && card_pr_value && size)
    {
        if(f_client_cfg_parental_mapping_table_size == -1)
        {
            status = GetParentalMappingTable();
        }
        if(status == OK)
        {
            if ((f_client_cfg_parental_mapping_table_size > 0) && (f_client_cfg_parental_mapping_table_size <= *size))
            {
                for(map_index = 0; map_index < f_client_cfg_parental_mapping_table_size; map_index++)
                {
                    ivp_pr_value[map_index] = (USHORT)f_client_cfg_parental_mapping_table[map_index].ivp_parental_value;
                    card_pr_value[map_index] = (USHORT)f_client_cfg_parental_mapping_table[map_index].card_parental_value;
                }
            }
            *size = (USHORT)f_client_cfg_parental_mapping_table_size;
        }
        else
        {
            *size = 0;
        }
    }
    else
    {
        status = ERROR;
    }
    return status;
}

/*******************************************************************************
 *  Function Name   : CLIENT_ExitInteractiveForUnhandledViewingProblem
 *  Description     : If Viewing problem is unhandled in iApp, this function
 *                      will decide whether we need to exit the iApp or not
 *                      by AppEngine. It returns TRUE - if Unhandled CA Viewing
 *                      problems are handled in engine, FALSE - if Unhandled CA
 *                      Viewing problems are not handled in engine.
 *
 *  Changes         :
 *  Parameters      : NONE
 *
 *  Returns         : BOOLEAN
 *                      TRUE    -   If enabled
 *                      FALSE   -   If disabled
 ******************************************************************************/
BOOLEAN CLIENT_ExitInteractiveForUnhandledViewingProblem(void)
{
    BOOLEAN enabled = FALSE;
    STATUS status = ERROR;

#ifdef FEATURE_OPEN_APP_SUPPORT
    status = ExitInteractiveForUnhandledViewingProblemSupported(&enabled);
#endif /* FEATURE_OPEN_APP_SUPPORT */

#ifdef CLIENT_EXIT_INTERACTIVE_FOR_UNHANDLED_VIEWING_PROBLEM
    if(status != OK)
    {
        enabled = CLIENT_EXIT_INTERACTIVE_FOR_UNHANDLED_VIEWING_PROBLEM;
    }
#endif
    return enabled;
}

/*******************************************************************************
*  Function Name  : CLIENT_GetInteractiveExitViewingProblems
*  Description    : Function to get the set of viewing problem where iTv needs to be exited.
*                   If project has not configured then default view problem will
*                   be taken i.e., CA_PROBLEM_SERVICE_NOT_AUTHORISED_MASK.(existing behavior)
*                   For example, in Client.h viewing problems should be masked as
*                   (CA_PROBLEM_SERVICE_NOT_AUTHORISED_MASK | CA_PROBLEM_CARD_NOT_PAIRED_MASK)
*  Parameters     : none
*  Changes        :
*  Returns        : ULONG
******************************************************************************/
ULONG CLIENT_GetInteractiveExitViewingProblems(void)
{
    ULONG viewing_problems[1] = {CA_PROBLEM_SERVICE_NOT_AUTHORISED_MASK};
    STATUS status = ERROR;
/* Declared ULONG array of viewing problem for future enhancement.
 * As of now, client switch supports viewing problems only for 1st index of ULONG array
*/
#ifdef FEATURE_OPEN_APP_SUPPORT
    status = GetInteractiveExitViewingProblems(&viewing_problems[0]);
#endif /* FEATURE_OPEN_APP_SUPPORT */

#ifdef CLIENT_INTERACTIVE_EXIT_VIEWING_PROBLEMS
    if(status != OK)
    {
        viewing_problems[0] = CLIENT_INTERACTIVE_EXIT_VIEWING_PROBLEMS;
    }
#endif
    return viewing_problems[0];
}

STATUS CLIENT_GetUSBWhiteListDeviceList(_in_out_ CLIENT_DEVICE_INFORMATION** device_info)
{
    STATUS ret_val = ERROR;
#ifdef FEATURE_OPEN_APP_SUPPORT
    USHORT  client_device_count = 0;
#endif /*FEATURE_OPEN_APP_SUPPORT*/

    if(NULL != device_info)
    {
        /* Preference to client.cfg and if not fallback to client.h */
#ifdef FEATURE_OPEN_APP_SUPPORT
        /*Read value from cfg file*/
        ret_val = GetUSBWhiltelistDeviceListSizeFromClientcfg (&client_device_count);
        if((client_device_count > 0) && (client_device_count < MAX_WHITELIST_URL) && (OK == ret_val) )
        {
            /* Create device_list if it is not yet created */
            if(0 == f_client_cfg_device_list[0].product_id)
            {
                ret_val = CreateUSBWhitelistedDeviceFromClientcfg(client_device_count);
            }
            if(OK == ret_val)
            {
                (*device_info)->list_size = client_device_count;
                (*device_info)->usb_device_info = f_client_cfg_device_list;
            }
        }
        else
        {
            ret_val = ERROR;
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetUSBWhiteListDeviceList()",
                    "#### Error #### client_device_count from client.cfg is <=0. Can't create client device list"));
        }
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetUSBWhiteListDeviceList()",
                        "#### Exit #### ret_val = %d", ret_val));
#endif /*FEATURE_OPEN_APP_SUPPORT*/
#ifdef CLIENT_WHITE_LISTED_DEVICE_LIST
        if(OK != ret_val)
        {
            (*device_info)->list_size = sizeof(f_device_list)/sizeof(CLIENT_USB_DEVICE_INFORMATION);
            (*device_info)->usb_device_info = f_device_list;
            ret_val = OK;
        }
#endif  /*CLIENT_WHITE_LISTED_DEVICE_LIST*/
   }
   return ret_val;
}
/********************************************************************************
 *
 *  Function Name : CLIENT_GetDcssReprogrammingConfiguration
 *  Description   : returns the client zinwell or inverto or GI DCSS configuration from the
 *                 .client cfg file
 *
 *  Parameters    : [out]*dcss_reprogramming_config
 *  Changes       :
 *  Returns       : STATUS
 *
 *******************************************************************************/
STATUS CLIENT_GetDcssReprogrammingConfiguration(_out_ DCSS_REPROGRAMMING_CONFIGURATION *dcss_reprogramming_config)
{
    STATUS ret_val = OK;

    if(dcss_reprogramming_config != NULL )
    {
        ret_val =  GetDcssReprogrammingConfigurationFromClientcfg (CLIENT_CONFIG_FILE_NAME,dcss_reprogramming_config);
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetDcssReprogrammingConfiguration","#### Error #### Input param is NULL"));
        ret_val = ERROR;
    }
    return ret_val;
}
/********************************************************************************
 *
 *  Function Name : GetDcssReprogrammingConfigurationFromClientcfg
 *  Description   : returns the client zinwell or inverto or GI DCSS configuration from the
 *                 .client cfg file
 *
 *  Parameters    : [in]file_name [out]dcss_reprogramming_config
 *  Changes       :
 *  Returns       : STATUS
 *
 *******************************************************************************/
static STATUS GetDcssReprogrammingConfigurationFromClientcfg ( char *file_name, _out_ DCSS_REPROGRAMMING_CONFIGURATION *dcss_reprogramming_config)
{
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t scan_range = 0;
    uint32_t scan_resolution = 0;
    uint32_t dynamic_dcss_flag = 0;
    uint32_t inverto_frame_format = 0;
    uint32_t delay_for_test_scan = 0;
    uint32_t ts_scan_in_standby = 0;
    uint32_t inverto_lnb_type = 0;

    if(f_client_cfg_dcss_reprogramming_config == NULL)
    {
        ret_val = OpenClientcfgFile(file_name, &file_handle);
        if(ret_val == OK)
        {
            f_client_cfg_dcss_reprogramming_config = (DCSS_REPROGRAMMING_CONFIGURATION *)APIMalloc(sizeof (DCSS_REPROGRAMMING_CONFIGURATION));

            if(f_client_cfg_dcss_reprogramming_config == NULL)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDcssReprogrammingConfigurationFromClientcfg","#### Error #### APIMalloc failed to allocate memory of size [%d]",(sizeof (DCSS_REPROGRAMMING_CONFIGURATION))));
                ret_val = ERROR;
            }
            else
            {
                if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                                "CLIENT_DCSS_REPROGRAMMMING_CONFIGURATION",
                                                "TONE_SEARCH_SCAN_RESOLUTION",
                                                (uint32_t *)&scan_resolution)!= SYSTEMCONFIG_STATUS_OK)
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDcssReprogrammingConfigurationFromClientcfg","#### Error #### unable to read the DEVICE_SCAN_RESOLUTION from the config file"));
                    ret_val = ERROR;
                }
                else if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                                "CLIENT_DCSS_REPROGRAMMMING_CONFIGURATION",
                                                "TONE_SEARCH_SCAN_RANGE",
                                                (uint32_t *)&scan_range)!= SYSTEMCONFIG_STATUS_OK)
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDcssReprogrammingConfigurationFromClientcfg","#### Error #### unable to read the DEVICE_SCAN_RANGE from the config file"));
                    ret_val = ERROR;
                }
                else if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                                "CLIENT_DCSS_REPROGRAMMMING_CONFIGURATION",
                                                "DYNAMIC_DCSS_FLAG",
                                                (uint32_t *)&dynamic_dcss_flag)!= SYSTEMCONFIG_STATUS_OK)
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDcssReprogrammingConfigurationFromClientcfg","#### Error #### unable to read the DEVICE_SCAN_RANGE from the config file"));
                    ret_val = ERROR;
                }
                else if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                                "CLIENT_DCSS_REPROGRAMMMING_CONFIGURATION",
                                                "INVERTO_FRAME_FORMAT",
                                                (uint32_t *)&inverto_frame_format)!= SYSTEMCONFIG_STATUS_OK)
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDcssReprogrammingConfigurationFromClientcfg","#### Error #### unable to read the DEVICE_SCAN_RANGE from the config file"));
                    ret_val = ERROR;
                }
                else if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                                "CLIENT_DCSS_REPROGRAMMMING_CONFIGURATION",
                                                "DELAY_FOR_TEST_SCAN",
                                                (uint32_t *)&delay_for_test_scan)!= SYSTEMCONFIG_STATUS_OK)
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDcssReprogrammingConfigurationFromClientcfg","#### Error #### unable to read the DELAY_FOR_TEST_SCAN from the config file"));
                    ret_val = ERROR;
                }
                else if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                                "CLIENT_DCSS_REPROGRAMMMING_CONFIGURATION",
                                                "TS_SCAN_IN_STANDBY",
                                                (uint32_t *)&ts_scan_in_standby)!= SYSTEMCONFIG_STATUS_OK)
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDcssReprogrammingConfigurationFromClientcfg","#### Error #### unable to read the TS_SCAN_IN_STANDBY from the config file"));
                    ret_val = ERROR;
                }
                else if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                                "CLIENT_DCSS_REPROGRAMMMING_CONFIGURATION",
                                                "INVERTO_LNB_TYPE",
                                                (uint32_t *)&inverto_lnb_type)!= SYSTEMCONFIG_STATUS_OK)
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDcssReprogrammingConfigurationFromClientcfg","#### Error #### unable to read the INVERTO_LNB_TYPE from the config file"));
                    ret_val = ERROR;
                }

                else
                {
                    ret_val = OK;
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDcssReprogrammingConfigurationFromClientcfg","#### SUCCESS #### "));

                    f_client_cfg_dcss_reprogramming_config->scan_range = (ULONG)scan_range;
                    f_client_cfg_dcss_reprogramming_config->scan_resolution = (ULONG)scan_resolution;
                    f_client_cfg_dcss_reprogramming_config->dynamic_dcss_flag = (UBYTE)dynamic_dcss_flag;
                    f_client_cfg_dcss_reprogramming_config->inverto_frame_format =(UBYTE)inverto_frame_format;
                    f_client_cfg_dcss_reprogramming_config->delay_for_test_scan = (ULONG)delay_for_test_scan;
                    f_client_cfg_dcss_reprogramming_config->ts_scan_in_standby = (ULONG)ts_scan_in_standby;
                    f_client_cfg_dcss_reprogramming_config->inverto_lnb_type = (UBYTE)inverto_lnb_type;
                }
            }
        }
    }


    if(ret_val == OK)
    {
        if ( dcss_reprogramming_config != NULL )
        {
            dcss_reprogramming_config->scan_range = f_client_cfg_dcss_reprogramming_config->scan_range;
            dcss_reprogramming_config->scan_resolution = f_client_cfg_dcss_reprogramming_config->scan_resolution;
            dcss_reprogramming_config->dynamic_dcss_flag = f_client_cfg_dcss_reprogramming_config->dynamic_dcss_flag;
            dcss_reprogramming_config->inverto_frame_format = f_client_cfg_dcss_reprogramming_config->inverto_frame_format;
            dcss_reprogramming_config->ts_scan_in_standby = f_client_cfg_dcss_reprogramming_config->ts_scan_in_standby;
            dcss_reprogramming_config->inverto_lnb_type = f_client_cfg_dcss_reprogramming_config->inverto_lnb_type;

            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDcssReprogrammingConfigurationFromClientcfg",
                           "scan_resln %d scan_range %d dynamic_flag %d farem  %d ts_scan_in_standby %d inverto_lnb_type:%d ret %d\n",
                           dcss_reprogramming_config->scan_resolution,
                           dcss_reprogramming_config->scan_range,
                           dcss_reprogramming_config->dynamic_dcss_flag,
                           dcss_reprogramming_config->inverto_frame_format,
                           dcss_reprogramming_config->ts_scan_in_standby,
                           dcss_reprogramming_config->inverto_lnb_type,ret_val));
        }
        else
        {
            ret_val = ERROR;
        }
    }
    else
    {
        /* Error cases, deallocate the resources if any */
        if(f_client_cfg_dcss_reprogramming_config != NULL)
        {
            APIFree(f_client_cfg_dcss_reprogramming_config);
            f_client_cfg_dcss_reprogramming_config = NULL;
        }
    }

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDcssReprogrammingConfigurationFromClientcfg","ret_val %d ",ret_val));

    return ret_val;
}

#ifdef FEATURE_OPEN_APP_SUPPORT
/*******************************************************************************
*
*Function Name : GetFrontEndsCfgFromClientcfg
*Description   : This API will get the frontend configuration from cfg file
*Parameters    : frontend_config - array of frontend configs
               : total_frontends - total no of frontends
*Changes       :
*Returns       : sucess or failure
*
******************************************************************************/
static STATUS GetFrontEndsCfgFromClientcfg( _out_ FRONTEND_CONFIGURATION **frontend_config, _out_ USHORT *total_frontends)
{
    SYSTEMCONFIG_HANDLE             file_handle           = SYSTEMCONFIG_HANDLE_INVALID;
    STATUS                          ret_val               = OK;
    uint8_t                         fe_loop               = 0;
    bool                            temp_bool             = FALSE;
    uint32_t                        no_of_frontends       = 0;
    uint32_t                        temp_uint32           = 0;
    char                            frontend_section_name[FONT_SECTION_NAME_LENGTH];

    if (gs_frontend_config == NULL && gs_no_of_frontends == CLIENT_CFG_INVALID_PARM_VALUE_UINT32)
    {
        /* Open the client.cfg file */
        ret_val = OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle);

        if(ret_val == OK)
        {
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "CLIENT_FRONTEND_CONFIGS",
                    "CLIENT_MAX_FRONTEND_CONFIGS",
                    (uint32_t *)&no_of_frontends)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetFrontEndsCfgFromClientcfg", " => #### Error #### unable to read CLIENT_MAX_FRONTEND_CONFIGS"));
                ret_val = ERROR;
                gs_no_of_frontends = 0;
            }
            if(ret_val == OK && no_of_frontends > 0)
            {
                gs_no_of_frontends = no_of_frontends;
                gs_frontend_config = APIMalloc(sizeof(FRONTEND_CONFIGURATION) * gs_no_of_frontends);

                if(gs_frontend_config != NULL)
                {
                    for(;fe_loop < (uint8_t)gs_no_of_frontends; fe_loop++)
                    {
                        memset_s(&frontend_section_name[0], FRONTEND_SECTION_NAME_LENGTH, 0, FRONTEND_SECTION_NAME_LENGTH);
                        snprintf(&frontend_section_name[0], FRONTEND_SECTION_NAME_LENGTH,"CLIENT_FRONTEND_CONFIG_%d", fe_loop);

                        if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                                        frontend_section_name,
                                                        "DEFAULT_TUNER_INFO_FE_TYPE",
                                                        (uint32_t *)&temp_uint32)
                           != SYSTEMCONFIG_STATUS_OK)
                        {
                            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetFrontEndsCfgFromClientcfg", " => #### Error #### unable to read TUNER_INFO_FE_TYPE for index %d", fe_loop));
                            ret_val = ERROR;
                        }
                        else
                        {
                            gs_frontend_config[fe_loop].tuner_info.frontend_type = temp_uint32;
                        }

                        if(ret_val == OK && SYSTEMCONFIG_GetIntegerValue(file_handle,
                                                                         frontend_section_name,
                                                                         "DEFAULT_TUNER_INFO_MAX_TUNERS",
                                                                         (uint32_t *)&temp_uint32)
                           != SYSTEMCONFIG_STATUS_OK)
                        {
                            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetFrontEndsCfgFromClientcfg", " => #### Error #### unable to read TUNER_INFO_MAX_TUNERS for index %d", fe_loop));
                            ret_val = ERROR;
                        }
                        else
                        {
                            gs_frontend_config[fe_loop].tuner_info.max_tuners = temp_uint32;
                        }

                        if(ret_val == OK && SYSTEMCONFIG_GetIntegerValue(file_handle,
                                                                         frontend_section_name,
                                                                         "DEFAULT_NO_OF_ACTIVE_TUNERS",
                                                                         (uint32_t *)&temp_uint32)
                           != SYSTEMCONFIG_STATUS_OK)
                        {
                            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetFrontEndsCfgFromClientcfg", " => #### Error #### unable to read NO_OF_ACTIVE_TUNERS for index %d", fe_loop));
                            ret_val = ERROR;
                        }
                        else
                        {
                            gs_frontend_config[fe_loop].num_active_tuners = temp_uint32;
                        }

                        if(ret_val == OK && SYSTEMCONFIG_GetIntegerValue(file_handle,
                                                                         frontend_section_name,
                                                                         "DEFAULT_NO_OF_PASSIVE_TUNERS",
                                                                         (uint32_t *)&temp_uint32)
                           != SYSTEMCONFIG_STATUS_OK)
                        {
                            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetFrontEndsCfgFromClientcfg", " => #### Error #### unable to read NO_OF_PASSIVE_TUNERS for index %d", fe_loop));
                            ret_val = ERROR;
                        }
                        else
                        {
                            gs_frontend_config[fe_loop].num_passive_tuners = temp_uint32;
                        }

                        if(ret_val == OK && SYSTEMCONFIG_GetIntegerValue(file_handle,
                                                                         frontend_section_name,
                                                                         "DEFAULT_NO_OF_RECORDINGS",
                                                                         (uint32_t *)&temp_uint32)
                           != SYSTEMCONFIG_STATUS_OK)
                        {
                            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetFrontEndsCfgFromClientcfg", " => #### Error #### unable to read NO_OF_RECORDINGS for index %d", fe_loop));
                            ret_val = ERROR;
                        }
                        else
                        {
                            gs_frontend_config[fe_loop].num_recordings = temp_uint32;
                        }

                        if(ret_val == ERROR)
                        {
                            APIFree(gs_frontend_config);
                            gs_frontend_config = NULL;
                            break;
                        }

                        if(ret_val == OK && SYSTEMCONFIG_GetBooleanValue(file_handle,
                                                                         frontend_section_name,
                                                                         "DEFAULT_LIVE_TUNER_RESERVED",
                                                                         &temp_bool)
                           != SYSTEMCONFIG_STATUS_OK)
                        {
                            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetFrontEndsCfgFromClientcfg", " => #### Error #### unable to read LIVE_TUNER_RESERVED for index %d", fe_loop));
                            ret_val = ERROR;
                        }
                        if(ret_val == OK)
                        {
                            gs_frontend_config[fe_loop].is_live_tuner_reserved = temp_bool;
                        }
                        if(ret_val != OK)
                        {
                            APIFree(gs_frontend_config);
                            gs_frontend_config = NULL;
                            break;
                        }
                    }
                }
                else
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetFrontEndsCfgFromClientcfg", " => #### Error #### Failed to allocate memory"));
                    ret_val = ERROR;
                }
            }
            if(ret_val != OK)
            {
                APIFree(gs_frontend_config);
                gs_frontend_config = NULL;
                gs_no_of_frontends = 0;
            }
        }
    }

    if(gs_frontend_config != NULL && gs_no_of_frontends > 0)
    {
        *frontend_config = gs_frontend_config;
        *total_frontends = (USHORT)gs_no_of_frontends;
    }
    else
    {
        *frontend_config = NULL;
        *total_frontends = 0;
        ret_val          = ERROR;
    }

    return ret_val;
}
#endif /* FEATURE_OPEN_APP_SUPPORT */
/*******************************************************************************
 *  Function Name   : CLIENT_IsTTMLFontSizeUsed
 *  Description     : This function specifies whether tts:fontSize property
 *                    from TTML subtitles should be used
 *
 *  Changes     :
 *  Parameters  : void
 *  Returns     : Boolean
 *
 ******************************************************************************/
bool CLIENT_IsTTMLFontSizeUsed(void)
{
    static bool is_client_cfg_ttml_fontsize_used_flag_read = false;

    if(is_client_cfg_ttml_fontsize_used_flag_read == false)
    {
        SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

        if (OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
        {
            if(SYSTEMCONFIG_GetBooleanValue(file_handle,
                    "CLIENT_TTML_CONFIG",
                    "CLIENT_USE_TTML_FONT_SIZE_FROM_STREAM",
                    &f_client_cfg_ttml_fontsize_used)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                f_client_cfg_ttml_fontsize_used= false;
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_IsTTMLFontSizeUsed",
                            "#### Error #### unable to read CLIENT_USE_TTML_FONT_SIZE_FROM_STREAM flag from the config file"));
            }
        }
        is_client_cfg_ttml_fontsize_used_flag_read = true;
    }
    return f_client_cfg_ttml_fontsize_used;

}

/*******************************************************************************
 *
 *  Function Name : CLIENT_ControlNdsGFXClients
 *  Description   : returns the CONTROL_NDS_GFX_CLIENTS value from client.cfg
 *
 *  Parameters    : void
 *
 *  Changes       :
 *  Returns       : True : If client CONTROL_NDS_GFX_CLIENTS is defined else
 *                  False: If client CONTROL_NDS_GFX_CLIENTS is defined as False
 *                  or not defined.
 ******************************************************************************/
BOOLEAN CLIENT_ControlNdsGFXClients(void)
{
    STATUS ret_val = OK;
    static bool is_client_config_read  = FALSE;
    static BOOLEAN is_control_nds_gfx_clients = FALSE;

    if(is_client_config_read == FALSE)
    {
#ifdef FEATURE_OPEN_APP_SUPPORT
        SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
        ret_val = OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle);
        if (ret_val == OK)
        {
            if(SYSTEMCONFIG_GetBooleanValue(file_handle,
                    "CLIENT_CONTIG_MEM_SHARE_CONFIGURATION",
                    "CONTROL_NDS_GFX_CLIENTS",
                    &is_control_nds_gfx_clients)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                is_control_nds_gfx_clients = FALSE;
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_ControlNdsGFXClients",
                            "#### Error #### unable to read CONTROL_NDS_GFX_CLIENTS from the config file"));
            }
        }
#endif /* FEATURE_OPEN_APP_SUPPORT */
        is_client_config_read = TRUE;
    }
    return is_control_nds_gfx_clients;
}

BOOLEAN CLIENT_IsNativeSystemUIEnabled(void)
{
    static bool is_client_config_read  = FALSE;
    BOOLEAN is_enabled = FALSE;

    if(is_client_config_read == FALSE)
    {
        SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
        if (OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
        {
            if(SYSTEMCONFIG_GetBooleanValue(file_handle,
                    "CLIENT_NATIVE_SYSTEM_UI",
                    "CLIENT_ENABLE_NATIVE_SYSTEM_UI",
                    &is_enabled)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                is_enabled = FALSE;
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_IsNativeSystemUIEnabled",
                            "#### Error #### unable to read CLIENT_ENABLE_NATIVE_SYSTEM_UI from the config file"));
            }
        }
        f_isNativeSystemUIEnabled = is_enabled;
        is_client_config_read = TRUE;
    }
    return f_isNativeSystemUIEnabled;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetKeyEventMappingForEPG
 *  Description   : Reads key Event mapping defintion for EPG in iApp Exit handling
 *
 *  Parameters    : key_mapping_info - pointer to KEY_MAPPING_INFO pointer
 *                  count - UBYTE *
 *  Changes       :
 *  Returns       : STATUS - OK on success; ERROR otherwise
 *
 ******************************************************************************/
STATUS CLIENT_GetKeyEventMappingForEPG(KEY_MAPPING_INFO** key_mapping_info, UBYTE* count)
{
    STATUS status = ERROR;
#ifdef FEATURE_OPEN_APP_SUPPORT
    status = GetKeyEventMappingListFromClientcfg (CLIENT_CONFIG_FILE_NAME,key_mapping_info,count);
#endif
    return status;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetVirtualKeyEventList
 *  Description   : Reads virtual key Event generated by bluetooth remote for pairing is required
 *
 *  Parameters    : virtual_key_event_list - pointer to virtual key event list
 *                  count - UBYTE *
 *  Changes       :
 *  Returns       : STATUS - OK on success; ERROR otherwise
 *
 ******************************************************************************/
STATUS CLIENT_GetVirtualKeyEventList(ULONG** virtual_key_event_list, UBYTE* count)
{
    STATUS status = ERROR;
#ifdef FEATURE_OPEN_APP_SUPPORT
    status = GetVirtualKeyEventListFromClientcfg (CLIENT_CONFIG_FILE_NAME,virtual_key_event_list,count);
#endif
    return status;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetAppBootonSuspendValidationList
 *  Description   : Reads validation list for booton suspend
 *
 *  Parameters    : num_criteria - pointer to validation criteria count
 *                  launch_criteria - pointer to validation list
 *  Changes       :
 *  Returns       : STATUS - OK on success; ERROR otherwise
 *
 ******************************************************************************/
/* num_criteria and VALIDATION_CRITERIA_COUNT shouldn't be more than APP_BOOTON_SUSPEND_CRITERIA_TYPE_MAX */
STATUS CLIENT_GetAppBootonSuspendValidationList(
                            _in_out_ UBYTE                      *num_criteria,
                            _out_    APP_BOOTON_SUSPEND_CRITERIA_TYPE   *launch_criteria)
{
    STATUS status = ERROR;

#ifdef FEATURE_OPEN_APP_SUPPORT
    if ((NULL != num_criteria) && (NULL != launch_criteria)
        && (*num_criteria <= APP_BOOTON_SUSPEND_CRITERIA_TYPE_MAX))
    {
        status = GetAppBootonSuspendValidationList(num_criteria, launch_criteria);
    }
#endif

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_IsRcuSWUpdateSupported
 *  Description   : Function to read RCU SW update support from Config Data
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : BOOLEAN default FALSE
 *
 ******************************************************************************/
BOOLEAN CLIENT_IsRcuSWUpdateSupported(void)
{
    static bool is_client_config_read  = FALSE;
    BOOLEAN is_supported = FALSE;

#ifdef FEATURE_OPEN_APP_SUPPORT
    if (is_client_config_read == FALSE)
    {
        SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
        if (OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
        {
            if(SYSTEMCONFIG_GetBooleanValue(file_handle,
                    "RCU_OTA_CONFIGURATION",
                    "RCU_OTA_SUPPORTED",
                    &is_supported)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                is_supported = FALSE;
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_IsRcuSWUpdateSupported",
                            "#### Error #### unable to read RCU_OTA_CONFIGURATION from the config file"));
            }
        }
        is_client_config_read = TRUE;
        f_is_rcu_sw_update_supported = is_supported;
    }
    else
    {
        is_supported = f_is_rcu_sw_update_supported;
    }
#endif

    return is_supported;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetBTDiscoveryTimeout
 *  Description   : Function to read BT discovery timeout from Config Data
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : uint32_t
 *
 ******************************************************************************/
uint32_t CLIENT_GetBTDiscoveryTimeout(void)
{
    static bool is_client_config_read  = FALSE;
    uint32_t bt_discovery_timeout = CLIENT_DEFAULT_DISCOVERY_TIMEOUT; /* 3 Minute */

#ifdef FEATURE_OPEN_APP_SUPPORT
    if (is_client_config_read == FALSE)
    {
        SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

        if (OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
        {
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "BT_DISCOVERY_CONFIGURATION",
                    "BT_DISCOVERY_TIMEOUT",
                    &bt_discovery_timeout)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                bt_discovery_timeout = CLIENT_DEFAULT_DISCOVERY_TIMEOUT;
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetBTDiscoveryTimeout",
                            "#### Error #### unable to read BT_DISCOVERY_TIMEOUT_CONFIGURATION from the config file"));
            }
        }

        is_client_config_read = TRUE;
        f_get_discovery_timeout = bt_discovery_timeout;
    }
    else
    {
        bt_discovery_timeout = f_get_discovery_timeout;
    }
#endif
    return bt_discovery_timeout;
}


/******************************************************************************
 *
 *  Function Name   : CLIENT_IsServicesFoundNotificationEnabledPerTS
 *  Description     : This function specifies whether service found notification
 *                    to be sent to EPG for each TS as a single notification
 *
 *  Changes     :
 *  Parameters  : void
 *  Returns     : 1 For Enabled, 0 For Disabled & -1 For Not Defined
 *
 ******************************************************************************/
int32_t CLIENT_IsServicesFoundNotificationEnabledPerTS(void)
{
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    int32_t is_enabled = -1;

    if (f_client_cfg_is_notify_services_found_per_ts == -1)
    {
        if (OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
        {
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "CLIENT_NETWORK_SCAN_NOTIFICATION",
                    "CLIENT_NOTIFY_SERVICES_FOUND_PER_TS",
                    &is_enabled)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                is_enabled = 0;
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_IsServicesFoundNotificationEnabledPerTS",
                            "#### Error #### unable to read CLIENT_NOTIFY_SERVICES_FOUND_PER_TS from the config file"));
            }
        }
        f_client_cfg_is_notify_services_found_per_ts = is_enabled;
    }

    return f_client_cfg_is_notify_services_found_per_ts;
}

/******************************************************************************
 *
 *  Function Name   : CLIENT_IsServicesFoundNotificationEnabledPerTS
 *  Description     : This function read DCSS LNB reogramming scan required
 *                    value from client config
 *
 *  Changes     :
 *  Parameters  : void
 *  Returns     : BOOLEAN default FALSE
 *
 ******************************************************************************/
BOOLEAN CLIENT_DCSSLNBReprogramScanRequired(void)
{
    static bool is_client_config_read  = FALSE;

    if (is_client_config_read == FALSE)
    {
        SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
        if (OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
        {
            if(SYSTEMCONFIG_GetBooleanValue(file_handle,
                    "DCSS_LNB_REPRPGRAM_SCAN_DATA",
                    "SCAN_REQUIRED",
                    &f_client_is_DCSS_LNB_reprogram_scan_required)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                f_client_is_DCSS_LNB_reprogram_scan_required = FALSE;
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_DCSSLNBReprogramScanRequired",
                            "#### Error #### unable to read SCAN_REQUIRED from the config file"));
            }
        }
        is_client_config_read = TRUE;
    }
    return f_client_is_DCSS_LNB_reprogram_scan_required;
}

/******************************************************************************
 *
 *  Function Name   : CLIENT_GetDolbyDigitalEnableStatus
 *  Description     :  This function read dolby enable status
 *                    value from client config
 *
 *  Changes     :
 *  Parameters  : void
 *  Returns     : BOOLEAN default FALSE
 *
 ******************************************************************************/
BOOLEAN CLIENT_GetDolbyDigitalEnableStatusFromMW(void)
{
    static bool is_client_config_read  = FALSE;
    BOOLEAN dd_status_from_mw = FALSE;
    if (is_client_config_read == FALSE)
    {
        SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
        if (OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
        {
            if(SYSTEMCONFIG_GetBooleanValue(file_handle,
                    "DOLBY_CONFIG",
                    "DOLBY_ENABLE_STATUS_FROM_MW",
                    &dd_status_from_mw)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                dd_status_from_mw = FALSE;
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetDolbyDigitalEnableStatus",
                            "#### Error #### unable to read SCAN_REQUIRED from the config file"));
            }
        }
        is_client_config_read = TRUE;
        f_client_dolby_status_from_mw = dd_status_from_mw;
    }
    else
    {
        dd_status_from_mw = f_client_dolby_status_from_mw;
    }
    return dd_status_from_mw;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_IsSwDownloadEMMFromPersistenceEnabled
 *  Description   : returns the CLIENT_ENABLE_SOFTWARE_DOWNLOAD_EMM_FROM_PERSISTENCE value
 *                  from client.cfg.
 *                  This flag specifies whether software download EMM
 *                  needs to be persisted.
 *
 *  Parameters    : void
 *
 *  Changes       :
 *  Returns         : BOOLEAN
 *                      TRUE - If enabled
 *                      FALSE -If disabled
 ******************************************************************************/
BOOLEAN CLIENT_IsSwDownloadEMMFromPersistenceEnabled (void)
{
    static BOOLEAN      is_client_config_read  = FALSE;
    BOOLEAN             is_enabled = FALSE;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    if(is_client_config_read == FALSE)
    {
        if (OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
        {
            if(SYSTEMCONFIG_GetBooleanValue(file_handle,
                    "CLIENT_SOFTWARE_DOWNLOAD_EMM_CONFIG",
                    "CLIENT_ENABLE_SOFTWARE_DOWNLOAD_EMM_FROM_PERSISTENCE",
                     &is_enabled)
                     != SYSTEMCONFIG_STATUS_OK)
            {
                is_enabled = FALSE;
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_IsSwDownloadEMMFromPersistenceEnabled",
                               "#### Error #### unable to read CLIENT_ENABLE_SOFTWARE_DOWNLOAD_EMM_FROM_PERSISTENCE from the config file"));
            }
            f_is_sw_download_emm_from_persist_enabled = is_enabled;
            is_client_config_read = TRUE;
        }
    }
    return f_is_sw_download_emm_from_persist_enabled;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetSwDownloadEMMExpiryDuration
 *  Description   : This client API will return the project specific Software
 *                  download EMM expiry duration.
 *
 *  Parameters    : ULONG *emm_expiry_duration in sec
 *  Changes       :
 *  Returns       : STATUS default ERROR
 *
 ******************************************************************************/
STATUS CLIENT_GetSwDownloadEMMExpiryDuration (_out_ ULONG *emm_expiry_duration)
{
    STATUS                  status = ERROR;
    SYSTEMCONFIG_HANDLE     file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t                cfg_expiry_dur = 0;

    status = OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle);
    if(status == OK)
    {
        if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                "CLIENT_SOFTWARE_DOWNLOAD_EMM_CONFIG",
                "CLIENT_PERSIST_SOFTWARE_DOWNLOAD_EMM_EXPIRY_DURATION",
                &cfg_expiry_dur)
                != SYSTEMCONFIG_STATUS_OK)
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetSwDownloadEMMExpiryDuration",
                        "#### Error #### unable to read CLIENT_PERSIST_SOFTWARE_DOWNLOAD_EMM_EXPIRY_DURATION from the config file"));
            status = ERROR;
        }
    }
    if(status == OK)
    {
        *emm_expiry_duration = cfg_expiry_dur * 60UL;
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetSwDownloadEMMExpiryDuration",
                    "Using default software download EMM expiry duration"));
        *emm_expiry_duration = DEFAULT_SOFTWARE_DOWNLOAD_EMM_EXPIRY_DURATION * 60UL;
        status = OK;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_IsSwDownloadEMMFromRAMEnabled
 *  Description   : returns the CLIENT_ENABLE_SOFTWARE_DOWNLOAD_EMM_FROM_RAM value
 *                  from client.cfg.
 *                  This flag specifies whether software download EMM
 *                  from RAM shall be used for download popup.
 *
 *  Parameters    : void
 *
 *  Changes       :
 *  Returns         : BOOLEAN
 *                      TRUE - If enabled
 *                      FALSE -If disabled
 ******************************************************************************/
 BOOLEAN CLIENT_IsSwDownloadEMMFromRAMEnabled (void)
{
    static BOOLEAN      is_client_config_read  = FALSE;
    BOOLEAN             is_enabled = FALSE;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    if(is_client_config_read == FALSE)
    {
        if (OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
        {
            if(SYSTEMCONFIG_GetBooleanValue(file_handle,
                    "CLIENT_SOFTWARE_DOWNLOAD_EMM_CONFIG",
                    "CLIENT_ENABLE_SOFTWARE_DOWNLOAD_EMM_FROM_RAM",
                     &is_enabled)
                     != SYSTEMCONFIG_STATUS_OK)
            {
                is_enabled = FALSE;
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_IsSwDownloadEMMFromRAMEnabled",
                               "#### Error #### unable to read CLIENT_ENABLE_SOFTWARE_DOWNLOAD_EMM_FROM_RAM from the config file"));
            }
            f_is_sw_download_emm_from_ram_enabled = is_enabled;
            is_client_config_read = TRUE;
        }
    }
    return f_is_sw_download_emm_from_ram_enabled;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_IsParentalMigrationSupported
 *  Description   : returns the CLIENT_PARENTAL_RATING_MIGRATION_SUPPORTED value
 *                  from client.cfg.
 *                  This flag specifies whether CA parental rating migration is
 *                  supported or not
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       : BOOLEAN
 *                     TRUE - If enabled
 *                     FALSE -If disabled
 *******************************************************************************/
BOOLEAN CLIENT_IsParentalMigrationSupported (void)
{
    static UBYTE f_parental_migration_supported = 0xFF;
    bool is_supported = false;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    if (f_parental_migration_supported == 0xFF)
    {
        if (OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
        {
            if(SYSTEMCONFIG_GetBooleanValue(file_handle,
                    "CLIENT_PARENTAL_RATING_MIGRATION_CONFIG",
                    "CLIENT_PARENTAL_RATING_MIGRATION_SUPPORTED",
                    &is_supported)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_IsParentalMigrationSupported",
                            "#### Error #### unable to read CLIENT_PARENTAL_RATING_MIGRATION_SUPPORTED from the config file"));
            }
            else
            {
                f_parental_migration_supported = is_supported;
            }
        }
    }

    return (BOOLEAN)(f_parental_migration_supported == 0xFF) ? FALSE : f_parental_migration_supported;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetParentalMigrationMappingTable
 *  Description   : This function returns the old/new parental migration mapping table values
 *
 *  Parameters       :_out_ UBYTE *old_threshold_values - old parental threshold values
 *                   :_out_ UBYTE *new_threshold_values - new parental threshold values
 *                   :_out_ UBYTE* count - count of parental migration map array
 *
 *  Returns          : ERROR if params are invalid or Migration config is not present,.OK otherwise
 *******************************************************************************/
STATUS CLIENT_GetParentalMigrationMappingTable(
                                        _out_ UBYTE *old_threshold_values,
                                        _out_ UBYTE *new_threshold_values,
                                        _out_ UBYTE* count)
{
    STATUS status = ERROR;
    USHORT map_index = 0;

    if(old_threshold_values && new_threshold_values && count)
    {
        /* Initialize the parental migration map table */
        if(f_client_cfg_parental_mig_map_table_size == 0xFF)
        {
            status = GetParentalMigrationMappingTable();
        }
        if(status == OK)
        {
            /* Populate threshold values from map table */
            for(map_index = 0; map_index < f_client_cfg_parental_mig_map_table_size; ++map_index)
            {
                old_threshold_values[map_index] = (USHORT)f_client_cfg_parental_mig_map_table[map_index].old_parental_threshold;
                new_threshold_values[map_index] = (USHORT)f_client_cfg_parental_mig_map_table[map_index].new_parental_threshold;
            }
            *count = (USHORT)f_client_cfg_parental_mig_map_table_size;
            status = OK;
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetParentalMigrationMappingTable",
                        "SUCCESS parental migration config read"));
        }
        else
        {
            CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"CLIENT_GetParentalMigrationMappingTable",
                        "#### Error #### unable to read CLIENT_PARENTAL_RATING_MIGRATION_CONFIG from the config file"));
            *count = 0;
        }
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"CLIENT_GetParentalMigrationMappingTable",
                    "#### Error #### invalid parameters passed"));
    }

    return status;
}

#ifdef FEATURE_PRE_INTEGRATED_OTT_APPS
/*******************************************************************************
 *
 *  Function Name : CLIENT_GetSupportedAppList
 *  Description   : Function to read supported list of OTT App names
 *
 *  Parameters    : num_apps - hold apps count mentioned in client config at CLIENT_SUPPORTED_OTT_APPS
 *                              This shouldn't be more than OTTAPPS_MAX_SUPPORTED_APP_NAMES.
 *                  supported_app_Name_list - holds names of apps listed in client config
 *                                          and type of string comparion like full string or sub string.
 *  Changes       :
 *  Returns       : STATUS - OK on success;
 *                  PARAMETER_ERROR - if coffig is not valid or partially available;
 *                  ERROR - unable to read client config
 *
 ******************************************************************************/
STATUS CLIENT_GetSupportedAppList( _out_ UBYTE *num_apps,
                        _out_ PREINTOTTAPPS_SUPPORTED_APP_INFO supported_app_Name_list[OTTAPPS_MAX_SUPPORTED_APP_NAMES])
{
    STATUS status = ERROR;
    if ((NULL != num_apps) && (NULL != supported_app_Name_list))
    {
        status = GetSupportedAppList(num_apps, supported_app_Name_list);
    }
    return status;
}

static STATUS GetSupportedAppList( _out_ UBYTE *num_apps,
                                    _out_ PREINTOTTAPPS_SUPPORTED_APP_INFO supported_app_Name_list[OTTAPPS_MAX_SUPPORTED_APP_NAMES])
{
    STATUS                          status = ERROR;
    char                            field_name[DEFAULT_CLIENT_CFG_DATA_SECTION_LEN] = "";
    SYSTEMCONFIG_HANDLE             file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t                        temp_int_val = 0;
    UBYTE                           validation_index = 0;
    static BYTE                     f_validation_count = CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_BYTE;
    int                             int_val = OTTAPPS_NAME_LENGTH_MAX;
    UBYTE                           app_Name[OTTAPPS_NAME_LENGTH_MAX] = {0};
    static PREINTOTTAPPS_SUPPORTED_APP_INFO app_Name_list[OTTAPPS_MAX_SUPPORTED_APP_NAMES];

    /* Read the config */
    if ((CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_BYTE == f_validation_count) &&
        (OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle)))
    {
        if (SYSTEMCONFIG_GetIntegerValue(file_handle,
            "CLIENT_SUPPORTED_OTT_APPS",
            "CLIENT_SUPPORTED_OTT_APPS_COUNT",
            (uint32_t *)&temp_int_val) != SYSTEMCONFIG_STATUS_OK)
        {
            CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetSupportedAppList", ": #### Error #### Unable to read CLIENT_SUPPORTED_OTT_APPS from the config file"));
        }
        else if (temp_int_val > OTTAPPS_MAX_SUPPORTED_APP_NAMES)
        {
            status = PARAMETER_ERROR;
            CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetSupportedAppList",
                ": #### Error #### CLIENT_SUPPORTED_OTT_APPS configured more than OTTAPPS_MAX_SUPPORTED_APP_NAMES %d, temp_int_val %d", OTTAPPS_MAX_SUPPORTED_APP_NAMES, temp_int_val));
        }
        else
        {
            f_validation_count = temp_int_val;
            for (validation_index = 0; validation_index < f_validation_count; validation_index ++)
            {
                int_val = OTTAPPS_NAME_LENGTH_MAX;
                (void)snprintf(field_name,
                               OTTAPPS_NAME_LENGTH_MAX,
                               "CLIENT_SUPPORTED_OTT_APP_%d",
                               validation_index);
                if(SYSTEMCONFIG_GetStringValue(file_handle,
                        "CLIENT_SUPPORTED_OTT_APPS", field_name,
                        (uint32_t *)&int_val, (char *)app_Name)
                        != SYSTEMCONFIG_STATUS_OK)
                {
                    /* making the config ERROR */
                    f_validation_count = CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_BYTE;
                    CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetSupportedAppList",
                        ": #### Error #### Unable to read %s from the config file", field_name));
                    status = PARAMETER_ERROR;
                    break;
                }
                else
                {
                    (void)snprintf(field_name,
                                   OTTAPPS_NAME_LENGTH_MAX,
                                   "CLIENT_SUPPORTED_OTT_APP_NAME_COMPARISION_TYPE_%d",
                                   validation_index);
                    if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                        "CLIENT_SUPPORTED_OTT_APPS",field_name,
                        (uint32_t *)&temp_int_val) == SYSTEMCONFIG_STATUS_OK)
                    {
                        app_Name_list[validation_index].app_name_comparision_type = temp_int_val;
                    }
                    else
                    {
                        /*if not mentioed do full name comparision as default*/
                        app_Name_list[validation_index].app_name_comparision_type = FULL_APP_NAME_COMPARISION;
                    }
                    memset_s(app_Name_list[validation_index].supported_app_Name , OTTAPPS_NAME_LENGTH_MAX, 0, OTTAPPS_NAME_LENGTH_MAX);
                    strncpy_s(app_Name_list[validation_index].supported_app_Name,
                                OTTAPPS_NAME_LENGTH_MAX,
                                app_Name,
                                strnlen_s(app_Name, OTTAPPS_NAME_LENGTH_MAX));
                }
            }
        }
    }
    if (CLIENT_DEFAULT_CFG_INVALID_PARM_VALUE_BYTE != f_validation_count)
    {
        status = OK;
        *num_apps = f_validation_count;

        if (f_validation_count > 0)
        {
            for (validation_index = 0; validation_index < f_validation_count; validation_index ++)
            {
                strncpy_s(supported_app_Name_list[validation_index].supported_app_Name,
                            OTTAPPS_NAME_LENGTH_MAX,
                            app_Name_list[validation_index].supported_app_Name,
                            strnlen_s(app_Name_list[validation_index].supported_app_Name, OTTAPPS_NAME_LENGTH_MAX));
                supported_app_Name_list[validation_index].app_name_comparision_type = app_Name_list[validation_index].app_name_comparision_type;
            }
        }
    }
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetSupportedAppList", ": status[%d] num_apps[%d]", status, *num_apps));
    return status;
}

/******************************************************************************
 *
 *  Function Name   : CLIENT_GetAppVersionRetryCount
 *  Description     : This function read OTT apps version request failure retry count
 *                    value from client config
 *
 *  Changes     :
 *  Parameters  : return value of failure retry count
 *  Returns     : STATUS OK when success else return default
 *
 ******************************************************************************/
STATUS CLIENT_GetAppVersionRetryCount( _out_ USHORT *num_retry)
{
    STATUS                  status = OK;
    SYSTEMCONFIG_HANDLE     file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t                temp_max_retry = 0;

    status = OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle);
    if(status == OK)
    {
        if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                "CLIENT_SUPPORTED_OTT_APPS",
                "DEFAULT_PREINTOTTAPPS_APP_VERSION_FAILURE_RERTY_COUNT",
                (uint32_t *)&temp_max_retry)
                != SYSTEMCONFIG_STATUS_OK)
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetAppVersionRetryCount",
                        "#### Error #### unable to read CLIENT_SUPPORTED_OTT_APPS from the config file"));
            status = ERROR;
        }
    }
    if(status == OK)
    {
        *num_retry = temp_max_retry;
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetAppVersionRetryCount",
                    "Using default retry count"));
        *num_retry = DEFAULT_PREINTOTTAPPS_APP_VERSION_FAILURE_RERTY_COUNT;
        status = OK;
    }
    return status;
}


/******************************************************************************
 *
 *  Function Name   : CLIENT_GetAppVersionRetryInterval
 *  Description     : This function read OTT apps version request failure retry interval
 *                    value from client config
 *
 *  Changes     :
 *  Parameters  : return value of failure retry interval
 *  Returns     : STATUS OK when success else return default
 *
 ******************************************************************************/
STATUS CLIENT_GetAppVersionRetryInterval(_out_ USHORT *retry_interval)
    {
        STATUS                  status = OK;
        SYSTEMCONFIG_HANDLE     file_handle = SYSTEMCONFIG_HANDLE_INVALID;
        uint32_t                temp_retry_interval = 0;

        status = OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle);
        if(status == OK)
        {
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "CLIENT_SUPPORTED_OTT_APPS",
                    "CLIENT_SUPPORTED_OTT_APPS_VERSION_FAILURE_RETRY_INTERVAL",
                    (uint32_t *)&temp_retry_interval)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetAppVersionRetryInterval",
                            "#### Error #### unable to read CLIENT_SUPPORTED_OTT_APPS from the config file"));
                status = ERROR;
            }
        }
        if(status == OK)
        {
            *retry_interval = temp_retry_interval;
        }
        else
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetAppVersionRetryInterval",
                        "Using default retry interval"));
            *retry_interval = DEFAULT_PREINTOTTAPPS_APP_VERSION_FAILURE_RETRY_INTERVAL;
            status = OK;
        }
        return status;
    }

/******************************************************************************
 *
 *  Function Name   : CLIENT_GetAppVersionCacheInterval
 *  Description     : This function read OTT apps version request cache interval
 *                    value from client config
 *
 *  Changes     :
 *  Parameters  : return value of cache interval when success
 *  Returns     : STATUS OK when success else ERROR
 *
 ******************************************************************************/
STATUS CLIENT_GetAppVersionCacheInterval( _out_ USHORT *cache_interval_min)
{
    STATUS status = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t	cfg_int_val = 0;

    status = OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle);
    if(status == OK)
    {
        if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                "CLIENT_SUPPORTED_OTT_APPS",
                "CLIENT_SUPPORTED_OTT_APPS_VERSION_CACHE_INTERVAL",
                (uint32_t *)&cfg_int_val)
                != SYSTEMCONFIG_STATUS_OK)
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetAppVersionCacheInterval",
                        "#### Error #### unable to read CLIENT_SUPPORTED_OTT_APPS from the config file"));
            status = ERROR;
        }
    }
    if(status == OK)
    {
        *cache_interval_min = cfg_int_val;
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetAppVersionCacheInterval",
                    "Using default cache interval"));
        *cache_interval_min = DEFAULT_PREINTOTTAPPS_APP_VERSION_CACHE_INTERVAL;
        status = OK;
    }
    return status;
}
/*******************************************************************************
*
*Function Name : CLIENT_GetWebHostedAppPrefix
*Description   : This client API will returns web hosted app name
*Parameters    : web_hosted_app_prefix = pointer to the web hosted app prefix
*Changes       :
*Returns       : OK in success, other error values for failures.
*
******************************************************************************/
STATUS CLIENT_GetWebHostedAppPrefix( _out_ UBYTE **web_hosted_app_prefix)
{
    STATUS              status                            = OK;
    SYSTEMCONFIG_HANDLE file_handle                       = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t            app_name_len                      = OTTAPPS_NAME_LENGTH_MAX;
    static char         app_Name[OTTAPPS_NAME_LENGTH_MAX] = {'\0'};

    if (app_Name[0] == '\0')
    {
        if(OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
        {
            if(SYSTEMCONFIG_GetStringValue(file_handle,
                                           "CLIENT_WEB_HOSTED_APP",
                                           "CLIENT_WEB_HOSTED_APP_PREFIX",
                                           &app_name_len,
                                           app_Name) != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetWebHostedAppPrefix","#### Error #### unable to read CLIENT_WEB_HOSTED_APP_PREFIX from the config file"));
                app_Name[0] = '\0';
                status = ERROR;
            }
        }
    }

    if(status == OK && web_hosted_app_prefix != NULL)
    {
        *web_hosted_app_prefix = &app_Name[0];
    }

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetWebHostedAppPrefix", ": status[%d]", status));

    return status;
}
#endif /* FEATURE_PRE_INTEGRATED_OTT_APPS */

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetWifiAPBssidAny
 *  Description   : Function to read whether MW need to set MAC Id to zero
 *                  on connection request to Wifi Drivers
 *
 *  Parameters    :
 *  Returns       : BOOLEAN
 *                  TRUE - if mw needs to set mac id as 0 while requesting connection
 *                  FALSE -if mw needs to set proper mac while requesting connection
 *
 ******************************************************************************/
BOOLEAN Client_GetDefaultWifiAPBssidCheckAllowedStatus(void)
{
    static bool is_client_config_read  = FALSE;
    BOOLEAN bssid_any = FALSE;

    if (is_client_config_read == FALSE)
    {
        SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
        if (OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
        {
            if(SYSTEMCONFIG_GetBooleanValue(file_handle,
                    "WIFI_CONFIG",
                    "WIFI_AP_BSSID_ANY",
                    &bssid_any)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                bssid_any = FALSE;
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetWifiAPBssidAny",
                            "#### Error #### unable to read WIFI_CONFIG from the config file"));
            }
        }
        is_client_config_read = TRUE;
        f_client_wifi_ap_bssid_any = bssid_any;
    }
    else
    {
        bssid_any = f_client_wifi_ap_bssid_any;
    }
    return bssid_any;
}

BOOLEAN Client_GetWifiAPInfoWithoutMacDependency(void)
{
    static bool f_is_client_config_read  = FALSE;
    BOOLEAN ap_info_without_mac = FALSE;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    if (f_is_client_config_read == FALSE)
    {
        if (OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
        {
            if(SYSTEMCONFIG_GetBooleanValue(file_handle,
                    "WIFI_CONFIG",
                    "WIFI_GET_CONNECTED_AP_INFO_WITHOUT_MAC_DEPENDENCY",
                    &ap_info_without_mac)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                ap_info_without_mac = FALSE;
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Client_GetWifiAPInfoWithoutMacDependency",
                            "#### Error #### unable to read WIFI_CONFIG from the config file"));
            }
        }
        f_is_client_config_read = TRUE;
        f_client_wifi_ap_info_without_mac = ap_info_without_mac;
    }
    else
    {
        ap_info_without_mac = f_client_wifi_ap_info_without_mac;
    }
    return ap_info_without_mac;
}

/*******************************************************************************
*
*Function Name : Client_GetOffsetValuesForCovertFP
*Description   : This client API will get X and Y offset values configured from client to
*                display the covertFP. If client config not defined returns 0
*Parameters    : covertFP_offsetvalue 
*Changes       :
*Returns       : none
*
******************************************************************************/
void Client_GetOffsetValuesForCovertFP(_in_out_ COVERTFP_OFFSET *offsetvalue)
{
    USHORT covertfp_default_offset = 0;

#ifdef CLIENT_GET_COVERT_FP_X_OFFSET_VALUE
        offsetvalue->x_start = CLIENT_GET_COVERT_FP_X_OFFSET_VALUE;
#else
        offsetvalue->x_start = covertfp_default_offset;
#endif /* CLIENT_GET_COVERT_FP_X_OFFSET_VALUE */

#ifdef CLIENT_GET_COVERT_FP_Y_OFFSET_VALUE
        offsetvalue->y_start = CLIENT_GET_COVERT_FP_Y_OFFSET_VALUE;
#else
        offsetvalue->y_start = covertfp_default_offset;
#endif /* CLIENT_GET_COVERT_FP_Y_OFFSET_VALUE */
}

/*******************************************************************************
*
*Function Name : CLIENT_GetDefaultSATCRDeviceInfoIndex
*Description   : This client API will get the index value configured in client
*                config to pick the default SATCR device config value. The default
*                config value will be set in CLIENT_SATCR_DEVICES_INFO structure.
*                This config data shall be used to fill the NVRAM.
*Parameters  : _in_ USHORT satcr_nvram_index, _out_ USHORT *satcr_default_client_info_index
*Changes       :
*Returns       : OK in case of success, error in case of failures.
*
******************************************************************************/
STATUS CLIENT_GetDefaultSATCRDeviceInfoIndex(_in_ USHORT satcr_nvram_index,
    _out_ USHORT *satcr_default_client_info_index)
{
    STATUS                  ret_val = ERROR;
#ifdef FEATURE_OPEN_APP_SUPPORT
    char                    field_name[DEFAULT_CLIENT_CFG_DATA_SECTION_LEN] = "";
    SYSTEMCONFIG_HANDLE     file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t                temp_int_val = 0;
    USHORT                  loop_count = 0;
    static bool             is_client_config_read = FALSE;

    if(satcr_default_client_info_index != NULL)
    {
        if(f_client_cfg_satcr_device_config_count == -1)
        {
            ret_val = CreateDefaultSATCRInfoIndexListFromClientcfg();
        }
        if((f_client_cfg_satcr_device_config_count > 0) &&
           (satcr_nvram_index < f_client_cfg_satcr_device_config_count))
        {
            *satcr_default_client_info_index = f_client_cfg_satcr_device_config_index_list[satcr_nvram_index];
            ret_val = OK;
        }
        else
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetDefaultSATCRDeviceInfoIndex","#### Error #### Not able to fill the satcr index info"));
        }
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetDefaultSATCRDeviceInfoIndex","#### Error #### Input param is NULL"));
    }
#endif /* #ifdef FEATURE_OPEN_APP_SUPPORT */
    return ret_val;
}

/******************************************************************************
 *
 *  Function Name   : CLIENT_GetTimeZoneInfo
 *  Description     :  Function to get the timezone information from the config file
 *
 *  Changes         :
 *  Parameters      : all are output parameters
 *  Returns         : OK in success, other error values for failures.
 *
 ******************************************************************************/
STATUS CLIENT_GetTimeZoneInfo(_out_ UBYTE **tz_softlink_path, _out_ UBYTE **tz_prefix_path,
                                _out_ TIME_ZONE_COUNTRY_DATA **timezone_data, _out_ ULONG *max_country)
{
    STATUS status = ERROR;

#ifdef FEATURE_OPEN_APP_SUPPORT
    /*Param Validation */
    if (tz_softlink_path != NULL && tz_prefix_path != NULL &&
            timezone_data != NULL && max_country != NULL)
    {
        status = GetTimeZoneInfo(tz_softlink_path, tz_prefix_path, timezone_data, max_country);
    }

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetTimeZoneInfo", ": status[%d]", status));
#endif /* #ifdef FEATURE_OPEN_APP_SUPPORT */

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_IsTSBasedServiceFilteringEnabled
 *  Description   : This function read service filtering info
 *                  value from client config
 *
 *  Changes     :
 *  Parameters  : void
 *  Returns     : BOOLEAN default FALSE
 *
 ******************************************************************************/
BOOLEAN CLIENT_IsTSBasedServiceFilteringEnabled(void)
{
    static bool is_client_config_read  = FALSE;

    if (is_client_config_read == FALSE)
    {
        SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
        if (OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
        {
            if(SYSTEMCONFIG_GetBooleanValue(file_handle,
                    "SERVICE_FILTERING_INFO",
                    "TS_BASED_FILTERING",
                    &f_client_is_TS_based_service_filtering_enabled)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                f_client_is_TS_based_service_filtering_enabled = FALSE;
            }
        }
        is_client_config_read = TRUE;
    }
    return f_client_is_TS_based_service_filtering_enabled;
}

/******************************************************************************
 *
 *  Function Name   : CLIENT_GetDefaultOnScreenLangEnabled
 *  Description     : Function to fetch project specific default on screen 
 *                    langauges enabled.
 *
 *  Changes     :
 *  Parameters  : lang_enabled - pointer to UBYTE variable
 *  Returns     : STATUS - OK on success; ERROR otherwise
 *
 ******************************************************************************/
STATUS CLIENT_GetDefaultOnScreenLangEnable(_out_ UBYTE *lang_enabled)
{
    STATUS ret_val = OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    if(f_client_cfg_lang_enable_value == -1)
    {
        ret_val = OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle);
        if(ret_val == OK)
        {
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "ON_SCREEN_LANGUAGE_ENABLE",
                    "DEFAULT_LANG_ENABLE_VALUE",
                    (uint32_t * )&f_client_cfg_lang_enable_value)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                ret_val = ERROR;
            }
        }
    }

    if(ret_val == OK)
    {
        *lang_enabled = (UBYTE) f_client_cfg_lang_enable_value;
    }

    return ret_val;
}

/******************************************************************************
 *
 *  Function Name   : CLIENT_GetLinkageTypePerFeature 
 *  Description     : This function returns linkage type belongs to feature
 *
 *  Changes     :
 *  Parameters  :   table_type - table type
 *                  linkage_data - feature
 *                  linkage_type - pointer to UBYTE variable
 *  Returns     : STATUS - OK on success; ERROR otherwise
 ******************************************************************************/
STATUS CLIENT_GetLinkageTypePerFeature(_in_ TABLE_TYPE_LINKAGE_DESC table_type,
                                          _in_ LINKAGE_DESC_DATA linkage_data, 
                                          _out_ UBYTE *linkage_type)
{
    STATUS ret_val = NOT_OK;
    switch (table_type)
    {
        case TABLE_TYPE_NIT:
            switch(linkage_data)
            {
                case LINKAGE_DESC_DATA_HOPPING_TRANSPONDER:
                    ret_val = GetHoppingTransponderNITLinkage(linkage_type);
                break;

                case LINKAGE_DESC_DATA_DCSSLNBREPROGRAMSCAN:
                   ret_val = GetDCSSLNBReprogramScanNITLinkage(linkage_type);
                break;

                case LINKAGE_DESC_DATA_ON_SCREEN_LANGUAGE_ENABLE:
                    ret_val = GetNITLinkageTypeForOnScreenLangEnable(linkage_type);
                break;

                case LINKAGE_DESC_DATA_NO_SIGNAL:
                    ret_val = GetNoSignalDesDataNITLinkage(linkage_type);
                break;

                case LINKAGE_DESC_DATA_PERIODICREBOOT:
                    ret_val = GetPeriodicRebootDesDataNITLinkage(linkage_type);
                break;
                case LINKAGE_DESC_DATA_FP_MONITOR:
                    ret_val = GetFPMonitorDesDataNITLinkage(linkage_type);
                break;

                default:
                break;
            }
        break;

        default:
        break;
    }

    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetWifiAutoSwitchDelayDuration
 *  Description   : This function reads mesh roaming waiting period
 *                  value from client config
 *
 *  Changes     :
 *  Parameters  : void
 *  Returns     : ULONG default 0
 *
 ******************************************************************************/
ULONG CLIENT_GetWifiAutoSwitchDelayDuration(void)
{
    STATUS ret_val = ERROR;
    ULONG  client_wifi_auto_switch_delay_duration = 0;
#ifdef FEATURE_OPEN_APP_SUPPORT
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    if(f_client_cfg_wifi_auto_switch_delay_duration == CLIENT_CFG_INVALID_PARM_VALUE_INT32)
    {
        /* Open the client.cfg file */
        ret_val = OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle);
        if(ret_val == OK)
        {
            /* Read the wifi mesh roaming waiting period */
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "WIFI_CONFIG",
                    "WIFI_ROAMING_DELAY_FOR_MW_AUTO_SWITCH_IN_MS",
                    (uint32_t *)&f_client_cfg_wifi_auto_switch_delay_duration)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetWifiAutoSwitchDelayDuration()", " => #### Error #### unable to read WIFI_ROAMING_DELAY_FOR_MW_AUTO_SWITCH_IN_MS from the config file"));
                f_client_cfg_wifi_auto_switch_delay_duration = CLIENT_CFG_INVALID_PARM_VALUE_INT32;
                ret_val = ERROR;
            }
        }
    }
    else
    {
        /* f_client_cfg_wifi_auto_switch_delay_duration is already read once from config file. use it. */
        ret_val = OK;
    }

    if(ret_val == OK)
    {
        client_wifi_auto_switch_delay_duration = (ULONG) f_client_cfg_wifi_auto_switch_delay_duration;
    }
#endif /* FEATURE_OPEN_APP_SUPPORT */

    return client_wifi_auto_switch_delay_duration;

}

/*******************************************************************************
 *
 *  Function Name : Client_GetLoaderVersionForWiFiMeshRoamingSuport
 *  Description   : Function to read BL2 version which suppports wifi mesh
 *                  roaming.This is needed to ignore MAC ID while saving wifi
 *                  download settings
 *  Parameters    : None
 *  Returns       : int value
 *                  BL2 version.
 ******************************************************************************/
int32_t Client_GetLoaderVersionForWiFiMeshRoamingSuport(void)
{
    static bool is_client_config_read  = FALSE;
    uint32_t bl2_version = 0;

    if (is_client_config_read == FALSE)
    {
        SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
        if (OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
        {
            if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                    "WIFI_CONFIG",
                    "WIFI_ROAMING_CONFIG",
                    &bl2_version)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                bl2_version = 0;
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetWifiAPBssidAny",
                            "#### Error #### unable to read WIFI_CONFIG from the config file"));
            }
        }
        is_client_config_read = TRUE;
        f_client_cfg_BL2_version_with_wifi_mesh_support = bl2_version;
    }
    else
    {
        bl2_version = f_client_cfg_BL2_version_with_wifi_mesh_support;
    }
    return bl2_version;
}

ULONG CLIENT_GetDefaultCloudSyncFlag(void)
{
    uint32_t            cloud_sync_flag = DEFAULT_CLOUD_SYNC_FLAG;
#ifdef FEATURE_OPEN_APP_SUPPORT
    static bool         is_client_config_read  = FALSE;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    if ((is_client_config_read  == FALSE) &&
        (OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle)))
    {
        if (SYSTEMCONFIG_GetIntegerValue(file_handle,
                "CLIENT_DEFAULT_CLOUD_SYNC_FIELD_FLAG",
                "CLIENT_DEFAULT_CLOUD_SYNC_MASK",
                &cloud_sync_flag)
                != SYSTEMCONFIG_STATUS_OK)
        {
            f_client_cfg_default_cloud_sync_mask = DEFAULT_CLOUD_SYNC_FLAG;
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetDefaultCloudSyncFlag",
                        "#### Error #### unable to read CLIENT_DEFAULT_CLOUD_SYNC_MASK from the config file"));
        }
        else
        {
            is_client_config_read = TRUE;
            f_client_cfg_default_cloud_sync_mask = cloud_sync_flag;
        }
    }
#else
    f_client_cfg_default_cloud_sync_mask = cloud_sync_flag;
#endif /* FEATURE_OPEN_APP_SUPPORT */
    return f_client_cfg_default_cloud_sync_mask;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_IsRcuSwVersionVendorIdIgnored
 *  Description   : Function to read Bluetooth RCU version vendor Id ignored config
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : BOOLEAN default FALSE
 *
 ******************************************************************************/
BOOLEAN CLIENT_IsRcuSwVersionVendorIdIgnored(void)
{
    static bool is_client_config_read  = FALSE;
    BOOLEAN is_ignored = FALSE;

#ifdef FEATURE_OPEN_APP_SUPPORT
    if (is_client_config_read == FALSE)
    {
        SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
        if (OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
        {
            if(SYSTEMCONFIG_GetBooleanValue(file_handle,
                    "BLUETOOTH_RCU_CONFIGURATION",
                    "BLUETOOTH_RCU_SW_VERSION_IGNORE_VENDOR_ID",
                    &is_ignored)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                is_ignored = FALSE;
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_IsRcuSwVersionVendorIdIgnored",
                            "#### Error #### unable to read BLUETOOTH_RCU_SW_VERSION_IGNORE_VENDOR_ID from the config file"));
            }
        }
        is_client_config_read = TRUE;
        f_is_vendor_id_ignored = is_ignored;
    }
    else
    {
        is_ignored = f_is_vendor_id_ignored;
    }
#endif

    return is_ignored;
}

/*******************************************************************************
 *
 *  Function Name : Client_GetProvisiongUpdateFlag
 *  Description   : Function to read whether provisiong update is needed
 *
 *  Parameters    :
 *  Returns       : BOOLEAN
 *                  TRUE - if need to check for provisiong update
 *                  FALSE -No need to check for provisioning update
 *
 ******************************************************************************/
BOOLEAN Client_GetProvisiongUpdateFlag(void)
{
    static bool f_is_client_config_read  = FALSE;
    BOOLEAN check_prov_update = FALSE;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    if (f_is_client_config_read == FALSE)
    {
        if (OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
        {
            if(SYSTEMCONFIG_GetBooleanValue(file_handle,
                    "PROVISION_CONFIG",
                    "CLIENT_PROVISIONING_NEED_UPDATE",
                    &check_prov_update)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                check_prov_update = FALSE;
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Client_GetProvisiongUpdateFlag",
                            "#### Error #### unable to read PROVISION_CONFIG from the config file"));
            }
        }
        f_is_client_config_read = TRUE;
        f_client_check_prov_update = check_prov_update;
    }
    else
    {
        check_prov_update = f_client_check_prov_update;
    }
    return check_prov_update;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetDefaultPeriodicRebootConfig
 *  Description   : Returns default periodic reboot configurations defined in client.h else returns error
 *  Parameters    : Periodic reboot settings
 *  Returns       : STATUS default ERROR
 *
 ******************************************************************************/
STATUS CLIENT_GetDefaultPeriodicRebootSettings(_out_ PERIODIC_REBOOT_SETTINGS *settings)
{
    STATUS status = ERROR;

    if (settings != NULL)
    {
#ifdef CLIENT_DEFAULT_PERIODIC_REBOOT_SETTINGS
         {
              PERIODIC_REBOOT_SETTINGS default_settings = CLIENT_DEFAULT_PERIODIC_REBOOT_SETTINGS;

              settings->periodic_reboot_start_time= default_settings.periodic_reboot_start_time;
              settings->periodic_reboot_end_time= default_settings.periodic_reboot_end_time;
              settings->minimun_periodic_reboot_time= default_settings.minimun_periodic_reboot_time;
              settings->threshold_reboot_time= default_settings.threshold_reboot_time;
              settings->inactivity_period = default_settings.inactivity_period;

               status = OK;
         }
#endif /* CLIENT_DEFAULT_PERIODIC_REBOOT_SETTINGS */
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_IsFallbackTSScanEnabled
 *  Description   : Fallback TS scan feature triggers Auto scan when API manual tune fails during
 *                  box bootup.It uses Auto scan infrastructure to perform scan on subset of TP
 *                  which are defined as a set of range.
 *  Parameters    :
 *  Changes       :
 *  Returns       : TRUE if enabled else FALSE
 *
 ******************************************************************************/
BOOLEAN CLIENT_IsFallbackTSScanEnabled(void)
{
    BOOLEAN fallback_ts_scan = FALSE;

#ifdef CLIENT_FALLBACK_TS_SCAN_SUPPORTED
      fallback_ts_scan = CLIENT_FALLBACK_TS_SCAN_SUPPORTED;
#endif

    return fallback_ts_scan;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetFallbackTSScanIndexRange
 *  Description   : Fallback TS scan feature triggers Auto scan when API manual tune fails during
 *                  box bootup.It uses Auto scan infrastructure to perform scan on subset of TP
 *                  which are defined in client.h as a set of range.
 *  Parameters    : start_index and end_index defines subset of TP to perform auto scan
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS CLIENT_GetFallbackTSScanIndexRange(_out_ UBYTE *start_index, _out_ UBYTE *end_index)
{
    STATUS status = ERROR;

#ifdef CLIENT_FALLBACK_TS_SCAN_INDEX_RANGE
    FALLBACK_TS_SCAN_INDEX_RANGE index_range = CLIENT_FALLBACK_TS_SCAN_INDEX_RANGE;
    *start_index = index_range.start_index;
    *end_index = index_range.end_index;
    status = OK;
#endif

    return status;
}

STATUS CLIENT_GetModemConfigParam(_out_ MODEM_PARAMS *modem_param)
{
    STATUS status = ERROR;

#ifdef CLIENT_DEFAULT_MODEM_CONFIG
    MODEM_PARAMS  client_modem_param = CLIENT_DEFAULT_MODEM_CONFIG;

    if (modem_param != NULL)
    {
        *modem_param = client_modem_param;
        status = OK;
    }
#endif
    return status;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetCommercialIconInfo
 *  Description   : Function to read commerical icon info configs
 *
 *  Parameters    : CLIENT_COMMERCIAL_ICON_INFO - output
 *  Returns       : status
 *                  OK - Success in reading the config
 *                  ERROR -Failure in reading the config
 *
 ******************************************************************************/
STATUS CLIENT_GetCommercialIconInfo(_out_ CLIENT_COMMERCIAL_ICON_INFO *commercial_icon_cfg)
{
    STATUS status                     = ERROR;
#ifdef FEATURE_OPEN_APP_SUPPORT
    SYSTEMCONFIG_HANDLE file_handle   = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t            int_cfg_value = 0;
    uint32_t            str_cfg_len   = COMMERCIAL_ICON_MAX_RULE_FILE_URL_LENGTH;
    char                str_cfg_value[COMMERCIAL_ICON_MAX_RULE_FILE_URL_LENGTH];

    do
    {
        if (commercial_icon_cfg == NULL)
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetCommercialIconInfo",
                        "#### Error #### NULL param"));
            break;
        }

        if (OK != OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetCommercialIconInfo",
                        "#### Error #### Failed to open client config file"));
            break;
        }

        if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                "COMMERCIAL_ICON_INFO_CONFIG",
                "COMMERICAL_ICON_BAT_LINKAGE_TYPE",
                &int_cfg_value)
                != SYSTEMCONFIG_STATUS_OK)
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetCommercialIconInfo",
                        "#### Error #### unable to read COMMERICAL_ICON_BAT_LINKAGE_TYPE from the config file"));
            break;
        }
        commercial_icon_cfg->linkage_type = (UBYTE)int_cfg_value;

        int_cfg_value = 0;
        if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                "COMMERCIAL_ICON_INFO_CONFIG",
                "COMMERICAL_ICON_PERIODIC_REFRESH_INTERVAL",
                &int_cfg_value)
                != SYSTEMCONFIG_STATUS_OK)
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetCommercialIconInfo",
                        "#### Error #### unable to read COMMERICAL_ICON_PERIODIC_REFRESH_INTERVAL from the config file"));
            break;
        }
        commercial_icon_cfg->refresh_interval = (ULONG)int_cfg_value;

        int_cfg_value = 0;
        if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                "COMMERCIAL_ICON_INFO_CONFIG",
                "COMMERICAL_ICON_RETRY_INTERVAL",
                &int_cfg_value)
                != SYSTEMCONFIG_STATUS_OK)
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetCommercialIconInfo",
                        "#### Error #### unable to read ICON_RETRY_INTERVAL from the config file"));
            break;
        }
        commercial_icon_cfg->retry_interval= (USHORT)int_cfg_value;

        int_cfg_value = 0;
        if(SYSTEMCONFIG_GetIntegerValue(file_handle,
                "COMMERCIAL_ICON_INFO_CONFIG",
                "COMMERICAL_ICON_MAX_RETRY_COUNT",
                &int_cfg_value)
                != SYSTEMCONFIG_STATUS_OK)
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetCommercialIconInfo",
                        "#### Error #### unable to read MAX_RETRY_COUNT from the config file"));
            break;
        }
        commercial_icon_cfg->max_retry_count= (USHORT)int_cfg_value;

        memset_s(str_cfg_value , COMMERCIAL_ICON_MAX_RULE_FILE_URL_LENGTH, 0, COMMERCIAL_ICON_MAX_RULE_FILE_URL_LENGTH);
        if(SYSTEMCONFIG_GetStringValue(file_handle,
                                       "COMMERCIAL_ICON_INFO_CONFIG",
                                       "COMMERICAL_ICON_RULE_FILE_URL",
                                       &str_cfg_len,
                                       str_cfg_value) != SYSTEMCONFIG_STATUS_OK)
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetCommercialIconInfo","#### Error #### unable to read COMMERICAL_ICON_RULE_FILE_URL from the config file"));
            break;
        }
        strcpy_s((char*)commercial_icon_cfg->rule_file_url, (rsize_t)COMMERCIAL_ICON_MAX_RULE_FILE_URL_LENGTH, str_cfg_value);

        str_cfg_len = COMMERCIAL_ICON_MAX_ICON_FILE_PATH_LENGTH;
        memset_s(str_cfg_value , COMMERCIAL_ICON_MAX_RULE_FILE_URL_LENGTH, 0, COMMERCIAL_ICON_MAX_RULE_FILE_URL_LENGTH);
        if(SYSTEMCONFIG_GetStringValue(file_handle,
                                       "COMMERCIAL_ICON_INFO_CONFIG",
                                       "COMMERICAL_ICON_STORAGE_PATH",
                                       &str_cfg_len,
                                       str_cfg_value) != SYSTEMCONFIG_STATUS_OK)
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetCommercialIconInfo","#### Error #### unable to read COMMERICAL_ICON_STORAGE_PATH from the config file"));
            break;
        }
        strcpy_s((char*)commercial_icon_cfg->icon_file_path, (rsize_t)COMMERCIAL_ICON_MAX_ICON_FILE_PATH_LENGTH, str_cfg_value);

        str_cfg_len = COMMERCIAL_ICON_MAX_ICON_FILE_NAME_LENGTH;
        memset_s(str_cfg_value , COMMERCIAL_ICON_MAX_RULE_FILE_URL_LENGTH, 0, COMMERCIAL_ICON_MAX_RULE_FILE_URL_LENGTH);
        if(SYSTEMCONFIG_GetStringValue(file_handle,
                                       "COMMERCIAL_ICON_INFO_CONFIG",
                                       "COMMERICAL_ICON_FILE_NAME",
                                       &str_cfg_len,
                                       str_cfg_value) != SYSTEMCONFIG_STATUS_OK)
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_GetCommercialIconInfo","#### Error #### unable to read COMMERICAL_ICON_FILE_NAME from the config file"));
            break;
        }
        strcpy_s((char*)commercial_icon_cfg->icon_file_name, (rsize_t)COMMERCIAL_ICON_MAX_ICON_FILE_NAME_LENGTH, str_cfg_value);
        status = OK;

    } while (0);
#endif /*FEATURE_OPEN_APP_SUPPORT*/
    return status;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_IsTransientSignalLockStatusEnabled
 *  Description   : Function to read transient signal lock status enabled flag from Config Data
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : BOOLEAN default FALSE
 *
 ******************************************************************************/
BOOLEAN CLIENT_IsTransientSignalLockStatusEnabled(void)
{
    BOOLEAN is_enabled = FALSE;
#ifdef FEATURE_OPEN_APP_SUPPORT
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    static bool is_client_config_read = FALSE;

    if (is_client_config_read == FALSE)
    {
        if (OK == OpenClientcfgFile(CLIENT_CONFIG_FILE_NAME, &file_handle))
        {
            if(SYSTEMCONFIG_GetBooleanValue(file_handle,
                    "TRANSIENT_SIGNAL_LOCK_STATUS_CONFIG",
                    "TRANSIENT_SIGNAL_LOCK_STATUS_ENABLED",
                    &is_enabled)
                    != SYSTEMCONFIG_STATUS_OK)
            {
                is_enabled = FALSE;
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_IsTransientSignalLockStatusEnabled",
                            "#### Error #### unable to read TRANSIENT_SIGNAL_LOCK_STATUS_ENABLED from the config file"));
            }
            else
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CLIENT_IsTransientSignalLockStatusEnabled",
                            "Successfully read TRANSIENT_SIGNAL_LOCK_STATUS_ENABLED = %s", is_enabled ? "TRUE" : "FALSE"));
            }
        }
        else
        {
            CORE_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"CLIENT_IsTransientSignalLockStatusEnabled",
                        "#### Error #### Failed to open client config file"));
        }

        is_client_config_read = TRUE;
        f_is_transient_signal_lock_status_enabled = is_enabled;
    }
    else
    {
        is_enabled = f_is_transient_signal_lock_status_enabled;
    }
#endif /* FEATURE_OPEN_APP_SUPPORT */
    return is_enabled;
}

/*******************************************************************************
 *
 *  Function Name : CLIENT_GetTPListAppInfo
 *  Description   : Returns the Application Type and App ID client
 *                  configurations for the TPLIST PAIT application.
 *                  Populated from CLIENT_TPLIST_PAIT_APP_INFO macro
 *                  defined in client.h.
 *
 *  Parameters    : _out_ app_info - Pointer to TPLIST_PAIT_APP_INFO
 *                  to be populated with app_type and app_id.
 *  Changes       :
 *  Returns       : STATUS - OK on success, ERROR on failure
 *
 ******************************************************************************/
STATUS CLIENT_GetTPListAppInfo(_out_ TPLIST_PAIT_APP_INFO *app_info)
{
    STATUS status = ERROR;

#ifdef CLIENT_TPLIST_PAIT_APP_INFO
    if (app_info != NULL)
    {
        TPLIST_PAIT_APP_INFO client_app_info = CLIENT_TPLIST_PAIT_APP_INFO;
        *app_info = client_app_info;
        status = OK;
    }
#endif /* CLIENT_TPLIST_PAIT_APP_INFO */

    return status;
}

#ifdef ENABLE_HDMI_CEC_SUPPORT
/*******************************************************************************
 *
 *  Function Name : CLIENT_GetHdmiCecConfig
 *  Description   : Returns HDMI CEC configuration defaults from project
 *                  client config. Reads values from
 *                  CLIENT_HDMI_CEC_DEFAULT_CONFIG macro if defined and
 *                  copies them to cec_config output.
 *
 *  Parameters    : cec_config - _out_ pointer to HDMI_CEC_CONFIG structure
 *  Returns       : OK on success, ERROR if cec_config is NULL or the
 *                  CLIENT_HDMI_CEC_DEFAULT_CONFIG macro is not defined.
 *
 ******************************************************************************/
STATUS CLIENT_GetHdmiCecConfig(_out_ HDMI_CEC_CONFIG *cec_config)
{
    STATUS status = ERROR;
    if (cec_config != NULL)
    {
#ifdef CLIENT_HDMI_CEC_DEFAULT_CONFIG
        HDMI_CEC_CONFIG defaults = CLIENT_HDMI_CEC_DEFAULT_CONFIG;
        *cec_config = defaults;
        status = OK;
#endif /* CLIENT_HDMI_CEC_DEFAULT_CONFIG */
    }
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CLIENT_GetHdmiCecConfig",
        "status[%d]", status));
    return status;
}
#endif /* ENABLE_HDMI_CEC_SUPPORT */


/******************************************************************************
 *  Function Name : CLIENT_GetFPMonitorCAOSDExemptionList
 *  Description   : Get the FP monitor CA message number list that should stop
 *                  FP monitoring timers.
 *                  Ex:- CLIENT_FPMONITOR_CA_OSD_EXEMPTION_LIST
 *                       {1, 2, 4, 6, 11, 14, 25}
 *
 *  Parameters    : _out_ ULONG **ca_msg_num_list - pointer to array of CA msg numbers
 *                  _out_ UBYTE *list_size - size of the list (calculated using sizeof)
 *  Returns       : OK on success, ERROR if parameters NULL
******************************************************************************/
STATUS CLIENT_GetFPMonitorCAOSDExemptionList(_out_ ULONG **ca_msg_num_list,
    _out_ UBYTE *list_size)
{
    STATUS status = ERROR;

#ifdef CLIENT_FPMONITOR_CA_OSD_EXEMPTION_LIST
    /* Static array to hold CA message numbers */
    static const ULONG fp_ca_msg_nums[] = CLIENT_FPMONITOR_CA_OSD_EXEMPTION_LIST;

#else
    /* Default CA message numbers that should stop FP monitoring timers
       APP_CA_MSG_INSERT_CARD (1), APP_CA_MSG_CARD_INVALID (2),
       APP_CA_MSG_SERVICE_BLOCKED (4), APP_CA_MSG_CARD_NOT_AUTHORISED (6),
       APP_CA_MSG_SECURITY_PROBLEM (11), APP_CA_MSG_WRONG_VIEWING_CARD (14),
       APP_CA_MSG_WRONG_CARD_TYPE (25) */
    static const ULONG fp_ca_msg_nums[] = {1, 2, 4, 6, 11, 14, 25};
#endif

    if ((ca_msg_num_list != NULL) && (list_size != NULL))
    {
        *list_size = sizeof(fp_ca_msg_nums) / sizeof(fp_ca_msg_nums[0]);
        *ca_msg_num_list = (ULONG *)fp_ca_msg_nums;
        status = OK;
    }

    return status;
}
