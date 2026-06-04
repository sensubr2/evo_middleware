/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems              *
*                                                                              *
*            P R O P R I E T A R Y       C O N F I D E N T I A L               *
****************************************************************************** *
* The copyright of this document is vested in News Digital Systems Ltd.        *
* without whose prior written permission its contents must not be published,   *
* adapted or reproduced in any form or disclosed or issued to any third party. *
*******************************************************************************/
/*! \file Nvram.h
*   \brief  Interface to deal with Nvram
*
*   \module name STORAGE_UTIL
*   \author Ramaraj Bijur
*
*******************************************************************************/
#ifndef _NVRAM_H_
#define _NVRAM_H_

#include "psclite_nvram.h"

#define MAX_VARAIBLE_LENGTH                     (5)

#ifndef FEATURE_DISABLE_TLV_SIGNATURE_SUPPORT
#define TLV_SIGN_LENGTH                         (3)
#else
#define TLV_SIGN_LENGTH                         (0)
#endif

typedef enum
{
    RUN_NO_MAPPER         = 0,
    RUN_TLV_HEADER_MAPPER = 1,
    RUN_TLV_DATA_MAPPER   = 2
} NV_TLV_MAPPER_MASK;

/* Since header size is varaible which depends on No of variable items */
#ifndef FEATURE_DISABLE_TLV_SIGNATURE_SUPPORT
#define DEFAULT_HEADER_SZ                     ((NVRAM_BYTE) + \
                                                (NVRAM_BYTE) + \
                                                (NVRAM_BYTE) + \
                                                (2 * NVRAM_SHORT ) +\
                                                (NVRAM_BYTE * TLV_SIGN_LENGTH))

#define DEFAULT_LEGACY_HEADER_SZ              ((NVRAM_BYTE) + \
                                                (NVRAM_BYTE) + \
                                                (NVRAM_BYTE) + \
                                                (2 * NVRAM_SHORT ))


#define LEGACY_TLV_HEADER_SZ                  (DEFAULT_LEGACY_HEADER_SZ + \
                                               (NVRAM_SHORT *2))


#else
#define DEFAULT_HEADER_SZ                     ((NVRAM_BYTE) + \
                                                (NVRAM_BYTE) + \
                                                (NVRAM_BYTE) + \
                                                (2 * NVRAM_SHORT ))

#endif

#define MAX_HEADER_SIZE                         ((DEFAULT_HEADER_SZ) + \
                                                (MAX_VARAIBLE_LENGTH * NVRAM_SHORT ))

/*TLV_HEADER_SZ is size of header of Header Info structure . This structure has constant
size and it is always first structure stored in TLV */
#define TLV_HEADER_SZ                                     (DEFAULT_HEADER_SZ +\
                                                          (NVRAM_SHORT *2))

#define NVRAM_HEADER_INFO_SZ                              ((NVRAM_BYTE*6) +\
                                                          (NVRAM_BYTE * EPGE_MAX_SW_VERSION_SIZE) +\
                                                          (NVRAM_BYTE * EPGE_MAX_SW_VERSION_SIZE))

#define FLAG_NONE_MASK                          (0x00)

/* Constant for illegal format and update version. */
#define ILLEGAL_UPDATE_VERSION                   (0xFF)
#define ILLEGAL_FORMAT_VERSION                   (0x00)
#define INVALID_SW_VERSION                       "NA"

/******** NVRAM checksum and copy related MACRO's*********/
/* Structures */
typedef struct _NVRAM_BASE
{
    UBYTE   _inuse_and_checksum;
} NVRAM_BASE;

#define SET_CHECKSUM(data,csum)                                         \
   ((NVRAM_BASE *)data)->_inuse_and_checksum &= 0x80;                   \
   ((NVRAM_BASE *)data)->_inuse_and_checksum |= csum;

#define GET_CHECKSUM(data)                                              \
   (((NVRAM_BASE *)data)->_inuse_and_checksum & 0x7f)

#define SET_INUSE(data,inuse)                                           \
   ((NVRAM_BASE *)data)->_inuse_and_checksum &= 0x7f;                   \
   ((NVRAM_BASE *)data)->_inuse_and_checksum |= ((inuse) ? 0x80 : 0);

#define GET_INUSE(data)                                                 \
   (((NVRAM_BASE *)data)->_inuse_and_checksum & 0x80)

#define NVRAM_COPY(dest,src,nvram_offset,size)                          \
        memcpy(dest, src, (size_t)size);                                \
        nvram_offset+=size;

#define SD_PAL_SCREEN_WIDTH (720)
#define SD_PAL_SCREEN_HEIGHT (576)
#define SD_NTSC_SCREEN_WIDTH (720)
#define SD_NTSC_SCREEN_HEIGHT (480)

/***************************** NVRAM Structures  ******************************/

/*******************************************************************************
Basic table header Whole and Soul of Whole NVRAM management
Size of Header

Description         Offset    No of bytes      Detailed description

Checksum              0       1 Bytes          checksum
Header Size           1       1 Bytes          Size of header
TAG                   2       1 Bytes          tag / nvram item id
Length                3       2 Bytes          Size of each record
No of records         5       2 Bytes          No of records for this perticular
                                               structure
length member         9       2 * n Bytes      2 Bytes to store offset of every
                                               varaible length memeber variable
*******************************************************************************/

typedef struct _TABLE_HEADER_T_
{
    UBYTE checksum;
    UBYTE hsize;
    UBYTE tag;
    USHORT dsize;
    USHORT no_of_rec;
#ifndef FEATURE_DISABLE_TLV_SIGNATURE_SUPPORT
    UBYTE tlv_sign[TLV_SIGN_LENGTH];
#endif
    USHORT var_ele_offset[MAX_VARAIBLE_LENGTH];
} TABLE_HEADER_T;

/* This structure is keep the offset (header and data) of Nvram item  */
typedef struct _TABLE_INFO_T_
{
    USHORT hoffset;   /* nvram offset for storage of header*/
    USHORT doffset;   /* nvram offset for storage of data*/
} TABLE_INFO_T;

typedef struct _NV_ITEM_DESC
{
    E_NVRAM_ITEM_ID id;
    USHORT size;      /* size of single item */
    USHORT no_of_rec; /* number of item */
    UBYTE var_len;    /* number of variable fiels in an items */
    USHORT var_ele_size[MAX_VARAIBLE_LENGTH];
} NV_ITEM_DESC;

/*NON TLV/ OLD  Structure to store / retrieve the Favourite channel*/
typedef struct _NON_TLV_NVRAM_FAVORITE_CHANNEL
{
     /* Pseudo channel number */
    USHORT pseudo_ch;
    UBYTE user_id;
} NON_TLV_NVRAM_FAVORITE_CHANNEL;

typedef struct _NVRAM_EPG_ADS_CONFIG
{
    UBYTE _inuse_and_checksum;
    UBYTE acquisition_req;
}NVRAM_EPG_ADS_CONFIG;

typedef struct _NVRAM_CUSTOM_SERVICE
{
    UBYTE _inuse_and_checksum;
    UBYTE purpose;
    UBYTE id_type;
    USHORT service_identifier;
}NVRAM_CUSTOM_SERVICE;

typedef struct _NVRAM_BOX_PURCHASE_MODE
{
    UBYTE _inuse_and_checksum;
    UBYTE box_purchase_mode;
}NVRAM_BOX_PURCHASE_MODE;

typedef struct _NVRAM_SD_OSD_SAFE_AREA{
    UBYTE    _inuse_and_checksum;
    USHORT    x_co_ordinate; /* represents x coordinate from which OSD need to be drawn */
    USHORT    y_co_ordinate; /* represents y coordinate from which OSD need to be drawn */
    USHORT    width;/* represents width of the SD OSD */
    USHORT    height;/*represents height of the SD OSD */
} NVRAM_SD_OSD_SAFE_AREA;

#ifdef ENABLE_ADV_REMIND_SUPPORT
typedef struct _NVRAM_REMINDER_ATTRIBUTES
{
    UBYTE _inuse_and_checksum;
    UBYTE  consider_conflict_interval; /* value indicating to consider conflict interval */
    ULONG conflict_interval; /* Stored in secs*/
} NVRAM_REMINDER_ATTRIBUTES;
#endif /* ENABLE_ADV_REMIND_SUPPORT  */

typedef struct _NVRAM_STARTUP_SERVICE_EX
{
    UBYTE _inuse_and_checksum;
    /* Added to mark whether the start up service channel number
     * (NVRAM_STARTUP_SERVICE.pseudo_channel_num) was updated with 0xFFFF any
     * time via EMM.*/
    UBYTE is_updated_via_emm;
} NVRAM_STARTUP_SERVICE_EX;

typedef struct _NVRAM_TIME_BASED_BLOCKED_CONFIG
{
    UBYTE _inuse_and_checksum;
    UBYTE enabled;
    UBYTE block_mode;
    UBYTE recurrence_mode;
    UBYTE repeat_days;
    ULONG start_time;
    ULONG end_time;
} NVRAM_TIME_BASED_BLOCKED_CONFIG;

