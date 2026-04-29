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
#include "api_ffs.h"
#include "apinvram.h"
#include "apisvm.h"
#include "api_cmm.h"
#include "locator.h"
#include "apigui.h"
#include "apicagen.h"
#include "apiinit.h"
#include "apisienq.h"
#include "apimodem.h"
#include "apicaprv.h"
#include "apidld.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apidlddg.h"
#include "apicontext.h"

#include "nvcfg.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "nvrammapper.h"
#include "nvram.h"
#include "nvutil.h"
#include "nvreset.h"
#include "nvrecover.h"
#include "storage_ffs.h"
#include "storage_config.h"
#include "storage_debug.h"
#include "client_cfg.h"

/* generalization of debug macro for this file specific macro */

#define BLOCKED_BUFFER_SIZE    (EPGE_NV_MAX_BLOCKED_SERVICES* NVRAM_BLOCKED_CHANNEL_SZ)

/******************************************************************************
NOTE:
****
Application NVRAM Map
=====================
NVRAM is divided into following blocks:
1. NVRAM_VERSION
2. NVRAM_GENERAL_SETTINGS
3. ENTRY_POINTs
4. FAVORITE_CHANNELs
5. BOOKED_PROGRAMs

:

This module centralizes NVRAM access, dealing with access,
checksums, and recovery.

Notes:

1> The API is caching NVRAM so we don't have to.

2> The inuse flag on each record is also used as a slot semaphore
during writes. This means that writing a record to NVRAM is:

1) Unset inuse bit.
2) Write record.
3) Reset inuse bit.

This prevents corruption due to power out in the middle of a
a write record. Otherwise we would have to rely on a 7 bit checksum
which is insufficient. However this means that NVRAM will
burn out twice as fast since the inuse bit is written twice for
every record write.

The checksum algorithm is quick&dirty and may not be appropriate.

3> For BOOKED_PROGRAM info,
- Date/time can be compressed
******************************************************************************/

/* Defines */
/* Size of every element */
#define NVRAM_VERSION_SZ                                ((NVRAM_BYTE*4))

#define NVRAM_GENERAL_SETTINGS_SZ                       ((NVRAM_BYTE*2)  +      \
                                                         (NVRAM_SHORT*3) +      \
                                                         (NVRAM_BYTE*3)  +      \
                                                         (NVRAM_BYTE*3)  +      \
                                                         (NVRAM_SHORT*2) +      \
                                                         (NVRAM_BYTE*3)  +      \
                                                         (NVRAM_SHORT*1) +      \
                                                         (NVRAM_BYTE*4)  +      \
                                                         (NVRAM_SHORT*1)  +     \
                                                         (NVRAM_BYTE*6)  +      \
                                                         (NVRAM_SHORT*1) +\
                                                         (NVRAM_BYTE*NVRAM_NUM_SPARE_BYTES))

#define NVRAM_ENTRY_POINT_SZ                            ((NVRAM_BYTE)         \
                                                          +  (NVRAM_BYTE*EPGE_NV_MAX_SATELLITE_NAME) \
                                                          +  (NVRAM_BYTE)     \
                                                          +  (NVRAM_LONG*2)     \
                                                          +  (NVRAM_SHORT)    \
                                                          +  (NVRAM_BYTE*4))


#define NVRAM_FAVORITE_CHANNEL_SZ                       ((NVRAM_BYTE)         \
                                                            + ((NVRAM_SHORT + NVRAM_BYTE) * EPGE_NV_MAX_FAV_SERVICES))

#define NVRAM_EPG_BUFFER_SZ                             ((NVRAM_BYTE)         \
                                                          + ((NVRAM_BYTE)))


#define NVRAM_USER_SZ                                   ((NVRAM_BYTE)         \
                                                          + ((NVRAM_BYTE)*(EPGE_NV_MAX_USER_NAME)))


#define NVRAM_ACTIVE_USER_SZ                            ((NVRAM_BYTE)             \
                                                          + (NVRAM_SHORT))


#define NVRAM_XTV_GENERAL_SETTINGS_SZ                   ((NVRAM_BYTE)         \
                                                          + (NVRAM_LONG*4)      \
                                                          + (NVRAM_SHORT)     \
                                                          + (NVRAM_LONG))


#define NVRAM_BLOCKED_CHANNEL_SZ                        ((NVRAM_BYTE)         \
                                                          + ((NVRAM_SHORT)))


#define NVRAM_DOLBY_DIGITAL_SETTINGS_SZ                 (NVRAM_BYTE * 4)


#define NVRAM_CURRENCY_FORMAT_SZ                        (  (NVRAM_BYTE*4)                               \
                                                            + ((NVRAM_BYTE)*(NVRAM_MAX_SYMBOL_CHARS))   \
                                                            + ((NVRAM_BYTE)*(NVRAM_MAX_SYMBOL_CHARS)))


#define NVRAM_BOOKED_PROGRAM_SZ                         ((NVRAM_BYTE)                     \
                                                            + (NVRAM_SHORT)               \
                                                            + (NVRAM_DVB_EVENT_REF_SZ*1)       \
                                                            + (NVRAM_BYTE*EPGE_NV_MAX_EXTRA_DATA_NVRAM_BOOKED_PROGRAM)   \
                                                            + (NVRAM_SHORT)                 \
                                                            + (NVRAM_BYTE*EPGE_NV_MAX_EVENT_NAME_SIZE)   \
                                                            + (NVRAM_BYTE*2)                \
                                                            + (NVRAM_SHORT*2)               \
                                                            + (NVRAM_LONG)                \
                                                            + (NVRAM_SHORT)               \
                                                            + (NVRAM_BYTE*2)                \
                                                            + (NVRAM_LONG)                \
                                                            + (NVRAM_SHORT)               \
                                                            + (NVRAM_BYTE))


#define NVRAM_LAST_TUNED_CHANNEL_SZ                     ((NVRAM_BYTE) + (NVRAM_SHORT * 2))


#define NVRAM_OTHER_NETWORK_SERVICE_INFO_SZ             ((NVRAM_BYTE*2)                       \
                                                            + (NVRAM_EPG_DELIVERY_DESC_SZ)     \
                                                            + (NVRAM_DVB_SERVICE_REF_SZ)     \
                                                            + (NVRAM_BYTE)                \
                                                            + ((NVRAM_BYTE)*(EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME)) \
                                                            + (NVRAM_BYTE))


#define NVRAM_LNB_CONFIG_SZ                             ((NVRAM_BYTE)               \
                                                            +(NVRAM_SHORT*3)        \
                                                            +(NVRAM_LONG*2))


#define NVRAM_NETWORK_CONFIG_SZ                         ((NVRAM_BYTE)               \
                                                            +(NVRAM_BYTE)           \
                                                            +(NVRAM_LONG*2)         \
                                                            +(NVRAM_SHORT)          \
                                                            +(NVRAM_BYTE*4)         \
                                                            +(NVRAM_SHORT))


#define NVRAM_NETWORK_INFO_SZ                           ((NVRAM_BYTE)               \
                                                            +(NVRAM_SHORT*2)        \
                                                            +(NVRAM_LONG))

#define NVRAM_SCART_SETTINGS_SZ                            (NVRAM_BYTE*5)

#define NVRAM_HD_SETTINGS_SZ                           ((NVRAM_SHORT * 2)               \
                                                            +(NVRAM_BYTE * EPGE_NV_MAX_USER_VIDEO_MODES)    \
                                                             +(NVRAM_BYTE * 5))

#define NVRAM_SATCR_CONFIG_SZ                          ((NVRAM_BYTE*1)          \
                                                        +(NVRAM_BYTE * MAX_USERBAND)         \
                                                        +(NVRAM_SHORT * MAX_USERBAND)        \
                                                        +(NVRAM_LONG * MAX_USERBAND))

#define NVRAM_AUDIO_CONTROL_SZ                            (NVRAM_BYTE * 2)

#define NVRAM_IPCONFIG_CONTROL_SZ                       ((NVRAM_BYTE * 3) +     \
                                                         (NVRAM_BYTE * MAX_IP_ADDR_LEN * 5))
#define NVRAM_AUTO_STANDBY_SETTINGS_SZ      ((NVRAM_BYTE)               \
                                                + (NVRAM_BYTE)          \
                                                +(NVRAM_SHORT*3)        \
                                                +(NVRAM_BYTE))

#define NVRAM_BISS_CONFIG_SZ                            ((NVRAM_BYTE * 1) +     \
                                                         (NVRAM_SHORT * 3 * EPGE_NV_MAX_BISS_WORDS) +     \
                                                         (NVRAM_BYTE * EPGE_NV_MAX_BISS_WORD_LENGTH * EPGE_NV_MAX_BISS_WORDS))


#define NVRAM_REMOTE_BOOKING_SZ                       ((NVRAM_BYTE)         \
                                                + ((NVRAM_LONG + NVRAM_SHORT) * (EPGE_NV_MAX_REMOTE_BOOKING)))


#define NVRAM_BOOKED_PROGRAM_HISTORY_SZ             ((NVRAM_BYTE)    \
                                                                                + ((NVRAM_BYTE)*(EPGE_NV_MAX_EVENT_NAME_SIZE)) \
                                                                                + ((NVRAM_BYTE)*(EPGE_NV_EXTENDED_PURCHASE_BUFFER_SIZE)) \
                                                                                + (NVRAM_LONG) \
                                                                                + (NVRAM_BYTE) \
                                                                                + (NVRAM_BYTE) \
                                                                                + (NVRAM_LONG) \
                                                                                + (NVRAM_SHORT))

#define NVRAM_PPCCONFIG_PARAMS_SZ                          ((NVRAM_BYTE ) + \
                                                    (NVRAM_BYTE ) + \
                                                                            (PPC_DURATION) + \
                                                                            (PPC_DURATION) + \
                                                                            (PPC_DURATION) + \
                                                                            (PPC_DURATION) + \
                                                                            (PPC_DURATION) + \
                                                                            (PPC_DURATION))

#define NVRAM_SECONDARY_PIN_CONTROL_SZ              ((NVRAM_BYTE)   \
                                                    +(NVRAM_BYTE*NVRAM_MAX_PIN_LENGTH)  \
                                                    +(NVRAM_BYTE)   \
                                                    +(NVRAM_BYTE*4))

#define NVRAM_PROFILE_SERVICE_LIST_SZ               ((NVRAM_BYTE*2)  \
                                                    + ((NVRAM_SHORT) * (EPGE_NV_MAX_NUM_PROFILE_SERVICES)))

#define NVRAM_GIRGIT_EMM_SZ                                 ((NVRAM_BYTE)\
                                                         +(NVRAM_LONG*3)\
                                                         +(NVRAM_BYTE*4) \
                                                         +(NVRAM_LONG) \
                                                         +(NVRAM_BYTE) \
                                                         +(NVRAM_LONG*3) \
                                                         +(NVRAM_SHORT) \
                                                         +(NVRAM_LONG*2)\
                                                         +(NVRAM_BYTE)\
                                                         +(NVRAM_DU_CFG_REF_SZ))

#define NVRAM_DU_CFG_SZ                                 ((NVRAM_BYTE)\
                                                         +(NVRAM_LONG*3)\
                                                         +(NVRAM_BYTE*2) \
                                                         +(NVRAM_LONG*4) \
                                                         +(NVRAM_BYTE) \
                                                         +(NVRAM_DU_CFG_REF_SZ) \
                                                         +(NVRAM_BYTE*10))

#define NVRAM_CALLER_ID_SETTINGS_SZ                  ((NVRAM_BYTE)      \
                                                        +(NVRAM_BYTE)       \
                                                           +(NVRAM_BYTE*EPGE_NV_CALLER_ID_BUFFER_SIZE))

#define NVRAM_DU_DIAGNOSTICS_SZ                          ((NVRAM_BYTE)\
                                                         +(NVRAM_LONG)\
                                                         +(NVRAM_BYTE*2)\
                                                         +(NVRAM_LONG*2)\
                                                         +(NVRAM_BYTE)\
                                                         +(NVRAM_DU_CFG_REF_SZ))

#define NVRAM_HOME_TS_REF_SZ                       ((1*NVRAM_BYTE)         \
                                                    + (NVRAM_SHORT + NVRAM_SHORT))


#define NVRAM_CARD_SLOT_PPVDATA_SZ                   ((NVRAM_BYTE)      \
                                                        +(NVRAM_LONG*2)         \
                                                           +(NVRAM_BYTE*3))

#define NVRAM_BOX_INFO_SZ                               ((NVRAM_BYTE) \
                                                        + (NVRAM_BYTE * EPGE_MAX_SW_VERSION_SIZE) \
                                                        + (NVRAM_BYTE * EPGE_MAX_SW_VERSION_SIZE) \
                                                        + (NVRAM_BYTE) \
                                                        + (NVRAM_BYTE) \
                                                        + (NVRAM_LONG))

#define NVRAM_USER_MONITORING_SZ                         ((NVRAM_BYTE) \
                                                         +(NVRAM_BYTE) \
                                                         +(NVRAM_SHORT) \
                                                         +(NVRAM_SHORT))

#define NVRAM_PIN_CONTROL_SZ                          ((NVRAM_BYTE*1)          \
                                                        +(NVRAM_BYTE*2))

#define NVRAM_SCREENSAVER_SETTINGS_SZ   ((NVRAM_BYTE) \
                                        +(NVRAM_BYTE*3))

#define NVRAM_STORAGE_DEVICE_LIST_SZ                    ((NVRAM_BYTE) \
                                                         + ((NVRAM_LONG * 3) * EPGE_NV_MAX_STORAGE_DEVICE))

#define NVRAM_THEME_INFO_SZ                             ((NVRAM_BYTE) \
                                                        + (NVRAM_LONG) \
                                                        + (NVRAM_BYTE * 3))

#define NVRAM_OCT_SERVER_INFO_SZ                        ((NVRAM_BYTE) \
                                                        + (NVRAM_BYTE * EPGE_NV_MAX_SERVER_ADDRESS_LENGTH) \
                                                        + (NVRAM_BYTE * EPGE_NV_MAX_PORT_NUM_LENGTH) \
                                                        + (NVRAM_BYTE * 2))

#define NVRAM_STORAGE_DEVICE_CONTROL_SZ                 ((NVRAM_BYTE) * 4)

#define NVRAM_FRONT_END_TYPE_SZ                         ((NVRAM_BYTE) \
                                                        + (NVRAM_LONG))

#define NVRAM_PASSPHRASE_SZ                             ((NVRAM_BYTE)\
                                                        + (NVRAM_BYTE * EPGE_NV_MAX_MODIFIABLE_PASS_PHRASE_BYTES))

#define NVRAM_PSB_SETTINGS_SZ                           ((NVRAM_BYTE) \
                                                        + (NVRAM_BYTE) \
                                                        +(NVRAM_LONG*4))

#define NVRAM_AUTO_FAV_SVC_SUPPRESSION_LIST_SZ              ((NVRAM_BYTE)         \
                                                            + ((NVRAM_SHORT*3) * EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_SERVICES))

#define NVRAM_AUTO_FAV_GENRE_SUPPRESSION_LIST_SZ            ((NVRAM_BYTE)         \
                                                            + (NVRAM_BYTE)        \
                                                            + ((NVRAM_BYTE) * EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_GENRES))

#define NVRAM_RETURNPATH_CONFIG_SZ                       (NVRAM_BYTE + NVRAM_BYTE \
                                                            + NVRAM_SHORT)

#define NVRAM_STARTUP_SERVICE_SZ  (NVRAM_BYTE + NVRAM_SHORT)


#define NVRAM_REGION_INFO_SZ    (NVRAM_BYTE + NVRAM_BYTE + (NVRAM_BYTE * 3))

#define NVRAM_USER_PROFILE_SZ                      ((NVRAM_BYTE * 1) \
                                                        + (NVRAM_BYTE * EPGE_NV_MAX_PROFILE_CONFIG_BYTES))

#define NVRAM_MEDIA_CONTROL_SZ  ((NVRAM_BYTE ) \
                                                        + (NVRAM_BYTE + NVRAM_SHORT+ NVRAM_LONG))

#define NVRAM_EPG_SERVICE_LIST_INFO_SZ                   ((NVRAM_BYTE)  \
                                                            +(NVRAM_BYTE) \
                                                            +( NVRAM_BYTE +( NVRAM_BYTE*3)))


#define NVRAM_GLOBAL_SEARCH_HISTORY_INFO_SZ                 ((NVRAM_BYTE)  +       \
                                                            ((NVRAM_LONG) * 16) + \
                                                            ((NVRAM_SHORT)* 3) + \
                                                            ((NVRAM_BYTE) * 10) + \
                                                            ((NVRAM_BYTE) * 3) + \
                                                            ((NVRAM_BYTE) * 3) + \
                                                            ((NVRAM_BYTE) * 3) + \
                                                            ((NVRAM_BYTE) * EPGE_NV_MAX_SEARCH_STRING_LEN) + \
                                                            ((NVRAM_BYTE) * EPGE_NV_MAX_SEARCH_STRING_LEN) + \
                                                            ((NVRAM_BYTE) * EPGE_NV_MAX_SEARCH_STRING_LEN) + \
                                                            ((NVRAM_BYTE) * NVRAM_NUM_SPARE_BYTES_GLOBAL_SEARCH_HISTORY))

#define NVRAM_AUTOFAV_CONFIG_SZ                 ((NVRAM_BYTE*3)+    \
                                                 (NVRAM_SHORT)+     \
                                                 (NVRAM_LONG*2)+    \
                                                 (NVRAM_SHORT +(NVRAM_BYTE*3))+    \
                                                 (NVRAM_BYTE+(NVRAM_BYTE*EPGE_NV_MAX_AUTO_FAV_WEEKS))+\
                                                 (NVRAM_BYTE+(NVRAM_BYTE*EPGE_NV_MAX_AUTOFAV_SUPP_SERVICE_TYPES)))

#define NVRAM_WIFI_INFO_SZ                                  ((NVRAM_BYTE)  +       \
                                                            ((NVRAM_BYTE) * NV_WIFI_ENCRYPTION_KEY_MAX_LEN) + \
                                                            ((NVRAM_BYTE) * NV_WIFI_AP_NAME_MAX_LEN) + \
                                                            ((NVRAM_BYTE) * NV_WIFI_AP_MAC_ADDR_MAX_LEN) + \
                                                            ((NVRAM_BYTE) * 3 ))

#define NVRAM_SPARE_BYTES_SZ                            (NVRAM_BYTE)

#define NVRAM_SYSTEM_SETTINGS_SZ                 ((NVRAM_BYTE * 3) +   \
                                                 ((NVRAM_BYTE * 3) * 6) +  \
                                                 (NVRAM_BYTE * 4))

#ifdef FEATURE_FFS
#define NVRAM_FFS_NON_TLV_FILE_NAME       ("NONTLVFFS1.bin")
/*This fuction should be used to take back up the Nvram data depending on data type */
static void RestoreNVRAMBackUp(void);
#endif

/* Nvram item descriptor */
NVRAM_ITEM_DESCR f_nvram_description[] =
{
    { NV_VERSION,                   NVRAM_VERSION_SZ,               0},
    { NV_GENERAL_SETTINGS,          NVRAM_GENERAL_SETTINGS_SZ,      0},
    { NV_ACTIVE_USER,               NVRAM_ACTIVE_USER_SZ,           0},
    { NV_XTV_GENERAL_SETTINGS,      NVRAM_XTV_GENERAL_SETTINGS_SZ,  0},
    { NV_DOLBY_DIGITAL_SETTINGS,    NVRAM_DOLBY_DIGITAL_SETTINGS_SZ,0},
    { NV_LAST_TUNED_CHANNEL,        NVRAM_LAST_TUNED_CHANNEL_SZ,    0},
    { NV_ENTRY_POINT,               NVRAM_ENTRY_POINT_SZ,           0},
    { NV_BLOCKED_CHANNEL,           NVRAM_BLOCKED_CHANNEL_SZ,       0},
    { NV_FAVORITE_CHANNEL,          NVRAM_FAVORITE_CHANNEL_SZ,      0},
    { NV_USER,                      NVRAM_USER_SZ,                  0},
    { NV_BOOKED_PROGRAM,            NVRAM_BOOKED_PROGRAM_SZ,        0},
    { NV_CURRENCY_FORMAT,           NVRAM_CURRENCY_FORMAT_SZ,       0},
    { NV_EPG_BUFFER,                NVRAM_EPG_BUFFER_SZ,            0},
    { NV_LNB_CONFIG,                NVRAM_LNB_CONFIG_SZ,            0},
    { NV_NETWORK_CONFIG,            NVRAM_NETWORK_CONFIG_SZ,        0},
    { NV_NETWORK_INFO,              NVRAM_NETWORK_INFO_SZ,          0},
    { NV_OTHER_NETWORK_SERVICE_INFO,NVRAM_OTHER_NETWORK_SERVICE_INFO_SZ,0},
    { NV_SCART_SETTINGS,            NVRAM_SCART_SETTINGS_SZ,        0},
    { NV_HD_SETTINGS,               NVRAM_HD_SETTINGS_SZ,           0},
    { NV_SATCR_CONFIG,              NVRAM_SATCR_CONFIG_SZ,          0},
    { NV_AUDIO_CONTROL,             NVRAM_AUDIO_CONTROL_SZ,         0},
    { NV_IPCONFIG_CONTROL,          NVRAM_IPCONFIG_CONTROL_SZ,      0},
    { NV_AUTO_STANDBY_SETTINGS,     NVRAM_AUTO_STANDBY_SETTINGS_SZ, 0},
    { NV_REMOTE_BOOKING,            NVRAM_REMOTE_BOOKING_SZ,        0},
    { NV_PPCCONFIG_PARAMS,          NVRAM_PPCCONFIG_PARAMS_SZ,      0},
    { NV_BOOKED_PROGRAM_HISTORY,    NVRAM_BOOKED_PROGRAM_HISTORY_SZ,0},
    { NV_LNB_CONFIGEX,              0,                              0},
    { NV_BISS_CONFIG,               NVRAM_BISS_CONFIG_SZ,           0},
    { NV_DU_CFG,                    NVRAM_DU_CFG_SZ,                0},
    { NV_CALLER_ID,                 NVRAM_CALLER_ID_SETTINGS_SZ,    0},
    { NV_DU_DIAGNOSTICS,            NVRAM_DU_DIAGNOSTICS_SZ,        0},
    { NV_CARD_SLOT_PPVDATA,         NVRAM_CARD_SLOT_PPVDATA_SZ,     0},
    { NV_BOX_INFO,                  NVRAM_BOX_INFO_SZ,              0},
    { NV_USER_MONITORING,           NVRAM_USER_MONITORING_SZ,       0},
    { NV_HOME_TS_REF,                 NVRAM_HOME_TS_REF_SZ,        0},
    { NV_PIN_CONTROL,               NVRAM_PIN_CONTROL_SZ,           0},
    { NV_SECONDARY_PIN_CONTROL,     NVRAM_SECONDARY_PIN_CONTROL_SZ, 0},
    { NV_OCT_SERVER_INFO,           NVRAM_OCT_SERVER_INFO_SZ,       0},
    { NV_STORAGE_DEVICE_INFO,       NVRAM_STORAGE_DEVICE_LIST_SZ,   0},
    { NV_THEME_INFO,                NVRAM_THEME_INFO_SZ,            0},
    { NV_SCREENSAVER_SETTINGS,      NVRAM_SCREENSAVER_SETTINGS_SZ,  0},
    { NV_STORAGE_DEVICE_CONTROL,    NVRAM_STORAGE_DEVICE_CONTROL_SZ,0},
    { NV_FRONT_END_TYPE,            NVRAM_FRONT_END_TYPE_SZ,        0},
    { NV_PSB_SETTINGS,              NVRAM_PSB_SETTINGS_SZ,          0},
    { NV_NIT_PASSPHRASE,            NVRAM_PASSPHRASE_SZ,            0},
    { NV_BAT_PASSPHRASE,            NVRAM_PASSPHRASE_SZ,            0},
    { NV_AUTOFAV_SUPPRESSED_SVCS,   NVRAM_AUTO_FAV_SVC_SUPPRESSION_LIST_SZ, 0},
    { NV_AUTOFAV_SUPPRESSED_GENRES, NVRAM_AUTO_FAV_GENRE_SUPPRESSION_LIST_SZ, 0},
    { NV_RETURNPATH_CONFIG,         NVRAM_RETURNPATH_CONFIG_SZ,     0},
    { NV_STARTUP_SERVICE,            NVRAM_STARTUP_SERVICE_SZ,       0},
    { NV_REGION_INFO,               NVRAM_REGION_INFO_SZ,           0},
    { NV_USER_PROFILE,              NVRAM_USER_PROFILE_SZ,          0},
    { NV_MEDIA_CONTROL,              NVRAM_MEDIA_CONTROL_SZ,          0},
    { NV_EPG_SRV_LIST_INFO,         NVRAM_EPG_SERVICE_LIST_INFO_SZ, 0},
    { NV_GLOBAL_SEARCH_HISTORY,     NVRAM_GLOBAL_SEARCH_HISTORY_INFO_SZ,   0},
    { NV_GIRGIT_EMM_CFG,            NVRAM_GIRGIT_EMM_SZ,            0},
    { NV_PROFILE_SERVICE_LIST,      NVRAM_PROFILE_SERVICE_LIST_SZ,  0},
    { NV_AUTOFAV_CONFIG,            NVRAM_AUTOFAV_CONFIG_SZ,        0},
    { NV_UPNP_DEVICE_SETTINGS,      0,                              0},
    { NV_WIFI_INFORMATION,          NVRAM_WIFI_INFO_SZ,             0},
    { NV_SYSTEM_SETTINGS,           NVRAM_SYSTEM_SETTINGS_SZ,       0},
    { NV_SPARE,                     NVRAM_SPARE_BYTES_SZ,           0},
    { NV_LAST_ITEM_ID,              0,                              0}
};

typedef struct _NVRAM_BOOTUP_INFO_
{
    BOOLEAN is_first_time_boot;
    BOOLEAN new_nvram_version;
    BOOLEAN new_receiver_version;
    UBYTE previous_format_version;
    UBYTE previous_update_version;
} NVRAM_BOOTUP_INFO;

NVRAM_BOOTUP_INFO f_nvram_bootup_info = {FALSE,FALSE,FALSE,0,0};

/*******************************************************************************************
                                STATIC FUNCTIONS
 *****************************************************************************************/
static STATUS VerifyNvramIDOrderConfig(USHORT no_of_itemids, NVRAM_ITEM_ID *nvram_item_id);
static STATUS NvramActionDo(const void *data, NVRAM_ITEM_ID id, USHORT nvram_index, NVRAM_ACTION action);
static STATUS NvramActionDoList(BYTE *data, NVRAM_ITEM_ID id,NVRAM_ACTION action);

static STATUS InitializeNetworkConfigToDefaults( _in_ USHORT client_index,
    _in_out_ UBYTE* newbuffer, _in_out_ ULONG *offset );
static STATUS InitializeEntryPointsToDefaults(_in_ USHORT client_index,
    _in_out_ UBYTE* newbuffer, _in_out_ ULONG *offset );
static STATUS InitializeAudioControl( _in_ USHORT client_index, _in_out_ UBYTE* newbuffer,
    _in_out_ ULONG *offset );
static STATUS InitializeDolbyDigitalSettings( _in_ USHORT client_index,
    _in_out_ UBYTE* newbuffer, _in_out_ ULONG *offset );
#ifdef FEATURE_IP_SUPPORT
static STATUS InitializeOctServerInfo( _in_ USHORT oct_server_index,
    _in_out_ UBYTE* newbuffer, _in_out_ ULONG *offset);
#endif
#ifdef FEATURE_GLOBAL_SEARCH
static STATUS InitializeGlobalSearchHistory(_in_out_ UBYTE* history_buffer, _in_out_ ULONG *offset);
#endif

static USHORT GetNumOfElementsInPinControl(void);
static STATUS UpdateAudioControlSettings(void);
static STATUS UpdateGeneralSettings(void);

#ifdef EPGE_DEBUG_NVRAM
/* Prints the nvram data for given size. Used only for debugging purpose */
STATUS NVRAM_DoNVRAMDump(USHORT size);
#endif

static void InitXTVGeneralSetting(_in_out_ UBYTE *buff, _in_out_ ULONG *offset);
static void InitSEConfig(_in_out_ UBYTE *buff, _in_out_ ULONG *offset);
static void InitSecondaryPinControl(_in_out_ UBYTE *buff, _in_out_ ULONG *offset);
static void InitProfileServiceList(_in_out_ UBYTE *buff, _in_out_ ULONG *offset);
static BOOLEAN IsProfileServiceListEnabled( void );
static void InitSystemSettings(_in_out_ UBYTE *buff, _in_out_ ULONG *offset);

/****************Functions Internal To AppEngine ******************************/

#ifdef FEATURE_EPGE_NVRAM_MAPPER
USHORT f_nvm_oldsize = 0;

/* Stores the epge nvram size which is alredy present in the box on bootup */
USHORT NVRAM_GetOldEPGEAreaNVRAMSize( void )
{
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetOldEPGEAreaNVRAMSize()"," f_nvm_oldsize=[%d]", f_nvm_oldsize));
    return f_nvm_oldsize;
}
#endif

STATUS NVRAM_NvRamInit(NVRAM_VERSION *prev_version)
{
    STATUS status = ERROR;
    NVRAM_VERSION version = {0};
    BOOLEAN reset_to_default = FALSE;
    UBYTE nvversion_readfailed = FALSE;
    NVRAM_RESET_SETTINGS reset_item_list[NV_MAX_ITEM] = {{0}};
#ifndef FEATURE_EPGE_NVRAM_MAPPER
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_RESET_SETTINGS reset_settings[E_NV_MAX_ITEM] = {{0}};
#else
    NVRAM_RESET_SETTINGS reset_settings[NV_MAX_ITEM] = {{0}};
#endif
    UBYTE reset_type = 0;
#endif

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_NvRamInit()","Entry"));

    /* Get Nvram version to check whether there is any change */
    status = NVRAM_GetVersion(&version);

    /* On get success, check for any change in Nvram version */
    if (status == OK)
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_NvRamInit"," box_fv[%d] box_up[%d] client_fp[%d] client_up[%d]",
            version.format_version, version.update_version, EPGE_NVRAM_VERSION,
            CLIENT_GetNvramUpdateParamsVersion()));

        /* Nvram is formatted if Update version is made zero for same format version */
        if (version.format_version != EPGE_NVRAM_VERSION ||
            version.update_version != CLIENT_GetNvramUpdateParamsVersion())
        {
            f_nvram_bootup_info.new_nvram_version = TRUE;

            /* Store the box version as previous nvram version */
            f_nvram_bootup_info.previous_format_version     = version.format_version;
            f_nvram_bootup_info.previous_update_version     = version.update_version;

            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_NvRamInit"," New NVRAM version"));
            if ((version.format_version > EPGE_NVRAM_VERSION) ||
                ((version.format_version == EPGE_NVRAM_VERSION) &&
                (version.update_version > CLIENT_GetNvramUpdateParamsVersion())))
            {
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_NvRamInit"," reset_to_default as no downgrade is allowed"));
                reset_to_default = TRUE;
            }
        }
        /* update the box version info struct, which is to be provided for Jepg on request */
        *prev_version = version;
    }
    /* On get failure, check whether box has known non-jepg else reset to
    defaults by flagging it as new version */
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_NvRamInit",
            " Not able to read NV_VERSION, check for non-jepg"));
        f_nvram_bootup_info.new_nvram_version = TRUE;
        nvversion_readfailed = TRUE;
    }

    if ((f_nvram_bootup_info.new_nvram_version == TRUE) && (reset_to_default == FALSE))
    {
        /* START - CQ189538 - Retained the legacy  mapper fix*/
        if ((version.update_version == PREV_CLIENT_UPDATE_NVRAM_PARAMS_VERSION) ||
            (version.update_version == PREV_CLIENT_UPDATE_NVRAM_PARAMS_VERSION_COSHIP))
        {
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_NvRamInit"," UpdateGeneralSettings"));
            /* Added due to mismatch in NVRAM_GENERAL_SETTINGS structure */
            UpdateGeneralSettings();
        }
        if (version.update_version == PREV_CLIENT_UPDATE_NVRAM_AUDIO_CONTROL_VERSION)
        {
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_NvRamInit"," UpdateAudioControlSettings"));
            /* Added to redefine the audio delay values in NVRAM_AUDIO_CONTROL structure */
            UpdateAudioControlSettings();
        }
        /* END - CQ189538 */

#ifdef FEATURE_EPGE_NVRAM_MAPPER
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_NvRamInit"," Nvram Mapper enabled "));
        status = NVRAMMAPPER_StartProcess(&version, nvversion_readfailed);
#else
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_NvRamInit"," Nvram Mapper not enabled "));
        /* format_version changed & setup_done is false, then complete reset */
        if ((version.format_version != EPGE_NVRAM_VERSION) && (version.setup_done == FALSE))
        {
            reset_to_default = TRUE;
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_NvRamInit:",
                " No mapper enabled, format_version not matched and setup_done is FALSE - Reset nvram"));
        }
        else if (status == OK)
        {
            /* new version!!! check for reset mask from client and do reset */
            CLIENT_GetUserNvramResetItemList((void*)reset_settings);
            STORAGE_API_ResetSettings(reset_settings);

            /* Update the nvram version, only if reset_settings list doesn't contain NV_ALL_ITEM */
            reset_type = NvReset_FindNvramResetType(reset_settings);
            if ( (reset_type != E_NV_ALL_USER_SETTINGS) && (reset_type != NV_ALL_ITEM))
            {
                /* Update Nvram Version with new ones, so as not to consider
                version change again in the next power cycle */
                version.update_version = CLIENT_GetNvramUpdateParamsVersion();
                version.format_version = EPGE_NVRAM_VERSION;
                /* version.setup_done is filled from box values, for non-epg it
                will be filled by corresponding mapper*/
                /* Update Nvram Version with new ones, so as not to consider version
                change again in the next power cycle */
                NVRAM_PutVersion (&version);
            }
        }
