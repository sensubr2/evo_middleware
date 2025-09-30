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


#include "PreIntApplication.h"
#include "cmaflogger.h"
#include "AFMUtils.h"
#include "SettingsAndSystemStatusUtils.h"

/*
 *========================
 * PreIntApplication.cpp
 *========================
 * This base abstract class defines Pre-Integrated Application which will be controlled by App Framework Mgr.
 */

namespace cmaf_appframeworkmgr
{

/**
 * @brief PreIntApplication, defines base abstract class for the Pre-Integrated Applications which will be controlled by App Framework Mgr.
 */

PreIntApplication::PreIntApplication ()
{
    m_name = QString();
    m_id = AFM_APP_ID_INVALID;
    m_state = AFM_APP_STATE_NOT_RUNNING;
    m_subType = AFM_APP_SUB_TYPE_PRIMARY;
    m_version = QString();

    m_launchParam = QString();
    m_location = QString();
    m_metaInfo = QString();
    m_xAppHelperInstance = NULL;
    m_pConfigInfo = NULL;

    qDebug() << "Initializing with default Constructor";
}


PreIntApplication::PreIntApplication (int appId, QString appName)
{
    qDebug() << "Initializing with appId:" << appId << " appName:" << appName;

    m_name = appName;
    m_id = appId;
    m_state = AFM_APP_STATE_NOT_RUNNING;
    m_subType = AFM_APP_SUB_TYPE_PRIMARY;
    m_version = QString();

    m_launchParam = QString();
    m_location = QString();
    m_metaInfo = QString();
    m_xAppHelperInstance = NULL;
    m_pConfigInfo = NULL;
}


PreIntApplication::~PreIntApplication ()
{
    qDebug() << "Terminating with default Destructor";

    /* Dont delete as it is used only as reference */
    if (NULL != m_xAppHelperInstance)
    {
        m_xAppHelperInstance = NULL;
    }
}


/**
 * @brief registerAppInterface() Registers the App Helper Interface.
 * @param None.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status PreIntApplication::registerAppInterface()
{
    eAFM_Status retStatus = AFM_STATUS_SUCCESS;   //Return Status of this API

    if (NULL != m_xAppHelperInstance)
    {
        qInfo() << "xAppHelper Instance already Registered";
    }
    else
    {
        m_xAppHelperInstance = XAppHelperInterface::getInstance();
        if (NULL == m_xAppHelperInstance)
        {
            qInfo() << "Failed to Created xAppHelper Instance";
            retStatus = AFM_STATUS_FAILED;
        }
        else
        {
            qInfo() << "Successfully Created xAppHelper Instance";
        }
    }
    return retStatus;
}


/**
 * @brief deRegisterAppInterface() De-Registers the App Helper Interface.
 * @param None.
 * @return None.
 */
void PreIntApplication::deRegisterAppInterface()
{
    if (NULL != m_xAppHelperInstance)
    {
        m_xAppHelperInstance = NULL;
        qInfo() << "xAppHelper Instance Successfully De-Registered";
    }
    else
    {
        qInfo() << "xAppHelper Instance not Registered/already De-Registered";
    }

    return;
}


/**
 * @brief isAppSupportedKey () Checks if key is supported by Pre-Integrated App.
 * @param Key - value of Key.
 * @return Returns true on Success & false on failure.
 */
bool PreIntApplication::isAppSupportedKey(uint32_t key)
{
    bool supportedAppKeyFlag = false; //Return Variable

    if (NULL != m_pConfigInfo)
    {
        supportedAppKeyFlag = m_pConfigInfo->isAppSupportedKey(key);
    }
    else
    {
        qWarning() << "Invalid Configuration Instance for Pre-Integrated App:" << m_name;
    }

    return supportedAppKeyFlag;
}


/**
 * @brief isAppHotKey () Checks if given key is an hot key for Pre-Integrated App.
 * @param hotKey - Id of hot Key.
 * @return Returns true on Success & false on failure.
 */
bool PreIntApplication::isAppHotKey(uint32_t hotKey)
{
    bool hotKeyFlag = false; //Return Variable

    if (NULL != m_pConfigInfo)
    {
        hotKeyFlag = m_pConfigInfo->isAppHotKey(hotKey);
    }
    else
    {
        qWarning() << "Invalid Configuration Instance for Pre-Integrated App:" << m_name;
    }

    return hotKeyFlag;
}


/**
 * @brief isAppExitKey () Checks if given key is an exit key for Pre-Integrated App.
 * @param exitKey - value of Key.
 * @return Returns true on Success & false on failure.
 */
bool PreIntApplication::isAppExitKey(uint32_t exitKey)
{
    bool exitKeyFlag = false; //Return Variable

    if (NULL != m_pConfigInfo)
    {
        exitKeyFlag = m_pConfigInfo->isAppExitKey(exitKey);
    }
    else
    {
        qWarning() << "Invalid Configuration Instance for Pre-Integrated App:" << m_name;
    }

    return exitKeyFlag;
}


/**
 * @brief isAppSupportedSetting () Checks if given setting is supported by Pre-Integrated App.
 * @param settingName - name of Setting.
 * @return Returns true on Success & false on failure.
 */
bool PreIntApplication::isAppSupportedSetting(QString settingName)
{
    bool settingSupportedFlag = false; //Return Variable

    if (NULL != m_pConfigInfo)
    {
        settingSupportedFlag = m_pConfigInfo->isAppSupportedSetting(settingName);
    }
    else
    {
        qWarning() << "Invalid Configuration Instance for Pre-Integrated App:" << m_name;
    }

    return settingSupportedFlag;
}


/**
 * @brief isSuspendSupported() Gets Suspend Suport Status of Pre-Integrated App.
 * @param None.
 * @return true if Suspend is supported else false.
 */
bool PreIntApplication::isSuspendSupported()
{
    bool suspendSupportedFlag = false; //Return Variable

    if (NULL != m_pConfigInfo)
    {
        suspendSupportedFlag = m_pConfigInfo->isSuspendSupported();
    }
    else
    {
        qWarning() << "Invalid Configuration Instance for Pre-Integrated App:" << m_name;
    }

    return suspendSupportedFlag;
}


/**
 * @brief isDialSupported() Gets DIAL Feature Support Status of Pre-Integrated App.
 * @param None.
 * @return true if DIAL Feature is supported, else false.
 */
bool PreIntApplication::isDialSupported()
{
    bool dialSupportedFlag = false; //Return Variable

    if (NULL != m_pConfigInfo)
    {
        dialSupportedFlag = m_pConfigInfo->isDialSupported();
    }
    else
    {
        qWarning() << "Invalid Configuration Instance for Pre-Integrated App:" << m_name;
    }

    return dialSupportedFlag;
}

/**
 * @brief isFormatLaunchArgRequired() Checks if formatting of launch params required for Application.
 * @param None.
 * @return true if formatting of launch params required, else false.
 */
bool PreIntApplication::isFormatLaunchArgRequired()
{
    bool formatLaunchArg = true; //Default value is setting to true,so avoid impact to other apps

    if (NULL != m_pConfigInfo)
    {
        formatLaunchArg = m_pConfigInfo->isFormatLaunchArgRequired();
    }
    else
    {
        qWarning() << "If App doesn't need formatting of launch Params then need to define explicitly with value as false" << m_name;
    }

    return formatLaunchArg;
}

/**
* @brief isLoadingScreenRequired() Checks if app required Loading screen.
* @param None.
* @return true if app required Loading screen, else false.
*/
bool PreIntApplication::isLoadingScreenRequired()
{
    bool isLoadingSceenReqArg = false; //Default value is setting to false,so avoid impact to other apps

    if (NULL != m_pConfigInfo)
    {
        isLoadingSceenReqArg = m_pConfigInfo->isLoadingScreenRequired();
    }
    else
    {
        qWarning() << "Invalid Configuration Instance for Pre-Integrated App:" << m_name;
    }

    return isLoadingSceenReqArg;
}

/**
 * @brief getDepAppIdForLoadingScreen() fetches the dependent app Id for Loading Screen.
 * @param None.
 * @return depAppId , if dependent app required loading screen, else it will be AFM_APP_ID_INVALID.
 */
int PreIntApplication::getDepAppIdForLoadingScreen()
{
    int depAppId = AFM_APP_ID_INVALID; //Default value is setting to AFM_APP_ID_INVALID,so avoid impact to other apps

    if (NULL != m_pConfigInfo)
    {
        depAppId = m_pConfigInfo->getDepAppIdForLoadingScreen();
    }
    else
    {
        qWarning() << "If dependent app launch required is true for Laoding Screen then need to define Dep App Id explicitly " << m_name;
    }

    return depAppId;
}


/**
 * @brief getDepAppLaunchParamForLoadingScreen() fetches the dependent app launch param required for Loading Screen.
 * @param None.
 * @return Launch Param , if dependent app required loading screen else NULL.
 */
QString PreIntApplication::getDepAppLaunchParamForLoadingScreen()
{
    QString depAppLaunchParam = QString(); //Default value is setting to NULL,so avoid impact to other apps

    if (NULL != m_pConfigInfo)
    {
        depAppLaunchParam = m_pConfigInfo->getDepAppLaunchParamForLoadingScreen();
    }
    else
    {
        qWarning() << "Invalid Configuration Instance for Pre-Integrated App:" << m_name;
    }

    return depAppLaunchParam;
}


/**
 * @brief getBootToSuspendLaunchArgs() Gets Launch Arguments to be used by Pre-Integrated App
 *                                     during Boot to Suspend Scenario.
 * @param None.
 * @return Valid Launch Arguments if Available & Empty String if Launch Arguments are not Applicable.
 */
QString PreIntApplication::getBootToSuspendLaunchArgs()
{
    QString bootToSuspendLaunchArg = QString();

    if (NULL != m_pConfigInfo)
    {
        bootToSuspendLaunchArg = m_pConfigInfo->getBootToSuspendLaunchArgs();
    }
    else
    {
        qWarning() << "Invalid Configuration Instance for Pre-Integrated App:" << m_name;
    }

    return bootToSuspendLaunchArg;
}


/**
 * @brief getAppInfo() Gets List of Information about the Pre-Integrated App.
 * @param infoIdList - List of Id of Info required from the Pre-Integrated App.
 * @return List of Information about the Pre-Integrated App On Success, Empty List on Failure.
 */
QMap<int, QVariant> PreIntApplication::getAppInfo(QList<int> infoIdList)
{
    QMap<int, QVariant> appInfo = QMap<int, QVariant> (); //Return Value
    int appInfoIdx = 0; //Index of App Info in the List
    bool isInvalidAppInfo = true; //Flag to indicate Invalid App Info

    qTrace() << "infoIdList:" << infoIdList;

    if (true == infoIdList.isEmpty())
    {
        qWarning() << "Empty App Info Request List";
    }
    else
    {
        for (appInfoIdx = 0; appInfoIdx < infoIdList.size(); appInfoIdx++)
        {
            switch (infoIdList.at(appInfoIdx))
            {
                case AFM_APP_INFO_TYPE_NAME:
                {
                    appInfo.insert(AFM_APP_INFO_TYPE_NAME, m_name);
                    qInfo() << "Inserting App Name Info: " << m_name;
                }
                break;

                case AFM_APP_INFO_TYPE_VERSION:
                {
                    appInfo.insert(AFM_APP_INFO_TYPE_VERSION, m_version);
                    qInfo() << "Inserting App Version Info: " << m_version;
                }
                break;

                case AFM_APP_INFO_TYPE_METAINFO:
                {
                    appInfo.insert(AFM_APP_INFO_TYPE_METAINFO, m_metaInfo);
                    qInfo() << "Inserting App Metadata Info: " << m_metaInfo;
                }
                break;

                case AFM_APP_INFO_TYPE_SUSPEND_SUPPORT:
                {
                    if (NULL != m_pConfigInfo)
                    {
                        bool suspendSupportedFlag = m_pConfigInfo->isSuspendSupported();
                        appInfo.insert(AFM_APP_INFO_TYPE_SUSPEND_SUPPORT, suspendSupportedFlag);
                        qInfo() << "Inserting App Suspend Support: " << suspendSupportedFlag;
                    }
                    else
                    {
                        qWarning() << "Invalid AppConfig Instance for Pre-Integrated App:" << m_name;
                        appInfo.clear();
                        isInvalidAppInfo = false;
                    }
                }
                break;

                default:
                {
                    qWarning() << "InValid App Info Request: " << infoIdList.at(appInfoIdx);
                    appInfo.clear();
                    isInvalidAppInfo = false;
                }
                break;
            }

            /* Check if App Info is Valid */
            if (false == isInvalidAppInfo)
            {
                qWarning() << "Failed to get App Info";
                break;
            }
        }
    }

    return appInfo;
}


/**
 * @brief getLaunchSrcValueMapList() Gets List of Values Mapped for each of the Launch Sources
 *                                   of the given Pre-Integrated App.
 * @return Valid Value if Launch Source Mapping is available, else Empty String.
 */
QMap<QString, QString> PreIntApplication::getLaunchSrcValueMapList()
{
    QMap<QString, QString> launchSrcValueMapList = QMap<QString, QString> ();

    if (NULL != m_pConfigInfo)
    {
        launchSrcValueMapList = m_pConfigInfo->getLaunchSrcValueMapList();
    }
    else
    {
        qWarning() << "Invalid App Configuration Instance for Pre-Integrated App:" << m_name;
    }

    return launchSrcValueMapList;
}


/**
 * @brief setAppLocation() Sets Location of the Pre-Integrated App. Mostly Downloaded Location.
 * @param location - Location of the Pre-Integrated App.
 * @@return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status PreIntApplication::setAppLocation(QString location)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;   //Return Status of this API

    qTrace() << "location:" << location;

    /* Check if Pre-Integrated App Location is valid */
    if (true == isValidAppLocation(location))
    {
        m_location = location;
        retStatus = AFM_STATUS_SUCCESS;
    }
    else
    {
        qWarning() << "Invalid Location for Pre-Integrated App " << m_name;
    }

