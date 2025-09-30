/**
 *  Copyright (c) Synamedia Limited 2020
 *
 *  P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 *  The copyright of this code and related documentation together with
 *  any other associated intellectual property rights are vested in
 *  Synamedia Limited and may not be used except in accordance with the terms
 *  of the licence that you have entered into with Synamedia Limited.
 *  Use of this material without an express license from Synamedia Limited
 *  shall be an infringement of copyright and any other intellectual
 *  property rights that may be incorporated with this material.
 */


#ifndef __AFMDEFINES_H__
#define __AFMDEFINES_H__

#include <stdint.h>
#include "xapp_helper_properties.h"
#include "xapp_helper.h"

/* Check if Atleast one Pre-Integrated OTT App is Enabled in defines.mk */
#if !defined(ENABLE_NETFLIX_PRE_INTEGRATED_OTT_APP) && !defined(ENABLE_YOUTUBE_PRE_INTEGRATED_OTT_APP) && !defined(ENABLE_PRIMEVIDEO_PRE_INTEGRATED_OTT_APP) && !defined(ENABLE_METRO_PRE_INTEGRATED_OTT_APP)
#error "Atleast one OTT APP has to Enabled in defines.mk"
#endif


#ifdef AFM_APP_PERFORMANCE_SYS_LOGS
#include <syslog.h>

#define qPerformanceDebug(fmt, rest...)    syslog(LOG_INFO, "MIL [%d],%s: " fmt, __LINE__, __FUNCTION__, ## rest)
#else
#define qPerformanceDebug(fmt, rest...)
#endif

/*
 *==================
 * AFMDefs
 *==================
 * This file defines list of common Enums, Macros & Structures used across various
 * Application Framework Manager Interfaces / Modules.
 */
namespace cmaf_appframeworkmgr {


    /*
     **************************************************************************
     * List of common Enums
     **************************************************************************
     */

    /**
     * @brief eAFM_Status, defines list of Method Return Status supported by App Framework Mgr.
     */
    typedef enum _AFM_Status {
        /* AFM Status starts from Arbituary value to Differentiate from Return Status of Other Modules */
        AFM_STATUS_SUCCESS  =   0xAAAA0000,
        AFM_STATUS_FAILED
    } eAFM_Status;


    /**
     * @brief eAFM_Init_Status, defines Initialization Status of App Framework Mgr.
     */
    typedef enum _AFM_Init_Status {
        AFM_NOT_INITIALIZED                         = 0x0,
        AFM_CONFIG_DATA_INITIALIZED                 = 0x1,
        AFM_OS_UTILS_INITIALIZED                    = 0x2,
        AFM_MSG_QUEUE_INITIALIZED                   = 0x4,
        AFM_TASK_INITIALIZED                        = 0x8,
        AFM_OS_RESOURCE_INITIALIZED                 = 0xE, //All the OS resources combined, like OS Utils, AFM Task MsgQ & AFM Task
        AFM_KEY_INTERFACE_INITIALIZED               = 0x10,
        AFM_APP_HELPER_INITIALIZED                  = 0x20,
        AFM_APPS_INITIALIZED                        = 0x40,
        AFM_SYS_STATUS_N_SETTINGS_INTF_INITIALIZED  = 0x80,
        AFM_DBUS_ADAPTOR_INITIALIZED                = 0x100,
        AFM_RPC_CLIENT_INITIALIZED                  = 0x200,
        AFM_DIAG_INTERFACE_INITIALIZED              = 0x400,
        AFM_APP_RESET_INTERFACE_INITIALIZED         = 0x800,
        AFM_VC_DBUS_CLIENT_INITIALIZED              = 0x1000,
        AFM_INITIALIZED                             = 0x1FFF // All the other status combined.
    } eAFM_Init_Status;


    /**
     * @brief eAFM_MsgQServerIndex, defines the Message Queue Index Supported
     *        by App Framework Mgr Interface.
     */
    typedef enum _AFM_MsgQServerIndex {
        AFM_TASK_MSQ_INDEX,
        AFM_SETTINGS_TASK_MSQ_INDEX,
        AFM_KEY_TASK_MSQ_INDEX,
        AFM_MAX_MSQ_INDEX
    } eAFM_MsgQServerIndex;


    /**
     * @brief eAFM_RequestType, defines the Request Type Supported
     *        by App Framework Mgr Interface.
     */
    typedef enum _AFM_RequestType {
        AFM_REQUEST_TYPE_INTENT,
        AFM_REQUEST_TYPE_DBUS,
        AFM_REQUEST_TYPE_HOTKEY
    } eAFM_RequestType;

    /**
     * @brief eAFM_AppPayloadType, defines the type of app payload data
     *        by App Framework Mgr Interface.
     */
    typedef enum _AFM_AppPayloadType {
        AFM_APP_PAYLOAD_TYPE_INVALID,
        AFM_APP_PAYLOAD_TYPE_DIAL_LAUNCH_PARAM_UPDATE,
        AFM_APP_PAYLOAD_TYPE_DISPLAY_MSG,
        AFM_APP_PAYLOAD_TYPE_DISPLAY_MSG_TIMEOUT,
        AFM_APP_PAYLOAD_TYPE_REMOVE_MSG,
        AFM_APP_PAYLOAD_TYPE_REMOVE_ALL_MSG,
        AFM_APP_PAYLOAD_TYPE_MAX
    } eAFM_AppPayloadType;

    /**
     * @brief eAFM_AppId, defines the list of Application Ids.
     */
    typedef enum _AFM_AppId {
        AFM_APP_ID_INVALID     = -1,
#ifdef ENABLE_NETFLIX_PRE_INTEGRATED_OTT_APP
        AFM_APP_ID_NETFLIX,
#endif

#ifdef ENABLE_YOUTUBE_PRE_INTEGRATED_OTT_APP
        AFM_APP_ID_YOUTUBE,
#endif

#ifdef ENABLE_PRIMEVIDEO_PRE_INTEGRATED_OTT_APP
        AFM_APP_ID_PRIMEVIDEO,
#endif

#ifdef ENABLE_METRO_PRE_INTEGRATED_OTT_APP
        AFM_APP_ID_METRO,
#endif

#ifdef ENABLE_SYSTEMUI_PRE_INTEGRATED_SYS_APP
        AFM_APP_ID_SYSTEMUI,
#endif

        AFM_APP_ID_MAX
    } eAFM_AppId;


    /**
     * @brief eAFM_AppState, defines the list of Application States.
     */
    typedef enum _AFM_AppState {
        AFM_APP_STATE_NOT_RUNNING,
        AFM_APP_STATE_LAUNCH_IN_PROGRESS,
        AFM_APP_STATE_RUNNING,
        AFM_APP_STATE_SUSPEND_IN_PROGESS,
        AFM_APP_STATE_SUSPENDED,
        AFM_APP_STATE_KILL_IN_PROGRESS
    } eAFM_AppState;


    /**
     * @brief eAFM_AppType, defines the Type of the Application like Pre-Integrated OTT/System App.
     */
    typedef enum _AFM_AppType {
        AFM_APP_TYPE_PREINT_OTT_APP = 0x1,
        AFM_APP_TYPE_PREINT_SYS_APP = 0x2
    } eAFM_AppType;


    /**
     * @brief eAFM_AppSubType, defines the Sub Type of the Application like Primary/Dependent/Background.
     */
    typedef enum _AFM_AppSubType {
        AFM_APP_SUB_TYPE_PRIMARY       = 0x1,
        AFM_APP_SUB_TYPE_DEPENDENT     = 0x2,
        AFM_APP_SUB_TYPE_BACKGROUND    = 0x4 //Future Use
    } eAFM_AppSubType;


    /**
     * @brief eAFM_AppInfoType, defines the Type of Info of the Application like Name/Version/MetaInfo/SuspendSupport.
     */
    typedef enum _AFM_AppInfoType {
        AFM_APP_INFO_TYPE_NAME,
        AFM_APP_INFO_TYPE_VERSION,
        AFM_APP_INFO_TYPE_METAINFO,
        AFM_APP_INFO_TYPE_SUSPEND_SUPPORT
    } eAFM_AppInfoType;


    /**
     * @brief eAFM_ExitReason, defines the list of Exit Reasons for Application.
     */
    typedef enum _AFM_ExitReason {
        AFM_APP_EXIT_REASON_RESERVED                 =     0,  //Reserved for Future Use.
        AFM_APP_EXIT_REASON_USER_KILL                =     1,  //User killed App using UI option for killing apps.
        AFM_APP_EXIT_REASON_USER_NAV                 =     2,  //User navigated away from App (RC key, etc.).
        AFM_APP_EXIT_REASON_DIAL_STOP                =     3,  //App Exited by DIAL 'stop/hide' command.
        AFM_APP_EXIT_REASON_LOW_RESOURCE             =     4,  //App Terminated due to Low Memory.
        AFM_APP_EXIT_REASON_LOW_POWER_STANDBY        =     5,  //Future Use - App is hidden when STB goes into low power standby.
        AFM_APP_EXIT_REASON_SCREENSAVER              =     6,  //Future Use - App is hidden when Screensaver is launched.
        AFM_APP_EXIT_REASON_SHUTDOWN                 =     7,  //Future Use - App is exited when the STB is shut down or rebooted.
        AFM_APP_EXIT_REASON_UNKNOWN_EXIT             =     8,  //App Crashed or Exit Reason cannot be determined.
        AFM_APP_EXIT_REASON_CRITICAL_SYSTEM_EXIT     =     9,  //App Exited due to Critical System Events (CA Error, Card Removed, etc).
        AFM_APP_EXIT_REASON_EX_SOFTWARE              =     10, //App terminated due to internal software error. App has to be restarted to Suspend State.
        AFM_APP_EXIT_REASON_EX_TEMPFAIL              =     11, //App terminated due to temporary failure. App has to be restarted to Active State.
        AFM_APP_EXIT_REASON_VOICE_ASSISTANCE_REQUEST =     12, //App terminated due to exit req initiated by voice assistance
        AFM_APP_EXIT_REASON_MAX
    } eAFM_ExitReason;