#endif /*FEATURE_EPGE_NVRAM_MAPPER*/
    }

    /* Two cases
    * i)   Mapper Disabled => version read failed, then status is !OK - do complete reset
    * ii)  Mapper Enabled => if mapper failed, then status is !OK - do complete reset
    */
    if((reset_to_default == TRUE)||(status != OK))
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_NvRamInit"," Do complete EPG AREA nvram reset "
            "reset_to_default[%d] status[%d]", reset_to_default, status));
        /* do complete EPG AREA nvram reset */
        reset_item_list[0].reset_item_id = NV_ALL_ITEM;
        reset_item_list[0].field_reset_mask = NV_ALL_FIELD_MASK;

        STORAGE_API_ResetSettings(reset_item_list);

        f_nvram_bootup_info.is_first_time_boot = TRUE;
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_NvRamInit"," reset_to_default[%d]", reset_to_default));
    return status;
}

void NVRAM_CompleteNvramBootupProcess(void)
{
    STATUS status = ERROR;
    NVRAM_BOX_INFO box_info = {0};
    STORAGE_COMPONENT_INFO *software_diagnostics = NULL;

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_CompleteNvramBootupProcess()","Entry"));
    /* Run internal NVRAM mapper */
    ENGNVMAPPER_Run(f_nvram_bootup_info.is_first_time_boot);
    /* Get receiver software version to check whether there is any change */

    software_diagnostics =	STORAGECONFIG_GetSoftwareVersionInfo();

    status = NVRAM_GetBoxInfo(&box_info);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_NvRamInit"," status[%d]\n",status));
    if (status == OK)
    {
        if (0 != memcmp(box_info.sw_version, software_diagnostics->component_version_id,
            sizeof(box_info.sw_version)))
        {
            f_nvram_bootup_info.new_receiver_version = TRUE;
            memcpy(box_info.previous_sw_version, box_info.sw_version,
                sizeof(box_info.previous_sw_version));
            memcpy(box_info.sw_version, software_diagnostics->component_version_id,
                sizeof(box_info.sw_version));
        }

        if (f_nvram_bootup_info.new_nvram_version == TRUE)
        {
            box_info.previous_format_version = f_nvram_bootup_info.previous_format_version;
            box_info.previous_update_version = f_nvram_bootup_info.previous_update_version;
        }

        if ((f_nvram_bootup_info.new_receiver_version == TRUE) || (f_nvram_bootup_info.new_nvram_version == TRUE))
        {
            NVRAM_PutBoxInfo(&box_info);
        }
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_CompleteNvramBootupProcess:",""));
}

/* Request NVRAM allocation for EPG AREA */
STATUS NVRAM_ApplicationNVRAMRequest(void)
{
    STATUS  status          = ERROR;
    USHORT  required_nvram  = 0;

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_ApplicationNVRAMRequest()","Entry"));

    /*It is required only in the case of roll back from the TLV format
    This will dump old nvram format if project has moved TLV */

#ifdef FEATURE_FFS
    RestoreNVRAMBackUp();
#endif
    NVRAM_InitaliseAndGetLength(&required_nvram );

#ifdef FEATURE_EPGE_NVRAM_MAPPER

    status = APIGetNVRAMSize( EPG_AREA_NVRAM, &f_nvm_oldsize);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_ApplicationNVRAMRequest() ","status=[%d] field_size=[%d] client_size=[%d]",
        status, f_nvm_oldsize, required_nvram));

    if ( (status == OK) && ( f_nvm_oldsize > required_nvram ))
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_ApplicationNVRAMRequest() ","Requested for less NVRAM memory than field size"));

        status = APIRequestNVRAM (EPG_AREA_NVRAM,f_nvm_oldsize);

        if (status == OK)
        {
#ifdef EPGE_DEBUG_NVRAM
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_ApplicationNVRAMRequest()"," Dump for field size"));
            NVRAM_DoNVRAMDump(f_nvm_oldsize);
#endif

            NVRAMMAPPER_CopyOldNvramDataToLocalCache();
        }
        else
        {
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_ApplicationNVRAMRequest",
                "APIRequestNVRAM api FAILED for current box size=[%d]", f_nvm_oldsize));
        }
    }
#endif /* FEATURE_EPGE_NVRAM_MAPPER */

    status = APIRequestNVRAM(EPG_AREA_NVRAM, required_nvram);

    if (status != OK)
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_ApplicationNVRAMRequest",
            "APIRequestNVRAM api FAILED for current client size=[%d]", required_nvram));
    }
    else
    {
        /* This is added for Project specific nvram order Intialisation*/
        NVRAM_InitializeItemOrder();
    }

#if (defined EPGE_DEBUG_NVRAM && defined FEATURE_EPGE_NVRAM_MAPPER)
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_ApplicationNVRAMRequest()"," Dump for field size"));
    NVRAM_DoNVRAMDump(required_nvram);
#endif

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_ApplicationNVRAMRequest()"," status=[%d]", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_ApplicationNVRAMRequest()","Exit"));

    return status;
}

/* Determines the total usage requirements for EPG Nvram. */
STATUS NVRAM_InitaliseAndGetLength(USHORT *size)
{
    USHORT              total_elements = NELEMENTS(f_nvram_description);
    USHORT              nvram_index = 0;
    USHORT              max_elements = 0;
    SATCR_CONFIG_INFO   satcr_info = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_InitaliseAndGetLength()","Entry"));
    /* Start from Zero */
    *size = 0;

    for (nvram_index = 0; nvram_index < total_elements; nvram_index++)
    {
        switch (f_nvram_description[nvram_index].id)
        {
        case NV_VERSION:
            f_nvram_description[nvram_index].num_elements = 1;
            break;

        case NV_GENERAL_SETTINGS:
            f_nvram_description[nvram_index].num_elements = 1;
            break;

        case NV_ACTIVE_USER:
            f_nvram_description[nvram_index].num_elements = 1;
            break;

        case NV_XTV_GENERAL_SETTINGS:
            if (CLIENT_XTV_General_Settings_Supported() == TRUE)
            {
                f_nvram_description[nvram_index].num_elements = 1;
            }
            else
            {
                f_nvram_description[nvram_index].num_elements = 0;
            }
            break;

        case NV_DOLBY_DIGITAL_SETTINGS:
            if (CLIENT_Multi_Digital_Audio_Ports_Supported() == TRUE)
            {
                f_nvram_description[nvram_index].num_elements = 2;
            }
            else if (CLIENT_Dolby_Digital_Settings_Supported() == TRUE)
            {
                f_nvram_description[nvram_index].num_elements = 1;
            }
            else
            {
                f_nvram_description[nvram_index].num_elements = 0;
            }
            break;

        case NV_LAST_TUNED_CHANNEL:
            f_nvram_description[nvram_index].num_elements = 1;
            break;

        case NV_HD_SETTINGS:
            if (CLIENT_HD_Settings_Supported() == TRUE)
            {
                f_nvram_description[nvram_index].num_elements = 1;
            }
            else
            {
                f_nvram_description[nvram_index].num_elements = 0;
            }
            break;

        case NV_AUDIO_CONTROL:
            if (CLIENT_Multi_Digital_Audio_Ports_Supported() == TRUE)
            {
                f_nvram_description[nvram_index].num_elements = 2;
            }
            else if (CLIENT_Audio_Control_Supported() == TRUE)
            {
                f_nvram_description[nvram_index].num_elements = 1;
            }
            else
            {
                f_nvram_description[nvram_index].num_elements = 0;
            }
            break;

        case NV_ENTRY_POINT:
            f_nvram_description[nvram_index].num_elements = EPGE_NV_MAX_ENTRY_POINTS;
            break;

        case NV_BLOCKED_CHANNEL:
            f_nvram_description[nvram_index].num_elements =
                EPGE_NV_MAX_BLOCKED_SERVICES;
            break;

        case NV_FAVORITE_CHANNEL:
            f_nvram_description[nvram_index].num_elements = EPGE_NV_FAV_SERVICES;
            break;

        case NV_USER:
            f_nvram_description[nvram_index].num_elements = EPGE_NV_MAX_NUM_USERS;
            break;

        case NV_BOOKED_PROGRAM:
#ifdef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
            f_nvram_description[nvram_index].num_elements =
                EPGE_NV_NUM_ALLOWED_BOOKINGS;
#else
            f_nvram_description[nvram_index].num_elements = 0;
#endif
            break;

        case NV_CURRENCY_FORMAT:
            f_nvram_description[nvram_index].num_elements =
                EPGE_NV_NUM_CURRENCY_FORMAT;
            break;

        case NV_EPG_BUFFER:
            f_nvram_description[nvram_index].num_elements =
                EPGE_NV_MAX_EPG_BUFFER_SIZE;
            break;

        case NV_LNB_CONFIG:
            f_nvram_description[nvram_index].num_elements =
                EPGE_NV_MAX_LNB_CONFIG;
            break;

        case NV_NETWORK_CONFIG:
            f_nvram_description[nvram_index].num_elements =
                EPGE_NV_MAX_NETWORK_CONFIG;
            break;

        case NV_NETWORK_INFO:
            f_nvram_description[nvram_index].num_elements = EPGE_NV_MAX_NETWORK_INFO;
            break;

        case NV_OTHER_NETWORK_SERVICE_INFO:
            f_nvram_description[nvram_index].num_elements =
                EPGE_NV_MAX_OTHER_NETWORK_SERVICES;
            break;

        case NV_SCART_SETTINGS:
            if (CLIENT_SCART_Settings_Supported() == TRUE)
            {
                f_nvram_description[nvram_index].num_elements = 1;
            }
            else
            {
                f_nvram_description[nvram_index].num_elements = 0;
            }
            break;

        case NV_SATCR_CONFIG:
            STORAGECONFIG_GetSatCrDeviceInfo(&satcr_info, 0);

            if ((satcr_info.status == OK) &&
                (satcr_info.no_of_devices != 0))
            {
                f_nvram_description[nvram_index].num_elements = 1;
            }
            else
            {
                f_nvram_description[nvram_index].num_elements = 0;
            }
            break;

        case NV_IPCONFIG_CONTROL:
            if (CLIENT_IsIPConfigSupportEnabled() == TRUE)
            {
                f_nvram_description[nvram_index].num_elements = 1;
            }
            else
            {
                f_nvram_description[nvram_index].num_elements = 0;
            }
            break;

        case NV_AUTO_STANDBY_SETTINGS:
#ifdef FEATURE_AUTO_STANDBY
            f_nvram_description[nvram_index].num_elements =
                EPGE_NV_MAX_AUTOSTANDBY_CONFIG;
#else
            f_nvram_description[nvram_index].num_elements = 0;
#endif /* FEATURE_AUTO_STANDBY */
            break;

        case NV_REMOTE_BOOKING:
#ifdef FEATURE_REMOTE_BOOKING
            f_nvram_description[nvram_index].num_elements = 1;
#else
            f_nvram_description[nvram_index].num_elements = 0;
#endif /* FEATURE_REMOTE_BOOKING */
            break;

        case NV_PPCCONFIG_PARAMS:
            if (CLIENT_IsPPCConfigSupportEnabled() == TRUE)
            {
                f_nvram_description[nvram_index].num_elements = 1;
            }
            else
            {
                f_nvram_description[nvram_index].num_elements = 0;
            }
            break;

        case NV_BOOKED_PROGRAM_HISTORY:
#ifndef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
            f_nvram_description[nvram_index].num_elements
                = EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS;
#else
            f_nvram_description[nvram_index].num_elements = 0;
#endif
            break;

        case NV_LNB_CONFIGEX:
            f_nvram_description[nvram_index].num_elements = 0;
            break;

        case NV_BISS_CONFIG:
#ifdef FEATURE_BISS
            f_nvram_description[nvram_index].num_elements = 1;
#else
            f_nvram_description[nvram_index].num_elements = 0;
#endif
            break;

        case NV_DU_CFG:
#if ((defined FEATURE_GIRGIT_1_0) && (defined FEATURE_DU_TARGETING))
            f_nvram_description[nvram_index].num_elements = EPGE_NV_NUM_DU_CFG;
#endif
            break;

        case NV_CALLER_ID:
#ifdef FEATURE_CALLER_ID_SUPPORT
            f_nvram_description[nvram_index].num_elements = 1;
#else
            f_nvram_description[nvram_index].num_elements = 0;
#endif
            break;

        case NV_DU_DIAGNOSTICS:
#if ((defined FEATURE_GIRGIT_1_0) && (defined FEATURE_DU_TARGETING))
            f_nvram_description[nvram_index].num_elements = EPGE_NV_NUM_DU_CFG;
#endif
            break;

        case NV_CARD_SLOT_PPVDATA:
            f_nvram_description[nvram_index].num_elements = EPGE_NV_NUM_CARD_PPV_SLOT;
            break;

        case NV_HOME_TS_REF:
            if (CLIENT_IsDynamicUpdationOfHomeTSRefEnabled() == TRUE)
            {
                f_nvram_description[nvram_index].num_elements =
                    EPGE_NV_MAX_ENTRY_POINTS;
            }
            else
            {
                f_nvram_description[nvram_index].num_elements = 0;
            }
            break;

        case NV_BOX_INFO:
            if (CLIENT_IsBoxInfoEnabled() == TRUE)
            {
                f_nvram_description[nvram_index].num_elements = 1;
            }
            else
            {
                f_nvram_description[nvram_index].num_elements = 0;
            }
            break;

        case NV_USER_MONITORING:
            if (CLIENT_IsUserMonitoringEnabled()== TRUE)
            {
                f_nvram_description[nvram_index].num_elements = 1;
            }
            else
            {
                f_nvram_description[nvram_index].num_elements = 0;
            }
            break;

        case NV_PIN_CONTROL:
            f_nvram_description[nvram_index].num_elements = GetNumOfElementsInPinControl();
            break;

        case NV_SECONDARY_PIN_CONTROL:
            f_nvram_description[nvram_index].num_elements = EPGE_NV_MAX_SECONDARY_PIN_CONTROL;
            break;

        case NV_OCT_SERVER_INFO:
            f_nvram_description[nvram_index].num_elements = EPGE_NV_MAX_NUMBER_OF_OCT_SERVER_INFO;
            break;

        case NV_STORAGE_DEVICE_INFO:
#ifdef FEATURE_PLUGGABLE_DEVICE
            if (CLIENT_IsStorageDeviceInfoEnabled() == TRUE)
            {
                f_nvram_description[nvram_index].num_elements = 1;
            }
            else
#endif /* FEATURE_PLUGGABLE_DEVICE */
            {
                f_nvram_description[nvram_index].num_elements = 0;
            }
            break;

        case NV_THEME_INFO:
            /* ThemeInfo can have only one instence in NVRAM */
            if (EPGE_NV_MAX_THEME_INFO > 0)
            {
                f_nvram_description[nvram_index].num_elements = 1;
            }
            break;

        case NV_SCREENSAVER_SETTINGS:
            if (EPGE_NV_NUM_SCREENSAVER_SETTINGS > 0)
            {
                f_nvram_description[nvram_index].num_elements = 1;
            }
            break;

        case NV_STORAGE_DEVICE_CONTROL:
#ifdef FEATURE_PLUGGABLE_DEVICE
            if (EPGE_NV_ENABLE_STORAGE_DEVICE_CONTROL > 0)
            {
                f_nvram_description[nvram_index].num_elements = 1;
            }
            else
#endif
            {
                f_nvram_description[nvram_index].num_elements = 0;
            }
            break;

        case NV_FRONT_END_TYPE:
            if (EPGE_NV_ENABLE_FRONT_END_TYPE > 0)
                f_nvram_description[nvram_index].num_elements = 1;
            else
                f_nvram_description[nvram_index].num_elements = 0;
            break;

        case NV_PSB_SETTINGS:
#ifdef FEATURE_PASSIVE_STANDBY
            f_nvram_description[nvram_index].num_elements = 1;
#else
            f_nvram_description[nvram_index].num_elements = 0;
#endif
            break;

        case NV_NIT_PASSPHRASE:
            if(TRUE == CLIENT_IsDynamicNITSigningEnabled())
            {
                f_nvram_description[nvram_index].num_elements = EPGE_NV_MAX_PASS_PHRASE_COUNT;
            }
            else
            {
                f_nvram_description[nvram_index].num_elements = 0;
            }
            break;

        case NV_BAT_PASSPHRASE:
            if(TRUE == CLIENT_IsDynamicBATSigningEnabled())
            {
                f_nvram_description[nvram_index].num_elements = EPGE_NV_MAX_PASS_PHRASE_COUNT;
            }
            else
            {
                f_nvram_description[nvram_index].num_elements = 0;
            }
            break;

        case NV_AUTOFAV_SUPPRESSED_SVCS:
            max_elements = EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_SERVICES;
#ifdef FEATURE_AUTO_FAVOURITES
            if (max_elements > 0)
            {
                f_nvram_description[nvram_index].num_elements = 1;
            }
#endif
            break;

        case NV_AUTOFAV_SUPPRESSED_GENRES:
            max_elements = EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_GENRES;
#ifdef FEATURE_AUTO_FAVOURITES
            if (max_elements > 0)
            {
                f_nvram_description[nvram_index].num_elements = 1;
            }
#endif
            break;

        case NV_RETURNPATH_CONFIG:
#if defined(FEATURE_SELECT_NETWORK_INTERFACE)  || defined(FEATURE_NW_USER_PREF_WITHOUT_REBOOT)
            f_nvram_description[nvram_index].num_elements = 1;
#else
            f_nvram_description[nvram_index].num_elements = 0;
#endif
            break;

        case NV_REGION_INFO:
            if (TRUE == CLIENT_IsOverrideCardRegionID())
            {
                f_nvram_description[nvram_index].num_elements = 1;
            }
            break;

        case NV_USER_PROFILE:
            if (TRUE == CLIENT_IsUserProfileEnabled())
            {
                f_nvram_description[nvram_index].num_elements = EPGE_NV_MAX_NUM_USERS;
            }
            else
            {
                f_nvram_description[nvram_index].num_elements = 0;
            }
            break;

        case NV_MEDIA_CONTROL:
            if (EPGE_NV_NUM_MEDIA_CONTROL  > 0)
            {
                f_nvram_description[nvram_index].num_elements = 1;
            }
            break;

        case NV_STARTUP_SERVICE:
            f_nvram_description[nvram_index].num_elements = EPGE_NV_NUM_STARTUP_SERVICE;
            break;

        case NV_EPG_SRV_LIST_INFO:
            f_nvram_description[nvram_index].num_elements = EPGE_NV_MAX_EPG_SERVICE_LIST_INFO_COUNT;
            break;

        case NV_GLOBAL_SEARCH_HISTORY:
#ifdef FEATURE_GLOBAL_SEARCH
            if (CLIENT_IsSearchHistoryStoredInNVRAM() == TRUE)
            {
                f_nvram_description[nvram_index].num_elements = EPGE_MAX_SEARCH_HISTORY_INFO;
            }
            else
#endif
            {
                f_nvram_description[nvram_index].num_elements = 0;
            }
            break;

        case NV_GIRGIT_EMM_CFG:
            f_nvram_description[nvram_index].num_elements = EPGE_NV_NUM_GIRGIT_EMM_CFG;
            break;

        case NV_PROFILE_SERVICE_LIST:
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
            if(IsProfileServiceListEnabled() == TRUE)
            {
                f_nvram_description[nvram_index].num_elements = EPGE_NV_MAX_NUM_PROFILES_WITH_SERVICE_LIST;
            }
#endif  /* FEATURE_OPTIMIZED_SERVICE_LIST */
            break;

#ifdef FEATURE_AUTO_FAVOURITES
        case NV_AUTOFAV_CONFIG:
            if (EPGE_NV_NUM_AUTO_FAV_CONFIG > 0)
            {
                f_nvram_description[nvram_index].num_elements = 1;
            }
            break;
#endif

        case NV_WIFI_INFORMATION:
            if(EPGE_NV_WIFI_INFO_COUNT > 0)
                f_nvram_description[nvram_index].num_elements = EPGE_NV_WIFI_INFO_COUNT;
            break;

        case NV_SPARE:
            f_nvram_description[nvram_index].num_elements = EPGE_NV_SPARE_BYTES_COUNT;
            break;

        case NV_SYSTEM_SETTINGS:
            f_nvram_description[nvram_index].num_elements = 1;
            break;

        default:
            break;
        }

        *size += (USHORT)(f_nvram_description[nvram_index].size *
            f_nvram_description[nvram_index].num_elements);

        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_InitaliseAndGetLength() ","NV_ID=[%d] size=[%d] max_num=[%d] cum_size=[%d] ",
            f_nvram_description[nvram_index].id,
            f_nvram_description[nvram_index].size,
            f_nvram_description[nvram_index].num_elements, *size));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_InitaliseAndGetLength()","Exit"));
    return OK;
}

/* Initializes the NVRAM ITEM ORDER wrt client */
STATUS NVRAM_InitializeItemOrder(void)
{
    STATUS              status              = ERROR;
    USHORT              no_of_nvram_ids     = 0;
    NVRAM_ITEM_ID       *client_nvram_item_id_order         = NULL;
    USHORT              local_index         = 0;
    NVRAM_ITEM_DESCR    *client_order_nv_descriptor = NULL;
    NVRAM_ITEM_DESCR    nvram_descriptor            = {0};
    NVRAM_VERSION       version     =   {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_InitializeItemOrder()","Entry"));

    status = CLIENT_GetNVRAMIdOrder(&no_of_nvram_ids,
        (void**)&client_nvram_item_id_order);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_InitializeItemOrder()"," GetNVRAMIdOrder status=[%d] ", status));

    if ((status != ERROR) && (client_nvram_item_id_order != NULL))
    {
        status = VerifyNvramIDOrderConfig(no_of_nvram_ids, client_nvram_item_id_order);

        if (status != OK)
        {
            /* In case the verification has failed, we can reset all the nvram
            items to avoid the corruption */
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_InitializeItemOrder() Any one of the non-zero ",
                "nvram elements missied in client order configuration"));
            NVRAM_PutVersion (&version);
        }
        else
        {
            client_order_nv_descriptor = (NVRAM_ITEM_DESCR*)APIMalloc(no_of_nvram_ids * (sizeof(NVRAM_ITEM_DESCR)));

            if (client_order_nv_descriptor != NULL)
            {
                for (local_index = 0; local_index < no_of_nvram_ids; ++local_index)
                {
                    status = NVRAM_GetDescriptorByItemID(   client_nvram_item_id_order[local_index],
                        &nvram_descriptor);
                    if (status != OK)
                    {
                        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_InitializeItemOrder"," Invalid nvram_id has configured"));
                        break;
                    }
                    client_order_nv_descriptor[local_index] = nvram_descriptor;
                }
                if (status == OK)
                {
                    for (local_index = 0; local_index < no_of_nvram_ids; ++local_index)
                    {
                        f_nvram_description[local_index] = client_order_nv_descriptor[local_index];
                    }
                }
                APIFree(client_order_nv_descriptor);
            }
            else
            {
                NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetOtherNetworkServiceInfo()", "Malloc failed for size=[%d]", (no_of_nvram_ids * (sizeof(NVRAM_ITEM_DESCR)))));
            }
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_InitializeItemOrder() <Invalid Parameters>",""));
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_InitializeItemOrder"," Return status=[%d]",status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_InitializeItemOrder()","Exit"));
    return status;
}

/*  Gets the Nvram version data */
STATUS NVRAM_GetVersion (NVRAM_VERSION *version)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_VERSION_SZ];

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetVersion()","Entry"));
    if (version != NULL)
    {
        status = NvramActionDo (data, NV_VERSION, 0, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetVersion"," NvramActionDo status=[%d] ", status));
        if (status == OK)
        {
            NvUtil_BufferToVersion(data, version);
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetVersion "," format_version=[%d] update_version=[%d] setupdone=[%d]",
                version->format_version, version->update_version, version->setup_done ));
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetVersion() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_GetVersion()","Exit"));
    return status;
}

/*  Sets the Nvram version data */
STATUS NVRAM_PutVersion(NVRAM_VERSION *version)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_VERSION_SZ];

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_PutVersion()","Entry"));
    if (version != NULL)
    {
        NvUtil_VersionToBuffer(data, version);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutVersion "," format_version=[%d] update_version=[%d] setupdone=[%d]",
            version->format_version, version->update_version, version->setup_done ));
        status = NvramActionDo(data, NV_VERSION, 0, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutVersion"," NvramActionDo status=[%d] ", status));
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_PutVersion "," <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_PutVersion()","Exit"));
    return status;
}

BOOLEAN NVRAM_IsFirstTimeBoot()
{
    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_Is_FirstTimeBoot()","Entry"));

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_IsFirstTimeBoot","f_is_first_time_boot=[%d] ", f_nvram_bootup_info.is_first_time_boot));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_Is_FirstTimeBoot()","Exit"));
    return f_nvram_bootup_info.is_first_time_boot;
}
/*  Sets the INUSE bit of Version  to 0 */
STATUS NVRAM_SetWrongInuseInVersion (void)
{
    UBYTE ch = 0;
    STATUS status = ERROR;
#ifdef ENABLE_NVM_DEBUG_PROFILE
    UBYTE nv_item_name[NVRAM_EPG_FIELD_NAME_MAX_CHAR] = {0};

    NvUtil_GetItemNameFromNonTLVItemId(NV_VERSION, nv_item_name);
    status = APIWriteNVRAM_Debug(EPG_AREA_NVRAM , 0, 1, &ch, nv_item_name);
#else
    /* setting the inuse bit in NVRAM to 0 so that we can find out later
    if the write failed in the middle (e.g. power failure) */
     status = APIWriteNVRAM (EPG_AREA_NVRAM, 0, 1, &ch);
#endif
    return status;
}

