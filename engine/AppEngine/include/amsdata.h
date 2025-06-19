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
*  Task/Module Name    :  AMS AppEngine module for application                *
*  File Name           :  amsdata.h                                           *
*  Author              :  Praveen K                                           *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This module support the logging of ewvent with      *
*                         AMS Engine                                          *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.0  $$Author:   Praveen K  $$Date:   Dec 12 2011 12:59:14  $ *
*                                                                             *
******************************************************************************/
#ifdef FEATURE_AMS
#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#define AMS_MAX_COMPONENT_PRIVATE_DATA_SIZE (55)
#define MAX_NUM_SERVICES_PER_PAYLOAD (24)
#define MAX_AMS_DATA_TYPE_EXT               (2)

typedef enum _AMS_APP_DATA_TYPE_MASK
{
    AMS_APP_DATA_NONE_MASK                      = 0x00000000,
    AMS_APP_DATA_SCREEN_MENU_DISPLAY_MASK       = 0x00000001,
    AMS_APP_DATA_BMAIL_MASK                     = 0x00000002,
    AMS_APP_DATA_REMINDER_SETTING_MASK          = 0x00000004,
    AMS_APP_DATA_RECORD_SETTING_MASK            = 0x00000008,
    AMS_APP_DATA_HD_SETTING_MASK                = 0x00000010,
    AMS_APP_DATA_LANGUAGE_SETTING_MASK          = 0x00000020,
    AMS_APP_DATA_NOTIFICATION_SETTING_MASK      = 0x00000040,
    AMS_APP_DATA_CHANNEL_LIST_CHANGE_MASK       = 0x00000080,
    AMS_APP_DATA_CHANNEL_LIST_MASK              = 0x00000100,
    AMS_APP_DATA_PLANNER_ACCESS_MASK            = 0x00000200,
    AMS_APP_DATA_PICTURE_SETTING_MASK           = 0x00000400,
    AMS_APP_DATA_SOUND_SETTING_MASK             = 0x00000800,
    AMS_APP_DATA_PARENTAL_RATING_MASK           = 0x00001000,
    AMS_APP_DATA_EPG_AD_DISPLAY_MASK            = 0x00002000,
    AMS_APP_DATA_VOD_DOWNLOAD_MASK              = 0x00004000,
    AMS_APP_DATA_REPG_MASK                      = 0x00008000,
    AMS_APP_DATA_VOD_PURCHASE_MASK              = 0x00010000,
    AMS_APP_DATA_VOD_BOOKING_MASK               = 0x00020000,
    AMS_APP_DATA_NUMBER_OF_TUNER_SETTING_MASK   = 0x00040000,
    AMS_APP_DATA_WIFI_ACTION_MASK               = 0x00080000,
    AMS_APP_DATA_LNB_TYPE_SETTING_MASK          = 0x00100000,
    AMS_APP_DATA_ISU_UPGRADE_INVITE_MASK        = 0x00200000,
    AMS_APP_DATA_SATCR_UB_INFO_MASK             = 0x00400000,
    AMS_APP_DATA_SUBTITLE_ENABLE_MASK           = 0x00800000,
    AMS_APP_DATA_KEY_PRESS_MASK                 = 0x01000000,
    AMS_APP_DATA_NETWORK_PREFERENCE_MASK        = 0x02000000,
    AMS_APP_DATA_TUNING_INITIATION_MASK         = 0x04000000,
    AMS_APP_DATA_SPEED_TEST_MASK                = 0x08000000,
    AMS_APP_DATA_OVERLAY_APP_STATE_MASK         = 0x10000000,
    AMS_APP_DATA_HDMI_CONNECTION_STATE_MASK     = 0x20000000,
    AMS_APP_DATA_DISK_SPACE_DELETION_MODE_MASK  = 0x40000000,
    AMS_APP_DATA_LNB_SAT_CONFIG_MASK            = 0x80000000,
    /* Once AMS_APP_DATA_XYZ = 0xffffffff is filled;
     * start using CLIENT_AMS_FOR_APP_SUPPORTED_EXT1_DATA_TYPES define
     * with AMS_APP_DATA_EXT1_XYZ = 0x00000001 enum
     */
    AMS_APP_DATA_EXT1_LIVE_TUNE_INFO_MASK       = 0x00000001,
    AMS_APP_DATA_EXT1_NETWORK_RESET_MASK        = 0x00000002,
    AMS_APP_DATA_EXT1_PARENTAL_PIN_MASK         = 0x00000004,
    AMS_APP_DATA_EXT1_CLEAR_NVRAM_MASK          = 0x00000008,
    AMS_APP_DATA_EXT1_CHANNEL_LOCK_MASK         = 0x00000010,
    AMS_APP_DATA_EXT1_SEARCH_MASK               = 0x00000020,
    AMS_APP_DATA_EXT1_SATELLITE_SETTINGS_MASK   = 0x00000040,
    AMS_APP_DATA_EXT1_BOOTUP_MASK               = 0x00000080
}AMS_APP_DATA_TYPE_MASK;