typedef enum _NVRAM_TIME_BASED_BLOCKED_MODE
{
    NV_TIME_BASED_BLOCKED_MODE_INVALID,
    NV_TIME_BASED_BLOCKED_MODE_SERVICE_LOCK,                 /*Seleceted services are blocked */
    NV_TIME_BASED_BLOCKED_MODE_MASTER_LOCK                    /*All Serives are blocked */
}NVRAM_TIME_BASED_BLOCKED_MODE;

typedef struct _NVRAM_PPV_CONFIGURATION
{
    UBYTE _inuse_and_checksum;
    /* In mjd format */
    USHORT next_csb_reset_date;
} NVRAM_PPV_CONFIGURATION;


typedef struct _NVRAM_SKIPPED_CHANNEL
{
    UBYTE   _inuse_and_checksum;
    UBYTE   user_id;
    USHORT  pseudo_ch;
} NVRAM_SKIPPED_CHANNEL;

typedef struct _NVRAM_DYNAMIC_FONT_DOWNLOAD_CONFIG
{
    UBYTE _inuse_and_checksum;
    UBYTE to_downalod;  /* Dynamic font download is true or false. values are 0/1 */
}NVRAM_DYNAMIC_FONT_DOWNLOAD_CONFIG;

typedef struct _NVRAM_CRITICAL_ERROR
{
    UBYTE   _inuse_and_checksum;
    UBYTE   state;
    UBYTE   error_message[SAFE_ARRAY_SIZE(EPGE_NV_MAX_CRITICAL_ERROR_MSG_SIZE)];
}NVRAM_CRITICAL_ERROR;

typedef struct _NVRAM_MEDIASERVER_SETTINGS
{
    UBYTE  _inuse_and_checksum;
    UBYTE   device_type;
    UBYTE   device_udn[SAFE_ARRAY_SIZE(EPGE_NV_MAX_UDN_SIZE)];
    UBYTE   friendly_name[SAFE_ARRAY_SIZE(EPGE_NV_MAX_FRIENDLY_NAME_SIZE)];
    UBYTE   device_uuid[SAFE_ARRAY_SIZE(EPGE_NV_MAX_UUID_SIZE)];
}NVRAM_MEDIASERVER_SETTINGS;

/* Structure to store / retrieve the epg pref lang settings */
typedef struct _NVRAM_EPG_PREF_LANG_SETTINGS
{
    UBYTE _inuse_and_checksum;
    ISO639 epg_pref_language[SAFE_ARRAY_SIZE(EPGE_NV_MAX_EPG_PREF_LANG)];

} NVRAM_EPG_PREF_LANG_SETTINGS;

typedef struct _NVRAM_STARTUP_SERVICE_REF
{
    UBYTE _inuse_and_checksum;
    USHORT service_id;
    USHORT transport_stream_id;
    USHORT original_network_id;
}NVRAM_STARTUP_SERVICE_REF;

typedef struct _NVRAM_STARTUP_SERVICE_ENABLE_STATUS
{
    UBYTE _inuse_and_checksum;
    UBYTE is_startup_serv_enabled;
}NVRAM_STARTUP_SERVICE_ENABLE_STATUS;

typedef struct _NVRAM_PBIT_DC_VIDEO_MODE
{
	UBYTE _inuse_and_checksum;
	UBYTE restore_video_mode;
}NVRAM_PBIT_DC_VIDEO_MODE;

typedef struct _NVRAM_PRIMETIME_SETTINGS
{
    UBYTE _inuse_and_checksum;
    UBYTE is_enabled;
}NVRAM_PRIMETIME_SETTINGS;

typedef struct _NVRAM_PIP_SETTINGS
{
    UBYTE _inuse_and_checksum;
    UBYTE is_autolaunch_enabled;
} NVRAM_PIP_SETTINGS;

typedef struct _NVRAM_BOOTUP_AD_CONFIG
{
    UBYTE _inuse_and_checksum;
    UBYTE ad_duration;
} NVRAM_BOOTUP_AD_CONFIG;

typedef struct _NVRAM_PARENTAL_SETTINGS
{
    UBYTE _inuse_and_checksum;
    UBYTE parental_rating;
} NVRAM_PARENTAL_SETTINGS;

typedef struct _NVRAM_SATCR_EXTENDED_SETTINGS
{
    UBYTE _inuse_and_checksum;
    UBYTE satcr_ub_config_set;
} NVRAM_SATCR_EXTENDED_SETTINGS;

#ifdef FEATURE_ACCOUNT_BALANCE
#if EPGE_NV_ENABLE_ACCOUNT_BALANCE_EX
typedef struct _NVRAM_ACCOUNT_BALANCE_INFO_EX
{
    UBYTE _inuse_and_checksum;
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
}NVRAM_ACCOUNT_BALANCE_INFO_EX;
#endif /*EPGE_NV_ENABLE_ACCOUNT_BALANCE_EX*/
#endif /* FEATURE_ACCOUNT_BALANCE */

typedef struct _NVRAM_RECOMMENDATION_SETTINGS
{
    UBYTE   _inuse_and_checksum;
    UBYTE   enabled_status;
}NVRAM_RECOMMENDATION_SETTINGS;

typedef struct _NVRAM_EULA_SETTINGS
{
    UBYTE   _inuse_and_checksum;
    UBYTE   eula_status;
}NVRAM_EULA_SETTINGS;

typedef struct _NVRAM_MOCA_SETTINGS
{
    UBYTE   _inuse_and_checksum;
    UBYTE   bridging_status;
    UBYTE   activation_status;
}NVRAM_MOCA_SETTINGS;

typedef struct _NVRAM_NUANCE_SETTINGS
{
    UBYTE  _inuse_and_checksum;
    UBYTE   nuance_app_id[SAFE_ARRAY_SIZE(EPGE_NV_MAX_NUANCE_APPID_SIZE)];
    UBYTE   nuance_app_key[SAFE_ARRAY_SIZE(EPGE_NV_MAX_NUANCE_APPKEY_SIZE)];
}NVRAM_NUANCE_SETTINGS;

typedef struct _NVRAM_ADULT_FILTER_SETTINGS
{
    UBYTE  _inuse_and_checksum;
    UBYTE is_adult_filter_enabled;
}NVRAM_ADULT_FILTER_SETTINGS;

typedef struct _NVRAM_HOUSEHOLD_INFO
{
    UBYTE _inuse_and_checksum;
    UBYTE domain_id_len;
    UBYTE domain_id[SAFE_ARRAY_SIZE(EPGE_NV_MAX_DRM_DOMAIN_ID_LENGTH)];
    UBYTE household_id[SAFE_ARRAY_SIZE(EPGE_NV_MAX_HOUSEHOLD_ID_LENGTH)];/*household Identification number */
}NVRAM_HOUSEHOLD_INFO;

/* structure for nvram IP client STB software image info */
typedef struct _NVRAM_IPC_SW_IMAGE_INFO
{
    UBYTE   _inuse_and_checksum;
    UBYTE   manufacture_id;
    UBYTE   model_id;
    UBYTE   hardware_id;
    UBYTE   download_mode;      /*Immediate/Standby mode download*/
    UBYTE   download_type;      /*Main/secondary software download*/
    USHORT  version;
} NVRAM_IPC_SW_IMAGE_INFO;


/* nvram structure for Wifi Access point configuration parameters */
typedef struct _NVRAM_WIFI_ACCESS_POINT_PARAMS
{
    UBYTE  _inuse_and_checksum;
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
} NVRAM_WIFI_ACCESS_POINT_PARAMS;

typedef struct _NVRAM_OAUTH_INFO
{
    UBYTE _inuse_and_checksum;
    ULONG access_token_validity; /* Epoch Time/Unit Timestamp */
    UBYTE client_id[SAFE_ARRAY_SIZE(EPGE_NV_MAX_OAUTH_CLIENT_ID_SIZE)];
    UBYTE access_token[EPGE_NV_MAX_OAUTH_ACCESS_TOKEN_SIZE];
} NVRAM_OAUTH_INFO;

typedef struct _NV_ODU_REPROGRAM_INFO
{
    UBYTE _inuse_and_checksum;
    /* DCSS Data version */
    UBYTE dcss_data_version;
    /* LNB Type */
    UBYTE odu_vendor_type;
    /* DCSS last successful stage data version.User has reprogrammed with some stage data(ex: stage0 or stage1 or stage n) */
    UBYTE dcss_last_successful_stage_version;
} NV_ODU_REPROGRAM_INFO;

/* RTN info */
typedef struct _NVRAM_RTN_INFO
{
    UBYTE _inuse_and_checksum;
    UBYTE rtn[EPGE_NV_MAX_RTN_SIZE];
} NVRAM_RTN_INFO;

/* DCCC/SUPERLNB/Unicable info */
typedef struct _NVRAM_DCSS_LNB_INFO
{
    UBYTE _inuse_and_checksum;
    UBYTE migration_id;
    USHORT nit_pid;
}NVRAM_DCSS_LNB_INFO;

typedef struct _NVRAM_ON_SCREEN_LANG
{
    UBYTE _inuse_and_checksum;
    UBYTE on_screen_lang;
}NVRAM_ON_SCREEN_LANG;