    /**
     * @brief eAFM_AppStateSwitchAction, defines the list of Application State Switch Actions.
     */
    typedef enum _AFM_AppStateSwitchAction {
        AFM_APP_STATE_SWITCH_INVALID,
        AFM_APP_STATE_SWITCH_PROCEED,
        AFM_APP_STATE_SWITCH_PEND
    } eAFM_AppStateSwitchAction;


    /**
     * @brief eAFM_KeyState, defines list of Key State.
     */
    typedef enum _AFM_KeyState {
        AFM_KEY_INVALID = -1,
        AFM_KEY_DOWN    = XAPP_KEY_STATE_DOWN,
        AFM_KEY_UP      = XAPP_KEY_STATE_UP,
        AFM_KEY_REPEAT
    } eAFM_KeyState;


    /**
     * @brief eAFM_Key_Number, defines List of Key Numbers 0-9.
     */
    typedef enum _AFM_Key_Number {
        AFM_KEY_NUMBER_INVALID              = -1,
        AFM_KEY_NUMBER_ZERO                 = 0,
        AFM_KEY_NUMBER_ONE                  = 1,
        AFM_KEY_NUMBER_TWO                  = 2,
        AFM_KEY_NUMBER_THREE                = 3,
        AFM_KEY_NUMBER_FOUR                 = 4,
        AFM_KEY_NUMBER_FIVE                 = 5,
        AFM_KEY_NUMBER_SIX                  = 6,
        AFM_KEY_NUMBER_SEVEN                = 7,
        AFM_KEY_NUMBER_EIGHT                = 8,
        AFM_KEY_NUMBER_NINE                 = 9,
        AFM_KEY_NUMBER_MAX                  = 10
    } eAFM_Key_Number;


    /**
     * @brief eAFM_SettingsIndex, defines the Settings Index Supported
     *        by App Framework Mgr Interface.
     */
    typedef enum _AFM_SettingsIndex {
        AFM_HDMI_AUDIO_OUTPUT_SETTING_IDX,
        AFM_SPDIF_AUDIO_OUTPUT_SETTING_IDX,
        AFM_HDMI_AUDIO_DELAY_IDX,
        AFM_SPDIF_AUDIO_DELAY_IDX,
        AFM_SYSTEM_VOLUME_SETTING_IDX,
        AFM_SYSTEM_MUTE_SETTING_IDX,
        AFM_VIDEO_RESOLUTION_SETTING_IDX,
        AFM_VIDEO_REFRESH_RATE_SETTING_IDX,
        AFM_VIDEO_OUTPUT_SETTING_IDX,
        AFM_VIDEO_ASPECT_RATIO_SETTING_IDX,
        AFM_VIDEO_TV_FORMAT_SETTING_IDX,
        AFM_UI_LANGUAGE_SETTING_IDX,
        AFM_COUNTRY_CODE_SETTING_IDX,
        AFM_NETWORK_TYPE_SETTING_IDX,
        AFM_MANUFACTURE_ID_SETTING_IDX,
        AFM_MODEL_ID_SETTING_IDX,
        AFM_HARDWARE_ID_SETTING_IDX,
        AFM_SMARTCARD_NUMBER_SETTING_IDX,
        AFM_FRIENDLY_NAME_SETTING_IDX,
        AFM_SOFTWARE_VERSION_SETTING_IDX,
        AFM_SMARTCARD_NUMBER_EX_SETTING_IDX,
        AFM_HOUSEHOLD_ID_SETTING_IDX,
        AFM_DEVICE_ID_SETTING_IDX,
        AFM_DEVICE_SERIAL_NUMBER_SETTING_IDX,
        AFM_CA_STB_ID_SETTING_IDX,
        AFM_MAX_SETTING_IDX
    } eAFM_SettingsIndex;


    /**
     * @brief eAFM_SysStatusNotifyId, defines the System Status Notification Id
     *        Supported by App Framework Mgr Interface.
     */
    typedef enum _AFM_SysStatusNotifyId {
        AFM_PRESENTATION_NOTIFICATION_ID,
        AFM_BROADCASTDATA_NOTIFICATION_ID,
        AFM_TDT_NOTIFICATION_ID,
        AFM_TOT_NOTIFICATION_ID,
        AFM_RECORD_NOTIFICATION_ID,
        AFM_CA_STATUS_NOTIFICATION_ID,
        AFM_CA_SYS_STATUS_NOTIFICATION_ID,
        AFM_DEV_INFO_NOTIFICATION_ID,
        AFM_PING_NOTIFICATION_ID,
        AFM_CONFLICT_NOTIFICATION_ID,
        AFM_INTERACTIVE_NOTIFICATION_ID,
        AFM_MGW_NOTIFICATION_ID,
        AFM_WIFI_NOTIFICATION_ID,
        AFM_NETWORK_NOTIFICATION_ID,
        AFM_NWM_NOTIFICATION_ID,
        AFM_AUTOSTANDBY_NOTIFICATION_ID,
        AFM_BLUETOOTH_NOTIFICATION_ID,
        AFM_SIGNAL_QUALITY_NOTIFICATION_ID,
        AFM_SIGNAL_STATUS_NOTIFICATION_ID,
        AFM_MGW_SYS_STATE_NOTIFICATION_ID,
        AFM_DEV_THERMAL_STATE_NOTIFICATION_ID,
        AFM_SYS_STATE_NOTIFICATION_ID,
        AFM_DEVICE_CONNECTION_STATUS_NOTIFICATION_ID,
        AFM_DISK_STATUS_NOTIFICATION_ID,
        AFM_REMINDER_NOTIFICATION_ID,
        AFM_CUSTOMER_INFO_NOTIFICATION_ID,
        AFM_MAX_NOTIFICATION_ID
    } eAFM_SysStatusNotifyId;


    /**
     * @brief eAFM_MsgQ_Priority, defines list of Message Queue Priority
     *        supported by App Framework Mgr.
     */
    typedef enum _AFM_MsgQ_Priority {
        AFM_MSGQ_PRIO_LOW      = 0,
        AFM_MSGQ_PRIO_DEFAULT  = AFM_MSGQ_PRIO_LOW,
        AFM_MSGQ_PRIO_MEDIUM,
        AFM_MSGQ_PRIO_HIGH,
        AFM_MSGQ_PRIO_CRITICAL,
        AFM_MSGQ_PRIO_MAX      = 31 //Max Priority as per POSIX.1-2001
    } eAFM_MsgQ_Priority;


    /**
     * @brief eAFM_Event, defines list of Events handled by App Framework Mgr Task.
     */
    typedef enum _AFM_Event {
        AFM_EVENT_REPORT_STB_SETTINGS_CHANGE,
        AFM_EVENT_BOOTUP_STB_SETTINGS_ACQUIRE_COMPLETE,
        AFM_EVENT_REPORT_APP_SETTINGS_CHANGE,
        AFM_EVENT_HANDLE_SYSTEM_STATUS_NOTIFICATION,
        AFM_EVENT_START_APP,
        AFM_EVENT_SEND_APP_PAYLOAD,
        AFM_EVENT_STOP_APP,
        AFM_EVENT_SUSPEND_APPS_ON_BOOTUP,
        AFM_EVENT_LOW_RESOURCE_RESOLVED,
        AFM_EVENT_APP_STATE_CHANGE_ACK,
        AFM_EVENT_HANDLE_RCU_KEY,
        AFM_EVENT_RESET_APPS,
        AFM_EVENT_RESET_APP_ACK,
        AFM_EVENT_HANDLE_PROVISION_STATUS_NOTIFICATION,
        AFM_EVENT_SYSTEM_REQUEST,
        AFM_EVENT_HANDLE_VC_NOTIFICATION
    } eAFM_Event;


    /**
     * @brief eAFM_AppResetMode, defines all Apps Reset Mode
     * Future Use: AFM_APP_RESET_MODE_PARTIALLY
     */
    typedef enum _AFM_AppResetMode {
        AFM_APP_RESET_MODE_INVALID,
        AFM_APP_RESET_MODE_FULL,
        AFM_APP_RESET_MODE_PARTIALLY
    } eAFM_AppResetMode;


