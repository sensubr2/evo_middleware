/*******************************************************************************
*           Copyright (c) 2012       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
******************************************************************************/
/*! \file nvram_tlv.c
*  \brief Interface to deal with Application NVRAM
*
*  \author Kunal Kishor
*
*******************************************************************************/

/* System includes */
#include <string.h>

/* Core includes */
#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "apitype.h"
#include "api_cmm.h"
#include "api_ffs.h"
#include "apinvram.h"
#include "api_ffs.h"
#include "apigui.h"
#include "apicagen.h"
#include "apiinit.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apimodem.h"
#include "apicaprv.h"
#include "apidld.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apidlddg.h"
#include "apicontext.h"

/*Nvram Includes*/
#include "nvcfg.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "locator.h"
#include "storage_api.h"
#include "storage_debug.h"
#include "client_cfg.h"
#include "nvram.h"
#include "storage_config.h"
#include "custommap.h"
#include "nvmap.h"
#include "nvram.h"
#include "nvutil.h"
#include "nvreset.h"
#include "nvrecover.h"

/*TLV mapper Include*/
#include "tlvmap.h"

#ifdef ENABLE_SAFEC_LIB_SUPPORT
/* safec library */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif /* ENABLE_SAFEC_LIB_SUPPORT */

#define NVRAM_GENERAL_SETTINGS_SZ                         ((NVRAM_BYTE*2)  +\
                                                          (NVRAM_SHORT*3) +\
                                                          (NVRAM_BYTE*3)  +\
                                                          (NVRAM_BYTE*3)  +\
                                                          (NVRAM_SHORT*2) +\
                                                          (NVRAM_BYTE*3)  +\
                                                          (NVRAM_SHORT*1) +\
                                                          (NVRAM_BYTE*4)  +\
                                                          (NVRAM_SHORT*1) +\
                                                          (NVRAM_BYTE*6)  +\
                                                          (NVRAM_SHORT*1) +\
                                                          (NVRAM_BYTE*NVRAM_NUM_SPARE_BYTES))

#define NVRAM_FAVORITE_CHANNEL_SZ                         ((NVRAM_BYTE) + \
                                                           (NVRAM_BYTE)  + \
                                                           (NVRAM_SHORT))

#define FAVOURITE_LIST_SZ                                ((NVRAM_FAVORITE_CHANNEL_SZ)  \
                                                          * (EPGE_NV_MAX_FAV_SERVICES))

#define NVRAM_USER_SZ                                    ((NVRAM_BYTE) +        \
                                                         ((NVRAM_BYTE)*(EPGE_NV_MAX_USER_NAME)) +  \
                                                         ((NVRAM_BYTE)*(EPGE_NV_MAX_CLOUD_PROFILE_ID_SIZE)) +  \
                                                         ((NVRAM_BYTE)*(EPGE_NV_MAX_AVATAR_FILE_NAME)) +  \
                                                         ((NVRAM_BYTE)*(EPGE_NV_MAX_AVATAR_ID)))

#define NVRAM_ACTIVE_USER_SZ                              ((NVRAM_BYTE) +\
                                                          (NVRAM_SHORT))

#define NVRAM_XTV_GENERAL_SETTINGS_SZ                    ((NVRAM_BYTE)   +\
                                                          (NVRAM_LONG*4) +\
                                                          (NVRAM_SHORT)  +\
                                                          (NVRAM_LONG)   +\
                                                          (NVRAM_BYTE))

#define NVRAM_DOLBY_DIGITAL_SETTINGS_SZ                   (NVRAM_BYTE * 4)

#define NVRAM_LAST_TUNED_CHANNEL_SZ                      ((NVRAM_BYTE) + \
                                                          (NVRAM_SHORT * 2))

#define NVRAM_CURRENCY_FORMAT_SZ                         ((NVRAM_BYTE*4) +  \
                                                          ((NVRAM_BYTE)*(NVRAM_MAX_SYMBOL_CHARS)) +  \
                                                          ((NVRAM_BYTE)*(NVRAM_MAX_SYMBOL_CHARS)))

#define NVRAM_BOOKED_PROGRAM_SZ                         ((NVRAM_BYTE)   \
                                                        + (NVRAM_SHORT) \
                                                        + (NVRAM_DVB_EVENT_REF_SZ*1) \
                                                        + (NVRAM_SHORT)   \
                                                        + (NVRAM_BYTE*2)  \
                                                        + (NVRAM_SHORT*2) \
                                                        + (NVRAM_LONG)    \
                                                        + (NVRAM_SHORT)   \
                                                        + (NVRAM_BYTE*2)  \
                                                        + (NVRAM_LONG)    \
                                                        + (NVRAM_SHORT)   \
                                                        + (NVRAM_BYTE)    \
                                                        + (NVRAM_BYTE * EPGE_NV_MAX_EXTRA_DATA_NVRAM_BOOKED_PROGRAM)   \
                                                        + (NVRAM_BYTE * EPGE_NV_MAX_EVENT_NAME_SIZE))

#define NVRAM_BLOCKED_CHANNEL_SZ                        ((NVRAM_BYTE)  \
                                                         + (NVRAM_SHORT))

#define NVRAM_BLOCKED_SERVICE_CATEGORY_SZ               ((NVRAM_BYTE)  \
                                                         + (NVRAM_BYTE*EPGE_NV_MAX_GENRE_INFO_LENGTH) \
                                                         + NVRAM_BYTE*3)

#define BLOCKED_LIST_SZ                                 ((EPGE_NV_MAX_BLOCKED_SERVICES) \
                                                         * (NVRAM_BLOCKED_CHANNEL_SZ))

#define BLOCKED_SERVICE_CATEGORY_LIST_SZ                 ((EPGE_NV_MAX_BLOCKED_SERVICE_CATEGORIES) \
                                                         * (NVRAM_BLOCKED_SERVICE_CATEGORY_SZ))

#define NVRAM_EPG_BUFFER_SZ                             ((NVRAM_BYTE)  \
                                                         + (NVRAM_BYTE))

#define NVRAM_FRONT_END_TYPE_SZ                         ((NVRAM_BYTE) \
                                                        + (NVRAM_LONG))

#define NVRAM_USER_PROFILE_SZ                            ((NVRAM_BYTE * 1) \
                                                        + (NVRAM_BYTE * EPGE_NV_MAX_PROFILE_CONFIG_BYTES))

#define NVRAM_PSB_SETTINGS_SZ                           ((NVRAM_BYTE) \
                                                        + (NVRAM_BYTE) \
                                                        +(NVRAM_LONG*4))

#define NVRAM_PASSPHRASE_SZ                             ((NVRAM_BYTE)\
                                                        + (NVRAM_BYTE * EPGE_NV_MAX_MODIFIABLE_PASS_PHRASE_BYTES))

#define NVRAM_AUTO_FAV_SUPPRESED_SERVICE_SZ             ((NVRAM_BYTE)  \
                                                         + (NVRAM_SHORT*3))

#define NVRAM_AUTO_FAV_SVC_SUPPRESSION_LIST_SZ          ((NVRAM_AUTO_FAV_SUPPRESED_SERVICE_SZ) \
                                                         * (EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_SERVICES))

#define NVRAM_AUTO_FAV_GENRE_SUPPRESSION_LIST_SZ         ((NVRAM_BYTE)  \
                                                         + (NVRAM_BYTE) \
                                                         + ((NVRAM_BYTE) * EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_GENRES))

#define NVRAM_REGION_INFO_SZ                              ((NVRAM_BYTE)  \
                                                          + (NVRAM_BYTE)  \
                                                          + (NVRAM_BYTE * 3))

#define NVRAM_DU_CFG_SZ                                 ((NVRAM_BYTE)\
                                                         +(NVRAM_LONG*3) \
                                                         +(NVRAM_BYTE*2) \
                                                         +(NVRAM_LONG*4) \
                                                         +(NVRAM_BYTE)   \
                                                         +(NVRAM_BYTE*10) \
                                                         +(NVRAM_DU_CFG_REF_SZ))

#define NVRAM_CALLER_ID_SETTINGS_SZ                    ((NVRAM_BYTE)      \
                                                        +(NVRAM_BYTE)       \
                                                        +(NVRAM_BYTE*EPGE_NV_CALLER_ID_BUFFER_SIZE))

#define NVRAM_DU_DIAGNOSTICS_SZ                         ((NVRAM_BYTE)\
                                                         +(NVRAM_LONG)\
                                                         +(NVRAM_BYTE*2)\
                                                         +(NVRAM_LONG*2)\
                                                         +(NVRAM_BYTE)\
                                                         +(NVRAM_DU_CFG_REF_SZ))

#define NVRAM_HOME_TS_REF_SZ                           ((NVRAM_BYTE)         \
                                                        + (NVRAM_SHORT  \
                                                        + NVRAM_SHORT))

#define NVRAM_CARD_SLOT_PPVDATA_SZ                     ((NVRAM_BYTE)      \
                                                       +(NVRAM_LONG*2)    \
                                                       +(NVRAM_BYTE*3))

#define NVRAM_USER_MONITORING_SZ                       ((NVRAM_BYTE)   \
                                                        +(NVRAM_BYTE)  \
                                                        +(NVRAM_SHORT) \
                                                        +(NVRAM_SHORT))

#define NVRAM_PIN_CONTROL_SZ                           ((NVRAM_BYTE)  \
                                                        +(NVRAM_BYTE*2))

#define NVRAM_SCREENSAVER_SETTINGS_SZ                  ((NVRAM_BYTE) \
                                                        +(NVRAM_BYTE*3))

#define NVRAM_STORAGE_DEVICE_SZ                        ((NVRAM_BYTE) \
                                                         + (NVRAM_LONG * 3))

#define NVRAM_STORAGE_DEVICE_LIST_SZ                  ((NVRAM_STORAGE_DEVICE_SZ) * (EPGE_NV_MAX_STORAGE_DEVICE))


#define NVRAM_THEME_INFO_SZ                            ((NVRAM_BYTE) \
                                                        + (NVRAM_LONG) \
                                                        + (NVRAM_BYTE * 3))

#define NVRAM_OCT_SERVER_INFO_SZ                       ((NVRAM_BYTE) \
                                                        + (NVRAM_BYTE * 2) \
                                                        + (NVRAM_BYTE * EPGE_NV_MAX_SERVER_ADDRESS_LENGTH) \
                                                        + (NVRAM_BYTE * EPGE_NV_MAX_PORT_NUM_LENGTH))

#define NVRAM_STORAGE_DEVICE_CONTROL_SZ                 ((NVRAM_BYTE) * 4)

#define NVRAM_RETURNPATH_CONFIG_SZ                      (NVRAM_BYTE   \
                                                         + NVRAM_BYTE \
                                                         + NVRAM_SHORT)

#define NVRAM_ENTRY_POINT_SZ                             ((NVRAM_BYTE)     \
                                                          +(NVRAM_BYTE)    \
                                                          +(NVRAM_LONG*2)  \
                                                          +(NVRAM_SHORT)   \
                                                          +(NVRAM_BYTE*4)\
                                                          +(NVRAM_BYTE*EPGE_NV_MAX_SATELLITE_NAME))

#define NVRAM_URI_REF_SZ                                 (NVRAM_BYTE *(EPGE_NV_MAX_DU_URI_SIZE))

#define NVRAM_GIRGIT_EMM_SZ                              ((NVRAM_BYTE)\
                                                         +(NVRAM_LONG*3)\
                                                         +(NVRAM_BYTE*4) \
                                                         +(NVRAM_LONG) \
                                                         +(NVRAM_BYTE) \
                                                         +(NVRAM_LONG*3) \
                                                         +(NVRAM_SHORT) \
                                                         +(NVRAM_LONG*2)\
                                                         +(NVRAM_BYTE)\
                                                         +(NVRAM_DU_CFG_REF_SZ))

#define NVRAM_OTHER_NETWORK_SERVICE_INFO_SZ            ((NVRAM_BYTE*2)                  \
                                                        + (NVRAM_EPG_DELIVERY_DESC_SZ)   \
                                                        + (NVRAM_DVB_SERVICE_REF_SZ)     \
                                                        + (NVRAM_BYTE)                   \
                                                        + (NVRAM_BYTE)                   \
                                                        + ((NVRAM_BYTE)*(EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME)))

#define OTHER_NW_SERV_LIST_SZ                         ((EPGE_NV_MAX_OTHER_NETWORK_SERVICES) \
                                                       * (NVRAM_OTHER_NETWORK_SERVICE_INFO_SZ))

#define NVRAM_LNB_CONFIG_SZ                             ((NVRAM_BYTE *4)  \
                                                        +(NVRAM_SHORT*4)+(NVRAM_BYTE * EPGE_NV_LNB_CONFIG_SIZE))

#define NVRAM_NETWORK_CONFIG_SZ                         ((NVRAM_BYTE)   \
                                                        +(NVRAM_BYTE)   \
                                                        +(NVRAM_LONG*2) \
                                                        +(NVRAM_SHORT)  \
                                                        +(NVRAM_BYTE*4) \
                                                        +(NVRAM_SHORT))

#define NVRAM_NETWORK_INFO_SZ                           ((NVRAM_BYTE)    \
                                                        +(NVRAM_SHORT*2) \
                                                        +(NVRAM_LONG))

#define NVRAM_SCART_SETTINGS_SZ                            (NVRAM_BYTE*5)

#define NVRAM_HD_SETTINGS_SZ                           ((NVRAM_SHORT * 2)  \
                                                       +(NVRAM_BYTE * 5)   \
                                                       +(NVRAM_BYTE * EPGE_NV_MAX_USER_VIDEO_MODES))

#define NVRAM_SATCR_CONFIG_SZ                          ((NVRAM_BYTE*1)   \
                                                        +(NVRAM_SHORT) \
                                                        +(NVRAM_BYTE * MAX_USERBAND)  \
                                                        +(NVRAM_SHORT * MAX_USERBAND) \
                                                        +(NVRAM_LONG * MAX_USERBAND))

#define NVRAM_AUDIO_CONTROL_SZ                         (NVRAM_BYTE * 2)

#define NVRAM_IPCONFIG_CONTROL_SZ                      ((NVRAM_BYTE * 3) \
                                                        + (NVRAM_BYTE * MAX_IP_ADDR_LEN * 5)\
                                                        +(NVRAM_BYTE * 1))

#define NVRAM_AUTO_STANDBY_SETTINGS_SZ                 ((NVRAM_BYTE)      \
                                                        + (NVRAM_BYTE)    \
                                                        +(NVRAM_SHORT*3)  \
                                                        +(NVRAM_BYTE))


#define NVRAM_BISS_CONFIG_SZ                           ((NVRAM_BYTE) \
                                                       + (NVRAM_SHORT * 3) \
                                                       +(NVRAM_BYTE) \
                                                       + (NVRAM_BYTE * EPGE_NV_MAX_BISS_WORD_LENGTH))

#define NVRAM_BISS_CONFIG_LIST_SZ                     ((NVRAM_BISS_CONFIG_SZ) * (EPGE_NV_MAX_BISS_WORDS))

#define NVRAM_REMOTE_BOOKING_SZ                        ((NVRAM_BYTE) \
                                                         + ((NVRAM_LONG + NVRAM_SHORT) ))

#define REMOTE_BOOKING_LIST_SZ                        ((NVRAM_REMOTE_BOOKING_SZ) \
                                                        * (EPGE_NV_MAX_REMOTE_BOOKING))

#define NVRAM_BOOKED_PROGRAM_HISTORY_SZ                 ((NVRAM_BYTE)     \
                                                         + (NVRAM_LONG)   \
                                                         + (NVRAM_BYTE)   \
                                                         + (NVRAM_BYTE)   \
                                                         + (NVRAM_LONG)   \
                                                         + (NVRAM_SHORT)) \
                                                         + ((NVRAM_BYTE)*(EPGE_NV_MAX_EVENT_NAME_SIZE)) \
                                                         + ((NVRAM_BYTE)*(EPGE_NV_EXTENDED_PURCHASE_BUFFER_SIZE))

#define NVRAM_PPCCONFIG_PARAMS_SZ                       ((NVRAM_BYTE )      \
                                                         + (NVRAM_BYTE )    \
                                                         + (PPC_DURATION)   \
                                                         + (PPC_DURATION)   \
                                                         + (PPC_DURATION)   \
                                                         + (PPC_DURATION)   \
                                                         + (PPC_DURATION)   \
                                                         + (PPC_DURATION))

#define NVRAM_SECONDARY_PIN_CONTROL_SZ                  ((NVRAM_BYTE)   \
                                                        +(NVRAM_BYTE)   \
                                                        +(NVRAM_BYTE*4))\
                                                        +(NVRAM_BYTE*NVRAM_MAX_PIN_LENGTH)


#define NVRAM_MEDIA_CONTROL_SZ                         ((NVRAM_BYTE ) \
                                                        +(NVRAM_BYTE  \
                                                        + NVRAM_SHORT \
                                                        + NVRAM_LONG))

#define NVRAM_STARTUP_SERVICE_SZ                       (NVRAM_BYTE    \
                                                        + NVRAM_SHORT)

#define NVRAM_STARTUP_SERVICE_EX_SZ                    (NVRAM_BYTE    \
                                                        + NVRAM_BYTE)

#define NVRAM_EPG_SERVICE_LIST_INFO_SZ                 ((NVRAM_BYTE)  \
                                                        +(NVRAM_BYTE) \
                                                        +(NVRAM_LONG))

#define NVRAM_GLOBAL_SEARCH_HISTORY_INFO_SZ            ((NVRAM_BYTE)  +       \
                                                        ((NVRAM_LONG) * 16) + \
                                                        ((NVRAM_SHORT) * 3) + \
                                                        ((NVRAM_BYTE) * 10) + \
                                                        ((NVRAM_BYTE) * 3) + \
                                                        ((NVRAM_BYTE) * 3) + \
                                                        ((NVRAM_BYTE) * 3) + \
                                                        ((NVRAM_BYTE) * EPGE_NV_MAX_SEARCH_STRING_LEN) + \
                                                        ((NVRAM_BYTE) * EPGE_NV_MAX_SEARCH_STRING_LEN) + \
                                                        ((NVRAM_BYTE) * EPGE_NV_MAX_SEARCH_STRING_LEN) + \
                                                        ((NVRAM_BYTE) * NVRAM_NUM_SPARE_BYTES_GLOBAL_SEARCH_HISTORY))


#define NVRAM_SUBSCRIPTION_EXPIRATION_INFO_SZ           (NVRAM_BYTE + NVRAM_BYTE + NVRAM_SHORT \
                                                         + NVRAM_BYTE + NVRAM_SHORT + NVRAM_SHORT \
                                                         + NVRAM_SHORT + NVRAM_SHORT)

#define NVRAM_PREPAID_SERVICE_EXPIRATION_SZ     (NVRAM_BYTE + NVRAM_LONG \
                                                        + NVRAM_BYTE + NVRAM_BYTE + NVRAM_BYTE)

#define NVRAM_WISHLIST_ITEM_SZ                      ((NVRAM_BYTE)  +     \
                                                        ((NVRAM_BYTE) * EPGE_NV_MAX_LOCATOR_URI_LENGTH))

#define NVRAM_WISHLIST_SZ                           ((EPGE_NV_MAX_WISH_LIST_SIZE) \
                                                         * (NVRAM_WISHLIST_ITEM_SZ))

#define NVRAM_PROFILE_SERVICE_LIST_SZ                   ((NVRAM_BYTE*2) + \
                                                        ((NVRAM_SHORT) * (EPGE_NV_MAX_NUM_PROFILE_SERVICES)))

#define NVRAM_WIFI_INFO_SZ                                  ((NVRAM_BYTE)  +       \
                                                            ((NVRAM_BYTE) * NV_WIFI_ENCRYPTION_KEY_MAX_LEN) + \
                                                            ((NVRAM_BYTE) * NV_WIFI_AP_NAME_MAX_LEN) + \
                                                            ((NVRAM_BYTE) * NV_WIFI_AP_MAC_ADDR_MAX_LEN) + \
                                                            ((NVRAM_BYTE) * 3))

#define NVRAM_WIFI_AP_PARAMS_SZ                             ((NVRAM_BYTE)  +       \
                                                            ((NVRAM_BYTE)*2) +       \
                                                            ((NVRAM_BYTE) * EPGE_NV_MAX_WIFI_AP_SSID_SIZE) + \
                                                            ((NVRAM_BYTE) * EPGE_NV_MAX_WIFI_AP_PWD_SIZE))

#define NVRAM_AUTOFAV_CONFIG_SZ                 ((NVRAM_BYTE*3)+    \
                                                 (NVRAM_SHORT)+     \
                                                 (NVRAM_LONG*2)+    \
                                                 (NVRAM_SHORT +(NVRAM_BYTE*3))+    \
                                                 (NVRAM_BYTE+(NVRAM_BYTE*EPGE_NV_MAX_AUTO_FAV_WEEKS))+\
                                                 (NVRAM_BYTE+(NVRAM_BYTE*EPGE_NV_MAX_AUTOFAV_SUPP_SERVICE_TYPES)))

#define NVRAM_DATA_CORRUPTION_SZ  (NVRAM_BYTE + NVRAM_SHORT * 2)

#define NVRAM_UPNP_DEVICE_SETTINGS_SZ (NVRAM_BYTE + NVRAM_LONG + (NVRAM_BYTE*EPGE_NV_MAX_FRIENDLY_NAME_SIZE))

#define NVRAM_BT_ADAPTER_DEVICE_SETTINGS_SZ (NVRAM_BYTE + NVRAM_BYTE + (NVRAM_BYTE*EPGE_NV_BT_ADAPTER_DEVICE_ADDRESS_LENGTH)  + (NVRAM_BYTE*EPGE_NV_MAX_FRIENDLY_NAME_SIZE))

#define NVRAM_GENERAL_SETTINGS_EX_SZ            (NVRAM_BYTE * 14)

#define NVRAM_CUG_EPG_INFO_SZ                   (NVRAM_BYTE  + (NVRAM_BYTE * EPGE_NV_MAX_CUG_INFO_LENGTH))

#define NVRAM_SERVER_URL_INFO_SZ                ((NVRAM_BYTE)  +       \
                                                (NVRAM_BYTE ) + \
                                                (NVRAM_BYTE ) + \
                                                (NVRAM_SHORT) + \
                                                (NVRAM_BYTE * EPGE_MAX_SERVER_URL_LEN))

#define NVRAM_QRCODE_URL_INFO_SZ                ((NVRAM_BYTE)  +       \
                                                 (NVRAM_BYTE * EPGE_MAX_QRCODE_URL_LEN))


#define NVRAM_FRONTEND_CONFIG_SZ                ( NVRAM_BYTE*4 )

#define NVRAM_INSTALLED_MODE_SZ                              ((NVRAM_BYTE) +\
                                                          (NVRAM_SHORT))

#define NVRAM_NETWORK_CONNECTION_PATH_SZ                (NVRAM_BYTE + (NVRAM_BYTE*EPGE_NV_MAX_PORT))

#define NVRAM_CUSTOM_OSD_SETTINGS_SZ            (NVRAM_BYTE + (NVRAM_BYTE * 3))

#define NVRAM_APP_MENU_BLOCK_CONFIG_SZ         ((NVRAM_BYTE*3)+(NVRAM_LONG*SAFE_ARRAY_SIZE(EPGE_NV_MAX_DYNAMIC_BLOCK_MENU_ITEM_COUNT)))

#define NVRAM_ACTIVE_VIDEO_OUTPUT_PORT_SZ       (NVRAM_BYTE + NVRAM_SHORT)
#define NVRAM_PLAYBACK_CONTROL_SZ                  ((NVRAM_BYTE) \
                                                                             +(NVRAM_SHORT) \
                                                                             +(NVRAM_SHORT))

#define NVRAM_SYSTEM_SETTINGS_SZ                 ((NVRAM_BYTE * 3) +   \
                                                 ((NVRAM_BYTE * 3) * 6) +  \
                                                 (NVRAM_BYTE * 5))

#define NVRAM_EPG_PREF_LANG_SETTINGS_SZ                 ((NVRAM_BYTE) + (NVRAM_BYTE * 3))

#define NVRAM_LNB_CONNECTION_CONFIG_SZ           (NVRAM_BYTE * 3)

#define NVRAM_EPG_ADS_CONFIG_SZ                         (NVRAM_BYTE * 2)

#define NVRAM_CUSTOM_SERVICE_SZ (NVRAM_BYTE * 3) + (NVRAM_SHORT)

#define NVRAM_BOX_PURCHASE_MODE_SZ (NVRAM_BYTE * 2)

#define NVRAM_ACCOUNT_BALANCE_INFO_SZ   ((NVRAM_BYTE) + (NVRAM_LONG * 7))

#define NVRAM_LOW_BALANCE_INFO_SZ (NVRAM_BYTE * 3)+NVRAM_LONG

#define NVRAM_ACCOUNT_BALANCE_INFO_SZ_EX   ((NVRAM_BYTE) +  \
                                          (NVRAM_BYTE*EPGE_NV_TOTAL_ACCOUNT_BALANCE_SIZE_IN_BYTES))

#define NVRAM_UNIFIED_CONTENT_IDENTIFIER_SZ      ((NVRAM_BYTE)      \
                                                      +(NVRAM_BYTE*EPGE_NV_MAX_LOCATOR_URI_LENGTH))

#define NVRAM_SD_OSD_SAFE_AREA_SZ                   (NVRAM_BYTE + (NVRAM_SHORT * 4))

#define NVRAM_REMINDER_ATTRIBUTES_SZ    ((NVRAM_BYTE * 2) + (NVRAM_LONG))

#define NVRAM_TIME_BASED_BLOCK_CONFIG_SZ        ((NVRAM_BYTE*5) +  (NVRAM_LONG*2))

#define NVRAM_PPV_CONFIGURATION_SZ    ((NVRAM_BYTE) + \
                                        (NVRAM_SHORT))

#define NVRAM_SKIPPED_CHANNEL_SZ    ((NVRAM_BYTE) + (NVRAM_BYTE) + (NVRAM_SHORT))

#define NVRAM_DFONT_DOWNLOAD_CONFIG_SZ  (NVRAM_BYTE * 2)

#define SKIPPED_LIST_SZ    ((NVRAM_SKIPPED_CHANNEL_SZ) * (EPGE_NV_MAX_SKIPPED_SERVICES))

#define NVRAM_CRITICAL_ERROR_SZ (NVRAM_BYTE + NVRAM_BYTE + (NVRAM_BYTE*EPGE_NV_MAX_CRITICAL_ERROR_MSG_SIZE))

#define NVRAM_MEDIASERVER_SETTINGS_SZ (NVRAM_BYTE + NVRAM_BYTE + (NVRAM_BYTE*EPGE_NV_MAX_UDN_SIZE) + (NVRAM_BYTE*EPGE_NV_MAX_FRIENDLY_NAME_SIZE) \
                                       + (NVRAM_BYTE*EPGE_NV_MAX_UUID_SIZE))

#define NVRAM_WISH_LIST_EX_ITEM_SZ                   ((NVRAM_BYTE)   +     \
                                                        (NVRAM_BYTE)   +     \
                                                        ((NVRAM_BYTE) * EPGE_NV_MAX_WISH_LIST_EX_DATA_LENGTH))

#define NVRAM_WISH_LIST_EX_SZ                       ((EPGE_NV_MAX_WISH_LIST_EX_ITEMS) \
                                                        * (NVRAM_WISH_LIST_EX_ITEM_SZ))

#define NVRAM_STARTUP_SERVICE_REF_SZ                (NVRAM_BYTE + (NVRAM_SHORT * 3))

#define NVRAM_STARTUP_SERVICE_ENABLE_STATUS_SZ           (NVRAM_BYTE  + NVRAM_BYTE)

#define NVRAM_DEFAULT_PBIT_DC_VIDEO_MODE_SZ     (NVRAM_BYTE + NVRAM_BYTE)

#define NVRAM_PRIMETIME_SETTINGS_SZ             (NVRAM_BYTE * 2)

#define NVRAM_EDID_CONFIG_SZ                             (NVRAM_BYTE * 2)

#define NVRAM_BOOTUP_AD_CONFIG_SZ                             (NVRAM_BYTE * 2)

#define NVRAM_PIP_SETTINGS_SZ             (NVRAM_BYTE * 2)

#define NVRAM_PARENTAL_SETTINGS_SZ       (NVRAM_BYTE + NVRAM_BYTE)

#define NVRAM_SATCR_EXTENDED_SETTINGS_SZ     (NVRAM_BYTE + NVRAM_BYTE)

#define NVRAM_RECOMMENDATION_SETTINGS_SZ        (NVRAM_BYTE * 2)

/* EULA - End User License Agreement */
#define NVRAM_EULA_SETTINGS_SZ        (NVRAM_BYTE * 2)

#define NVRAM_MOCA_SETTINGS_SZ        (NVRAM_BYTE * 3)

#define NV_ADULT_FILTERING_SETTINGS_SZ (NVRAM_BYTE * 2)

#define NVRAM_NUANCE_SETTINGS_SZ (NVRAM_BYTE + (NVRAM_BYTE*EPGE_NV_MAX_NUANCE_APPID_SIZE) + (NVRAM_BYTE*EPGE_NV_MAX_NUANCE_APPKEY_SIZE))

#define NVRAM_HOUSE_HOLD_INFO_SZ (NVRAM_BYTE + NVRAM_BYTE + (NVRAM_BYTE*EPGE_NV_MAX_DRM_DOMAIN_ID_LENGTH) + (NVRAM_BYTE * EPGE_NV_MAX_HOUSEHOLD_ID_LENGTH))

#define NVRAM_IPC_SW_IMAGE_INFO_SZ          ((NVRAM_BYTE*6) + (NVRAM_SHORT))

#define NVRAM_IPC_SW_IMAGE_INFO_LIST_SZ     ((EPGE_NV_MAX_IPC_SW_IMAGES)*(NVRAM_IPC_SW_IMAGE_INFO_SZ))

#define NVRAM_LOCAL_PVR_INFO_SZ             (NVRAM_BYTE + NVRAM_BYTE)

#define NVRAM_DAI_INFO_SZ             (NVRAM_BYTE + \
                                       + NVRAM_LONG \
                                       + NVRAM_SHORT \
                                       + (NVRAM_BYTE*EPGE_NV_MAX_DAI_PAM_LENGTH))

#define NVRAM_OAUTH_INFO_SZ (NVRAM_BYTE + NVRAM_LONG + \
                                        (NVRAM_BYTE * EPGE_NV_MAX_OAUTH_CLIENT_ID_SIZE) + \
                                        (NVRAM_BYTE * EPGE_NV_MAX_OAUTH_ACCESS_TOKEN_SIZE))

#define NVRAM_ODU_REPROGRAM_INFO_SZ     ((NVRAM_BYTE) + (NVRAM_BYTE*3))

#define NVRAM_RTN_INFO_SZ               (NVRAM_BYTE + (NVRAM_BYTE * EPGE_NV_MAX_RTN_SIZE))

#define NVRAM_DCSS_LNB_INFO_SZ (NVRAM_BYTE + NVRAM_BYTE + NVRAM_SHORT)

#define NVRAM_ON_SCREEN_LANG_SZ (NVRAM_BYTE + NVRAM_BYTE)

#define NVRAM_PERIODIC_REBOOT_INFO_SZ (NVRAM_BYTE + NVRAM_BYTE + NVRAM_BYTE + NVRAM_BYTE + NVRAM_BYTE +  NVRAM_SHORT + NVRAM_LONG)

#define NVRAM_NOSIGNAL_DESC_DATA_SZ     (NVRAM_BYTE + \
                                         NVRAM_BYTE + \
                                         (NVRAM_BYTE * EPGE_NV_MAX_NOSIGNAL_DESC_DATA_LENGTH))

#define NVRAM_CHANNEL_SEGMENTATION_INFO_SZ (NVRAM_BYTE + \
                                            NVRAM_BYTE + \
                                            NVRAM_SHORT + \
                                            (NVRAM_BYTE * EPGE_NV_MAX_CS_APPLICABLE_PROFILES))

/* checksum + cec_enable + cec_one_touch_play_enable */
#define NVRAM_HDMI_CEC_SETTINGS_SZ   (NVRAM_BYTE * 3)

/* checksum + pait_version + app_major_version + app_minor_version + parse_status + last_updated_time */
#define NVRAM_PAIT_TRANSPONDER_LIST_VERSION_INFO_SZ ((NVRAM_BYTE * 5) + NVRAM_LONG)

#define MAX_TABLES              NELEMENTS(f_nv_desc)

#ifndef FEATURE_DISABLE_TLV_SIGNATURE_SUPPORT
/* This macro returns TRUE if nvram tlv version is less than TLV_SIGNATURE_VERSION */
#define IS_LEGACY_TLV_HDR(tlv_version)   (tlv_version <= TLV_SIGNATURE_VERSION) ? TRUE : FALSE

/* this macro defines the offset for setting wrong INUSE bit for nvram header info data */
#define HEADER_INFO_INUSE_CHECKSUM_OFFSET         14

/* This macro checks whether TLV signature is present or not in the passed buffer */
#define IS_TLV_LAYOUT(data,offset,size,is_tlv_layout)           {ScanForTlvSignature(data, &offset, size); \
                                                                 *is_tlv_layout = (offset < size) ? TRUE : FALSE;}
#else
#define HEADER_INFO_INUSE_CHECKSUM_OFFSET         12
#endif

#ifdef FEATURE_LNB_TYPE_MIGRATION_UNIVERSAL_TO_SUPERLNB
#define BYTE_UPPER_NIBBLE (0xF0)
#define BYTE_LOWER_NIBBLE (0x0F)
#endif /* FEATURE_LNB_TYPE_MIGRATION_UNIVERSAL_TO_SUPERLNB */

