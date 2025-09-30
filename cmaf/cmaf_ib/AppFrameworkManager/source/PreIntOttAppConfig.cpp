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
#include "PreIntOttAppConfig.h"
#include "AFMConfigDefs.h"
#include "AFMKeyDefs.h"
#include "AFMUtils.h"
#include "LaunchParameter.h"

/*
 *========================
 * PreIntOttAppConfig.cpp
 *========================
 * This class defines list of Configuration used by Pre-Integrated OTT Application.
 * This include data like App Location, App HotKey, App Keys, App ExitKeys,
 * App Settings & SuspendSupport Flag.
 */

namespace cmaf_appframeworkmgr
{

/**
 * @brief PreIntOttAppConfig, defines list of Configuration used by Pre-Integrated OTT Application.
 * This include data like App Location, App HotKey, App Keys, App ExitKeys,
 * App Settings & SuspendSupport Flag.
 */

PreIntOttAppConfig::PreIntOttAppConfig ():
    m_hotKey(0),
    m_isDialSupported(false)

{
    m_location = QString();
    m_isSuspendSupported = false;
    m_isFormatLaunchArgRequired = true;
    m_isLoadingScreenRequired = false;
    m_depAppIdForLoadingScreen = AFM_APP_ID_INVALID;
    m_depAppLoadingScreenParam = QString();
    m_bootToSuspendArgs = QString();
    m_keyList = QList<uint32_t>();
    m_exitKeyList = QList<uint32_t>();
    m_settingList = QStringList();
    m_dependentAppIdList = QList<int>();
    m_launchSrcValueMap = QMap<QString, QString>();

    qDebug() << "Initializing with default Constructor";
}


PreIntOttAppConfig::~PreIntOttAppConfig ()
{
    qDebug() << "Terminating with default Destructor";
}


/**
 * @brief resetData() resets all configuration of Pre-Integrated OTT App to default values.
 * @return None.
 */
void PreIntOttAppConfig::resetData()
{
    qDebug() << "Reseting Pre-Integrated OTT App Config Data to Default Values";
    m_hotKey = 0;
    m_location.clear();
    m_keyList.clear();
    m_exitKeyList.clear();
    m_settingList.clear();
    m_bootToSuspendArgs.clear();
    m_dependentAppIdList.clear();
    m_launchSrcValueMap.clear();
    m_isSuspendSupported = false;
    m_isDialSupported = false;
    m_isFormatLaunchArgRequired = true;
    m_isLoadingScreenRequired = false;
    m_depAppIdForLoadingScreen = AFM_APP_ID_INVALID;
    m_depAppLoadingScreenParam = QString();
}


/**
 * @brief parseAppConfigData - Parses OTT Apps Info and returns the info.
 * @param ottAppName - Name of the OTT App for which Configuration needs to be parsed.
 * @param ottAppObjJson - OTT Apps Info Data in JsonObject Format.
 * @return Returns OTT Application Info Parsed & Validated on Success &
 *                 NULL on failure.
 */
eAFM_Status PreIntOttAppConfig::parseAppConfigData(const QString ottAppName, QJsonObject ottAppObjJson)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;  // Return Status of API
    eAFM_Status status = AFM_STATUS_FAILED;  // Status of called API's

    qTrace() << "Parse Config data for OTT App:" << ottAppName;