    /**
     * @brief eAFM_CASysStatusInfoType, defines all CA status types.
     */
    typedef enum _AFM_CASysStatusInfoType {
        AFM_CA_SYS_STATUS_INFO_TYPE_INVALID,
        AFM_CA_SYS_STATUS_INFO_TYPE_CARD,
        AFM_CA_SYS_STATUS_INFO_TYPE_AUTH,
        AFM_CA_SYS_STATUS_INFO_TYPE_PERSONAL_BITS
    } eAFM_CASysStatusInfoType;


    /**
     * @brief eAFM_AppLaunchDenialReason, defines list of Events handled by App Framework Mgr Task.h
     */
    typedef enum _AFM_AppLaunchDenialReason
    {
        AFM_APP_LAUNCH_DENIAL_REASON_NONE                                   = 0,
        AFM_APP_LAUNCH_DENIAL_REASON_UNKNOWN,
        AFM_APP_LAUNCH_DENIAL_REASON_UNAUTHORIZED,
        AFM_APP_LAUNCH_DENIAL_REASON_NON_COMPATIBLE,
        AFM_APP_LAUNCH_DENIAL_REASON_PROV_NOT_READY,
        AFM_APP_LAUNCH_DENIAL_REASON_PROV_UPDATE_NOT_READY,
        AFM_APP_LAUNCH_DENIAL_REASON_PROV_IN_PROGRESS,
        AFM_APP_LAUNCH_DENIAL_REASON_PROV_UPDATE_IN_PROGRESS,
        AFM_APP_LAUNCH_DENIAL_REASON_PROV_ABOUT_TO_START,
        AFM_APP_LAUNCH_DENIAL_REASON_PROV_UPDATE_ABOUT_TO_START,
        AFM_APP_LAUNCH_DENIAL_REASON_CA_MSG_INSERT_CARD,
        AFM_APP_LAUNCH_DENIAL_REASON_CA_MSG_CARD_INVALID,
        AFM_APP_LAUNCH_DENIAL_REASON_CA_MSG_CARD_NOT_AUTHORISED,
        AFM_APP_LAUNCH_DENIAL_REASON_CA_MSG_SECURITY_PROBLEM,
        AFM_APP_LAUNCH_DENIAL_REASON_CA_MSG_WRONG_VIEWING_CARD,
        AFM_APP_LAUNCH_DENIAL_REASON_CA_MSG_USE_NEW_CARD,
        AFM_APP_LAUNCH_DENIAL_REASON_CA_MSG_SPECIAL,
        AFM_APP_LAUNCH_DENIAL_REASON_CA_MSG_WRONG_CARD_TYPE,
        AFM_APP_LAUNCH_DENIAL_REASON_CA_MSG_CARD_BLACKEDOUT,
        AFM_APP_LAUNCH_DENIAL_REASON_COMMERCIAL_STB,
        AFM_APP_LAUNCH_DENIAL_REASON_PARTIAL_DISCONNECT,
        AFM_APP_LAUNCH_DENIAL_REASON_APP_NOT_AVAILABLE,
        AFM_APP_LAUNCH_DENIAL_REASON_SOFTWARE_UPDATE_REQUIRED,
        AFM_APP_LAUNCH_DENIAL_REASON_APP_NOT_AVAILABLE_SOFTWARE_UPDATE_REQUIRED,
        AFM_APP_LAUNCH_DENIAL_REASON_SYSTEM_TIME_NOT_VALID
    } eAFM_AppLaunchDenialReason;

    /*
     **************************************************************************
     * List of common Macros
     **************************************************************************
     */

    /**
     * @brief AFM_PROCESS_NAME, defines Process Name for App Framework Manager.
     */
    #define AFM_PROCESS_NAME                        "AFM"

    /**
     * @brief AFM_MAX_APP_LAUNCH_PARAM_SIZE, defines maximum limit for Application
     *        Launch Param. DIAL requires max 4K. Another 512 is allowed for App Parameters.
     */
#ifndef AFM_MAX_APP_LAUNCH_PARAM_SIZE
    #define AFM_MAX_APP_LAUNCH_PARAM_SIZE       ((4 * 1024) + 512)
#endif

    /**
     * @brief AFM_MAX_SEND_APP_PAYLOAD_SIZE  defines maximum limit for application updated
     * launch param including '\0' character
     * based on current use only launch param data will be sent as additional payload to app
     * Future is we need to change the size as per requirements
     */
    #define AFM_MAX_SEND_APP_PAYLOAD_SIZE       (AFM_MAX_APP_LAUNCH_PARAM_SIZE)

    /**
     * @brief AFM_MAX_TASK_NAME_SIZE, defines maximum limit for Task Name including '\0' character.
     */
    #define AFM_MAX_TASK_NAME_SIZE                  16

    /**
     * @brief AFM_MAX_MSGQ_NAME_SIZE, defines maximum limit for Msg Queue Name including '\0' character.
     *        Posix message queue max name length - NAME_MAX (i.e., 255) characters.
     *        Make sure it never exceeds.
     */
    #define AFM_MAX_MSGQ_NAME_SIZE                  64

    /**
     * @brief AFM_MAX_MSGQ_BUF_SIZE, defines maximum limit for Msg Queue Buffer Size.
     *        DIAL data has a maximum limit of 4K. So setting max limit as 4.5K.
     */
    #define AFM_MAX_MSGQ_BUF_SIZE                   (AFM_MAX_APP_LAUNCH_PARAM_SIZE + 512)

    /**
     * @brief AFM_MAX_MSGQ_COUNT, defines maximum limit for Messages in the Queue.
     */
    #define AFM_MAX_MSGQ_COUNT                      50

    /**
     * @brief AFM_MAX_SYS_SETTING_NAME_SIZE, defines maximum limit for System Setting Name.
     */
    #define AFM_MAX_SYS_SETTING_NAME_SIZE           100

    /**
     * @brief AFM_MAX_SYS_SETTING_VALUE_SIZE, defines maximum limit for System Setting Value.
     */
    #define AFM_MAX_SYS_SETTING_VALUE_SIZE          100

    /**
     * @brief AFM_MAX_SYS_SETTING, defines maximum number of System Setting.
     */
    #define AFM_MAX_SYS_SETTING                     20

    /**
     * @brief AFM_MAX_NOTIFICATION_TYPE_SIZE, defines maximum limit for Notification Type.
     */
    #define AFM_MAX_NOTIFICATION_TYPE_SIZE          50

    /**
     * @brief AFM_MAX_NOTIFICATION_STATUS_SIZE, defines maximum limit for Notification Status.
     */
    #define AFM_MAX_NOTIFICATION_STATUS_SIZE        50

    /**
     * @brief AFM_MAX_RECORD_STATUS_REASON_SIZE, defines maximum limit for Recording Status Reason.
     */
    #define AFM_MAX_RECORD_STATUS_REASON_SIZE       20

    /**
     * @brief AFM_MAX_RECORD_CONTENT_ID_SIZE, defines maximum limit for Recording Content Id.
     */
    #define AFM_MAX_RECORD_CONTENT_ID_SIZE          50

    /**
     * @brief AFM_MAX_CA_STATUS_MESSAGE_SIZE, defines maximum limit for CA Status Message.
     */
    #define AFM_MAX_CA_STATUS_MESSAGE_SIZE          128

    /**
     * @brief AFM_MAX_CA_SYS_STATUS_EVENT_SIZE, defines maximum limit for CA System Status Event.
     */
    #define AFM_MAX_CA_SYS_STATUS_EVENT_SIZE        50

    /**
     * @brief AFM_MAX_CA_SYS_STATUS_MESSAGE_SIZE, defines maximum limit for CA System Status Message.
     */
    #define AFM_MAX_CA_SYS_STATUS_MESSAGE_SIZE      128

    /**
     * @brief AFM_MAX_CA_PERSONAL_BIT_TYPE_SIZE, defines maximum limit for Personal bit types.
     */

    #define AFM_MAX_CA_PERSONAL_BIT_TYPE_SIZE        50

    /**
     * @brief AFM_MAX_DEV_INFO_SIZE, defines maximum limit for Device Info.
     */
    #define AFM_MAX_DEV_INFO_SIZE                   50

    /**
     * @brief AFM_MAX_PING_INFO_SIZE, defines maximum limit for Ping Status Info.
     */
    #define AFM_MAX_PING_INFO_SIZE                  50

    /**
     * @brief AFM_MAX_CONFLICT_INITIATOR_SIZE, defines maximum limit for Conflict Initiator Size.
     */
    #define AFM_MAX_CONFLICT_INITIATOR_SIZE         50

    /**
     * @brief AFM_MAX_CONFLICT_ITEMS_SIZE, defines maximum limit for Conflict Item Size.
     */
    #define AFM_MAX_CONFLICT_ITEMS_SIZE             50

    /**
     * @brief AFM_MAX_CONFLICT_ITEMS, defines maximum no of conflict Items.
     */
    #define AFM_MAX_CONFLICT_ITEMS                  10

    /**
     * @brief AFM_MAX_IAPP_URL_SIZE, defines maximum limit for Interactive App URL.
     */
    #define AFM_MAX_IAPP_URL_SIZE                   256