NV_ITEM_DESC f_nv_desc[] =
{
    {E_NV_HEADER_INFO,                  NVRAM_HEADER_INFO_SZ,            1,
                                        2, {EPGE_MAX_SW_VERSION_SIZE, EPGE_MAX_SW_VERSION_SIZE, 0}},
    {E_NV_GENERAL_SETTINGS,             NVRAM_GENERAL_SETTINGS_SZ,       1},

    {E_NV_ACTIVE_USER,                  NVRAM_ACTIVE_USER_SZ,            1},

    {E_NV_XTV_GENERAL_SETTINGS,         NVRAM_XTV_GENERAL_SETTINGS_SZ,   EPGE_NV_XTV_GENERAL_SETTINGS},

    {E_NV_DOLBY_DIGITAL_SETTINGS,       NVRAM_DOLBY_DIGITAL_SETTINGS_SZ, EPGE_NV_MAX_DOLBY_DIGITAL_SETTINGS},

    {E_NV_LAST_TUNED_CHANNEL,           NVRAM_LAST_TUNED_CHANNEL_SZ,     1},

    {E_NV_ENTRY_POINT,                  NVRAM_ENTRY_POINT_SZ,            EPGE_NV_MAX_ENTRY_POINTS,
                                        1, {EPGE_NV_MAX_SATELLITE_NAME, 0}},
    {E_NV_BLOCKED_CHANNEL,              NVRAM_BLOCKED_CHANNEL_SZ,        EPGE_NV_MAX_BLOCKED_SERVICES},

    {E_NV_FAVORITE_CHANNEL,             NVRAM_FAVORITE_CHANNEL_SZ,       EPGE_NV_MAX_FAV_SERVICES},

    {E_NV_USER,                         NVRAM_USER_SZ,                   EPGE_NV_MAX_NUM_USERS,
                                        4, {EPGE_NV_MAX_USER_NAME, EPGE_NV_MAX_CLOUD_PROFILE_ID_SIZE, EPGE_NV_MAX_AVATAR_FILE_NAME, EPGE_NV_MAX_AVATAR_ID, 0}},
     /* Number of records for booked program is equal to EPGE_NV_NUM_BOOKED_PROGRAMS_IN_NVRAM + EPGE_NV_NUM_ALLOWED_SUBSCRIPTION_BOOKINGS
            if the project has subscription history, else Number of records is equal to EPGE_NV_NUM_BOOKED_PROGRAMS_IN_NVRAM*/
    {E_NV_BOOKED_PROGRAM,               NVRAM_BOOKED_PROGRAM_SZ,         TOTAL_BOOKED_PROGRAMS_IN_NVRAM,
                                        2, { EPGE_NV_MAX_EVENT_NAME_SIZE,EPGE_NV_MAX_EXTRA_DATA_NVRAM_BOOKED_PROGRAM, 0}},

    {E_NV_CURRENCY_FORMAT,              NVRAM_CURRENCY_FORMAT_SZ,        EPGE_NV_NUM_CURRENCY_FORMAT,
                                        2 , {NVRAM_MAX_SYMBOL_CHARS , NVRAM_MAX_SYMBOL_CHARS, 0}},
    {E_NV_EPG_BUFFER,                   NVRAM_EPG_BUFFER_SZ,             EPGE_NV_MAX_EPG_BUFFER_SIZE},

    {E_NV_LNB_CONFIG,                   NVRAM_LNB_CONFIG_SZ,             EPGE_NV_MAX_LNB_CONFIG},

    {E_NV_NETWORK_CONFIG,               NVRAM_NETWORK_CONFIG_SZ,         EPGE_NV_MAX_NETWORK_CONFIG},

    {E_NV_NETWORK_INFO,                 NVRAM_NETWORK_INFO_SZ,           EPGE_NV_MAX_NETWORK_INFO},

    {E_NV_OTHER_NETWORK_SERVICE_INFO,   NVRAM_OTHER_NETWORK_SERVICE_INFO_SZ, EPGE_NV_MAX_OTHER_NETWORK_SERVICES,
                                        1, {EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME, 0}},

    {E_NV_SCART_SETTINGS,               NVRAM_SCART_SETTINGS_SZ,         EPGE_NV_SCART_SETTINGS},

    {E_NV_HD_SETTINGS,                  NVRAM_HD_SETTINGS_SZ,            EPGE_NV_HD_SETTINGS ,
                                        1, {EPGE_NV_MAX_USER_VIDEO_MODES, 0}},
    {E_NV_SATCR_CONFIG,                 NVRAM_SATCR_CONFIG_SZ,           EPGE_NV_SATCR_CONFIG},

    {E_NV_AUDIO_CONTROL,                NVRAM_AUDIO_CONTROL_SZ,          EPGE_NV_MAX_AUDIO_PORTS},

    {E_NV_IPCONFIG_CONTROL,             NVRAM_IPCONFIG_CONTROL_SZ,       EPGE_NV_IP_CONFIG},

    {E_NV_AUTO_STANDBY_SETTINGS,        NVRAM_AUTO_STANDBY_SETTINGS_SZ,  EPGE_NV_MAX_AUTOSTANDBY_CONFIG},

    {E_NV_REMOTE_BOOKING,               NVRAM_REMOTE_BOOKING_SZ,         EPGE_NV_MAX_REMOTE_BOOKING},

    {E_NV_PPCCONFIG_PARAMS,             NVRAM_PPCCONFIG_PARAMS_SZ,       EPGE_NV_PPC_CONFIG},
    /* Number of records for booked program History is equal to (EPGE_NV_NUM_BOOKED_PROGRAMS_HISTORY + EPGE_NV_NUM_ALLOWED_SUBSCRIPTION_BOOKINGS
                if the project has subscription history, else Number of records is equal to (EPGE_NV_NUM_BOOKED_PROGRAMS_HISTORY*/
    {E_NV_BOOKED_PROGRAM_HISTORY,       NVRAM_BOOKED_PROGRAM_HISTORY_SZ, TOTAL_BOOKED_PROGRAMS_HISTORY,
                                        2, {EPGE_NV_MAX_EVENT_NAME_SIZE,EPGE_NV_EXTENDED_PURCHASE_BUFFER_SIZE, 0}},

    {E_NV_BISS_CONFIG,                  NVRAM_BISS_CONFIG_SZ,            EPGE_NV_MAX_BISS_WORDS,
                                        1, {EPGE_NV_MAX_BISS_WORD_LENGTH, 0}},
    {E_NV_DU_CFG,                       NVRAM_DU_CFG_SZ,                 EPGE_NV_NUM_DU_CFG,
                                        1, {NVRAM_DU_CFG_REF_SZ, 0}},
    {E_NV_CALLER_ID,                    NVRAM_CALLER_ID_SETTINGS_SZ,     EPGE_NV_CALLER_ID_CONFIG,
                                        1, {EPGE_NV_CALLER_ID_BUFFER_SIZE, 0}},
    {E_NV_DU_DIAGNOSTICS,               NVRAM_DU_DIAGNOSTICS_SZ,         EPGE_NV_NUM_DU_CFG,
                                        1, {NVRAM_DU_CFG_REF_SZ, 0}},
    /* Number of records for PPV Card slots is equal to (EPGE_NV_NUM_CARD_PPV_SLOT + EPGE_NV_NUM_ALLOWED_SUBSCRIPTION_BOOKINGS
           if the project supports subscription history, else Number of records is equal to EPGE_NV_NUM_CARD_PPV_SLOT*/
    {E_NV_CARD_SLOT_PPVDATA,            NVRAM_CARD_SLOT_PPVDATA_SZ,      (EPGE_NV_NUM_CARD_PPV_SLOT +
                                        EPGE_NV_NUM_ALLOWED_SUBSCRIPTION_BOOKINGS)},
    {E_NV_USER_MONITORING,              NVRAM_USER_MONITORING_SZ,        EPGE_NV_USER_MONITORING_CONFIG},

    {E_NV_HOME_TS_REF,                  NVRAM_HOME_TS_REF_SZ,            EPGE_NV_NUM_HOME_TS_REF},

    {E_NV_PIN_CONTROL,                  NVRAM_PIN_CONTROL_SZ,            EPGE_NV_PIN_CONTROL_CONFIG},

    {E_NV_SECONDARY_PIN_CONTROL,        NVRAM_SECONDARY_PIN_CONTROL_SZ,  EPGE_NV_MAX_SECONDARY_PIN_CONTROL,
                                        1, {NVRAM_MAX_PIN_LENGTH, 0}},
    {E_NV_OCT_SERVER_INFO,              NVRAM_OCT_SERVER_INFO_SZ,        EPGE_NV_MAX_NUMBER_OF_OCT_SERVER_INFO,
                                        2, {EPGE_NV_MAX_SERVER_ADDRESS_LENGTH ,EPGE_NV_MAX_PORT_NUM_LENGTH, 0}},
    {E_NV_STORAGE_DEVICE_INFO,          NVRAM_STORAGE_DEVICE_SZ,         EPGE_NV_MAX_STORAGE_DEVICE},

    {E_NV_THEME_INFO,                   NVRAM_THEME_INFO_SZ,             EPGE_NV_MAX_THEME},

    {E_NV_SCREENSAVER_SETTINGS,         NVRAM_SCREENSAVER_SETTINGS_SZ,   EPGE_NV_NUM_SCREENSAVER_SETTINGS},

    {E_NV_STORAGE_DEVICE_CONTROL,       NVRAM_STORAGE_DEVICE_CONTROL_SZ, EPGE_NV_STORAGE_DEVICE_CONTROL_CONFIG},

    {E_NV_FRONT_END_TYPE,               NVRAM_FRONT_END_TYPE_SZ,         EPGE_NV_ENABLE_FRONT_END_TYPE},

    {E_NV_PSB_SETTINGS,                 NVRAM_PSB_SETTINGS_SZ,           EPGE_NV_PSB_CONFIG},

    {E_NV_NIT_PASSPHRASE,               NVRAM_PASSPHRASE_SZ,             EPGE_NV_NUM_NIT_PASSPHRASE,
                                        1, {EPGE_NV_MAX_MODIFIABLE_PASS_PHRASE_BYTES, 0}},
    {E_NV_BAT_PASSPHRASE,               NVRAM_PASSPHRASE_SZ,             EPGE_NV_BAT_NUM_PASSPHRASE,
                                        1, {EPGE_NV_MAX_MODIFIABLE_PASS_PHRASE_BYTES, 0}},
    {E_NV_AUTOFAV_SUPPRESSED_SVCS,      NVRAM_AUTO_FAV_SUPPRESED_SERVICE_SZ, EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_SERVICES},

    {E_NV_AUTOFAV_SUPPRESSED_GENRES,    NVRAM_AUTO_FAV_GENRE_SUPPRESSION_LIST_SZ, EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_GENRES},

    {E_NV_RETURNPATH_CONFIG,            NVRAM_RETURNPATH_CONFIG_SZ,      EPGE_NV_RETURNPATH_CONFIG},

    {E_NV_REGION_INFO,                  NVRAM_REGION_INFO_SZ,            EPGE_NV_OVERRIDE_REGIONID_FROM_CARD},

    {E_NV_USER_PROFILE,                 NVRAM_USER_PROFILE_SZ,           EPGE_NV_NUM_USER_PROFILE},

    {E_NV_STARTUP_SERVICE,              NVRAM_STARTUP_SERVICE_SZ,        EPGE_NV_NUM_STARTUP_SERVICE},

    {E_NV_MEDIA_CONTROL,                NVRAM_MEDIA_CONTROL_SZ,          EPGE_NV_NUM_MEDIA_CONTROL},

    {E_NV_EPG_SRV_LIST_INFO,            NVRAM_EPG_SERVICE_LIST_INFO_SZ , EPGE_NV_MAX_EPG_SERVICE_LIST_INFO_COUNT},

    { E_NV_GLOBAL_SEARCH_HISTORY,       NVRAM_GLOBAL_SEARCH_HISTORY_INFO_SZ, EPGE_NV_MAX_SEARCH_HISTORY_INFO,
                                        3, {EPGE_NV_MAX_SEARCH_STRING_LEN, EPGE_NV_MAX_SEARCH_STRING_LEN,
                                        EPGE_NV_MAX_SEARCH_STRING_LEN, 0}},

    {E_NV_SUBSCRIPTION_EXPIRATION_INFO, NVRAM_SUBSCRIPTION_EXPIRATION_INFO_SZ, EPGE_NV_ENABLE_SUBSCRIPTION_EXPIRY},

    {E_NV_GIRGIT_EMM_CFG,               NVRAM_GIRGIT_EMM_SZ,             EPGE_NV_NUM_GIRGIT_EMM_CFG,
                                        1, {NVRAM_DU_CFG_REF_SZ, 0}},

    {E_NV_PROFILE_SERVICE_LIST,         NVRAM_PROFILE_SERVICE_LIST_SZ,   EPGE_NV_MAX_NUM_PROFILES_WITH_SERVICE_LIST},

    {E_NV_AUTOFAV_CONFIG,               NVRAM_AUTOFAV_CONFIG_SZ,         EPGE_NV_NUM_AUTO_FAV_CONFIG,
                                        2, {EPGE_NV_MAX_AUTO_FAV_WEEKS,  EPGE_NV_MAX_AUTOFAV_SUPP_SERVICE_TYPES}},
    {E_NV_UPNP_DEVICE_SETTINGS, NVRAM_UPNP_DEVICE_SETTINGS_SZ, EPGE_NV_NUM_UPNP_DEVICE_CFG,
                                        1, {(NVRAM_BYTE*EPGE_NV_MAX_FRIENDLY_NAME_SIZE)}},
    {E_NV_WIFI_INFORMATION,             NVRAM_WIFI_INFO_SZ,              EPGE_NV_WIFI_INFO_COUNT},

    {E_NV_DATA_CORRUPTION,              NVRAM_DATA_CORRUPTION_SZ,        EPGE_NV_NUM_DATA_CORRUPTION},

    {E_NV_PREPAID_SERVICE_EXPIRATION_INFO, NVRAM_PREPAID_SERVICE_EXPIRATION_SZ, EPGE_NV_ENABLE_PREPAID_SERVICE_EXPIRY},

    {E_NV_WISH_LIST,                    NVRAM_WISHLIST_ITEM_SZ,             EPGE_NV_MAX_WISH_LIST_SIZE,
                                        1, {EPGE_NV_MAX_LOCATOR_URI_LENGTH, 0}},
    {E_NV_GENERAL_SETTINGS_EX,          NVRAM_GENERAL_SETTINGS_EX_SZ,   EPGE_NV_ENABLE_GENERAL_SETTINGS_EX},

    {E_NV_CUG_EPG_INFO,                 NVRAM_CUG_EPG_INFO_SZ,          EPGE_NV_MAX_CUG_INFO_COUNT,
                                        1, {EPGE_NV_MAX_CUG_INFO_LENGTH, 0}},
     {E_NV_SERVER_URL_INFO,             NVRAM_SERVER_URL_INFO_SZ,        EPGE_NV_MAX_SERVER_URL_INFO_COUNT,
                                        1, {EPGE_MAX_SERVER_URL_LEN, 0}},
    {E_NV_FRONTEND_CONFIGURATION,       NVRAM_FRONTEND_CONFIG_SZ,              EPGE_NV_FRONTEND_CONFIG_TYPE},

    {E_NV_CUSTOM_OSD_SETTINGS,          NVRAM_CUSTOM_OSD_SETTINGS_SZ,   EPGE_NV_NUM_CUSTOM_OSD_SETTINGS},

    {E_NV_APP_MENU_BLOCK_CONFIG,        NVRAM_APP_MENU_BLOCK_CONFIG_SZ, EPGE_NV_NUM_APP_MENU_BLOCK_CONFIG,
                                        1, {SAFE_ARRAY_SIZE(EPGE_NV_MAX_DYNAMIC_BLOCK_MENU_ITEM_COUNT), 0}},
    {E_NV_ACTIVE_VIDEO_OUTPUT_PORT,     NVRAM_ACTIVE_VIDEO_OUTPUT_PORT_SZ, EPGE_NV_ENABLE_ACTIVE_AV_OUTPUT_PORT},

    {E_NV_PLAYBACK_CONTROL,             NVRAM_PLAYBACK_CONTROL_SZ,          EPGE_NV_PLAYBACK_CONTROL_SETTINGS},

    {E_NV_SYSTEM_SETTINGS,              NVRAM_SYSTEM_SETTINGS_SZ,       1 /* Enable by default */},

    {E_NV_LNB_CONNECTION_CONFIG,        NVRAM_LNB_CONNECTION_CONFIG_SZ, EPGE_NV_LNB_CONNECTION_CONFIG},

    {E_NV_EPG_ADS_CONFIG,               NVRAM_EPG_ADS_CONFIG_SZ,    EPGE_NV_EPG_ADS_CONFIG},

    {E_NV_ACCOUNT_BALANCE_INFO,         NVRAM_ACCOUNT_BALANCE_INFO_SZ, EPGE_NV_ENABLE_ACCOUNT_BALANCE},
    /* Number of records for UNIFIED_CONTENT_IDENTIFIER is equal to (EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS + EPGE_NV_NUM_ALLOWED_SUBSCRIPTION_BOOKINGS
           if the project supports subscription history, else Number of records is equal to 0*/
    {E_NV_UNIFIED_CONTENT_IDENTIFIER,   NVRAM_UNIFIED_CONTENT_IDENTIFIER_SZ, TOTAL_CONTENT_IDENTIFIER,
                                        1, {EPGE_NV_MAX_LOCATOR_URI_LENGTH, 0}},
    {E_NV_CUSTOM_SERVICE,               NVRAM_CUSTOM_SERVICE_SZ,    EPGE_NV_MAX_CUSTOM_SERVICES},

    {E_NV_BOX_PURCHASE_MODE,            NVRAM_BOX_PURCHASE_MODE_SZ, EPGE_NV_BOX_PURCHASE_MODE},

    {E_NV_SD_OSD_SAFE_AREA,             NVRAM_SD_OSD_SAFE_AREA_SZ,    EPGE_NV_SD_OSD_SAFE_AREA},

    {E_NV_REMINDER_ATTRIBUTES,          NVRAM_REMINDER_ATTRIBUTES_SZ, EPGE_NV_ENABLE_REMINDER_ATTRIBUTES},

    {E_NV_STARTUP_SERVICE_EX,           NVRAM_STARTUP_SERVICE_EX_SZ, EPGE_NV_NUM_STARTUP_SERVICE_EX},

    {E_NV_TIME_BASED_BLOCK_CONFIG,      NVRAM_TIME_BASED_BLOCK_CONFIG_SZ, EPGE_NV_NUM_TIME_BASED_BLOCK_CONFIG},

    {E_NV_PPV_CONFIGURATION,            NVRAM_PPV_CONFIGURATION_SZ, EPGE_NV_ENABLE_PPV_CONFIGURATION},

    {E_NV_SKIPPED_CHANNEL,              NVRAM_SKIPPED_CHANNEL_SZ,   EPGE_NV_MAX_SKIPPED_SERVICES},

    {E_NV_DYNAMIC_FONT_DOWNLOAD_CONFIG, NVRAM_DFONT_DOWNLOAD_CONFIG_SZ, EPGE_NV_DYNAMIC_FONT_DOWNLOAD_CONFIG},

    {E_NV_NETWORK_CONNECTION_PATH,      NVRAM_NETWORK_CONNECTION_PATH_SZ, EPGE_NV_MAX_NETWORK_CONNECTION_PATH,
                                        1,{EPGE_NV_MAX_PORT,0}},
    {E_NV_CRITICAL_ERROR,               NVRAM_CRITICAL_ERROR_SZ,    EPGE_NV_MAX_CRITICAL_ERRORS,
                                        1, {EPGE_NV_MAX_CRITICAL_ERROR_MSG_SIZE, 0}},
    {E_NV_MEDIASERVER_SETTINGS,         NVRAM_MEDIASERVER_SETTINGS_SZ, EPGE_NV_NUM_MEDIASERVER_SETTINGS,
                                        3,{EPGE_NV_MAX_UDN_SIZE,EPGE_NV_MAX_FRIENDLY_NAME_SIZE,EPGE_NV_MAX_UUID_SIZE,0}},
    {E_NV_WISH_LIST_EX,                 NVRAM_WISH_LIST_EX_ITEM_SZ,     EPGE_NV_MAX_WISH_LIST_EX_ITEMS,
                                        1, {EPGE_NV_MAX_WISH_LIST_EX_DATA_LENGTH, 0}},
    {E_NV_EPG_PREF_LANG_SETTINGS,              NVRAM_EPG_PREF_LANG_SETTINGS_SZ,       EPGE_NV_MAX_EPG_PREF_LANG },
    {E_NV_STARTUP_SERVICE_REF,          NVRAM_STARTUP_SERVICE_REF_SZ,             EPGE_NV_MAX_DEFAULT_SERVICE },
    {E_NV_PBIT_DC_VIDEO_MODE,         NVRAM_DEFAULT_PBIT_DC_VIDEO_MODE_SZ,  EPGE_NV_MAX_DEFAULT_PBIT_DC_VIDEO_MODE},
    {E_NV_STARTUP_SERVICE_ENABLE_STATUS,   NVRAM_STARTUP_SERVICE_ENABLE_STATUS_SZ,    EPGE_NV_NUM_STARTUP_SERV_ENABLE_STATUS },
    {E_NV_PRIMETIME_SETTINGS,           NVRAM_PRIMETIME_SETTINGS_SZ, EPGE_NV_NUM_PRIMETIME_SETTINGS},
    {E_NV_ACCOUNT_BALANCE_INFO_EX,      NVRAM_ACCOUNT_BALANCE_INFO_SZ_EX,
                         EPGE_NV_ENABLE_ACCOUNT_BALANCE_EX ,2,{EPGE_NV_AB_BYTE1BIT7_SIZE, EPGE_NV_AB_BYTE1BIT6_SIZE}},
    {E_NV_EDID_CONFIG,                 NVRAM_EDID_CONFIG_SZ,           EPGE_NV_EDID_CONFIG},
    {E_NV_BOOTUP_AD_CONFIG,   NVRAM_BOOTUP_AD_CONFIG_SZ,  EPGE_NV_BOOTUP_AD_CONFIG},
    {E_NV_PIP_SETTINGS,           NVRAM_PIP_SETTINGS_SZ, EPGE_NV_NUM_PIP_SETTINGS},
    {E_NV_PARENTAL_SETTINGS,            NVRAM_PARENTAL_SETTINGS_SZ, EPGE_NV_NUM_PARENTAL_SETTINGS},
    {E_NV_SATCR_EXTENDED_SETTINGS,      NVRAM_SATCR_EXTENDED_SETTINGS_SZ, EPGE_NV_SATCR_EXTENDED_SETTINGS},
    {E_NV_INSTALLATION_MODE,            NVRAM_INSTALLED_MODE_SZ, EPGE_NV_INSTALLATION_MODE},
    {E_NV_BT_ADAPTER_DEVICE_SETTINGS, NVRAM_BT_ADAPTER_DEVICE_SETTINGS_SZ, EPGE_NV_NUM_BT_ADAPTER_DEVICE_CFG,
                                        2, {(NVRAM_BYTE*EPGE_NV_BT_ADAPTER_DEVICE_ADDRESS_LENGTH), (NVRAM_BYTE*EPGE_NV_MAX_FRIENDLY_NAME_SIZE)}},
    {E_NV_RECOMMENDATION_SETTINGS,  NVRAM_RECOMMENDATION_SETTINGS_SZ, EPGE_NV_NUM_RECOMMENDATION_SETTINGS},
    {E_NV_EULA_SETTINGS,                                NVRAM_EULA_SETTINGS_SZ,                                  EPGE_NV_NUM_EULA_SETTINGS},
    {E_NV_MOCA_SETTINGS,  NVRAM_MOCA_SETTINGS_SZ, EPGE_NV_NUM_MOCA_SETTINGS},
    {E_NV_NUANCE_SETTINGS,         NVRAM_NUANCE_SETTINGS_SZ, EPGE_NV_NUM_NUANCE_SETTINGS,
                                   2,{EPGE_NV_MAX_NUANCE_APPID_SIZE,EPGE_NV_MAX_NUANCE_APPKEY_SIZE,0}},
    {E_NV_LOW_BALANCE_INFO, NVRAM_LOW_BALANCE_INFO_SZ, EPGE_NV_MAX_LOW_BALANCE_INFO},
    {E_NV_ADULT_FILTERING_SETTINGS, NV_ADULT_FILTERING_SETTINGS_SZ, EPGE_NV_ADULT_FILTERING_SETTINGS},
    {E_NV_HOUSEHOLD_INFO, NVRAM_HOUSE_HOLD_INFO_SZ, EPGE_NV_MAX_HOUSE_HOLD_INFO, 2, {EPGE_NV_MAX_DRM_DOMAIN_ID_LENGTH, EPGE_NV_MAX_HOUSEHOLD_ID_LENGTH, 0}},
    {E_NV_BLOCKED_SERVICE_CATEGORY, NVRAM_BLOCKED_SERVICE_CATEGORY_SZ, EPGE_NV_MAX_BLOCKED_SERVICE_CATEGORIES},
    {E_NV_IPC_SW_IMAGE_INFO, NVRAM_IPC_SW_IMAGE_INFO_SZ, EPGE_NV_MAX_IPC_SW_IMAGES},
    {E_NV_WIFI_AP_SETTINGS, NVRAM_WIFI_AP_PARAMS_SZ, EPGE_NV_NUM_WIFI_AP_SETTINGS,
                                   2,{EPGE_NV_MAX_WIFI_AP_SSID_SIZE,EPGE_NV_MAX_WIFI_AP_PWD_SIZE,0}},
    {E_NV_LOCAL_PVR_INFO, NVRAM_LOCAL_PVR_INFO_SZ, EPGE_NV_LOCAL_PVR_INFO_SETTINGS},
    {E_NV_ODU_REPROGRAM_INFO,NVRAM_ODU_REPROGRAM_INFO_SZ,EPGE_NV_ODU_REPROGRAM_INFO},
    {E_NV_DAI_INFO,NVRAM_DAI_INFO_SZ,EPGE_NV_MAX_DAI_INFO,
                                    1,{EPGE_NV_MAX_DAI_PAM_LENGTH,0}},
    {E_NV_OAUTH_INFO, NVRAM_OAUTH_INFO_SZ, EPGE_NV_MAX_OAUTH_INFO, 2, {EPGE_NV_MAX_OAUTH_CLIENT_ID_SIZE, EPGE_NV_MAX_OAUTH_ACCESS_TOKEN_SIZE, 0}},
    {E_NV_QRCODE_URL_INFO,              NVRAM_QRCODE_URL_INFO_SZ,        EPGE_NV_MAX_QRCODE_URL_INFO_COUNT,
                                        1, {EPGE_MAX_QRCODE_URL_LEN, 0}},
    {E_NV_RTN_INFO, NVRAM_RTN_INFO_SZ, EPGE_NV_MAX_RTN_INFO, 1, {EPGE_NV_MAX_RTN_SIZE, 0}},
    {E_NV_DCSS_LNB_INFO,                NVRAM_DCSS_LNB_INFO_SZ,         EPGE_NV_MAX_DCSS_LNB_INFO},
    {E_NV_ON_SCREEN_LANGUAGE,           NVRAM_ON_SCREEN_LANG_SZ,        EPGE_NV_MAX_ON_SCREEN_LANG},
    {E_NV_PERIODIC_REBOOT_INFO,         NVRAM_PERIODIC_REBOOT_INFO_SZ,  EPGE_NV_MAX_PERIODIC_REBOOT_INFO},
    {E_NV_NOSIGNAL_DESC_DATA,           NVRAM_NOSIGNAL_DESC_DATA_SZ, EPGE_NV_MAX_NOSIGNAL_DESC_DATA_INFO,
                                        1, {EPGE_NV_MAX_NOSIGNAL_DESC_DATA_LENGTH, 0}},
    {E_NV_CHANNEL_SEG_INFO,             NVRAM_CHANNEL_SEGMENTATION_INFO_SZ, EPGE_NV_MAX_CS_PROFILE_INFO,
                                        1, {EPGE_NV_MAX_CS_APPLICABLE_PROFILES, 0}},
    {E_NV_HDMI_CEC_SETTINGS,             NVRAM_HDMI_CEC_SETTINGS_SZ,              EPGE_NV_MAX_HDMI_CEC_SETTINGS},
    {E_NV_PAIT_TRANSPONDER_LIST_UPDATE_VERSION_INFO, NVRAM_PAIT_TRANSPONDER_LIST_VERSION_INFO_SZ,  EPGE_NV_MAX_TRANSPONDER_LIST_UPDATE_VERSION_INFO}
};

#ifndef FEATURE_DISABLE_TLV_SIGNATURE_SUPPORT
const UBYTE f_tlv_sign[TLV_SIGN_LENGTH] = {0xDE,0xAD,0xBE};
#endif

/* During bootup Map table is created from nvram  after then there is no modification on it
so There is no issue with multiple thread context to access Map table and f_nv_size as well */

static TABLE_INFO_T  f_nv_map_table[MAX_NV_ITEM];
static USHORT f_nv_size = 0;
static BOOLEAN f_nvm_corruption_status = FALSE;


/*******************************************************************************************
                                STATIC FUNCTIONS
 *****************************************************************************************/
static void InitNvRamOnFirstBootUp(void);

static STATUS InitNvRamWithDefaultData(void);

static STATUS NormalBootUp(void);

static STATUS CreateAndVerifyLegacyMapTable(_in_ UBYTE *data ,_in_ USHORT nv_size ,_out_ BOOLEAN *is_hdr_corrupted);

#ifndef FEATURE_DISABLE_TLV_SIGNATURE_SUPPORT
static STATUS CreateAndVerifyExtendedMapTable(_in_ UBYTE *data ,_in_ USHORT nv_size ,_out_ BOOLEAN *is_hdr_corrupted,_out_ BOOLEAN *is_data_size_invalid);

static BOOLEAN IsTlvSignFound(_in_ const UBYTE *data);

static void ScanForTlvSignature(_in_ UBYTE *data ,_in_out_ USHORT *nv_offset ,_in_  USHORT nv_size );
#endif

static STATUS NvRamActionDoList(BYTE *data, E_NVRAM_ITEM_ID tag, NVRAM_ACTION action);

static STATUS NvRamActionDo(const void *data, E_NVRAM_ITEM_ID item_id, USHORT nv_idx,
    NVRAM_ACTION action);

static void ResetNvRamItems(NVRAM_RESET_SETTINGS *nvreset_setting);

static void DoClientReset(NVRAM_RESET_SETTINGS *reset_items);

static STATUS HandleHeaderCorruption(_in_ UBYTE * data, USHORT nv_size ,BOOLEAN is_legacy_tlv_header);

static void PrintNvDescriptor(void);

static void PrintMapTable(void);

static BOOLEAN IsCustomMappingRequired(void);

static STATUS DoCustomNvramMapping(_in_out_ USHORT *old_nvram_size);

static void MarkSetupDone(void);

static USHORT ValidateNvRamArea(void);

static STATUS CheckNVMCorruption( _out_ BOOLEAN *nvm_corruption_status);

static void CorruptionDoPostProcess(_in_ BOOLEAN nvm_corruption_status);

#ifdef FEATURE_LNB_TYPE_MIGRATION_UNIVERSAL_TO_SUPERLNB
static STATUS ResetLNModeToSuperLNB();
#endif /* FEATURE_LNB_TYPE_MIGRATION_UNIVERSAL_TO_SUPERLNB */

#ifdef ENABLE_LP64_SUPPORT
STATUS NVRAM_GetEPGPrefLangSettings(_out_ NVRAM_EPG_PREF_LANG_SETTINGS *epg_pref_lang_settings);

STATUS NVRAM_PutEPGPrefLangSettings(_in_ NVRAM_EPG_PREF_LANG_SETTINGS *epg_pref_lang_settings);
#endif /* ENABLE_LP64_SUPPORT */

static BOOLEAN IsAnyItemMissingInMapTable(void);

/******************************************************************************/

void NVRAM_InitGlobal(void)
{
    memset((void *)&f_nv_map_table , 0x00, (sizeof(TABLE_INFO_T) * MAX_NV_ITEM));
}

STATUS NVRAM_NvRamInit(void)
{
    STATUS status = ERROR;
    BOOLEAN is_bootup_done = FALSE;
    UBYTE num_of_retries = CLIENT_GetNVRAMInitRetryCount();

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_Init","Entry"));
    PrintNvDescriptor();

    status = APIGetNVRAMSize(EPG_AREA_NVRAM, &f_nv_size);
    NVRAM_CRITICAL((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_Init APIGetNVRAMSize ",
        " status [%d] f_nv_size [%d]",
        status, f_nv_size));

    /* Verify whether project specific mapper need to run or not. */
    if (IsCustomMappingRequired() == TRUE)
    {
        /* Pass the address for the old nvram size, which will get updated once
           mapping is done in the project specific file.
           Project specific mapping function is responsible for creating the
           buffer and writting that buffer to NVRAM after successful mapping. */
        DoCustomNvramMapping(&f_nv_size);
    }

    do
    {
        is_bootup_done = TRUE;

        /* f_nv_size is not zero then It's not fresh boot up */
        if (f_nv_size)
        {
            status = NormalBootUp();
            if((OK != status) && (num_of_retries > 0))
            {
                /* In case of any falure in the mapepr, retry mapper */
                num_of_retries--;
                is_bootup_done = FALSE;
                f_nv_size = 0;
                status = APIGetNVRAMSize(EPG_AREA_NVRAM, &f_nv_size);
                continue;
            }
        }
        else
        {
            /* Check for nvram corruption if size return from core is Zero */
            status = CheckNVMCorruption(&f_nvm_corruption_status);
            if ((OK == status) && (f_nvm_corruption_status == TRUE) && f_nv_size)
            {
                is_bootup_done = FALSE;
            }
        }

        if ((OK != status) || (!f_nv_size))
        {
            InitNvRamOnFirstBootUp();
            status = InitNvRamWithDefaultData();
            status |= NvMap_UpdateInternalMapperIndex();
        }
    } while (is_bootup_done == FALSE);

    NVRAM_CRITICAL((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_Init","status %d ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_Init()","Exit"));
    return status;
}

void NVRAM_CompleteNvramBootupProcess(void)
{
    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_CompleteNvramBootupProcess()","Entry"));
    CorruptionDoPostProcess(f_nvm_corruption_status);

#if ((defined FEATURE_FFS) && (defined DELETE_NON_TLV_NVRAM_FILE_FROM_FFS))
    {
        FFS_ERROR ffs_status = FFS_ERR_OK;

        ffs_status= FFSINFDelete((UBYTE*) NVRAM_FFS_NON_TLV_FILE_NAME);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_CompleteNvramBootupProcess",
            " FFSINFDelete %d", ffs_status));
    }
#endif
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_CompleteNvramBootupProcess()","Exit"));

}

/* Create map table using NVRM data.
   We have already requested nvram from core, No need to request it here.
   Header will be validated here and data will be in disaster recovery */
STATUS NVRAM_CreateAndVerifyMapTable(_in_ USHORT nv_size, _out_ BOOLEAN *is_hdr_corrupted, _out_ BOOLEAN *is_data_size_invalid)
{
    STATUS status                 = ERROR;
    BOOLEAN is_legacy_tlv_hdr     = TRUE;
    UBYTE *data                   = NULL;
    NVRAM_HEADER_INFO nv_hdr_info = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_CreateAndVerifyMapTable()","Entry"));

    *is_hdr_corrupted = FALSE;
    *is_data_size_invalid = FALSE;
    /* Read complete Nvram data and keep in buffer */
    status = NvUtil_AllocateAndReadNVRAM(&data, 0, nv_size);
    NVRAM_MSG(( CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_CreateAndVerifyMapTable ",
        "nvram_size:[%d] status [%d]",
        nv_size,
        status ));

    if (OK == status)
    {
        status = NVRAM_GetTlvVersionInfo(&nv_hdr_info);

        if (OK == status)
        {
#ifndef FEATURE_DISABLE_TLV_SIGNATURE_SUPPORT
            is_legacy_tlv_hdr = IS_LEGACY_TLV_HDR(nv_hdr_info.tlv_version);
#endif
            NVRAM_CRITICAL(( CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_CreateAndVerifyMapTable ",
            " Signature present  :[%s] ",
            (is_legacy_tlv_hdr == TRUE)? " TRUE" : "FALSE"));

            PrintMapTable();

            memset((void *)&f_nv_map_table , 0x00, (sizeof(TABLE_INFO_T) * MAX_NV_ITEM));

#ifndef FEATURE_DISABLE_TLV_SIGNATURE_SUPPORT
            if (!is_legacy_tlv_hdr)
            {
                status = CreateAndVerifyExtendedMapTable(data, nv_size, is_hdr_corrupted,is_data_size_invalid);
            }
            else
#endif
            {
                status = CreateAndVerifyLegacyMapTable(data, nv_size, is_hdr_corrupted);
            }
        }
        else
        {
            /* Reading TLV Header is corrupted. Complete EPGE Nvram is
              cleared . So add all item in recovered list */
            NvRecover_AddItem(E_NV_ALL_ITEM);
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"NVRAM_CreateAndVerifyMapTable ",
                         "NVRAM_GetTlvVersionInfo read failed"));
        }

        if (*is_hdr_corrupted)
        {
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_CreateAndVerifyMapTable ",
                " hdr_corrupted = TRUE "));
            status = HandleHeaderCorruption(data, nv_size, is_legacy_tlv_hdr);
        }
    }

    API_MEM_FREE(&data);
    NVRAM_CRITICAL((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_CreateAndVerifyMapTable()",
        " status=[%d],hdr_corrupted [%d] ",
       status,
       *is_hdr_corrupted));

    PrintMapTable();
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_CreateAndVerifyMapTable()","Exit"));
    return status;
}

/* This functions checks and returns whether the NVRAM layout is TLV or not */
BOOLEAN NVRAM_CheckForTLV(void)
{
    UBYTE *data                   = NULL;
    BOOLEAN is_tlv_layout         = FALSE;
#ifndef FEATURE_DISABLE_TLV_SIGNATURE_SUPPORT
    USHORT nv_offset              = 0;
#endif

    if (OK == NvUtil_AllocateAndReadNVRAM(&data, 0, f_nv_size))
    {
        /* TLV with/without Signature reboot */
        if (IS_CHECKSUM_VALID(data, TLV_HEADER_SZ))
        {
            is_tlv_layout = TRUE;
#ifndef FEATURE_DISABLE_TLV_SIGNATURE_SUPPORT
            IS_TLV_LAYOUT(data, nv_offset, f_nv_size, &is_tlv_layout);
#endif
        }
#ifndef FEATURE_DISABLE_TLV_SIGNATURE_SUPPORT
        /* Migration from TLV without Signature to TLV with Signature */
        else if (IS_CHECKSUM_VALID(data, LEGACY_TLV_HEADER_SZ))
        {
            is_tlv_layout = TRUE;
        }
        /* Corruption of 1st item in TLV layout and migration from Non TLV to TLV with Signature */
        else
        {
             IS_TLV_LAYOUT(data, nv_offset, f_nv_size, &is_tlv_layout);
        }
#endif
        API_MEM_FREE(&data);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_CheckForTLV is_tlv_layout=[%d] ",
        is_tlv_layout));
    return is_tlv_layout;
}

#ifndef FEATURE_DISABLE_TLV_SIGNATURE_SUPPORT
/* This function returns the pointer to Hardcoded TLV sign */
const UBYTE* NVRAM_GetHardcodedTLVSign(void)
{
    return f_tlv_sign;
}
#endif

