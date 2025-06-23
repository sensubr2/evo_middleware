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
*  Task/Module Name    :  System utilities                                    *
*  File Name           :  System.h                                            *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with System                       *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.7  $$Author:   adityaa  $$Date:   Jun 19 2007 18:43:04  $ *
*                                                                             *
******************************************************************************/

#ifndef _SYSTEM_H_
#define _SYSTEM_H_

#include "apisvm.h"

/*********************External Functions exposed*****************************/
#ifdef FEATURE_HDSUPPORT
#define     LISTENR_TYPE_HDMI                   0x00000000
#define     LISTENR_TYPE_HDCP                   0x00000001
#define     LISTENR_TYPE_OUTPUT_RESOLUTION      0x00000002
/* whenever a new lisener type is added, this value must be incremented*/
#define     MAX_LISTENERS                       (3)
#define     HDMI_HDR_VIDEO_NOT_SUPPORTED        0x00000004
#define     HDMI_DVI_VIDEO_MODES_READY          0x00000003
#define     HDMI_DVI_HOTPLUG_CONNECTED          0x00000002
#define     HDMI_DVI_HOTPLUG_DISCONNECTED       0x00000001
#endif /* FEATURE_HDSUPPORT */

/*device types*/
#define DEVICE_TYPE_UNDEFINED                   (-1)
#define DEVICE_TYPE_TUNER                       (0)
#define DEVICE_TYPE_LNB                         (1)
#define DEVICE_TYPE_PHONE                       (2)
#define DEVICE_TYPE_STB                         (3)
#define DEVICE_TYPE_HDD                         (4)

/*Device status modes*/
#define DEVICE_STATUS_MODE_UNDEFINED            (0)
#define DEVICE_STATUS_MODE_POWER_STATE          (1)
#define DEVICE_STATUS_MODE_THERMAL_STATE        (2)
#define DEVICE_STATUS_MODE_FAILED_STATE         (3)
#define DEVICE_STATUS_MODE_HDD_UNAVAILABLE      (4)

#define DEVICEINFO_DISK_STATE_FAILED            (5)

/* LNB Device state's*/
#define DEVICE_LNB_STATE_NORMAL                 (0)
#define DEVICE_LNB_STATE_OVERCURRENT            (1)

/* Disk failure reasons */
#define DISK_FAIL_REASON_UNKNOWN (0xffff)
#define DISK_FAIL_REASON_NONE (0)
#define DISK_FAIL_REASON_OPERATION_FAILURE            (1)
#define DISK_FAIL_REASON_WRONG_FUNCTION_ARGUMENT (2)
#define DISK_FAIL_REASON_WRONG_DRIVE_OR_INVALID_DISK (3)
#define DISK_FAIL_REASON_BAD_DIRECTORY_STRUCTURE (4)
#define DISK_FAIL_REASON_HARDWARE (5)
#define DISK_FAIL_REASON_PARTITION_TABLE (6)

#define DEVICEINFO_DEVICE_UNDEF                 (0)    /*Device id is undefined*/
#define DEVICEINFO_DEVICE_ALL                   (1)    /*Device id is All*/
#define DEVICEINFO_DEVICE_DISK1                 (2)    /*Device id is HDD 1*/

#define TRANSIENT_DISPLAY_FORMAT_HD             (0x01)
#define TRANSIENT_DISPLAY_FORMAT_SD             (0x02)
#define ENG_PROXY_SERVER_DOMAIN_STRING_MAXSIZE  (255)

#define ENG_HOUSEHOLD_ID_MAXSIZE                (64)

#define ENG_MAX_NVRAM_AREA_TYPE (16)

#define DOMAIN_ID_PREFIX "##DomainID##"

#define ENG_COMMERCIAL_ICON_MAX_URL_LEN             (256)

typedef
    STATUS (*EnhancedStandbyHandler)(UBYTE stand_by_mode,ULONG key_code,
    ULONG time_stamp,UBYTE key_type,UBYTE input_source,BOOLEAN is_released);

/* Callback definition for launch confirmation */
typedef STATUS (*NotifyJava_LaunchConfirmationClbk)(UBYTE* url);

typedef void (*AppMenuConfigStateHandler)(BOOLEAN blocked, int expiry_time);

typedef void (*TMSHdcpStatusHandler)(_in_ ULONG msgnumber, _in_ UBYTE *content_id, _in_ UBYTE *content_type);

/* Used to get minimum or maximum disk capacity to enable PVR functionality*/
typedef enum _STORAGE_DEVICE_CAPACITY
{
    STORAGE_DEVICE_CAPACITY_MINIMUN = 1,
    STORAGE_DEVICE_CAPACITY_MAXIMUM
}STORAGE_DEVICE_CAPACITY;

/* Used to determine the disk functionality */
typedef enum _PVR_FUNCTIONALITY_TYPE
{
    PVR_FUNCTIONALITY_TYPE_WITH_RB = 1,
    PVR_FUNCTIONALITY_TYPE_WITHOUT_RB
}PVR_FUNCTIONALITY_TYPE;

typedef enum _STB_FRIENDLY_NAME_TYPE
{
    STB_FRIENDLY_NAME_TYPE_STB_ID                               = 0x00,
    STB_FRIENDLY_NAME_TYPE_SC_ID                                = 0x01,
    STB_FRIENDLY_NAME_TYPE_STRING_SERIAL_NUM                    = 0x02,
    STB_FRIENDLY_NAME_TYPE_STB_CA_LABEL                         = 0x04,
    STB_FRIENDLY_NAME_TYPE_STB_CA_LABEL_LEADING_DIGITS          = 0x08,
    STB_FRIENDLY_NAME_TYPE_STB_CA_LABEL_TRAILING_DIGITS         = 0x10,
    STB_FRIENDLY_NAME_TYPE_HW_ID_STB_CA_LABEL                   = 0x20,
    STB_FRIENDLY_NAME_TYPE_CA_STB_ID_ONLY_LABEL                 = 0x40,
    STB_FRIENDLY_NAME_TYPE_CA_STB_ID_ONLY_LABEL_LEADING_DIGITS  = 0x80,
    STB_FRIENDLY_NAME_TYPE_CA_STB_ID_ONLY_LABEL_TRAILING_DIGITS = 0x100
}STB_FRIENDLY_NAME_TYPE;

typedef struct _STB_FRIENDLY_NAME_INFO
{
    UBYTE *str;
    STB_FRIENDLY_NAME_TYPE friendly_name_type;
}STB_FRIENDLY_NAME_INFO;

typedef enum _WIFI_AP_FRIENDLY_NAME_TYPE
{
    WIFI_AP_FRIENDLY_NAME_TYPE_STB_ID             = 0x00,
}WIFI_AP_FRIENDLY_NAME_TYPE;

typedef struct _WIFI_AP_FRIENDLY_NAME_INFO
{
    UBYTE *str;
    WIFI_AP_FRIENDLY_NAME_TYPE friendly_name_type;
}WIFI_AP_FRIENDLY_NAME_INFO;

typedef struct _WIFI_INTERFACE_DETAILS
{
    UBYTE *interface_name;
    UBYTE interface_number;
    UBYTE transmission_type;
}WIFI_INTERFACE_DETAILS;



typedef enum _RESET_SETTINGS_MASK
{
    RESET_SETTINGS_NONE = 0x00000000,
    RESET_SETTINGS_FONT = 0x00000001,
    RESET_SETTINGS_ALL  = 0xFFFFFFFF
}RESET_SETTINGS_MASK;

#ifdef FEATURE_CONTEXT_SUPPORT
typedef struct _SECONDARY_VIDEO_OSD_GAP_FILL
{
    SHORT x_axis;
    SHORT y_axis;
    SHORT extra_width;
    SHORT extra_height;
}SECONDARY_VIDEO_OSD_GAP_FILL;
#endif
#ifdef FEATURE_CALLER_ID_SUPPORT
/* caller ID */

typedef struct
{
    ULONG           session_tag;
    NDS_TIME    message_time;
    UBYTE       name[MAX_CALLER_ID_NAME_SIZE];
    UBYTE       number[TELEPHONE_NUMBER_SIZE];  /* As we are getting two numbers in a byte from CORE,and we need unpack and store the data */
    UBYTE       flags;
} SYSTEM_CALLER_ID_DETAILS;

typedef struct
{
    MODEM_LINE_STATE line_status;
    ULONG                 session_tag;
} SYSTEM_MODEM_LINE_STATUS_CHANGE;
#endif /* FEATURE_CALLER_ID_SUPPORT */

#define DWLD_LINKAGE_TYPE       (0x81)
#define LINK_DATA_SIZE          (19) /* manufacturer_id + version_id + transaction_id + start_time */
#define LINK_DESC_DATA_MAX_SIZE (255)

typedef struct
    _ITVURL_PAYLOAD
    {
        UBYTE* url;
        USHORT url_length;
        UBYTE engine_type;
    }ITVURL_PAYLOAD;

/* This is a mapper for the JNI_CLIENT_PROFILE structure */
typedef struct
    _CLIENT_PROFILE
    {
        USHORT    invalid_channel_no;
        USHORT    max_blocked_services;
        USHORT    max_fav_services;
        USHORT    max_other_nw_stored_service;
        USHORT    max_other_nw_scanned_service;
        BOOLEAN   is_increase_subgenre_range;
        USHORT    min_device_capacity;
        USHORT    max_num_user_tuners;
        BOOLEAN   is_hdd_degraded_mode_supported;
        UBYTE     max_parental_rating;
        BOOLEAN   white_list_update_enabled;
        BOOLEAN   nearest_dca_search_enabled;
        BOOLEAN   non_certified_device_allowed_for_pvr;
        USHORT    max_num_users;
        USHORT    epg_srv_list_count;
        UBYTE     max_num_password_retries;
        USHORT    front_panel_type;
        USHORT    appstore_time_out;
        USHORT    max_suppressed_services;
        USHORT    max_profile_services[EPGE_NV_MAX_NUM_USERS];
#ifdef FEATURE_SKIPPED_SERVICE
        USHORT    max_skipped_services[EPGE_NV_MAX_NUM_USERS];
#endif /* FEATURE_SKIPPED_SERVICE */
        UBYTE       lnb_mode;
        USHORT      max_satcr_devices_supported;
        ULONG      frontend_types[MAX_NUM_OF_FRONTEND_TYPES_SUPPORTED];
        USHORT    num_frontend_types;
        TERRESTRIAL_SCAN_PREFERENCE  ter_network_preference;
        USHORT      max_wishlist_size;
        USHORT    max_biss_word_length;
        USHORT    max_user_editable_biss_entries;
        USHORT    restart_latency;
        USHORT    super_lnb_enabled;
    } CLIENT_PROFILE;

#ifdef FEATURE_XTV_TWO_STEP_INIT
/* Structure for system state payload */
typedef struct
    _PL_STATE_CHANGE
    {
        XINIT_STATE state;
        ULONG user_data;
    }PL_STATE_CHANGE;

/* Structure for system entering state payload */
typedef struct
    _PL_SYSTEM_ENTERING_STATE
    {
        XINIT_MODE_BITMASK  entering_state;
        ULONG user_data;
    }PL_SYSTEM_ENTERING_STATE;

 #endif /* FEATURE_XTV_TWO_STEP_INIT */


/* Structure for ENGINE system state */
typedef enum
    _ENGINE_SYSTEM_STATE
    {
        ENGINE_SYSTEM_STATE_NONE        = 0,
        ENGINE_SYSTEM_STATE_LIVE        = 1,
        ENGINE_SYSTEM_STATE_PVR         = 2
    } ENGINE_SYSTEM_STATE;

typedef enum
    _ENGINE_DISK_PVRMODE
    {
        ENGINE_DISK_PVRMODE_NONE= 0,
        ENGINE_DISK_PVRMODE_LIVE= 1,
        ENGINE_DISK_PVRMODE_PVR = 2,
        ENGINE_DISK_PVRMODE_PDL = 3  /* PDL mode without RB enabled */
    } ENGINE_DISK_PVRMODE;

#ifdef FEATURE_TELETEXT_MAGAZINE_DECODER
/* This is teletext magazine status list */
typedef enum _TTXT_MAGAZINE_STATUS
{
    TTEXT_MAGAZINE_STARTED = 0,
    TTEXT_MAGAZINE_STOPPED = 1
}TTXT_MAGAZINE_STATUS;
#endif
/*This holds the proxy server info.*/
typedef struct _ENG_PROXY_SETTING
{

    UBYTE server_domain[ENG_PROXY_SERVER_DOMAIN_STRING_MAXSIZE]; /*Proxy server ip*/
    USHORT secure_port;/* secure port */
    USHORT port;/*Normal port*/
}ENG_PROXY_SETTING;

typedef struct
    _PL_SYSTEM_STATUS_NOTIFICATION

    {
        ULONG notification_mask;
    } PL_SYSTEM_STATUS_NOTIFICATION;

typedef enum _FRONTEND_CONFIG_STATUS
{
    FRONTEND_CONFIG_STATUS_NONE,
    STATUS_EXCEEDS_ACTIVE_TUNER_AVAILABILITY  = 22,
    STATUS_EXCEEDS_MAXIMUM_RECORDINGS_SUPPORT = 23,
    STATUS_FRONTEND_CONFIG_FAILED = 24
} FRONTEND_CONFIG_STATUS;

typedef struct
{
    ULONG key_code; /*key code used for triggering clearnvram */
    UBYTE nv_area[ENG_MAX_NVRAM_AREA_TYPE]; /* array holding nvram area types to clear */
    USHORT indicator_led; /* which led to use for indication status */
    USHORT min_led_blink_number; /* how many times led has to blink during clearing minimum*/
    USHORT min_led_blink_duration; /* minimum blink duration in ms for each blink */
    USHORT led_glow_duration; /* how long to glow led after clear operation complete */
} SYSTEM_LONG_KEY_PRESS_NVCLEAR_INFO;