    return retStatus;
}


/**
 * @brief setVersion() Sets version of the Pre-Integrated App.
 * @param appVersion - version of the Pre-Integrated App.
 * @@return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status PreIntApplication::setVersion(QString appVersion)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;   //Return Status of this API

    qTrace() << "appVersion:" << appVersion;

    /* Check if app Version is Empty */
    if (false == appVersion.isEmpty())
    {
        m_version = appVersion;
        retStatus = AFM_STATUS_SUCCESS;
    }
    else
    {
        qDebug() << "Empty App Version";
    }

    return retStatus;
}


/**
 * @brief setMetaInfo() Sets Meta Info of the Pre-Integrated App.
 * @param appMetaInfo - Meta Info of the Pre-Integrated App.
 * @@return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status PreIntApplication::setMetaInfo(QString appMetaInfo)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;   //Return Status of this API

    qTrace() << "appMetaInfo:" << appMetaInfo;

    /* Check if App Meta info is NULL */
    if (false == appMetaInfo.isNull())
    {
        m_metaInfo = appMetaInfo;
        retStatus = AFM_STATUS_SUCCESS;
    }
    else
    {
        qDebug() << "Empty App Meta Info";
    }

    return retStatus;
}


/**
 * @brief termApp() terminates Pre-Integrated App by clearing App Specific Data.
 * @param None
 * @return None.
 */