    /**
     * @brief AFM_MAX_ DEV_DISP_NAME_SIZE, defines maximum limit for Device Display Name.
     */
    #define AFM_MAX_DEV_DISP_NAME_SIZE              256

    /**
     * @brief AFM_MAX_ DEV_ID_SIZE, defines maximum limit for Device Id.
     */
    #define AFM_MAX_DEV_ID_SIZE                     36

    /**
     * @brief AFM_MAX_WIFI_INFO_SIZE, defines maximum limit for Wifi Notification Info.
     */
    #define AFM_MAX_WIFI_INFO_SIZE                  64

    /**
     * @brief AFM_MAX_WIFI_AP_ID_SIZE, defines maximum limit for Wifi Access Point Id.
     */
    #define AFM_MAX_WIFI_AP_ID_SIZE                 32

    /**
     * @brief AFM_MAX_WIFI_NOTIFICATION_TYPE_SIZE, defines maximum limit for Wifi Notification Type.
     */
    #define AFM_MAX_WIFI_SSID_SIZE                  33

    /**
     * @brief AFM_MAX_NW_INTERFACE_ID_SIZE, defines maximum limit for Network Interface Id.
     */
    #define AFM_MAX_NW_INTERFACE_ID_SIZE            32

    /**
     * @brief AFM_MAX_NWM_ERROR_CODE_SIZE, defines maximum limit for NWM Connection Error Code.
     */
    #define AFM_MAX_NWM_ERROR_CODE_SIZE             16

    /**
     * @brief AFM_MAX_NWM_ERROR_DESC_SIZE, defines maximum limit for NWM Connection Error Description.
     */
    #define AFM_MAX_NWM_ERROR_DESC_SIZE             64

    /**
     * @brief AFM_MAX_TUNER_ID_SIZE, defines maximum limit for Tuner Id.
     */
    #define AFM_MAX_TUNER_ID_SIZE                   8

    /**
     * @brief AFM_MAX_SIGNAL_QUALITY_INFO_SIZE, defines maximum limit for Signal Quality Info.
     */
    #define AFM_MAX_SIGNAL_QUALITY_INFO_SIZE        20

    /**
     * @brief AFM_MAX_TUNER_LOCK_STATUS_SIZE, defines maximum limit for Tuner Lock Status.
     */
    #define AFM_MAX_TUNER_LOCK_STATUS_SIZE          16

    /**
     * @brief AFM_MAX_BT_HANDLE_SIZE, defines maximum limit for Bluetooth Handle.
     */
    #define AFM_MAX_BT_HANDLE_SIZE                  20

    /**
     * @brief AFM_MAX_BT_HANDLE_SIZE, defines maximum limit for Bluetooth Handle.
     */
    #define AFM_MAX_BT_DEV_DISCOVER_INFO_SIZE       64

    /**
     * @brief AFM_MAX_BT_HANDLE_SIZE, defines maximum limit for Bluetooth Handle.
     */
    #define AFM_MAX_BT_DEV_DISCOVER_STATUS_SIZE     20

    /**
     * @brief AFM_MAX_BT_SCAN_ID_SIZE, defines maximum limit for Bluetooth Scan Id.
     */
    #define AFM_MAX_BT_SCAN_ID_SIZE                 20

    /**
     * @brief AFM_MAX_BT_SCAN_DEV_NOS_SIZE, defines maximum limit for No of Bluetooth Devices Scanned.
     */
    #define AFM_MAX_BT_SCAN_DEV_NOS_SIZE            20

    /**
     * @brief AFM_MAX_DISK_STATUS, defines maximum no of DISK  status Items.
     */
    #define AFM_MAX_DISK_STATUS                     2

    /**
     * @brief AFM_MAX_VC_NOTIFICATION_INFO_SIZE, defines max size of Data notified from VC(voice controler)
     * ToDo: Increase this value to 4K, when the support for passing parameters to running app required
     */
    #define AFM_MAX_VC_NOTIFICATION_INFO_SIZE       256


#ifndef AFM_CONTENT_IDENTIFIER_MAX_LEN
    /**
     * @brief AFM_CONTENT_IDENTIFIER_MAX_LEN, defines maximum length of content id of reminder event if not defined.
     */
     #define AFM_CONTENT_IDENTIFIER_MAX_LEN         256
#endif


#ifdef ENABLE_NETFLIX_PRE_INTEGRATED_OTT_APP
    /**
     * @brief AFM_OTT_APP_NAME_NETFLIX, defines OTT App Name for Netflix.
     */
    #define AFM_OTT_APP_NAME_NETFLIX                XAPP_NAME_NETFLIX
#endif

#ifdef ENABLE_YOUTUBE_PRE_INTEGRATED_OTT_APP
    /**
     * @brief AFM_OTT_APP_NAME_YOUTUBE, defines OTT App Name for Youtube.
     */
    #define AFM_OTT_APP_NAME_YOUTUBE                XAPP_NAME_YOUTUBE
#endif

#ifdef ENABLE_PRIMEVIDEO_PRE_INTEGRATED_OTT_APP
    /**
     * @brief AFM_OTT_APP_NAME_PRIMEVIDEO, defines OTT App Name for PrimeVideo.
     */
    #define AFM_OTT_APP_NAME_PRIMEVIDEO             XAPP_NAME_AMAZON_PRIME
#endif

#ifdef ENABLE_METRO_PRE_INTEGRATED_OTT_APP
    /**
     * @brief AFM_OTT_APP_NAME_METRO, defines OTT App Name for Metro.
     * Metro is Browser App.
     */
    #define AFM_OTT_APP_NAME_METRO                  XAPP_NAME_METRO
#endif

#ifdef ENABLE_SYSTEMUI_PRE_INTEGRATED_SYS_APP
    /**
     * @brief AFM_SYS_APP_NAME_SYSTEMUI, defines Sys App Name for System UI.
     */
    #define AFM_SYS_APP_NAME_SYSTEMUI               XAPP_NAME_VOLUME
#endif

    /**
     * @brief AFM_MAX_PROVISION_STATUS_SIZE, defines maximum limit for Provision status including '\0' character.
     *        Make sure it never exceeds.
     */
    #define AFM_MAX_PROVISION_STATUS_SIZE                  64

    /**
     * @brief AFM_MAX_PROVISION_ERROR_CODE_SIZE, defines maximum limit for error code including '\0' character.
     *        Make sure it never exceeds.
     */
    #define AFM_MAX_PROVISION_ERROR_CODE_SIZE              64

    /**
     * @brief AFM_MAX_CUSTOMER_INFO_STRING_SIZE, defines maximum limit for customer info string including '\0' character.
     *        Make sure it never exceeds.
     */
    #define AFM_MAX_CUSTOMER_INFO_STRING_SIZE              24

    /**
     * @brief AFM_SYSTEM_REQUEST_MAX_REQ_TYPE_SIZE, defines maximum limit for request type string including '\0' character.
     *        Make sure it never exceeds.
     */
    #define AFM_SYSTEM_REQUEST_MAX_REQ_TYPE_SIZE           (64)

    /**
     * @brief AFM_SYSTEM_REQUEST_MAX_REQ_INFO_SIZE, defines maximum limit for request info string including '\0' character.
     *        Make sure it never exceeds.
     */
    #define AFM_SYSTEM_REQUEST_MAX_REQ_INFO_SIZE           (64)

    /**
     * @brief AFM_PERSONAL_BITS_MAX, defines maximum Personal bits supported.
     */
    #define AFM_PERSONAL_BITS_MAX 2

    /**
     * @brief AFM_DEFAULT_MAX_NO_OF_OTT_XAPPS_ALIVE, defines Max Num of OTT XApps for Alive[Running/Suspended State].
     */
    #define AFM_DEFAULT_MAX_NUM_OF_OTT_XAPPS_ALIVE           1

    /**
     * @brief AFM_SETTINGS_ID_MAP, defines Mapper between Settings Name & Settings ID Value.
     */
    #define AFM_SETTINGS_ID_MAP                                                     \
        {                                                                           \
            { "hdmiAudioPref",               AFM_HDMI_AUDIO_OUTPUT_SETTING_IDX      },   \
            { "spdifAudioPref",              AFM_SPDIF_AUDIO_OUTPUT_SETTING_IDX     },   \
            { "hdmiAudioDelay",              AFM_HDMI_AUDIO_DELAY_IDX               },   \
            { "spdifAudioDelay",             AFM_SPDIF_AUDIO_DELAY_IDX              },   \
            { "volumeLevel",                 AFM_SYSTEM_VOLUME_SETTING_IDX          },   \
            { "muteState",                   AFM_SYSTEM_MUTE_SETTING_IDX            },   \
            { "displayResolution",           AFM_VIDEO_RESOLUTION_SETTING_IDX       },   \
            { "videoRefreshRate",            AFM_VIDEO_REFRESH_RATE_SETTING_IDX     },   \
            { "videoOutput",                 AFM_VIDEO_OUTPUT_SETTING_IDX           },   \
            { "videoAspectRatio",            AFM_VIDEO_ASPECT_RATIO_SETTING_IDX     },   \
            { "videoTvFormat",               AFM_VIDEO_TV_FORMAT_SETTING_IDX        },   \
            { "langCode",                    AFM_UI_LANGUAGE_SETTING_IDX            },   \
            { "countryCode",                 AFM_COUNTRY_CODE_SETTING_IDX           },   \
            { "networkType",                 AFM_NETWORK_TYPE_SETTING_IDX           },   \
            { "manufacturerId",              AFM_MANUFACTURE_ID_SETTING_IDX         },   \
            { "modelId",                     AFM_MODEL_ID_SETTING_IDX               },   \
            { "hardwareId",                  AFM_HARDWARE_ID_SETTING_IDX            },   \
            { "smartCardNumber",             AFM_SMARTCARD_NUMBER_SETTING_IDX       },   \
            { "smartCardNumberEx",           AFM_SMARTCARD_NUMBER_EX_SETTING_IDX    },   \
            { "friendlyName",                AFM_FRIENDLY_NAME_SETTING_IDX          },   \
            { "softwareVersion",             AFM_SOFTWARE_VERSION_SETTING_IDX       },   \
            { "householdId",                 AFM_HOUSEHOLD_ID_SETTING_IDX           },   \
            { "deviceId",                    AFM_DEVICE_ID_SETTING_IDX              },   \
            { "deviceSerialNumber",          AFM_DEVICE_SERIAL_NUMBER_SETTING_IDX   },   \
            { "caStbId",                     AFM_CA_STB_ID_SETTING_IDX              }   \
        };

