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

#include <QJsonObject>
#include <QJsonArray>

#include "cmaflogger.h"
#include "PreIntSysAppConfig.h"
#include "AFMConfigDefs.h"
#include "AFMUtils.h"

/*
 *========================
 * PreIntSysAppConfig.cpp
 *========================
 * This class defines list of Configuration used by Pre-Integrated Sys Application.
 * This include data like App Location, App Settings & SuspendSupport Flag.
 */

namespace cmaf_appframeworkmgr
{

/**
 * @brief PreIntSysAppConfig, defines list of Configuration used by Pre-Integrated Sys Application.
 * This include data like App Location, App Settings & SuspendSupport Flag.
 */

PreIntSysAppConfig::PreIntSysAppConfig ()
{
    m_location = QString();
    m_isSuspendSupported = false;
    m_bootToSuspendArgs = QString();
    m_settingList = QStringList();
    m_keyList = QList<uint32_t>();

    qDebug() << "Initializing with default Constructor";
}


PreIntSysAppConfig::~PreIntSysAppConfig ()
{
    qDebug() << "Terminating with default Destructor";
}


/**
 * @brief parseAppConfigData - Parses Sys Apps Info and returns the info.
 * @param sysAppName - Name of the Sys App for which Configuration needs to be parsed.
 * @param sysAppObjJson - Sys Apps Info Data in JsonObject Format.
 * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
 */
eAFM_Status PreIntSysAppConfig::parseAppConfigData(const QString sysAppName, QJsonObject sysAppObjJson)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;  // Return Status of API

    qTrace() << "Parse Config data for Sys App:" << sysAppName;

    do
    {
        /* Check if Sys App Info is Empty */
        if((true == sysAppObjJson.isEmpty()) || (true == sysAppName.isEmpty()))
        {
            qWarning() << "Sys App Info is empty";
            break;
        }

        /* Check if Sys App has App Location */
        if ((false == sysAppObjJson.contains(AFM_CONFIG_APP_PATH_TOKEN)) ||
            (false == sysAppObjJson[AFM_CONFIG_APP_PATH_TOKEN].isString()))
        {
            qWarning() << "Application Location is missing in " << sysAppObjJson;
            break;
        }

        /* Parse & Validate App Location */
        QString appLocation = sysAppObjJson[AFM_CONFIG_APP_PATH_TOKEN].toString();
        /* Check if Sys App Location is valid */
        if (true == appLocation.isEmpty())
        {
            qWarning() << "Invalid App Location for App " << sysAppName;
            break;
        }

        qInfo() << "Valid App Location:" << appLocation << " for App " << sysAppName;
        /* Set Sys Application Location */
        m_location = appLocation;

        /* Check if each system App has Supported Keys List */

        /* Note:   System Apps supporting Keys is optaional,
            so no need to break, if App keys are not present*/
        if ((false == sysAppObjJson.contains(AFM_CONFIG_APP_KEYS_TOKEN)) ||
            (false == sysAppObjJson[AFM_CONFIG_APP_KEYS_TOKEN].isArray()))
        {
            qWarning() << "Supported Key List is missing in " << sysAppObjJson;
        }
        /* Parse and Validate Keys supported in Apps */
        QJsonArray keyListJson = sysAppObjJson[AFM_CONFIG_APP_KEYS_TOKEN].toArray();
        QList<uint32_t> validKeyList = parseKeyConfigData(keyListJson);
        if (true == validKeyList.isEmpty())
        {
            qWarning() << "Failed to Parse & Validate App key List";
        }
        /* Set System Application Key List */
        qDebug() << "Supported App key List = " << validKeyList;
        m_keyList = validKeyList;

        /* Check if each Sys App has Supported Settings List */
        if ((false == sysAppObjJson.contains(AFM_CONFIG_APP_SETTINGS_TOKEN)) ||
            (false == sysAppObjJson[AFM_CONFIG_APP_SETTINGS_TOKEN].isArray()))
        {
            qWarning() << "Supported Settings List is missing in " << sysAppObjJson;
            break;
        }

        /* Parse and validate Settings supported */
        QJsonArray settingsListJson = sysAppObjJson[AFM_CONFIG_APP_SETTINGS_TOKEN].toArray();
        QStringList validSettingList = parseSettingsConfigData(settingsListJson);
        if (true == validSettingList.isEmpty())
        {
            qWarning() << "Failed to Parse & Validate App Settings List";
            break;
        }

        qDebug() << "Valid App Settings List = " << validSettingList;
        m_settingList = validSettingList;

        /* Check if each Sys App Supports Suspend */
        if ((false == sysAppObjJson.contains(AFM_CONFIG_APP_SUSPEND_SUPPORT_TOKEN)) ||
            (false == sysAppObjJson[AFM_CONFIG_APP_SUSPEND_SUPPORT_TOKEN].isBool()))
        {
            qWarning() << "Suspend Support Flag is missing in " << sysAppObjJson;
            break;
        }

        /* Parse Suspend Support */
        bool appSuspendSupport = sysAppObjJson[AFM_CONFIG_APP_SUSPEND_SUPPORT_TOKEN].toBool();
        qDebug() << sysAppName << "App Suspend Support:" << appSuspendSupport;
        m_isSuspendSupported = appSuspendSupport;

        /* Check if the System App has Boot To Suspend Launch Argument Configured */
        /* This is an optional configuration for System App */
        QString bootToSuspendArgs = QString();
        if ((false == sysAppObjJson.contains(AFM_CONFIG_APP_BOOT_TO_SUSPEND_LAUNCH_ARGS)) ||
            (false == sysAppObjJson[AFM_CONFIG_APP_BOOT_TO_SUSPEND_LAUNCH_ARGS].isString()))
        {
            qInfo() << "Boot To Suspend Launch Argument is not Configured in " << sysAppObjJson
                    << ".Ignoring...";
        }
        else
        {
            /* Parse and validate Boot To Suspend Launch Argument */
            bootToSuspendArgs = sysAppObjJson[AFM_CONFIG_APP_BOOT_TO_SUSPEND_LAUNCH_ARGS].toString();

            /* Check if Boot To Suspend Launch Argument is Valid */
            if (false == bootToSuspendArgs.isEmpty())
            {
                qDebug() << "Boot to Suspend Launch Argument = " << bootToSuspendArgs;
                m_bootToSuspendArgs = bootToSuspendArgs;
            }
            else
            {
                qWarning() << "Invalid Boot to Suspend Launch Argument. Ignoring...";
                break;
            }
        }

        retStatus = AFM_STATUS_SUCCESS;

    } while(0);