/* No signal descriptor data */
typedef struct _NVRAM_NOSIGNAL_DESC_DATA
{
    UBYTE _inuse_and_checksum;
    UBYTE desc_data_length;
    UBYTE desc_data[SAFE_ARRAY_SIZE(EPGE_NV_MAX_NOSIGNAL_DESC_DATA_LENGTH)];
}NVRAM_NOSIGNAL_DESC_DATA;

typedef struct _NVRAM_PERIODIC_REBOOT_INFO
{
    UBYTE _inuse_and_checksum;
    UBYTE feature_status;
    UBYTE reboot_reason;
    UBYTE last_mute_status;
    UBYTE last_audio_output_level;
    USHORT last_tuned_channel;  /* LCN of last tuned channel*/
    ULONG last_reboot_time;
}NVRAM_PERIODIC_REBOOT_INFO;

typedef struct _NVRAM_CHANNEL_SEGMENTATION_INFO
{
    UBYTE _inuse_and_checksum;
    UBYTE profiles_count;
    USHORT profile_version;
    UBYTE profile_ids_list[SAFE_ARRAY_SIZE(EPGE_NV_MAX_CS_APPLICABLE_PROFILES)];
}NVRAM_CHANNEL_SEGMENTATION_INFO;

/* Structure to hold HDMI CEC settings as stored in NVRAM */
typedef struct _NVRAM_HDMI_CEC_SETTINGS
{
    UBYTE _inuse_and_checksum;
    UBYTE cec_enable;                /* 0 = disabled, 1 = enabled */
    UBYTE cec_one_touch_play_enable; /* 0 = disabled, 1 = enabled */
} NVRAM_HDMI_CEC_SETTINGS;

/* Structure to hold Transponder List version info as stored in NVRAM */
typedef struct _NVRAM_PAIT_TRANSPONDER_LIST_VERSION_INFO
{
    UBYTE _inuse_and_checksum;
    UBYTE pait_version;
    UBYTE app_major_version;
    UBYTE app_minor_version;
    UBYTE parse_status;
    ULONG last_updated_time;
} NVRAM_PAIT_TRANSPONDER_LIST_VERSION_INFO;

/****************Functions Internal To AppEngine ******************************/

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT

void NVRAM_InitGlobal(void);

STATUS NVRAM_NvRamInit(void);

/* Gives the existing EPG nvram size alreay allocated in Core NvRAM Area */
USHORT NVRAM_GetNvSize(void);

/* Gives the total size required for current version as per the current
   configuration*/
USHORT NVRAM_GetCodeSize(void);

BOOLEAN NVRAM_CheckForTLV(void);

#ifndef FEATURE_DISABLE_TLV_SIGNATURE_SUPPORT
/* Gives a const UBYTE pointer to hardcoded tlv sign */
const UBYTE* NVRAM_GetHardcodedTLVSign(void);
#endif

/* Create Header for given item */
STATUS NVRAM_CreateHeaderByItemID( _in_ E_NVRAM_ITEM_ID item_id,
    _out_ TABLE_HEADER_T *hdr);

/* Reads code descriptor for the current item id */
STATUS NVRAM_GetCodeDescptorByItemID(_in_ E_NVRAM_ITEM_ID item_id,
    _out_  NV_ITEM_DESC **nv_desc);

/* Gives the NVRAM decripor if the passed item is present in current NVRAM */
STATUS NVRAM_GetDescriptorByItemID(_in_ E_NVRAM_ITEM_ID item_id,
    _out_ NV_ITEM_DESC *nvram_descriptor);

/* This function Setting the inuse bit in NVRAM to 1 so that we can find
   out later if the write failed in the middle (e.g. power failure) */
STATUS NVRAM_SetWrongInuseInHeaderInfo(void);

/* This fuction varifies the nvram Integrity and creates map table to
   access the data
   Parameter:
       _in_ USHORT nv_size: Size of the NvRam requested from Core
       _out_ BOOLEAN hdr_corrupt if any header of the item got corrupted
       _out_ BOOLEAN data_corrupt if the data size is invalid*/
STATUS NVRAM_CreateAndVerifyMapTable(_in_ USHORT nv_size, _out_ BOOLEAN *hdr_corrupted,_out_ BOOLEAN *data_size_invalid);

/* Gives information whether passed item is present in current NVRAM or not */
BOOLEAN NVRAM_IsItemAvailable(_in_ E_NVRAM_ITEM_ID item_id);


#else /* ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT*/

STATUS NVRAM_ApplicationNVRAMRequest(void);
STATUS NVRAM_NvRamInit(NVRAM_VERSION *prev_version);

/* Determines the total usage requirements for EPG Nvram */
STATUS NVRAM_InitaliseAndGetLength(USHORT *size);

/* Reorders the nvram item according to client specification */
STATUS NVRAM_InitializeItemOrder(void);

/* Intialise the rest of data with default data after Array size is
   increased. Include cases for nvram_id depending on new structure
   insertion and default values from Client.h and fill in local
   cache if necessary */
STATUS NVRAM_InitializeDefaultValuesInBuffer( _in_ USHORT itemID,
    _in_ USHORT client_index, _in_out_ UBYTE* newbuffer, _in_out_ ULONG *offset );

/* Sets the inuse bit of version in NVRAM to 0 so that we can
   find out later if the NVRAM write failed in the middle
   (e.g. power failure). */
STATUS NVRAM_SetWrongInuseInVersion(void);

#ifdef FEATURE_EPGE_NVRAM_MAPPER
/* Stores the epge area size which is alreaedy present in the box on bootup  */
USHORT NVRAM_GetOldEPGEAreaNVRAMSize(void );
#endif

/* Gets the nvram description by using item ID */
STATUS NVRAM_GetDescriptorByItemID(_in_ NVRAM_ITEM_ID item_id,
    _out_ NVRAM_ITEM_DESCR *nvram_descriptor);

#ifdef EPGE_DEBUG_NVRAM
/* Prints the nvram itemid, size, length, cummulative size for the
   given descriptor. Used only for debugging purpose. */
STATUS NVRAM_PrintNVRAMDescriptors(_in_ NVRAM_ITEM_DESCR *nvram_descriptors);
#endif
#endif /* !FEATURE_EPGE_NVRAM_TLV_FORMAT */

void NVRAM_UpdateNvramSize(_in_ USHORT nv_size);

STATUS NVRAM_GetTlvVersionInfo(_out_ NVRAM_HEADER_INFO *nv_hdr_info);

#ifdef EPGE_DEBUG_NVRAM
STATUS NVRAM_DoNVRAMDump( USHORT size );
#endif


BOOLEAN NVRAM_IsFirstTimeBoot(void);
void NVRAM_CompleteNvramBootupProcess(void);

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
/* 0 Setter & Getter APIs of Header Info Structure */
STATUS NVRAM_PutNvHeaderInfo(_in_ NVRAM_HEADER_INFO *hdr);
STATUS NVRAM_GetNvHeaderInfo(_in_ NVRAM_HEADER_INFO *hdr);
#ifndef FEATURE_DISABLE_TLV_SIGNATURE_SUPPORT
STATUS NVRAM_GetNvLegacyHeaderInfo(_in_ NVRAM_HEADER_INFO *hdr);
#endif
#else
/* 0 Setter & Getter APIs of Version Structure */
STATUS NVRAM_PutVersion(NVRAM_VERSION* version);
STATUS NVRAM_GetVersion(NVRAM_VERSION *version);
#endif

/* 1 Setter & Getter APIs of General Settings Structure */
STATUS NVRAM_PutGeneralSettings(NVRAM_GENERAL_SETTINGS *general_settings);
STATUS NVRAM_GetGeneralSettings(NVRAM_GENERAL_SETTINGS *general_settings);

/* 2 Setter & Getter APIs of Active User Structure */
STATUS NVRAM_PutActiveUser(NVRAM_ACTIVE_USER* activeUser);
STATUS NVRAM_GetActiveUser(NVRAM_ACTIVE_USER* activeUser);

/* 3 Setter & Getter APIs of XTV General Settings Structure */
STATUS NVRAM_PutXtvGeneralSettings(NVRAM_XTV_GENERAL_SETTINGS* xtv_settings);
STATUS NVRAM_GetXtvGeneralSettings(NVRAM_XTV_GENERAL_SETTINGS* xtv_settings );

/* 4 Setter & Getter APIs of Dolby Digital Settings Structure */
STATUS NVRAM_PutDolbyDigitalSettings(NVRAM_DOLBY_DIGITAL_SETTINGS *dolby_digital_settings,
    USHORT nvram_index);
STATUS NVRAM_GetDolbyDigitalSettings(NVRAM_DOLBY_DIGITAL_SETTINGS *dolby_digital_settings,
    USHORT nvram_index);

/* 5 Setter & Getter APIs of Last Tuned Channel Structure */
STATUS NVRAM_PutLastTunedChannel(NVRAM_LAST_TUNED_CHANNEL *last_tuned_channel);
STATUS NVRAM_GetLastTunedChannel(NVRAM_LAST_TUNED_CHANNEL *last_tuned_channel);