/* Structure for ENGINE system state */
typedef enum
    _ENGINE_SYSTEM_STATUS_MASK
    {
        ENGINE_SYSTEM_STATUS_NONE                           = 0x00000000,
        ENGINE_SYSTEM_STATUS_CA_STATUS                      = 0x00000001,
        ENGINE_SYSTEM_STATUS_SIGNAL_LOCK                    = 0x00000002,
        ENGINE_SYSTEM_STATUS_NIT_TABLE                      = 0x00000004,
        ENGINE_SYSTEM_STATUS_BAT_TABLE                      = 0x00000008,
        ENGINE_SYSTEM_STATUS_STREAM_STATE                   = 0x00000010,
        ENGINE_SYSTEM_STATUS_RECORD                         = 0x00000020,
        ENGINE_SYSTEM_STATUS_HDMI                           = 0x00000040,
        ENGINE_SYSTEM_STATUS_HDCP                           = 0x00000080,
        ENGINE_SYSTEM_STATUS_USER_CONFIRM_DOWNLAOD          = 0x00000100,
        ENGINE_SYSTEM_STATUS_RB_STATUS                      = 0x00000200,
        ENGINE_SYSTEM_STATUS_STREAM_SPEED_CHANGE_STATUS     = 0x00000400,
        ENGINE_SYSTEM_STATUS_SERVICE_LIST                   = 0x00000800,
        ENGINE_SYSTEM_STATUS_WATERMARK_EVENT                = 0x00001000
    } ENGINE_SYSTEM_STATUS_MASK;

typedef enum _DisplayModeType
{
    DISPLAY_MODE_HORIZ_EXPANSION = 0,
    DISPLAY_MODE_PILLARBOX = 1,
    DISPLAY_MODE_VERT_PAN_SCAN = 2,
    DISPLAY_MODE_HORIZ_COMPRESSION = 3,
    DISPLAY_MODE_LETTERBOX = 4,
    DISPLAY_MODE_HORIZ_PAN_SCAN = 5,
    DISPLAY_MODE_PILLAR_BOX = 6,
    DISPLAY_MODE_LETTER_BOX = 7,
    DISPLAY_MODE_CENTER_CUT = 8,
    DISPLAY_MODE_FIT_TO_SCREEN = 9,
    DISPLAY_MODE_LAST_VALUE
}DisplayModeType;

typedef  enum _DisplayFormatType
{

    DISPLAY_FORMAT_PASS_THROUGH = 20,
    DISPLAY_FORMAT_LETTER_BOX = 21,
    DISPLAY_FORMAT_PILLAR_BOX = 22,
    DISPLAY_FORMAT_FIT_TO_SCREEN = 23,
    DISPLAY_FORMAT_CENTER_CUT_12_5_PERCENT = 24,
    DISPLAY_FORMAT_CENTER_CUT_6_25_PERCENT = 25,
    DISPLAY_FORMAT_CENTER_CUT_3_125_PERCENT = 26,
    DISPLAY_FORMAT_CENTER_CUT_14_9_AND_BLACK_BARS = 27
}DisplayFormatType;

typedef enum _ENGINE_HDD_STATE
{
    ENGINE_HDD_STATE_NONE           = 0x00,
    ENGINE_HDD_STATE_OFF            = 0x01,
    ENGINE_HDD_STATE_ON             = 0x02,
    ENGINE_HDD_STATE_REQ_TIMEOUT    = 0x03
}ENGINE_HDD_STATE;

#ifdef FEATURE_STEREOSCOPIC_3D_SUPPORT
typedef enum _OUTPUT_RENDERING_MODE
{
    OUTPUT_RENDERING_MODE_NORMAL_2D_TV   = 0,
    OUTPUT_RENDERING_MODE_3D_TV          = 1
}OUTPUT_RENDERING_MODE;
#endif /* FEATURE_STEREOSCOPIC_3D_SUPPORT */

typedef enum _SYSTEM_CONFIGURATION_TYPE
{
    SYSTEM_CONFIG_TYPE_CDN_URL_SUFFIX = 0,
    SYSTEM_CONFIG_TYPE_MAX
}SYSTEM_CONFIGURATION_TYPE;

/* for checking personal bit from client.h */
typedef struct _SYSTEM_REGIONBIT_PARAM
{
    USHORT region_block_index;
    USHORT region_bit_value;
}SYSTEM_REGIONBIT_PARAM;

typedef struct _LED_CONTROL_CONFIG
{
    FEATURE_ID feature_id;
    BOOLEAN led_mode;       /* Disable - False, Enable - TRUE */
    UBYTE indicator;        /* refer to apisvm.h for the indicator types e.g INDICATOR_MAIL */
    /* FEATURE_ID_WI_FI - WIFI_STATES
     * FEATURE_ID_IP_ETH - MODEM_CONNECTION
     * FEATURE_ID_PASSIVE_STANDBY - OPERATING_MODES
     */
    ULONG feature_state;
}LED_CONTROL_CONFIG;

/* The profile ID's defined here must be in sync with the values defined in the interface Profile.java */
#ifdef FEATURE_PROFILING
typedef enum _SUPPORTED_PROFILES
{
    GRAPHICS_PROFILE  = 1,
    VM_OBJECT_PROFILE = 2,
    MAX_PROFILES_SUPPORTED
}SUPPORTED_PROFILES;
#endif /* FEATURE_PROFILING */

/* Enumeration for region_id sources  used in thumbnail caching*/
typedef enum _REGION_ID_SOURCE
{
    REGION_ID_SOURCE_NONE = 0,
    REGION_ID_SOURCE_BOUQUET_ID = 1,
    REGION_ID_SOURCE_REGION_ID = 2,
    REGION_ID_SOURCE_MAX
} REGION_ID_SOURCE;

typedef struct _CLIENT_NETWORK_INFO_LIST
{
    NETWORK_CONFIG info[EPGE_MAX_NETWORK_INFO_POINTS];
    NETWORK_TYPE_MASK network_mask;
    USHORT size ;
}CLIENT_NETWORK_INFO_LIST;

/* Structure for CNR Information */
typedef struct _CNR_INFO
{
    USHORT cnr_threshold_value;
    USHORT cnr_monitor_timeout_value;
    USHORT cnr_max_value;
    USHORT cnr_min_value;
}CNR_INFO;
typedef struct
{
    SHORT x, y;
    USHORT width, height;
}WindowArea;

/* List of System Settings type which can be notified (in case of change)to Application FrameWork Manager */
typedef enum _SETTINGS_TYPE
{
    HDMI_AUDIO_OUTPUT_PREFERENCE,
    SPDIF_AUDIO_OUTPUT_PREFERENCE,
    VID_RESOLUTION,
    BOX_LANGUAGE,
    VOLUME_LEVEL,
    MUTE_STATUS,
    COUNTRY_CODE_CA,
    HDMI_AUDIO_DELAY,
    SPDIF_AUDIO_DELAY,
    SMARTCARD_NUMBER,
    VIDEO_REFRESH_RATE
}SETTINGS_TYPE;

/* Client config value for app launch criteria */
typedef enum _app_launch_criteria_type
{
    APP_LAUNCH_CRITERIA_TYPE_CARD_AUTHORIZATION     = 0,
    APP_LAUNCH_CRITERIA_TYPE_BUNDLE_COMPATIBILITY   = 1,
    APP_LAUNCH_CRITERIA_TYPE_PROVISION_STATUS       = 2,
    APP_LAUNCH_CRITERIA_TYPE_COMMERCIAL_STATUS      = 3,
    APP_LAUNCH_CRITERIA_TYPE_CA_MSG                 = 4,
    APP_LAUNCH_CRITERIA_TYPE_PARTIAL_DISCONNECT     = 5,
    APP_LAUNCH_CRITERIA_TYPE_SOFTWARE_UPDATE        = 6,
    APP_LAUNCH_CRITERIA_TYPE_SYSTEM_TIME_STATUS     = 7,
    APP_LAUNCH_CRITERIA_TYPE_MAX                    = 8
} APP_LAUNCH_CRITERIA_TYPE;

/* RCU Battery state */
typedef enum _RCU_BATTERY_STATE
{
    RCU_BATTERY_STATE_LOW = 0,      /* 0 */
    RCU_BATTERY_STATE_LOW_SNOOZED,  /* 1 */
    RCU_BATTERY_STATE_FULL          /* 2 */
} RCU_BATTERY_STATE;

/* Key action type supported */
typedef enum _SYSTEM_KEY_ACTION
{
    SYSTEM_ACTION_UNKNOWN,
    SYSTEM_ACTION_REBOOT,
    SYSTEM_ACTION_FACTORY_RESET,
    SYSTEM_ACTION_MAX
} SYSTEM_KEY_ACTION;

/* Key action map for a key. Single key can be mapped for one action or multiple actions */
typedef struct _SYSTEM_KEY_ACTION_CONFIG
{
    ULONG hdi_key;
    ULONG duration_in_sec;          /* Duration in secs to decide long key press */
    UBYTE action_on_single_key;     /* SYSTEM_KEY_ACTION to process if key pressed/released */
    UBYTE action_on_long_key;       /* SYSTEM_KEY_ACTION to process if key pressed and hold for duration specified above*/
    UBYTE action_on_repeat_key;     /* SYSTEM_KEY_ACTION to process of repeat if key pressed and hold */
} SYSTEM_KEY_ACTION_CONFIG;

/* Holds the configured key action list and updates the current key action info */
typedef struct _SYSTEM_KEY_ACTION_INFO_
{
    ULONG                       hdi_key;
    ULONG                       key_pressed_time_in_ticks;
    SYSTEM_KEY_ACTION_CONFIG    *key_action_list;
    USHORT                      num_action;
} SYSTEM_KEY_ACTION_INFO;

/*This structure needs to be in sync with COMMERCIAL_ICON_INFO available in EvoPlatform.h*/
typedef struct _SYSTEM_COMMERCIAL_ICON_INFO_
{
    USHORT   start_x;
    USHORT   start_y;
    SHORT    move_around_position; /* pixels to shift*/
    ULONG    move_around_timer; /* timer duration in seconds */
    UBYTE    icon_file[ENG_COMMERCIAL_ICON_MAX_URL_LEN];
}SYSTEM_COMMERCIAL_ICON_INFO;

typedef STATUS (*SYSTEM_KEY_ACTION_HANDLER)(void);

typedef struct _SYSTEM_KEY_HANDLER_LIST_
{
    SYSTEM_KEY_ACTION           action;     /* Action */
    SYSTEM_KEY_ACTION_HANDLER   handler;    /* Action Handler API */
} SYSTEM_KEY_HANDLER_LIST;

typedef void (*SystemSettingsChangeTMSCallback)(ULONG settings_type, void* payload);
typedef void (*HouseholdIDChangeTMSCallback)(void* payload);
typedef STATUS (*NotifyHandler)(USHORT remaining_time);
typedef STATUS (*RCUBatteryStatusHandler)(BOOLEAN battery_status) ;
typedef STATUS (*StateChangeHandler)(LONG state) ;
typedef STATUS (*CallerIDDetailsNotificationHandler)(void) ;
typedef STATUS (*ModemLineStatusNotificationHandler)(void) ;
typedef STATUS (*DeviceStatusHandler)(_in_ UBYTE device_type,_in_ UBYTE device_id,_in_ UBYTE status_mode,_out_ ULONG current_status) ;
typedef STATUS (*SoftwareDownloadHandler)() ;
typedef STATUS (*TeletextNotificationHandler)(USHORT) ;
typedef STATUS (*TimeUpdateHandler)(USHORT) ;
typedef STATUS (*ItvLoadStartHandler)(UBYTE* url) ;
typedef STATUS (*StandbyNotifyHandler)(UBYTE stand_by_mode) ;
typedef STATUS (*MultiKeyPressHandler)(ULONG keyComb) ;
typedef STATUS (*HDMIEventHandler)(ULONG listener_type, ULONG event) ;
typedef STATUS (*VWSEventStatusHandler)(ULONG vws_id, char *url, char *status);
typedef STATUS (*CommercialIconInfoHandler)(void) ;

STATUS
    ENGAPISystemGetInteractiveBookingLocator(LOCATOR *event_loc);

STATUS
    ENGAPISystemClearLocator(void);

STATUS
    ENGAPISystemSetInteractiveBookinginfo(SERVICE_REF *service_ref, USHORT event_id);

STATUS
    ENGAPISystemCreateBookingLocator(LOCATOR *event_loc);

STATUS
    ENGAPISystemSetSTBOperatingMode(OPERATING_MODES operating_mode);

STATUS
    ENGAPISystemGetSTBOpertingMode(OPERATING_MODES *stbMode);

void
    ENGAPISystemResetSTB(void);

void ENGAPISystemExitItvApp(void);

STATUS
    ENGAPISystemEnableVideoPlane(BOOLEAN state);

STATUS
    ENGAPISystemEnableVideoPlaneWithCore(BOOLEAN state);

STATUS
    ENGAPISystemGetVideoPlaneEnableStatus(BOOLEAN * pvideo_plane_enabled);


STATUS
    ENGAPISystemMoveOutputVideoWindow(USHORT x, USHORT y, USHORT w, USHORT h, USHORT steps);

STATUS
    ENGAPISystemEnableIOVideoWindows(BOOLEAN f_haveInputWindow, BOOLEAN f_haveOutputWindow);

STATUS
    ENGAPISystemEnableIOVideoWindowsWithCore(BOOLEAN haveInputWindow, BOOLEAN haveOutputWindow);

STATUS
    ENGAPISystemSetInputVideoWindow( USHORT x, USHORT y, USHORT w, USHORT h );

STATUS
    ENGAPISystemSetOutputVideoWindow(USHORT x, USHORT y, USHORT w, USHORT h);

STATUS
    ENGAPISystemGetOutputVideoWindow(WindowArea *videoWindow);

STATUS
    ENGAPISystemSendSelfEvent(ULONG event, void *pay_load, USHORT payload_size);

void
    ENGAPISystemRegisterItvLoadStartHandler(ItvLoadStartHandler handler);

void
    ENGAPISystemRegisterStandbyHandler(StandbyNotifyHandler handler);

void
    ENGAPISystemRegisterMultiKeyHandler(_in_ MultiKeyPressHandler handler);

void
    ENGAPISystemRegisterEnhancedStandbyHandler(_in_ EnhancedStandbyHandler handler);

LNB_CONFIG_EX* ENGAPISystemGetDefaultLNBListinfo(USHORT *LnbListSize);