    do
    {
        /* Check if OTT App Info is Empty */
        if((true == ottAppObjJson.isEmpty()) || (true == ottAppName.isEmpty()))
        {
            qWarning() << "OTT App Info is empty";
            break;
        }

        /* Check if OTT App has App Location */
        if ((false == ottAppObjJson.contains(AFM_CONFIG_APP_PATH_TOKEN)) ||
            (false == ottAppObjJson[AFM_CONFIG_APP_PATH_TOKEN].isString()))
        {
            qWarning() << "Application Location is missing in " << ottAppObjJson;
            break;
        }

        /* Parse & Validate App Location */
        QString appLocation = ottAppObjJson[AFM_CONFIG_APP_PATH_TOKEN].toString();
        /* Check if OTT App Location is valid */
        if (true == appLocation.isEmpty())
        {
            qWarning() << "Invalid App Location for App " << ottAppName;
            break;
        }

        qInfo() << "Valid App Location:" << appLocation << " for App " << ottAppName;
        /* Set OTT Application Location */
        m_location = appLocation;

        /* Check if the OTT App has Hot Key Configured */
        /* This is an optional configuration for OTT App */
        QString hotKeyString = QString();
        uint32_t validHotKeyId = 0;
        if ((false == ottAppObjJson.contains(AFM_CONFIG_APP_HOT_KEY_TOKEN)) ||
            (false == ottAppObjJson[AFM_CONFIG_APP_HOT_KEY_TOKEN].isString()))
        {
            qWarning() << "Hot Key is not Configured in " << ottAppObjJson << ".Ignoring...";
        }
        else
        {
            /* Parse and validate App Hot Key */
            hotKeyString = ottAppObjJson[AFM_CONFIG_APP_HOT_KEY_TOKEN].toString();

            /* Check if Hot Key is Valid */
            /* As Hot Key is Optional for an App, Set Hot Key only if its available */
            status = getMatchingHDIKeyId(hotKeyString, &validHotKeyId);
            if (AFM_STATUS_SUCCESS == status)
            {
                qDebug() << "App Hot Key = " << hex << validHotKeyId;
                m_hotKey = validHotKeyId;
            }
            else
            {
                qWarning() << "Invalid App Hot Key Found: " << hotKeyString << ".Ignoring...";
            }
        }

        /* Check if each OTT App has Supported Keys List */
        if ((false == ottAppObjJson.contains(AFM_CONFIG_APP_KEYS_TOKEN)) ||
            (false == ottAppObjJson[AFM_CONFIG_APP_KEYS_TOKEN].isArray()))
        {
            qWarning() << "Supported Key List is missing in " << ottAppObjJson;
            break;
        }

        /* Parse and Validate Keys supported */
        QJsonArray keyListJson = ottAppObjJson[AFM_CONFIG_APP_KEYS_TOKEN].toArray();
        QList<uint32_t> validKeyList = parseKeyConfigData(keyListJson);
        if (true == validKeyList.isEmpty())
        {
            qWarning() << "Failed to Parse & Validate App key List";
            break;
        }

        /* Set OTT Application Key List */
        qDebug() << "Supported App key List = " << validKeyList;
        m_keyList = validKeyList;

        /* Check if each OTT App has Exit Keys List */
        /* This is an optional configuration for OTT App */
        QList<uint32_t> validExitKeyList = QList<uint32_t>();
        if ((false == ottAppObjJson.contains(AFM_CONFIG_APP_EXIT_KEYS_TOKEN)) ||
            (false == ottAppObjJson[AFM_CONFIG_APP_EXIT_KEYS_TOKEN].isArray()))
        {
            qInfo() << "App Exit Key List is missing in " << ottAppObjJson << ".Ignoring...";
        }
        else
        {
            /* Parse and validate App Exit Keys */
            QJsonArray exitKeyListJson = ottAppObjJson[AFM_CONFIG_APP_EXIT_KEYS_TOKEN].toArray();
            validExitKeyList = parseKeyConfigData(exitKeyListJson);
            if (true == validExitKeyList.isEmpty())
            {
                qWarning() << "No Valid App Exit Key List Found";
            }
            else
            {
                qDebug() << "App Exit key List = " << validExitKeyList;
                m_exitKeyList = validExitKeyList;
            }
        }

        /* Check if each OTT App has Supported Settings List */
        if ((false == ottAppObjJson.contains(AFM_CONFIG_APP_SETTINGS_TOKEN)) ||
            (false == ottAppObjJson[AFM_CONFIG_APP_SETTINGS_TOKEN].isArray()))
        {
            qWarning() << "Supported Settings List is missing in " << ottAppObjJson;
            break;
        }

        /* Parse and validate Settings supported */
        QJsonArray settingsListJson = ottAppObjJson[AFM_CONFIG_APP_SETTINGS_TOKEN].toArray();
        QStringList validSettingList = parseSettingsConfigData(settingsListJson);
        if (true == validSettingList.isEmpty())
        {
            qWarning() << "Failed to Parse & Validate App Settings List";
            break;
        }

        qDebug() << "Valid App Settings List = " << validSettingList;
        m_settingList = validSettingList;

        /* Check if each OTT App Supports Suspend */
        if ((false == ottAppObjJson.contains(AFM_CONFIG_APP_SUSPEND_SUPPORT_TOKEN)) ||
            (false == ottAppObjJson[AFM_CONFIG_APP_SUSPEND_SUPPORT_TOKEN].isBool()))
        {
            qWarning() << "Suspend Support Flag is missing in " << ottAppObjJson;
            break;
        }

        /* Parse Suspend Support */
        bool appSuspendSupport = ottAppObjJson[AFM_CONFIG_APP_SUSPEND_SUPPORT_TOKEN].toBool();
        qDebug() << ottAppName << "App Suspend Support:" << appSuspendSupport;
        m_isSuspendSupported = appSuspendSupport;

        /* Check if each OTT App Supports DIAL Feature */
        if ((false == ottAppObjJson.contains(AFM_CONFIG_APP_DIAL_SUPPORT_TOKEN)) ||
            (false == ottAppObjJson[AFM_CONFIG_APP_DIAL_SUPPORT_TOKEN].isBool()))
        {
            qWarning() << "DIAL Feature Support Flag is missing in " << ottAppObjJson;
            break;
        }

        /* Checks if formatting of launch params required for Application.*/
        if ((false == ottAppObjJson.contains(AFM_CONFIG_APP_FORMAT_LAUNCH_ARG_TOKEN)) ||
            (false == ottAppObjJson[AFM_CONFIG_APP_FORMAT_LAUNCH_ARG_TOKEN].isBool()))
        {
            qWarning() << "isFormattedLaunchArg Field is not available. By Default Formatting of Launch Arguments will be applied. " << ottAppObjJson;
        }
        else
        {
            /* Parse Formatting of Launch Args Flag */
            bool appFormatLaunchArg = ottAppObjJson[AFM_CONFIG_APP_FORMAT_LAUNCH_ARG_TOKEN].toBool();
            qDebug() << ottAppName << "App Formatting of Launch Args :" << appFormatLaunchArg;
            m_isFormatLaunchArgRequired = appFormatLaunchArg;
        }

        /* Checks if App Loading Screen.Info Array Configured */
        if ((false == ottAppObjJson.contains(AFM_CONFIG_APP_LOADING_SCREEN_INFO_TOKEN)) ||
            (false == ottAppObjJson[AFM_CONFIG_APP_LOADING_SCREEN_INFO_TOKEN].isObject()))
        {
            qInfo() << "Loading Screen Info is not Configured in " << ottAppObjJson
                    << ".Ignoring...";
        }
        else
        {
            /* Parse and Store Loading Screen Info Data */
            QJsonObject loadingScreenInfoJsonObject = ottAppObjJson[AFM_CONFIG_APP_LOADING_SCREEN_INFO_TOKEN].toObject();
            status = parseLoadingScreenInfo(loadingScreenInfoJsonObject);
            if (AFM_STATUS_SUCCESS == status)
            {
                qInfo() << "Successfully Parsed the Loading Screen Info Data";
            }
            else
            {
                qWarning() << "Loading Screen Info Parsing is failed" ;
                break;
            }
        }

        /* Check if the OTT App has Boot To Suspend Launch Argument Configured */
        /* This is an optional configuration for OTT App */
        QString bootToSuspendArgs = QString();
        if ((false == ottAppObjJson.contains(AFM_CONFIG_APP_BOOT_TO_SUSPEND_LAUNCH_ARGS)) ||
            (false == ottAppObjJson[AFM_CONFIG_APP_BOOT_TO_SUSPEND_LAUNCH_ARGS].isString()))
        {
            qInfo() << "Boot To Suspend Launch Argument is not Configured in " << ottAppObjJson
                    << ".Ignoring...";
        }
        else
        {
            /* Parse and validate Boot To Suspend Launch Argument */
            bootToSuspendArgs = ottAppObjJson[AFM_CONFIG_APP_BOOT_TO_SUSPEND_LAUNCH_ARGS].toString();

            /* Check if Boot To Suspend Launch Argument is Valid */
            if (false == bootToSuspendArgs.isEmpty())
            {
                qDebug() << "Boot to Suspend Launch Argument = " << bootToSuspendArgs;
                m_bootToSuspendArgs = bootToSuspendArgs;
            }
            else
            {
                qWarning() << "Null/Empty Boot to Suspend Launch Argument. Ignoring...";
                break;
            }
        }

        /* Check if each OTT App has Dependent Apps List */
        /* This is an optional configuration for OTT App */
        QList<int> validDependentAppList = QList<int>();
        if ((false == ottAppObjJson.contains(AFM_CONFIG_DEPENDENT_APPS_TOKEN)) ||
            (false == ottAppObjJson[AFM_CONFIG_DEPENDENT_APPS_TOKEN].isArray()))
        {
            qInfo() << "Dependent App List is missing in " << ottAppObjJson << ".Ignoring...";
        }
        else
        {
            /* Parse and validate Dependent App List */
            QJsonArray dependentAppListJson = ottAppObjJson[AFM_CONFIG_DEPENDENT_APPS_TOKEN].toArray();
            validDependentAppList = parseDependentApps(dependentAppListJson);
            if (true == validDependentAppList.isEmpty())
            {
                qWarning() << "No Valid Dependent App List is Found";
            }
            else
            {
                qDebug() << "Dependent App List = " << validDependentAppList;
                m_dependentAppIdList = validDependentAppList;
            }
        }

        /* Check if each OTT App has App Launch Source to Value Mapping */
        /* This is an optional configuration for OTT App */
        QMap<QString, QString> validAppLaunchSrcValMaps = QMap<QString, QString>();
        if ((false == ottAppObjJson.contains(AFM_CONFIG_APP_LAUNCH_SRC_VAL_MAPS_TOKEN)) ||
            (false == ottAppObjJson[AFM_CONFIG_APP_LAUNCH_SRC_VAL_MAPS_TOKEN].isArray()))
        {
            qInfo() << "App Launch Source to Value Mapping is missing/invalid in " << ottAppObjJson
                    << ".Ignoring...";
        }
        else
        {
            /* Parse and validate App Launch Source to Value Mapper List */
            QJsonArray appLaunchSrcMapJson = ottAppObjJson[AFM_CONFIG_APP_LAUNCH_SRC_VAL_MAPS_TOKEN].toArray();
            validAppLaunchSrcValMaps = parseAppLaunchSrcValueMaps(appLaunchSrcMapJson);
            if (true == validAppLaunchSrcValMaps.isEmpty())
            {
                qWarning() << "No Valid App Launch Source to Value Mapping is Found";
            }
            else
            {
                qDebug() << "App Launch Source to Value Mapping = " << validAppLaunchSrcValMaps;
                m_launchSrcValueMap = validAppLaunchSrcValMaps;
            }
        }

        /* Parse DIAL Feature Support */
        bool appDialSupport = ottAppObjJson[AFM_CONFIG_APP_DIAL_SUPPORT_TOKEN].toBool();
        qDebug() << ottAppName << "App DIAL Feature Support:" << appDialSupport;
        m_isDialSupported = appDialSupport;

        retStatus = AFM_STATUS_SUCCESS;

    } while(0);