/*  Gets the general settings data. */
STATUS NVRAM_GetGeneralSettings (NVRAM_GENERAL_SETTINGS *general_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_GENERAL_SETTINGS_SZ];

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetGeneralSettings()","Entry"));
    if (general_settings != NULL)
    {
        status = NvramActionDo (data, NV_GENERAL_SETTINGS, 0, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetGeneralSettings","NvramActionDo status=[%d] ", status));
        if (status == OK)
        {
            NvUtil_BufferToGeneralSettings (data, general_settings);
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetGeneralSettings() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_GetGeneralSettings()","Exit"));
    return status;
}

/*  Sets the general settings data  */
STATUS NVRAM_PutGeneralSettings (NVRAM_GENERAL_SETTINGS *general_settings)
{
    STATUS  status          = ERROR;
    BYTE   data[NVRAM_GENERAL_SETTINGS_SZ];

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_PutGeneralSettings()","Entry"));
    if (general_settings != NULL)
    {
        NvUtil_GeneralSettingsToBuffer(data, general_settings);
        status = NvramActionDo (data, NV_GENERAL_SETTINGS, 0, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutGeneralSettings","NvramActionDo status=[%d] ", status));
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_PutGeneralSettings","<Invalid Parameters>"));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_PutGeneralSettings()","Exit"));
    return status;
}

/*  Gets the Active User */
STATUS NVRAM_GetActiveUser (NVRAM_ACTIVE_USER* activeUser)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_ACTIVE_USER_SZ];

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetActiveUser()","Entry"));
    if( activeUser != NULL)
    {
        status = NvramActionDo(data, NV_ACTIVE_USER, 0, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetActiveUser"," NvramActionDo status=[%d] ", status));
        if (status == OK)
        {
            NvUtil_BufferToActiveUser(data, activeUser);
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetActiveUser() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_GetActiveUser()","Exit"));
    return status;
}

/*  Sets the Active User */
STATUS NVRAM_PutActiveUser (NVRAM_ACTIVE_USER* activeUser)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_ACTIVE_USER_SZ];

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_PutActiveUser()","Entry"));
    if (activeUser != NULL)
    {
        NvUtil_ActiveUserToBuffer(data, activeUser);
        status = NvramActionDo (data, NV_ACTIVE_USER, 0, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutActiveUser"," NvramActionDo status=[%d] ", status));
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_PutActiveUser() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_PutActiveUser()","Exit"));
    return status;
}

/*  Gets the  Xtv General Settings data       */
STATUS NVRAM_GetXtvGeneralSettings(NVRAM_XTV_GENERAL_SETTINGS *xtv_settings )
{
    STATUS status = ERROR;
    BYTE data[NVRAM_XTV_GENERAL_SETTINGS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetXtvGeneralSettings()","Entry"));
    if (xtv_settings != NULL)
    {
        status = NvramActionDo (data, NV_XTV_GENERAL_SETTINGS, 0, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetXtvGeneralSettings"," NvramActionDo status=[%d] ", status));
        if (status == OK)
        {
            NvUtil_BufferToXtvSettings(data, xtv_settings);
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetXtvGeneralSettings() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_GetXtvGeneralSettings()","Exit"));
    return status;
}

/*  Sets the Xtv General Settings data   */
STATUS NVRAM_PutXtvGeneralSettings(NVRAM_XTV_GENERAL_SETTINGS *xtv_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_XTV_GENERAL_SETTINGS_SZ];

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_PutXtvGeneralSettings()","Entry"));
    if (xtv_settings != NULL)
    {
        NvUtil_XtvSettingsToBuffer(data, xtv_settings);
        status = NvramActionDo (data, NV_XTV_GENERAL_SETTINGS, 0, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutXtvGeneralSettings "," NvramActionDo status=[%d] ", status));
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_PutXtvGeneralSettings() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_PutXtvGeneralSettings()","Exit"));
    return status;
}

STATUS NVRAM_GetDolbyDigitalSettings(NVRAM_DOLBY_DIGITAL_SETTINGS *dolby_digital_settings,
                                     USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_DOLBY_DIGITAL_SETTINGS_SZ];

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetDolbyDigitalSettings()","Entry"));
    if (dolby_digital_settings != NULL)
    {
        status = NvramActionDo (data, NV_DOLBY_DIGITAL_SETTINGS, nvram_index, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetDolbyDigitalSettings"," NvramActionDo status=[%d] ", status));
        if (status == OK)
        {
            NvUtil_BufferToDolbyDigitalSettings(data, dolby_digital_settings);
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetDolbyDigitalSettings() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_GetDolbyDigitalSettings()","Exit"));

    return status;
}

STATUS NVRAM_PutDolbyDigitalSettings(NVRAM_DOLBY_DIGITAL_SETTINGS *dolby_digital_settings,
                                     USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_DOLBY_DIGITAL_SETTINGS_SZ];

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_PutDolbyDigitalSettings()","Entry"));
    if (dolby_digital_settings != NULL)
    {
        NvUtil_DolbyDigitalSettingsToBuffer(data, dolby_digital_settings);
        status = NvramActionDo(data, NV_DOLBY_DIGITAL_SETTINGS, nvram_index, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutDolbyDigitalSettings","NvramActionDo status=[%d] ", status));
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_PutDolbyDigitalSettings() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_PutDolbyDigitalSettings()","Exit"));
    return status;
}

STATUS NVRAM_GetLastTunedChannel(NVRAM_LAST_TUNED_CHANNEL *last_tuned_channel)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_LAST_TUNED_CHANNEL_SZ];

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetLastTunedChannel()","Entry"));
    if (last_tuned_channel != NULL)
    {
        status = NvramActionDo(data, NV_LAST_TUNED_CHANNEL, 0, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetLastTunedChannel","NvramActionDo status=[%d] ", status));
        if (status == OK)
        {
            NvUtil_BufferToLastTunedChannel(data, last_tuned_channel);
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetLastTunedChannel() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_GetLastTunedChannel()","Exit"));
    return status;
}

STATUS NVRAM_PutLastTunedChannel(NVRAM_LAST_TUNED_CHANNEL *last_tuned_channel)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_LAST_TUNED_CHANNEL_SZ];

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_PutLastTunedChannel()","Entry"));
    if (last_tuned_channel != NULL)
    {
        NvUtil_LastTunedChannelToBuffer(data, last_tuned_channel);
        status = NvramActionDo (data, NV_LAST_TUNED_CHANNEL, 0, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutLastTunedChannel"," NvramActionDo status=[%d] ", status));
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_PutLastTunedChannel() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_PutLastTunedChannel()","Exit"));
    return status;
}


/*  Gets the entry point data   */
STATUS NVRAM_GetEntryPoint(NVRAM_ENTRY_POINT* entry, USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_ENTRY_POINT_SZ];

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetEntryPoint()","Entry"));
    if (entry != NULL)
    {
        status = NvramActionDo (data, NV_ENTRY_POINT, nvram_index, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetEntryPoint","NvramActionDo status=[%d] ", status));
        if (status == OK)
        {
            NvUtil_BufferToEntryPoint(data, entry);
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetEntryPoint()"," <Invalid Parameters>"));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_GetEntryPoint()","Exit"));
    return status;
}

/*  Sets the entry point data   */
STATUS NVRAM_PutEntryPoint (NVRAM_ENTRY_POINT *entry, USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_ENTRY_POINT_SZ];

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_PutEntryPoint()", "Entry"));
    if (entry != NULL)
    {
        NvUtil_EntryPointToBuffer(data, entry);
        status = NvramActionDo (data, NV_ENTRY_POINT, nvram_index, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutEntryPoint "," NvramActionDo status=[%d] ", status));
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_PutEntryPoint() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_PutEntryPoint()","Exit"));
    return status;
}

/*  Gets the Blocked channel data       */
STATUS NVRAM_GetBlockedChannel(NVRAM_BLOCKED_CHANNEL *blocked, USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_BLOCKED_CHANNEL_SZ];

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetBlockedChannel()","Entry"));
    if (blocked != NULL)
    {
        status = NvramActionDo (data, NV_BLOCKED_CHANNEL, nvram_index, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetBlockedChannel"," NvramActionDo status=[%d] ", status));
        if (status == OK)
        {
            NvUtil_BufferToBlocked(data, blocked, SINGLE_ITEM_SIZE);
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetBlockedChannel() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_GetBlockedChannel()","Exit"));
    return status;
}

/*  Sets the blocked channel data   */
STATUS NVRAM_PutBlockedChannel(NVRAM_BLOCKED_CHANNEL *blocked, USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_BLOCKED_CHANNEL_SZ];

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_PutBlockedChannel()","Entry"));
    if (blocked != NULL)
    {
        NvUtil_BlockedToBuffer(data, blocked, SINGLE_ITEM_SIZE);
        status = NvramActionDo(data, NV_BLOCKED_CHANNEL, nvram_index, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutBlockedChannel "," NvramActionDo status=[%d] ", status));
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_PutBlockedChannel() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_PutBlockedChannel()","Exit"));
    return status;
}

/*  Gets the Blocked channel data       */
/*    NVRAM_GetBlockedChannelList() will get the whole list of blocked channels from NVRAM */
/*    in one go instead of reading from particular index                                      */
STATUS NVRAM_GetBlockedChannelList(NVRAM_BLOCKED_CHANNEL *blocked)
{
    STATUS status = ERROR;
    BYTE data[BLOCKED_BUFFER_SIZE];

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetBlockedChannelList()","Entry"));
    if (blocked != NULL)
    {
        status = NvramActionDoList (data, NV_BLOCKED_CHANNEL,NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetBlockedChannelList"," NvramActionDo status=[%d] ", status));
        if (status == OK)
        {
            NvUtil_BufferToBlocked(data, blocked, EPGE_NV_MAX_BLOCKED_SERVICES);
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetBlockedChannelList() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_GetBlockedChannelList()","Exit"));
    return status;
}


/*  Sets the blocked channel data   */
/*    NVRAM_PutBlockedChannelList() will get the whole list of blocked channels from NVRAM */
/*    in one go instead of putting at particular index                                      */
STATUS NVRAM_PutBlockedChannelList(NVRAM_BLOCKED_CHANNEL *blocked)
{
    STATUS status = ERROR;
    BYTE data[BLOCKED_BUFFER_SIZE];

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_PutBlockedChannelList()","Entry"));

    if (blocked != NULL)
    {
        NvUtil_BlockedToBuffer(data, blocked, EPGE_NV_MAX_BLOCKED_SERVICES);
        status = NvramActionDoList(data, NV_BLOCKED_CHANNEL, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutBlockedChannelList"," NvramActionDoList status=[%d] ", status));
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_PutBlockedChannelList() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_PutBlockedChannelList()","Exit"));
    return status;
}

/*  Gets the Favorite channel data  */
STATUS NVRAM_GetFavoriteList(NVRAM_FAVORITE_CHANNEL* favorite_list)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_FAVORITE_CHANNEL_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetFavoriteList()","Entry"));

    status = NvramActionDo(data, NV_FAVORITE_CHANNEL, 0, NV_GET);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetFavoriteList"," NvramActionDo status=[%d] ", status));

    if (status == OK)
    {
        NvUtil_BufferToFavoriteList(data, favorite_list);
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_GetFavoriteList()","Exit"));
    return status;
}

/*  Sets the favorite channel data  */
STATUS NVRAM_PutFavoriteList(NVRAM_FAVORITE_CHANNEL* favorite_list)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_FAVORITE_CHANNEL_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_PutFavoriteList()","Entry"));

    NvUtil_FavoriteToBufferList(data, favorite_list);

    status = NvramActionDo (data, NV_FAVORITE_CHANNEL, 0, NV_PUT);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutFavoriteList"," NvramActionDo status=[%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_PutFavoriteList()","Exit"));
    return status;
}

/*  Gets the Favorite User data */
STATUS NVRAM_GetUser(NVRAM_USER *user, USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_USER_SZ];

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetUser()","Entry"));
    if (user != NULL)
    {
        status = NvramActionDo(data, NV_USER, nvram_index, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetUser"," NvramActionDo status=[%d] ", status));
        if (status == OK)
        {
            NvUtil_BufferToUser(data, user);
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetUser() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_GetUser()","Exit"));
    return status;
}

/*  Sets the favorite User data     */
STATUS NVRAM_PutUser (NVRAM_USER *user, USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_USER_SZ];

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_PutUser()","Entry"));
    if (user != NULL)
    {
        NvUtil_UserToBuffer (data, user);
        status = NvramActionDo (data, NV_USER, nvram_index, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutUser"," NvramActionDo status=[%d] ", status));
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_PutUser() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_PutUser()","Exit"));
    return status;
}

#ifdef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
STATUS NVRAM_GetBookedProgram (NVRAM_BOOKED_PROGRAM *booked, USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_BOOKED_PROGRAM_SZ];

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetBookedProgram()","Entry"));

    if (booked != NULL)
    {
        status = NvramActionDo(data, NV_BOOKED_PROGRAM, nvram_index, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetBookedProgram"," NvramActionDo status=[%d] ", status));
        if (status == OK)
        {
            NvUtil_BufferToBookedProgram(data, booked);
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetBookedProgram() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_GetBookedProgram()","Exit"));
    return status;
}

STATUS NVRAM_PutBookedProgram(NVRAM_BOOKED_PROGRAM *booked, USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_BOOKED_PROGRAM_SZ];

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_PutBookedProgram()","Entry"));

    if (booked != NULL)
    {
        NvUtil_BookedProgramToBuffer(data, booked);
        status = NvramActionDo (data, NV_BOOKED_PROGRAM, nvram_index, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutBookedProgram ","  NvramActionDo status=[%d] ", status));
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_PutBookedProgram() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_PutBookedProgram()","Exit"));
    return status;
}
#endif

STATUS NVRAM_GetCurrencyFormat(NVRAM_CURRENCY_FORMAT *currency_format, UBYTE nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_CURRENCY_FORMAT_SZ];

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetCurrencyFormat()","Entry"));

    if (currency_format != NULL)
    {
        status = NvramActionDo(data, NV_CURRENCY_FORMAT, nvram_index, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetCurrencyFormat"," NvramActionDo status=[%d] ", status));
        if (status == OK)
        {
            NvUtil_BufferToCurrencyFormat( data, currency_format);
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetCurrencyFormat() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_GetCurrencyFormat()","Exit"));
    return status;
}

STATUS NVRAM_PutCurrencyFormat(NVRAM_CURRENCY_FORMAT *currency_format, UBYTE nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_CURRENCY_FORMAT_SZ];

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_PutCurrencyFormat()","Entry"));

    if (currency_format != NULL)
    {
        NvUtil_CurrencyFormatToBuffer(data, currency_format);
        status = NvramActionDo (data, NV_CURRENCY_FORMAT, nvram_index, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutCurrencyFormat"," NvramActionDo status=[%d] ", status));
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_PutCurrencyFormat() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_PutCurrencyFormat()","Exit"));
    return status;
}

STATUS NVRAM_GetEPGBuffer(NVRAM_EPG_BUFFER *epg_buffer, USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_EPG_BUFFER_SZ];

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetEPGBuffer()","Entry"));
    if (epg_buffer != NULL)
    {
        status = NvramActionDo(data, NV_EPG_BUFFER, nvram_index, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetEPGBuffer"," NvramActionDo status=[%d] ", status));
        if (status == OK)
        {
            NvUtil_BufferToEpgBuffer (data, epg_buffer);
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetEPGBuffer() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_GetEPGBuffer()","Exit"));

    return status;
}

STATUS NVRAM_PutEPGBuffer(NVRAM_EPG_BUFFER *epg_buffer, USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_EPG_BUFFER_SZ];

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE," NVRAM_PutEPGBuffer ","Entry"));
    if (epg_buffer != NULL)
    {
        NvUtil_EpgBufferToBuffer(data, epg_buffer);
        status = NvramActionDo (data, NV_EPG_BUFFER, nvram_index, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutEPGBuffer"," NvramActionDo status=[%d] ", status));
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_PutEPGBuffer() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_PutEPGBuffer()","Exit"));
    return status;
}

STATUS NVRAM_GetLNBConfig(NVRAM_LNB_CONFIG *entry, USHORT nvram_index)
{
    STATUS status = ERROR ;
    BYTE data[NVRAM_LNB_CONFIG_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetLNBConfig()","Entry"));
    if (entry != NULL)
    {
        status = NvramActionDo (data, NV_LNB_CONFIG, nvram_index, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetLNBConfig"," NvramActionDo status=[%d] ", status));
        if (status == OK)
        {
            NvUtil_BufferToLNBConfig (data, entry);
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetLNBConfig() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_GetLNBConfig()","Exit"));
    return status;
}

STATUS NVRAM_PutLNBConfig(NVRAM_LNB_CONFIG *entry, USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_LNB_CONFIG_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_PutLNBConfig()","Entry"));
    if (entry != NULL)
    {
        NvUtil_LNBConfigToBuffer(data, entry);
        status = NvramActionDo (data, NV_LNB_CONFIG, nvram_index, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutLNBConfig "," NvramActionDo status = %d ", status));
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_PutLNBConfig() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_PutLNBConfig()","Exit"));
    return status;
}

STATUS NVRAM_GetNetworkConfig(NVRAM_NETWORK_CONFIG *entry, USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_NETWORK_CONFIG_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetNetworkConfig()","Entry"));
    if (entry != NULL)
    {
        status = NvramActionDo(data, NV_NETWORK_CONFIG, nvram_index, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetNetworkConfig"," NvramActionDo status=[%d] ", status));
        if (status == OK)
        {
            NvUtil_BufferToNetworkConfig(data, entry);
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetNetworkConfig() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_GetNetworkConfig()","Exit"));
    return status;
}

STATUS NVRAM_PutNetworkConfig(NVRAM_NETWORK_CONFIG *entry, USHORT nvram_index)
{
    STATUS status = ERROR ;
    BYTE data[NVRAM_NETWORK_CONFIG_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_PutNetworkConfig()","Entry"));
    if (entry != NULL)
    {
        NvUtil_NetworkConfigToBuffer(data, entry);
        status = NvramActionDo (data, NV_NETWORK_CONFIG, nvram_index, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutNetworkConfig"," NvramActionDo status=[%d] ", status));
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_PutNetworkConfig() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_PutNetworkConfig()","Exit"));
    return status;
}

STATUS NVRAM_GetNetworkInfo(NVRAM_NETWORK_INFO *entry, USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_NETWORK_INFO_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetNetworkInfo()","Entry"));
    if (entry != NULL)
    {
        status = NvramActionDo(data, NV_NETWORK_INFO, nvram_index, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetNetworkInfo"," NvramActionDo status=[%d] ", status));
        if (status == OK)
        {
            NvUtil_BufferToNetworkInfo(data, entry);
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetNetworkInfo() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_GetNetworkInfo()","Exit"));
    return status;
}

STATUS NVRAM_PutNetworkInfo(NVRAM_NETWORK_INFO *entry, USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_NETWORK_INFO_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_PutNetworkInfo()","Entry"));
    if (entry != NULL)
    {
        NvUtil_NetworkInfoToBuffer(data, entry);
        status = NvramActionDo(data, NV_NETWORK_INFO, nvram_index, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutNetworkInfo"," NvramActionDo status=[%d] ", status));
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_PutNetworkInfo() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_PutNetworkInfo()","Exit"));
    return status;
}

STATUS NVRAM_GetOtherNetworkServiceInfo(_out_ NVRAM_OTHER_NETWORK_SERVICE_INFO *serv_info)
{
    STATUS status = ERROR;
    BYTE *buffer = NULL;
    USHORT offset = 0;
    USHORT nvram_ons_size = 0;
    USHORT nv_elem_index = 0;
    USHORT no_of_services = 0;
    NVRAM_ITEM_DESCR *descr = NULL;
    BOOLEAN found = FALSE;
#ifdef ENABLE_NVM_DEBUG_PROFILE
    UBYTE nv_item_name[NVRAM_EPG_FIELD_NAME_MAX_CHAR] = {0};
#endif

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetOtherNetworkServiceInfo()","Entry"));

    if (serv_info != NULL)
    {
        for (found = FALSE, nv_elem_index = 0, descr = f_nvram_description;
            nv_elem_index < NELEMENTS (f_nvram_description);
            nv_elem_index++, descr++ )
        {
            if ((NVRAM_ITEM_ID)descr->id == NV_OTHER_NETWORK_SERVICE_INFO)
            {
                no_of_services = descr->num_elements;
                nvram_ons_size = descr->size*no_of_services;
                found = TRUE;
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetOtherNetworkServiceInfo"," Service Found at index=[%d]"
                    "no_of_services[%d] nvram_ons_size[%d]", nv_elem_index,
                    no_of_services, nvram_ons_size));
                break;
            }
            else
            {
                offset += (USHORT)(descr->size * descr->num_elements);
            }
        }

        if (nvram_ons_size > 0)
        {
            /* Allocate memory for buffer to read Other Network Service data from NVRAM*/
            buffer = (BYTE*) APIMalloc(nvram_ons_size);

            if (buffer != NULL)
            {
                /* Initialise 'buffer' to 0*/
                memset(buffer, 0, nvram_ons_size);

#ifdef ENABLE_NVM_DEBUG_PROFILE
                NvUtil_GetItemNameFromNonTLVItemId(NV_OTHER_NETWORK_SERVICE_INFO, nv_item_name);
                status = APIReadNVRAM_Debug(EPG_AREA_NVRAM, offset, nvram_ons_size,
                    (void *)buffer, nv_item_name);
#else
                status = APIReadNVRAM(EPG_AREA_NVRAM, offset, nvram_ons_size, (void *)buffer);
#endif
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetOtherNetworkServiceInfo"," APIReadNVRAM status=[%d]", status));

                /* AI: Checksum calculation and validation?*/
                if (status == OK)
                {
                    NvUtil_BufferToOtherNetworkServiceInfo(buffer, serv_info, no_of_services);
                }

                /* Free the memory allocated for buffer */
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetOtherNetworkServiceInfo"," APIFree Address=[0x%x]", buffer));
                APIFree(buffer);
                buffer = NULL;
            }
            else
            {
                NVRAM_FATAL((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetOtherNetworkServiceInfo()","Malloc failed for size=[%d]", nvram_ons_size));
            }
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetOtherNetworkServiceInfo() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_GetOtherNetworkServiceInfo()","Exit"));

    return status;
}

STATUS NVRAM_PutOtherNetworkServiceInfo(_in_ NVRAM_OTHER_NETWORK_SERVICE_INFO *serv_info)
{
    STATUS  status  = ERROR ;
    /*  Allocate memory dynamically, rather declaring it as auto. Confirm which is better! */
    BYTE *buffer = NULL;
    USHORT offset = 0;
    USHORT nvram_ons_size = 0;
    USHORT nv_elem_index = 0;
    USHORT no_of_services = 0;
    NVRAM_ITEM_DESCR *descr;
    BOOLEAN found = FALSE;
#ifdef ENABLE_NVM_DEBUG_PROFILE
    UBYTE nv_item_name[NVRAM_EPG_FIELD_NAME_MAX_CHAR] = {0};
#endif

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_PutOtherNetworkServiceInfo()","Entry"));

    if(serv_info != NULL)
    {
        for (found = FALSE, nv_elem_index = 0, descr = f_nvram_description;
            nv_elem_index < NELEMENTS (f_nvram_description);
            nv_elem_index++, descr++ )
        {
            if ((NVRAM_ITEM_ID)descr->id == NV_OTHER_NETWORK_SERVICE_INFO)
            {
                no_of_services  = descr->num_elements;
                nvram_ons_size  = descr->size*no_of_services;
                found = TRUE;
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutOtherNetworkServiceInfo"," Service Found at index=[%d]"
                    "no_of_services[%d] nvram_ons_size[%d]", nv_elem_index,
                    no_of_services, nvram_ons_size));
                break;
            }
            else
            {
                offset += (USHORT)(descr->size * descr->num_elements);
            }
        }

        /* Allocate memory for buffer to read Other Network Service data from NVRAM*/
        buffer = (BYTE*) APIMalloc(nvram_ons_size);

        if (buffer != NULL)
        {
            /* Initialise 'buffer' to 0*/
            memset(buffer, 0, nvram_ons_size);

            NvUtil_OtherNetworkServiceInfoToBuffer(buffer, serv_info, no_of_services);
#ifdef ENABLE_NVM_DEBUG_PROFILE
             NvUtil_GetItemNameFromNonTLVItemId(NV_OTHER_NETWORK_SERVICE_INFO, nv_item_name);
             status = APIWriteNVRAM_Debug(EPG_AREA_NVRAM, offset, nvram_ons_size,
                    (void*)buffer, nv_item_name);
#else
            status = APIWriteNVRAM(EPG_AREA_NVRAM, offset, nvram_ons_size, (void*)buffer);
#endif
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetOtherNetworkServiceInfo"," APIWriteNVRAM status=[%d]", status));

            /* Free the memory allocated for buffer */
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetOtherNetworkServiceInfo"," APIFree Address=[0x%x]", buffer));
            APIFree(buffer);
            buffer = NULL;
        }
        else
        {
            NVRAM_FATAL((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetOtherNetworkServiceInfo","Malloc failed for size=[%d]", nvram_ons_size," "));
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_PutOtherNetworkServiceInfo() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_PutOtherNetworkServiceInfo()","Exit"));
    return status;
}

STATUS NVRAM_GetScartSettings(NVRAM_SCART_SETTINGS *scart_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_SCART_SETTINGS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetScartSettings()","Entry"));
    if (scart_settings != NULL)
    {
        status = NvramActionDo(data, NV_SCART_SETTINGS, 0, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetScartSettings"," NvramActionDo status=[%d] ", status));
        if (status == OK)
        {
            NvUtil_BufferToScartSettings(data, scart_settings);
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_PutGeneralSettings() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_GetScartSettings()","Exit"));
    return status;
}

STATUS NVRAM_PutScartSettings(NVRAM_SCART_SETTINGS *scart_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_SCART_SETTINGS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_PutScartSettings()","Entry"));
    if (scart_settings != NULL)
    {
        NvUtil_ScartSettingsToBuffer(data, scart_settings);
        status = NvramActionDo (data, NV_SCART_SETTINGS, 0, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutScartSettings"," NvramActionDo status=[%d] ", status));
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_PutScartSettings() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_PutScartSettings()","Exit"));
    return status;
}

#ifdef FEATURE_HDSUPPORT
STATUS NVRAM_GetHDSettings(_out_ NVRAM_HD_SETTINGS *nvram_hd_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_HD_SETTINGS_SZ];

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetHDSettings()","Entry"));
    if (nvram_hd_settings != NULL)
    {
        status = NvramActionDo (data, NV_HD_SETTINGS, 0, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetHDSettings"," NvramActionDo status=[%d] ", status));
        if (status == OK)
        {
            NvUtil_BufferToHDSettings (data, nvram_hd_settings);
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetHDSettings() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_GetHDSettings()","Exit"));
    return status;
}

STATUS NVRAM_PutHDSettings(_in_ NVRAM_HD_SETTINGS *nvram_hd_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_HD_SETTINGS_SZ];

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_PutHDSettings()","Entry"));
    if (nvram_hd_settings != NULL)
    {
        NvUtil_HDSettingsToBuffer(data, nvram_hd_settings);
        status = NvramActionDo(data, NV_HD_SETTINGS, 0, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutHDSettings"," NvramActionDo status=[%d] ", status));
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_PutHDSettings() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_PutHDSettings()","Exit"));
    return status;
}

STATUS NVRAM_SetActiveVideoOutputPorts(_in_ NVRAM_ACTIVE_VIDEO_OUTPUT_PORT *video_ports)
{
    /* As active video output port is not supported for Non_Tlv format */
    return ERROR;
}

STATUS NVRAM_GetActiveVideoOutputPorts(_out_ NVRAM_ACTIVE_VIDEO_OUTPUT_PORT *video_ports)
{
    /* As active video output port is not supported for Non_Tlv format */
    return ERROR;
}


STATUS NVRAM_GetEDIDConfig(_out_ NVRAM_EDID_CONFIG *nvram_edid_settings)
{
    /* As edid config is not supported for Non_Tlv format */
    return ERROR;

}

STATUS NVRAM_PutEDIDConfig(_in_ NVRAM_EDID_CONFIG *nvram_edid_settings)
{
    /* As edid config is not supported for Non_Tlv format */
    return ERROR;

}


STATUS NVRAM_GetPbitDCVideoMode(_out_ NVRAM_PBIT_DC_VIDEO_MODE *video_mode)
{
	/* As default service is not supported for Non_Tlv format */
	return ERROR;
}
STATUS NVRAM_PutPbitDCVideoMode(_in_ NVRAM_PBIT_DC_VIDEO_MODE *video_mode)
{
    /* As default service is not supported for Non_Tlv format */
    return ERROR;
}
#endif /* FEATURE_HDSUPPORT */

STATUS NVRAM_PutSATCRConfig (NVRAM_SATCR_CONFIG *entry, _in_ USHORT nv_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_SATCR_CONFIG_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_PutSATCRConfig()","Entry"));
    if (entry != NULL)
    {
        NvUtil_SATCRConfigToBuffer (data, entry);
        status = NvramActionDo (data, NV_SATCR_CONFIG, 0, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutSATCRConfig "," NvramActionDo status = %d ", status));
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_PutSATCRConfig() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_PutSATCRConfig()","Exit"));
    return status;
}

STATUS NVRAM_GetSATCRConfig (NVRAM_SATCR_CONFIG *entry, _in_ USHORT nv_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_SATCR_CONFIG_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetSATCRConfig()","Entry"));
    if (entry != NULL)
    {
        status = NvramActionDo (data, NV_SATCR_CONFIG, 0, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetSATCRConfig "," NvramActionDo status=[%d] ", status));
        if (status == OK)
        {
            NvUtil_BufferToSATCRConfig (data, entry);
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetSATCRConfig() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_GetSATCRConfig()","Exit"));
    return status;
}


/* To read the Audio Delay from NVRAM */
STATUS NVRAM_GetAudioControl(_out_ NVRAM_AUDIO_CONTROL *nvram_audio_control,
                             _in_ USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_AUDIO_CONTROL_SZ] ;

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetAudioControl()","Entry"));

    if (nvram_audio_control!= NULL)
    {
        status = NvramActionDo(data, NV_AUDIO_CONTROL, nvram_index, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetAudioControl"," NvramActionDo status=[%d] ", status));
        if (status == OK)
        {
            NvUtil_BufferToAudioControl(data, nvram_audio_control);
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetAudioControl() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_GetAudioControl()","Exit"));
    return status;
}

STATUS NVRAM_SetAudioControl(_in_ NVRAM_AUDIO_CONTROL *nvram_audio_control,
                             _in_ USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_AUDIO_CONTROL_SZ];

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_SetAudioControl()","Entry"));
    if (nvram_audio_control!= NULL)
    {
        NvUtil_AudioControlToBuffer(data, nvram_audio_control);
        status = NvramActionDo(data, NV_AUDIO_CONTROL, nvram_index, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_SetAudioControl"," NvramActionDo status=[%d] ", status));
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_SetAudioControl() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_SetAudioControl()","Exit"));
    return status;
}


STATUS NVRAM_GetIPConfigControl(_out_ NVRAM_IPCONFIG_CONTROL *nvram_ip_config,
                             _in_ USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_IPCONFIG_CONTROL_SZ] ;

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetIPConfigControl()","Entry"));
    if (nvram_ip_config != NULL)
    {
        /*using nvram_index is not supported in non TLV format */
        status = NvramActionDo(data, NV_IPCONFIG_CONTROL, 0, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetIPConfigControl"," NvramActionDo status=[%d] ", status));
        if (status == OK)
        {
            NvUtil_BufferToIPConfigControl(data, nvram_ip_config);
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetIPConfigControl() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_GetIPConfigControl()","Exit"));
    return status;
}

STATUS NVRAM_PutIPConfigControl(_in_ NVRAM_IPCONFIG_CONTROL *nvram_ip_config,
                             _in_ USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_IPCONFIG_CONTROL_SZ];

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_PutIPConfigControl()","Entry"));
    if (nvram_ip_config != NULL)
    {
        NvUtil_IPConfigControlToBuffer(data, nvram_ip_config);
        /*using nvram_index is not supported in non TLV format */
        status = NvramActionDo(data, NV_IPCONFIG_CONTROL, 0, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutIPConfigControl"," NvramActionDo status=[%d] ", status));
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_PutIPConfigControl() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_PutIPConfigControl()","Exit"));
    return status;
}

#ifdef FEATURE_AUTO_STANDBY

/* To read the Auto standby settings from NVRAM */
STATUS NVRAM_GetAutoStandbySettings(_out_ NVRAM_AUTO_STANDBY_SETTINGS *nvram_auto_standby_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_AUTO_STANDBY_SETTINGS_SZ];

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetAutoStandbySettings()","Entry"));
    if (nvram_auto_standby_settings != NULL)
    {
        status = NvramActionDo(data, NV_AUTO_STANDBY_SETTINGS, 0, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetAutoStandbySettings"," NvramActionDo status=[%d] ", status));

        if (status == OK)
        {
            NvUtil_BufferToAutoStandbySettings(data, nvram_auto_standby_settings);
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_PutGeneralSettings() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_GetAutoStandbySettings()","Exit"));
    return status;
}

/* To write the Auto standby settings to NVRAM */
STATUS NVRAM_PutAutoStandbySettings(_in_ NVRAM_AUTO_STANDBY_SETTINGS *nvram_auto_standby_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_AUTO_STANDBY_SETTINGS_SZ];

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_PutAutoStandbySettings()","Entry"));
    if (nvram_auto_standby_settings != NULL)
    {
        NvUtil_AutoStandbySettingsToBuffer(data, nvram_auto_standby_settings);
        status = NvramActionDo(data, NV_AUTO_STANDBY_SETTINGS, 0, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutAutoStandbySettings"," NvramActionDo status=[%d] ", status));
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_PutAutoStandbySettings() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_PutAutoStandbySettings()","Exit"));
    return status;
}

#endif /*FEATURE_AUTO_STANDBY*/

#ifdef FEATURE_REMOTE_BOOKING

STATUS NVRAM_PutRemoteBookConfigList(_in_ NVRAM_REMOTE_BOOK_CONFIG *remote_config)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_REMOTE_BOOKING_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_PutRemoteBookConfigList()","Entry"));

    NvUtil_RemoteBookConfigToBuffer(data, remote_config);
    status = NvramActionDo (data, NV_REMOTE_BOOKING, 0, NV_PUT);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutRemoteBookConfigList"," status =[%d]", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_PutRemoteBookConfigList()","Exit"));
    return status;
}

STATUS NVRAM_GetRemoteBookConfigList(_out_ NVRAM_REMOTE_BOOK_CONFIG *remote_config)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_REMOTE_BOOKING_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetRemoteBookConfigList()","Entry"));

    status = NvramActionDo(data, NV_REMOTE_BOOKING, 0, NV_GET);
    if (status == OK)
    {
        NvUtil_BufferToRemoteBookConfig(data, remote_config);
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_GetRemoteBookConfigList()","Exit"));
    return status;
}

#endif /* FEATURE_REMOTE_BOOKING */


STATUS NVRAM_GetPPCConfigParams(_out_ NVRAM_PPCCONFIG_PARAMS *nvram_ppc_config_params)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_PPCCONFIG_PARAMS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetPPCConfigParams()","Entry"));

    if (nvram_ppc_config_params != NULL)
    {
        status = NvramActionDo(data, NV_PPCCONFIG_PARAMS, 0, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetPPCConfigParams "," NvramActionDo status=[%d] ", status));

        if (status == OK)
        {
            NvUtil_BufferToPPCConfigParams (data, nvram_ppc_config_params);
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetPPCConfigParams() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_GetPPCConfigParams()","Exit"));
    return status;
}

STATUS NVRAM_PutPPCConfigParams(_in_ NVRAM_PPCCONFIG_PARAMS *nvram_ppc_config_params)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_PPCCONFIG_PARAMS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_PutPPCConfigParams()","Entry"));

    if (nvram_ppc_config_params != NULL)
    {
        NvUtil_PPCConfigParamsToBuffer(data, nvram_ppc_config_params);
        status = NvramActionDo (data, NV_PPCCONFIG_PARAMS, 0, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutPPCConfigParams "," NvramActionDo status=[%d] ", status));
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_PutPPCConfigParams() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_PutPPCConfigParams()","Exit"));
    return status;
}



STATUS NVRAM_GetBookedProgramHistory(NVRAM_BOOKED_PROGRAM_HISTORY * booked, USHORT ppv_history_index)
{
    STATUS status = ERROR;
#ifndef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
    BYTE data[NVRAM_BOOKED_PROGRAM_HISTORY_SZ];

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetBookedProgramHistory()","Entry"));
    if (booked != NULL)
    {
        status = NvramActionDo (data, NV_BOOKED_PROGRAM_HISTORY, ppv_history_index, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetBookedProgramHistory"," NvramActionDo Status=[%d] ", status));
        if (status == OK)
        {
            NvUtil_BufferToBookedProgramHistory(data, booked);
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetBookedProgramHistory() <Invalid Parameters>"," "));
    }

#else
    NVRAM_BOOKED_PROGRAM bookedProg = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetBookedProgramHistory()","Entry"));
    if (booked != NULL)
    {
        status = NVRAM_GetBookedProgram(&bookedProg, ppv_history_index);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetBookedProgramHistory "," NVRAM_GetBookedProgram : status = %d",status));
        if (status==OK)
        {
            /*Identify content_type based on booking_flags */
            switch (bookedProg.booking_flags)
            {
            case STORAGE_XTV_BOOKING_TYPE_LEGACY_VOD:
                /*This is for identifying VOD bookings done with legacy code.
                Please see the enumeration XTV_BOOKING_TYPE in xtvsim.h for more details*/
            case STORAGE_XTV_BOOKING_TYPE_VOD:
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetBookedProgramHistory"," NV_PPV_HISTORY_CONTENT_TYPE_VOD"));
                booked->content_type = NV_PPV_HISTORY_CONTENT_TYPE_VOD;
                break;

            case STORAGE_XTV_BOOKING_TYPE_CONTENT_DOWNLOAD:
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetBookedProgramHistory"," XTV_BOOKING_TYPE_CONTENT_DOWNLOAD"));
                booked->content_type = NV_PPV_HISTORY_CONTENT_TYPE_PDL;
                break;

            case STORAGE_XTV_BOOKING_TYPE_GROUP_BUY_TO_OWN:
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetBookedProgramHistory","STORAGE_XTV_BOOKING_TYPE_GROUP_BUY_TO_OWN"));
                booked->content_type = NV_PPV_HISTORY_CONTENT_TYPE_GROUP_BUY_TO_OWN;
                break;

            case STORAGE_XTV_BOOKING_TYPE_BUY_TO_OWN:
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetBookedProgramHistory","STORAGE_XTV_BOOKING_TYPE_BUY_TO_OWN"));
                booked->content_type = NV_PPV_HISTORY_CONTENT_TYPE_BUY_TO_OWN;
                break;

            case STORAGE_XTV_BOOKING_TYPE_UNKNOWN:
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetBookedProgramHistory"," NVRAM_ILLEGAL_CONTENT"));
                booked->content_type = NVRAM_ILLEGAL_CONTENT;
                break;

            default:
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetBookedProgramHistory","NV_PPV_HISTORY_CONTENT_TYPE_PDL"));
                booked->content_type = NV_PPV_HISTORY_CONTENT_TYPE_PDL;
                break;
            }

            if((booked->content_type == NV_PPV_HISTORY_CONTENT_TYPE_VOD)||(booked->content_type == NV_PPV_HISTORY_CONTENT_TYPE_PDL))
            {
                booked->program_id = ((bookedProg.event_ref.service_id<<16) + bookedProg.event_ref.event_id);
                booked->catalog_id  = bookedProg.event_ref.transport_stream_id;
            }
            else
                if(booked->content_type == NV_PPV_HISTORY_CONTENT_TYPE_PDL)
                {
                    /* Assign Dummy Valid values to program_id & catalog_id.
                    The actual values of these variables are not required in this case
                    and hence were not saved in NVRAM as well*/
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
        else
        {
            /*set the status as ERROR*/
            status = ERROR;
        }
    }
#endif

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_GetBookedProgramHistory()","Exit"));
    return status;
}


STATUS NVRAM_PutBookedProgramHistory(NVRAM_BOOKED_PROGRAM_HISTORY * booked,
                                     USHORT ppv_history_index, DVB_EVENT_REF *dvb_event_ref)
{
    STATUS status = ERROR;
#ifndef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
    BYTE data[NVRAM_BOOKED_PROGRAM_HISTORY_SZ];

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_PutBookedProgramHistory()","Entry"));
    if (booked != NULL)
    {
        NvUtil_BookedProgramHistoryToBuffer(data, booked);
        status = NvramActionDo (data, NV_BOOKED_PROGRAM_HISTORY, ppv_history_index, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutBookedProgramHistory"," NvramActionDo Status=[%d] ", status));
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_PutBookedProgramHistory() <Invalid Parameters>"," "));
    }

#else

    NVRAM_BOOKED_PROGRAM bookedProg = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_PutBookedProgramHistory()","Entry"));
    status = NVRAM_GetBookedProgram(&bookedProg, ppv_history_index);
    if((booked != NULL) && (dvb_event_ref != NULL))
    {
        switch(booked->content_type)
        {
        case NV_PPV_HISTORY_CONTENT_TYPE_VOD:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutBookedProgramHistory"," NV_PPV_HISTORY_CONTENT_TYPE_VOD"));
            bookedProg.booking_flags = STORAGE_XTV_BOOKING_TYPE_VOD;
            break;

        case NV_PPV_HISTORY_CONTENT_TYPE_PDL:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutBookedProgramHistory"," NV_PPV_HISTORY_CONTENT_TYPE_PDL"));
            bookedProg.booking_flags = STORAGE_XTV_BOOKING_TYPE_CONTENT_DOWNLOAD;
            break;

        case NV_PPV_HISTORY_CONTENT_TYPE_PPV:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutBookedProgramHistory"," NV_PPV_HISTORY_CONTENT_TYPE_PDL"));
            /*
            * If the content type is PPV and the booking_flags is not set
            * then purchase is called before booking done. So setting the
            * booking_flags as XTV_BOOK_FOR_HISTORY. We should not override
            * the already set booking_flags and so checked for XTV_BOOKING_TYPE_UNKNOWN.
            */
            if (bookedProg.booking_flags == STORAGE_XTV_BOOKING_TYPE_UNKNOWN)
            {
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutBookedProgramHistory"," booking_flags set to XTV_BOOK_FOR_HISTORY"));
                bookedProg.booking_flags = STORAGE_XTV_BOOK_FOR_HISTORY;
            }
            break;

        case NV_PPV_HISTORY_CONTENT_TYPE_GROUP_BUY_TO_OWN:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutBookedProgramHistory"," NV_PPV_HISTORY_CONTENT_TYPE_GROUP_BUY_TO_OWN"));
            bookedProg.booking_flags = STORAGE_XTV_BOOKING_TYPE_GROUP_BUY_TO_OWN;
            break;

        case NV_PPV_HISTORY_CONTENT_TYPE_BUY_TO_OWN:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutBookedProgramHistory"," NV_PPV_HISTORY_CONTENT_TYPE_BUY_TO_OWN"));
            bookedProg.booking_flags = STORAGE_XTV_BOOKING_TYPE_BUY_TO_OWN;
            break;

        case NVRAM_ILLEGAL_CONTENT:
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutBookedProgramHistory"," NVRAM_ILLEGAL_CONTENT"));
            bookedProg.booking_flags = STORAGE_XTV_BOOKING_TYPE_UNKNOWN;
            break;

        default:
            break;
        }

        if((bookedProg.booking_flags == STORAGE_XTV_BOOKING_TYPE_VOD)||(bookedProg.booking_flags == STORAGE_XTV_BOOKING_TYPE_CONTENT_DOWNLOAD))
        {
            bookedProg.event_ref.event_id   = (USHORT) (booked->program_id&0xFFFF);         /*Lowre 2 byte*/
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
    }
#endif
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_PutBookedProgramHistory() ","Exit"));
    return status;
}

STATUS NVRAM_GetBissConfigList(_out_ NVRAM_BISS_CONFIG *biss_config)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_BISS_CONFIG_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetBissConfigList()","Entry"));

    status = NvramActionDo(data, NV_BISS_CONFIG, 0, NV_GET);
    if (status == OK)
    {
        NvUtil_BufferToBissConfig(data, biss_config);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetBissConfigList "," status =[%d]", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_GetBissConfigList()","Exit"));
    return status;
}

STATUS NVRAM_PutBissConfigList(_in_ NVRAM_BISS_CONFIG *biss_config)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_BISS_CONFIG_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_PutBissConfigList()","Entry"));

    NvUtil_BissConfigToBuffer(data, biss_config);
    status = NvramActionDo (data, NV_BISS_CONFIG, 0, NV_PUT);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutBissConfigList"," status =[%d]", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_PutBissConfigList()","Exit"));
    return status;
}

STATUS NVRAM_PutDUCfg(_in_ NVRAM_DU_CFG *nvram_du_cfg)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_DU_CFG_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_PutDUCfg()","Entry"));

    if (nvram_du_cfg != NULL)
    {
        NvUtil_DUCfgToBuffer(data, nvram_du_cfg);
        status = NvramActionDo (data, NV_DU_CFG, 0, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutDUCfg "," NvramActionDo status=[%d] ", status));
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_PutDUCfg() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_PutDUCfg()","Exit"));
    return status;
}

STATUS NVRAM_GetDUCfg(_out_ NVRAM_DU_CFG *nvram_du_cfg)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_DU_CFG_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetDUCfg()","Entry"));
    if (nvram_du_cfg != NULL)
    {
        status = NvramActionDo (data, NV_DU_CFG, 0, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetDUCfg "," NvramActionDo status=[%d] ", status));
        if(status == OK)
        {
            NvUtil_BufferToDUCfg(data,nvram_du_cfg);
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetDUCfg() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_GetDUCfg()","Exit"));
    return status;
}

#ifdef FEATURE_CALLER_ID_SUPPORT
STATUS NVRAM_PutCallerIDSettings(_in_ NVRAM_CALLER_ID_SETTINGS *nvram_caller_id_settings)
{
    STATUS  status = ERROR;
    BYTE data[NVRAM_CALLER_ID_SETTINGS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_PutCallerIDSettings()","Entry"));

    if (nvram_caller_id_settings != NULL)
    {
        NvUtil_CallerIDSettingsToBuffer(data,nvram_caller_id_settings);
        status = NvramActionDo(data, NV_CALLER_ID, 0, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutCallerIDSettings "," NvramActionDo status=[%d] ", status));
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_PutCallerIDSettings() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_PutCallerIDSettings()","Exit"));
    return status;
}

STATUS NVRAM_GetCallerIDSettings(_out_ NVRAM_CALLER_ID_SETTINGS *nvram_caller_id_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_CALLER_ID_SETTINGS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetCallerIDSettings()","Entry"));

    if (nvram_caller_id_settings != NULL)
    {
        status = NvramActionDo(data, NV_CALLER_ID, 0, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetCallerIDSettings"," NvramActionDo status=[%d] ", status));
        if(status == OK)
        {
            NvUtil_BufferToCallerIDSettings(data,nvram_caller_id_settings);
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetCallerIDSettings() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_GetCallerIDSettings()","Exit"));
    return status;
}
#endif /* FEATURE_CALLER_ID_SUPPORT */


STATUS NVRAM_PutDUDiagnostics(_in_ NVRAM_DU_DIAGNOSTICS *nvram_du_diag)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_DU_DIAGNOSTICS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_PutDUDiagnostics()","Entry"));

    if (nvram_du_diag != NULL)
    {
        NvUtil_DUDiagnosticsToBuffer(data, nvram_du_diag);
        status = NvramActionDo (data, NV_DU_DIAGNOSTICS, 0, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutDUDiagnostics"," NvramActionDo status=[%d] ", status));
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_PutDUDiagnostics() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_PutDUDiagnostics()","Exit"));
    return status;
}

STATUS NVRAM_GetDUDiagnostics(_out_ NVRAM_DU_DIAGNOSTICS *nvram_du_diag)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_DU_DIAGNOSTICS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetDUDiagnostics()","Entry"));

    if (nvram_du_diag != NULL)
    {
        status = NvramActionDo (data, NV_DU_DIAGNOSTICS, 0, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetDUDiagnostics "," NvramActionDo status=[%d] ", status));
        if (status == OK)
        {
            NvUtil_BufferToDUDiagnostics(data, nvram_du_diag);
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetDUDiagnostics() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_GetDUDiagnostics()","Exit"));
    return status;
}

STATUS NVRAM_PutCardPPVData(_in_ NVRAM_CARD_SLOT_PPVDATA *nvram_card_slot_ppvdata,
                            _in_ USHORT slot_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_CARD_SLOT_PPVDATA_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_PutCardPPVData()","Entry"));

    if (nvram_card_slot_ppvdata != NULL)
    {
        NvUtil_CardPPVDataToBuffer(data, nvram_card_slot_ppvdata);
        status = NvramActionDo (data, NV_CARD_SLOT_PPVDATA, slot_index, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutCardPPVData "," NvramActionDo status=[%d] ", status));
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_PutCardPPVData() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_PutCardPPVData()","Exit"));
    return status;
}

STATUS NVRAM_GetCardPPVData(_out_ NVRAM_CARD_SLOT_PPVDATA *nvram_card_slot_ppvdata,
                            _in_ USHORT slot_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_CARD_SLOT_PPVDATA_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetCardPPVData()","Entry"));

    if (nvram_card_slot_ppvdata != NULL)
    {
        status = NvramActionDo (data, NV_CARD_SLOT_PPVDATA, slot_index, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetCardPPVData "," NvramActionDo status=[%d] ", status));
        if(status == OK)
        {
            NvUtil_BufferToCardPPVData(data, nvram_card_slot_ppvdata);
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetCardPPVData() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_GetCardPPVData()","Exit"));
    return status;
}

STATUS NVRAM_PutBoxInfo(_in_ NVRAM_BOX_INFO *box_info)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_BOX_INFO_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_PutBoxInfo()","Entry"));

    if (box_info != NULL)
    {
        NvUtil_BoxInfoToBuffer(data, box_info);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutBoxInfo "," sw_version=[%s] previous_sw_version=[%s] "
            "previous_format_version=[%d] previous_update_version=[%d]",
            box_info->sw_version, box_info->previous_sw_version,
            box_info->previous_format_version, box_info->previous_update_version));

        status = NvramActionDo (data, NV_BOX_INFO, 0, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutBoxInfo "," NvramActionDo status=[%d] ", status));
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_PutBoxInfo() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_PutBoxInfo()","Exit"));
    return status;
}

STATUS NVRAM_GetBoxInfo(_out_ NVRAM_BOX_INFO *box_info)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_BOX_INFO_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetBoxInfo()","Entry"));
    if (box_info != NULL)
    {
        status = NvramActionDo (data, NV_BOX_INFO, 0, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetBoxInfo "," NvramActionDo status=[%d] ", status));
        if (status == OK)
        {
            NvUtil_BufferToBoxinfo(data, box_info);
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetBoxInfo"," sw_version=[%s] previous_sw_version=[%s] "
                "previous_format_version=[%d] previous_update_version=[%d]",
                box_info->sw_version, box_info->previous_sw_version,
                box_info->previous_format_version, box_info->previous_update_version));
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetBoxInfo() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_GetBoxInfo()","Exit"));
    return status;
}

STATUS NVRAM_GetUserMonitoring(NVRAM_USER_MONITORING_DATA *user_monitoring)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_USER_MONITORING_SZ];

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetUserMonitoring()","Entry"));
    if (user_monitoring != NULL )
    {
        status = NvramActionDo(data, NV_USER_MONITORING, 0, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetUserMonitoring"," NvramActionDo status =%d", status));

        if (status == OK)
        {
            NvUtil_BufferToUserMonitoring(data, user_monitoring);
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetUserMonitoring() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_GetUserMonitoring()","Exit"));
    return status;
}

STATUS NVRAM_PutUserMonitoring(NVRAM_USER_MONITORING_DATA *user_monitoring)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_USER_MONITORING_SZ];

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_PutUserMonitoring()","Entry"));
    if (user_monitoring != NULL )
    {
        NvUtil_UserMonitoringToBuffer(data, user_monitoring);
        status = NvramActionDo(data, NV_USER_MONITORING, 0, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutUserMonitoring"," NvramActionDo status =%d", status));
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_PutUserMonitoring() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_PutUserMonitoring()","Exit"));
    return status;
}

STATUS NVRAM_PutHomeTSRef(_in_ NVRAM_HOME_TS_REF *nvram_ts_ref, _in_ USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_HOME_TS_REF_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE," NVRAM_PutHomeTSRef","Entry"));
    if (nvram_ts_ref != NULL)
    {
        NvUtil_HomeTSRefToBuffer(data, nvram_ts_ref);
        status = NvramActionDo(data, NV_HOME_TS_REF, nvram_index, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutHomeTSRef "," NvramActionDo status = %d ", status));
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutHomeTSRef ","status = %d ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE," NVRAM_PutHomeTSRef","Exit"));
    return status;
}

STATUS NVRAM_GetHomeTSRef(_out_ NVRAM_HOME_TS_REF *nvram_ts_ref, _in_ USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_HOME_TS_REF_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE," NVRAM_GetHomeTSRef","Entry"));
    if (nvram_ts_ref != NULL)
    {
        status = NvramActionDo(data, NV_HOME_TS_REF, nvram_index, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetHomeTSRef "," NvramActionDo status = %d ", status));
        if(status == OK)
        {
            NvUtil_BufferToHomeTSRef(data, nvram_ts_ref);
        }
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetHomeTSRef ","status = %d ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE," NVRAM_GetHomeTSRef","Exit"));
    return status;
}

STATUS NVRAM_PutPinControl(_in_ USHORT nv_index, _in_ NVRAM_PIN_CONTROL *entry)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_PIN_CONTROL_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE," NVRAM_PutPinControl ","Entry"));
    if (entry != NULL)
    {
        NvUtil_PinControlToBuffer(data, entry);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutPinControl ","index = %d", nv_index));
        status = NvramActionDo (data, NV_PIN_CONTROL, nv_index, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutPinControl"," NvramActionDo status = %d ", status));
    }
    else
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutPinControl"," Invalid parameter "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE," NVRAM_PutPinControl ","Exit"));
    return status;
}

STATUS NVRAM_GetPinControl(_in_ USHORT nv_index, _out_ NVRAM_PIN_CONTROL* entry)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_PIN_CONTROL_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE," NVRAM_GetPinControl ","Entry"));
    if (entry != NULL)
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetPinControl ","index = %d", nv_index));
        status = NvramActionDo (data, NV_PIN_CONTROL, nv_index, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetPinControl "," NvramActionDo status = %d ", status));
        if(status == OK)
        {
            NvUtil_BufferToPinControl(data, entry);
        }
    }
    else
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetPinControl"," Invalid parameter "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE," NVRAM_GetPinControl ","Exit"));
    return status;
}

STATUS NVRAM_GetSecondaryPinControl(_out_ NVRAM_SECONDARY_PIN_CONTROL *nv_secondary_pin_control,
                                    _in_ USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_SECONDARY_PIN_CONTROL_SZ] = {0};

    if (NULL != nv_secondary_pin_control)
    {
        status = NvramActionDo(data, NV_SECONDARY_PIN_CONTROL, nvram_index, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetSecondaryPinControl"," NvramActionDo status[%d] Index[%d]",
            status, nvram_index));
        if (status == OK)
        {
            NvUtil_BufferToSecondaryPinControl(data, nv_secondary_pin_control);
        }
        else
        {
            NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetSecondaryPinControl() NvramActionDo failed"," "));
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetSecondaryPinControl()Invalid param..."," "));
    }

    return status;
}

STATUS NVRAM_PutSecondaryPinControl(_in_ NVRAM_SECONDARY_PIN_CONTROL *nv_secondary_pin_control,
                                    _in_ USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_SECONDARY_PIN_CONTROL_SZ] = {0};

    if (NULL != nv_secondary_pin_control)
    {
        NvUtil_SecondaryPinControlToBuffer(data, nv_secondary_pin_control);
        status = NvramActionDo(data, NV_SECONDARY_PIN_CONTROL, nvram_index, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutSecondaryPinControl ","NvramActionDo status[%d]", status));
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_PutSecondaryPinControl()Invalid param..."," "));
    }
    return status;
}

#ifdef FEATURE_IP_SUPPORT
/*  Gets the OIG server info data   */
STATUS NVRAM_GetOCTserverInfo( _out_ NVRAM_OCT_SERVER_INFO *serverInfo, _in_ USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_OCT_SERVER_INFO_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetOCTserverInfo()","Entry"));
    if (serverInfo != NULL)
    {
        status = NvramActionDo (data, NV_OCT_SERVER_INFO, nvram_index, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetOCTserverInfo"," NvramActionDo status=[%d]", status));
        if (status == OK)
        {
            NvUtil_BufferToOCTserverInfo(data, serverInfo);
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetOCTserverInfo() <NULL serverInfo>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_GetOCTserverInfo()","Exit"));
    return status;
}

/*  Sets the OIG server info data   */
STATUS NVRAM_PutOCTserverInfo(_in_ NVRAM_OCT_SERVER_INFO *serverInfo, _in_ USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_OCT_SERVER_INFO_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_PutOCTserverInfo()","Entry"));
    if (serverInfo != NULL)
    {
        NvUtil_OCTserverInfoToBuffer(data, serverInfo);
        status = NvramActionDo(data, NV_OCT_SERVER_INFO, nvram_index, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutOCTserverInfo"," NvramActionDo status=[%d] ", status));
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_PutOCTserverInfo() <NULL serverInfo>",""));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_PutOCTserverInfo()","Exit"));
    return status;
}
#endif /* FEATURE_IP_SUPPORT */

#ifdef FEATURE_PLUGGABLE_DEVICE
STATUS NVRAM_GetStorageDeviceList(_out_ NVRAM_STORAGE_DEVICE_LIST *nv_storage_device_list)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_STORAGE_DEVICE_LIST_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE," NVRAM_GetStorageDeviceList ","Entry"));

    if (nv_storage_device_list != NULL)
    {
        status = NvramActionDo(data, NV_STORAGE_DEVICE_INFO, 0, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NvramActionDo "," Returned : status [%d] ", status));

        if (status == OK)
        {
            NvUtil_BufferToStorageDeviceinfo(data, nv_storage_device_list);
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetStorageDeviceList : cannot get storage device list"
            ,"as nv_storage_device_list is NULL"));
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetStorageDeviceList ","return status[%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE," NVRAM_GetStorageDeviceList ","Exit"));
    return status;
}

STATUS NVRAM_SetStorageDeviceList(_in_ NVRAM_STORAGE_DEVICE_LIST *nv_storage_device_list)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_STORAGE_DEVICE_LIST_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE," NVRAM_SetStorageDeviceList ","Entry"));
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_SetStorageDeviceList ","Input : Address nv_storage_device_list[0x%x]",
        nv_storage_device_list));

    if (nv_storage_device_list != NULL)
    {
        NvUtil_StorageDeviceInfoToBuffer(data, nv_storage_device_list);
        status = NvramActionDo (data, NV_STORAGE_DEVICE_INFO, 0, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NvramActionDo "," Returned : status [%d] ", status));
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetStorageDeviceList : cannot set storage device list"
            ,"as nv_storage_device_list is NULL"));
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_SetStorageDeviceList ","return status[%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE," NVRAM_SetStorageDeviceList ","Exit"));
    return status;
}

STATUS NVRAM_SetStorageDevice(_in_ NVRAM_STORAGE_DEVICE *nv_storage_device,_in_ USHORT idx)
{
    return ERROR;
}

STATUS NVRAM_GetStorageDevice(_out_ NVRAM_STORAGE_DEVICE *nv_storage_device,_in_ USHORT idx)
{
    return ERROR;
}
#endif /* FEATURE_PLUGGABLE_DEVICE */

STATUS NVRAM_GetThemeInfo(_out_ NVRAM_THEME_INFO *nv_theme_info)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_THEME_INFO_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE," NVRAM_GetThemeInfo ","Entry"));
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetThemeInfo "," Output : Address nv_theme_info[0x%x]", nv_theme_info));

    if (nv_theme_info != NULL)
    {
        status = NvramActionDo (data, NV_THEME_INFO, 0, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NvramActionDo "," Returned : status [%d]", status));

        if (status == OK)
        {
            NvUtil_BufferToThemeInfo(data, nv_theme_info);
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetThemeInfo "," cannot get Theme Info, as nv_theme_info is NULL",""));
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetThemeInfo ","return status[%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE," NVRAM_GetThemeInfo ","Exit"));
    return status;
}

STATUS NVRAM_PutThemeInfo(_in_ NVRAM_THEME_INFO *nv_theme_info)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_THEME_INFO_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE," NVRAM_PutThemeInfo ","Entry"));
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutThemeInfo "," Input : Address nv_theme_info[0x%x] ", nv_theme_info));

    if (nv_theme_info != NULL)
    {
        NvUtil_ThemeInfoToBuffer(data, nv_theme_info);
        status = NvramActionDo(data, NV_THEME_INFO, 0, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NvramActionDo "," Returned : status [%d] ", status));
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_PutThemeInfo : cannot set Theme Info, as nv_theme_info is NULL",""));
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutThemeInfo ","return status[%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE," NVRAM_PutThemeInfo ","Exit"));
    return status;
}

STATUS NVRAM_GetScreenSaverSettings(_out_ NVRAM_SCREENSAVER_SETTINGS* nv_scr_saver_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_SCREENSAVER_SETTINGS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE," NVRAM_GetScreenSaverSettings ","Entry"));
    if (nv_scr_saver_settings != NULL)
    {
        status = NvramActionDo(data, NV_SCREENSAVER_SETTINGS, 0, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetScreenSaverSettings "," NvramActionDo status = %d ", status));
        if(status == OK)
        {
            NvUtil_BufferToScreenSaverSettings(data, nv_scr_saver_settings);
        }
    }
    else
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetScreenSaverSettings"," Invalid parameter "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE," NVRAM_GetScreenSaverSettings ","Exit"));
    return status;
}

STATUS NVRAM_PutScreenSaverSettings(_in_ NVRAM_SCREENSAVER_SETTINGS* nv_scr_saver_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_SCREENSAVER_SETTINGS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE," NVRAM_PutScreenSaverControl ","Entry"));
    if (nv_scr_saver_settings != NULL)
    {
        NvUtil_ScreenSaverSettingsToBuffer(data, nv_scr_saver_settings);
        status = NvramActionDo(data, NV_SCREENSAVER_SETTINGS, 0, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutScreenSaverControl"," NvramActionDo status = %d ", status));
    }
    else
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutScreenSaverControl","Invalid parameter "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE," NVRAM_PutScreenSaverControl ","Exit"));
    return status;
}

#ifdef FEATURE_PLUGGABLE_DEVICE
STATUS NVRAM_GetStorageDeviceControl(_out_ NVRAM_STORAGE_DEVICE_CONTROL *nv_storage_device_control)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_STORAGE_DEVICE_CONTROL_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE," NVRAM_GetStorageDeviceControl ","Entry"));
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetStorageDeviceControl "," Output : Address nv_storage_device_control[0x%x] ",
        nv_storage_device_control));

    if (nv_storage_device_control != NULL)
    {
        status = NvramActionDo (data, NV_STORAGE_DEVICE_CONTROL, 0, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NvramActionDo "," Returned : status [%d] ", status));
        if (OK == status)
        {
            NvUtil_BufferToStorageDeviceControl(data, nv_storage_device_control);
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetStorageDeviceControl "," cannot get storage device control"
            "as nv_storage_device_control is NULL",""));
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetStorageDeviceControl ","return status[%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE," NVRAM_GetStorageDeviceControl ","Exit"));
    return status;
}

STATUS NVRAM_PutStorageDeviceControl(_in_ NVRAM_STORAGE_DEVICE_CONTROL *nv_storage_device_control)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_STORAGE_DEVICE_CONTROL_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE," NVRAM_PutStorageDeviceControl ","Entry"));
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutStorageDeviceControl "," Input : Address nv_storage_device_control[0x%x]",
        nv_storage_device_control));

    if (nv_storage_device_control != NULL)
    {
        NvUtil_StorageDeviceControlToBuffer(data, nv_storage_device_control);
        status = NvramActionDo (data, NV_STORAGE_DEVICE_CONTROL, 0, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NvramActionDo "," Returned : status [%d] ", status));
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_PutStorageDeviceControl : cannot set storage device list,"
            "as nv_storage_device_control is NULL",""));
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutStorageDeviceControl ","return status[%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE," NVRAM_PutStorageDeviceControl ","Exit"));
    return status;
}

#endif/* FEATURE_PLUGGABLE_DEVICE */

STATUS NVRAM_GetFrontEndType(_out_ NVRAM_FRONT_END_TYPE *nv_front_end_type)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_FRONT_END_TYPE_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE," NVRAM_GetFrontEndType ","Entry"));

    if (nv_front_end_type != NULL)
    {
        status = NvramActionDo(data, NV_FRONT_END_TYPE, 0, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NvramActionDo "," Returned : status [%d] ", status));
        if (OK == status)
        {
            NvUtil_BufferToFrontEndType(data, nv_front_end_type);
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetFrontEndType : cannot get front end type, "
            "as nv_front_end_type is NULL",""));
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetFrontEndType "," return status[%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE," NVRAM_GetFrontEndType ","Exit"));
    return status;
}

STATUS NVRAM_PutFrontEndType(_in_ NVRAM_FRONT_END_TYPE *nv_front_end_type)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_FRONT_END_TYPE_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE," NVRAM_PutFrontEndType ","Entry"));

    if (nv_front_end_type != NULL)
    {
        NvUtil_FrontEndTypeToBuffer(data, nv_front_end_type);
        status = NvramActionDo (data, NV_FRONT_END_TYPE, 0, NV_PUT);
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_PutFrontEndType : cannot set front end type, "
            "as nv_front_end_type is NULL",""));
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutFrontEndType ","return status[%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE," NVRAM_PutFrontEndType ","Exit"));
    return status;
}

#ifdef FEATURE_PASSIVE_STANDBY
/* To read the Passive standby settings from NVRAM */
STATUS NVRAM_GetPassiveStandbySettings(_out_ NVRAM_PSB_SETTINGS *psb_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_PSB_SETTINGS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetPassiveStandbySettings()","Entry"));

    if (psb_settings != NULL)
    {
        status = NvramActionDo(data, NV_PSB_SETTINGS, 0, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetPassiveStandbySettings"," NvramActionDo status=[%d]", status));
        if (status == OK)
        {
            NvUtil_BufferToPassiveStandbySettings(data, psb_settings);
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetPassiveStandbySettings() <Invalid Parameters>",""));
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetPassiveStandbySettings"," status=[%d]", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_GetPassiveStandbySettings()","Exit"));
    return status;
}

/* To write the Passive standby settings to NVRAM */
STATUS NVRAM_PutPassiveStandbySettings(_in_ NVRAM_PSB_SETTINGS *psb_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_PSB_SETTINGS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_PutPassiveStandbySettings()","Entry"));

    if (psb_settings != NULL)
    {
        NvUtil_PassiveStandbySettingsToBuffer(data, psb_settings);
        status = NvramActionDo(data, NV_PSB_SETTINGS, 0, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutPassiveStandbySettings"," NvramActionDo status=[%d]", status));
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_PutPassiveStandbySettings() <Invalid Parameters>"," "));
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutPassiveStandbySettings"," status=[%d]", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_PutPassiveStandbySettings()","Exit"));
    return status;
}
#endif /*FEATURE_PASSIVE_STANDBY*/

STATUS NVRAM_GetNITPassphrase(_out_ NVRAM_PASSPHRASE *nit_passphrase, _in_ USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_PASSPHRASE_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE," NVRAM_GetNITPassphrase","Entry"));
    if (nit_passphrase != NULL)
    {
        status = NvramActionDo(data, NV_NIT_PASSPHRASE, nvram_index, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetNITPassphrase"," NvramActionDo status = %d ", status));
        if (status == OK)
        {
            NvUtil_BufferToPassphrase(data, nit_passphrase);
        }
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE," NVRAM_GetNITPassphrase ","Exit"));
    return status;
}

STATUS NVRAM_PutNITPassphrase(NVRAM_PASSPHRASE *nit_passphrase, _in_ USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_PASSPHRASE_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE," NVRAM_PutNITPassphrase ","Entry"));
    if (nit_passphrase != NULL)
    {
        NvUtil_PassphraseToBuffer(data, nit_passphrase);
        status = NvramActionDo (data, NV_NIT_PASSPHRASE, nvram_index, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutNITPassphrase "," NvramActionDo status = %d ", status));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE," NVRAM_PutNITPassphrase ","Exit"));
    return status;
}

STATUS NVRAM_GetBATPassphrase(_out_ NVRAM_PASSPHRASE *bat_passphrase, _in_ USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_PASSPHRASE_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE," NVRAM_GetBATPassphrase ","Entry"));
    if (bat_passphrase != NULL)
    {
        status = NvramActionDo (data, NV_BAT_PASSPHRASE, nvram_index, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetBATPassphrase "," NvramActionDo status = %d ", status));
        if (status == OK)
        {
            NvUtil_BufferToPassphrase(data, bat_passphrase);
        }
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE," NVRAM_GetBATPassphrase ","Exit"));
    return status;
}

STATUS NVRAM_PutBATPassphrase(_in_ NVRAM_PASSPHRASE *bat_passphrase, _in_ USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_PASSPHRASE_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE," NVRAM_PutBATPassphrase ","Entry"));
    if (bat_passphrase != NULL)
    {
        NvUtil_PassphraseToBuffer(data, bat_passphrase);
        status = NvramActionDo (data, NV_BAT_PASSPHRASE, nvram_index, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutBATPassphrase "," NvramActionDo status = %d ", status));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE," NVRAM_PutBATPassphrase ","Exit"));
    return status;
}

#ifdef FEATURE_AUTO_FAVOURITES
STATUS NVRAM_GetAutoFavServiceSuppressionList(NVRAM_AUTO_FAV_SVC_SUPPRESSION_LIST *suppressed_svc_list)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_AUTO_FAV_SVC_SUPPRESSION_LIST_SZ];

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetAutoFavServiceSuppressionList() ","Entry"));
    if (suppressed_svc_list != NULL)
    {
        status = NvramActionDo (data, NV_AUTOFAV_SUPPRESSED_SVCS, 0, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetAutoFavServiceSuppressionList "," NvramActionDo() returned status = %d ", status));
        if (status == OK)
        {
            NvUtil_BufferToAutoFavSuppressService(data, suppressed_svc_list,
                EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_SERVICES);
        }
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetAutoFavServiceSuppressionList"," status [%d]", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_GetAutoFavServiceSuppressionList() ","Exit"));
    return status;
}

STATUS NVRAM_PutAutoFavServiceSuppressionList(NVRAM_AUTO_FAV_SVC_SUPPRESSION_LIST *suppressed_svc_list)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_AUTO_FAV_SVC_SUPPRESSION_LIST_SZ];

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_PutAutoFavServiceSuppressionList()","Entry"));
    if (suppressed_svc_list != NULL)
    {
        NvUtil_AutoFavSuppressServiceToBuffer(data, suppressed_svc_list,
            EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_SERVICES);
        status = NvramActionDo (data, NV_AUTOFAV_SUPPRESSED_SVCS, 0, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutAutoFavServiceSuppressionList",
            "NvramActionDo() returned status = %d", status));
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutAutoFavServiceSuppressionList() status [%d]", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_PutAutoFavServiceSuppressionList()","Exit"));
    return status;
}

STATUS NVRAM_GetAutoFavGenreSuppressionList(NVRAM_AUTO_FAV_GENRE_SUPPRESSION_LIST *suppressed_genre_list)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_AUTO_FAV_GENRE_SUPPRESSION_LIST_SZ];

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetAutoFavGenreSuppressionList() ","Entry"));
    if (suppressed_genre_list != NULL)
    {
        status = NvramActionDo(data, NV_AUTOFAV_SUPPRESSED_GENRES, 0, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetAutoFavGenreSuppressionList : ",
            "NvramActionDo() returned status = %d ", status));
        if (status == OK)
        {
            NvUtil_BufferToAutoFavGenreSuppressionList(data, suppressed_genre_list);
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetAutoFavGenreSuppressionList : ",
                "BufferToAutoFavGenreSuppressionList() returned status = %d ", status));
        }
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetAutoFavGenreSuppressionList"," status [%d]",status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_GetAutoFavGenreSuppressionList()","Exit"));
    return status;
}

STATUS NVRAM_PutAutoFavGenreSuppressionList(NVRAM_AUTO_FAV_GENRE_SUPPRESSION_LIST *suppressed_genre_list)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_AUTO_FAV_GENRE_SUPPRESSION_LIST_SZ];

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"Entry: NVRAM_PutAutoFavGenreSuppressionList()","Entry"));
    if (suppressed_genre_list != NULL)
    {
        NvUtil_AutoFavGenreSuppressionListToBuffer(data, suppressed_genre_list);
        status = NvramActionDo (data, NV_AUTOFAV_SUPPRESSED_GENRES, 0, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutAutoFavGenreSuppressionList : ",
            "NvramActionDo() returned status = %d", status));
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutAutoFavGenreSuppressionList"," status [%d]",status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"Entry: NVRAM_PutAutoFavGenreSuppressionList()","Exit"));
    return status;
}

#endif

#if defined(FEATURE_SELECT_NETWORK_INTERFACE)  || defined(FEATURE_NW_USER_PREF_WITHOUT_REBOOT)

STATUS NVRAM_GetReturnPathConfiguration (_out_ NVRAM_RETURNPATH_CONFIG *nvram_retpath_config)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_RETURNPATH_CONFIG_SZ];

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE," NVRAM_GetReturnPathConfiguration ","Entry"));
    if (nvram_retpath_config != NULL)
    {
        status = NvramActionDo (data, NV_RETURNPATH_CONFIG, 0, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetReturnPathConfiguration "," NvramActionDo status = %d ", status));
        if (status == OK)
        {
            NvUtil_BufferToReturnPathConfiguration (data, nvram_retpath_config);
        }
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE," NVRAM_GetReturnPathConfiguration ","Exit"));
    return status;
}

STATUS NVRAM_PutReturnPathConfiguration (_in_ NVRAM_RETURNPATH_CONFIG *nvram_retpath_config)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_RETURNPATH_CONFIG_SZ];

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE," NVRAM_PutReturnPathConfiguration ","Entry"));
    if (nvram_retpath_config != NULL)
    {
        NvUtil_ReturnPathConfigurationToBuffer (data, nvram_retpath_config);
        status = NvramActionDo (data, NV_RETURNPATH_CONFIG, 0, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutReturnPathConfiguration "," NvramActionDo status = %d ", status));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE," NVRAM_PutReturnPathConfiguration ","Exit"));
    return status;
}
#endif /*FEATURE_SELECT_NETWORK_INTERFACE || FEATURE_NW_USER_PREF_WITHOUT_REBOOT */

STATUS NVRAM_PutRegionInfo(_in_ NVRAM_REGION_INFO *region_info)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_REGION_INFO_SZ] ={0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE," NVRAM_PutRegionInfo ","Entry"));
    if(region_info != NULL)
    {
        NvUtil_RegionInfoToBuffer(data, region_info);
        status = NvramActionDo (data, NV_REGION_INFO, 0, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutRegionInfo "," NvramActionDo() status = %d", status));
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_PutRegionInfo: Null region_info parameter"," "));
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutRegionInfo"," status = %d",status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE," NVRAM_PutRegionInfo ","Exit"));
    return status;
}

STATUS NVRAM_GetRegionInfo (_out_ NVRAM_REGION_INFO *region_info)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_REGION_INFO_SZ] ={0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE," NVRAM_GetRegionInfo ","Entry"));
    if (region_info != NULL)
    {
        status = NvramActionDo (data, NV_REGION_INFO, 0, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetRegionInfo "," NvramActionDo status = %d ", status));
        if (status == OK)
        {
            NvUtil_BufferToRegionInfo(data, region_info);
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetRegionInfo: Null region_info parameter"," "));
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetRegionInfo"," status = %d",status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE," NVRAM_GetRegionInfo ","Exit"));
    return status;
}

STATUS NVRAM_PutUserProfileSetting(_in_ NVRAM_USER_PROFILE *user_profile, _in_ USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_USER_PROFILE_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_PutUserProfileSetting","Entry"));
    if (user_profile != NULL)
    {
        NvUtil_UserProfileSettingToBuffer(data, user_profile);
        status = NvramActionDo(data, NV_USER_PROFILE, nvram_index, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NvramActionDo "," status = %d", status));
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM failed to set value:user_profile is Invalid "," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_PutUserProfileSetting","Exit"));
    return status;
}

STATUS NVRAM_GetUserProfileSetting(_out_ NVRAM_USER_PROFILE *user_profile, _in_ USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_USER_PROFILE_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetUserProfileSetting","Entry"));
    if (user_profile != NULL)
    {
        status = NvramActionDo(data, NV_USER_PROFILE, nvram_index, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NvramActionDo "," status = %d", status));
        if (status == OK )
        {
            NvUtil_BufferToUserProfileSetting(data, user_profile);
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM failed to set value:user_profile is Invalid "," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_GetUserProfileSetting","Exit"));
    return status;
}

STATUS NVRAM_GetStartUpService(_out_ NVRAM_STARTUP_SERVICE *starup_service)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_STARTUP_SERVICE_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE," NVRAM_GetStartUpService ","Entry"));

    if (starup_service != NULL)
    {
        status = NvramActionDo(data, NV_STARTUP_SERVICE, 0, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetStartUpService "," NvramActionDo status = %d ", status));
        if (status == OK)
        {
            NvUtil_BufferToStartupService(data, starup_service);
        }
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE," NVRAM_GetStartUpService ","Exit"));
    return status;
}

STATUS NVRAM_PutStartUpService(_in_ NVRAM_STARTUP_SERVICE *starup_service)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_STARTUP_SERVICE_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE," NVRAM_PutStartUpService ","Entry"));

    NvUtil_StartupServiceToBuffer(starup_service, data);
    status = NvramActionDo(data, NV_STARTUP_SERVICE, 0, NV_PUT);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutStartUpService "," NvramActionDo status = %d ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE," NVRAM_PutStartUpService ","Exit"));
    return status;
}

STATUS NVRAM_GetMediaControl(NVRAM_MEDIA_CONTROL *media_control)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_MEDIA_CONTROL_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetMediaControl","Entry"));
    if (media_control != NULL)
    {
        status = NvramActionDo(data, NV_MEDIA_CONTROL, 0, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetMediaControl"," NvramActionDo status=[%d] ", status));
        if (status == OK)
        {
            NvUtil_BufferToMediaControl(data, media_control);
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetMediaControl() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_GetMediaControl()","Exit"));
    return status;
}

STATUS NVRAM_PutMediaControl(NVRAM_MEDIA_CONTROL *media_control)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_MEDIA_CONTROL_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_PutMediaControl()","Entry"));
    if (media_control != NULL)
    {
        NvUtil_MediaControlToBuffer(data, media_control);
        status = NvramActionDo(data, NV_MEDIA_CONTROL, 0, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutMediaControl"," NvramActionDo status=[%d] ", status));
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_PutMediaControl() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_PutMediaControl()","Exit"));
    return status;
}

STATUS NVRAM_PutEPGServiceListInfo(_in_ NVRAM_EPG_SERVICE_LIST_INFO *list_info, _in_ UBYTE nv_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_EPG_SERVICE_LIST_INFO_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_PutEPGServiceListInfo()","Entry"));

    if (list_info != NULL)
    {
        NvUtil_EPGServiceListInfoToBuffer(data, list_info);
        status = NvramActionDo(data, NV_EPG_SRV_LIST_INFO, nv_index, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutEPGServiceListInfo "," NvramActionDo status = %d ", status));
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_PutEPGServiceListInfo() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_PutEPGServiceListInfo()","Exit"));
    return status;
}

STATUS NVRAM_GetEPGServiceListInfo(_out_ NVRAM_EPG_SERVICE_LIST_INFO* list_info, _in_ UBYTE nv_index)
{
    STATUS  status  = ERROR ;
    BYTE    data[NVRAM_EPG_SERVICE_LIST_INFO_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetEPGServiceListInfo()","Entry"));

    if (list_info != NULL)
    {
        status = NvramActionDo(data, NV_EPG_SRV_LIST_INFO, nv_index, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetEPGServiceListInfo"," NvramActionDo status=[%d] ", status));

        if (status == OK)
        {
            NvUtil_BufferToEPGServiceListInfo(data, list_info);
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetEPGServiceListInfo() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_GetEPGServiceListInfo()","Exit"));
    return status;
}

#ifdef FEATURE_GLOBAL_SEARCH
/*  Get the Search History data.  */
STATUS NVRAM_GetSearchHistory(_out_ NVRAM_SEARCH_HISTORY *search_history, _in_ USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_GLOBAL_SEARCH_HISTORY_INFO_SZ] = {0,};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetSearchHistory()","Entry"));
    if (search_history == NULL)
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetSearchHistory() <NULL Parameters>"," "));
        return status;
    }

    status = NvramActionDo(data, NV_GLOBAL_SEARCH_HISTORY, nvram_index, NV_GET);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetSearchHistory"," NvramActionDo status=[%d] ", status));

    if (status == OK)
    {
        NvUtil_BufferToGlobalSearchHistory (data, search_history);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetSearchHistory","BufferToGlobalSearchHistory status=[%d] ", status));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_GetSearchHistory()","Exit"));

    return status;
}

/*  Set the Search History data.  */
STATUS NVRAM_PutSearchHistory (_in_ NVRAM_SEARCH_HISTORY* search_history, _in_ USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_GLOBAL_SEARCH_HISTORY_INFO_SZ] = {0,};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_PutSearchHistory()","Entry"));
    if (search_history == NULL)
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_PutSearchHistory() <NULL Parameters>"," "));
        return status;
    }

    NvUtil_GlobalSearchHistoryToBuffer (data, search_history);
    status = NvramActionDo (data, NV_GLOBAL_SEARCH_HISTORY, nvram_index, NV_PUT);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutSearchHistory"," NvramActionDo status=[%d] ", status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_PutSearchHistory()","Exit"));
    return status;
}
#endif /*FEATURE_GLOBAL_SEARCH*/

STATUS NVRAM_GetSubscriptionExpirationInfo(_out_ NVRAM_SUBSCRIPTION_EXPIRATION_INFO *expiration_info)
{
    return OK;
}

STATUS NVRAM_PutSubscriptionExpirationInfo(_in_ NVRAM_SUBSCRIPTION_EXPIRATION_INFO *expiration_info)
{
    return OK;
}

#ifdef FEATURE_ACCOUNT_BALANCE

#if EPGE_NV_ENABLE_ACCOUNT_BALANCE_EX
/* Not supported on Non-TLV */
STATUS NVRAM_GetAccountBalanceInfoEx(_out_ NVRAM_ACCOUNT_BALANCE_INFO_EX *balance_info)
{
    NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,
            "NVRAM_GetAccountBalanceInfoEx: Not supported on non-TLV"," "));
    return ERROR;
}
/* Not supported on Non-TLV */
STATUS NVRAM_PutAccountBalanceInfoEx(_in_ NVRAM_ACCOUNT_BALANCE_INFO_EX *balance_info)
{
    NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,
        "NVRAM_PutAccountBalanceInfo: Not supported on non-TLV"," "));
    return ERROR;
}
#endif /*EPGE_NV_ENABLE_ACCOUNT_BALANCE_EX*/
STATUS NVRAM_GetAccountBalanceInfo(_out_ NVRAM_ACCOUNT_BALANCE_INFO *balance_info)
{
    NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetAccountBalanceInfo: Not supported on non-TLV"," "));
    return ERROR;
}

/* Not supported on Non-TLV */
STATUS NVRAM_PutAccountBalanceInfo(_in_ NVRAM_ACCOUNT_BALANCE_INFO *balance_info)
{
    NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_PutAccountBalanceInfo: Not supported on non-TLV"," "));
    return ERROR;
}

#endif /* FEATURE_ACCOUNT_BALANCE */

#ifdef ENABLE_ADV_REMIND_SUPPORT
/* Not supported on Non-TLV */
STATUS NVRAM_GetReminderAttributes(_out_ NVRAM_REMINDER_ATTRIBUTES *reminder_attributes)
{
    NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetReminderAttributes: Not supported on non-TLV"," "));
    return ERROR;
}

/* Not supported on Non-TLV */
STATUS NVRAM_PutReminderAttributes(_in_ NVRAM_REMINDER_ATTRIBUTES *reminder_attributes)
{
    NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_PutReminderAttributes: Not supported on non-TLV"," "));
    return ERROR;
}
#endif /* ENABLE_ADV_REMIND_SUPPORT */

/* Not supported on Non-TLV */
STATUS NVRAM_PutPrepaidServiceExpirationInfo(_in_ NVRAM_PREPAID_SERVICE_EXPIRATION *exp_info)
{
    return OK;
}

/* Not supported on Non-TLV */
STATUS NVRAM_GetPrepaidServiceExpirationInfo(_out_ NVRAM_PREPAID_SERVICE_EXPIRATION *exp_info)
{
    return OK;
}

/* Not supported on Non-TLV */
STATUS NVRAM_PutGeneralSettingsEx(_in_ NVRAM_GENERAL_SETTINGS_EX *general_settings)
{
    NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_PutGeneralSettingsEx: Not supported on non-TLV"," "));
    return ERROR;
}

/* Not supported on Non-TLV */
STATUS NVRAM_GetGeneralSettingsEx(_out_ NVRAM_GENERAL_SETTINGS_EX *general_settings)
{
    NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetGeneralSettingsEx: Not supported on non-TLV"," "));
    return ERROR;
}

STATUS NVRAM_GetCUGGroupInfo(_out_ NVRAM_CUG_EPG_INFO *nv_cug_epg_info)
{
    NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetCUGGroupInfo: Not supported on non-TLV"," "));
    return ERROR;
}

STATUS NVRAM_PutCUGGroupInfo(_in_ NVRAM_CUG_EPG_INFO *nv_cug_epg_info)
{
    NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_PutCUGGroupInfo: Not supported on non-TLV"," "));
    return ERROR;
}
STATUS NVRAM_GetServerURL(_out_ NVRAM_SERVER_URL_INFO *url_info, _in_ USHORT nvram_index)
{
    NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetServerURL: Not supported on non-TLV"," "));
    return ERROR;
}

STATUS NVRAM_PutServerURL(_in_ NVRAM_SERVER_URL_INFO *url_info, _in_ USHORT nvram_index)
{
    NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_PutServerURL: Not supported on non-TLV"," "));
    return ERROR;
}

STATUS NVRAM_PutGirgitEMM(_in_ NVRAM_GIRGIT_EMM *nvram_girgit_emm, _in_ USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_GIRGIT_EMM_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_PutGirgitEMM()","Entry"));

    if (NULL != nvram_girgit_emm)
    {
        NvUtil_GirgitEMMToBuffer(data, nvram_girgit_emm);
        status = NvramActionDo(data, NV_GIRGIT_EMM_CFG, nvram_index, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutGirgitEMM","NvramActionDo status=[%d] ", status));
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_PutDUCfg() <Invalid Girgit EMM to persist>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_PutGirgitEMM()","Exit"));
    return status;
}

STATUS NVRAM_GetGirgitEMM(_out_ NVRAM_GIRGIT_EMM *nvram_girgit_emm, _in_ USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_GIRGIT_EMM_SZ] ={0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetGirgitEMM()","Entry"));

    if(NULL != nvram_girgit_emm)
    {
        status = NvramActionDo(data, NV_GIRGIT_EMM_CFG, nvram_index, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutDUCfg"," NvramActionDo status=[%d] ", status));
        if(OK == status)
        {
            NvUtil_BufferToGirgitEMM(data, nvram_girgit_emm);
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetGirgitEMM() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_GetGirgitEMM()","Exit"));
    return status;
}

/*  Gets the Profile Service List  */
STATUS NVRAM_GetProfileServiceList(NVRAM_PROFILE_SERVICE_LIST *profile_service_list, USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_PROFILE_SERVICE_LIST_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetProfileServiceList()","Entry"));
    if (profile_service_list != NULL)
    {
        status = NvramActionDo (data, NV_PROFILE_SERVICE_LIST, nvram_index, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetProfileServiceList"," NvramActionDo status=[%d] ", status));
        if (status == OK)
        {
            NvUtil_BufferToProfileServiceList(data, profile_service_list);
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetProfileServiceList() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_GetProfileServiceList()","Exit"));
    return status;
}

/*  Sets the Profile Service List  */
STATUS NVRAM_PutProfileServiceList(NVRAM_PROFILE_SERVICE_LIST *profile_service_list,
                                   USHORT nvram_index)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_PROFILE_SERVICE_LIST_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_PutProfileServiceList()","Entry"));
    if (profile_service_list != NULL)
    {
        NvUtil_ProfileServiceListToBuffer(data, profile_service_list);
        status = NvramActionDo (data, NV_PROFILE_SERVICE_LIST, nvram_index, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutProfileServiceList"," NvramActionDo status=[%d] ", status));
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_PutProfileServiceList() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_PutProfileServiceList()","Exit"));
    return status;
}

#ifdef FEATURE_AUTO_FAVOURITES
STATUS NVRAM_GetAutoFavConfig(NVRAM_AUTO_FAV_CONFIG *auto_fav_config)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_AUTOFAV_CONFIG_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetAutoFavConfig","Entry"));

    if (auto_fav_config != NULL)
    {
        status = NvramActionDo(data, NV_AUTOFAV_CONFIG, 0, NV_GET);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetAutoFavConfig"," NvramActionDo status=[%d] ", status));
        if (status == OK)
        {
            NvUtil_BufferToAutoFavConfig(data, auto_fav_config);
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetAutoFavConfig() <Invalid Parameters>"," "));
    }
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_GetAutoFavConfig()","Exit"));

    return status;
}
STATUS NVRAM_PutAutoFavConfig(NVRAM_AUTO_FAV_CONFIG *auto_fav_config)
{
    STATUS status = ERROR;
    BYTE   data[NVRAM_AUTOFAV_CONFIG_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_PutAutoFavConfig()","Entry"));

    if(auto_fav_config != NULL)
    {
        NvUtil_AutoFavConfigToBuffer(data, auto_fav_config);
        status = NvramActionDo(data, NV_AUTOFAV_CONFIG, 0, NV_PUT);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutAutoFavConfig"," NvramActionDo status=[%d] ", status));
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_PutAutoFavConfig() <Invalid Parameters>"," "));
    }
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_PutAutoFavConfig()","Exit"));

    return status;
}
#endif /* FEATURE_AUTO_FAVOURITES */

/*Reads wifi info data from nvram*/
STATUS NVRAM_GetWifiInformation(_out_ NVRAM_WIFI_INFO *wifi_info, _in_ USHORT nvram_index)
{
    STATUS  status = ERROR;
    BYTE data[NVRAM_WIFI_INFO_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetWifiInformation()","Entry"));
    status = NvramActionDo(data, NV_WIFI_INFORMATION, nvram_index, NV_GET);
    if (status == OK)
    {
        NvUtil_BufferToWifiInformation(data, wifi_info);
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetWifiInformation",
               "Index [%d] status=[%d] ", nvram_index, status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_GetWifiInformation()","Exit"));

    return status;
}

/*Writes wifi info data to nvram*/
STATUS NVRAM_PutWifiInformation(_in_ NVRAM_WIFI_INFO *wifi_info, _in_ USHORT nvram_index)
{
    STATUS  status = ERROR;
    BYTE   data[NVRAM_WIFI_INFO_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_PutWifiInformation()","Entry"));

    NvUtil_WifiInformationToBuffer(data, wifi_info);
    status = NvramActionDo(data, NV_WIFI_INFORMATION, nvram_index, NV_PUT);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutWifiInformation",
               "Index [%d] status=[%d] ", nvram_index, status));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_PutWifiInformation()","Exit"));

    return status;
}

/*Reads wifi Access point params from nvram*/
STATUS NVRAM_GetWifiAccessPointParams(_out_ NVRAM_WIFI_ACCESS_POINT_PARAMS *wifi_ap_params)
{
 /* As Wifi ap is not supported for Non_Tlv format */
    return ERROR;
}

/*Writes Wifi Access point params to nvram*/
STATUS NVRAM_PutWifiAccessPointParams(_in_ NVRAM_WIFI_ACCESS_POINT_PARAMS *wifi_ap_params)
{
 /* As wifi ap is not supported for Non_Tlv format */
    return ERROR;
}

STATUS NVRAM_GetUpnpDeviceSetings(_out_ NVRAM_UPNP_DEVICE_SETTINGS *nvram_upnp_settings)
{
    /* As Upnp Device settings not supported for Non_Tlv format */
    return OK;
}

STATUS NVRAM_PutUpnpDeviceSetings(_in_ NVRAM_UPNP_DEVICE_SETTINGS *nvram_upnp_settings)
{
    /* As Upnp Device settings not supported for Non_Tlv format */
    return OK;
}

STATUS NVRAM_GetBTAdapterDeviceSettings(_out_ NVRAM_BT_ADAPTER_DEVICE_SETTINGS *nvram_bt_adapter_device_settings)
{
    /* As BT Adapter Device settings not supported for Non_Tlv format */
    return OK;
}

STATUS NVRAM_PutBTAdapterDeviceSettings(_in_ NVRAM_BT_ADAPTER_DEVICE_SETTINGS *nvram_bt_adapter_device_settings)
{
    /* As BT Adapter  Device settings not supported for Non_Tlv format */
    return OK;
}

STATUS NVRAM_GetWishList(_out_ NVRAM_WISH_LIST_ITEM *wish_list_item)
{
    /* As wish list is not supported for Non_Tlv format */
    return ERROR;
}

STATUS NVRAM_PutWishList(_in_ NVRAM_WISH_LIST_ITEM *wish_list_item)
{
    /* As wish list is not supported for Non_Tlv format */
    return ERROR;
}

STATUS NVRAM_GetWishListItem(_out_ NVRAM_WISH_LIST_ITEM* wish_list_item, _in_ USHORT nv_idx)
{
    /* As wish list is not supported for Non_Tlv format */
    return ERROR;
}

STATUS NVRAM_PutWishListItem(_in_ NVRAM_WISH_LIST_ITEM* wish_list_item, _in_ USHORT nv_idx)
{
    /* As wish list is not supported for Non_Tlv format */
    return ERROR;
}

STATUS NVRAM_GetEPGPrefLang(_out_ NVRAM_EPG_PREF_LANG_SETTINGS *epg_pref_lang_settings)
{
    /* As epg pref lang is not supported for Non_Tlv format */
    return ERROR;
}

STATUS NVRAM_PuttEPGPrefLang(_in_ NVRAM_EPG_PREF_LANG_SETTINGS *epg_pref_lang_settings)
{
    /* As epg pref lang is not supported for Non_Tlv format */
    return ERROR;
}

/*  Gets the system settings data. */
STATUS NVRAM_GetSystemSettings(_out_ NVRAM_SYSTEM_SETTINGS *nvram_system_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_SYSTEM_SETTINGS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE, "NVRAM_GetSystemSettings()","Entry"));

    status = NvramActionDo(data, NV_SYSTEM_SETTINGS, BASE_INDEX, NV_GET);

    if (OK == status)
    {
       NvUtil_BufferToSystemSettings(data, nvram_system_settings);
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE, "NVRAM_GetSystemSettings :",
        "status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE, "NVRAM_GetSystemSettings()","Exit"));

    return status;
}

/*  Writes the system settings data */
STATUS NVRAM_PutSystemSettings(_in_ NVRAM_SYSTEM_SETTINGS *nvram_system_settings)
{
    STATUS status = ERROR;
    BYTE data[NVRAM_SYSTEM_SETTINGS_SZ] = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE, "NVRAM_PutSystemSettings()","Entry"));

    NvUtil_SystemSettingsToBuffer(data, nvram_system_settings);
    status = NvramActionDo(data, NV_SYSTEM_SETTINGS, BASE_INDEX, NV_PUT);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE, "NVRAM_PutSystemSettings :", "status [%d] ", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE, "NVRAM_PutSystemSettings()","Exit"));

    return status;
}

STATUS NVRAM_GetLNBConnectionConfig(_out_ NVRAM_LNB_CONNECTION_CONFIG *conn_config)
{
    /* As LNB Connection Config is not supported for Non_Tlv format */
    return ERROR;
}

STATUS NVRAM_PutLNBConnectionConfig(_in_ NVRAM_LNB_CONNECTION_CONFIG *conn_config)
{
    /* As LNB Connection Config is not supported for Non_Tlv format */
    return ERROR;
}


#ifdef EPGE_DEBUG_NVRAM

/* Prints the nvram itemid, size, length, cummulative size for the given
descriptor. Used only for debugging purpose */
STATUS NVRAM_PrintNVRAMDescriptors(_in_ NVRAM_ITEM_DESCR *nvram_descriptors)
{
    STATUS status = ERROR;
    int i, size =0;

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_PrintNVRAMDescriptors()","Entry"));

    if ( nvram_descriptors != NULL )
    {
        for ( i=0; nvram_descriptors[i].id != NV_LAST_ITEM_ID; i++ )
        {
            size += nvram_descriptors[i].num_elements * nvram_descriptors[i].size;

            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PrintNVRAMDescriptors"," NvramDesc id=[%d] num=[%d] size=[%d] tsize=[%d] cumsize=[%u]",
                nvram_descriptors[i].id,
                nvram_descriptors[i].num_elements,
                nvram_descriptors[i].size,
                nvram_descriptors[i].num_elements * nvram_descriptors[i].size,
                size));
        }
        status = OK;
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PrintNVRAMDescriptors"," NvramDesc total size=[%u]", size));
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_PrintNVRAMDescriptors() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_PrintNVRAMDescriptors()","Exit"));
    return status;
}


/* Prints the nvram data for given size. Used only for debugging purpose */
STATUS NVRAM_DoNVRAMDump(USHORT size)
{
    STATUS status = ERROR;
    char * ptr = NULL;
    char * tempptr = NULL;
    int i;

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_DoNVRAMDump()","Entry"));

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_DoNVRAMDump"," size=[%d]", size));

    ptr = (char*) APIMalloc(size);

    if ( ptr != NULL )
    {
        status = APIReadNVRAM (EPG_AREA_NVRAM,0, size,(void*) ptr);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_DoNVRAMDump"," APIReadNVRAM status=[%d]", status));

        tempptr = ptr;
        for ( i=0; i<size; i++)
        {
            APPENGINE_DebugMessage("0x%x",(0xFF & *tempptr));
            tempptr++;
        }
        APIFree((void*)ptr);
        status = OK;
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_DoNVRAMDump() Malloc failed","size=[%d]",size));
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"\nNVRAM_DoNVRAMDump"," status=[%d]", status));
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_DoNVRAMDump()","Exit"));
    return status;
}
#endif /* EPGE_DEBUG_NVRAM */

STATUS NVRAM_GetDescriptorByItemID(_in_ NVRAM_ITEM_ID item_id, _out_ NVRAM_ITEM_DESCR *nvram_descriptor)
{
    STATUS status       = ERROR;
    USHORT nvram_index  = 0;
    USHORT tot_elements     = 0;

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"NVRAM_GetDescriptorByItemID()","Entry"));

    if(NULL != nvram_descriptor)
    {
        tot_elements = NELEMENTS(f_nvram_description);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetDescriptorByItemID"," tot_elements=[%d]", tot_elements));

        for(nvram_index = 0; nvram_index < tot_elements; ++nvram_index)
        {
            if(item_id == f_nvram_description[nvram_index].id)
            {
                *nvram_descriptor = f_nvram_description[nvram_index];
                status = OK;
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetDescriptorByItemID"," Discriptor found at index[%d]", nvram_index));
                break;
            }
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NVRAM_GetDescriptorByItemID() <Invalid Parameters>"," "));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"NVRAM_GetDescriptorByItemID()","Exit"));
    return status;
}

STATUS NVRAM_GetSecondaryPinControlNvIndex(_in_ PIN_CONTROL_ITEM_ID pin_item_id,
                                           _out_ USHORT *nv_index)
{
    STATUS status = ERROR;
    USHORT no_of_item_ids = 0;
    USHORT counter = 0;
    PIN_CONTROL_ITEM_ID *item_id = NULL;
    NVRAM_ITEM_DESCR nvram_descriptor = {0};

    if (NULL == nv_index)
        return ERROR;

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetSecondaryPinControlNvIndex ","pin_id[%d]",pin_item_id));

    CLIENT_GetSecondaryPinControlItemOrder(&no_of_item_ids, (void**)&item_id);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetSecondaryPinControlNvIndex ","<client_info> Num[%d]",
        no_of_item_ids));

    for(counter = 0; counter < no_of_item_ids; ++counter)
    {
        if(item_id[counter] == pin_item_id)
        {
            break;
        }
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetSecondaryPinControlNvIndex ","NvIndex[%d]",
        counter));
    if (counter < no_of_item_ids)
    {
        status = NVRAM_GetDescriptorByItemID(NV_SECONDARY_PIN_CONTROL,
            &nvram_descriptor);

        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetSecondaryPinControlNvIndex"," Desc_info: id[%d]size[%d]num[%d] ",
            nvram_descriptor.id,
            nvram_descriptor.size,
            nvram_descriptor.num_elements));

        if (counter < nvram_descriptor.num_elements)
        {
            *nv_index = counter;
            status = OK;
        }
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetSecondaryPinControlNvIndex"," @ return status[%d]",
        status));

    return status;
}
/* Stub to avoid compilation error. This implementation is available for TLV only */
STATUS NVRAM_GetCorruptionInfo(_out_ NVRAM_CORRUPTION_INFO *corruption_info)
{
    return ERROR;
}

STATUS NVRAM_GetCustomOSDSettings(_out_ NVRAM_CUSTOM_OSD_SETTINGS *osd_settings)
{
    return ERROR;
}

STATUS NVRAM_PutCustomOSDSettings(_in_ NVRAM_CUSTOM_OSD_SETTINGS *osd_settings)
{
    return ERROR;
}

STATUS NVRAM_GetPlaybackControlSettings(_out_ NVRAM_PLAYBACK_CONTROL_SETTINGS *playback_control_settings)
{
    return ERROR;
}

STATUS NVRAM_PutPlaybackControlSettings(_in_ NVRAM_PLAYBACK_CONTROL_SETTINGS *playback_control_settings)
{
    return ERROR;
}

STATUS NVRAM_GetAppMenuBlockConfig(_out_ NVRAM_APP_MENU_BLOCK_CONFIG *block_config)
{
    return ERROR;
}

STATUS NVRAM_PutAppMenuBlockConfig(_in_ NVRAM_APP_MENU_BLOCK_CONFIG *block_config)
{
    return ERROR;
}

#ifdef FEATURE_EPG_ADS
STATUS NVRAM_GetEpgAdsConfig(_out_ NVRAM_EPG_ADS_CONFIG *epg_ads_config)
{
    return ERROR;
}

STATUS NVRAM_PutEpgAdsConfig(_in_ NVRAM_EPG_ADS_CONFIG *epg_ads_config)
{
    return ERROR;
}

STATUS NVRAM_GetBootupAdConfig(_out_ NVRAM_BOOTUP_AD_CONFIG *nv_bootup_ad_config)
{
	return ERROR;
}

STATUS NVRAM_PutBootupAdConfig(_in_ NVRAM_BOOTUP_AD_CONFIG *nv_bootup_ad_config)
{
	return ERROR;
}
#endif

STATUS NVRAM_GetCustomService(_in_ UBYTE indx, _out_ NVRAM_CUSTOM_SERVICE *nv_custom_serv)
{
    return ERROR;
}

STATUS NVRAM_PutCustomService(_in_ UBYTE indx, _in_ NVRAM_CUSTOM_SERVICE *nv_custom_serv)
{
    return ERROR;
}

STATUS NVRAM_GetCustomServiceList(_out_ NVRAM_CUSTOM_SERVICE *nv_custom_serv)
{
    return ERROR;
}

STATUS NVRAM_PutCustomServiceList(_in_ NVRAM_CUSTOM_SERVICE *nv_custom_serv)
{
    return ERROR;
}

STATUS NVRAM_GetBoxPurchaseMode(_out_ NVRAM_BOX_PURCHASE_MODE *nv_box_mode)
{
    return ERROR;
}

STATUS NVRAM_PutBoxPurchaseMode(_in_ NVRAM_BOX_PURCHASE_MODE *nv_box_mode)
{
    return ERROR;
}

#ifdef FEATURE_SKIPPED_SERVICE
STATUS NVRAM_PutSkippedChannel(_in_ const NVRAM_SKIPPED_CHANNEL *skipped_channel,
    _in_ USHORT nv_index)
{
	return ERROR;
}

STATUS NVRAM_GetSkippedChannel(_out_ NVRAM_SKIPPED_CHANNEL* skipped_channel,
    _in_ USHORT nv_index)
{
	return ERROR;
}

STATUS NVRAM_GetSkippedChannelList(_out_ NVRAM_SKIPPED_CHANNEL* skipped_channel_list)
{
	return ERROR;
}

STATUS NVRAM_PutSkippedChannelList(_in_ const NVRAM_SKIPPED_CHANNEL* skipped_channel_list)
{
	return ERROR;
}
#endif /* FEATURE_SKIPPED_SERVICE */

#ifdef ERROR_PERSIST_MEDIUM_NVRAM
STATUS NVRAM_GetCriticalError(_out_ NVRAM_CRITICAL_ERROR *nvram_critical_error, _in_ USHORT slot_index)
{
    return ERROR;
}

STATUS NVRAM_PutCriticalError(_in_ NVRAM_CRITICAL_ERROR *nvram_critical_error, _in_ USHORT slot_index)
{
    return ERROR;
}
#endif /*ERROR_PERSIST_MEDIUM_NVRAM*/

#if defined (FEATURE_MEDIA_GATEWAY_CLIENT) || defined (FEATURE_MRDVR_SRS_CLIENT)
STATUS NVRAM_GetMediaServerSettings(_out_ NVRAM_MEDIASERVER_SETTINGS* nvram_mediaserver_settings)

{

		return ERROR;

}

STATUS NVRAM_PutMediaServerSettings(_in_ NVRAM_MEDIASERVER_SETTINGS* nvram_mediaserver_settings)

{

		return ERROR;

}
#endif

#if (defined (FEATURE_ENABLE_GROUP_HISTORY) || defined (FEATURE_ENABLE_SUBSCRIPTION_HISTORY))
STATUS NVRAM_GetUnifiedContentIdentifier(_out_ NVRAM_UNIFIED_CONTENT_IDENTIFIER *nv_content_id,
    _in_ USHORT slot_index)
{
    return ERROR;
}

STATUS NVRAM_PutUnifiedContentIdentifier(_in_ NVRAM_UNIFIED_CONTENT_IDENTIFIER *nvram_unified_content_id,
    _in_ USHORT slot_index)
{
    return ERROR;
}
#endif

STATUS NVRAM_GetSDOSDSafeArea(_out_ NVRAM_SD_OSD_SAFE_AREA *sd_osd_area)
{
    return ERROR;
}

STATUS NVRAM_PutSDOSDSafeArea(_in_ NVRAM_SD_OSD_SAFE_AREA *sd_osd_area)
{
    return ERROR;
}

STATUS NVRAM_GetStartUpServiceEx(_out_ NVRAM_STARTUP_SERVICE_EX *startup_service_ex)
{
    return ERROR;
}

STATUS NVRAM_PutStartUpServiceEx(_in_ NVRAM_STARTUP_SERVICE_EX *startup_service_ex)
{
    return ERROR;
}

STATUS NVRAM_GetDynamicFontDownloadCfg(_out_ NVRAM_DYNAMIC_FONT_DOWNLOAD_CONFIG *font_download_config)
{
    return ERROR;
}

STATUS NVRAM_PutDynamicFontDownloadCfg(_in_ NVRAM_DYNAMIC_FONT_DOWNLOAD_CONFIG *font_download_config)
{
    return ERROR;
}

STATUS NVRAM_GetWishListEx(_out_ NVRAM_WISH_LIST_EX_ITEM *wish_list_item)
{
    /* As wish list ext is not supported for Non_Tlv format */
    return ERROR;
}

STATUS NVRAM_PutWishListEx(_in_ NVRAM_WISH_LIST_EX_ITEM *wish_list_item)
{
    /* As wish list ext is not supported for Non_Tlv format */
    return ERROR;
}

STATUS NVRAM_GetWishListExItem(_out_ NVRAM_WISH_LIST_EX_ITEM* wish_list_item, _in_ USHORT nv_idx)
{
    /* As wish list ext is not supported for Non_Tlv format */
    return ERROR;
}

STATUS NVRAM_PutWishListExItem(_in_ NVRAM_WISH_LIST_EX_ITEM* wish_list_item, _in_ USHORT nv_idx)
{
    /* As wish list ext is not supported for Non_Tlv format */
    return ERROR;
}

STATUS NVRAM_GetStartUpServiceRef(_out_ NVRAM_STARTUP_SERVICE_REF *default_service_settings)
{
    /* As default service is not supported for Non_Tlv format */
    return ERROR;
}
STATUS NVRAM_PutStartUpServiceRef(_in_ NVRAM_STARTUP_SERVICE_REF *default_service_settings)
{
    /* As default service is not supported for Non_Tlv format */
    return ERROR;
}

STATUS NVRAM_GetStartUpServRefEnableStatus(_out_ NVRAM_STARTUP_SERVICE_ENABLE_STATUS *startup_serv_status)
{
    /* As startup serv triplet storage is not supported for Non_Tlv format */
    return ERROR;
}

STATUS NVRAM_PutStartUpServRefEnableStatus(_in_ NVRAM_STARTUP_SERVICE_ENABLE_STATUS *startup_serv_status)
{
    /* As startup serv triplet storages is not supported for Non_Tlv format */
    return ERROR;
}

STATUS NVRAM_GetPrimeTimeSettings(_out_ NVRAM_PRIMETIME_SETTINGS *nv_primetime_settings)
{
    /* As Prime Time Feature Settings storage is not supported for Non_TLV format */
    return ERROR;
}

STATUS NVRAM_PutPrimeTimeSettings(_in_ NVRAM_PRIMETIME_SETTINGS *nv_primetime_settings)
{
    /* As Prime Time Feature Settings storage is not supported for Non_TLV format */
    return ERROR;
}

STATUS NVRAM_GetPIPSettings(_out_ NVRAM_PIP_SETTINGS *nv_pip_settings)
{
    /* As Pip Settings storage is not supported for Non_TLV format */
    return ERROR;
}

STATUS NVRAM_PutPIPSettings(_in_ NVRAM_PIP_SETTINGS *nv_pip_settings)
{
    /* As  Pip Settings storage is not supported for Non_TLV format */
    return ERROR;
}


/* Intialise the rest of data with default data after Array size is increased.
Include cases for nvram_id depending on new structure insertion and default
values from Client.h and fill in local cache if necessary */
STATUS NVRAM_InitializeDefaultValuesInBuffer( _in_ USHORT itemID, _in_ USHORT client_index,
                                             _in_out_ UBYTE* newbuffer, _in_out_ ULONG *offset )
{
    STATUS                      status                  = OK;
    USHORT                      channel_no              = ILLEGAL_CHANNEL_NUMBER;
    UBYTE                       user_id                 = ILLEGAL_USER_ID;
    USHORT                      l_offset                                        = 0;
    UBYTE                       checksum                = 0;
    STORAGE_LNB_CONFIG_INFO     lnb_config             = {0};
    NVRAM_NETWORK_INFO            nv_network_info        = {0};
    NVRAM_IPCONFIG_CONTROL      ip_config_control      = {0};
    NVRAM_PPCCONFIG_PARAMS      ppc_config_control     = {0};
    NVRAM_USER                   user                   = {0};
    SATCR_CONFIG                satcr_config            = {{0}};
    NVRAM_REGION_INFO region_info = {0, INVALID_REGION_ID, {{0}}};

    NVRAM_OTHER_NETWORK_SERVICE_INFO    nvram_other_nit_ser_info    = {0,0,{0},{0},0};
#ifdef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
    NVRAM_BOOKED_PROGRAM                nvram_booked_program        = {0,0,{0},{0},0,{0},0};
#endif
    NVRAM_CURRENCY_FORMAT               nvram_currency_format       = {0};

    NVRAM_GIRGIT_EMM                    nvram_girgit_emm                = {0};
#if ((defined FEATURE_GIRGIT_1_0) && (defined FEATURE_DU_TARGETING))
    NVRAM_DU_CFG                        nvram_du_cfg                = {0};
    NVRAM_DU_DIAGNOSTICS                nvram_du_diagnostics        = {0};
#endif
    NVRAM_BOOKED_PROGRAM_HISTORY        nvram_booked_pgr_history    = {0};
    NVRAM_BISS_CONFIG                   nvram_biss_config          = {0};

#ifdef FEATURE_REMOTE_BOOKING
    NVRAM_REMOTE_BOOK_CONFIG            nvram_remote_book_config    = {0};
#endif /*FEATURE_REMOTE_BOOKING*/
    NVRAM_HOME_TS_REF                  nvram_home_ts_ref           = {0};

    NVRAM_CARD_SLOT_PPVDATA             nvram_card_slot_data        = {0,0,0,0,0,0};
    NVRAM_BOX_INFO                      nvram_box_info              = {0};
    STORAGE_NVRAM_PIN_CONTROL           nvram_parental_config      = {0};
    NVRAM_THEME_INFO                    nvram_theme_info            = {0};
#ifdef FEATURE_PLUGGABLE_DEVICE
    NVRAM_STORAGE_DEVICE                nvram_storage_device        = {0,0,0};
#endif /* FEATURE_PLUGGABLE_DEVICE */
    NVRAM_SCREENSAVER_SETTINGS          nvram_scr_saver_settings    = {0};
#ifdef FEATURE_PLUGGABLE_DEVICE
    NVRAM_STORAGE_DEVICE_CONTROL        nvram_storage_device_control = {0,0,{0,0}};
#endif /* FEATURE_PLUGGABLE_DEVICE */
    NVRAM_FRONT_END_TYPE                nvram_front_end_type        = {0};
#ifdef FEATURE_PASSIVE_STANDBY
    NVRAM_PSB_SETTINGS                  psb_settings = {0};
#endif /* FEATURE_PASSIVE_STANDBY */
    NVRAM_PASSPHRASE                   nvram_passphrase            = {0};
#ifdef FEATURE_AUTO_FAVOURITES
    SERVICE_REF                         nvram_auto_fav_supp_svc = {0};
    UBYTE                               auto_fav_supp_genre = 0;
#endif /* FEATURE_AUTO_FAVOURITES */
#if defined(FEATURE_SELECT_NETWORK_INTERFACE)  || defined(FEATURE_NW_USER_PREF_WITHOUT_REBOOT)
    NVRAM_RETURNPATH_CONFIG nvram_rpath_config = {0};
#endif /* FEATURE_SELECT_NETWORK_INTERFACE || FEATURE_NW_USER_PREF_WITHOUT_REBOOT*/
#ifdef FEATURE_AUTO_STANDBY
    NVRAM_AUTO_STANDBY_SETTINGS     nvram_auto_standby_settings = {0};
#endif /* FEATURE_AUTO_STANDBY */
    NVRAM_USER_PROFILE user_profile = {0};
    NVRAM_MEDIA_CONTROL media_control = {0};
    NVRAM_EPG_SERVICE_LIST_INFO service_list_info = {0};
    NVRAM_STARTUP_SERVICE startup_service = {0};

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_InitializeDefaultValuesInBuffer"," ItemID=[%d] client_index=[%d] "
        "newbuf=[%x] offset=[%d] ", itemID, client_index, newbuffer, *offset));

    if (!newbuffer || !offset)
    {
        return status;
    }

    l_offset = (USHORT)(*offset);

    /* include cases for nvram_id depending on new structure insertion and
    default values from Client.h and fill in local cache if necessary */
    switch (itemID)
    {
    case NV_FAVORITE_CHANNEL:
        NVRAM_COPY (newbuffer+*offset, &channel_no,*offset, NVRAM_SHORT);
        NVRAM_COPY (newbuffer+*offset, &user_id,*offset, NVRAM_BYTE);
        break;

    case NV_BLOCKED_CHANNEL:
        NVRAM_COPY ((newbuffer + *offset), &checksum, *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset), &channel_no,*offset, NVRAM_SHORT);
        break;

    case NV_USER:
        CLIENT_GetDefaultFavUserName(client_index, user.user_name);

        NVRAM_COPY ((newbuffer + *offset), &checksum, *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset),  user.user_name, *offset, (NVRAM_BYTE*EPGE_NV_MAX_USER_NAME));
        break;

    case NV_ENTRY_POINT:
        if(CLIENT_EntryPointType() != IP_DELIVERY_TAG)
        {
            InitializeEntryPointsToDefaults(client_index, newbuffer, offset);
        }
        break;

    case NV_LNB_CONFIG:
        lnb_config.status= CLIENT_getDefaultLnbConfig (&lnb_config.lnb_config);
        NVRAM_COPY ((newbuffer + *offset), &checksum, *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset), &(lnb_config.lnb_config.lo1), *offset, NVRAM_SHORT);
        NVRAM_COPY ((newbuffer + *offset), &(lnb_config.lnb_config.lo2), *offset, NVRAM_SHORT);
        NVRAM_COPY ((newbuffer + *offset), &(lnb_config.lnb_config.sw_point), *offset, NVRAM_SHORT);
        NVRAM_COPY ((newbuffer + *offset), &(lnb_config.lnb_config.invert), *offset, NVRAM_LONG);
        NVRAM_COPY ((newbuffer + *offset), &(lnb_config.lnb_config.polarisation_mode), *offset, NVRAM_LONG);
        break;

    case NV_NETWORK_CONFIG:
        InitializeNetworkConfigToDefaults(client_index, newbuffer, offset);
        break;

    case NV_NETWORK_INFO:
        STORAGECONFIG_GetNetworkInfo(client_index, &nv_network_info);

        NVRAM_COPY ((newbuffer + *offset),      &checksum, *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset),      &client_index, *offset, NVRAM_SHORT);
        NVRAM_COPY ((newbuffer + *offset),      &(nv_network_info.network_id), *offset, NVRAM_SHORT);
        NVRAM_COPY ((newbuffer + *offset),      &(nv_network_info.diseqc_mode), *offset, NVRAM_LONG);
        break;

    case NV_OTHER_NETWORK_SERVICE_INFO:
        NVRAM_COPY ((newbuffer + *offset),     &checksum,          *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset),  &(nvram_other_nit_ser_info.network_info_index),             *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset),  &(nvram_other_nit_ser_info.desc.desc_frequency),            *offset, NVRAM_LONG);
        NVRAM_COPY ((newbuffer + *offset),  &(nvram_other_nit_ser_info.desc.desc_symbol_rate),          *offset, NVRAM_LONG);
        NVRAM_COPY ((newbuffer + *offset),  &(nvram_other_nit_ser_info.desc.desc_flags),                *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset),  &(nvram_other_nit_ser_info.serv_ref.service_id),            *offset, NVRAM_SHORT);
        NVRAM_COPY ((newbuffer + *offset),  &(nvram_other_nit_ser_info.serv_ref.transport_stream_id),   *offset, NVRAM_SHORT);
        NVRAM_COPY ((newbuffer + *offset),  &(nvram_other_nit_ser_info.serv_ref.original_network_id),   *offset, NVRAM_SHORT);
        NVRAM_COPY ((newbuffer + *offset),  &(nvram_other_nit_ser_info.serv_type),                      *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset),  &(nvram_other_nit_ser_info.serv_name),                      *offset, (NVRAM_BYTE*EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME));
        NVRAM_COPY ((newbuffer + *offset),  &(nvram_other_nit_ser_info.free_ca_mode),                   *offset, NVRAM_BYTE);
        break;

    case NV_IPCONFIG_CONTROL:
        STORAGECONFIG_GetNvramIPConfigControl(&ip_config_control,client_index);

        NVRAM_COPY ((newbuffer + *offset),  &checksum,                       *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset),  &(ip_config_control.source),     *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset),  &(ip_config_control.version),    *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset),   (ip_config_control.ip_address), *offset, NVRAM_BYTE * MAX_IP_ADDR_LEN);
        NVRAM_COPY ((newbuffer + *offset),   (ip_config_control.subnet),     *offset, NVRAM_BYTE * MAX_IP_ADDR_LEN);
        NVRAM_COPY ((newbuffer + *offset),   (ip_config_control.gateway),    *offset, NVRAM_BYTE * MAX_IP_ADDR_LEN);
        NVRAM_COPY ((newbuffer + *offset),   (ip_config_control.pri_dns),    *offset, NVRAM_BYTE * MAX_IP_ADDR_LEN);
        NVRAM_COPY ((newbuffer + *offset),   (ip_config_control.sec_dns),    *offset, NVRAM_BYTE * MAX_IP_ADDR_LEN);
        break;

#ifdef FEATURE_AUTO_STANDBY
    case NV_AUTO_STANDBY_SETTINGS:
        STORAGECONFIG_GetAutoStandbySettings(&nvram_auto_standby_settings,E_NV_ALL_FIELD_MASK);
        NVRAM_COPY ((newbuffer+*offset), &checksum, *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer+*offset),  &(nvram_auto_standby_settings.auto_standby_mode),  *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer+*offset),  &(nvram_auto_standby_settings.operating_period_start_time),  *offset, NVRAM_SHORT);
        NVRAM_COPY ((newbuffer+*offset),  &(nvram_auto_standby_settings.operating_period_end_time),  *offset, NVRAM_SHORT);
        NVRAM_COPY ((newbuffer+*offset),  &(nvram_auto_standby_settings.auto_standby_inactivity_period),  *offset, NVRAM_SHORT);
        NVRAM_COPY ((newbuffer+*offset),  &(nvram_auto_standby_settings.auto_standby_warning_period),  *offset, NVRAM_BYTE);
        status = OK;
        break;
#endif /* FEATURE_AUTO_STANDBY */

    case NV_PPCCONFIG_PARAMS:
        STORAGECONFIG_GetNvramPPCConfigControl(&ppc_config_control);

        NVRAM_COPY ((newbuffer + *offset), &checksum, *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset), &(ppc_config_control.ppc_target_set), *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset), &(ppc_config_control.ppc_params[NVRAM_PPC_TARGET_SET1].min_resident_duration), *offset, PPC_DURATION);
        NVRAM_COPY ((newbuffer + *offset), &(ppc_config_control.ppc_params[NVRAM_PPC_TARGET_SET1].min_future_duration),   *offset, PPC_DURATION);
        NVRAM_COPY ((newbuffer + *offset), &(ppc_config_control.ppc_params[NVRAM_PPC_TARGET_SET1].min_download_duration), *offset, PPC_DURATION);
        NVRAM_COPY ((newbuffer + *offset), &(ppc_config_control.ppc_params[NVRAM_PPC_TARGET_SET2].min_resident_duration), *offset, PPC_DURATION);
        NVRAM_COPY ((newbuffer + *offset), &(ppc_config_control.ppc_params[NVRAM_PPC_TARGET_SET2].min_future_duration),   *offset, PPC_DURATION);
        NVRAM_COPY ((newbuffer + *offset), &(ppc_config_control.ppc_params[NVRAM_PPC_TARGET_SET2].min_download_duration), *offset, PPC_DURATION);
        break;

    case NV_CARD_SLOT_PPVDATA:
        NVRAM_COPY ((newbuffer + *offset),  &(checksum),                            *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer+*offset),    &(nvram_card_slot_data.purchase_date),  *offset, NVRAM_LONG);
        NVRAM_COPY ((newbuffer+*offset),    &(nvram_card_slot_data.expiration_date),*offset, NVRAM_LONG);
        NVRAM_COPY ((newbuffer+*offset),    &(nvram_card_slot_data.viewed_flag),    *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer+*offset),    &(nvram_card_slot_data.reported_flag),  *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer+*offset),    &(nvram_card_slot_data.card_slot_ref),  *offset, NVRAM_BYTE);
        break;

        /*********For Zapper PRojects only**************/
#ifdef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
    case NV_BOOKED_PROGRAM:
        NVRAM_COPY ((newbuffer + *offset), &checksum,           *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset), &(nvram_booked_program.booking_status),                  *offset, NVRAM_SHORT);
        NVRAM_COPY ((newbuffer + *offset), &(nvram_booked_program.event_ref.event_id),              *offset, NVRAM_SHORT);
        NVRAM_COPY ((newbuffer + *offset), &(nvram_booked_program.event_ref.service_id),            *offset, NVRAM_SHORT);
        NVRAM_COPY ((newbuffer + *offset), &(nvram_booked_program.event_ref.transport_stream_id),   *offset, NVRAM_SHORT);
        NVRAM_COPY ((newbuffer + *offset), &(nvram_booked_program.event_ref.original_network_id),   *offset, NVRAM_SHORT);

        NVRAM_COPY ((newbuffer + *offset),  &(nvram_booked_program.extra_data),     *offset, (NVRAM_BYTE*EPGE_NV_MAX_EXTRA_DATA_NVRAM_BOOKED_PROGRAM));
        NVRAM_COPY ((newbuffer + *offset),  &(nvram_booked_program.pseudo_ch),      *offset, NVRAM_SHORT);
        NVRAM_COPY ((newbuffer + *offset),  &(nvram_booked_program.event_name),     *offset, (NVRAM_BYTE*EPGE_NV_MAX_EVENT_NAME_SIZE));
        NVRAM_COPY ((newbuffer + *offset), &(nvram_booked_program.content),         *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset), &(nvram_booked_program.rating),          *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset), &(nvram_booked_program.booking_flags),   *offset, NVRAM_SHORT);
        NVRAM_COPY ((newbuffer + *offset), &(nvram_booked_program.start_date),      *offset, NVRAM_SHORT);
        NVRAM_COPY ((newbuffer + *offset), &(nvram_booked_program.start_time),      *offset, NVRAM_LONG);
        NVRAM_COPY ((newbuffer + *offset), &(nvram_booked_program.duration),        *offset, NVRAM_SHORT);
        NVRAM_COPY ((newbuffer + *offset), &(nvram_booked_program.ppv_slot),        *offset, NVRAM_BYTE);

        NVRAM_COPY ((newbuffer + *offset), &(nvram_booked_program.currency_format_num),*offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset), &(nvram_booked_program.price_value),        *offset, NVRAM_LONG);
        NVRAM_COPY ((newbuffer + *offset), &(nvram_booked_program.prog_handle),        *offset, NVRAM_SHORT);
        NVRAM_COPY ((newbuffer + *offset), &(nvram_booked_program.commited),           *offset, NVRAM_BYTE);
        break;