/******************************************************************************
Function      :   ENGAPISystemGetSupportedSATCRDevices
Description  :   Gets the satcr devices that projects support.
Parameters :
BOOLEAN    :   OUT  :   satcr_device_buffer
Returns     :
    OK          on Success
    ERROR       on failure
******************************************************************************/
STATUS
    ENGAPISystemGetSupportedSATCRDevices(_out_ ULONG *satcr_device_buffer);

#ifdef FEATURE_HDSUPPORT
void
    ENGAPISystemRegisterHDMIEventHandler(HDMIEventHandler handler);

void
    ENGAPIHdtvRegisterTMSHdcpStatusHandler(_in_ TMSHdcpStatusHandler handler);

#endif /* FEATURE_HDSUPPORT */

/******************************************************************************
Function      :   ENGAPISystemGetIOVideoWindowsEnableStatus
Description  :   Gets the input and output video window status.
                        (whether the fullscreen mode is enabled)
Parameters :
BOOLEAN    :   OUT  :   input_window_enabled
BOOLEAN    :   OUT  :   output_window_enabled
******************************************************************************/
void ENGAPISystemGetIOVideoWindowsEnableStatus(BOOLEAN *input_window_enabled, BOOLEAN *output_window_enabled);


/******************************************************************************
Function    :   ENGAPISystemSetFrontPanelIndicator

Description :   Sets param frontPanelIndicator as the Front Panel Indicator value

Parameters  :
    UBYTE   :   IN  :   frontPanelIndicator
    BOOLEAN :   IN  :   glowChoice

Returns     :
    OK          on Success
    ERROR       on failure
******************************************************************************/
STATUS
    ENGAPISystemSetFrontPanelIndicator(UBYTE frontPanelIndicatorType,
                                       BOOLEAN onOff);

/*******************************************************************************************
 Function Name : ENGAPICheckPassThroughAudioOutputOnHDMI

 Description   : Returns if PassThrough audio running currently.

 Parameters    : None

  Returns       : TRUE - If Pass through running , FALSE - otherwise

******************************************************************************************/
STATUS ENGAPISystemCheckPassThroughAudioOnHDMI(_out_ BOOLEAN *is_pass_through_audio);

/*******************************************************************************************
 Function Name : ENGAPISystemGetMuteState

 Description   : Gets Audio Mute state

 Parameters    : BOOLEAN *is_mute

  Returns       : OK - successful , ERROR - otherwise

******************************************************************************************/
STATUS ENGAPISystemGetMuteState(_out_ BOOLEAN *is_mute);

/*******************************************************************************************
  Function Name : ENGAPISystemSetMuteState
  Description   : Sets Audio Mute state to TRUE or FALSE and also sets the restore flag.

  Parameters    : BOOLEAN is_mute
                    state    True  - Mute the audio
                           False - Unmute the audio
                    BOOLEAN reset_on_exit
                  state    True  - Restore the mute status on ITV exit.
                           False - Restore is not required.
  Returns       : OK - successful , ERROR - otherwise

******************************************************************************************/
STATUS ENGAPISystemSetMuteState(_in_ BOOLEAN is_mute, _in_ BOOLEAN reset_on_exit);

STATUS
    ENGAPISYSTEMGetITVExitKeyBuffer(ULONG** key_buffer, USHORT* size);

void
    ENGAPISYSTEMClearITVExitKeyBuffer(void);

STATUS
    ENGAPISYSTEMGetITVExitKeyBufferSize(USHORT* size);
STATUS ENGAPISystemClearLocator(void);

/**********************************************************************
Function    :   ENGAPISystemBleep

Description :   Makes the bleep sound

Parameters  :
                None
Returns     :
    OK          on Success
    ERROR       on failure
**********************************************************************/

STATUS
    ENGAPISystemBleep(_in_ UBYTE duration);

/******************************************************************************
Function    :   ENGAPISystemEnableDisplayTeletext

Description :   Enable or disable the Teletext magazine player based on the teletext_on input

Parameters  :   _in_ BOOLEAN teletext_on,

Returns     :   OK on success, Other STATUS value if an error occurred .
******************************************************************************/
STATUS
    ENGAPISYSTEMEnableDisplayTeletext(_in_ BOOLEAN teletext_on);

/******************************************************************************
Function    :   ENGAPISystemSetTeletextTransparencyLevel

Description :   Sets the transparency level for the teletext magazine player.

Parameters  :   _in_ UBYTE transparencyLevel

Returns     :   OK on success, Other STATUS value if an error occurred .
******************************************************************************/
STATUS
    ENGAPISYSTEMSetTeletextTransparencyLevel(_in_ UBYTE transparencyLevel);

/******************************************************************************
Function    :   ENGAPISystemSendTeletextKey

Description :   Sends the key to the teletext magazine player.

Parameters  :   _in_ ULONG keyToSend

Returns     :   OK on success, Other STATUS value if an error occurred .
******************************************************************************/
STATUS
    ENGAPISYSTEMSendTeletextKey(_in_ ULONG keyToSend);

/******************************************************************************
* Function    :   ENGAPISYSTEMSetDigitalMuteStatus
* Description :   Enables/Disables the digital mute
* Parameters  :   _in_ BOOLEAN digital_mute , TRUE to enable. FALSE to disable
* Returns     :   OK on success, Other STATUS value if an error occurred .
******************************************************************************/
STATUS
    ENGAPISYSTEMSetDigitalMuteStatus (_in_ BOOLEAN digital_mute);

/******************************************************************************
* Function    :   ENGAPISYSTEMSetDigitalMuteStatus
* Description :   gets the current status of the digital mute
* Parameters  :   _out_ BOOLEAN* digital_mute , TRUE if enabled. FALSE if disabled
* Returns     :   OK on success, Other STATUS value if an error occurred .
******************************************************************************/
STATUS
    ENGAPISYSTEMGetDigitalMuteStatus (_out_ BOOLEAN *digital_mute);

/******************************************************************************
Function    :   ENGAPISystemSnoozeLowBatteryStatusReminder

Description :   set the notification time from now onwards

Parameters  :   void

Returns     :   OK on success, Other STATUS value if an error occurred .
******************************************************************************/
STATUS ENGAPISystemSnoozeLowBatteryStatusReminder(void);


/******************************************************************************
Function    :   ENGAPISystemGetCurrentRCUBatteryStatus

Description :   get the current RCU battery status

Parameters  :   current_rcu_battery_status -

Returns     :   OK on success, Other STATUS value if an error occurred .
******************************************************************************/
STATUS ENGAPISystemGetCurrentRCUBatteryStatus(_out_ UBYTE *current_rcu_battery_status);

/*************************************************************************/
/* Function:     ENGAPISystemRegisterBatteryStatusHandler                */
/*                                                                       */
/* Description:  Registers the callback methods                          */
/*                                                                       */
/* Returns:      void                                                    */
/*                                                                       */
/* Parameters:   Handler Callback function pointer                       */
/*                                                                       */
/*************************************************************************/
void ENGAPISystemRegisterRCUBatteryStatusHandler(RCUBatteryStatusHandler handler);

/*************************************************************************/
/* Function:     ENGAPISystemDebounceLowBatteryKey                       */
/*                                                                       */
/* Description:  Does the lowbattery functionality                       */
/*                                                                       */
/* Returns:      OK     on success                                       */
/*                                                                       */
/* Parameters:   ULONG *payload                      */
/*                                                                       */
/*************************************************************************/
STATUS ENGAPISystemDebounceLowBatteryKey( ULONG *payload );

/*************************************************************************/
/* Function:     ENGAPISystemGetLowBatteryStatus                       */
/*                                                                       */
/* Description:  Used to retrive the current battery status                       */
/*                                                                       */
/* Returns:      OK     on success                                       */
/*                                                                       */
/* Parameters:   BOOLEAN *is_low_battery                      */
/*                                                                       */
/*************************************************************************/
STATUS ENGAPISystemGetLowBatteryStatus(BOOLEAN *is_low_battery);

/******************************************************************************
Function    :   ENGAPISystemIsITVUrlTriggerPending

Description : Returns the ITV URL trigger penging status

Parameters  :

Returns     :
    TRUE        If ITV Url trigger is pending
    FALSE       If trigger not pending
******************************************************************************/
BOOLEAN  ENGAPISystemIsITVUrlTriggerPending( void );

/******************************************************************************
Function    :   ENGAPISystemIsResetEMMReceived

Description : Returns the Reset pending status

Parameters  :

Returns     :
    TRUE        If Reset EMM was recieved and reset is pending
    FALSE       If Reset EMM was not recieved
******************************************************************************/
BOOLEAN  ENGAPISystemIsResetEMMReceived( void );

/******************************************************************************
 *  Function    : ENGAPISystemSetAppLaunchConfirmationStatus
 *
 *  Description : Function to set the confirmation status for the interactive
 *                application launch
 *
 *  Parameters  : IN : is_confirmed - Is interactive app launchable
 *
 *  Returns     : None
 ****************************************************************************/
void ENGAPISystemSetAppLaunchConfirmationStatus(_in_ BOOLEAN is_confirmed);

/******************************************************************************
 *  Function    : ENGAPISystemSetLaunchConfirmationStatus
 *
 *  Description : Function to register the callback function for native
 *
 *  Parameters  : IN : handler - Callback function for native notification
 *
 *  Returns     : None
 ****************************************************************************/
void ENGAPISystemRegisterLaunchConfirmationHandler(
                        NotifyJava_LaunchConfirmationClbk handler);

/******************************************************************************/
/* Function    :   ENGAPISystemRegisterAppMenuConfigStateHandler              */
/*                                                                            */
/* Description : Funtion to register the call back function for app menu      */
/*              config changes                                                */
/*                                                                            */
/* Parameters  : _in_ handler -  Callback function for native notification    */
/*                                                                            */
/******************************************************************************/
void ENGAPISystemRegisterAppMenuConfigStateHandler(
    _in_ AppMenuConfigStateHandler handler);

/*******************************************************************************************
  Function Name : ENGAPISystemGetFrontEndConfiguration
  Description   : Gets stored NvRAM front end configuration for the front end type passed. Currently configurations
  stored in NvRAM are frontend_type, num_active_tuners & num_recordings.

  num_passive_tuners & max_tuners are default configurations from client.h

  Parameters    :  _in_out_ FRONTEND_CONFIGURATION *front_end_config
  Returns       : STATUS

******************************************************************************************/
STATUS ENGAPISystemGetFrontEndConfiguration( _in_out_ FRONTEND_CONFIGURATION *front_end_config ) ;

/*******************************************************************************************
  Function Name : ENGAPISystemSetFrontEndConfiguration
  Description   : Sets front end configuration for the front end type passed with Core, XTv and NvRAM.
  It also validates the configuration passed and gets the status.

  Failure status of frontend_config_status are :
    >> STATUS_EXCEEDS_ACTIVE_TUNER_AVAILABILITY
    >> STATUS_EXCEEDS_MAXIMUM_RECORDINGS_SUPPORT
    >> STATUS_FRONTEND_CONFIG_FAILED

  Parameters    : _in_ FRONTEND_CONFIGURATION *front_end_config,
               _out_ FRONTEND_CONFIG_STATUS *frontend_config_status
  Returns       : STATUS

******************************************************************************************/
STATUS ENGAPISystemSetFrontEndConfiguration( _in_ FRONTEND_CONFIGURATION *front_end_config,
                                                    _out_ FRONTEND_CONFIG_STATUS *frontend_config_status ) ;

#ifdef FEATURE_XTV_TWO_STEP_INIT

/****************************************************************************/
/*Function    :   ENGAPISystemRegisterStateChangeHandler                            */
/*                                                                                                      */
/*Description : Funtion to register the state change handler                            */
/*                                                                                                      */
/*Parameters  :  _in_ StateChangeHandler handler                             */
/*                                                                           */
/****************************************************************************/
void
    ENGAPISystemRegisterStateChangeHandler(_in_ StateChangeHandler handler);

/****************************************************************************/
/*Function    :   ENGAPISystemRegisterTMSStateChangeHandler                 */
/*                                                                          */
/*Description : Funtion to register the state change handler                */
/*                                                                          */
/*Parameters  :  _in_ StateChangeHandler handler                            */
/*                                                                          */
/****************************************************************************/
void
    ENGAPISystemRegisterTMSStateChangeHandler(_in_ StateChangeHandler handler);

/******************************************************************************/
/*Function    :   ENGAPISystemGetState                                              */
/*                                                                                                          */
/*Description : Funtion to system current state.                                            */
/*                                                                                                          */
/*Parameters  :  _out_  LONG *state                                                             */
/*                                                                                              */
/******************************************************************************/
void
    ENGAPISystemGetState(_out_  LONG *state);

/******************************************************************************/
/*Function    :   ENGAPISystemEnableMode                                   */
/*                                                                            */
/*Description : XTV needs permission from application to start the PVR        */
/*              initialization. This method will give necessary permission to */
/*              XTV to enter into PVR mode                                    */
/**Parameters  :  _in_ true or false --->if true -PVR enabled else degraded mode              */
/* Returns      OK :   When PVR mode is successfully set                      */
/*              ERROR: When unable to set the mode                            */
/******************************************************************************/
STATUS ENGAPISystemEnableMode(_in_ BOOLEAN box_mode);
#endif /* FEATURE_XTV_TWO_STEP_INIT */

/******************************************************************************/
/*Function    :   ENGAPISystemRequestSystemStatus                             */
/*                                                                            */
/*Description : Funtion to request system status according to mask.           */
/*                                                                            */
/*Parameters  : _in_ ULONG Status_mask                                        */
/*                                                                            */
/******************************************************************************/
void
    ENGAPISystemRequestSystemStatus( _in_ ULONG status_mask);

/*************************************************************************/
/* Function:     ENGAPISYSTEMSetTransientDisplayFormat                   */
/*                                                                       */
/* Description:  Sets the display format of display only for the current */
/*               channel, On change these settings will be reset         */
/*                                                                       */
/* Returns:                                                              */
/*                  OK : when Successfully sets the value                */
/*                  ERROR                                                */
/*                                                                       */
/* Parameters:   _in_ UBYTE display_mode                                 */
/*************************************************************************/
STATUS ENGAPISYSTEMSetTransientDisplayFormat(_in_ UBYTE display_mode);