/* 6 Setter & Getter APIs of Entry Point Structure */
STATUS NVRAM_PutEntryPoint(NVRAM_ENTRY_POINT *entry, USHORT entry_point_index);
STATUS NVRAM_GetEntryPoint(NVRAM_ENTRY_POINT *entry, USHORT entry_point_index);

/* 7 Setter & Getter APIs of Blocked Channel Structure */
STATUS NVRAM_PutBlockedChannel(NVRAM_BLOCKED_CHANNEL* blocked, USHORT blocked_chan_index);
STATUS NVRAM_GetBlockedChannel(NVRAM_BLOCKED_CHANNEL* blocked, USHORT blocked_chan_index);
STATUS NVRAM_PutBlockedChannelList(NVRAM_BLOCKED_CHANNEL *blocked);
STATUS NVRAM_GetBlockedChannelList(NVRAM_BLOCKED_CHANNEL *blocked);

/* 8 Setter & Getter APIs of Fav Channel Structure */
STATUS NVRAM_PutFavouriteChannel(_in_ NVRAM_FAVORITE_CHANNEL *fav_chanl,
    _in_ USHORT nv_idx);
STATUS NVRAM_GetFavouriteChannel(_out_ NVRAM_FAVORITE_CHANNEL *fav_chanl,
    _in_ USHORT nv_idx);
STATUS NVRAM_PutFavoriteList(_in_ NVRAM_FAVORITE_CHANNEL* fav_list);
STATUS NVRAM_GetFavoriteList(_out_ NVRAM_FAVORITE_CHANNEL* fav_list);

/* 9 Setter & Getter APIs of User Structure */
STATUS NVRAM_PutUser(NVRAM_USER *user, USHORT idx);
STATUS NVRAM_GetUser(NVRAM_USER *user, USHORT idx);

/* 10 Setter & Getter APIs of Booked Programm Structure */
#ifdef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
STATUS NVRAM_PutBookedProgram(NVRAM_BOOKED_PROGRAM *booked, USHORT nvram_index);
STATUS NVRAM_GetBookedProgram(NVRAM_BOOKED_PROGRAM *booked, USHORT nvram_index);
#endif

/* 11 Setter & Getter APIs for Currency Foramt */
STATUS NVRAM_PutCurrencyFormat(NVRAM_CURRENCY_FORMAT *currency_format,
    UBYTE currency_index);
STATUS NVRAM_GetCurrencyFormat(NVRAM_CURRENCY_FORMAT *currency_format,
    UBYTE currency_index);

/* 12 Setter & Getter APIs for EPG Buffer */
STATUS NVRAM_PutEPGBuffer(NVRAM_EPG_BUFFER *epg_buffer,USHORT epg_buffer_index);
STATUS NVRAM_GetEPGBuffer(NVRAM_EPG_BUFFER *epg_buffer,USHORT epg_buffer_index);

/* 13 Setter & Getter APIs for LNB Config */
STATUS NVRAM_PutLNBConfig(NVRAM_LNB_CONFIG* entry, USHORT lnb_index);
STATUS NVRAM_GetLNBConfig(NVRAM_LNB_CONFIG* entry, USHORT lnb_index);

/* 14 Setter & Getter APIs for Network Config */
STATUS NVRAM_PutNetworkConfig(NVRAM_NETWORK_CONFIG* entry, USHORT network_cfg_index);
STATUS NVRAM_GetNetworkConfig(NVRAM_NETWORK_CONFIG* entry, USHORT network_cfg_index);

/* 15 Setter & Getter APIs for Network Info */
STATUS NVRAM_PutNetworkInfo(NVRAM_NETWORK_INFO* entry, USHORT network_info_index);
STATUS NVRAM_GetNetworkInfo(NVRAM_NETWORK_INFO* entry, USHORT network_info_index);

/* 16 Setter & Getter APIs for Other Network Info */
STATUS NVRAM_PutOtherNetworkService(_in_ NVRAM_OTHER_NETWORK_SERVICE_INFO *serv_info,
    _in_ USHORT nv_idx);
STATUS NVRAM_GetOtherNetworkService(_out_ NVRAM_OTHER_NETWORK_SERVICE_INFO *serv_info,
    _in_ USHORT nv_idx);
STATUS NVRAM_PutOtherNetworkServiceInfo(NVRAM_OTHER_NETWORK_SERVICE_INFO* serv_info);
STATUS NVRAM_GetOtherNetworkServiceInfo(NVRAM_OTHER_NETWORK_SERVICE_INFO * serv_info);

/* 17 Setter & Getter APIs for Scart Settings */
STATUS NVRAM_PutScartSettings(NVRAM_SCART_SETTINGS *scart_settings);
STATUS NVRAM_GetScartSettings(NVRAM_SCART_SETTINGS *scart_settings);

/* 18 Setter & Getter APIs for HD Settings */
#ifdef FEATURE_HDSUPPORT
STATUS NVRAM_PutHDSettings(_in_ NVRAM_HD_SETTINGS *nvram_hd_settings);
STATUS NVRAM_GetHDSettings(_out_ NVRAM_HD_SETTINGS *nvram_hd_settings);
/* setter & Getter API for active video output ports */
STATUS NVRAM_GetActiveVideoOutputPorts(_out_ NVRAM_ACTIVE_VIDEO_OUTPUT_PORT *video_ports);
STATUS NVRAM_SetActiveVideoOutputPorts(_in_ NVRAM_ACTIVE_VIDEO_OUTPUT_PORT *video_ports);
STATUS NVRAM_PutPbitDCVideoMode(_in_ NVRAM_PBIT_DC_VIDEO_MODE *video_mode);
STATUS NVRAM_GetPbitDCVideoMode(_out_ NVRAM_PBIT_DC_VIDEO_MODE *video_mode);
#endif

/* 19 Setter & Getter APIs for Sat CR config */
STATUS NVRAM_PutSATCRConfig(NVRAM_SATCR_CONFIG* entry,USHORT nv_index);
STATUS NVRAM_GetSATCRConfig(NVRAM_SATCR_CONFIG* entry,USHORT nv_index);

/* 20 Setter & Getter APIs for Audio Control */
STATUS NVRAM_SetAudioControl(_in_ NVRAM_AUDIO_CONTROL *nvram_audio_control,
    _in_ USHORT nvram_index);
STATUS NVRAM_GetAudioControl(_out_ NVRAM_AUDIO_CONTROL *nvram_audio_control,
    _in_ USHORT nvram_index);

/* 21 Setter & Getter APIs for IP Config Control */
STATUS NVRAM_PutIPConfigControl(_in_ NVRAM_IPCONFIG_CONTROL *nvram_ip_config, _in_ USHORT nvram_index);
STATUS NVRAM_GetIPConfigControl(_out_ NVRAM_IPCONFIG_CONTROL *nvram_ip_config, _in_ USHORT nvram_index);

/* 22 Setter & Getter APIs for Auto Stand By */
#ifdef FEATURE_AUTO_STANDBY
STATUS NVRAM_PutAutoStandbySettings(_in_ NVRAM_AUTO_STANDBY_SETTINGS *nvram_auto_standby_settings);
STATUS NVRAM_GetAutoStandbySettings(_out_ NVRAM_AUTO_STANDBY_SETTINGS *nvram_auto_standby_settings);
#endif

/* 23 Setter & Getter APIs for Remote Booking */
STATUS NVRAM_PutRemoteConfig(_in_ NVRAM_REMOTE_BOOK_CONFIG *nv_remote_config ,
     _in_ USHORT nv_idx);
STATUS NVRAM_GetRemoteConfig(_out_ NVRAM_REMOTE_BOOK_CONFIG *nv_remote_config,
    _in_ USHORT nv_idx);
STATUS NVRAM_PutRemoteBookConfigList(_in_ NVRAM_REMOTE_BOOK_CONFIG *nv_remote_config);
STATUS NVRAM_GetRemoteBookConfigList(_out_ NVRAM_REMOTE_BOOK_CONFIG *nv_remote_config);

/* 24 Setter & Getter APIs for PPC config */
STATUS NVRAM_PutPPCConfigParams(_in_ NVRAM_PPCCONFIG_PARAMS *nvram_ppc_config_params);
STATUS NVRAM_GetPPCConfigParams(_out_ NVRAM_PPCCONFIG_PARAMS *nvram_ppc_config_params);

/* 25 Setter & Getter APIs for Booked Program History */
STATUS NVRAM_PutBookedProgramHistory(NVRAM_BOOKED_PROGRAM_HISTORY*booked, USHORT ppv_history_index, DVB_EVENT_REF *dvb_event_ref);
STATUS NVRAM_GetBookedProgramHistory(NVRAM_BOOKED_PROGRAM_HISTORY*booked, USHORT ppv_history_index);

#ifdef ENGINE_PVR_TO_DVRLITE_STACK_MIGRATION
STATUS NVRAM_GetPVRBookedProgramHistory(NVRAM_BOOKED_PROGRAM_HISTORY *booked,USHORT ppv_history_index);
#endif