#endif

    case NV_CURRENCY_FORMAT:
        NVRAM_COPY ((newbuffer + *offset), &checksum,                               *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset),&(nvram_currency_format.decimal_places),  *offset, NVRAM_BYTE);
        NVRAM_COPY( (newbuffer + *offset),&(nvram_currency_format.thousands_char),  *offset, NVRAM_BYTE);
        NVRAM_COPY( (newbuffer + *offset),&(nvram_currency_format.decimal_char),    *offset, NVRAM_BYTE);
        NVRAM_COPY( (newbuffer + *offset),&(nvram_currency_format.pre_symbol),      *offset, (NVRAM_BYTE*NVRAM_MAX_SYMBOL_CHARS));
        NVRAM_COPY( (newbuffer + *offset),&(nvram_currency_format.post_symbol),     *offset, (NVRAM_BYTE*NVRAM_MAX_SYMBOL_CHARS));
        break;

    case NV_LNB_CONFIGEX:
        break;

    case NV_GIRGIT_EMM_CFG:
        NVRAM_COPY((newbuffer + *offset),   &checksum,                                            *offset, NVRAM_BYTE);
        NVRAM_COPY((newbuffer + *offset),   &(nvram_girgit_emm.applied_update_version),               *offset, NVRAM_LONG);
        NVRAM_COPY((newbuffer + *offset),   &(nvram_girgit_emm.pending_update_version),               *offset, NVRAM_LONG);
        NVRAM_COPY((newbuffer + *offset),   &(nvram_girgit_emm.emm_version),                         *offset, NVRAM_LONG);
        NVRAM_COPY((newbuffer + *offset),   &(nvram_girgit_emm.fail_count),                           *offset, NVRAM_BYTE);
        NVRAM_COPY((newbuffer + *offset),   &(nvram_girgit_emm.category),                          *offset, NVRAM_BYTE);
        NVRAM_COPY((newbuffer + *offset),   &(nvram_girgit_emm.emm.girgit_action),                    *offset, NVRAM_BYTE);
        NVRAM_COPY((newbuffer + *offset),   &(nvram_girgit_emm.emm.update_mode),                      *offset, NVRAM_BYTE);
        NVRAM_COPY((newbuffer + *offset),   &(nvram_girgit_emm.emm.cfg_version),                      *offset, NVRAM_LONG);
        NVRAM_COPY((newbuffer + *offset),   &(nvram_girgit_emm.emm.project_info.project_type),        *offset, NVRAM_BYTE);
        NVRAM_COPY((newbuffer + *offset),   &(nvram_girgit_emm.emm.project_info.project_id),      *offset, NVRAM_LONG);
        NVRAM_COPY((newbuffer + *offset),   &(nvram_girgit_emm.emm.project_info.project_ver),     *offset, NVRAM_LONG);
        NVRAM_COPY((newbuffer + *offset),   &(nvram_girgit_emm.emm.project_info.theme_id),            *offset, NVRAM_LONG);
        NVRAM_COPY((newbuffer + *offset),   &(nvram_girgit_emm.emm.project_info.resolution_modified), *offset, NVRAM_SHORT);
        NVRAM_COPY((newbuffer + *offset),   &(nvram_girgit_emm.emm.project_info.start_date),          *offset, NVRAM_LONG);
        NVRAM_COPY((newbuffer + *offset),   &(nvram_girgit_emm.emm.project_info.end_date),            *offset, NVRAM_LONG);
        NVRAM_COPY((newbuffer + *offset),   &(nvram_girgit_emm.emm.girgit_locator.locate_mode),       *offset, NVRAM_BYTE);
        NVRAM_COPY((newbuffer + *offset),   &(nvram_girgit_emm.emm.girgit_locator.tuning_params),     *offset, NVRAM_DU_CFG_REF_SZ);
        break;