/*************************************************************************/
/* Function:     ENGAPISYSTEMGetTransientDisplayFormat                   */
/*                                                                       */
/* Description:  Gets the transient Display Format for SD                */
/*                                                                       */
/* Returns:                                                              */
/*                  OK                                                   */
/*                  ERROR                                                */
/*                                                                       */
/* Parameters:  _out_ UBYTE* display_mode                                */
/*************************************************************************/
STATUS ENGAPISYSTEMGetTransientDisplayFormat (_out_ UBYTE *display_mode);

#ifdef FEATURE_AUTO_STANDBY
/*************************************************************************/
/* Function:     ENGAPISYSTEMIsCurrentTimeInAutoStandbyOperatingPeriod   */
/*                                                                       */
/* Description:  Checks whether the  current time is in                  */
/*               auto standby inactive period                            */
/*                                                                       */
/* Returns:                                                              */
/*                  OK                                                   */
/*                  ERROR                                                */
/*                                                                       */
/* Parameters:  _out_ BOOLEAN *in_range                                  */
/*************************************************************************/
STATUS ENGAPISYSTEMIsCurrentTimeInAutoStandbyOperatingPeriod(_out_ BOOLEAN *in_range);
#endif

#ifdef FEATURE_CALLER_ID_SUPPORT
/****************************************************************************
 * Function:     ENGAPISystemGetCallerIDDetails
 *
 * Description:  Get CallerID Details
 *
 * Returns:
 *                  OK    -- On Success
 *                  ERROR -- On Failure
 *
 * Parameters:   _in_ SYSTEM_CALLER_ID_DETAILS **caller_id_details
 ****************************************************************************/
STATUS
    ENGAPISystemGetCallerIDDetails(_in_ SYSTEM_CALLER_ID_DETAILS **caller_id_details);

/****************************************************************************
 * Function:     ENGAPISystemGetModemLineStatusInfo
 *
 * Description:  Get Modem Line Status Information
 *
 * Returns:
 *                  OK    -- On Success
 *                  ERROR -- On Failure
 *
 * Parameters: _in_ SYSTEM_MODEM_LINE_STATUS_CHANGE **modem_line_status_info
 ****************************************************************************/
STATUS
    ENGAPISystemGetModemLineStatusInfo(_in_ SYSTEM_MODEM_LINE_STATUS_CHANGE **modem_line_status_info);


void
    ENGAPISystemRegisterCallerIDDetailsNotificationHandler( _in_ CallerIDDetailsNotificationHandler handler);

void
    ENGAPISystemRegisterModemLineStatusNotificationHandler( _in_ ModemLineStatusNotificationHandler handler);
#endif /* FEATURE_CALLER_ID_SUPPORT */


/******************************************************************************
 *  Function    :   SYSTEM_IsITVLaunchAllowed
 *
 *  Description :
 *
 *  Parameters  :   _in_ UBYTE* url - URL for which start notification is
 *                                    received
 *
 *  Returns     :   TURE if the URL is launchable, else FALSE
 ****************************************************************************/
BOOLEAN SYSTEM_IsITVLaunchAllowed(UBYTE* url);

void
    ENGAPISystemRegisterDeviceStatusHandler( _in_ DeviceStatusHandler handler);
STATUS
    SYSTEM_DeviceStatusHandler( _in_ UBYTE device_type, _in_ UBYTE device_id,
                                _in_ UBYTE status_mode, _out_ ULONG current_status);

STATUS
    ENGAPISystemGetDeviceStatus (_in_ UBYTE device_type,
                                _in_ UBYTE device_id,
                                _in_ UBYTE status_mode,
                                _out_ ULONG *current_status);

STATUS ENGAPISystemGetInternalDiskFailureReason (_out_ USHORT *failure_reason);

STATUS
    ENGAPISystemGetDeviceTemperature (_in_ UBYTE device_type,
                                _in_ UBYTE device_id,
                                _out_ ULONG *current_temperature);
STATUS
    ENGAPISystemInitiateSoftwareDownload(USHORT download_type);

/******************************************************************************
 *  Function    :   ENGAPISystemRegisterSoftwareDownloadHandler
 *
 *  Description :
 *
 *  Parameters  :   _in_ SoftwareDownloadHandler handler - JEPG listener handler that needs
 *                  to be notified.
 *
 *  Returns     :   OK on success, Other STATUS value if an error occurred .
 ****************************************************************************/
void
    ENGAPISystemRegisterSoftwareDownloadHandler( _in_ SoftwareDownloadHandler handler);

/******************************************************************************
 *  Function    :   SYSTEM_SoftwareDownloadHandler
 *
 *  Description :
 *
 *  Parameters  :   _in_ ULONG event - event id
 *                  _in_ void* payload - payload of the event
 *
 *  Returns     :   OK on success, Other STATUS value if an error occurred .
 ****************************************************************************/
STATUS
    SYSTEM_SoftwareDownloadHandler(_in_ ULONG event, _in_ void* payload);

/******************************************************************************
 *  Function    :   ENGAPISystemGetSoftwareVersionOnAir
 *
 *  Description :
 *
 *  Parameters  :   _out_ UBYTE *version_string - version string that can
 *                          be downloaded from air.
 *
 *  Returns     :   OK on success, Other STATUS value if an error occurred .
 ****************************************************************************/
STATUS
    ENGAPISystemGetSoftwareVersionOnAir(_out_ UBYTE *version_string);

/******************************************************************************
 *  Function    :   ENGAPISystemGetClientProfileData
 *
 *  Description : Function to get the client specifc data
 *
 *  Parameters  :   _out_ CLIENT_PROFILE *client_profile - Client profile data
 *
 *  Returns     :   OK on success, Other STATUS value if an error occurred .
 ****************************************************************************/
STATUS ENGAPISystemGetClientProfileData(_out_ CLIENT_PROFILE *client_profile);

/******************************************************************************
 *  Function    :   ENGAPISystemGetThirdPartySWInfo
 *
 *  Description : Function to get third party software info
 *
 *  Parameters  :   _in_ ULONG tps_id
 *              _out_ TP_SW_INFO *tp_sw_info
 *
 *  Returns     :   OK on success, Other STATUS value if an error occurred .
 ****************************************************************************/
STATUS  ENGAPISystemGetThirdPartySWInfo(_in_ ULONG tps_id,_out_ THIRD_PARTY_SW_INFO *tp_sw_info);

/******************************************************************************
 *  Function    :   ENGAPISystemInitiateThirdPartySWDownload
 *
 *  Description : Function to initiate third party software download
 *
 *  Parameters  :   _in_ ULONG tps_id
 *              _in_ ULONG current_version
 *
 *  Returns     :   OK on success, Other STATUS value if an error occurred .
 ****************************************************************************/
STATUS ENGAPISystemInitiateThirdPartySWDownload(_in_ ULONG tps_id, _in_ ULONG device_id);

/******************************************************************************
 *  Function    :   ENGAPISystemIsThirdPartySWDownloadRequired
 *
 *  Description : Function to check if Third Party Software Download was required
 *
 *  Parameters  :   _in_ ULONG tps_id
 *              _in_ ULONG current_version
 *
 *  Returns     :       TRUE if download is required,
 *              FALSE if download is not required
 ****************************************************************************/
BOOLEAN ENGAPISystemIsThirdPartySWDownloadRequired(_in_ ULONG tps_id, _in_ ULONG current_version);
/******************************************************************************
 *  Function    :   ENGAPISystemVerifySecondaryPassword
 *
 *  Description : Function to verify the secondary password against used entered
 *                data.
 *
 *  Parameters  :   _in_ USHORT pin_item_id
 *                  _in_ UBYTE *password
 *                  _in_ UBYTE password_len
 *
 *  Returns     :   TRUE if verification is successed,
 *                  FALSE if verification is failed.
 ****************************************************************************/
BOOLEAN ENGAPISystemVerifySecondaryPassword(
    _in_ PIN_CONTROL_ITEM_ID pin_item_id, _in_ UBYTE *password,
    _in_ UBYTE password_len);
/******************************************************************************
 *  Function    :   ENGAPISystemVerifyIsDefaultSecondaryPassword
 *
 *  Description : Function to check whether the stored secondary password is
 *                default password/user modified.
 *
 *  Parameters  :_in_ USHORT pin_item_id
 *
 *  Returns     : TRUE if stored password is client default password,
 *                FALSE if stored password is user entered password.
 ****************************************************************************/
BOOLEAN ENGAPISystemIsDefaultSecondaryPassword(
    _in_ PIN_CONTROL_ITEM_ID pin_item_id);

#ifdef FEATURE_PASSIVE_STANDBY
/******************************************************************************
 *  Function    :   ENGAPISystemGetSTBStartupCause
 *
 *  Description : Function to get the cause of STB startup.
 *
 *  Parameters  :_out_ WAKEUP_CAUSES *cause
 *
 *  Returns     : STATUS- OK if successful, ERROR otherwise
 ****************************************************************************/
STATUS ENGAPISystemGetSTBStartupCause(_out_ WAKEUP_CAUSES *cause);
#endif

#ifdef FEATURE_TELETEXT_MAGAZINE_DECODER
/******************************************************************************
 *  Function    :   ENGAPISystemRegisterTeletextNotificationHandler
 *
 *  Description : Function to register and deregister the ttxt magazine listener.
 *
 *  Parameters  :_in_ TeletextNotificationHandler handler
 *
 *  Returns     : void
 ****************************************************************************/
void ENGAPISystemRegisterTeletextNotificationHandler(_in_ TeletextNotificationHandler handler);
#endif



/******************************************************************************
 *  Function    :   ENGAPISystemGetProxyServer
 *
 *  Description : Function to get proxy server ip...
 *
 *  Parameters  :   _out_ ENG_PROXY_SETTING *proxy_setting - proxy server info
 *
 *  Returns     :   OK on success, ERROR if an error occurred .
 ****************************************************************************/

STATUS ENGAPISystemGetProxyServerSetting(_out_ ENG_PROXY_SETTING *proxy_setting);

/******************************************************************************/
/*  Function        :   ENGAPISystemRegisterPinBlockTimerExpiryHandler        */
/*                                                                            */
/* Description      :   API registers the notification handler to the         */
/*                      Application listener                                  */
/*                                                                            */
/* Parameters       :   _in_ handler - pointer to function which will be      */
/*                      called to notify the listener                         */
/*                       _in_ pin_type - CARD/ADULT                           */
/*  Returns     :   None                                                      */
/******************************************************************************/
void ENGAPISystemRegisterPinBlockTimerExpiryHandler( _in_ PIN_CONTROL_TYPE pin_type,
                            _in_ NotifyHandler handler);

/******************************************************************************/
/* Function:        ENGAPISystemStartPinEntryBlockTimer                       */
/*                                                                            */
/* Description:     Starts the PIN block timer after the user fails to enter  */
/*                    the correct pin within given number of trials           */
/*                                                                            */
/* Returns:         OK    - If the timer was started successfully.            */
/*                  ERROR - Otherwise.                                        */
/*                                                                            */
/*                                                                            */
/* Parameters:      _IN_ time_interval  : time duration after which the       */
/*                                  application receives the notification     */
/*                   _OUT_ pin_type      : differentiates between             */
/*                                                pin type CARD/ADULT         */
/******************************************************************************/
STATUS ENGAPISystemStartPinEntryBlockTimer(_in_ USHORT time_interval, _in_ PIN_CONTROL_TYPE pin_type);

/******************************************************************************
 *  Function    :   ENGAPISystemAPIGetVideoOutputGroups
 *
 *  Description : Function to get the available video output groups
 *
 *  Parameters  :AVAILABLE_VIDEO_OUTPUT_GROUPS * pvideo_output_groups
 *
 *  Returns     : STATUS- OK if successful, ERROR otherwise
 ****************************************************************************/
STATUS ENGAPISystemAPIGetVideoOutputGroups(AVAILABLE_VIDEO_OUTPUT_GROUPS * pvideo_output_groups);


/******************************************************************************
 *  Function    :   ENGAPISystemSetAspectRatioDisplayFormat
 *
 *  Description : Function to set the preferred aspect ratio and display format for the video output group
 *
 *  Parameters  :_in_ UBYTE video_out_group_id
                _in_ UBYTE aspect_ratio
                _in_ DisplayFormatType display_format
 *
 *  Returns     : STATUS- OK if successful, ERROR otherwise
 ****************************************************************************/
STATUS ENGAPISystemSetAspectRatioDisplayFormat(_in_ UBYTE video_out_group_id,_in_ UBYTE aspect_ratio,_in_ DisplayFormatType display_format);

/******************************************************************************
 *  Function    :   ENGAPISystemSetTransientAspectRatioDisplayFormat
 *
 *  Description : Function to set the transient aspect ratio and display format for the video output group
 *
 *  Parameters  :_in_ UBYTE video_out_group_id
                _in_ UBYTE aspect_ratio
                _in_ DisplayFormatType display_format
                _in_ int setting_type
 *
 *  Returns     : STATUS- OK if successful, ERROR otherwise
 ****************************************************************************/
STATUS ENGAPISystemSetTransientAspectRatioDisplayFormat(_in_ UBYTE video_out_group_id, _in_ UBYTE aspect_ratio,
        _in_ DisplayFormatType display_format,_in_ int setting_type);

/******************************************************************************
 *  Function    :   ENGAPISystemGetCurrentAspectRatioDisplayFormat
 *
 *  Description : Function to get the current aspect ratio and display format for the video output group
 *
 *  Parameters  :_in_ UBYTE video_out_group_id
                _out_ UBYTE *aspect_ratio
                _out_ DisplayFormatType *display_format
 *
 *  Returns     : STATUS- OK if successful, ERROR otherwise
 ****************************************************************************/
STATUS ENGAPISystemGetCurrentAspectRatioDisplayFormat(_in_ UBYTE video_out_group_id, _out_ UBYTE *aspect_ratio,
        _out_ DisplayFormatType *display_format);