/*NVRAM size calculated based Descriptor defined in current file*/
USHORT NVRAM_GetCodeSize(void)
{
    UBYTE tag = 0;
    USHORT nv_size = 0;

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetCodeSize","Entry"));
    for (tag = 0; tag < E_NV_ALL_ITEM; tag++)
    {
        if (f_nv_desc[tag].no_of_rec)
        {
            /* Adding item header size */
            nv_size += DEFAULT_HEADER_SZ + (NVRAM_SHORT * f_nv_desc[tag].var_len);
            /* Adding item record size */
            nv_size += (f_nv_desc[tag].size * f_nv_desc[tag].no_of_rec);
        }
    }

    NVRAM_CRITICAL((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetNVRAMCode","Size  %d", nv_size));
    return nv_size;
}

/* setting the inuse bit in NVRAM to 0 so that we can find out later
   if the write failed in the middle (e.g. power failure) */
STATUS NVRAM_SetWrongInuseInHeaderInfo(void)
{
    STATUS status = ERROR;
    UBYTE ch = 0;
#ifdef ENABLE_NVM_DEBUG_PROFILE
    UBYTE nv_item_name[NVRAM_EPG_FIELD_NAME_MAX_CHAR] = {0};
#endif

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_SetWrongInuseInHeaderInfo()","Entry"));

    /*Since NvRam header Info  size is constant , reseting the checksum bit
    of nvram header info data */
#ifdef ENABLE_NVM_DEBUG_PROFILE
    NvUtil_GetItemNameFromNonTLVItemId(NV_VERSION, nv_item_name);
    status = APIReadNVRAM_Debug(EPG_AREA_NVRAM, HEADER_INFO_INUSE_CHECKSUM_OFFSET, 1, &ch, nv_item_name);
#else
    status = APIReadNVRAM(EPG_AREA_NVRAM , HEADER_INFO_INUSE_CHECKSUM_OFFSET, 1, &ch);
#endif

    if (OK == status)
    {
        SET_INUSE(&ch, 1);

#ifdef ENABLE_NVM_DEBUG_PROFILE
        status = APIWriteNVRAM_Debug(EPG_AREA_NVRAM , HEADER_INFO_INUSE_CHECKSUM_OFFSET, 1, &ch, nv_item_name);
#else
        status = APIWriteNVRAM(EPG_AREA_NVRAM , HEADER_INFO_INUSE_CHECKSUM_OFFSET, 1, &ch);
#endif
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_SetWrongInuseInHeaderInfo "," status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_SetWrongInuseInHeaderInfo()","Exit"));
    return status;
}

/*Create the header from code (nvram descriptor) only if has no of rec not zero */
STATUS NVRAM_CreateHeaderByItemID(_in_ E_NVRAM_ITEM_ID item_id, _in_ TABLE_HEADER_T *hdr)
{
    STATUS status          = ERROR;
    UBYTE var_idx          = 0;
    USHORT fixed_size      = 0;
    USHORT var_size        = 0;
#ifndef FEATURE_DISABLE_TLV_SIGNATURE_SUPPORT
    const UBYTE * tlv_sign = NULL;
#endif

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_CreateHeaderByItemID()","Entry"));

    if ((item_id < MAX_TABLES) && (f_nv_desc[item_id].no_of_rec))
    {
        hdr->dsize = f_nv_desc[item_id].size;
        hdr->hsize = DEFAULT_HEADER_SZ + (NVRAM_SHORT * f_nv_desc[item_id].var_len);
        hdr->no_of_rec = f_nv_desc[item_id].no_of_rec;
        hdr->tag = (UBYTE)item_id;
#ifndef FEATURE_DISABLE_TLV_SIGNATURE_SUPPORT
        tlv_sign = NVRAM_GetHardcodedTLVSign();
        /* Removing sizeof(TLV_SIGN_LENGTH) for size to copy as total length to be copied is TLV_SIGN_LENGTH */
        memcpy(hdr->tlv_sign, tlv_sign ,TLV_SIGN_LENGTH);
#endif

        /*fill the offset if there is variable item */
        for (var_idx = 0; var_idx < f_nv_desc[item_id].var_len; var_idx++)
        {
            var_size += f_nv_desc[item_id].var_ele_size[var_idx];
        }

        fixed_size = hdr->dsize - var_size;
        for (var_idx = 0; var_idx < f_nv_desc[item_id].var_len; var_idx++)
        {
            hdr->var_ele_offset[var_idx] = fixed_size;
            fixed_size += f_nv_desc[item_id].var_ele_size[var_idx];
        }
        status = OK;
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_CreateHeaderByItemID ","item id [%d] status [%d] ",
        item_id, status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_CreateHeaderByItemID()","Exit"));

    return status;
}

STATUS NVRAM_GetDescriptorByItemID(_in_ E_NVRAM_ITEM_ID item_id,
    _out_ NV_ITEM_DESC *nv_desc)
{
    STATUS status = ERROR;

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetDescriptorByItemID()","Entry"));

    if (f_nv_map_table[item_id].doffset)
    {
        *nv_desc = f_nv_desc[item_id];
        status = OK;
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetDescriptorByItemID ","item id [%d] status [%d] ",
        item_id, status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetDescriptorByItemID()","Exit"));

    return status;
}

BOOLEAN NVRAM_IsItemAvailable(_in_ E_NVRAM_ITEM_ID item_id )
{
    BOOLEAN item_preset = FALSE;

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_IsItemAvailable()","Entry"));

    if((item_id < MAX_NV_ITEM) && (f_nv_map_table[item_id].doffset))
    {
        item_preset = TRUE;
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_IsItemAvailable ","item id [%d] item_preset [%d] ",
        item_id, item_preset));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_IsItemAvailable()","Exit"));

    return item_preset;
}

USHORT NVRAM_GetNvSize()
{
    USHORT nv_size = 0;

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetNvSize()","Entry"));

    nv_size = f_nv_size;

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetNvSize ","nv_size [%d] ", nv_size));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetNvSize()","Exit"));

    return nv_size;
}

/*  Gets the Nvram header data */
STATUS NVRAM_GetNvHeaderInfo(_in_ NVRAM_HEADER_INFO *hdr)
{
    STATUS status                   = ERROR;
    BYTE data[NVRAM_HEADER_INFO_SZ] = {0};
#ifdef ENABLE_NVM_DEBUG_PROFILE
    UBYTE nv_item_name[NVRAM_EPG_FIELD_NAME_MAX_CHAR] = {0};
#endif

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetNVHeaderInfo()","Entry"));

    /*Since NvRam header Info  size is constant , reseting the checksum bit
    of nvram header info data */
#ifdef ENABLE_NVM_DEBUG_PROFILE
    NvUtil_GetItemNameFromNonTLVItemId(NV_VERSION, nv_item_name);
    status = APIReadNVRAM_Debug(EPG_AREA_NVRAM, TLV_HEADER_SZ, NVRAM_HEADER_INFO_SZ,
                    (void *)data, nv_item_name);
#else
    status = APIReadNVRAM(EPG_AREA_NVRAM, TLV_HEADER_SZ, NVRAM_HEADER_INFO_SZ, (void *)data);
#endif
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetNvHeaderInfo ","APIReadNVRAM status [%d] ", status));
    if ((OK == status) && (IS_CHECKSUM_VALID(data, NVRAM_HEADER_INFO_SZ)))
    {
        NvUtil_BufferToNVRAMHeaderInfo(data, hdr);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetNvHeaderInfo "," inuse_and_checksum = %d  tlv_version = %d ",
            hdr->_inuse_and_checksum,hdr->tlv_version));
#ifdef ENABLE_LP64_SUPPORT_HACK_TUNE
            hdr->setup_done = 1;
#endif /*ENABLE_LP64_SUPPORT_HACK_TUNE*/
    }
    else
    {
        /*if checksum is not valid, GetNvHeaderInfo should fail*/
        status = ERROR;
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetNVHeaderInfo ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetNVHeaderInfo()","Exit"));
    return status;
}

#ifndef FEATURE_DISABLE_TLV_SIGNATURE_SUPPORT
/* Gets the Nvram Legacy header data */
STATUS NVRAM_GetNvLegacyHeaderInfo(_in_ NVRAM_HEADER_INFO *hdr)
{
    STATUS status                   = ERROR;
    BYTE data[NVRAM_HEADER_INFO_SZ] = {0};
#ifdef ENABLE_NVM_DEBUG_PROFILE
    UBYTE nv_item_name[NVRAM_EPG_FIELD_NAME_MAX_CHAR] = {0};
#endif

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetNvLegacyHeaderInfo()","Entry"));


    /*Since NvRam header Info  size is constant , reseting the checksum bit
    of nvram header info data */
#ifdef ENABLE_NVM_DEBUG_PROFILE
    NvUtil_GetItemNameFromNonTLVItemId(NV_VERSION, nv_item_name);
    status = APIReadNVRAM_Debug(EPG_AREA_NVRAM, LEGACY_TLV_HEADER_SZ, NVRAM_HEADER_INFO_SZ,
                    (void *)data, nv_item_name);
#else
    status = APIReadNVRAM(EPG_AREA_NVRAM, LEGACY_TLV_HEADER_SZ, NVRAM_HEADER_INFO_SZ, (void *)data);
#endif

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetNvLegacyHeaderInfo ","APIReadNVRAM status [%d] ", status));
    if ((OK == status) && (IS_CHECKSUM_VALID(data, NVRAM_HEADER_INFO_SZ)))
    {
        NvUtil_BufferToNVRAMHeaderInfo(data, hdr);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetNvLegacyHeaderInfo "," inuse_and_checksum = %d  tlv_version = %d ",
            hdr->_inuse_and_checksum,hdr->tlv_version));
    }
    else
    {
        /*if checksum is not valid, GetNvHeaderInfo should fail*/
        status = ERROR;
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetNvLegacyHeaderInfo ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetNvLegacyHeaderInfo()","Exit"));

    return status;
}
#endif

/*  Writes the NVram header data */
STATUS NVRAM_PutNvHeaderInfo(_in_ NVRAM_HEADER_INFO *hdr)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_HEADER_INFO_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutNVHeaderInfo()","Entry"));

    NvUtil_NVRAMHeaderInfoToBuffer(data, hdr);
    status = NvRamActionDo(data, E_NV_HEADER_INFO, BASE_INDEX, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutNVHeaderInfo ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutNVHeaderInfo()","Exit"));

    return status;
}

/*  Gets the general settings data. */
STATUS NVRAM_GetGeneralSettings(_out_ NVRAM_GENERAL_SETTINGS* general_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_GENERAL_SETTINGS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetGeneralSettings()","Entry"));

    status = NvRamActionDo(data, E_NV_GENERAL_SETTINGS, BASE_INDEX, NV_GET);
    if (OK == status)
    {
       NvUtil_BufferToGeneralSettings(data, general_settings);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetGeneralSettings ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetGeneralSettings()","Exit"));

    return status;
}

/*  Writes the general settings data  */
STATUS NVRAM_PutGeneralSettings(_in_ NVRAM_GENERAL_SETTINGS* general_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_GENERAL_SETTINGS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutGeneralSettings()","Entry"));

    NvUtil_GeneralSettingsToBuffer(data, general_settings);
    status = NvRamActionDo(data, E_NV_GENERAL_SETTINGS , BASE_INDEX, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutGeneralSettings ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutGeneralSettings()","Exit"));

    return status;
}


STATUS NVRAM_GetODUReprogramInfo(_out_ NV_ODU_REPROGRAM_INFO *odu_reprogram_info)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_ODU_REPROGRAM_INFO_SZ+1] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetODUReprogramInfo()","Entry"));

    status = NvRamActionDo(data, E_NV_ODU_REPROGRAM_INFO, BASE_INDEX, NV_GET);
    if (OK == status)
    {
       NvUtil_BufferToODUReprogramInfo(data, odu_reprogram_info);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetODUReprogramInfo ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetODUReprogramInfo()","Exit"));
    return status;
}

STATUS NVRAM_PutODUReprogramInfo (_in_ NV_ODU_REPROGRAM_INFO *odu_reprogram_info)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_ODU_REPROGRAM_INFO_SZ+1] ={0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutODUReprogramInfo()","Entry"));

    NvUtil_ODUReprogramInfoToBuffer(data, odu_reprogram_info);
    status = NvRamActionDo(data, E_NV_ODU_REPROGRAM_INFO, BASE_INDEX, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutODUReprogramInfo ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutODUReprogramInfo()","Exit"));

    return status;
}


/*  Gets the Favorite channel data  */
STATUS NVRAM_GetFavoriteList(_out_ NVRAM_FAVORITE_CHANNEL *fav_chanl)
{
    STATUS status = ERROR;
    BYTE data[FAVOURITE_LIST_SZ + 1] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetFavoriteList()","Entry"));

    status = NvRamActionDoList(data, E_NV_FAVORITE_CHANNEL, NV_GET);
    if (OK == status)
    {
        NvUtil_BufferToFavorite(data, fav_chanl, EPGE_NV_MAX_FAV_SERVICES);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetFavoriteList ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetFavoriteList()","Exit"));

    return status;
}

/*  Sets the favorite channel data  */
STATUS NVRAM_PutFavoriteList(_in_ NVRAM_FAVORITE_CHANNEL *fav_chanl)
{
    STATUS status = ERROR;
    BYTE data[FAVOURITE_LIST_SZ + 1] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutFavoriteList()","Entry"));

    NvUtil_FavoriteToBuffer(data, fav_chanl, EPGE_NV_MAX_FAV_SERVICES);
    status = NvRamActionDoList(data, E_NV_FAVORITE_CHANNEL, NV_PUT);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutFavoriteList ","EPGE_NV_MAX_FAV_SERVICES [%d] ", EPGE_NV_MAX_FAV_SERVICES));
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutFavoriteList ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutFavoriteList()","Exit"));

    return status;
}

STATUS NVRAM_PutFavouriteChannel(_in_ NVRAM_FAVORITE_CHANNEL *fav_chanl,
    _in_ USHORT nv_idx)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_FAVORITE_CHANNEL_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutFavouriteChannel()","Entry"));

    NvUtil_FavoriteToBuffer(data, fav_chanl, SINGLE_ITEM_SIZE);
    status = NvRamActionDo(data, E_NV_FAVORITE_CHANNEL, nv_idx, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutFavouriteChannel ","status [%d] nv_idx[%d] ", status, nv_idx));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutFavouriteChannel()","Exit"));

    return status;
}

STATUS NVRAM_GetFavouriteChannel(_out_ NVRAM_FAVORITE_CHANNEL* fav_chanl,
    _in_ USHORT nv_idx)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_FAVORITE_CHANNEL_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetFavouriteChannel()","Entry"));

    status = NvRamActionDo(data, E_NV_FAVORITE_CHANNEL, nv_idx, NV_GET);
    NvUtil_BufferToFavorite(data, fav_chanl, SINGLE_ITEM_SIZE);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetFavouriteChannel ","status [%d] nv_idx[%d] ", status, nv_idx));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetFavouriteChannel()","Exit"));

    return status;
}

/*  Gets the Favorite User data */
STATUS NVRAM_GetUser(_out_ NVRAM_USER* user, _in_ USHORT nv_idx)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_USER_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetUser()","Entry"));

    status = NvRamActionDo(data, E_NV_USER, nv_idx, NV_GET);
    if (OK == status)
    {
        NvUtil_BufferToUser(data, user);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetUser ","status [%d] nv_idx[%d] ", status, nv_idx));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetUser()","Exit"));

    return status;
}

/*  Writes the favorite User data     */
STATUS NVRAM_PutUser(_in_ NVRAM_USER* user, _in_ USHORT nv_idx)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_USER_SZ]= {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutUser()","Entry"));

    NvUtil_UserToBuffer(data, user);
    status = NvRamActionDo(data, E_NV_USER, nv_idx, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutUser ","status [%d] nv_idx[%d] ", status, nv_idx));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutUser()","Exit"));

    return status;
}

/*  Gets the Active User */
STATUS NVRAM_GetActiveUser(_out_ NVRAM_ACTIVE_USER* activeUser)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_ACTIVE_USER_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetActiveUser()","Entry"));

    status = NvRamActionDo(data, E_NV_ACTIVE_USER, BASE_INDEX, NV_GET);
    if (OK == status )
    {
        NvUtil_BufferToActiveUser(data, activeUser);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetActiveUser ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetActiveUser()","Exit"));

    return status;
}

/*  Sets the Active User */
STATUS NVRAM_PutActiveUser(_in_ NVRAM_ACTIVE_USER* activeUser)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_ACTIVE_USER_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutActiveUser()","Entry"));

    NvUtil_ActiveUserToBuffer(data, activeUser);
    status = NvRamActionDo(data, E_NV_ACTIVE_USER, BASE_INDEX, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutActiveUser ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutActiveUser()","Exit"));

    return status;
}

/*  Gets the  Xtv General Settings data       */
STATUS NVRAM_GetXtvGeneralSettings(_out_ NVRAM_XTV_GENERAL_SETTINGS* xtv_settings )
{
    STATUS status = ERROR;
    BYTE data[NVRAM_XTV_GENERAL_SETTINGS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetXtvGeneralSettings()","Entry"));

    status = NvRamActionDo(data, E_NV_XTV_GENERAL_SETTINGS, BASE_INDEX, NV_GET);
    if (OK == status)
    {
        NvUtil_BufferToXtvSettings(data, xtv_settings);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetXtvGeneralSettings ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetXtvGeneralSettings()","Exit"));

    return status;
}

/*  Sets the Xtv General Settings data   */
STATUS NVRAM_PutXtvGeneralSettings(_in_ NVRAM_XTV_GENERAL_SETTINGS* xtv_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_XTV_GENERAL_SETTINGS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutGeneralSettings()","Entry"));

     NvUtil_XtvSettingsToBuffer(data, xtv_settings);
     status = NvRamActionDo(data, E_NV_XTV_GENERAL_SETTINGS, BASE_INDEX, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutXtvGeneralSettings ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutXtvGeneralSettings()","Exit"));

     return status;
}

STATUS NVRAM_GetDolbyDigitalSettings(_out_ NVRAM_DOLBY_DIGITAL_SETTINGS *dolby_digital_settings,
    _in_ USHORT nv_idx)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_DOLBY_DIGITAL_SETTINGS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetDolbyDigitalSettings()","Entry"));

    status = NvRamActionDo(data, E_NV_DOLBY_DIGITAL_SETTINGS, nv_idx, NV_GET);
    if (OK == status)
    {
        NvUtil_BufferToDolbyDigitalSettings(data, dolby_digital_settings);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetDolbyDigitalSettings ","status [%d] nv_idx[%d] ",
        status, nv_idx));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetDolbyDigitalSettings()","Exit"));

    return status;
}

STATUS NVRAM_PutDolbyDigitalSettings(_in_ NVRAM_DOLBY_DIGITAL_SETTINGS *dolby_digital_settings,
    _in_ USHORT nv_idx)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_DOLBY_DIGITAL_SETTINGS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutDolbyDigitalSettings()","Entry"));

    NvUtil_DolbyDigitalSettingsToBuffer(data, dolby_digital_settings);
    status = NvRamActionDo(data, E_NV_DOLBY_DIGITAL_SETTINGS, nv_idx, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutDolbyDigitalSettings ","status [%d] nv_idx[%d] ",
        status, nv_idx));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutDolbyDigitalSettings()","Exit"));

    return status;
}

STATUS NVRAM_GetLastTunedChannel(_out_ NVRAM_LAST_TUNED_CHANNEL *last_tuned_channel)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_LAST_TUNED_CHANNEL_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetLastTunedChannel()","Entry"));

    status = NvRamActionDo(data, E_NV_LAST_TUNED_CHANNEL, BASE_INDEX, NV_GET);
    if (OK == status)
    {
        NvUtil_BufferToLastTunedChannel(data, last_tuned_channel);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetLastTunedChannel ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetLastTunedChannel()","Exit"));

    return status;
}

STATUS NVRAM_PutLastTunedChannel(_in_ NVRAM_LAST_TUNED_CHANNEL *last_tuned_channel)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_LAST_TUNED_CHANNEL_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutLastTunedChannel()","Entry"));

    NvUtil_LastTunedChannelToBuffer(data, last_tuned_channel);
    status = NvRamActionDo(data, E_NV_LAST_TUNED_CHANNEL, BASE_INDEX, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutLastTunedChannel ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutLastTunedChannel()","Exit"));

    return status;
}

STATUS NVRAM_GetBlockedChannel(_out_ NVRAM_BLOCKED_CHANNEL* blocked, _in_ USHORT nv_idx)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_BLOCKED_CHANNEL_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetBlockedChannel()","Entry"));

    status = NvRamActionDo(data, E_NV_BLOCKED_CHANNEL, nv_idx, NV_GET);
    if (OK == status)
    {
        NvUtil_BufferToBlocked(data, blocked, SINGLE_ITEM_SIZE);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetBlockedChannel ","status [%d] nv_idx[%d] ",
        status, nv_idx));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetBlockedChannel()","Exit"));

    return status;
}

STATUS NVRAM_PutBlockedChannel(_in_ NVRAM_BLOCKED_CHANNEL* blocked, _in_ USHORT nv_idx)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_BLOCKED_CHANNEL_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutBlockedChannel()","Entry"));

    NvUtil_BlockedToBuffer(data, blocked, SINGLE_ITEM_SIZE);
    status = NvRamActionDo(data, E_NV_BLOCKED_CHANNEL, nv_idx, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutBlockedChannel","status [%d] nv_idx[%d] ",
        status, nv_idx));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutBlockedChannel()","Exit"));

    return status;
}

STATUS NVRAM_GetBlockedChannelList(_out_ NVRAM_BLOCKED_CHANNEL * blocked)
{
    STATUS status = ERROR;
    BYTE data[BLOCKED_LIST_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetBlockedChannelList()","Entry"));

    status = NvRamActionDoList(data, E_NV_BLOCKED_CHANNEL, NV_GET);
    if (OK == status)
    {
        NvUtil_BufferToBlocked(data, blocked , EPGE_NV_MAX_BLOCKED_SERVICES);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetBlockedChannelList ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetBlockedChannelList()","Exit"));

    return status;
}

STATUS NVRAM_PutBlockedChannelList(_in_ NVRAM_BLOCKED_CHANNEL * blocked)
{
    STATUS status = ERROR;
    BYTE data[BLOCKED_LIST_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutBlockedChannelList()","Entry"));

    NvUtil_BlockedToBuffer(data, blocked , EPGE_NV_MAX_BLOCKED_SERVICES);
    status = NvRamActionDoList(data, E_NV_BLOCKED_CHANNEL, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutBlockedChannelList ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutBlockedChannelList()","Exit"));

    return status;
}

STATUS NVRAM_GetBlockedServiceCategoryList(_out_ NVRAM_SERVICE_CATEGORY * blocked)
{
    STATUS status = ERROR;
    BYTE data[SAFE_ARRAY_SIZE(BLOCKED_SERVICE_CATEGORY_LIST_SZ)] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetBlockedServiceCategoryList()","Entry"));

    status = NvRamActionDoList(data, E_NV_BLOCKED_SERVICE_CATEGORY, NV_GET);
    if (OK == status)
    {
        NvUtil_BufferToBlockedServiceCategory(data, blocked , EPGE_NV_MAX_BLOCKED_SERVICE_CATEGORIES);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetBlockedServiceCategoryList ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetBlockedServiceCategoryList()","Exit"));

    return status;
}

STATUS NVRAM_PutBlockedServiceCategoryList(_in_ NVRAM_SERVICE_CATEGORY * blocked)
{
    STATUS status = ERROR;
    BYTE data[SAFE_ARRAY_SIZE(BLOCKED_SERVICE_CATEGORY_LIST_SZ)]= {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutBlockedServiceCategoryList()","Entry"));

    NvUtil_BlockedServiceCategoryToBuffer(data, blocked , EPGE_NV_MAX_BLOCKED_SERVICE_CATEGORIES);
    status = NvRamActionDoList(data, E_NV_BLOCKED_SERVICE_CATEGORY, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutBlockedServiceCategoryList ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutBlockedServiceCategoryList()","Exit"));

    return status;
}

/*Reads wish list item information from nvram*/
STATUS NVRAM_GetWishList(_out_ NVRAM_WISH_LIST_ITEM *wish_list_item)
{
    STATUS  status = ERROR;
    BYTE data[SAFE_ARRAY_SIZE(NVRAM_WISHLIST_SZ)] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetWishList()","Entry"));

    status = NvRamActionDoList(data, E_NV_WISH_LIST, NV_GET);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetStartUpService ",
        "NvRamActionDoList status = %d [%d] ", status));

    if (status == OK)
    {
        NvUtil_BufferToWishListItem(data, wish_list_item, EPGE_NV_MAX_WISH_LIST_SIZE);
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetWishList ",
        "status =[%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetWishList()","Exit"));
    return status;
}

/*Writes wish list item information to nvram*/
STATUS NVRAM_PutWishList(_in_ NVRAM_WISH_LIST_ITEM *wish_list_item)
{
    STATUS status = ERROR;
    BYTE data[SAFE_ARRAY_SIZE(NVRAM_WISHLIST_SZ)] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutWishList()","Entry"));
    if (wish_list_item == NULL)
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"NVRAM_PutWishList ",
                "<NULL Parameters>"));
        return status;
    }

    NvUtil_WishListItemToBuffer(data, wish_list_item, EPGE_NV_MAX_WISH_LIST_SIZE);
    status = NvRamActionDoList(data, E_NV_WISH_LIST, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutWishList ",
        "status = [%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutWishList()","Exit"));
    return status;
}

/*Reads wish list item information from nvram*/
STATUS NVRAM_GetWishListItem(_out_ NVRAM_WISH_LIST_ITEM* wish_list_item, _in_ USHORT nv_idx)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_WISHLIST_ITEM_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetWishListItem()","Entry"));

    status = NvRamActionDo(data, E_NV_WISH_LIST, nv_idx, NV_GET);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetWishListItem ",
        "NvRamActionDo status = %d ", status));
    if (status == OK)
    {
        NvUtil_BufferToWishListItem(data, wish_list_item, SINGLE_ITEM_SIZE);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetWishListItem ",
        "status = [%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetWishListItem()","Exit"));
    return status;
}

/*Writes wish list item information to nvram*/
STATUS NVRAM_PutWishListItem(_in_ NVRAM_WISH_LIST_ITEM* wish_list_item, _in_ USHORT nv_idx)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_WISHLIST_ITEM_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutWishListItem()","Entry"));
    if (wish_list_item == NULL)
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"NVRAM_PutWishListItem ",
                "<NULL Parameters>"));
        return status;
    }

    NvUtil_WishListItemToBuffer (data, wish_list_item, SINGLE_ITEM_SIZE);
    status = NvRamActionDo (data, E_NV_WISH_LIST, nv_idx, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutWishListItem ",
        "NvRamActionDo status = [%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutWishListItem()","Exit"));
    return status;
}

/*  Gets the EPG preferred language settings data. */
STATUS NVRAM_GetEPGPrefLangSettings(_out_ NVRAM_EPG_PREF_LANG_SETTINGS *epg_pref_lang_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_EPG_PREF_LANG_SETTINGS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetEPGPrefLang()","Entry"));

    status = NvRamActionDo(data, E_NV_EPG_PREF_LANG_SETTINGS, BASE_INDEX, NV_GET);
    if (OK == status)
    {
       NvUtil_BufferToEpgPrefLangSettings(data, epg_pref_lang_settings);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetEPGPrefLang ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetEPGPrefLang()","Exit"));

    return status;
}

/*  Writes the EPG preferred language data  */
STATUS NVRAM_PutEPGPrefLangSettings(_in_ NVRAM_EPG_PREF_LANG_SETTINGS *epg_pref_lang_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_EPG_PREF_LANG_SETTINGS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutEPGPrefLang()","Entry"));

    NvUtil_EpgPrefLangSettingsToBuffer(data, epg_pref_lang_settings);
    status = NvRamActionDo(data, E_NV_EPG_PREF_LANG_SETTINGS , BASE_INDEX, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutEPGPrefLang ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutEPGPrefLang()","Exit"));

    return status;
}

#ifdef ENGINE_PVR_TO_DVRLITE_STACK_MIGRATION
STATUS NVRAM_GetPVRBookedProgramHistory(NVRAM_BOOKED_PROGRAM_HISTORY *booked,USHORT ppv_history_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_BOOKED_PROGRAM_HISTORY_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetPVRBookedProgramHistory()","Entry"));

    status = NvRamActionDo(data, E_NV_BOOKED_PROGRAM_HISTORY, ppv_history_index, NV_GET);
    if (status == OK)
    {
        NvUtil_BufferToBookedProgramHistory(data, booked);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetPVRBookedProgramHistory ","status [%d] ppv_history_index[%d] ",
            status, ppv_history_index));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetPVRBookedProgramHistory()","Exit"));

    return status;
}
#endif


#ifdef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
STATUS NVRAM_GetBookedProgram(_out_ NVRAM_BOOKED_PROGRAM *booked, _in_ USHORT nv_idx)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_BOOKED_PROGRAM_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetBookedProgram()","Entry"));

    status = NvRamActionDo(data, E_NV_BOOKED_PROGRAM, nv_idx, NV_GET);
    if (OK == status)
    {
        NvUtil_BufferToBookedProgram(data, booked);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetBookedProgram ","status [%d] nv_idx[%d] ",
        status, nv_idx));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetBookedProgram()","Exit"));

    return status;
}

STATUS NVRAM_PutBookedProgram(_in_ NVRAM_BOOKED_PROGRAM *booked, _in_ USHORT nv_idx)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_BOOKED_PROGRAM_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutBookedProgram()","Entry"));

    NvUtil_BookedProgramToBuffer(data, booked);
    status = NvRamActionDo(data, E_NV_BOOKED_PROGRAM, nv_idx, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutBookedProgram ","status [%d] nv_idx[%d] ",
        status, nv_idx));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutBookedProgram()","Exit"));

    return status;
}
#endif /* FEATURE_BOOKED_PROGRAMS_IN_NVRAM */


STATUS NVRAM_GetCurrencyFormat(_out_ NVRAM_CURRENCY_FORMAT *currency_format, _in_ UBYTE nv_idx)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_CURRENCY_FORMAT_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetCurrencyFormat()","Entry"));

    status = NvRamActionDo(data, E_NV_CURRENCY_FORMAT, nv_idx, NV_GET);
    if (OK == status)
    {
        NvUtil_BufferToCurrencyFormat(data, currency_format);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetCurrencyFormat ","status [%d] nv_idx[%d] ",
        status, nv_idx));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetCurrencyFormat()","Exit"));

    return status;
}

STATUS NVRAM_PutCurrencyFormat( _in_ NVRAM_CURRENCY_FORMAT *currency_format, _in_ UBYTE nv_idx)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_CURRENCY_FORMAT_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutCurrencyFormat()","Entry"));

    NvUtil_CurrencyFormatToBuffer(data, currency_format);
    status = NvRamActionDo(data, E_NV_CURRENCY_FORMAT, nv_idx, NV_PUT);


    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutCurrencyFormat ","status [%d] nv_idx[%d] ",
        status, nv_idx));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutCurrencyFormat()","Exit"));

    return status;
}

STATUS NVRAM_GetEPGBuffer(_out_ NVRAM_EPG_BUFFER *epg_buffer, _in_ USHORT nv_idx)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_EPG_BUFFER_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetEPGBuffer()","Entry"));

    status = NvRamActionDo(data, E_NV_EPG_BUFFER, nv_idx, NV_GET);
    if (OK == status)
    {
        NvUtil_BufferToEpgBuffer(data, epg_buffer);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetEPGBuffer ","status [%d] nv_idx[%d] ",
        status, nv_idx));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetEPGBuffer()","Exit"));

    return status;
}

STATUS NVRAM_PutEPGBuffer(_in_ NVRAM_EPG_BUFFER *epg_buffer, _in_ USHORT nv_idx)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_EPG_BUFFER_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutEPGBuffer()","Entry"));

    NvUtil_EpgBufferToBuffer(data, epg_buffer);
    status = NvRamActionDo(data, E_NV_EPG_BUFFER, nv_idx, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutEPGBuffer ","status [%d] nv_idx[%d] ",
        status, nv_idx));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutEPGBuffer()","Exit"));

    return status;
}

STATUS NVRAM_GetScartSettings(NVRAM_SCART_SETTINGS *scart_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_SCART_SETTINGS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetScartSettings()","Entry"));

    status = NvRamActionDo(data, E_NV_SCART_SETTINGS, BASE_INDEX, NV_GET);
    if (OK == status)
    {
        NvUtil_BufferToScartSettings(data, scart_settings);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetScartSettings ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetScartSettings()","Exit"));

    return status;
}

STATUS NVRAM_PutScartSettings(_in_ NVRAM_SCART_SETTINGS *scart_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_SCART_SETTINGS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutScartSettings()","Entry"));

    NvUtil_ScartSettingsToBuffer(data, scart_settings);
    status = NvRamActionDo(data, E_NV_SCART_SETTINGS, BASE_INDEX, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutScartSettings ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutScartSettings()","Exit"));

    return status;
}

STATUS NVRAM_PutSATCRConfig(_in_ NVRAM_SATCR_CONFIG* entry, _in_ USHORT nv_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_SATCR_CONFIG_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutSATCRConfig()","Entry"));

    NvUtil_SATCRConfigToBuffer(data, entry);
    status = NvRamActionDo(data, E_NV_SATCR_CONFIG, nv_index, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutSATCRConfig ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutSATCRConfig()","Exit"));

    return status;
}

STATUS NVRAM_GetSATCRConfig(NVRAM_SATCR_CONFIG* entry, _in_ USHORT nv_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_SATCR_CONFIG_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetSATCRConfig()","Entry"));

    status = NvRamActionDo(data, E_NV_SATCR_CONFIG, nv_index, NV_GET);
    if (OK == status)
    {
        NvUtil_BufferToSATCRConfig(data, entry);
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetSATCRConfig ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetSATCRConfig()","Exit"));

    return status;
}

#ifdef FEATURE_HDSUPPORT
STATUS NVRAM_GetHDSettings(_out_ NVRAM_HD_SETTINGS *nvram_hd_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_HD_SETTINGS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetHDSettings()","Entry"));

    status = NvRamActionDo(data, E_NV_HD_SETTINGS, BASE_INDEX, NV_GET);
    if (OK == status)
    {
        NvUtil_BufferToHDSettings(data, nvram_hd_settings);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetHDSettings ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetHDSettings()","Exit"));

    return status;
}

STATUS NVRAM_PutHDSettings(_in_ NVRAM_HD_SETTINGS *nvram_hd_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_HD_SETTINGS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutHDSettings()","Entry"));

    NvUtil_HDSettingsToBuffer(data, nvram_hd_settings);
    status = NvRamActionDo(data, E_NV_HD_SETTINGS, BASE_INDEX, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutHDSettings ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutHDSettings()","Exit"));

    return status;
}

STATUS NVRAM_SetActiveVideoOutputPorts(_in_ NVRAM_ACTIVE_VIDEO_OUTPUT_PORT *video_ports)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_ACTIVE_VIDEO_OUTPUT_PORT_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_SetActiveVideoOutputPorts()","Entry"));

    NvUtil_VideoOutputPortsToBuffer(video_ports, data);
    status = NvRamActionDo(data, E_NV_ACTIVE_VIDEO_OUTPUT_PORT, BASE_INDEX, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_SetActiveVideoOutputPorts : NvRamActionDo",
        "status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_SetActiveVideoOutputPorts()","Exit"));

    return status;
}

STATUS NVRAM_GetActiveVideoOutputPorts(_out_ NVRAM_ACTIVE_VIDEO_OUTPUT_PORT *video_ports)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_ACTIVE_VIDEO_OUTPUT_PORT_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetActiveVideoOutputPorts()","Entry"));

    status = NvRamActionDo(data, E_NV_ACTIVE_VIDEO_OUTPUT_PORT, BASE_INDEX, NV_GET);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetActiveVideoOutputPorts : NvRamActionDo",
        " status = %d ", status));
    if (OK == status)
    {
        NvUtil_BufferToVideoOutputPorts(data, video_ports);
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetActiveVideoOutputPorts()","Exit"));
    return status;
}


STATUS NVRAM_GetEDIDConfig(_out_ NVRAM_EDID_CONFIG *nvram_edid_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_EDID_CONFIG_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetEDIDConfig()","Entry"));

    status = NvRamActionDo(data, E_NV_EDID_CONFIG, BASE_INDEX, NV_GET);
    if (OK == status)
    {
        NvUtil_BufferToEDIDConfig(data, nvram_edid_settings);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetEDIDConfig ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetEDIDConfig()","Exit"));

    return status;
}

STATUS NVRAM_PutEDIDConfig(_in_ NVRAM_EDID_CONFIG *nvram_edid_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_EDID_CONFIG_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutEDIDConfig()","Entry"));

    NvUtil_EDIDConfigToBuffer(data, nvram_edid_settings);
    status = NvRamActionDo(data, E_NV_EDID_CONFIG, BASE_INDEX, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutEDIDConfig ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutEDIDConfig()","Exit"));

    return status;
}


STATUS NVRAM_PutPbitDCVideoMode(_in_ NVRAM_PBIT_DC_VIDEO_MODE *video_mode)
{
	STATUS status = ERROR;
	BYTE data[SAFE_ARRAY_SIZE(NVRAM_DEFAULT_PBIT_DC_VIDEO_MODE_SZ)] = {0};

	NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutPbitDCVideoMode()","Entry"));
    if (video_mode == NULL)
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"NVRAM_PutPbitDCVideoMode ",
            "<NULL Parameters>"));
        return status;
    }

    NvUtil_PbitDCVideoModeToBuffer(data, video_mode);
    status = NvRamActionDoList(data, E_NV_PBIT_DC_VIDEO_MODE, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutPbitDCVideoMode ",
            "video_mode [%d] status = [%d] ", video_mode->restore_video_mode, status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutPbitDCVideoMode()","Exit"));
    return status;
}

STATUS NVRAM_GetPbitDCVideoMode(_out_ NVRAM_PBIT_DC_VIDEO_MODE *video_mode)
{
	STATUS status = ERROR;
	BYTE data[SAFE_ARRAY_SIZE(NVRAM_DEFAULT_PBIT_DC_VIDEO_MODE_SZ)] = {0};

	NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetPbitDCVideoMode()","Entry"));
	if (video_mode == NULL)
	{
		NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"NVRAM_GetPbitDCVideoMode ",
			"<NULL Parameters>"));
		return status;
	}

	status = NvRamActionDoList(data, E_NV_PBIT_DC_VIDEO_MODE, NV_GET);

	if (status == OK)
	{
		NvUtil_BufferToPbitDCVideoMode(data, video_mode);
	}
	NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetPbitDCVideoMode ",
			"video_mode [%d] status = [%d] ", video_mode->restore_video_mode, status));

	NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetPbitDCVideoMode()","Exit"));
	return status;
}
#endif /* FEATURE_HDSUPPORT */

STATUS NVRAM_GetAudioControl(_out_ NVRAM_AUDIO_CONTROL * nvram_audio_control,
    _in_ USHORT nv_idx)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_AUDIO_CONTROL_SZ] = {0} ;

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetAudioControl()","Entry"));

     status = NvRamActionDo(data, E_NV_AUDIO_CONTROL, nv_idx, NV_GET);
    if (OK == status)
    {
       NvUtil_BufferToAudioControl(data, nvram_audio_control);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetAudioControl ","status [%d] nv_idx[%d] ",
        status, nv_idx));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetAudioControl()","Exit"));

    return status;
}