typedef enum _AMS_COMPONENT_ID
{
    AMS_COMPONENT_NONE          = 0,
    AMS_COMPONENT_EPG           = 1,
    AMS_COMPONENT_INTERACTIVE   = 2,
    AMS_COMPONENT_MAX           = 0xFF
}AMS_COMPONENT_ID;

typedef enum _AMS_DATA_TYPE
{
    AMS_DATA_TYPE_NONE                       = 0,
    AMS_DATA_TYPE_SCREEN_MENU_DISPLAY        = 1,
    AMS_DATA_TYPE_BMAIL                      = 2,
    AMS_DATA_TYPE_REMINDER_SETTING           = 3,
    AMS_DATA_TYPE_RECORD_SETTING             = 4,
    AMS_DATA_TYPE_HD_SETTING                 = 5,
    AMS_DATA_TYPE_LANGUAGE_SETTING           = 6,
    AMS_DATA_TYPE_NOTIFICATION_SETTING       = 7,
    AMS_DATA_TYPE_CHANNEL_LIST_CHANGE        = 8,
    AMS_DATA_TYPE_CHANNEL_LIST               = 9,
    AMS_DATA_TYPE_PLANNER_ACCESS             = 10,
    AMS_DATA_TYPE_PICTURE_SETTING            = 11,
    AMS_DATA_TYPE_SOUND_SETTING              = 12,
    AMS_DATA_TYPE_PARENTAL_RATING            = 13,
    AMS_DATA_TYPE_VOD_DOWNLOAD               = 14,
    AMS_DATA_TYPE_REPG_DATA                  = 15,
    AMS_DATA_TYPE_VOD_PURCHASE               = 16,
    AMS_DATA_TYPE_VOD_BOOKING                = 17,
    AMS_DATA_TYPE_NUMBER_OF_TUNER_SETTING    = 18,
    AMS_DATA_TYPE_WIFI_ACTION                = 19,
    AMS_DATA_TYPE_LNB_SETTING                = 20,
    AMS_DATA_TYPE_ISU_UPGRADE_INVITE         = 21,
    AMS_DATA_TYPE_SATCR_UB_INFO              = 22,
    AMS_DATA_TYPE_SUBTITLE_SETTING           = 23,
    AMS_DATA_TYPE_KEY_PRESS                  = 24,
    AMS_DATA_TYPE_NETWORK_PREFERENCE         = 25,
    AMS_DATA_TYPE_TUNING_INITIATION          = 26,
    AMS_DATA_TYPE_SPEED_TEST                 = 27,
    AMS_DATA_TYPE_OVERLAY_APP_STATE          = 28,
    AMS_DATA_TYPE_HDMI_CONNECTION_STATUS     = 29,
    AMS_DATA_TYPE_DISK_SPACE_DELETION_MODE   = 30,
    AMS_DATA_TYPE_LNB_SAT_CONFIG_SETTING     = 31,
    AMS_DATA_TYPE_LIVE_TUNE_INFO             = 32,
    AMS_DATA_TYPE_NETWORK_RESET              = 33,
    AMS_DATA_TYPE_PARENTAL_PIN               = 34,
    AMS_DATA_TYPE_CLEAR_NVRAM                = 35,
    AMS_DATA_TYPE_CHANNEL_LOCK               = 36,
    AMS_DATA_TYPE_SEARCH                     = 37,
    AMS_DATA_TYPE_SATELLITE_SETTINGS_DATA    = 38,
    AMS_DATA_TYPE_BOOTUP_DATA                = 39,
    AMS_DATA_TYPE_EPG_AD_DISPLAY             = 100,  /*Giving different value for ads to make space for other EPG logging req in future as per Architect comment*/
    AMS_DATA_TYPE_MAX                        = 0xFF
}AMS_DATA_TYPE;