/******************************************************************************
 *  Function    :   ENGAPISystemStoreAudioMuteStatus
 *
 *  Description : Function to store the current mute status
 *
 *  Parameters  :void
 *
 *  Returns     : STATUS- OK if successful, ERROR otherwise
 ****************************************************************************/
STATUS ENGAPISystemStoreAudioMuteStatus(void);


/******************************************************************************
 *  Function    :   ENGAPISystemReStoreAudioMuteStatus
 *
 *  Description : Function to restore the mute status
 *
 *  Parameters  : void
 *
 *  Returns     : STATUS- OK if successful, ERROR otherwise
 ****************************************************************************/
STATUS ENGAPISystemReStoreAudioMuteStatus(void);

/******************************************************************************
 *  Function    :   ENGAPISystemGetBouquetOffsetForHybrid
 *
 *  Description : Function to get the bouquet offset for hybrid mode
 *
 *  Parameters  : void
 *
 *  Returns     : USHORT, bouquet offset
 ****************************************************************************/
USHORT ENGAPISystemGetBouquetOffsetForHybrid(void);

/******************************************************************************
 *  Function    :   ENGAPISystemSetSystemConfiguration
 *
 *  Description : Function to set the system configurations with the Engine or lower layer.
 *
 *  Parameters  :_in_ config_type : what configuration need to be set.
                 _in_ config_value : This data will be intepreted and set based on the value config_type.
 *
 *  Returns     : STATUS- OK if successful, ERROR otherwise
 ****************************************************************************/
STATUS ENGAPISystemSetSystemConfiguration(_in_ UBYTE config_type, _in_ void *config_value);

/******************************************************************************
 *  Function    :   ENGAPISystemSetSubtitleDisplayState
 *
 *  Description : Function to set the subtitle state of the EPG
 *
 *  Parameters  :_in_ state : Current Subtitle State in EPG
 *
 *  Returns     : STATUS- OK if successful, ERROR otherwise
 ****************************************************************************/
STATUS ENGAPISystemSetSubtitleDisplayState(_in_ BOOLEAN state);

/******************************************************************************
 *  Function    :   ENGAPISystemGetSubtitleDisplayState
 *
 *  Description : Function to get the subtitle state of the EPG
 *
 *  Parameters  :_in_ state : Current Subtitle State in EPG
 *
 *  Returns     : None
 ****************************************************************************/
void ENGAPISystemGetSubtitleDisplayState(_out_ BOOLEAN* state);
/******************************************************************************
 *  Function : ENGAPISystemRegisterTimeUpdateHandler
 *
 *  Description : Function to register time update handler
 *
 *  Parameters : TimeUpdateHandler handler - JEPG listener handler
 *               that needs to be notified.
 *
 *  Returns : void
 ****************************************************************************/
void ENGAPISystemRegisterTimeUpdateHandler(_in_ TimeUpdateHandler handler);

/******************************************************************************
 *  Function : ENGAPISystemIsTimeAvailable
 *
 *  Description : Function to know whether time is available or not for requested
 *                time_type.(When the time_type is GMT_TIME then it checks for TDT
 *                table acquisition, when time_type is LOCAL_TIME then it checks
 *                for TOT table acquisition and when time_type value is set to both
 *                times (GMT_TIME | LOCAL_TIME)then it checks for both TDT & TOD
 *                table acquisition status).
 *
 *  Parameters : _in_ USHORT time_type
 *
 *  Returns : TRUE if time is available else FALSE.
 ****************************************************************************/
BOOLEAN ENGAPISystemIsTimeAvailable(_in_ USHORT time_type);

/******************************************************************************
* Function Name : ENGAPISystemGetClientMaxNumStoredONS
* Description : Method returns max allowed ONS store for input param delivery_type.
*
* Parameters    : _in_ ULONG del_type
*
* Returns       : USHORT max_stored_ons
******************************************************************************/
USHORT ENGAPISystemGetClientMaxNumStoredONS(
    _in_ ULONG delivery_type);

/******************************************************************************
 *  Function : ENGAPISystemCalculateActualVideoOutputWindow
 *
 *  Description :
 *
 *  Parameters : _in_ VIDEO_OUTPUT_TYPE type : whether SD or HD
                        _in_ WINDOW *win, the window
                        _out_ WINDOW *actual_win, the actual value of the window
 *
 *  Returns : OK, if call is succesfull, else ERROR
 ****************************************************************************/
STATUS ENGAPISystemCalculateActualVideoOutputWindow(_in_ VIDEO_OUTPUT_TYPE type,
                        _in_ WINDOW *win, _out_ WINDOW *actual_win);


/******************************************************************************
 *  Function    : SYSTEM_VolumeKeyHandler
 *
 *  Description : Function to handle the volume keys if they are not consumed by
 *                  application
 *
 *  Parameters  :_in_ ULONG event
 *                _in_ void *payload
 *
 *  Returns     : STATUS- OK if successful, ERROR otherwise
 ****************************************************************************/
STATUS SYSTEM_VolumeKeyHandler(_in_ ULONG event, _in_ void *payload);

#ifdef FEATURE_CALLER_ID_SUPPORT
/******************************************************************************
 *  Function    :   SYSTEM_CallerIDHandler
 *
 *  Description :
 *
 *  Parameters  :   _in_ ULONG event - event id
 *                  _in_ void* payload - payload of the event
 *
 *  Returns     :   OK on success, Other STATUS value if an error occurred .
 ****************************************************************************/
STATUS
    SYSTEM_CallerIDHandler(_in_ ULONG event, _in_ void* payload);

/******************************************************************************
 *  Function    :   SYSTEM_MoedmStatusChangeHandler
 *
 *  Description :
 *
 *  Parameters  :   _in_ ULONG event - event id
 *                  _in_ void* payload - payload of the event
 *
 *  Returns     :   OK on success, Other STATUS value if an error occurred .
 ****************************************************************************/
STATUS
    SYSTEM_MoedmStatusChangeHandler(_in_ ULONG event, _in_ void* payload);

#endif /* FEATURE_CALLER_ID_SUPPORT */

/****************Functions Internal To AppEngine ******************************/
#ifdef FEATURE_HDSUPPORT
STATUS
    SYSTEM_HDMIEventHandler(_in_ ULONG event, _in_ void *payload);
STATUS
    SYSTEM_HDMIPropagateEvent(_in_ ULONG event, _in_ void *payload);

#endif /* FEATURE_HDSUPPORT */

STATUS
    SYSTEM_URLTriggerNotification(_in_ UBYTE* url);

STATUS
    SYSTEM_MultiKeyHandler(_in_ ULONG keyComb);

/******************************************************************************
 *  Function    :   SYSTEM_KeyHandler
 *
 *  Description :   Handles Key events.
 *
 *  Parameters  :   _in_ ULONG event - event id
 *              _in_ void* payload - payload of the event
 *
 *  Returns     :   OK on success, Other STATUS value if an error occurred .
 ****************************************************************************/
STATUS
    SYSTEM_KeyHandler(_in_ ULONG event, _in_ void *payload);

STATUS
    SYSTEM_NotifySTBResetRequest(void);

/******************************************************************************
 *  Function    :   SYSTEM_HandleException
 *
 *  Description :   Stop the Pvr fuctionality and reboot the box latter .
 *
 *  Parameters  :   _in_ void

 *  Returns     :   OK on success, Other STATUS value if an error occurred .

 ****************************************************************************/
 XSTATUS SYSTEM_HandleException(void);

#ifdef FEATURE_THERMAL_SHUTDOWN
/******************************************************************************
 *  Function    :   SYSTEM_TemperatureHandler
 *
 *  Description :   Temperature state change handler.
 *
 *  Parameters  :   _in_ ULONG event - event id
 *              _in_ void* payload - payload of the event
 *
 *  Returns     :   OK on success, Other STATUS value if an error occurred .
 ****************************************************************************/
STATUS
    SYSTEM_TemperatureHandler(_in_ ULONG event, _in_ void* payload);
#endif /* FEATURE_THERMAL_SHUTDOWN */

/****************************************************************************/
/*Function    :   SYSTEM_Init                                                   */
/*                                                                                                      */
/*Description : Funtion to Initialize the system                                        */
/*                                                                                                      */
/*Parameters  :                                                                 */
/****************************************************************************/
void SYSTEM_Init(void);

#ifdef FEATURE_XTV_TWO_STEP_INIT
/****************************************************************************/
/*Function    :   SYSTEM_StateHandler                                               */
/*                                                                       */
/*Description : Funtion to receive  the system state change notification                    */
/*                                                                       */
/*Parameters  :     _in_ ULONG event                                                */
/*              _in_ void *payload                                              */
/****************************************************************************/
STATUS
    SYSTEM_StateHandler(_in_ ULONG event, _in_ void *payload);

/****************************************************************************/
/*Function    :   SYSTEM_EnteringStateHandler                                       */
/*                                                                                                      */
/*Description : Funtion to receive  the system entering state  notification                 */
/*                                                                       */
/*Parameters  :     _in_ ULONG event                                                */
/*              _in_ void *payload                                              */
/****************************************************************************/
STATUS
    SYSTEM_EnteringStateHandler(_in_ ULONG event, _in_ void *payload);

/****************************************************************************/
/*Function    :   SYSTEM_GetEngineState                                         */
/*                                                                       */
/*Description : Funtion to Get Engine System State                                      */
/*                                                                       */
/*Parameters  :     none                                            */
/*                                                                       */
/****************************************************************************/
ENGINE_SYSTEM_STATE
    SYSTEM_GetEngineState(void);

#endif /* FEATURE_XTV_TWO_STEP_INIT */

/****************************************************************************/
/*Function    :   SYSTEM_GetFrontEndsConfiguration             */
/*                                                                       */
/*Description : Description : Funtion to gets front ends configuration and total frontends of the project.*/
/*Default client frontend config will be returned if EPGE_NV_FRONTEND_CONFIG_TYPE is not defined.*/
/*If NvRAM storage is supported then function overrides default client config with NvRAM configuration. */
/*Parameters  :  _out_ FRONTEND_CONFIGURATION *frontend_config                                            */
/*                      _out_ USHORT *number_of_frontend                                          */
/*                                                                       */
/*  Returns   :  OK if success else ERROR                                   */
/****************************************************************************/
STATUS SYSTEM_GetFrontEndsConfiguration( _out_ FRONTEND_CONFIGURATION *frontend_config,
                                                                           _out_ USHORT *number_of_frontend ) ;


/****************************************************************************/
/*Function    :   SYSTEM_TriggerSystemStatusNotificationHandler             */
/*                                                                       */
/*Description : Function to trigger the system status notifications         */
/*                                                                       */
/*Parameters  : _in_ ULONG event                                            */
/*              _in_ void *payload                                          */
/*                                                                       */
/*  Returns   :  OK if success else ERROR                                   */
/****************************************************************************/
STATUS
    SYSTEM_TriggerSystemStatusNotificationHandler(_in_ ULONG event,
                                                  _in_ void *payload);

#ifdef FEATURE_ENHANCED_KEY_HANDLING
STATUS
    SYSTEM_SetKeyEventMode(_in_ KEY_EVENT_MODE key_mode);
#endif /* FEATURE_ENHANCED_KEY_HANDLING */

#ifdef FEATURE_TELETEXT_MAGAZINE_DECODER
/******************************************************************************
 *  Function    :   SYSTEM_TeletextStatusHandler
 *
 *  Description :   Event handler for ttxt magazine event notification.
 *
 *  Parameters  :   _in_ ULONG event - Event type
 *                  _in_ void* payload - Event payload
 *
 *  Returns     :
 ****************************************************************************/
STATUS SYSTEM_TeletextStatusHandler(_in_ ULONG event, _in_ void* payload);
#endif

/******************************************************************************
 *  Function    :   SYSTEM_MapDisplayModeTypeToDisplayFormatType
 *
 *  Description : Function to Map the Display Mode Type to Display Format Type
 *
 *  Parameters  :_in_ DisplayModeType  disp_mode_type
               _out_ DisplayFormatType *pdisp_format_type
 *
 *  Returns     : STATUS- OK if successful, ERROR otherwise
 ****************************************************************************/
STATUS SYSTEM_MapDisplayModeTypeToDisplayFormatType(_in_ DisplayModeType  disp_mode_type,_out_ DisplayFormatType *pdisp_format_type);

/******************************************************************************
 *  Function    :   SYSTEM_MapDisplayFormatTypeToCoreType
 *
 *  Description : Function to Map the Display Format Type to Core Type
 *
 *  Parameters  :_in_ DisplayFormatType disp_format_type
               _out_ DISPLAY_FORMAT *pcore_type
 *
 *  Returns     : STATUS- OK if successful, ERROR otherwise
 ****************************************************************************/
STATUS SYSTEM_MapDisplayFormatTypeToCoreType(_in_ DisplayFormatType disp_format_type,_out_ DISPLAY_FORMAT *pcore_type);

/******************************************************************************
 *  Function    :   SYSTEM_MapCoreTypeToDisplayFormatType
 *
 *  Description : Function to Map the Core Type to Display Format Type
 *
 *  Parameters  :_in_ DISPLAY_FORMAT core_type
               _out_ DisplayFormatType *pdisp_format_type
 *
 *  Returns     : STATUS- OK if successful, ERROR otherwise
 ****************************************************************************/
STATUS SYSTEM_MapCoreTypeToDisplayFormatType(_in_ DISPLAY_FORMAT core_type,_out_ DisplayFormatType *pdisp_format_type);


/******************************************************************************
 *  Function    :   SYSTEM_MapDisplayFormatTypeToDisplayModeType
 *
 *  Description : Function to Map the Display Format Type to Display Mode Type
 *
 *  Parameters  :_in_ ASPECT_RATIOS aspect_ratio
               _in_ DisplayFormatType disp_format_type
               _out_ DisplayModeType *pdisp_mode_type
 *
 *  Returns     : STATUS- OK if successful, ERROR otherwise
 ****************************************************************************/
STATUS SYSTEM_MapDisplayFormatTypeToDisplayModeType(_in_ TV_ASPECT_RATIOS aspect_ratio,_in_ DisplayFormatType disp_format_type,
            _out_ DisplayModeType *pdisp_mode_type);