void PreIntApplication::termApp()
{
    qInfo() << "Term Pre-Integrated App:" << m_name;

    /* De-Register xAppHelper Interface */
    deRegisterAppInterface();

    /* Destroy App Configuration Instance */
    if (NULL != m_pConfigInfo)
    {
        delete m_pConfigInfo;
        m_pConfigInfo = NULL;
    }

    return;
}


/**
 * @brief launchApp() launches Pre-Integrated App.
 * @param appState - State of the Pre-Integrated App to be launched into.
 * @param launchParam - launch parameters required by Pre-Integrated App like Dial Data, launch point info, etc..,
 * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status PreIntApplication::launchApp(eAFM_AppState appState, QString launchParam)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;   //Return Status of this API
    eAFM_Status status = AFM_STATUS_FAILED;   //Return Status of Called API's
    QString location = m_location;   //Location of Pre-Integrated App
    uint32_t xAppState = XAPP_STATE_ACTIVE; //Variable Holding Matching xAppState

    qInfo() << appState << ": Launch State Requested for App:" << m_name;

    /* TODO - Validate launch Param. Currently launch Param is optional,
       so no error is returned if it is Empty */
    if (launchParam.isEmpty())
    {
        qInfo() << "launchParam is Empty";
    }

    do
    {
        /* Check if xAppHelperInstance is valid */
        if (NULL == m_xAppHelperInstance)
        {
            qWarning() << "xAppHelperInstance is NULL";
            break;
        }

        /* Get Matching xAppState for given AppState */
        status = m_xAppHelperInstance->getMatchingXAppState(appState, xAppState);
        if ((AFM_STATUS_SUCCESS != status) || (XAPP_STATE_KILLED == xAppState))
        {
            qWarning() << appState << ":Invalid App State Requested";
            break;
        }

        /* Check if app location, mostly downloaded is valid,
           if not use default configured location */
        if (true == location.isEmpty())
        {
            /* Check if App Config Instance is valid */
            if (NULL == m_pConfigInfo)
            {
                qWarning() << "App Config Instance is NULL";
                break;
            }

            location = m_pConfigInfo->getAppLocation();
        }

        /* Request App Launch only if the location is valid */
        if (true == location.isEmpty())
        {
            qWarning() << "App Location is NULL";
            break;
        }

        qInfo() << "m_id:" << m_id << " xAppState:" << xAppState
                << " location:" << location << " launchParam:" << launchParam;
        status = m_xAppHelperInstance->launchApp(m_id, xAppState, location, launchParam);

        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Failed to Launch App for " << m_name;
            break;
        }

        /* Update Pre-Integrated App Launch Parameter */
        /* Launch Parameter for vary as per the requested Application, below are few samples */
        /* For Ex:- For YouTube Launch the Param will be = https://www.youtube.com/tv?launch=menu */
        /* For Ex:- For Netflix Launch the Param will be = --ui-query-string=iid=acbdeghi */
        /* For Ex:- For WPE based App Launch the Param will be = {"app":"wpebrowser.app.disney+",
                                        "icon":disney-nux-172x72.png,"launchUri":"//hotstar.com"} */
        /* For Ex:- For PrimeVideo Launch App Param will be = --launch-reason=remote */
        m_launchParam = launchParam;

        qInfo() << "Successfully sent request to Launch App for " << m_name;
        retStatus = AFM_STATUS_SUCCESS;
    } while(0);

    return retStatus;
}


