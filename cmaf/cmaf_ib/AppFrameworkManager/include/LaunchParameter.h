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


#ifndef __LAUNCHPARAMETER_H__
#define __LAUNCHPARAMETER_H__

/*
 *===================
 * LaunchParameter.h
 *===================
 * This Class defines the data that will used while launching the Pre-Integrated
 * OTT Application. This is also responsible for interpreting the given launch
 * data which is in JSON Format into a specific format that is understood by
 * the respective OTT Applications.
 */

#include <QObject>
#include <QString>
#include <QJsonObject>
#include "AFMDefs.h"


/*
 **************************************************************************
 * List of common Macros
 **************************************************************************
 */

/**
 * @brief AFM_LAUNCH_PARAM_SOURCE_JSON_HEADER, defines Json header for launch source of Launch Parameter.
 */
#define AFM_LAUNCH_PARAM_LAUNCH_SOURCE_JSON_HEADER                  "launchSource"

/**
 * @brief AFM_LAUNCH_PARAM_SEARCH_QUERY_JSON_HEADER, defines Json header for search query of Launch Parameter.
 */
#define AFM_LAUNCH_PARAM_SEARCH_QUERY_JSON_HEADER                   "searchQuery"

/**
 * @brief AFM_LAUNCH_PARAM_DIAL_URL_JSON_HEADER, defines Json header for DIAL URL of Launch Parameter.
 */
#define AFM_LAUNCH_PARAM_DIAL_URL_JSON_HEADER                       "dialUrl"

/**
 * @brief AFM_LAUNCH_PARAM_BOOTUP_ARGS_JSON_HEADER, defines Json header for Boot Up Args of Launch Parameter.
 */
#define AFM_LAUNCH_PARAM_BOOTUP_ARGS_JSON_HEADER                    "bootUpArgs"

/**
 * @brief AFM_LAUNCH_PARAM_DEEP_LINK_JSON_HEADER, defines Json header for Deep Link of Launch Parameter.
 */
#define AFM_LAUNCH_PARAM_DEEP_LINK_JSON_HEADER                      "deepLink"

/**
 * @brief AFM_LAUNCH_PARAM_DEEP_LINK_VALUE_JSON_HEADER, defines Json header for Deep Link Value of Launch Parameter.
 */
#define AFM_LAUNCH_PARAM_DEEP_LINK_VALUE_JSON_HEADER                "value"

/**
 * @brief AFM_LAUNCH_PARAM_VOICE_ARGS_JSON_HEADER, defines Json header for Voice Command/Request Args of Launch Parameter.
 */
#define AFM_LAUNCH_PARAM_VOICE_ARGS_JSON_HEADER                     "voiceArgs"

/**
 * @brief AFM_LAUNCH_PARAM_VOICE_SYSTEM_JSON_HEADER, defines Json header for Voice System/Assistant of Launch Parameter.
 */
#define AFM_LAUNCH_PARAM_VOICE_SYSTEM_JSON_HEADER                   "voiceAssistant"

/**
 * @brief AFM_LAUNCH_PARAM_VOICE_ACTION_JSON_HEADER, defines Json header for Voice Action Requested in Launch Parameter.
 */
#define AFM_LAUNCH_PARAM_VOICE_ACTION_JSON_HEADER                   "action"

/**
 * @brief AFM_LAUNCH_PARAM_VOICE_ACTION_PARAM_JSON_HEADER, defines Json header for Voice Action Parameters of Launch Parameter.
 */
#define AFM_LAUNCH_PARAM_VOICE_ACTION_PARAM_JSON_HEADER             "actionParams"

/**
 * @brief AFM_LAUNCH_PARAM_VOICE_QUERY_PARAM_JSON_HEADER, defines Json header for Voice Query Parameters of Launch Parameter.
 */
#define AFM_LAUNCH_PARAM_VOICE_QUERY_PARAM_JSON_HEADER              "queryParams"

/**
 * @brief AFM_LAUNCH_PARAM_LAUNCH_SOURCE_MENU_JSON_VALUE, defines Json value for Menu - launch source of Launch Parameter.
 *        This will be removed/deprecated in the future.
 */
#define AFM_LAUNCH_PARAM_LAUNCH_SOURCE_MENU_JSON_VALUE              "menu"

/**
 * @brief AFM_LAUNCH_PARAM_LAUNCH_SOURCE_HUB_HOME_JSON_VALUE, defines Json value for Hub Home Icon - launch source of Launch Parameter.
 */
#define AFM_LAUNCH_PARAM_LAUNCH_SOURCE_HUB_HOME_JSON_VALUE          "hubHome"

/**
 * @brief AFM_LAUNCH_PARAM_LAUNCH_SOURCE_HUB_APPS_JSON_VALUE, defines Json value for Hub Apps Icon - launch source of Launch Parameter.
 */
#define AFM_LAUNCH_PARAM_LAUNCH_SOURCE_HUB_APPS_JSON_VALUE          "hubApps"

 /**
 * @brief AFM_LAUNCH_PARAM_LAUNCH_SOURCE_HUB_SEARCH_RESULTS_JSON_VALUE, defines Json value for Search Results - launch source of Launch Parameter.
 */