typedef enum _AMS_LIST_TYPE
{
    AMS_LIST_TYPE_NONE          = 0,
    AMS_LIST_TYPE_FAVOURITE     = 1,
    AMS_LIST_TYPE_MAX           = 0xFF
}AMS_LIST_TYPE;

typedef enum _AMS_ACTION_ID
{
    AMS_ACTION_ID_NONE          = 0,
    AMS_ACTION_ID_ADDED         = 1,
    AMS_ACTION_ID_DELETED       = 2,
    AMS_ACTION_ID_SHOWED        = 3,
    AMS_ACTION_ID_HIDDEN        = 4,
    AMS_ACTION_ID_OPENED        = 5,
    AMS_ACTION_ID_CLOSED        = 6,
    AMS_ACTION_ID_CHANGED       = 7,
    AMS_ACTION_ID_LISTED        = 8,
    AMS_ACTION_ID_VIEWED        = 9,
    AMS_ACTION_ID_RECEIVED      = 10,
    AMS_ACTION_ID_READ          = 11,
    AMS_ACTION_ID_MAX           = 0xFF
}AMS_ACTION_ID;

typedef enum _AMS_LANGUAGE_SETTING_TYPE
{
    AMS_LANGUAGE_SETTING_NONE               = 0,
    AMS_LANGUAGE_SETTING_EPG                = 1,
    AMS_LANGUAGE_SETTING_AUDIO              = 2,
    AMS_LANGUAGE_SETTING_SUBTITLE           = 3,
    AMS_LANGUAGE_SETTING_AUDIO_OVERRIDE     = 4,
    AMS_LANGUAGE_SETTING_SUBTITLE_OVERRIDE  = 5,
    AMS_LANGUAGE_SETTING_MENU               = 6,
    AMS_LANGUAGE_SETTING_AUDIO_PREF2        = 7,
    AMS_LANGUAGE_SETTING_SUBTITLE_PREF2     = 8,
    AMS_LANGUAGE_SETTING_MAX                = 0xFF
}AMS_LANGUAGE_SETTING_TYPE;

typedef enum _AMS_NOTIFICATION_SETTING_TYPE
{
    AMS_NOTIFICATION_SETTING_NONE                       = 0,
    AMS_NOTIFICATION_SETTING_BANNER_DURATION            = 1,
    AMS_NOTIFICATION_SETTING_REMINDER_AUTO_TUNE         = 2,
    AMS_NOTIFICATION_SETTING_REMINDER_NOTIFICATION_TIME = 3,
    AMS_NOTIFICATION_SETTING_MAX                        = 0xFF
}AMS_NOTIFICATION_SETTING_TYPE;

