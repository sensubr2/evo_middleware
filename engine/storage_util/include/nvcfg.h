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
*  Task/Module Name    :  NVRAM Module                                        *
*  File Name           :  nvcfg.h                                             *
*  Author              :  Kunal Kishor                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Nvram Defines                *
*                      :                                                      *
*                                                                             *
******************************************************************************/


#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT

#ifndef _NV_CFG_H_
#define _NV_CFG_H_

#if (!defined(FEATURE_ALL))
#include "nvcfg_project.h"
#endif


#if defined EPGE_TLV_VERSION || defined EPGE_NVRAM_VERSION
#error "EPGE_XXXX_VERSION should not be defined outside AppEngine"
#endif

#define EPGE_NVRAM_VERSION                              (110)

#ifndef EPGE_NVRAM_UPDATE_VERSION
#error "Please define EPGE_NVRAM_UPDATE_VERSION in nvcfg_project.h"
#endif

#if defined EPGE_MAX_SW_VERSION_SIZE
#error "EPGE_MAX_SW_VERSION_SIZE should not be defined outside AppEngine"
#endif

#define EPGE_MAX_SW_VERSION_SIZE                        (12)

/*      Autostandby       */
#ifndef EPGE_NV_MAX_AUTOSTANDBY_CONFIG
    #define EPGE_NV_MAX_AUTOSTANDBY_CONFIG               (0)
#endif


/*      Remote Booking      */
#ifndef EPGE_NV_MAX_REMOTE_BOOKING
    #define EPGE_NV_MAX_REMOTE_BOOKING                   (0)
#endif

#ifndef EPGE_NV_CALLER_ID_CONFIG
    #define EPGE_NV_CALLER_ID_CONFIG                     (0)
#endif

#ifndef EPGE_NV_PSB_CONFIG
    #define EPGE_NV_PSB_CONFIG                           (0)
#endif

#ifndef EPGE_NV_RETURNPATH_CONFIG
    #define EPGE_NV_RETURNPATH_CONFIG                    (0)
#endif

#ifndef EPGE_NV_USER_MONITORING_CONFIG
    #define EPGE_NV_USER_MONITORING_CONFIG               (0)
#endif

#ifndef EPGE_NV_NUM_HOME_TS_REF
    #define EPGE_NV_NUM_HOME_TS_REF                      (0)
#endif

/*****************************************************
   Maximum Pluggable Device info stored in NVRAM
******************************************************/
#ifndef EPGE_NV_MAX_STORAGE_DEVICE
    #define EPGE_NV_MAX_STORAGE_DEVICE                   (0)
#endif

#ifndef EPGE_NV_OVERRIDE_REGIONID_FROM_CARD
    #define EPGE_NV_OVERRIDE_REGIONID_FROM_CARD          (0)
#endif

#ifndef EPGE_NV_NUM_USER_PROFILE
    #define EPGE_NV_NUM_USER_PROFILE                     (0)
#endif

#ifndef EPGE_NV_HD_SETTINGS
    #define EPGE_NV_HD_SETTINGS                          (0)
#endif

#ifndef EPGE_NV_XTV_GENERAL_SETTINGS
    #define  EPGE_NV_XTV_GENERAL_SETTINGS                (0)
#endif

/****Scart Setting *********/

#ifndef EPGE_NV_SCART_SETTINGS
    #define  EPGE_NV_SCART_SETTINGS                      (0)
#endif

#ifndef EPGE_NV_IP_CONFIG
    #define  EPGE_NV_IP_CONFIG                           (0)
#endif

#ifndef EPGE_NV_PPC_CONFIG
    #define  EPGE_NV_PPC_CONFIG                          (0)
#endif

#ifndef EPGE_NV_EXTENDED_PURCHASE_BUFFER_SIZE
    #define EPGE_NV_EXTENDED_PURCHASE_BUFFER_SIZE        (1)
#endif

/*      BISS      */

#ifndef EPGE_NV_MAX_BISS_WORDS
    #define EPGE_NV_MAX_BISS_WORDS                       (0)
#endif

#ifndef EPGE_NV_MAX_BISS_WORD_LENGTH
    #define EPGE_NV_MAX_BISS_WORD_LENGTH                 (6)
#endif

#ifndef EPGE_NV_BISS_START_USER_INDEX
    #define EPGE_NV_BISS_START_USER_INDEX     (0)
#endif

#ifndef EPGE_NV_MAX_BISS_KEYS_PER_SERVICE
    #define EPGE_NV_MAX_BISS_KEYS_PER_SERVICE    (EPGE_NV_MAX_BISS_WORDS)
#endif

#ifndef EPGE_NV_MAX_EVENT_NAME_SIZE
    #define EPGE_NV_MAX_EVENT_NAME_SIZE                  (32)
#endif

#ifndef EPGE_NV_MAX_FAV_SERVICES
    #define EPGE_NV_MAX_FAV_SERVICES                     (0)
#endif