/* 26 Setter & Getter APIs for BISS Config */
STATUS NVRAM_PutBissConfig(_in_ NVRAM_BISS_CONFIG *nvram_biss_config, _in_ USHORT nv_idx);
STATUS NVRAM_GetBissConfig(_out_ NVRAM_BISS_CONFIG *nvram_biss_config, _in_ USHORT nv_idx);
STATUS NVRAM_PutBissConfigList(_in_ NVRAM_BISS_CONFIG *nvram_biss_config);
STATUS NVRAM_GetBissConfigList(_out_ NVRAM_BISS_CONFIG *nvram_biss_config);

/*27 Setter & Getter APIs for DU Config */
STATUS NVRAM_PutDUCfg(_in_ NVRAM_DU_CFG *nvram_du_cfg);
STATUS NVRAM_GetDUCfg(_out_ NVRAM_DU_CFG *nvram_du_cfg);

/* 28 Setter & Getter APIs for Caller Id Settings */
#ifdef FEATURE_CALLER_ID_SUPPORT
STATUS NVRAM_PutCallerIDSettings(_in_ NVRAM_CALLER_ID_SETTINGS *nvram_caller_id_settings);
STATUS NVRAM_GetCallerIDSettings(_out_ NVRAM_CALLER_ID_SETTINGS *nvram_caller_id_settings);
#endif

/* 29 Setter & Getter APIs for DU Diagnostics */
STATUS NVRAM_PutDUDiagnostics(_in_ NVRAM_DU_DIAGNOSTICS *nvram_du_diag);
STATUS NVRAM_GetDUDiagnostics(_out_ NVRAM_DU_DIAGNOSTICS *nvram_du_diag);

/* 30 Setter & Getter APIs for Card PPV Data */
STATUS NVRAM_PutCardPPVData(_in_ NVRAM_CARD_SLOT_PPVDATA *nvram_card_ppv_data,
    _in_ USHORT slot_index);
STATUS NVRAM_GetCardPPVData(_out_ NVRAM_CARD_SLOT_PPVDATA *nvram_card_ppv_data,
    _in_ USHORT slot_index);

#ifndef FEATURE_EPGE_NVRAM_TLV_FORMAT
/* 34 Setter & Getter APIs for Card PPV Data */
STATUS NVRAM_PutBoxInfo(_in_ NVRAM_BOX_INFO *box_info);
STATUS NVRAM_GetBoxInfo(_out_ NVRAM_BOX_INFO *box_info);
#endif

/* 31 Setter & Getter APIs for User Monitoring */
STATUS NVRAM_PutUserMonitoring(_in_ NVRAM_USER_MONITORING_DATA* user_monitoring);
STATUS NVRAM_GetUserMonitoring(_out_ NVRAM_USER_MONITORING_DATA* user_monitoring);


/* 32 Setter & Getter APIs for Home TS Ref */
STATUS NVRAM_PutHomeTSRef(_in_ NVRAM_HOME_TS_REF *nvram_ts_ref, _in_ USHORT nvram_index);
STATUS NVRAM_GetHomeTSRef(_out_ NVRAM_HOME_TS_REF *nvram_ts_ref, _in_ USHORT nvram_index);

/* 33 Setter & Getter APIs for PIN Control */
STATUS NVRAM_PutPinControl(_in_ USHORT nv_index, _in_ NVRAM_PIN_CONTROL* entry);
STATUS NVRAM_GetPinControl(_in_ USHORT nv_index, _out_ NVRAM_PIN_CONTROL* entry);

/* 34 Setter & Getter APIs for Secondary PIN Control */
STATUS NVRAM_GetSecondaryPinControlNvIndex(_in_ PIN_CONTROL_ITEM_ID pin_item_id,
    _out_ USHORT *nv_index);
STATUS NVRAM_PutSecondaryPinControl(
    _in_ NVRAM_SECONDARY_PIN_CONTROL *nv_secondary_pin_control,
    _in_ USHORT nvram_index);
STATUS NVRAM_GetSecondaryPinControl(
    _out_ NVRAM_SECONDARY_PIN_CONTROL *nv_secondary_pin_control,
    _in_ USHORT nvram_index);

/* 35 Setter & Getter APIs for OCT Server Info */
#ifdef FEATURE_IP_SUPPORT
STATUS NVRAM_PutOCTserverInfo(_in_ NVRAM_OCT_SERVER_INFO *serverInfo,
    _in_ USHORT nvram_index);
STATUS NVRAM_GetOCTserverInfo(_out_ NVRAM_OCT_SERVER_INFO *serverInfo,
    _in_ USHORT nvram_index);
#endif

/* 36 Setter & Getter APIs for Storage Device Info */
#ifdef FEATURE_PLUGGABLE_DEVICE
STATUS NVRAM_SetStorageDevice(_in_ NVRAM_STORAGE_DEVICE *nv_storage_device,_in_ USHORT idx);
STATUS NVRAM_GetStorageDevice(_out_ NVRAM_STORAGE_DEVICE *nv_storage_device,_in_ USHORT idx);

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
STATUS NVRAM_SetStorageDeviceList(_in_ NVRAM_STORAGE_DEVICE *nv_storage_device_list);
STATUS NVRAM_GetStorageDeviceList(_out_ NVRAM_STORAGE_DEVICE *nv_storage_device_list);
#else
STATUS NVRAM_SetStorageDeviceList(_in_ NVRAM_STORAGE_DEVICE_LIST *nv_storage_device_list);
STATUS NVRAM_GetStorageDeviceList(_out_ NVRAM_STORAGE_DEVICE_LIST *nv_storage_device_list);
#endif
#endif /* FEATURE_PLUGGABLE_DEVICE */

/* 37 Setter & Getter APIs for Theme Info */
STATUS NVRAM_PutThemeInfo(_in_ NVRAM_THEME_INFO *nv_theme_info);
STATUS NVRAM_GetThemeInfo(_out_ NVRAM_THEME_INFO *nv_theme_info);

/* 38 Setter & Getter APIs for Screen Saver Settings */
STATUS NVRAM_PutScreenSaverSettings(_in_ NVRAM_SCREENSAVER_SETTINGS* nv_scr_saver_settings);
STATUS NVRAM_GetScreenSaverSettings(_out_ NVRAM_SCREENSAVER_SETTINGS* nv_scr_saver_settings);

/* 39 Setter & Getter APIs for Storage Device Control */
#ifdef FEATURE_PLUGGABLE_DEVICE
STATUS NVRAM_PutStorageDeviceControl(_in_ NVRAM_STORAGE_DEVICE_CONTROL *nv_storage_device_control);
STATUS NVRAM_GetStorageDeviceControl(_out_ NVRAM_STORAGE_DEVICE_CONTROL *nv_storage_device_control);
#endif

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
STATUS NVRAM_GetFrontEndConfiguration(_in_ USHORT  nv_index, _out_ NVRAM_FRONTEND_CONFIGURATION *nv_config);
STATUS NVRAM_SetFrontEndConfiguration(_in_ USHORT nv_index, _in_ NVRAM_FRONTEND_CONFIGURATION *nv_config);

STATUS NVRAM_GetNetworkConnectionPath(_in_ USHORT  nv_index, _out_ NVRAM_NETWORK_CONNECTION_PATH *nv_config);
STATUS NVRAM_SetNetworkConnectionPath(_in_ USHORT nv_index, _in_ NVRAM_NETWORK_CONNECTION_PATH *nv_config);
#endif

/* 40 Setter & Getter APIs for Front End Type */
STATUS NVRAM_PutFrontEndType(_in_ NVRAM_FRONT_END_TYPE *nv_front_end_type);
STATUS NVRAM_GetFrontEndType(_out_ NVRAM_FRONT_END_TYPE *nv_front_end_type);

/* 41 Setter & Getter APIs for Passive Stand By Settings */
#ifdef FEATURE_PASSIVE_STANDBY
STATUS NVRAM_PutPassiveStandbySettings(_in_ NVRAM_PSB_SETTINGS *psb_settings);
STATUS NVRAM_GetPassiveStandbySettings(_out_ NVRAM_PSB_SETTINGS *psb_settings);
#endif

/* 42 Setter & Getter APIs for NIT Passphrase */
STATUS NVRAM_PutNITPassphrase(_in_ NVRAM_PASSPHRASE *nit_passphrase, _in_ USHORT nvram_index);
STATUS NVRAM_GetNITPassphrase(_out_ NVRAM_PASSPHRASE *nit_passphrase, _in_ USHORT nvram_index);

/* 43 Setter & Getter APIs for BAT Passphrase */
STATUS NVRAM_PutBATPassphrase(_in_ NVRAM_PASSPHRASE *bat_passphrase, _in_ USHORT nvram_index);
STATUS NVRAM_GetBATPassphrase(_out_ NVRAM_PASSPHRASE *bat_passphrase, _in_ USHORT nvram_index);

/* 44 Setter & Getter APIs for Auto Fav Suppressed Services */
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
STATUS NVRAM_PutAutoFavServiceSuppressionList(_in_ NVRAM_AUTO_FAV_SUPPRESED_SERVICE *suppressed_svc);
STATUS NVRAM_GetAutoFavServiceSuppressionList(_out_ NVRAM_AUTO_FAV_SUPPRESED_SERVICE *suppressed_svc);
#else
STATUS NVRAM_PutAutoFavServiceSuppressionList(
    _in_ NVRAM_AUTO_FAV_SVC_SUPPRESSION_LIST *suppressed_svc_list);