/**
 * @brief requestAppStateChange() requests Pre-Integrated App to move to particular State.
 * @param appState - State of the Pre-Integrated App to be launched into.
 * @param appParams - Resume Params for Pre-Integrated App.
 * @param exitReason - reason for exiting the Pre-Integrated App.
 * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status PreIntApplication::requestAppStateChange(eAFM_AppState appState, QString appParams,
                                                    eAFM_ExitReason exitReason)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;   //Return Status of this API
    eAFM_Status status = AFM_STATUS_FAILED;   //Return Status of Called API's
    uint32_t xAppState = XAPP_STATE_ACTIVE; //Variable Holding Matching xAppState
    uint32_t xAppExitReason = XAPP_REASON_RESERVED; //Variable Holding Matching xApp Exit Reason

    qTrace() << appState << ": App State Requested for App:" << m_name;

    do
    {
        /* Check if xAppHelperInstance is valid */
        if (NULL == m_xAppHelperInstance)
        {
            qWarning() << "xAppHelperInstance is NULL";
            break;
        }

        /* Get Matching xAppState for given AppState */
        status = m_xAppHelperInstance->getMatchingXAppState(appState, xAppState);

        /* Check If xApp State is obtained Successfully */
        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << appState << ":Invalid App State Requested";
            break;
        }

        /* TODO - Validate app Param. Currently app Param is optional,
           so no error is returned if it is Empty */
        if (((XAPP_STATE_SUSPENDED == xAppState) || (XAPP_STATE_ACTIVE == xAppState)) &&
            (appParams.isEmpty()))
        {
            qInfo() << "appParams is Empty";
        }

        /* Validate Exit Reason, if the request is to Kill/Suspend the App */
        if ((XAPP_STATE_KILLED == xAppState) || (XAPP_STATE_SUSPENDED == xAppState))
        {
            status = m_xAppHelperInstance->getMatchingXAppExitReason(exitReason, xAppExitReason);
            if (AFM_STATUS_SUCCESS != status)
            {
                qWarning() << "Invalid exitReason:" << exitReason;
                break;
            }
        }

        /* Request App State */
        status = m_xAppHelperInstance->requestAppState(m_id, xAppState, appParams, xAppExitReason);
        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Failed to Request State for App " << m_name;
            break;
        }

        /* Update Pre-Integrated App Launch Parameter */
        /* Application Parameter for Killed(XAPP_STATE_KILLED) & Suspend(XAPP_STATE_SUSPENDED) State
           won't be Set and will be Empty */
        if (XAPP_STATE_ACTIVE == xAppState)
        {
            /* Application Parameter for Active State (XAPP_STATE_ACTIVE) will be used as Launch Parameter
               for the desired application */
            /* For Ex:- For YouTube Launch the App Param will be = https://www.youtube.com/tv?launch=menu */
            /* For Ex:- For Netflix Launch the App Param will be = --ui-query-string=iid=acbdeghi */
            /* For Ex:- For WPE based Launch the App Param will be = {"app":"wpebrowser.app.disney+",
                                          "icon":disney-nux-172x72.png,"launchUri":"//astro.hotstar.com"} */
            /* For Ex:- For PrimeVideo Launch App Param will be = --launch-reason=remote */
            m_launchParam = appParams;
        }

        qInfo() << "Successfully sent request to Change App State for " << m_name;
        retStatus = AFM_STATUS_SUCCESS;
    } while(0);

    return retStatus;
}


