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

#ifndef __AFMCONFIGDEFINES_H__
#define __AFMCONFIGDEFINES_H__


/*
 *==================
 * AFMConfigDefs
 *==================
 * This file defines list of common Enums, Macros & Structures used for App Framework Mgr Configuration.
 */
namespace cmaf_appframeworkmgr {

    /*
     **************************************************************************
     * List of common Enums
     **************************************************************************
     */

    /*
     **************************************************************************
     * List of common Macros
     **************************************************************************
     */

    /**
     * @brief AFM_CONFIG_FILE_PATH - Path to AFM Config File
     */
    #define AFM_CONFIG_FILE_PATH                            "/NDS/cmaf/packages/AppFrameworkManager/"

    /**
     * @brief AFM_CONFIG_FILE_NAME - Filename of AFM Config File
     */
    #define AFM_CONFIG_FILE_NAME                            "AFMConfig.json"

    /**
     * @brief AFM_KEY_CONFIG_FILE_PATH - Path to Project Key Config File
     */
    #define AFM_KEY_CONFIG_FILE_PATH                        "/NDS/config/"

    /**
     * @brief AFM_KEY_CONFIG_FILE_NAME - Filename of Project Key Config File
     */
    #define AFM_KEY_CONFIG_FILE_NAME                        "userIO.cfg"

    /**
     * @brief AFM_CONFIG_APPHELPER_PRIO_TOKEN, Config Header for AppHelper Priority.
     */
    #define AFM_CONFIG_APPHELPER_PRIO_TOKEN                 "AppHelperPrio"

    /**
     * @brief AFM_CONFIG_MAX_NUM_OF_OTT_XAPPS_ALIVE_TOKEN, Config Header for Max Num of OTT XAPPS to be in ALIVE state.
     */
    #define AFM_CONFIG_MAX_NUM_OF_OTT_XAPPS_ALIVE_TOKEN     "MaxNumOfOttXAppsAlive"

    /**
     * @brief AFM_CONFIG_SYS_HOT_KEYS_TOKEN, Config Header for list of System Hot Keys supported by current platform.
     */
    #define AFM_CONFIG_SYS_HOT_KEYS_TOKEN                   "SysHotKeys"

    /**
     * @brief AFM_CONFIG_SYS_SETTINGS_TOKEN, Config Header for System Settings Supported by current Platform.
     */
    #define AFM_CONFIG_SYS_SETTINGS_TOKEN                   "SysSettings"

    /**
     * @brief AFM_CONFIG_SYS_STATUS_TOKEN, Config Header for System Status Supported by current Platform.
     */
    #define AFM_CONFIG_SYS_STATUS_TOKEN                     "SysStatus"

    /**
     * @brief AFM_CONFIG_SYS_STATUS_INFO_TOKEN, Config Header for Info of System Status.
     */
    #define AFM_CONFIG_SYS_STATUS_INFO_TOKEN                "StatusInfo"

    /**
     * @brief AFM_CONFIG_SYS_STATUS_ACTION_TOKEN, Config Header for Action of System Status.
     */
    #define AFM_CONFIG_SYS_STATUS_ACTION_TOKEN              "Action"

    /**
     * @brief AFM_CONFIG_SUSPEND_ON_BOOTUP_TOKEN, Config Header for List of Apps to be Suspended on Bootup.
     */
    #define AFM_CONFIG_SUSPEND_APPS_ON_BOOTUP_TOKEN         "SuspendOnBootUp"

    /**
     * @brief AFM_CONFIG_SYS_APPS_TOKEN, Config Header for Pre-Integrated System Apps Supported by current platform.
     */
    #define AFM_CONFIG_SYS_XAPPS_TOKEN                      "SysXApps"

    /**
     * @brief AFM_CONFIG_OTT_APPS_TOKEN, Config Header for Pre-Integrated OTT Apps Supported by current platform.
     */
    #define AFM_CONFIG_OTT_XAPPS_TOKEN                      "OttXApps"