#if ((defined FEATURE_GIRGIT_1_0) && (defined FEATURE_DU_TARGETING))
    case NV_DU_CFG:
        NVRAM_COPY ((newbuffer + *offset),  &checksum,                              *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer+*offset),    &(nvram_du_cfg.curr_cfg_ver),           *offset, NVRAM_LONG);
        NVRAM_COPY ((newbuffer+*offset),    &(nvram_du_cfg.new_cfg_ver),            *offset, NVRAM_LONG);
        NVRAM_COPY ((newbuffer+*offset),    &(nvram_du_cfg.cfg.cfg_ver),            *offset, NVRAM_LONG);
        NVRAM_COPY ((newbuffer+*offset),    &(nvram_du_cfg.cfg.girgit_action),      *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer+*offset),    &(nvram_du_cfg.cfg.update_mode),        *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer+*offset),    &(nvram_du_cfg.cfg.girgit_proj_id),     *offset, NVRAM_LONG);
        NVRAM_COPY ((newbuffer+*offset),    &(nvram_du_cfg.cfg.girgit_proj_ver),    *offset, NVRAM_LONG);
        NVRAM_COPY ((newbuffer+*offset),    &(nvram_du_cfg.cfg.start_date),         *offset, NVRAM_LONG);
        NVRAM_COPY ((newbuffer+*offset),    &(nvram_du_cfg.cfg.end_date),           *offset, NVRAM_LONG);
        NVRAM_COPY ((newbuffer+*offset),    &(nvram_du_cfg.cfg.tuning_mode),        *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer+*offset),    &(nvram_du_cfg.cfg.tuning_params),      *offset, NVRAM_DU_CFG_REF_SZ);
        NVRAM_COPY ((newbuffer+*offset),    &(nvram_du_cfg.reserved_for_girgit),    *offset, (NVRAM_BYTE*10));
        break;

    case NV_DU_DIAGNOSTICS:
        NVRAM_COPY ((newbuffer + *offset),  &checksum,      *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer+*offset), &(nvram_du_diagnostics.curr_cfg_ver),          *offset, NVRAM_LONG);
        NVRAM_COPY ((newbuffer+*offset), &(nvram_du_diagnostics.curr_girgit_action),    *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer+*offset), &(nvram_du_diagnostics.curr_update_mode),      *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer+*offset), &(nvram_du_diagnostics.curr_start_date),       *offset, NVRAM_LONG);
        NVRAM_COPY ((newbuffer+*offset), &(nvram_du_diagnostics.curr_end_date),         *offset, NVRAM_LONG);
        NVRAM_COPY ((newbuffer+*offset), &(nvram_du_diagnostics.curr_tuning_mode),      *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer+*offset), &(nvram_du_diagnostics.curr_tuning_params),    *offset, NVRAM_DU_CFG_REF_SZ);
        break;