STATUS NVRAM_SetAudioControl(_in_ NVRAM_AUDIO_CONTROL *nvram_audio_control,
    _in_ USHORT nv_idx)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_AUDIO_CONTROL_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_SetAudioControl()","Entry"));

    NvUtil_AudioControlToBuffer(data, nvram_audio_control);
    status = NvRamActionDo(data, E_NV_AUDIO_CONTROL, nv_idx, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_SetAudioControl ","status [%d] nv_idx[%d] ",
        status, nv_idx));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_SetAudioControl()","Exit"));

    return status;
}

STATUS NVRAM_GetIPConfigControl(_out_ NVRAM_IPCONFIG_CONTROL *nvram_ip_config,
    _in_ USHORT nv_idx)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_IPCONFIG_CONTROL_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetIPConfigControl()","Entry"));

    status = NvRamActionDo(data, E_NV_IPCONFIG_CONTROL, nv_idx, NV_GET);

    if (OK == status)
    {
        NvUtil_BufferToIPConfigControl(data, nvram_ip_config);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetIPConfigControl ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetIPConfigControl()","Exit"));

    return status;
}

STATUS NVRAM_PutIPConfigControl(_in_ NVRAM_IPCONFIG_CONTROL *nvram_ip_config,
    _in_ USHORT nv_idx)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_IPCONFIG_CONTROL_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutIPConfigControl()","Entry"));

    NvUtil_IPConfigControlToBuffer(data, nvram_ip_config);
    status = NvRamActionDo(data, E_NV_IPCONFIG_CONTROL, nv_idx, NV_PUT);


    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutIPConfigControl ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutIPConfigControl()","Exit"));

    return status;
}

#ifdef FEATURE_AUTO_STANDBY
STATUS NVRAM_GetAutoStandbySettings(_out_ NVRAM_AUTO_STANDBY_SETTINGS * auto_standby_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_AUTO_STANDBY_SETTINGS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetAutoStandbySettings()","Entry"));

    status = NvRamActionDo(data, E_NV_AUTO_STANDBY_SETTINGS, BASE_INDEX, NV_GET);
    if (OK == status)
    {
        NvUtil_BufferToAutoStandbySettings(data, auto_standby_settings);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetAutoStandbySettings ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetAutoStandbySettings()","Exit"));

    return status;
}

STATUS NVRAM_PutAutoStandbySettings(_in_ NVRAM_AUTO_STANDBY_SETTINGS * auto_standby_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_AUTO_STANDBY_SETTINGS_SZ] ={0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutAutoStandbySettings()","Entry"));

    NvUtil_AutoStandbySettingsToBuffer(data, auto_standby_settings);
    status = NvRamActionDo(data, E_NV_AUTO_STANDBY_SETTINGS, BASE_INDEX, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutAutoStandbySettings ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutAutoStandbySettings()","Exit"));

    return status;
}
#endif

STATUS NVRAM_GetFrontEndConfiguration(_in_ USHORT nv_index,
                                                        _out_ NVRAM_FRONTEND_CONFIGURATION *nv_config)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_FRONTEND_CONFIG_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NVRAM_GetFrontEndConfiguration()","Entry"));

    status = NvRamActionDo(data, E_NV_FRONTEND_CONFIGURATION, nv_index, NV_GET);
    if (OK == status)
    {
        NvUtil_BufferToFrontEndConfiguration(data, nv_config);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "NVRAM_GetFrontEndConfiguration ","status [%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "NVRAM_GetFrontEndConfiguration()","Exit"));
    return status;
}

STATUS NVRAM_SetFrontEndConfiguration(_in_ USHORT nv_index,
                                                            _in_ NVRAM_FRONTEND_CONFIGURATION *nv_config)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_FRONTEND_CONFIG_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NVRAM_SetFrontEndConfiguration()","Entry"));

    NvUtil_FrontEndConfigurationToBuffer(data, nv_config);
    status = NvRamActionDo(data, E_NV_FRONTEND_CONFIGURATION, nv_index, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "NVRAM_SetFrontEndConfiguration ","status [%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "NVRAM_SetFrontEndConfiguration()","Exit"));

    return status;
}

STATUS NVRAM_GetNetworkConnectionPath(_in_ USHORT nv_index,
						 _out_ NVRAM_NETWORK_CONNECTION_PATH *nv_config)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_NETWORK_CONNECTION_PATH_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,
        "NVRAM_GetNetworkConnectionPath()","Entry"));

    status = NvRamActionDo(data, E_NV_NETWORK_CONNECTION_PATH, nv_index, NV_GET);
    if (OK == status)
    {
        NvUtil_BufferToNetworkConnectionPath(data, nv_config);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,
        "NVRAM_GetNetworkConnectionPath ","status [%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,
        "NVRAM_GetNetworkConnectionPath()","Exit"));
    return status;
}

STATUS NVRAM_SetNetworkConnectionPath(_in_ USHORT nv_index,
							 _in_ NVRAM_NETWORK_CONNECTION_PATH *nv_config)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_NETWORK_CONNECTION_PATH_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,
        "NVRAM_SetNetworkConnectionPath()","Entry"));

    NvUtil_NetworkConnectionPathToBuffer(data, nv_config);
    status = NvRamActionDo(data, E_NV_NETWORK_CONNECTION_PATH, nv_index, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,
        "NVRAM_SetNetworkConnectionPath ","status [%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,
        "NVRAM_SetNetworkConnectionPath()","Exit"));

    return status;
}


STATUS NVRAM_GetFrontEndType(_out_ NVRAM_FRONT_END_TYPE *nv_front_end_type)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_FRONT_END_TYPE_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetFrontEndType()","Entry"));

    status = NvRamActionDo(data, E_NV_FRONT_END_TYPE, BASE_INDEX, NV_GET);
    if (OK == status)
    {
        NvUtil_BufferToFrontEndType(data, nv_front_end_type);
    }


    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetFrontEndType ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetFrontEndType()","Exit"));

    return status;
}

STATUS NVRAM_PutFrontEndType(_in_ NVRAM_FRONT_END_TYPE *nv_front_end_type)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_FRONT_END_TYPE_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutFrontEndType()","Entry"));

    NvUtil_FrontEndTypeToBuffer(data, nv_front_end_type);
    status = NvRamActionDo(data, E_NV_FRONT_END_TYPE, BASE_INDEX, NV_PUT);


    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutFrontEndType ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutFrontEndType()","Exit"));

    return status;
}


/*  Gets the User Installed Mode */
STATUS NVRAM_GetInstallationMode(_out_ NVRAM_INSTALLATION_MODE *installed_mode)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_INSTALLED_MODE_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetInstallationMode()","Entry"));

    status = NvRamActionDo(data, E_NV_INSTALLATION_MODE, BASE_INDEX, NV_GET);
    if (OK == status )
    {
        NvUtil_BufferToInstalledMode(data, installed_mode);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetInstallationMode ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetInstallationMode()","Exit"));

    return status;
}

/*  Sets the User Installed Mode */
STATUS NVRAM_PutInstallationMode(_in_ NVRAM_INSTALLATION_MODE *installed_mode)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_INSTALLED_MODE_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutInstallationMode()","Entry"));

    NvUtil_InstalledModeToBuffer(data, installed_mode);
    status = NvRamActionDo(data, E_NV_INSTALLATION_MODE, BASE_INDEX, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutInstallationMode ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutInstallationMode()","Exit"));

    return status;
}


STATUS NVRAM_GetScreenSaverSettings(_out_ NVRAM_SCREENSAVER_SETTINGS* scr_saver_settings)
{
    STATUS status  = ERROR;
    BYTE data[NVRAM_SCREENSAVER_SETTINGS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetScreenSaverSettings()","Entry"));

    status = NvRamActionDo(data, E_NV_SCREENSAVER_SETTINGS, BASE_INDEX, NV_GET);
    if (OK == status)
    {
        NvUtil_BufferToScreenSaverSettings(data, scr_saver_settings);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetScreenSaverSettings ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetScreenSaverSettings()","Exit"));

    return status;
}

STATUS NVRAM_PutScreenSaverSettings(_in_ NVRAM_SCREENSAVER_SETTINGS* scr_saver_settings)
{
    STATUS status  = ERROR;
    BYTE data[NVRAM_SCREENSAVER_SETTINGS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutScreenSaverSettings()","Entry"));

    NvUtil_ScreenSaverSettingsToBuffer(data, scr_saver_settings);
    status = NvRamActionDo(data, E_NV_SCREENSAVER_SETTINGS, BASE_INDEX, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutScreenSaverSettings ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutScreenSaverSettings()","Exit"));

    return status;
}


STATUS NVRAM_PutUserProfileSetting(_in_ NVRAM_USER_PROFILE *user_profile, _in_ USHORT nv_idx)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_USER_PROFILE_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutUserProfileSetting()","Entry"));

    NvUtil_UserProfileSettingToBuffer(data, user_profile);
    status = NvRamActionDo(data, E_NV_USER_PROFILE, nv_idx, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutUserProfileSetting ","status [%d] nv_idx[%d] ",
        status, nv_idx));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutUserProfileSetting()","Exit"));

    return status;
}

STATUS NVRAM_GetUserProfileSetting(_out_ NVRAM_USER_PROFILE *user_profile, _in_ USHORT nv_idx)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_USER_PROFILE_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetUserProfileSetting()","Entry"));

    status = NvRamActionDo(data, E_NV_USER_PROFILE, nv_idx, NV_GET);
    if (OK == status)
    {
        NvUtil_BufferToUserProfileSetting(data, user_profile);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetUserProfileSetting ","status [%d] nv_idx[%d] ",
        status, nv_idx));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetUserProfileSetting()","Exit"));

    return status;
}

STATUS NVRAM_GetUserMonitoring(NVRAM_USER_MONITORING_DATA* user_monitoring)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_USER_MONITORING_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetUserMonitoring()","Entry"));

    status = NvRamActionDo(data, E_NV_USER_MONITORING, BASE_INDEX, NV_GET);
    if (OK == status)
    {
       NvUtil_BufferToUserMonitoring(data, user_monitoring);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetUserMonitoring ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetUserMonitoring()","Exit"));

    return status;
}

STATUS NVRAM_PutUserMonitoring(NVRAM_USER_MONITORING_DATA* user_monitoring)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_USER_MONITORING_SZ]={0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutUserMonitoring()","Entry"));

    NvUtil_UserMonitoringToBuffer(data, user_monitoring);
    status = NvRamActionDo(data, E_NV_USER_MONITORING, BASE_INDEX, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutUserMonitoring ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutUserMonitoring()","Exit"));

    return status;
}

STATUS NVRAM_PutCardPPVData(_in_ NVRAM_CARD_SLOT_PPVDATA *card_slot_ppvdata,
    _in_ USHORT slot_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_CARD_SLOT_PPVDATA_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutCardPPVData()","Entry"));

    NvUtil_CardPPVDataToBuffer(data, card_slot_ppvdata);
    status = NvRamActionDo(data, E_NV_CARD_SLOT_PPVDATA, slot_index, NV_PUT);


    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutCardPPVData ","status [%d] slot_index[%d] ",
        status, slot_index));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutCardPPVData()","Exit"));

    return status;
}

STATUS NVRAM_GetCardPPVData(_out_ NVRAM_CARD_SLOT_PPVDATA *card_slot_ppvdata,
    _in_ USHORT slot_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_CARD_SLOT_PPVDATA_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetCardPPVData()","Entry"));

    status = NvRamActionDo(data, E_NV_CARD_SLOT_PPVDATA, slot_index, NV_GET);
    if (OK == status)
    {
        NvUtil_BufferToCardPPVData(data, card_slot_ppvdata);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetCardPPVData ","status [%d] slot_index[%d] ",
        status, slot_index));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetCardPPVData()","Exit"));

    return status;
}

#ifdef FEATURE_PASSIVE_STANDBY
STATUS NVRAM_GetPassiveStandbySettings(_out_ NVRAM_PSB_SETTINGS *psb_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_PSB_SETTINGS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetPassiveStandbySettings()","Entry"));

    status = NvRamActionDo(data, E_NV_PSB_SETTINGS, BASE_INDEX, NV_GET);
    if (OK == status)
    {
        NvUtil_BufferToPassiveStandbySettings(data, psb_settings);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetPassiveStandbySettings ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetPassiveStandbySettings()","Exit"));

    return status;
}

STATUS NVRAM_PutPassiveStandbySettings(_in_ NVRAM_PSB_SETTINGS *psb_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_PSB_SETTINGS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutPassiveStandbySettings()","Entry"));

    NvUtil_PassiveStandbySettingsToBuffer(data, psb_settings);
    status = NvRamActionDo(data, E_NV_PSB_SETTINGS, BASE_INDEX, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutPassiveStandbySettings ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutPassiveStandbySettings()","Exit"));

    return status;
}
#endif

STATUS NVRAM_GetNetworkConfig(_out_ NVRAM_NETWORK_CONFIG* entry, USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_NETWORK_CONFIG_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetNetworkConfig()","Entry"));

    status = NvRamActionDo(data, E_NV_NETWORK_CONFIG, nvram_index, NV_GET);
    if (status == OK)
    {
        NvUtil_BufferToNetworkConfig(data, entry);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetNetworkConfig ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetNetworkConfig()","Exit"));

    return status;
}

STATUS NVRAM_PutNetworkConfig(NVRAM_NETWORK_CONFIG* entry, USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_NETWORK_CONFIG_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutNetworkConfig()","Entry"));

    NvUtil_NetworkConfigToBuffer(data, entry);
    status = NvRamActionDo(data, E_NV_NETWORK_CONFIG, nvram_index, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutNetworkConfig ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutNetworkConfig()","Exit"));

    return status;
}

STATUS NVRAM_GetNetworkInfo(_out_ NVRAM_NETWORK_INFO* entry, USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_NETWORK_INFO_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetNetworkInfo()","Entry"));

    status = NvRamActionDo(data, E_NV_NETWORK_INFO, nvram_index, NV_GET);
    if (status == OK)
    {
        NvUtil_BufferToNetworkInfo(data, entry);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetNetworkInfo ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetNetworkInfo()","Exit"));

    return status;
}

STATUS NVRAM_PutNetworkInfo(NVRAM_NETWORK_INFO* entry, USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_NETWORK_INFO_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutNetworkInfo()","Entry"));

    NvUtil_NetworkInfoToBuffer(data, entry);
    status = NvRamActionDo(data, E_NV_NETWORK_INFO, nvram_index, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutNetworkInfo ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutNetworkInfo()","Exit"));

    return status;
}

STATUS NVRAM_GetLNBConfig(NVRAM_LNB_CONFIG* entry, USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_LNB_CONFIG_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetLNBConfig()","Entry"));

    status = NvRamActionDo(data, E_NV_LNB_CONFIG, nvram_index, NV_GET);
    if (status == OK)
    {
        NvUtil_BufferToLNBConfig(data, entry);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetLNBConfig ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetLNBConfig()","Exit"));

    return status;
}

STATUS NVRAM_PutLNBConfig(NVRAM_LNB_CONFIG* entry, USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_LNB_CONFIG_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutLNBConfig()","Entry"));

    NvUtil_LNBConfigToBuffer(data, entry);
    status = NvRamActionDo(data, E_NV_LNB_CONFIG, nvram_index, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutLNBConfig ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutLNBConfig()","Exit"));

    return status;
}

STATUS NVRAM_GetLNBConnectionConfig(NVRAM_LNB_CONNECTION_CONFIG* nv_lnb_connection)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_LNB_CONNECTION_CONFIG_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetLNBConnectionConfig()","Entry"));

    status = NvRamActionDo(data, E_NV_LNB_CONNECTION_CONFIG, BASE_INDEX, NV_GET);
    if (OK == status)
    {
        NvUtil_BufferToLNBConnectionConfig(data,nv_lnb_connection);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetLNBConnectionConfig ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetLNBConnectionConfig()","Exit"));

    return status;
}

STATUS NVRAM_PutLNBConnectionConfig(NVRAM_LNB_CONNECTION_CONFIG* nv_lnb_connection)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_LNB_CONNECTION_CONFIG_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutLNBConnectionConfig()","Entry"));

    NvUtil_LNBConnectionConfigToBuffer(data,nv_lnb_connection);
    status = NvRamActionDo(data, E_NV_LNB_CONNECTION_CONFIG, BASE_INDEX, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutLNBConnectionConfig ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutLNBConnectionConfig()","Exit"));

    return status;
}


STATUS NVRAM_GetOtherNetworkServiceInfo(_out_ NVRAM_OTHER_NETWORK_SERVICE_INFO* serv_info)
{
    STATUS status = ERROR;
    BYTE data[OTHER_NW_SERV_LIST_SZ + 1] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetOtherNetworkServiceInfo()","Entry"));

    status = NvRamActionDoList(data, E_NV_OTHER_NETWORK_SERVICE_INFO, NV_GET);
    if (OK == status)
    {
        NvUtil_BufferToOtherNetworkServiceInfo(data,serv_info , EPGE_NV_MAX_OTHER_NETWORK_SERVICES);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutOtherNetworkServiceInfo ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetOtherNetworkServiceInfo()","Exit"));

    return status;
}

STATUS NVRAM_PutOtherNetworkServiceInfo(_in_ NVRAM_OTHER_NETWORK_SERVICE_INFO* serv_info)
{
    STATUS status = ERROR;
    BYTE data[OTHER_NW_SERV_LIST_SZ + 1] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutOtherNetworkServiceInfo()","Entry"));

    NvUtil_OtherNetworkServiceInfoToBuffer(data, serv_info , EPGE_NV_MAX_OTHER_NETWORK_SERVICES);
    status = NvRamActionDoList(data, E_NV_OTHER_NETWORK_SERVICE_INFO, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutOtherNetworkServiceInfo ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutOtherNetworkServiceInfo()","Exit"));

    return status;
}

STATUS NVRAM_GetOtherNetworkService(_out_ NVRAM_OTHER_NETWORK_SERVICE_INFO* serv_info, _in_ USHORT nv_idx)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_OTHER_NETWORK_SERVICE_INFO_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetOtherNetworkService()","Entry"));

    status = NvRamActionDo(data, E_NV_OTHER_NETWORK_SERVICE_INFO, nv_idx, NV_GET);
    if (OK == status)
    {
        NvUtil_BufferToOtherNetworkServiceInfo(data, serv_info, SINGLE_ITEM_SIZE);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetOtherNetworkService ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetOtherNetworkService()","Exit"));

    return status;
}

STATUS NVRAM_PutOtherNetworkService(_in_ NVRAM_OTHER_NETWORK_SERVICE_INFO* serv_info , _in_ USHORT nv_idx)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_OTHER_NETWORK_SERVICE_INFO_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutOtherNetworkService()","Entry"));

    NvUtil_OtherNetworkServiceInfoToBuffer(data, serv_info , SINGLE_ITEM_SIZE);
    status = NvRamActionDo(data, E_NV_OTHER_NETWORK_SERVICE_INFO, nv_idx, NV_PUT);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutOtherNetworkServiceInfo ","status [%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutOtherNetworkService()","Exit"));
    return status;
}

STATUS NVRAM_GetNITPassphrase(_out_ NVRAM_PASSPHRASE* nit_passphrase, _in_ USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_PASSPHRASE_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetNITPassphrase()","Entry"));

    status = NvRamActionDo(data, E_NV_NIT_PASSPHRASE, nvram_index, NV_GET);
    if (status == OK)
    {
        NvUtil_BufferToPassphrase(data, nit_passphrase);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetNITPassphrase ","  status = %d nvram_index [%d]", status, nvram_index));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetNITPassphrase()","Exit"));

    return status;
}

STATUS NVRAM_PutNITPassphrase(NVRAM_PASSPHRASE* nit_passphrase, _in_ USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_PASSPHRASE_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutNITPassphrase()","Entry"));

    NvUtil_PassphraseToBuffer(data, nit_passphrase);
    status = NvRamActionDo(data, E_NV_NIT_PASSPHRASE, nvram_index, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutNITPassphrase ","  status = %d nvram_index [%d]", status, nvram_index));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutNITPassphrase()","Exit"));

    return status;
}

STATUS NVRAM_GetBATPassphrase(_out_ NVRAM_PASSPHRASE* bat_passphrase, _in_ USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_PASSPHRASE_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetBATPassphrase()","Entry"));

    status = NvRamActionDo(data, E_NV_BAT_PASSPHRASE, nvram_index, NV_GET);
    if (status == OK)
    {
        NvUtil_BufferToPassphrase(data, bat_passphrase);
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetBATPassphrase ","  status = %d nvram_index [%d]", status, nvram_index));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetBATPassphrase()","Exit"));

    return status;
}

STATUS NVRAM_PutBATPassphrase(_in_ NVRAM_PASSPHRASE* bat_passphrase, _in_ USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_PASSPHRASE_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutBATPassphrase()","Entry"));

    NvUtil_PassphraseToBuffer(data, bat_passphrase);
    status = NvRamActionDo(data, E_NV_BAT_PASSPHRASE, nvram_index, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutBATPassphrase ","  status = %d nvram_index [%d]", status, nvram_index));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutBATPassphrase()","Exit"));

    return status;
}

#ifdef FEATURE_AUTO_FAVOURITES
STATUS NVRAM_GetAutoFavServiceSuppressionList(_out_ NVRAM_AUTO_FAV_SUPPRESED_SERVICE *suppressed_svc_list)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_AUTO_FAV_SVC_SUPPRESSION_LIST_SZ +1] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetAutoFavServiceSuppressionList()","Entry"));

    status = NvRamActionDoList(data, E_NV_AUTOFAV_SUPPRESSED_SVCS, NV_GET);
    if (OK == status)
    {
        NvUtil_BufferToAutoFavSuppressService(data, suppressed_svc_list ,
            EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_SERVICES);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetAutoFavServiceSuppressionList()"," status =[%d]", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetAutoFavServiceSuppressionList()","Exit"));

   return status;
}

STATUS NVRAM_PutAutoFavServiceSuppressionList(_in_ NVRAM_AUTO_FAV_SUPPRESED_SERVICE *suppressed_svc_list)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_AUTO_FAV_SVC_SUPPRESSION_LIST_SZ + 1] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutAutoFavServiceSuppressionList()","Entry"));

    NvUtil_AutoFavSuppressServiceToBuffer(data, suppressed_svc_list,
        EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_SERVICES);
    status = NvRamActionDoList(data, E_NV_AUTOFAV_SUPPRESSED_SVCS, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutAutoFavServiceSuppressionList()"," status =[%d]", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutAutoFavServiceSuppressionList()","Exit"));

   return status;
}

STATUS NVRAM_GetAutoFavSuppressService(_out_ NVRAM_AUTO_FAV_SUPPRESED_SERVICE *suppressed_svc ,
    _in_ USHORT idx)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_AUTO_FAV_SUPPRESED_SERVICE_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetAutoFavSuppressService()","Entry"));

    status = NvRamActionDo(data, E_NV_AUTOFAV_SUPPRESSED_SVCS, idx, NV_GET);
    if (OK == status)
    {
        NvUtil_BufferToAutoFavSuppressService(data, suppressed_svc, SINGLE_ITEM_SIZE);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetAutoFavSuppressService() ","status =[%d]", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetAutoFavSuppressService()","Exit"));

   return status;
}

STATUS NVRAM_PutAutoFavSuppressService(_in_ NVRAM_AUTO_FAV_SUPPRESED_SERVICE *suppressed_svc,
    _in_ USHORT idx)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_AUTO_FAV_SUPPRESED_SERVICE_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutAutoFavSuppressService()","Entry"));

    NvUtil_AutoFavSuppressServiceToBuffer(data, suppressed_svc, SINGLE_ITEM_SIZE);
    status = NvRamActionDo(data, E_NV_AUTOFAV_SUPPRESSED_SVCS, idx, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutAutoFavSuppressService()"," status =[%d]", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutAutoFavSuppressService()","Exit"));

   return status;
}

STATUS NVRAM_GetAutoFavGenreSuppressionList(_out_ NVRAM_AUTO_FAV_GENRE_SUPPRESSION_LIST *suppressed_genre_list)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_AUTO_FAV_GENRE_SUPPRESSION_LIST_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetAutoFavGenreSuppressionList()","Entry"));

    status = NvRamActionDo(data, E_NV_AUTOFAV_SUPPRESSED_GENRES, BASE_INDEX, NV_GET);
    if (OK == status)
    {
        NvUtil_BufferToAutoFavGenreSuppressionList(data, suppressed_genre_list);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetAutoFavGenreSuppressionList()"," status =[%d]", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetAutoFavGenreSuppressionList()","Exit"));

   return status;
}

STATUS NVRAM_PutAutoFavGenreSuppressionList(NVRAM_AUTO_FAV_GENRE_SUPPRESSION_LIST *suppressed_genre_list)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_AUTO_FAV_GENRE_SUPPRESSION_LIST_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutAutoFavGenreSuppressionList()","Entry"));

    NvUtil_AutoFavGenreSuppressionListToBuffer(data, suppressed_genre_list);
    status = NvRamActionDo(data, E_NV_AUTOFAV_SUPPRESSED_GENRES, BASE_INDEX, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutAutoFavGenreSuppressionList()"," status =[%d]", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutAutoFavGenreSuppressionList()","Exit"));

   return status;
}
#endif /* FEATURE_AUTO_FAVOURITES */

STATUS NVRAM_PutRegionInfo(_in_ NVRAM_REGION_INFO *region_info)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_REGION_INFO_SZ] ={0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutRegionInfo()","Entry"));

    NvUtil_RegionInfoToBuffer(data, region_info);
    status = NvRamActionDo(data, E_NV_REGION_INFO, BASE_INDEX, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutRegionInfo() ","status =[%d]", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutRegionInfo()","Exit"));

    return status;
}

STATUS NVRAM_GetRegionInfo(_out_ NVRAM_REGION_INFO *region_info)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_REGION_INFO_SZ] ={0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetRegionInfo()","Entry"));

    status = NvRamActionDo(data, E_NV_REGION_INFO, BASE_INDEX, NV_GET);
    if (OK == status)
    {
        NvUtil_BufferToRegionInfo(data, region_info);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetRegionInfo()"," status =[%d]", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetRegionInfo()","Exit"));

    return status;
}

#ifdef FEATURE_REMOTE_BOOKING
STATUS NVRAM_PutRemoteBookConfigList(_in_ NVRAM_REMOTE_BOOK_CONFIG *nv_remote_config)
{
    STATUS status = ERROR;
    BYTE data[REMOTE_BOOKING_LIST_SZ + 1] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutRemoteBookConfigList()","Entry"));

    NvUtil_RemoteBookConfigToBuffer(data, nv_remote_config,
        EPGE_NV_MAX_REMOTE_BOOKING);
    status = NvRamActionDoList(data, E_NV_REMOTE_BOOKING, NV_PUT);


    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutRemoteBookConfigList()"," status =[%d]", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutRemoteBookConfigList()","Exit"));

    return status;
}

STATUS NVRAM_GetRemoteBookConfigList(_out_ NVRAM_REMOTE_BOOK_CONFIG *nv_remote_config)
{
    STATUS status = ERROR;
    BYTE data[REMOTE_BOOKING_LIST_SZ +1] = {0} ;

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetRemoteBookConfigList()","Entry"));

    status = NvRamActionDoList(data, E_NV_REMOTE_BOOKING, NV_GET);
    if (OK == status)
    {
        NvUtil_BufferToRemoteBookConfig(data, nv_remote_config,
            EPGE_NV_MAX_REMOTE_BOOKING);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetRemoteBookConfigList()"," status =[%d]", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetRemoteBookConfigList()","Exit"));

    return status;
}

STATUS NVRAM_PutRemoteConfig(_in_ NVRAM_REMOTE_BOOK_CONFIG *nv_remote_config ,
    _in_ USHORT nv_idx)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_REMOTE_BOOKING_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutRemoteConfig()","Entry"));

    NvUtil_RemoteBookConfigToBuffer(data, nv_remote_config,
       SINGLE_ITEM_SIZE);
    status = NvRamActionDo(data, E_NV_REMOTE_BOOKING, nv_idx, NV_PUT);


    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutRemoteConfig() ","status =[%d]", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutRemoteConfig()","Exit"));

    return status;
}

STATUS NVRAM_GetRemoteConfig(_out_ NVRAM_REMOTE_BOOK_CONFIG *nv_remote_config,
    _in_ USHORT nv_idx)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_REMOTE_BOOKING_SZ] = {0} ;

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetRemoteConfig()","Entry"));

    status = NvRamActionDo(data, E_NV_REMOTE_BOOKING, nv_idx, NV_GET);
    if (OK == status)
    {
        NvUtil_BufferToRemoteBookConfig(data, nv_remote_config,
            SINGLE_ITEM_SIZE);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetRemoteConfig()"," status =[%d]", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetRemoteConfig()","Exit"));

    return status;
}
#endif /* FEATURE_REMOTE_BOOKING*/

STATUS NVRAM_GetPPCConfigParams(_out_ NVRAM_PPCCONFIG_PARAMS *nvram_ppc_config_params)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_PPCCONFIG_PARAMS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetPPCConfigParams()","Entry"));

    status = NvRamActionDo(data, E_NV_PPCCONFIG_PARAMS, BASE_INDEX, NV_GET);
   if (OK == status)
    {
        NvUtil_BufferToPPCConfigParams(data, nvram_ppc_config_params);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetPPCConfigParams()"," status =[%d]", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetPPCConfigParams()","Exit"));

    return status;
}

STATUS NVRAM_PutPPCConfigParams(_in_ NVRAM_PPCCONFIG_PARAMS *nvram_ppc_config_params)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_PPCCONFIG_PARAMS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutPPCConfigParams()","Entry"));

    NvUtil_PPCConfigParamsToBuffer(data, nvram_ppc_config_params);
    status = NvRamActionDo(data, E_NV_PPCCONFIG_PARAMS, BASE_INDEX, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutPPCConfigParams()"," status =[%d]", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutPPCConfigParams()","Exit"));

    return status;
}

STATUS NVRAM_GetBissConfigList(_out_ NVRAM_BISS_CONFIG *nvram_biss_config)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_BISS_CONFIG_LIST_SZ + 1] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetBissConfigList()","Entry"));

    status = NvRamActionDoList(data, E_NV_BISS_CONFIG, NV_GET);
    if (status == OK)
    {
        NvUtil_BufferToBissConfig(data, nvram_biss_config, EPGE_NV_MAX_BISS_WORDS);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetBissConfigList()"," status =[%d]", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetBissConfigList()","Exit"));

    return status;
}

STATUS NVRAM_PutBissConfigList(_in_ NVRAM_BISS_CONFIG *nvram_biss_config)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_BISS_CONFIG_LIST_SZ + 1] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutBissConfigList()","Entry"));

    NvUtil_BissConfigToBuffer(data, nvram_biss_config , EPGE_NV_MAX_BISS_WORDS);
    status = NvRamActionDoList(data, E_NV_BISS_CONFIG, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutBissConfigList"," status =[%d]", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutBissConfigList()","Exit"));

    return status;
}

STATUS NVRAM_GetBissConfig(_out_ NVRAM_BISS_CONFIG *nvram_biss_config ,
    _in_ USHORT nv_idx)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_BISS_CONFIG_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetBissConfig()","Entry"));

    status = NvRamActionDo(data, E_NV_BISS_CONFIG, nv_idx, NV_GET);
    if (status == OK)
    {
        NvUtil_BufferToBissConfig(data, nvram_biss_config, SINGLE_ITEM_SIZE);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetBissConfig"," status =[%d]", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetBissConfig()","Exit"));

    return status;
}

STATUS NVRAM_PutBissConfig(_in_ NVRAM_BISS_CONFIG *nvram_biss_config ,
    _in_ USHORT nv_idx)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_BISS_CONFIG_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutBissConfig()","Entry"));

    NvUtil_BissConfigToBuffer(data, nvram_biss_config , SINGLE_ITEM_SIZE);
    status = NvRamActionDo(data, E_NV_BISS_CONFIG, nv_idx, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutBissConfig() ","status =[%d]", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutBissConfig()","Exit"));

    return status;
}

#ifdef FEATURE_CALLER_ID_SUPPORT
STATUS NVRAM_PutCallerIDSettings(_in_ NVRAM_CALLER_ID_SETTINGS *nvram_caller_id_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_CALLER_ID_SETTINGS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutCallerIDSettings()","Entry"));

    NvUtil_CallerIDSettingsToBuffer(data,nvram_caller_id_settings);
    status = NvRamActionDo(data, E_NV_CALLER_ID, BASE_INDEX, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutCallerIDSettings()"," status =[%d]", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutCallerIDSettings()","Exit"));

    return status;
}

STATUS NVRAM_GetCallerIDSettings(_out_ NVRAM_CALLER_ID_SETTINGS *nvram_caller_id_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_CALLER_ID_SETTINGS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetCallerIDSettings()","Entry"));

    status = NvRamActionDo(data, E_NV_CALLER_ID, BASE_INDEX, NV_GET);
    if (status == OK)
    {
        NvUtil_BufferToCallerIDSettings(data, nvram_caller_id_settings);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetCallerIDSettings()"," status =[%d]", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetCallerIDSettings()","Exit"));

    return status;
}
#endif /* FEATURE_CALLER_ID_SUPPORT */

STATUS NVRAM_PutGirgitEMM(_in_ NVRAM_GIRGIT_EMM *nvram_girgit_emm, _in_ USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_GIRGIT_EMM_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutGirgitEMM()","Entry"));

    NvUtil_GirgitEMMToBuffer(data, nvram_girgit_emm);
    status = NvRamActionDo(data, E_NV_GIRGIT_EMM_CFG, nvram_index, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutGirgitEMM()"," status =[%d]", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutGirgitEMM()","Exit"));

    return status;
}

STATUS NVRAM_GetGirgitEMM(_out_ NVRAM_GIRGIT_EMM *nvram_girgit_emm, _in_ USHORT nvram_index)
{
     STATUS status = ERROR;
     BYTE data[NVRAM_GIRGIT_EMM_SZ] ={0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetGirgitEMM()","Entry"));

     status = NvRamActionDo(data, E_NV_GIRGIT_EMM_CFG, nvram_index, NV_GET);
     if (OK == status)
     {
         NvUtil_BufferToGirgitEMM(data, nvram_girgit_emm);
     }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetGirgitEMM()"," status =[%d]", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetGirgitEMM()","Exit"));

     return status;
}

STATUS NVRAM_PutDUCfg(_in_ NVRAM_DU_CFG *nvram_du_cfg)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_DU_CFG_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutDUCfg()","Entry"));

    NvUtil_DUCfgToBuffer(data, nvram_du_cfg);
    status = NvRamActionDo(data, E_NV_DU_CFG, BASE_INDEX, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutDUCfg()"," status =[%d]", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutDUCfg()","Exit"));

    return status;
}

STATUS NVRAM_GetDUCfg(_out_ NVRAM_DU_CFG *nvram_du_cfg)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_DU_CFG_SZ]={0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetDUCfg()","Entry"));

    status = NvRamActionDo(data, E_NV_DU_CFG, BASE_INDEX, NV_GET);
    if (OK == status)
    {
        NvUtil_BufferToDUCfg(data,nvram_du_cfg);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetDUCfg()"," status =[%d]", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetDUCfg()","Exit"));

    return status;
}

STATUS NVRAM_PutDUDiagnostics(_in_ NVRAM_DU_DIAGNOSTICS *nvram_du_diag)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_DU_DIAGNOSTICS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutDUDiagnostics()","Entry"));

    NvUtil_DUDiagnosticsToBuffer(data, nvram_du_diag);
    status = NvRamActionDo(data, E_NV_DU_DIAGNOSTICS, BASE_INDEX, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutDUDiagnostics()"," status =[%d]", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutDUDiagnostics()","Exit"));

    return status;
}

STATUS NVRAM_GetDUDiagnostics(_out_ NVRAM_DU_DIAGNOSTICS *nvram_du_diag)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_DU_DIAGNOSTICS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetDUDiagnostics()","Entry"));

    status = NvRamActionDo(data, E_NV_DU_DIAGNOSTICS, BASE_INDEX, NV_GET);
    if (OK == status)
    {
        NvUtil_BufferToDUDiagnostics(data, nvram_du_diag);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetDUDiagnostics()"," status =[%d]", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetDUDiagnostics()","Exit"));

    return status;
}

STATUS NVRAM_GetThemeInfo(_out_ NVRAM_THEME_INFO *nv_theme_info)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_THEME_INFO_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetThemeInfo()","Entry"));

    status = NvRamActionDo(data, E_NV_THEME_INFO, BASE_INDEX, NV_GET);
    if (OK == status)
    {
        NvUtil_BufferToThemeInfo(data, nv_theme_info);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetThemeInfo()"," status =[%d]", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetThemeInfo()","Exit"));

    return status;
}

STATUS NVRAM_PutThemeInfo(_in_ NVRAM_THEME_INFO *nv_theme_info)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_THEME_INFO_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutThemeInfo()","Entry"));

    NvUtil_ThemeInfoToBuffer(data, nv_theme_info);
    status = NvRamActionDo(data, E_NV_THEME_INFO, BASE_INDEX, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutThemeInfo()"," status =[%d]", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutThemeInfo()","Exit"));

    return status;
}