#ifndef EPGE_NV_MAX_BLOCKED_SERVICES
    #define EPGE_NV_MAX_BLOCKED_SERVICES                 (0)
#endif

#ifndef EPGE_NV_MAX_NUM_USERS
    #define EPGE_NV_MAX_NUM_USERS                        (1)
#endif

/* Max size of the favourite user name */
#ifndef EPGE_NV_MAX_USER_NAME
    #define EPGE_NV_MAX_USER_NAME                       (10)
#endif

/* Max size of the Cloud profile id */
#ifndef EPGE_NV_MAX_CLOUD_PROFILE_ID_SIZE
    #define EPGE_NV_MAX_CLOUD_PROFILE_ID_SIZE           (0)
#endif

/* Max size of AVATAR id size */
#ifndef EPGE_NV_MAX_AVATAR_ID
    #define EPGE_NV_MAX_AVATAR_ID                       (0)
#endif

/* Max size of AVATAR/Profile media file name size */
#ifndef EPGE_NV_MAX_AVATAR_FILE_NAME
    #define EPGE_NV_MAX_AVATAR_FILE_NAME                 (0)
#endif

#ifndef EPGE_NV_MAX_ENTRY_POINTS
    #define EPGE_NV_MAX_ENTRY_POINTS                     (0)
#endif

#ifndef EPGE_NV_MAX_SATELLITE_NAME
    #define EPGE_NV_MAX_SATELLITE_NAME                   (16)
#endif

#ifndef EPGE_NV_MAX_EPG_BUFFER_SIZE
    #define EPGE_NV_MAX_EPG_BUFFER_SIZE                  (0)
#endif

#ifndef EPGE_NV_MAX_USER_VIDEO_MODES
    #define EPGE_NV_MAX_USER_VIDEO_MODES                 (8)
#endif

#ifndef EPGE_NV_CALLER_ID_BUFFER_SIZE
    #define EPGE_NV_CALLER_ID_BUFFER_SIZE                (14)
#endif

#ifndef EPGE_NV_MAX_LNB_CONFIG
    #define EPGE_NV_MAX_LNB_CONFIG                       (0)
#endif

#ifndef EPGE_NV_MAX_NETWORK_CONFIG
    #define EPGE_NV_MAX_NETWORK_CONFIG                   (0)
#endif

#ifndef EPGE_NV_MAX_NETWORK_INFO
    #define EPGE_NV_MAX_NETWORK_INFO                     (0)
#endif

/*********Other Network Services ************/
#ifndef EPGE_NV_MAX_OTHER_NETWORK_SERVICES
    #define EPGE_NV_MAX_OTHER_NETWORK_SERVICES           (0)
#endif

#ifndef EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME
    #define EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME      (11)
#endif

#ifndef EPGE_NV_MAX_SKIPPED_SERVICES
    #define EPGE_NV_MAX_SKIPPED_SERVICES                 (0)
#endif

/************Booked Program ********************************/
#ifndef EPGE_NV_NUM_ALLOWED_BOOKINGS
    #define EPGE_NV_NUM_ALLOWED_BOOKINGS                 (0)
#endif

/*Below length indicate the maximum length for extra data filed of NVRAM_BOOKED_PROGRAM structure*/
/* Since extra data filed goes added instead of nvod_evt_ref so by default length will be 8 byte same as nvod_evt_ref field*/
#ifndef EPGE_NV_MAX_EXTRA_DATA_NVRAM_BOOKED_PROGRAM
    #define EPGE_NV_MAX_EXTRA_DATA_NVRAM_BOOKED_PROGRAM  (1)
#endif

/*In old memcfg.h, there were two seperate macros for number of PPV bookings in PVR and Zapper Boxes.
Now only one macro exists for defining number of allowed PPV bookings*/
#ifndef EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS
    #define EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS             (0)
#endif

/* Below configuration is used to configure the total number of subscription
 * history entries allowed to store in NVRAM for Group Assets */
#ifndef EPGE_NV_NUM_ALLOWED_SUBSCRIPTION_BOOKINGS
    #define EPGE_NV_NUM_ALLOWED_SUBSCRIPTION_BOOKINGS    (0)
#endif

/*Below defines can be overridden*/
#ifdef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
#ifndef EPGE_NV_NUM_BOOKED_PROGRAMS_IN_NVRAM
    #define EPGE_NV_NUM_BOOKED_PROGRAMS_IN_NVRAM         (EPGE_NV_NUM_ALLOWED_BOOKINGS)
#endif
#ifndef EPGE_NV_NUM_BOOKED_PROGRAMS_HISTORY
    #define EPGE_NV_NUM_BOOKED_PROGRAMS_HISTORY          (0)
#endif

#else
#ifndef EPGE_NV_NUM_BOOKED_PROGRAMS_HISTORY
    #define EPGE_NV_NUM_BOOKED_PROGRAMS_HISTORY          (EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS)