#define AFM_LAUNCH_PARAM_LAUNCH_SOURCE_HUB_SEARCH_RESULTS_JSON_VALUE "hubSearch"

/**
 * @brief AFM_LAUNCH_PARAM_LAUNCH_SOURCE_GUIDE_JSON_VALUE, defines Json value for Guide - launch source of Launch Parameter.
 */
#define AFM_LAUNCH_PARAM_LAUNCH_SOURCE_GUIDE_JSON_VALUE             "guide"

/**
 * @brief AFM_LAUNCH_PARAM_LAUNCH_SOURCE_TIMELINE_JSON_VALUE, defines Json value for Timeline - launch source of Launch Parameter.
 */
#define AFM_LAUNCH_PARAM_LAUNCH_SOURCE_TIMELINE_JSON_VALUE          "timeline"

/**
 * @brief AFM_LAUNCH_PARAM_LAUNCH_SOURCE_SERVICE_JSON_VALUE, defines Json value for Service - launch source of Launch Parameter.
 */
#define AFM_LAUNCH_PARAM_LAUNCH_SOURCE_SERVICE_JSON_VALUE           "service"

/**
 * @brief AFM_LAUNCH_PARAM_LAUNCH_SOURCE_REMOTE_JSON_VALUE, defines Json value for Remote - launch source of Launch Parameter.
 *        This will be removed/deprecated in the future.
 */
#define AFM_LAUNCH_PARAM_LAUNCH_SOURCE_REMOTE_JSON_VALUE            "remote"

/**
 * @brief AFM_LAUNCH_PARAM_LAUNCH_SOURCE_REMOTE_HOTKEY_JSON_VALUE, defines Json value for Remote HotKey - launch source of Launch Parameter.
 */
#define AFM_LAUNCH_PARAM_LAUNCH_SOURCE_REMOTE_HOTKEY_JSON_VALUE     "remoteHotKey"

/**
 * @brief AFM_LAUNCH_PARAM_LAUNCH_SOURCE_WAKE_ON_HOTKEY_JSON_VALUE, defines Json value for Wake On Remote HotKey - launch source of Launch Parameter.
 */
#define AFM_LAUNCH_PARAM_LAUNCH_SOURCE_WAKE_ON_HOTKEY_JSON_VALUE    "wakeOnRemoteHotkey"

/**
 * @brief AFM_LAUNCH_PARAM_LAUNCH_SOURCE_WAKE_ON_STANDBY_JSON_VALUE, defines Json value for Wake On Standby - launch source of Launch Parameter.
 */
#define AFM_LAUNCH_PARAM_LAUNCH_SOURCE_WAKE_ON_STANDBY_JSON_VALUE   "wakeOnStandby"

/**
 * @brief AFM_LAUNCH_PARAM_LAUNCH_SOURCE_SUSPEND_ON_BOOTUP_JSON_VALUE, defines Json value for Suspend On Bootup - launch source of Launch Parameter.
 */
#define AFM_LAUNCH_PARAM_LAUNCH_SOURCE_SUSPEND_ON_BOOTUP_JSON_VALUE "SuspendOnBootUp"

/**
 * @brief AFM_LAUNCH_PARAM_LAUNCH_SOURCE_SUSPEND_ON_EXIT_JSON_VALUE, defines Json value for Suspend On Exit - launch source of Launch Parameter.
 */
#define AFM_LAUNCH_PARAM_LAUNCH_SOURCE_SUSPEND_ON_EXIT_JSON_VALUE   "SuspendOnExit"

/**
 * @brief AFM_LAUNCH_PARAM_LAUNCH_SOURCE_RESTART_ON_EXIT_JSON_VALUE, defines Json value for Restart On Exit - launch source of Launch Parameter.
 */
#define AFM_LAUNCH_PARAM_LAUNCH_SOURCE_RESTART_ON_EXIT_JSON_VALUE   "RestartOnExit"

/**
 * @brief AFM_LAUNCH_PARAM_LAUNCH_SOURCE_DIAL_JSON_VALUE, defines Json value for DIAL - launch source of Launch Parameter.
 */
#define AFM_LAUNCH_PARAM_LAUNCH_SOURCE_DIAL_JSON_VALUE              "dial"

/**
 * @brief AFM_LAUNCH_PARAM_LAUNCH_SOURCE_PROMO_JSON_VALUE, defines Json value for Promo Banner - launch source of Launch Parameter.
 */
#define AFM_LAUNCH_PARAM_LAUNCH_SOURCE_PROMO_JSON_VALUE             "promo"

/**
 * @brief AFM_LAUNCH_PARAM_LAUNCH_SOURCE_SEARCH_JSON_VALUE, defines Json value for Search - launch source of Launch Parameter.
 */
#define AFM_LAUNCH_PARAM_LAUNCH_SOURCE_SEARCH_JSON_VALUE            "search"