typedef enum _AMS_EVENT_BOOKING_TYPE
{
    AMS_EVENT_BOOKING_TYPE_RECORD   = 0,
    AMS_EVENT_BOOKING_TYPE_SERIES   = 1,
    AMS_EVENT_BOOKING_TYPE_LAST     = 0xFF
}AMS_EVENT_BOOKING_TYPE;

typedef union _AMS_SETTING_DATA
{
    UBYTE value;
    ISO639 lang;
}AMS_SETTING_DATA;

typedef enum _AMS_SOUND_SETTING_TYPE
{
    MUTE                    = 0,
    VOLUME                  = 1,
    AUDIO_DELAY             = 2,
    DEFAULT_VOLUME          = 3,
    AUDIO_MODE              = 4,
    PREF_AUDIO_FOR_SPDIF    = 5,
    PREF_AUDIO_FOR_HDMI     = 6,
    SOUND_SETTING_NONE      = 0xFF
}AMS_SOUND_SETTING_TYPE;

typedef enum _AMS_PICTURE_SETTING
{
    TV_TYPE                 = 0,
    DISP_FORMAT             = 1,
    ASPECT_RATIO            = 2,
    PICTURE_SETTING_NONE    = 0xFF
}AMS_PICTURE_SETTING;

typedef enum _AMS_CHANNEL_LOCK_SETTING_TYPE
{
    CHANNEL_LOCK            = 1,
    GENRE_LOCK              = 2,
    TIME_LOCK               = 3,
    MASTER_LOCK             = 4
}AMS_CHANNEL_LOCK_SETTING_TYPE;

typedef enum
{
    AMS_VOD_DOWNLOAD_STATUS_STARTED,
    AMS_VOD_DOWNLOAD_STATUS_STOPPED,
    AMS_VOD_DOWNLOAD_STATUS_COMPLETED
}AMS_VOD_DOWNLOAD_STATUS;

typedef enum
{
    AMS_VOD_DOWNLOAD_COMPLETION_STATUS_INVALID,
    AMS_VOD_DOWNLOAD_COMPLETION_STATUS_SUCCESS,
    AMS_VOD_DOWNLOAD_COMPLETION_STATUS_FAILURE
}AMS_VOD_DOWNLOAD_COMPLETION_STATUS;

typedef enum
{
    AMS_VOD_DOWNLOAD_STOP_REASON_INVALID,
    AMS_VOD_DOWNLOAD_STOP_REASON_USER_STOPPED,
    AMS_VOD_DOWNLOAD_STOP_REASON_SYSTEM_STOPPED
}AMS_VOD_DOWNLOAD_STOP_REASON;

typedef enum
{
    AMS_HOT_PLUG_DISCONNECTED,
    AMS_HOT_PLUG_CONNECTED
}AMS_HDMI_CONNECTION_STATUS;

typedef struct _AMS_LOG_INFO
{
    UBYTE component_id;
    UBYTE data_type;
    UBYTE action_id;
}AMS_LOG_INFO;

typedef struct _AMS_EPG_DATA
{
    UBYTE length;
    UBYTE private_data[AMS_MAX_COMPONENT_PRIVATE_DATA_SIZE - 1];
}AMS_EPG_DATA;

typedef struct _AMS_FAV_LIST_DATA
{
    UBYTE user_id;
    USHORT ch_num;
}AMS_FAV_LIST_DATA;

typedef struct _AMS_LIST_DATA
{
    UBYTE type;
    union
    {
        AMS_FAV_LIST_DATA fav;
    }list_data;
}AMS_LIST_DATA;

typedef struct _AMS_SETTING_DATA_CHANGE
{
    UBYTE               setting_type;
    void*               extra_data;   /* If some extra data need to be logged along with old and new.
                                         For Eg user Id in parental rating or user id in favourite.*/
    AMS_SETTING_DATA    old_data;
    AMS_SETTING_DATA    new_data;
}AMS_SETTING_DATA_CHANGE;