#endif
    case NV_HOME_TS_REF:
        NVRAM_COPY ((newbuffer + *offset),  &checksum,      *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer+*offset), &(nvram_home_ts_ref.nw_id),    *offset, NVRAM_SHORT);
        NVRAM_COPY ((newbuffer+*offset), &(nvram_home_ts_ref.ts_id),    *offset, NVRAM_SHORT);
        break;

    case NV_PIN_CONTROL:
        /* Get the default PIN CONTROL from client */
        CLIENT_GetDefaultPinControl(&(nvram_parental_config.nvram_pin_control.num_tries_left),
        &(nvram_parental_config.nvram_pin_control.num_time_left));

        NVRAM_COPY ((newbuffer + *offset),  &checksum,      *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer+*offset), &(nvram_parental_config.nvram_pin_control.num_tries_left),   *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer+*offset), &(nvram_parental_config.nvram_pin_control.num_time_left),    *offset, NVRAM_BYTE);
        break;

    case NV_BOOKED_PROGRAM_HISTORY:
        NVRAM_COPY ((newbuffer + *offset),  &checksum,      *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer+*offset),    &(nvram_booked_pgr_history.event_name),             *offset, (NVRAM_BYTE*EPGE_NV_MAX_EVENT_NAME_SIZE));
        NVRAM_COPY ((newbuffer+*offset),    &(nvram_booked_pgr_history.price_value),            *offset, NVRAM_LONG);
        NVRAM_COPY ((newbuffer+*offset),    &(nvram_booked_pgr_history.currency_format_num),    *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer+*offset),    &(nvram_booked_pgr_history.content_type),           *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer+*offset),    &(nvram_booked_pgr_history.program_id),             *offset, NVRAM_LONG);
        NVRAM_COPY ((newbuffer+*offset),    &(nvram_booked_pgr_history.catalog_id),             *offset, NVRAM_SHORT);
        NVRAM_COPY ((newbuffer+*offset),    &(nvram_booked_pgr_history.ex_purchase_data),       *offset, (NVRAM_BYTE*EPGE_NV_EXTENDED_PURCHASE_BUFFER_SIZE));
        break;

    case NV_BISS_CONFIG:
        STORAGECONFIG_GetBissConfig(client_index, &nvram_biss_config);
        NVRAM_COPY((newbuffer + *offset),&(nvram_biss_config.service_id),             *offset, NVRAM_SHORT);
        NVRAM_COPY((newbuffer + *offset),&(nvram_biss_config.transport_stream_id),    *offset, NVRAM_SHORT);
        NVRAM_COPY((newbuffer + *offset),&(nvram_biss_config.original_network_id),    *offset, NVRAM_SHORT);
        NVRAM_COPY((newbuffer + *offset),&nvram_biss_config.biss_word, *offset, (NVRAM_BYTE * EPGE_NV_MAX_BISS_WORD_LENGTH));
        break;