    /* Reset the OTT App Config to default in case of failure */
    if (AFM_STATUS_SUCCESS != retStatus)
    {
        resetData();
    }

    return retStatus;
}


/**
 * @brief parseLoadingScreenInfo - Parses Loading Screen Info Data.
 * @param loadingScreenObjectJson - Loading Screen Info Data in JsonObject Format.
 * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
 */
eAFM_Status PreIntOttAppConfig::parseLoadingScreenInfo(QJsonObject loadingScreenObjectJson)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;  // Return Status of API

    qTrace() << "parseLoadingScreenInfo = " << loadingScreenObjectJson;

    do
    {
        /* Check if Json Array data is valid */
        if (true == loadingScreenObjectJson.isEmpty())
        {
            qWarning() << "Invalid Loading Screen Info Mapping data";
            break;
        }

        /* Parse Loading Screen Required Flag */
        if ((false == loadingScreenObjectJson.contains(AFM_CONFIG_APP_LOADING_SCREEN_REQ_TOKEN)) ||
            (false == loadingScreenObjectJson[AFM_CONFIG_APP_LOADING_SCREEN_REQ_TOKEN].isBool()))
        {
            qWarning() << "isLoadingScreenRequired flag is Missing";
            break;
        }

        /* Parse Dependent App Launch Required flag for App Loading Screen */
        bool appLoadingScreenReqArg = loadingScreenObjectJson[AFM_CONFIG_APP_LOADING_SCREEN_REQ_TOKEN].toBool();

        if (false == appLoadingScreenReqArg)
        {
            qWarning() << "isLoadingScreenRequired flag is not enabled ";
            break;
        }

        /* Store the Dependent App Launch Required flag for App Loading Screen */
        m_isLoadingScreenRequired = appLoadingScreenReqArg;
        qInfo() << "Dep App Launch Required for Loading Screen : " << m_isLoadingScreenRequired;

        /* Parse Dependent App Name for Loading Screen*/
        if ((false == loadingScreenObjectJson.contains(AFM_CONFIG_DEP_APP_NAME_FOR_LOADING_SCREEN)) ||
            (false == loadingScreenObjectJson[AFM_CONFIG_DEP_APP_NAME_FOR_LOADING_SCREEN].isString()))
        {
            qWarning() << "Dependent OTT App Id for Loading Screen is missing";
            break;
        }

        /* Extract Dependent App Name for Loading Screen */
        QString depAppName = loadingScreenObjectJson[AFM_CONFIG_DEP_APP_NAME_FOR_LOADING_SCREEN].toString();

        /* Check if Dependent App Name is Valid .If yes then fetch the App Id */
        int appId = getMatchingAppId(depAppName);
        if (AFM_APP_ID_INVALID == appId)
        {
            qWarning() << "Invalid Dependent OTT App Id for Loading Screen";
            break;
        }

        /* Store Dependent App Id for Loading Screen */
        m_depAppIdForLoadingScreen = appId;
        qInfo() << "Dependent App Id for Loading Screen :" << m_depAppIdForLoadingScreen;

        /* Parse Dependent OTT App Screen Launch Param for Loading Screen*/
        if ((false == loadingScreenObjectJson.contains(AFM_CONFIG_DEP_APP_LAUNCH_PARAM_FOR_LOADING_SCREEN)) ||
            (false == loadingScreenObjectJson[AFM_CONFIG_DEP_APP_LAUNCH_PARAM_FOR_LOADING_SCREEN].isString()))
        {
            qWarning() << "Dependent OTT App Loading Screen Param is missing";
            break;
        }

        /* Parse & Validate Launch Param of Dependent OTT App*/
        QString depAppLoadingScreenParam = loadingScreenObjectJson[AFM_CONFIG_DEP_APP_LAUNCH_PARAM_FOR_LOADING_SCREEN].toString();
        /* Check if Dependent App Loading Screen Param is valid */
        if (true == depAppLoadingScreenParam.isEmpty())
        {
            qWarning() << "Invalid Dependent App Loading Screen Param ";
            break;
        }

        /* Set Dependent App Loading Screen Param */
        m_depAppLoadingScreenParam = depAppLoadingScreenParam;
        qInfo() << "Valid Dependent App Loading Screen Param:" << m_depAppLoadingScreenParam ;

        retStatus = AFM_STATUS_SUCCESS;
    } while(0);

    return retStatus;
}