    /**
     * @brief AFM_SYSTEM_STATUS_NOTIFY_ID_MAP, defines Mapper between System Status Name
     *        & System Status Notification ID Value.
     */
    #define AFM_SYSTEM_STATUS_NOTIFY_ID_MAP                                         \
        {                                                                           \
            { "Presentation",           AFM_PRESENTATION_NOTIFICATION_ID       },   \
            { "BroadcastData",          AFM_BROADCASTDATA_NOTIFICATION_ID      },   \
            { "TDT",                    AFM_TDT_NOTIFICATION_ID                },   \
            { "TOT",                    AFM_TOT_NOTIFICATION_ID                },   \
            { "Recording",              AFM_RECORD_NOTIFICATION_ID             },   \
            { "CaStatus",               AFM_CA_STATUS_NOTIFICATION_ID          },   \
            { "CaSysStatus",            AFM_CA_SYS_STATUS_NOTIFICATION_ID      },   \
            { "DevInfo",                AFM_DEV_INFO_NOTIFICATION_ID           },   \
            { "Ping",                   AFM_PING_NOTIFICATION_ID               },   \
            { "Conflict",               AFM_CONFLICT_NOTIFICATION_ID           },   \
            { "Interactive",            AFM_INTERACTIVE_NOTIFICATION_ID        },   \
            { "MediaGateWay",           AFM_MGW_NOTIFICATION_ID                },   \
            { "Wifi",                   AFM_WIFI_NOTIFICATION_ID               },   \
            { "Network",                AFM_NETWORK_NOTIFICATION_ID            },   \
            { "NWM",                    AFM_NWM_NOTIFICATION_ID,               },   \
            { "AutoStandby",            AFM_AUTOSTANDBY_NOTIFICATION_ID        },   \
            { "Bluetooth",              AFM_BLUETOOTH_NOTIFICATION_ID          },   \
            { "SignalQuality",          AFM_SIGNAL_QUALITY_NOTIFICATION_ID     },   \
            { "SignalStatus",           AFM_SIGNAL_STATUS_NOTIFICATION_ID      },   \
            { "MgwSysState",            AFM_MGW_SYS_STATE_NOTIFICATION_ID      },   \
            { "DevThermal",             AFM_DEV_THERMAL_STATE_NOTIFICATION_ID  },   \
            { "SysState",               AFM_SYS_STATE_NOTIFICATION_ID          },   \
            { "Reminder",               AFM_REMINDER_NOTIFICATION_ID           },   \
            { "CustomerInfo",           AFM_CUSTOMER_INFO_NOTIFICATION_ID      }    \
        };

    /**
     * @brief AFM_SYSTEM_STATUS_ACTION_IGNORE, defines System Status Action - Ignore
     */
    #define AFM_SYSTEM_STATUS_ACTION_IGNORE                 "Ignore"

    /**
     * @brief AFM_SYSTEM_STATUS_ACTION_EXIT, defines System Status Action - Exit
     */
    #define AFM_SYSTEM_STATUS_ACTION_EXIT                   "Exit"

    /**
     * @brief AFM_DIAL_PORT, defines Port Value used for DIAL Protocol.
     * @TODO - This is used to created additionalDataUrl. This macro is not required
     *         as additionalDataUrl has to finally come from Dial Service.
     */
    #define AFM_DIAL_PORT                                   "56789"

    /**
     * @brief AFM_PROVISION_STATUS_OK, defines Provision Status - ok
     */
    #define AFM_PROVISION_STATUS_OK "ok"

    /**
     * @brief AFM_PROVISION_STATUS_NOT_OK, defines Provision Status - notOk
     */
    #define AFM_PROVISION_STATUS_NOT_OK "notOk"

    /**
     * @brief AFM_PROVISION_STATUS_STARTING, defines Provision Status - starting
     */
    #define AFM_PROVISION_STATUS_STARTING "starting"


    /* Intent Action List */
#define INTENT_ACTION_LAUNCH_AFM "http://www.cisco.com/launchafm"

#ifdef ENABLE_NETFLIX_PRE_INTEGRATED_OTT_APP
#define INTENT_ACTION_LAUNCH_NETFLIX "http://www.cisco.com/launchnetflixapp"
#endif

#ifdef ENABLE_YOUTUBE_PRE_INTEGRATED_OTT_APP
#define INTENT_ACTION_LAUNCH_YOUTUBE "http://www.cisco.com/launchyoutubeapp"
#endif

#ifdef ENABLE_PRIMEVIDEO_PRE_INTEGRATED_OTT_APP
#define INTENT_ACTION_LAUNCH_PRIMEVIDEO "http://www.cisco.com/launchprimevideoapp"
#endif

#ifdef ENABLE_METRO_PRE_INTEGRATED_OTT_APP
#define INTENT_ACTION_LAUNCH_WPEBROWSER "http://www.cisco.com/launchwpebrowserapp"
#endif

    /* Intent Type Supported */
#define INTENT_TYPE_TEXT_URI "text/uri-list"


    /* Pin validation error strings */
    #define AFM_VERIFY_PIN_STATUS_WRONG_PIN           "WRONG_PIN"
    #define AFM_VERIFY_PIN_STATUS_PIN_LOCKED          "PIN_LOCKED"
    #define AFM_VERIFY_PIN_STATUS_INVALID_PIN_TYPE    "INVALID_PIN_TYPE"
    #define AFM_VERIFY_PIN_STATUS_LOCK_NOT_SUPPORTED  "LOCK_NOT_SUPPORTED"
    #define AFM_VERIFY_PIN_NOT_OK                     "NOT_OK"
    #define AFM_VERIFY_PIN_SUCCESS                    "OK"
    #define AFM_VERIFY_PIN_UNKNOWN_ERROR              "UNKNOWN_ERROR"

    /**
     * @brief AFM_STRINGIFY, defines Macro that Stringifies given Pre-Processor Value.
     * Refer - https://gcc.gnu.org/onlinedocs/gcc-4.8.5/cpp/Stringification.html
     */
    #define AFM_STRINGIFY(VALUE)                                    AFM_STRINGIFY_UTIL(VALUE)
    #define AFM_STRINGIFY_UTIL(VALUE)                               #VALUE

    /*
     **************************************************************************
     * List of common Structures
     **************************************************************************
     */

    /**
     * @brief tAFM_AppStateInfo, defines the App State Info
     *        used by App Framework Mgr Task.
     */
    typedef struct _AFM_AppStateInfo {
        eAFM_AppId      m_appId;        //Application Id
        eAFM_AppState   m_appStateReq;  //Application State to be Changed into.

        bool operator==(const _AFM_AppStateInfo& other) const
        {
            return m_appId == other.m_appId && m_appStateReq == other.m_appStateReq;
        }
    } tAFM_AppStateInfo;


    /**
     * @brief tAFM_AppStateChangeInfo, defines the App State Change Info used by App Framework Mgr Task.
     */
    typedef struct _AFM_AppStateChangeInfo {
        tAFM_AppStateInfo       m_appStateInfo;
        QString                 m_appStateChangeMeta; //Value of App Launch Param
        eAFM_ExitReason         m_exitReason; //Exit Reason in case of suspend or exit
        bool                    m_isAppStateChangeStarted; //Flag indicating App State Change Started/Not.
    } tAFM_AppStateChangeInfo;


    /**
     * @brief tAFM_AppStartEventInfo, defines the Application
     *        Start Event Info Data passed to App Framework Mgr Task.
     */
    typedef struct _AFM_AppStartEventInfo {
        eAFM_AppId       m_appId;       //Application Id
        char             m_launchParam[AFM_MAX_APP_LAUNCH_PARAM_SIZE];   //Value of Pre-Integrated OTT App Launch Param
        eAFM_RequestType m_requestType; //Type of Request Sent to AFM
    } tAFM_AppStartEventInfo;