#ifdef FEATURE_REMOTE_BOOKING
    case NV_REMOTE_BOOKING:
        NVRAM_COPY ((newbuffer+*offset),    &(nvram_remote_book_config.cmd_id),         *offset, NVRAM_LONG);
        NVRAM_COPY ((newbuffer+*offset),    &(nvram_remote_book_config.expiry_date),    *offset, NVRAM_SHORT);
        break;
#endif

    case NV_DOLBY_DIGITAL_SETTINGS:
        InitializeDolbyDigitalSettings(client_index, newbuffer, offset);
        break;

    case NV_AUDIO_CONTROL:
        InitializeAudioControl(client_index, newbuffer, offset);
        break;

    case NV_BOX_INFO:
        NVRAM_COPY ((newbuffer+*offset), &(nvram_box_info._inuse_and_checksum), *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer+*offset), (nvram_box_info.sw_version), *offset, (NVRAM_BYTE*EPGE_MAX_SW_VERSION_SIZE));
        NVRAM_COPY ((newbuffer+*offset), (nvram_box_info.previous_sw_version), *offset, (NVRAM_BYTE*EPGE_MAX_SW_VERSION_SIZE));
        NVRAM_COPY ((newbuffer+*offset), &(nvram_box_info.previous_format_version), *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer+*offset), &(nvram_box_info.previous_update_version), *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer+*offset), &(nvram_box_info.diagnostic), *offset, NVRAM_LONG);
        break;

#ifdef FEATURE_IP_SUPPORT
    case NV_OCT_SERVER_INFO:
        InitializeOctServerInfo(client_index,newbuffer,offset);
        break;
#endif

    case NV_THEME_INFO:
        NVRAM_COPY ((newbuffer + *offset), &checksum, *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset), &(nvram_theme_info.theme_id), *offset, NVRAM_LONG);
        NVRAM_COPY ((newbuffer + *offset), &(nvram_theme_info.reserved_for_girgit), *offset, (NVRAM_BYTE*3));
        break;

#ifdef FEATURE_PLUGGABLE_DEVICE
    case NV_STORAGE_DEVICE_INFO:
        if(CLIENT_IsStorageDeviceInfoEnabled() == TRUE)
        {
            NVRAM_COPY ((newbuffer+*offset), &(nvram_storage_device.vendor_id), *offset, NVRAM_LONG);
            NVRAM_COPY ((newbuffer+*offset), &(nvram_storage_device.product_id), *offset, NVRAM_LONG);
            NVRAM_COPY ((newbuffer+*offset), &(nvram_storage_device.time), *offset, NVRAM_LONG);
        }
        break;
#endif

    case NV_SCREENSAVER_SETTINGS:
        NVRAM_COPY ((newbuffer + *offset),  &checksum,      *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer+*offset), &(nvram_scr_saver_settings.is_enabled), *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer+*offset), &(nvram_scr_saver_settings.time_out), *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer+*offset), &(nvram_scr_saver_settings.screensaver_type), *offset, NVRAM_BYTE);
        break;

#ifdef FEATURE_PLUGGABLE_DEVICE
    case NV_STORAGE_DEVICE_CONTROL:
        NVRAM_COPY ((newbuffer + *offset),  &checksum,      *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer+*offset), &(nvram_storage_device_control.validation_mode), *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer+*offset), &(nvram_storage_device_control.reserved), *offset, (NVRAM_BYTE * 2));
        break;
#endif

    case NV_FRONT_END_TYPE:
        NVRAM_COPY ((newbuffer + *offset),  &checksum, *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer+*offset), &(nvram_front_end_type.front_end_type), *offset, (NVRAM_LONG));
        break;

#ifdef FEATURE_PASSIVE_STANDBY
    case NV_PSB_SETTINGS:
        NVRAM_COPY ((newbuffer + *offset), &checksum, *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset), &(psb_settings.psb_enabled), *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset), &(psb_settings.active_to_passive_stdby_dur), *offset, (NVRAM_LONG));
        NVRAM_COPY ((newbuffer + *offset), &(psb_settings.reserved_for_future_1), *offset, (NVRAM_LONG));
        NVRAM_COPY ((newbuffer + *offset), &(psb_settings.reserved_for_future_2), *offset, (NVRAM_LONG));
        NVRAM_COPY ((newbuffer + *offset), &(psb_settings.reserved_for_future_3), *offset, (NVRAM_LONG));
        break;
#endif

    case NV_NIT_PASSPHRASE:
    case NV_BAT_PASSPHRASE:
        NVRAM_COPY ((newbuffer + *offset), &checksum, *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset), (nvram_passphrase.passphrase),
            *offset, NVRAM_BYTE * EPGE_NV_MAX_MODIFIABLE_PASS_PHRASE_BYTES);
        break;

#ifdef FEATURE_AUTO_FAVOURITES
    case NV_AUTOFAV_SUPPRESSED_SVCS:
        NVRAM_COPY ((newbuffer+*offset), &(nvram_auto_fav_supp_svc.service_id),*offset, NVRAM_SHORT);
        NVRAM_COPY ((newbuffer+*offset), &(nvram_auto_fav_supp_svc.transport_stream_id),*offset, NVRAM_SHORT);
        NVRAM_COPY ((newbuffer+*offset), &(nvram_auto_fav_supp_svc.original_network_id),*offset, NVRAM_SHORT);
        break;

    case NV_AUTOFAV_SUPPRESSED_GENRES:
        NVRAM_COPY ((newbuffer+*offset), &auto_fav_supp_genre,*offset, NVRAM_BYTE);
        break;
#endif

#if defined(FEATURE_SELECT_NETWORK_INTERFACE)  || defined(FEATURE_NW_USER_PREF_WITHOUT_REBOOT)
    case NV_RETURNPATH_CONFIG:
        NVRAM_COPY ((newbuffer+*offset), &(nvram_rpath_config.device_type), *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer+*offset), &(nvram_rpath_config.port_index), *offset, NVRAM_SHORT);
        break;
#endif

    case NV_REGION_INFO:
        if (CLIENT_GetCountryCode(&(region_info.country_code)) == OK)
        {
            NVRAM_COPY ((newbuffer+*offset), &(region_info.region_id), *offset, NVRAM_BYTE);
            NVRAM_COPY ((newbuffer+*offset), region_info.country_code.country, *offset, NVRAM_BYTE * 3);
        }
        break;

    case NV_USER_PROFILE:
        if (CLIENT_IsUserProfileEnabled() == TRUE)
        {
            NVRAM_COPY ((newbuffer+*offset), &checksum, *offset, NVRAM_BYTE)
                NVRAM_COPY ((newbuffer+*offset), &user_profile.user_config,*offset,NVRAM_BYTE * EPGE_NV_MAX_PROFILE_CONFIG_BYTES);
        }
        break;

    case NV_STARTUP_SERVICE:
        startup_service.pseudo_channel_num = CLIENT_GetDefaultStartupService();
        NVRAM_COPY ((newbuffer+*offset), &(startup_service._inuse_and_checksum), *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer+*offset), &(startup_service.pseudo_channel_num), *offset, NVRAM_SHORT);
        break;

    case NV_MEDIA_CONTROL:
        if (EPGE_NV_NUM_MEDIA_CONTROL > 0)
        {
            media_control.slideshow_delay = CLIENT_GetDefaultSlideShowDelay();

            NVRAM_COPY ((newbuffer + *offset),  &checksum, *offset, NVRAM_BYTE);
            NVRAM_COPY ((newbuffer+*offset), &(media_control.slideshow_delay), *offset, (NVRAM_BYTE));
            NVRAM_COPY ((newbuffer+*offset), &(media_control.reserved_1), *offset, (NVRAM_SHORT));
            NVRAM_COPY ((newbuffer+*offset), &(media_control.reserved_2), *offset, (NVRAM_LONG));
        }
        break;

    case NV_EPG_SRV_LIST_INFO:
        STORAGECONFIG_GetNvramEPGServiceListInfo(&service_list_info);
        NVRAM_COPY ((newbuffer + *offset),  &checksum, *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer+*offset), &(service_list_info.sort_criteria), *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer+*offset), &(service_list_info.surf_mode), *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer+*offset), &(service_list_info.reserved), *offset, NVRAM_BYTE*3);
        break;

    case NV_SATCR_CONFIG:
        NVRAM_COPY ((newbuffer + *offset), &checksum, *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer+*offset),  &(satcr_config.tuner_id),   *offset, NVRAM_BYTE*MAX_USERBAND);
        NVRAM_COPY ((newbuffer+*offset),  &(satcr_config.userbandnumber), *offset, NVRAM_SHORT*MAX_USERBAND);
        NVRAM_COPY ((newbuffer+*offset),  &(satcr_config.frequency),  *offset, NVRAM_LONG*MAX_USERBAND);
        break;


#ifdef FEATURE_GLOBAL_SEARCH
    case NV_GLOBAL_SEARCH_HISTORY:
        if (CLIENT_IsSearchHistoryStoredInNVRAM()== TRUE)
        {
            InitializeGlobalSearchHistory(newbuffer, offset);
        }
        break;
#endif

#ifdef FEATURE_AUTO_FAVOURITES
    case NV_AUTOFAV_CONFIG:
        if (EPGE_NV_NUM_AUTO_FAV_CONFIG > 0)
        {
            NvUtil_InitializeAutoFavConfig(newbuffer, &l_offset);
            *offset = l_offset;
        }
        break;
#endif

    case NV_WIFI_INFORMATION:
        {
            NvUtil_InitializeWifiInformation(newbuffer, &l_offset);
            *offset = l_offset;
        }
        break;

    case NV_XTV_GENERAL_SETTINGS:
        InitXTVGeneralSetting(newbuffer, offset);
        break;

    case NV_SUBSCRIPTION_EXPIRATION_INFO:
        InitSEConfig(newbuffer, offset);
        break;

    case NV_SECONDARY_PIN_CONTROL:
        InitSecondaryPinControl(newbuffer, offset);
        break;

    case NV_PROFILE_SERVICE_LIST:
        InitProfileServiceList(newbuffer, offset);
        break;

    case NV_SYSTEM_SETTINGS:
        InitSystemSettings(newbuffer, offset);
        break;

    default:
        status = ERROR;
        break;
    }

    return status;
}


/****************************Static Functions *************************************/
/*
* This API will verify whether all the non-zero elements present in "f_nvram_description[]" should be available in
* client specific item order configuration.
*/
static STATUS VerifyNvramIDOrderConfig (USHORT no_of_item_ids, NVRAM_ITEM_ID *client_nvram_item_id)
{
    STATUS  status              = OK;
    USHORT  nvram_index         = 0;
    USHORT  tot_elements            = 0;
    USHORT  client_nvram_index  = 0;

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"VerifyNvramIDOrderConfig"," no_of_item_ids=[%d]",no_of_item_ids));

    if(NULL != client_nvram_item_id)
    {
        tot_elements = NELEMENTS(f_nvram_description);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"VerifyNvramIDOrderConfig"," tot_elements=[%d]",tot_elements));

        for(nvram_index = 0; ((nvram_index < tot_elements) && (status == OK)); ++nvram_index)
        {
            if(f_nvram_description[nvram_index].num_elements != 0)
            {
                for(client_nvram_index = 0; client_nvram_index < no_of_item_ids; ++client_nvram_index)
                {
                    if(client_nvram_item_id[client_nvram_index] == f_nvram_description[nvram_index].id)
                    {
                        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"VerifyNvramIDOrderConfig"," NVRAM ID matched"));
                        break;
                    }
                }
                /* some non-zero item elements missied in client order configuration*/
                if(client_nvram_index == no_of_item_ids)
                {
                    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"VerifyNvramIDOrderConfig"," <ERROR> some non-zero item "
                        "elements missied in client order configuration"));
                    status = ERROR;
                }
            }
        }
    }
    else
    {
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"VerifyNvramIDOrderConfig() <Invalid Parameters>"," "));
    }

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"VerifyNvramIDOrderConfig"," Return status=[%d]",status));
    return status;
}

/* Reads, Writes NVRAM data through the interface provided by core */
static STATUS NvramActionDo(const void *data, NVRAM_ITEM_ID id, USHORT nvram_index,
                            NVRAM_ACTION action)
{
    const NVRAM_ITEM_DESCR *descr;
    BOOLEAN                found = FALSE;
    STATUS                 status = OK;
    USHORT                 i;
    USHORT                 offset = 0;
    USHORT                 size = 0;
    UBYTE                  ch;
#ifdef ENABLE_NVM_DEBUG_PROFILE
    UBYTE nv_item_name[NVRAM_EPG_FIELD_NAME_MAX_CHAR] = {0};
#endif

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NvramActionDo"," <input params> id=[%d] nvram_index=[%d] action=[%d]",
        id, nvram_index, action));

    /* Find the desired item, if found then findout the offset with given index and the size of an item */
    for (found = FALSE, i = 0, descr = f_nvram_description;
        i < NELEMENTS (f_nvram_description);
        i++, descr++ )
    {
        if ((NVRAM_ITEM_ID)descr->id == id)
        {
            if (nvram_index >= descr->num_elements)
            {
                NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NvramActionDo() ...But not in array boundary"," "));
                status = NSTATUS_ERROR_INDEX;
            }
            else
            {
                offset += (USHORT)(nvram_index*descr->size);
                size = descr->size;
                found = TRUE;
            }
            break;
        }
        else
        {
            offset += (USHORT)(descr->size * descr->num_elements);
        }
    }

    /*  If item not found, return an error */
    if (!found)
    {
        status = NSTATUS_ERROR_BADID;
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NvramActionDo()","Id=[%d] not found ", id));
    }
    /* On valid Item perform Put/Get/Clear */
    else
    {

#ifdef ENABLE_NVM_DEBUG_PROFILE
        NvUtil_GetItemNameFromNonTLVItemId(id, nv_item_name);
#endif
        switch (action)
        {
        case NV_PUT:
            status = APIReadNVRAM (EPG_AREA_NVRAM,offset, 1, &ch);
            if (status == OK)
            {
                /* First set the inuse bit in NVRAM to 0 so that we can find out later
                if the write failed in the middle (e.g. power failure) */
                SET_INUSE (&ch, 0);
                status = APIWriteNVRAM (EPG_AREA_NVRAM,offset, 1, &ch);
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NvramActionDo"," APIWriteNVRAM status=[%d]", status));

                /*  Now write the data */
#ifdef ENABLE_NVM_DEBUG_PROFILE
                         status = APIWriteNVRAM_Debug(EPG_AREA_NVRAM,(USHORT)(offset+1),
                            (USHORT)(size-1), (void *)(((BYTE *)data)+1), nv_item_name);
#else
                status = APIWriteNVRAM (EPG_AREA_NVRAM,(USHORT)(offset+1),
                    (USHORT)(size-1), (void *)(((BYTE *)data)+1));
#endif
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NvramActionDo"," APIWriteNVRAM status=[%d]", status));

                if (status == OK)
                {
                    /*  Now, rewrite the inuse and checksum byte */
                    SET_INUSE    (&ch, 1);
                    SET_CHECKSUM (&ch, CheckSum (data, size));
                    status = APIWriteNVRAM (EPG_AREA_NVRAM,offset, 1, &ch);
                    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NvramActionDo"," APIWriteNVRAM status=[%d]", status));

                }
                else
                {
                    NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NvramActionDo: NV_PUT:Error writing NVRAM"," "));
                }

            }
            else
            {
                NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NvramActionDo() NV_PUT: Failed NVRAM reading"," "));
            }
            break;  /* NV_PUT */

        case NV_GET:
#ifdef ENABLE_NVM_DEBUG_PROFILE
                status = APIReadNVRAM_Debug(EPG_AREA_NVRAM, offset, size,
                    (void *)data, nv_item_name);
#else
            status = APIReadNVRAM (EPG_AREA_NVRAM,offset, size, (void *)data);
#endif
            if (status == OK)
            {
                /* if inuse flag is not set */
                if (GET_INUSE (data) == 0)
                {
                    NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NvramActionDo() ITEM_ID=[%d] index=[%d] => ",
                        "actual_checksum=[0x%x] expected_checksum=[0x%x] INUSE_VAL=[%d]",
                        id,
                        nvram_index,
                        GET_CHECKSUM (data),
                        CheckSum (data, size),
                        GET_INUSE (data)));
                    status = NSTATUS_ERROR_EMPTY;
                }
                /* if Checksum is not correct */
                else if (GET_CHECKSUM (data) != CheckSum (data, size))
                {
                    NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NvramActionDo() ITEM_ID=[%d] index=[%d] => ",
                        "actual_checksum=[0x%x] expected_checksum=[0x%x]",
                        id,
                        nvram_index,
                        GET_CHECKSUM (data),
                        CheckSum (data, size)));
                    status = NSTATUS_ERROR_CSUM;
                }
            }
            else
            {
                NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NvramActionDo() NV_GET: Failed NVRAM reading",""));
            }
            break;  /* NV_GET */

        default:
            break;
        }   /* switch */
    }   /* if */

    return status;
}
/* Reads, Writes NVRAM data through the interface provided by core */
static STATUS NvramActionDoList (BYTE *data, NVRAM_ITEM_ID id,NVRAM_ACTION action)
{
    const NVRAM_ITEM_DESCR  *descr          = NULL;
    BOOLEAN                 found           = FALSE;
    STATUS                  status          = ERROR;
    USHORT                  counter         = 0;
    USHORT                  offset          = 0;
    USHORT                  size            = 0;
    UBYTE                   ch              = 0;
    BYTE                    *temp           = NULL;
    USHORT                  nvram_offset    = 0;
    USHORT                  data_offset     = 0;
    USHORT                  struct_size     = 0;
    USHORT                  num_elements    = 0;
#ifdef ENABLE_NVM_DEBUG_PROFILE
    UBYTE nv_item_name[NVRAM_EPG_FIELD_NAME_MAX_CHAR] = {0};
#endif

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NvramActionDoListv ","<input params> id=[%d] action=[%d]",id, action));

    /* Find the desired item, if found then findout the offset with given index and the size of an item */
    for (found = FALSE, counter = 0, descr = f_nvram_description;
        counter < NELEMENTS (f_nvram_description);
        counter++, descr++ )
    {
        if ((NVRAM_ITEM_ID)descr->id == id)
        {
            num_elements    =    descr->num_elements ;
            size = num_elements * descr->size;
            struct_size = descr->size;
            temp = (BYTE *)APIMalloc(struct_size);

            if(temp == NULL)
            {
                status = NSTATUS_ERROR_NOMEM;
                NVRAM_FATAL((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NvramActionDoList() Failed Memory allocation ",
                    "size=[%d]", struct_size));
            }

            found = TRUE;

            break;
        }/* end of if ((NVRAM_ITEM_ID)descr->id == id) */
        else
        {
            offset += (USHORT)(descr->size * descr->num_elements);
        }/* end of else */
    }/* end of for loop */

    /*  If item not found, return an error */
    if (!found)
    {
        status = NSTATUS_ERROR_BADID;
        NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NvramActionDoList() Id not found"," "));
    }
    /* On valid Item perform Put/Get/Clear */
    else
    {
        if(temp != NULL)
        {
#ifdef ENABLE_NVM_DEBUG_PROFILE
            NvUtil_GetItemNameFromNonTLVItemId(id, nv_item_name);
#endif
            switch (action)
            {
            case NV_PUT:
                status = APIReadNVRAM (EPG_AREA_NVRAM,offset, 1, &ch);
                if (status == OK)
                {
                    /* data integrity check is removed form here */

                    for( counter = 0 ; counter < num_elements; counter++)
                    {
                        /* Need Data Offset to write the checksum at the starting
                        of data buffer*/
                        data_offset  = nvram_offset;
                        /* Copying the data equal to struct size in a
                        temporary byte array */
                        NVRAM_COPY(temp, data + nvram_offset , nvram_offset, struct_size);
                        /* Set the inuse bit to 1 */
                        SET_INUSE    (&ch, 1);
                        /* Calculate the checksum for one structure data*/
                        SET_CHECKSUM (&ch, CheckSum (temp, struct_size));
                        /* Copy the calculated checksum in data buffer */
                        memcpy(data + data_offset ,&ch,1);
                    }
                    /* Write the updated checksum and data in NVRAM */
#ifdef ENABLE_NVM_DEBUG_PROFILE
                 status = APIWriteNVRAM_Debug(EPG_AREA_NVRAM,(USHORT)(offset), (USHORT)(size),
                    (void *)((BYTE *)data), nv_item_name);
#else
                    status = APIWriteNVRAM (EPG_AREA_NVRAM,(USHORT)(offset), (USHORT)(size),
                        (void *)((BYTE *)data));
#endif
                }
                else
                {
                    NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NvramActionDoList() NV_PUT: Failed Reading NVRAM"," "));
                }
                break;  /* NV_PUT */

            case NV_GET:
#ifdef ENABLE_NVM_DEBUG_PROFILE
                status = APIReadNVRAM_Debug(EPG_AREA_NVRAM, offset, size,
                    (void *)data, nv_item_name);
#else
                status = APIReadNVRAM (EPG_AREA_NVRAM,offset, size, (void *)data);
#endif

                if (status == OK)
                {
                    for( counter = 0 ; counter < num_elements; counter++)
                    {
                        /* Copying the data equal to struct size in a temporary byte array */
                        NVRAM_COPY(temp, data+nvram_offset , nvram_offset , struct_size);
                        /* Check whether the data block is in USE */
                        if (GET_INUSE (temp) == 0)
                        {
                            status = NSTATUS_ERROR_EMPTY;
                        }
                        /* if Checksum is not correct */
                        else if (GET_CHECKSUM (temp) != CheckSum (temp, struct_size))
                        {
                            status |= NSTATUS_ERROR_CSUM;
                            break;
                        }/* end of if (checksum )*/
                    }/* end of for loop */
                }/* end of if (status == OK) */
                else
                {
                    NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"NvramActionDoList:NV_GET: Failed Reading NVRAM"," "));
                }
                break;  /* NV_GET */

            default:
                break;
            }   /* switch */

            APIFree(temp);
        }
    }

    return status;
}

#ifdef FEATURE_FFS
/*This fuction should be used to take back up the Nvram data depending on data type */
static void RestoreNVRAMBackUp(void)
{
    FFS_ERROR ffs_status = FFS_ERR_OK;
    STATUS status = ERROR;
    UBYTE *nv_file_data = NULL;
    ULONG file_id = 0;
    ULONG file_size = 0;
#ifdef ENABLE_NVM_DEBUG_PROFILE
    UBYTE nv_item_name[NVRAM_EPG_FIELD_NAME_MAX_CHAR] = {0};
#endif

    ffs_status = FFSINFGetFile((UBYTE*) NVRAM_FFS_NON_TLV_FILE_NAME,
        O_RDONLY, 0, FALSE, &file_id);
    if (OK == ffs_status )
    {
        ffs_status = FFSINFGetSize(file_id, &file_size);
        if ((OK == ffs_status) && file_size)
        {
            nv_file_data=(UBYTE *) APIMalloc(file_size);
            if (nv_file_data != NULL)
            {
                ffs_status = FFSINFRead(file_id, 0, nv_file_data, &file_size);
                if (OK == ffs_status)
                {
                    status = APIRequestNVRAM(EPG_AREA_NVRAM, (USHORT)file_size);
                    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"RestoreNVRAMBackUp"," APIRequestNVRAM status %d", status));
                    if (OK == status)
                    {
#ifdef ENABLE_NVM_DEBUG_PROFILE
                        NvUtil_GetItemNameFromNonTLVItemId(NV_ALL_USER_SETTINGS, nv_item_name);
                        status = APIWriteNVRAM_Debug(EPG_AREA_NVRAM, 0,(USHORT)file_size,
                            (void *)nv_file_data, nv_item_name);
#else
                        status = APIWriteNVRAM(EPG_AREA_NVRAM, 0, (USHORT)file_size,
                            (void *)nv_file_data);
#endif
                        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"RestoreNVRAMBackUp"," APIWriteNVRAM status %d", status));
                    }
                }
                else
                {
                    NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"RestoreNVRAMBackUp FFSINFRead:"," Failed size [%d]", file_size));
                }

                API_MEM_FREE(&nv_file_data);

                ffs_status = FFSINFDelete((UBYTE*)NVRAM_FFS_NON_TLV_FILE_NAME);
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"RestoreNVRAMBackUp"," FFSINFDelete %d", ffs_status));
            }
            else
            {
                NVRAM_ERROR((CORE_SEVERITY_WARNING,INS_FILE_FUN_LINE,"RestoreNVRAMBackUp()","Malloc failed for size=[%d]",
                    file_size));
            }
        }
    }
    else
    {
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"IsFFSFilePresent"," NO file present in FFS"));
    }
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"InalizeNVRAMIfFFSFileIsPresent"," ffs_status [%d] ", ffs_status));
}

#endif

static STATUS InitializeEntryPointsToDefaults(_in_ USHORT client_index,
                                              _in_out_ UBYTE* newbuffer, _in_out_ ULONG *offset )
{
    DELIVERY_DESC   *delivery_desc       = NULL;
    NVRAM_ENTRY_POINT nvram_entry_point = {0};
    UBYTE           checksum            = 0;

    NVRAM_COPY ((newbuffer + *offset), &checksum, *offset, NVRAM_BYTE);

    STORAGECONFIG_GetDefTuningParams(client_index, &nvram_entry_point);
    NVRAM_COPY ((newbuffer + *offset),  nvram_entry_point.satellite_name, *offset, (NVRAM_BYTE*EPGE_NV_MAX_SATELLITE_NAME));
    delivery_desc = &nvram_entry_point.tuning_data;
    delivery_desc->tag = CLIENT_EntryPointType();
    NVRAM_COPY ((newbuffer + *offset), &(delivery_desc->tag), *offset, NVRAM_BYTE);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"InitializeEntryPointsToDefaults"," delivery_desc.tag=[%d]", delivery_desc->tag));

    switch(delivery_desc->tag)
    {
    case SATELLITE_DELIVERY_TAG:    /* SATELLITE_DELIVERY */
    case SC_SATELLITE_DELIVERY_TAG: /* SATELLITE CABLE DELIVERY  (DVB_SC)*/
        NVRAM_COPY ((newbuffer + *offset), &(delivery_desc->network.satellite.frequency),     *offset, NVRAM_LONG);
        NVRAM_COPY ((newbuffer + *offset), &(delivery_desc->network.satellite.symbol_rate),   *offset, NVRAM_LONG);
        NVRAM_COPY ((newbuffer + *offset), &(delivery_desc->network.satellite.orbital_position), *offset, NVRAM_SHORT);
        NVRAM_COPY ((newbuffer + *offset), &(delivery_desc->network.satellite.modulation),        *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset), &(delivery_desc->network.satellite.FEC_inner),     *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset), &(delivery_desc->network.satellite.west_east_flag),    *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset), &(delivery_desc->network.satellite.polarisation),  *offset, NVRAM_BYTE);
        break;

    case CABLE_DELIVERY_TAG:    /*CABLE_DELIVERY */
    case SC_CABLE_DELIVERY_TAG: /* SATELLITE CABLE DELIVERY  (DVB_SC)*/
        NVRAM_COPY ((newbuffer + *offset), &(delivery_desc->network.cable.frequency), *offset, NVRAM_LONG);
        NVRAM_COPY ((newbuffer + *offset), &(delivery_desc->network.cable.symbol_rate), *offset, NVRAM_LONG);
        NVRAM_COPY ((newbuffer + *offset), &(delivery_desc->network.cable.modulation),   *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset), &(delivery_desc->network.cable.FEC_inner), *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset), &(delivery_desc->network.cable.FEC_outer), *offset, NVRAM_BYTE);
        break;

    case TERRESTRIAL_DELIVERY_TAG: /* TERRESTRIAL_DELIVERY */
        NVRAM_COPY ((newbuffer + *offset), &(delivery_desc->network.terrestrial.frequency),         *offset, NVRAM_LONG);
        NVRAM_COPY ((newbuffer + *offset), &(delivery_desc->network.terrestrial.bandwidth),         *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset), &(delivery_desc->network.terrestrial.hierarchy_info),    *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset), &(delivery_desc->network.terrestrial.code_rate_lo),         *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset), &(delivery_desc->network.terrestrial.code_rate_hi),          *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset), &(delivery_desc->network.terrestrial.constellation),     *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset), &(delivery_desc->network.terrestrial.guard_interval),    *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset), &(delivery_desc->network.terrestrial.transmission_mode),   *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset), &(delivery_desc->network.terrestrial.other_frequency_flag), *offset, NVRAM_BYTE);
        break;

    case T2_TERRESTRIAL_DELIVERY_TAG: /* TERRESTRIAL2_DELIVERY */
        NVRAM_COPY ((newbuffer + *offset), &(delivery_desc->network.t2_terrestrial.frequency),                   *offset, NVRAM_LONG);
        NVRAM_COPY ((newbuffer + *offset), &(delivery_desc->network.t2_terrestrial.plp_id),                        offset, NVRAM_SHORT);
        NVRAM_COPY ((newbuffer + *offset), &(delivery_desc->network.t2_terrestrial.bandwidth),                   *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset), &(delivery_desc->network.t2_terrestrial.siso_miso),                    *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset), &(delivery_desc->network.t2_terrestrial.guard_interval),             *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset), &(delivery_desc->network.t2_terrestrial.transmission_mode),      *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset), &(delivery_desc->network.t2_terrestrial.other_frequency_flag),   *offset, NVRAM_BYTE);
        break;

    default:
        break;
    }
    return OK;
}