/**
 * @brief changeAppSetting() requests to change Pre-Integrated App setting.
 * @param settingName - Name of the setting changed.
 * @param settingValue - value of the setting changed.
 * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status PreIntApplication::changeAppSetting(QString settingName, QString settingValue)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;   //Return Status of this API
    SettingsAndSystemStatusUtils settingNSysStatusUtil = SettingsAndSystemStatusUtils(); //Settings Util

    qTrace() << "Request for Changing App Setting " << settingName
             << ":" << settingValue << " for App:" << m_name;

    /* Validate App Setting & Value */
    if (true == settingNSysStatusUtil.isValidSettingName(settingName))
    {
        /* Validate Setting Value */
        if (false == settingNSysStatusUtil.isValidSysSettingValue(settingName, settingValue))
        {
            qWarning() << "Invalid Supported Settings Value:" << settingValue
                       << " for the given Setting:" << settingName;
        }
        else
        {
            /* Check if xAppHelperInstance is valid */
            if (NULL != m_xAppHelperInstance)
            {
                /* Change App Setting */
                retStatus = m_xAppHelperInstance->changeAppSetting(m_id, settingName, settingValue);

                if (AFM_STATUS_SUCCESS != retStatus)
                {
                    qWarning() << "Failed to Change App Setting:" << settingName
                               << " with Value:" << settingValue << " for App:" << m_name;
                    retStatus = AFM_STATUS_FAILED;
                }
                else
                {
                    qInfo() << "Successfully sent request to change App Setting:" << settingName
                            << " with Value:" << settingValue << " for App:" << m_name;
                }
            }
            else
            {
                qWarning() << "xAppHelperInstance is NULL";
            }
        }
    }
    else
    {
        qWarning() << settingName << ":Invalid App Setting Requested";
    }
    return retStatus;
}