    /**
     * @brief tAFM_AppPayloadEventInfo, defines the Application id, Payload Type
     *        and Payload data info passed to App Framework Mgr Task.
     */
    typedef struct _AFM_AppPayloadEventInfo {
        eAFM_AppId          m_appId;       //Application Id
        eAFM_AppPayloadType m_appPayloadType; //Type of Payload Sent to AFM
        char m_appPayload [AFM_MAX_SEND_APP_PAYLOAD_SIZE]; //Value of App Payload(Updated Launch Param)
    } tAFM_AppPayloadEventInfo;

    /**
     * @brief tAFM_AppStopEventInfo, defines the Application
     *        Stop Event Info Data passed to App Framework Mgr Task.
     */
    typedef struct _AFM_AppStopEventInfo {
        eAFM_AppId       m_appId;       //Application Id
        eAFM_AppState    m_appStateReq; //Application Exit State Suspended/Killed
        eAFM_ExitReason  m_exitReason;  //Value of App Exit Reason
        eAFM_RequestType m_requestType; //Type of Request Sent to AFM
    } tAFM_AppStopEventInfo;


    /**
     * @brief tAFM_AppStateChangeAckInfo, defines the Application
     *        State Change Ack Info Data passed to App Framework Mgr Task.
     */
    typedef struct _AFM_AppStateChangeAckInfo {
        eAFM_AppId      m_appId;        //Application Id, whose State is changed
        eAFM_AppState   m_appStateAck;  //Application State Acknowledged.
        eAFM_ExitReason m_exitReason;   //Value of App Exit Reason
    } tAFM_AppStateChangeAckInfo;


    /**
     * @brief tAFM_KeyEventInfo, defines the Key Event Info Data passed
     *        to App Framework Mgr Task.
     */
    typedef struct _AFM_KeyEventInfo {
        uint32_t      m_keyId;    //Key Identifier (HDI Key Code)
        eAFM_KeyState m_keyState; //Key State - up, down or repeat
    } tAFM_KeyEventInfo;


    /**
     * @brief tAFM_STBSettingChangeEventInfo, defines the Event Info of STB Settings Change
     *        reported to App Framework Mgr Task.
     */
    typedef struct _AFM_STBSettingChangeEventInfo {
        char  m_settingsName[AFM_MAX_SYS_SETTING_NAME_SIZE];    //Name of the Settings Changed
        char  m_settingsValue[AFM_MAX_SYS_SETTING_VALUE_SIZE];  //Value of the Settings Changed
    } tAFM_STBSettingChangeEventInfo;


    /**
     * @brief _AFM_AppSettingChangeEventInfo, defines the Event Info of App Settings Change
     *        reported to App Framework Mgr Task.
     */
    typedef struct _AFM_AppSettingChangeEventInfo {
        eAFM_AppId  m_appId;    //Application Id, whose Settings is updated
        char        m_settingsName[AFM_MAX_SYS_SETTING_NAME_SIZE];    //Name of the Settings Updated
        char        m_settingsValue[AFM_MAX_SYS_SETTING_VALUE_SIZE];  //Value of the Settings Updated
    } tAFM_AppSettingChangeEventInfo;


    /**
     * @brief tAFM_PresentationInfo, defines the Presentation System Notification
     *        Event Info Data passed to App Framework Mgr Task.
     */
    typedef struct _AFM_PresentationInfo {
        char m_presentationStatus[AFM_MAX_NOTIFICATION_STATUS_SIZE];
    } tAFM_PresentationInfo;


    /**
     * @brief tAFM_BroadcastDataInfo, defines the Broadcast Data System Notification
     *        Event Info Data passed to App Framework Mgr Task.
     */
    typedef struct _AFM_BroadcastDataInfo {
        char m_broadcastDataType[AFM_MAX_NOTIFICATION_TYPE_SIZE];
        char m_broadcastDataStatus[AFM_MAX_NOTIFICATION_STATUS_SIZE];
    } tAFM_BroadcastDataInfo;


    /**
     * @brief tAFM_TDTInfo, defines the TDT System Notification Event Info Data
     *        passed to App Framework Mgr Task.
     */
    typedef struct _AFM_TDTInfo {
        char m_tdtStatus[AFM_MAX_NOTIFICATION_STATUS_SIZE];
    } tAFM_TDTInfo;


    /**
     * @brief tAFM_TOTInfo, defines the TOT System Notification Event Info Data
     *        passed to App Framework Mgr Task.
     */
    typedef struct _AFM_TOTInfo {
        int m_tdtOffset;
    } tAFM_TOTInfo;


    /**
     * @brief tAFM_RecordInfo, defines the Record Status System Notification Event
     *        Info Data passed to App Framework Mgr Task.
     */
    typedef struct _AFM_RecordInfo {
        char m_recordStatus[AFM_MAX_NOTIFICATION_STATUS_SIZE];
        char m_recordStatusReason[AFM_MAX_RECORD_STATUS_REASON_SIZE];
        char m_contentId[AFM_MAX_RECORD_CONTENT_ID_SIZE];
    } tAFM_RecordInfo;


    /**
     * @brief tAFM_CAStatusInfo, defines the CA Status Notification Event Info Data
     *        passed to App Framework Mgr Task.
     */
    typedef struct _AFM_CAStatusInfo {
        char        m_caStatusType[AFM_MAX_NOTIFICATION_TYPE_SIZE];
        uint32_t    m_caId;
        char        m_caMsg[AFM_MAX_CA_SYS_STATUS_EVENT_SIZE];
    } tAFM_CAStatusInfo;


    /**
     * @brief tAFM_CardInfo, defines the CA card Notification
     *        event Info Data passed to App Framework Mgr Task.
     */
    typedef struct _AFM_CardInfo {
        char m_caSysId[AFM_MAX_CA_SYS_STATUS_MESSAGE_SIZE];
        char m_caSysCardId[AFM_MAX_CA_SYS_STATUS_MESSAGE_SIZE];
        char m_caSysCardStatus[AFM_MAX_CA_SYS_STATUS_MESSAGE_SIZE];
    }tAFM_CardInfo;


    /**
     * @brief tAFM_CardConfigInfo, defines the CA card config Notification
     *        event Info Data passed to App Framework Mgr Task.
     */
    typedef struct _AFM_CardConfigInfo {
        bool m_isCardAuthorised;
        bool m_isCardPaired;
    }tAFM_CardConfigInfo;


    /**
     * @brief tAFM_PersonalBitsInfo, defines the CA Personal bit
     *        Notification event Info Data passed to App Framework Mgr Task.
     */
    typedef struct _AFM_PersonalBitsInfo {
        char m_personalBitString[AFM_PERSONAL_BITS_MAX][AFM_MAX_CA_PERSONAL_BIT_TYPE_SIZE];
        bool m_personalBitValue[AFM_PERSONAL_BITS_MAX];
        bool m_isPersonalBitUpdated[AFM_PERSONAL_BITS_MAX];
    }tAFM_PersonalBitsInfo;


    /**
     * @brief tAFM_CASysStatusInfo, defines the CA System Status Notification
     *        Event Info Data like either (i)Card info or (ii)Personal bit info or
     *        (iii)Card Authorisation passed to App Framework Mgr Task.
     */
    typedef struct _AFM_CASysStatusInfo {
        char m_caSysStatusType[AFM_MAX_NOTIFICATION_TYPE_SIZE];
        char m_caSysStatusEvent[AFM_MAX_CA_SYS_STATUS_EVENT_SIZE];
        union {
            tAFM_CardInfo m_cardInfo;
            tAFM_CardConfigInfo m_cardConfigInfo;
            tAFM_PersonalBitsInfo m_personalBitsInfo;
        }m_CASysStatusSpecificInfo;
    } tAFM_CASysStatusInfo;


    /**
     * @brief tAFM_DeviceInfo, defines the Device Info Notification Event Info Data
     *        passed to App Framework Mgr Task.
     */
    typedef struct _AFM_DeviceInfo {
        char m_devInfoType[AFM_MAX_NOTIFICATION_TYPE_SIZE];
        uint32_t m_devInfoStatus;
        char m_devInfoStatusMsg[AFM_MAX_DEV_INFO_SIZE];
        char m_contentId[AFM_MAX_DEV_INFO_SIZE];
        char m_contentType[AFM_MAX_DEV_INFO_SIZE];
    } tAFM_DeviceInfo;


    /**
     * @brief tAFM_PingStatusInfo, defines the Ping Status Notification Event Info Data
     *        passed to App Framework Mgr Task.
     */
    typedef struct _AFM_PingStatusInfo {
        char m_pingState[AFM_MAX_NOTIFICATION_TYPE_SIZE];
        uint32_t m_pingHandle;
        uint32_t m_pingRoundTime;
        uint32_t m_pingStatus;
        uint32_t m_pingError;
    } tAFM_PingStatusInfo;


    /**
     * @brief tAFM_ConflictInfo, defines the Conflict Notification Event Info Data
     *        passed to App Framework Mgr Task.
     */
    typedef struct _AFM_ConflictInfo {
        char m_conflictType[AFM_MAX_NOTIFICATION_TYPE_SIZE];
        char m_conflictInitiator[AFM_MAX_CONFLICT_INITIATOR_SIZE];
        char m_conflictItems[AFM_MAX_CONFLICT_ITEMS][AFM_MAX_CONFLICT_ITEMS_SIZE];
    } tAFM_ConflictInfo;