static STATUS InitializeNetworkConfigToDefaults( _in_ USHORT client_index,
                                                _in_out_ UBYTE* newbuffer, _in_out_ ULONG *offset )
{

    UBYTE                       checksum                = 0;
    NVRAM_NETWORK_CONFIG       nv_network_config       = {0};
    UBYTE                       default_value           = 0;

    STORAGECONFIG_GetNetworkConfig(client_index, &nv_network_config);
    NVRAM_COPY ((newbuffer + *offset),  &checksum,  *offset, NVRAM_BYTE);
    NVRAM_COPY ((newbuffer + *offset),  &(nv_network_config.tuning_data.tag), *offset, NVRAM_BYTE);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"InitializeNetworkConfigToDefaults"," client_network_info.tuning_data.tag=[%d]", nv_network_config->tuning_data.tag));

    switch (nv_network_config.tuning_data.tag)
    {
    case SATELLITE_DELIVERY_TAG:    /* SATELLITE_DELIVERY */
    case SC_SATELLITE_DELIVERY_TAG: /* SATELLITE CABLE DELIVERY  (DVB_SC)*/
        NVRAM_COPY ((newbuffer + *offset), &(nv_network_config.tuning_data.network.satellite.frequency),       *offset, NVRAM_LONG);
        NVRAM_COPY ((newbuffer + *offset), &(nv_network_config.tuning_data.network.satellite.symbol_rate),     *offset, NVRAM_LONG);
        NVRAM_COPY ((newbuffer + *offset), &(nv_network_config.tuning_data.network.satellite.orbital_position), *offset, NVRAM_SHORT);
        NVRAM_COPY ((newbuffer + *offset), &(nv_network_config.tuning_data.network.satellite.modulation),      *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset), &(nv_network_config.tuning_data.network.satellite.FEC_inner),       *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset), &(nv_network_config.tuning_data.network.satellite.west_east_flag),  *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset), &(nv_network_config.tuning_data.network.satellite.polarisation),    *offset, NVRAM_BYTE);
        break;

    case CABLE_DELIVERY_TAG:    /*CABLE_DELIVERY */
    case SC_CABLE_DELIVERY_TAG: /* SATELLITE CABLE DELIVERY  (DVB_SC)*/
        NVRAM_COPY ((newbuffer + *offset), &(nv_network_config.tuning_data.network.cable.frequency),  *offset, NVRAM_LONG);
        NVRAM_COPY ((newbuffer + *offset), &(nv_network_config.tuning_data.network.cable.symbol_rate), *offset, NVRAM_LONG);
        NVRAM_COPY ((newbuffer + *offset), &(nv_network_config.tuning_data.network.cable.modulation), *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset), &(nv_network_config.tuning_data.network.cable.FEC_inner),  *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset), &(nv_network_config.tuning_data.network.cable.FEC_outer),  *offset, NVRAM_BYTE);

        /*
        * Since it's UNION data type, it will occupy maximum size of the data type. here the "SATELLITE_DELIVERY_TAG" has 14 bytes.
        * But the "CABLE_DELIVERY_TAG" has 11 bytes, we have to updates remaining 3 bytes for cable.
        */
        NVRAM_COPY ((newbuffer + *offset), &(default_value),    *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset), &(default_value),    *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset), &(default_value),    *offset, NVRAM_BYTE);

        break;

    case TERRESTRIAL_DELIVERY_TAG: /* TERRESTRIAL_DELIVERY */
        NVRAM_COPY ((newbuffer + *offset), &(nv_network_config.tuning_data.network.terrestrial.frequency),           *offset, NVRAM_LONG);
        NVRAM_COPY ((newbuffer + *offset), &(nv_network_config.tuning_data.network.terrestrial.bandwidth),           *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset), &(nv_network_config.tuning_data.network.terrestrial.hierarchy_info),      *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset), &(nv_network_config.tuning_data.network.terrestrial.code_rate_lo),        *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset), &(nv_network_config.tuning_data.network.terrestrial.code_rate_hi),        *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset), &(nv_network_config.tuning_data.network.terrestrial.constellation),       *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset), &(nv_network_config.tuning_data.network.terrestrial.guard_interval),      *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset), &(nv_network_config.tuning_data.network.terrestrial.transmission_mode),    *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset), &(nv_network_config.tuning_data.network.terrestrial.other_frequency_flag), *offset, NVRAM_BYTE);

        /* Since the "TERRESTRIAL_DELIVERY_TAG" has occuped 12 bytes, we have to updates remaining 2 bytes */
        NVRAM_COPY ((newbuffer + *offset), &(default_value),    *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset), &(default_value),    *offset, NVRAM_BYTE);
        break;

    case T2_TERRESTRIAL_DELIVERY_TAG: /* TERRESTRIAL2_DELIVERY */
        NVRAM_COPY ((newbuffer + *offset), &(nv_network_config.tuning_data.network.t2_terrestrial.frequency),                     *offset, NVRAM_LONG);
        NVRAM_COPY ((newbuffer + *offset), &(nv_network_config.tuning_data.network.t2_terrestrial.plp_id),                         *offset, NVRAM_SHORT);
        NVRAM_COPY ((newbuffer + *offset), &(nv_network_config.tuning_data.network.t2_terrestrial.bandwidth),                     *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset), &(nv_network_config.tuning_data.network.t2_terrestrial.siso_miso),                      *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset), &(nv_network_config.tuning_data.network.t2_terrestrial.guard_interval),               *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset), &(nv_network_config.tuning_data.network.t2_terrestrial.transmission_mode),        *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset), &(nv_network_config.tuning_data.network.t2_terrestrial.other_frequency_flag),     *offset, NVRAM_BYTE);

        /* Since the "TERRESTRIAL2_DELIVERY" has occuped 11 bytes, we have to updates remaining 3 bytes */
        NVRAM_COPY ((newbuffer + *offset), &(default_value),    *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset), &(default_value),    *offset, NVRAM_BYTE);
        NVRAM_COPY ((newbuffer + *offset), &(default_value),    *offset, NVRAM_BYTE);
        break;
    default:
        break;
    }
    NVRAM_COPY ((newbuffer + *offset),  &(nv_network_config.network_id), *offset, NVRAM_SHORT);
    return OK;
}

static STATUS InitializeDolbyDigitalSettings( _in_ USHORT audioDeviceType,
                                             _in_out_ UBYTE* newbuffer, _in_out_ ULONG *offset)
{
    STATUS status = ERROR;
    NVRAM_DOLBY_DIGITAL_SETTINGS    dolby_digital_settings  = {0};
    DIGITAL_AUDIO_OUTPUT_FORMAT audioDeviceSupport = DIGITAL_AUDIO_FORMAT_NO_SUPPORT;
    UBYTE   audioOutputPreference = DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PREF;
    BOOLEAN         isDolbyDecoderPresent   = FALSE;
    DIGITAL_AUDIO_OUTPUT_FORMAT iec958Support   = DIGITAL_AUDIO_FORMAT_NO_SUPPORT;
    DIGITAL_AUDIO_OUTPUT_FORMAT hdmiSupport     = DIGITAL_AUDIO_FORMAT_NO_SUPPORT;
    OPMODE_SUPPORT  opModeSwitching         = OPMODE_SWITCHABLE_NONE;

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"InitializeDolbyDigitalSettings"," audioDeviceType=[%d]", audioDeviceType));

    status = NvUtil_GetDolbyDecoderSupport((STORAGE_DIGITAL_AUDIO_DEVICE)audioDeviceType,
        &isDolbyDecoderPresent, &audioDeviceSupport, &opModeSwitching);
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"InitializeDolbyDigitalSettings"," NvUtil_GetDolbyDecoderSupport status=[%d]", status));

    if(audioDeviceType == STORAGE_DIGITAL_AUDIO_DEVICE_IEC958)
    {
        iec958Support = audioDeviceSupport;
        audioOutputPreference = CLIENT_GetDefaultIEC958OutputPref();
    }
    else if(audioDeviceType == STORAGE_DIGITAL_AUDIO_DEVICE_HDMI)
    {
        hdmiSupport = audioDeviceSupport;
        audioOutputPreference = CLIENT_GetDefaultHDMIOutputPref();
    }


    if(status == OK)
    {
        if(!isDolbyDecoderPresent && audioDeviceSupport == DIGITAL_AUDIO_FORMAT_NO_SUPPORT)

        {
            dolby_digital_settings.dolbyDigitalEnableStatus = DD_NEVER;

        }
        else
        {
            dolby_digital_settings.dolbyDigitalOperationalMode = CLIENT_GetDefaultDolbydigitalOutputmode();
            dolby_digital_settings.dolbyDigitalEnableStatus    = CLIENT_GetDefaultDolbydigitalEnableStatus();
            dolby_digital_settings.audioOutputPreference      = audioOutputPreference;

            if(!isDolbyDecoderPresent || opModeSwitching == OPMODE_SWITCHABLE_NONE)
            {
                dolby_digital_settings.dolbyDigitalOperationalMode = OPMODE_SWITCHABLE_NONE;
            }
        }
    }
    NVRAM_COPY ((newbuffer+*offset),    &(dolby_digital_settings._inuse_and_checksum),*offset, NVRAM_BYTE);
    NVRAM_COPY ((newbuffer+*offset),    &(dolby_digital_settings.dolbyDigitalEnableStatus),*offset, NVRAM_BYTE);
    NVRAM_COPY ((newbuffer+*offset),    &(dolby_digital_settings.dolbyDigitalOperationalMode),*offset, NVRAM_BYTE);
    NVRAM_COPY ((newbuffer+*offset),    &(dolby_digital_settings.audioOutputPreference),*offset, NVRAM_BYTE);
    return OK;
}

static STATUS InitializeAudioControl( _in_ USHORT client_index, _in_out_ UBYTE* newbuffer, _in_out_ ULONG *offset)
{
    NVRAM_AUDIO_CONTROL     nvram_audio_control = {0};

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"InitializeAudioControl"," <input params> client_index=[%d]", client_index));

    switch (client_index)
    {
    case STORAGE_DIGITAL_AUDIO_DEVICE_IEC958:
        nvram_audio_control.audio_delay = CLIENT_GetIEC958AudioDelay();
        break;

    case STORAGE_DIGITAL_AUDIO_DEVICE_HDMI:
        nvram_audio_control.audio_delay = CLIENT_GetHDMIAudioDelay();
        break;

    default:
        break;
    }

    NVRAM_COPY ((newbuffer+*offset),    &(nvram_audio_control._inuse_and_checksum),*offset, NVRAM_BYTE);
    NVRAM_COPY ((newbuffer+*offset),    &(nvram_audio_control.audio_delay),         *offset, NVRAM_BYTE);

    return OK;
}

#ifdef FEATURE_IP_SUPPORT
static STATUS InitializeOctServerInfo( _in_ USHORT oct_server_index, _in_out_ UBYTE* newbuffer, _in_out_ ULONG *offset)
{
    STATUS status = OK;
    NVRAM_OCT_SERVER_INFO nvram_oct_server_info = {0};

    STORAGECONFIG_GetOCTServerInfo(oct_server_index, &nvram_oct_server_info);
    NVRAM_COPY ((newbuffer+*offset), &(nvram_oct_server_info._inuse_and_checksum), *offset, NVRAM_BYTE);
    NVRAM_COPY ((newbuffer+*offset), &(nvram_oct_server_info.server_address), *offset, NVRAM_BYTE * EPGE_NV_MAX_SERVER_ADDRESS_LENGTH);
    NVRAM_COPY ((newbuffer+*offset), &(nvram_oct_server_info.port_number), *offset, NVRAM_BYTE * EPGE_NV_MAX_PORT_NUM_LENGTH);
    NVRAM_COPY ((newbuffer+*offset), &(nvram_oct_server_info.reserved_for_future), *offset, NVRAM_BYTE*2);
    return status;
}
#endif /* FEATURE_IP_SUPPORT */

#ifdef FEATURE_GLOBAL_SEARCH
static STATUS InitializeGlobalSearchHistory(_in_out_ UBYTE* history_buffer, _in_out_ ULONG *offset)
{
    NVRAM_SEARCH_HISTORY search_history = {0, };

    NVRAM_COPY ((history_buffer+*offset), &search_history._inuse_and_checksum, *offset, NVRAM_BYTE);
    NVRAM_COPY ((history_buffer+*offset), &search_history.audio_language.lang[0], *offset, 3*NVRAM_BYTE);
    NVRAM_COPY ((history_buffer+*offset), &search_history.subtitle_language.lang[0], *offset, 3*NVRAM_BYTE);
    NVRAM_COPY ((history_buffer+*offset), &search_history.serv_ref.service_id, *offset, NVRAM_SHORT);
    NVRAM_COPY ((history_buffer+*offset), &search_history.serv_ref.transport_stream_id, *offset, NVRAM_SHORT);
    NVRAM_COPY ((history_buffer+*offset), &search_history.serv_ref.original_network_id, *offset, NVRAM_SHORT);
    NVRAM_COPY ((history_buffer+*offset), &search_history.criteria, *offset, NVRAM_LONG);
    NVRAM_COPY ((history_buffer+*offset), &search_history.source, *offset, NVRAM_LONG);
    NVRAM_COPY ((history_buffer+*offset), &search_history.search_field, *offset, NVRAM_LONG);
    NVRAM_COPY ((history_buffer+*offset), &search_history.start_time, *offset, NVRAM_LONG);
    NVRAM_COPY ((history_buffer+*offset), &search_history.end_time, *offset, NVRAM_LONG);
    NVRAM_COPY ((history_buffer+*offset), &search_history.catalogue_id, *offset, NVRAM_LONG);
    NVRAM_COPY ((history_buffer+*offset), &search_history.classification_id, *offset, NVRAM_LONG);
    NVRAM_COPY ((history_buffer+*offset), &search_history.poster_media_classification_id, *offset, NVRAM_LONG);
    NVRAM_COPY ((history_buffer+*offset), &search_history.thumbnail_classification_id, *offset, NVRAM_LONG);
    NVRAM_COPY ((history_buffer+*offset), &search_history.start_year_of_release, *offset, NVRAM_LONG);
    NVRAM_COPY ((history_buffer+*offset), &search_history.end_year_of_release, *offset, NVRAM_LONG);
    NVRAM_COPY ((history_buffer+*offset), &search_history.sort_order, *offset, NVRAM_LONG);
    NVRAM_COPY ((history_buffer+*offset), &search_history.sort_type, *offset, NVRAM_LONG);
    NVRAM_COPY ((history_buffer+*offset), &search_history.offer_id, *offset, NVRAM_LONG);
    NVRAM_COPY ((history_buffer+*offset), &search_history.main_genre, *offset, NVRAM_BYTE);
    NVRAM_COPY ((history_buffer+*offset), &search_history.sub_genre, *offset, NVRAM_BYTE);
    NVRAM_COPY ((history_buffer+*offset), &search_history.min_parental_rating, *offset, NVRAM_BYTE);
    NVRAM_COPY ((history_buffer+*offset), &search_history.max_parental_rating, *offset, NVRAM_BYTE);
    NVRAM_COPY ((history_buffer+*offset), &search_history.max_star_rating, *offset, NVRAM_BYTE);
    NVRAM_COPY ((history_buffer+*offset), &search_history.min_star_rating, *offset, NVRAM_BYTE);
    NVRAM_COPY ((history_buffer+*offset), &search_history.content, *offset, NVRAM_BYTE);
    NVRAM_COPY ((history_buffer+*offset), &search_history.is_collapse_enabled, *offset, NVRAM_BYTE);
    NVRAM_COPY ((history_buffer+*offset), &search_history.is_subscription_entitlement_enabled, *offset, NVRAM_BYTE);
    NVRAM_COPY ((history_buffer+*offset), &search_history.item_type_mask, *offset, NVRAM_LONG);
    NVRAM_COPY ((history_buffer+*offset), &search_history.audio_or_subtitle_language.lang[0], *offset, 3*NVRAM_BYTE);
    NVRAM_COPY ((history_buffer+*offset), &search_history.result_element_type, *offset, NVRAM_BYTE);
    NVRAM_COPY ((history_buffer+*offset), &search_history.group_type, *offset, NVRAM_LONG);
    NVRAM_COPY ((history_buffer+*offset), &search_history.spare_bytes, *offset, NVRAM_NUM_SPARE_BYTES_GLOBAL_SEARCH_HISTORY*NVRAM_BYTE);
    NVRAM_COPY ((history_buffer+*offset), &search_history.searched_string[0], *offset, EPGE_MAX_SEARCH_STRING_LEN*NVRAM_BYTE);
    NVRAM_COPY ((history_buffer+*offset), &search_history.country_of_production[0], *offset, EPGE_MAX_SEARCH_STRING_LEN*NVRAM_BYTE);
    NVRAM_COPY ((history_buffer+*offset), &search_history.broadcaster_name[0], *offset, EPGE_MAX_SEARCH_STRING_LEN*NVRAM_BYTE);
    return OK;
}
#endif /* FEATURE_GLOBAL_SEARCH */

static USHORT GetNumOfElementsInPinControl(void)
{

    STORAGE_NVRAM_PIN_CONTROL nvram_pin_control = {0};

    CLIENT_GetPinControlTypeOrder(&nvram_pin_control.no_of_items, (void**)&nvram_pin_control.item_type);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"GetNumOfElementsInPinControl"," num_of_elements %d", nvram_pin_control->no_of_items));

    return (nvram_pin_control.no_of_items);
}

/* Need to change the audio delay storing format and has a hack to retain the old audio delay value */
/* Added to redefine the audio delay values in NVRAM_AUDIO_CONTROL structure */
static STATUS UpdateAudioControlSettings(void)
{
    STATUS status = ERROR;
    NVRAM_AUDIO_CONTROL nvram_audio_control = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"UpdateAudioControlSettings()","Entry"));

    if (CLIENT_IsUpdateAudioControlSettingsRequired() == TRUE)
    {
        status = NVRAM_GetAudioControl(&nvram_audio_control, (USHORT)STORAGE_DIGITAL_AUDIO_DEVICE_IEC958);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"UpdateAudioControlSettings"," NVRAM_GetAudioControl audio_delay:%d, "
            "status:%d", nvram_audio_control.audio_delay, status));

        if (status == OK)
        {
            nvram_audio_control.audio_delay = nvram_audio_control.audio_delay / NVRAM_AUDIO_DELAY_CONVERSION_UNIT;
            status = NVRAM_SetAudioControl(&nvram_audio_control, (USHORT)STORAGE_DIGITAL_AUDIO_DEVICE_IEC958);
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"UpdateAudioControlSettings","NVRAM_SetAudioControl audio_delay:%d, "
                "status:%d", nvram_audio_control.audio_delay, status));
        }
    }
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE," UpdateAudioControlSettings","Exit"));
    return status;
}

/******************************************************************************
*
*  Function Name : UpdateGeneralSettings
*  Description   : Updates the NVRAM_GENERAL_SETTINGS in NVRAM, due to the mismatch
*                    between Dogan SD and Dogan Unified SD.
*  Parameters    :    None
*  Returns       :
*
******************************************************************************/
static STATUS UpdateGeneralSettings(void)
{
    STATUS status = ERROR;

#ifdef UNIFIED_DOGAN_NVRAM_UPDATE
    NVRAM_GENERAL_SETTINGS nvram_data = {0};
    USHORT ffs_list_header = 0;

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE," UpdateGeneralSettings","Entry"));
    status = NVRAM_GetGeneralSettings(&nvram_data);

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"UpdateGeneralSettings"," NVRAM_GetGeneralSettings status:%d", status));
    if (status == OK)
    {
        ffs_list_header = nvram_data.remote_tv_enabled;
        ffs_list_header = ((ffs_list_header & 0x00ff) << 8) | (nvram_data.active_ir_unit);

        if (nvram_data.ffs_list_start_index != ffs_list_header)
        {
            nvram_data.ffs_list_start_index = ffs_list_header;
        }
        nvram_data.remote_tv_enabled = (UBYTE)CLIENT_GetDefaultIRReceiverControlStatus();
        nvram_data.active_ir_unit    = CLIENT_GetDefaultIRUnitProtocol();

        status = NVRAM_PutGeneralSettings(&nvram_data);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"UpdateGeneralSettings"," NVRAM_PutGeneralSettings status:%d", status));
    }
    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE," UpdateGeneralSettings","Exit"));
#endif

    return status;
}

static void InitXTVGeneralSetting(_in_out_ UBYTE *buff, _in_out_ ULONG *offset)
{
    NVRAM_XTV_GENERAL_SETTINGS xtv_general = {0};

    /* Load all the default values as per client requirement in Engine NVRAM */
    xtv_general.disk_event_deletion_mode = CLIENT_GetDeletionMode();
    xtv_general.review_buffer_duration = CLIENT_GetReviewBufferDuration();
    xtv_general.start_guard_time = CLIENT_GetStartRecordGuardTime();
    xtv_general.end_guard_time =  CLIENT_GetEndRecordGuardTime ();
    xtv_general.rb_start_time = CLIENT_GetRBStartTime();
    xtv_general.record_latency_duration = CLIENT_GetRecordAllowedLatency();

    NVRAM_COPY(buff + *offset, &(xtv_general._inuse_and_checksum), *offset, NVRAM_BYTE);
    NVRAM_COPY(buff + *offset, &(xtv_general.disk_event_deletion_mode), *offset, NVRAM_LONG);
    NVRAM_COPY(buff + *offset, &(xtv_general.review_buffer_duration),   *offset, NVRAM_LONG);
    NVRAM_COPY(buff + *offset, &(xtv_general.start_guard_time),         *offset, NVRAM_LONG);
    NVRAM_COPY(buff + *offset, &(xtv_general.end_guard_time),           *offset, NVRAM_LONG);
    NVRAM_COPY(buff + *offset, &(xtv_general.rb_start_time),            *offset, NVRAM_SHORT);
    NVRAM_COPY(buff + *offset, &(xtv_general.record_latency_duration),  *offset, NVRAM_LONG);
}

static void InitSEConfig(_in_out_ UBYTE *buff, _in_out_ ULONG *offset)
{
    STORAGE_SE_CONFIG se_config = {0};

    UBYTE checksum = 0;

    STORAGECONFIG_GetDefSeConfig(&se_config);
    NVRAM_COPY((buff+*offset), &(checksum), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(se_config.se_info.feature_active), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(se_config.se_info.min_recharge_amount), *offset, NVRAM_SHORT);
    NVRAM_COPY((buff+*offset), &(se_config.se_info.threshold_format), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(se_config.se_info.warning_threshold), *offset, NVRAM_SHORT);
    NVRAM_COPY((buff+*offset), &(se_config.se_info.critical_threshold), *offset, NVRAM_SHORT);
    NVRAM_COPY((buff+*offset), &(se_config.se_info.time_of_day), *offset, NVRAM_SHORT);
    NVRAM_COPY((buff+*offset), &(se_config.se_info.periodicity), *offset, NVRAM_SHORT);

}

static void InitSecondaryPinControl(_in_out_ UBYTE *buff, _in_out_ ULONG *offset)
{
    USHORT counter = 0;
    USHORT max_entry = EPGE_NV_MAX_SECONDARY_PIN_CONTROL;
    SEC_PIN_CONTROL_DATA sec_pin_control_data = {{0}};
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"InitSecondaryPinControl",""));

    for (counter = 0; counter < max_entry; ++counter)
    {
        STORAGECONFIG_GetSecPinControl(counter, &sec_pin_control_data);

        NVRAM_COPY((buff+*offset), &(sec_pin_control_data.nv_pin_info->_inuse_and_checksum), *offset, NVRAM_BYTE);
        NVRAM_COPY((buff+*offset), &(sec_pin_control_data.nv_pin_info->pin_control_state), *offset, NVRAM_BYTE);
        NVRAM_COPY((buff+*offset), (sec_pin_control_data.nv_pin_info->password), *offset,(NVRAM_BYTE * NVRAM_MAX_PIN_LENGTH));
        NVRAM_COPY((buff+*offset), &(sec_pin_control_data.nv_pin_info->reset_emm_version), *offset,NVRAM_LONG);
    }
}

static void InitProfileServiceList(_in_out_ UBYTE *buff, _in_out_ ULONG *offset)
{
    BOOLEAN is_list_enabled = FALSE;
    USHORT user_index = 0;
    USHORT channel_no = ILLEGAL_CHANNEL_NUMBER;
    USHORT ch_index = 0;
    USHORT property_index = 0;
    USHORT max_profle_srvcs = EPGE_NV_MAX_NUM_PROFILE_SERVICES;
    UBYTE checksum = 0;
    UBYTE num_elements  = 0;
    PROFILE_PROPERTY_INFO* property_list = NULL;

    CLIENT_GetUserPropertyList(&num_elements, (void**)&property_list);

    for (property_index = 0 ; property_index < num_elements; property_index++)
    {
        if(property_list[property_index].property_id == PROPERTY_ID_PROFILE_SERVICES)
        {
            is_list_enabled = TRUE;
            break;
        }
    }

    if(is_list_enabled == TRUE)
    {
        for (user_index = 0; user_index < EPGE_NV_MAX_NUM_USERS ; user_index++)
        {
            if(property_list[property_index].default_value[user_index] != 0)
            {
                NVRAM_COPY(buff + *offset, &(checksum), *offset, NVRAM_BYTE);
                NVRAM_COPY(buff + *offset, &user_index, *offset, NVRAM_BYTE);
                for(ch_index = 0; ch_index < max_profle_srvcs; ch_index++)
                {
                    NVRAM_COPY(buff + *offset, &channel_no, *offset, NVRAM_SHORT);
                }
            }
        }
    }
}

/* To check if Profile Service List is enabled in client.h  */
static BOOLEAN IsProfileServiceListEnabled( void )
{

    USHORT  property_index = 0;
    BOOLEAN is_enable = FALSE;
    UBYTE num_elements  = 0;
    PROFILE_PROPERTY_INFO* property_list = NULL;

    CLIENT_GetUserPropertyList(&num_elements, (void**)&property_list);
    for (property_index = 0 ; property_index < num_elements; property_index++)
    {
        if(property_list[property_index].property_id == PROPERTY_ID_PROFILE_SERVICES)
        {
            is_enable = TRUE;
            break;
        }
    }
    return is_enable;
}

static void InitSystemSettings(_in_out_ UBYTE *buff, _in_out_ ULONG *offset)
{
    NVRAM_SYSTEM_SETTINGS nvram_system_settings = {0};

    STORAGECONFIG_SystemSettings(&nvram_system_settings, E_NV_ALL_FIELD_MASK);

    NVRAM_COPY((buff+*offset), &(nvram_system_settings.line_standard), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(nvram_system_settings.video_standard), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), (nvram_system_settings.audio_language_1.lang), *offset, (NVRAM_BYTE*3));
    NVRAM_COPY((buff+*offset), (nvram_system_settings.audio_language_2.lang), *offset, (NVRAM_BYTE*3));
    NVRAM_COPY((buff+*offset), (nvram_system_settings.audio_language_3.lang), *offset, (NVRAM_BYTE*3));
    NVRAM_COPY((buff+*offset), (nvram_system_settings.subtitle_language_1.lang), *offset, (NVRAM_BYTE*3));
    NVRAM_COPY((buff+*offset), (nvram_system_settings.subtitle_language_2.lang), *offset, (NVRAM_BYTE*3));
    NVRAM_COPY((buff+*offset), (nvram_system_settings.subtitle_language_3.lang), *offset, (NVRAM_BYTE*3));
    NVRAM_COPY((buff+*offset), &(nvram_system_settings.video_stop_mode), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(nvram_system_settings.channel_number), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(nvram_system_settings.channel_mode), *offset, NVRAM_BYTE);
    NVRAM_COPY((buff+*offset), &(nvram_system_settings.volume_level), *offset, NVRAM_BYTE);
}
/* Retreives the ppv configuration from NVRAM */
STATUS NVRAM_GetPPVConfiguration(_out_ NVRAM_PPV_CONFIGURATION *ppv_config)
{
    return ERROR;
}

/* Stores the ppv configuration to NVRAM */
STATUS NVRAM_PutPPVConfiguration(_in_ NVRAM_PPV_CONFIGURATION *ppv_config)
{
    return ERROR;
}

/* Retreives the SATCR boxtype from NVRAM */
STATUS NVRAM_GetSatCRExtendedSettings(_out_ NVRAM_SATCR_EXTENDED_SETTINGS *nv_satcr_boxtype_settings)
{
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetSatCRExtendedSettings","error"));

    return ERROR;
}

/* Stores the SATCR boxtype to NVRAM */
STATUS NVRAM_PutSatCRExtendedSettings(_in_ NVRAM_SATCR_EXTENDED_SETTINGS *nv_satcr_boxtype_settings)
{
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutSatCRExtendedSettings","error"));

    return ERROR;
}


STATUS NVRAM_GetRecommendationSettings(_out_ NVRAM_RECOMMENDATION_SETTINGS *recommedation_settings)
{
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetRecommendationSettings","error"));

    return ERROR;
}

STATUS NVRAM_PutRecommendationSettings(_in_ NVRAM_RECOMMENDATION_SETTINGS *recommedation_settings)
{
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutRecommendationSettings","error"));

    return ERROR;
}

/* EULA - End User License Agreement */
STATUS NVRAM_GetEULASettings(_in_ USHORT nvram_index, _out_ NVRAM_EULA_SETTINGS *nv_eula_settings)
{
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetEULASettings","error"));

    return ERROR;
}

STATUS NVRAM_PutEULASettings(_in_ USHORT nvram_index, _in_ NVRAM_EULA_SETTINGS *nv_eula_settings)
{
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutEULASettings","error"));

    return ERROR;
}

STATUS NVRAM_GetMOCASettings(_out_ NVRAM_MOCA_SETTINGS *moca_settings)
{
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetMOCASettings","error"));

    return ERROR;
}

STATUS NVRAM_PutMOCASettings(_in_ NVRAM_MOCA_SETTINGS *moca_settings)
{
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutMOCASettings","error"));

    return ERROR;
}

STATUS NVRAM_GetNUANCESettings(_out_ NVRAM_NUANCE_SETTINGS *nuance_settings)
{
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetNUANCESettings","error"));

    return ERROR;
}

STATUS NVRAM_PutNUANCESettings(_in_ NVRAM_NUANCE_SETTINGS *nuance_settings)
{
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutNUANCESettings","error"));

    return ERROR;
}

STATUS NVRAM_GetAdultFilterSetting(_out_ NVRAM_ADULT_FILTER_SETTINGS* nv_adult_filter_settings)
{
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetAdultFilterSetting","error"));
    return ERROR;
}

STATUS NVRAM_PutAdultFilterSetting(_in_ NVRAM_ADULT_FILTER_SETTINGS* nv_adult_filter_settings)
{
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutAdultFilterSetting","error"));
    return ERROR;
}

STATUS NVRAM_GetHouseholdInfo(_out_ NVRAM_HOUSEHOLD_INFO *nv_hh_info)
{
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetHouseholdInfo","error"));
    return ERROR;
}

STATUS NVRAM_PutHouseholdInfo(_in_ NVRAM_HOUSEHOLD_INFO *nv_hh_info)
{
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutHouseholdInfo","error"));
    return ERROR;
}

STATUS NVRAM_GetBlockedServiceCategoryList(_out_ NVRAM_SERVICE_CATEGORY * blocked)
{
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetBlockedServiceCategoryList","error"));
    return ERROR;
}

STATUS NVRAM_PutBlockedServiceCategoryList(_in_ NVRAM_SERVICE_CATEGORY * blocked)
{
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutBlockedServiceCategoryList","error"));
    return ERROR;
}

STATUS NVRAM_GetIpcSwImageInfo(_out_ NVRAM_IPC_SW_IMAGE_INFO *ipc_image_info)
{
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetIpcSwImageInfo","error"));
    return ERROR;
}

STATUS NVRAM_PutIpcSwImageInfo(_in_ NVRAM_IPC_SW_IMAGE_INFO *ipc_image_info)
{
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutIpcSwImageInfo","error"));
    return ERROR;
}

STATUS NVRAM_GetPAITTransponderListVersionInfo(_out_ NVRAM_PAIT_TRANSPONDER_LIST_VERSION_INFO *pait_transponder_list_version_info)
{
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_GetPAITTransponderListVersionInfo","error"));
    return ERROR;
}

STATUS NVRAM_PutPAITTransponderListVersionInfo(_in_ NVRAM_PAIT_TRANSPONDER_LIST_VERSION_INFO *pait_transponder_list_version_info)
{
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"NVRAM_PutPAITTransponderListVersionInfo","error"));
    return ERROR;
}

#ifdef FEATURE_HDMI_CEC_SUPPORT
STATUS NVRAM_GetHDMICECSettings(
    _out_ NVRAM_HDMI_CEC_SETTINGS *cec_settings)
{
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,
        "NVRAM_GetHDMICECSettings","error"));
    return ERROR;
}

STATUS NVRAM_PutHDMICECSettings(
    _in_ const NVRAM_HDMI_CEC_SETTINGS *cec_settings)
{
    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,
        "NVRAM_PutHDMICECSettings","error"));
    return ERROR;
}
#endif /* FEATURE_HDMI_CEC_SUPPORT */