/**
 * @brief processKey() sends key to Pre-Integrated App for processing.
 * @param key - key to be sent to either Pre-Integrated App  or System App for processing.
 * @param keyState - State of key sent for processing.
 * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status PreIntApplication::processKey(uint32_t key, eAFM_KeyState keyState)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;   //Return Status of this API

    qTrace() << "App Notify Request for Key " << key
             << ":" << keyState << " for App:" << m_name;

    /* Validate CDI Key Values */
    if (true == isValidCDIKeyId (key))
    {
        /* For now, validate key State */
        if (true == isValidKeyState(keyState))
        {
            qTrace() << "keyState:" << keyState <<" is Valid";
            if (NULL != m_xAppHelperInstance)
            {

                /* Send Keys to Pre-Integrated App */
                retStatus = m_xAppHelperInstance->processKey(m_id, key, keyState);

                if (AFM_STATUS_SUCCESS != retStatus)
                {
                    qWarning() << "Failed to Send Keys for App:" << m_name;
                    retStatus = AFM_STATUS_FAILED;
                }
                else
                {
                    qInfo() << "Successfully sent Key request to App:" << m_name;
                }
            }
            else
            {
                qWarning() << "xAppHelperInstance is NULL";
            }
        }
        else
        {
            qWarning() << keyState << ":Invalid Key State Passed for Key:" << hex << key;
        }
    }
    else
    {
        qWarning() << ":Invalid CDI Key:" << hex << key;
    }
    return retStatus;
}


} //namespace cmaf_appframeworkmgr