typedef struct _AMS_MASTER_LOCK_DATA_CHANGE
{
    UBYTE old_value;
    UBYTE new_value;
}AMS_MASTER_LOCK_DATA_CHANGE;

typedef struct _AMS_TIME_LOCK_DATA_CHANGE
{
    ULONG old_start_time;
    ULONG old_end_time;
    ULONG new_start_time;
    ULONG new_end_time;
    UBYTE old_repeat_days;
    UBYTE old_recurrence_mode;
    UBYTE new_repeat_days;
    UBYTE new_recurrence_mode;
}AMS_TIME_LOCK_DATA_CHANGE;

typedef struct _AMS_CHANNEL_LOCK_SETTING_DATA
{
    AMS_CHANNEL_LOCK_SETTING_TYPE channel_lock_type;
    UBYTE genre_list_size;
    UBYTE num_blocked_channels;
    union
    {
        UBYTE genre_list[EPGE_NV_MAX_BLOCKED_SERVICE_CATEGORIES];
        USHORT blocked_channels[EPGE_NV_MAX_BLOCKED_SERVICES];
        AMS_TIME_LOCK_DATA_CHANGE time_lock_info;
        AMS_MASTER_LOCK_DATA_CHANGE master_lock_info;
    }setting;
}AMS_CHANNEL_LOCK_SETTING_DATA;

typedef struct _AMS_DISEQC_NETWORK_DATA
{
    USHORT network_id[EPGE_NV_MAX_NETWORK_INFO];
}AMS_DISEQC_NETWORK_DATA;

typedef struct _AMS_SATELLITE_SETTINGS_DATA
{
    USHORT satellite_type;
    USHORT max_port;
    UBYTE lnb_mode[EPGE_NV_MAX_PORT];
    UBYTE network_list_length[EPGE_NV_MAX_PORT];
    union
    {
        USHORT satcr_network_list[EPGE_NV_MAX_PORT];
        AMS_DISEQC_NETWORK_DATA diseqc_network_list[EPGE_NV_MAX_PORT];
    }network_list;
}AMS_SATELLITE_SETTINGS_DATA;

typedef enum
{
    AMS_REBOOT_REASON_REGULAR,         /* Regular reboot case*/
    AMS_REBOOT_REASON_AUTOMATIC        /* Periodic reboot case*/
}AMS_REBOOT_REASON;

typedef struct _AMS_BOOTUP_DATA
{
    AMS_REBOOT_REASON  reboot_reason;
}AMS_BOOTUP_DATA;

typedef struct _AMS_BOOKING_DATA
{
    ULONG   prog_id;
    USHORT  channel_no;
    UBYTE   booking_type;
}AMS_BOOKING_DATA;

typedef struct _AMS_VOD_DATA
{
    ULONG xtv_program_id;           /* Xcatalog program ID */
    AMS_VOD_DOWNLOAD_STATUS download_status;                /* VOD download status */
    AMS_VOD_DOWNLOAD_COMPLETION_STATUS completion_status;   /* VOD download completion status */
    AMS_VOD_DOWNLOAD_STOP_REASON stop_reason;               /* VOD download stop reason */
}AMS_VOD_DATA;

typedef enum
{
    AMS_VOD_PURCHASE_STATUS_SUCCESS,
    AMS_VOD_PURCHASE_STATUS_FAILED
}AMS_VOD_PURCHASE_STATUS;

typedef struct _AMS_VOD_PURCHASE_DATA
{
    ULONG offer_id;                             /* Offer Id */
    AMS_VOD_PURCHASE_STATUS purchase_status;    /* Purchase status */
}AMS_VOD_PURCHASE_DATA;

typedef struct _AMS_VOD_BOOK_DATA
{
    ULONG xtv_program_id;           /* Xcatalog program ID */
    ULONG classification_id;        /* Classification ID for the asset */
    ULONG offer_id;                 /* Offer ID for the asset */
}AMS_VOD_BOOK_DATA;