    /* Reset the Sys App Config to default in case of failure */
    if (AFM_STATUS_SUCCESS != retStatus)
    {
        resetData();
    }

    return retStatus;
}


/**
 * @brief resetData() resets all configuration of Pre-Integrated System App to default values.
 * @return None.
 */
void PreIntSysAppConfig::resetData()
{
    qDebug() << "Reseting Pre-Integrated Sys App Config Data to Default Values";
    m_location.clear();
    m_bootToSuspendArgs.clear();
    m_isSuspendSupported = false;
    m_settingList.clear();
    m_keyList.clear();
}


/**
 * @brief isAppHotKey () Checks if given key is an hot key for Pre-Integrated OTT App.
 * @param hotKey - Id of hot Key.
 * @return Returns true on Success & false on failure.
 */
bool PreIntSysAppConfig::isAppHotKey(uint32_t hotKey)
{
    /* Currently there is no requirement to support Hot Keys for Pre-Integrated System App */
    /* The Launch of Pre-Integrated System App is dependent on Pre-Integrated OTT App */
    qTrace() << "hotKey:" << hotKey;
    return false;
}

/**
 * @brief isAppExitKey () Checks if given key is an exit key for Pre-Integrated OTT App.
 * @param exitKey - value of Key.
 * @return Returns true on Success & false on failure.
 */
bool PreIntSysAppConfig::isAppExitKey(uint32_t exitKey)
{
    /* Currently there is no requirement to support Exit Keys for Pre-Integrated System App */
    /* The Exit of Pre-Integrated System App is dependent on Pre-Integrated OTT App */
    qTrace() << "exitKey:" << exitKey;
    return false;
}


/**
 * @brief isDialSupported() Gets DIAL Feature Support Status of Pre-Integrated OTT App.
 * @param None.
 * @return true if DIAL Feature is supported, else false.
 */
bool PreIntSysAppConfig::isDialSupported()
{
    /* Currently there is no requirement to support DIAL for Pre-Integrated System App */
    return false;
}

/**
* @brief isFormatLaunchArgRequired() Checks if formatting of launch params required for Application.
* @param None.
* @return true if formatting of launch params required, else false.
*/
bool PreIntSysAppConfig::isFormatLaunchArgRequired()
{
    /* Currently there is no requirement to support Formatting of Launch Arguments for Pre-Integrated System App */
    return false;
}

/**
* @brief isLoadingScreenRequired() Checks if app required Loading screen.
* @param None.
* @return true if app required Loading screen, else false.
*/
bool PreIntSysAppConfig::isLoadingScreenRequired()
{
    /* Currently there is no support for loading screen for applications - by default it is set as false */
    return false;
}

/**
* @brief getDepAppIdForLoadingScreen() fetches the dependent app Id for Loading Screen.
* @param None.
* @return depAppId, if dependent app required loading screen, else it will be AFM_APP_ID_INVALID.
*/
int PreIntSysAppConfig::getDepAppIdForLoadingScreen()
{
    /* Currently there is no requirement to fetching dependent AppId for loading screen for Pre-Integrated System App */
    return AFM_APP_ID_INVALID;
}

/**
* @brief getDepAppLaunchParamForLoadingScreen() fetches the dependent app launch param required for Loading Screen.
* @param None.
* @return Launch Param , if dependent app required loading screen, else NULL.
*/
QString PreIntSysAppConfig::getDepAppLaunchParamForLoadingScreen()
{
    /* Currently there is no requirement to support Fetching Dependent App Launch Param for Pre-Integrated System App */
    return QString();
}

/**
 * @brief getDependentAppIdList() Gets List of Ids of dependent Apps for the Pre-Integrated System App.
 * @param None.
 * @return Empty List as it deosn't support Dependent Apps.
 */
QList<int> PreIntSysAppConfig::getDependentAppIdList()
{
    return QList<int>();
}

/**
 * @brief getLaunchSrcValueMapList() Gets List of Values Mapped for each of the Launch Sources
 *                                   of the given Pre-Integrated Sys App.
 * @return Valid Value if Launch Source Mapping is available, else Empty String.
 */
QMap<QString, QString> PreIntSysAppConfig::getLaunchSrcValueMapList()
{
    /* Currently there is no requirement to support Launch Source Pre-Integrated System App */
    /* So Return Empty Mapping */
    return QMap<QString, QString>();
}


}