    /**
     * @brief AFM_CONFIG_DEPENDENT_APPS_TOKEN, Config Header for Dependent Apps for the given Application.
     */
    #define AFM_CONFIG_DEPENDENT_APPS_TOKEN                 "DependentApps"

    /**
     * @brief AFM_CONFIG_APP_HOT_KEY_TOKEN, Config Header for App Hot Key.
     */
    #define AFM_CONFIG_APP_HOT_KEY_TOKEN                    "AppHotKey"

    /**
     * @brief AFM_CONFIG_APP_NAME_TOKEN, Config Header for App Name.
     */
    #define AFM_CONFIG_APP_NAME_TOKEN                       "AppName"

    /**
     * @brief AFM_CONFIG_APP_PATH_TOKEN, Config Header for App Location.
     */
    #define AFM_CONFIG_APP_PATH_TOKEN                       "AppLocation"

    /**
     * @brief AFM_CONFIG_APP_LAUNCH_SRC_VAL_MAPS_TOKEN, Config Header for App Launch Source - Value Mapper.
     */
    #define AFM_CONFIG_APP_LAUNCH_SRC_VAL_MAPS_TOKEN        "AppLaunchSrcMap"

    /**
     * @brief AFM_CONFIG_APP_LAUNCH_SRC_TOKEN, Config Header for Launch Source of Launch Source-Value Mapper.
     */
    #define AFM_CONFIG_APP_LAUNCH_SRC_TOKEN                 "launchSource"

    /**
     * @brief AFM_CONFIG_APP_LAUNCH_SRC_VALUE_TOKEN, Config Header for Value of Launch Source-Value Mapper.
     */
    #define AFM_CONFIG_APP_LAUNCH_SRC_VALUE_TOKEN           "Value"

    /**
     * @brief AFM_CONFIG_APP_KEYS_TOKEN, Config Header for List of Keys Supported by App.
     */
    #define AFM_CONFIG_APP_KEYS_TOKEN                       "AppKeys"

    /**
     * @brief AFM_CONFIG_APP_EXIT_KEYS_TOKEN, Config Header for List of Exit Keys Supported by App.
     */
    #define AFM_CONFIG_APP_EXIT_KEYS_TOKEN                  "AppExitKeys"

    /**
     * @brief AFM_CONFIG_APP_SETTINGS_TOKEN, Config Header for List of Settings Supported by App.
     */
    #define AFM_CONFIG_APP_SETTINGS_TOKEN                   "AppSettings"

    /**
     * @brief AFM_CONFIG_APP_BOOT_TO_SUSPEND_LAUNCH_ARGS, Config Header for Launch Arguments to be used
     *                                                    by Application during Boot to Suspend Scenario.
     */
    #define AFM_CONFIG_APP_BOOT_TO_SUSPEND_LAUNCH_ARGS      "BootToSuspendArgs"

    /**
     * @brief AFM_CONFIG_APP_SUSPEND_SUPPORT_TOKEN, Config Header for App Suspend Support.
     */
    #define AFM_CONFIG_APP_SUSPEND_SUPPORT_TOKEN            "isSuspendSupported"

    /**
     * @brief AFM_CONFIG_APP_DIAL_SUPPORT_TOKEN, Config Header for App DIAL Feature Support.
     */
    #define AFM_CONFIG_APP_DIAL_SUPPORT_TOKEN               "isDialSupported"

    /**
     * @brief AFM_CONFIG_APP_FORMAT_LAUNCH_ARG_TOKEN, Config Header for Formatting of Launch Arg Requirement.
     */
    #define AFM_CONFIG_APP_FORMAT_LAUNCH_ARG_TOKEN           "isFormatLaunchArgRequired"

    /**
     * @brief AFM_CONFIG_APP_LOADING_SCREEN_INFO_TOKEN, Config Header for App Loading Screen Requirement.
     */
    #define AFM_CONFIG_APP_LOADING_SCREEN_INFO_TOKEN  "LoadingScreenInfo"

    /**
     * @brief AFM_CONFIG_APP_LOADING_SCREEN_REQ_TOKEN, Config Header for App Loading Screen Requirement.
     */
    #define AFM_CONFIG_APP_LOADING_SCREEN_REQ_TOKEN  "isLoadingScreenRequired"