/*************************************************************************/
/* Function:     ENGAPISystemSetFullScreenOSDState                       */
/*                                                                       */
/* Description:  Sets the EPG full screen OSD state with Middleware      */
/*                                                                       */
/* Returns:      NONE                                                    */
/*                                                                       */
/* Parameters:   BOOLEAN                                                 */
/*                    state - TRUE - sets the OSD full screen state      */
/*                            FALSE - otherwise                          */
/*************************************************************************/
void ENGAPISystemSetFullScreenOSDState(BOOLEAN state);

/******************************************************************************
 *  Function    :   SYSTEM_MapCoreTypeToDisplayModeType
 *
 *  Description : Function to Map the Core Type to Display Mode Type
 *
 *  Parameters  :_in_ ASPECT_RATIOS aspect_ratio
               _in_ DISPLAY_FORMAT core_type,
              _out_ DisplayModeType *pdisp_mode_type
 *
 *  Returns     : STATUS- OK if successful, ERROR otherwise
 ****************************************************************************/
STATUS SYSTEM_MapCoreTypeToDisplayModeType(_in_ TV_ASPECT_RATIOS aspect_ratio,_in_ DISPLAY_FORMAT core_type,
            _out_ DisplayModeType *pdisp_mode_type);
/*******************************************************************************
 *
 *  Function Name : ENGAPISystemGetDeviceStatus
 *  Description   : Updates the current status of the device in the address
 *                  pointed by current_status variable.
 *
 *  Parameters    : _in_ UBYTE device_type
 *                  _in_ UBYTE device_id
 *                  _in_ UBYTE status_mode
 *                  _out_ ULONG *current_status
 *  Changes       :
 *  Returns       : OK - successful , ERROR - otherwise
 *
 ******************************************************************************/

/*************************************************************************/
/* Function:     SYSTEM_HandlePVREnableNotifcation                       */
/*                                                                       */
/* Description:  Shutdown the XTV and Resets the STB                     */
/*                                                                       */
/* Returns:      NONE                                                    */
/*                                                                       */
/* Parameters:   NONE                                                    */
/*************************************************************************/
void SYSTEM_HandlePVREnableNotifcation(void);

/*************************************************************************/
/* Function:     SYSTEM_NotifySTBOperatingModeToOtherModules             */
/*                                                                       */
/* Description:  Function to notify change in operating mode to other    */
/*               modules whcih has dependency on operatring mode         */
/*                                                                       */
/* Parameters: _in_  operating_mode - current operating mode             */
/* Return :   void                                                       */
/*************************************************************************/
void SYSTEM_NotifySTBOperatingModeToOtherModules(OPERATING_MODES operating_mode);

#ifdef FEATURE_STEREOSCOPIC_3D_SUPPORT
/************************************************************************/
/* Function:     ENGAPISystemGetOutputRenderingMode                     */
/*                                                                      */
/* Description:  Gets the output rendering mode, either                 */
/*                  OUTPUT_RENDERING_MODE_NORMAL_2D_TV or               */
/*              OUTPUT_RENDERING_MODE_3D_TV                             */
/*                                                                      */
/* Returns:     OK on success, ERROR on failure                         */
/*                                                                      */
/* Parameters:  _out_ OUTPUT_RENDERING_MODE output_rendering_mode       */
/*                                                                      */
/************************************************************************/
STATUS ENGAPISystemGetOutputRenderingMode(_out_ OUTPUT_RENDERING_MODE *output_rendering_mode);

/************************************************************************/
/* Function:     ENGAPISystemSetOutputRenderingMode                         */
/*                                                                          */
/* Description:  Sets the output rendering mode                             */
/*                  OUTPUT_RENDERING_MODE_NORMAL_2D_TV or                   */
/*              OUTPUT_RENDERING_MODE_3D_TV                                 */
/*                                                                          */
/* Returns:     OK on success, ERROR on failure                             */
/*                                                                          */
/* Parameters:  _in_ OUTPUT_RENDERING_MODE output_rendering_mode            */
/*                                                                          */
/************************************************************************/
STATUS ENGAPISystemSetOutputRenderingMode(_in_ OUTPUT_RENDERING_MODE output_rendering_mode);
#endif /* FEATURE_STEREOSCOPIC_3D_SUPPORT */

/************************************************************************/
/* Function:     SYSTEM_RemoveTransientAspectRatioDisplayFormat                        */
/*                                                                          */
/* Description:  Sets the transient display format to invalid, this results in                             */
/*                    CORE using the preferred Aspect ratio display format values                        */
/*                                                                          */
/* Returns:     OK on success, ERROR on failure                             */
/*                                                                          */
/* Parameters:  NONE                             */
/*                                                                          */
/************************************************************************/
STATUS SYSTEM_RemoveTransientAspectRatioDisplayFormat(void);

/*******************************************************************************************/
/*  Function Name : ENGAPISystemGetStorageDeviceCapacityForPVR                     */
/*  Description   : Gets the client defined min or max value to enable PVR functionality                     */
/*                                                                         */
/*  Parameters    : _in_ USHORT bus_type                     */
/*                         _in_ STORAGE_DEVICE_CAPACITY device_capacity                     */
/*                         _in_ PVR_FUNCTIONALITY_TYPE functionality                     */
/*                                                                         */
/*               _out_ USHORT * capacity                     */
/*                                                                         */
/*  Returns       : OK - successful , ERROR - otherwise                    */
/*                                                                         */
/******************************************************************************************/
STATUS ENGAPISystemGetStorageDeviceCapacityForPVR(_in_ USHORT bus_type,
    _in_ STORAGE_DEVICE_CAPACITY device_capacity, _in_ PVR_FUNCTIONALITY_TYPE functionality, _out_ USHORT *capacity);

/*******************************************************************************************/
/*  Function Name : ENGAPISystemGetDefaultRepeatKeyConfig                     */
/*  Description   : Gets the default key repeat and latency period       */
/*                  defined in cleint.h                                   */
/*                                                                         */
/*  Parameters    : ULONG *repeat_latency - Time delay after which repeat notificaion*/
/*                    need to be generated if the key is hold for long time*/
/*                    in millisecond                                        */
/*                  ULONG *repeat_period - Interval at which repeat key event need */
/*                          to be posted  in millisecond                  */
/*                                                                         */
/*  Returns       : OK - successful , ERROR - otherwise                    */
/*                                                                         */
/******************************************************************************************/
STATUS ENGAPISystemGetDefaultRepeatKeyConfig(_out_ ULONG *repeat_latency, _out_ ULONG *repeat_period);

/*******************************************************************************************/
/*  Function Name : ENGAPISystemSetRepeatKeyConfig                     */
/*  Description   : Sets application specified key repeat and latency period       */
/*                  with SHIM                                                */
/*                                                                         */
/*  Parameters    : ULONG repeat_latency - Time delay after which repeat notificaion */
/*                    need to be generated if the key is hold for long time in millisecond */
/*                  ULONG repeat_period - Interval at which repeat key event need */
/*                          to be posted to APP in millisecond             */
/*                                                                         */
/*  Returns       : OK - successful , ERROR - otherwise                    */
/*                                                                         */
/******************************************************************************************/
STATUS ENGAPISystemSetRepeatKeyConfig(_in_ ULONG repeat_latency, _in_ ULONG repeat_period);

/*******************************************************************************************/
/*  Function Name : ENGAPISystemResetRepeatKeyConfig                              */
/*  Description   : Sets the default key repeat and latency period defined */
/*                          in cleint.h with SHIM                          */
/*                                                                         */
/*  Parameters    : None                                                   */
/*                                                                         */
/*  Returns       : OK - successful , ERROR - otherwise                    */
/*                                                                         */
/******************************************************************************************/
STATUS ENGAPISystemResetRepeatKeyConfig(void);

#ifdef FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR
/***************************************************************************/
/*  Function Name : ENGAPISystemSetCollapsedKeyHandlingMode                */
/*  Description   : Set the collapsed key handling mode to CORE            */
/*                                                                         */
/*  Parameters    : ULONG mode: the mode can either be collpased or        */
/*                  uncollapsed mode                                       */
/*                                                                         */
/*  Returns       : OK - successful , ERROR - otherwise                    */
/***************************************************************************/
STATUS ENGAPISystemSetCollapsedKeyHandlingMode(_in_ ULONG mode);

/***************************************************************************/
/*  Function Name : ENGAPISystemGetCollapsedKeyHandlingMode                */
/*  Description   : Get the current collapsed key handling mode from CORE  */
/*                                                                         */
/*  Parameters    : None                                                   */
/*                                                                         */
/*  Returns       : collpased key handling mode                            */
/***************************************************************************/
ULONG ENGAPISystemGetCollapsedKeyHandlingMode(void);
#endif

/******************************************************************************/
/*  Function Name : ENGAPISystemGetPersonalBitInfoForFeature                  */
/*  Description   : Retrieves the personal bit info.                          */
/*                                                                            */
/*  Parameters    : bit_info - Pointer to the personal bit info structure     */
/*                                                                            */
/*  Returns       : OK - successful , ERROR - otherwise                       */
/*                                                                            */
/******************************************************************************************/
STATUS ENGAPISystemGetPersonalBitInfoForFeature (_in_out_ FEATURE_PERSONAL_BIT_INFO *bit_info);

/******************************************************************************/
/*  Function Name : ENGAPISystemGetAppMenuBlockState                          */
/*  Description   : Get application menu block state                          */
/*                                                                            */
/*  Parameters    : out: BOOLEAN *                                            */
/*                                                                            */
/*  Returns       : Void                                                      */
/*                                                                            */
/******************************************************************************************/
void ENGAPISystemGetAppMenuBlockState(_out_ BOOLEAN *block_state);


/******************************************************************************
 *  Function    :   ENGAPISystemSetAppMenuBlockState
 *  Description :   This function updates the block state in NVRAM and RAM.
 *  Parameters  :   _in_ UBYTE block_state
 *  Returns     :   OK - on success else error
 ****************************************************************************/
STATUS ENGAPISystemSetAppMenuBlockState(_in_ UBYTE block_state);

#ifdef FEATURE_OPEN_RG_SUPPORTED
/******************************************************************************
 *  Function    :   ENGAPISystemEnableResidentialGateway
 *  Description :   This function is used to either disable or enable the OpenRG.
 *  Parameters  :   _in_ BOOLEAN enable
 *  Returns     :   OK - on success else ERROR
 ****************************************************************************/
STATUS ENGAPISystemEnableResidentialGateway(_in_ BOOLEAN enable);
#endif /* FEATURE_OPEN_RG_SUPPORTED */

/****************************************************************************/
/*Function : SYSTEM_NotifyTimeUpdate                                        */
/*                                                                          */
/*Description : Funtion to notify the time update to application with value */
/*              time_type which tells whether the time is LOCAL_TIME or/and */
/*              GMT_TIME.                                                   */
/*                                                                          */
/*Parameters : _in_ USHORT time_type                                        */
/*                                                                          */
/*Returns : OK - successful , ERROR - otherwise                             */
/****************************************************************************/
STATUS SYSTEM_NotifyTimeUpdate(_in_ USHORT time_type);

/*******************************************************************************************/
/*  Function Name : SYSTEM_GetErrorReasonFromXTVErrorReason              */
/*  Description   : Gets the error for a given xtv error reason                     */
/*                                                                         */
/*  Parameters    : _in_ XSTATUS xtv_error                     */
/*                                                                         */
/*  Returns       :        USHORT error reason                 */
/*                                                                         */
/******************************************************************************************/
USHORT SYSTEM_GetErrorReasonFromXTVErrorReason (_in_ XSTATUS xtv_error);

/*******************************************************************************************
  Function Name : SYSTEM_RestoreMuteStateOnITVExit
  Description   : Restore's the last Audio Mute state stored on application exit.

  Parameters    : None
  Returns       : None

******************************************************************************************/
void SYSTEM_RestoreMuteStateOnITVExit(void);

/******************************************************************************
 *  Function    :   ENGAPISystemGetKeyinfo
 *  Description :   Function can be used to get key information,
 *                  (key_type,key_duration,key_latency) from client config
 *  Parameters  :   _in_out_ payload pointer
 *  Returns     :   OK on success, Other STATUS value if an error occurred .
 ****************************************************************************/
STATUS ENGAPISystemGetKeyinfo(_in_ ULONG key_index, _out_ void *payload);

/******************************************************************************
 *  Function    :   ENGAPISystemGetClientDefaultKeyConfig
 *
 *  Description :   Function can be used to get default client key config,
 *                  provided key_code as an input
 *  Parameters  :   _in_out_ payload
 *  Returns     :   OK on success, Other STATUS value if an error occurred .
 ****************************************************************************/
STATUS ENGAPISystemGetClientDefaultKeyConfig(_in_out_ void *payload);

/******************************************************************************
 *  Function    :   ENGAPISystemIsIAppLegacyKeyHandlingEnabled
 *  Description : Call to this function will return the legacy key repeat period/latency.
 *               This API will also tell whether legacy key handling is enabled for IApp or not.
 *  Parameters  :  _out_ payload
 *  Returns     :   OK on success, Other STATUS value if an error occurred .
 ****************************************************************************/
STATUS ENGAPISystemGetLegacyIAppKeyHandlingInfo(_out_ void *payload);

/******************************************************************************
 *  Function    :   ENGAPISystemActionOnLongKeyPress
 *  Description :   This function defines what action need to be taken on encountering a long key press.
 *  Parameters  :  _in_ ULONG key_event
 *  Returns     :   OK on success, Other STATUS value if an error occurred .
 ****************************************************************************/
STATUS ENGAPISystemActionOnLongKeyPress(_in_ ULONG key_event);

/*****************************************************************************************
 *  Function    :   ENGAPISystemisGraphicsPlaneReConfigRequired
 *  Description :   Checks client configuration for disabeling graphics plane
 *                  re-creation during interactive transition.
 *  Parameters  :   None
 *  Returns     :   TRUE if re-creation of graphics planes is required, FALSE otherwise.
 *****************************************************************************************/
BOOLEAN ENGAPISystemisGraphicsPlaneReConfigRequired(void);