    /**
     * @brief tAFM_InteractiveInfo, defines the Interactive App Notification
     *        Event Info Data passed to App Framework Mgr Task.
     */
    typedef struct _AFM_InteractiveInfo {
        char m_interactiveStatus[AFM_MAX_NOTIFICATION_STATUS_SIZE];
        char m_iAppUrl[AFM_MAX_IAPP_URL_SIZE];
    } tAFM_InteractiveInfo;


    /**
     * @brief tAFM_MGWDRMInfo, defines the Media Gate Way DRM Event Notification
     *        Info Data passed to App Framework Mgr Task.
     */
    typedef struct _AFM_MGWDRMInfo {
        char m_drmStatus[AFM_MAX_NOTIFICATION_STATUS_SIZE];
    } tAFM_MGWDRMInfo;


    /**
     * @brief tAFM_MGWProximityInfo, defines the Media Gate Way Proximity
     *        Event Notification Info Data passed to App Framework Mgr Task.
     */
    typedef struct _AFM_MGWProximityInfo {
        char m_proximityStatus[AFM_MAX_NOTIFICATION_STATUS_SIZE];
    } tAFM_MGWProximityInfo;


    /**
     * @brief tAFM_MGWDevConnInfo, defines the Media Gate Way Device Connection
     *        Status Notification Info Data passed to App Framework Mgr Task.
     */
    typedef struct _AFM_MGWDevConnInfo {
        char m_DevId[AFM_MAX_DEV_ID_SIZE];
        char m_DevDispName[AFM_MAX_DEV_DISP_NAME_SIZE];
    } tAFM_MGWDevConnInfo;


    /**
     * @brief tAFM_MGWInfo, defines the Media Gate Way Event Notification Info Data
     *        passed to App Framework Mgr Task.
     */
    typedef struct _AFM_MGWInfo {
        char m_mgwNotificationType[AFM_MAX_NOTIFICATION_TYPE_SIZE];
        union {
            tAFM_MGWDRMInfo       m_mgwDRMData;
            tAFM_MGWProximityInfo m_mgwProximityData;
            tAFM_MGWDevConnInfo   m_mgwDevConnData;
        } m_mgwNotificationPayload;
    } tAFM_MGWInfo;


    /**
     * @brief tAFM_WifiConnInfo, defines the Wifi Connection Info Data passed
     *        to App Framework Mgr Task.
     */
     typedef struct _tAFM_WifiConnInfo {
        char m_wifiAPId[AFM_MAX_WIFI_AP_ID_SIZE];
        char m_wifiSSId[AFM_MAX_WIFI_SSID_SIZE];
        char m_wifiConnType[AFM_MAX_WIFI_INFO_SIZE];
        char m_wifiPin[AFM_MAX_WIFI_INFO_SIZE];
    } tAFM_WifiConnInfo;


    /**
     * @brief tAFM_WifiStatusInfo, defines the Wifi Event Notification
     *        Info Data passed to App Framework Mgr Task.
     */
    typedef struct _AFM_WifiStatusInfo {
        char              m_wifiNotificationType[AFM_MAX_WIFI_INFO_SIZE];
        tAFM_WifiConnInfo m_wifiConnData;
    } tAFM_WifiStatusInfo;


    /**
     * @brief tAFM_NetworkInfo, defines the Network Info Notification Data
     *        passed to App Framework Mgr Task.
     */
    typedef struct _AFM_NetworkInfo {
        uint32_t m_nwInterfaceId;
        char m_nwStatus[AFM_MAX_NOTIFICATION_STATUS_SIZE];
    } tAFM_NetworkInfo;


    /**
     * @brief tAFM_NWMInfo, defines the NWM Info Notification Data passed to App Framework Mgr Task.
     */
    typedef struct _AFM_NWMInfo {
        char m_nwStatus[AFM_MAX_NOTIFICATION_STATUS_SIZE];
        char m_errorCode[AFM_MAX_NWM_ERROR_CODE_SIZE];
        char m_errorDetail[AFM_MAX_NWM_ERROR_DESC_SIZE];
    } tAFM_NWMInfo;


    /**
     * @brief tAFM_AutoStandbyInfo, defines the Auto Standby Notification Data
     *        passed to App Framework Mgr Task.
     */
    typedef struct _AFM_AutoStandbyInfo {
        char m_autoStdbyStatus[AFM_MAX_NOTIFICATION_STATUS_SIZE];
    } tAFM_AutoStandbyInfo;


    /**
     * @brief tAFM_SignalQualityInfo, defines the Signal Quality Notification Data
     *        passed to App Framework Mgr Task.
     */
    typedef struct _AFM_SignalQualityInfo {
        char m_tunerId[AFM_MAX_TUNER_ID_SIZE];
        uint32_t m_ber;
        uint32_t m_signalStrength;
        uint32_t m_signalQuality;
        uint32_t m_cnr;
    } tAFM_SignalQualityInfo;


    /**
     * @brief tAFM_SignalStatusInfo, defines the Signal Status Notification Data
     *        passed to App Framework Mgr Task.
     */
    typedef struct _AFM_SignalStatusInfo {
        char m_tunerId[AFM_MAX_TUNER_ID_SIZE];
        char m_tunerLockStatus[AFM_MAX_TUNER_LOCK_STATUS_SIZE];
    } tAFM_SignalStatusInfo;


    /**
     * @brief tAFM_MGWSysStateInfo, defines the Media Gate Way System State
     *        Notification Info Data passed to App Framework Mgr Task.
     */
    typedef struct _AFM_MGWSysStateInfo {
        char m_mgwSysState[AFM_MAX_NOTIFICATION_STATUS_SIZE];
    } tAFM_MGWSysStateInfo;


    /**
     * @brief tAFM_DevThermalStateInfo, defines the Device Thermal State Notification
     *        Info Data passed to App Framework Mgr Task.
     */
    typedef struct _AFM_DevThermalStateInfo {
        char m_devType[AFM_MAX_NOTIFICATION_TYPE_SIZE];
        char m_warnType[AFM_MAX_NOTIFICATION_STATUS_SIZE];
    } tAFM_DevThermalStateInfo;


    /**
     * @brief tAFM_SysStateInfo, defines the System State Notification Info Data
     *        passed to App Framework Mgr Task.
     */
    typedef struct _AFM_SysStateInfo {
        char m_devMode[AFM_MAX_NOTIFICATION_STATUS_SIZE];
    } tAFM_SysStateInfo;


    /**
     * @brief tAFM_BTParingInfo, defines the Bluetooth Paring Info Data
     *        passed to App Framework Mgr Task.
     */
    typedef struct _AFM_BTParingInfo {
        uint32_t m_btHandle;
        char m_btPairStatus[AFM_MAX_NOTIFICATION_STATUS_SIZE];
    } tAFM_BTParingInfo;


    /**
     * @brief tAFM_BTDevDiscoverInfo, defines the Bluetooth Device Discovery
     *        Info Data passed to App Framework Mgr Task.
     */
    typedef struct _AFM_BTDevDiscoverInfo {
        char m_btDevId[AFM_MAX_BT_DEV_DISCOVER_INFO_SIZE];
        char m_btDevName[AFM_MAX_BT_DEV_DISCOVER_INFO_SIZE];
        char m_btDevFriendlyName[AFM_MAX_BT_DEV_DISCOVER_INFO_SIZE];
        char m_btDevIcon[AFM_MAX_BT_DEV_DISCOVER_INFO_SIZE];
        uint32_t m_btDevPairedInfo;
        uint32_t m_btDevConnInfo;
        char m_btDevAppearanceType[AFM_MAX_BT_DEV_DISCOVER_INFO_SIZE];
    } tAFM_BTDevDiscoverInfo;


    /**
     * @brief tAFM_BTScanInfo, defines the Bluetooth Scan Info Data passed to App Framework Mgr Task.
     */
    typedef struct _AFM_BTScanInfo {
        uint32_t m_btScanId;
        char m_btScanStatus[AFM_MAX_NOTIFICATION_STATUS_SIZE];
        uint32_t m_btScanDevNos;
    } tAFM_BTScanInfo;


    /**
     * @brief tAFM_BTConnInfo, defines the Bluetooth Connection Info Data
     *        passed to App Framework Mgr Task.
     */
    typedef struct _AFM_BTConnInfo {
        char m_btDevId[AFM_MAX_BT_DEV_DISCOVER_INFO_SIZE];
        char m_btStatus[AFM_MAX_NOTIFICATION_STATUS_SIZE];
    } tAFM_BTConnInfo;


    /**
     * @brief tAFM_BluetoothInfo, defines the Bluetooth Notification Data
     *        passed to App Framework Mgr Task.
     */
    typedef struct _AFM_BluetoothInfo {
        char m_bluetoothType[AFM_MAX_NOTIFICATION_TYPE_SIZE];
        union {
            tAFM_BTParingInfo  m_btParingData;
            tAFM_BTDevDiscoverInfo  m_btDeviceData;
            tAFM_BTScanInfo    m_btScanData;
            tAFM_BTConnInfo    m_btConnData;
        } m_btNotificationPayload;
    } tAFM_BluetoothInfo;