#endif
#ifndef EPGE_NV_NUM_BOOKED_PROGRAMS_IN_NVRAM
    #define EPGE_NV_NUM_BOOKED_PROGRAMS_IN_NVRAM         (0)
#endif
#endif

#ifndef EPGE_NV_NUM_DU_CFG
    #define EPGE_NV_NUM_DU_CFG                           (0)
#endif

#ifndef EPGE_NV_NUM_CARD_PPV_SLOT
    #define EPGE_NV_NUM_CARD_PPV_SLOT                    (0)
#endif

/*......Currency defines......*/
#ifndef EPGE_NV_NUM_CURRENCY_FORMAT
    #define EPGE_NV_NUM_CURRENCY_FORMAT                  (0)
#endif

#ifndef EPGE_NV_NUM_CARD_PPV_SLOT
    #define EPGE_NV_NUM_CARD_PPV_SLOT                    (0)
#endif

#ifndef EPGE_NV_MAX_DU_URI_SIZE
    #define EPGE_NV_MAX_DU_URI_SIZE                      (1)
#endif /* EPGE_NV_MAX_DU_URI_SIZE */

/*temp making it 0*/
#ifndef EPGE_NV_MAX_SECONDARY_PIN_CONTROL
    #define EPGE_NV_MAX_SECONDARY_PIN_CONTROL            (0)
#endif


/*****************************************************
The maximum server address length, port lenght and servers
******************************************************/
#ifndef EPGE_NV_MAX_SERVER_ADDRESS_LENGTH
    #define EPGE_NV_MAX_SERVER_ADDRESS_LENGTH          (128)  /* Length of the server address */
#endif

#ifndef EPGE_NV_MAX_PORT_NUM_LENGTH
    #define EPGE_NV_MAX_PORT_NUM_LENGTH                 (6)
#endif

#ifndef EPGE_NV_MAX_NUMBER_OF_OCT_SERVER_INFO
    #define EPGE_NV_MAX_NUMBER_OF_OCT_SERVER_INFO       (0)  /*Number of server information to be stored in NVRAM*/
#endif


/*********************************************************************************
Number of Screen Saver Settings fields stored in EPG NVRAM area.
This can be just either 0 or 1. Bye defualt set to 0.
***********************************************************************************/
#ifndef EPGE_NV_NUM_SCREENSAVER_SETTINGS
    #define EPGE_NV_NUM_SCREENSAVER_SETTINGS            (0)
#endif

/* If Storage Device Control is not defined by project then engine needs to define it to 0. */
#ifndef EPGE_NV_ENABLE_STORAGE_DEVICE_CONTROL
    #define EPGE_NV_ENABLE_STORAGE_DEVICE_CONTROL       (0)
#endif

/* If Front end type is not defined by project then engine needs to define it to 0. */
#ifndef EPGE_NV_ENABLE_FRONT_END_TYPE
    #define EPGE_NV_ENABLE_FRONT_END_TYPE               (0)
#endif

#ifndef EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_SERVICES
    #define EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_SERVICES     (0)
#endif

#ifndef EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_GENRES
    #define EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_GENRES       (0)
#endif

/*If defined should be One*/
#ifndef EPGE_NV_MAX_THEME
    #define EPGE_NV_MAX_THEME                            (0)
#endif

#ifndef EPGE_NV_MAX_AUDIO_PORTS
    #define EPGE_NV_MAX_AUDIO_PORTS                      (0)
#endif

#ifndef EPGE_NV_MAX_DOLBY_DIGITAL_SETTINGS
    #define EPGE_NV_MAX_DOLBY_DIGITAL_SETTINGS           (0)
#endif

#ifndef EPGE_NV_PIN_CONTROL_CONFIG
    #define EPGE_NV_PIN_CONTROL_CONFIG                   (0)
#endif

/*If defined should be One*/
#ifndef EPGE_NV_STORAGE_DEVICE_CONTROL_CONFIG
    #define EPGE_NV_STORAGE_DEVICE_CONTROL_CONFIG        (0)
#endif

#ifndef EPGE_NV_SATCR_CONFIG
    #define EPGE_NV_SATCR_CONFIG                         (0)
#endif

/* Number of passphrases for each table type */
#ifndef EPGE_NV_MAX_PASS_PHRASE_COUNT
    #define EPGE_NV_MAX_PASS_PHRASE_COUNT                (2)
#endif

    /* Number of bytes of the passphrases that are changeable */
#ifndef EPGE_NV_MAX_MODIFIABLE_PASS_PHRASE_BYTES
    #define EPGE_NV_MAX_MODIFIABLE_PASS_PHRASE_BYTES     (2)
#endif

#ifndef EPGE_NV_NUM_NIT_PASSPHRASE
    #define EPGE_NV_NUM_NIT_PASSPHRASE                   (0)
#endif

#ifndef EPGE_NV_BAT_NUM_PASSPHRASE
    #define EPGE_NV_BAT_NUM_PASSPHRASE                   (0)
#endif

#ifndef EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_SERVICES
    #define EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_SERVICES     (0)