/******************************************************************************
 *  Function    :   SYSTEM_HandleMenuAccessControlEMM
 *  Description :   This function process the menu access contril EMM and persist the
 *                  the required data.
 *  Parameters  :  _in_ void *payload
 *  Returns     :   OK on success, else ERROR .
 ****************************************************************************/
STATUS SYSTEM_HandleMenuAccessControlEMM(_in_ UBYTE *payload);


/******************************************************************************
 *  Function    :   ENGAPISystemGetClientValidURI
 *  Description :   This function returns a hhtp uri set for a client
 *  Parameters  :  _out_ uri - client specified valid uri
 *  Returns     :   OK on success, Other STATUS value if an error occurred .
 ****************************************************************************/
STATUS ENGAPISystemGetClientValidURI(UBYTE** uri);

/*******************************************************************************
 *  Function    : SYSTEM_SetFrontPanelLED
 *  Description : Call to this function will enable/disable LED based
 *                on the user option.
 *  Parameters  : _in_ feature_id, _in_ state
 *  Returns     : OK on success, Other STATUS value if an error occurred.
 ******************************************************************************/
STATUS SYSTEM_ToggleFrontPanelLED(_in_ FEATURE_ID feature_id,_in_ ULONG state);

#ifdef FEATURE_MRDVR_SRS_CLIENT
/*******************************************************************************
 *  Function    : SYSTEM_SetBookingServer
 *  Description : Call to this function will set the booking server details to core
 *  Parameters  : _in_ booking_server_settings, _in_ set_to_core
 *  Returns     : Void
 ******************************************************************************/
void SYSTEM_SetBookingServer(MEDIASERVER_SETTINGS *booking_server_settings,BOOLEAN set_to_core);

#endif /* FEATURE_MRDVR_SRS_CLIENT */

#ifdef FEATURE_HOUSEHOLD_FILTER_ENABLED
/******************************************************************************
* Function Name :   SYSTEM_DRMAStatusChangeHandler
* Description   :   Check DRMA status activated or not and update the server
*                   and client setting.
*
* Parameters    :   None
*
* Returns       :   STATUS- returns OK if activated, otherwise not
******************************************************************************/
STATUS SYSTEM_DRMAStatusChangeHandler(void);

/******************************************************************************
* Function Name :   SYSTEM_InsertDomainIdIntoBuffer
* Description   :   Insert the domain in the specif location. The location
*  where its inserted dependins on the delimiter present in the string.
*
* Parameters    :   _out_ UBYTE *des_buff
*                   _in_ UBYTE *src_buf
*                    _in_ USHORT buf_length
* Returns       :   STATUS- returns OK if activated, otherwise not
******************************************************************************/
STATUS SYSTEM_InsertDomainIdIntoBuffer(_out_ UBYTE *des_buff,
                               _in_ UBYTE *src_buf, _in_ USHORT buf_length);

#endif /* FEATURE_HOUSEHOLD_FILTER_ENABLED */

#ifdef ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT
/*******************************************************************************
 *  Function Name : SYSTEM_TriggerSACConnection
 *  Description   : Checks the domainID availability in the system, if it is not
 *                  available, it triggers the verfier to get the SAC connection.
 *  Parameters    : None
 *  Changes       :
 *  Returns       : STATUS
 *  Notes         :
 ******************************************************************************/
STATUS SYSTEM_TriggerSACConnection(void);
#endif /* ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT */

/*******************************************************************************
 *  Function    : SYSTEM_IsFeatureAuthorizedInCardless
 *  Description : This function will tell whether the given feature needs to be
 *                support in cardless mode based on client config.
 *  Parameters  : _in_ feature_id
 *  Returns     : TRUE  - Feature to be enabled irrespective of smartcard status
 *                FALSE - Feature should enable base don card status.
 ******************************************************************************/
BOOLEAN SYSTEM_IsFeatureAuthorizedInCardless(FEATURE_ID feature_id);

/*******************************************************************************
 *  Function    : SYSTEM_IsFeatureAuthorized
 *  Description : This function will tell whether the personal bit for the
 *                for the feature is set or not
 *                on the user option.
 *  Parameters  : _in_ feature_id
 *  Returns     : OK on success, Other STATUS value if an error occurred.
 ******************************************************************************/
BOOLEAN SYSTEM_IsFeatureAuthorized(FEATURE_ID feature_id);

/*******************************************************************************
 *  Function    : SYSTEM_IsFeaturePersonalBitSet
 *  Description : This function will tell whether the personal bit for the feature
 *                is set or not
 *
 *  Parameters  : _in_ FEATURE_ID - feature ID of the feature
 *
 *  Returns     : TRUE if bit is set else FALSE.
 ******************************************************************************/
BOOLEAN SYSTEM_IsFeaturePersonalBitSet(_in_ FEATURE_ID feature_id);

#ifdef FEATURE_AMS
/*******************************************************************************
 *  Function    : SYSTEM_LogAMSBootupHDMIConnectionStatus
 *  Description : This function will log HDMI connection status to AMS on boot up
 *
 *  Parameters  : None
 *
 *  Returns     : None.
 ******************************************************************************/
void SYSTEM_LogAMSBootupHDMIConnectionStatus(void);
#endif

#if (defined FEATURE_CONTENT_STREAMING || (defined FEATURE_SYNC_AND_GO && !(defined FEATURE_UNIFIED_PLANNER_SUPPORT)))
/*******************************************************************************
 *  Function    : SYSTEM_HandleTranscoding
 *  Description : Call to this function will enable/disable content streaming
 *                and sync and go feature based on the personal bit
                  and register the callback function with the CORE
 *  Parameters  : feature ID
 *  Returns     : OK on success, Other STATUS value if an error occurred.
 ******************************************************************************/
STATUS SYSTEM_HandleTranscoding(_in_ FEATURE_ID feature_id);
#endif /* FEATURE_CONTENT_STREAMING || (FEATURE_SYNC_AND_GO && !defined FEATURE_UNIFIED_PLANNER_SUPPORT) */

/*******************************************************************************
 *  Function    : ENGAPISystemGetDisplayTimeFormat
 *  Description : To get project configured led dispaly format
 *
 *  Parameters  : void
 *  Returns     : USHORT.
 ******************************************************************************/
USHORT ENGAPISystemGetDisplayTimeFormat(void);

/*******************************************************************************
 *  Function    : ENGAPISystemIsBrowserKeyCachingEnabled
 *  Description : To check if legacy browser key caching is enabled
 *
 *  Parameters  : void
 *  Returns     : TRUE if supported
 ******************************************************************************/
BOOLEAN ENGAPISystemIsBrowserKeyCachingEnabled(void);

/*******************************************************************************
 *  Function Name : ENGAPIClientGetDefaultTuningDataListSize
 *  Description   : returns the number of entires in the default tuning data information
 *
 *  Parameters    : delivery type tag
 *  Returns       : list size
 *
 ******************************************************************************/
USHORT ENGAPIClientGetDefaultTuningDataListSize(USHORT tag);

/*******************************************************************************
 *  Function Name : ENGAPIClientGetDefaultTuningData
 *  Description   : returns the default tuning data information
 *
 *  Parameters    : none
 *  Returns       : CABLE_DELIVERY [] / SATELLITE_DELIVERY [] / IP_DELIVERY[]
 *
 ******************************************************************************/
STATUS ENGAPIClientGetDefaultTuningData(USHORT entry_point_index, DELIVERY_DESC *delivery_desc);

/*************************************************************************
 * Function:     ENGAPISystemSetCoreConfigParam
 *
 * Description:  Sets CORE_CONFIG_PARAM param with Middleware
 *
 * Parameters:   _in_ CORE_CONFIG_PARAM param and _in_ TAG config_data
 *
 * Returns       : OK - successful , ERROR - otherwise
*************************************************************************/
STATUS ENGAPISystemSetCoreConfigParam(_in_ CORE_CONFIG_PARAM param, _in_ TAG config_data);

/*******************************************************************************
 *
 *  Function Name : SYSTEM_SetITVUrlTiggerPendingFlag
 *  Description   : sets f_trigger_pending to TRUE
 *
 *  Returns       : none
 *
 ******************************************************************************/
void SYSTEM_SetITVUrlTiggerPendingFlag(void);

/*******************************************************************************
 *
 *  Function Name : SYSTEM_ResetITVUrlTiggerPendingFlag
 *  Description   : resets f_trigger_pending to FALSE
 *
 *  Returns       : none
 *
 ******************************************************************************/
void SYSTEM_ResetITVUrlTiggerPendingFlag(void);

#ifdef FEATURE_SECURE_HOME_NETWORK_SUPPORT
/*******************************************************************************
 *  Function Name : SYSTEM_SetDrmaListenerProperties
 *  Description   : Set the Box ip address and port number to DRMA
 *
 *  Parameters    : none
 *  Returns       : STATUS- returns OK if set property success
 *
 ******************************************************************************/
STATUS SYSTEM_SetDrmaListenerProperties(void);
#endif /* FEATURE_SECURE_HOME_NETWORK_SUPPORT */

#if (defined FEATURE_HOUSEHOLD_FILTER_ENABLED && defined FEATURE_EPGE_UPNP_DEVICE_SETTINGS)
/*******************************************************************************
 *  Function Name : SYSTEM_UpdateUpnpDrmDomainId
 *  Description   : Set the DRM domain id with Upnp property
 *
 *  Parameters    : none
 *  Returns       : STATUS- returns OK if set property success
 *
 ******************************************************************************/
STATUS SYSTEM_UpdateUpnpDrmDomainId(void);
#endif /* FEATURE_HOUSEHOLD_FILTER_ENABLED && FEATURE_EPGE_UPNP_DEVICE_SETTINGS */

/******************************************************************************
 *  Function    :   ENGAPISystemGetVideoDecoderConfig
 *  Description :   This function is used to get the Video Config Parameters
 *  Parameters  :   _out_ VIDEO_CONFIG *video_config
 *  Returns     :   OK - on success else ERROR
 ****************************************************************************/
STATUS ENGAPISystemGetVideoDecoderConfig(_out_ VIDEO_CONFIG *video_config);

/*******************************************************************************
 *  Function Name : ENGAPIClientIsKeyMappingRequired
 *  Description   : API to check if key mapping is needed
 *
 *  Parameters    : none
 *  Returns       : TRUE or FALSE, to indicate mapping required or not
 *
 ******************************************************************************/
BOOLEAN ENGAPIClientIsKeyMappingRequired(void);

/*******************************************************************************
 *  Function Name : ENGAPIClientIsITVSameServiceTuningNeeded
 *  Description   : API to check if same service tuning for ITV is needed.
 *
 *  Parameters    : none
 *  Returns       : TRUE or FALSE, to indicate if same service tuning for ITV is needed
 *
 ******************************************************************************/
BOOLEAN ENGAPIClientIsITVSameServiceTuningNeeded(void);

/*******************************************************************************
 *  Function Name : ENGAPIClientGetRemappedKey
 *  Description   : API to get the mapped key for a givent key event from client config
 *
 *  Parameters    : key event
 *  Returns       : mapped key event
 *
 ******************************************************************************/
ULONG ENGAPIClientGetRemappedKey(ULONG key_event);
/*******************************************************************************
 *
 *  Function Name : ENGAPISystemGetClientNetworkInfoList
 *  Description   : returns client defined list of network information based on network type; either
 *  HOME or OTHER network.
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ENGAPISystemGetClientNetworkInfoList(_out_ CLIENT_NETWORK_INFO_LIST *network,
                                            _in_ NETWORK_TYPE_MASK network_mask);


/*******************************************************************************
 *
 *  Function Name : ENGAPIClientIsStoreFailedAppInfoEnabled
 *  Description   : API to get the client config to check if AppInfo of Failed app
 	should be stored in LocalDataSource
 *
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
BOOLEAN ENGAPIClientIsStoreFailedAppInfoEnabled(void);

/*******************************************************************************
 *
 *  Function Name : ENGAPISystemEnableAudioSync
 *
 *  Description   : To enable/disable Audio Sync
 *
 * Parameters:   _in_ BOOLEAN enable
 *
 * enable 1 -> enables Audio sync
 * enable 0 -> disables Audio sync
 *
 * Returns       : OK - successful , ERROR - otherwise
 *
 ******************************************************************************/
STATUS ENGAPISystemEnableAudioSync(BOOLEAN enable);

/******************************************************************************
Function    :   ENGAPITransportStreamGetDefaultFETypeBasedOnConnectionType

Description :   API to get the default primary front end type based on the source connection passed

Parameters  :   _in_ source_connection - source connection type, SI or Hybrid service
                     _out_ front_end_source - front end type for passed source connection

Returns     : returns OK if success,Otherwise ERROR.
******************************************************************************/
STATUS ENGAPISystemGetDefaultFETypeBySourceConnectionType(
        _in_ SOURCE_CONNECTION_TYPE source_connection, _out_ ULONG* front_end_source);

#ifdef FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST
/******************************************************************************
Function    :   ENGAPISystemResetFETypeBySourceConnectionType

Description :   API to reset the default primary front end type based on the source connection passed

Parameters  :   _in_ source_connection - source connection type, SI or Hybrid service

Returns     : returns OK if success,Otherwise ERROR.
******************************************************************************/
STATUS ENGAPISystemResetFETypeBySourceConnectionType(
        _in_ SOURCE_CONNECTION_TYPE source_connection);

#endif /* FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST */


/* For fixing Warning Type - [-Wmissing-prototypes] */
#ifdef ENABLE_LP64_SUPPORT
/*******************************************************************************
 *
 *  Function Name : ENGAPISystemDeleteSTBCache
 *
 *  Description   : To delete the STB Cache
 *
 *  Parameters:   _in_ FEATURE_MASK feature_mask
 *
 * Returns       : OK - successful , ERROR - otherwise
 *
 ******************************************************************************/
STATUS ENGAPISystemDeleteSTBCache(_in_ FEATURE_MASK feature_mask);

#endif

/*******************************************************************************
 *
 *  Function Name : ENGAPISystemEnablePrimeTimeFeature
 *
 *  Description   : To enable/disable Prime Time Feature
 *
 * Parameters:   _in_ BOOLEAN enable
 *                              TRUE -> Enables Prime Time Feature and persists the status in NVRAM
 *                              FALSE-> Disables Prime Time Feature and persists the status in NVRAM.
 *
 * Returns       : OK - successful , ERROR - otherwise
 *
 ******************************************************************************/