STATUS NVRAM_GetAutoFavServiceSuppressionList(
    _out_ NVRAM_AUTO_FAV_SVC_SUPPRESSION_LIST *suppressed_svc_list);
#endif
STATUS NVRAM_PutAutoFavSuppressService(_in_ NVRAM_AUTO_FAV_SUPPRESED_SERVICE *suppressed_svc,
    _in_ USHORT idx);
STATUS NVRAM_GetAutoFavSuppressService(_out_ NVRAM_AUTO_FAV_SUPPRESED_SERVICE *suppressed_svc ,
    _in_ USHORT idx);

/* 45 Setter & Getter APIs for Auto Fav Suppressed Genre */
STATUS NVRAM_PutAutoFavGenreSuppressionList(
    _in_ NVRAM_AUTO_FAV_GENRE_SUPPRESSION_LIST *suppressed_genre_list);
STATUS NVRAM_GetAutoFavGenreSuppressionList(
    _out_ NVRAM_AUTO_FAV_GENRE_SUPPRESSION_LIST *suppressed_genre_list);

/* 46 Setter & Getter APIs for Return Path Config */
#if defined(FEATURE_SELECT_NETWORK_INTERFACE)  || defined(FEATURE_NW_USER_PREF_WITHOUT_REBOOT)
STATUS NVRAM_PutReturnPathConfiguration(_in_ NVRAM_RETURNPATH_CONFIG *nvram_retpath_config);
STATUS NVRAM_GetReturnPathConfiguration(_out_ NVRAM_RETURNPATH_CONFIG *nvram_retpath_config);
#endif

/* 47 Setter & Getter APIs for Region Info */
STATUS NVRAM_PutRegionInfo(_in_ NVRAM_REGION_INFO *region_info);
STATUS NVRAM_GetRegionInfo(_out_ NVRAM_REGION_INFO *region_info);

/* 48 Setter & Getter APIs for User Profile */
STATUS NVRAM_PutUserProfileSetting(_in_ NVRAM_USER_PROFILE *user_profile,
    _in_ USHORT nvram_index);
STATUS NVRAM_GetUserProfileSetting(_out_ NVRAM_USER_PROFILE *user_profile,
    _in_ USHORT nvram_index);

/* 49 Setter & Getter APIs for Startup Service */
STATUS NVRAM_PutStartUpService(_in_ NVRAM_STARTUP_SERVICE *starup_service);
STATUS NVRAM_GetStartUpService(_out_ NVRAM_STARTUP_SERVICE *starup_service);

/* 50 Setter & Getter APIs for Media Control */
STATUS NVRAM_PutMediaControl(_in_ NVRAM_MEDIA_CONTROL *media_control);
STATUS NVRAM_GetMediaControl(_out_ NVRAM_MEDIA_CONTROL *media_control);

/* 51 Setter & Getter APIs for EPG Service List Info */
STATUS NVRAM_PutEPGServiceListInfo(_in_ NVRAM_EPG_SERVICE_LIST_INFO *entry, _in_ UBYTE nv_index);
STATUS NVRAM_GetEPGServiceListInfo(_out_ NVRAM_EPG_SERVICE_LIST_INFO *entry, _in_ UBYTE nv_index);

/* 52 Setter & Getter APIs for Global Search History */
#ifdef FEATURE_GLOBAL_SEARCH
STATUS NVRAM_PutSearchHistory(_in_ NVRAM_SEARCH_HISTORY* search_history,
    _in_ USHORT nvram_index);
STATUS NVRAM_GetSearchHistory(_out_ NVRAM_SEARCH_HISTORY* search_history,
    _in_ USHORT nvram_index);
#endif

/* 53 Setter & Getter APIs for Subscription Expiration Info */
STATUS NVRAM_PutSubscriptionExpirationInfo(_in_ NVRAM_SUBSCRIPTION_EXPIRATION_INFO *exp_info);
STATUS NVRAM_GetSubscriptionExpirationInfo(_out_ NVRAM_SUBSCRIPTION_EXPIRATION_INFO *exp_info);

/* 54 Setter & Getter APIs for Girgit EMM Config */
STATUS NVRAM_PutGirgitEMM(_in_ NVRAM_GIRGIT_EMM *nvram_girgit_emm, _in_ USHORT nvram_index);
STATUS NVRAM_GetGirgitEMM(_out_ NVRAM_GIRGIT_EMM *nvram_girgit_emm, _in_ USHORT nvram_index);

/* 55 Setter & Getter APIs for Profile Service List */
STATUS NVRAM_PutProfileServiceList(NVRAM_PROFILE_SERVICE_LIST* profile_service_list, USHORT nvram_index);
STATUS NVRAM_GetProfileServiceList(NVRAM_PROFILE_SERVICE_LIST* profile_service_list, USHORT nvram_index);

/* 56 Setter & Getter APIs for Auto Fav Config */
STATUS NVRAM_PutAutoFavConfig(_in_ NVRAM_AUTO_FAV_CONFIG *auto_fav_config);
STATUS NVRAM_GetAutoFavConfig(_out_ NVRAM_AUTO_FAV_CONFIG *auto_fav_config);

/* 58 Setter & Getter APIs for Wifi Related Information*/
STATUS NVRAM_PutWifiInformation(_in_ NVRAM_WIFI_INFO *wifi_info, _in_ USHORT nvram_index);
STATUS NVRAM_GetWifiInformation(_out_ NVRAM_WIFI_INFO *wifi_info, _in_ USHORT nvram_index);

/* 57 Setter & Getter APIs for Upnp Device Settings */
STATUS NVRAM_PutUpnpDeviceSetings(_in_ NVRAM_UPNP_DEVICE_SETTINGS *nvram_upnp_settings);
STATUS NVRAM_GetUpnpDeviceSetings(_out_ NVRAM_UPNP_DEVICE_SETTINGS *nvram_upnp_settings);

/* 100 Setter & Getter APIs for BT Adapter Device Settings */
STATUS NVRAM_PutBTAdapterDeviceSettings(_in_ NVRAM_BT_ADAPTER_DEVICE_SETTINGS *nvram_bt_adapter_device_settings);
STATUS NVRAM_GetBTAdapterDeviceSettings(_out_ NVRAM_BT_ADAPTER_DEVICE_SETTINGS *nvram_bt_adapter_device_settings);

/* 60 Setter & Getter APIs for Prepaid Service Expiration Info */
STATUS NVRAM_PutPrepaidServiceExpirationInfo(_in_ NVRAM_PREPAID_SERVICE_EXPIRATION *exp_info);
STATUS NVRAM_GetPrepaidServiceExpirationInfo(_out_ NVRAM_PREPAID_SERVICE_EXPIRATION *exp_info);

/* 61 Setter & Getter APIs for NVRAM corruption info */
STATUS NVRAM_GetCorruptionInfo(_out_ NVRAM_CORRUPTION_INFO *corruption_info);
STATUS NVRAM_PutCorruptionInfo(_in_ NVRAM_CORRUPTION_INFO *corruption_info);

/* 62 Setter & Getter APIs for General Settting Ex Info */
STATUS NVRAM_GetGeneralSettingsEx(_out_ NVRAM_GENERAL_SETTINGS_EX *general_settings);
STATUS NVRAM_PutGeneralSettingsEx(_in_ NVRAM_GENERAL_SETTINGS_EX *general_settings);

/* 63  Setter & Getter API for Map table Info */
STATUS NVRAM_GetMaptableInfo( _in_ E_NVRAM_ITEM_ID item_id, _out_ TABLE_INFO_T *table_info);
STATUS NVRAM_SetMaptableInfo( _in_ E_NVRAM_ITEM_ID item_id, _in_ TABLE_INFO_T *table_info);



STATUS NVRAM_GetCUGGroupInfo(_out_ NVRAM_CUG_EPG_INFO *nv_cug_epg_info);
STATUS NVRAM_PutCUGGroupInfo(_in_ NVRAM_CUG_EPG_INFO *nv_cug_epg_info);

/* 60 Setter & Getter APIs for getting/setting wishlist items in WISHLIST*/
STATUS NVRAM_PutWishListItem(_in_ NVRAM_WISH_LIST_ITEM *wish_list_item, _in_ USHORT nv_idx);
STATUS NVRAM_GetWishListItem(_out_ NVRAM_WISH_LIST_ITEM *wish_list_item, _in_ USHORT nv_idx);

/* 61 Setter & Getter APIs for WISHLIST Related Information*/
STATUS NVRAM_PutWishList(_in_ NVRAM_WISH_LIST_ITEM *wish_list_item);
STATUS NVRAM_GetWishList(_out_ NVRAM_WISH_LIST_ITEM *wish_list_item);

/* 64 Setter & Getter APIs for server url information */
STATUS NVRAM_GetServerURL(_out_ NVRAM_SERVER_URL_INFO *url_info, _in_ USHORT nvram_index);
STATUS NVRAM_PutServerURL(_in_ NVRAM_SERVER_URL_INFO *url_info, _in_ USHORT nvram_index);