/**
 * @brief parseDependentApps - Parses App List.
 * @param appsArrayJson - Dependent Apps List in JsonArray Format.
 * @return Returns App List on Success & Empty StringList on failure.
 */
QList<int> PreIntOttAppConfig::parseDependentApps(QJsonArray appListArrayJson)
{
    QList<int> validAppList = QList<int>();   //List of valid Dependent Apps supported

    qTrace() << "Dependent Apps List Array Json = " << appListArrayJson;

    do
    {
        /* Check if Dependent Apps List Json is Empty */
        if(true == appListArrayJson.isEmpty())
        {
            qWarning() << "Dependent Apps List is empty";
            break;
        }

        /* Check if each App Name is valid */
        foreach(const QJsonValue &appJson, appListArrayJson)
        {
            /* Check if each App Name is String */
            if(true == appJson.isString())
            {
                QString appName = appJson.toString();
                qTrace() << "App Name:" << appJson;

                /* Check if each App Name is Valid */
                int appId = getMatchingAppId(appName);
                if (AFM_APP_ID_INVALID != appId)
                {
                    /* Check for duplicates, before inserting */
                    if (false == validAppList.contains(appId))
                    {
                        validAppList.append(appId);
                        qDebug() << "Valid App:" << appName << " with Id:" << appId;
                    }
                    else
                    {
                        qDebug() << "Duplicate Entry for App:" << appName << " with Id:" << appId;
                    }
                }
                else
                {
                    qTrace() << "inValid App:" << appName;
                }
            }
            else
            {
                qTrace() << "inValid App:" << appJson;
            }
        }
    } while(0);

    return validAppList;
}