#endif

#ifndef EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_GENRES
    #define EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_GENRES       (0)
#endif

#ifndef EPGE_NV_NUM_MEDIA_CONTROL
    #define EPGE_NV_NUM_MEDIA_CONTROL                    (0)
#endif

#ifndef EPGE_NV_MAX_EPG_SERVICE_LIST_INFO_COUNT
    #define EPGE_NV_MAX_EPG_SERVICE_LIST_INFO_COUNT      (0)
#endif

#ifndef EPGE_NV_MAX_PROFILE_CONFIG_BYTES
    #define EPGE_NV_MAX_PROFILE_CONFIG_BYTES             (16)
#endif

/* This will be used to add NVRAM structure for broadcaster defined service feature.
   If project wants to use this feature, this should be defined to (1) in
   memcfg_project.h */
#ifndef EPGE_NV_NUM_STARTUP_SERVICE
    #define EPGE_NV_NUM_STARTUP_SERVICE                  (0)
#endif

#ifndef EPGE_NV_NUM_STARTUP_SERVICE_EX
    #define EPGE_NV_NUM_STARTUP_SERVICE_EX               (0)
#endif

#ifndef EPGE_NV_ENABLE_SUBSCRIPTION_EXPIRY
    #define EPGE_NV_ENABLE_SUBSCRIPTION_EXPIRY           (0)
#endif

#ifndef EPGE_NV_NUM_GIRGIT_EMM_CFG
    #define EPGE_NV_NUM_GIRGIT_EMM_CFG                   (0)
#endif

#ifndef EPGE_NV_MAX_NUM_PROFILE_SERVICES
    #define EPGE_NV_MAX_NUM_PROFILE_SERVICES             (0)
#endif

#ifndef EPGE_NV_MAX_NUM_PROFILES_WITH_SERVICE_LIST
    #define EPGE_NV_MAX_NUM_PROFILES_WITH_SERVICE_LIST   (0)
#endif

#ifndef EPGE_NV_NUM_AUTO_FAV_CONFIG
    #define EPGE_NV_NUM_AUTO_FAV_CONFIG                    (0)
#endif

/* This macro defines the maximum number of wifi informations per access point.
   This macro is used to allocate the NVRAM space for NVRAM_WIFI_INFO.*/
#ifndef EPGE_NV_WIFI_INFO_COUNT
    #define EPGE_NV_WIFI_INFO_COUNT                        (0)
#endif

/* This macro defines the maximum number of Front end configuration*/
#ifndef EPGE_NV_FRONTEND_CONFIG_TYPE
    #define EPGE_NV_FRONTEND_CONFIG_TYPE                        (0)
#endif

/*If network connection path is not defined by project then engine needs to define it to 0. */
#ifndef EPGE_NV_MAX_NETWORK_CONNECTION_PATH
    #define EPGE_NV_MAX_NETWORK_CONNECTION_PATH  (0)
#endif
/*This is related to EPGE_NV_MAX_NETWORK_CONNECTION_PATH.
If EPGE_NV_MAX_NETWORK_CONNECTION_PATH is defined, projects to define EPGE_NV_MAX_PORT also */
#ifndef EPGE_NV_MAX_PORT
    #define EPGE_NV_MAX_PORT  (1)
#endif

/*
Maximum search string length of search strings that can be used to
store in NVRAM or SDRAM based on the client configuration
Again this macro will be used only if FEATURE_GLOBAL_SEARCH is used.
If this macro is defined, then the same value should be defined
for macro EPGE_MAX_SEARCH_STRING_LEN in memcfg_project.h.
*/
#ifndef EPGE_NV_MAX_SEARCH_STRING_LEN
    #define EPGE_NV_MAX_SEARCH_STRING_LEN    (64)
#endif

/*
Maximum search history string that can be stored in NVRAM or SDRAM based on the
client configuration i.e. BufferToGlobalSearchHistory()
Again this macro will be used only if FEATURE_GLOBAL_SEARCH is used.
If this macro is defined, then the same value should be defined
for macro EPGE_MAX_SEARCH_HISTORY_INFO in memcfg_project.h.
*/
#ifndef EPGE_NV_MAX_SEARCH_HISTORY_INFO
    #define EPGE_NV_MAX_SEARCH_HISTORY_INFO    (0)
#endif

/*
Maximum content Id string of Wish List that can be stored in NVRAM or
SDRAM based on the client configuration.
*/
#ifndef EPGE_NV_MAX_LOCATOR_URI_LENGTH
    #define EPGE_NV_MAX_LOCATOR_URI_LENGTH           (0)
#endif

/*
Maximum number of Wish List Items that can be stored in NVRAM or
SDRAM based on the client configuration.
*/
#ifndef EPGE_NV_MAX_WISH_LIST_SIZE
    #define EPGE_NV_MAX_WISH_LIST_SIZE                     (0)
#endif