/**
 * @brief AFM_LAUNCH_PARAM_LAUNCH_SOURCE_VOICE_COMMAND_JSON_VALUE, defines Json value for Voice Command/Request - launch source of Launch Parameter.
 */
#define AFM_LAUNCH_PARAM_LAUNCH_SOURCE_VOICE_COMMAND_JSON_VALUE     "voice"

/**
 * @brief AFM_LAUNCH_PARAM_LAUNCH_SOURCE_CONTENT_LAUNCH_JSON_VALUE, defines Json value for Search - launch source of Launch Parameter.
 */
#define AFM_LAUNCH_PARAM_LAUNCH_SOURCE_CONTENT_LAUNCH_JSON_VALUE    "contentLaunch"

/**
 * @brief AFM_LAUNCH_PARAM_SEARCH_QUERY_SEPARATOR, defines Separator used between Keywords of Search Query.
 */
#define AFM_LAUNCH_PARAM_SEARCH_QUERY_SEPARATOR                     " "

/**
 * @brief AFM_LAUNCH_PARAM_DIAL_ADDITIONAL_DATA_URL_TAG, defines Tag for DIAL Additional Data URL in Launch Parameter.
 */
#define AFM_LAUNCH_PARAM_DIAL_ADDITIONAL_DATA_URL_TAG              "additionalDataUrl="

/**
 * @brief AFM_LAUNCH_PARAM_DIAL_ADDITIONAL_DATA_URL_BASE, defines Base URL for DIAL Additional Data URL in Launch Parameter.
 */
#define AFM_LAUNCH_PARAM_DIAL_ADDITIONAL_DATA_URL_BASE              "http://localhost:"

/**
 * @brief AFM_LAUNCH_PARAM_DIAL_ADDITIONAL_DATA_URL_APPS, defines Apps Tag used for DIAL Additional Data URL in Launch Parameter.
 */
#define AFM_LAUNCH_PARAM_DIAL_ADDITIONAL_DATA_URL_APPS              "apps"

/**
 * @brief AFM_LAUNCH_PARAM_DIAL_ADDITIONAL_DATA_URL_DELIMITER, defines De-limiter for DIAL Additional Data URL in Launch Parameter.
 */
#define AFM_LAUNCH_PARAM_DIAL_ADDITIONAL_DATA_URL_DELIMITER         "/"

/**
 * @brief AFM_LAUNCH_PARAM_DIAL_ADDITIONAL_DATA_URL_DIAL_DATA, defines DIAL Data Tag used for DIAL Additional Data URL in Launch Parameter.
 */
#define AFM_LAUNCH_PARAM_DIAL_ADDITIONAL_DATA_URL_DIAL_DATA         "dial_data"

/**
 * @brief AFM_LAUNCH_PARAM_LAUNCH_SOURCE_LIST, defines list of valid Launch Sources present now.
 * "launchSource" in "AppLaunchSrcMap" config of AFMConfig.json gets validated against this list.
 */
#define AFM_LAUNCH_PARAM_LAUNCH_SOURCE_LIST                             \
    {  AFM_LAUNCH_PARAM_LAUNCH_SOURCE_MENU_JSON_VALUE,                  \
        AFM_LAUNCH_PARAM_LAUNCH_SOURCE_HUB_HOME_JSON_VALUE,             \
        AFM_LAUNCH_PARAM_LAUNCH_SOURCE_HUB_APPS_JSON_VALUE,             \
        AFM_LAUNCH_PARAM_LAUNCH_SOURCE_GUIDE_JSON_VALUE,                \
        AFM_LAUNCH_PARAM_LAUNCH_SOURCE_TIMELINE_JSON_VALUE,             \
        AFM_LAUNCH_PARAM_LAUNCH_SOURCE_SERVICE_JSON_VALUE,              \
        AFM_LAUNCH_PARAM_LAUNCH_SOURCE_REMOTE_JSON_VALUE,               \
        AFM_LAUNCH_PARAM_LAUNCH_SOURCE_REMOTE_HOTKEY_JSON_VALUE,        \
        AFM_LAUNCH_PARAM_LAUNCH_SOURCE_WAKE_ON_HOTKEY_JSON_VALUE,       \
        AFM_LAUNCH_PARAM_LAUNCH_SOURCE_WAKE_ON_STANDBY_JSON_VALUE,      \
        AFM_LAUNCH_PARAM_LAUNCH_SOURCE_SUSPEND_ON_BOOTUP_JSON_VALUE,    \
        AFM_LAUNCH_PARAM_LAUNCH_SOURCE_SUSPEND_ON_EXIT_JSON_VALUE,      \
        AFM_LAUNCH_PARAM_LAUNCH_SOURCE_RESTART_ON_EXIT_JSON_VALUE,      \
        AFM_LAUNCH_PARAM_LAUNCH_SOURCE_DIAL_JSON_VALUE,                 \
        AFM_LAUNCH_PARAM_LAUNCH_SOURCE_PROMO_JSON_VALUE,                \
        AFM_LAUNCH_PARAM_LAUNCH_SOURCE_SEARCH_JSON_VALUE,               \
        AFM_LAUNCH_PARAM_LAUNCH_SOURCE_VOICE_COMMAND_JSON_VALUE,        \
        AFM_LAUNCH_PARAM_LAUNCH_SOURCE_CONTENT_LAUNCH_JSON_VALUE,       \
        AFM_LAUNCH_PARAM_LAUNCH_SOURCE_HUB_SEARCH_RESULTS_JSON_VALUE    \
    };