/**
 * @brief parseAppLaunchSrcValueMaps - Parses App Launch Source-Value Mapping.
 * @param appLaunchSrcMapJson - App Launch Source-Value Mapping in JsonArray Format.
 * @return Returns Valid Map of LaunchSource-Value on Success & Empty Map on failure.
 */
QMap<QString, QString> PreIntOttAppConfig::parseAppLaunchSrcValueMaps(QJsonArray appLaunchSrcMapJson)
{
    QMap<QString, QString> validAppLaunchSrcValMaps = QMap<QString, QString>();   //List of valid Dependent Apps supported
    bool isParsingFailed = false; //Flag to indicate Parsing Status

    qTrace() << "App Launch Source-Value Map Array Json = " << appLaunchSrcMapJson;

    do
    {
        /* Check if Json Array data is valid */
        if (true == appLaunchSrcMapJson.isEmpty())
        {
            qWarning() << "Invalid App Launch Source-Value Mapping data";
            break;
        }

        /* Parse App Launch Source-Value Mapping Data */
        foreach (const QJsonValue &launchSrcMapJsonVal, appLaunchSrcMapJson)
        {
            if (false == launchSrcMapJsonVal.isObject())
            {
                qWarning() << "Invalid App Launch Source-Value Mapping Json Value:"
                           << launchSrcMapJsonVal;
                break;
            }

            QJsonObject launchSrcMapJsonObj = launchSrcMapJsonVal.toObject();

            if ((false == launchSrcMapJsonObj.contains(AFM_CONFIG_APP_LAUNCH_SRC_TOKEN)) ||
                (false == launchSrcMapJsonObj[AFM_CONFIG_APP_LAUNCH_SRC_TOKEN].isString()))
            {
                qWarning() << "Invalid Launch Source Info:" << launchSrcMapJsonObj;
                isParsingFailed = true;
                break;
            }

            QString launchSrc = launchSrcMapJsonObj[AFM_CONFIG_APP_LAUNCH_SRC_TOKEN].toString();

            if ((false == launchSrcMapJsonObj.contains(AFM_CONFIG_APP_LAUNCH_SRC_VALUE_TOKEN)) ||
                (false == launchSrcMapJsonObj[AFM_CONFIG_APP_LAUNCH_SRC_VALUE_TOKEN].isString()))
            {
                qWarning() << "Invalid Launch Source Value:" << launchSrcMapJsonObj;
                isParsingFailed = true;
                break;
            }

            QString launchSrcValue = launchSrcMapJsonObj[AFM_CONFIG_APP_LAUNCH_SRC_VALUE_TOKEN].toString();

            /* Validate Launch Source & its Value and Store the Value if it is not Empty */
            if (true != LaunchParameter::isValidLaunchSource(launchSrc))
            {
                qWarning() << "Invalid Launch Source:" << launchSrc;
                isParsingFailed = true;
                break;
            }
            else if (true == launchSrcValue.isEmpty())
            {
                qWarning() << "Invalid Launch Source Value:" << launchSrcValue;
                isParsingFailed = true;
                break;
            }
            else
            {
                qInfo() << "Valid Mapping Found " << launchSrc << ":" << launchSrcValue;
                validAppLaunchSrcValMaps.insert(launchSrc, launchSrcValue);
            }
        }
    } while(0);

    /* Clear the parsed data, if parsing has failed */
    if (true == isParsingFailed)
    {
        validAppLaunchSrcValMaps.clear();
    }

    return validAppLaunchSrcValMaps;
}