    /**
     * @brief AFM_CONFIG_DEP_APP_NAME_FOR_LOADING_SCREEN, Config Header for Dependent App Name for Loading Screen.
     */
    #define AFM_CONFIG_DEP_APP_NAME_FOR_LOADING_SCREEN  "depAppNameForLoadingScreen"

    /**
     * @brief AFM_CONFIG_DEP_APP_LAUNCH_PARAM_FOR_LOADING_SCREEN, Config Header for App Launch Param for Loading Screen.
     */
    #define AFM_CONFIG_DEP_APP_LAUNCH_PARAM_FOR_LOADING_SCREEN  "depAppLaunchParamForLoadingScreen"

    /**
     * @brief AFM_CONFIG_KEY_ACTION_TOKEN, Config Header for getting Key/Action map.
     */
    #define AFM_CONFIG_KEY_ACTION_TOKEN                     "KeyAction"

    /**
     * @brief AFM_CONFIG_KEY_ACTION_MAP_KEY_TOKEN, Config Header for Key of Key Action map.
     */
    #define AFM_CONFIG_KEY_ACTION_MAP_KEY_TOKEN             "Key"

    /**
     * @brief AFM_CONFIG_KEY_ACTION_MAP_ACTION_TOKEN, Config Header for Action of Key Action map.
     */
    #define AFM_CONFIG_KEY_ACTION_MAP_ACTION_TOKEN          "Action"

    /**
     * @brief AFM_CONFIG_APP_PROVISION_SUPPORT, Config Header for App Provision Feature Support.
     */
    #define AFM_CONFIG_APP_PROVISION_SUPPORT                "isAppProvisionSupported"

    /**
     * @brief AFM_CONFIG_VOICE_CONTROLLER_NOTIFICATION_TOKEN, Config Header for voice controller notifications token.
     */
    #define AFM_CONFIG_VOICE_CONTROLLER_NOTIFICATION_TOKEN  "VCNotifications"

    /**
     * @brief AFM_CONFIG_VC_INPUT_INFO_TOKEN, Config Header for voice controller input Info token.
     */
    #define AFM_CONFIG_VC_INPUT_INFO_TOKEN  "VCInputInfo"

    /**
     * @brief AFM_CONFIG_AFM_ACTION_REQUIRED_TOKEN, Config Header for token identifying AFM action Required.
     */
    #define AFM_CONFIG_AFM_ACTION_REQUIRED_TOKEN    "AFMActionReqd"

    /**
     * @brief AFM_CONFIG_VC_NOTIFICATION_KEY_ACTION_TOKEN, Config Header for token which identifies the action field
     */
    #define AFM_CONFIG_VC_NOTIFICATION_KEY_ACTION_TOKEN "action"

    /**
     * @brief AFM_CONFIG_VC_NOTIFICATION_VALUE_EXECUTE_TOKEN, Config Header for token identifying action value EXECUTE
     */
    #define AFM_CONFIG_VC_NOTIFICATION_VALUE_EXECUTE_TOKEN  "EXECUTE"

    /**
     * @brief AFM_CONFIG_VC_NOTIFICATION_KEY_COMMAND_TOKEN, Config Header for token which identifies the command field
     */
    #define AFM_CONFIG_VC_NOTIFICATION_KEY_COMMAND_TOKEN    "command"

    /**
     * @brief AFM_CONFIG_VC_NOTIFICATION_KEY_COMMAND_ACTION_TOKEN, Config Header for token which identifies the command action field
     */
    #define AFM_CONFIG_VC_NOTIFICATION_KEY_COMMAND_ACTION_TOKEN    "cmdaction"

    /**
     * @brief AFM_CONFIG_VC_NOTIFICATION_VALUE_ALEXA_NOT_SUPPORTED_TOKEN, Config Header for token identifying command value ALEXA_NOT_SUPPORTED
     */
    #define AFM_CONFIG_VC_NOTIFICATION_VALUE_ALEXA_NOT_SUPPORTED_TOKEN    "ALEXA_NOT_SUPPORTED"