/**
 * @brief AFM_LAUNCH_PARAM_VOICE_ACTION_LAUNCH_JSON_VALUE, defines Json value for Launch - Voice Action Requested in Launch Parameter.
 */
#define AFM_LAUNCH_PARAM_VOICE_ACTION_LAUNCH_JSON_VALUE             "launch"

/**
 * @brief AFM_LAUNCH_PARAM_VOICE_ACTION_SEARCH_JSON_VALUE, defines Json value for Search - Voice Action Requested in Launch Parameter.
 */
#define AFM_LAUNCH_PARAM_VOICE_ACTION_SEARCH_JSON_VALUE             "search"

/**
 * @brief AFM_LAUNCH_PARAM_VOICE_ACTION_PLAY_JSON_VALUE, defines Json value for Play - Voice Action Requested in Launch Parameter.
 */
#define AFM_LAUNCH_PARAM_VOICE_ACTION_PLAY_JSON_VALUE               "play"

/**
 * @brief AFM_LAUNCH_PARAM_VOICE_ACTION_QUERY_JSON_VALUE, defines Json value for Query - Voice Action Requested in Launch Parameter.
 */
#define AFM_LAUNCH_PARAM_VOICE_ACTION_QUERY_JSON_VALUE              "query"



/*****************************************************************************/
/*                      NETFLIX LAUNCH PARAM DEFINES                         */
/*****************************************************************************/

#ifdef ENABLE_NETFLIX_PRE_INTEGRATED_OTT_APP

/**
 * @brief AFM_LAUNCH_PARAM_NETFLIX_URL_BASE, defines Base URL for Netflix Launch Parameter.
 */
#define AFM_LAUNCH_PARAM_NETFLIX_URL_BASE                           "--ui-query-string="

/**
 * @brief AFM_LAUNCH_PARAM_NETFLIX_LAUNCH_IID_TAG, defines Tag for Netflix User Interaction Id.
 */
#define AFM_LAUNCH_PARAM_NETFLIX_LAUNCH_IID_TAG                     "iid="

/**
 * @brief AFM_LAUNCH_PARAM_NETFLIX_SEARCH_QUERY_TAG, defines Tag for Netflix Search Query.
 * @TODO - To be tested after Feature Support is available.
 */
#define AFM_LAUNCH_PARAM_NETFLIX_SEARCH_QUERY_TAG                   "search="

/**
 * @brief AFM_LAUNCH_PARAM_NETFLIX_DEEP_LINK_TAG, defines Tag for Netflix Deep Link.
 */
#define AFM_LAUNCH_PARAM_NETFLIX_DEEP_LINK_TAG                      "m="

/**
 * @brief AFM_LAUNCH_PARAM_NETFLIX_URL_DELIMITER, defines De-Limiter for Netflix Launch Parameter.
 */
#define AFM_LAUNCH_PARAM_NETFLIX_URL_DELIMITER                      "&"

#endif /* ENABLE_NETFLIX_PRE_INTEGRATED_OTT_APP */

/*****************************************************************************/
/*                      YOUTUBE LAUNCH PARAM DEFINES                         */
/*****************************************************************************/

#ifdef ENABLE_YOUTUBE_PRE_INTEGRATED_OTT_APP

/**
 * @brief AFM_LAUNCH_PARAM_YOUTUBE_URL_BASE, defines Base URL for YouTube Launch Parameter.
 */
#define AFM_LAUNCH_PARAM_YOUTUBE_URL_BASE                           "--url=https://www.youtube.com/tv?"

/**
 * @brief AFM_LAUNCH_PARAM_YOUTUBE_LAUNCH_SOURCE_TAG, defines Tag for YouTube Launch Source.
 */
#define AFM_LAUNCH_PARAM_YOUTUBE_LAUNCH_SOURCE_TAG                  "launch="

/**
 * @brief AFM_LAUNCH_PARAM_YOUTUBE_LAUNCH_SOURCE_LAUNCHER, defines Value for Launch Source - Content Launch.
 */
#define AFM_LAUNCH_PARAM_YOUTUBE_LAUNCH_SOURCE_LAUNCHER             "launcher"

/**
 * @brief AFM_LAUNCH_PARAM_YOUTUBE_SEARCH_QUERY_TAG, defines Tag for YouTube Search Query.
 */
#define AFM_LAUNCH_PARAM_YOUTUBE_SEARCH_QUERY_TAG                   "q="

/**
 * @brief AFM_LAUNCH_PARAM_YOUTUBE_SEARCH_QUERY_SEPARATOR, defines Separator used between Keywords of YouTube Search Query.
 */
#define AFM_LAUNCH_PARAM_YOUTUBE_SEARCH_QUERY_SEPARATOR             "+"