#ifndef EPGE_NV_ENABLE_PREPAID_SERVICE_EXPIRY
    #define EPGE_NV_ENABLE_PREPAID_SERVICE_EXPIRY          (0)
#endif
#ifndef EPGE_NV_MAX_FRIENDLY_NAME_SIZE
    #define EPGE_NV_MAX_FRIENDLY_NAME_SIZE (32)
#endif

#ifndef EPGE_NV_MAX_WIFI_AP_SSID_SIZE
    #define EPGE_NV_MAX_WIFI_AP_SSID_SIZE (33U)
#endif

#ifndef EPGE_NV_MAX_WIFI_AP_PWD_SIZE
    #define EPGE_NV_MAX_WIFI_AP_PWD_SIZE (64U)
#endif

#ifndef EPGE_NV_BT_ADAPTER_DEVICE_ADDRESS_LENGTH
    #define EPGE_NV_BT_ADAPTER_DEVICE_ADDRESS_LENGTH       (20)
#endif

#ifndef EPGE_NV_NUM_UPNP_DEVICE_CFG
    #define EPGE_NV_NUM_UPNP_DEVICE_CFG                    (0)
#endif

/* This macro defines the num of records for Bluetooth adapter Device configuration in BT setup */
#ifndef EPGE_NV_NUM_BT_ADAPTER_DEVICE_CFG
    #define EPGE_NV_NUM_BT_ADAPTER_DEVICE_CFG              (0)
#endif

#ifndef EPGE_NV_NUM_DATA_CORRUPTION
    #define EPGE_NV_NUM_DATA_CORRUPTION                    (0)
#endif


#ifndef EPGE_NV_ENABLE_GENERAL_SETTINGS_EX
    #define EPGE_NV_ENABLE_GENERAL_SETTINGS_EX             (0)
#endif

#ifndef EPGE_NV_MAX_CUG_INFO_LENGTH
    #define EPGE_NV_MAX_CUG_INFO_LENGTH                     (0)
#endif

#ifndef EPGE_NV_MAX_CUG_INFO_COUNT
    #define EPGE_NV_MAX_CUG_INFO_COUNT                      (0)
#endif

/*
Maximum no of application server URL information that can be stored in to persistent storage.
This macro is used to allocate the NVRAM space of EPGE_MAX_SERVER_URL_LEN.
*/
#ifndef EPGE_NV_MAX_SERVER_URL_INFO_COUNT
    #define EPGE_NV_MAX_SERVER_URL_INFO_COUNT      			(0)
#endif

#ifndef EPGE_NV_MAX_QRCODE_URL_INFO_COUNT
    #define EPGE_NV_MAX_QRCODE_URL_INFO_COUNT               (0)
#endif

#ifndef EPGE_NV_NUM_CUSTOM_OSD_SETTINGS
    #define EPGE_NV_NUM_CUSTOM_OSD_SETTINGS                 (0)
#endif

#ifndef EPGE_NV_PLAYBACK_CONTROL_SETTINGS
    #define EPGE_NV_PLAYBACK_CONTROL_SETTINGS              (0)
#endif

/*
Maximum length of application server URL which can be stored into persistent storage.
This macro will be used only if EPGE_NV_MAX_APP_SERVER_INFO_COUNT greater than 0.
*/
#ifndef EPGE_MAX_SERVER_URL_LEN
    #define EPGE_MAX_SERVER_URL_LEN           (0)
#endif

#ifndef EPGE_MAX_QRCODE_URL_LEN
    #define EPGE_MAX_QRCODE_URL_LEN                 (1)
#endif

#ifndef EPGE_NV_NUM_APP_MENU_BLOCK_CONFIG
    #define EPGE_NV_NUM_APP_MENU_BLOCK_CONFIG   (0)
#endif

#ifndef EPGE_NV_MAX_DYNAMIC_BLOCK_MENU_ITEM_COUNT
    #define EPGE_NV_MAX_DYNAMIC_BLOCK_MENU_ITEM_COUNT   (0)
#endif

#ifndef EPGE_NV_ENABLE_ACTIVE_AV_OUTPUT_PORT
    #define EPGE_NV_ENABLE_ACTIVE_AV_OUTPUT_PORT   (0)
#endif

#ifndef EPGE_NV_LNB_CONNECTION_CONFIG
    #define EPGE_NV_LNB_CONNECTION_CONFIG    (0)
#endif

#ifndef EPGE_NV_EPG_ADS_CONFIG
    #define EPGE_NV_EPG_ADS_CONFIG    (0)
#endif

#ifndef EPGE_NV_MAX_CUSTOM_SERVICES
    #define EPGE_NV_MAX_CUSTOM_SERVICES (0)
#endif

#ifndef EPGE_NV_BOX_PURCHASE_MODE
    #define EPGE_NV_BOX_PURCHASE_MODE (0)
#endif

#ifndef EPGE_NV_ENABLE_ACCOUNT_BALANCE
    #define EPGE_NV_ENABLE_ACCOUNT_BALANCE  (0)