#ifdef FEATURE_PLUGGABLE_DEVICE
STATUS NVRAM_GetStorageDeviceList(_out_ NVRAM_STORAGE_DEVICE *nv_storage_device_list)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_STORAGE_DEVICE_LIST_SZ + 1] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetStorageDeviceList()","Entry"));

    status = NvRamActionDoList(data, E_NV_STORAGE_DEVICE_INFO, NV_GET);
    if (OK == status)
    {
        NvUtil_BufferToStorageDeviceinfo(data, nv_storage_device_list, EPGE_NV_MAX_STORAGE_DEVICE);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetStorageDeviceList()"," status =[%d]", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetStorageDeviceList()","Exit"));

    return status;
}

STATUS NVRAM_SetStorageDeviceList(_in_ NVRAM_STORAGE_DEVICE *nv_storage_device_list)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_STORAGE_DEVICE_LIST_SZ + 1] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_SetStorageDeviceList()","Entry"));

    NvUtil_StorageDeviceInfoToBuffer(data, nv_storage_device_list, EPGE_NV_MAX_STORAGE_DEVICE);
    status = NvRamActionDoList(data, E_NV_STORAGE_DEVICE_INFO, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_SetStorageDeviceList()"," status =[%d]", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_SetStorageDeviceList()","Exit"));

    return status;
}

STATUS NVRAM_GetStorageDevice(_out_ NVRAM_STORAGE_DEVICE *nv_storage_device , USHORT idx )
{
    STATUS status = ERROR;
    BYTE data[NVRAM_STORAGE_DEVICE_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetStorageDeviceList()","Entry"));

    status = NvRamActionDo(data, E_NV_STORAGE_DEVICE_INFO, idx, NV_GET);
    if (OK == status)
    {
        NvUtil_BufferToStorageDeviceinfo(data, nv_storage_device, SINGLE_ITEM_SIZE);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetStorageDeviceList()"," status =[%d]", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetStorageDeviceList()","Exit"));

    return status;
}

STATUS NVRAM_SetStorageDevice(_in_ NVRAM_STORAGE_DEVICE *nv_storage_device, USHORT idx)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_STORAGE_DEVICE_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_SetStorageDeviceList()","Entry"));

    NvUtil_StorageDeviceInfoToBuffer(data, nv_storage_device, SINGLE_ITEM_SIZE);
    status = NvRamActionDo(data, E_NV_STORAGE_DEVICE_INFO, idx, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_SetStorageDeviceList()"," status =[%d]", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_SetStorageDeviceList()","Exit"));

    return status;
}

STATUS NVRAM_GetStorageDeviceControl(_out_ NVRAM_STORAGE_DEVICE_CONTROL *nv_storage_device_control)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_STORAGE_DEVICE_CONTROL_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetStorageDeviceControl()","Entry"));

    status = NvRamActionDo(data, E_NV_STORAGE_DEVICE_CONTROL, BASE_INDEX, NV_GET);
    if (OK == status)
    {
       NvUtil_BufferToStorageDeviceControl(data, nv_storage_device_control);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetStorageDeviceControl()"," status =[%d]", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetStorageDeviceControl()","Exit"));

    return status;
}

STATUS NVRAM_PutStorageDeviceControl(_in_ NVRAM_STORAGE_DEVICE_CONTROL *nv_storage_device_control)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_STORAGE_DEVICE_CONTROL_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutStorageDeviceControl()","Entry"));

    NvUtil_StorageDeviceControlToBuffer(data, nv_storage_device_control);
    status = NvRamActionDo(data, E_NV_STORAGE_DEVICE_CONTROL, BASE_INDEX, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutStorageDeviceControl()"," status =[%d]", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutStorageDeviceControl()","Exit"));

    return status;
}
#endif/* FEATURE_PLUGGABLE_DEVICE */

#if defined(FEATURE_SELECT_NETWORK_INTERFACE)  || defined(FEATURE_NW_USER_PREF_WITHOUT_REBOOT)
STATUS NVRAM_GetReturnPathConfiguration(_out_ NVRAM_RETURNPATH_CONFIG *nvram_retpath_config)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_RETURNPATH_CONFIG_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetReturnPathConfiguration()","Entry"));

    status = NvRamActionDo(data, E_NV_RETURNPATH_CONFIG, BASE_INDEX, NV_GET);
    if (OK == status)
    {
         NvUtil_BufferToReturnPathConfiguration(data, nvram_retpath_config);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetReturnPathConfiguration()"," status =[%d]", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetReturnPathConfiguration()","Exit"));

    return status;
}

STATUS NVRAM_PutReturnPathConfiguration(_in_ NVRAM_RETURNPATH_CONFIG *nvram_retpath_config)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_RETURNPATH_CONFIG_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutReturnPathConfiguration()","Entry"));

    NvUtil_ReturnPathConfigurationToBuffer(data, nvram_retpath_config);
    status = NvRamActionDo(data, E_NV_RETURNPATH_CONFIG, BASE_INDEX, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutReturnPathConfiguration()"," status =[%d]", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutReturnPathConfiguration()","Exit"));

    return status;
}
#endif /*FEATURE_SELECT_NETWORK_INTERFACE */

#ifdef FEATURE_IP_SUPPORT
/*  Gets the OIG server info data   */
STATUS NVRAM_GetOCTserverInfo( _out_ NVRAM_OCT_SERVER_INFO *serverInfo, _in_ USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_OCT_SERVER_INFO_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetOCTserverInfo()","Entry"));

    status = NvRamActionDo(data, E_NV_OCT_SERVER_INFO, nvram_index, NV_GET);
    if (OK == status)
    {
        NvUtil_BufferToOCTserverInfo(data, serverInfo);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetOCTserverInfo()"," status =[%d]", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetOCTserverInfo()","Exit"));

    return status;
}

/*  Sets the OIG server info data   */
STATUS NVRAM_PutOCTserverInfo(_in_ NVRAM_OCT_SERVER_INFO *serverInfo, _in_ USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_OCT_SERVER_INFO_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutOCTserverInfo()","Entry"));

    NvUtil_OCTserverInfoToBuffer(data, serverInfo);
    status = NvRamActionDo(data, E_NV_OCT_SERVER_INFO, nvram_index, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutOCTserverInfo()"," status =[%d]", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutOCTserverInfo()","Exit"));

    return status;
}
#endif /* FEATURE_IP_SUPPORT */

/*  Gets the entry point data   */
STATUS NVRAM_GetEntryPoint(NVRAM_ENTRY_POINT* entry, USHORT nvram_index)
{
    STATUS status         = ERROR;
    BYTE   data[NVRAM_ENTRY_POINT_SZ]={0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetEntryPoint()","Entry"));

    status = NvRamActionDo(data, E_NV_ENTRY_POINT, nvram_index, NV_GET);
    if (status == OK)
    {
        NvUtil_BufferToEntryPoint(data, entry);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetEntryPoint()"," status =[%d]", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetEntryPoint()","Exit"));

    return status;
}

/*  Sets the entry point data   */
STATUS NVRAM_PutEntryPoint(NVRAM_ENTRY_POINT* entry, USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_ENTRY_POINT_SZ]={0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutEntryPoint()","Entry"));


    NvUtil_EntryPointToBuffer(data, entry);
    status = NvRamActionDo(data, E_NV_ENTRY_POINT, nvram_index, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutEntryPoint()"," status =[%d]", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutEntryPoint()","Exit"));

    return status;
}

STATUS NVRAM_GetSecondaryPinControl(
    _out_ NVRAM_SECONDARY_PIN_CONTROL *nv_secondary_pin_control,
    _in_ USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_SECONDARY_PIN_CONTROL_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetSecondaryPinControl()","Entry"));

    status = NvRamActionDo(data, E_NV_SECONDARY_PIN_CONTROL, nvram_index, NV_GET);
    if (OK == status)
    {
        NvUtil_BufferToSecondaryPinControl(data, nv_secondary_pin_control);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetSecondaryPinControl()"," status =[%d]", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetSecondaryPinControl()","Exit"));

    return status;
}

STATUS NVRAM_PutSecondaryPinControl( _in_ NVRAM_SECONDARY_PIN_CONTROL *nv_sec_pin_control,
    _in_ USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_SECONDARY_PIN_CONTROL_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutSecondaryPinControl()","Entry"));

    NvUtil_SecondaryPinControlToBuffer(data, nv_sec_pin_control);
    status = NvRamActionDo(data, E_NV_SECONDARY_PIN_CONTROL, nvram_index, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutSecondaryPinControl()"," status =[%d]", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutSecondaryPinControl()","Exit"));

    return status;
}


STATUS NVRAM_PutPinControl(_in_ USHORT nv_index, _in_ NVRAM_PIN_CONTROL* entry)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_PIN_CONTROL_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutPinControl()","Entry"));

    NvUtil_PinControlToBuffer(data, entry);
    status = NvRamActionDo(data, E_NV_PIN_CONTROL, nv_index, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutPinControl()"," status =[%d]", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutPinControl()","Exit"));

    return status;
}

STATUS NVRAM_GetPinControl(_in_ USHORT nv_index, _out_ NVRAM_PIN_CONTROL* entry)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_PIN_CONTROL_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetPinControl()","Entry"));

    status = NvRamActionDo(data, E_NV_PIN_CONTROL, nv_index, NV_GET);
    if (OK == status)
    {
        NvUtil_BufferToPinControl(data, entry);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetPinControl()"," status =[%d]", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetPinControl()","Exit"));

    return status;
}

STATUS NVRAM_PutHomeTSRef(_in_ NVRAM_HOME_TS_REF *nvram_ts_ref, _in_ USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_HOME_TS_REF_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutHomeTSRef()","Entry"));

    NvUtil_HomeTSRefToBuffer(data,nvram_ts_ref);
    status = NvRamActionDo(data, E_NV_HOME_TS_REF, nvram_index, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutHomeTSRef()"," status =[%d]", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutHomeTSRef()","Exit"));

    return status;
}


STATUS NVRAM_GetHomeTSRef(_out_ NVRAM_HOME_TS_REF *nvram_ts_ref, _in_ USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_HOME_TS_REF_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetHomeTSRef()","Entry"));

    status = NvRamActionDo(data, E_NV_HOME_TS_REF, nvram_index, NV_GET);
    if (OK == status)
    {
        NvUtil_BufferToHomeTSRef(data, nvram_ts_ref);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetHomeTSRef()"," status =[%d]", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetHomeTSRef()","Exit"));

    return status;
}

STATUS NVRAM_GetBookedProgramHistory(NVRAM_BOOKED_PROGRAM_HISTORY *booked,
    USHORT ppv_history_index)
{
    STATUS status         = ERROR;
#ifndef FEATURE_BOOKED_PROGRAMS_IN_NVRAM

    BYTE data[NVRAM_BOOKED_PROGRAM_HISTORY_SZ] = {0};

    status = NvRamActionDo(data, E_NV_BOOKED_PROGRAM_HISTORY, ppv_history_index, NV_GET);
    if (status == OK)
    {
        NvUtil_BufferToBookedProgramHistory(data, booked);
    }

#else

    NVRAM_BOOKED_PROGRAM bookedProg = {0};

    status = NVRAM_GetBookedProgram(&bookedProg, ppv_history_index);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetBookedProgramHistory ","NVRAM_GetBookedProgram : status = %d", status));
    if (status == OK)
    {
        /*Identify content_type based on booking_flags */
        switch(bookedProg.booking_flags)
        {
        case STORAGE_XTV_BOOKING_TYPE_LEGACY_VOD:
            /*This is for identifying VOD bookings done with legacy code.
            Please see the enumeration XTV_BOOKING_TYPE in xtvsim.h for more details*/
        case STORAGE_XTV_BOOKING_TYPE_VOD:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetBookedProgramHistory"," NV_PPV_HISTORY_CONTENT_TYPE_VOD"));
            booked->content_type = NV_PPV_HISTORY_CONTENT_TYPE_VOD;
            break;

        case STORAGE_XTV_BOOKING_TYPE_CONTENT_DOWNLOAD:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetBookedProgramHistory","XTV_BOOKING_TYPE_CONTENT_DOWNLOAD"));
            booked->content_type = NV_PPV_HISTORY_CONTENT_TYPE_PDL;
            break;

        case STORAGE_XTV_BOOKING_TYPE_GROUP:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetBookedProgramHistory","STORAGE_XTV_BOOKING_TYPE_GROUP"));
            booked->content_type = NV_PPV_HISTORY_CONTENT_TYPE_GROUP;
            break;

        case STORAGE_XTV_BOOKING_TYPE_GROUP_BUY_TO_OWN:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetBookedProgramHistory","STORAGE_XTV_BOOKING_TYPE_GROUP_BUY_TO_OWN"));
            booked->content_type = NV_PPV_HISTORY_CONTENT_TYPE_GROUP_BUY_TO_OWN;
            break;

        case STORAGE_XTV_BOOKING_TYPE_GROUP_ISU:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetBookedProgramHistory","STORAGE_XTV_BOOKING_TYPE_GROUP_ISU"));
            booked->content_type = NV_PPV_HISTORY_CONTENT_TYPE_GROUP_ISU;
            break;

        case STORAGE_XTV_BOOKING_TYPE_BUY_TO_OWN:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetBookedProgramHistory","STORAGE_XTV_BOOKING_TYPE_BUY_TO_OWN"));
            booked->content_type = NV_PPV_HISTORY_CONTENT_TYPE_BUY_TO_OWN;
            break;

        case STORAGE_XTV_BOOKING_TYPE_UNKNOWN:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetBookedProgramHistory"," NVRAM_ILLEGAL_CONTENT"));
            booked->content_type = NVRAM_ILLEGAL_CONTENT;
            break;

        default:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetBookedProgramHistory"," NV_PPV_HISTORY_CONTENT_TYPE_PPV"));
            booked->content_type = NV_PPV_HISTORY_CONTENT_TYPE_PPV;
            break;
        }

        if ((booked->content_type == NV_PPV_HISTORY_CONTENT_TYPE_VOD)||
            (booked->content_type == NV_PPV_HISTORY_CONTENT_TYPE_BUY_TO_OWN)||
            (booked->content_type == NV_PPV_HISTORY_CONTENT_TYPE_PDL))
        {
#ifdef ENABLE_LP64_SUPPORT
            booked->program_id =(int32_t)((bookedProg.event_ref.service_id<<16) + bookedProg.event_ref.event_id);
#else
            booked->program_id =((bookedProg.event_ref.service_id<<16) + bookedProg.event_ref.event_id);
#endif
            booked->catalog_id  = bookedProg.event_ref.transport_stream_id;
        }
        else if ((booked->content_type == NV_PPV_HISTORY_CONTENT_TYPE_PPV) ||
                 (booked->content_type == NV_PPV_HISTORY_CONTENT_TYPE_GROUP_BUY_TO_OWN) ||
                 (booked->content_type == NV_PPV_HISTORY_CONTENT_TYPE_GROUP) ||
                 (booked->content_type == NV_PPV_HISTORY_CONTENT_TYPE_GROUP_ISU))
        {
            /* Assign Dummy Valid values to program_id & catalog_id.
            The actual values of these variables are not required in this case
            and hence were not saved in NVRAM as well
            For content Type: GROUP, Program Id & Catalog Id won't be available
            Hence assigning the dummy values */
            booked->program_id = NV_VALID_PROGRAM_ID;
            booked->catalog_id = NV_VALID_CATALOG_ID;
        }
        else
        {
            booked->program_id = NVRAM_ILLEGAL_PROGRAM_ID;
            booked->catalog_id = NVRAM_ILLEGAL_CATALOG_ID;
        }

        booked->currency_format_num = bookedProg.currency_format_num;
        booked->price_value = bookedProg.price_value;
        booked->_inuse_and_checksum = bookedProg._inuse_and_checksum;

        memcpy(booked->event_name, bookedProg.event_name, EPGE_NV_MAX_EVENT_NAME_SIZE);
        memcpy(booked->ex_purchase_data, bookedProg.extra_data, EPGE_NV_EXTENDED_PURCHASE_BUFFER_SIZE);
    }
#endif

    return status;
}


STATUS
NVRAM_PutBookedProgramHistory(NVRAM_BOOKED_PROGRAM_HISTORY*booked,
                              USHORT ppv_history_index, DVB_EVENT_REF *dvb_event_ref)
{
    STATUS status         = ERROR;
#ifndef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
    BYTE   data[NVRAM_BOOKED_PROGRAM_HISTORY_SZ] = {0};

    NvUtil_BookedProgramHistoryToBuffer(data, booked);
    status = NvRamActionDo(data, E_NV_BOOKED_PROGRAM_HISTORY, ppv_history_index, NV_PUT);

#else
    NVRAM_BOOKED_PROGRAM bookedProg = {0};

    status = NVRAM_GetBookedProgram(&bookedProg, ppv_history_index);
    switch(booked->content_type)
    {
    case NV_PPV_HISTORY_CONTENT_TYPE_VOD:
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutBookedProgramHistory"," NV_PPV_HISTORY_CONTENT_TYPE_VOD"));
        bookedProg.booking_flags = STORAGE_XTV_BOOKING_TYPE_VOD;
        break;

    case NV_PPV_HISTORY_CONTENT_TYPE_PDL:
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutBookedProgramHistory"," NV_PPV_HISTORY_CONTENT_TYPE_PDL"));
        bookedProg.booking_flags = STORAGE_XTV_BOOKING_TYPE_CONTENT_DOWNLOAD;
        break;

    case NV_PPV_HISTORY_CONTENT_TYPE_PPV:
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutBookedProgramHistory"," NV_PPV_HISTORY_CONTENT_TYPE_PDL"));
        /*
        * If the content type is PPV and the booking_flags is not set
        * then purchase is called before booking done. So setting the
        * booking_flags as XTV_BOOK_FOR_HISTORY. We should not override
        * the already set booking_flags and so checked for XTV_BOOKING_TYPE_UNKNOWN.
        */
        if (bookedProg.booking_flags == STORAGE_XTV_BOOKING_TYPE_UNKNOWN)
        {
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutBookedProgramHistory"," booking_flags set to XTV_BOOK_FOR_HISTORY"));
            bookedProg.booking_flags = STORAGE_XTV_BOOK_FOR_HISTORY;
        }
        break;

    case NV_PPV_HISTORY_CONTENT_TYPE_GROUP:
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutBookedProgramHistory"," NV_PPV_HISTORY_CONTENT_TYPE_GROUP"));
        bookedProg.booking_flags = STORAGE_XTV_BOOKING_TYPE_GROUP;
        break;

    case NV_PPV_HISTORY_CONTENT_TYPE_GROUP_BUY_TO_OWN:
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutBookedProgramHistory"," NV_PPV_HISTORY_CONTENT_TYPE_GROUP_BUY_TO_OWN"));
        bookedProg.booking_flags = STORAGE_XTV_BOOKING_TYPE_GROUP_BUY_TO_OWN;
        break;

    case NV_PPV_HISTORY_CONTENT_TYPE_GROUP_ISU:
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutBookedProgramHistory"," NV_PPV_HISTORY_CONTENT_TYPE_GROUP_ISU"));
        bookedProg.booking_flags = STORAGE_XTV_BOOKING_TYPE_GROUP_ISU;
        break;

    case NV_PPV_HISTORY_CONTENT_TYPE_BUY_TO_OWN:
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutBookedProgramHistory"," NV_PPV_HISTORY_CONTENT_TYPE_BUY_TO_OWN"));
        bookedProg.booking_flags = STORAGE_XTV_BOOKING_TYPE_BUY_TO_OWN;
        break;

    case NVRAM_ILLEGAL_CONTENT:
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutBookedProgramHistory"," NVRAM_ILLEGAL_CONTENT"));
        bookedProg.booking_flags = STORAGE_XTV_BOOKING_TYPE_UNKNOWN;
        break;

    default:
        break;
    }

    if ((bookedProg.booking_flags == STORAGE_XTV_BOOKING_TYPE_VOD)||
        (bookedProg.booking_flags == STORAGE_XTV_BOOKING_TYPE_CONTENT_DOWNLOAD))
    {
        bookedProg.event_ref.event_id   =(USHORT) (booked->program_id&0xFFFF);         /*Lowre 2 byte*/
        bookedProg.event_ref.service_id = (USHORT)((booked->program_id&0xFFFF0000)>>16);    /*Higher 2 byte*/
        bookedProg.event_ref.transport_stream_id    = booked->catalog_id;
    }
    else if(bookedProg.booking_flags == STORAGE_XTV_BOOK_FOR_HISTORY)
    {
        /*
        Book future PPV event for record and during next strategy change PPV
        event will not be found in XTVProgIDList, & call to get the NVRAM slot
        by comparing PPV event ref & event ref of each PPV nvram slot fails as
        event ref will not be stored in nvram when event booked for record. So
        event_ref will be updated for PPV also.
        */
        bookedProg.event_ref = *dvb_event_ref;
    }

    bookedProg.currency_format_num = booked->currency_format_num;
    bookedProg.price_value = booked->price_value;
    bookedProg._inuse_and_checksum = booked->_inuse_and_checksum;

    memcpy(bookedProg.event_name, booked->event_name, EPGE_NV_MAX_EVENT_NAME_SIZE);
    memcpy(bookedProg.extra_data, booked->ex_purchase_data, EPGE_NV_EXTENDED_PURCHASE_BUFFER_SIZE);

    status = NVRAM_PutBookedProgram(&bookedProg, ppv_history_index);
#endif
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutBookedProgramHistory()","Exit"));
    return status;
}


STATUS NVRAM_GetSecondaryPinControlNvIndex(_in_ PIN_CONTROL_ITEM_ID pin_item_id,
    _out_ USHORT *nv_index)
{
    STATUS status = ERROR;
    USHORT counter = 0;
    PIN_CONTROL_ITEM_ID *item_id = NULL;
    USHORT no_of_item_ids = 0;
    NV_ITEM_DESC nvram_desc = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetSecondaryPinControlNVIndex()","Entry"));

    if (NULL == nv_index)
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetSecondaryPinControlNVIndex ","nv_index is NULL "));
        return status;
    }

    CLIENT_GetSecondaryPinControlItemOrder(&no_of_item_ids, (void**)&item_id);

    for (counter = 0; counter < no_of_item_ids; ++counter)
    {
        if (item_id[counter] == pin_item_id)
        {
            break;
        }
    }

    if (counter < no_of_item_ids)
    {
        status = NVRAM_GetDescriptorByItemID(E_NV_SECONDARY_PIN_CONTROL,
            &nvram_desc);

        if (counter < nvram_desc.no_of_rec)
        {
            *nv_index = counter;
            status = OK;
        }
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetSecondaryPinControlNVIndex "," return status[%d]", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetSecondaryPinControlNVIndex()","Exit"));

    return status;
}

STATUS NVRAM_GetMediaControl(NVRAM_MEDIA_CONTROL *media_control)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_MEDIA_CONTROL_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetMediaControl","Entry"));

    status = NvRamActionDo(data, E_NV_MEDIA_CONTROL, BASE_INDEX, NV_GET);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetMediaControl"," NvRamActionDo status=[%d] ", status));
    if (status == OK)
    {
        NvUtil_BufferToMediaControl(data, media_control);
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetMediaControl()","Exit"));
    return status;
}

STATUS NVRAM_PutMediaControl(NVRAM_MEDIA_CONTROL *media_control)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_MEDIA_CONTROL_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutMediaControl()","Entry"));

    NvUtil_MediaControlToBuffer(data, media_control);
    status = NvRamActionDo(data, E_NV_MEDIA_CONTROL, BASE_INDEX, NV_PUT);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutMediaControl"," NvRamActionDo status=[%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutMediaControl()","Exit"));
    return status;
}

STATUS NVRAM_PutEPGServiceListInfo(_in_ NVRAM_EPG_SERVICE_LIST_INFO *list_info, _in_ UBYTE nv_index)
{
    STATUS status  = ERROR;
    BYTE data[NVRAM_EPG_SERVICE_LIST_INFO_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutEPGServiceListInfo()","Entry"));

    NvUtil_EPGServiceListInfoToBuffer(data, list_info);

    status = NvRamActionDo(data, E_NV_EPG_SRV_LIST_INFO, nv_index, NV_PUT);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutEPGServiceListInfo "," NvRamActionDo status = %d ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutEPGServiceListInfo()","Exit"));

    return status;
}

STATUS NVRAM_GetEPGServiceListInfo(_out_ NVRAM_EPG_SERVICE_LIST_INFO* list_info, _in_ UBYTE nv_index)
{
    STATUS status  = ERROR;
    BYTE data[NVRAM_EPG_SERVICE_LIST_INFO_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetEPGServiceListInfo()","Entry"));

    status = NvRamActionDo(data, E_NV_EPG_SRV_LIST_INFO, nv_index, NV_GET);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetEPGServiceListInfo"," NvRamActionDo status=[%d] ", status));

    if (status == OK)
    {
        NvUtil_BufferToEPGServiceListInfo(data, list_info);
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetEPGServiceListInfo()","Exit"));
    return status;
}

STATUS NVRAM_GetStartUpService(_out_ NVRAM_STARTUP_SERVICE *starup_service)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_STARTUP_SERVICE_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE," NVRAM_GetStartUpService ","Entry"));

    status = NvRamActionDo(data, E_NV_STARTUP_SERVICE, BASE_INDEX, NV_GET);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetStartUpService "," NvRamActionDo status = %d ", status));
    if (status == OK)
    {
        NvUtil_BufferToStartupService(data, starup_service);
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NVRAM_GetStartUpService ","Exit"));

    return status;
}

STATUS NVRAM_PutStartUpService(_in_ NVRAM_STARTUP_SERVICE *starup_service)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_STARTUP_SERVICE_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE," NVRAM_PutStartUpService ","Entry"));

    NvUtil_StartupServiceToBuffer(starup_service, data);
    status = NvRamActionDo(data, E_NV_STARTUP_SERVICE, BASE_INDEX, NV_PUT);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutStartUpService "," NvRamActionDo status = %d ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NVRAM_PutStartUpService ","Exit"));

    return status;
}

STATUS NVRAM_GetStartUpServiceEx(_out_ NVRAM_STARTUP_SERVICE_EX *startup_service_ex)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_STARTUP_SERVICE_EX_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetStartUpServiceEx ","Entry"));

    status = NvRamActionDo(data, E_NV_STARTUP_SERVICE_EX, BASE_INDEX, NV_GET);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "NVRAM_GetStartUpServiceEx "," NvRamActionDo status = %d", status));
    if (status == OK)
    {
        NvUtil_BufferToStartupServiceEx(data, startup_service_ex);
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetStartUpServiceEx ","Exit"));

    return status;
}

STATUS NVRAM_PutStartUpServiceEx(_in_ NVRAM_STARTUP_SERVICE_EX *startup_service_ex)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_STARTUP_SERVICE_EX_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutStartUpServiceEx","Entry"));

    NvUtil_StartupServiceExToBuffer(startup_service_ex, data);
    status = NvRamActionDo(data, E_NV_STARTUP_SERVICE_EX, BASE_INDEX, NV_PUT);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "NVRAM_PutStartUpServiceEx"," NvRamActionDo status = %d", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutStartUpServiceEx","Exit"));

    return status;
}

#ifdef FEATURE_GLOBAL_SEARCH
/*  Get the Search History data.  */
STATUS NVRAM_GetSearchHistory (_out_ NVRAM_SEARCH_HISTORY* search_history, _in_ USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_GLOBAL_SEARCH_HISTORY_INFO_SZ] = {0,};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetSearchHistory()","Entry"));

    status = NvRamActionDo(data, E_NV_GLOBAL_SEARCH_HISTORY, nvram_index, NV_GET);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetSearchHistory"," NvRamActionDo status=[%d] ", status));

    if (status == OK)
    {
        NvUtil_BufferToGlobalSearchHistory (data, search_history);
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetSearchHistory()","Exit"));
    return status;
}

/*  Set the Search History data.  */
STATUS NVRAM_PutSearchHistory (_in_ NVRAM_SEARCH_HISTORY* search_history, _in_ USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_GLOBAL_SEARCH_HISTORY_INFO_SZ] = {0,};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutSearchHistory()","Entry"));

    NvUtil_GlobalSearchHistoryToBuffer(data, search_history);

    status = NvRamActionDo(data, E_NV_GLOBAL_SEARCH_HISTORY, nvram_index, NV_PUT);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutSearchHistory"," NvRamActionDo status=[%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutSearchHistory()","Exit"));

    return status;
}
#endif /*FEATURE_GLOBAL_SEARCH*/

STATUS NVRAM_GetSubscriptionExpirationInfo(_out_ NVRAM_SUBSCRIPTION_EXPIRATION_INFO *expiration_info)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_SUBSCRIPTION_EXPIRATION_INFO_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE," NVRAM_GetSubscriptionExpirationInfo ","Entry"));

    status = NvRamActionDo(data, E_NV_SUBSCRIPTION_EXPIRATION_INFO, BASE_INDEX, NV_GET);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetSubscriptionExpirationInfo "," NvramActionDo status = %d ", status));
    if (status == OK)
    {
        NvUtil_BufferToSubscriptionExpirationInfo(data, expiration_info);
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NVRAM_GetSubscriptionExpirationInfo ","Exit"));

    return status;
}


STATUS NVRAM_PutSubscriptionExpirationInfo(_in_ NVRAM_SUBSCRIPTION_EXPIRATION_INFO *expiration_info)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_SUBSCRIPTION_EXPIRATION_INFO_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE," NVRAM_PutSubscriptionExpirationInfo ","Entry"));

    NvUtil_SubscriptionExpirationInfoToBuffer(expiration_info, data);
    status = NvRamActionDo(data, E_NV_SUBSCRIPTION_EXPIRATION_INFO, BASE_INDEX, NV_PUT);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutSubscriptionExpirationInfo "," NvramActionDo status = %d ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NVRAM_PutSubscriptionExpirationInfo ","Exit"));

    return status;
}

/*  Gets the Profile Service List  */
STATUS NVRAM_GetProfileServiceList(NVRAM_PROFILE_SERVICE_LIST *profile_service_list, USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_PROFILE_SERVICE_LIST_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetProfileServiceList()","Entry"));
    if (profile_service_list != NULL)
    {
        status = NvRamActionDo (data, E_NV_PROFILE_SERVICE_LIST, nvram_index, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetProfileServiceList"," NvramActionDo status=[%d] ", status));
        if (status == OK)
        {
            NvUtil_BufferToProfileServiceList (data, profile_service_list);
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"NVRAM_GetProfileServiceList()"," <Invalid Parameters>"));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetProfileServiceList()","Exit"));

    return status;
}

/*  Sets the Profile Service List  */
STATUS NVRAM_PutProfileServiceList(NVRAM_PROFILE_SERVICE_LIST *profile_service_list, USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_PROFILE_SERVICE_LIST_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetProfileServiceList()","Entry"));
    if (profile_service_list != NULL)
    {
        NvUtil_ProfileServiceListToBuffer (data, profile_service_list);
        status = NvRamActionDo (data, E_NV_PROFILE_SERVICE_LIST, nvram_index, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutProfileServiceList"," NvramActionDo status=[%d] ", status));
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"NVRAM_PutProfileServiceList()"," <Invalid Parameters>"));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutProfileServiceList()","Exit"));

    return status;
}

#ifdef FEATURE_AUTO_FAVOURITES
STATUS NVRAM_GetAutoFavConfig(NVRAM_AUTO_FAV_CONFIG *nvram_auto_fav_config)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_AUTOFAV_CONFIG_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetAutoFavConfig","Entry"));

    status = NvRamActionDo(data, E_NV_AUTOFAV_CONFIG, 0, NV_GET);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetAutoFavConfig"," NvRamActionDo status=[%d] ", status));
    if (status == OK)
    {
        NvUtil_BufferToAutoFavConfig(data, nvram_auto_fav_config);
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetAutoFavConfig()","Exit"));

    return status;
}
STATUS NVRAM_PutAutoFavConfig(NVRAM_AUTO_FAV_CONFIG *nvram_auto_fav_config)
{
    STATUS status = ERROR;
    BYTE   data[NVRAM_AUTOFAV_CONFIG_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutAutoFavConfig()","Entry"));

    NvUtil_AutoFavConfigToBuffer(data, nvram_auto_fav_config);
    status = NvRamActionDo(data, E_NV_AUTOFAV_CONFIG, 0, NV_PUT);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutAutoFavConfig"," NvRamActionDo status=[%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutAutoFavConfig()","Exit"));

    return status;
}
#endif /* FEATURE_AUTO_FAVOURITES */

/*Reads wifi info data from nvram*/
STATUS NVRAM_GetWifiInformation(_out_ NVRAM_WIFI_INFO *wifi_info, _in_ USHORT nvram_index)
{
    STATUS  status = ERROR;
    BYTE data[NVRAM_WIFI_INFO_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetWifiInformation()","Entry"));

    if (wifi_info == NULL)
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"NVRAM_GetWifiInformation()"," <NULL Parameters>"));
        return status;
    }
    status = NvRamActionDo(data, E_NV_WIFI_INFORMATION, nvram_index, NV_GET);
    NvUtil_BufferToWifiInformation(data, wifi_info);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetWifiInformation",
               "Index [%d] status=[%d] ", nvram_index, status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetWifiInformation()","Exit"));
    return status;
}

/*Writes wifi info data to nvram*/
STATUS NVRAM_PutWifiInformation(_in_ NVRAM_WIFI_INFO *wifi_info, _in_ USHORT nvram_index)
{
    STATUS  status = ERROR;
    BYTE   data[NVRAM_WIFI_INFO_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutWifiInformation()","Entry"));

    if (wifi_info == NULL)
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"NVRAM_PutWifiInformation()"," <NULL Parameters>"));
        return status;
    }
    NvUtil_WifiInformationToBuffer(data, wifi_info);
    status = NvRamActionDo(data, E_NV_WIFI_INFORMATION, nvram_index, NV_PUT);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutWifiInformation",
               "Index [%d] status=[%d]", nvram_index, status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutWifiInformation()","Exit"));
    return status;
}

/*Reads wifi Access point params from nvram*/
STATUS NVRAM_GetWifiAccessPointParams(_out_ NVRAM_WIFI_ACCESS_POINT_PARAMS *wifi_ap_params)
{
    STATUS  status = ERROR;
    BYTE data[NVRAM_WIFI_AP_PARAMS_SZ] = {0};
    USHORT nv_idx = 0;

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetWifiAccessPointParams()","Entry"));

    if (wifi_ap_params == NULL)
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"NVRAM_GetWifiAccessPointParams()"," <NULL Parameters>"));
        return status;
    }
    status = NvRamActionDo(data, E_NV_WIFI_AP_SETTINGS, nv_idx, NV_GET);
    NvUtil_BufferToWifiAcessPointParams(data, wifi_ap_params);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetWifiAccessPointParams"," status=[%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetWifiAccessPointParams()","Exit"));
    return status;
}

/*Writes Wifi Access point params to nvram*/
STATUS NVRAM_PutWifiAccessPointParams(_in_ NVRAM_WIFI_ACCESS_POINT_PARAMS *wifi_ap_params)
{
    STATUS  status = ERROR;
    BYTE   data[NVRAM_WIFI_AP_PARAMS_SZ] = {0};
    USHORT	nv_idx = 0;

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutWifiAccessPointParams()","Entry"));

    if (wifi_ap_params == NULL)
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"NVRAM_PutWifiAccessPointParams()"," <NULL Parameters>"));
        return status;
    }
    NvUtil_WifiAcessPointParamsToBuffer(data, wifi_ap_params);
    status = NvRamActionDo(data, E_NV_WIFI_AP_SETTINGS, nv_idx, NV_PUT);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutWifiAccessPointParams"," status=[%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutWifiAccessPointParams()","Exit"));
    return status;
}

/* Retrieves the ppv configuration from NVRAM */
STATUS NVRAM_GetPPVConfiguration(_out_ NVRAM_PPV_CONFIGURATION *nv_ppv_config)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_PPV_CONFIGURATION_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetPPVConfiguration()","Entry"));

    status = NvRamActionDo(data, E_NV_PPV_CONFIGURATION, 0, NV_GET);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetPPVConfiguration"," status=[%d] ", status));
    if (OK == status)
    {
        NvUtil_BufferToPPVConfiguration(data, nv_ppv_config);
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetPPVConfiguration()","Exit"));
    return status;
}

/* Stores the ppv configuration to NVRAM */
STATUS NVRAM_PutPPVConfiguration(_in_ NVRAM_PPV_CONFIGURATION *nv_ppv_config)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_PPV_CONFIGURATION_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutPPVConfiguration()","Entry"));

    NvUtil_PPVConfigurationToBuffer(data, nv_ppv_config);
    status = NvRamActionDo(data, E_NV_PPV_CONFIGURATION, 0, NV_PUT);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutPPVConfiguration"," status=[%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutPPVConfiguration()","Exit"));
    return status;
}

STATUS NVRAM_GetPrepaidServiceExpirationInfo(_out_ NVRAM_PREPAID_SERVICE_EXPIRATION *expiration_info)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_PREPAID_SERVICE_EXPIRATION_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetPrepaidServiceExpirationInfo","Entry"));

    status = NvRamActionDo(data, E_NV_PREPAID_SERVICE_EXPIRATION_INFO, BASE_INDEX, NV_GET);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetPrepaidServiceExpirationInfo "," NvramActionDo status = %d ", status));
    if (status == OK)
    {
        NvUtil_BufferToPrepaidServiceExpirationInfo(data, expiration_info);
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetPrepaidServiceExpirationInfo","Exit"));

    return status;
}

STATUS NVRAM_PutPrepaidServiceExpirationInfo(_in_ NVRAM_PREPAID_SERVICE_EXPIRATION *expiration_info)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_PREPAID_SERVICE_EXPIRATION_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE," NVRAM_PutPrepaidServiceExpirationInfo ","Entry"));

    NvUtil_PrepaidServiceExpirationInfoToBuffer(expiration_info, data);
    status = NvRamActionDo(data, E_NV_PREPAID_SERVICE_EXPIRATION_INFO, BASE_INDEX, NV_PUT);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutPrepaidServiceExpirationInfo ","NvramActionDo status = %d ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NVRAM_PutPrepaidServiceExpirationInfo ","Exit"));

    return status;
}