/**
 * @brief AFM_LAUNCH_PARAM_YOUTUBE_URL_DELIMITER, defines De-Limiter for YouTube Launch Parameter.
 */
#define AFM_LAUNCH_PARAM_YOUTUBE_URL_DELIMITER                      "&"

/**
 * @brief AFM_LAUNCH_PARAM_YOUTUBE_URL_TAG, defines deeplink identifier to pass absolute URL given in deepLink value property.
 */
#define AFM_LAUNCH_PARAM_YOUTUBE_URL_TAG                            "--url="

/**
 * @brief AFM_LAUNCH_PARAM_YOUTUBE_PRELOAD_TAG, defines preload identifier in order to launch the app in Pre-loaded State.
 */
#define AFM_LAUNCH_PARAM_YOUTUBE_PRELOAD_TAG                        " --preload"

/**
 * @brief AFM_LAUNCH_PARAM_YOUTUBE_VOICE_QUERY_TAG, defines Tag for YouTube Voice Search Query.
 */
#define AFM_LAUNCH_PARAM_YOUTUBE_VOICE_QUERY_TAG                    "vq="

/**
 * @brief AFM_LAUNCH_PARAM_YOUTUBE_VOICE_SYSTEM_TAG, defines Tag for YouTube Voice System/Assistant used in the Device.
 */
#define AFM_LAUNCH_PARAM_YOUTUBE_VOICE_SYSTEM_TAG                   "vs="

/**
 * @brief AFM_LAUNCH_PARAM_YOUTUBE_VOICE_ACTION_TAG, defines Tag for YouTube Voice Action.
 */
#define AFM_LAUNCH_PARAM_YOUTUBE_VOICE_ACTION_TAG                   "va="

/* As now of the launch parameters are specific to YouTube 2022 requirements.
 * From YouTube 2023 there are few changes w.r.t launch parameters, which are captured below */
#ifndef YOUTUBE_OTT_APP_VER_2022

/**
 * @brief AFM_LAUNCH_PARAM_YOUTUBE_VOICE_ACTION_ARGS_TAG, defines Tag for YouTube Voice Action Arguments.
 */
#define AFM_LAUNCH_PARAM_YOUTUBE_VOICE_ACTION_ARGS_TAG              "vaa="

#endif /* YOUTUBE_OTT_APP_VER_2022 */

/**
 * @brief AFM_LAUNCH_PARAM_YOUTUBE_VOICE_SYSTEM_VALUE_MAP, defines Map for Voice System/Assistant to Value YouTube expects.
 */
#define AFM_LAUNCH_PARAM_YOUTUBE_VOICE_SYSTEM_VALUE_MAP             \
       { {"Others",             "0"},                               \
         {"AmazonAlexa",        "1"},                               \
         {"Nuance",             "8"} }                              \


/**
 * @brief AFM_LAUNCH_PARAM_YOUTUBE_DEFAULT_VOICE_SYSTEM_VALUE, defines Default Voice System/Assistant Value [Others] for YouTube.
 */
#define AFM_LAUNCH_PARAM_YOUTUBE_DEFAULT_VOICE_SYSTEM_VALUE         "0"

#endif /* ENABLE_YOUTUBE_PRE_INTEGRATED_OTT_APP */

/*****************************************************************************/
/*                 AMAZON PRIME VIDEO LAUNCH PARAM DEFINES                   */
/*****************************************************************************/

#ifdef ENABLE_PRIMEVIDEO_PRE_INTEGRATED_OTT_APP

/**
 * @brief AFM_LAUNCH_PARAM_PRIMEVIDEO_URL_DELIMITER, defines De-Limiter for Amazon Prime Video Launch Parameter.
 */
#define AFM_LAUNCH_PARAM_PRIMEVIDEO_URL_DELIMITER                   " "

/**
 * @brief AFM_LAUNCH_PARAM_PRIMEVIDEO_LAUNCH_SOURCE_TAG, defines Tag for Amazon Prime Video Launch Source.
 */
#define AFM_LAUNCH_PARAM_PRIMEVIDEO_LAUNCH_SOURCE_TAG               "--launch-reason="

/**
 * @brief AFM_LAUNCH_PARAM_PRIMEVIDEO_DEEP_LINK_TAG, defines Tag for Amazon Prime Video Deep Link.
 */
#define AFM_LAUNCH_PARAM_PRIMEVIDEO_DEEP_LINK_TAG                   "--deepLinkParameter="

#endif /* ENABLE_PRIMEVIDEO_PRE_INTEGRATED_OTT_APP */


using namespace cmaf_appframeworkmgr;

namespace cmaf_appframeworkmgr
{

/**
 * @brief LaunchParameter, This Class defines the data that will be used while launching the
 * Pre-Integrated OTT Application. This is also responsible for interpreting the given launch data
 * which is in JSON Format into a specific format that is required by respective OTT Application.
 */

class LaunchParameter : public QObject {
    Q_OBJECT

public:
    LaunchParameter();
    virtual ~LaunchParameter();