/**
 * @brief isAppHotKey () Checks if given key is an hot key for Pre-Integrated OTT App.
 * @param hotKey - Id of hot Key.
 * @return Returns true on Success & false on failure.
 */
bool PreIntOttAppConfig::isAppHotKey(uint32_t hotKey)
{
    bool isValidHotKey = false;   //Return Status of this API

    qTrace() << "key:" << hex << hotKey;

    /* Check if given key is a valid Hot key for Pre-Integrated OTT App */
    if ((true == isValidHDIKeyId(hotKey)) && (m_hotKey == hotKey))
    {
        qDebug() << hex << hotKey << " is a Valid App Hot Key";
        isValidHotKey = true;
    }
    else
    {
        qDebug() << hex << hotKey << " is not a App Hot Key";
    }

    return isValidHotKey;
}


/**
 * @brief isAppExitKey () Checks if given key is an exit key for Pre-Integrated OTT App.
 * @param exitKey - value of Key.
 * @return Returns true on Success & false on failure.
 */
bool PreIntOttAppConfig::isAppExitKey(uint32_t exitKey)
{
    bool isValidExitKey = false;   //Return Status of this API
    int keyIdx = 0; //Index of the Key in the List

    qTrace() << "key:" << hex << exitKey;

    /* Check if given key is a valid exit key for Pre-Integrated OTT App */
    keyIdx = m_exitKeyList.indexOf(exitKey);
    if (-1 != keyIdx)
    {
        qDebug() << hex << exitKey << " is a Valid App Exit Key";
        isValidExitKey = true;
    }
    else
    {
        qDebug() << hex << exitKey << " is not a App Exit Key";
    }

    return isValidExitKey;
}