STATUS NVRAM_GetUpnpDeviceSetings(_out_ NVRAM_UPNP_DEVICE_SETTINGS *nvram_upnp_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_UPNP_DEVICE_SETTINGS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetUpnpDeviceSetings","Entry"));

    status = NvRamActionDo(data, E_NV_UPNP_DEVICE_SETTINGS, 0, NV_GET);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE," NVRAM_GetUpnpDeviceSetings"," NvRamActionDo status=[%d] ", status));
    if (status == OK)
    {
        NvUtil_BufferToUpnpDeviceSettings(data, nvram_upnp_settings);
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NVRAM_GetUpnpDeviceSetings() ","Exit"));

    return status;
}

STATUS NVRAM_PutUpnpDeviceSetings(_in_ NVRAM_UPNP_DEVICE_SETTINGS *nvram_upnp_settings)
{
    STATUS status = ERROR;
    BYTE   data[NVRAM_UPNP_DEVICE_SETTINGS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE," NVRAM_PutUpnpDeviceSetings() ","Entry"));

    NvUtil_UpnpDeviceSettingsToBuffer(data, nvram_upnp_settings);
    status = NvRamActionDo(data, E_NV_UPNP_DEVICE_SETTINGS, 0, NV_PUT);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE," NVRAM_PutUpnpDeviceSetings"," NvRamActionDo status=[%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NVRAM_PutUpnpDeviceSetings() ","Exit"));

    return status;
}

STATUS NVRAM_GetBTAdapterDeviceSettings(_out_ NVRAM_BT_ADAPTER_DEVICE_SETTINGS *nvram_bt_adapter_device_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_BT_ADAPTER_DEVICE_SETTINGS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetBTAdapterDeviceSettings","Entry"));

    status = NvRamActionDo(data, E_NV_BT_ADAPTER_DEVICE_SETTINGS, 0, NV_GET);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE," NVRAM_GetBTAdapterDeviceSettings"," NvRamActionDo status=[%d] ", status));
    if (status == OK)
    {
        NvUtil_BufferToBTAdapterDeviceSettings(data, nvram_bt_adapter_device_settings);
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NVRAM_GetBTAdapterDeviceSettings() ","Exit"));

    return status;
}

STATUS NVRAM_PutBTAdapterDeviceSettings(_in_ NVRAM_BT_ADAPTER_DEVICE_SETTINGS *nvram_bt_adapter_device_settings)
{
    STATUS status = ERROR;
    BYTE   data[NVRAM_BT_ADAPTER_DEVICE_SETTINGS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE," NVRAM_PutBTAdapterDeviceSettings() ","Entry"));

    NvUtil_BTAdapterDeviceSettingsToBuffer(data, nvram_bt_adapter_device_settings);
    status = NvRamActionDo(data, E_NV_BT_ADAPTER_DEVICE_SETTINGS, 0, NV_PUT);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE," NVRAM_PutBTAdapterDeviceSettings"," NvRamActionDo status=[%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NVRAM_PutBTAdapterDeviceSettings() ","Exit"));

    return status;
}

STATUS NVRAM_GetCorruptionInfo(_out_ NVRAM_CORRUPTION_INFO *corruption_info)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_DATA_CORRUPTION_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE," NVRAM_GetCorruptionInfo ","Entry"));

    status = NvRamActionDo(data, E_NV_DATA_CORRUPTION, BASE_INDEX, NV_GET);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetCorruptionInfo "," NvRamActionDo status = %d ", status));
    if (status == OK)
    {
        NvUtil_BufferToNVRAMCorruptionInfo(data, corruption_info);
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NVRAM_GetCorruptionInfo ","Exit"));

    return status;
}

STATUS NVRAM_PutCorruptionInfo(_in_ NVRAM_CORRUPTION_INFO *corruption_info)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_DATA_CORRUPTION_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE," NVRAM_PutCorruptionInfo ","Entry"));

    NvUtil_NVRAMCorruptionInfoToBuffer(corruption_info, data);
    status = NvRamActionDo(data, E_NV_DATA_CORRUPTION, BASE_INDEX, NV_PUT);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutCorruptionInfo "," NvRamActionDo status = %d ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NVRAM_PutCorruptionInfo ","Exit"));

    return status;
}

/*  Gets the general settings ex data. */
STATUS NVRAM_GetGeneralSettingsEx(_out_ NVRAM_GENERAL_SETTINGS_EX *general_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_GENERAL_SETTINGS_EX_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetGeneralSettingsEx()","Entry"));

    status = NvRamActionDo(data, E_NV_GENERAL_SETTINGS_EX, BASE_INDEX, NV_GET);
    if (OK == status)
    {
       NvUtil_BufferToGeneralSettingsEx(data, general_settings);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetGeneralSettingsEx ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetGeneralSettingsEx()","Exit"));

    return status;
}

/*  Writes the general settings ex data */
STATUS NVRAM_PutGeneralSettingsEx(_in_ NVRAM_GENERAL_SETTINGS_EX *general_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_GENERAL_SETTINGS_EX_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutGeneralSettingsEx()","Entry"));

    NvUtil_GeneralSettingsExToBuffer(data, general_settings);
    status = NvRamActionDo(data, E_NV_GENERAL_SETTINGS_EX, BASE_INDEX, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutGeneralSettingsEx ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutGeneralSettingsEx()","Exit"));
    return status;
}

STATUS  NVRAM_GetMaptableInfo( _in_ E_NVRAM_ITEM_ID item_id, _out_ TABLE_INFO_T *table_info)
{
    STATUS status = ERROR;

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetMaptableInfo","Entry"));
    if(item_id < MAX_NV_ITEM)
    {
        *table_info= f_nv_map_table[item_id];
        status = OK;
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE," NVRAM_GetMaptableInfo"," hoffset =[%d] ", table_info->hoffset));
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetMaptableInfo ","status[%d]", status));

    return status;
}

STATUS NVRAM_SetMaptableInfo( _in_ E_NVRAM_ITEM_ID item_id, _in_ TABLE_INFO_T *table_info)
{
    STATUS status = ERROR;

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_SetMaptableInfo","Entry"));
    if(item_id < MAX_NV_ITEM)
    {
        f_nv_map_table[item_id].hoffset = table_info->hoffset;
        f_nv_map_table[item_id].doffset = table_info->doffset;
        status = OK;
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_SetMaptableInfo ","status[%d]", status));

    return status;
}

STATUS NVRAM_GetCUGGroupInfo(_out_ NVRAM_CUG_EPG_INFO *nv_cug_epg_info)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_CUG_EPG_INFO_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetCUGGroupInfo()","Entry"));

    status = NvRamActionDo(data, E_NV_CUG_EPG_INFO, BASE_INDEX, NV_GET);
    if (OK == status)
    {
       NvUtil_BufferToCUGGroupInfo(data, nv_cug_epg_info);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetCUGGroupInfo" ,"status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetCUGGroupInfo()","Exit"));

    return status;
}

STATUS NVRAM_PutCUGGroupInfo(_in_ NVRAM_CUG_EPG_INFO *nv_cug_epg_info)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_CUG_EPG_INFO_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutCUGGroupInfo()","Entry"));

    NvUtil_CUGGroupInfoToBuffer(data, nv_cug_epg_info);
    status = NvRamActionDo(data, E_NV_CUG_EPG_INFO, BASE_INDEX, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutCUGGroupInfo" ,"status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutCUGGroupInfo()","Exit"));

    return status;
}

STATUS NVRAM_GetServerURL(_out_ NVRAM_SERVER_URL_INFO *url_info, _in_ USHORT nvram_index)
{
    STATUS  status = ERROR;
    BYTE   data[NVRAM_SERVER_URL_INFO_SZ] = {0,};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetServerURL()","Entry"));
    if (url_info == NULL)
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"NVRAM_GetServerURL()"," <NULL Parameters>"));
        return status;
    }
    status = NvRamActionDo (data, E_NV_SERVER_URL_INFO, nvram_index, NV_GET);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetServerURL" ,
        "NvramActionDo status=[%d]", status));

    if (status == OK)
    {
        NvUtil_BufferToServerURLInfo(data, url_info);
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetServerURL" ,"status [%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetServerURL()","Exit"));
    return status;

}

STATUS NVRAM_PutServerURL(_in_ NVRAM_SERVER_URL_INFO *url_info, _in_ USHORT nvram_index)
{

    STATUS  status = ERROR;
    BYTE   data[NVRAM_SERVER_URL_INFO_SZ] = {0,};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutServerURL()","Entry"));

    if (url_info == NULL)
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"NVRAM_PutServerURL()"," <NULL Parameters>"));
        return status;
    }
    NvUtil_ServerURLInfoToBuffer (data, url_info);
    status = NvRamActionDo (data, E_NV_SERVER_URL_INFO, nvram_index, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutServerURL" ,"NvramActionDo status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutServerURL()","Exit"));

    return status;
}

#ifdef FEATURE_GENERIC_QR_CODE_SUPPORT
STATUS NVRAM_GetQrcodeURL(_out_ NVRAM_QRCODE_URL_INFO *url_info)
{
    STATUS  status = ERROR;
    BYTE   data[NVRAM_QRCODE_URL_INFO_SZ] = {0,};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetQrcodeURL()","Entry"));
    if (url_info == NULL)
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"NVRAM_GetQrcodeURL()"," <NULL Parameters>"));
        return status;
    }
    status = NvRamActionDo (data, E_NV_QRCODE_URL_INFO, BASE_INDEX, NV_GET);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetQrcodeURL" ,
        "NvramActionDo status=[%d]", status));

    if (status == OK)
    {
        NvUtil_BufferToQrcodeURLInfo(data, url_info);
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetQrcodeURL" ,"status [%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetQrcodeURL()","Exit"));
    return status;

}

STATUS NVRAM_PutQrcodeURL(_in_ NVRAM_QRCODE_URL_INFO *url_info)
{

    STATUS  status = ERROR;
    BYTE   data[NVRAM_QRCODE_URL_INFO_SZ] = {0,};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutQrcodeURL()","Entry"));

    if (url_info == NULL)
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"NVRAM_PutQrcodeURL()"," <NULL Parameters>"));
        return status;
    }
    NvUtil_QrcodeURLInfoToBuffer (data, url_info);
    status = NvRamActionDo (data, E_NV_QRCODE_URL_INFO, BASE_INDEX, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutQrcodeURL" ,"NvramActionDo status [%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutQrcodeURL()","Exit"));
    return status;
}
#endif

STATUS NVRAM_GetCustomOSDSettings(_out_ NVRAM_CUSTOM_OSD_SETTINGS *osd_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_CUSTOM_OSD_SETTINGS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE," NVRAM_GetCustomOSDSettings","Entry"));

    status = NvRamActionDo(data, E_NV_CUSTOM_OSD_SETTINGS, BASE_INDEX, NV_GET);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetCustomOSDSettings : NvRamActionDo ","status = %d ", status));
    if (status == OK)
    {
        NvUtil_BufferToCustomOSDSettings(data, osd_settings);
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NVRAM_GetCustomOSDSettings","Exit"));

    return status;
}

STATUS NVRAM_PutCustomOSDSettings(_in_ NVRAM_CUSTOM_OSD_SETTINGS *osd_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_CUSTOM_OSD_SETTINGS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutCustomOSDSettings","Entry"));

    NvUtil_CustomOSDSettingsToBuffer(osd_settings, data);
    status = NvRamActionDo(data, E_NV_CUSTOM_OSD_SETTINGS, BASE_INDEX, NV_PUT);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutCustomOSDSettings : NvRamActionDo"," status = %d ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NVRAM_PutCustomOSDSettings","Exit"));
    return status;
}

STATUS NVRAM_GetAppMenuBlockConfig(_out_ NVRAM_APP_MENU_BLOCK_CONFIG *block_config)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_APP_MENU_BLOCK_CONFIG_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetAppMenuBlockConfig()","Entry"));

    if (NULL != block_config)
    {
        status = NvRamActionDo(data, E_NV_APP_MENU_BLOCK_CONFIG, BASE_INDEX, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetAppMenuBlockConfig : NvRamActionDo"," status = %d ", status));
        if (OK == status)
        {
            NvUtil_BufferToAppMenuBlockConfig(data, block_config);
        }
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NVRAM_GetAppMenuBlockConfig","Exit"));
    return status;
}

STATUS NVRAM_PutAppMenuBlockConfig(_in_ NVRAM_APP_MENU_BLOCK_CONFIG *block_config)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_APP_MENU_BLOCK_CONFIG_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutAppMenuBlockConfig()","Entry"));

    if (NULL != block_config)
    {
        NvUtil_AppMenuBlockConfigToBuffer(block_config, data);
        status = NvRamActionDo(data, E_NV_APP_MENU_BLOCK_CONFIG, BASE_INDEX, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutAppMenuBlockConfig : NvRamActionDo"," status = %d ", status));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NVRAM_PutAppMenuBlockConfig","Exit"));
    return status;
}

STATUS NVRAM_GetPlaybackControlSettings(_out_ NVRAM_PLAYBACK_CONTROL_SETTINGS *playback_control_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_PLAYBACK_CONTROL_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetPlaybackControlSettings()","Entry"));
    if (playback_control_settings != NULL)
    {
        status = NvRamActionDo(data, E_NV_PLAYBACK_CONTROL, 0, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "NVRAM_GetPlaybackControlSettings() NvramActionDo"," status = %d ", status));
        if (status == OK)
        {
            NvUtil_BufferToPlaybackControlSettings(data, playback_control_settings);
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,
            "NVRAM_GetPlaybackControlSettings()"," <NULL Parameters>"));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NVRAM_GetPlaybackControlSettings","Exit"));
    return status;
}

STATUS NVRAM_PutPlaybackControlSettings(_in_ NVRAM_PLAYBACK_CONTROL_SETTINGS *playback_control_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_PLAYBACK_CONTROL_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutPlaybackControlSettings()","Entry"));

    if (playback_control_settings != NULL)
    {
        NvUtil_PlaybackControlSettingsToBuffer(data, playback_control_settings);
        status = NvRamActionDo (data, E_NV_PLAYBACK_CONTROL, 0, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "NVRAM_PutPlaybackControlSettings() NvramActionDo"," status = %d ", status));
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,
            "NVRAM_PutPlaybackControlSettings()"," <NULL Parameters>"));

    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutPlaybackControlSettings","Exit"));
    return status;
}
/*  Gets the system settings data. */
STATUS NVRAM_GetSystemSettings(_out_ NVRAM_SYSTEM_SETTINGS *nvram_system_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_SYSTEM_SETTINGS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NVRAM_GetSystemSettings()","Entry"));

    status = NvRamActionDo(data, E_NV_SYSTEM_SETTINGS, BASE_INDEX, NV_GET);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_GetSystemSettings:", " NvRamActionDo: status[%d]", status));

    if (OK == status)
    {
        NvUtil_BufferToSystemSettings(data, nvram_system_settings);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_GetSystemSettings :", "status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetSystemSettings","Exit"));

    return status;
}

/*  Puts the system settings data */
STATUS NVRAM_PutSystemSettings(_in_ NVRAM_SYSTEM_SETTINGS *nvram_system_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_SYSTEM_SETTINGS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutSystemSettings()","Entry"));

    NvUtil_SystemSettingsToBuffer(data, nvram_system_settings);

    status = NvRamActionDo(data, E_NV_SYSTEM_SETTINGS, BASE_INDEX, NV_PUT);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_PutSystemSettings:", " NvRamActionDo: status[%d]", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutSystemSettings","Exit"));

    return status;
}

/* This function reads and validates the nvram header info */
STATUS NVRAM_GetTlvVersionInfo(_out_ NVRAM_HEADER_INFO *nv_hdr_info)
{
    STATUS status                               = ERROR;
    UBYTE hdr_data[TLV_HEADER_SZ]               = {0};

#ifdef ENABLE_NVM_DEBUG_PROFILE
    UBYTE nv_item_name[NVRAM_EPG_FIELD_NAME_MAX_CHAR] = {0};

    NvUtil_GetItemNameFromNonTLVItemId(NV_VERSION, nv_item_name);

    status = APIReadNVRAM_Debug(EPG_AREA_NVRAM, 0, TLV_HEADER_SZ,
             (void *)hdr_data, nv_item_name);

#else
    status  = APIReadNVRAM(EPG_AREA_NVRAM, 0, TLV_HEADER_SZ, (void *)hdr_data);
#endif
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetTlvVersionInfo ","APIReadNVRAM status [%d] ", status));
    if ((OK == status) && (IS_CHECKSUM_VALID(hdr_data, TLV_HEADER_SZ))
#ifndef FEATURE_DISABLE_TLV_SIGNATURE_SUPPORT
                    && (IsTlvSignFound(hdr_data + DEFAULT_LEGACY_HEADER_SZ) == TRUE)
#endif
                    )
    {
        status = NVRAM_GetNvHeaderInfo(nv_hdr_info);
    }
#ifndef FEATURE_DISABLE_TLV_SIGNATURE_SUPPORT
    else if ((OK == status) && (IS_CHECKSUM_VALID(hdr_data, LEGACY_TLV_HEADER_SZ)))
    {
        status = NVRAM_GetNvLegacyHeaderInfo(nv_hdr_info);
    }
#endif
    else
    {
        status = ERROR;
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetTlvVersionInfo","Return status=[%d]", status));
    return status;
}

void NVRAM_UpdateNvramSize(_in_ USHORT nv_size)
{
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_UpdateNvramSize ","Before Updating : old_nvram_size[%d]",
               f_nv_size));

    f_nv_size = nv_size;

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_UpdateNvramSize ","After Updating : old_nvram_size[%d]",
               f_nv_size));
}

#ifdef FEATURE_EPG_ADS
STATUS NVRAM_GetEpgAdsConfig(_out_ NVRAM_EPG_ADS_CONFIG *epg_ads_config)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_EPG_ADS_CONFIG_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetEpgAdsConfig()","Entry"));

    status = NvRamActionDo(data, E_NV_EPG_ADS_CONFIG, BASE_INDEX, NV_GET);
    if (OK == status)
    {
        NvUtil_BufferToEpgAdsConfig(data, epg_ads_config);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetEpgAdsConfig ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetEpgAdsConfig()","Exit"));

    return status;
}

STATUS NVRAM_PutEpgAdsConfig(_in_ NVRAM_EPG_ADS_CONFIG *epg_ads_config)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_EPG_ADS_CONFIG_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutEpgAdsConfig()","Entry"));

    NvUtil_EpgAdsConfigToBuffer(data, epg_ads_config);
    status = NvRamActionDo(data, E_NV_EPG_ADS_CONFIG, BASE_INDEX, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutEpgAdsConfig ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutEpgAdsConfig()","Exit"));

    return status;
}

STATUS NVRAM_GetBootupAdConfig(_out_ NVRAM_BOOTUP_AD_CONFIG *nv_bootup_ad_config)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_BOOTUP_AD_CONFIG_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetBootupAdConfig()","Entry"));

    status = NvRamActionDo(data, E_NV_BOOTUP_AD_CONFIG, BASE_INDEX, NV_GET);
    if (OK == status)
    {
        NvUtil_BufferToBootupAdConfig(data, nv_bootup_ad_config);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetBootupAdConfig ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetBootupAdConfig()","Exit"));

    return status;
}

STATUS NVRAM_PutBootupAdConfig(_in_ NVRAM_BOOTUP_AD_CONFIG *nv_bootup_ad_config)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_BOOTUP_AD_CONFIG_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutBootupAdConfig()","Entry"));

    NvUtil_BootupAdConfigToBuffer(data, nv_bootup_ad_config);
    status = NvRamActionDo(data, E_NV_BOOTUP_AD_CONFIG, BASE_INDEX, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutBootupAdConfig ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutBootupAdConfig()","Exit"));

    return status;
}
#endif

STATUS NVRAM_GetDynamicFontDownloadCfg(_out_ NVRAM_DYNAMIC_FONT_DOWNLOAD_CONFIG *font_download_config)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_DFONT_DOWNLOAD_CONFIG_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetDynamicFontDownloadCfg()","Entry"));

    status = NvRamActionDo(data, E_NV_DYNAMIC_FONT_DOWNLOAD_CONFIG, BASE_INDEX, NV_GET);
    if (OK == status)
    {
        NvUtil_BufferToFontDownloadCfg(data, font_download_config);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetDynamicFontDownloadCfg ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_GetDynamicFontDownloadCfg()","Exit"));

    return status;
}

STATUS NVRAM_PutDynamicFontDownloadCfg(_in_ NVRAM_DYNAMIC_FONT_DOWNLOAD_CONFIG *font_download_config)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_DFONT_DOWNLOAD_CONFIG_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_PutDynamicFontDownloadCfg()","Entry"));

    NvUtil_FontDownlaodCfgToBuffer(data, font_download_config);
    status = NvRamActionDo(data, E_NV_DYNAMIC_FONT_DOWNLOAD_CONFIG, BASE_INDEX, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutDynamicFontDownloadCfg ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_PutDynamicFontDownloadCfg()","Exit"));

    return status;
}

STATUS NVRAM_GetCustomService(_in_ UBYTE indx, _out_ NVRAM_CUSTOM_SERVICE *nv_custom_serv)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_CUSTOM_SERVICE_SZ] ={0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetCustomService()","Entry"));

    status = NvRamActionDo(data, E_NV_CUSTOM_SERVICE, indx, NV_GET);
    if (OK == status)
    {
        NvUtil_BufferToCustomService(data, SINGLE_ITEM_SIZE, nv_custom_serv);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetCustomService ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetCustomService()","Exit"));

    return status;
}

STATUS NVRAM_PutCustomService(_in_ UBYTE indx, _in_ NVRAM_CUSTOM_SERVICE *nv_custom_serv)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_CUSTOM_SERVICE_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutCustomService()","Entry"));

    NvUtil_CustomServiceToBuffer(data, SINGLE_ITEM_SIZE, nv_custom_serv);
    status = NvRamActionDo(data,E_NV_CUSTOM_SERVICE, indx, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutCustomService ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutCustomService()","Exit"));

    return status;
}

/*Gets the Custom Service*/
STATUS NVRAM_GetCustomServiceList(_out_ NVRAM_CUSTOM_SERVICE *nv_custom_serv)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_CUSTOM_SERVICE_SZ] ={0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetCustomServiceList()","Entry"));

    status = NvRamActionDoList(data, E_NV_CUSTOM_SERVICE, NV_GET);
    if (OK == status)
    {
        NvUtil_BufferToCustomService(data, EPGE_NV_MAX_CUSTOM_SERVICES, nv_custom_serv);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetCustomServiceList ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetCustomServiceList()","Exit"));

    return status;
}

/*Puts the Custom Service*/
STATUS NVRAM_PutCustomServiceList(_in_ NVRAM_CUSTOM_SERVICE *nv_custom_serv)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_CUSTOM_SERVICE_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutCustomServiceList()","Entry"));

    NvUtil_CustomServiceToBuffer(data, EPGE_NV_MAX_CUSTOM_SERVICES, nv_custom_serv);
    status = NvRamActionDoList(data, E_NV_CUSTOM_SERVICE,NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutCustomServiceList ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutCustomServiceList()","Exit"));

    return status;
}

/*Gets the Box purchase Mode*/
STATUS NVRAM_GetBoxPurchaseMode(_out_ NVRAM_BOX_PURCHASE_MODE *nv_box_mode)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_BOX_PURCHASE_MODE_SZ] ={0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetBoxPurchaseMode()","Entry"));

    status = NvRamActionDo(data, E_NV_BOX_PURCHASE_MODE, BASE_INDEX, NV_GET);

    if (OK == status)
    {
        NvUtil_BufferToBoxPurchaseMode(data, nv_box_mode);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetBoxPurchaseMode ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetBoxPurchaseMode()","Exit"));

    return status;
}

/*Puts the Box Purchase Mode*/
STATUS NVRAM_PutBoxPurchaseMode(_in_ NVRAM_BOX_PURCHASE_MODE *nv_box_mode)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_BOX_PURCHASE_MODE_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutBoxPurchaseMode()","Entry"));

    NvUtil_BoxPurchaseModeToBuffer(data, nv_box_mode);
    status = NvRamActionDo(data, E_NV_BOX_PURCHASE_MODE, BASE_INDEX, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutBoxPurchaseMode ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutBoxPurchaseMode()","Exit"));

    return status;
}

#ifdef FEATURE_ACCOUNT_BALANCE

#if EPGE_NV_ENABLE_ACCOUNT_BALANCE_EX
STATUS NVRAM_GetAccountBalanceInfoEx(_out_ NVRAM_ACCOUNT_BALANCE_INFO_EX *nvram_balance_info)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_ACCOUNT_BALANCE_INFO_SZ_EX] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NVRAM_GetAccountBalanceInfoEx()","Entry"));
    status = NvRamActionDo(data, E_NV_ACCOUNT_BALANCE_INFO_EX, BASE_INDEX, NV_GET);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "NVRAM_GetAccountBalanceInfoEx:", " NvRamActionDo: status[%d]", status));
    if (OK == status)
    {
        NvUtil_BufferToAccountBalanceInfoEx(data, nvram_balance_info);
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "NVRAM_GetAccountBalanceInfoEx :", "status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "NVRAM_GetAccountBalanceInfoEx","Exit"));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "NVRAM_GetAccountBalanceInfoEx:"," status[%d]",status));
    return status;
}

/*  Puts the account balance info data. */
STATUS NVRAM_PutAccountBalanceInfoEx(_in_ NVRAM_ACCOUNT_BALANCE_INFO_EX *nvram_balance_info)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_ACCOUNT_BALANCE_INFO_SZ_EX] = {0};

    NvUtil_AccountBalanceInfoToBufferEx(data, nvram_balance_info);
    status = NvRamActionDo(data, E_NV_ACCOUNT_BALANCE_INFO_EX, BASE_INDEX, NV_PUT);
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutAccountBalanceInfo","Exit"));
    return status;
}
#endif /*EPGE_NV_ENABLE_ACCOUNT_BALANCE_EX*/

/*  Gets the account balance info data. */
STATUS NVRAM_GetAccountBalanceInfo(_out_ NVRAM_ACCOUNT_BALANCE_INFO *nvram_balance_info)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_ACCOUNT_BALANCE_INFO_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NVRAM_GetAccountBalanceInfo()","Entry"));

    status = NvRamActionDo(data, E_NV_ACCOUNT_BALANCE_INFO, BASE_INDEX, NV_GET);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_GetAccountBalanceInfo:", " NvRamActionDo: status[%d]", status));

    if (OK == status)
    {
        NvUtil_BufferToAccountBalanceInfo(data, nvram_balance_info);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_GetAccountBalanceInfo :", "status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetAccountBalanceInfo","Exit"));

    return status;
}

/*  Puts the account balance info data. */
STATUS NVRAM_PutAccountBalanceInfo(_in_ NVRAM_ACCOUNT_BALANCE_INFO *nvram_balance_info)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_ACCOUNT_BALANCE_INFO_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutAccountBalanceInfo()","Entry"));

    NvUtil_AccountBalanceInfoToBuffer(data, nvram_balance_info);

    status = NvRamActionDo(data, E_NV_ACCOUNT_BALANCE_INFO, BASE_INDEX, NV_PUT);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_PutAccountBalanceInfo:", " NvRamActionDo: status[%d]", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutAccountBalanceInfo","Exit"));

    return status;
}
#endif /* FEATURE_ACCOUNT_BALANCE */

STATUS NVRAM_PutLowBalanceInfo(_in_ NVRAM_LOW_BALANCE_INFO *nvram_low_balance_info)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_LOW_BALANCE_INFO_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutLowBalanceInfo()","Entry"));

    NvUtil_LowBalanceInfoToBuffer(data, nvram_low_balance_info);

    status = NvRamActionDo(data, E_NV_LOW_BALANCE_INFO, BASE_INDEX, NV_PUT);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_PutLowBalanceInfo:", " NvRamActionDo: status[%d]", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutLowBalanceInfo","Exit"));

    return status;
}

STATUS NVRAM_GetLowBalanceInfo(_out_ NVRAM_LOW_BALANCE_INFO *nvram_low_balance_info)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_LOW_BALANCE_INFO_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NVRAM_GetLowBalanceInfo()","Entry"));

    status = NvRamActionDo(data, E_NV_LOW_BALANCE_INFO, BASE_INDEX, NV_GET);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_GetLowBalanceInfo:", " NvRamActionDo: status[%d]", status));

    if (OK == status)
    {
        NvUtil_BufferToLowBalanceInfo(data, nvram_low_balance_info);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_GetLowBalanceInfo :", "status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetLowBalanceInfo","Exit"));

    return status;
}

#ifdef ENABLE_ADV_REMIND_SUPPORT
/*  Gets the reminder attributes data. */
STATUS NVRAM_GetReminderAttributes(_out_ NVRAM_REMINDER_ATTRIBUTES *reminder_attributes)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_REMINDER_ATTRIBUTES_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NVRAM_GetReminderAttributes()","Entry"));

    status = NvRamActionDo(data, E_NV_REMINDER_ATTRIBUTES, BASE_INDEX, NV_GET);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_GetReminderAttributes:", " NvRamActionDo: status[%d]", status));

    if (OK == status)
    {
        NvUtil_BufferToReminderAttributes(data, reminder_attributes);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_GetReminderAttributes :", "status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetReminderAttributes","Exit"));

    return status;
}

/*  Puts the reminder attributes data. */
STATUS NVRAM_PutReminderAttributes(_in_ NVRAM_REMINDER_ATTRIBUTES *reminder_attributes)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_REMINDER_ATTRIBUTES_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutReminderAttributes()","Entry"));

    NvUtil_ReminderAttributesToBuffer(data, reminder_attributes);

    status = NvRamActionDo(data, E_NV_REMINDER_ATTRIBUTES, BASE_INDEX, NV_PUT);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_PutReminderAttributes:", " NvRamActionDo: status[%d]", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutReminderAttributes","Exit"));

    return status;
}
#endif /* ENABLE_ADV_REMIND_SUPPORT */

#if defined (FEATURE_ENABLE_GROUP_HISTORY) || defined (FEATURE_ENABLE_SUBSCRIPTION_HISTORY)
STATUS NVRAM_PutUnifiedContentIdentifier(_in_ NVRAM_UNIFIED_CONTENT_IDENTIFIER *nv_content_id,
    _in_ USHORT slot_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_UNIFIED_CONTENT_IDENTIFIER_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutUnifiedContentIdentifier()","Entry"));

    NvUtil_UnifiedContentIdentifierToBuffer(data, nv_content_id);
    status = NvRamActionDo(data, E_NV_UNIFIED_CONTENT_IDENTIFIER, slot_index, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutUnifiedContentIdentifier ","status [%d] slot_index[%d] ",
        status, slot_index));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutUnifiedContentIdentifier()","Exit"));

    return status;
}

STATUS NVRAM_GetUnifiedContentIdentifier(_out_ NVRAM_UNIFIED_CONTENT_IDENTIFIER *nv_content_id,
    _in_ USHORT slot_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_UNIFIED_CONTENT_IDENTIFIER_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetUnifiedContentIdentifier()","Entry"));

    status = NvRamActionDo(data, E_NV_UNIFIED_CONTENT_IDENTIFIER, slot_index, NV_GET);

    if (OK == status)
    {
        NvUtil_BufferToUnifiedContentIdentifier(data, nv_content_id);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetUnifiedContentIdentifier ","status [%d] slot_index[%d] ",
        status, slot_index));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetUnifiedContentIdentifier()","Exit"));

    return status;
}
#endif

STATUS NVRAM_GetSDOSDSafeArea(_out_ NVRAM_SD_OSD_SAFE_AREA *sd_osd_area)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_SD_OSD_SAFE_AREA_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetSDOSDSafeArea()","Entry"));

    status = NvRamActionDo(data, E_NV_SD_OSD_SAFE_AREA, BASE_INDEX, NV_GET);
    if (OK == status)
    {
        NvUtil_BufferToSDOSDSafeArea(data, sd_osd_area);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetSDOSDSafeArea ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetSDOSDSafeArea()","Exit"));

    return status;
}

STATUS NVRAM_PutSDOSDSafeArea(_in_ NVRAM_SD_OSD_SAFE_AREA *sd_osd_area)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_SD_OSD_SAFE_AREA_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutSDOSDSafeArea()","Entry"));

    NvUtil_SDOSDSafeAreaToBuffer(data, sd_osd_area);
    status = NvRamActionDo(data, E_NV_SD_OSD_SAFE_AREA, BASE_INDEX, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutSDOSDSafeArea ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutSDOSDSafeArea()","Exit"));

    return status;
}

#ifdef FEATURE_TIME_BASED_BLOCK
STATUS NVRAM_GetTimeBasedBlockConfig(_out_ NVRAM_TIME_BASED_BLOCKED_CONFIG *time_based_block_config,_in_ USHORT slot_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_TIME_BASED_BLOCK_CONFIG_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NVRAM_GetTimeBasedBlockConfig" , "Entry"));

    status = NvRamActionDo(data, E_NV_TIME_BASED_BLOCK_CONFIG, slot_index, NV_GET);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetTimeBasedBlockConfig ",
        " NvRamActionDo status = [%d] ", status));

    if (status == OK)
    {
        NvUtil_BufferToTimeBasedBlockConfig( time_based_block_config , data);
    }
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NVRAM_GetTimeBasedBlockConfig", "Exit" ));

    return status;
}

STATUS NVRAM_PutTimeBasedBlockConfig(_in_ NVRAM_TIME_BASED_BLOCKED_CONFIG *time_based_block_config,_in_ USHORT slot_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_TIME_BASED_BLOCK_CONFIG_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NVRAM_PutTimeBasedBlockConfig ","Entry"));

    NvUtil_TimeBasedBlockConfigToBuffer( data , time_based_block_config);

    status = NvRamActionDo(data, E_NV_TIME_BASED_BLOCK_CONFIG, slot_index, NV_PUT);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutTimeBasedBlockConfig :"
        " NvRamActionDo status = [%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NVRAM_PutTimeBasedBlockConfig ","Exit"));
    return status;
}
#endif

#ifdef FEATURE_SKIPPED_SERVICE
STATUS NVRAM_GetSkippedChannel(_out_ NVRAM_SKIPPED_CHANNEL *skipped_channel, _in_ USHORT nv_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_SKIPPED_CHANNEL_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetSkippedChannel()","Entry"));

    status = NvRamActionDo(data, E_NV_SKIPPED_CHANNEL, nv_index, NV_GET);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetSkippedChannel()"," NvramActionDo status=[%d] nv_idx[%d]", status, nv_index));
    if (OK == status)
    {
        NvUtil_BufferToSkipped(data, skipped_channel, SINGLE_ITEM_SIZE);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetSkippedChannel ","status [%d] nv_idx[%d] ", status, nv_index));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetSkippedChannel()","Exit"));

    return status;
}

STATUS NVRAM_PutSkippedChannel(_in_ const NVRAM_SKIPPED_CHANNEL *skipped_channel, _in_ USHORT nv_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_SKIPPED_CHANNEL_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutSkippedChannel()","Entry"));

    NvUtil_SkippedToBuffer(data, skipped_channel, SINGLE_ITEM_SIZE);
    status = NvRamActionDo(data, E_NV_SKIPPED_CHANNEL, nv_index, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutSkippedChannel ","status [%d] nv_idx[%d] ", status, nv_index));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutSkippedChannel()","Exit"));

    return status;
}

/* Get the skipped channel list*/
STATUS NVRAM_GetSkippedChannelList(_out_ NVRAM_SKIPPED_CHANNEL* skipped_channel_list)
{
    STATUS status = ERROR;
    BYTE data[SKIPPED_LIST_SZ + 1] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetSkippedChannelList()","Entry"));

    status = NvRamActionDoList (data, E_NV_SKIPPED_CHANNEL, NV_GET);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetSkippedChannelList()"," NvramActionDo status=[%d] ", status));
    if (OK == status)
    {
        NvUtil_BufferToSkipped(data, skipped_channel_list, EPGE_NV_MAX_SKIPPED_SERVICES);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetSkippedChannelList()"," NvramActionDo status=[%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetSkippedChannelList()","Exit"));

    return status;
}

/* Set the skipped channel list */
STATUS NVRAM_PutSkippedChannelList(_in_ const NVRAM_SKIPPED_CHANNEL *skipped_channel_list)
{
    STATUS status = ERROR;
    BYTE data[SKIPPED_LIST_SZ + 1] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutSkippedServiceList()","Entry"));

    NvUtil_SkippedToBuffer (data, skipped_channel_list, EPGE_NV_MAX_SKIPPED_SERVICES);
    status = NvRamActionDoList (data, E_NV_SKIPPED_CHANNEL, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutSkippedServiceList()"," NvramActionDo status=[%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutSkippedServiceList()","Exit"));

    return status;
}
#endif /* FEATURE_SKIPPED_SERVICE */

#ifdef ERROR_PERSIST_MEDIUM_NVRAM
STATUS NVRAM_GetCriticalError(_out_ NVRAM_CRITICAL_ERROR *nvram_critical_error, _in_ USHORT slot_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_CRITICAL_ERROR_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetCriticalError","Entry"));

    status = NvRamActionDo(data, E_NV_CRITICAL_ERROR, slot_index, NV_GET);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE," NVRAM_GetCriticalError"," NvRamActionDo status=[%d], slot_index[%d] ",
		status, slot_index));

    if (status == OK)
    {
   		NvUtil_BufferToCriticalError(data, nvram_critical_error);
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE," NVRAM_GetCriticalError() ","Exit"));
    return status;
}

STATUS NVRAM_PutCriticalError(_in_ NVRAM_CRITICAL_ERROR *nvram_critical_error, _in_ USHORT slot_index)
{
    STATUS status = ERROR;
    BYTE   data[NVRAM_CRITICAL_ERROR_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE," NVRAM_PutCriticalError() ","Entry"));

    NvUtil_CriticalErrorToBuffer(data, nvram_critical_error);
    status = NvRamActionDo(data, E_NV_CRITICAL_ERROR, slot_index, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE," NVRAM_PutCriticalError"," NvRamActionDo status=[%d], slot_index[%d] ",
				status, slot_index));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE," NVRAM_PutCriticalError() ","Exit"));

    return status;
}
#endif /*ERROR_PERSIST_MEDIUM_NVRAM*/