#endif

#ifndef EPGE_NV_ENABLE_ACCOUNT_BALANCE_EX
#define EPGE_NV_ENABLE_ACCOUNT_BALANCE_EX  (0)
#endif

#ifndef EPGE_NV_AB_BYTE0BIT0_SIZE
#define EPGE_NV_AB_BYTE0BIT0_SIZE (0)
#endif

#ifndef EPGE_NV_AB_BYTE0BIT1_SIZE
#define EPGE_NV_AB_BYTE0BIT1_SIZE (0)
#endif

#ifndef EPGE_NV_AB_BYTE0BIT2_SIZE
#define EPGE_NV_AB_BYTE0BIT2_SIZE (0)
#endif

#ifndef EPGE_NV_AB_BYTE0BIT3_SIZE
#define EPGE_NV_AB_BYTE0BIT3_SIZE (0)
#endif

#ifndef EPGE_NV_AB_BYTE0BIT4_SIZE
#define EPGE_NV_AB_BYTE0BIT4_SIZE (0)
#endif

#ifndef EPGE_NV_AB_BYTE0BIT5_SIZE
#define EPGE_NV_AB_BYTE0BIT5_SIZE (0)
#endif

#ifndef EPGE_NV_AB_BYTE0BIT6_SIZE
#define EPGE_NV_AB_BYTE0BIT6_SIZE (0)
#endif

#ifndef EPGE_NV_AB_BYTE0BIT7_SIZE
#define EPGE_NV_AB_BYTE0BIT7_SIZE (0)
#endif

#ifndef EPGE_NV_AB_BYTE1BIT0_SIZE
#define EPGE_NV_AB_BYTE1BIT0_SIZE (0)
#endif

#ifndef EPGE_NV_AB_BYTE1BIT1_SIZE
#define EPGE_NV_AB_BYTE1BIT1_SIZE (0)
#endif

#ifndef EPGE_NV_AB_BYTE1BIT2_SIZE
#define EPGE_NV_AB_BYTE1BIT2_SIZE (0)
#endif

#ifndef EPGE_NV_AB_BYTE1BIT3_SIZE
#define EPGE_NV_AB_BYTE1BIT3_SIZE (0)
#endif

#ifndef EPGE_NV_AB_BYTE1BIT4_SIZE
#define EPGE_NV_AB_BYTE1BIT4_SIZE (0)
#endif

#ifndef EPGE_NV_AB_BYTE1BIT5_SIZE
#define EPGE_NV_AB_BYTE1BIT5_SIZE (0)
#endif

#ifndef EPGE_NV_AB_BYTE1BIT6_SIZE
#define EPGE_NV_AB_BYTE1BIT6_SIZE (0)
#endif

#ifndef EPGE_NV_AB_BYTE1BIT7_SIZE
#define EPGE_NV_AB_BYTE1BIT7_SIZE (0)
#endif


#ifndef EPGE_NV_TOTAL_ACCOUNT_BALANCE_SIZE_IN_BYTES
#define EPGE_NV_TOTAL_ACCOUNT_BALANCE_SIZE_IN_BYTES (EPGE_NV_AB_BYTE0BIT0_SIZE+EPGE_NV_AB_BYTE0BIT1_SIZE + EPGE_NV_AB_BYTE0BIT2_SIZE+EPGE_NV_AB_BYTE0BIT3_SIZE+EPGE_NV_AB_BYTE0BIT4_SIZE+EPGE_NV_AB_BYTE0BIT5_SIZE+EPGE_NV_AB_BYTE0BIT6_SIZE+EPGE_NV_AB_BYTE0BIT7_SIZE+EPGE_NV_AB_BYTE1BIT0_SIZE+EPGE_NV_AB_BYTE1BIT1_SIZE+EPGE_NV_AB_BYTE1BIT2_SIZE+EPGE_NV_AB_BYTE1BIT3_SIZE+EPGE_NV_AB_BYTE1BIT4_SIZE+EPGE_NV_AB_BYTE1BIT5_SIZE+EPGE_NV_AB_BYTE1BIT6_SIZE+EPGE_NV_AB_BYTE1BIT7_SIZE)
#endif

#ifndef EPGE_NV_SD_OSD_SAFE_AREA
#define EPGE_NV_SD_OSD_SAFE_AREA    (0)
#endif

#ifndef EPGE_NV_ENABLE_PPV_CONFIGURATION
#define EPGE_NV_ENABLE_PPV_CONFIGURATION    (0)
#endif

#ifndef EPGE_NV_ENABLE_REMINDER_ATTRIBUTES
    #define EPGE_NV_ENABLE_REMINDER_ATTRIBUTES (0)
#endif

#ifndef EPGE_NV_NUM_TIME_BASED_BLOCK_CONFIG
    #define EPGE_NV_NUM_TIME_BASED_BLOCK_CONFIG                 (0)
#endif