/**
 * @brief isDialSupported() Gets DIAL Feature Support Status of Pre-Integrated OTT App.
 * @param None.
 * @return true if DIAL Feature is supported, else false.
 */
bool PreIntOttAppConfig::isDialSupported()
{
    return m_isDialSupported;
}

/**
* @brief isFormatLaunchArgRequired() Checks if formatting of launch params required for Application.
* @param None.
* @return true if formatting of launch params required, else false.
*/
bool PreIntOttAppConfig::isFormatLaunchArgRequired()
{
    return m_isFormatLaunchArgRequired;
}

/**
* @brief isLoadingScreenRequired() Checks if app required Loading screen.
* @param None.
* @return true if app required Loading screen, else false.
*/
bool PreIntOttAppConfig::isLoadingScreenRequired()
{
    return m_isLoadingScreenRequired;
}

/**
* @brief getDepAppIdForLoadingScreen() fetches the dependent app Id for Loading Screen.
* @param None.
* @return depAppId , if dependent app required loading screen, else it will be AFM_APP_ID_INVALID.
*/
int PreIntOttAppConfig::getDepAppIdForLoadingScreen()
{
    return m_depAppIdForLoadingScreen;
}

/**
* @brief getDepAppLaunchParamForLoadingScreen() fetches the dependent app launch param required for Loading Screen.
* @param None.
* @return Launch Param , if dependent app required loading screen, else NULL.
*/
QString PreIntOttAppConfig::getDepAppLaunchParamForLoadingScreen()
{
    return m_depAppLoadingScreenParam;
}

/**
 * @brief getDependentAppIdList() Gets List of Ids of dependent Pre-Integrated OTT Apps.
 * @param None.
 * @return Valid Depdendent App Id List if available, else Empty List.
 */
QList<int> PreIntOttAppConfig::getDependentAppIdList()
{
    return m_dependentAppIdList;
}

/**
 * @brief getLaunchSrcValueMapList() Gets List of Values Mapped for each of the Launch Sources
 *                                   of the given Pre-Integrated OTT App.
 * @return Valid Value if Launch Source Mapping is available, else Empty String.
 */
QMap<QString, QString> PreIntOttAppConfig::getLaunchSrcValueMapList()
{
    return m_launchSrcValueMap;
}


}