typedef struct AMS_NUM_TUNERS_DATA
{
    UBYTE    old_num_of_tuners;
    UBYTE    new_num_of_tuners;
}AMS_NUM_TUNERS_DATA;

typedef enum
{
    AMS_WIFI_ACTION_DEVICE_ATTACHED = 0,
    AMS_WIFI_ACTION_DEVICE_DETACHED = 1,
    AMS_WIFI_ACTION_AP_CONNECT_ESTABLISHED = 2,
    AMS_WIFI_ACTION_AP_CONNECT_DROPPED = 3
}AMS_WIFI_ACTION_TYPE;

typedef struct AMS_WIFI_ACTION_DATA
{
    AMS_WIFI_ACTION_TYPE  wifi_action_type;
}AMS_WIFI_ACTION_DATA;

typedef struct AMS_LNB_SETTING_DATA
{
    UBYTE    old_lnb_type;
    UBYTE    new_lnb_type;
}AMS_LNB_SETTING_DATA;

typedef struct AMS_BMAIL_DATA
{
    USHORT      bmail_id;
    UBYTE       bmail_type;
    UBYTE       destination_1;
    UBYTE       destination_2;
}AMS_BMAIL_DATA;

typedef struct AMS_HDMI_CONNECTION_DATA
{
    AMS_HDMI_CONNECTION_STATUS ams_hdmi_hot_plug_connection_status;
}AMS_HDMI_CONNECTION_DATA;

typedef struct _AMS_SATELLITE_LNB_DATA
{
    USHORT      curr_orbital_position;
    UBYTE       curr_west_east_flag;
    UBYTE       curr_diseqc_mode;
    USHORT      prev_orbital_position;
    UBYTE       prev_west_east_flag;
    UBYTE       prev_diseqc_mode;
} AMS_SATELLITE_LNB_DATA;

/*Structure to be used for tuning logging*/

typedef struct _AMS_SATELLITE_TUNING_INFO
{
    ULONG       frequency;
    ULONG       symbol_rate;
    USHORT      orbital_position;
    UBYTE       west_east_flag;
    UBYTE       modulation;
    UBYTE       FEC_inner;
    UBYTE       polarisation;
} AMS_SATELLITE_TUNING_INFO;

typedef struct _AMS_LIVE_TUNE_DATA
{
    SERVICE_REF svc_ref;
    UBYTE       fe_type_tag;
    union
    {
        AMS_SATELLITE_TUNING_INFO satellite;
    }delivery_system;
} AMS_LIVE_TUNE_DATA;

typedef struct _AMS_NETWORK_RESET_
{
    UBYTE interface_number;
    UBYTE status;
}AMS_NETWORK_RESET;

typedef enum _AMS_NETWORK_RESET_STATUS
{
    AMS_NETWORK_RESET_STATUS_SUCCESS = 0,
    AMS_NETWORK_RESET_STATUS_LNB_POWER_OFF_FAILED,
    AMS_NETWORK_RESET_STATUS_LNB_POWER_ON_FAILED,
    AMS_NETWORK_RESET_STATUS_NW_INT_RESET_FAILED
}AMS_NETWORK_RESET_STATUS;

typedef struct _AMS_DATA_BUCKET
{
    AMS_LOG_INFO ams_log_info;
    union
    {
        AMS_EPG_DATA                epg_data;
        AMS_SETTING_DATA_CHANGE     setting_data_change;
        AMS_BOOKING_DATA            booking;
        AMS_LIST_DATA               list;
        AMS_VOD_DATA                vod_data;
        AMS_VOD_PURCHASE_DATA       vod_purchase_data;
        AMS_VOD_BOOK_DATA           vod_booking_data;
        AMS_NUM_TUNERS_DATA         num_tuners_data;
        AMS_WIFI_ACTION_DATA        wifi_action_data;
        AMS_LNB_SETTING_DATA        lnb_setting;
        AMS_BMAIL_DATA              bmail_data;
        AMS_HDMI_CONNECTION_DATA    hdmi_connection_data;
        AMS_SATELLITE_LNB_DATA      satellite_lnb_data;
        AMS_LIVE_TUNE_DATA          live_tune_data;
        AMS_NETWORK_RESET           network_reset;
        AMS_CHANNEL_LOCK_SETTING_DATA  channel_lock;
        AMS_SATELLITE_SETTINGS_DATA  satellite_settings_data;
        AMS_BOOTUP_DATA             bootup_data;
    }data_set;
}AMS_DATA_BUCKET;