/* 65  setter & Getter API for custom OSD settings */
STATUS NVRAM_GetCustomOSDSettings(_out_ NVRAM_CUSTOM_OSD_SETTINGS *osd_settings);
STATUS NVRAM_PutCustomOSDSettings(_in_ NVRAM_CUSTOM_OSD_SETTINGS *osd_settings);

/* 67 Setter & Getter APIs for application menu block settings */
STATUS NVRAM_GetAppMenuBlockConfig(_out_ NVRAM_APP_MENU_BLOCK_CONFIG *block_config);
STATUS NVRAM_PutAppMenuBlockConfig(_in_ NVRAM_APP_MENU_BLOCK_CONFIG *block_config);
/*69 Setter & Getter APIs for Playback Control Settings*/
STATUS NVRAM_GetPlaybackControlSettings(_out_ NVRAM_PLAYBACK_CONTROL_SETTINGS *playback_control_settings);
STATUS NVRAM_PutPlaybackControlSettings(_in_ NVRAM_PLAYBACK_CONTROL_SETTINGS *playback_control_settings);

/* 74 Setter & Getter APIs for system settings */
STATUS NVRAM_GetSystemSettings(_out_ NVRAM_SYSTEM_SETTINGS *nvram_system_settings);
STATUS NVRAM_PutSystemSettings(_in_ NVRAM_SYSTEM_SETTINGS *nvram_system_settings);

/* 75 Setter & Getter APIs for LNB Connection Configuration*/
STATUS NVRAM_GetLNBConnectionConfig(_out_ NVRAM_LNB_CONNECTION_CONFIG *conn_config);
STATUS NVRAM_PutLNBConnectionConfig(_in_ NVRAM_LNB_CONNECTION_CONFIG *conn_config);

/* 76 Setter & Getter APIs for Epg Ads Config */
#ifdef FEATURE_EPG_ADS
STATUS NVRAM_GetEpgAdsConfig(_out_ NVRAM_EPG_ADS_CONFIG *epg_ads_config);
STATUS NVRAM_PutEpgAdsConfig(_in_ NVRAM_EPG_ADS_CONFIG *epg_ads_config);
STATUS NVRAM_GetBootupAdConfig(_out_ NVRAM_BOOTUP_AD_CONFIG *nv_bootup_ad_config);
STATUS NVRAM_PutBootupAdConfig(_in_ NVRAM_BOOTUP_AD_CONFIG *nv_bootup_ad_config);
#endif

/* 77 Setter & Getter APIs for account balance info */
#ifdef FEATURE_ACCOUNT_BALANCE
#if EPGE_NV_ENABLE_ACCOUNT_BALANCE_EX
STATUS NVRAM_GetAccountBalanceInfoEx(_out_ NVRAM_ACCOUNT_BALANCE_INFO_EX *nvram_balance_info);
STATUS NVRAM_PutAccountBalanceInfoEx(_in_ NVRAM_ACCOUNT_BALANCE_INFO_EX *nvram_balance_info);
#endif /*EPGE_NV_ENABLE_ACCOUNT_BALANCE_EX*/
STATUS NVRAM_GetAccountBalanceInfo(_out_ NVRAM_ACCOUNT_BALANCE_INFO *nvram_balance_info);
STATUS NVRAM_PutAccountBalanceInfo(_in_ NVRAM_ACCOUNT_BALANCE_INFO *nvram_balance_info);
#endif /* FEATURE_ACCOUNT_BALANCE */

STATUS NVRAM_PutLowBalanceInfo(_in_ NVRAM_LOW_BALANCE_INFO *nvram_low_balance_info);
STATUS NVRAM_GetLowBalanceInfo(_out_ NVRAM_LOW_BALANCE_INFO *nvram_low_balance_info);

/* 79 Setter & Getter APIs for Custom Service*/
STATUS NVRAM_GetCustomServiceList(_out_ NVRAM_CUSTOM_SERVICE *nv_custom_serv);
STATUS NVRAM_PutCustomServiceList(_in_ NVRAM_CUSTOM_SERVICE *nv_custom_serv);
STATUS NVRAM_GetCustomService(_in_ UBYTE indx, _out_ NVRAM_CUSTOM_SERVICE *nv_custom_serv);
STATUS NVRAM_PutCustomService(_in_ UBYTE indx, _in_ NVRAM_CUSTOM_SERVICE *nv_custom_serv);

/* 80 Setter & Getter APIs for Box Purchase Mode*/
STATUS NVRAM_GetBoxPurchaseMode(_out_ NVRAM_BOX_PURCHASE_MODE *nv_box_mode);
STATUS NVRAM_PutBoxPurchaseMode(_in_ NVRAM_BOX_PURCHASE_MODE *nv_box_mode);

/* 81 Setter & Getter APIs for SD OSD Safe Area config */
STATUS NVRAM_PutSDOSDSafeArea(_in_ NVRAM_SD_OSD_SAFE_AREA *sd_osd_area);
STATUS NVRAM_GetSDOSDSafeArea(_out_ NVRAM_SD_OSD_SAFE_AREA *sd_osd_area);

/* 82 Setter & Getter APIs for reminder attributes */
#ifdef ENABLE_ADV_REMIND_SUPPORT
STATUS NVRAM_GetReminderAttributes(_out_ NVRAM_REMINDER_ATTRIBUTES *reminder_attributes);
STATUS NVRAM_PutReminderAttributes(_in_ NVRAM_REMINDER_ATTRIBUTES *reminder_attributes);
#endif /* ENABLE_ADV_REMIND_SUPPORT */

/* 83 Setter & Getter APIs for Startup Service */
STATUS NVRAM_PutStartUpServiceEx(_in_ NVRAM_STARTUP_SERVICE_EX *startup_service_ex);
STATUS NVRAM_GetStartUpServiceEx(_out_ NVRAM_STARTUP_SERVICE_EX *startup_service_ex);

#ifdef FEATURE_TIME_BASED_BLOCK
/* 75 Setter & Getter APIs for Time based Config */
STATUS NVRAM_GetTimeBasedBlockConfig(_out_ NVRAM_TIME_BASED_BLOCKED_CONFIG *time_based_block_config,_in_ USHORT slot_index);
STATUS NVRAM_PutTimeBasedBlockConfig(_in_ NVRAM_TIME_BASED_BLOCKED_CONFIG *time_based_block_config,_in_ USHORT slot_index);
#endif/*FEATURE_TIME_BASED_BLOCK*/

/* 84 Setter & Getter APIs for PPV Config */
STATUS NVRAM_PutPPVConfiguration(_in_ NVRAM_PPV_CONFIGURATION *ppv_config);
STATUS NVRAM_GetPPVConfiguration(_out_ NVRAM_PPV_CONFIGURATION *ppv_config);

#ifdef FEATURE_SKIPPED_SERVICE
/* 85 Setter & Getter APIs for Skipped channel structure*/
STATUS NVRAM_GetSkippedChannel(_out_ NVRAM_SKIPPED_CHANNEL *skipped_channel,
    _in_ USHORT nv_index);
STATUS NVRAM_PutSkippedChannel(_in_ const NVRAM_SKIPPED_CHANNEL *skipped_channel,
    _in_ USHORT nv_index);
STATUS NVRAM_GetSkippedChannelList(_out_ NVRAM_SKIPPED_CHANNEL *skipped_channel_list);
STATUS NVRAM_PutSkippedChannelList(_in_ const NVRAM_SKIPPED_CHANNEL *skipped_channel_list);
#endif /* FEATURE_SKIPPED_SERVICE */

/* 87 Setter & Getter APIs for Dynamic Font Downalod configuration */
STATUS NVRAM_PutDynamicFontDownloadCfg(_in_ NVRAM_DYNAMIC_FONT_DOWNLOAD_CONFIG *font_download_config);
STATUS NVRAM_GetDynamicFontDownloadCfg(_out_ NVRAM_DYNAMIC_FONT_DOWNLOAD_CONFIG *font_download_config);

#ifdef ERROR_PERSIST_MEDIUM_NVRAM
STATUS NVRAM_GetCriticalError(_out_ NVRAM_CRITICAL_ERROR *nvram_critical_error, _in_ USHORT slot_index);
STATUS NVRAM_PutCriticalError(_in_ NVRAM_CRITICAL_ERROR *nvram_critical_error, _in_ USHORT slot_index);
#endif /*ERROR_PERSIST_MEDIUM_NVRAM*/

#if defined (FEATURE_MEDIA_GATEWAY_CLIENT) || defined (FEATURE_MRDVR_SRS_CLIENT)
STATUS NVRAM_GetMediaServerSettings(_out_ NVRAM_MEDIASERVER_SETTINGS* nvram_mediaserver_settings);
STATUS NVRAM_PutMediaServerSettings(_in_ NVRAM_MEDIASERVER_SETTINGS* nvram_mediaserver_settings);
#endif /*FEATURE_MEDIA_GATEWAY_CLIENT*/