    /**
     * @brief createLaunchParameter, Factory Method which returns respective Launch Parameter for the given OTT App.
     * @param appId - Id of the Application for which Launch Parameter is required.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    static LaunchParameter* createLaunchParameter(eAFM_AppId appId);

    /**
     * @brief isDeepLinkArgsValid, Validates deep link properties.
     * @param deepLink - deep link object containing asset id/url and action to be performed.
     * @param launchArgs - contains Formatted Launch Arguments specific to OTT App on Success & Empty String on failure.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    static eAFM_Status isDeepLinkArgsValid(QJsonObject deepLink, QString launchArgs);

    /**
     * @brief isValidLaunchSource, Validates given Launch Source of the OTT App.
     * @param launchSource - Launch Source of the Application to be launched.
     * @return Returns true on Success & false on failure.
     */
    static bool isValidLaunchSource(QString launchSource);

    /**
     * @brief getDefaultDIALAdditionalDataURL, returns Default Additional DIAL Data URL for the given OTT App.
     * @param appId - Id of the Application for which DIAL Additional Data URL is required.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    QString getDefaultDIALAdditionalDataURL(eAFM_AppId appId);

    /**
     * @brief parseVoiceCommandArgs, Parses Voice Command Arguments.
     * @param voiceCmdArgsJson - Voice Command Arguments that needs to be parsed.
     * @param voiceSystem - Value of Voice System/Assistant parsed.
     * @param voiceAction - Value of Voice Command Action that is parsed.
     * @param actionParam - Value of Voice Action Parameters that is parsed.
     * @param queryParam - Value of Voice Query Parameters that is parsed.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
     */
    static eAFM_Status parseVoiceCommandArgs(QJsonObject voiceCmdArgsJson, QString &voiceSystem,
                                             QString &voiceAction, QString &actionParam, QString &queryParam);

    /**
     * @brief formLaunchSourceArgs, returns Formatted Launch Source Arguments for the respective OTT Application.
     * @param launchSource - Source of Launch.
     * @param launchSrcMapValue - Mapping Value of given Launch Source for the respective OTT Application.
     * @param isDialSupported - Flag indicating whether DIAL Feature is supported.
     * @param launchArgs - Returns Formatted Launch Source Arguments specific to OTT App if Supported & Empty String if not required.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    virtual eAFM_Status formLaunchSourceArgs(QString launchSource, QString launchSrcMapValue,
                                             bool isDialSupported, QString &launchArgs)=0;

    /**
     * @brief formDIALUrlArgs, returns Formatted DIAL URL Arguments for the respective OTT Application.
     * @param dialUrl - DIAL URL data.
     * @param launchArgs - Returns Formatted DIAL URL Arguments specific to OTT App if Supported & Empty String if not required.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    virtual eAFM_Status formDIALUrlArgs(QString dialUrl, QString &launchArgs)=0;

    /**
     * @brief formSearchQueryArgs, returns Formatted Search Query Arguments for the respective OTT Application.
     * @param launchSource - Source of Launch.
     * @param searchQuery - Search Query data.
     * @param launchArgs - Returns Formatted Search Query Arguments specific to OTT App if Supported & Empty String if not required.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    virtual eAFM_Status formSearchQueryArgs(QString launchSource, QString searchQuery, QString &launchArgs)=0;

    /**
     * @brief formDeepLinkArgs, returns Formatted Search Query Arguments for the respective OTT Application.
     * @param deepLink - Deep Link data.
     * @param launchArgs - Returns Formatted Deep Link Arguments specific to OTT App if Supported & Empty String if not required.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    virtual eAFM_Status formDeepLinkArgs(QJsonObject deepLink, QString &launchArgs)=0;

    /**
     * @brief formVoiceCommandArgs, returns Formatted Voice Command Arguments for the respective OTT Application.
     * @param voiceCmdArgs - Voice Command Arguments.
     * @param launchArgs - Returns Formatted Voice Command Arguments specific to OTT App if Supported & Empty String if not required.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
     */
    virtual eAFM_Status formVoiceCommandArgs(QJsonObject voiceCmdArgs, QString &launchArgs)=0;

    /**
     * @brief formDIALAdditionalDataURL, returns Formatted Additional DIAL Data URL for the given OTT App.
     * @param launchArgs - Returns Formatted Deep Link Arguments specific to OTT App if Supported & Empty String if not required.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    virtual eAFM_Status formDIALAdditionalDataURL(QString &launchArgs)=0;

    /**
     * @brief buildFormattedLaunchArgs, builds Formatted Launch Arguments for the respective OTT Application.
     * @param argumentsJSON - Generic Launch Arguments in JSON Format.
     * @param launchSrcValMaps - Mapping of Launch Source-Value for the given App.
     * @param isDialSupported - Flag indicating whether DIAL Feature is supported.
     * @param launchArgs - builds Formatted Launch Arguments specific to OTT App on Success & Empty String on failure.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status buildFormattedLaunchArgs(QJsonObject argumentsJSON, bool isDialSupported,
                                         QMap<QString, QString> launchSrcValMaps, QString &launchArgs);

protected:
    eAFM_AppId     m_appId; // Id of Application
};


#ifdef ENABLE_NETFLIX_PRE_INTEGRATED_OTT_APP
/**
 * @brief NetflixLaunchParameter, This Class defines the data that will be used while launching the
 * Pre-Integrated OTT Application. This is also responsible for interpreting the given launch data
 * which is in JSON Format into a specific format that is required by Netflix OTT Application.
 */

class NetflixLaunchParameter: public LaunchParameter  {
    Q_OBJECT

public:
    NetflixLaunchParameter();
    ~NetflixLaunchParameter();