#if defined (FEATURE_MEDIA_GATEWAY_CLIENT) || defined (FEATURE_MRDVR_SRS_CLIENT)

STATUS NVRAM_GetMediaServerSettings(_out_ NVRAM_MEDIASERVER_SETTINGS* nvram_mediaserver_settings)
{
		STATUS status = ERROR;
		BYTE data[NVRAM_MEDIASERVER_SETTINGS_SZ] = {0};

		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetMediaServerSettings","Entry"));

		status = NvRamActionDo(data, E_NV_MEDIASERVER_SETTINGS,0,NV_GET);

		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE," NVRAM_GetMediaServerSettings"," NvRamActionDo status=[%d]", status));

		if (status == OK)
		{
			NvUtil_BufferToMediaServerSettings(data, nvram_mediaserver_settings);
		}

		NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE," NVRAM_GetMediaServerSettings() ","Exit"));
		return status;



}

STATUS NVRAM_PutMediaServerSettings(_in_ NVRAM_MEDIASERVER_SETTINGS* nvram_mediaserver_settings)
{

		STATUS status = ERROR;
		BYTE data[NVRAM_MEDIASERVER_SETTINGS_SZ] = {0};

		NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_PutMediaServerSettings","Entry"));

      	       NvUtil_MediaServerSettingsToBuffer(data, nvram_mediaserver_settings);
   		status = NvRamActionDo(data, E_NV_MEDIASERVER_SETTINGS,0,NV_PUT);

		NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE," NVRAM_PutMediaServerSettings"," NvRamActionDo status=[%d]", status));

		NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE," NVRAM_PutMediaServerSettings() ","Exit"));
		return status;

}

#endif

/*Reads wish list ext item information from nvram*/
STATUS NVRAM_GetWishListEx(_out_ NVRAM_WISH_LIST_EX_ITEM *wish_list_item)
{
    STATUS  status = ERROR;
    BYTE data[SAFE_ARRAY_SIZE(NVRAM_WISH_LIST_EX_SZ)] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetWishListEx()","Entry"));

    status = NvRamActionDoList(data, E_NV_WISH_LIST_EX, NV_GET);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetWishListEx ",
        "NvRamActionDoList status = %d [%d] ", status));

    if (status == OK)
    {
        NvUtil_BufferToWishListExItem(data, wish_list_item, EPGE_NV_MAX_WISH_LIST_EX_ITEMS);
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetWishListEx ",
        "status =[%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetWishListEx()","Exit"));
    return status;
}

/*Writes wish list ext item information to nvram*/
STATUS NVRAM_PutWishListEx(_in_ NVRAM_WISH_LIST_EX_ITEM *wish_list_item)
{
    STATUS status = ERROR;
    BYTE data[SAFE_ARRAY_SIZE(NVRAM_WISH_LIST_EX_SZ)] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutWishListEx()","Entry"));
    if (wish_list_item == NULL)
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"NVRAM_PutWishListEx ",
                "<NULL Parameters>"));
        return status;
    }

    NvUtil_WishListExItemToBuffer(data, wish_list_item, EPGE_NV_MAX_WISH_LIST_EX_ITEMS);
    status = NvRamActionDoList(data, E_NV_WISH_LIST_EX, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutWishListEx ",
        "status = [%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutWishListEx()","Exit"));
    return status;
}

/*Reads wish list ext item information from nvram*/
STATUS NVRAM_GetWishListExItem(_out_ NVRAM_WISH_LIST_EX_ITEM* wish_list_item, _in_ USHORT nv_idx)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_WISH_LIST_EX_ITEM_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetWishListExItem()","Entry"));

    status = NvRamActionDo(data, E_NV_WISH_LIST_EX, nv_idx, NV_GET);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetWishListExItem ",
        "NvRamActionDo status = %d ", status));
    if (status == OK)
    {
        NvUtil_BufferToWishListExItem(data, wish_list_item, SINGLE_ITEM_SIZE);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetWishListExItem ",
        "status = [%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetWishListExItem()","Exit"));
    return status;
}

/*Writes wish list ext item information to nvram*/
STATUS NVRAM_PutWishListExItem(_in_ NVRAM_WISH_LIST_EX_ITEM* wish_list_item, _in_ USHORT nv_idx)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_WISH_LIST_EX_ITEM_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutWishListExItem()","Entry"));
    if (wish_list_item == NULL)
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"NVRAM_PutWishListExItem ",
                "<NULL Parameters>"));
        return status;
    }

    NvUtil_WishListExItemToBuffer (data, wish_list_item, SINGLE_ITEM_SIZE);
    status = NvRamActionDo(data, E_NV_WISH_LIST_EX, nv_idx, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutWishListExItem ",
        "NvRamActionDo status = [%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutWishListExItem()","Exit"));
    return status;
}

STATUS NVRAM_GetStartUpServiceRef(_out_ NVRAM_STARTUP_SERVICE_REF *default_service_settings)
{
    STATUS  status = ERROR;
    BYTE data[SAFE_ARRAY_SIZE(NVRAM_STARTUP_SERVICE_REF_SZ)] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetStartUpServiceRef()","Entry"));

    status = NvRamActionDoList(data, E_NV_STARTUP_SERVICE_REF, NV_GET);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetStartUpServiceRef ",
        "NvRamActionDoList status = %d [%d] ", status));

    if (status == OK)
    {
        NvUtil_BufferToStartupServiceRef(data, default_service_settings);
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetStartUpServiceRef ",
        "status =[%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetStartUpServiceRef()","Exit"));
    return status;

}
STATUS NVRAM_PutStartUpServiceRef(_in_ NVRAM_STARTUP_SERVICE_REF *default_service_settings)
{
    STATUS status = ERROR;
    BYTE data[SAFE_ARRAY_SIZE(NVRAM_STARTUP_SERVICE_REF_SZ)] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutStartUpServiceRef()","Entry"));

    NvUtil_StartupServiceRefToBuffer(data, default_service_settings);
    status = NvRamActionDoList(data, E_NV_STARTUP_SERVICE_REF, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutStartUpServiceRef ",
            "status = [%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutStartUpServiceRef()","Exit"));
    return status;
}

STATUS NVRAM_GetStartUpServRefEnableStatus(_out_ NVRAM_STARTUP_SERVICE_ENABLE_STATUS *startup_serv_status)
{
    STATUS  status = ERROR;
    BYTE data[SAFE_ARRAY_SIZE(NVRAM_STARTUP_SERVICE_ENABLE_STATUS_SZ)] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetStartUpServRefEnableStatus()","Entry"));

    status = NvRamActionDoList(data, E_NV_STARTUP_SERVICE_ENABLE_STATUS, NV_GET);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetStartUpServRefEnableStatus ",
        "NvRamActionDoList status = %d [%d] ", status));

    if (status == OK)
    {
        NvUtil_BufferToStartupServRefEnableStatus(data, startup_serv_status);
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetStartUpServRefEnableStatus ",
        "status =[%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetStartUpServRefEnableStatus()","Exit"));
    return status;

}

STATUS NVRAM_PutStartUpServRefEnableStatus(_in_ NVRAM_STARTUP_SERVICE_ENABLE_STATUS *startup_serv_status)
{
    STATUS status = ERROR;
    BYTE data[SAFE_ARRAY_SIZE(NVRAM_STARTUP_SERVICE_ENABLE_STATUS_SZ)] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutStartUpServRefEnableStatus()","Entry"));

    NvUtil_StartupServRefEnableStatusToBuffer(data, startup_serv_status);
    status = NvRamActionDoList(data, E_NV_STARTUP_SERVICE_ENABLE_STATUS, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutStartUpServRefEnableStatus ",
            "status = [%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutStartUpServRefEnableStatus()","Exit"));
    return status;
}


/*Gets the Prime Time Feature Settings from NVRAM*/
STATUS NVRAM_GetPrimeTimeSettings(_out_ NVRAM_PRIMETIME_SETTINGS *nv_primetime_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_PRIMETIME_SETTINGS_SZ] ={0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetPrimeTimeSettings()","Entry"));

    status = NvRamActionDo(data, E_NV_PRIMETIME_SETTINGS, BASE_INDEX, NV_GET);

    if (OK == status)
    {
        NvUtil_BufferToPrimeTimeSettings(data, nv_primetime_settings);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetPrimeTimeSettings ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetPrimeTimeSettings()","Exit"));

    return status;
}

/*Sets the Prime Time Feature Settings into NVRAM*/
STATUS NVRAM_PutPrimeTimeSettings(_in_ NVRAM_PRIMETIME_SETTINGS *nv_primetime_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_PRIMETIME_SETTINGS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutPrimeTimeSettings()","Entry"));

    NvUtil_PrimeTimeSettingsToBuffer(data, nv_primetime_settings);
    status = NvRamActionDo(data, E_NV_PRIMETIME_SETTINGS, BASE_INDEX, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutPrimeTimeSettings ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutPrimeTimeSettings()","Exit"));

    return status;
}

STATUS NVRAM_GetPIPSettings(_out_ NVRAM_PIP_SETTINGS *nv_pip_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_PIP_SETTINGS_SZ] ={0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetPIPSettings()","Entry"));

    status = NvRamActionDo(data, E_NV_PIP_SETTINGS, BASE_INDEX, NV_GET);

    if (OK == status)
    {
        NvUtil_BufferToPipSettings(data, nv_pip_settings);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetPIPSettings ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetPIPSettings()","Exit"));

    return status;
}


STATUS NVRAM_PutPIPSettings(_in_ NVRAM_PIP_SETTINGS *nv_pip_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_PIP_SETTINGS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutPIPSettings()","Entry"));

    NvUtil_PipSettingsToBuffer(data, nv_pip_settings);
    status = NvRamActionDo(data, E_NV_PIP_SETTINGS, BASE_INDEX, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutPIPSettings ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutPIPSettings()","Exit"));

    return status;
}


STATUS NVRAM_GetParentalSettings(_out_ NVRAM_PARENTAL_SETTINGS *nv_parental_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_PARENTAL_SETTINGS_SZ] ={0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetParentalSettings()","Entry"));

    status = NvRamActionDo(data, E_NV_PARENTAL_SETTINGS, BASE_INDEX, NV_GET);

    if (OK == status)
    {
        NvUtil_BufferToParentalSettings(data, nv_parental_settings);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetParentalSettings ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetParentalSettings()","Exit"));

    return status;
}

STATUS NVRAM_PutParentalSettings(_in_ NVRAM_PARENTAL_SETTINGS *nv_parental_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_PARENTAL_SETTINGS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutParentalSettings()","Entry"));

    NvUtil_ParentalSettingsToBuffer(data, nv_parental_settings);
    status = NvRamActionDo(data, E_NV_PARENTAL_SETTINGS, BASE_INDEX, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutParentalSettings ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutParentalSettings()","Exit"));

    return status;
}

STATUS NVRAM_GetSatCRExtendedSettings(_out_ NVRAM_SATCR_EXTENDED_SETTINGS *nv_satcr_extended_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_SATCR_EXTENDED_SETTINGS_SZ] ={0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetSatCRExtendedSettings()","Entry"));

    status = NvRamActionDo(data, E_NV_SATCR_EXTENDED_SETTINGS, BASE_INDEX, NV_GET);

    if (OK == status)
    {
        NvUtil_BufferToSatCRExtendedSettings(data, nv_satcr_extended_settings);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetSatCRExtendedSettings ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetSatCRExtendedSettings()","Exit"));

    return status;
}

STATUS NVRAM_PutSatCRExtendedSettings(_in_ NVRAM_SATCR_EXTENDED_SETTINGS *nv_satcr_extended_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_SATCR_EXTENDED_SETTINGS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutSatCRExtendedSettings()","Entry"));

    NvUtil_SatCRExtendedSettingsToBuffer(data, nv_satcr_extended_settings);
    status = NvRamActionDo(data, E_NV_SATCR_EXTENDED_SETTINGS, BASE_INDEX, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutSatCRExtendedSettings ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutSatCRExtendedSettings()","Exit"));

    return status;
}


STATUS NVRAM_GetRecommendationSettings(_out_ NVRAM_RECOMMENDATION_SETTINGS *recommedation_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_RECOMMENDATION_SETTINGS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetRecommendationSettings","Entry"));

    status = NvRamActionDo(data, E_NV_RECOMMENDATION_SETTINGS, 0, NV_GET);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE," NVRAM_GetRecommendationSettings"," NvRamActionDo status=[%d] ", status));
    if (status == OK)
    {
        NvUtil_BufferToRecommendationSettings(data, recommedation_settings);
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NVRAM_GetRecommendationSettings() ","Exit"));

    return status;
}

STATUS NVRAM_PutRecommendationSettings(_in_ NVRAM_RECOMMENDATION_SETTINGS *recommedation_settings)
{
    STATUS status = ERROR;
    BYTE   data[NVRAM_RECOMMENDATION_SETTINGS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE," NVRAM_PutRecommendationSettings() ","Entry"));

    NvUtil_RecommendationSettingsToBuffer(data, recommedation_settings);
    status = NvRamActionDo(data, E_NV_RECOMMENDATION_SETTINGS, 0, NV_PUT);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE," NVRAM_PutRecommendationSettings"," NvRamActionDo status=[%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NVRAM_PutRecommendationSettings() ","Exit"));

    return status;
}

/* EULA - End User License Agreement */
STATUS NVRAM_GetEULASettings(_in_ USHORT nvram_index, _out_ NVRAM_EULA_SETTINGS *nv_eula_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_EULA_SETTINGS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetEULASettings","Entry"));

    status = NvRamActionDo(data, E_NV_EULA_SETTINGS, nvram_index, NV_GET);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE," NVRAM_GetEULASettings"," NvRamActionDo status=[%d] ", status));
    if (status == OK)
    {
        NvUtil_BufferToEULASettings(data, nv_eula_settings);
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NVRAM_GetEULASettings() ","Exit"));

    return status;
}

STATUS NVRAM_PutEULASettings(_in_ USHORT nvram_index, _in_ NVRAM_EULA_SETTINGS *nv_eula_settings)
{
    STATUS status = ERROR;
    BYTE   data[NVRAM_EULA_SETTINGS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE," NVRAM_PutEULASettings() ","Entry"));

    NvUtil_EULASettingsToBuffer(data, nv_eula_settings);
    status = NvRamActionDo(data, E_NV_EULA_SETTINGS, nvram_index, NV_PUT);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE," NVRAM_PutEULASettings"," NvRamActionDo status=[%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NVRAM_PutEULASettings() ","Exit"));

    return status;
}

STATUS NVRAM_GetMOCASettings(_out_ NVRAM_MOCA_SETTINGS *moca_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_MOCA_SETTINGS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetMOCASettings","Entry"));

    status = NvRamActionDo(data, E_NV_MOCA_SETTINGS, 0, NV_GET);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE," NVRAM_GetMOCASettings"," NvRamActionDo status=[%d] ", status));
    if (status == OK)
    {
        NvUtil_BufferToMOCASettings(data, moca_settings);
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NVRAM_GetMOCASettings() ","Exit"));

    return status;
}

STATUS NVRAM_PutMOCASettings(_in_ NVRAM_MOCA_SETTINGS *moca_settings)
{
    STATUS status = ERROR;
    BYTE   data[NVRAM_MOCA_SETTINGS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE," NVRAM_PutMOCASettings() ","Entry"));

    NvUtil_MOCASettingsToBuffer(data, moca_settings);
    status = NvRamActionDo(data, E_NV_MOCA_SETTINGS, 0, NV_PUT);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE," NVRAM_PutMOCASettings"," NvRamActionDo status=[%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE," NVRAM_PutMOCASettings() ","Exit"));

    return status;
}

STATUS NVRAM_GetNUANCESettings(_out_ NVRAM_NUANCE_SETTINGS* nvram_nuance_settings)
{
        STATUS status = ERROR;
        BYTE data[NVRAM_NUANCE_SETTINGS_SZ] = {0};

        NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetNUANCESettings","Entry"));

        status = NvRamActionDo(data, E_NV_NUANCE_SETTINGS,0,NV_GET);

        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE," NVRAM_GetNUANCESettings"," NvRamActionDo status=[%d]", status));

        if (status == OK)
        {
            NvUtil_BufferToNUANCESettings(data, nvram_nuance_settings);
        }

        NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE," NVRAM_GetNUANCESettings() ","Exit"));
        return status;
}

STATUS NVRAM_PutNUANCESettings(_in_ NVRAM_NUANCE_SETTINGS* nvram_nuance_settings)
{

        STATUS status = ERROR;
        BYTE data[NVRAM_NUANCE_SETTINGS_SZ] = {0};

        NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_PutNUANCESettings","Entry"));

        NvUtil_NUANCESettingsToBuffer(data, nvram_nuance_settings);
        status = NvRamActionDo(data, E_NV_NUANCE_SETTINGS,0,NV_PUT);

        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE," NVRAM_PutNUANCESettings"," NvRamActionDo status=[%d]", status));

        NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE," NVRAM_PutNUANCESettings() ","Exit"));
        return status;

}

STATUS NVRAM_GetAdultFilterSetting(_out_ NVRAM_ADULT_FILTER_SETTINGS* nv_adult_filter_settings)
{
        STATUS status = ERROR;
        BYTE data[NV_ADULT_FILTERING_SETTINGS_SZ] = {0};

        NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetAdultFilterSetting","Entry"));

        status = NvRamActionDo(data, E_NV_ADULT_FILTERING_SETTINGS,0,NV_GET);

        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE," NVRAM_GetAdultFilterSetting"," NvRamActionDo status=[%d]", status));

        if (status == OK)
        {
            NvUtil_BufferToAdultFilterSetting(data, nv_adult_filter_settings);
        }

        NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE," NVRAM_GetAdultFilterSetting() ","Exit"));
        return status;
}

STATUS NVRAM_PutAdultFilterSetting(_in_ NVRAM_ADULT_FILTER_SETTINGS* nv_adult_filter_settings)
{

        STATUS status = ERROR;
        BYTE data[NV_ADULT_FILTERING_SETTINGS_SZ] = {0};

        NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_PutAdultFilterSetting","Entry"));

        NvUtil_AdultFilterSettingsToBuffer(data, nv_adult_filter_settings);
        status = NvRamActionDo(data, E_NV_ADULT_FILTERING_SETTINGS,0,NV_PUT);

        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE," NVRAM_PutAdultFilterSetting"," NvRamActionDo status=[%d]", status));

        NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE," NVRAM_PutAdultFilterSetting() ","Exit"));
        return status;

}

STATUS NVRAM_GetHouseholdInfo(_out_ NVRAM_HOUSEHOLD_INFO *nv_hh_info)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_HOUSE_HOLD_INFO_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetHouseholdInfo","Entry"));

    status = NvRamActionDo(data, E_NV_HOUSEHOLD_INFO,0,NV_GET);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE," NVRAM_GetHouseholdInfo"," NvRamActionDo status=[%d]", status));

    if (status == OK)
    {
        NvUtil_BufferToHouseHoldInfo(data, nv_hh_info);
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE," NVRAM_GetHouseholdInfo() ","Exit"));
    return status;
}

STATUS NVRAM_PutHouseholdInfo(_in_ NVRAM_HOUSEHOLD_INFO *nv_hh_info)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_HOUSE_HOLD_INFO_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_PutHouseholdInfo","Entry"));

    NvUtil_HouseHoldInfoToBuffer(data, nv_hh_info);
    status = NvRamActionDo(data, E_NV_HOUSEHOLD_INFO,0,NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE," NVRAM_PutHouseholdInfo"," NvRamActionDo status=[%d]", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE," NVRAM_PutHouseholdInfo() ","Exit"));
    return status;

}

STATUS NVRAM_GetIpcSwImageInfo(_out_ NVRAM_IPC_SW_IMAGE_INFO *ipc_image_info)
{
    STATUS status = ERROR;
    BYTE data[SAFE_ARRAY_SIZE(NVRAM_IPC_SW_IMAGE_INFO_LIST_SZ)] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetIpcSwImageInfo ","Entry"));

    status = NvRamActionDoList(data, E_NV_IPC_SW_IMAGE_INFO, NV_GET);
    if (OK == status)
    {
        NvUtil_BufferToIpcSwImageInfo(data, ipc_image_info , EPGE_NV_MAX_IPC_SW_IMAGES);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetIpcSwImageInfo ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetIpcSwImageInfo ","Exit"));

    return status;
}

STATUS NVRAM_PutIpcSwImageInfo(_in_ NVRAM_IPC_SW_IMAGE_INFO *ipc_image_info)
{
    STATUS status = ERROR;
    BYTE data[SAFE_ARRAY_SIZE(NVRAM_IPC_SW_IMAGE_INFO_LIST_SZ)]= {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutIpcSwImageInfo ","Entry"));

    NvUtil_IpcSwImageInfoToBuffer(data, ipc_image_info , EPGE_NV_MAX_IPC_SW_IMAGES);
    status = NvRamActionDoList(data, E_NV_IPC_SW_IMAGE_INFO, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutIpcSwImageInfo ","status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutIpcSwImageInfo ","Exit"));

    return status;
}

/*Reads local pvr info from nvram*/
STATUS NVRAM_GetLocalPVRInfo(_out_ NVRAM_LOCAL_PVR_INFO *local_pvr_info)
{
    STATUS  status = ERROR;
    BYTE data[NVRAM_LOCAL_PVR_INFO_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetLocalPVREnabledInfo()","Entry"));

    status = NvRamActionDo(data, E_NV_LOCAL_PVR_INFO, BASE_INDEX, NV_GET);

    if (status == OK)
    {
        NvUtil_BufferToLocalPVRInfo(data, local_pvr_info);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetLocalPVREnabledInfo"," status=[%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetLocalPVREnabledInfo()","Exit"));
    return status;
}

/*Writes local pvr info to nvram*/
STATUS NVRAM_PutLocalPVRInfo(_in_ NVRAM_LOCAL_PVR_INFO *local_pvr_info)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_LOCAL_PVR_INFO_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutLocalPVREnabledInfo()","Entry"));

    NvUtil_LocalPVRInfoToBuffer(data, local_pvr_info);
    status = NvRamActionDo(data, E_NV_LOCAL_PVR_INFO, BASE_INDEX, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutLocalPVREnabledInfo"," status=[%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutLocalPVREnabledInfo()","Exit"));
    return status;
}

/*Reads Dynamica Ad Insertion info from nvram*/
STATUS NVRAM_GetDAIInfo(_out_ NVRAM_DAI_INFO *dai_info)
{
    STATUS  status = ERROR;
    BYTE data[NVRAM_DAI_INFO_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetDAIInfo()","Entry"));

    status = NvRamActionDo(data, E_NV_DAI_INFO, BASE_INDEX, NV_GET);

    if (status == OK)
    {
        NvUtil_BufferToDAIInfo(data, dai_info);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetDAIInfo"," status=[%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetDAIInfo()","Exit"));
    return status;
}

/*Writes Dynamica Ad Insertion info to nvram*/
STATUS NVRAM_PutDAIInfo(_in_ NVRAM_DAI_INFO *dai_info)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_DAI_INFO_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutDAIInfo()","Entry"));

    NvUtil_DAIInfoToBuffer(data, dai_info);
    status = NvRamActionDo(data, E_NV_DAI_INFO, BASE_INDEX, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutDAIInfo"," status=[%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutDAIInfo()","Exit"));
    return status;
}

STATUS NVRAM_GetOAuthInfo(_out_ NVRAM_OAUTH_INFO *oauth_info)
{
    STATUS  status = ERROR;
    BYTE    *data = NULL;

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetOAuthInfo()","Entry"));

    data = (BYTE *)APIMalloc(sizeof(BYTE) * NVRAM_OAUTH_INFO_SZ);
    if (NULL != data)
    {
#ifdef ENABLE_SAFEC_LIB_SUPPORT
        memset_s(data, (sizeof(BYTE) * NVRAM_OAUTH_INFO_SZ), 0, (sizeof(BYTE) * NVRAM_OAUTH_INFO_SZ));
#else
        memset(data, 0, (sizeof(BYTE) * NVRAM_OAUTH_INFO_SZ));
#endif
        status = NvRamActionDo(data, E_NV_OAUTH_INFO, BASE_INDEX, NV_GET);
        if (status == OK)
        {
            NvUtil_BufferToOAuthInfo(data, oauth_info);
        }
        APIFree(data);
        data = NULL;
    }
    else
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetOAuthInfo"," Failed to allocate"));
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetOAuthInfo"," status=[%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetOAuthInfo()","Exit"));
    return status;
}

STATUS NVRAM_PutOAuthInfo(_in_ NVRAM_OAUTH_INFO *oauth_info)
{
    STATUS  status = ERROR;
    BYTE    *data = NULL;

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutOAuthInfo()","Entry"));

    data = (BYTE *)APIMalloc(sizeof(BYTE) * NVRAM_OAUTH_INFO_SZ);
    if (NULL != data)
    {
#ifdef ENABLE_SAFEC_LIB_SUPPORT
        memset_s(data, (sizeof(BYTE) * NVRAM_OAUTH_INFO_SZ), 0, (sizeof(BYTE) * NVRAM_OAUTH_INFO_SZ));
#else
        memset(data, 0, (sizeof(BYTE) * NVRAM_OAUTH_INFO_SZ));
#endif

        NvUtil_OAuthInfoToBuffer(data, oauth_info);
        status = NvRamActionDo(data, E_NV_OAUTH_INFO, BASE_INDEX, NV_PUT);

        APIFree(data);
        data = NULL;
    }
    else
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutOAuthInfo"," Failed to allocate"));
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutOAuthInfo"," status=[%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutOAuthInfo()","Exit"));
    return status;
}

STATUS NVRAM_GetRTNInfo(_out_ NVRAM_RTN_INFO *rtn_info)
{
    STATUS  status = ERROR;
    BYTE    *data = NULL;

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetRTNInfo()","Entry"));

    data = (BYTE *)APIMalloc(sizeof(BYTE) * NVRAM_RTN_INFO_SZ);
    if (NULL != data)
    {
#ifdef ENABLE_SAFEC_LIB_SUPPORT
        memset_s(data, (sizeof(BYTE) * NVRAM_RTN_INFO_SZ), 0, (sizeof(BYTE) * NVRAM_RTN_INFO_SZ));
#else
        memset(data, 0, (sizeof(BYTE) * NVRAM_RTN_INFO_SZ));
#endif
        status = NvRamActionDo(data, E_NV_RTN_INFO, BASE_INDEX, NV_GET);
        if (status == OK)
        {
            NvUtil_BufferToRTNInfo(data, rtn_info);
        }
        APIFree(data);
        data = NULL;
    }
    else
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetRTNInfo"," Failed to allocate"));
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetRTNInfo"," status=[%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetRTNInfo()","Exit"));
    return status;
}

STATUS NVRAM_PutRTNInfo(_in_ NVRAM_RTN_INFO *rtn_info)
{
    STATUS  status = ERROR;
    BYTE    *data = NULL;

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutRTNInfo()","Entry"));

    data = (BYTE *)APIMalloc(sizeof(BYTE) * NVRAM_RTN_INFO_SZ);
    if (NULL != data)
    {
#ifdef ENABLE_SAFEC_LIB_SUPPORT
        memset_s(data, (sizeof(BYTE) * NVRAM_RTN_INFO_SZ), 0, (sizeof(BYTE) * NVRAM_RTN_INFO_SZ));
#else
        memset(data, 0, (sizeof(BYTE) * NVRAM_RTN_INFO_SZ));
#endif

        NvUtil_RTNInfoToBuffer(data, rtn_info);
        status = NvRamActionDo(data, E_NV_RTN_INFO, BASE_INDEX, NV_PUT);

        APIFree(data);
        data = NULL;
    }
    else
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutRTNInfo"," Failed to allocate"));
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutRTNInfo"," status=[%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutRTNInfo()","Exit"));
    return status;
}

STATUS NVRAM_GetDCSSLNBINFO(_out_ NVRAM_DCSS_LNB_INFO *dcss_lnb_info)
{
    STATUS  status = ERROR;
    BYTE data[NVRAM_DCSS_LNB_INFO_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetDCSSLNBINFO()","Entry"));

    status = NvRamActionDo(data, E_NV_DCSS_LNB_INFO, BASE_INDEX, NV_GET);

    if (status == OK)
    {
        NvUtil_BufferToDCSSLNBInfo(data, dcss_lnb_info);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetDCSSLNBINFO"," status=[%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetDCSSLNBINFO()","Exit"));
    return status;
}

STATUS NVRAM_PutDCSSLNBINFO(_in_ NVRAM_DCSS_LNB_INFO *dcss_lnb_info)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_DCSS_LNB_INFO_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutDCSSLNBINFO()","Entry"));

    NvUtil_DCSSLNBInfoToBuffer(data, dcss_lnb_info);
    status = NvRamActionDo(data, E_NV_DCSS_LNB_INFO, BASE_INDEX, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutDCSSLNBINFO"," status=[%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutDCSSLNBINFO()","Exit"));
    return status;
}

STATUS NVRAM_GetOnScreenLangEnable(_out_ NVRAM_ON_SCREEN_LANG *lang)
{
    STATUS  status = ERROR;
    BYTE data[NVRAM_ON_SCREEN_LANG_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetOnScreenLangEnable()","Entry"));

    status = NvRamActionDo(data, E_NV_ON_SCREEN_LANGUAGE, BASE_INDEX, NV_GET);

    if (status == OK)
    {
        NvUtil_BufferToOnScreenLang(data, lang);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetOnScreenLangEnable"," status=[%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetOnScreenLangEnable()","Exit"));
    return status;
}

STATUS NVRAM_PutOnScreenLangEnable(_in_ NVRAM_ON_SCREEN_LANG *lang)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_ON_SCREEN_LANG_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutOnScreenLangEnable()","Entry"));

    NvUtil_OnScreenLangToBuffer(data, lang);
    status = NvRamActionDo(data, E_NV_ON_SCREEN_LANGUAGE, BASE_INDEX, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutOnScreenLangEnable"," status=[%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutOnScreenLangEnable()","Exit"));
    return status;
}

STATUS NVRAM_GetNoSignalDescData(_out_ NVRAM_NOSIGNAL_DESC_DATA *nosignal_desc_data)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_NOSIGNAL_DESC_DATA_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetNoSignalDescData()","Entry"));
    if (nosignal_desc_data == NULL)
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"NVRAM_GetNoSignalDescData()"," <NULL Parameters>"));
        return status;
    }
    status = NvRamActionDo (data, E_NV_NOSIGNAL_DESC_DATA, BASE_INDEX, NV_GET);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetNoSignalDescData" ,
        "NvramActionDo status=[%d]", status));

    if (status == OK)
    {
        NvUtil_BufferToNoSignalDescData(data, nosignal_desc_data);
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetNoSignalDescData" ,"status [%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetNoSignalDescData()","Exit"));
    return status;

}

STATUS NVRAM_PutNoSignalDescData(_in_ NVRAM_NOSIGNAL_DESC_DATA *nosignal_desc_data)
{

    STATUS status = ERROR;
    BYTE data[NVRAM_NOSIGNAL_DESC_DATA_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutNoSignalDescData()","Entry"));

    if (nosignal_desc_data == NULL)
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"NVRAM_PutNoSignalDescData()"," <NULL Parameters>"));
        return status;
    }
    NvUtil_NoSignalDescDataToBuffer (data, nosignal_desc_data);
    status = NvRamActionDo (data, E_NV_NOSIGNAL_DESC_DATA, BASE_INDEX, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutNoSignalDescData" ,"NvramActionDo status [%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutNoSignalDescData()","Exit"));
    return status;
}

STATUS NVRAM_GetPeriodicRebootInfo(_out_ NVRAM_PERIODIC_REBOOT_INFO *periodic_reboot_info)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_PERIODIC_REBOOT_INFO_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetPeriodicRebootInfo()","Entry"));

    status = NvRamActionDo(data, E_NV_PERIODIC_REBOOT_INFO, BASE_INDEX, NV_GET);

    if (status == OK)
    {
         NvUtil_BufferToPeriodicRebootInfo(data, periodic_reboot_info);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetPeriodicRebootInfo"," status=[%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetPeriodicRebootInfo()","Exit"));
    return status;
}

STATUS NVRAM_PutPeriodicRebootInfo(_in_ NVRAM_PERIODIC_REBOOT_INFO *periodic_reboot_info)
{

    STATUS status = ERROR;
    BYTE data[NVRAM_PERIODIC_REBOOT_INFO_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutPeriodicRebootInfo()","Entry"));

    NvUtil_PeriodicRebootInfoToBuffer(data, periodic_reboot_info);
    status = NvRamActionDo(data, E_NV_PERIODIC_REBOOT_INFO, BASE_INDEX, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutPeriodicRebootInfo"," status=[%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutPeriodicRebootInfo()","Exit"));
    return status;
}

STATUS NVRAM_GetChannelSegmentationInfo(_out_ NVRAM_CHANNEL_SEGMENTATION_INFO *channel_seg_info)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_CHANNEL_SEGMENTATION_INFO_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_GetChannelSegmentationInfo()","Entry"));
    if (channel_seg_info == NULL)
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"NVRAM_GetChannelSegmentationInfo()"," <NULL Parameters>"));
        return status;
    }
    status = NvRamActionDo (data, E_NV_CHANNEL_SEG_INFO, BASE_INDEX, NV_GET);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetChannelSegmentationInfo" ,
        "NvramActionDo status=[%d]", status));

    if (status == OK)
    {
        NvUtil_BufferToChannelSegmentationInfo(data, channel_seg_info);
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetChannelSegmentationInfo" ,"status [%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_GetChannelSegmentationInfo()","Exit"));
    return status;

}

STATUS NVRAM_PutChannelSegmentationInfo(_in_ NVRAM_CHANNEL_SEGMENTATION_INFO *channel_seg_info)
{

    STATUS status = ERROR;
    BYTE data[NVRAM_CHANNEL_SEGMENTATION_INFO_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"NVRAM_PutChannelSegmentationInfo()","Entry"));

    if (channel_seg_info == NULL)
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"NVRAM_PutChannelSegmentationInfo()"," <NULL Parameters>"));
        return status;
    }
    NvUtil_ChannelSegmentationInfoToBuffer (data, channel_seg_info);
    status = NvRamActionDo (data, E_NV_CHANNEL_SEG_INFO, BASE_INDEX, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutChannelSegmentationInfo" ,"NvramActionDo status [%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"NVRAM_PutChannelSegmentationInfo()","Exit"));
    return status;
}

#ifdef FEATURE_HDMI_CEC_SUPPORT
STATUS NVRAM_GetHDMICECSettings(
    _out_ NVRAM_HDMI_CEC_SETTINGS *cec_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_HDMI_CEC_SETTINGS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NVRAM_GetHDMICECSettings()","Entry"));

    if (cec_settings == NULL)
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "NVRAM_GetHDMICECSettings()"," <NULL Parameters>"));
        return status;
    }

    status = NvRamActionDo(data, E_NV_HDMI_CEC_SETTINGS, BASE_INDEX,
        NV_GET);

    if (status == OK)
    {
        NvUtil_BufferToHDMICECSettings(data, cec_settings);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "NVRAM_GetHDMICECSettings","status [%d]", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "NVRAM_GetHDMICECSettings()","Exit"));
    return status;
}

STATUS NVRAM_PutHDMICECSettings(
    _in_ const NVRAM_HDMI_CEC_SETTINGS *cec_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_HDMI_CEC_SETTINGS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NVRAM_PutHDMICECSettings()","Entry"));

    if (cec_settings == NULL)
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "NVRAM_PutHDMICECSettings()"," <NULL Parameters>"));
        return status;
    }

    NvUtil_HDMICECSettingsToBuffer(data, cec_settings);
    status = NvRamActionDo(data, E_NV_HDMI_CEC_SETTINGS, BASE_INDEX,
        NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "NVRAM_PutHDMICECSettings","NvRamActionDo status [%d]", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "NVRAM_PutHDMICECSettings()","Exit"));
    return status;
}
#endif /* FEATURE_HDMI_CEC_SUPPORT */

STATUS NVRAM_GetPAITTransponderListVersionInfo(_out_ NVRAM_PAIT_TRANSPONDER_LIST_VERSION_INFO *pait_transponder_list_version_info)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_PAIT_TRANSPONDER_LIST_VERSION_INFO_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NVRAM_GetPAITTransponderListVersionInfo()","Entry"));

    if (pait_transponder_list_version_info == NULL)
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "NVRAM_GetPAITTransponderListVersionInfo()"," <NULL Parameters>"));
        return status;
    }

    status = NvRamActionDo(data, E_NV_PAIT_TRANSPONDER_LIST_UPDATE_VERSION_INFO, BASE_INDEX, NV_GET);

    if (status == OK)
    {
        NvUtil_BufferToPAITTransponderListVersionInfo(data, pait_transponder_list_version_info);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_GetPAITTransponderListVersionInfo",
        " status=[%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "NVRAM_GetPAITTransponderListVersionInfo()","Exit"));
    return status;
}

STATUS NVRAM_PutPAITTransponderListVersionInfo(_in_ NVRAM_PAIT_TRANSPONDER_LIST_VERSION_INFO *pait_transponder_list_version_info)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_PAIT_TRANSPONDER_LIST_VERSION_INFO_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NVRAM_PutPAITTransponderListVersionInfo()","Entry"));

    if (pait_transponder_list_version_info == NULL)
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "NVRAM_PutPAITTransponderListVersionInfo()"," <NULL Parameters>"));
        return status;
    }

    NvUtil_PAITTransponderListVersionInfoToBuffer(data, pait_transponder_list_version_info);
    status = NvRamActionDo(data, E_NV_PAIT_TRANSPONDER_LIST_UPDATE_VERSION_INFO, BASE_INDEX, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_PutPAITTransponderListVersionInfo",
        " status=[%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "NVRAM_PutPAITTransponderListVersionInfo()","Exit"));
    return status;
}

/******************static fuction ***************************************/

#ifdef FEATURE_LNB_TYPE_MIGRATION_UNIVERSAL_TO_SUPERLNB
/*
** This function will change the LNB mode from universal to SuperLNB.
** This is done for Leo box as Universal LNB should no longer be used for tuning.
*/
static STATUS ResetLNModeToSuperLNB()
{
    STATUS status = ERROR;
    NVRAM_HEADER_INFO nv_hdr = {0};
    NVRAM_GENERAL_SETTINGS nvramData = {0};
    UBYTE cur_lnb_mode = 0;
    UBYTE new_lnb_mode = 6; /* The value stored in NVRAM is 1 less than the value exposed to EPG. For SuperLNB its 7, 7-1 = 6 for NVRAM */
    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"ResetLNModeToSuperLNB()","Entry"));

    status = NVRAM_GetNvHeaderInfo(&nv_hdr);

    /* We use number '6' instead of EPGE_NVRAM_UPDATE_VERSION intentionally to avoid this code
       from running again on next Nvram version update */
    if ((OK == status) && (nv_hdr.update_version < 6))
    {
        status = NVRAM_GetGeneralSettings(&nvramData);
        if (status == OK)
        {
            cur_lnb_mode = nvramData.satcr_mode & 0X0F;
            if(cur_lnb_mode == 0)
            {
                nvramData.satcr_mode = (nvramData.satcr_mode & BYTE_UPPER_NIBBLE) |
                                    (new_lnb_mode & BYTE_LOWER_NIBBLE);
                status = NVRAM_PutGeneralSettings (&nvramData);
            }
        }
    }
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"ResetLNModeToSuperLNB()","Exit"));
    return status;
}
#endif /* FEATURE_LNB_TYPE_MIGRATION_UNIVERSAL_TO_SUPERLNB */