#ifndef EPGE_NV_DYNAMIC_FONT_DOWNLOAD_CONFIG
    #define EPGE_NV_DYNAMIC_FONT_DOWNLOAD_CONFIG    (0)
#endif

#ifndef EPGE_NV_LNB_CONFIG_SIZE
    #define EPGE_NV_LNB_CONFIG_SIZE (1)
#endif

#ifndef EPGE_NV_MAX_PORT
    #define EPGE_NV_MAX_PORT        (0)
#endif

#ifndef EPGE_NV_MAX_NETWORK_CONNECTION_PATH
    #define EPGE_NV_MAX_NETWORK_CONNECTION_PATH         (0)
#endif

#ifndef EPGE_NV_MAX_CRITICAL_ERROR_MSG_SIZE
	#define EPGE_NV_MAX_CRITICAL_ERROR_MSG_SIZE				(256)
#endif

#ifndef EPGE_NV_MAX_CRITICAL_ERRORS
	#define EPGE_NV_MAX_CRITICAL_ERRORS						(0)
#endif

#ifndef EPGE_NV_MAX_UDN_SIZE
	#define EPGE_NV_MAX_UDN_SIZE                           (42)
#endif

#ifndef EPGE_NV_MAX_UUID_SIZE
    #define EPGE_NV_MAX_UUID_SIZE                       (42)
#endif

#ifndef EPGE_NV_NUM_MEDIASERVER_SETTINGS
	#define EPGE_NV_NUM_MEDIASERVER_SETTINGS            (0)
#endif

#ifndef EPGE_NV_MAX_WISH_LIST_EX_DATA_LENGTH
    #define EPGE_NV_MAX_WISH_LIST_EX_DATA_LENGTH            (0)
#endif

#ifndef EPGE_NV_MAX_WISH_LIST_EX_ITEMS
    #define EPGE_NV_MAX_WISH_LIST_EX_ITEMS             (0)
#endif

#ifndef EPGE_NV_MAX_EPG_PREF_LANG
    #define EPGE_NV_MAX_EPG_PREF_LANG             (0)
#endif

#ifndef EPGE_NV_MAX_DEFAULT_SERVICE
    #define EPGE_NV_MAX_DEFAULT_SERVICE          (0)
#endif

#ifndef EPGE_NV_NUM_STARTUP_SERV_ENABLE_STATUS
    #define EPGE_NV_NUM_STARTUP_SERV_ENABLE_STATUS  (0)
#endif

#ifndef EPGE_NV_MAX_DEFAULT_PBIT_DC_VIDEO_MODE
    #define EPGE_NV_MAX_DEFAULT_PBIT_DC_VIDEO_MODE  (0)
#endif

#ifndef EPGE_NV_NUM_PRIMETIME_SETTINGS
    #define EPGE_NV_NUM_PRIMETIME_SETTINGS (0)
#endif

#ifndef EPGE_NV_NUM_PIP_SETTINGS
    #define EPGE_NV_NUM_PIP_SETTINGS (0)
#endif

#ifndef EPGE_NV_INSTALLATION_MODE
    #define EPGE_NV_INSTALLATION_MODE (0)
#endif

#ifndef EPGE_NV_NUM_PARENTAL_SETTINGS
    #define EPGE_NV_NUM_PARENTAL_SETTINGS (0)
#endif

#ifndef EPGE_NV_EDID_CONFIG
       #define EPGE_NV_EDID_CONFIG        (0)
#endif

#ifndef EPGE_NV_BOOTUP_AD_CONFIG
	#define EPGE_NV_BOOTUP_AD_CONFIG (0)
#endif

#ifndef EPGE_NV_SATCR_EXTENDED_SETTINGS
    #define EPGE_NV_SATCR_EXTENDED_SETTINGS (0)
#endif

#ifndef EPGE_NV_NUM_RECOMMENDATION_SETTINGS
    #define EPGE_NV_NUM_RECOMMENDATION_SETTINGS (0)
#endif

#ifndef EPGE_NV_NUM_EULA_SETTINGS
    #define EPGE_NV_NUM_EULA_SETTINGS (0)
#endif

/* MOCA Bridging will be stored as part of this settings*/
#ifndef EPGE_NV_NUM_MOCA_SETTINGS
    #define EPGE_NV_NUM_MOCA_SETTINGS (0)
#endif

#ifndef EPGE_NV_NUM_NUANCE_SETTINGS
    #define EPGE_NV_NUM_NUANCE_SETTINGS (0)
#endif

#ifndef EPGE_NV_MAX_NUANCE_APPKEY_SIZE
    #define EPGE_NV_MAX_NUANCE_APPKEY_SIZE (0)
#endif

#ifndef EPGE_NV_MAX_NUANCE_APPID_SIZE
    #define EPGE_NV_MAX_NUANCE_APPID_SIZE (0)
#endif

#ifndef EPGE_NV_MAX_LOW_BALANCE_INFO
    #define EPGE_NV_MAX_LOW_BALANCE_INFO (0)
#endif