STATUS ENGAPISystemEnablePrimeTimeFeature(_in_ BOOLEAN enable);

/*******************************************************************************
 *
 *  Function Name : ENGAPISystemGetDefaultPrimeTimeConfig
 *
 *  Description   : To retreive default PrimeTime configuration settings
 *
 * Parameters : PRIMETIME_CONFIGURATION *primetime_config
 *
 * Returns       : OK - successful, ERROR - otherwise
 *
 ******************************************************************************/
STATUS ENGAPISystemGetDefaultPrimeTimeConfig(_out_ PRIMETIME_CONFIGURATION *primetime_config);

/*******************************************************************************
 *
 *  Function Name : ENGAPISystemIsPrimeTimeFeatureEnabled
 *
 *  Description   : To get status of Prime Time Feature from NVRAM.
 *
 * Parameters:   None
 *
 * Returns       : TRUE- If  Prime Time Feature is enabled
 *                      FALSE otherwise
 *
 ******************************************************************************/
BOOLEAN ENGAPISystemIsPrimeTimeFeatureEnabled(void);

/*******************************************************************************
 *
 *  Function Name : ENGAPISystemGetBootUpOSDResolution
 *
 *  Description   : To get client osd display resolution.
 *
 * Returns        : DR_PASS_THROUGH - if CLIENT_BOOTUP_OSD_RESOLUTION not defined
 *                  specific value from the client define - if CLIENT_BOOTUP_OSD_RESOLUTION is defined
 *
 ******************************************************************************/
USHORT ENGAPISystemGetBootUpOSDResolution(void);

/*******************************************************************************
 *
 *  Function Name : SYSTEM_NotifySTBDiskFormatRequest
 *
 *  Description   : To notify EPG when force Disk format EMM.is received
 *
 * Returns        : Returns OK if success,Otherwise ERROR
 *
 ******************************************************************************/
STATUS SYSTEM_NotifySTBDiskFormatRequest(void);

/*******************************************************************************
 *
 *  Function Name : SYSTEM_NotifySTBFactoryResetRequest
 *
 *  Description   : To notify EPG when factory Reset EMM.is received
 *
 * Returns        : Returns OK if success,Otherwise ERROR
 *
 ******************************************************************************/
STATUS SYSTEM_NotifySTBFactoryResetRequest(void);


/******************************************************************************/
/*  Function Name : ENGAPISystemGetClientCnrInfo			                  */
/*  Description   : Retrieves the CNR info.			                          */
/*                                                                            */
/*  Parameters    : cnr_info - Pointer to the CNR info structure     		  */
/*                                                                            */
/*  Returns       : OK - successful , ERROR - otherwise                       */
/*                                                                            */
/******************************************************************************************/
STATUS ENGAPISystemGetClientCnrInfo (_out_ CNR_INFO *cnr_info);

#ifdef FEATURE_SECURE_NVRAM_CLEAR

/*******************************************************************************
 *
 *  Function Name : ENGAPIClientGetLEDInfoforSecureNVRAMClear
 *  Description   : returns client defined list LEDs to be used for Secure NVRAM Clear.
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ENGAPIClientGetLEDInfoforSecureNVRAMClear(_out_ UBYTE *num_of_leds, _out_ UBYTE **led_info);


/*******************************************************************************
 *  Function Name : ENGAPISystemSecureNvramClear
 *  Description   : API to securely clear Nvram
 *
 *  Parameters    : none
 *  Returns       : none
 *
 ******************************************************************************/
void ENGAPISystemSecureNvramClear();
#endif /* FEATURE_SECURE_NVRAM_CLEAR */

/*******************************************************************************
 *  Function Name : ENGAPISystemGetConnectivityState
 *  Description   : API to get NWM connectivity state
 *
 *  Parameters    : none
 *  Returns       : it gives connectivity_state value.
 *
 ******************************************************************************/
/* Note         :   This function you should use only initial bootup to get connectivity state.*/
STATUS ENGAPISystemGetConnectivityState(_out_ int *connectivity_state);

/*******************************************************************************
 *  Function Name : ENGAPISystemGetMgwClientState
 *  Description   : API to get MGW Client state
 *
 *  Parameters    : UBYTE *mgw_client_state
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ENGAPISystemGetMgwClientState(UBYTE *mgw_client_state);

/*******************************************************************************
 *  Function Name : ENGAPISystemCloseAllMediaDevice
 *  Description   : API to close Media Devices
 *
 *  Parameters    : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ENGAPISystemCloseAllMediaDevice(void);

/*******************************************************************************
 *  Function Name : ENGAPISystemOpenAllMediaDevice
 *  Description   : API to open Media Devices
 *
 *  Parameters    : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ENGAPISystemOpenAllMediaDevice(void);

/*******************************************************************************
 *  Function Name : ENGAPISystemSwitchXSystemModeExternal
 *  Description   : API to switch to External App Mode (Eg. Netflix,Amazon etc)
 *
 *  Parameters    : None
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS ENGAPISystemSwitchXSystemModeExternal(void);


/*******************************************************************************
 *  Function Name : ENGAPISystemSwitchXSystemModeApp
 *  Description   : API to switch to App Mode(MW App)
 *
 *  Parameters    : None
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS ENGAPISystemSwitchXSystemModeApp(void);


/*******************************************************************************
 *  Function Name : ENGAPISystemRegisterTMSSettingsChangeHandler
 *  Description   : API to register TMS callback for system settings change
 *
 *  Parameters    : SystemSettingsChangeTMSCallback
 *  Returns       : None
 *
 ******************************************************************************/
void ENGAPISystemRegisterTMSSettingsChangeHandler(_in_ SystemSettingsChangeTMSCallback callback);

/*******************************************************************************
 *
 *  Function Name : ENGAPISystemGetClientRandomizedDelayDuration
 *  Description   : This function used to get the client randomised duration
 *
 *  Parameters    : client id, random_client_action_delay
 *  Changes       : None
 *  Returns       : STATUS
 *                  ERROR: failure to read cfg file or random time function
 *                  OK: success.
 *
 ******************************************************************************/
STATUS ENGAPISystemGetClientRandomizedDelayDuration(CLIENT_ID_FOR_RANDOM_DELAY client_id, uint32_t *random_client_action_delay);

/*******************************************************************************
 *  Function Name : ENGAPISystemStartMonitoringSE
 *  Description   : API to register SE to MW from QML
 *
 *  Parameters    : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ENGAPISystemStartMonitoringSE(void);

/*******************************************************************************
 *  Function Name : ENGAPISystemRegisterApplicationActiveStatus
 *  Description   : API to register Active status with the MW.
 *                  On this status MW will retrigger all active reminder notification to application.
 *
 *  Parameters    : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ENGAPISystemRegisterApplicationActiveStatus(BOOLEAN app_status);

/*******************************************************************************
 *  Function Name : ENGAPISystemRegisterTMSSEHandler
 *  Description   : API to register the SE handler from TMS to MW
 *
 *  Parameters    : None
 *  Returns       : None
 *
 ******************************************************************************/
void ENGAPISystemRegisterTMSSEHandler(_in_ SubscriptionExpirationHandler handler);

/**********************************************************************************
 * Function Name : ENGAPISystemIsTimeValid
 * Description   : API to check whether system has valid time or not
 * Parameters    : None
 * Returns       : TRUE - if system time available, FALSE - if time not available
***********************************************************************************/
BOOLEAN ENGAPISystemIsTimeValid(void);

/*******************************************************************************
 *  Function Name : ENGAPISystemRegisterBatteryStatus
 *  Description   : API to register Battery status with the MW.
 *                  On this status MW will send the battery status to application
 *                      based on battery_status.
 *
 *  Parameters    : battery_status - Notification required or not
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ENGAPISystemRegisterBatteryStatus(_in_ BOOLEAN battery_status);

/*******************************************************************************
 *  Function Name : ENGAPISystemRegisterTMSBatteryStatusHandler
 *  Description   : API to register the Battery Status handler from TMS to MW
 *
 *  Parameters    : None
 *  Returns       : None
 *
 ******************************************************************************/
void ENGAPISystemRegisterTMSBatteryStatusHandler(_in_ RCUBatteryStatusHandler handler);

/*******************************************************************************
 *  Function Name : ENGAPISystemRegisterCommercialIconInfoHandler
 *  Description   : API to register the Commercial Icon Info handler from TMS to MW
 *
 *  Parameters    : handler - callback function to be registered.
 *  Returns       : None
 *
 ******************************************************************************/
void ENGAPISystemRegisterCommercialIconInfoHandler(_in_ CommercialIconInfoHandler handler);

/*******************************************************************************
 *  Function Name : ENGAPISystemLowBatteryHandler
 *  Description   : API to handle low battery event
 *
 *  Parameters    : event - takes EV_IR_KEY
 *  Returns       : None
 *
 ******************************************************************************/
STATUS ENGAPISystemLowBatteryHandler(_in_ ULONG event);

/*********************************************************************/
/* Function: SYSTEM_isCardAuthCheckByPassEMMValid                    */
/*                                                            */
/* Description: Checks if EMM to bypass Card Authorization is valid     */
/*                                                            */
/* Returns:    true if valid, false if not valid              */
/*                                                            */
/* Parameters : NONE                                          */
/*********************************************************************/
BOOLEAN
    SYSTEM_isCardAuthCheckByPassEMMValid(void);

/*********************************************************************/
/* Function: SYSTEM_HandleByPassAuthCheckForOttAppLaunch      */
/*                                                                */
/* Description: Handling the card authorization expiration EMM    */
/*                                                                */
/* Returns:    status. OK in success case and ERROR in failure    */
/*                                                                */
/* Parameters: _in_ UBYTE *payload                                */
/*********************************************************************/
STATUS SYSTEM_HandleByPassAuthCheckForOttAppLaunch(_in_ void *payload);

/*********************************************************************/
/* Function: ENGAPISystemSetAppExclusiveArea                      */
/*                                                                */
/* Description: API to set the app exclusive screen area to       */
/*              handle subtitle repositioning when player banner  */
/*              is invoked/dismissed.                             */
/*                                                                */
/* Returns:    status. OK in success case and ERROR in failure    */
/*                                                                */
/* Parameters: _in_ OSD_WINDOW *exclusive_area            */
/*********************************************************************/
STATUS ENGAPISystemSetAppExclusiveArea(_in_ OSD_WINDOW *exclusive_area);

/*********************************************************************/
/* Function: SYSTEM_HandleGfxKeyEvents                               */
/*                                                                   */
/* Description: Handling the key events received from GFX            */
/*                                                                   */
/* Returns:    status. OK in success case and ERROR in failure       */
/*                                                                   */
/* Parameters: _in_ void *payload                                    */
/*********************************************************************/
void SYSTEM_HandleGfxKeyEvents(_in_ void *payload);

/*******************************************************************************
 *  Function    : ENGAPISystemIsApplicationActive
 *  Description : Indicates whether UI_UX APP is active or not.
 *
 *  Parameters  : _out_ BOOLEAN *is_app_active updated with APP state active or not
 *
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
STATUS ENGAPISystemIsApplicationActive(BOOLEAN *is_app_active);

/*******************************************************************************
 *  Function    : ENGAPISystemSetWaitingRoomIsDisplayedToUser
 *  Description : will set the displayed to user flag to true. it popup displays to
 *                user
 *
 *  Parameters  : BOOLEAN is_displayed_to_user
 *
 *  Returns     : void
 ******************************************************************************/
void ENGAPISystemSetWaitingRoomIsDisplayedToUser(BOOLEAN is_displayed_to_user);

/*******************************************************************************
 *  Function    : SYSTEM_HandleSystemKeyActionReboot
 *  Description : System key action handler for reboot.
 *
 *  Parameters  : None
 *
 *  Returns     : void
 ******************************************************************************/
STATUS SYSTEM_HandleSystemKeyActionReboot(void);

/*******************************************************************************
 *  Function    : ENGAPISystemProcessFactoryReset
 *  Description : Reset user settings and cache
 *
 *  Parameters  : None
 *
 *  Returns     : void
 ******************************************************************************/
STATUS ENGAPISystemProcessFactoryReset(void);

STATUS ENGAPISystemRegisterVwsEventStatus(_in_ BOOLEAN vws_event_status);

/*******************************************************************************
 *  Function    : ENGAPISystemSetSTBHouseholdId
 *  Description : Function to set household id
 *
 *  Parameters  : _in_ householdId -  STB household id
 *
 *  Returns     : SYSTEM_STATUS: SUCCESS or FAILURE
 ******************************************************************************/
STATUS ENGAPISystemSetSTBHouseholdId(const char* household_id);

/*******************************************************************************
 *  Function    : ENGAPISystemRegisterTMSHouseholdIdChangeHandler
 *  Description : Function to callback to handle householdid
 *
 *  Parameters  : _in_ callback -  Function to handle the new household id.
 *
 *  Returns     : SYSTEM_STATUS: SUCCESS or FAILURE
 ******************************************************************************/
void ENGAPISystemRegisterTMSHouseholdIdChangeHandler(_in_ HouseholdIDChangeTMSCallback callback);

/*******************************************************************************
 *  Function    : ENGAPISystemGetCommercialIconInfo
 *  Description : Function to get dynamic commercial icon details
 *
 *  Parameters  : _out_ commercial_icon_info
 *
 *  Returns     : SYSTEM_STATUS: SUCCESS or FAILURE
 ******************************************************************************/
STATUS ENGAPISystemGetCommercialIconInfo(SYSTEM_COMMERCIAL_ICON_INFO *commercial_icon_info);
/*******************************************************************************
 *  Function    : ENGAPISystemNotifyCommercialIconInfo
 *  Description : Function to Notify dynamic commercial icon info to EPG
 *
 *  Parameters  : none
 *
 *  Returns     : SYSTEM_STATUS: SUCCESS or FAILURE
 ******************************************************************************/
STATUS ENGAPISystemNotifyCommercialIconInfo(void);

#endif /* _SYSTEM_H_ */