    /**
     * @brief tAFM_DeviceConnectionStatus, defines the Device Connection status
     *        Notification Data like attached/detached passed to App Framework Mgr Task.
     */
    typedef struct _AFM_DeviceConnectionStatus {
        char m_deviceConnectionState[AFM_MAX_NOTIFICATION_TYPE_SIZE];
        char m_deviceStorageType[AFM_MAX_NOTIFICATION_TYPE_SIZE];
    } tAFM_DeviceConnectionStatus;


    /**
     * @brief tAFM_DiskStatus, defines the disk status Notification Data
     *         like mounting/format etc passed to App Framework Mgr Task.
     */
    typedef struct _AFM_DiskStatus {
        char m_storageStatus[AFM_MAX_DISK_STATUS][AFM_MAX_NOTIFICATION_TYPE_SIZE];
    } tAFM_DiskStatus;


    /**
     * @brief tAFM_VCNotificationInfo, defines the Voice controller Notification Data
     */
    typedef struct AFM_VCNotificationInfo {
        char m_VCData[AFM_MAX_VC_NOTIFICATION_INFO_SIZE];
    } tAFM_VCNotificationInfo;

    /**
     * @brief tAFM_ReminderInfo, defines the reminder event Notification Data
     *         like type (reminder or autotune) and content identifier etc passed to App Framework Mgr Task.
     */
    typedef struct _AFM_ReminderInfo {
        uint32_t m_reminderType;
        char m_reminderContentId[AFM_CONTENT_IDENTIFIER_MAX_LEN];
    } tAFM_ReminderInfo;

    /**
     * @brief tAFM_ProvisionStatusInfo, defines Preintegrated App Provision
     *          status notification Data like App Name, Provison status (whether
     *          Provisioning Success or failed) and error code.
     */
    typedef struct _AFM_ProvisionStatusInfo {
        char m_appName[XAPP_NAME_SIZE];
        char m_status[AFM_MAX_PROVISION_STATUS_SIZE];
        char m_errorCode[AFM_MAX_PROVISION_ERROR_CODE_SIZE];
    } tAFM_ProvisionStatusInfo;

    /**
     * @brief tAFM_CustomerInfo, defines Customer info notification data like
     *          Registered Telephone Number, customer id, rtn_status (whether
     *          new or changed or existing).
     */
    typedef struct _AFM_CustomerInfo {
        char m_regTelNumber[AFM_MAX_CUSTOMER_INFO_STRING_SIZE];
        char m_customerId[AFM_MAX_CUSTOMER_INFO_STRING_SIZE];
        char m_rtnStatus[AFM_MAX_CUSTOMER_INFO_STRING_SIZE];
    } tAFM_CustomerInfo;

    /**
     * @brief tAFM_SysStateNotifyInfo, defines the System State Notification Event
     *        Info Data passed to App Framework Mgr Task.
     */
    typedef struct _AFM_SysStateNotifyInfo {
        eAFM_SysStatusNotifyId        m_sysStatusNotifyId;  //Id of System State Notification received
        union {
            tAFM_PresentationInfo     m_presentationData;
            tAFM_BroadcastDataInfo    m_broadcastData;
            tAFM_TDTInfo              m_tdtData;
            tAFM_TOTInfo              m_totData;
            tAFM_RecordInfo           m_recordData;
            tAFM_CAStatusInfo         m_caStatusData;
            tAFM_CASysStatusInfo      m_caSysStatusData;
            tAFM_DeviceInfo           m_DeviceInfoData;
            tAFM_PingStatusInfo       m_pingStatusData;
            tAFM_ConflictInfo         m_conflictData;
            tAFM_InteractiveInfo      m_interactiveData;
            tAFM_MGWInfo              m_mgwData;
            tAFM_WifiStatusInfo       m_wifiStatusData;
            tAFM_NetworkInfo          m_networkData;
            tAFM_NWMInfo              m_nwmData;
            tAFM_AutoStandbyInfo      m_autoStandbyData;
            tAFM_BluetoothInfo        m_bluetoothData;
            tAFM_SignalQualityInfo    m_signalQualityData;
            tAFM_SignalStatusInfo     m_signalStatusData;
            tAFM_MGWSysStateInfo      m_mgwSysStateData;
            tAFM_DevThermalStateInfo  m_devThermalStateData;
            tAFM_SysStateInfo         m_sysStateData;
            tAFM_DeviceConnectionStatus m_deviceConnectionData;
            tAFM_DiskStatus             m_diSKStatusData;
            tAFM_ReminderInfo           m_reminderData;
            tAFM_CustomerInfo           m_customerData;
        } m_sysStatusNotifyPayload;
    } tAFM_SysStateNotifyInfo;


    /**
     * @brief tAFM_AppResetInfo, defines App Reset Mode
     *           which contains App Reset Mode and App Id.
     */
    typedef struct _AFM_AppResetInfo {
        eAFM_AppResetMode   m_appResetMode; //Application App Reset Mode
        eAFM_AppId          m_appId; //Application Id
    } tAFM_AppResetInfo;

    /* @brief tAFM_SystemRequestInfo, define system request
     *      which contains app name, req type and req info
     */
    typedef struct _AFM_SystemRequestInfo {
        char m_appName[XAPP_NAME_SIZE];
        char m_reqType[AFM_SYSTEM_REQUEST_MAX_REQ_TYPE_SIZE];
        char m_reqInfo[AFM_SYSTEM_REQUEST_MAX_REQ_INFO_SIZE];
    } tAFM_SystemRequestInfo;

    /**
     * @brief tAFM_EventInfo, defines the Event Info Data passed to App Framework Mgr Task.
     */
    typedef struct _AFM_EventInfo {
        eAFM_Event    m_eventId; //Event Identifier
        union {
            tAFM_AppStartEventInfo          m_appStartEventData;
            tAFM_AppPayloadEventInfo        m_appPayloadEventData;
            tAFM_AppStopEventInfo           m_appStopEventData;
            tAFM_AppStateChangeAckInfo      m_appStateChngAckData;
            tAFM_KeyEventInfo               m_keyEventData;
            tAFM_STBSettingChangeEventInfo  m_stbSettingChngEventData;
            tAFM_AppSettingChangeEventInfo  m_appSettingChngEventData;
            tAFM_SysStateNotifyInfo         m_sysStatusNotifyInfo;
            tAFM_AppResetInfo               m_appResetEventInfo;
            tAFM_ProvisionStatusInfo        m_provisionStatusInfo;
            tAFM_SystemRequestInfo          m_systemRequestInfo;
            tAFM_VCNotificationInfo         m_VCNotificationInfo;
            int                             m_dummyEventInfo; //Dummy Info. To be used when there is no payload.
        }m_eventPayload;
    } tAFM_EventInfo;


    /**
     * @brief tAFM_SettingMap, defines Structure that maps Settings Name with Settings Id.
     */
    typedef struct _AFM_SettingMap {
       QString      m_settingName;
       uint32_t     m_settingId;
    } tAFM_SettingMap;


    /**
     * @brief tAFM_SysStatusNotifyIdMap, defines Structure that maps
     *        System Status Name with System Status Notification Id.
     */
    typedef struct _AFM_SysStatusNotifyIdMap {
       QString      m_sysStatusName;
       int          m_sysStatusNotifyId;
    } tAFM_SysStatusNotifyIdMap;


    /**
     * @brief _AFM_CAPersonalBitMap, defines Structure that maps
     *        CA Personal bit Names with Personal bit Id.
     */
    typedef struct _AFM_CAPersonalBitMap {
       QString      m_personalBitName;
       int          m_personalBitId;
    } tAFM_CAPersonalBitMap;


    /**
     * @brief tAFM_SystemStatusInfo, Structure that defines System Status Info
     *        which includes Id of System Status and Status Info of the
     *        System Status Notification.
     */
    typedef struct _AFM_SystemStatusInfo {
       int          m_sysStatusNotifyId;
       QString      m_sysStatusInfo;

       _AFM_SystemStatusInfo()
       {
            m_sysStatusNotifyId = AFM_MAX_NOTIFICATION_ID;
            m_sysStatusInfo = QString();
       }

       void clear()
       {
            m_sysStatusNotifyId = AFM_MAX_NOTIFICATION_ID;
            m_sysStatusInfo.clear();
       }
    } tAFM_SystemStatusInfo;


    /**
     * @brief tAFM_SystemSettingInfo, Structure that defines System Setting Info
     *        which includes Name and Value of the System Setting.
     */
    typedef struct _AFM_SystemSettingInfo {
       QString      m_settingName;
       QString      m_settingValue;

       _AFM_SystemSettingInfo(QString settingName, QString settingValue)
       {
            m_settingName = settingName;
            m_settingValue = settingValue;
       }

       void clear()
       {
            m_settingName.clear();
            m_settingValue.clear();
       }
    } tAFM_SystemSettingInfo;

};


#endif /* __AFMDEFINES_H__ */