/* 87 Setter & Getter APIs for getting/setting wishlist ext item*/
STATUS NVRAM_PutWishListEx(_in_ NVRAM_WISH_LIST_EX_ITEM *wish_list_item);
STATUS NVRAM_GetWishListEx(_out_ NVRAM_WISH_LIST_EX_ITEM *wish_list_item);
STATUS NVRAM_PutWishListExItem(_in_ NVRAM_WISH_LIST_EX_ITEM *wish_list_item, _in_ USHORT nv_idx);
STATUS NVRAM_GetWishListExItem(_out_ NVRAM_WISH_LIST_EX_ITEM *wish_list_item, _in_ USHORT nv_idx);

STATUS NVRAM_GetEPGPrefLang(_out_ NVRAM_EPG_PREF_LANG_SETTINGS *epg_pref_lang_settings);
STATUS NVRAM_PuttEPGPrefLang(_in_ NVRAM_EPG_PREF_LANG_SETTINGS *epg_pref_lang_settings);

/* Get and Set the Startup Serv Ref and info as to use it while startup or not */
STATUS NVRAM_GetStartUpServiceRef(_out_ NVRAM_STARTUP_SERVICE_REF *default_service_settings);
STATUS NVRAM_PutStartUpServiceRef(_in_ NVRAM_STARTUP_SERVICE_REF *default_service_settings);
STATUS NVRAM_GetStartUpServRefEnableStatus(_out_ NVRAM_STARTUP_SERVICE_ENABLE_STATUS *startup_serv_status);
STATUS NVRAM_PutStartUpServRefEnableStatus(_in_ NVRAM_STARTUP_SERVICE_ENABLE_STATUS *startup_serv_status);

STATUS NVRAM_GetPrimeTimeSettings(_out_ NVRAM_PRIMETIME_SETTINGS *nv_primetime_settings);
STATUS NVRAM_PutPrimeTimeSettings(_in_ NVRAM_PRIMETIME_SETTINGS *nv_primetime_settings);

STATUS NVRAM_GetPIPSettings(_out_ NVRAM_PIP_SETTINGS *nv_pip_settings);
STATUS NVRAM_PutPIPSettings(_in_ NVRAM_PIP_SETTINGS *nv_pip_settings);

STATUS NVRAM_GetEDIDConfig(_out_ NVRAM_EDID_CONFIG *nvram_edid_settings);
STATUS NVRAM_PutEDIDConfig(_in_ NVRAM_EDID_CONFIG *nvram_edid_settings);

STATUS NVRAM_GetParentalSettings(_out_ NVRAM_PARENTAL_SETTINGS *nv_parental_settings);
STATUS NVRAM_PutParentalSettings(_in_ NVRAM_PARENTAL_SETTINGS *nv_parental_settings);

STATUS NVRAM_GetSatCRExtendedSettings(_out_ NVRAM_SATCR_EXTENDED_SETTINGS *nv_satcr_extended_settings);
STATUS NVRAM_PutSatCRExtendedSettings(_in_ NVRAM_SATCR_EXTENDED_SETTINGS *nv_satcr_extended_settings);

STATUS NVRAM_GetInstallationMode(_out_ NVRAM_INSTALLATION_MODE *installed_mode);
STATUS NVRAM_PutInstallationMode(_in_ NVRAM_INSTALLATION_MODE *installed_mode);

STATUS NVRAM_GetRecommendationSettings(_out_ NVRAM_RECOMMENDATION_SETTINGS *recommedation_settings);
STATUS NVRAM_PutRecommendationSettings(_in_ NVRAM_RECOMMENDATION_SETTINGS *recommedation_settings);

STATUS NVRAM_GetEULASettings(_in_ USHORT nvram_index, _out_ NVRAM_EULA_SETTINGS *nv_eula_settings);
STATUS NVRAM_PutEULASettings(_in_ USHORT nvram_index, _in_ NVRAM_EULA_SETTINGS *nv_eula_settings);

STATUS NVRAM_GetMOCASettings(_out_ NVRAM_MOCA_SETTINGS *moca_settings);
STATUS NVRAM_PutMOCASettings(_in_ NVRAM_MOCA_SETTINGS *moca_settings);

STATUS NVRAM_GetNUANCESettings(_out_ NVRAM_NUANCE_SETTINGS* nvram_nuance_settings);
STATUS NVRAM_PutNUANCESettings(_in_ NVRAM_NUANCE_SETTINGS* nvram_nuance_settings);

STATUS NVRAM_GetAdultFilterSetting(_out_ NVRAM_ADULT_FILTER_SETTINGS* nv_adult_filter_settings);
STATUS NVRAM_PutAdultFilterSetting(_in_ NVRAM_ADULT_FILTER_SETTINGS* nv_adult_filter_settings);

STATUS NVRAM_GetHouseholdInfo(_out_ NVRAM_HOUSEHOLD_INFO *nv_hh_info);
STATUS NVRAM_PutHouseholdInfo(_in_ NVRAM_HOUSEHOLD_INFO *nv_hh_info);

STATUS NVRAM_PutBlockedServiceCategoryList(_in_ NVRAM_SERVICE_CATEGORY * blocked);
STATUS NVRAM_GetBlockedServiceCategoryList(_out_ NVRAM_SERVICE_CATEGORY * blocked);

STATUS NVRAM_PutIpcSwImageInfo(_in_ NVRAM_IPC_SW_IMAGE_INFO *ipc_image_info);
STATUS NVRAM_GetIpcSwImageInfo(_out_ NVRAM_IPC_SW_IMAGE_INFO *ipc_image_info);

STATUS NVRAM_GetWifiAccessPointParams(_out_ NVRAM_WIFI_ACCESS_POINT_PARAMS *wifi_ap_params);
STATUS NVRAM_PutWifiAccessPointParams(_in_ NVRAM_WIFI_ACCESS_POINT_PARAMS *wifi_ap_params);

STATUS NVRAM_GetLocalPVRInfo(_out_ NVRAM_LOCAL_PVR_INFO *local_pvr_info);
STATUS NVRAM_PutLocalPVRInfo(_in_ NVRAM_LOCAL_PVR_INFO *local_pvr_info);

STATUS NVRAM_GetDAIInfo(_out_ NVRAM_DAI_INFO *dai_info);
STATUS NVRAM_PutDAIInfo(_in_ NVRAM_DAI_INFO *dai_info);

STATUS NVRAM_GetOAuthInfo(_out_ NVRAM_OAUTH_INFO *oauth_info);
STATUS NVRAM_PutOAuthInfo(_in_ NVRAM_OAUTH_INFO *oauth_info);

#ifdef FEATURE_GENERIC_QR_CODE_SUPPORT
/* Setter & Getter APIs for qrcode url information */
STATUS NVRAM_GetQrcodeURL(_out_ NVRAM_QRCODE_URL_INFO * url_info);
STATUS NVRAM_PutQrcodeURL(_in_ NVRAM_QRCODE_URL_INFO * url_info);
#endif

STATUS NVRAM_GetRTNInfo(_out_ NVRAM_RTN_INFO *oauth_info);
STATUS NVRAM_PutRTNInfo(_in_ NVRAM_RTN_INFO *oauth_info);

STATUS NVRAM_GetDCSSLNBINFO(_out_ NVRAM_DCSS_LNB_INFO *dcss_lnb_info);
STATUS NVRAM_PutDCSSLNBINFO(_in_ NVRAM_DCSS_LNB_INFO *dcss_lnb_info);

STATUS NVRAM_GetOnScreenLangEnable(_out_ NVRAM_ON_SCREEN_LANG *lang);
STATUS NVRAM_PutOnScreenLangEnable(_in_ NVRAM_ON_SCREEN_LANG *lang);

STATUS NVRAM_GetNoSignalDescData(_out_ NVRAM_NOSIGNAL_DESC_DATA *nosignal_desc_data);
STATUS NVRAM_PutNoSignalDescData(_in_ NVRAM_NOSIGNAL_DESC_DATA *nosignal_desc_data);

STATUS NVRAM_GetPeriodicRebootInfo(_out_ NVRAM_PERIODIC_REBOOT_INFO *periodic_reboot_info);
STATUS NVRAM_PutPeriodicRebootInfo(_in_ NVRAM_PERIODIC_REBOOT_INFO *periodic_reboot_info);

STATUS NVRAM_GetChannelSegmentationInfo(_out_ NVRAM_CHANNEL_SEGMENTATION_INFO *channel_seg_info);
STATUS NVRAM_PutChannelSegmentationInfo(_in_ NVRAM_CHANNEL_SEGMENTATION_INFO *channel_seg_info);

#ifdef FEATURE_HDMI_CEC_SUPPORT
STATUS NVRAM_GetHDMICECSettings(
    _out_ NVRAM_HDMI_CEC_SETTINGS *cec_settings);
STATUS NVRAM_PutHDMICECSettings(
    _in_ const NVRAM_HDMI_CEC_SETTINGS *cec_settings);
#endif /* FEATURE_HDMI_CEC_SUPPORT */

STATUS NVRAM_GetPAITTransponderListVersionInfo(_out_ NVRAM_PAIT_TRANSPONDER_LIST_VERSION_INFO *pait_transponder_list_version_info);
STATUS NVRAM_PutPAITTransponderListVersionInfo(_in_ NVRAM_PAIT_TRANSPONDER_LIST_VERSION_INFO *pait_transponder_list_version_info);

#endif  /* _NVRAM_H_ */