    /**
     * @brief AFM_CONFIG_VC_NOTIFICATION_KEY_TARGET_TYPE_TOKEN, Config Header for token which identifies the Target type field
     */
    #define AFM_CONFIG_VC_NOTIFICATION_KEY_TARGET_TYPE_TOKEN    "targetType"

    /**
     * @brief AFM_CONFIG_VC_NOTIFICATION_VALUE_TARGET_TYPE_DEPENDENT_APP_TOKEN, Config Header for token identifying Target type value DEPENDENTApp
     */
    #define AFM_CONFIG_VC_NOTIFICATION_VALUE_TARGET_TYPE_DEPENDENT_APP_TOKEN    "DependentApp"

    /**
     * @brief AFM_CONFIG_VC_NOTIFICATION_KEY_DEPENDENT_APP_NAME_TOKEN, Config Header for token identifying DependentAppName
     */
    #define AFM_CONFIG_VC_NOTIFICATION_KEY_DEPENDENT_APP_NAME_TOKEN    "DependentAppName"

    /**
     * @brief AFM_CONFIG_VC_NOTIFICATION_VALUE_ACTION_TARGET_TYPE_PRIMARY_APP_TOKEN, Config Header for token identifying Target type value PrimaryApp
     */
    #define AFM_CONFIG_VC_NOTIFICATION_VALUE_ACTION_TARGET_TYPE_PRIMARY_APP_TOKEN    "PrimaryApp"

    /**
     * @brief AFM_CONFIG_VC_NOTIFICATION_KEY_PARAMS_TOKEN, Config Header for token which identifies the params field
     */
    #define AFM_CONFIG_VC_NOTIFICATION_KEY_PARAMS_TOKEN   "params"

    /**
     * @brief AFM_CONFIG_VC_NOTIFY_DATA_EXECUTE_ALEXA_NOT_SUPPORTED_TOKEN, Config Header for composite action command value -EXECUTE_ALEXA_NOT_SUPPORTED
     */
    #define AFM_CONFIG_VC_NOTIFY_DATA_EXECUTE_ALEXA_NOT_SUPPORTED_TOKEN      "EXECUTE_ALEXA_NOT_SUPPORTED"

    /**
     * @brief AFM_CONFIG_VC_NOTIFY_DATA_EXIT_TOKEN, Config Header for composite action command value -EXIT
     */
    #define AFM_CONFIG_VC_NOTIFY_DATA_EXIT_TOKEN     "EXIT"

    /**
     * @brief AFM_CONFIG_VC_APP_ACTION_DISPLAY_MESSAGE_TIMEOUT_TOKEN, Config Header for afmAction value -DISPLAY_MESSAGE_TIMEOUT
     */
    #define AFM_CONFIG_VC_APP_ACTION_DISPLAY_MESSAGE_TIMEOUT_TOKEN    "DISPLAY_MESSAGE_TIMEOUT"

    /**
     * @brief AFM_CONFIG_VC_APP_ACTION_DISPLAY_MESSAGE_TOKEN, Config Header for afmAction value -DISPLAY_MESSAGE
     */
    #define AFM_CONFIG_VC_APP_ACTION_DISPLAY_MESSAGE_TOKEN    "DISPLAY_MESSAGE"

        /**
         * @brief AFM_CONFIG_VC_APP_ACTION_EXIT_OTT_APP_TOKEN, Config Header for composite action command value -EXIT_OTT_APP
         */
    #define AFM_CONFIG_VC_APP_ACTION_EXIT_OTT_APP_TOKEN     "EXIT_OTT_APP"

    /**
     * @brief AFM_CONFIG_AFM_ACTION_TOKEN, Config Header for token which identifies the afmAction field
     */
    #define AFM_CONFIG_AFM_ACTION_TOKEN     "afmAction"

    /*
     **************************************************************************
     * List of common Structures
     **************************************************************************
     */


};


#endif /* __AFMCONFIGDEFINES_H__ */