/******************************************************************************
 * Function Name : ENGAPIAMSImmediateCallBack
 * Description   : This function call immediate call back for AMS.
 *
 * Parameters    : void
 * Returns       : STATUS
 *                   OK - success, ERROR - otherwise
 *****************************************************************************/
STATUS ENGAPIAMSImmediateCallBack(void);

/******************************************************************************
 * Function Name : ENGAPIAMSDataMakePayloadAndLog
 * Description   : This function makes the payload and logs with AMS Engine.
 *
 * Parameters    : _in_ AMS_DATA_BUCKET*
 *                          This structure holds all the required data to
 *                          construct the payload.
 * Returns       : STATUS
 *                   OK - success, ERROR - otherwise
 *****************************************************************************/
STATUS ENGAPIAMSDataMakePayloadAndLog(_in_ AMS_DATA_BUCKET* ams_data);

/******************************************************************************
* Function Name : AMSDATA_MakePayloadAndLog
* Description   : This function pakes the payload and logs the payload with
*                 AMS Engine.
*
* Parameters    : _in_ AMS_DATA_BUCKET*
*                           This structure holds all the required data required
*                           construct the payload.
*
* Returns       : STATUS
*                   OK - success, ERROR - otherwise
******************************************************************************/
STATUS AMSDATA_MakePayloadAndLog(_in_ AMS_DATA_BUCKET* data);

/******************************************************************************
* Function Name : AMSDATA_Init
* Description   : Function does the initial logging required at the bootup.
*
* Parameters    : void
* Returns       : void
******************************************************************************/
void AMSDATA_Init(void);
/******************************************************************************
* Function Name : AMSDATA_LogFavouriteListOnBoot
* Description   : This function logs favourite list of all user IDs on bootup.
*
* Parameters    : void
* Returns       : void
******************************************************************************/
void AMSDATA_LogFavouriteListOnBoot(void);
/******************************************************************************
* Function Name : AMSDATA_PostLiveTuneData
* Description   : This function logs satellite info for every service tune.
*
* Parameters    : _in_ SERVICE_REF *ams_srv_ref - Pointer to service reference structure
*				_in_ DELIVERY_DESC *ams_del_desc - Pointer to delivery descriptor structure
* Returns       : void
******************************************************************************/
void AMSDATA_PostLiveTuneData(_in_ SERVICE_REF *ams_srv_ref,_in_ DELIVERY_DESC *ams_del_desc);
/******************************************************************************
* Function Name : AMSDATA_LogSatelliteSettingsData
* Description   : This function logs satellite settings data
*
* Parameters    : _in_ ULONG *time_interval - Pointer to timer interval
* Returns       : STATUS
*                   OK - success, ERROR - otherwise
******************************************************************************/
STATUS AMSDATA_LogSatelliteSettingsData(_in_ ULONG *time_interval);

/******************************************************************************
* Function Name : AMSDATA_PostBootUpData
* Description   : This function post boot up data for reboot reason on bootup
*
* Parameters    : _in_ UBYTE reboot_reason_value - reboot reason value
* Returns       : STATUS
*                   OK - success, ERROR - otherwise
******************************************************************************/
STATUS AMSDATA_PostBootUpData(_in_ AMS_BOOTUP_DATA *bootup_data);

#endif /* FEATURE_AMS */