#ifndef EPGE_NV_ADULT_FILTERING_SETTINGS
    #define EPGE_NV_ADULT_FILTERING_SETTINGS (0)
#endif

#ifndef EPGE_NV_MAX_HOUSE_HOLD_INFO
    #define EPGE_NV_MAX_HOUSE_HOLD_INFO (0)
#endif

#ifndef EPGE_NV_MAX_DRM_DOMAIN_ID_LENGTH
    #define EPGE_NV_MAX_DRM_DOMAIN_ID_LENGTH (0)
#endif

#ifndef EPGE_NV_MAX_HOUSEHOLD_ID_LENGTH  /*house hold Identification max length*/
    #define EPGE_NV_MAX_HOUSEHOLD_ID_LENGTH (0)
#endif

#ifndef EPGE_NV_MAX_BLOCKED_SERVICE_CATEGORIES
    #define EPGE_NV_MAX_BLOCKED_SERVICE_CATEGORIES       (0)
#endif

#ifndef EPGE_NV_MAX_GENRE_INFO_LENGTH
    #define EPGE_NV_MAX_GENRE_INFO_LENGTH                   (0)
#endif

#ifndef EPGE_NV_MAX_IPC_SW_IMAGES
    #define EPGE_NV_MAX_IPC_SW_IMAGES              (0)
#endif

#ifndef EPGE_NV_NUM_WIFI_AP_SETTINGS
    #define EPGE_NV_NUM_WIFI_AP_SETTINGS              (0)
#endif

#ifndef EPGE_NV_LOCAL_PVR_INFO_SETTINGS
    #define EPGE_NV_LOCAL_PVR_INFO_SETTINGS              (0)
#endif

/*
Maximum size of PAM message that can be stored in NVRAM.
*/
#ifndef EPGE_NV_MAX_DAI_PAM_LENGTH
    #define EPGE_NV_MAX_DAI_PAM_LENGTH          (256)
#endif

#ifndef EPGE_NV_MAX_DAI_INFO
    #define EPGE_NV_MAX_DAI_INFO                (0)
#endif

#ifndef EPGE_NV_MAX_OAUTH_INFO
    #define EPGE_NV_MAX_OAUTH_INFO (0)
#endif

#ifndef EPGE_NV_MAX_OAUTH_CLIENT_ID_SIZE
    #define EPGE_NV_MAX_OAUTH_CLIENT_ID_SIZE (0)
#endif

/* Minimum of one byte required to keep the entry in NVRAM to define later if needed */
#ifndef EPGE_NV_MAX_OAUTH_ACCESS_TOKEN_SIZE
    #define EPGE_NV_MAX_OAUTH_ACCESS_TOKEN_SIZE (1)
#endif

#ifndef EPGE_NV_ODU_REPROGRAM_INFO
    #define EPGE_NV_ODU_REPROGRAM_INFO          (0)
#endif

#ifndef EPGE_NV_MAX_RTN_INFO
    #define EPGE_NV_MAX_RTN_INFO (0)
#endif

#ifndef EPGE_NV_MAX_RTN_SIZE
    #define EPGE_NV_MAX_RTN_SIZE (10)
#endif

#ifndef EPGE_NV_MAX_DCSS_LNB_INFO
    #define EPGE_NV_MAX_DCSS_LNB_INFO          (0)
#endif

#ifndef EPGE_NV_MAX_ON_SCREEN_LANG
    #define EPGE_NV_MAX_ON_SCREEN_LANG          (0)
#endif

#ifndef EPGE_NV_MAX_PERIODIC_REBOOT_INFO
    #define EPGE_NV_MAX_PERIODIC_REBOOT_INFO          (0)
#endif

#ifndef EPGE_NV_MAX_NOSIGNAL_DESC_DATA_INFO
    #define EPGE_NV_MAX_NOSIGNAL_DESC_DATA_INFO         (0)
#endif

#ifndef EPGE_NV_MAX_NOSIGNAL_DESC_DATA_LENGTH
    #define EPGE_NV_MAX_NOSIGNAL_DESC_DATA_LENGTH           (0)
#endif

#ifndef EPGE_NV_MAX_CS_PROFILE_INFO
    #define EPGE_NV_MAX_CS_PROFILE_INFO         (0)
#endif

#ifndef EPGE_NV_MAX_CS_APPLICABLE_PROFILES
    #define EPGE_NV_MAX_CS_APPLICABLE_PROFILES      (0)
#endif

#ifndef EPGE_NV_MAX_HDMI_CEC_SETTINGS
    #define EPGE_NV_MAX_HDMI_CEC_SETTINGS           (0)
#endif

#ifndef EPGE_NV_MAX_TRANSPONDER_LIST_UPDATE_VERSION_INFO
    #define EPGE_NV_MAX_TRANSPONDER_LIST_UPDATE_VERSION_INFO             (0)
#endif

#endif /* _NV_CFG_H_ */

#endif /* FEATURE_EPGE_NVRAM_TLV_FORMAT */