    /**
     * @brief formLaunchSourceArgs, returns Formatted Launch Source Arguments for the Netflix OTT Application.
     * @param launchSource - Source of Launch.
     * @param launchSrcMapValue - Mapping Value of given Launch Source for the Netflix Application.
     * @param isDialSupported - Flag indicating whether DIAL Feature is supported.
     * @param launchArgs - Returns Formatted Launch Source Arguments specific to Netflix App on Success & Empty String on failure.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status formLaunchSourceArgs(QString launchSource, QString launchSrcMapValue,
                                     bool isDialSupported, QString &launchArgs);

    /**
     * @brief formDIALUrlArgs, returns Formatted DIAL URL Arguments for Netflix OTT Application.
     * @param dialUrl - DIAL URL data.
     * @param launchArgs - Returns Formatted DIAL URL Arguments specific to Netflix App on Success & Empty String on failure.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status formDIALUrlArgs(QString dialUrl, QString &launchArgs);

    /**
     * @brief formSearchQueryArgs, returns Formatted Search Query Arguments for Netflix OTT Application.
     * @param launchSource - Source of Launch.
     * @param searchQuery - Search Query data.
     * @param launchArgs - Returns Formatted Search Query Arguments specific to Netflix App on Success & Empty String on failure.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status formSearchQueryArgs(QString launchSource, QString searchQuery, QString &launchArgs);

    /**
     * @brief formDeepLinkArgs, returns Formatted Search Query Arguments for Netflix OTT Application.
     * @param deepLink - Deep Link data.
     * @param launchArgs - Returns Formatted Deep Link Arguments specific to Netflix App on Success & Empty String on failure.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status formDeepLinkArgs(QJsonObject deepLink, QString &launchArgs);

    /**
     * @brief formVoiceCommandArgs, returns Formatted Voice Command Arguments for the Netflix OTT Application.
     * @param voiceCmdArgs - Voice Command Arguments.
     * @param launchArgs - Returns Formatted Voice Command Arguments specific to Netflix App if Supported & Empty String if not required.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
     */
    eAFM_Status formVoiceCommandArgs(QJsonObject voiceCmdArgs, QString &launchArgs);

    /**
     * @brief formDIALAdditionalDataURL, returns Formatted Additional DIAL Data URL for Netflix OTT App.
     * @param launchArgs - Returns Formatted Deep Link Arguments specific to Netflix App if Supported & Empty String if not required.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status formDIALAdditionalDataURL(QString &launchArgs);
};
#endif /* ENABLE_NETFLIX_PRE_INTEGRATED_OTT_APP */


#ifdef ENABLE_YOUTUBE_PRE_INTEGRATED_OTT_APP
/**
 * @brief YouTubeLaunchParameter, This Class defines the data that will be used while launching the
 * Pre-Integrated OTT Application. This is also responsible for interpreting the given launch data
 * which is in JSON Format into a specific format that is required by YouTube OTT Application.
 */

class YouTubeLaunchParameter: public LaunchParameter  {
    Q_OBJECT

public:
    YouTubeLaunchParameter();
    ~YouTubeLaunchParameter();

    /**
     * @brief formLaunchSourceArgs, returns Formatted Launch Source Arguments for YouTube OTT Application.
     * @param launchSource - Source of Launch.
     * @param launchSrcMapValue - Mapping Value of given Launch Source for YouTube Application.
     * @param isDialSupported - Flag indicating whether DIAL Feature is supported.
     * @param launchArgs - Returns Formatted Launch Source Arguments specific to YouTube App on Success & Empty String on failure.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status formLaunchSourceArgs(QString launchSource, QString launchSrcMapValue,
                                     bool isDialSupported, QString &launchArgs);

    /**
     * @brief formDIALUrlArgs, returns Formatted DIAL URL Arguments for YouTube OTT Application.
     * @param dialUrl - DIAL URL data.
     * @param launchArgs - Returns Formatted DIAL URL Arguments specific to YouTube App on Success & Empty String on failure.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status formDIALUrlArgs(QString dialUrl, QString &launchArgs);

    /**
     * @brief formSearchQueryArgs, returns Formatted Search Query Arguments for YouTube OTT Application.
     * @param launchSource - Source of Launch.
     * @param searchQuery - Search Query data.
     * @param launchArgs - Returns Formatted Search Query Arguments specific to YouTube App on Success & Empty String on failure.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status formSearchQueryArgs(QString launchSource, QString searchQuery, QString &launchArgs);

    /**
     * @brief formDeepLinkArgs, returns Formatted Search Query Arguments for YouTube OTT Application.
     * @param deepLink - Deep Link data.
     * @param launchArgs - Returns Formatted Deep Link Arguments specific to YouTube App on Success & Empty String on failure.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status formDeepLinkArgs(QJsonObject deepLink, QString &launchArgs);

    /**
     * @brief formVoiceCommandArgs, returns Formatted Voice Command Arguments for the YouTube OTT Application.
     * @param voiceCmdArgs - Voice Command Arguments.
     * @param launchArgs - Returns Formatted Voice Command Arguments specific to YouTube App if Supported & Empty String if not required.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
     */
    eAFM_Status formVoiceCommandArgs(QJsonObject voiceCmdArgs, QString &launchArgs);

