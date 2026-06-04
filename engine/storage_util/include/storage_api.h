/*******************************************************************************
*           Copyright (c) 2012       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
******************************************************************************/
/*! \file storage_api.h
*   \brief  API header file for storage util  component. It exposes
*                         all the data structures and API functions of storage
*
*   \module name STORAGE_UTIL
*   \author RavichandranR
*
*******************************************************************************/

#ifndef _STORAGE_API
#define _STORAGE_API

/*! @file storage_api.h
*  @brief  API header file for storage component.
*
*  It provides all the exposed data structures and interfaces from STORAGE.
*/

/*check if the compiler is of C++*/
#ifdef __cplusplus
extern "C" {
#endif

/*============================================================================*/
/*  General Definitions and Macros                                            */
/*============================================================================*/

/*! @addtogroup storage_nvram_functionality
*
* @{
*/

#define MAX_SUBTITLE_PREF_LANG                  (3)
#define MAX_AUDIO_PREF_LANG                     (3)
#define ASPECT_RATIO_SHIFT                      (6)
#define DISPLAY_FORMAT_MASK                     (0x3F)
#define FRONT_END_TYPE_UNKNOWN                  (0xFFFFFFFF)
/* This defines number of supported front ends by the project */
#define MAX_SUPPORTED_FRONT_ENDS                (2)

/* NVRAM return status */
#define NSTATUS_ERROR_BADID                     ((STATUS)1)
#define NSTATUS_ERROR_INDEX                     ((STATUS)2)
#define NSTATUS_ERROR_CSUM                      ((STATUS)3)
#define NSTATUS_ERROR_EMPTY                     ((STATUS)4)
#define NSTATUS_ERROR_NOMEM                     ((STATUS)5)
#define NVRAM_MAX_SYMBOL_CHARS                  (5)
#define NVRAM_MAX_PIN_LENGTH                    (4)
#define PPC_DURATION                            (4)
#define NVRAM_PPC_TARGET_SET1                   (0)
#define NVRAM_PPC_TARGET_SET2                   (1)
#define NVRAM_PPC_TARGET_SET                    (2)
#define NVRAM_ILLEGAL_START_DATE                ((USHORT)0)
#define NVRAM_ILLEGAL_DURATION                  ((USHORT)0)
#define NVRAM_ILLEGAL_START_TIME                ((LONG)0)
#define NVRAM_ILLEGAL_RATING                    (NVRAM_ILLEGAL_BYTE_VALUE)
#define NVRAM_ILLEGAL_CONTENT                   (NVRAM_ILLEGAL_BYTE_VALUE)
#define NVRAM_ILLEGAL_PPV_SLOT                  (NVRAM_ILLEGAL_BYTE_VALUE)
#define NVRAM_ILLEGAL_COMMITED                  (NVRAM_ILLEGAL_BYTE_VALUE)
#define NVRAM_ILLEGAL_DECIMAL_CHAR              (NVRAM_ILLEGAL_BYTE_VALUE)
#define NVRAM_ILLEGAL_THOUSANDS_CHAR            (NVRAM_ILLEGAL_BYTE_VALUE)
#define NVRAM_ILLEGAL_DECIMAL_PLACES            (NVRAM_ILLEGAL_BYTE_VALUE)
#define NVRAM_ILLEGAL_CURRENCY_FORMAT_NUM       (NVRAM_ILLEGAL_BYTE_VALUE)
#define NVRAM_ILLEGAL_EVENT_ID                  (NVRAM_ILLEGAL_SHORT_VALUE)
#define NVRAM_ILLEGAL_SERVICE_ID                (NVRAM_ILLEGAL_SHORT_VALUE)
#define NVRAM_ILLEGAL_CATALOG_ID                (NVRAM_ILLEGAL_SHORT_VALUE)
#define NVRAM_ILLEGAL_PROG_HANDLE               (NVRAM_ILLEGAL_SHORT_VALUE)
#define NVRAM_ILLEGAL_BOOKING_FLAG              (NVRAM_ILLEGAL_SHORT_VALUE)
#define NVRAM_ILLEGAL_BOOKING_STATUS            (NVRAM_ILLEGAL_SHORT_VALUE)
#define NVRAM_ILLEGAL_PSEUDO_CHANNEL            (NVRAM_ILLEGAL_SHORT_VALUE)
#define NVRAM_ILLEGAL_TRANSPORT_STREAM_ID       (NVRAM_ILLEGAL_SHORT_VALUE)
#define NVRAM_ILLEGAL_ORIGINAL_NETWORK_ID       (NVRAM_ILLEGAL_SHORT_VALUE)
#define NVRAM_ILLEGAL_PROGRAM_ID                (NVRAM_ILLEGAL_LONG_VALUE)
#define NVRAM_ILLEGAL_PRICE_VALUE               (NVRAM_ILLEGAL_LONG_VALUE)
#define NVRAM_ILLEGAL_SLOT_NUMBER               (0xFF)
#define NVRAM_ILLEGAL_HISTORY_TOP_INDEX         (0xFF)
#define NVRAM_ILLEGAL_BYTE_VALUE                (0xFE)
#define NVRAM_ILLEGAL_SHORT_VALUE               (0xFFFE)
#define NVRAM_ILLEGAL_LONG_VALUE                (0xFFFFFFFE)
#define NVRAM_BYTE                              (1)
#define NVRAM_SHORT                             (2)
#define NVRAM_LONG                              (4)

/*Wifi feature defines*/
#define NV_WIFI_ENCRYPTION_KEY_MAX_LEN          (64)
#define NV_WIFI_AP_NAME_MAX_LEN                 (33)
#define NV_WIFI_AP_MAC_ADDR_MAX_LEN             (6)
#define NV_WIFI_CONNECTION_TYPE_NONE            (0xFF)

/* Macors used for LNB properties*/
#define NV_FLAG_INVERT_MASK                        (0x03)
#define NV_FPROP_POLARISATION_MASK                 (0xf0)
#define NV_POLARISATION_BIT_POS                    (4)

/* Nvram-Network Search defines*/
#define INVALID_TS_ID                           (0)
#define INVALID_NW_ID                           (0)

/*Below constsants define the History Info type in NVRAM*/
#define NV_PPV_HISTORY_CONTENT_TYPE_VOD               (0x01)
#define NV_PPV_HISTORY_CONTENT_TYPE_PDL               (0x02)
#define NV_PPV_HISTORY_CONTENT_TYPE_PPV               (0x04)
#define NV_PPV_HISTORY_CONTENT_TYPE_GROUP             (0x08)
#define NV_PPV_HISTORY_CONTENT_TYPE_BUY_TO_OWN        (0x10)
#define NV_PPV_HISTORY_CONTENT_TYPE_GROUP_BUY_TO_OWN  (0x20)
#define NV_PPV_HISTORY_CONTENT_TYPE_GROUP_ISU         (0x40)


#define NV_VALID_PROGRAM_ID                 (0x01)
#define NV_VALID_CATALOG_ID                 (0x01)

/*Below Constants need to store the purchase History in NVRAM*/
#ifdef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
#define FIRST_NVRAM_PPV_SLOT                    (EPGE_NV_NUM_ALLOWED_BOOKINGS - EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS)
#else
#define FIRST_NVRAM_PPV_SLOT                    (0) /* first nvram slot number*/
#endif

#define INVALID_NVRAM_SLOT_NUMBER               (0xFF)  /* slot not in use*/

/* Constant to specify - reset all field in an Nvram item*/
#define FLAG_EAST_WEST_MASK                     (0x0c)

/* Constant to sepcify reset all the user settings listed in client.h file */
#define E_NV_ALL_USER_SETTINGS                  (0xFD)
#define NV_ALL_USER_SETTINGS                    (E_NV_ALL_USER_SETTINGS)

/*This is the value held by a Blocked channel's array if the particular index is empty.*/
#ifndef ILLEGAL_CHANNEL_NUMBER
#define ILLEGAL_CHANNEL_NUMBER                  (0xfffe)
#endif
#define ILLEGAL_USER_ID                         (0xfe)
#define ALL_USER_ID                             (0xfd)

/* Default region ID to be set to NVRAM_REGION_INFO.region_id, The NVRAM_REGION_INFO.
region id value is used to select proper TOT.
*/
#define INVALID_REGION_ID                       (0xFF)
#define NV_EAST_WEST_BIT_POS                       (2)


/* NVRAM Common macros  */
#define NVRAM_DVB_EVENT_REF_SZ                  (NVRAM_SHORT*4)
#define NVRAM_DVB_SERVICE_REF_SZ                (NVRAM_SHORT*3)
#define NVRAM_EPG_DELIVERY_DESC_SZ              ((NVRAM_LONG*2) + (NVRAM_BYTE))

#define NELEMENTS(array)                        ((sizeof(array)/sizeof(array[0])))
#define NV_SHIFT_ONE_NIBBLE                     (4)
#define BIT_TO_SHIFT                            (4)
#define NVRAM_NUM_SPARE_BYTES                   (1)
#define SAFE_ARRAY_SIZE(array_size)             ((array_size > 0)? array_size : 1)
#define GET_BYTE(x, y) ((y == 1) ? (x >> 8) : (x & 0x00ff))
#define CONVERT_UBYTE_TO_USHORT(ms_byte, ls_byte) (((ms_byte & 0x00ff)<<8) | (ls_byte & 0xff))

/* The following will turn an integer into BIG ENDIAN format. If the number is already in that */
#define GET_32BIGEND(p_byte) (int)((int)*p_byte<<24 | (int)*(p_byte+1)<<16 | (int)*(p_byte+2)<<8 | *(p_byte+3))
#define NVRAM_NUM_SPARE_BYTES_GLOBAL_SEARCH_HISTORY     (6)
/* NVRAM storage audio delay conversion unit. 1Unit ==> 5milliseconds */
#define NVRAM_AUDIO_DELAY_CONVERSION_UNIT       (5)

/*Broadcaster BISS keys to be listed always before the User Eidted BISS keys in NVRAM.This is a restriction */
#if (EPGE_NV_BISS_START_USER_INDEX)
#define BISS_MAX_BROADCASTER_ENTRIES (EPGE_NV_BISS_START_USER_INDEX)
#else
#define BISS_MAX_BROADCASTER_ENTRIES (EPGE_NV_MAX_BISS_WORDS)
#endif

/*********************************************ZAPPER**********************************************
* Projects which doesnot have  SUBSCRIPTION_HISTORY enabled, TOTAL_BOOKED_PROGRAMS_IN_NVRAM is equal to
* EPGE_NV_NUM_BOOKED_PROGRAMS_HISTORY, and Project which has SUBSCRIPTION_HISTORY enabled,
* TOTAL_BOOKED_PROGRAMS_IN_NVRAM is equal to EPGE_NV_NUM_BOOKED_PROGRAMS_HISTORY +
* EPGE_NV_NUM_ALLOWED_SUBSCRIPTION_BOOKINGS
**************************************************************************************************/
#ifdef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
#define TOTAL_BOOKED_PROGRAMS_IN_NVRAM (EPGE_NV_NUM_BOOKED_PROGRAMS_IN_NVRAM + EPGE_NV_NUM_ALLOWED_SUBSCRIPTION_BOOKINGS)
#define TOTAL_BOOKED_PROGRAMS_HISTORY  (EPGE_NV_NUM_BOOKED_PROGRAMS_HISTORY)

/* ********************************************PVR**********************************************
* Projects which doesnot have  SUBSCRIPTION_HISTORY enabled, TOTAL_BOOKED_PROGRAMS_HISTORY is equal to
* EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS, and Project which has SUBSCRIPTION_HISTORY enabled,
* TOTAL_BOOKED_PROGRAMS_HISTORY is equal to EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS +
* EPGE_NV_NUM_ALLOWED_SUBSCRIPTION_BOOKINGS
**************************************************************************************************/
#else
#define TOTAL_BOOKED_PROGRAMS_IN_NVRAM (EPGE_NV_NUM_BOOKED_PROGRAMS_IN_NVRAM)
#define TOTAL_BOOKED_PROGRAMS_HISTORY  (EPGE_NV_NUM_BOOKED_PROGRAMS_HISTORY + EPGE_NV_NUM_ALLOWED_SUBSCRIPTION_BOOKINGS)
#endif

/* ********************************************************************************************
* Projects which doesnot have  SUBSCRIPTION_HISTORY/GROUP_HISTORY enabled, TOTAL_CONTENT_IDENTIFIER is equal to 0,
* and Project which has SUBSCRIPTION_HISTORY/GROUP_HISTORY enabled, TOTAL_CONTENT_IDENTIFIER is equal to
*EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS + EPGE_NV_NUM_ALLOWED_SUBSCRIPTION_BOOKINGS
**************************************************************************************************/
#if defined (FEATURE_ENABLE_SUBSCRIPTION_HISTORY) || defined (FEATURE_ENABLE_GROUP_HISTORY)
#define TOTAL_CONTENT_IDENTIFIER (EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS + EPGE_NV_NUM_ALLOWED_SUBSCRIPTION_BOOKINGS)
#else
#define TOTAL_CONTENT_IDENTIFIER (0)
#endif

#define INVALID_CSB_RESET_DATE (0)

/* This defines number of supported front ends by the project */
#define MAX_SUPPORTED_FRONT_ENDS (2)

#define DEVICE_ID(lnb_mode) (lnb_mode-1)

/* Sufmode value for user profile settings */
typedef enum _SURF_MODE
{
    SURF_MODE_ALL   = 0x0000,
    SURF_MODE_FAV   = 0x0001
} SURF_MODE;

#ifdef FEATURE_EPG_ADS
typedef enum _EPG_ADS_COMMIT_MASK
{
    BOOTUP_AD_CONFIG_MASK = 0x0001
}EPG_ADS_COMMIT_MASK;
#endif

/*!
*  @} @skip storage_nvram_functionality
*/


/*! @addtogroup storage_flash_functionality
*
* @{
*/

/*!
*  @} @skip storage_flash_functionality
*/

typedef enum _E_NVRAM_ITEM_ID
{
    E_NV_HEADER_INFO = 0,             /*  0 */
    E_NV_GENERAL_SETTINGS,            /*  1 */
    E_NV_ACTIVE_USER,                 /*  2 */
    E_NV_XTV_GENERAL_SETTINGS,        /*  3 */
    E_NV_DOLBY_DIGITAL_SETTINGS,      /*  4 */
    E_NV_LAST_TUNED_CHANNEL,          /*  5 */
    E_NV_ENTRY_POINT,                 /*  6 */
    E_NV_BLOCKED_CHANNEL,             /*  7 */
    E_NV_FAVORITE_CHANNEL,            /*  8 */
    E_NV_USER,                        /*  9 */
    E_NV_BOOKED_PROGRAM,              /* 10 */
    E_NV_CURRENCY_FORMAT,             /* 11 */
    E_NV_EPG_BUFFER,                  /* 12 */
    E_NV_LNB_CONFIG,                  /* 13 */
    E_NV_NETWORK_CONFIG,              /* 14 */
    E_NV_NETWORK_INFO,                /* 15 */
    E_NV_OTHER_NETWORK_SERVICE_INFO,  /* 16 */
    E_NV_SCART_SETTINGS,              /* 17 */
    E_NV_HD_SETTINGS,                 /* 18 */
    E_NV_SATCR_CONFIG,                /* 19 */
    E_NV_AUDIO_CONTROL,               /* 20 */
    E_NV_IPCONFIG_CONTROL,            /* 21 */
    E_NV_AUTO_STANDBY_SETTINGS,       /* 22 */
    E_NV_REMOTE_BOOKING,              /* 23 */
    E_NV_PPCCONFIG_PARAMS,            /* 24 */
    E_NV_BOOKED_PROGRAM_HISTORY,      /* 25 */
    E_NV_BISS_CONFIG,                 /* 26 */
    E_NV_DU_CFG,                      /* 27 */
    E_NV_CALLER_ID,                   /* 28 */
    E_NV_DU_DIAGNOSTICS,              /* 29 */
    E_NV_CARD_SLOT_PPVDATA,           /* 30 */
    E_NV_USER_MONITORING,             /* 31 */
    E_NV_HOME_TS_REF,                 /* 32 */
    E_NV_PIN_CONTROL,                 /* 33 */
    E_NV_SECONDARY_PIN_CONTROL,       /* 34 */
    E_NV_OCT_SERVER_INFO,             /* 35 */
    E_NV_STORAGE_DEVICE_INFO,         /* 36 */
    E_NV_THEME_INFO,                  /* 37 */
    E_NV_SCREENSAVER_SETTINGS,        /* 38 */
    E_NV_STORAGE_DEVICE_CONTROL,      /* 39 */
    E_NV_FRONT_END_TYPE,              /* 40 */
    E_NV_PSB_SETTINGS,                /* 41 */
    E_NV_NIT_PASSPHRASE,              /* 42 */
    E_NV_BAT_PASSPHRASE,              /* 43 */
    E_NV_AUTOFAV_SUPPRESSED_SVCS,     /* 44 */
    E_NV_AUTOFAV_SUPPRESSED_GENRES,   /* 45 */
    E_NV_RETURNPATH_CONFIG,           /* 46 */
    E_NV_REGION_INFO,                 /* 47 */
    E_NV_USER_PROFILE,                /* 48 */
    E_NV_STARTUP_SERVICE,             /* 49 */
    E_NV_MEDIA_CONTROL,               /* 50 */
    E_NV_EPG_SRV_LIST_INFO,           /* 51 */
    E_NV_GLOBAL_SEARCH_HISTORY,       /* 52 */
    E_NV_SUBSCRIPTION_EXPIRATION_INFO,/* 53 */
    E_NV_GIRGIT_EMM_CFG,              /* 54 */
    E_NV_PROFILE_SERVICE_LIST,        /* 55 */
    E_NV_AUTOFAV_CONFIG,              /* 56 */
    E_NV_UPNP_DEVICE_SETTINGS,        /* 57 */
    E_NV_WIFI_INFORMATION,            /* 58 */
    E_NV_DATA_CORRUPTION,             /* 59 */
    E_NV_PREPAID_SERVICE_EXPIRATION_INFO,   /* 60 */
    E_NV_WISH_LIST,                         /* 61 */
    E_NV_GENERAL_SETTINGS_EX,               /* 62 */
    E_NV_CUG_EPG_INFO,                      /* 63 */
    E_NV_SERVER_URL_INFO,                   /* 64 */
    E_NV_FRONTEND_CONFIGURATION,            /* 65 */
    E_NV_CUSTOM_OSD_SETTINGS,               /* 66 */
    E_NV_APP_MENU_BLOCK_CONFIG,             /* 67 */
    E_NV_ACTIVE_VIDEO_OUTPUT_PORT,          /* 68 */
    E_NV_PLAYBACK_CONTROL,                  /* 69 */
    E_NV_SYSTEM_SETTINGS,                   /* 70 */
    E_NV_LNB_CONNECTION_CONFIG,             /* 71 */
    E_NV_EPG_ADS_CONFIG,                    /* 72 */
    E_NV_ACCOUNT_BALANCE_INFO,              /* 73 */
    E_NV_UNIFIED_CONTENT_IDENTIFIER,        /* 74 */
    E_NV_CUSTOM_SERVICE,                    /* 75 */
    E_NV_BOX_PURCHASE_MODE,                 /* 76 */
    E_NV_SD_OSD_SAFE_AREA,                  /* 77 */
    E_NV_REMINDER_ATTRIBUTES,               /* 78 */
    E_NV_STARTUP_SERVICE_EX,                /* 79 */
    E_NV_TIME_BASED_BLOCK_CONFIG,           /* 80 */
    E_NV_PPV_CONFIGURATION,                 /* 81 */
    E_NV_SKIPPED_CHANNEL,                   /* 82 */
    E_NV_DYNAMIC_FONT_DOWNLOAD_CONFIG,      /* 83 */
    E_NV_NETWORK_CONNECTION_PATH,           /* 84 */
    E_NV_CRITICAL_ERROR,                    /* 85 */
    E_NV_MEDIASERVER_SETTINGS,              /* 86 */
    E_NV_WISH_LIST_EX,                      /* 87 */
    E_NV_EPG_PREF_LANG_SETTINGS,            /* 88 */
    E_NV_STARTUP_SERVICE_REF,               /* 89 */
    E_NV_PBIT_DC_VIDEO_MODE,                /* 90 */
    E_NV_STARTUP_SERVICE_ENABLE_STATUS,     /* 91 */
    E_NV_PRIMETIME_SETTINGS,                /* 92 */
    E_NV_ACCOUNT_BALANCE_INFO_EX,           /* 93 */
    E_NV_EDID_CONFIG,                       /* 94 */
    E_NV_BOOTUP_AD_CONFIG,                  /* 95 */
    E_NV_PIP_SETTINGS,                      /* 96 */
    E_NV_PARENTAL_SETTINGS,                 /* 97 */
    E_NV_SATCR_EXTENDED_SETTINGS,           /* 98 */
    E_NV_INSTALLATION_MODE,                 /* 99 */
    E_NV_BT_ADAPTER_DEVICE_SETTINGS,        /* 100 */
    E_NV_RECOMMENDATION_SETTINGS,           /* 101 */
    E_NV_EULA_SETTINGS,                     /* 102 (EULA - End User Licence Aggrement) */
    E_NV_MOCA_SETTINGS,                     /* 103 */
    E_NV_NUANCE_SETTINGS,                   /* 104 */
    E_NV_LOW_BALANCE_INFO,                  /* 105 */
    E_NV_ADULT_FILTERING_SETTINGS,          /* 106 */
    E_NV_HOUSEHOLD_INFO,                    /* 107 */
    E_NV_BLOCKED_SERVICE_CATEGORY,          /* 108 */
    E_NV_IPC_SW_IMAGE_INFO,                 /* 109 */
    E_NV_WIFI_AP_SETTINGS,                  /* 110 */
    E_NV_LOCAL_PVR_INFO,                    /* 111 */
    E_NV_ODU_REPROGRAM_INFO,                /* 112 */
    E_NV_DAI_INFO,                          /* 113 */ /* Dynamic Ad Insertion Information */
    E_NV_OAUTH_INFO,                        /* 114 */ /* OAuth2 based authentication Info */
    E_NV_QRCODE_URL_INFO,                   /* 115 */
    E_NV_RTN_INFO,                          /* 116 */
    E_NV_DCSS_LNB_INFO,                     /* 117 */
    E_NV_ON_SCREEN_LANGUAGE,                /* 118 */
    E_NV_PERIODIC_REBOOT_INFO,              /* 119 */
    E_NV_NOSIGNAL_DESC_DATA,                /* 120 */
    E_NV_CHANNEL_SEG_INFO,                  /* 121 */
    /* Note: Please add the newly added NVRAM ITEM to reset_Items list
       in Client.c, if it has to be reset when JEPG calls
       PersistentStoreManager :: resetSettings() with NvramItemType.NV_ALL_ITEM.
    */

    /*
     * used for nvram reset values - to tell "Do full reset" *
     * !!!ALL NEW NVRAM ITEM ID SHOULD BE ADDED BEFORE NV_ALL_ITEM!!!
     */
/*******************************************************************************/
/******************** ALWAYS INSERT NEW ITEMS ON TOP OF THIS ********************/
/*******************************************************************************/
    E_NV_HDMI_CEC_SETTINGS,                  /* 122 */
    E_NV_PAIT_TRANSPONDER_LIST_UPDATE_VERSION_INFO,             /* 123 */
    E_NV_ALL_ITEM,                          /* 124 */
    E_NV_LAST_ITEM_ID  = 0xFF
} E_NVRAM_ITEM_ID;

/* All Item is defined for natpersistantstore because there is difference
   is Constant defined in java and Enums of nvram item in TLV */
#define TLV_NV_ALL_ITEM                 (E_NV_ALL_ITEM + 4)

/* Constant to specify - reset all field in an Nvram item*/
#define E_NV_ALL_FIELD_MASK             (0xFFFFFFFF)
#define NV_ALL_FIELD_MASK               (E_NV_ALL_FIELD_MASK)

/* Constant to specify nvram item id of core */
typedef enum _E_NVRAM_CORE_ITEM_ID
{
    E_NV_CORE_GENERAL_SETTINGS     = 0xFF00,
    E_NV_CORE_MODEM_SETTINGS,     /* 0xFF01 */

    /* !!ALL NEW NVRAM CORE ITEM ID SHOULD BE ADDED BEFORE NV_CORE_MAX_ITEM!!!*/
    E_NV_CORE_MAX_ITEM
} E_NVRAM_CORE_ITEM_ID;

#define NV_CORE_GENERAL_SETTINGS        (E_NV_CORE_GENERAL_SETTINGS)
#define NV_CORE_MODEM_SETTINGS          (E_NV_CORE_MODEM_SETTINGS)

/* Total number core nvram item */
#define E_NV_CORE_TOTAL_ITEM            (E_NV_CORE_MAX_ITEM - E_NV_CORE_GENERAL_SETTINGS)

/* kept out of enum values, so that it will be clear that it will not hold any nvram memory */
#define E_NV_MAX_ITEM                   (E_NV_ALL_ITEM + E_NV_CORE_TOTAL_ITEM + 1)

/****************************************************************/
/*enum is added to give field mask for individual audio outputs */
/******************************Just try**************************/
typedef enum _E_NVRAM_DOLBY_DIGITAL_SETTINGS_FIELD_MASK
{
    E_NV_DOLBY_DIGITAL_SETTINGS_IEC958_FIELD_MASK           =0x00000001,
    E_NV_DOLBY_DIGITAL_SETTINGS_HDMI_FIELD_MASK             =0x00000002
}E_NVRAM_DOLBY_DIGITAL_SETTINGS_FIELD_MASK;
/******************************************************************/


/* Constant to specify individual field reset in general settings structure */
typedef enum _E_NVRAM_GENERAL_SETTINGS_FIELD_MASK
{
    E_NV_GS_ENTRY_POINT_FIELD_MASK              = 0x00000001,
    E_NV_GS_LOCAL_TIME_OFFSET_FIELD_MASK        = 0x00000002,
    E_NV_GS_BANNER_TIMEOUT_FIELD_MASK           = 0x00000004,
    E_NV_GS_BOOKED_PROG_ALERT_TIME_FIELD_MASK   = 0x00000008,
    E_NV_GS_BOX_LANG_FIELD_MASK                 = 0x00000010,
    E_NV_GS_BOOKED_PROG_AUTO_TUNE_FIELD_MASK    = 0x00000020,
    E_NV_GS_NO_SUBT_ON_SAME_AUDIO_FIELD_MASK    = 0x00000040,
    E_NV_GS_URGENT_MAIL_ON_FIELD_MASK           = 0x00000080,
    E_NV_GS_REGION_ID_FIELD_MASK                = 0x00000100,
    E_NV_GS_BROADCASTER_NW_ID_FIELD_MASK        = 0x00000200,
    E_NV_GS_PPVPWD_ON_FIELD_MASK                = 0x00000400,
    E_NV_GS_CURRENCY_FORMAT_NUM_FIELD_MASK      = 0x00000800,
    E_NV_GS_VIDEO_DISPLAY_MODE_FIELD_MASK       = 0x00001000,       /* DISPLAY_MODE => LETTERBOX, PILLAR BOX, etc.,*/
    E_NV_GS_BOUQUET_ID_FIELD_MASK               = 0x00002000,
    E_NV_GS_SATCR_MODE_FIELD_MASK               = 0x00004000,       /* Ref DISEQC_SWITCH_MODE enum */
    E_NV_GS_NUM_OF_ACTIVE_LNB_FIELD_MASK        = 0x00008000,
    E_NV_GS_IR_UNIT_FIELD_MASK                  = 0x00010000,
    E_NV_GS_REMOTE_TV_ENABLED_FIELD_MASK        = 0x00020000,
    E_NV_GS_CORE_GS_FIELD_MASK                  = 0x00040000,
    E_NV_GS_EMM_BASED_BOUQUET_OFFSET_FIELD_MASK = 0x00080000,
    E_NV_GS_TOP_OF_SEARCH_HISTORY_MASK          = 0x00100000,
    E_NV_GS_AUDIO_ROUTING_FIELD_MASK            = 0x00200000,
    E_NV_GS_TV_TYPE_FIELD_MASK                  = 0x00400000,
    E_NV_GS_PIN_STATUS_FIELD_MASK               = 0x00800000,
    E_NV_GS_SVC_LIST_MODE_MASK                  = 0x01000000
} E_NVRAM_GENERAL_SETTINGS_FIELD_MASK;

/* Constant to specify individual field reset in xtv general settings structure */
typedef enum _E_NVRAM_XTV_GENERAL_SETTINGS_FIELD_MASK
{
    E_NV_XTV_GS_DISK_EVENT_DELETION_MODE_FIELD_MASK       = 0x00000001,
    E_NV_XTV_GS_RB_DURATION_FIELD_MASK                    = 0x00000002,
    E_NV_XTV_GS_START_GUARD_TIME_FIELD_MASK               = 0x00000004,
    E_NV_XTV_GS_END_GUARD_TIME_FIELD_MASK                 = 0x00000008,
    E_NV_XTV_GS_RB_START_TIME_FIELD_MASK                  = 0x00000010,
    E_NV_XTV_GS_RECORD_LATENCY_DURATION_FIELD_MASK        = 0x00000020,
    E_NV_XTV_GS_RECORD_TRANSFER_THRESHOLD_FIELD_MASK      = 0x00000040
} E_NVRAM_XTV_GENERAL_SETTINGS_FIELD_MASK;

typedef enum _E_NVRAM_HD_SETTINGS_FIELD_MASK
{
    E_NV_HD_SCREEN_OFFSET_FIELD_MASK            = 0x00000001,
    E_NV_HD_DISPLAY_FORMAT_FIELD_MASK           = 0x00000002,
    E_NV_HD_ASPECT_RATIO_FIELD_MASK             = 0x00000004,
    E_NV_HD_PORT_TYPE_FIELD_MASK                = 0x00000008,
    E_NV_HD_ACTIVE_VIDEO_MODE_FIELD_MASK        = 0x00000010
} E_NVRAM_HD_SETTINGS_FIELD_MASK;

/* Constant to specify individual field reset in core general settings */
typedef enum _E_NVRAM_CORE_GENERAL_SETTINGS_FIELD_MASK
{
    E_NV_CGS_PREFERRED_AUDIO_LANG_1_FIELD_MASK  = 0x00000001,
    E_NV_CGS_PREFERRED_AUDIO_LANG_2_FIELD_MASK  = 0x00000002,
    E_NV_CGS_PREFERRED_AUDIO_LANG_3_FIELD_MASK  = 0x00000004,
    E_NV_CGS_PREFERRED_SUBT_LANG_1_FIELD_MASK   = 0x00000008,
    E_NV_CGS_PREFERRED_SUBT_LANG_2_FIELD_MASK   = 0x00000010,
    E_NV_CGS_PREFERRED_SUBT_LANG_3_FIELD_MASK   = 0x00000020,
    E_NV_CGS_ASPECT_RATIO_FIELD_MASK            = 0x00000040,
    E_NV_CGS_COMPOSITE_VIDEO_OUTPUT_FIELD_MASK  = 0x00000080,
    E_NV_CGS_VOLUME_LEVEL_FIELD_MASK            = 0x00000100,
    E_NV_CGS_VIDEO_STANDARD_TYPE_MASK           = 0x00000200,
    E_NV_CGS_FREEZE_FRAME_MODE_FIELD_MASK       = 0x00000400,
    E_NV_CGS_AUDIO_PREFERENCE_MASK              = 0x00000800
} E_NVRAM_CORE_GENERAL_SETTINGS_FIELD_MASK;

typedef enum _E_NVRAM_USER_PROFILE_MASK
{
    E_NV_USER_PROFILE_SURFMODE_MASK             = 0x00000001,
    E_NV_USER_PROFILE_PARENTAL_RATING_MASK      = 0x00000002,
    E_NV_USER_PROFILE_VIEWING_START_TIME_MASK   = 0x00000004,
    E_NV_USER_PROFILE_VIEWING_DURATION_MASK     = 0x00000008
} E_NVRAM_USER_PROFILE_MASK;

/*This is required only for Non TLV mapper. Since This mapper might be using
the below(old) mask names in reset item list.
Once all the project will move to TLV these mask will be deleted */
typedef enum _NVRAM_GENERAL_SETTINGS_FIELD_MASK
{
    NV_GS_ENTRY_POINT_FIELD_MASK              = 0x00000001,
    NV_GS_LOCAL_TIME_OFFSET_FIELD_MASK        = 0x00000002,
    NV_GS_BANNER_TIMEOUT_FIELD_MASK           = 0x00000004,
    NV_GS_BOOKED_PROG_ALERT_TIME_FIELD_MASK   = 0x00000008,
    NV_GS_BOX_LANG_FIELD_MASK                 = 0x00000010,
    NV_GS_BOOKED_PROG_AUTO_TUNE_FIELD_MASK    = 0x00000020,
    NV_GS_NO_SUBT_ON_SAME_AUDIO_FIELD_MASK    = 0x00000040,
    NV_GS_URGENT_MAIL_ON_FIELD_MASK           = 0x00000080,
    NV_GS_REGION_ID_FIELD_MASK                = 0x00000100,
    NV_GS_BROADCASTER_NW_ID_FIELD_MASK        = 0x00000200,
    NV_GS_PPVPWD_ON_FIELD_MASK                = 0x00000400,
    NV_GS_CURRENCY_FORMAT_NUM_FIELD_MASK      = 0x00000800,
    NV_GS_VIDEO_DISPLAY_MODE_FIELD_MASK       = 0x00001000,       /* DISPLAY_MODE => LETTERBOX, PILLAR BOX, etc.,*/
    NV_GS_BOUQUET_ID_FIELD_MASK               = 0x00002000,
    NV_GS_SATCR_MODE_FIELD_MASK               = 0x00004000,       /* Ref DISEQC_SWITCH_MODE enum */
    NV_GS_NUM_OF_ACTIVE_LNB_FIELD_MASK        = 0x00008000,
    NV_GS_IR_UNIT_FIELD_MASK                  = 0x00010000,
    NV_GS_REMOTE_TV_ENABLED_FIELD_MASK        = 0x00020000,
    NV_GS_CORE_GS_FIELD_MASK                  = 0x00040000,
    NV_GS_EMM_BASED_BOUQUET_OFFSET_FIELD_MASK = 0x00080000,
    NV_GS_TOP_OF_SEARCH_HISTORY_MASK          = 0x00100000,
    NV_GS_AUDIO_ROUTING_FIELD_MASK            = 0x00200000,
    NV_GS_TV_TYPE_FIELD_MASK                  = 0x00400000,
    NV_GS_PIN_STATUS_FIELD_MASK               = 0x00800000
} NVRAM_GENERAL_SETTINGS_FIELD_MASK;

/* Constant to specify individual field reset in xtv general settings structure */
typedef enum _NVRAM_XTV_GENERAL_SETTINGS_FIELD_MASK
{
    NV_XTV_GS_DISK_EVENT_DELETION_MODE_FIELD_MASK       = 0x00000001,
    NV_XTV_GS_RB_DURATION_FIELD_MASK                    = 0x00000002,
    NV_XTV_GS_START_GUARD_TIME_FIELD_MASK               = 0x00000004,
    NV_XTV_GS_END_GUARD_TIME_FIELD_MASK                 = 0x00000008,
    NV_XTV_GS_RB_START_TIME_FIELD_MASK                  = 0x00000010,
    NV_XTV_GS_RECORD_LATENCY_DURATION_FIELD_MASK        = 0x00000020
} NVRAM_XTV_GENERAL_SETTINGS_FIELD_MASK;

typedef enum _E_NVRAM_ODU_REPROGRAM_INFO_FIELD_MASK
{
    E_NV_ODURP_DCSS_DATA_VERSION_FIELD_MASK = 0x00000001,
    E_NV_ODURP_ODU_VENDOR_TYPE_FIELD_MASK = 0x00000002,
    E_NV_ODURP_DCSS_LAST_SUCCESSFUL_STAGE_VERSION_FIELD_MASK = 0x00000004
}E_NVRAM_ODU_REPROGRAM_INFO_FIELD_MASK;


typedef enum _NVRAM_HD_SETTINGS_FIELD_MASK
{
    NV_HD_SCREEN_OFFSET_FIELD_MASK            = 0x00000001,
    NV_HD_DISPLAY_FORMAT_FIELD_MASK           = 0x00000002,
    NV_HD_ASPECT_RATIO_FIELD_MASK             = 0x00000004,
    NV_HD_PORT_TYPE_FIELD_MASK                = 0x00000008,
    NV_HD_ACTIVE_VIDEO_MODE_FIELD_MASK        = 0x00000010
} NVRAM_HD_SETTINGS_FIELD_MASK;

/* Constant to specify individual field reset in core general settings */
typedef enum _NVRAM_CORE_GENERAL_SETTINGS_FIELD_MASK
{
    NV_CGS_PREFERRED_AUDIO_LANG_1_FIELD_MASK  = 0x00000001,
    NV_CGS_PREFERRED_AUDIO_LANG_2_FIELD_MASK  = 0x00000002,
    NV_CGS_PREFERRED_AUDIO_LANG_3_FIELD_MASK  = 0x00000004,
    NV_CGS_PREFERRED_SUBT_LANG_1_FIELD_MASK   = 0x00000008,
    NV_CGS_PREFERRED_SUBT_LANG_2_FIELD_MASK   = 0x00000010,
    NV_CGS_PREFERRED_SUBT_LANG_3_FIELD_MASK   = 0x00000020,
    NV_CGS_ASPECT_RATIO_FIELD_MASK            = 0x00000040,
    NV_CGS_COMPOSITE_VIDEO_OUTPUT_FIELD_MASK  = 0x00000080,
    NV_CGS_VOLUME_LEVEL_FIELD_MASK            = 0x00000100,
    NV_CGS_VIDEO_STANDARD_TYPE_MASK           = 0x00000200,
    NV_CGS_FREEZE_FRAME_MODE_FIELD_MASK       = 0x00000400
} NVRAM_CORE_GENERAL_SETTINGS_FIELD_MASK;

typedef enum _NVRAM_USER_PROFILE_MASK
{
    NV_USER_PROFILE_SURFMODE_MASK             = 0x00000001,
    NV_USER_PROFILE_PARENTAL_RATING_MASK      = 0x00000002,
    NV_USER_PROFILE_VIEWING_START_TIME_MASK   = 0x00000004,
    NV_USER_PROFILE_VIEWING_DURATION_MASK     = 0x00000008
} NVRAM_USER_PROFILE_MASK;

typedef enum _NVRAM_UPNP_DEVICE_SETTINGS_FIELD_MASK
{
    E_NV_UPNP_ENABLED_SERVICES_FIELD_MASK              = 0x00000001,
    E_NV_UPNP_FRIENDLY_NAME_FIELD_MASK                 = 0x00000002
}NVRAM_UPNP_DEVICE_SETTINGS_FIELD_MASK;


typedef enum _NVRAM_BT_ADAPTER_DEVICE_SETTINGS_FIELD_MASK
{
    E_NV_BT_ADAPTER_ADDRESS_FIELD_MASK              = 0x00000001,
    E_NV_BT_ADAPTER_FRIENDLY_NAME_FIELD_MASK        = 0x00000002,
    E_NV_BT_ADAPTER_AUTO_CONNECT_FIELD_MASK        = 0x00000004
}NVRAM_BT_ADAPTER_DEVICE_SETTINGS_FIELD_MASK;

/* Constant to specify individual field reset in general settings ex structure */
typedef enum _E_NVRAM_GENERAL_SETTINGS_EX_FIELD_MASK
{
    E_NV_GSEX_SUBT_PREFERENCE_FIELD_MASK      = 0x00000001,
    E_NV_GSEX_SUBT_TYPE_PREFERENCE_FIELD_MASK = 0x00000002,
    E_NV_GSEX_PDL_PLAYBACK_SETTING_FIELD_MASK = 0x00000004,
    E_NV_GSEX_FRONTPANEL_DISPLAY_FIELD_MASK   = 0x00000008,
    E_NV_GSEX_USER_SETTINGS_UPDATE_EMM_ID_FIELD_MASK = 0x00000010,
    E_NV_GSEX_MASTER_LOCK_FIELD_MASK = 0x00000020,
    E_NV_GSEX_CLOUD_SYNC_FIELD_MASK = 0x00000040,
    E_NV_GSEX_EPG_TRANSPARENCY_LEVEL_FIELD_MASK = 0x00000080,
    E_NV_GSEX_HOMESCREEN_TIMEOUT_FIELD_MASK = 0x00000100,
    E_NV_GSEX_GEN_PURPOSE_FLAGS_FIELD_MASK = 0x00000200
} E_NVRAM_GENERAL_SETTINGS_EX_FIELD_MASK;

/*Each bit in 'cloud_sync_flag' field of general settings ex
 represents the sync status of a particular setting.*/
typedef enum _E_NVRAM_GSEX_CLOUD_SYNC_FIELD_BIT_MASK
{
    E_NV_GSEX_CS_UI_LANG_BIT_MASK               = 0x0001,
    E_NV_GSEX_CS_AUDIO_LANG_BIT_MASK            = 0x0002,
    E_NV_GSEX_CS_SUBTITLE_LANG_BIT_MASK         = 0x0004,
    E_NV_GSEX_CS_SUBTITLE_PRESENT_BIT_MASK      = 0x0008,
    E_NV_GSEX_CS_PARENTAL_RATING_BIT_MASK       = 0x0010,
    E_NV_GSEX_CS_FAVOURITE_CHANNEL_BIT_MASK     = 0x0020,
    E_NV_GSEX_CS_BLOCKED_CHANNEL_BIT_MASK       = 0x0040,
    E_NV_GSEX_CS_ADULT_FILTER_BIT_MASK          = 0x0080,
    E_NV_GSEX_CS_DEPLOYMENTMODE_BIT_MASK        = 0x0100,
    E_NV_GSEX_CS_PROFILE_BIT_MASK               = 0x0200
} E_NVRAM_GSEX_CLOUD_SYNC_FIELD_BIT_MASK;

/* Constant to specify individual field reset in Auto Standby Settings */
typedef enum _E_NVRAM_AUTO_STANDBY_SETTINGS_FIELD_MASK
{
    E_NV_AUTO_STANDBY_MODE_FIELD_MASK               = 0x00000001,
    E_NV_AUTO_STANDBY_START_TIME_FIELD_MASK         = 0x00000002,
    E_NV_AUTO_STANDBY_END_TIME_FIELD_MASK           = 0x00000004,
    E_NV_AUTO_STANDBY_INACTIVITY_PERIOD_FIELD_MASK  = 0x00000008,
    E_NV_AUTO_STANDBY_WARNING_PERIOD_FIELD_MASK     = 0x00000010
} E_NVRAM_AUTO_STANDBY_SETTINGS_FIELD_MASK;

/* Enumerations for auto tune option */
typedef enum _AUTO_TUNE_OPTION
{
    REMIND,     /* Show alert banner and wait for user action, remains in the same service on timeout */
    AUTO_TUNE,  /* Auto tune to the service to view the booked event */
    WAKEUP      /* Come out of standby and tune to the service to view the booked event */
} AUTO_TUNE_OPTION;

/* Component type while getting the preference language */
typedef enum _LANG_TYPE
{
    LANG_TYPE_AUDIO,
    LANG_TYPE_SUBTITLE
} LANG_TYPE;

/* Below list of property id are used to map the individual user profile
property */
typedef enum _USER_PROPERTY_ID
{
    PROPERTY_ID_SURF_MODE                  = 0,
    PROPERTY_ID_PARENTAL_RATING            = 1,
    PROPERTY_ID_VIEWING_START_TIME         = 2,
    PROPERTY_ID_VIEWING_DURATION           = 3,
    PROPERTY_ID_PROFILE_SERVICES           = 4,
    PROPERTY_ID_HOH_SUBTITLE_FLAG          = 5,
    PROPERTY_ID_SUBTITLE_LANG              = 6,
    PROPERTY_ID_SUBTITLE_DISPLAY_FLAG      = 7,
    PROPERTY_ID_BANNER_DISPLAY_TIMEOUT     = 8,
    PROPERTY_ID_REMINDER_NOTIFICATION_TIME = 9,
    PROPERTY_ID_TRICK_MODE_JUMP_DURATION   = 10,
    PROPERTY_ID_LAST
} USER_PROPERTY_ID;

/* Constant to specify individual field reset in Favorite channel structure */
typedef enum _E_NVRAM_FAVORITE_CHANNEL_FIELD_MASK
{
     E_NV_FV_USER_ID_FILED_MASK               = 0x00000001      /* This mask should be used only when projects are migrating from single user to multi user */
}E_NVRAM_FAVORITE_CHANNEL_FIELD_MASK;

/***
* End of TLV item declarations
**/

/**
* All the the Non TLV item should be defined here
**/
typedef enum _NVRAM_ITEM_ID
{
    NV_VERSION = 0,                 /*  0 */
    NV_GENERAL_SETTINGS,            /*  1 */
    NV_ACTIVE_USER,                 /*  2 */
    NV_XTV_GENERAL_SETTINGS,        /*  3 */
    NV_DOLBY_DIGITAL_SETTINGS,      /*  4 */
    NV_LAST_TUNED_CHANNEL,          /*  5 */
    NV_ENTRY_POINT,                 /*  6 */
    NV_BLOCKED_CHANNEL,             /*  7 */
    NV_FAVORITE_CHANNEL,            /*  8 */
    NV_USER,                        /*  9 */
    NV_BOOKED_PROGRAM,              /* 10 */
    NV_CURRENCY_FORMAT,             /* 11 */
    NV_EPG_BUFFER,                  /* 12 */
    NV_LNB_CONFIG,                  /* 13 */
    NV_NETWORK_CONFIG,              /* 14 */
    NV_NETWORK_INFO,                /* 15 */
    NV_OTHER_NETWORK_SERVICE_INFO,  /* 16 */
    NV_SCART_SETTINGS,              /* 17 */
    NV_HD_SETTINGS,                 /* 18 */
    NV_SPARE,                       /* 19 */
    NV_SATCR_CONFIG,                /* 20 */
    NV_AUDIO_CONTROL,               /* 21 */
    NV_IPCONFIG_CONTROL,            /* 22 */
    NV_AUTO_STANDBY_SETTINGS,       /* 23 */
    NV_REMOTE_BOOKING,              /* 24 */
    NV_PPCCONFIG_PARAMS,            /* 25 */
    NV_BOOKED_PROGRAM_HISTORY,      /* 26 */
    NV_LNB_CONFIGEX,                /* 27 */
    NV_BISS_CONFIG,                 /* 28 */
    NV_DU_CFG,                      /* 29 */
    NV_CALLER_ID,                   /* 30 */
    /* NV_CORE_MODEM_SETTINGS item has been moved to NVRAM_CORE_ITEM_ID structure,
    as NV_CORE_MODEM_SETTINGS item is Core related item id*/
    NV_DU_DIAGNOSTICS         = 32,
    NV_CARD_SLOT_PPVDATA,           /* 33 */
    NV_BOX_INFO,                    /* 34 */
    NV_USER_MONITORING,             /* 35 */
    NV_HOME_TS_REF,                 /* 36 */
    NV_PIN_CONTROL,                 /* 37 */
    NV_SECONDARY_PIN_CONTROL,       /* 38 */
    NV_OCT_SERVER_INFO,             /* 39 */
    NV_STORAGE_DEVICE_INFO,         /* 40 */
    NV_THEME_INFO,                  /* 41 */
    NV_SCREENSAVER_SETTINGS,        /* 42 */
    NV_STORAGE_DEVICE_CONTROL,      /* 43 */
    NV_FRONT_END_TYPE,              /* 44 */
    NV_PSB_SETTINGS,                /* 45 */
    NV_NIT_PASSPHRASE,              /* 46 */
    NV_BAT_PASSPHRASE,              /* 47 */
    NV_AUTOFAV_SUPPRESSED_SVCS,     /* 48 */
    NV_AUTOFAV_SUPPRESSED_GENRES,   /* 49 */
    NV_RETURNPATH_CONFIG,           /* 50 */
    NV_REGION_INFO,                 /* 51 */
    NV_USER_PROFILE,                /* 52 */
    NV_STARTUP_SERVICE,             /* 53 */
    NV_MEDIA_CONTROL,               /* 54 */
    NV_EPG_SRV_LIST_INFO,           /* 55 */
    NV_GLOBAL_SEARCH_HISTORY,       /* 56 */
    NV_SUBSCRIPTION_EXPIRATION_INFO,/* 57 */
    NV_GIRGIT_EMM_CFG,              /* 58 */
    NV_PROFILE_SERVICE_LIST,        /* 59 */
    NV_AUTOFAV_CONFIG,              /* 60 */
    /* NV_DLNA_SERVER_SETTINGS renamed to 'NV_UPNP_DEVICE_SETTINGS' as it is
     * commonly used for MRDVR & Comp. Device features
     * But Non-Tlv it is not implemented
     */
    NV_UPNP_DEVICE_SETTINGS,            /* 61 */
    NV_WIFI_INFORMATION,                /* 62 */
    NV_DATA_CORRUPTION,                 /* 63 */
    NV_PREPAID_SERVICE_EXPIRATION_INFO, /* 64 */
    NV_WISH_LIST,                       /* 65 */
    NV_GENERAL_SETTINGS_EX,             /* 66 */
    NV_CUG_EPG_INFO,                    /* 67 */
    NV_SERVER_URL_INFO,                 /* 68 */
    NV_FRONTEND_CONFIG,                 /* 69 */
    NV_CUSTOM_OSD_SETTINGS,             /* 70 */
    NV_APP_MENU_BLOCK_CONFIG,           /* 71 */
    NV_ACTIVE_VIDEO_OUTPUT_PORT,        /* 72 */
    NV_PLAYBACK_CONTROL,                /* 73 */
    NV_SYSTEM_SETTINGS,                 /* 74 */
    NV_LNB_CONNECTION_CONFIG,           /* 75 */
    NV_EPG_ADS_CONFIG,                  /* 76 */
    NV_ACCOUNT_BALANCE_INFO,            /* 77 */
    NV_UNIFIED_CONTENT_IDENTIFIER,      /* 78 */
    NV_CUSTOM_SERVICE,                  /* 79 */
    NV_BOX_PURCHASE_MODE,               /* 80 */
    NV_SD_OSD_SAFE_AREA,                /* 81 */
    NV_REMINDER_ATTRIBUTES,             /* 82 */
    NV_STARTUP_SERVICE_EX,              /* 83 */
    NV_TIME_BASED_BLOCK_CONFIG,         /* 84 */
    NV_PPV_CONFIGURATION,               /* 85 */
    NV_SKIPPED_CHANNEL,                 /* 86 */
    NV_DYNAMIC_FONT_DOWNLOAD_CONFIG,    /* 87 */
    NV_NETWORK_CONNECTION_PATH,         /* 88 */
    NV_CRITICAL_ERROR,                  /* 89 */
    NV_MEDIASERVER_SETTINGS,            /* 90 */
    NV_WISH_LIST_EX,                    /* 91 */
    NV_EPG_PREF_LANG_SETTINGS,          /* 92 */
    NV_STARTUP_SERVICE_REF,             /* 93 */
    NV_PBIT_DC_VIDEO_MODE,              /* 94 */
    NV_STARTUP_SERVICE_ENABLE_STATUS,   /* 95 */
    NV_PRIMETIME_SETTINGS,              /* 96 */
    NV_ACCOUNT_BALANCE_INFO_EX,         /* 97 */
    NV_EDID_CONFIG,                     /* 98 */
    NV_BOOTUP_AD_CONFIG,                /* 99 */
    NV_PIP_SETTINGS,                    /* 100 */
    NV_PARENTAL_SETTINGS,               /* 101 */
    NV_SATCR_EXTENDED_SETTINGS,         /* 102 */
    NV_INSTALLATION_MODE,               /* 103 */
    NV_BT_ADAPTER_DEVICE_SETTINGS,      /* 104 */
    NV_RECOMMENDATION_SETTINGS,         /* 105 */
    NV_EULA_SETTINGS,                   /* 106 (EULA - End User Licence Aggrement) */
    NV_MOCA_SETTINGS,                   /* 107 */
    NV_NUANCE_SETTINGS,                 /* 108 */
    NV_LOW_BALANCE_INFO,                /* 109 */
    NV_ADULT_FILTERING_SETTINGS,        /* 110 */
    NV_HOUSEHOLD_INFO,                 /* 111 */
    NV_BLOCKED_SERVICE_CATEGORY,        /* 112 */
    NV_IPC_SW_IMAGE_INFO,               /* 113 */
    NV_WIFI_AP_SETTINGS,                /* 114 */
    NV_LOCAL_PVR_INFO,                  /* 115 */
    NV_ODU_REPROGRAMMING_INFO,          /* 116 */
    NV_DAI_INFO,                        /* 117 */
    NV_OAUTH_INFO,                      /* 118 */
    NV_QRCODE_URL_INFO,                 /* 119 */
    NV_RTN_INFO,                        /* 120 */
    NV_DCSS_LNB_INFO,                   /* 121 */
    NV_ON_SCREEN_LANGUAGE,              /* 122 */
    NV_PERIODIC_REBOOT_INFO,            /* 123 */
    NV_NOSIGNAL_DESC_DATA,              /* 124 */
    NV_CHANNEL_SEG_INFO,                /* 125 */

 /* Note: Please add the newly added NVRAM ITEM to reset_Items list
       in Client.c, if it has to be reset when JEPG calls PersistentStoreManager :: resetSettings()
       with NvramItemType.NV_ALL_ITEM.
    */

    /*
     * used for nvram reset values - to tell "Do full reset" *
     * !!!ALL NEW NVRAM ITEM ID SHOULD BE ADDED BEFORE NV_ALL_ITEM!!!
     */
/*******************************************************************************/
/******************** ALWAYS INSERT NEW ITEMS ON TOP OF THIS ********************/
/*******************************************************************************/
    NV_HDMI_CEC_SETTINGS,                    /* 126 */
    NV_PAIT_TRANSPONDER_LIST_UPDATE_VERSION_INFO,               /* 127 */
    NV_ALL_ITEM,                        /* 128 */
    NV_LAST_ITEM_ID  = 0xFF
} NVRAM_ITEM_ID;

/* kept out of enum values, so that it will be clear that it will not hold any nvram memory */
#define NV_MAX_ITEM         (NV_ALL_ITEM + E_NV_CORE_TOTAL_ITEM + 1)

/*==========================================================*/
/*          General Typedefs and Enums                      */
/*==========================================================*/

typedef enum
    _LNB_DEVICE
    {
        UNIVERSAL       = 1,
        SATCR_DEVICE_1,
        SATCR_DEVICE_2,
        DISEQC,
        SWM,
        NOTCONNECTED,
        SUPER_LNB_DEVICE,
        SUPER_SATCR_EN50607,
        DEVICE_NONE
    }LNB_DEVICE;

typedef enum
{
    /* 0 */ STORAGE_DIGITAL_AUDIO_DEVICE_IEC958,
    /* 1 */ STORAGE_DIGITAL_AUDIO_DEVICE_HDMI
}STORAGE_DIGITAL_AUDIO_DEVICE;

typedef enum _FRONTEND_CONFIG_TYPE
{
    FRONTEND_CONFIG_TYPE_STORED = 1, /* Engine updates front end with Middleware and NVRAM*/
    FRONTEND_CONFIG_TYPE_UPDATED = 2 /* Engine updates front end with Middleware */
} FRONTEND_CONFIG_TYPE;

typedef enum _PIN_CONTROL_ITEM_ID
{
    STB_PIN                     = 0,
    EXPLICIT_PIN                = 1,
    PIN_CONTROL_ITEM_ID_MAX
} PIN_CONTROL_ITEM_ID;

typedef enum _PIN_CONTROL_TYPE
{
    PIN_TYPE_CARD     = 0,
    PIN_TYPE_ADULT    = 1,
    PIN_TYPE_MAX
} PIN_CONTROL_TYPE;

/* below enum values should be same as appengine Diseqc configuration */
typedef enum
    _DISEQC_MODE_VALUE
{
    DISEQC_MODE_VALUE_A = 0,
    DISEQC_MODE_VALUE_B = 1,
    DISEQC_MODE_VALUE_C = 2,
    DISEQC_MODE_VALUE_D = 3,
    DISEQC_MODE_VALUE_NONE        = 4,
    DISEQC_MODE_TONEBURST_VALUE_A = 5,
    DISEQC_MODE_TONEBURST_VALUE_B = 6
} DISEQC_MODE_VALUE;

/* Below enum values are used to set the client configuration during bootup by apptask*/
typedef enum _STORARE_CONFIG_PARAM_MASK
{
    STORAGE_REC_SOFTWARE_ID = 0
}STORARE_CONFIG_PARAM_MASK;

/** below Enum value has to be sync with xtvsim module booking type **/
typedef enum _STORAGE_XTV_BOOKING_TYPE
{
    STORAGE_XTV_BOOKING_TYPE_LEGACY_VOD                   = 0,
    STORAGE_XTV_BOOKING_TYPE_SCHEDULE_RECORD              = 1,
    STORAGE_XTV_BOOKING_TYPE_MANUAL_RECORD                = 2,
    STORAGE_XTV_BOOKING_TYPE_SCHEDULE_REMIND              = 3,
    STORAGE_XTV_BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND    = 4,
    STORAGE_XTV_BOOKING_TYPE_LIVE                         = 5,
    STORAGE_XTV_BOOKING_TYPE_SERIES                       = 6,
    STORAGE_XTV_BOOKING_TYPE_XPUSH                        = 7,
    /* PDL Changes */
    STORAGE_XTV_BOOKING_TYPE_CONTENT_DOWNLOAD             = 8,
    /* PDL Changes - END */
    STORAGE_XTV_BOOK_FOR_HISTORY                          = 9,
    STORAGE_XTV_BOOKING_TYPE_REMOTE_BOOK_RECORD           = 10,
    STORAGE_XTV_BOOKING_TYPE_VOD                          = 11,
    STORAGE_XTV_BOOKING_TYPE_REMOTE_BOOK_REMIND           = 12,
    STORAGE_XTV_BOOKING_TYPE_REMOTE_BOOK_CONTENT_DOWNLOAD = 13,
    STORAGE_XTV_BOOKING_TYPE_GROUP                        = 14,
    STORAGE_XTV_BOOKING_TYPE_BUY_TO_OWN                   = 15,
    STORAGE_XTV_BOOKING_TYPE_GROUP_BUY_TO_OWN             = 16,
    STORAGE_XTV_BOOKING_TYPE_GROUP_ISU                    = 17,
    STORAGE_XTV_BOOKING_TYPE_UNKNOWN                      = 0xFFFE
} STORAGE_XTV_BOOKING_TYPE;

typedef enum _STORAGE_SERVER_TYPE
{
    SERVER_TYPE_APPLICATION_SERVER = 0x00,
    SERVER_TYPE_GPRS_AUTHENTICATION_SERVER = 0x01,
    SERVER_TYPE_INVALID_SERVER
}STORAGE_SERVER_TYPE;

/* Constant to specify individual field reset in Playback Control settings structure */
typedef enum _E_NVRAM_PLAYBACK_CONTROL_SETTINGS_FIELD_MASK
{
    E_NV_PC_JUMP_OFFSET_DURATION_FIELD_MASK              = 0x00000001,
    E_NV_PC_TRICKPLAY_BANNER_TIMEOUT_FIELD_MASK       = 0x00000002
} E_NVRAM_PLAYBACK_CONTROL_SETTINGS_FIELD_MASK;

/* Constant to specify individual field reset in Passive Standby settings structure */
typedef enum _E_NVRAM_PASSIVE_STANDBY_SETTINGS_FIELD_MASK
{
    E_NV_PSB_ENABLED_FIELD_MASK              = 0x00000001,
    E_NV_PSB_ACTIVE_DURATION_FIELD_MASK      = 0x00000002
} E_NVRAM_PASSIVE_STANDBY_SETTINGS_FIELD_MASK;

/*  Below  declaration used for application to initialize the configuration during bootup*/
typedef struct _RESET_USER_PROFILE
{
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    BOOLEAN  user_profile_ID[SAFE_ARRAY_SIZE(EPGE_NV_NUM_USER_PROFILE)];
#else
    BOOLEAN  user_profile_ID[SAFE_ARRAY_SIZE(EPGE_NV_MAX_NUM_USERS)];
#endif
}RESET_USER_PROFILE;

typedef struct _NV_RESET_ITEM
{
    ULONG reset_item_id;
    ULONG field_reset_mask;
} NV_RESET_ITEM;

typedef struct _APPLICATION_NV_RESET_LIST
{
    USHORT max_reset_items;
    RESET_USER_PROFILE reset_profile_list;
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NV_RESET_ITEM nv_reset_item[E_NV_ALL_ITEM];
#else
    NV_RESET_ITEM nv_reset_item[NV_ALL_ITEM];
#endif
} APPLICATION_NV_RESET_LIST;

typedef struct _STORAGE_TIME_BASED_BLOCK_CONFIG
{
    UBYTE enabled;
    UBYTE block_mode;
    UBYTE recurrence_mode;
    UBYTE repeat_days;
    ULONG start_time;
    ULONG end_time;
}STORAGE_TIME_BASED_BLOCK_CONFIG;
#ifdef FEATURE_ACCOUNT_BALANCE
#ifdef EPGE_NV_ENABLE_ACCOUNT_BALANCE_EX
typedef struct _STORAGE_ACCOUNT_BALANCE_INFO_EX
{
    UBYTE byte0bit0[SAFE_ARRAY_SIZE(EPGE_NV_AB_BYTE0BIT0_SIZE)];
    UBYTE byte0bit1[SAFE_ARRAY_SIZE(EPGE_NV_AB_BYTE0BIT1_SIZE)];
    UBYTE byte0bit2[SAFE_ARRAY_SIZE(EPGE_NV_AB_BYTE0BIT2_SIZE)];
    UBYTE byte0bit3[SAFE_ARRAY_SIZE(EPGE_NV_AB_BYTE0BIT3_SIZE)];
    UBYTE byte0bit4[SAFE_ARRAY_SIZE(EPGE_NV_AB_BYTE0BIT4_SIZE)];
    UBYTE byte0bit5[SAFE_ARRAY_SIZE(EPGE_NV_AB_BYTE0BIT5_SIZE)];
    UBYTE byte0bit6[SAFE_ARRAY_SIZE(EPGE_NV_AB_BYTE0BIT6_SIZE)];
    UBYTE byte0bit7[SAFE_ARRAY_SIZE(EPGE_NV_AB_BYTE0BIT7_SIZE)];
    UBYTE byte1bit0[SAFE_ARRAY_SIZE(EPGE_NV_AB_BYTE1BIT0_SIZE)];
    UBYTE byte1bit1[SAFE_ARRAY_SIZE(EPGE_NV_AB_BYTE1BIT1_SIZE)];
    UBYTE byte1bit2[SAFE_ARRAY_SIZE(EPGE_NV_AB_BYTE1BIT2_SIZE)];
    UBYTE byte1bit3[SAFE_ARRAY_SIZE(EPGE_NV_AB_BYTE1BIT3_SIZE)];
    UBYTE byte1bit4[SAFE_ARRAY_SIZE(EPGE_NV_AB_BYTE1BIT4_SIZE)];
    UBYTE byte1bit5[SAFE_ARRAY_SIZE(EPGE_NV_AB_BYTE1BIT5_SIZE)];
    UBYTE byte1bit6[SAFE_ARRAY_SIZE(EPGE_NV_AB_BYTE1BIT6_SIZE)];
    UBYTE byte1bit7[SAFE_ARRAY_SIZE(EPGE_NV_AB_BYTE1BIT7_SIZE)];
}STORAGE_ACCOUNT_BALANCE_INFO_EX;
#endif
#endif

typedef struct _NVRAM_LOW_BALANCE_INFO
{
    UBYTE  _inuse_and_checksum;
    UBYTE bmail_read_status;
    UBYTE threshold_type;
    ULONG subscription_exp_date;
}NVRAM_LOW_BALANCE_INFO;

/*********** End of declaration used for application**********/

/* Structure to store / retrive the NVRAM format, update versions */
typedef struct _NVRAM_HEADER_INFO
{
    UBYTE _inuse_and_checksum;
    /*when any changed in structure and new structure is added */
    UBYTE format_version;
    /*this will changed when any no item got changed /deleted */
    UBYTE update_version;
    /*this will change when any item need to reset */
    UBYTE reset_version;
    /*this will change when any change in Header or TLV format */
    UBYTE tlv_version;
    UBYTE setup_done;
    /*this variable item is fixed it cannot be changed */
    UBYTE sw_version[SAFE_ARRAY_SIZE(EPGE_MAX_SW_VERSION_SIZE)];
    UBYTE prev_sw_version[SAFE_ARRAY_SIZE(EPGE_MAX_SW_VERSION_SIZE)];
} NVRAM_HEADER_INFO;

typedef struct _MAPPER_STRUCT_RESIZE_INFO
{
    USHORT	start_offset;
    UBYTE	raw_element_size;
    SHORT	num_elements_required;
    ULONG	default_value;
}MAPPER_STRUCT_RESIZE_INFO;

/* Structure to store / retrive the Theme information */
typedef struct _NVRAM_THEME_INFO
{
    /* in use bit used as read/write semaphore, checksum used to verify the data integrity */
    UBYTE       _inuse_and_checksum;
    /* Theme ID of currently loaded theme */
    ULONG       theme_id;
    /* Reserved bytes for future use */
    UBYTE       reserved_for_girgit[3];
} NVRAM_THEME_INFO;

typedef struct _DU_URI_INFO
{
    UBYTE uriLen;
    UBYTE URI[SAFE_ARRAY_SIZE(EPGE_NV_MAX_DU_URI_SIZE)];
} DU_URI_INFO;

typedef struct _DU_CFG
{
    ULONG  cfg_ver;
    UBYTE girgit_action;
    UBYTE update_mode;
    ULONG girgit_proj_id;
    ULONG girgit_proj_ver;
    ULONG start_date;
    ULONG end_date;
    UBYTE tuning_mode;

    union
    {
        ULONG linkage_id;
        SERVICE_REF ser_ref;
        DU_URI_INFO URI;
    } tuning_params;
} DU_CFG;

typedef struct _NVRAM_DU_CFG
{
    UBYTE _inuse_and_checksum ;
    ULONG curr_cfg_ver;
    ULONG new_cfg_ver;
    DU_CFG cfg;
    UBYTE reserved_for_girgit[10];
} NVRAM_DU_CFG;


typedef struct _NVRAM_DU_DIAGNOSTICS
{
    UBYTE _inuse_and_checksum ;
    ULONG curr_cfg_ver; /* Timestamp of the update*/
    UBYTE curr_girgit_action; /* Girgit action - can be load or remove */
    UBYTE curr_update_mode; /* Update mode - can be forced, standby/reboot or snooze */
    ULONG curr_start_date; /* Start date from which the update is valid */
    ULONG curr_end_date; /* End date till which the update is valid */
    UBYTE curr_tuning_mode; /* Tuning mode - can be through BAT/NIT linkage or direct service reference*/

    union
    {
        ULONG linkage_id; /* Linkage id using which EPG can get the service reference*/
        SERVICE_REF ser_ref; /* Direct Service Reference */
        DU_URI_INFO URI; /* uri location details where the DU files are present */
    } curr_tuning_params;
} NVRAM_DU_DIAGNOSTICS;

/* structure for nvram blocked programs */
typedef struct _NVRAM_BLOCKED_CHANNEL
{
    UBYTE  _inuse_and_checksum;
    USHORT pseudo_channel;
} NVRAM_BLOCKED_CHANNEL;

/* structure for nvram blocked programs */
typedef struct _NVRAM_SERVICE_CATEGORY
{
    UBYTE  _inuse_and_checksum;
    UBYTE  genre_list[SAFE_ARRAY_SIZE(EPGE_NV_MAX_GENRE_INFO_LENGTH)];
    UBYTE  genre_list_size;
    UBYTE  exclude;
    UBYTE  match_all;
} NVRAM_SERVICE_CATEGORY;

/* PERSISTENT_RETURNPATH_CONFIG */
typedef struct _PERSISTENT_RETURNPATH_CONFIG
{
    UBYTE  device_type;
    USHORT port_index;
} PERSISTENT_RETURNPATH_CONFIG;


/* HD Control Settings*/
typedef struct _PERSISTENT_HD_CONTROL
{
    USHORT    screen_horizontal_offset;
    USHORT    screen_vertical_offset;
} PERSISTENT_HD_CONTROL;

/* HD Port Settings*/
typedef struct _PERSISTENT_HD_PORT
{
    UBYTE  pref_res[SAFE_ARRAY_SIZE(EPGE_NV_MAX_USER_VIDEO_MODES)];
    UBYTE  active_video_mode;
    UBYTE  display_format;
    UBYTE  aspect_ratio;
    UBYTE  port_type;
    UBYTE  enabled;
    UBYTE  commit_mask;
} PERSISTENT_HD_PORT;

/* EPG service list  informations.*/
typedef struct _EPG_SERVICE_LIST_INFO
{
    UBYTE sort_type;
    UBYTE sort_order;
    UBYTE surf_mode;
} EPG_SERVICE_LIST_INFO;

/* structure for nvram EPG Buffer */
typedef struct _NVRAM_CUG_EPG_INFO
{
    UBYTE  _inuse_and_checksum ;

    /*closed user group EPG information received through EMM for Group ID */
    UBYTE  cug_epg_info[SAFE_ARRAY_SIZE(EPGE_NV_MAX_CUG_INFO_LENGTH)];
} NVRAM_CUG_EPG_INFO;

typedef struct _NVRAM_APP_MENU_BLOCK_CONFIG_
{
    UBYTE _inuse_and_checksum ;
    UBYTE block_state;  /*1 = blocked, 0 = unblocked */
    UBYTE block_menu_item_count;
    ULONG block_menu_item_id [SAFE_ARRAY_SIZE(EPGE_NV_MAX_DYNAMIC_BLOCK_MENU_ITEM_COUNT)];
} NVRAM_APP_MENU_BLOCK_CONFIG;

/* Structure to store / retrieve the system settings */
typedef struct _NVRAM_SYSTEM_SETTINGS
{
    UBYTE _inuse_and_checksum;

    UBYTE line_standard; /* Referring DEF_LINE_STD on Apisvm.h */
    UBYTE video_standard; /* Referring enum VIDEO_STANDARDS on type.h */

    ISO639 audio_language_1;
    ISO639 audio_language_2;
    ISO639 audio_language_3;

    ISO639 subtitle_language_1;
    ISO639 subtitle_language_2;
    ISO639 subtitle_language_3;

    /* 0 - FZ_FRAME; 1- FZ_BLACK; 2 - FZ_DEFAULT */
    UBYTE video_stop_mode;

    /* Settings related to Composite Video Output */
    UBYTE channel_number;
    UBYTE channel_mode; /* Referring enum CHANNEL_MODE on type.h */

    /* Volume level in percentage */
    BYTE volume_level;

    /* Audio preference by Language/type */
    UBYTE audio_preference;

} NVRAM_SYSTEM_SETTINGS;

/* Structure to store / retrieve the epg pref lang settings */
typedef struct _STORAGE_EPG_PREF_LANG_SETTINGS
{
    ISO639 epg_pref_language[SAFE_ARRAY_SIZE(EPGE_NV_MAX_EPG_PREF_LANG)];

} STORAGE_EPG_PREF_LANG_SETTINGS;

typedef struct _STORAGE_PARENTAL_SETTINGS
{
   UBYTE parental_rating;
} STORAGE_PARENTAL_SETTINGS;


#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
typedef enum _RESET_LIST
{
    RESET_LIST_NONE    = 0,
    RESET_LIST_PARTIAL
} RESET_LIST;
#endif /* FEATURE_EPGE_NVRAM_TLV_FORMAT */

/* NEW Structure to store / retrive the favourite channel */
typedef struct _NVRAM_FAVORITE_CHANNEL
{
    UBYTE _inuse_and_checksum;
    UBYTE user_id;
    USHORT pseudo_ch;
} NVRAM_FAVORITE_CHANNEL;

typedef enum _OCT_SERVER_TYPE
{
    SERVER_TYPE_OIG,
    SERVER_TYPE_PAS,
    SERVER_TYPE_SNTP,
    SERVER_TYPE_CMDC,
    SERVER_TYPE_SCGW,
    SERVER_TYPE_UPM,
    SERVER_TYPE_SAC_SCGW,/*This enum need to be used to get the SAC SCGW server info.*/
    SERVER_TYPE_ACS,     /*This is used to get the ACS server info*/
    SERVER_TYPE_TMS,     /*This is used to get the TMS server info*/
    SERVER_TYPE_CONNECTION_MANAGER,    /*This is used to get the Connection Manager server info*/
    SERVER_TYPE_RCMD,
    SERVER_TYPE_VCPWS, /* This is used to get VCPWS info */
    SERVER_TYPE_CSR,   /* Customer Support Representative server */
    SERVER_TYPE_INVALID
} OCT_SERVER_TYPE;

typedef struct _OCT_SERVER_INFO
{
    UBYTE serverName[SAFE_ARRAY_SIZE(EPGE_NV_MAX_SERVER_ADDRESS_LENGTH)];
    UBYTE portNumber[SAFE_ARRAY_SIZE(EPGE_NV_MAX_PORT_NUM_LENGTH)];
} OCT_SERVER_INFO;

typedef struct _NVRAM_SEARCH_HISTORY
{
    /*  InUseBit is used to find write fail in the middle ,
    checksum used to verify the data integrity  */
    UBYTE    _inuse_and_checksum;
    UBYTE    searched_string[SAFE_ARRAY_SIZE(EPGE_MAX_SEARCH_STRING_LEN)];
    UBYTE    country_of_production[SAFE_ARRAY_SIZE(EPGE_MAX_SEARCH_STRING_LEN)];
    UBYTE    broadcaster_name[SAFE_ARRAY_SIZE(EPGE_MAX_SEARCH_STRING_LEN)];
    ISO639    audio_language;
    ISO639    subtitle_language;
    ISO639    audio_or_subtitle_language;
    SERVICE_REF  serv_ref;
    ULONG    criteria;
    ULONG    source;
    ULONG    search_field;
    ULONG    start_time;
    ULONG    end_time;
    ULONG    catalogue_id;
    ULONG    classification_id;
    ULONG    poster_media_classification_id;
    ULONG    thumbnail_classification_id;
    ULONG    start_year_of_release;
    ULONG    end_year_of_release;
    ULONG    sort_order;
    ULONG    sort_type;
    ULONG    offer_id;
    ULONG    group_type;
    UBYTE    main_genre;
    UBYTE    sub_genre;
    UBYTE    min_parental_rating;
    UBYTE    max_parental_rating;
    UBYTE    max_star_rating;
    UBYTE    min_star_rating;
    UBYTE    content;
    UBYTE    is_collapse_enabled;
    UBYTE    is_subscription_entitlement_enabled;
    UBYTE    result_element_type;
    ULONG    item_type_mask;
    /* Spare bytes for future use */
    UBYTE   spare_bytes[NVRAM_NUM_SPARE_BYTES_GLOBAL_SEARCH_HISTORY];
} NVRAM_SEARCH_HISTORY;

typedef struct _NVRAM_PROFILE_SERVICE_LIST
{
    UBYTE   _inuse_and_checksum;
    UBYTE   user_id;
    USHORT  pseudo_ch[SAFE_ARRAY_SIZE(EPGE_NV_MAX_NUM_PROFILE_SERVICES)];
} NVRAM_PROFILE_SERVICE_LIST;

typedef struct _NVRAM_ITEM_DESCR
{
    NVRAM_ITEM_ID id;
    USHORT        size;
    USHORT        num_elements;
} NVRAM_ITEM_DESCR;


/* Structure to store / retrive the EPG settings */


typedef struct _NVRAM_CORRUPTION_INFO
{
    UBYTE _inuse_and_checksum;
    USHORT date;
    USHORT counter; /* Number of times corruption found */
} NVRAM_CORRUPTION_INFO;

/*Structure to store/retrieve the Wish list Item*/
typedef struct _NVRAM_WISH_LIST_ITEM
{
    UBYTE _inuse_and_checksum;
    UBYTE content_identifier[SAFE_ARRAY_SIZE(EPGE_NV_MAX_LOCATOR_URI_LENGTH)]; /* content Identifier */
} NVRAM_WISH_LIST_ITEM;

/*Structure to store/retrieve the Wish list Ext Item*/
typedef struct _NVRAM_WISH_LIST_EX_ITEM_
{
    UBYTE _inuse_and_checksum;
    UBYTE wishlist_type;
    /*Can be either content identifier or filter json string */
    UBYTE wishlist_data[SAFE_ARRAY_SIZE(EPGE_NV_MAX_WISH_LIST_EX_DATA_LENGTH)];
} NVRAM_WISH_LIST_EX_ITEM;

typedef struct _NVRAM_SERVER_URL_INFO
{
    UBYTE _inuse_and_checksum;
    UBYTE address_type;
    UBYTE ip_version;
    USHORT port_number;
    UBYTE url[SAFE_ARRAY_SIZE(EPGE_MAX_SERVER_URL_LEN)];
}NVRAM_SERVER_URL_INFO;

#ifdef FEATURE_GENERIC_QR_CODE_SUPPORT

typedef struct _NVRAM_QRCODE_URL_INFO
{
    UBYTE _inuse_and_checksum;
    UBYTE url[SAFE_ARRAY_SIZE(EPGE_MAX_QRCODE_URL_LEN)];
}NVRAM_QRCODE_URL_INFO;

#endif

typedef struct _MAPPER_STRUCT_ITEM_ARRAY_INFO
{
    USHORT *list_array;
    USHORT list_size; /*This is to handle reset case for arrays*/
} MAPPER_STRUCT_ITEM_ARRAY_INFO;

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT

typedef struct _NVRAM_RESET_SETTINGS
{
    ULONG reset_item_id;
    ULONG field_reset_mask;
    RESET_LIST reset_flag;
} NVRAM_RESET_SETTINGS;

typedef struct _NVRAM_LNB_CONFIG
{
    UBYTE   _inuse_and_checksum ;
    UBYTE   flag;                   /*polarisation_mode & invert and east west flag*/
    USHORT  lo1;                 /* in MHz */
    USHORT  lo2;                 /* higher frequency when tone enabled */
    USHORT  sw_point;            /* frequency to enable tone switching */
    USHORT  nw_id          ;
    UBYTE   diseqc_port_mapped ;
    UBYTE   lnb_22khz_tone;
    UBYTE  extended_info[EPGE_NV_LNB_CONFIG_SIZE];/* the number of extended bytes will be defined as \
                                        used according to the project requirement. The mask value will be client configrable*/
} NVRAM_LNB_CONFIG;

/* Structure for storage device */
typedef struct _NVRAM_STORAGE_DEVICE
{
    UBYTE _inuse_and_checksum;
    ULONG vendor_id;
    ULONG product_id;
    ULONG time;
} NVRAM_STORAGE_DEVICE;

#else /* FEATURE_EPGE_NVRAM_TLV_FORMAT */

typedef struct _NVRAM_LNB_CONFIG
{
    UBYTE       _inuse_and_checksum ;
    LNB_CONFIG  lnb                 ;
} NVRAM_LNB_CONFIG;

typedef struct _NVRAM_RESET_SETTINGS
{
    ULONG reset_item_id;
    ULONG field_reset_mask;

    /* This is to handle reset array of selected items in NV_ENTRY_POINT */
    MAPPER_STRUCT_ITEM_ARRAY_INFO *reset_item_list;
} NVRAM_RESET_SETTINGS;

typedef struct _NVRAM_FAVORITE_LIST
{
    UBYTE                   _inuse_and_checksum;
    NVRAM_FAVORITE_CHANNEL  fav_channel[SAFE_ARRAY_SIZE(EPGE_NV_MAX_FAV_SERVICES)];
} NVRAM_FAVORITE_LIST;

typedef struct _NVRAM_STORAGE_DEVICE
{
    ULONG vendor_id;
    ULONG product_id;
    ULONG time;
} NVRAM_STORAGE_DEVICE;

/* Structure to store / retrieve the BISS session words */

#endif /* FEATURE_EPGE_NVRAM_TLV_FORMAT */

typedef struct _NVRAM_LNB_CONNECTION_CONFIG
{
    UBYTE _inuse_and_checksum;
    UBYTE lnb_connection_type;
    UBYTE are_tuners_looped;
}NVRAM_LNB_CONNECTION_CONFIG;

typedef struct _MAPPER
{
    UBYTE	nvram_from_format_version;
    UBYTE	nvram_from_update_version;
    UBYTE	nvram_to_format_version;
    UBYTE	nvram_to_update_version;
    USHORT	nvram_item_id;
    UBYTE	map_event;
    UBYTE	nvram_map_type;
    USHORT	new_array_size;
    NVRAM_RESET_SETTINGS reset_items[NV_MAX_ITEM];
    NVRAM_ITEM_DESCR *nvram_description;
    MAPPER_STRUCT_RESIZE_INFO *struct_resize_info;
    MAPPER_STRUCT_ITEM_ARRAY_INFO *array_change_info;
}MAPPER;

typedef struct _NVRAM_VERSION
{
    UBYTE   _inuse_and_checksum;
    /* Used to reset to defaults on format version change */
    UBYTE   format_version;
    /* Used to reset required paramters to defaults on update version change */
    UBYTE   update_version;
    /* To store the setup status done or not */
    UBYTE   setup_done;
} NVRAM_VERSION;

typedef struct _BISS_CONFIG
{
    SERVICE_REF biss_serv_ref;
    UBYTE   biss_word[SAFE_ARRAY_SIZE(EPGE_NV_MAX_BISS_WORD_LENGTH)];
} BISS_CONFIG;

typedef enum _BISS_FILTER_MASK
{
    BISS_KEY_TYPE_BROADCASTED = 0x01,
    BISS_KEY_TYPE_USER_EDITED
}BISS_FILTER_MASK;

typedef struct _NVRAM_BISS_CONFIG
{
    UBYTE _inuse_and_checksum ;
    USHORT service_id;
    USHORT transport_stream_id;
    USHORT original_network_id;
    UBYTE biss_key_type;
    UBYTE biss_word[SAFE_ARRAY_SIZE(EPGE_NV_MAX_BISS_WORD_LENGTH)];
} NVRAM_BISS_CONFIG;

typedef struct _NVRAM_REMOTE_BOOK_CONFIG
{
    UBYTE _inuse_and_checksum;
    ULONG   cmd_id;
    USHORT  expiry_date;
} NVRAM_REMOTE_BOOK_CONFIG;


/* Structure to store / retrive the storage device data */
typedef struct _NVRAM_STORAGE_DEVICE_LIST
{
    UBYTE           _inuse_and_checksum;
    NVRAM_STORAGE_DEVICE    device[SAFE_ARRAY_SIZE(EPGE_NV_MAX_STORAGE_DEVICE)];
} NVRAM_STORAGE_DEVICE_LIST;

typedef struct _NVRAM_SUBSCRIPTION_EXPIRATION_INFO
{
    UBYTE _inuse_and_checksum;
    UBYTE feature_active;       /* Low balance feature active state. 1 == ACTIVE; 2 == INACTIVE.*/
    USHORT min_recharge_amount;
    UBYTE threshold_format;     /* 1 == Days;  2 == Balance amount*/
    USHORT warning_threshold;
    USHORT critical_threshold;
    USHORT time_of_day;          /* Time of day to show OSD. Format is 0800 for 8AM, 2000 for 8 PM*/
    USHORT periodicity;          /* Periodicity between OSDs. In minutes */
} NVRAM_SUBSCRIPTION_EXPIRATION_INFO;

#ifdef FEATURE_ACCOUNT_BALANCE
typedef struct _NVRAM_ACCOUNT_BALANCE_INFO
{
    UBYTE _inuse_and_checksum;
    ULONG balance_generation_date; /* date of account balance generation in MJD */
    ULONG previous_recharge_date; /* date of previous recharge in MJD */
    ULONG next_recharge_date; /* date of next recharge in MJD*/
    ULONG original_balance; /* account balance(corresponding to the balance_generation_date) as received in the EMM in local currency/Unique token value in terms of multiple currency support */
    ULONG daily_burn_rate; /* amount deducted per day in local currency/Unique token value in terms of multiple currency support */
    ULONG previous_recharge_amount; /* amount of previous recharge in local currency/Unique token value in terms of multiple currency support */
    ULONG monthly_rent; /* monthly rental in local currency/Unique token value in terms of multiple currency support */
} NVRAM_ACCOUNT_BALANCE_INFO;
#endif /* FEATURE_ACCOUNT_BALANCE */

typedef struct _STORAGE_NVRAM_REMINDER_ATTRIBUTES
{
    UBYTE consider_conflict_interval; /* value indicating to consider conflict interval */
    ULONG conflict_interval; /* Stored in secs*/
} STORAGE_NVRAM_REMINDER_ATTRIBUTES;

typedef struct _NVRAM_PREPAID_SERVICE_EXPIRATION
{
    UBYTE _inuse_and_checksum;
    ULONG start_date; /* Date and time on which the notification feature has to be started */
    UBYTE threshold_days; /* Number of days from the current date to the expiration date */
    UBYTE timeout; /* Number of seconds to keep the OSD after the information banner has disappeared */
    UBYTE periodicity; /* Days to wait before again displaying the on-screen notification */
} NVRAM_PREPAID_SERVICE_EXPIRATION;

/* Pin code overlay , used to verify password */
typedef union
{
    ULONG pincode_as_ulong;
    UBYTE pincode_as_byte_array[4];
} PINCODEOVERLAY;

/*It used to get the client configuared value and set with core to control
Image Constrain of high definition analogue component outputs */
typedef struct _CONSTRAIN_IMAGE_SIZE_PORT
{
    UBYTE   port;           /* Port to use such as HDMI_AV_PORT,DVI_AV_PORT,RGBHV_AV_PORT,YPrPb_AV_PORT or SD_AV_PORT */
    USHORT  horizontal;     /* Width of the constrain image size */
    USHORT vertical;        /* Height of the constrain image size */
} CONSTRAIN_IMAGE_SIZE_PORT;

typedef struct _CLIENT_SECONDARY_PIN_CONTROL_INFO
{
    UBYTE   password[NVRAM_MAX_PIN_LENGTH];
    UBYTE   pin_control_state;
} CLIENT_SECONDARY_PIN_CONTROL_INFO;

/* Structure to store / retrive the EPG settings */
typedef struct _NVRAM_GENERAL_SETTINGS
{
    UBYTE   _inuse_and_checksum;
    /* Bytes made reserved becoz startup_entry_point_index made to 2 bytes */
    UBYTE   reserved_byte;
    /* Local time offset in minutes */
    SHORT   local_time_offset           ;
    /* Banner time out in secs */
    USHORT  banner_timeout              ;
    /* Popup alert banner before specified time in secs */
    USHORT  booked_program_alert_time   ;
    /* Box Language */
    ISO639  box_language                ;
    /* auto tune option for booked programs */
    UBYTE   auto_tune_option            ;
    /* do / do not display subtitle when same lang audio is played */
    UBYTE   no_subtitles_on_same_audio  ;
    /* turn urgent mail icon on/off */
    UBYTE   urgent_mail_on              ;
    /* region id */
    USHORT  region_id                   ;
    /*broad caster network id*/
    USHORT  broadcaster_network_id;
    /* turn PPV password on/off */
    UBYTE   PPV_password_on             ;
    /* SLOT determining the current currency format */
    UBYTE   current_currency_format_num ;
    /*Current Display Type*/
    UBYTE   display_type;
    /* Bouquet ID */
    USHORT bouquet_id;
    /* LNBModeType */
    UBYTE   satcr_mode;
    /* Active number of LNB's */
    UBYTE   num_of_lnb_config;
    /* Active IR Unit */
    UBYTE   active_ir_unit;
    /* Remote TV */
    UBYTE   remote_tv_enabled;
    /* start header for FFS linked List */
    USHORT  ffs_list_start_index;
    /* bouquet offset used satellite migration */
    UBYTE   emm_based_bouquet_offset;
    /* index to maintain the top ogf the search index. */
    UBYTE top_of_search_history;
    /* Audio Routing */
    UBYTE   audio_routing;
    /* TV Type*/
    UBYTE   tv_type;
    /* Pin status of different use cases */
    UBYTE pin_status;
    /* Service list mode */
    UBYTE svc_list_mode;
    /* Index of the entry point to be considered at bootup for tuning */
    USHORT startup_entry_point_index;

    /* Spare bytes for future use */
    UBYTE   spare_bytes[NVRAM_NUM_SPARE_BYTES];
} NVRAM_GENERAL_SETTINGS;

/* Structure to store / retrive the EPG settings */
typedef struct _NVRAM_DOLBY_DIGITAL_SETTINGS
{
    UBYTE   _inuse_and_checksum         ;
    UBYTE   dolbyDigitalEnableStatus    ;
    UBYTE   dolbyDigitalOperationalMode ;
    UBYTE   audioOutputPreference       ;
} NVRAM_DOLBY_DIGITAL_SETTINGS;

/* Structure to store/restrieve the Last Tune Channel */
typedef struct _NVRAM_LAST_TUNED_CHANNEL
{
    UBYTE   _inuse_and_checksum ;
    /* the last tuned channel */
    USHORT  last_tuned_ch ;
    /* the last tuned original network channel */
    USHORT  last_tuned_broadcaster_network_ch   ;
} NVRAM_LAST_TUNED_CHANNEL;

/* structure for nvram blocked programs */
typedef struct _NV_XTV_GENERAL_SETTINGS
{
    UBYTE  _inuse_and_checksum          ;
    LONG    disk_event_deletion_mode    ;
    LONG    review_buffer_duration      ;
    LONG    start_guard_time            ;
    LONG    end_guard_time              ;
    USHORT  rb_start_time               ;
    LONG    record_latency_duration     ;
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    UBYTE   transfer_threshold          ;
#endif /* FEATURE_EPGE_NVRAM_TLV_FORMAT */
} NVRAM_XTV_GENERAL_SETTINGS;

/* Structure to store / retrive the favourite channel */
typedef struct _NVRAM_USER
{
    UBYTE _inuse_and_checksum ;
    /* favourite user name*/
    UBYTE           user_name[SAFE_ARRAY_SIZE(EPGE_NV_MAX_USER_NAME)];

    /* cloud profile id */
    UBYTE           cloud_profile_id[SAFE_ARRAY_SIZE(EPGE_NV_MAX_CLOUD_PROFILE_ID_SIZE)];

    /* avatar file name (profile media url) */
    UBYTE           avatar_file_name[SAFE_ARRAY_SIZE(EPGE_NV_MAX_AVATAR_FILE_NAME)];

    /* avatar id */
    UBYTE           avatar_id[SAFE_ARRAY_SIZE(EPGE_NV_MAX_AVATAR_ID)];
} NVRAM_USER;

/* Structure to store / retrive the favourite channel */
typedef struct _NVRAM_ACTIVE_USER
{
    UBYTE _inuse_and_checksum;
    /* active user id */
    USHORT user_id;
} NVRAM_ACTIVE_USER;

/* structure for nvram EPG Buffer */
typedef struct _NVRAM_EPG_BUFFER
{
    UBYTE  _inuse_and_checksum ;
    UBYTE  epg_buff ;
} NVRAM_EPG_BUFFER;

/* This structure holds the information needed to convert the ULONG price_value (from
NVRAM_BOOKED_PROGRAM) to a price string.
It is a copy of CURRENCY_FORMAT_DESCRIPTOR without the mantissa and
exponent which will have already been applied to the USHORT token price in getting a ULONG
price_value.
*/
typedef struct _NVRAM_CURRENCY_FORMAT
{
    UBYTE           _inuse_and_checksum;
    BYTE            decimal_places;
    UBYTE           thousands_char;
    UBYTE           decimal_char;
    UBYTE           pre_symbol[NVRAM_MAX_SYMBOL_CHARS];
    UBYTE           post_symbol[NVRAM_MAX_SYMBOL_CHARS];
} NVRAM_CURRENCY_FORMAT;

/* Structure to store / retrive the smart card PPV slot data */
/* Structure will be used to store PPV hsitory information along with BOOKED_PROGRAM structure in case of zapper boxes
and BOOKED_PROGRAM_HISTORY structure in case of PVR boxes.*/
typedef struct _NVRAM_CARD_SLOT_PPVDATA
{
    UBYTE       _inuse_and_checksum ;
    ULONG       purchase_date;
    ULONG       expiration_date;
    UBYTE        viewed_flag;
    UBYTE       reported_flag;
    UBYTE       card_slot_ref;
} NVRAM_CARD_SLOT_PPVDATA;

typedef struct _NVRAM_HOME_TS_REF
{
    UBYTE _inuse_and_checksum ;
    USHORT nw_id; /* HomeTS network id*/
    USHORT ts_id; /* HomeTS ts id*/
}NVRAM_HOME_TS_REF;

/* Structure to store / retreive the Pin control  */
typedef struct _NVRAM_PIN_CONTROL
{
    UBYTE   _inuse_and_checksum ;
    UBYTE   num_tries_left; /*number of tries left for PIN entry*/
    UBYTE   num_time_left;  /*number of minutes left for blocking the PIN entry*/
} NVRAM_PIN_CONTROL;


typedef struct _NVRAM_SECONDARY_PIN_CONTROL
{
    UBYTE   _inuse_and_checksum;
    UBYTE   pin_control_state;
    ULONG   reset_emm_version;
    UBYTE   password[NVRAM_MAX_PIN_LENGTH];
} NVRAM_SECONDARY_PIN_CONTROL;

typedef struct _NVRAM_SCREENSAVER_SETTINGS
{
    UBYTE _inuse_and_checksum;
    UBYTE is_enabled;
    UBYTE time_out;
    UBYTE screensaver_type;
} NVRAM_SCREENSAVER_SETTINGS;

/* Structure having Front end type*/
typedef struct _NVRAM_FRONT_END_TYPE
{
    UBYTE   _inuse_and_checksum;
    ULONG   front_end_type;
} NVRAM_FRONT_END_TYPE;

/* Structure to store / retrive the Installation mode */
typedef struct _NVRAM_INSTALLATION_MODE
{
    UBYTE _inuse_and_checksum;
    /* Installation mode */
    USHORT installation_mode;
} NVRAM_INSTALLATION_MODE;

typedef struct _NVRAM_FRONTEND_CONFIGURATION
{
      UBYTE _inuse_and_checksum;
      UBYTE num_recordings;  /* Number of recordings per front end */
      UBYTE num_active_tuners; /* Number of active tuners per front end */
      UBYTE frontend_type; /* frontend type */
} NVRAM_FRONTEND_CONFIGURATION;

typedef struct _NVRAM_NETWORK_CONNECTION_PATH
{
   UBYTE   _inuse_and_checksum ;
   UBYTE connection_type[SAFE_ARRAY_SIZE(EPGE_NV_MAX_PORT)];/* This defines value - LNB, SATCR, DISEQC,NOT_CONNECTED*/
}NVRAM_NETWORK_CONNECTION_PATH;

typedef struct _NVRAM_PASSPHRASE
{
    UBYTE   _inuse_and_checksum;
    UBYTE   passphrase[SAFE_ARRAY_SIZE(EPGE_NV_MAX_MODIFIABLE_PASS_PHRASE_BYTES)];
}NVRAM_PASSPHRASE;

/* Structure to store / retrive the passive standby settings */
typedef struct _NVRAM_PSB_SETTINGS
{
    UBYTE _inuse_and_checksum;
    UBYTE psb_enabled;
    ULONG active_to_passive_stdby_dur;
    ULONG reserved_for_future_1;
    ULONG reserved_for_future_2;
    ULONG reserved_for_future_3;
} NVRAM_PSB_SETTINGS;

typedef struct _NVRAM_REGION_INFO
{
    UBYTE   _inuse_and_checksum;
    UBYTE   region_id;
    COUNTRY_CODE country_code;
} NVRAM_REGION_INFO;

typedef struct _NVRAM_USER_PROFILE
{
    /*  InUseBit is used to find write fail in the middle ,
    checksum used to verify the data integrity  */
    UBYTE       _inuse_and_checksum;
    /*  First bytes used for surf mode,
    Remaining Spare byes reserved for future use */
    UBYTE       user_config[SAFE_ARRAY_SIZE(EPGE_NV_MAX_PROFILE_CONFIG_BYTES)];
} NVRAM_USER_PROFILE;

typedef struct _NVRAM_SATCR_CONFIG
{
    UBYTE   _inuse_and_checksum ;
    UBYTE   tuner_id[MAX_USERBAND];
    USHORT  user_band[MAX_USERBAND];
    LONG    frequency[MAX_USERBAND];
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    USHORT   client_network_index;
#endif
} NVRAM_SATCR_CONFIG;


/* Structure to store / retrive the SCART settings */
typedef struct _NVRAM_SCART_SETTINGS
{
    UBYTE   _inuse_and_checksum ;
    UBYTE   vcr_pin8_level      ;
    UBYTE   tv_pin8_level       ;
    UBYTE   vcr_video_format    ;
    UBYTE   tv_video_format     ;
} NVRAM_SCART_SETTINGS;

/* Structure to store / retrive the front end entry point data */
typedef struct  _NVRAM_ENTRY_POINT
{
    UBYTE           _inuse_and_checksum ;
    /* Satellite name */
    UBYTE           satellite_name[SAFE_ARRAY_SIZE(EPGE_NV_MAX_SATELLITE_NAME)];
    /* Delivery descriptor data */
    DELIVERY_DESC   tuning_data ;
} NVRAM_ENTRY_POINT;

typedef struct _NVRAM_NETWORK_CONFIG
{
    UBYTE               _inuse_and_checksum     ;
    DELIVERY_DESC       tuning_data             ;
    USHORT              network_id              ;
} NVRAM_NETWORK_CONFIG;

typedef struct _NVRAM_NETWORK_INFO
{
    UBYTE       _inuse_and_checksum ;
    USHORT      index               ;
    USHORT      network_id          ;
    ULONG       diseqc_mode         ;
} NVRAM_NETWORK_INFO;

typedef struct _NVRAM_OTHER_NETWORK_SERVICE_INFO
{
    UBYTE                       _inuse_and_checksum ;
    UBYTE                       network_info_index      ;
    EPG_DELIVERY_DESC           desc            ;
    SERVICE_REF                 serv_ref        ;
    UBYTE                       serv_type       ;
    UBYTE                       serv_name[SAFE_ARRAY_SIZE(EPGE_NV_MAX_OTHER_NETWORK_SERVICE_NAME)];
    UBYTE                       free_ca_mode;
} NVRAM_OTHER_NETWORK_SERVICE_INFO;


/* Structure to store / retrive the HD settings */
typedef struct _NVRAM_HD_SETTINGS
{
    UBYTE   _inuse_and_checksum ;
    USHORT    screen_horizontal_offset;
    USHORT    screen_vertical_offset;
    UBYTE     pref_res[SAFE_ARRAY_SIZE(EPGE_NV_MAX_USER_VIDEO_MODES)];
    UBYTE     display_format;
    UBYTE     aspect_ratio;
    UBYTE     port_type;
    UBYTE     active_video_mode;
} NVRAM_HD_SETTINGS;

/* Structure to store / retrive the Audio Delay */
typedef struct _NVRAM_AUDIO_CONTROL
{
    UBYTE _inuse_and_checksum ;
    UBYTE   audio_delay;
} NVRAM_AUDIO_CONTROL;

/* Structure to store the media related settings such as slide show delay.
* NVRAM memory is allocated if EPGE_NV_NUM_MEDIA_CONTROL is defined nonzero.
*/
typedef struct _NVRAM_MEDIA_CONTROL
{
    UBYTE _inuse_and_checksum;
    UBYTE slideshow_delay;
    USHORT reserved_1;
    ULONG reserved_2;
} NVRAM_MEDIA_CONTROL;

typedef struct _SKIPPED_CHANNEL
{
    UBYTE   user_id;
    USHORT  pseudo_ch;
} SKIPPED_CHANNEL;

typedef enum _ERROR_STORAGE_STATE
{
	STATE_UNUSED = 0,
	STATE_OVERWRITE = 1,
	STATE_PROTECTED = 2
} ERROR_STORAGE_STATE;

typedef struct _CRITICAL_ERROR
{
    UBYTE   state;
    UBYTE   error_message[SAFE_ARRAY_SIZE(EPGE_NV_MAX_CRITICAL_ERROR_MSG_SIZE)];
}CRITICAL_ERROR;

typedef enum _MEDIASERVER_DEVICE_TYPE
{
    UNKNOWN_SERVER = 0,
    MEDIAGATEWAY_SERVER = 1,
    MRDVR_SERVER = 2,
    MEDIA_SERVER_MAX = 3 /* Add new type above MEDIA_SERVER_MAX */
}MEDIASERVER_DEVICE_TYPE;

typedef struct _MEDIASERVER_SETTINGS
{
    MEDIASERVER_DEVICE_TYPE   device_type;
    UBYTE   device_udn[SAFE_ARRAY_SIZE(EPGE_NV_MAX_UDN_SIZE)];
    UBYTE   friendly_name[SAFE_ARRAY_SIZE(EPGE_NV_MAX_FRIENDLY_NAME_SIZE)];
    UBYTE   device_uuid[SAFE_ARRAY_SIZE(EPGE_NV_MAX_UUID_SIZE)];
}MEDIASERVER_SETTINGS;

/* Structure to store / retrieve the EPG service list information */
typedef struct _NVRAM_EPG_SERVICE_LIST_INFO
{
    UBYTE  _inuse_and_checksum;
    UBYTE  sort_criteria; /*1st Nibble contains sort type and 2nd nibble contains sort order*/
    UBYTE  surf_mode;
    UBYTE  reserved[3];
} NVRAM_EPG_SERVICE_LIST_INFO;

/* structure added to store the purchase History for VOD/PDL/Xpush/PPV */
typedef struct _NVRAM_BOOKED_PROGRAM_HISTORY
{
    UBYTE         _inuse_and_checksum;
    /* in use bit used as read/write semaphore, checksum for error detection */
    UBYTE         event_name[SAFE_ARRAY_SIZE(EPGE_NV_MAX_EVENT_NAME_SIZE)];
    /* To store the event name */
    ULONG         price_value;
    /* Used only for PPV prog */
    UBYTE         currency_format_num;
    /* Used only for PPV prog */
    UBYTE         content_type;
    /* used to store content Type. 1-PPV,2-PDL, 3-VOD */
    ULONG         program_id;
    /* used to store program id. for VOD it's asset ID */
    USHORT        catalog_id;
    /* used to store catalog id for VOD only */
    UBYTE         ex_purchase_data[SAFE_ARRAY_SIZE(EPGE_NV_EXTENDED_PURCHASE_BUFFER_SIZE)];
    /* To store the EPG PPV [Extended purchase] informations */

} NVRAM_BOOKED_PROGRAM_HISTORY;

/* Below Structure can be used to store/retrive the UserMonitoring information*/
typedef struct _NVRAM_USER_MONITORING_DATA
{
    UBYTE   _inuse_and_checksum ;     /* inuse&checksum byte can be used to verify the data integrity*/
    UBYTE   user_monitoring_state;    /* This status refers the value of enum USER_MONITORING_STATE*/
    USHORT  time_duration;            /* Elapsed Time duration refers that how long a user on same service*/
    USHORT  last_tuned_scrambled_ch ; /* last tuned broadcaster network scrambled channel */
} NVRAM_USER_MONITORING_DATA;

/* Structure to store / retrive the PPCCONFIG Params */
typedef struct _PPC_PARAMS_SET
{
    ULONG min_resident_duration;
    ULONG min_future_duration;
    ULONG min_download_duration;
} PPC_PARAMS_SET;

typedef struct  _NVRAM_PPCCONFIG_PARAMS
{
    UBYTE _inuse_and_checksum ;
    UBYTE ppc_target_set;
    PPC_PARAMS_SET  ppc_params[NVRAM_PPC_TARGET_SET];
} NVRAM_PPCCONFIG_PARAMS;

typedef struct _NVRAM_STARTUP_SERVICE
{
    UBYTE _inuse_and_checksum;
    USHORT pseudo_channel_num;
} NVRAM_STARTUP_SERVICE;

/* Structure to store / retrive the IPCONFIG Settings */
typedef struct _NVRAM_IPCONFIG_CONTROL
{
    UBYTE       _inuse_and_checksum ;
    UBYTE       source;
    UBYTE       version;
    UBYTE       ip_address[MAX_IP_ADDR_LEN];
    UBYTE       subnet[MAX_IP_ADDR_LEN];
    UBYTE       gateway[MAX_IP_ADDR_LEN];
    UBYTE       pri_dns[MAX_IP_ADDR_LEN];
    UBYTE       sec_dns[MAX_IP_ADDR_LEN];
    UBYTE       device_type;
} NVRAM_IPCONFIG_CONTROL;

typedef enum _USER_LIST_SOURCE
{
    USER_LIST_SOURCE_SKIPPED
}USER_LIST_SOURCE;

typedef struct _USER_NVRAM_MAX_SERVICE_BOUNDARY
{
    USER_LIST_SOURCE user_list_source;
    USHORT max_limit[EPGE_NV_MAX_NUM_USERS];
}USER_NVRAM_MAX_SERVICE_BOUNDARY;

/* This structure should not be modified as it corresponds to client macro
CLIENT_NVRAM_USER_PROFILE_PROPERTY_LIST_ORDER */
typedef struct _PROFILE_PROPERTY_INFO
{
    USER_PROPERTY_ID  property_id;        /* Property of user profile */
    ULONG             default_value[SAFE_ARRAY_SIZE(EPGE_NV_MAX_NUM_USERS)];/* Defalut value of property */
} PROFILE_PROPERTY_INFO;

typedef struct _USER_PROFILE_CONFIG
{
    PROFILE_PROPERTY_INFO*   property_info; /* Property of user profile */
    BOOLEAN settings_updated;               /* settings update status */
    USHORT  num_elements;                   /* number of valid elements */
    UBYTE   offset[PROPERTY_ID_LAST];        /* used to map corresponding offset
                                             of user configuration buffer for each user*/
} USER_PROFILE_INFO;

/*
OCT server information structure to store and retrive
server address and port number
*/
typedef struct _NVRAM_OCT_SERVER_INFO
{
    UBYTE _inuse_and_checksum;
    UBYTE server_address[SAFE_ARRAY_SIZE(EPGE_NV_MAX_SERVER_ADDRESS_LENGTH)]; /* The server address, URL/IP */
    UBYTE port_number[SAFE_ARRAY_SIZE(EPGE_NV_MAX_PORT_NUM_LENGTH)];
    UBYTE reserved_for_future[2];  /* Reserverd for retries and timeout */
} NVRAM_OCT_SERVER_INFO;

/* Structure to control the storage device */
typedef struct _NVRAM_STORAGE_DEVICE_CONTROL
{
    UBYTE   _inuse_and_checksum;
    UBYTE   validation_mode;
    UBYTE   reserved[2];
} NVRAM_STORAGE_DEVICE_CONTROL;

typedef struct _NVRAM_PROJECT_INFO
{
    UBYTE  project_type;
    ULONG  project_id;
    ULONG  project_ver;
    ULONG  theme_id;
    USHORT resolution_modified;
    ULONG  start_date;
    ULONG  end_date;
} NVRAM_PROJECT_INFO;

typedef struct _NVRAM_GIRGIT_LOCATOR
{
    UBYTE locate_mode;
    union
    {
        ULONG       linkage_id;
        SERVICE_REF ser_ref;
        DU_URI_INFO uri;
    } tuning_params;
} NVRAM_GIRGIT_LOCATOR;

typedef struct _GIRGIT_EMM
{
    UBYTE          girgit_action;
    UBYTE          update_mode;
    ULONG          cfg_version;
    NVRAM_PROJECT_INFO   project_info;
    NVRAM_GIRGIT_LOCATOR girgit_locator;
} GIRGIT_EMM;
typedef struct _NVRAM_GIRGIT_EMM
{
    UBYTE          _inuse_and_checksum ;
    ULONG          applied_update_version;
    ULONG          pending_update_version;
    ULONG          emm_version;
    UBYTE          fail_count;
    UBYTE          category; /* Unused field fail_reason was changed to category */
    GIRGIT_EMM     emm;
} NVRAM_GIRGIT_EMM;

typedef struct _NVRAM_AUTO_FAV_CONFIG
{
    UBYTE   _inuse_and_checksum;
    UBYTE   cfg_version;
    UBYTE   data_overwrite_duration;
    USHORT  autofav_list_size;
    ULONG   min_threshold_time;
    ULONG   idle_time;
    USHORT  weightage_mask;
    UBYTE   weightage_of_duration;
    UBYTE   weightage_of_hit;
    UBYTE   weightage_of_start_time;
    UBYTE   num_week_imp;
    UBYTE   num_svc_types;
    UBYTE   week_importance[SAFE_ARRAY_SIZE(EPGE_NV_MAX_AUTO_FAV_WEEKS)];
    UBYTE   svc_types[SAFE_ARRAY_SIZE(EPGE_NV_MAX_AUTOFAV_SUPP_SERVICE_TYPES)];
}NVRAM_AUTO_FAV_CONFIG;

/*Structure to store/retrieve Wifi Connection Info*/
typedef struct _NVRAM_WIFI_INFO
{
    UBYTE _inuse_and_checksum;
    UBYTE encryption_key[NV_WIFI_ENCRYPTION_KEY_MAX_LEN];
    UBYTE access_point_name[NV_WIFI_AP_NAME_MAX_LEN];
    UBYTE mac_address[NV_WIFI_AP_MAC_ADDR_MAX_LEN];
    UBYTE connection_type;  /* 0xFF: Default connection type, 0x00:Manual Scan 0x01 network scan,
                            0x02: WPS PIN Based, 0x03: WPS PUSH.based */
    UBYTE encryption_type;
    UBYTE status_flag;  /* 0th bit:operating mode, 1st bit : wep auth algorithms ,
                        2nd bit :ascii enable, 3rd bit: wifi enable */
} NVRAM_WIFI_INFO;

/* The below flag will be common for all projects. Bits will be reserved for the specific purpose. Flags are not reset during factory reset. */
typedef enum _E_NVRAM_GS_GEN_PURPOSE_FLAGS
{
    E_NVRAM_GS_GEN_PURPOSE_FLAGS_NONE                   = 0x0000,
    E_NVRAM_GS_GEN_PURPOSE_PARENTAL_MIGRATION_FLAG      = 0x0001
    /* New Parental system migration status flag */
} E_NVRAM_GS_GEN_PURPOSE_FLAGS;

/* Structure to store / retrive the EPG settings */
typedef struct _NVRAM_GENERAL_SETTINGS_EX
{
    UBYTE   _inuse_and_checksum;

    /* Preference for Subtitle; "Both/Subtitle only/CC only/None" */
    UBYTE subtitle_preference;

    /* Preference for Subtitle type; "Normal/Hard of Hearing" */
    UBYTE subtitle_type_preference;

    /* PDL playback */
    UBYTE   pdl_playback_setting;
    /* Configuration for the luminosity in standby */
    UBYTE frontpanel_config;

    /* Field to hold the EMM ID for the system settings update through EMM */
    UBYTE user_settings_update_emm_id;

	/* Field to hold the master lock status */
	UBYTE master_lock_status;

    /*Field to keep track of sync status of settings with headend.
     Each bit represents a specific setting status*/
    USHORT cloud_sync_flag;

    /*Field to store transparency level of epg*/
    UBYTE epg_transparency_level;

    /* Home screen time out in secs */
    USHORT  home_screen_timeout;

    /* General purpose on/off bits */
    USHORT gen_purpose_flags; /* E_NVRAM_GS_GEN_PURPOSE_FLAGS */
} NVRAM_GENERAL_SETTINGS_EX;

/* Structure to store / retrive the Auto standby settings */
typedef struct _NVRAM_AUTO_STANDBY_SETTINGS
{
    UBYTE  _inuse_and_checksum;
    UBYTE auto_standby_mode;
    USHORT operating_period_start_time;     /* stored in 24 hour format*/
    USHORT operating_period_end_time;       /* stored in 24 hour format */
    USHORT auto_standby_inactivity_period;  /* stored in no. of mins*/
    UBYTE auto_standby_warning_period;      /* stored in no. of mins*/
} NVRAM_AUTO_STANDBY_SETTINGS;

typedef struct _NVRAM_AUTO_FAV_SVC_SUPPRESSION_LIST
{
    UBYTE _inuse_and_checksum;
    SERVICE_REF svc_list[SAFE_ARRAY_SIZE(EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_SERVICES)];
} NVRAM_AUTO_FAV_SVC_SUPPRESSION_LIST;

typedef struct _NVRAM_BOX_INFO
{
    UBYTE _inuse_and_checksum;
    /* current box software version */
    UBYTE sw_version[EPGE_MAX_SW_VERSION_SIZE];
    /* previous box software version */
    UBYTE       previous_sw_version[EPGE_MAX_SW_VERSION_SIZE];
    /* previous box format version */
    UBYTE       previous_format_version;
    /* previous box update version */
    UBYTE       previous_update_version;
    ULONG       diagnostic;
} NVRAM_BOX_INFO;

/* Auto standby control */
typedef struct _PERSISTENT_AUTO_STANDBY_CONTROL
{
    UBYTE       autoStandbyMode;
    USHORT      operatingStartTime;
    USHORT      operatingEndTime;
    USHORT      inactivePeriod;
    UBYTE       warningPeriod;
} PERSISTENT_AUTO_STANDBY_CONTROL;

typedef struct _STORAGE_ODU_REPROGRAM_INFO
{
    /* DCSS reprogramming data vesion */
    UBYTE dcss_data_version;
    /* Use has connected to which LNB Type(ex: Zinwell,GI or Inverto)  */
    UBYTE odu_vendor_type;
    /* DCSS last successful stage data version.User has reprogrammed with some stage data(ex: stage0 or stage1 or stage n) */
    UBYTE dcss_last_successful_stage_version;
} STORAGE_ODU_REPROGRAM_INFO;

typedef enum
    _OTHER_NETWORK_SERVICES_STORAGE_TYPE
{
    OTHER_NETWORK_SERVICES_STORAGE_TYPE_NONE  = 0,
    OTHER_NETWORK_SERVICES_STORAGE_TYPE_NVRAM = 1,
    OTHER_NETWORK_SERVICES_STORAGE_TYPE_FLASH = 2
} OTHER_NETWORK_SERVICES_STORAGE_TYPE;


typedef struct _NVRAM_UPNP_DEVICE_SETTINGS
{
    UBYTE   _inuse_and_checksum;
    ULONG   enabled_services;
    UBYTE   friendly_name[SAFE_ARRAY_SIZE(EPGE_NV_MAX_FRIENDLY_NAME_SIZE)];
}NVRAM_UPNP_DEVICE_SETTINGS;

typedef struct _NVRAM_BT_ADAPTER_DEVICE_SETTINGS
{
    UBYTE   _inuse_and_checksum;
    UBYTE   auto_connect;
    UBYTE   address[SAFE_ARRAY_SIZE(EPGE_NV_BT_ADAPTER_DEVICE_ADDRESS_LENGTH)];
    UBYTE   friendly_name[SAFE_ARRAY_SIZE(EPGE_NV_MAX_FRIENDLY_NAME_SIZE)];
}NVRAM_BT_ADAPTER_DEVICE_SETTINGS;

/* SATCR Config settings*/
typedef struct _SATCR_CONFIG
{
    UBYTE tuner_id[MAX_USERBAND];
    USHORT userbandnumber[MAX_USERBAND];
    LONG frequency[MAX_USERBAND];
} SATCR_CONFIG;

typedef struct _NVRAM_AUTO_FAV_SUPPRESED_SERVICE
{
    UBYTE _inuse_and_checksum;
    USHORT service_id;
    USHORT transport_stream_id;
    USHORT original_network_id;
} NVRAM_AUTO_FAV_SUPPRESED_SERVICE;

typedef struct _NVRAM_AUTO_FAV_GENRE_SUPPRESSION_LIST
{
    UBYTE _inuse_and_checksum;
    UBYTE suppressed_genre_count;
    UBYTE genre_list[SAFE_ARRAY_SIZE(EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_GENRES)];
} NVRAM_AUTO_FAV_GENRE_SUPPRESSION_LIST;

typedef struct _NVRAM_ACTIVE_VIDEO_OUTPUT_PORT
{
    UBYTE _inuse_and_checksum;
    USHORT port_mask;
}NVRAM_ACTIVE_VIDEO_OUTPUT_PORT;

typedef struct _NVRAM_RETURNPATH_CONFIG
{
    UBYTE  _inuse_and_checksum ;
    UBYTE  device_type;
    USHORT port_index;
} NVRAM_RETURNPATH_CONFIG;

/* Structure to store / retrive the Caller ID settings */
typedef struct _NVRAM_CALLER_ID_SETTINGS
{
    UBYTE _inuse_and_checksum ;
    UBYTE display_duration;
    UBYTE reserved[SAFE_ARRAY_SIZE(EPGE_NV_CALLER_ID_BUFFER_SIZE)];
} NVRAM_CALLER_ID_SETTINGS;

typedef struct _SATCR_CONFIG_INFO {
    STATUS status;
    NVRAM_SATCR_CONFIG satcr_config;
    USHORT no_of_devices;
}SATCR_CONFIG_INFO;

typedef struct _SEC_PIN_CONTROL_DATA
{
    STATUS status[SAFE_ARRAY_SIZE(EPGE_NV_MAX_SECONDARY_PIN_CONTROL)];
    NVRAM_SECONDARY_PIN_CONTROL nv_pin_info[SAFE_ARRAY_SIZE(EPGE_NV_MAX_SECONDARY_PIN_CONTROL)];
}SEC_PIN_CONTROL_DATA;

typedef struct _STORAGE_SE_CONFIG
{
    STATUS status;
    NVRAM_SUBSCRIPTION_EXPIRATION_INFO se_info;
}STORAGE_SE_CONFIG;

typedef struct _STORAGE_LNB_CONFIG
{
    STATUS status;
    LNB_CONFIG lnb_config;
}STORAGE_LNB_CONFIG_INFO;

typedef struct _STORAGE_DEF_BOX_LANG
{
    STATUS status;
    ISO639 box_lang;
}STORAGE_DEF_BOX_LANG;

typedef struct _STORAGE_NVRAM_PIN_CONTROL
{
    USHORT no_of_items;
    NVRAM_PIN_CONTROL nvram_pin_control;
    PIN_CONTROL_TYPE *item_type;
    STATUS status;
}STORAGE_NVRAM_PIN_CONTROL;

typedef struct _STORAGE_NVRAM_MAPPER_INFO
{
    MAPPER *mapper_info;
    UBYTE max_mappers;
}STORAGE_NVRAM_MAPPER_INFO;

typedef struct _STORAGE_COMPONENT_INFO
{
    UBYTE *component_version_id;
    USHORT version_size;
}STORAGE_COMPONENT_INFO;

typedef struct _SERVER_URL_INFO
{
    STORAGE_SERVER_TYPE server_type;
    UBYTE url[SAFE_ARRAY_SIZE(EPGE_MAX_SERVER_URL_LEN)];
    USHORT port_number;
    UBYTE address_type;/*Adrress Type can IP addrres or Domain Name*/
    UBYTE ip_verson;/*IP Version can be IPV4 or IPV6*/
}SERVER_URL_INFO;

typedef struct _STORAGE_SERVER_URL_CONFIG
{
    SERVER_URL_INFO *url_config ;
    USHORT config_size ;
    STATUS status;
}STORAGE_SERVER_URL_CONFIG;

typedef struct _STORAGE_PORT_INFO
{
    UBYTE connection_type;
}STORAGE_PORT_INFO;

typedef struct _STORAGE_FRONTEND_CONFIGURATION
{
    NVRAM_FRONTEND_CONFIGURATION nv_config[SAFE_ARRAY_SIZE(EPGE_NV_FRONTEND_CONFIG_TYPE)];
    USHORT total_frontends;
    STATUS status;
}STORAGE_FRONTEND_CONFIGURATION;

typedef struct _STORAGE_NETWORK_CONNECTION_PATH
{
    STORAGE_PORT_INFO port_info[SAFE_ARRAY_SIZE(EPGE_NV_MAX_PORT)];
}STORAGE_NETWORK_CONNECTION_PATH;

typedef struct _STORAGE_CUSTOM_OSD_SETTINGS
{
    ISO639 default_lang;
    STATUS status;
}STORAGE_CUSTOM_OSD_SETTINGS;

typedef struct _NVRAM_CUSTOM_OSD_SETTINGS
{
    UBYTE _inuse_and_checksum;
    ISO639 lang;
}NVRAM_CUSTOM_OSD_SETTINGS;

/* structure for nvram Playback Control Settings */
typedef struct _NV_PLAYBACK_CONTROL_SETTINGS
{
    UBYTE    _inuse_and_checksum;
    USHORT   jump_offset_duration;/*Stored in secs.*/
    USHORT   trickplay_banner_timeout; /* Stored in secs */
} NVRAM_PLAYBACK_CONTROL_SETTINGS;

/* structure added to store the purchase History identifier for Group subscription/PPV */
typedef struct _NVRAM_UNIFIED_CONTENT_IDENTIFIER
{
    UBYTE _inuse_and_checksum;
    UBYTE content_identifier[SAFE_ARRAY_SIZE(EPGE_NV_MAX_LOCATOR_URI_LENGTH)]; /* content Identifier */
} NVRAM_UNIFIED_CONTENT_IDENTIFIER;

/* structure to hold Dynamica Ad Insertion information */
typedef struct _NVRAM_DAI_INFO
{
    UBYTE   _inuse_and_checksum;
    UBYTE   PAM[SAFE_ARRAY_SIZE(EPGE_NV_MAX_DAI_PAM_LENGTH)];   /* Personal Attribute Message */
    USHORT  PAM_length;
    ULONG   last_daily_cap_timeout_time;                        /* Daily cap timeout */
} NVRAM_DAI_INFO;

/* CQ1500752 */
/* structure for LNB connection config info */
typedef struct _STORAGE_LNB_CONNECTION_CONFIG_INFO
{
    UBYTE connection_type;
    UBYTE are_tuners_looped;
}STORAGE_LNB_CONNECTION_CONFIG_INFO;

typedef struct _CUSTOM_SERVICE
{
    UBYTE purpose;
    UBYTE id_type;
    USHORT service_identifier;
}CUSTOM_SERVICE;

typedef enum _CUSTOM_SERVICE_PURPOSE
{
    PURPOSE_ILLEGAL       = 0x00,
    PURPOSE_DSMCC_SVC_LIST_AQUSTN = 0x01
}CUSTOM_SERVICE_PURPOSE;

typedef enum _CUSTOM_SERV_IDENTIFIER_TYPE
{
    IDENTIFIER_TYPE_SERVICE_ID = 0x01,
    IDENTIFIER_TYPE_PSEUDO_CH_NUM = 0x02
}CUSTOM_SERV_IDENTIFIER_TYPE;

typedef enum _BOX_PURCHASE_MODE
{
    RENTAL_MODE = 0x00,
    PURCHAS_MODE = 0x01, /* Spelling "PURCHAS" is intentional so as to avoid the
                            conflict of redefinition of PURCHASE_MODE enum in purchase.h */
    THIRD_PARTY_PURCHASE_MODE = 0x02
}BOX_PURCHASE_MODE;

/* Stores the next cumulative spending balance reset date */
typedef struct _STORAGE_PPV_CONFIGURATION
{
    /* In mjd format */
    USHORT next_csb_reset_date;
}STORAGE_PPV_CONFIGURATION;

typedef struct _STORAGE_EDID_CONFIG
{
    UBYTE mode; /* Values shall be 0 for DISABLE EDID and 1 for ENABLE EDID */
}STORAGE_EDID_CONFIG;

typedef struct _NVRAM_EDID_CONFIG
{
    UBYTE _inuse_and_checksum;
    UBYTE mode; /* Values shall be 0 for DISABLE EDID and 1 for ENABLE EDID */
}NVRAM_EDID_CONFIG;


typedef enum _NVRAM_RECOMMENDATION_SETTINGS_FIELD_MASK
{
    E_NV_RECOMMENDATION_SETTINGS_ENABLED_MASK    = 0x00000001
}NVRAM_RECOMMENDATION_SETTINGS_FIELD_MASK;

typedef enum _RECOMMENDATION_STATUS
{
    RECOMMENDATION_STATUS_DISABLED  = 0,
    RECOMMENDATION_STATUS_ENABLED   = 1
}RECOMMENDATION_STATUS;

typedef struct _STORAGE_RECOMMENDATION_SETTINGS
{
    RECOMMENDATION_STATUS enabled_status;
}STORAGE_RECOMMENDATION_SETTINGS;

/* EULA - End User Licence Aggrement
 * Acceptance status from user for allowing License Setting of
 * 1. Recommendation when recommendation is enabled
 * 2. Voice over MIC for RCU.
 */
typedef enum _EULA_TYPE
{
    EULA_TYPE_NONE = 0,
    EULA_TYPE_RECOMMENDATION = 1,
    EULA_TYPE_VOICE_OVER_MIC_RCU  = 2
}EULA_TYPE;

typedef enum _EULA_STATUS
{
    EULA_STATUS_ACCEPTED      = 1,
    EULA_STATUS_REMIND_LATER  = 2,
    EULA_STATUS_DECLINED      = 3
}EULA_STATUS;

typedef struct _STORAGE_EULA_SETTINGS
{
    EULA_TYPE eula_type;
    EULA_STATUS eula_status;
}STORAGE_EULA_SETTINGS;

typedef enum _NVRAM_MOCA_SETTINGS_FIELD_MASK
{
    E_NV_MOCA_BRIDGE_SETTINGS_ENABLED_MASK        = 0x00000001,
    E_NV_MOCA_ACTIVATION_SETTINGS_ENABLED_MASK    = 0x00000002
}NVRAM_MOCA_SETTINGS_FIELD_MASK;

typedef enum _MOCA_BRIDGING_SETTINGS
{
    BRIDGING_STATUS_DISABLED  = 0,
    BRIDGING_STATUS_ENABLED   = 1
}MOCA_BRIDGING_SETTINGS;

typedef enum _MOCA_ACTIVATION_SETTINGS
{
    ACTIVATION_STATUS_DISABLED  = 0,
    ACTIVATION_STATUS_ENABLED   = 1
}MOCA_ACTIVATION_SETTINGS;

typedef struct _STORAGE_MOCA_SETTINGS
{
    MOCA_BRIDGING_SETTINGS bridging_status;
    MOCA_ACTIVATION_SETTINGS activation_status;
}STORAGE_MOCA_SETTINGS;

typedef enum _NVRAM_NUANCE_SETTINGS_FIELD_MASK
{
    E_NV_NUANCE_APPID_SETTINGS_ENABLED_MASK    = 0x00000001,
    E_NV_NUANCE_APPKEY_SETTINGS_ENABLED_MASK    = 0x00000002
}NVRAM_NUANCE_SETTINGS_FIELD_MASK;

typedef struct _NUANCE_SETTINGS
{
    UBYTE   nuance_app_id[SAFE_ARRAY_SIZE(EPGE_NV_MAX_NUANCE_APPID_SIZE)];
    UBYTE   nuance_app_key[SAFE_ARRAY_SIZE(EPGE_NV_MAX_NUANCE_APPKEY_SIZE)];
}STORAGE_NUANCE_SETTINGS;

typedef struct _STORAGE_ADULT_FILTER_SETTINGS
{
    UBYTE is_adult_filter_enabled;
}STORAGE_ADULT_FILTER_SETTINGS;

typedef struct _STORAGE_HOUSEHOLD_INFO
{
    UBYTE domain_id_len;
    UBYTE domain_id[SAFE_ARRAY_SIZE(EPGE_NV_MAX_DRM_DOMAIN_ID_LENGTH)];
    UBYTE household_id[EPGE_NV_MAX_HOUSEHOLD_ID_LENGTH + 1]; /*house hold Identification number */
}STORAGE_HOUSEHOLD_INFO;

/******** NVRAM related configs needed for NVRAM Mapper *********/
/* Defines */
typedef enum
    _NM_MAP_TYPE
    {
        NONJEPG_TO_JAVA_MAPPER=0,	/* 0 */
        JAVA_TO_JAVA_MAPPER,		/* 1 */
        LEGACYJAVA_TO_JAVA_MAPPER	/* 2 */ /* say Legacy JAVA (could be Engine2.5 or Engine3.1)*/
    } NM_MAP_TYPE;

typedef enum
    _NM_MAP_EVENT
    {
        MAP_EVENT_CHANGE_IN_ARRAY_SIZE = 0,         /* 0 */
        MAP_EVENT_CHANGE_IN_STRUCTURE,              /* 1 */
        MAP_EVENT_NEW_STRUCTURE_APPENDED,           /* 2 */
        MAP_EVENT_RESET_TO_DEFAULT,                 /* 3 */
        MAP_EVENT_UNUSED_STRUCTURE_APPENDED,        /* 4 */
        MAP_EVENT_STRUCT_RESIZE,                    /* 5 */
        MAP_EVENT_CHANGE_IN_ARRAY_SIZE_AND_REORDER  /* 6 */
    } NM_MAP_EVENT;

typedef struct _STORAGE_EPG_ADS_CONFIG
{
    UBYTE acquisition_req;
    UBYTE ad_duration;
    USHORT commit_mask;
}STORAGE_EPG_ADS_CONFIG;

typedef struct _STORAGE_SD_OSD_SAFE_AREA
{
    USHORT x_co_ordinate;
    USHORT y_co_ordinate;
    USHORT width;
    USHORT height;
}STORAGE_SD_OSD_SAFE_AREA;

typedef struct _STORAGE_STARTUP_SERVICE_EX
{
    UBYTE is_updated_via_emm;
} STORAGE_STARTUP_SERVICE_EX;

typedef struct _STORAGE_DYNAMIC_FONT_DOWNLOAD_CONFIG
{
    UBYTE to_downalod;
}STORAGE_DYNAMIC_FONT_DOWNLOAD_CONFIG;

typedef struct _STORAGE_SATCR_EXTENDED_SETTINGS
{
   UBYTE satcr_ub_config_set;
} STORAGE_SATCR_EXTENDED_SETTINGS;

/* structure for nvram IP client STB software image info */
typedef struct _STORAGE_IPC_SW_IMAGE_INFO
{
    UBYTE   manufacture_id;
    UBYTE   model_id;
    UBYTE   hardware_id;
    UBYTE   download_mode;      /*Immediate/Standby mode download*/
    UBYTE   download_type;      /*Main/secondary software download*/
    USHORT  version;
} STORAGE_IPC_SW_IMAGE_INFO;

typedef enum _NVRAM_WIFI_AP_SETTINGS_FIELD_MASK
{
    E_NV_WIFI_AP_CHANNNEL_SETTINGS_ENABLED_MASK    = 0x00000001,
    E_NV_WIFI_AP_INTERFACE_PREF_SETTINGS_ENABLED_MASK    = 0x00000002,
    E_NV_WIFI_AP_INTERFACE_POWER_SETTINGS_ENABLED_MASK    = 0x00000004,
    E_NV_WIFI_AP_SSID_SETTINGS_ENABLED_MASK    = 0x00000008,
    E_NV_WIFI_AP_PWD_SETTINGS_ENABLED_MASK    = 0x00000010,
}NVRAM_WIFI_AP_SETTINGS_FIELD_MASK;


/* nvram structure for Wifi Access point configuration parameters */
typedef struct _STORAGE_WIFI_ACCESS_POINT_PARAMS
{
    UBYTE  ap_channel;  /*Channel Values : 1 to 165 */
    UBYTE  ap_interface;   /*
                            Bit 0 : represents wifi 0th interface
                            ...
                            ..
                            Bit 3 : Wifi 3rd interface
                            Bit 4 : Wifi power status of Wlan 0  interface
                            ...
                            ..

                            Bit 7 : Wifi power status of Wlan3 interface
                            *
                            *
                            * 0 0 0 0 0 0 0 1 --> wlan 0 is prefered
                            * 0 0 0 0 0 0 1 0 --> wlan 1 is prefered
                            * 0 0 0 0 0 1 0 0 --> wlan 2 is prefered
                            * 0 0 0 1 0 0 0 1 --> wlan 0 is prefered and it power status is ON
                            * Infrastructure supports only one AP as of now.
                                    */
    UBYTE  ssid[SAFE_ARRAY_SIZE(EPGE_NV_MAX_WIFI_AP_SSID_SIZE)];  /*
                                            Access point network name
                                            #define EPGE_NV_MAX_WIFI_AP_SSID_SIZE    (33U)
                                           */
    UBYTE  pwd[SAFE_ARRAY_SIZE(EPGE_NV_MAX_WIFI_AP_PWD_SIZE)];  /*
                                            Access point network password
                                            #define EPGE_NV_MAX_WIFI_AP_PWD_SIZE    (64U)
                                           */
} STORAGE_WIFI_ACCESS_POINT_PARAMS;

/* nvram structure for Local PVR Enabled Status */
typedef struct _NVRAM_LOCAL_PVR_INFO
{
    UBYTE _inuse_and_checksum;
    UBYTE is_local_PVR_enabled;
} NVRAM_LOCAL_PVR_INFO;

typedef struct _STORAGE_OAUTH_INFO
{
    ULONG access_token_validity; /* Time in seconds, Epoch Time/Unit Timestamp */
    UBYTE client_id[EPGE_NV_MAX_OAUTH_CLIENT_ID_SIZE + 1]; /* +1 for NULL termination */
    UBYTE access_token[EPGE_NV_MAX_OAUTH_ACCESS_TOKEN_SIZE + 1]; /* +1 for NULL termination */
} STORAGE_OAUTH_INFO;

/* RTN (Registered Telephone Number) info */
typedef struct _STORAGE_RTN_INFO
{
    UBYTE rtn[EPGE_NV_MAX_RTN_SIZE + 1];  /* +1 for NULL termination */
} STORAGE_RTN_INFO;

/*structure to hold DCCC/SUPERLNB/Unicable info */
typedef struct _STORAGE_DCSS_LNB_INFO
{
    UBYTE migration_id;
    USHORT nit_pid;
}STORAGE_DCSS_LNB_INFO;

typedef enum _PERIODIC_REBOOT_STATUS
{
    PERIODIC_REBOOT_STATUS_ENABLED = 0,
    PERIODIC_REBOOT_STATUS_DISABLED = 1
}PERIODIC_REBOOT_STATUS;

typedef enum _PERIODIC_REBOOT_LAST_MUTE_STATUS
{
    PERIODIC_REBOOT_STATUS_UNMUTE = 0,
    PERIODIC_REBOOT_STATUS_MUTE  = 1
}PERIODIC_REBOOT_LAST_MUTE_STATUS;

typedef enum _PERIODIC_REBOOT_REASON
{
    PERIODIC_REBOOT_REASON_REGULAR = 0,       /*other reboot case*/
    PERIODIC_REBOOT_REASON_AUTOMATIC = 1,     /*Periodic reboot case*/
    PERIODIC_REBOOT_REASON_PASSIVE_STANDBY = 2 /*Passive standby transition case*/
}PERIODIC_REBOOT_REASON;

/*Structure to hold Periodic reboot info */
typedef struct _STORAGE_PERIODIC_REBOOT_INFO
{
    PERIODIC_REBOOT_STATUS feature_status;
    PERIODIC_REBOOT_REASON reboot_reason;
    PERIODIC_REBOOT_LAST_MUTE_STATUS last_mute_status;
    UBYTE last_audio_output_level;
    USHORT last_tuned_channel;
    ULONG last_reboot_time;
}STORAGE_PERIODIC_REBOOT_INFO;

/*structure to hold no signal QR code ASCII data */
typedef struct _STORAGE_NOSIGNAL_DESC_DATA
{
    UBYTE desc_data_length;
    UBYTE desc_data[SAFE_ARRAY_SIZE(EPGE_NV_MAX_NOSIGNAL_DESC_DATA_LENGTH)];
}STORAGE_NOSIGNAL_DESC_DATA;

/*structure to hold channel segmentation info */
typedef struct _STORAGE_CHANNEL_SEGMENTATION_INFO
{
    UBYTE profiles_count;
    USHORT profile_version;
    UBYTE profile_ids_list[SAFE_ARRAY_SIZE(EPGE_NV_MAX_CS_APPLICABLE_PROFILES)];
}STORAGE_CHANNEL_SEGMENTATION_INFO;

/*structure to hold HDMI CEC settings for STORAGE API layer */
typedef struct _STORAGE_NVRAM_HDMI_CEC_SETTINGS
{
    UBYTE cec_enable;                /* 0 = disabled, 1 = enabled */
    UBYTE cec_one_touch_play_enable; /* 0 = disabled, 1 = enabled */
} STORAGE_NVRAM_HDMI_CEC_SETTINGS;

/*structure to hold Transponder List version info */
typedef struct _STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO
{
    UBYTE pait_version;
    UBYTE app_major_version;
    UBYTE app_minor_version;
    UBYTE parse_status;
    ULONG last_updated_time;
} STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO;

/*============================================================================*/
/*                      MHSI GENERIC INTERFACES                               */
/*============================================================================*/
/*! @addtogroup storage_nvram_functionality
*
* @{
*/

/******************************************************************************
*  Function Name :  STORAGE_API_SetConfigParams
*****************************************************************************/
/*!
*  @brief This function is used to  initialise storageutil to set the client default values .
*     During bootup appengine responsible to call this function to initialise storageutil
*
*  @param[_in_]  STORARE_CONFIG_PARAM_MASK -storage config param
*  @param[_in_]  void * -storage config value
*
*  @return       Returns the status of the request as STATUS.
*                    Possible values are
*                    STATUS_OK - sets the default nvram info successfully.
*                    ERROR -Unknown error occurred.
*****************************************************************************/
STATUS  STORAGE_API_SetConfigParams (_in_ STORARE_CONFIG_PARAM_MASK storage_config_params,_in_ void *value);

/******************************************************************************
*  Function Name :  STORAGE_API_GetVersionInfo
*****************************************************************************/
/*!
*  @brief		   This function is used to get  the nvram previous and current  header info
*
*  @param[out]  prev_nv_hdr -used for previous header info
*  @param[out]  current_nv_hdr -used for current header info
*
*  @return       Returns the status of the request as STATUS.
*                    Possible values are
*                    STATUS_OK - Gets the nvram info successfully.
*                    ERROR -Unknown error occurred.
*****************************************************************************/
STATUS  STORAGE_API_GetVersionInfo(_out_ NVRAM_HEADER_INFO *prev_nv_hdr,
    _out_ NVRAM_HEADER_INFO *current_nv_hdr);

/******************************************************************************
*  Function Name :  STORAGE_API_ResetSettings
*****************************************************************************/
/*!
*  @brief		   This function is used to reset the nvram settings
*
*  @param[in]  reset_item_list -reset item list
*
*  @return       Returns the status of the request as STATUS.
*                    Possible values are
*                    STATUS_OK - resets the nvram items successfully.
*                    ERROR -Unknown error occurred.
*****************************************************************************/
STATUS  STORAGE_API_ResetSettings(_in_ NVRAM_RESET_SETTINGS *reset_item_list);

/******************************************************************************
*  Function Name :  STORAGE_API_GetResetItemList
*****************************************************************************/
/*!
*  @brief		   This function is used to get the reset item list to configure the application
*  @param[_out_]  APPLICATION_NV_RESET_LIST** nv_reset_item_list
*
*  @return       Returns the status of the request as STATUS.
*                    Possible values are
*                    STATUS_OK - resets the nvram items successfully.
*                    ERROR -Unknown error occurred.
*****************************************************************************/
STATUS  STORAGE_API_GetResetItemList(_out_ APPLICATION_NV_RESET_LIST** nv_reset_item_list);

/******************************************************************************
*  Function Name :  STORAGE_API_GetDisasterRecoveryItemList
*****************************************************************************/
/*!
*  @brief		   This function is used to get the disaster recovery item list
*
*  @param[_out_]  recovery_item -disaster recovery item list
*  @param[_in_] length - length
*
*  @return       Returns the status of the request as STATUS.
*                    Possible values are
*                    STATUS_OK -Gets the disaster recovery item successfully.
*                    ERROR -Unknown error occurred.
*****************************************************************************/
STATUS  STORAGE_API_GetDisasterRecoveryItemList(_out_ LONG* recovery_item ,_in_ USHORT length);

/******************************************************************************
*  Function Name :  STORAGE_API_GetGeneralSettings
*****************************************************************************/
/*!
*  @brief		   This function is used to get the General settings
*
*  @param[_out_]  general_settings -nvram general settings
*
*  @return       Returns the status of the request as STATUS.
*                    Possible values are
*                    STATUS_OK -Gets the General settings successfully.
*                    ERROR -Unknown error occurred.
*****************************************************************************/
STATUS  STORAGE_API_GetGeneralSettings(_out_ NVRAM_GENERAL_SETTINGS* general_settings);

/******************************************************************************
*  Function Name :  STORAGE_API_PutGeneralSettings
*****************************************************************************/
/*!
*  @brief		   This function is used to put the General settings
*
*  @param[_in_]  general_settings -nvram general settings
*
*  @return       Returns the status of the request as STATUS.
*                    Possible values are
*                    STATUS_OK -Puts the General settings successfully.
*                    ERROR -Unknown error occurred.
*****************************************************************************/
STATUS  STORAGE_API_PutGeneralSettings(_in_ NVRAM_GENERAL_SETTINGS* general_settings);

/******************************************************************************
*  Function Name :  STORAGE_API_GetGeneralSettingsEx
*****************************************************************************/
/*!
*  @brief		   This function is used to put the EPG General settings
*
*  @param[_in_]  general_settings -nvram EPG general settings
*
*  @return       Returns the status of the request as STATUS.
*                    Possible values are
*                    STATUS_OK -Puts the General settings successfully.
*                    ERROR -Unknown error occurred.
*****************************************************************************/
STATUS  STORAGE_API_GetGeneralSettingsEx(_out_ NVRAM_GENERAL_SETTINGS_EX *general_settings);

/******************************************************************************
*  Function Name :  STORAGE_API_PutGeneralSettingsEx
*****************************************************************************/
/*!
*  @brief		   This function is used to put the EPG General settings
*
*  @param[_in_]  general_settings -nvram EPG general settings
*
*  @return       Returns the status of the request as STATUS.
*                    Possible values are
*                    STATUS_OK -Puts the General settings successfully.
*                    ERROR -Unknown error occurred.
*****************************************************************************/
STATUS  STORAGE_API_PutGeneralSettingsEx(_in_ NVRAM_GENERAL_SETTINGS_EX *general_settings);

/******************************************************************************
*  Function Name :  STORAGE_API_UpdateGeneralSettingsExSyncFlag
*****************************************************************************/
/*!
*  @brief          updates the sync_flag general settings EX porperty.
*
*  @param[_in_]  mask  - bits defined in E_NVRAM_GSEX_CLOUD_SYNC_FIELD_BIT_MASK
*  @param[_in_]  reset - set/re-set the supplied mask values.
*
*  @return       Returns the status of the request as STATUS.
*                    Possible values are
*                    STATUS_OK -updates sync_flag successfully.
*                    ERROR -Unknown error occurred.
*****************************************************************************/
STATUS  STORAGE_API_UpdateGeneralSettingsExSyncFlag(USHORT mask, BOOLEAN reset);

/******************************************************************************
 *  Function Name :  STORAGE_API_UpdateGeneralSettingsExGeneralPurposeFlag
 *****************************************************************************/
/*!
 * @brief          updates the gen_purpose_flags in general settings EX porperty.
 *
 * @param[_in_]  mask  - bits defined in E_NVRAM_GS_GEN_PURPOSE_FLAGS
 * @param[_in_]  reset - set/re-set the supplied mask values.
 *
 * @return       Returns the status of the request as STATUS.
 *                    Possible values are
 *                    STATUS_OK -updates gen_purpose_flags successfully.
 *                    ERROR -Unknown error occurred.
 * *****************************************************************************/
STATUS  STORAGE_API_UpdateGeneralSettingsExGeneralPurposeFlag(USHORT mask, BOOLEAN reset);

/******************************************************************************
*  Function Name :  STORAGE_API_GetHDSettings
*****************************************************************************/
/*!
*  @brief		   This function is used to get Nvram HD Settings
*
*  @param[_out_]  nvram_hd_settings -Nvram HD Settings
*
*  @return       Returns the status of the request as STATUS.
*                    Possible values are
*                    STATUS_OK -Gets the HD Settings successfully.
*                    ERROR -Unknown error occurred.
*****************************************************************************/
STATUS  STORAGE_API_GetHDSettings(_out_ NVRAM_HD_SETTINGS *nvram_hd_settings);

/******************************************************************************
*  Function Name :  STORAGE_API_PutGeneralSettings
*****************************************************************************/
/*!
*  @brief		   This function is used to put Nvram HD Settings
*
*  @param[_in_]  nvram_hd_settings -Nvram HD Settings
*
*  @return       Returns the status of the request as STATUS.
*                    Possible values are
*                    STATUS_OK -Puts the Nvram HD Settings successfully.
*                    ERROR -Unknown error occurred.
*****************************************************************************/
STATUS  STORAGE_API_PutHDSettings(_in_ NVRAM_HD_SETTINGS *nvram_hd_settings);

/******************************************************************************
*  Function Name :  STORAGE_API_GetActiveUser
*****************************************************************************/
/*!
*  @brief		   This function is used to get the Active user
*
*  @param[_out_]  activeUser -Nvram HD Settings
*
*  @return       Returns the status of the request as STATUS.
*                    Possible values are
*                    STATUS_OK -Gets the Active user from nvram successfully.
*                    ERROR -Unknown error occurred.
*****************************************************************************/
STATUS  STORAGE_API_GetActiveUser(_out_ NVRAM_ACTIVE_USER* activeUser);

/******************************************************************************
*  Function Name :  STORAGE_API_PutActiveUser
*****************************************************************************/
/*!
*  @brief		   This function is used to put the Active user
*
*  @param[_in_]  activeUser -Nvram HD Settings
*
*  @return       Returns the status of the request as STATUS.
*                    Possible values are
*                    STATUS_OK -Puts the Active user into nvram successfully.
*                    ERROR -Unknown error occurred.
*****************************************************************************/
STATUS  STORAGE_API_PutActiveUser(_in_ NVRAM_ACTIVE_USER* activeUser);

/******************************************************************************
*  Function Name :  STORAGE_API_GetXtvGeneralSettings
*****************************************************************************/
/*!
*  @brief		   This function is used to get the Xtv GeneralSettings from nvram
*
*  @param[_out_]  xtv_settings - Xtv GeneralSettings
*
*  @return       Returns the status of the request as STATUS.
*                    Possible values are
*                    STATUS_OK -Gets the Xtv GeneralSettings from nvram successfully.
*                    ERROR -Unknown error occurred.
*****************************************************************************/
STATUS  STORAGE_API_GetXtvGeneralSettings(_out_ NVRAM_XTV_GENERAL_SETTINGS* xtv_settings);

/******************************************************************************
*  Function Name :  STORAGE_API_PutXtvGeneralSettings
*****************************************************************************/
/*!
*  @brief		   This function is used to get the Xtv GeneralSettings from nvram
*
*  @param[_out_]  xtv_settings - Xtv GeneralSettings
*
*  @return       Returns the status of the request as STATUS.
*                    Possible values are
*                    STATUS_OK -Gets the Xtv GeneralSettings from nvram successfully.
*                    ERROR -Unknown error occurred.
*****************************************************************************/
STATUS  STORAGE_API_PutXtvGeneralSettings(_in_ NVRAM_XTV_GENERAL_SETTINGS* xtv_settings);

/******************************************************************************
*  Function Name :  STORAGE_API_GetDolbyDigitalSettings
*****************************************************************************/
/*!
*  @brief		   This function is used to Get DolbyDigital Settings from nvram
*
*  @param[_out_]  dolby_digital_settings - Dolby Digital Settings
*  @param[_in_]  nvram_index - nvram index value
*
*  @return       Returns the status of the request as STATUS.
*                    Possible values are
*                    STATUS_OK -Gets  the DolbyDigital from nvram successfully.
*                    ERROR -Unknown error occurred.
*****************************************************************************/
STATUS  STORAGE_API_GetDolbyDigitalSettings(NVRAM_DOLBY_DIGITAL_SETTINGS *dolby_digital_settings,
    USHORT nvram_index);

/******************************************************************************
*  Function Name :  STORAGE_API_PutDolbyDigitalSettings
*****************************************************************************/
/*!
*  @brief		   This function is used to Put DolbyDigital Settings into nvram
*
*  @param[_in_]  dolby_digital_settings - Dolby Digital Settings
*  @param[_in_]  nvram_index - nvram index value
*
*  @return       Returns the status of the request as STATUS.
*                    Possible values are
*                    STATUS_OK -Puts  the DolbyDigital into nvram successfully.
*                    ERROR -Unknown error occurred.
*****************************************************************************/
STATUS  STORAGE_API_PutDolbyDigitalSettings(NVRAM_DOLBY_DIGITAL_SETTINGS *dolby_digital_settings,
    USHORT nvram_index);

/******************************************************************************
*  Function Name :  STORAGE_API_PutDolbyDigitalSettings
*****************************************************************************/
/*!
*  @brief		   This function is used to Put DolbyDigital Settings into nvram
*
*  @param[_in_]  dolby_digital_settings - Dolby Digital Settings
*  @param[_in_]  nvram_index - nvram index value
*
*  @return       Returns the status of the request as STATUS.
*                    Possible values are
*                    STATUS_OK -Puts  the DolbyDigital into nvram successfully.
*                    ERROR -Unknown error occurred.
*****************************************************************************/
STATUS  STORAGE_API_PutLastTunedChannel(NVRAM_LAST_TUNED_CHANNEL *last_tuned_channel);

/******************************************************************************
*  Function Name :  STORAGE_API_PutDolbyDigitalSettings
*****************************************************************************/
/*!
*  @brief		   This function is used to Put DolbyDigital Settings into nvram
*
*  @param[_in_]  dolby_digital_settings - Dolby Digital Settings
*  @param[_in_]  nvram_index - nvram index value
*
*  @return       Returns the status of the request as STATUS.
*                    Possible values are
*                    STATUS_OK -Puts  the DolbyDigital into nvram successfully.
*                    ERROR -Unknown error occurred.
*****************************************************************************/
STATUS  STORAGE_API_GetLastTunedChannel(NVRAM_LAST_TUNED_CHANNEL *last_tuned_channel);

/******************************************************************************
*  Function Name :  STORAGE_API_GetEntryPoint
*****************************************************************************/
/*!
*  @brief		   This function is used to Get Entry Point from nvram
*
*  @param[_out_]  entry - nvram Entry Point value
*  @param[_in_]  entry_point_index - index value
*
*  @return       Returns the status of the request as STATUS.
*                    Possible values are
*                    STATUS_OK -Puts  the entry point into nvram successfully.
*                    ERROR -Unknown error occurred.
*****************************************************************************/
STATUS  STORAGE_API_GetEntryPoint(NVRAM_ENTRY_POINT *entry, USHORT entry_point_index);

/******************************************************************************
*  Function Name :  STORAGE_API_PutEntryPoint
*****************************************************************************/
/*!
*  @brief		   This function is used to Put Entry Point into nvram
*
*  @param[_in_]  entry - nvram Entry Point value
*  @param[_in_]  entry_point_index - index value
*
*  @return       Returns the status of the request as STATUS.
*                    Possible values are
*                    STATUS_OK -Puts  the entry point into nvram successfully.
*                    ERROR -Unknown error occurred.
*****************************************************************************/
STATUS  STORAGE_API_PutEntryPoint(NVRAM_ENTRY_POINT *entry, USHORT entry_point_index);

/******************************************************************************
*  Function Name :  STORAGE_API_PutBlockedChannel
*****************************************************************************/
/*!
*  @brief		   This function is used to store blocked channel into nvram
*
*  @param[_in_]  blocked - blocked channel number
*  @param[_in_]  blocked_chan_index - nvram index
*
*  @return       Returns the status of the request as STATUS.
*                    Possible values are
*                    STATUS_OK -stores blocked channel into nvram successfully.
*                    ERROR -Unknown error occurred.
*****************************************************************************/
STATUS  STORAGE_API_PutBlockedChannel(NVRAM_BLOCKED_CHANNEL* blocked, USHORT blocked_chan_index);

/******************************************************************************
*  Function Name :  STORAGE_API_GetBlockedChannel
*****************************************************************************/
/*!
*  @brief		   This function is used to get blocked channel from nvram
*
*  @param[_out_]  blocked - blocked channel number
*  @param[_in_]  blocked_chan_index - nvram index
*
*  @return       Returns the status of the request as STATUS.
*                    Possible values are
*                    STATUS_OK -Gets blocked channel from nvram successfully.
*                    ERROR -Unknown error occurred.
*****************************************************************************/
STATUS  STORAGE_API_GetBlockedChannel(NVRAM_BLOCKED_CHANNEL* blocked, USHORT blocked_chan_index);

/******************************************************************************
*  Function Name :  STORAGE_API_PutBlockedChannelList
*****************************************************************************/
/*!
*  @brief		   This function is used to store blocked channel list into nvram
*
*  @param[_in_]  blocked - blocked channel list
*
*  @return       Returns the status of the request as STATUS.
*                    Possible values are
*                    STATUS_OK -stores blocked channel list into nvram successfully.
*                    ERROR -Unknown error occurred.
*****************************************************************************/
STATUS  STORAGE_API_PutBlockedChannelList(NVRAM_BLOCKED_CHANNEL *blocked);

/******************************************************************************
*  Function Name :  STORAGE_API_GetBlockedChannelList
*****************************************************************************/
/*!
*  @brief		   This function is used to get blocked channel list from nvram
*
*  @param[_out_]  blocked - blocked channel list
*
*  @return       Returns the status of the request as STATUS.
*                    Possible values are
*                    STATUS_OK -Gets blocked channel list from nvram successfully.
*                    ERROR -Unknown error occurred.
*****************************************************************************/
STATUS  STORAGE_API_GetBlockedChannelList(NVRAM_BLOCKED_CHANNEL *blocked);

/******************************************************************************
*  Function Name :  STORAGE_API_PutBlockedServiceCategoryList
*****************************************************************************/
/*!
*  @brief          This function is used to store blocked service category list into nvram
*
*  @param[_in_]  blocked - blocked service category list
*
*  @return       Returns the status of the request as STATUS.
*                    Possible values are
*                    STATUS_OK -stores blocked channel list into nvram successfully.
*                    ERROR -Unknown error occurred.
*****************************************************************************/
STATUS  STORAGE_API_PutBlockedServiceCategoryList(_in_ NVRAM_SERVICE_CATEGORY *blocked);

/******************************************************************************
*  Function Name :  STORAGE_API_GetBlockedServiceCategoryList
*****************************************************************************/
/*!
*  @brief          This function is used to get blocked service category list from nvram
*
*  @param[_out_]  blocked - blocked service category list
*
*  @return       Returns the status of the request as STATUS.
*                    Possible values are
*                    STATUS_OK -Gets blocked channel list from nvram successfully.
*                    ERROR -Unknown error occurred.
*****************************************************************************/
STATUS  STORAGE_API_GetBlockedServiceCategoryList(_out_ NVRAM_SERVICE_CATEGORY *blocked);

/******************************************************************************
*  Function Name :  STORAGE_API_PutFavouriteChannel
*****************************************************************************/
/*!
*  @brief		   This function is used to store Favourite Channel into nvram
*
*  @param[_in_]  fav_chanl - FavouriteChannel number
*  @param[_in_]  nv_idx - nvram index
*
*  @return       Returns the status of the request as STATUS.
*                    Possible values are
*                    STATUS_OK -stores FavouriteChannel into nvram successfully.
*                    ERROR -Unknown error occurred.
*****************************************************************************/
STATUS  STORAGE_API_PutFavouriteChannel(_in_ NVRAM_FAVORITE_CHANNEL *fav_chanl,
    _in_ USHORT nv_idx);

/******************************************************************************
*  Function Name :  STORAGE_API_GetFavouriteChannel
*****************************************************************************/
/*!
*  @brief		   This function is used toget FavouriteChannel from nvram
*
*  @param[_in_]  fav_chanl - FavouriteChannel number
*  @param[_in_]  nv_idx - nvram index
*
*  @return       Returns the status of the request as STATUS.
*                    Possible values are
*                    STATUS_OK -Gets the FavouriteChannel from nvram successfully.
*                    ERROR -Unknown error occurred.
*****************************************************************************/
STATUS  STORAGE_API_GetFavouriteChannel(_out_ NVRAM_FAVORITE_CHANNEL *fav_chanl,
    _in_ USHORT nv_idx);

/******************************************************************************
*  Function Name :  STORAGE_API_PutFavoriteList
*****************************************************************************/
/*!
*  @brief		   This function is used to Put FavouriteChannel list into nvram
*
*  @param[_in_]  fav_list - nvram Entry Point value
*
*  @return       Returns the status of the request as STATUS.
*                    Possible values are
*                    STATUS_OK -Puts the FavouriteChannel list into nvram successfully.
*                    ERROR -Unknown error occurred.
*****************************************************************************/
STATUS  STORAGE_API_PutFavoriteList(_in_ NVRAM_FAVORITE_CHANNEL* fav_list);

/******************************************************************************
*  Function Name :  STORAGE_API_GetFavoriteList
*****************************************************************************/
/*!
*  @brief		   This function is used to get favouriteChannel list from nvram
*
*  @param[_in_]  fav_list - nvram Entry Point value
*
*  @return       Returns the status of the request as STATUS.
*                    Possible values are
*                    STATUS_OK -Gets favouriteChannel list from nvram successfully.
*                    ERROR -Unknown error occurred.
*****************************************************************************/
STATUS  STORAGE_API_GetFavoriteList(_out_ NVRAM_FAVORITE_CHANNEL* fav_list);

/******************************************************************************
*  Function Name :  STORAGE_API_ApplicationNVRAMRequest
*****************************************************************************/
/*!
*  @brief		   This function is used to request NVRAM allocation for EPG AREA
*
*  @param        void
*
*  @return       Returns the status of the request as STATUS.
*                    Possible values are
*                    STATUS_OK -Request is processed successfully.
*                    ERROR -Unknown error occurred.
*****************************************************************************/
STATUS  STORAGE_API_ApplicationNVRAMRequest(void);

/******************************************************************************
*  Function Name :  STORAGE_API_InitGlobal
*****************************************************************************/
/*!
*  @brief		   This function is used to initilaise the globals
*
*  @param        void
*
*  @return       Returns the status of the request as STATUS.
*                    Possible values are
*                    STATUS_OK -Request is processed successfully.
*                    ERROR -Unknown error occurred.
*****************************************************************************/
void  STORAGE_API_InitGlobal(void);

/******************************************************************************
*  Function Name :  STORAGE_API_ClearApplicationResetList
*****************************************************************************/
/*!
*  @brief		   This function is used to initilaise the nvreset globals
*
*  @param        void
*
*  @return       Returns the status of the request as STATUS.
*                    Possible values are
*                    STATUS_OK -Request is processed successfully.
*                    ERROR -Unknown error occurred.
*****************************************************************************/
void  STORAGE_API_ClearApplicationResetList(void);

/******************************************************************************
*  Function Name :  STORAGE_API_Init
*****************************************************************************/
/*!
*  @brief		   This function is used to initilaise the globals
*
*  @param        void
*
*  @return       Returns the status of the request as STATUS.
*                    Possible values are
*                    STATUS_OK -Request is processed successfully.
*                    ERROR -Unknown error occurred.
*****************************************************************************/
STATUS  STORAGE_API_Init(NVRAM_VERSION *prev_version);

/******************************************************************************
*  Function Name :  STORAGE_API_InitReturnPathConfiguration
*****************************************************************************/
/*!
*  @brief         This function is used to initialise the ReturnPath
*                  Configuration on every box restart
*
*  @param        void
*
*  @return       Returns the status of the request as STATUS.
*                    Possible values are
*                    STATUS_OK -Request is processed successfully.
*                    ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_InitReturnPathConfiguration(void);

/******************************************************************************
*  Function Name :  STORAGE_API_PutUser
*****************************************************************************/
/*!
*  @brief         This function is used to store user info into nvram
*
*  @param[_in_]   NVRAM_USER *user
*  @param[_in_]   idx - nvram index
*
*  @return       Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -Put user info into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutUser(NVRAM_USER *user, USHORT idx);

/******************************************************************************
*  Function Name :  STORAGE_API_GetUser
*****************************************************************************/
/*!
*  @brief         This function is used to store user info into nvram
*
*  @param[_out_]  NVRAM_USER *user
*  @param[_in_]   idx - nvram index
*
*  @return        Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -Put user info into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetUser(NVRAM_USER *user, USHORT idx);

/******************************************************************************
*  Function Name :  STORAGE_API_PutBookedProgram
*****************************************************************************/
/*!
*  @brief         This function is used to store booked program into nvram
*  @param[_in_]  NVRAM_BOOKED_PROGRAM *booked
*  @param[_in_]   nvram_index - nvram index
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -Put booked program into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutBookedProgram(NVRAM_BOOKED_PROGRAM *booked, USHORT nvram_index);

/******************************************************************************
*  Function Name :  STORAGE_API_GetBookedProgram
*****************************************************************************/
/*!
*  @brief         This function is used to get booked program from nvram
*  @param[_out_]  NVRAM_BOOKED_PROGRAM *booked
*  @param[_in_]   nvram_index - nvram index
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -Get booked program from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetBookedProgram(NVRAM_BOOKED_PROGRAM *booked, USHORT nvram_index);

/******************************************************************************
*  Function Name :  STORAGE_API_PutCurrencyFormat
*****************************************************************************/
/*!
*  @brief         This function is used to store currency format into nvram
*  @param[_in_]  currency_format *user
*  @param[_in_]   nvram_index - nvram index
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -Puts currency format into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutCurrencyFormat(NVRAM_CURRENCY_FORMAT *currency_format,
    UBYTE currency_index);

/******************************************************************************
*  Function Name :  STORAGE_API_GetCurrencyFormat
*****************************************************************************/
/*!
*  @brief         This function is used to get currency format from nvram
*  @param[_out_]  currency_format *user
*  @param[_in_]   nvram_index - nvram index
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -Get currency format from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetCurrencyFormat(NVRAM_CURRENCY_FORMAT *currency_format,
    UBYTE currency_index);


/******************************************************************************
*  Function Name :  STORAGE_API_PutEPGBuffer
*****************************************************************************/
/*!
*  @brief         This function is used to store EPG Buffer into nvram
*  @param[_in_]  NVRAM_EPG_BUFFER *epg_buffer
*  @param[_in_] USHORT epg_buffer_index
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts EPG buffer into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutEPGBuffer(NVRAM_EPG_BUFFER *epg_buffer, USHORT epg_buffer_index);

/******************************************************************************
*  Function Name :  STORAGE_API_GetEPGBuffer
*****************************************************************************/
/*!
*  @brief         This function is used to get EPG buffer from nvram
*  @param[_out_]  NVRAM_EPG_BUFFER *epg_buffer
*  @param[_in_]   USHORT epg_buffer_index
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -Gets EPG buffer from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetEPGBuffer(NVRAM_EPG_BUFFER *epg_buffer,USHORT epg_buffer_index);

/******************************************************************************
*  Function Name :  STORAGE_API_PutLNBConfig
*****************************************************************************/
/*!
*  @brief         This function is used to store LNB config into nvram
*  @param[_in_]  NVRAM_LNB_CONFIG* entry
*  @param[_in_] USHORT lnb_index
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts LNB config into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutLNBConfig(NVRAM_LNB_CONFIG* entry, USHORT lnb_index);

/******************************************************************************
*  Function Name :  STORAGE_API_GetLNBConfig
*****************************************************************************/
/*!
*  @brief         This function is used to get LNB config from nvram
*  @param[_out_]  NVRAM_LNB_CONFIG* entry
*  @param[_in_]   USHORT lnb_index
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -Gets EPG buffer from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetLNBConfig(NVRAM_LNB_CONFIG* entry, USHORT lnb_index);

/******************************************************************************
*  Function Name :  STORAGE_API_PutLNBConnectionConfig
*****************************************************************************/
/*!
*  @brief         This function is used to store LNB Connection config into nvram
*  @param[_in_]  NVRAM_LNB_CONNECTION_CONFIG *conn_config
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -Puts LNB Connection config to nvram successfully.
*                 ERROR - error occurred while storing.
******************************************************************************/
STATUS STORAGE_API_PutLNBConnectionConfig(_in_ NVRAM_LNB_CONNECTION_CONFIG *conn_config);

/******************************************************************************
*  Function Name :  STORAGE_API_GetLNBConnectionConfig
*****************************************************************************/
/*!
*  @brief         This function is used to get LNB Connection config from nvram
*  @param[_out_]  NVRAM_LNB_CONNECTION_CONFIG *conn_config
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -Gets LNB Connection config from nvram successfully.
*                 ERROR - error occurred while retrieving.
******************************************************************************/
STATUS STORAGE_API_GetLNBConnectionConfig(_out_ NVRAM_LNB_CONNECTION_CONFIG *conn_config);

/******************************************************************************
*  Function Name :  STORAGE_API_PutNetworkConfig
*****************************************************************************/
/*!
*  @brief         This function is used to store Network config into nvram
*  @param[_in_]  NVRAM_NETWORK_CONFIG* entry
*  @param[_in_] USHORT network_cfg_index
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts  Network config into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutNetworkConfig(NVRAM_NETWORK_CONFIG* entry, USHORT network_cfg_index);

/******************************************************************************
*  Function Name :  STORAGE_API_GetNetworkConfig
*****************************************************************************/
/*!
*  @brief         This function is used to get NetworkConfig from nvram
*  @param[_out_]  NVRAM_NETWORK_CONFIG* entry
*  @param[_in_]   USHORT network_cfg_index
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -Gets NetworkConfig from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetNetworkConfig(NVRAM_NETWORK_CONFIG* entry, USHORT network_cfg_index);

/******************************************************************************
*  Function Name :  STORAGE_API_PutNetworkInfo
*****************************************************************************/
/*!
*  @brief         This function is used to store Network info into nvram
*  @param[_in_]  NVRAM_NETWORK_INFO* entry
*  @param[_in_] USHORT network_info_index
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts NetworkInfo into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutNetworkInfo(NVRAM_NETWORK_INFO* entry, USHORT network_info_index);

/******************************************************************************
*  Function Name :  STORAGE_API_GetNetworkInfo
*****************************************************************************/
/*!
*  @brief         This function is used to get Networkinfo from nvram
*  @param[_out_]  NVRAM_NETWORK_INFO* entry
*  @param[_in_]   USHORT network_info_index
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -Gets Network info from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetNetworkInfo(NVRAM_NETWORK_INFO* entry, USHORT network_info_index);

/******************************************************************************
*  Function Name :  STORAGE_API_PutOtherNetworkService
*****************************************************************************/
/*!
*  @brief         This function is used to store PutOtherNetworkService into nvram
*  @param[_in_]  NVRAM_OTHER_NETWORK_SERVICE_INFO *serv_info
*  @param[_in_] USHORT nv_idx
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts OtherNetworkService into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/

STATUS  STORAGE_API_PutOtherNetworkService(_in_ NVRAM_OTHER_NETWORK_SERVICE_INFO *serv_info,
    _in_ USHORT nv_idx);

/******************************************************************************
*  Function Name :  STORAGE_API_GetOtherNetworkService
*****************************************************************************/
/*!
*  @brief         This function is used to get OtherNetworkService from nvram
*  @param[_out_]  NVRAM_OTHER_NETWORK_SERVICE_INFO *serv_info
*  @param[_in_]   USHORT nv_idx
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -Gets OtherNetworkService from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetOtherNetworkService(_out_ NVRAM_OTHER_NETWORK_SERVICE_INFO *serv_info,
    _in_ USHORT nv_idx);

/******************************************************************************
*  Function Name :  STORAGE_API_PutOtherNetworkServiceInfo
*****************************************************************************/
/*!
*  @brief         This function is used to store OtherNetwork Service Info into nvram
*  @param[_in_]  NVRAM_OTHER_NETWORK_SERVICE_INFO* serv_info
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts OtherNetwork Service Info into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutOtherNetworkServiceInfo(_in_ NVRAM_OTHER_NETWORK_SERVICE_INFO* serv_info);

/******************************************************************************
*  Function Name :  STORAGE_API_GetOtherNetworkServiceInfo
*****************************************************************************/
/*!
*  @brief         This function is used to get OtherNetworkServiceInfo from nvram
*  @param[_out_]  NVRAM_OTHER_NETWORK_SERVICE_INFO * serv_info
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -Gets OtherNetwork Service Info info from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetOtherNetworkServiceInfo(_out_ NVRAM_OTHER_NETWORK_SERVICE_INFO * serv_info);

/******************************************************************************
*  Function Name :  STORAGE_API_PutScartSettings
*****************************************************************************/
/*!
*  @brief         This function is used to store Scart Settings into nvram
*  @param[_in_]  NVRAM_SCART_SETTINGS *scart_settings
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts  Scart Settings into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutScartSettings(NVRAM_SCART_SETTINGS *scart_settings);

/******************************************************************************
*  Function Name :  STORAGE_API_GetScartSettings
*****************************************************************************/
/*!
*  @brief         This function is used to get Scart Settings from nvram
*  @param[_out_]  NVRAM_SCART_SETTINGS *scart_settings
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -Gets NScart Settings Network info from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetScartSettings(NVRAM_SCART_SETTINGS *scart_settings);

/******************************************************************************
*  Function Name :  STORAGE_API_PutHDSettings
*****************************************************************************/
/*!
*  @brief         This function is used to store HDSettings into nvram
*  @param[_in_]  NVRAM_HD_SETTINGS *nvram_hd_settings
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts HDSettings into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutHDSettings(_in_ NVRAM_HD_SETTINGS *nvram_hd_settings);

/******************************************************************************
*  Function Name :  STORAGE_API_GetHDSettings
*****************************************************************************/
/*!
*  @brief         This function is used to get HDSettings from nvram
*  @param[_out_]  NVRAM_HD_SETTINGS *nvram_hd_settings
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -Gets HDSettings from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetHDSettings(_out_ NVRAM_HD_SETTINGS *nvram_hd_settings);

/******************************************************************************
*  Function Name :  STORAGE_API_PutSATCRConfig
*****************************************************************************/
/*!
*  @brief         This function is used to store SATCRConfig into nvram
*  @param[_in_]  NVRAM_NETWORK_INFO* entry
*  @param[_in_] USHORT network_info_index
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts NetworkInfo into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutSATCRConfig(NVRAM_SATCR_CONFIG* entry, USHORT nv_index);

/******************************************************************************
*  Function Name :  STORAGE_API_GetNetworkInfo
*****************************************************************************/
/*!
*  @brief         This function is used to get NetworkConfig from nvram
*  @param[_out_]  NVRAM_NETWORK_INFO* entry
*  @param[_in_]   USHORT network_info_index
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -Gets Network info from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetSATCRConfig(NVRAM_SATCR_CONFIG* entry, USHORT nv_index);

/******************************************************************************
*  Function Name :  STORAGE_API_PutAudioControl
*****************************************************************************/
/*!
*  @brief         This function is used to put the audio control settings to nvram
*  @param[_in_]   NVRAM_AUDIO_CONTROL *nvram_audio_control
*  @param[_in_]   USHORT nvram_index
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the settings into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutAudioControl(_in_ NVRAM_AUDIO_CONTROL *nvram_audio_control,
    _in_ USHORT nvram_index);

/******************************************************************************
*  Function Name :  STORAGE_API_GetAudioControl
*****************************************************************************/
/*!
*  @brief         This function is used to get the audio control settings from nvram
*  @param[_out_]   NVRAM_AUDIO_CONTROL *nvram_audio_control
*  @param[_in_]   USHORT nvram_index
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the settings from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetAudioControl(_out_ NVRAM_AUDIO_CONTROL *nvram_audio_control,
    _in_ USHORT nvram_index);

/******************************************************************************
*  Function Name :  STORAGE_API_PutIPConfigControl
*****************************************************************************/
/*!
*  @brief         This function is used to put the IP config control settings to nvram
*  @param[_in_]   NVRAM_IPCONFIG_CONTROL *nvram_ip_config
*  @param[_in_]   USHORT nvram_index
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the settings into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutIPConfigControl(_in_ NVRAM_IPCONFIG_CONTROL *nvram_ip_config,
    _in_ USHORT nvram_index);

/******************************************************************************
*  Function Name :  STORAGE_API_GetIPConfigControl
*****************************************************************************/
/*!
*  @brief         This function is used to get the IP config control settings from nvram
*  @param[_out_]   NVRAM_IPCONFIG_CONTROL *nvram_ip_config
*  @param[_in_]   USHORT nvram_index
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the settings from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetIPConfigControl(_out_ NVRAM_IPCONFIG_CONTROL *nvram_ip_config,
    _in_ USHORT nvram_index);

/******************************************************************************
*  Function Name :  STORAGE_API_PutAutoStandbySettings
*****************************************************************************/
/*!
*  @brief         This function is used to put the auto standby settings to nvram
*  @param[_in_]   NVRAM_AUTO_STANDBY_SETTINGS *nvram_auto_standby_settings
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the settings into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutAutoStandbySettings(_in_ NVRAM_AUTO_STANDBY_SETTINGS *nvram_auto_standby_settings);

/******************************************************************************
*  Function Name :  STORAGE_API_GetAutoStandbySettings
*****************************************************************************/
/*!
*  @brief         This function is used to get the auto standby settings from nvram
*  @param[_out_]   NVRAM_AUTO_STANDBY_SETTINGS *nvram_auto_standby_settings
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the settings from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetAutoStandbySettings(_out_ NVRAM_AUTO_STANDBY_SETTINGS *nvram_auto_standby_settings);

/******************************************************************************
*  Function Name :  STORAGE_API_PutRemoteConfig
*****************************************************************************/
/*!
*  @brief         This function is used to put remote  booking command details to nvram
*  @param[_in_]   NVRAM_REMOTE_BOOK_CONFIG *nv_remote_config,
*  @param[_in_]   USHORT nv_idx
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the settings into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutRemoteConfig(_in_ NVRAM_REMOTE_BOOK_CONFIG *nv_remote_config ,
    _in_ USHORT nv_idx);

/******************************************************************************
*  Function Name :  STORAGE_API_GetRemoteConfig
*****************************************************************************/
/*!
*  @brief         This function is used to get remote  booking command details from nvram
*  @param[_out_]   NVRAM_REMOTE_BOOK_CONFIG *nv_remote_config,
*  @param[_in_]   USHORT nv_idx
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the settings from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetRemoteConfig(_out_ NVRAM_REMOTE_BOOK_CONFIG *nv_remote_config,
    _in_ USHORT nv_idx);

/******************************************************************************
*  Function Name :  STORAGE_API_PutRemoteBookConfigList
*****************************************************************************/
/*!
*  @brief         This function is used to put list of details of remote  booking commands to nvram
*  @param[_in_]   NVRAM_REMOTE_BOOK_CONFIG *nv_remote_config,
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the settings into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutRemoteBookConfigList(_in_ NVRAM_REMOTE_BOOK_CONFIG *nv_remote_config);

/******************************************************************************
*  Function Name :  STORAGE_API_GetRemoteBookConfigList
*****************************************************************************/
/*!
*  @brief         This function is used to get list of details of remote  booking command from nvram
*  @param[_out_]   NVRAM_REMOTE_BOOK_CONFIG *nv_remote_config,
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the settings from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetRemoteBookConfigList(_out_ NVRAM_REMOTE_BOOK_CONFIG *nv_remote_config);

/******************************************************************************
*  Function Name :  STORAGE_API_PutPPCConfigParams
*****************************************************************************/
/*!
*  @brief         This function is used to put PPC congiguration params to nvram
*  @param[_in_]   NVRAM_PPCCONFIG_PARAMS *nvram_ppc_config_params
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the settings into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutPPCConfigParams(_in_ NVRAM_PPCCONFIG_PARAMS *nvram_ppc_config_params);

/******************************************************************************
*  Function Name :  STORAGE_API_GetPPCConfigParams
*****************************************************************************/
/*!
*  @brief         This function is used to get PPC congiguration params to nvram
*  @param[_in_]   NVRAM_PPCCONFIG_PARAMS *nvram_ppc_config_params
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the settings from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetPPCConfigParams(_out_ NVRAM_PPCCONFIG_PARAMS *nvram_ppc_config_params);

/******************************************************************************
*  Function Name :  STORAGE_API_PutBookedProgramHistory
*****************************************************************************/
/*!
*  @brief         This function is used to put booked program history to nvram
*  @param[_in_]   NVRAM_BOOKED_PROGRAM_HISTORY *booked
*  @param[_in_]   USHORT ppv_history_index
*  @param[_in_]   LOCATOR *dvb_event_locator
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the settings into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutBookedProgramHistory(_in_ NVRAM_BOOKED_PROGRAM_HISTORY *booked,
    _in_ USHORT ppv_history_index, _in_ DVB_EVENT_REF *dvb_event_ref);

/******************************************************************************
*  Function Name :  STORAGE_API_GetBookedProgramHistory
*****************************************************************************/
/*!
*  @brief         This function is used to get booked program history from nvram
*  @param[_out_]   NVRAM_BOOKED_PROGRAM_HISTORY *booked
*  @param[_in_]   USHORT ppv_history_index
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the settings from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetBookedProgramHistory(_out_ NVRAM_BOOKED_PROGRAM_HISTORY *booked,
    _in_ USHORT ppv_history_index);

/******************************************************************************
*  Function Name :  STORAGE_API_PutBissConfig
*****************************************************************************/
/*!
*  @brief         This function is used to put biss word to nvram
*  @param[_in_]   NVRAM_BISS_CONFIG *nvram_biss_config
*  @param[_in_]   USHORT nv_idx
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the settings into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutBissConfig(_in_ NVRAM_BISS_CONFIG *nvram_biss_config,
    _in_ USHORT nv_idx);

/******************************************************************************
*  Function Name :  STORAGE_API_GetBissConfig
*****************************************************************************/
/*!
*  @brief         This function is used to get biss word to nvram
*  @param[_in_]   NVRAM_BISS_CONFIG *nvram_biss_config
*  @param[_in_]   USHORT nv_idx
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the settings into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetBissConfig(_out_ NVRAM_BISS_CONFIG *nvram_biss_config, _in_ USHORT nv_idx);

/******************************************************************************
*  Function Name :  STORAGE_API_PutBissConfigList
*****************************************************************************/
/*!
*  @brief         This function is used to put list of biss words to nvram
*                 List size can be EPGE_NV_MAX_BISS_WORDS
*
*  @param[_in_]   NVRAM_BISS_CONFIG *nvram_biss_config
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the settings into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutBissConfigList(_in_ NVRAM_BISS_CONFIG *nvram_biss_config);

/******************************************************************************
*  Function Name :  STORAGE_API_GetBissConfigList
*****************************************************************************/
/*!
*  @brief         This function is used to get list of biss words to nvram
*                 List size shall be EPGE_NV_MAX_BISS_WORDS
*
*  @param[_out_]   NVRAM_BISS_CONFIG *nvram_biss_config
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the settings into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetBissConfigList(_out_ NVRAM_BISS_CONFIG *nvram_biss_config);

/******************************************************************************
*  Function Name :  STORAGE_API_PutDUCfg
*****************************************************************************/
/*!
*  @brief         This function is used to put DU configs into nvram
*
*  @param[_in_]   NVRAM_DU_CFG *nvram_du_cfg
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the settings into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutDUCfg(_in_ NVRAM_DU_CFG *nvram_du_cfg);

/******************************************************************************
*  Function Name :  STORAGE_API_GetDUCfg
*****************************************************************************/
/*!
*  @brief         This function is used to get DU configs from nvram
*
*  @param[_in_]   NVRAM_DU_CFG *nvram_du_cfg
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the settings from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetDUCfg(_out_ NVRAM_DU_CFG *nvram_du_cfg);

/******************************************************************************
*  Function Name :  STORAGE_API_PutCallerIDSettings
*****************************************************************************/
/*!
*  @brief         This function is used to put caller ID settings into nvram
*
*  @param[_in_]   NVRAM_CALLER_ID_SETTINGS *nvram_caller_id_settings
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the settings into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutCallerIDSettings(_in_ NVRAM_CALLER_ID_SETTINGS *nvram_caller_id_settings);

/******************************************************************************
*  Function Name :  STORAGE_API_GetCallerIDSettings
*****************************************************************************/
/*!
*  @brief         This function is used to get caller ID settings from nvram
*
*  @param[_out_]   NVRAM_CALLER_ID_SETTINGS *nvram_caller_id_settings
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the settings from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetCallerIDSettings(_out_ NVRAM_CALLER_ID_SETTINGS *nvram_caller_id_settings);

/******************************************************************************
*  Function Name :  STORAGE_API_ResetBlockedToDefault
*****************************************************************************/
/*!
*  @brief         Set all the elements of blocked channel array of NVRAM
*				 to ILLEGAL_CHANNEL_NUMBER
*
*  @param      void
*
*  @return       void
******************************************************************************/
void	 STORAGE_API_ResetBlockedToDefault(void);

/******************************************************************************
*  Function Name :  STORAGE_API_FavouritesToDefault
*****************************************************************************/
/*!
*  @brief         Set all the elements of Favourites channel array of NVRAM
*				 to ILLEGAL_CHANNEL_NUMBER
*
*  @param      void
*
*  @return       void
******************************************************************************/
void	 STORAGE_API_FavouritesToDefault(void);

/******************************************************************************
*  Function Name :  STORAGE_API_PutDUDiagnostics
*****************************************************************************/
/*!
*  @brief         This function is used to put DU diagnostic info into nvram
*
*  @param[_in_]   NVRAM_DU_DIAGNOSTICS *nvram_du_diag
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the settings into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutDUDiagnostics(_in_ NVRAM_DU_DIAGNOSTICS *nvram_du_diag);

/******************************************************************************
*  Function Name :  STORAGE_API_GetDUDiagnostics
*****************************************************************************/
/*!
*  @brief         This function is used to get DU diagnostic info from nvram
*
*  @param[_out_]   NVRAM_DU_DIAGNOSTICS *nvram_du_diag
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the settings from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetDUDiagnostics(_out_ NVRAM_DU_DIAGNOSTICS *nvram_du_diag);

/******************************************************************************
*  Function Name :  STORAGE_API_PutCardPPVData
*****************************************************************************/
/*!
*  @brief         This function is used to put card PPV data into nvram
*
*  @param[_in_]   NVRAM_CARD_SLOT_PPVDATA *nvram_card_ppv_data
*  @param[_in_]   USHORT slot_index
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the data into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutCardPPVData(_in_ NVRAM_CARD_SLOT_PPVDATA *nvram_card_ppv_data,
    _in_ USHORT slot_index);

/******************************************************************************
*  Function Name :  STORAGE_API_ResetUserMonitoring
*****************************************************************************/
/*!
*  @brief         This function is used to reset the user monitoring
*
*  @param[_in_]   void
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the data into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_ResetUserMonitoring(void);

/******************************************************************************
*  Function Name :  STORAGE_API_GetCardPPVData
*****************************************************************************/
/*!
*  @brief         This function is used to get card PPV data from nvram
*
*  @param[_out_]   NVRAM_CARD_SLOT_PPVDATA *nvram_card_ppv_data
*  @param[_in_]   USHORT slot_index
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the data from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetCardPPVData(_out_ NVRAM_CARD_SLOT_PPVDATA *nvram_card_ppv_data,
    _in_ USHORT slot_index);

/******************************************************************************
*  Function Name :  STORAGE_API_PutBoxInfo
*****************************************************************************/
/*!
*  @brief         This function is used to put box info into nvram
*
*  @param[_in_]   NVRAM_BOX_INFO *box_info
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the data into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutBoxInfo(_in_ NVRAM_BOX_INFO *box_info);

/******************************************************************************
*  Function Name :  STORAGE_API_GetBoxInfo
*****************************************************************************/
/*!
*  @brief         This function is used to get box info from nvram
*
*  @param[_out_]   NVRAM_BOX_INFO *box_info
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the data from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetBoxInfo(_out_ NVRAM_BOX_INFO *box_info);

/******************************************************************************
*  Function Name : NVRAM_PutVersion
*****************************************************************************/
/*!
*  @brief         This function is used to store version info into nvram
*
*  @param[_in_]   NVRAM_VERSION* version
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the data from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutVersion(NVRAM_VERSION* version);

/******************************************************************************
*  Function Name : NVRAM_GetVersion
*****************************************************************************/
/*!
*  @brief         This function is used to get version info from nvram
*
*  @param[_out_]   NVRAM_BOX_INFO *box_info
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the data from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetVersion(NVRAM_VERSION *version);

/******************************************************************************
*  Function Name :  STORAGE_API_PutUserMonitoring
*****************************************************************************/
/*!
*  @brief         This function is used to put User monitoring data into nvram
*
*  @param[_in_]   NVRAM_USER_MONITORING_DATA *user_monitoring
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the data into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutUserMonitoring(_in_ NVRAM_USER_MONITORING_DATA* user_monitoring);

/******************************************************************************
*  Function Name :  STORAGE_API_GetUserMonitoring
*****************************************************************************/
/*!
*  @brief         This function is used to get User monitoring data from nvram
*
*  @param[_out_]   NVRAM_USER_MONITORING_DATA *user_monitoring
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -getts the data from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetUserMonitoring(_out_ NVRAM_USER_MONITORING_DATA* user_monitoring);

/******************************************************************************
*  Function Name :  STORAGE_API_PutHomeTSRef
*****************************************************************************/
/*!
*  @brief         This function is used to put Home TS Reference into nvram
*
*  @param[_in_]   NVRAM_HOME_TS_REF *nvram_ts_ref
*  @param[_in_]   USHORT nvram_index
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the data into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutHomeTSRef(_in_ NVRAM_HOME_TS_REF *nvram_ts_ref,
    _in_ USHORT nvram_index);

/******************************************************************************
*  Function Name :  STORAGE_API_GetHomeTSRef
*****************************************************************************/
/*!
*  @brief         This function is used to get Home TS Reference from nvram
*
*  @param[_out_]   NVRAM_HOME_TS_REF *nvram_ts_ref
*  @param[_in_]   USHORT nvram_index
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the data into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetHomeTSRef(_out_ NVRAM_HOME_TS_REF *nvram_ts_ref,
    _in_ USHORT nvram_index);

/******************************************************************************
*  Function Name :  STORAGE_API_PutPinControl
*****************************************************************************/
/*!
*  @brief         This function is used to put pin control data into nvram
*
*  @param[_in_]   USHORT nvram_index
*  @param[_in_]   NVRAM_PIN_CONTROL *entry
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the data into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutPinControl(_in_ USHORT nv_index, _in_ NVRAM_PIN_CONTROL* entry);

/******************************************************************************
*  Function Name :  STORAGE_API_GetPinControl
*****************************************************************************/
/*!
*  @brief         This function is used to get pin control data from nvram
*
*  @param[_in_]   USHORT nvram_index
*  @param[_out_]   NVRAM_PIN_CONTROL *entry
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the data from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetPinControl(_in_ USHORT nv_index, _out_ NVRAM_PIN_CONTROL* entry);

/******************************************************************************
*  Function Name :  STORAGE_API_GetPinControlNvIndex
*****************************************************************************/
/*!
*  @brief         This function is used to get pin control nvram index
*
*  @param[_in_]   PIN_CONTROL_TYPE pin_item_type
*  @param[_out_]   USHORT *nv_index
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the data from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetPinControlNvIndex(_in_ PIN_CONTROL_TYPE pin_item_type,_out_ USHORT *nv_index);

/******************************************************************************
*  Function Name :  STORAGE_API_GetSecondaryPinControlNvIndex
*****************************************************************************/
/*!
*  @brief         This function is used to get nvram idex of the given
*                 PIN_CONTROL_ITEM_ID
*
*  @param[_in_]   PIN_CONTROL_ITEM_ID pin_item_id
*  @param[_out_]  USHORT *nv_index
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -get the data from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetSecondaryPinControlNvIndex(_in_ PIN_CONTROL_ITEM_ID pin_item_id,
    _out_ USHORT *nv_index);

/******************************************************************************
*  Function Name :  STORAGE_API_PutSecondaryPinControl
*****************************************************************************/
/*!
*  @brief         To put secondary pin control data into nvram
*
*  @param[_in_]   NVRAM_SECONDARY_PIN_CONTROL *nv_secondary_pin_control
*  @param[_in_]   USHORT nvram_index
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the data into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutSecondaryPinControl(
    _in_ NVRAM_SECONDARY_PIN_CONTROL *nv_secondary_pin_control,
    _in_ USHORT nvram_index);

/******************************************************************************
*  Function Name :  STORAGE_API_GetSecondaryPinControl
*****************************************************************************/
/*!
*  @brief         To get secondary pin control data from nvram
*
*  @param[_out_]  NVRAM_SECONDARY_PIN_CONTROL *nv_secondary_pin_control
*  @param[_in_]   USHORT nvram_index
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the data from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetSecondaryPinControl(
    _out_ NVRAM_SECONDARY_PIN_CONTROL *nv_secondary_pin_control,
    _in_ USHORT nvram_index);

/******************************************************************************
*  Function Name :  STORAGE_API_PutOCTserverInfo
*****************************************************************************/
/*!
*  @brief         This funtion to put OCT Server info into nvram
*
*  @param[_in_]  NVRAM_OCT_SERVER_INFO *serverInfo
*  @param[_in_]   USHORT nvram_index
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the data into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutOCTserverInfo(_in_ NVRAM_OCT_SERVER_INFO *serverInfo,
    _in_ USHORT nvram_index);

/******************************************************************************
*  Function Name :  STORAGE_API_GetOCTserverInfo
*****************************************************************************/
/*!
*  @brief         This funtion to get OCT Server info from nvram
*
*  @param[_in_]  NVRAM_OCT_SERVER_INFO *serverInfo
*  @param[_in_]   USHORT nvram_index
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the data from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetOCTserverInfo(_out_ NVRAM_OCT_SERVER_INFO *serverInfo,
    _in_ USHORT nvram_index);

/******************************************************************************
*  Function Name :  STORAGE_API_SetStorageDevice
*****************************************************************************/
/*!
*  @brief         This funtion to put storage device info into nvram
*
*  @param[_in_]  NVRAM_STORAGE_DEVICE *nv_storage_device
*  @param[_in_]   USHORT idx
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the data into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_SetStorageDevice(_in_ NVRAM_STORAGE_DEVICE *nv_storage_device,
    _in_ USHORT idx);

/******************************************************************************
*  Function Name :  STORAGE_API_GetStorageDevice
*****************************************************************************/
/*!
*  @brief         This funtion to get storage device info from nvram
*
*  @param[_out_]  NVRAM_STORAGE_DEVICE *nv_storage_device
*  @param[_in_]   USHORT idx
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the data from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetStorageDevice(_out_ NVRAM_STORAGE_DEVICE *nv_storage_device,
    _in_ USHORT idx);

/******************************************************************************
*  Function Name :  STORAGE_API_SetStorageDeviceList
*****************************************************************************/
/*!
*  @brief        This funtion to put list of storage devices info into nvram
*                Device list size shall be EPGE_NV_MAX_STORAGE_DEVICE
*
*  @param[_in_]  void* nv_storage_device_list
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the data into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_SetStorageDeviceList(_in_ void* nv_storage_device_list);

/******************************************************************************
*  Function Name :  STORAGE_API_GetStorageDeviceList
*****************************************************************************/
/*!
*  @brief        This funtion to get list of storage devices info from nvram
*                Device list size shall be EPGE_NV_MAX_STORAGE_DEVICE
*
*  @param[_in_]  void *nv_storage_device_list
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the data from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetStorageDeviceList(_out_ void* nv_storage_device_list);

/******************************************************************************
*  Function Name :  STORAGE_API_PutThemeInfo
*****************************************************************************/
/*!
*  @brief         This funtion to put theme info into nvram
*
*  @param[_in_]  NVRAM_THEME_INFO *nv_theme_info
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the data into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutThemeInfo(_in_ NVRAM_THEME_INFO *nv_theme_info);

/******************************************************************************
*  Function Name :  STORAGE_API_GetThemeInfo
*****************************************************************************/
/*!
*  @brief         This funtion to get theme info from nvram
*
*  @param[_out_]  NVRAM_THEME_INFO *nv_theme_info
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the data from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetThemeInfo(_out_ NVRAM_THEME_INFO *nv_theme_info);

/******************************************************************************
*  Function Name :  STORAGE_API_PutScreenSaverSettings
*****************************************************************************/
/*!
*  @brief         This funtion to put theme info into nvram
*
*  @param[_in_]  NVRAM_SCREENSAVER_SETTINGS *nv_scr_saver_settings
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the data into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutScreenSaverSettings(_in_ NVRAM_SCREENSAVER_SETTINGS* nv_scr_saver_settings);

/******************************************************************************
*  Function Name :  STORAGE_API_GetScreenSaverSettings
*****************************************************************************/
/*!
*  @brief         This funtion to get theme info from nvram
*
*  @param[_out_]  NVRAM_SCREENSAVER_SETTINGS *nv_scr_saver_settings
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the data from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetScreenSaverSettings(_out_ NVRAM_SCREENSAVER_SETTINGS* nv_scr_saver_settings);

/******************************************************************************
*  Function Name :  STORAGE_API_PutStorageDeviceControl
*****************************************************************************/
/*!
*  @brief         This funtion to put storage device control data into nvram
*
*  @param[_in_]  NVRAM_STORAGE_DEVICE_CONTROL *nv_scr_saver_settings
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the data into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutStorageDeviceControl(_in_ NVRAM_STORAGE_DEVICE_CONTROL *nv_storage_device_control);

/******************************************************************************
*  Function Name :  STORAGE_API_GetStorageDeviceControl
*****************************************************************************/
/*!
*  @brief         This funtion to get storage device control data from nvram
*
*  @param[_out_]  NVRAM_STORAGE_DEVICE_CONTROL *nv_scr_saver_settings
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the data from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetStorageDeviceControl(_out_ NVRAM_STORAGE_DEVICE_CONTROL *nv_storage_device_control);

/******************************************************************************
*  Function Name :  STORAGE_API_PutFrontEndType
*****************************************************************************/
/*!
*  @brief         This funtion to put Front End Type into nvram
*
*  @param[_in_]  NVRAM_FRONT_END_TYPE *nv_front_end_type
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the data into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutFrontEndType(_in_ NVRAM_FRONT_END_TYPE *nv_front_end_type);

/******************************************************************************
*  Function Name :  STORAGE_API_GetFrontEndType
*****************************************************************************/
/*!
*  @brief         This funtion to get Front End Type from nvram
*
*  @param[_out_]  NVRAM_FRONT_END_TYPE *nv_front_end_type
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the data from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetFrontEndType(_out_ NVRAM_FRONT_END_TYPE *nv_front_end_type);

/******************************************************************************
*  Function Name :  STORAGE_API_PutInstallationMode
*****************************************************************************/
/*!
*  @brief         This funtion to put user Installation mode into nvram
*
*  @param[_in_]  NVRAM_INSTALLATION_MODE *installedMode
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the data into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutInstallationMode(_in_ NVRAM_INSTALLATION_MODE *installed_mode);

/******************************************************************************
*  Function Name :  STORAGE_API_GetInstallationMode
*****************************************************************************/
/*!
*  @brief         This funtion to get user Installation mode from nvram
*
*  @param[_out_]  NVRAM_INSTALLATION_MODE *installedMode
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the data from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetInstallationMode(_out_ NVRAM_INSTALLATION_MODE *installed_mode);

/******************************************************************************
*  Function Name :  STORAGE_API_PutPassiveStandbySettings
*****************************************************************************/
/*!
*  @brief         This funtion to put Passive standby settongs into nvram
*
*  @param[_in_]  NVRAM_PSB_SETTINGS *psb_settings
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the data into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutPassiveStandbySettings(_in_ NVRAM_PSB_SETTINGS *psb_settings);

/******************************************************************************
*  Function Name :  STORAGE_API_GetPassiveStandbySettings
*****************************************************************************/
/*!
*  @brief         This funtion to get Passive standby settongs from nvram
*
*  @param[_out_]  NVRAM_PSB_SETTINGS *psb_settings
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the data from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetPassiveStandbySettings(_out_ NVRAM_PSB_SETTINGS *psb_settings);

/******************************************************************************
*  Function Name :  STORAGE_API_PutNITPassphrase
*****************************************************************************/
/*!
*  @brief         This funtion to put NIT Pass Phrase data into nvram
*
*  @param[_in_]  NVRAM_PASSPHRASE *nit_passphrase
*  @param[_in_]  USHORT nvram_index
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the data into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutNITPassphrase(_in_ NVRAM_PASSPHRASE *nit_passphrase,
    _in_ USHORT nvram_index);

/******************************************************************************
*  Function Name :  STORAGE_API_GetNITPassphrase
*****************************************************************************/
/*!
*  @brief         This funtion to get NIT Pass Phrase data from nvram
*
*  @param[_out_]  NVRAM_PASSPHRASE *nit_passphrase
*  @param[_in_]  USHORT nvram_index
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the data from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetNITPassphrase(_out_ NVRAM_PASSPHRASE *nit_passphrase,
    _in_ USHORT nvram_index);

/******************************************************************************
*  Function Name :  STORAGE_API_PutBATPassphrase
*****************************************************************************/
/*!
*  @brief         This funtion to put BAT Pass Phrase data into nvram
*
*  @param[_in_]  NVRAM_PASSPHRASE *bat_passphrase
*  @param[_in_]  USHORT nvram_index
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the data into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutBATPassphrase(_in_ NVRAM_PASSPHRASE *bat_passphrase, _in_ USHORT nvram_index);

/******************************************************************************
*  Function Name :  STORAGE_API_GetBATPassphrase
*****************************************************************************/
/*!
*  @brief         This funtion to get BAT Pass Phrase data from nvram
*
*  @param[_out_]  NVRAM_PASSPHRASE *bat_passphrase
*  @param[_in_]  USHORT nvram_index
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the data from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetBATPassphrase(_out_ NVRAM_PASSPHRASE *bat_passphrase,
    _in_ USHORT nvram_index);

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
/******************************************************************************
*  Function Name :  STORAGE_API_PutAutoFavServiceSuppressionList
*****************************************************************************/
/*!
*  @brief         This funtion to put Auto favourite Service Suppression list
*                 into nvram
*
*  @param[_in_]  NVRAM_AUTO_FAV_SUPPRESED_SERVICE *suppressed_svc
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the data into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutAutoFavServiceSuppressionList(_in_ NVRAM_AUTO_FAV_SUPPRESED_SERVICE *suppressed_svc);

/******************************************************************************
*  Function Name :  STORAGE_API_GetAutoFavServiceSuppressionList
*****************************************************************************/
/*!
*  @brief         This funtion to get Auto favourite Service Suppression list
*                 from nvram, list size can be EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_SERVICES
*
*  @param[_out_]  NVRAM_AUTO_FAV_SUPPRESED_SERVICE *suppressed_svc
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the data from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetAutoFavServiceSuppressionList(_out_ NVRAM_AUTO_FAV_SUPPRESED_SERVICE *suppressed_svc);
#else
/******************************************************************************
*  Function Name :  STORAGE_API_PutAutoFavServiceSuppressionList
*****************************************************************************/
/*!
*  @brief         This funtion to put Auto favourite Service Suppression list
*                 into nvram, list size can be EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_SERVICES
*
*  @param[_in_]  NVRAM_AUTO_FAV_SUPPRESED_SERVICE *suppressed_svc
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the data into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutAutoFavServiceSuppressionList(
    _in_ NVRAM_AUTO_FAV_SVC_SUPPRESSION_LIST *suppressed_svc_list);

/******************************************************************************
*  Function Name :  STORAGE_API_GetAutoFavServiceSuppressionList
*****************************************************************************/
/*!
*  @brief         This funtion to get Auto favourite Service Suppression list
*                 from nvram, list size defined as EPGE_NV_MAX_AUTO_FAV_SUPPRESSED_SERVICES
*
*  @param[_out_]  NVRAM_AUTO_FAV_SUPPRESED_SERVICE *suppressed_svc
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the data from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetAutoFavServiceSuppressionList(
    _out_ NVRAM_AUTO_FAV_SVC_SUPPRESSION_LIST *suppressed_svc_list);
#endif

/******************************************************************************
*  Function Name :  STORAGE_API_PutAutoFavSuppressService
*****************************************************************************/
/*!
*  @brief         This funtion to put Auto favourite Service to Suppression list
*                 in nvram
*
*  @param[_in_]  NVRAM_AUTO_FAV_SUPPRESED_SERVICE *suppressed_svc
*  @param[_in_]  USHORT idx
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the data into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutAutoFavSuppressService(_in_ NVRAM_AUTO_FAV_SUPPRESED_SERVICE *suppressed_svc,
    _in_ USHORT idx);

/******************************************************************************
*  Function Name :  STORAGE_API_GetAutoFavSuppressService
*****************************************************************************/
/*!
*  @brief         This funtion to get Auto favourite Service from Suppression list
*                 in nvram
*
*  @param[_out_] NVRAM_AUTO_FAV_SUPPRESED_SERVICE *suppressed_svc
*  @param[_in_]  USHORT idx
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the data from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetAutoFavSuppressService(_out_ NVRAM_AUTO_FAV_SUPPRESED_SERVICE *suppressed_svc ,
    _in_ USHORT idx);

/******************************************************************************
*  Function Name :  STORAGE_API_PutAutoFavGenreSuppressionList
*****************************************************************************/
/*!
*  @brief         This funtion to put Auto favourite Genre Suppression list
*                 in nvram
*
*  @param[_in_]  NVRAM_AUTO_FAV_GENRE_SUPPRESSION_LIST *suppressed_genre_list
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the data into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutAutoFavGenreSuppressionList(
    _in_ NVRAM_AUTO_FAV_GENRE_SUPPRESSION_LIST *suppressed_genre_list);

/******************************************************************************
*  Function Name :  STORAGE_API_GetAutoFavGenreSuppressionList
*****************************************************************************/
/*!
*  @brief         This funtion to get Auto favourite Genre Suppression list
*                 in nvram
*
*  @param[_out_]  NVRAM_AUTO_FAV_GENRE_SUPPRESSION_LIST *suppressed_genre_list
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the data from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetAutoFavGenreSuppressionList(
    _out_ NVRAM_AUTO_FAV_GENRE_SUPPRESSION_LIST *suppressed_genre_list);

/******************************************************************************
*  Function Name :  STORAGE_API_PutReturnPathConfiguration
*****************************************************************************/
/*!
*  @brief         This funtion to put Return path config data into nvram
*
*  @param[_in_]  NVRAM_RETURNPATH_CONFIG *nvram_retpath_config
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the data into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutReturnPathConfiguration(_in_ NVRAM_RETURNPATH_CONFIG *nvram_retpath_config);

/******************************************************************************
*  Function Name :  STORAGE_API_GetReturnPathConfiguration
*****************************************************************************/
/*!
*  @brief         This funtion to get Return path config data from nvram
*
*  @param[_out_]  NVRAM_RETURNPATH_CONFIG *nvram_retpath_config
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the data from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetReturnPathConfiguration(_out_ NVRAM_RETURNPATH_CONFIG *nvram_retpath_config);

/******************************************************************************
*  Function Name :  STORAGE_API_PutRegionInfo
*****************************************************************************/
/*!
*  @brief         This funtion to put region info into nvram
*
*  @param[_in_]  NVRAM_REGION_INFO *region_info
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the data into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutRegionInfo(_in_ NVRAM_REGION_INFO *region_info);

/******************************************************************************
*  Function Name :  STORAGE_API_GetRegionInfo
*****************************************************************************/
/*!
*  @brief         This funtion to get region info from nvram
*
*  @param[_out_]  NVRAM_REGION_INFO *region_info
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the data from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetRegionInfo(_out_ NVRAM_REGION_INFO *region_info);

/******************************************************************************
*  Function Name :  STORAGE_API_PutUserProfileSetting
*****************************************************************************/
/*!
*  @brief         This funtion to put user profile data into nvram
*
*  @param[_in_]  NVRAM_USER_PROFILE *user_profile
*  @param[_in_]  USHORT nvram_index
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the data into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutUserProfileSetting(_in_ NVRAM_USER_PROFILE *user_profile,
    _in_ USHORT nvram_index);

/******************************************************************************
*  Function Name :  STORAGE_API_PutUserProfileSetting
*****************************************************************************/
/*!
*  @brief         This funtion to get user profile data from nvram
*
*  @param[_out_]  NVRAM_USER_PROFILE *user_profile
*  @param[_in_]  USHORT nvram_index
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the data from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetUserProfileSetting(_out_ NVRAM_USER_PROFILE *user_profile,
    _in_ USHORT nvram_index);

/******************************************************************************
*  Function Name :  STORAGE_API_PutStartUpService
*****************************************************************************/
/*!
*  @brief         This funtion to put startup service channel number into nvram
*
*  @param[_in_]  NVRAM_STARTUP_SERVICE *starup_service
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the data into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutStartUpService(_in_ NVRAM_STARTUP_SERVICE *starup_service);
/******************************************************************************
*  Function Name :  STORAGE_API_GetStartUpService
*****************************************************************************/
/*!
*  @brief         This funtion to get startup service channel number from nvram
*
*  @param[_out_]  NVRAM_STARTUP_SERVICE *starup_service
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the data from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetStartUpService(_out_ NVRAM_STARTUP_SERVICE *starup_service);

/******************************************************************************
*  Function Name :  STORAGE_API_PutStartUpServiceEx
*****************************************************************************/
/*!
*  @brief         This funtion to put startup service ex info into nvram
*
*  @param[_in_]  STORAGE_STARTUP_SERVICE_EX *startup_service_ex
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the data into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutStartUpServiceEx(_in_ STORAGE_STARTUP_SERVICE_EX *startup_service_ex);

/******************************************************************************
*  Function Name :  STORAGE_API_GetStartUpServiceEx
*****************************************************************************/
/*!
*  @brief         This funtion to get startup service ex info from nvram
*
*  @param[_out_]  STORAGE_STARTUP_SERVICE_EX *startup_service_ex
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the data from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetStartUpServiceEx(_out_ STORAGE_STARTUP_SERVICE_EX *startup_service_ex);

/******************************************************************************
*  Function Name :  STORAGE_API_PutMediaControl
*****************************************************************************/
/*!
*  @brief         This funtion to put Media control related settings into nvram
*
*  @param[_in_]  NVRAM_MEDIA_CONTROL *media_control
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the data into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutMediaControl(_in_ NVRAM_MEDIA_CONTROL *media_control);

/******************************************************************************
*  Function Name :  STORAGE_API_GetMediaControl
*****************************************************************************/
/*!
*  @brief         This funtion to get Media control related settings from nvram
*
*  @param[_out_]  NVRAM_MEDIA_CONTROL *media_control
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the data from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetMediaControl(_out_ NVRAM_MEDIA_CONTROL *media_control);

/******************************************************************************
*  Function Name :  STORAGE_API_PutEPGServiceListInfo
*****************************************************************************/
/*!
*  @brief         This funtion to put EPG service list info into nvram
*
*  @param[_in_]  NVRAM_EPG_SERVICE_LIST_INFO *entry
*  @param[_in_]  UBYTE nv_index
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the data into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutEPGServiceListInfo(_in_ NVRAM_EPG_SERVICE_LIST_INFO *entry,
    _in_ UBYTE nv_index);

/******************************************************************************
*  Function Name :  STORAGE_API_GetEPGServiceListInfo
*****************************************************************************/
/*!
*  @brief         This funtion to get EPG service list info from nvram
*
*  @param[_out_] NVRAM_EPG_SERVICE_LIST_INFO *entry
*  @param[_in_]  UBYTE nv_index
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the data from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetEPGServiceListInfo(_out_ NVRAM_EPG_SERVICE_LIST_INFO *entry,
    _in_ UBYTE nv_index);

/******************************************************************************
*  Function Name :  STORAGE_API_PutSearchHistory
*****************************************************************************/
/*!
*  @brief         This funtion to put search history data into nvram
*
*  @param[_in_]  NVRAM_SEARCH_HISTORY *search_history
*  @param[_in_]  USHORT nvram_index
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the data into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutSearchHistory(_in_ NVRAM_SEARCH_HISTORY* search_history,
    _in_ USHORT nvram_index);

/******************************************************************************
*  Function Name :  STORAGE_API_GetSearchHistory
*****************************************************************************/
/*!
*  @brief         This funtion to get search history data from nvram
*
*  @param[_out_]  NVRAM_SEARCH_HISTORY *search_history
*  @param[_in_]  USHORT nvram_index
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the data from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetSearchHistory(_out_ NVRAM_SEARCH_HISTORY* search_history,
    _in_ USHORT nvram_index);

/******************************************************************************
*  Function Name :  STORAGE_API_PutSubscriptionExpirationInfo
*****************************************************************************/
/*!
*  @brief         This funtion to put Subscription Expiration info into nvram
*
*  @param[_in_]  NVRAM_SUBSCRIPTION_EXPIRATION_INFO *exp_info
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the data into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutSubscriptionExpirationInfo(_in_ NVRAM_SUBSCRIPTION_EXPIRATION_INFO *exp_info);

/******************************************************************************
*  Function Name :  STORAGE_API_GetSubscriptionExpirationInfo
*****************************************************************************/
/*!
*  @brief         This funtion to get Subscription Expiration info from nvram
*
*  @param[_in_]  NVRAM_SUBSCRIPTION_EXPIRATION_INFO *exp_info
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the data from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetSubscriptionExpirationInfo(_out_ NVRAM_SUBSCRIPTION_EXPIRATION_INFO *exp_info);

#ifdef FEATURE_ACCOUNT_BALANCE
#ifdef EPGE_NV_ENABLE_ACCOUNT_BALANCE_EX
/******************************************************************************
*  Function Name :  STORAGE_API_PutAccountBalanceInfoEx
*****************************************************************************/
/*!
*  @brief         This funtion to put account balance info into nvram
*
*  @param[_in_]  NVRAM_ACCOUNT_BALANCE_INFO *exp_info
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the data into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutAccountBalanceInfoEx(_in_ STORAGE_ACCOUNT_BALANCE_INFO_EX *balance_info);

/******************************************************************************
*  Function Name :  STORAGE_API_GetAccountBalanceInfoEx
*****************************************************************************/
/*!
*  @brief         This funtion to get account balance info from nvram
*
*  @param[_in_]  NVRAM_ACCOUNT_BALANCE_INFO *balance_info
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the data from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetAccountBalanceInfoEx( _out_ STORAGE_ACCOUNT_BALANCE_INFO_EX *balance_info);
#endif /*EPGE_NV_ENABLE_ACCOUNT_BALANCE_EX*/

/******************************************************************************
*  Function Name :  STORAGE_API_PutAccountBalanceInfo
*****************************************************************************/
/*!
*  @brief         This funtion to put account balance info into nvram
*
*  @param[_in_]  NVRAM_ACCOUNT_BALANCE_INFO *exp_info
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the data into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutAccountBalanceInfo(_in_ NVRAM_ACCOUNT_BALANCE_INFO *balance_info);

/******************************************************************************
*  Function Name :  STORAGE_API_GetAccountBalanceInfo
*****************************************************************************/
/*!
*  @brief         This funtion to get account balance info from nvram
*
*  @param[_in_]  NVRAM_ACCOUNT_BALANCE_INFO *balance_info
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the data from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetAccountBalanceInfo(_out_ NVRAM_ACCOUNT_BALANCE_INFO *balance_info);
#endif /* FEATURE_ACCOUNT_BALANCE */

/******************************************************************************
*  Function Name :  STORAGE_API_PutLowBalanceInfo
*****************************************************************************/
/*!
*  @brief         This funtion to get low balance Info from nvram
*
*  @param[_in_]  NVRAM_LOW_BALANCE_INFO *low_balance_info
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the data from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutLowBalanceInfo(_in_ NVRAM_LOW_BALANCE_INFO *low_balance_info);

/******************************************************************************
*  Function Name :  STORAGE_API_GetLowBalanceInfo
*****************************************************************************/
/*!
*  @brief         This funtion to put low balance Info into nvram
*
*  @param[_out_ ]  NVRAM_LOW_BALANCE_INFO *low_balance_info
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the data into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetLowBalanceInfo(_out_ NVRAM_LOW_BALANCE_INFO *low_balance_info);

#ifdef ENABLE_ADV_REMIND_SUPPORT
/******************************************************************************
*  Function Name :  STORAGE_API_PutReminderAttributes
*****************************************************************************/
/*!
*  @brief         This funtion to put reminder attributes into nvram
*
*  @param[_in_]  STORAGE_NVRAM_REMINDER_ATTRIBUTES *rem_attributes
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the data into nvram successfully.
*                 ERROR -Unknown error occurred.
*                 ILLEGAL_PARAMETER -If the given preference is not valid.
******************************************************************************/
STATUS  STORAGE_API_PutReminderAttributes(_in_ STORAGE_NVRAM_REMINDER_ATTRIBUTES *rem_attributes);

/******************************************************************************
*  Function Name :  STORAGE_API_GetReminderAttributes
*****************************************************************************/
/*!
*  @brief         This funtion to get reminder attributes from nvram
*
*  @param[_in_]  STORAGE_NVRAM_REMINDER_ATTRIBUTES *rem_attributes
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the data from nvram successfully.
*                 ERROR -Unknown error occurred.
*                 ILLEGAL_PARAMETER -If the given preference is not valid.
******************************************************************************/
STATUS  STORAGE_API_GetReminderAttributes(_out_ STORAGE_NVRAM_REMINDER_ATTRIBUTES *rem_attributes);
#endif /* ENABLE_ADV_REMIND_SUPPORT */

/******************************************************************************
*  Function Name :  STORAGE_API_PutGirgitEMM
*****************************************************************************/
/*!
*  @brief         This funtion to put girgit EMM data into nvram
*
*  @param[_in_]  NVRAM_GIRGIT_EMM *nvram_girgit_emm
*  @param[_in_]  USHORT nvram_index
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the data into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutGirgitEMM(_in_ NVRAM_GIRGIT_EMM *nvram_girgit_emm,
    _in_ USHORT nvram_index);

/******************************************************************************
*  Function Name :  STORAGE_API_GetGirgitEMM
*****************************************************************************/
/*!
*  @brief         This funtion to get girgit EMM data from nvram
*
*  @param[_out_]  NVRAM_GIRGIT_EMM *nvram_girgit_emm
*  @param[_in_]  USHORT nvram_index
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the data from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetGirgitEMM(_out_ NVRAM_GIRGIT_EMM *nvram_girgit_emm,
    _in_ USHORT nvram_index);

/******************************************************************************
*  Function Name :  STORAGE_API_PutProfileServiceList
*****************************************************************************/
/*!
*  @brief         This funtion to put profile service list into nvram
*
*  @param[_in_]  NVRAM_PROFILE_SERVICE_LIST *NVRAM_PROFILE_SERVICE_LIST
*  @param[_in_]  USHORT nvram_index
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the data into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutProfileServiceList(_in_ NVRAM_PROFILE_SERVICE_LIST* profile_service_list,
    _in_ USHORT nvram_index);

/******************************************************************************
*  Function Name :  STORAGE_API_GetProfileServiceList
*****************************************************************************/
/*!
*  @brief         This funtion to get profile service list from nvram
*
*  @param[_out_] NVRAM_PROFILE_SERVICE_LIST *NVRAM_PROFILE_SERVICE_LIST
*  @param[_in_]  USHORT nvram_index
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the data into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetProfileServiceList(_out_ NVRAM_PROFILE_SERVICE_LIST* profile_service_list,
    _in_ USHORT nvram_index);

/******************************************************************************
*  Function Name :  STORAGE_API_PutAutoFavConfig
*****************************************************************************/
/*!
*  @brief         This funtion is to put Auto favourite config info into nvram
*
*  @param[_in_]  NVRAM_AUTO_FAV_CONFIG *auto_fav_config
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the data into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutAutoFavConfig(_in_ NVRAM_AUTO_FAV_CONFIG *auto_fav_config);

/******************************************************************************
*  Function Name :  STORAGE_API_GetAutoFavConfig
*****************************************************************************/
/*!
*  @brief         This funtion is to get Auto favourite config info from nvram
*
*  @param[_out_]  NVRAM_AUTO_FAV_CONFIG *auto_fav_config
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the data from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetAutoFavConfig(_out_ NVRAM_AUTO_FAV_CONFIG *auto_fav_config);

/******************************************************************************
*  Function Name :  STORAGE_API_PutWifiInformation
*****************************************************************************/
/*!
*  @brief         This funtion is to put Wifi Connection Info into nvram
*
*  @param[_in_]  NVRAM_WIFI_INFO *wifi_info
*  @param[_in_]  USHORT nvram_index
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the data into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutWifiInformation(_in_ NVRAM_WIFI_INFO *wifi_info, _in_ USHORT nvram_index);

/******************************************************************************
*  Function Name :  STORAGE_API_GetWifiInformation
*****************************************************************************/
/*!
*  @brief         This funtion is to get Wifi Connection Info from nvram
*
*  @param[_out_]  NVRAM_WIFI_INFO *wifi_info
*  @param[_in_]   USHORT nvram_index
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the data from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetWifiInformation(_out_ NVRAM_WIFI_INFO *wifi_info, _in_ USHORT nvram_index);

/******************************************************************************
*  Function Name :  STORAGE_API_PutUpnpDeviceSetings
*****************************************************************************/
/*!
*  @brief         This funtion is to put Upnp Device Setings into nvram
*
*  @param[_in_]  NVRAM_UPNP_DEVICE_SETTINGS *nvram_upnp_settings
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the data into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutUpnpDeviceSetings(_in_ NVRAM_UPNP_DEVICE_SETTINGS *nvram_upnp_settings);

/******************************************************************************
*  Function Name :  STORAGE_API_GetUpnpDeviceSetings
*****************************************************************************/
/*!
*  @brief         This funtion is to get Upnp Device Setings from nvram
*
*  @param[_out_]  NVRAM_UPNP_DEVICE_SETTINGS *nvram_upnp_settings
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the data from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetUpnpDeviceSetings(_out_ NVRAM_UPNP_DEVICE_SETTINGS *nvram_upnp_settings);

/******************************************************************************
*  Function Name :  STORAGE_API_PutBTAdapterDeviceSettings
*****************************************************************************/
/*!
*  @brief         This funtion is to put BT Adapter Device Setings into nvram
*
*  @param[_in_]  NVRAM_BT_ADAPTER_DEVICE_SETTINGS *nvram_bt_adapter_device_settings
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the data into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutBTAdapterDeviceSettings(_in_ NVRAM_BT_ADAPTER_DEVICE_SETTINGS *nvram_bt_adapter_device_settings);

/******************************************************************************
*  Function Name :  STORAGE_API_GetBTAdapterDeviceSettings
*****************************************************************************/
/*!
*  @brief         This funtion is to get  BT Adapter  Device Setings from nvram
*
*  @param[_out_]  NVRAM_BT_ADAPTER_DEVICE_SETTINGS *nvram_bt_adapter_device_settings
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the data from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetBTAdapterDeviceSettings(_out_ NVRAM_BT_ADAPTER_DEVICE_SETTINGS *nvram_bt_adapter_device_settings);



/******************************************************************************
*  Function Name :  STORAGE_API_PutPrepaidServiceExpirationInfo
*****************************************************************************/
/*!
*  @brief         This funtion is to put Prepaid Service Expiration Info into nvram
*
*  @param[_in_]  NVRAM_PREPAID_SERVICE_EXPIRATION *exp_info
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the data into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutPrepaidServiceExpirationInfo(_in_ NVRAM_PREPAID_SERVICE_EXPIRATION *exp_info);

/******************************************************************************
*  Function Name :  STORAGE_API_GetCUGGroupInfo
*****************************************************************************/
/*!
*  @brief         This funtion is to get CUGGroupInfo
*
*  @param[_in_]  NVRAM_CUG_EPG_INFO* nv_cug_epg_info
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the data from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetCUGGroupInfo(NVRAM_CUG_EPG_INFO* nv_cug_epg_info);

/******************************************************************************
*  Function Name :  STORAGE_API_PutCUGGroupInfo
*****************************************************************************/
/*!
*  @brief         This funtion is to put CUGGroupInfo into nvram
*
*  @param[_in_]  NVRAM_CUG_EPG_INFO* nv_cug_epg_info
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the data into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutCUGGroupInfo(NVRAM_CUG_EPG_INFO* nv_cug_epg_info);

/******************************************************************************
*  Function Name :  STORAGE_API_GetPrepaidServiceExpirationInfo
*****************************************************************************/
/*!
*  @brief         This funtion is to get Prepaid Service Expiration Info from nvram
*
*  @param[_out_]  NVRAM_PREPAID_SERVICE_EXPIRATION *exp_info
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the data from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetPrepaidServiceExpirationInfo(_out_ NVRAM_PREPAID_SERVICE_EXPIRATION *exp_info);

/******************************************************************************
*  Function Name :  STORAGE_API_GetCorruptionInfo NVRAM corruption info
*****************************************************************************/
/*!
*  @brief         This funtion is to get corruption Info from nvram
*
*  @param[_out_]  NVRAM_CORRUPTION_INFO *corruption_info
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the data from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetCorruptionInfo(_out_ NVRAM_CORRUPTION_INFO *corruption_info);

/******************************************************************************
*  Function Name :  STORAGE_API_PutCorruptionInfo
*****************************************************************************/
/*!
*  @brief         This funtion is to put corruption Info into nvram
*
*  @param[_in_]  NVRAM_CORRUPTION_INFO *corruption_info
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the data from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutCorruptionInfo(_in_ NVRAM_CORRUPTION_INFO *corruption_info);

/******************************************************************************
*  Function Name :  STORAGE_API_InitializeBookedProgramDataToDefault
*****************************************************************************/
/*!
*  @brief       This funtion is used to initialize the BookedProgramData to default
*
*  @param[_out_] NVRAM_BOOKED_PROGRAM *booked_program
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -Initialise the info successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_InitializeBookedProgramDataToDefault(NVRAM_BOOKED_PROGRAM *booked_program);

/******************************************************************************
*  Function Name :  STORAGE_API_ResetBookedEventFromPPVHistory
*****************************************************************************/
/*!
*  @brief       This funtion is used to reset BookedEvent from PPVHistory
*
*  @param[_in_] XPROGHANDLE program_handle
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -Initialise the info successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_ResetBookedEventFromPPVHistory(_in_ XPROGHANDLE program_handle);

/******************************************************************************
*  Function Name :  STORAGE_API_SetLNBConfigEx
*****************************************************************************/
/*!
*  @brief        This funtion is used to set LNBConfigEx
*
*  @param[_in_]  USHORT ts_index
*  @param[_in_]  LNB_CONFIG *lnb
*  @param[_in_]  USHORT orbital_position
*  @param[_in_]  UBYTE west_east_flag
*  @param[_in_]  UBYTE diseqc_port_mapped
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -If the request is processed successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_SetLNBConfigEx(_in_ USHORT ts_index,_in_ LNB_CONFIG_EX *lnb,
    _in_ USHORT orbital_position,_in_ UBYTE west_east_flag,
                                            _in_ UBYTE diseqc_port_mapped, _in_ USHORT satcr_no);

/******************************************************************************
*  Function Name :  STORAGE_API_ResetBlockedToDefault
*****************************************************************************/
/*!
*  @brief         This funtion is used to reset blockedchannels to default
*
*  @param         void
*
*  @return        void
******************************************************************************/
void  STORAGE_API_ResetBlockedToDefault(void);

/******************************************************************************
*  Function Name :  STORAGE_API_ResetFavouritesToDefault
*****************************************************************************/
/*!
*  @brief        This funtion is used to reset Favourites channels to default
*
*  @param        void
*
*  @return       void
*
******************************************************************************/
void  STORAGE_API_ResetFavouritesToDefault(void);

/******************************************************************************
*  Function Name :  STORAGE_API_GetNvHeaderInfo
*****************************************************************************/
/*!
*  @brief        This funtion is used to get NVRAM header info
*
*  @param[_out_] NVRAM_HEADER_INFO *hdr
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -Initialise the info successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetNvHeaderInfo(_out_ NVRAM_HEADER_INFO *hdr);

/******************************************************************************
*  Function Name :  STORAGE_API_PutNvHeaderInfo
*****************************************************************************/
/*!
*  @brief        This funtion is used to set NVRAM header info
*
*  @param[_in_] NVRAM_HEADER_INFO *hdr
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -Initialise the info successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutNvHeaderInfo(_in_ NVRAM_HEADER_INFO *hdr);

/******************************************************************************
*  Function Name :  STORAGE_API_GetAudioControl
*****************************************************************************/
/*!
*  @brief        This funtion is used to get audio control
*  @param[_out_] NVRAM_AUDIO_CONTROL* nvram_audio_control
*  @param[_in_]  USHORT nv_idx
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -Initialise the info successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetAudioControl(
    _out_ NVRAM_AUDIO_CONTROL * nvram_audio_control,_in_ USHORT nv_idx);

/******************************************************************************
*  Function Name :  STORAGE_API_SetAudioControl
*****************************************************************************/
/*!
*  @brief        This funtion is used to set audio control
*  @param[_in_] NVRAM_AUDIO_CONTROL* nvram_audio_control
*  @param[_in_]  USHORT nv_idx
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -Initialise the info successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_SetAudioControl(
    _in_ NVRAM_AUDIO_CONTROL *nvram_audio_control,_in_ USHORT nvram_index);

/******************************************************************************
*  Function Name :  STORAGE_API_SetAudioControl
*****************************************************************************/
/*!
*  @brief        This function is used to initialise the return path configuration
*
*  @return       void none
******************************************************************************/
STATUS STORAGE_API_InitReturnPathConfiguration(void);

/******************************************************************************
*  Function Name :  STORAGE_API_Recover
*****************************************************************************/
/*!
*  @brief        This function is used to recover the nvram content
*
*  @return       void none
******************************************************************************/
void  STORAGE_API_Recover(void);

/******************************************************************************
*  Function Name :  STORAGE_API_CompleteNvramBootupProcess
*****************************************************************************/
/*!
*  @brief        Post processing of NvramBootupProcess
*
*  @return       void none
******************************************************************************/
void  STORAGE_API_CompleteNvramBootupProcess(void);

/******************************************************************************
*  Function Name : STORAGE_API_InitGlobal
*****************************************************************************/
/*!
*  @brief        This function is used to initialise the storage global variables
*
*  @return       void none
******************************************************************************/
void STORAGE_API_InitGlobal(void);

/******************************************************************************
*  Function Name : STORAGE_API_ApplicationNVRAMRequest
*****************************************************************************/
/*!
*  @brief        This function is used to get Requested NVRAM allocation
*                for EPG AREA
*
*  @return       void none
******************************************************************************/
STATUS STORAGE_API_ApplicationNVRAMRequest(void);

/******************************************************************************
*  Function Name :  STORAGE_API_ResetNonActiveConfigLNBExToNoneWithCore
*****************************************************************************/
/*!
*  @brief        This function is used to configure non active lnb with core
*
*  @return       void none
******************************************************************************/
void  STORAGE_API_ResetNonActiveConfigLNBExToNoneWithCore(void);

/******************************************************************************
*  Function Name :  STORAGE_API_SetAudioOutputPreference
*****************************************************************************/
/*!
*  @brief    This funtion is used to Set the preference given by user for the
*            desired audio Output
*
*  @param[_in_]DIGITAL_AUDIO_DEVICE audio_device
*  @param[_in_]UBYTE audio_preference
*
* @return STATUS
*         OK -on success.
*         ILLEGAL_PARAMETER-If the given prefernce is not valid.
******************************************************************************/
STATUS  STORAGE_API_SetAudioOutputPreference(_in_ STORAGE_DIGITAL_AUDIO_DEVICE audio_device ,
    _in_ UBYTE audio_preference);

/******************************************************************************
*  Function Name :  STORAGE_API_SetAudioOutputDelay
*****************************************************************************/
/*!
*  @brief    This funtion is used to Set the audio delay to the given value.
*
*  @param[_in_] DIGITAL_AUDIO_DEVICE audio_device
*  @param[_in_] USHORT delay
*
*  Returns:
*   OK - If delay set is success.Otherwise Not.
******************************************************************************/
STATUS  STORAGE_API_SetAudioOutputDelay(_in_ STORAGE_DIGITAL_AUDIO_DEVICE audio_device ,_in_ USHORT delay);

/******************************************************************************
*  Function Name :  STORAGE_API_GetDolbyDecoderSupport
*****************************************************************************/
/*!
*  @brief    This funtion is used to Return the capability of the audio port selected
*
*  @param[_in_] DIGITAL_AUDIO_DEVICE audio_device
*        [_out_]BOOLEAN *dd_decoder_present
*        [_out_]DIGITAL_AUDIO_OUTPUT_FORMAT *audio_device_support
*        [_out_]OPMODE_SUPPORT *op_mode_switching
*
* @return   STATUS
*           OK  on success.
*           ILLEGAL_PARAMETER     If the given prefernce is not valid.
******************************************************************************/
STATUS  STORAGE_API_GetDolbyDecoderSupport(_in_ STORAGE_DIGITAL_AUDIO_DEVICE audio_device ,
    _out_  BOOLEAN *dd_decoder_present,_out_ DIGITAL_AUDIO_OUTPUT_FORMAT *audio_device_support,
    _out_ OPMODE_SUPPORT *op_mode_switching);

/******************************************************************************
*  Function Name :  STORAGE_API_GetWishList
*****************************************************************************/
/*!
*  @brief    This funtion is used to get the wish list
*
*  @param[_out_]NVRAM_WISH_LIST_ITEM wish_list_item
*
* @return STATUS
*         OK -on success.
*         ILLEGAL_PARAMETER-If the given prefernce is not valid.
******************************************************************************/
STATUS STORAGE_API_GetWishList(_out_ NVRAM_WISH_LIST_ITEM* wish_list_item);

/******************************************************************************
*  Function Name :  STORAGE_API_PutWishList
*****************************************************************************/
/*!
*  @brief    This funtion is used to set the wish list
*
*  @param[_in_]NVRAM_WISH_LIST_ITEM wish_list_item
*
* @return STATUS
*         OK -on success.
*         ILLEGAL_PARAMETER-If the given prefernce is not valid.
******************************************************************************/
STATUS STORAGE_API_PutWishList(_in_ NVRAM_WISH_LIST_ITEM* wish_list_item);

/******************************************************************************
*  Function Name :  STORAGE_API_PutWishListItem
*****************************************************************************/
/*!
*  @brief    This funtion is used to put the wish list item
*
*  @param[_in_]NVRAM_WISH_LIST_ITEM *wish_list_item
*  @param[_in_]USHORT nv_idx
*
* @return STATUS
*         OK -on success.
*         ILLEGAL_PARAMETER-If the given prefernce is not valid.
******************************************************************************/
STATUS STORAGE_API_PutWishListItem(_in_ NVRAM_WISH_LIST_ITEM *wish_list_item, _in_ USHORT nv_idx);

/******************************************************************************
*  Function Name :  STORAGE_API_GetWishListItem
*****************************************************************************/
/*!
*  @brief    This funtion is used to get the wish list item
*
*  @param[_out_]NVRAM_WISH_LIST_ITEM *wish_list_item
*  @param[_in_]USHORT nv_idx
*
* @return STATUS
*         OK -on success.
*         ILLEGAL_PARAMETER-If the given prefernce is not valid.
******************************************************************************/
STATUS STORAGE_API_GetWishListItem(_out_ NVRAM_WISH_LIST_ITEM *wish_list_item, _in_ USHORT nv_idx);

/******************************************************************************
*  Function Name :  STORAGE_API_GetFrontEndConfiguration
*****************************************************************************/
/*!
*  @brief    This funtion is used to get the FrontEndConfiguration
*
*  @param[_in_]USHORT count
*  @param[_out_]NVRAM_FRONTEND_CONFIGURATION nv_config
*
* @return STATUS
*         OK -on success.
*         ILLEGAL_PARAMETER-If the given prefernce is not valid.
******************************************************************************/
STATUS STORAGE_API_GetFrontEndConfiguration(_in_ USHORT count,
    _out_ NVRAM_FRONTEND_CONFIGURATION *nv_config);

/******************************************************************************
*  Function Name :  STORAGE_API_SetFrontEndConfiguration
*****************************************************************************/
/*!
*  @brief    This funtion is used to Set the preference given by user for the
*            desired audio Output
*
*  @param[_in_]USHORT count
*  @param[_in_]NVRAM_FRONTEND_CONFIGURATION nv_config
*
* @return STATUS
*         OK -on success.
*         ILLEGAL_PARAMETER-If the given prefernce is not valid.
******************************************************************************/
STATUS STORAGE_API_SetFrontEndConfiguration(_in_ USHORT count,
    _in_ NVRAM_FRONTEND_CONFIGURATION *nv_config);

/******************************************************************************
*  Function Name :  STORAGE_API_GetNetworkConnectionPath
*****************************************************************************/
/*!
*  @brief    This funtion is used to get the Network Connection path
*
*  @param[_in_]USHORT count
*  @param[_out_]NVRAM_NETWORK_CONNECTION_PATH nv_config
*
* @return STATUS
*         OK -on success.
*         ILLEGAL_PARAMETER-If the given prefernce is not valid.
******************************************************************************/
STATUS STORAGE_API_GetNetworkConnectionPath(_out_ NVRAM_NETWORK_CONNECTION_PATH *nv_config, _in_ USHORT nv_index);

/******************************************************************************
*  Function Name :  STORAGE_API_SetNetworkConnectionPath
*****************************************************************************/
/*!
*  @brief    This funtion is used to Set Network Connection path
*
*  @param[_in_]USHORT count
*  @param[_in_]NVRAM_NETWORK_CONNECTION_PATH nv_config
*
* @return STATUS
*         OK -on success.
*         ILLEGAL_PARAMETER-If the given prefernce is not valid.
******************************************************************************/
STATUS STORAGE_API_SetNetworkConnectionPath(_in_ NVRAM_NETWORK_CONNECTION_PATH *nv_config, _in_ USHORT nv_index);

/******************************************************************************
*  Function Name :  STORAGE_API_PutServerURL
*****************************************************************************/
/*!
*  @brief    This funtion is used to set the server URL info to persistent storage*

*  @param[_in_]NVRAM_SERVER_URL_INFO nv_url_info
*  @param[_in_]USHORT client_index
*
* @return STATUS
*         OK -on success.
*         ILLEGAL_PARAMETER-If the given prefernce is not valid.
******************************************************************************/
STATUS STORAGE_API_PutServerURL(_in_ NVRAM_SERVER_URL_INFO *nv_url_info, _in_ USHORT client_index);

/******************************************************************************
*  Function Name :  STORAGE_API_GetServerURL
*****************************************************************************/
/*!
*  @brief    This funtion is used to Get the server URL info from persistent storage.
*
*  @param[_out_]NVRAM_SERVER_URL_INFO nv_url_info
*  @param[_in_]USHORT client_index
*
* @return STATUS
*         OK -on success.
*         ILLEGAL_PARAMETER-If the given prefernce is not valid.
******************************************************************************/
STATUS STORAGE_API_GetServerURL(_out_ NVRAM_SERVER_URL_INFO *nv_url_info, _in_ USHORT client_index);

#ifdef FEATURE_GENERIC_QR_CODE_SUPPORT
/******************************************************************************
*  Function Name :  STORAGE_API_GetDefaultURL
*****************************************************************************/
/*!
*  @brief    This funtion is used to Get the Qrcode URL info from persistent storage.
*
*  @param[_out_]NVRAM_QRCODE_URL_INFO nv_url_info
*
*
* @return STATUS
*         OK -on success.
*         ILLEGAL_PARAMETER-If the given prefernce is not valid.
******************************************************************************/
STATUS STORAGE_API_GetQrcodeURL(_out_ NVRAM_QRCODE_URL_INFO *nv_url_info);

/******************************************************************************
*  Function Name :  STORAGE_API_PutDefaultURL
*****************************************************************************/
/*!
*  @brief    This funtion is used to set the Qrcode URL info to persistent storage*

*  @param[_in_]NVRAM_QRCODE_URL_INFO nv_url_info
*
*
* @return STATUS
*         OK -on success.
*         ILLEGAL_PARAMETER-If the given prefernce is not valid.
******************************************************************************/
STATUS STORAGE_API_PutQrcodeURL(_in_ NVRAM_QRCODE_URL_INFO *nv_url_info);
#endif

/******************************************************************************
*  Function Name :  STORAGE_API_GetCustomOSDSettings
*****************************************************************************/
/*!
*  @brief    This funtion is used to Get Custom OSD Settings.
*
*  @param[_out_]NVRAM_CUSTOM_OSD_SETTINGS OSDSettings
*
* @return STATUS
*         OK -on success.
*         ILLEGAL_PARAMETER-If the given prefernce is not valid.
******************************************************************************/
STATUS STORAGE_API_GetCustomOSDSettings(_out_ NVRAM_CUSTOM_OSD_SETTINGS *OSDSettings);

/******************************************************************************
*  Function Name :  STORAGE_API_PutCustomOSDSettings
*****************************************************************************/
/*!
*  @brief    This funtion is used to Get the server URL info from persistent storage.
*
*  @param[_in_]NVRAM_CUSTOM_OSD_SETTINGS OSDSettings
*
* @return STATUS
*         OK -on success.
*         ILLEGAL_PARAMETER-If the given prefernce is not valid.
******************************************************************************/
STATUS STORAGE_API_PutCustomOSDSettings(_in_ NVRAM_CUSTOM_OSD_SETTINGS *OSDSettings);

/******************************************************************************
*  Function Name :  STORAGE_API_GetAppMenuBlockConfig
*****************************************************************************/
/*!
*  @brief    This funtion is used to Get the application menu block settings from persistent storage.
*
*  @param[_out_]NVRAM_APP_MENU_BLOCK_CONFIG *block_config
*
* @return STATUS
*         OK -on success.
*         ILLEGAL_PARAMETER-If the given prefernce is not valid.
******************************************************************************/
STATUS STORAGE_API_GetAppMenuBlockConfig(_out_ NVRAM_APP_MENU_BLOCK_CONFIG *block_config);

/******************************************************************************
*  Function Name :  STORAGE_API_PutAppMenuBlockConfig
*****************************************************************************/
/*!
*  @brief    This funtion is used to put the application menu block settings into persistent storage.
*
*  @param[_out_]NVRAM_APP_MENU_BLOCK_CONFIG *block_config
*
* @return STATUS
*         OK -on success.
*         ILLEGAL_PARAMETER-If the given prefernce is not valid.
******************************************************************************/
STATUS STORAGE_API_PutAppMenuBlockConfig(_in_ NVRAM_APP_MENU_BLOCK_CONFIG *block_config);

/******************************************************************************
*  Function Name :  STORAGE_API_GetActiveVideoOutputPorts
*****************************************************************************/
/*!
*  @brief This funtion is used to get the active video output port value
*   into persistent storage.
*
*  @param[_out_]NVRAM_ACTIVE_VIDEO_OUTPUT_PORT *video_ports
*
* @return STATUS
*         OK -on success.
*         ILLEGAL_PARAMETER-If the given prefernce is not valid.
******************************************************************************/
STATUS STORAGE_API_GetActiveVideoOutputPorts(_out_ NVRAM_ACTIVE_VIDEO_OUTPUT_PORT *video_ports);

/******************************************************************************
*  Function Name :  STORAGE_API_SetActiveVideoOutputPorts
*****************************************************************************/
/*!
*  @brief This funtion is used to put the active video output port value
*   into persistent storage.
*
*  @param[_in_]NVRAM_ACTIVE_VIDEO_OUTPUT_PORT *video_ports
*
* @return STATUS
*         OK -on success.
*         ILLEGAL_PARAMETER-If the given prefernce is not valid.
******************************************************************************/
STATUS STORAGE_API_SetActiveVideoOutputPorts(_in_ NVRAM_ACTIVE_VIDEO_OUTPUT_PORT *video_ports);

/******************************************************************************
*  Function Name :  STORAGE_API_GetPlaybackControlSettings
*****************************************************************************/
/*!
*  @brief This funtion is used to get the Playback Control Settings from
*   persistent storage.
*
*  @param[_Out_]NVRAM_PLAYBACK_CONTROL_SETTINGS *playback_control_settings
*
* @return STATUS
*         OK -on success.
*         ILLEGAL_PARAMETER-If the given prefernce is not valid.
******************************************************************************/
STATUS STORAGE_API_GetPlaybackControlSettings(_out_ NVRAM_PLAYBACK_CONTROL_SETTINGS *playback_control_settings);

/******************************************************************************
*  Function Name :  STORAGE_API_PutPlaybackControlSettings
*****************************************************************************/
/*!
*  @brief This funtion is used to put the Playback Control Settings into
* persistent storage.
*
*  @param[_in_]NVRAM_PLAYBACK_CONTROL_SETTINGS *playback_control_settings
*
* @return STATUS
*         OK -on success.
*         ILLEGAL_PARAMETER-If the given prefernce is not valid.
******************************************************************************/
STATUS STORAGE_API_PutPlaybackControlSettings(_in_ NVRAM_PLAYBACK_CONTROL_SETTINGS *playback_control_settings);

/*******************************************************************************
*  Function Name :  STORAGE_API_GetSystemSettings
*******************************************************************************/
/*!
 *  @brief This funtion is used to get the System Settings from persistent
 *  storage.
 *
 *  @param[_out_]NVRAM_SYSTEM_SETTINGS *nvram_system_settings
 *
 *  @return STATUS
 *         OK - on success.
 *         ILLEGAL_PARAMETER - ILLEGAL_PARAMETER
 *         NSTATUS_ERROR_CSUM - On Checksum failure.
 *         NSTATUS_ERROR_EMPTY - If inuse flag is not set.
 ******************************************************************************/
STATUS STORAGE_API_GetSystemSettings(_out_ NVRAM_SYSTEM_SETTINGS *nvram_system_settings);

/*******************************************************************************
*  Function Name :  STORAGE_API_PutSystemSettings
*******************************************************************************/
/*!
 *  @brief This funtion is used to put the System Settings into persistent
 *  storage.
 *
 *  @param[_in_]NVRAM_SYSTEM_SETTINGS *nvram_system_settings
 *
 *  @return STATUS
 *         OK -on success.
 *         ILLEGAL_PARAMETER - ILLEGAL_PARAMETER
 *         NSTATUS_ERROR_CSUM - On Checksum failure.
 *         NSTATUS_ERROR_EMPTY - If inuse flag is not set.
 ******************************************************************************/
STATUS STORAGE_API_PutSystemSettings(_in_ NVRAM_SYSTEM_SETTINGS *nvram_system_settings);

#ifdef ENGINE_PVR_TO_DVRLITE_STACK_MIGRATION
/*******************************************************************************
*  Function Name :  STORAGE_API_GetPVRToDVRLITEMapperBit
*******************************************************************************/
/*!
 *  @brief This funtion is used to get the Mapper bit which signifies
 *  whether one time mapper is executed or not.
 *
 *  @param[_out_]BOOLEAN *bit_value
 *
 *  @return STATUS
 *         OK -on success.
 *         ILLEGAL_PARAMETER - ILLEGAL_PARAMETER
 ******************************************************************************/
STATUS STORAGE_API_GetPVRToDVRLITEMapperBit(_out_ BOOLEAN *bit_value);

/*******************************************************************************
*  Function Name :  STORAGE_API_SetPVRToDVRLITEMapperBit
*******************************************************************************/
/*!
 *  @brief This funtion is used to set the mapper bit after executing the one time
 *  mapper while migrating from PVR to DVRLITE
 *
 *  @return STATUS
 *         OK -on success.
 ******************************************************************************/
STATUS STORAGE_API_SetPVRToDVRLITEMapperBit(void);
#endif

/*******************************************************************************
*  Function Name :  STORAGE_API_GetCustomService
*******************************************************************************/
/*!
 *  @brief This funtion is used to get the Custom Service List from persistent
 *  storage.
 *
 *  @param[_out_]CUSTOM_SERVICE *custom_serv
 *
 *  @return STATUS
 *         OK - on success.
 *         ILLEGAL_PARAMETER - ILLEGAL_PARAMETER
 *         NSTATUS_ERROR_CSUM - On Checksum failure.
 *         NSTATUS_ERROR_EMPTY - If inuse flag is not set.
 ******************************************************************************/
STATUS STORAGE_API_GetCustomServiceList(_out_ CUSTOM_SERVICE *custom_serv);
/*******************************************************************************
*  Function Name :  STORAGE_API_PutCustomService
*******************************************************************************/
/*!
 *  @brief This funtion is used to set the Custom Service to persistent
 *  storage.
 *
 *  @param[_in_]CUSTOM_SERVICE *custom_serv
 *
 *  @return STATUS
 *         OK - on success.
 *         ILLEGAL_PARAMETER - ILLEGAL_PARAMETER
 *         NSTATUS_ERROR_CSUM - On Checksum failure.
 *         NSTATUS_ERROR_EMPTY - If inuse flag is not set.
 ******************************************************************************/
STATUS STORAGE_API_PutCustomServiceList(_in_ CUSTOM_SERVICE *custom_serv);

/*******************************************************************************
*  Function Name :  STORAGE_API_GetBoxPurchaseMode
*******************************************************************************/
/*!
 *  @brief This funtion is used to get the Box Purchase Mode from persistent
 *  storage.
 *
 *  @param[_out_]UBYTE *box_mode
 *
 *  @return STATUS
 *         OK - on success.
 *         ILLEGAL_PARAMETER - ILLEGAL_PARAMETER
 *         NSTATUS_ERROR_CSUM - On Checksum failure.
 *         NSTATUS_ERROR_EMPTY - If inuse flag is not set.
 ******************************************************************************/
STATUS STORAGE_API_GetBoxPurchaseMode(_out_ UBYTE *box_mode);

/*******************************************************************************
*  Function Name :  STORAGE_API_PutBoxPurchaseMode
*******************************************************************************/
/*!
 *  @brief This funtion is used to set the Box purchase mode to persistent
 *  storage.
 *
 *  @param[_in_]UBYTE box_mode
 *
 *  @return STATUS
 *         OK - on success.
 *         ILLEGAL_PARAMETER - ILLEGAL_PARAMETER
 *         NSTATUS_ERROR_CSUM - On Checksum failure.
 *         NSTATUS_ERROR_EMPTY - If inuse flag is not set.
 ******************************************************************************/
STATUS STORAGE_API_PutBoxPurchaseMode(_in_ UBYTE box_mode);

#ifdef FEATURE_TIME_BASED_BLOCK
/*******************************************************************************
*  Function Name :  STORAGE_API_GetTimeBasedBlockConfig
*******************************************************************************/
/*!
 *  @brief This funtion is used to get the Time Based Config from persistent
 *  storage.
 *
 *  @param[_out_]STORAGE_TIME_BASED_BLOCK_CONFIG *time_based_block_config
 *		  [_in_]USHORT slot_index
 *
 *  @return STATUS
 *         OK - on success.
 *         ILLEGAL_PARAMETER - ILLEGAL_PARAMETER
 *         NSTATUS_ERROR_CSUM - On Checksum failure.
 *         NSTATUS_ERROR_EMPTY - If inuse flag is not set.
 ******************************************************************************/
STATUS STORAGE_API_GetTimeBasedBlockConfig(_out_ STORAGE_TIME_BASED_BLOCK_CONFIG *time_based_block_config,_in_ USHORT slot_index);

/*******************************************************************************
*  Function Name :  STORAGE_API_PutTimeBasedBlockConfig
*******************************************************************************/
/*!
 *  @brief This funtion is used to put the Time Based Config into persistent
 *  storage.
 *
 *  @param[_in_]STORAGE_TIME_BASED_BLOCK_CONFIG *time_based_block_config
 * 		  [_in_]USHORT slot_index
 *
 *  @return STATUS
 *         OK -on success.
 *         ILLEGAL_PARAMETER - ILLEGAL_PARAMETER
 *         NSTATUS_ERROR_CSUM - On Checksum failure.
 *         NSTATUS_ERROR_EMPTY - If inuse flag is not set.
 ******************************************************************************/
STATUS STORAGE_API_PutTimeBasedBlockConfig(_in_ STORAGE_TIME_BASED_BLOCK_CONFIG *time_based_block_config,_in_ USHORT slot_index);
#endif /*FEATURE_TIME_BASED_BLOCK*/
/*!
*  @} @skip storage_nvram_functionality
*/

/******************************************************************************
*
* Storage - Flash related functionality
*
*******************************************************************************/

/*! @addtogroup storage_flash_functionality
*
* @{
*/

/*************************************************************************
* Function Name:	  STORAGE_API_GetFileSize
*************************************************************************/
/*!
* @brief  Get the size of an FFS file identified by file_id
*
* @return  FFS_ERR_OK if succesful else one of FFS_ERROR values
*
* @param [_in_]      USHORT  file_id    File id of the file
*              [_out_]    ULONG    *file_size  Size of the file
*
************************************************************************/
FFS_ERROR STORAGE_API_GetFileSize(_in_ ULONG file_id, _out_ ULONG* file_size);

/************************************************************************
* Function:	  STORAGE_API_GetFileInfo
*************************************************************************/
/*!
*@brief  Get the file Id and size of an opened FFS file
*
*@return:		 FFS_ERR_OK if succesful else one of FFS_ERROR values
*
* @param:
*		  [_in_]		file_name of the file
*		  [_out_]		*file_id    File id of the file
*		  [_out_]		*file_size  Size of the file
************************************************************************/
FFS_ERROR STORAGE_API_GetFileInfo(_in_ UBYTE *file_name, _out_ ULONG *file_id, _out_ ULONG *file_size);

/************************************************************************
* Function:	  STORAGE_API_ReadFile
*************************************************************************/
/*!
* @brief  Read a FFS file identified by file_id, from
*				 "offset" bytes upto "size" bytes into  "data"
*
* @return:		 FFS_ERR_OK if succesful else one of FFS_ERROR values
*
* @param:
*		  [_in_] file_id  File id of the file
*		  [_in_] offset   Offset into file from where "read" should
*							begin
*		  [_in_] size     Length of the data to be read from file
*		  [_out_] data     UBYTE array into which data is read
************************************************************************/
FFS_ERROR STORAGE_API_ReadFile(_in_ ULONG file_id, _in_ ULONG offset, _out_ UBYTE *data, _in_ ULONG* size);

/************************************************************************
* Function:	  STORAGE_API_WriteFile
*************************************************************************/
/*!
* @brief  Write block of "data" to an FFS file identified
*				 by file_id, starting from "offset" bytes upto "size"
*
* @return:		 FFS_ERR_OK if succesful else one of FFS_ERROR values
*
* @param:
*		 [_in_] file_id  File id of the file
*		 [_in_] offset   Offset into file from where "write" should
*							begin
*		 [_in_] size     Length of the data to be written to file
*		 [_in_] data     UBYTE array from which data is written
************************************************************************/
FFS_ERROR STORAGE_API_WriteFile(_in_ ULONG file_id, _in_ ULONG offset, _in_ UBYTE *data, _in_ ULONG size);

/************************************************************************
* Function:	  STORAGE_API_GetFile
************************************************************************/
/*!
* @brief  Opens an existing file or creates a new file.
*				 Argument file_size is used only when the file_mode is
*               O_WRONLY OR O_RDWR, to determine the size of the
*				 file to be created.
*			1)	 If the file_mode is O_RDONLY, file is just opened.
*			2)	 If the file_mode is O_WRONLY or O_RDWR, then try to
*				 create the file. If the file already exists, then
*				 delete it and recreate it
*
* @return:		 FFS_ERR_OK if succesful else one of FFS_ERROR values
*
* @param:
*		[_in_]IN file_name First time the file is identified by name
*		[_in_] file_mode READ, WRITE or READ_WRITE
*		[_in_] file_size Size of the file.
*		[_out_] file_id  ID of the file opened/Got
**************************************************************************/
FFS_ERROR STORAGE_API_GetFile(_in_ UBYTE *file_name, _in_ OPEN_MODE file_open_mode, _in_ ULONG file_size,
    _in_ BOOLEAN create, _out_ ULONG* file_id);

/************************************************************************
* Function:	  STORAGE_API_GetFileData
*************************************************************************/
/*!
* @brief  Get the contents of a file identified by file_name.This function allocates memory for file
*           data and returns the pointer to it.The caller needs to free the memory using APIFree() API.
*
* @return:		 The pointer to file data is sucessful, else NULL
*
* @param:
* [_in_]  file_name Name of the file to be read
*		 [_out_] size	  Size of the file.
*
*************************************************************************/
FFS_ERROR STORAGE_API_GetFileData(_in_ UBYTE *file_name, _out_ ULONG* size,_out_ UBYTE** data);

/*************************************************************************
* Function Name:	  STORAGE_API_DeleteFile
*************************************************************************/
/* !
* @brief  Delete a FFS file identified by file_id
*
* @return : FFS_ERR_OK if succesful else one of FFS_ERROR values
*
* @param[_in_]    USHORT  IN   file_name of the file to be deleted
**************************************************************************/
FFS_ERROR  STORAGE_API_DeleteFile(_in_ UBYTE* file_name);

/************************************************************************
* Function:	 STORAGE_API_CloseFile
************************************************************************/
/* !
* @brief  Close the requested opened file identified by file ID.
*
* @return:		 FFS_ERR_OK if succesful else one of FFS_ERROR values
*
* @param:
*		 [_in_] file ID.
*
************************************************************************/
FFS_ERROR STORAGE_API_CloseFile(_in_ ULONG file_id);

/************************************************************************
* Function:  STORAGE_API_CreateDirectory
*************************************************************************/
/* !
* @brief Creates new directory in FF
* @param:   IN directory name
* @return: FFS_ERR_OK if succesful else one of FFS_ERROR values
*
*
************************************************************************/
FFS_ERROR  STORAGE_API_CreateDirectory(_in_ UBYTE *directory_name);

/************************************************************************
* Function:  STORAGE_API_DeleteDirectory
*************************************************************************/
/* !
* @brief Delete existing directory in FFS
* @param:   IN directory name
* @return: FFS_ERR_OK if succesful else one of FFS_ERROR values
*
*
************************************************************************/
FFS_ERROR  STORAGE_API_DeleteDirectory(_in_ UBYTE *directory_name);

/************************************************************************
* Function:  STORAGE_API_GetNumOfFiles
*************************************************************************/
/* !
* @brief Returns number of files of given directory and within the directories
* @param:   IN directory name
* @return: Number of available files
*
*
************************************************************************/
ULONG  STORAGE_API_GetNumOfFiles(_in_ UBYTE *directory_name);

/************************************************************************
* Function:  STORAGE_API_GetFileNames
*************************************************************************/
/* !
* @brief List of file names of given directory and within the directories
* @param: IN - directory name
*         IN_OUT - number of Files as input, file names are output
* @return: FFS_ERR_OK if succesful else one of FFS_ERROR values
*
*
***********************************************************************/
FFS_ERROR  STORAGE_API_GetFileNames(_in_ UBYTE *directory_name,
    _in_out_ FFS_ACTIVE_FILES_INFO *active_file_info);

/******************************************************************************
*  Function Name :  STORAGE_API_GetEpgAdsConfig
*****************************************************************************/
/*!
*  @brief    This funtion is used to get the Epg ads confiruration into nvram.
*
*  @param[_out_]STORAGE_EPG_ADS_CONFIG *epg_ads_config
*
* @return STATUS
*         OK -on success.
*         ILLEGAL_PARAMETER-If the given prefernce is not valid.
******************************************************************************/
STATUS STORAGE_API_GetEpgAdsConfig(_out_ STORAGE_EPG_ADS_CONFIG *epg_ads_config);

/******************************************************************************
*  Function Name :  STORAGE_API_PutEpgAdsConfig
*****************************************************************************/
/*!
*  @brief    This funtion is used to put the Epg ads confiruration into nvram.
*
*  @param[_in_]STORAGE_EPG_ADS_CONFIG *epg_ads_config
*
* @return STATUS
*         OK -on success.
*         ILLEGAL_PARAMETER-If the given prefernce is not valid.
******************************************************************************/
STATUS STORAGE_API_PutEpgAdsConfig(_in_ STORAGE_EPG_ADS_CONFIG *epg_ads_config);

#if defined (FEATURE_ENABLE_GROUP_HISTORY) || defined (FEATURE_ENABLE_SUBSCRIPTION_HISTORY)
/************************************************************************
* Function:  STORAGE_API_PutUnifiedContentIdentifier
*************************************************************************/
/* !
* @brief This function is used to put nvram_unified_content_id into nvram
* @param: IN - slot_index
*         IN - nvram_unified_content_id
* @return: OK if succesful else one of ERROR values
*
*
***********************************************************************/
STATUS  STORAGE_API_PutUnifiedContentIdentifier(
         _in_ NVRAM_UNIFIED_CONTENT_IDENTIFIER *nv_content_id,
         _in_ USHORT slot_index);

/************************************************************************
* Function:  STORAGE_API_GetUnifiedContentIdentifier
*************************************************************************/
/* !
* @brief This function is used to get nvram_unified_content_id from nvram
* @param: IN - slot_index
*         OUT - nvram_unified_content_id
* @return: OK if succesful else one of ERROR values
*
*
***********************************************************************/
STATUS  STORAGE_API_GetUnifiedContentIdentifier(
        _out_ NVRAM_UNIFIED_CONTENT_IDENTIFIER *nv_content_id,
         _in_ USHORT slot_index);
#endif

/******************************************************************************
*  Function Name :  STORAGE_API_PutSDOSDSafeArea
*****************************************************************************/
/*!
*  @brief    This funtion is used to put the SD OSD SafeArea configuration into nvram.
*
*  @param[_in_]STORAGE_SD_OSD_SAFE_AREA *osd_area
*
* @return STATUS
*         OK -on success.
*         ILLEGAL_PARAMETER-If the given prefernce is not valid.
******************************************************************************/
STATUS STORAGE_API_PutSDOSDSafeArea(_in_ STORAGE_SD_OSD_SAFE_AREA *osd_area);

/******************************************************************************
*  Function Name :  STORAGE_API_GetSDOSDSafeArea
*****************************************************************************/
/*!
*  @brief    This funtion is used to get the SD OSD SafeArea configuration from nvram.
*
*  @param[_out_]STORAGE_SD_OSD_SAFE_AREA *osd_area
*
* @return STATUS
*         OK -on success.
*         ILLEGAL_PARAMETER-If the given prefernce is not valid.
******************************************************************************/
STATUS STORAGE_API_GetSDOSDSafeArea(_out_ STORAGE_SD_OSD_SAFE_AREA *osd_area);

/******************************************************************************
*  Function Name :  STORAGE_API_GetPPVConfiguration
*****************************************************************************/
/*!
*  @brief    This funtion is used to get the PPV configuration from nvram.
*
*  @param[_out_]PPV_CONFIGURATION *ppv_config
*
* @return STATUS
* @return: OK if succesful else one of ERROR values
******************************************************************************/
STATUS STORAGE_API_GetPPVConfiguration(_out_ STORAGE_PPV_CONFIGURATION *ppv_config);

/******************************************************************************
*  Function Name :  STORAGE_API_SetPPVConfiguration
*****************************************************************************/
/*!
*  @brief    This funtion is used to put the PPV configuration into nvram.
*
*  @param[_in_]PPV_CONFIGURATION *ppv_config
*
* @return STATUS
* @return: OK if succesful else one of ERROR values
******************************************************************************/
STATUS STORAGE_API_SetPPVConfiguration(_in_ STORAGE_PPV_CONFIGURATION *ppv_config);


#ifdef FEATURE_SKIPPED_SERVICE
/******************************************************************************
*  Function Name :  STORAGE_API_GetSkippedChannelList
*****************************************************************************/
/*!
*  @brief         This funtion to get skipped channel list from nvram
*
*  @param[_out_] SKIPPED_CHANNEL *skipped_channel_list
*
*  @return    Returns the status of the request as STATUS.
*             Possible values are,
*                 OK - on success.
*                 ILLEGAL_PARAMETER - ILLEGAL_PARAMETER
*                 NSTATUS_ERROR_CSUM - On Checksum failure.
*                 NSTATUS_ERROR_EMPTY - If inuse flag is not set.
*
******************************************************************************/
STATUS  STORAGE_API_GetSkippedChannelList(_out_ SKIPPED_CHANNEL *skipped_channel_list);

/******************************************************************************
*  Function Name :  STORAGE_API_PutSkippedChannelList
*****************************************************************************/
/*!
*  @brief         This funtion to put skipped channel list into nvram
*
*  @param[_in_]  SKIPPED_CHANNEL *skipped_channel_list
*
*  @return    Returns the status of the request as STATUS.
*             Possible values are,
*                 OK - on success.
*                 ILLEGAL_PARAMETER - ILLEGAL_PARAMETER
*                 NSTATUS_ERROR_CSUM - On Checksum failure.
*                 NSTATUS_ERROR_EMPTY - If inuse flag is not set.
*
******************************************************************************/
STATUS  STORAGE_API_PutSkippedChannelList(_in_ const SKIPPED_CHANNEL *skipped_channel_list);
#endif /* FEATURE_SKIPPED_SERVICE */

/******************************************************************************
*  Function Name :  STORAGE_API_GetDynamicFontDownlaodCfg
*****************************************************************************/
/*!
*  @brief         This funtion to get dynamic font download config from nvram
*
*  @param[_out_] STORAGE_DYNAMIC_FONT_DOWNLOAD_CONFIG *font_download_cfg
*
*  @return    Returns the status of the request as STATUS.
*             Possible values are,
*                 OK - on success.
*                 ERROR - other cases
*
******************************************************************************/

STATUS STORAGE_API_GetDynamicFontDownlaodCfg(_out_ STORAGE_DYNAMIC_FONT_DOWNLOAD_CONFIG *font_download_cfg);

/******************************************************************************
*  Function Name :  STORAGE_API_PutDynamicFontDownlaodCfg
*****************************************************************************/
/*!
*  @brief         This funtion to persist dynamic font download config in nvram
*
*  @param [_in_] STORAGE_DYNAMIC_FONT_DOWNLOAD_CONFIG *font_download_cfg
*
*  @return    Returns the status of the request as STATUS.
*             Possible values are,
*                 OK - on success.
*                 ERROR - other cases
*
******************************************************************************/
STATUS STORAGE_API_PutDynamicFontDownlaodCfg(_in_ STORAGE_DYNAMIC_FONT_DOWNLOAD_CONFIG *font_download_cfg);

/*!
*  @} @skip storage_flash_functionality
*/

#ifdef ERROR_PERSIST_MEDIUM_NVRAM
/******************************************************************************
*  Function Name :  STORAGE_API_PutCriticalError
*****************************************************************************/
/*!
*  @brief         This funtion is used to persist critical error message
*
*  @param [_in_] CRITICAL_ERROR *critical_error_msg
*		   [_in_] 	USHORT slot_index
*
*  @return    Returns the status of the request as STATUS.
*             Possible values are,
*                 OK - on success.
*                 ERROR - other cases
*
******************************************************************************/
STATUS  STORAGE_API_PutCriticalError(_in_ CRITICAL_ERROR *critical_error_msg, _in_ USHORT slot_index);

/******************************************************************************
*  Function Name :  STORAGE_API_GetCriticalError
*****************************************************************************/
/*!
*  @brief         This funtion is used to get the critical error message from NVRAM
*
*  @param [_out_] CRITICAL_ERROR *critical_error_msg
*		   [_in_] 	USHORT slot_index
*
*  @return    Returns the status of the request as STATUS.
*             Possible values are,
*                 OK - on success.
*                 ERROR - other cases
*
******************************************************************************/

STATUS  STORAGE_API_GetCriticalError(_out_ CRITICAL_ERROR *critical_error_msg, _in_ USHORT slot_index);

#endif /*ERROR_PERSIST_MEDIUM_NVRAM*/

#if defined (FEATURE_MEDIA_GATEWAY_CLIENT) || defined (FEATURE_MRDVR_SRS_CLIENT)
/******************************************************************************
*  Function Name :  STORAGE_API_PutMediaServerSettings
*****************************************************************************/
/*!
*  @brief         This funtion is used to persist the MediaServer settings
*
*  @param [_in_] MEDIASERVER_SETTINGS* mediaserver_settings
*
*
*  @return    Returns the status of the request as STATUS.
*             Possible values are,
*                 OK - on success.
*                 ERROR - other cases
*
******************************************************************************/
STATUS  STORAGE_API_PutMediaServerSettings(_in_ MEDIASERVER_SETTINGS* mediaserver_settings);


/******************************************************************************
*  Function Name :  STORAGE_API_GetMediaServerSettings
*****************************************************************************/
/*!
*  @brief         This funtion is used to get the MediaServer settings from NVRAM
*
*  @param [_out_] MEDIASERVER_SETTINGS* mediaserver_settings
*
*
*  @return    Returns the status of the request as STATUS.
*             Possible values are,
*                 OK - on success.
*                 ERROR - other cases
*
******************************************************************************/

STATUS  STORAGE_API_GetMediaServerSettings(_out_ MEDIASERVER_SETTINGS* mediaserver_settings);

#endif


/******************************************************************************
*  Function Name :  STORAGE_API_GetEEDIDConfig
*****************************************************************************/
/*!
*  @brief         This funtion is used to get the edid config from NVRAM
*
*  @param [_out_] STORAGE_EDID_CONFIG* edid_settings
*
*
*  @return    Returns the status of the request as STATUS.
*             Possible values are,
*                 OK - on success.
*                 ERROR - other cases
*
******************************************************************************/

STATUS STORAGE_API_GetEEDIDConfig(_out_ STORAGE_EDID_CONFIG *edid_settings);

/******************************************************************************
*  Function Name :  STORAGE_API_PutEEDIDConfig
*****************************************************************************/
/*!
*  @brief         This funtion is used to get the edid cobfuguratiions from NVRAM
*
*  @param [_out_] STORAGE_EDID_CONFIG* edid_settings
*
*
*  @return    Returns the status of the request as STATUS.
*             Possible values are,
*                 OK - on success.
*                 ERROR - other cases
*
******************************************************************************/
STATUS  STORAGE_API_PutEEDIDConfig(_in_ STORAGE_EDID_CONFIG *edid_settings);


/******************************************************************************
*  Function Name :  STORAGE_API_GetWishListEx
*****************************************************************************/
/*!
*  @brief    This funtion is used to get the wish list Ext
*
*  @param[_out_]NVRAM_WISH_LIST_EX_ITEM wish_list_item
*
* @return STATUS
*         OK -on success.
*         ILLEGAL_PARAMETER-If the given prefernce is not valid.
******************************************************************************/
STATUS STORAGE_API_GetWishListEx(_out_ NVRAM_WISH_LIST_EX_ITEM* wish_list_item);

/******************************************************************************
*  Function Name :  STORAGE_API_PutWishList
*****************************************************************************/
/*!
*  @brief    This funtion is used to set the wish list ext
*
*  @param[_in_]NVRAM_WISH_LIST_EX_ITEM wish_list_item
*
* @return STATUS
*         OK -on success.
*         ILLEGAL_PARAMETER-If the given prefernce is not valid.
******************************************************************************/
STATUS STORAGE_API_PutWishListEx(_in_ NVRAM_WISH_LIST_EX_ITEM* wish_list_item);

/******************************************************************************
*  Function Name :  STORAGE_API_PutWishListExItem
*****************************************************************************/
/*!
*  @brief    This funtion is used to put the wish list item ext
*
*  @param[_in_]NVRAM_WISH_LIST_EX_ITEM *wish_list_item
*  @param[_in_]USHORT nv_idx
*
* @return STATUS
*         OK -on success.
*         ILLEGAL_PARAMETER-If the given prefernce is not valid.
******************************************************************************/
STATUS STORAGE_API_PutWishListExItem(_in_ NVRAM_WISH_LIST_EX_ITEM *wish_list_item, _in_ USHORT nv_idx);

/******************************************************************************
*  Function Name :  STORAGE_API_GetWishListExItem
*****************************************************************************/
/*!
*  @brief    This funtion is used to get the wish list item
*
*  @param[_out_]NVRAM_WISH_LIST_EX_ITEM *wish_list_item
*  @param[_in_]USHORT nv_idx
*
* @return STATUS
*         OK -on success.
*         ILLEGAL_PARAMETER-If the given prefernce is not valid.
******************************************************************************/
STATUS STORAGE_API_GetWishListExItem(_out_ NVRAM_WISH_LIST_EX_ITEM *wish_list_item, _in_ USHORT nv_idx);

UBYTE STORAGE_API_CheckSum(const void *data, USHORT len);

/******************************************************************************
*  Function Name :  STORAGE_API_NvFETypesToFEArray
*****************************************************************************/

STATUS STORAGE_API_NvFETypesToFEArray(_in_ NVRAM_FRONT_END_TYPE nv_front_end_type,
    _out_ ULONG *front_end_types, _out_ USHORT *num_of_front_end);

/******************************************************************************
*  Function Name :  STORAGE_API_GetEPGPrefLangSettings
*****************************************************************************/
/*!
*  @brief    This funtion is used to Get EPG preferred language Settings.
*
*  @param[_out_]NVRAM_EPG_PREF_LANG_SETTINGS epg_pref_lang_settings
*
* @return STATUS
*         OK -on success.
*         ILLEGAL_PARAMETER-If the given prefernce is not valid.
******************************************************************************/
STATUS STORAGE_API_GetEPGPrefLangSettings(_out_ STORAGE_EPG_PREF_LANG_SETTINGS *epg_pref_lang_settings);

/******************************************************************************
*  Function Name :  STORAGE_API_PutCustomOSDSettings
*****************************************************************************/
/*!
*  @brief    This funtion is used to Store EPG preferred language Settings in persistent storage.
*
*  @param[_in_]NVRAM_EPG_PREF_LANG_SETTINGS epg_pref_lang_settings
*
* @return STATUS
*         OK -on success.
*         ILLEGAL_PARAMETER-If the given preference is not valid.
******************************************************************************/
STATUS STORAGE_API_PutEPGPrefLangSettings(_in_ STORAGE_EPG_PREF_LANG_SETTINGS *epg_pref_lang_settings);

/******************************************************************************
*  Function Name :  STORAGE_API_PutStartUpServiceRef
*****************************************************************************/
/*!
*  @brief         This funtion to put default service triplet nvram
*
*  @param[_in_]  SERVICE_REF *default_service
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the data into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/

STATUS  STORAGE_API_PutStartUpServiceRef(_in_ SERVICE_REF *default_service);

/******************************************************************************
*  Function Name :  STORAGE_API_GetStartUpServiceRef
*****************************************************************************/
/*!
*  @brief         This funtion to get default service triplet from nvram
*
*  @param[_out_]  SERVICE_REF *default_service
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the data from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/

STATUS  STORAGE_API_GetStartUpServiceRef(_in_ SERVICE_REF *default_service);


/******************************************************************************
*  Function Name :  STORAGE_API_PutStartUpServRefEnableStatus
*****************************************************************************/
/*!
*  @brief         This funtion to put startup service triplet usage info into nvram
*
*  @param[_in_]  UBYTE is_startup_serv_ref_enabled
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the data into nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutStartUpServRefEnableStatus(_in_ UBYTE is_startup_serv_ref_enabled);

/******************************************************************************
*  Function Name :  STORAGE_API_GetStartUpServRefEnableStatus
*****************************************************************************/
/*!
*  @brief         This funtion to get startup service triplet usage info from nvram
*
*  @param[_out_]  UBYTE *is_startup_serv_ref_enabled
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the data from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetStartUpServRefEnableStatus(_out_ UBYTE *is_startup_serv_ref_enabled);

/************************************************************************
 * * Function:  STORAGE_API_GetODUReprogramInfo
 * *************************************************************************/
/* !
 * * @brief This function is used to get odu_reprogram_info from nvram
 * * @param: OUT - odu_reprogram_info
 * * @return: OK if succesful else one of ERROR values
 * *
 * *
 * ***********************************************************************/
STATUS STORAGE_API_GetODUReprogramInfo(_out_ STORAGE_ODU_REPROGRAM_INFO *odu_reprogram_info);

/************************************************************************
 * * Function:  STORAGE_API_PutODUReprogramInfo
 * *************************************************************************/
/* !
 * * @brief This function is used to put odu_reprogram_info from nvram
 * * @param: OUT - odu_reprogram_info
 * * @return: OK if succesful else one of ERROR values
 * *
 * *
 * ***********************************************************************/
STATUS STORAGE_API_PutODUReprogramInfo(_in_ STORAGE_ODU_REPROGRAM_INFO *odu_reprogram_info);


#ifdef FEATURE_HDSUPPORT
/******************************************************************************
*  Function Name :  STORAGE_API_PutPbitDCVideoMode
*****************************************************************************/
/*!
*  @brief       Stores the resolution to NVRAM which will be used to restore when the Down Conversion
* 			is pBit is reverted.
*  @param[_in_]  UBYTE video_mode
*
*  @return
*                 STATUS_OK -sets the data from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS STORAGE_API_PutPbitDCVideoMode (_in_ UBYTE video_mode);
/******************************************************************************
*  Function Name :  STORAGE_API_GetPbitDCVideoMode
*****************************************************************************/
/*!
*  @brief       Retrieves the resolution from NVRAM which was stored before Down Conversion was
*			applied based on the pBit status.
*
*  @param[_out_]  UBYTE *video_mode
*
*  @return
*                 STATUS_OK -gets the data from nvram successfully.
*                 ERROR -Unknown error occurred.
******************************************************************************/
STATUS STORAGE_API_GetPbitDCVideoMode (_out_ UBYTE *video_mode);
#endif /* FEATURE_HDSUPPORT */

/******************************************************************************
*  Function Name :  STORAGE_API_GetPrimeTimeFeatureStatus
*****************************************************************************/
/*!
*  @brief         This funtion gets Prime Time Feature enable status from nvram
*
*  @param[_out_]  UBYTE *enable_status
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the data from nvram successfully.
*                 ERROR -Error occurred.
******************************************************************************/
STATUS STORAGE_API_GetPrimeTimeFeatureStatus(_out_ UBYTE *enable_status);


/******************************************************************************
*  Function Name :  STORAGE_API_PutPrimeTimeFeatureStatus
*****************************************************************************/
/*!
*  @brief         This funtion puts Prime Time Feature enable status into nvram
*
*  @param[_in_]  UBYTE enable_status
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the data into nvram successfully.
*                 ERROR -Error occurred.
******************************************************************************/
STATUS STORAGE_API_PutPrimeTimeFeatureStatus(_in_ UBYTE enable_status);


/******************************************************************************
*  Function Name :  STORAGE_API_GetPIPAutoLaunchStatus
*****************************************************************************/
/*!
*  @brief         This funtion gets Pip Auto Launch enable status from nvram
*
*  @param[_out_]  UBYTE *enable_status
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -gets the data from nvram successfully.
*                 ERROR -Error occurred.
******************************************************************************/
STATUS STORAGE_API_GetPIPAutoLaunchStatus(_out_ UBYTE *enable_status);



/******************************************************************************
*  Function Name : STORAGE_API_PutPIPAutoLaunchStatus
*****************************************************************************/
/*!
*  @brief         This funtion puts Pip Auto Launch enable status into nvram
*
*  @param[_in_]  UBYTE enable_status
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK -puts the data into nvram successfully.
*                 ERROR -Error occurred.
******************************************************************************/
STATUS STORAGE_API_PutPIPAutoLaunchStatus(_in_ UBYTE enable_status);

/******************************************************************************
*  Function Name : STORAGE_API_GetParentalSettings
*****************************************************************************/
/*!
*  @brief         This funtion Gets parental rating info from nvram
*
*  @param[_in_]  STORAGE_PARENTAL_SETTINGS *parental_settings
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK - puts the data into nvram successfully.
*                 ERROR -Error occurred.
******************************************************************************/
STATUS STORAGE_API_GetParentalSettings(_out_ STORAGE_PARENTAL_SETTINGS *parental_settings);

/******************************************************************************
*  Function Name : STORAGE_API_PutParentalSettings
*****************************************************************************/
/*!
*  @brief         This funtion putsparental rating info into nvram
*
*  @param[_in_]  STORAGE_PARENTAL_SETTINGS *nvram_book_server_settings
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK - puts the data into nvram successfully.
*                 ERROR -Error occurred.
******************************************************************************/
STATUS STORAGE_API_PutParentalSettings(_in_ STORAGE_PARENTAL_SETTINGS *parental_settings);

/******************************************************************************
*  Function Name : STORAGE_API_GetParentalSettings
*****************************************************************************/
/*!
*  @brief         This funtion Gets satcr extended settings (satcr_ub_config_set) info from nvram
*
*  @param[_in_]  STORAGE_SATCR_EXTENDED_SETTINGS *satcr_extended_settings
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK - puts the data into nvram successfully.
*                 ERROR -Error occurred.
******************************************************************************/

STATUS STORAGE_API_GetSatCRExtendedSettings(_out_ STORAGE_SATCR_EXTENDED_SETTINGS *satcr_extended_settings);

/******************************************************************************
*  Function Name : STORAGE_API_PutSATCRExtendedSettings
*****************************************************************************/
/*!
*  @brief         This funtion puts extended settings (satcr_ub_config_set) info into nvram
*
*  @param[_in_]  STORAGE_SATCR_EXTENDED_SETTINGS *satcr_extended_settings
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK - puts the data into nvram successfully.
*                 ERROR -Error occurred.
******************************************************************************/

STATUS STORAGE_API_PutSATCRExtendedSettings(_in_ STORAGE_SATCR_EXTENDED_SETTINGS *satcr_extended_settings);

/******************************************************************************
*  Function Name : STORAGE_API_GetRecommendationSettings
*****************************************************************************/
/*!
*  @brief         This funtion Gets the recommendation settings info from nvram
*
*  @param[_in_]  STORAGE_RECOMMENDATION_SETTINGS *recommedation_settings
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK - puts the data into nvram successfully.
*                 ERROR -Error occurred.
******************************************************************************/

STATUS STORAGE_API_GetRecommendationSettings(_out_ STORAGE_RECOMMENDATION_SETTINGS *recommedation_settings);

/******************************************************************************
*  Function Name : STORAGE_API_PutRecommendationSettings
*****************************************************************************/
/*!
*  @brief         This funtion puts the recommendation settings info into nvram
*
*  @param[_in_]  STORAGE_RECOMMENDATION_SETTINGS *recommedation_settings
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK - puts the data into nvram successfully.
*                 ERROR -Error occurred.
******************************************************************************/

STATUS STORAGE_API_PutRecommendationSettings(_in_ STORAGE_RECOMMENDATION_SETTINGS *recommedation_settings);

/******************************************************************************
*  Function Name : STORAGE_API_GetEULASettings
*****************************************************************************/
/*!
*  @brief         This funtion Gets the EULA(End User License Agreement) settings info from nvram
*
*  @param[_in_]   USHORT nvram_index
*  @param[_out_] STORAGE_EULA_SETTINGS *eula_settings
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK - puts the data into nvram successfully.
*                 ERROR -Error occurred.
******************************************************************************/

STATUS STORAGE_API_GetEULASettings(_in_ USHORT nvram_index, _out_ STORAGE_EULA_SETTINGS *eula_settings);

/******************************************************************************
*  Function Name : STORAGE_API_PutEULASettings
*****************************************************************************/
/*!
*  @brief         This funtion puts the EULA(End User License Agreement) settings info into nvram
*
*  @param[_in_]    USHORT nvram_index
*  @param[_in_] STORAGE_EULA_SETTINGS *eula_settings
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK - puts the data into nvram successfully.
*                 ERROR -Error occurred.
******************************************************************************/

STATUS STORAGE_API_PutEULASettings(_in_ USHORT nvram_index, _in_ STORAGE_EULA_SETTINGS *eula_settings);

/******************************************************************************
*  Function Name : STORAGE_API_GetMOCASettings
*****************************************************************************/
/*!
*  @brief         This funtion Gets the MOCA settings info from nvram
*
*  @param[_out_] STORAGE_MOCA_SETTINGS *moca_settings
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK - puts the data into nvram successfully.
*                 ERROR -Error occurred.
******************************************************************************/

STATUS STORAGE_API_GetMOCASettings(_in_ STORAGE_MOCA_SETTINGS *moca_settings);

/******************************************************************************
*  Function Name : STORAGE_API_PutMOCASettings
*****************************************************************************/
/*!
*  @brief         This funtion puts the MOCA settings info into nvram
*
*  @param[_in_] STORAGE_MOCA_SETTINGS *moca_settings
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK - puts the data into nvram successfully.
*                 ERROR -Error occurred.
******************************************************************************/

STATUS STORAGE_API_PutMOCASettings(_in_ STORAGE_MOCA_SETTINGS *moca_settings);

/******************************************************************************
*  Function Name : STORAGE_API_GetNUANCESettings
*****************************************************************************/
/*!
*  @brief         This funtion Gets the NUANCE APP ID and APPKEY for encryption of NUANCE Communication
*
*  @param[_out_] STORAGE_NUANCE_SETTINGS *nuance_settings
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK - puts the data into nvram successfully.
*                 ERROR -Error occurred.
******************************************************************************/

STATUS STORAGE_API_GetNUANCESettings(_out_ STORAGE_NUANCE_SETTINGS *nuance_settings);

/******************************************************************************
*  Function Name : STORAGE_API_PutNUANCESettings
*****************************************************************************/
/*!
*  @brief         This funtion puts the NUANCE APP ID and APPKEY for encryption of NUANCE Communication
*
*  @param[_in_] STORAGE_NUANCE_SETTINGS *nuance_settings
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK - puts the data into nvram successfully.
*                 ERROR -Error occurred.
******************************************************************************/

STATUS STORAGE_API_PutNUANCESettings(_in_ STORAGE_NUANCE_SETTINGS *nuance_settings);

/******************************************************************************
*  Function Name : STORAGE_API_GetAdultFilterSettings
*****************************************************************************/
/*!
*  @brief         This funtion gets the status of Adult filtering setting from nvram
*
*  @param[_out_] STORAGE_ADULT_FILTER_SETTINGS *filter_settings
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK - puts the data into nvram successfully.
*                 ERROR -Error occurred.
******************************************************************************/
STATUS  STORAGE_API_GetAdultFilterSettings(_out_ STORAGE_ADULT_FILTER_SETTINGS* filter_settings);

/******************************************************************************
*  Function Name : STORAGE_API_PutAdultFilterSettings
*****************************************************************************/
/*!
*  @brief         This funtion puts the status of Adult filtering setting into nvram
*
*  @param[_in_] STORAGE_ADULT_FILTER_SETTINGS *filter_settings
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK - puts the data into nvram successfully.
*                 ERROR -Error occurred.
******************************************************************************/
STATUS  STORAGE_API_PutAdultFilterSettings(_in_ STORAGE_ADULT_FILTER_SETTINGS* filter_settings);

/******************************************************************************
*  Function Name : STORAGE_API_GetHouseholdInfo
*****************************************************************************/
/*!
*  @brief         This funtion Gets the DRM domain ID
*
*  @param[_out_]  STORAGE_HOUSEHOLD_INFO* domain_id
*
*  @return        Returns the status of the request as STATUS.
*                 Possible values are
*                 ILLEGAL_PARAMETER - parameter error
*                 STATUS_OK - gets the data from nvram successfully.
*                 ERROR -Error occurred.
*                 ILLEGAL_FEATURE - Feature not supported
******************************************************************************/

STATUS STORAGE_API_GetHouseholdInfo(_out_ STORAGE_HOUSEHOLD_INFO* domain_id);

/******************************************************************************
*  Function Name : STORAGE_API_PutHouseHoldInfo
*****************************************************************************/
/*!
*  @brief         This funtion puts the DRM domain ID
*
*  @param[_in_]   STORAGE_HOUSEHOLD_INFO* domain_id
*
*  @return        Returns the status of the request as STATUS.
*                 Possible values are
*                 ILLEGAL_PARAMETER - parameter error
*                 STATUS_OK - puts the data into nvram successfully.
*                 ERROR -Error occurred.
*                 ILLEGAL_FEATURE - Feature not supported
******************************************************************************/

STATUS STORAGE_API_PutHouseHoldInfo(_in_ STORAGE_HOUSEHOLD_INFO* domain_id);

/******************************************************************************
*  Function Name :  STORAGE_API_PutIpcSwImageInfo
*****************************************************************************/
/*!
*  @brief          This function is used to store ip client software image info into nvram
*
*  @param[_in_]  STORAGE_IPC_SW_IMAGE_INFO *ipc_image_info
*
*  @return       Returns the status of the request as STATUS.
*                    STATUS_OK -stores ipc software image info into nvram successfully.
*                    ERROR/ILLEGAL_PARAMETER/ILLEGAL_FEATURE -error occurred.
*****************************************************************************/
STATUS  STORAGE_API_PutIpcSwImageInfo(_in_ STORAGE_IPC_SW_IMAGE_INFO *ipc_image_info);

/******************************************************************************
*  Function Name :  STORAGE_API_GetIpcSwImageInfo
*****************************************************************************/
/*!
*  @brief          This function is used to get ip client software image info from nvram
*
*  @param[_out_]  STORAGE_IPC_SW_IMAGE_INFO *ipc_image_info
*
*  @return       Returns the status of the request as STATUS.
*                    STATUS_OK -gets ipc software image info from nvram successfully.
*                    ERROR/ILLEGAL_PARAMETER/ILLEGAL_FEATURE -error occurred.
*****************************************************************************/
STATUS  STORAGE_API_GetIpcSwImageInfo(_out_ STORAGE_IPC_SW_IMAGE_INFO *ipc_image_info);

/******************************************************************************
*  Function Name :  STORAGE_API_PutWifiAPConfigParams
*****************************************************************************/
/*!
*  @brief          This function is used to store Wifi Access point config params into nvram
*
*  @param[_in_]  STORAGE_WIFI_ACCESS_POINT_PARAMS *wifi_ap_config_params
*
*  @return       Returns the status of the request as STATUS.
*                    STATUS_OK -stores Wifi Access point config params into nvram successfully.
*                    ERROR/ILLEGAL_PARAMETER/ILLEGAL_FEATURE -error occurred.
*****************************************************************************/
STATUS  STORAGE_API_PutWifiAPConfigParams(_in_ STORAGE_WIFI_ACCESS_POINT_PARAMS *wifi_ap_config_params);

/******************************************************************************
*  Function Name :  STORAGE_API_GetWifiAPConfigParams
*****************************************************************************/
/*!
*  @brief          This function is used to get Wifi Access point config params from nvram
*
*  @param[_out_]  STORAGE_WIFI_ACCESS_POINT_PARAMS *wifi_ap_config_params
*
*  @return       Returns the status of the request as STATUS.
*                    STATUS_OK -gets Wifi Access point config params from nvram successfully.
*                    ERROR/ILLEGAL_PARAMETER/ILLEGAL_FEATURE -error occurred.
*****************************************************************************/
STATUS  STORAGE_API_GetWifiAPConfigParams(_out_ STORAGE_WIFI_ACCESS_POINT_PARAMS *wifi_ap_config_params);

/******************************************************************************
*  Function Name :  STORAGE_API_IsItemMarkedForRecovery
*****************************************************************************/
/*!
*  @brief          Function to find out if the specified tag is marked for recovery
*
*  @return
*                    TRUE -if the specified tag is marked for recovery.
*                    FALSE -if the specified tag is not marked for recovery.
*****************************************************************************/
BOOLEAN STORAGE_API_IsItemMarkedForRecovery(_in_ UBYTE tag);

/******************************************************************************
*  Function Name :  STORAGE_API_GetLocalPVRInfo
*****************************************************************************/
/*!
*  @brief          This function is used to get local PVR Enabled status from nvram
*
*  @param[_out_]  UBYTE *is_local_pvr_enabled
*
*  @return       Returns the status of the request as STATUS.
*                    STATUS_OK -gets is_local_pvr_enabled value from nvram successfully.
*                    ERROR/ILLEGAL_PARAMETER/ILLEGAL_FEATURE -error occurred.
*****************************************************************************/
STATUS STORAGE_API_GetLocalPVRInfo(_out_ UBYTE *is_local_pvr_enabled);

/******************************************************************************
*  Function Name :  STORAGE_API_PutLocalPVRInfo
*****************************************************************************/
/*!
*  @brief          This function is used to get local PVR Enabled status from nvram
*
*  @param[_in_]  UBYTE is_local_pvr_enabled
*
*  @return       Returns the status of the request as STATUS.
*                    STATUS_OK -sets is_local_pvr_enabled value in nvram successfully.
*                    ERROR/ILLEGAL_PARAMETER/ILLEGAL_FEATURE -error occurred.
*****************************************************************************/
STATUS STORAGE_API_PutLocalPVRInfo(_in_ UBYTE is_local_pvr_enabled);

/******************************************************************************
*  Function Name : STORAGE_API_GetPAM
*****************************************************************************/
/*!
*  @brief         This funtion Gets the PAM
*
*  @param[_out_]  NVRAM_DAI_INFO* PAM
*
*  @return        Returns the status of the request as STATUS.
*                 Possible values are
*                 ILLEGAL_PARAMETER - parameter error
*                 STATUS_OK - gets the data from nvram successfully.
*                 ERROR -Error occurred.
*                 ILLEGAL_FEATURE - Feature not supported
******************************************************************************/

STATUS STORAGE_API_GetDAIInfo(_out_ NVRAM_DAI_INFO* dai_info);

/******************************************************************************
*  Function Name : STORAGE_API_PutHouseHoldInfo
*****************************************************************************/
/*!
*  @brief         This funtion puts the PAM message
*
*  @param[_in_]   NVRAM_DAI_INFO* pam
*
*  @return        Returns the status of the request as STATUS.
*                 Possible values are
*                 ILLEGAL_PARAMETER - parameter error
*                 STATUS_OK - puts the data into nvram successfully.
*                 ERROR -Error occurred.
*                 ILLEGAL_FEATURE - Feature not supported
******************************************************************************/

STATUS STORAGE_API_PutDAIInfo(_in_ NVRAM_DAI_INFO* dai_info);

/******************************************************************************
*  Function Name : STORAGE_API_GetOAuthInfo
*****************************************************************************/
/*!
*  @brief         This funtion Gets the OAuth Info
*
*  @param[_out_]  STORAGE_OAUTH_INFO *oauth_info
*
*  @return        Returns the status of the request as STATUS.
*                 Possible values are
*                 ILLEGAL_PARAMETER - parameter error
*                 STATUS_OK - gets the data from nvram successfully.
*                 ERROR -Error occurred.s
*                 ILLEGAL_FEATURE - Feature not supported
******************************************************************************/

STATUS STORAGE_API_GetOAuthInfo(_out_ STORAGE_OAUTH_INFO *oauth_info);

/******************************************************************************
*  Function Name : STORAGE_API_PutOAuthInfo
*****************************************************************************/
/*!
*  @brief         This funtion puts the OAuth info
*
*  @param[_in_]   STORAGE_OAUTH_INFO *oauth_info
*
*  @return        Returns the status of the request as STATUS.
*                 Possible values are
*                 ILLEGAL_PARAMETER - parameter error
*                 STATUS_OK - puts the data into nvram successfully.
*                 ERROR -Error occurred.
*                 ILLEGAL_FEATURE - Feature not supported
******************************************************************************/

STATUS STORAGE_API_PutOAuthInfo(_in_ STORAGE_OAUTH_INFO *oauth_info);

/******************************************************************************
*  Function Name : STORAGE_API_GetRTNInfo
*****************************************************************************/
/*!
*  @brief         This funtion Gets the RTN (Registered Telephone Number) info
*
*  @param[_out_]  STORAGE_RTN_INFO *rtn_info
*
*  @return        Returns the status of the request as STATUS.
*                 Possible values are
*                 ILLEGAL_PARAMETER - parameter error
*                 STATUS_OK - gets the data from nvram successfully.
*                 ERROR -Error occurred.s
*                 ILLEGAL_FEATURE - Feature not supported
******************************************************************************/

STATUS STORAGE_API_GetRTNInfo(_out_ STORAGE_RTN_INFO *rtn_info);

/******************************************************************************
*  Function Name : STORAGE_API_PutRTNInfo
*****************************************************************************/
/*!
*  @brief         This funtion puts the RTN info
*
*  @param[_in_]   STORAGE_RTN_INFO *rtn_info
*
*  @return        Returns the status of the request as STATUS.
*                 Possible values are
*                 ILLEGAL_PARAMETER - parameter error
*                 STATUS_OK - puts the data into nvram successfully.
*                 ERROR -Error occurred.
*                 ILLEGAL_FEATURE - Feature not supported
******************************************************************************/

STATUS STORAGE_API_PutRTNInfo(_in_ STORAGE_RTN_INFO *oauth_info);

/******************************************************************************
*  Function Name : STORAGE_API_GetDCSSStatusInfo
*****************************************************************************/
/*!
*  @brief         This funtion puts the DCSS LNB info
*
*  @param[_in_]   STORAGE_DCSS_LNB_INFO *dcss_info
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 ILLEGAL_PARAMETER - parameter error
*                 STATUS_OK - puts the data into nvram successfully.
*                 ERROR -Error occurred.
******************************************************************************/
STATUS STORAGE_API_PutDCSSStatusInfo(_in_ STORAGE_DCSS_LNB_INFO *dcss_info);

/******************************************************************************
*  Function Name : STORAGE_API_GetDCSSStatusInfo
*****************************************************************************/
/*!
*  @brief         This funtion Gets the DCSS LNB info from nvram
*
*  @param[_out_] STORAGE_DCSS_LNB_INFO *dcss_infos
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 ILLEGAL_PARAMETER - parameter error
*                 STATUS_OK - puts the data into nvram successfully.
*                 ERROR -Error occurred.
******************************************************************************/
STATUS STORAGE_API_GetDCSSStatusInfo(_out_ STORAGE_DCSS_LNB_INFO *dcss_info);

/******************************************************************************
*  Function Name : STORAGE_API_GetOnScreenLangEnable
*****************************************************************************/
/*!
*  @brief         This funtion Gets the on screene languages enabled
*  @param[_out_] UBYTE *lang_enable
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 ILLEGAL_PARAMETER - parameter error
*                 STATUS_OK - puts the data into nvram successfully.
*                 ERROR -Error occurred.
******************************************************************************/
STATUS STORAGE_API_GetOnScreenLangEnable(_out_ UBYTE *lang_enable);

/******************************************************************************
*  Function Name : STORAGE_API_PutOnScreenLangEnable
*****************************************************************************/
/*!
*  @brief         This funtion stores the on screene languages enabled
*  @param[_in_] UBYTE lang_enable
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 STATUS_OK - puts the data into nvram successfully.
*                 ERROR -Error occurred.
******************************************************************************/
STATUS STORAGE_API_PutOnScreenLangEnable(_in_ UBYTE lang_enable);

/******************************************************************************
*  Function Name : STORAGE_API_GetPeriodicRebootInfo
*****************************************************************************/
/*!
*  @brief         This funtion Gets the Periodic reboot info  from nvram
*
*  @param[_out_] STORAGE_PERIODIC_REBOOT_INFO *periodic_reboot_info
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 ILLEGAL_PARAMETER - parameter error
*                 STATUS_OK - puts the data into nvram successfully.
*                 ERROR -Error occurred.
******************************************************************************/
STATUS STORAGE_API_GetPeriodicRebootInfo(_out_ STORAGE_PERIODIC_REBOOT_INFO *periodic_reboot_info);

/******************************************************************************
*  Function Name : STORAGE_API_PutPeriodicRebootInfo
*****************************************************************************/
/*!
*  @brief         This funtion puts the Periodic reboot info to the nvram
*
*  @param[_in_]   STORAGE_PERIODIC_REBOOT_INFO *periodic_reboot_info
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 ILLEGAL_PARAMETER - parameter error
*                 STATUS_OK - puts the data into nvram successfully.
*                 ERROR -Error occurred.
******************************************************************************/
STATUS STORAGE_API_PutPeriodicRebootInfo(_in_ STORAGE_PERIODIC_REBOOT_INFO *periodic_reboot_info);

/******************************************************************************
*  Function Name : STORAGE_API_GetNoSignalDescData
*****************************************************************************/
/*!
*  @brief		  This funtion Gets the no sginal QR code ASCII data from nvram
*
*  @param[_out_] STORAGE_NOSIGNAL_DESC_DATA *nosignal_desc_data
*
*  @return	  Returns the status of the request as STATUS.
*				  Possible values are
*				  ILLEGAL_PARAMETER - parameter error
*				  STATUS_OK - puts the data into nvram successfully.
*				  ERROR -Error occurred.
******************************************************************************/
STATUS STORAGE_API_GetNoSignalDescData(_out_ STORAGE_NOSIGNAL_DESC_DATA *nosignal_desc_data);

/******************************************************************************
*  Function Name : STORAGE_API_PutNoSignalDescData
*****************************************************************************/
/*!
*  @brief		  This funtion stores the no sginal QR code ASCII data to nvram
*
*  @param[_in_]   STORAGE_NOSIGNAL_DESC_DATA *nosignal_desc_data
*
*  @return	  Returns the status of the request as STATUS.
*				  Possible values are
*				  ILLEGAL_PARAMETER - parameter error
*				  STATUS_OK - puts the data into nvram successfully.
*				  ERROR -Error occurred.
******************************************************************************/
STATUS STORAGE_API_PutNoSignalDescData(_in_ STORAGE_NOSIGNAL_DESC_DATA *nosignal_desc_data);

/******************************************************************************
*  Function Name : STORAGE_API_GetChannelSegmentationInfo()
*****************************************************************************/
/*!
*  @brief		  This funtion Gets the channel segmentation information
*				  from nvram
*
*  @param[_out_] STORAGE_CHANNEL_SEGMENTATION_INFO *channel_seg_info
*
*  @return	  Returns the status of the request as STATUS.
*				  Possible values are
*				  ILLEGAL_PARAMETER - parameter error
*				  STATUS_OK - gets the data from nvram successfully.
*				  ERROR -Error occurred.
******************************************************************************/
STATUS STORAGE_API_GetChannelSegmentationInfo(_out_ STORAGE_CHANNEL_SEGMENTATION_INFO *channel_seg_info);

/******************************************************************************
*  Function Name : STORAGE_API_PutChannelSegmentationInfo
*****************************************************************************/
/*!
*  @brief		  This funtion stores the the channel segmentation information
*				  to nvram
*
*  @param[_in_]   STORAGE_CHANNEL_SEGMENTATION_INFO *channel_seg_info
*
*  @return	  Returns the status of the request as STATUS.
*				  Possible values are
*				  ILLEGAL_PARAMETER - parameter error
*				  STATUS_OK - puts the data into nvram successfully.
*				  ERROR -Error occurred.
******************************************************************************/
STATUS STORAGE_API_PutChannelSegmentationInfo(_in_ STORAGE_CHANNEL_SEGMENTATION_INFO *channel_seg_info);

#ifdef FEATURE_HDMI_CEC_SUPPORT
/******************************************************************************
*  Function Name : STORAGE_API_GetHDMICECSettings
*****************************************************************************/
/*!
*  @brief         Retrieves HDMI CEC settings from NVRAM.
*
*  @param[_out_]  STORAGE_NVRAM_HDMI_CEC_SETTINGS *cec_settings
*
*  @return        OK on success, ERROR on failure or NULL parameter.
******************************************************************************/
STATUS STORAGE_API_GetHDMICECSettings(
    _out_ STORAGE_NVRAM_HDMI_CEC_SETTINGS *cec_settings);

/******************************************************************************
*  Function Name : STORAGE_API_PutHDMICECSettings
*****************************************************************************/
/*!
*  @brief         Stores HDMI CEC settings into NVRAM.
*
*  @param[_in_]   const STORAGE_NVRAM_HDMI_CEC_SETTINGS *cec_settings
*
*  @return        OK on success, ERROR on failure or NULL parameter.
******************************************************************************/
STATUS STORAGE_API_PutHDMICECSettings(
    _in_ const STORAGE_NVRAM_HDMI_CEC_SETTINGS *cec_settings);
#endif /* FEATURE_HDMI_CEC_SUPPORT */

/******************************************************************************
*  Function Name : STORAGE_API_GetPAITTransponderListVersionInfo
*****************************************************************************/
/*!
*  @brief         This function Gets the Transponder List version info
*                 from nvram
*
*  @param[_out_] STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO *transponder_list_version_info
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 ILLEGAL_PARAMETER - parameter error
*                 STATUS_OK - gets the data from nvram successfully.
*                 ERROR -Error occurred.
******************************************************************************/
STATUS STORAGE_API_GetPAITTransponderListVersionInfo(_out_ STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO *transponder_list_version_info);

/******************************************************************************
*  Function Name : STORAGE_API_PutPAITTransponderListVersionInfo
*****************************************************************************/
/*!
*  @brief         This function stores the Transponder List version info
*                 to nvram
*
*  @param[_in_]   STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO *transponder_list_version_info
*
*  @return    Returns the status of the request as STATUS.
*                 Possible values are
*                 ILLEGAL_PARAMETER - parameter error
*                 STATUS_OK - puts the data into nvram successfully.
*                 ERROR -Error occurred.
******************************************************************************/
STATUS STORAGE_API_PutPAITTransponderListVersionInfo(_in_ STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO *transponder_list_version_info);

#ifdef __cplusplus /*check if the compiler is of C++*/
}
#endif

#endif /* STORAGE_API */