/*Its will be called whn NVRAM is not clear */
static STATUS NormalBootUp()
{
    STATUS status                                   = ERROR;
    BOOLEAN is_hdr_corrupted                        = FALSE;
    BOOLEAN is_data_size_invalid                    = FALSE;
    NVRAM_RESET_SETTINGS reset_items[E_NV_MAX_ITEM] = {{0}};
    NV_TLV_MAPPER_MASK mapper_to_run                = RUN_NO_MAPPER;

    status = APIRequestNVRAM(EPG_AREA_NVRAM, f_nv_size);
    NVRAM_CRITICAL((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NormalBootUp ","APIRequestNVRAM status [%d] f_nv_size [%d]",
               status, f_nv_size));

#ifdef EPGE_TLV_NVRAM_MAPPER
    if (OK == status)
    {
        status = TLVMap_Start(reset_items);
        NVRAM_CRITICAL((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NormalBootUp ","TLVMap_Start status [%d]", status));
    }
#endif
    if (OK == status)
    {
#ifdef FEATURE_FFS
        /* restore nvram if power goes off during nvram mapper writing */
        NvUtil_RestoreNVRAMBackUp(FILE_TYPE_TLV);

#if defined(FEATURE_EPGE_NVRAM_TLV_FORMAT) && !defined(FEATURE_DISABLE_TLV_SIGNATURE_SUPPORT)
        /* create NVRAM backup for rollback */
        NvUtil_CreateNVRAMBackUpForRollback();
#endif

#endif /* FEATURE_FFS */

        status = APIGetNVRAMSize(EPG_AREA_NVRAM, &f_nv_size);
        NVRAM_CRITICAL((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NormalBootUp"," APIGetNVRAMSize [%d]  f_nv_size [%d]",
            status ,  f_nv_size));
        if (OK ==status)
        {
            status = NVRAM_CreateAndVerifyMapTable(f_nv_size, &is_hdr_corrupted, &is_data_size_invalid);

            if (OK == status)
            {
                status = NvUtil_IsMapperNeedsToRun(is_hdr_corrupted, is_data_size_invalid, &mapper_to_run);

                /* Generic mapper will only run if there is change in either format version
                   or the update version or tlv_version or when the header is corrupted */

#ifdef FEATURE_LNB_TYPE_MIGRATION_UNIVERSAL_TO_SUPERLNB
                ResetLNModeToSuperLNB();
#endif /* FEATURE_LNB_TYPE_MIGRATION_UNIVERSAL_TO_SUPERLNB */

                if ((OK == status) && (mapper_to_run != RUN_NO_MAPPER))
                {
                    status = NVMAP_Start(mapper_to_run);
                    NVRAM_CRITICAL((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NormalBootUp"," NVMAP_StartProcess status [%d] ", status));
                }

                if (OK == status)
                {
                    ResetNvRamItems(reset_items);
                    /* Run internal NVRAM mapper */
                    NvMap_RunInternalMapper(reset_items);
                }
            }
        }
        else
        {
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"NormalBootUp","APIGetNVRAMSize failed"));
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"NormalBootUp","APIRequestNVRAM or Api Malloc failed"));
    }

    NVRAM_CRITICAL((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NormalBootUp"," status [%d]", status));
    return status;
}

static STATUS CreateAndVerifyLegacyMapTable(_in_ UBYTE *data ,_in_ USHORT nv_size ,_out_ BOOLEAN *is_hdr_corrupted)
{
    STATUS status         = OK;
    USHORT nv_offset      = 0;
    TABLE_HEADER_T nv_hdr = {0};

    while (nv_offset < nv_size)
    {
#ifndef FEATURE_DISABLE_TLV_SIGNATURE_SUPPORT
        status = NvUtil_BufferToLegacyHeader(data + nv_offset, &nv_hdr);
#else
        status = NvUtil_BufferToHeader(data + nv_offset, &nv_hdr);
#endif

        if (OK == status)
        {
            f_nv_map_table[nv_hdr.tag].hoffset  = nv_offset;
            f_nv_map_table[nv_hdr.tag].doffset  = nv_offset + nv_hdr.hsize;
            nv_offset += (nv_hdr.hsize + (nv_hdr.dsize * nv_hdr.no_of_rec));
        }
        else
        {
            /* Map table creation got failed . This means header got corrupted */
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"CreateAndVerifyLegacyMapTable"," Header corrupted"));
            *is_hdr_corrupted = TRUE;
            break;
        }

        NVRAM_CRITICAL((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"CreateAndVerifyLegacyMapTable"," Tag [%d] header offset [%d] data offset[%d] ", nv_hdr.tag,
                   f_nv_map_table[nv_hdr.tag].hoffset, f_nv_map_table[nv_hdr.tag].doffset));

    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"CreateAndVerifyLegacyMapTable()"," status=[%d],hdr_corrupted [%d] ",
               status, *is_hdr_corrupted));

    return status;
}

#ifndef FEATURE_DISABLE_TLV_SIGNATURE_SUPPORT
static STATUS CreateAndVerifyExtendedMapTable(_in_ UBYTE *data ,_in_ USHORT nv_size ,_out_ BOOLEAN *is_hdr_corrupted,_out_ BOOLEAN *is_data_size_invalid)
{
    STATUS status         = OK;
    USHORT nv_offset      = 0;
    TABLE_HEADER_T nv_hdr = {0};

    while (nv_offset < nv_size)
    {
        status = NvUtil_BufferToHeader(data + nv_offset, &nv_hdr);

        if (OK == status)
        {
            f_nv_map_table[nv_hdr.tag].hoffset  = nv_offset;
            f_nv_map_table[nv_hdr.tag].doffset  = nv_offset + nv_hdr.hsize;
            nv_offset += (nv_hdr.hsize + (nv_hdr.dsize * nv_hdr.no_of_rec));
        }
        else
        {
            /* Map table creation got failed . This means header got corrupted */
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"CreateAndVerifyExtendedMapTable"," Header corrupted"));
            *is_hdr_corrupted = TRUE;
            nv_offset  += DEFAULT_HEADER_SZ;
            ScanForTlvSignature(data , &nv_offset, nv_size);
            continue;
        }

        NVRAM_CRITICAL((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"CreateAndVerifyExtendedMapTable"," Tag [%d] header offset [%d] data offset[%d] ", nv_hdr.tag,
                   f_nv_map_table[nv_hdr.tag].hoffset, f_nv_map_table[nv_hdr.tag].doffset));

    }

    if((nv_offset != nv_size) || (TRUE == IsAnyItemMissingInMapTable()))
    {
        /* Data is corrupted */
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"CreateAndVerifyExtendedMapTable"," Data corrupted"));
        *is_data_size_invalid = TRUE;
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"CreateAndVerifyExtendedMapTable()"," status=[%d],hdr_corrupted [%d],data_corrupted [%d] ",
               status, *is_hdr_corrupted,*is_data_size_invalid));

    return status;

}

/* This function scans for TLV sign and returns the starting offset of the item in which the sign is found */
static void ScanForTlvSignature(_in_ UBYTE *data ,_in_out_ USHORT *nv_offset ,_in_ USHORT nv_size )
{
    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"ScanForTlvSignature()","Entry"));

    while (*nv_offset < nv_size)
    {
        if (IsTlvSignFound(data + *nv_offset))
        {
            *nv_offset -= DEFAULT_LEGACY_HEADER_SZ;
            NVRAM_CRITICAL((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"ScanForTlvSignature()"," nv_offset returned = %d ", *nv_offset));
            break;
        }
        else
        {
            (*nv_offset)++;
        }
    }
}

/* This function checks whether the hardcoded TLV sign matches the data from specifed offset */
static BOOLEAN IsTlvSignFound(_in_ const UBYTE *data)
{
    BOOLEAN is_tlv_sign_found = FALSE;
    const UBYTE * tlv_sign    = NULL;

    tlv_sign = NVRAM_GetHardcodedTLVSign();

    if (0 == memcmp(tlv_sign , data , TLV_SIGN_LENGTH))
    {
        is_tlv_sign_found = TRUE;
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"IsTlvSignFound()"," is_tlv_sign_found = [%d] ", is_tlv_sign_found));
    return is_tlv_sign_found;
}
#endif

    /*This fuction calculated the nvram reuired for current items plus creates
    Hash table from code item is only added if has valid no of records(!0)*/

static void InitNvRamOnFirstBootUp(void)
{
    STATUS status = ERROR;
    UBYTE tag = 0;
    USHORT nv_offset = 0;

    /* Creating map table from client descriptor */
    for (tag = 0; tag < E_NV_ALL_ITEM ; tag++)
    {
        if (f_nv_desc[tag].no_of_rec)
        {
            f_nv_map_table[tag].hoffset = nv_offset;

            nv_offset += DEFAULT_HEADER_SZ +(NVRAM_SHORT * f_nv_desc[tag].var_len);
            f_nv_map_table[tag].doffset = nv_offset;
            nv_offset +=(f_nv_desc[tag].size * f_nv_desc[tag].no_of_rec);
        }
    }

    status = APIRequestNVRAM(EPG_AREA_NVRAM, nv_offset);
    NVRAM_CRITICAL((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"InitNVRAMOnFirstBootUp"," status=[%d], nv_offset:[%d]",
        status, nv_offset));
}

/*This fuction is used to reset the item depending on array passed on nvcfg_project.h
    or tlv mapper*/
static void ResetNvRamItems(NVRAM_RESET_SETTINGS *nvreset_setting)
{
    UBYTE idx = 0;

    /*reset the nvram item if there there is change in NV_RESET_ITEMS
    defined in nvcfg_project.h and update the version */
    DoClientReset(nvreset_setting);

    for (idx = 0; idx < E_NV_MAX_ITEM; idx++)
    {
        if (nvreset_setting[idx].reset_item_id != E_NV_HEADER_INFO)
        {
            NvReset_ResetSettings(nvreset_setting);
            break;
        }
    }
}

static void DoClientReset(NVRAM_RESET_SETTINGS *reset_items)
{
    STATUS status = ERROR;
    UBYTE version_idx = 0;
    UBYTE idx = 0;
    UBYTE reset_array_size = 0;
    NVRAM_HEADER_INFO nv_hdr = {0};

    /* NV_RESET_ITEMS array will be mentioned in nvcfg_project.h,
       only if any project want to reset few NvRam Items */

#ifdef NV_RESET_ITEMS
    NVRAM_RESET_SETTINGS reset_settings_array[] = NV_RESET_ITEMS;
#else
    NVRAM_RESET_SETTINGS *reset_settings_array = NULL;
#endif

    status = NVRAM_GetNvHeaderInfo(&nv_hdr);
    if (OK == status)
    {

        if (reset_settings_array != NULL)
            reset_array_size = NELEMENTS(reset_settings_array);

        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"ResetNvRamItems"," reset array size  [%d] nv_hdr.reset_version [%d]",
            reset_array_size, nv_hdr.reset_version));

        if (nv_hdr.reset_version != reset_array_size)
        {
            /*For loop will run only when extra nvram item is added in reset array list */
            for (version_idx = nv_hdr.reset_version; version_idx < reset_array_size; version_idx++)
            {
                if (reset_settings_array[version_idx].reset_item_id)
                {
                    idx = reset_settings_array[version_idx].reset_item_id;
                    reset_items[idx].reset_item_id = reset_settings_array[version_idx].reset_item_id;
                    reset_items[idx].field_reset_mask |= reset_settings_array[version_idx].field_reset_mask;
                }
            }

           /*update the reset version when element is either deleted/added in/from reset
            array list and update the reset version in header info*/
            nv_hdr.reset_version = reset_array_size;
            status = NVRAM_PutNvHeaderInfo(&nv_hdr);
        }
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"ResetNvRamItems"," nv_hdr.reset_version [%d]", nv_hdr.reset_version));
}

/*  This funtion uses map table write header amd data .So  Map table should be created
    before calling this fuction.*/

static STATUS InitNvRamWithDefaultData(void)
{
    STATUS status = OK;
    UBYTE ch = 0;
    UBYTE hdr_buff[MAX_HEADER_SIZE] = {0};
    USHORT offset = 0;
    USHORT total_elements = NELEMENTS(f_nv_desc);
    E_NVRAM_ITEM_ID item_idx= 0;
    TABLE_HEADER_T nv_hdr = {0};
    NVRAM_RESET_SETTINGS reset_items[E_NV_ALL_ITEM]= {{0}};
#ifdef ENABLE_NVM_DEBUG_PROFILE
    NVRAM_ITEM_ID nv_item_id = NV_LAST_ITEM_ID;
    UBYTE nv_item_name[NVRAM_EPG_FIELD_NAME_MAX_CHAR] = {0};
#endif

    for (item_idx = 0; item_idx < total_elements; item_idx++)
    {
        status = NVRAM_CreateHeaderByItemID(item_idx, &nv_hdr);
        if (OK == status)
        {
            /*Header and data will be written two seperate calls because
            NVram Write mechanism itself take care create checksum and write */
            NvUtil_HeaderToBuffer(hdr_buff, &nv_hdr);

            offset = f_nv_map_table[item_idx].hoffset;
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"InitializeNVRAMWithDefaultData"," item_id [%d] hsize=[%d] offset[%d]",
                item_idx, nv_hdr.hsize ,offset));

            SET_INUSE(&ch, 0);
            status = APIWriteNVRAM(EPG_AREA_NVRAM, offset, 1, &ch);

            /*  Now write the data */
#ifdef ENABLE_NVM_DEBUG_PROFILE
                nv_item_id = NvUtil_GetNonTLVItemIdFromTLVItemId(item_idx);
                NvUtil_GetItemNameFromNonTLVItemId(nv_item_id, nv_item_name);

                status |= APIWriteNVRAM_Debug(EPG_AREA_NVRAM , offset+1, nv_hdr.hsize-1,
                    (void *)(((BYTE *)hdr_buff)+1), nv_item_name);
#else
                status |= APIWriteNVRAM(EPG_AREA_NVRAM, offset+1, nv_hdr.hsize-1,
                    (void *)(((BYTE *)hdr_buff)+1));
#endif

            if (OK == status)
            {
                /*  Now, rewrite the inuse and checksum byte */
                SET_INUSE(&ch, 1);
                SET_CHECKSUM(&ch, CheckSum(hdr_buff,nv_hdr.hsize));

                status = APIWriteNVRAM(EPG_AREA_NVRAM, offset, 1, &ch);
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE," APIWriteNVRAM ","status=[%d]", status));
            }
            else
            {
                NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"InitializeNVRAMWithDefaultData ","Error writing NVRAM"));
            }
        }
    }

     reset_items[0].reset_item_id = E_NV_ALL_ITEM;
     reset_items[0].field_reset_mask = E_NV_ALL_FIELD_MASK;

    NvReset_ResetSettings(reset_items);

    NVRAM_CRITICAL((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_InitializeWithDefaultData "," :status [%d] ", status));
    return status;
}

/* Reads, Writes NVRAM data through the interface provided by core */
static STATUS NvRamActionDo(const void *data, E_NVRAM_ITEM_ID tag, USHORT nv_idx,
    NVRAM_ACTION action)
{
    STATUS status = OK;
    UBYTE ch = 0;
    USHORT offset = 0;
    NV_ITEM_DESC nvram_desc= {0};
#ifdef ENABLE_NVM_DEBUG_PROFILE
    NVRAM_ITEM_ID nv_item_id = NV_LAST_ITEM_ID;
    UBYTE nv_item_name[NVRAM_EPG_FIELD_NAME_MAX_CHAR] = {0};
#endif

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NvRamActionDo()"," tag [%d] in_idx [%d] action[%d]", tag, nv_idx,action));

   status = NVRAM_GetDescriptorByItemID(tag, &nvram_desc);
   if ((OK == status) && (nvram_desc.no_of_rec > nv_idx))
    {
        offset = f_nv_map_table[tag].doffset + nvram_desc.size * nv_idx;

#ifdef ENABLE_NVM_DEBUG_PROFILE
            nv_item_id = NvUtil_GetNonTLVItemIdFromTLVItemId(tag);
            NvUtil_GetItemNameFromNonTLVItemId(nv_item_id, nv_item_name);
#endif

        switch(action)
        {
        case NV_PUT:
            status = APIReadNVRAM(EPG_AREA_NVRAM, offset, 1, &ch);
            if (OK == status)
            {
                /* First set the inuse bit in NVRAM to 0 so that we can find out later
                if the write failed in the middle(e.g. power failure) */
                SET_INUSE(&ch, 0);
                status = APIWriteNVRAM(EPG_AREA_NVRAM, offset, 1, &ch);

                /*  Now write the data */
#ifdef ENABLE_NVM_DEBUG_PROFILE
                status |= APIWriteNVRAM_Debug(EPG_AREA_NVRAM , offset+1, nvram_desc.size-1,
                    (void *)(((BYTE *)data)+1), nv_item_name);
#else
                status |= APIWriteNVRAM(EPG_AREA_NVRAM, offset+1, nvram_desc.size-1,
                   (void *)(((BYTE *)data)+1));
#endif
                if (OK == status)
                {
                    /*  Now, rewrite the inuse and checksum byte */
                    SET_INUSE(&ch, 1);
                    SET_CHECKSUM(&ch, CheckSum(data, nvram_desc.size));
                    status = APIWriteNVRAM(EPG_AREA_NVRAM, offset, 1, &ch);
                }
                else
                {
                    NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"NvRamActionDo"," NV_PUT:Error writing NVRAM"));
                }
            }
            else
            {
                NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"NvRamActionDo"," NV_PUT: Failed NVRAM reading"));
            }
            break;  /* NV_PUT */

        case NV_GET:
#ifdef ENABLE_NVM_DEBUG_PROFILE
            status = APIReadNVRAM_Debug(EPG_AREA_NVRAM, offset, nvram_desc.size,(void *)data,
                nv_item_name);
#else
            status = APIReadNVRAM(EPG_AREA_NVRAM, offset, nvram_desc.size,(void *)data);
#endif
            if (OK == status)
            {
                /* if inuse flag is not set */
                if (GET_INUSE(data) == 0)
                {
                    NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"NvRamActionDo()"," offset=[%d] => actual_checksum=[0x%x] "
                        "expected_checksum=[0x%x] INUSE_VAL=[%d]", offset,
                        GET_CHECKSUM(data), CheckSum(data,nvram_desc.size), GET_INUSE(data)));
                    status = NSTATUS_ERROR_EMPTY;
                }
                /* if Checksum is not correct */
                else if (GET_CHECKSUM(data) != CheckSum(data, nvram_desc.size))
                {
                    NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"NvRamActionDo()","offset=[%d] => actual_checksum=[0x%x]"
                        "expected_checksum=[0x%x]", offset, GET_CHECKSUM(data),
                        CheckSum(data, nvram_desc.size)));
                    status = NSTATUS_ERROR_CSUM;
                }
            }
            else
            {
                NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"NvRamActionDo()"," NV_GET: Failed NVRAM reading"));
            }
            break;  /* NV_GET */

        default:
            break;
        }
    }
    else
    {
        NVRAM_MSG((CORE_SEVERITY_WARNING,INS_FILE_LINE,"NvRamActionDo"," Item not present in NVRAM "));
    }

    return status;
}

static STATUS NvRamActionDoList(BYTE *data, E_NVRAM_ITEM_ID tag, NVRAM_ACTION action)
{
    STATUS status = ERROR;
    UBYTE  ch = 0;
    BYTE *temp = NULL;
    USHORT  nvram_offset = 0;
    USHORT data_offset = 0;
    USHORT data_size = 0;
    USHORT counter = 0;
    USHORT offset = 0;
    NV_ITEM_DESC nvram_desc= {0};
#ifdef ENABLE_NVM_DEBUG_PROFILE
    NVRAM_ITEM_ID nv_item_id = NV_LAST_ITEM_ID;
    UBYTE nv_item_name[NVRAM_EPG_FIELD_NAME_MAX_CHAR] = {0};
#endif

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NvRamActionDoList()"," item_id [%d] action[%d]", tag, action));

    status = NVRAM_GetDescriptorByItemID(tag, &nvram_desc);
    if (OK == status)
    {
        offset = f_nv_map_table[tag].doffset ;
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NvRamActionDoList() ","offset =[%d]", offset));

        data_size = nvram_desc.no_of_rec * nvram_desc.size;
        temp =(BYTE *)APIMalloc(data_size);
        if (temp != NULL)
        {

#ifdef ENABLE_NVM_DEBUG_PROFILE
            nv_item_id = NvUtil_GetNonTLVItemIdFromTLVItemId(tag);
            NvUtil_GetItemNameFromNonTLVItemId(nv_item_id, nv_item_name);
#endif

            switch (action)
            {
            case NV_PUT:
            status = APIReadNVRAM(EPG_AREA_NVRAM, offset, 1, &ch);

            if (OK == status)
            {
                for (counter = 0 ; counter < nvram_desc.no_of_rec; counter++)
                {
                    data_offset = nvram_offset;
                    NVRAM_COPY(temp, data + nvram_offset , nvram_offset, nvram_desc.size);
                    SET_INUSE (&ch, 1);
                    SET_CHECKSUM(&ch, CheckSum(temp, nvram_desc.size));
                    memcpy(data + data_offset,&ch,1);
                }
#ifdef ENABLE_NVM_DEBUG_PROFILE
                status = APIWriteNVRAM_Debug(EPG_AREA_NVRAM,(USHORT)(offset),(USHORT)(data_size),
                    (void *)((BYTE *)data), nv_item_name);
#else
                status = APIWriteNVRAM(EPG_AREA_NVRAM,(USHORT)(offset),(USHORT)(data_size),
                    (void *)((BYTE *)data));
#endif
                }
                else
                {
                    NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"NvRamActionDoList()"," NV_PUT: Failed Reading NVRAM"));
                }
                break;
            case NV_GET:
#ifdef ENABLE_NVM_DEBUG_PROFILE
            status = APIReadNVRAM_Debug(EPG_AREA_NVRAM, offset, data_size,
                (void *)data, nv_item_name);
#else
            status = APIReadNVRAM(EPG_AREA_NVRAM, offset, data_size,(void *)data);
#endif
            if (OK == status)
            {
                for (counter = 0 ; counter < nvram_desc.no_of_rec; counter++)
                {
                    NVRAM_COPY(temp, data+nvram_offset , nvram_offset , nvram_desc.size);
                    if (GET_INUSE(temp) == 0)
                    {
                        status = NSTATUS_ERROR_EMPTY;
                    }
                    else if (GET_CHECKSUM(temp) != CheckSum(temp, nvram_desc.size))
                    {
                        status |= NSTATUS_ERROR_CSUM;
                        break;
                    }
                }
            }
            else
            {
                NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"NvRamActionDoList","NV_GET: Failed Reading NVRAM"));
            }
            break;

            default:
            break;
            }
            APIFree(temp);
            temp = NULL;
        }
        else
        {
            NVRAM_FATAL((CORE_SEVERITY_FATAL,INS_FILE_LINE,"NvRamActionDoList APIMalloc Fails"," size [%d]",data_size));
        }
    }
    else
    {
        NVRAM_MSG((CORE_SEVERITY_WARNING,INS_FILE_LINE,"NvRamActionDo"," Item not present in NVRAM"));
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NvRamActionDoList","Return status=[%d]", status));
    return status;
}

/* This function scans for all valid nvram items and writes it in to nvram,updates the nvram size and adds the corrupted items in to recovery list */
static STATUS HandleHeaderCorruption(_in_ UBYTE *old_nvram_area ,_in_ USHORT nv_size ,_in_ BOOLEAN is_legacy_tlv_hdr)
{
    STATUS status             = ERROR;
    UBYTE *write_buffer       = NULL;
    UBYTE *read_buffer        = old_nvram_area;
    USHORT read_offset        = 0;
    USHORT write_offset       = 0;
    USHORT item_size          = 0;
    UBYTE  tag                = 0;
    TABLE_HEADER_T  nv_hdr    = {0};
    TABLE_INFO_T table_info   = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"HandleHeaderCorruption()","Entry"));

    write_buffer = (UBYTE *) APIMalloc((size_t)nv_size);
    if (NULL == write_buffer)
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"HandleHeaderCorruption"," APIMalloc Failed"));
        return status;
    }

#ifdef FEATURE_FFS
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"HandleHeaderCorruption ","init old_nvram_area[%d],old_nvram_size[%d]",
               old_nvram_area,nv_size));
    NvUtil_BackUpNvRAMData(FILE_TYPE_TLV, old_nvram_area,nv_size);
#endif

    memset((void *)write_buffer, 0x00, (size_t)nv_size);

    /* Scan for all valid NVRAM items and store it in write_buffer */
    for (tag = 0 ; tag < E_NV_ALL_ITEM ; tag++)
    {
        if (NVRAM_IsItemAvailable(tag))
        {
            read_offset = f_nv_map_table[tag].hoffset;
#ifndef FEATURE_DISABLE_TLV_SIGNATURE_SUPPORT
            if (!is_legacy_tlv_hdr)
#endif
            {
                status = NvUtil_BufferToHeader(read_buffer + read_offset, &nv_hdr);
            }
#ifndef FEATURE_DISABLE_TLV_SIGNATURE_SUPPORT
            else
            {
                status = NvUtil_BufferToLegacyHeader(read_buffer + read_offset, &nv_hdr);
            }
#endif
            if (OK == status)
            {
                item_size    = (nv_hdr.hsize) + (nv_hdr.dsize * nv_hdr.no_of_rec);
                memcpy( write_buffer + write_offset, read_buffer + read_offset, item_size);
                table_info.hoffset = write_offset;
                table_info.doffset = write_offset + nv_hdr.hsize;
                NVRAM_SetMaptableInfo(tag , &table_info);
                write_offset += item_size;
            }
            else
            {
                NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE,"HandleHeaderCorruption"," Not a valid scenario"));
            }
        }
    }

    if (OK == status)
    {
        /* Write the contents of write_buffer in to NVRAM */
        status = APIWriteNVRAM(EPG_AREA_NVRAM, 0, (USHORT)nv_size, (void *)write_buffer);
        NVRAM_CRITICAL((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"HandleHeaderCorruption",
            "APIWriteNVRAM status [%d] ", status));

        /* Update the nvram size upto the valid area. Same area need to be
           requested with core . So core should also have valid Epg nvram size */
        NVRAM_UpdateNvramSize(write_offset);
    }

    /* Add the below item in recovery list which are got reset during corruption */
    for (tag = 0; tag < E_NV_ALL_ITEM ; tag++)
    {
        /*Skip the item if item in not present in code configuration */
        if (!f_nv_desc[tag].no_of_rec)
            continue;

        if (!NVRAM_IsItemAvailable(tag))
        {
            NvRecover_AddItem(tag);
            NVRAM_CRITICAL((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"HandleHeaderCorruption ","item added in recovery"
                       " list tag=[%d]", tag));
        }
    }

    API_MEM_FREE(&write_buffer);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"HandleHeaderCorruption ","status =[%d]", status));
    return status;
}

/* To mark setup done flag in nvram */
static void MarkSetupDone(void)
{
    NVRAM_HEADER_INFO nv_hdr = {0};

    if (OK == NVRAM_GetNvHeaderInfo(&nv_hdr))
    {
        if (!nv_hdr.setup_done)
        {
            nv_hdr.setup_done = TRUE;
            NVRAM_PutNvHeaderInfo(&nv_hdr);
        }
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"MarkSetupDone ",""));
}

static USHORT ValidateNvRamArea(void)
{
    STATUS status = ERROR;
    USHORT nv_size = 0;
    NV_TLV_MAPPER_MASK mapper_to_run =  RUN_NO_MAPPER;

    /* Calculate the NVRAM size required from config */
    nv_size = NVRAM_GetCodeSize();
    status = APIRequestNVRAM(EPG_AREA_NVRAM, nv_size);
    NVRAM_CRITICAL((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"ValidateNvRamArea ",
        "APIRequestNVRAM status [%d] size [%d]",
        status, nv_size));

    /* Check for Header corruption or old NVRAM version is of NON TLV */
    if (OK == status)
    {
        status |= NvUtil_IsMapperNeedsToRun( FALSE , FALSE , &mapper_to_run );

        if ((OK != status) || TRUE == IS_DATA_MAPPER_NEEDS_TO_RUN(mapper_to_run))
        {
            nv_size = 0;
        }
    }
    return nv_size;
}

static STATUS CheckNVMCorruption( _out_ BOOLEAN *nvm_corruption_status)
{
    STATUS status = ERROR;

    /* Check for NVM manager corruption*/
    status = APIGetNvmManagerCorruptionStatus(EPG_AREA_NVRAM, nvm_corruption_status);
    NVRAM_CRITICAL((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"CheckNVMCorruption APIGetNvmCorruptionStatus ",
        "nvm_corruption_status [%d], status = %d", *nvm_corruption_status, status));

    if (status == OK && *nvm_corruption_status == TRUE)
    {
        f_nv_size = ValidateNvRamArea();
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"CheckNVMCorruption ValidateNvRamArea",
            " initiate_first_bootup [%s]",
            f_nv_size? "FALSE" : "TRUE"));

        if (!f_nv_size)
        {
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"CheckNVMCorruption: NVM Corrupt case: ValidateNvRamArea failed!!!"," "));
            NvRecover_AddItem(E_NV_ALL_ITEM);
        }
    }
    else if (ILLEGAL_FEATURE == status)
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"CheckNVMCorruption: APIGetNvmManagerCorruptionStatus: ILLEGAL_FEATURE"," "));
    }

    return status;
}

static void CorruptionDoPostProcess(_in_ BOOLEAN nvm_corruption_status)
{
    STATUS status = ERROR;
    NVRAM_CORRUPTION_INFO corruption_info = {0};

    /* Reset NVM Manager corruption status if corruption has happened */
    if (nvm_corruption_status)
    {
        status = APIResetNvmManagerCorruptionStatus(EPG_AREA_NVRAM);
        NVRAM_CRITICAL((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"CorruptionDoPostProcess APIResetNvmManagerCorruptionStatus",
            " status = %d", status));
    }

    if (TRUE == NvRecover_IsItemRecoved())
    {
        NVRAM_CRITICAL((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"CorruptionDoPostProcess: STORAGE_SetCorruptionFlag"," "));
        NvReset_AddItem(E_NV_DATA_CORRUPTION,0);
        /* If any of the items recovered or header corruption has happened
           update corruption date */
        if (OK == NVRAM_GetCorruptionInfo(&corruption_info))
        {
            corruption_info.counter += 1;
            NVRAM_PutCorruptionInfo(&corruption_info);
        }
    }
    /* check if auto scan is returned , if yes enable the set updone flag */
    if ((TRUE == CLIENT_IsAutoScanOnStartupEnabled())
        &&(TRUE == NvRecover_IsAutoScanRequiredOnCorruption()))
    {
        NVRAM_CRITICAL((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"CorruptionDoPostProcess: MarkSetupDone"," "));
        MarkSetupDone(); /* To initate auto scan in transportstream_init*/
    }
}

#ifdef EPGE_DEBUG_NVRAM
/* Prints the nvram data for given size. Used only for debugging purpose */
STATUS NVRAM_DoNVRAMDump( USHORT size )
{
    STATUS status = ERROR;
    UBYTE *ptr = NULL;
    UBYTE *tempptr = NULL;
    USHORT idx = 0;

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_DoNVRAMDump() ","size=[%d]", size));
    ptr =(UBYTE *) APIMalloc(size);

    if (ptr != NULL)
    {
        status = APIReadNVRAM(EPG_AREA_NVRAM,0, size,(void*) ptr);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_DoNVRAMDump()"," APIReadNVRAM status=[%d]", status));

        tempptr = ptr;
        for ( idx =0; idx < size; idx++)
        {
            CoreDebug("0x%02x",(0xFF & *tempptr));
            tempptr++;
        }
        APIFree((void*)ptr);
        ptr = NULL;
    }
    else
    {
        NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"NVRAM_DoNVRAMDump() Malloc failed for size=[%d]", size,""));
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"NVRAM_DoNVRAMDump() ","status=[%d]", status));
    return status;
}

#endif

static void PrintNvDescriptor(void)
{
#ifdef _DEBUG

    UBYTE total_elements = NELEMENTS(f_nv_desc);
    UBYTE tag = 0;
    UBYTE var_idx = 0;

    NVRAM_CRITICAL((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"PrintNVDescriptor"));

    for (tag = 0; tag < total_elements; tag++)
    {
        NVRAM_CRITICAL((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"PrintNVDescriptor","item id [%d] size[%d] no_of_rec[%d] var_len[%d]",
            f_nv_desc[tag].id , f_nv_desc[tag].size, f_nv_desc[tag].no_of_rec,
            f_nv_desc[tag].var_len));

        for (var_idx= 0; var_idx < f_nv_desc[tag].var_len; var_idx++)
        {
            NVRAM_CRITICAL((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"PrintNVDescriptor","var_idx [%d]",f_nv_desc[tag].var_ele_size[var_idx]));
        }
    }
#endif
}

static void PrintMapTable(void)
{
#ifdef _DEBUG

    UBYTE total_elements = NELEMENTS(f_nv_desc);
    UBYTE tag = 0;

    NVRAM_CRITICAL((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"********PrintMaptable***********"));
    for (tag = 0; tag < total_elements; tag++)
    {
        NVRAM_CRITICAL((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"PrintMapTable"," tag [%d] header offset [%d] data offset[%d] ",tag ,
            f_nv_map_table[tag].hoffset, f_nv_map_table[tag].doffset));
    }
#endif
}

static BOOLEAN IsCustomMappingRequired(void)
{
    BOOLEAN is_required  = FALSE;

#ifdef FEATURE_EPGE_CUSTOM_NVRAM_MAPPER
    is_required = CUSTOMMAP_IsMappingRequired();
#endif

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"IsCustomMappingRequired()"," is_required = [%d]", is_required));

    return is_required;
}

static STATUS DoCustomNvramMapping(_in_out_ USHORT *old_nvram_size)
{
    STATUS status = ERROR;

#ifdef FEATURE_EPGE_CUSTOM_NVRAM_MAPPER
    status = CUSTOMMAP_DoMapping(old_nvram_size);
#endif

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"DoCustomNvramMapping()"," status: [%d]", status));
    return status;
}


static BOOLEAN IsAnyItemMissingInMapTable(void)
{
    E_NVRAM_ITEM_ID item_idx = 0;
    USHORT total_elements = NELEMENTS(f_nv_desc);
    BOOLEAN is_item_missing = FALSE;

    for (item_idx = 0;item_idx < total_elements;item_idx++)
    {
        if (f_nv_desc[item_idx].no_of_rec)
        {
            if (!NVRAM_IsItemAvailable(item_idx))
            {
                is_item_missing = TRUE;
                break;
            }
        }
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"IsAnyItemMissingInMapTable()"," is_item_missing: [%d]", is_item_missing));
    return is_item_missing;
}