    /**
     * @brief formDIALAdditionalDataURL, returns Formatted Additional DIAL Data URL for YouTube OTT App.
     * @param launchArgs - Returns Formatted Deep Link Arguments specific to YouTube App if Supported & Empty String if not required.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status formDIALAdditionalDataURL(QString &launchArgs);

private:
    /**
     * @brief formVoiceQueryParam, returns Formatted Voice Query Params for the YouTube OTT Application.
     * @param voiceAction - Voice Action.
     * @param actionParam - Voice Action Parameters, if available.
     * @param queryParam - Voice Query Parameters, if available.
     * @param launchArgs - Returns Formatted Voice Command Arguments specific to YouTube App if Supported & Empty String if not required.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
     */
    eAFM_Status formVoiceQueryParam(QString voiceAction, QString actionParam, QString queryParam, QString &launchArgs);
};
#endif /* ENABLE_YOUTUBE_PRE_INTEGRATED_OTT_APP */


#ifdef ENABLE_PRIMEVIDEO_PRE_INTEGRATED_OTT_APP
/**
 * @brief PrimeVideoLaunchParameter, This Class defines the data that will be used while launching the
 * Pre-Integrated OTT Application. This is also responsible for interpreting the given launch data
 * which is in JSON Format into a specific format that is required by Amazon Prime Video OTT Application.
 */

class PrimeVideoLaunchParameter: public LaunchParameter  {
    Q_OBJECT

public:
    PrimeVideoLaunchParameter();
    ~PrimeVideoLaunchParameter();

    /**
     * @brief formLaunchSourceArgs, returns Formatted Launch Source Arguments for Amazon Prime OTT Application.
     * @param launchSource - Source of Launch.
     * @param launchSrcMapValue - Mapping Value of given Launch Source for Amazon Prime Application.
     * @param isDialSupported - Flag indicating whether DIAL Feature is supported.
     * @param launchArgs - Returns Formatted Launch Source Arguments specific to Amazon Prime App on Success & Empty String on failure.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status formLaunchSourceArgs(QString launchSource, QString launchSrcMapValue,
                                     bool isDialSupported, QString &launchArgs);

    /**
     * @brief formDIALUrlArgs, returns Formatted DIAL URL Arguments for Amazon Prime OTT Application.
     * @param dialUrl - DIAL URL data.
     * @param launchArgs - Returns Formatted DIAL URL Arguments specific to Amazon Prime App on Success & Empty String on failure.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status formDIALUrlArgs(QString dialUrl, QString &launchArgs);

    /**
     * @brief formSearchQueryArgs, returns Formatted Search Query Arguments for Amazon Prime OTT Application.
     * @param launchSource - Source of Launch.
     * @param searchQuery - Search Query data.
     * @param launchArgs - Returns Formatted Search Query Arguments specific to Amazon Prime App on Success & Empty String on failure.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status formSearchQueryArgs(QString launchSource, QString searchQuery, QString &launchArgs);

    /**
     * @brief formDeepLinkArgs, returns Formatted Search Query Arguments for Amazon Prime OTT Application.
     * @param deepLink - Deep Link data.
     * @param launchArgs - Returns Formatted Deep Link Arguments specific to Amazon Prime App on Success & Empty String on failure.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status formDeepLinkArgs(QJsonObject deepLink, QString &launchArgs);

    /**
     * @brief formVoiceCommandArgs, returns Formatted Voice Command Arguments for the Amazon Prime OTT Application.
     * @param voiceCmdArgs - Voice Command Arguments.
     * @param launchArgs - Returns Formatted Voice Command Arguments specific to Amazon Prime App if Supported & Empty String if not required.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
     */
    eAFM_Status formVoiceCommandArgs(QJsonObject voiceCmdArgs, QString &launchArgs);

    /**
     * @brief formDIALAdditionalDataURL, returns Formatted Additional DIAL Data URL for Amazon Prime OTT App.
     * @param launchArgs - Returns Formatted Deep Link Arguments specific to Amazon Prime App if Supported & Empty String if not required.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status formDIALAdditionalDataURL(QString &launchArgs);
};
#endif /* ENABLE_PRIMEVIDEO_PRE_INTEGRATED_OTT_APP */


}

#endif /* __LAUNCHPARAMETER_H__ */
