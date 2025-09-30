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
#include "PreIntAppConfig.h"
#include "AFMConfigDefs.h"

/*
 *========================
 * PreIntAppConfig.cpp
 *========================
 * This class defines list of Configuration used by Pre-Integrated Application.
 * This include data like App Location, SuspendSupport Flag & Bootup Suspend Arguments.
 */

namespace cmaf_appframeworkmgr
{

/**
 * @brief PreIntAppConfig, defines list of Configuration used by Pre-Integrated Application.
 * This include data like App Location, SuspendSupport Flag & Bootup Suspend Arguments.
 */

PreIntAppConfig::PreIntAppConfig ():
    m_isSuspendSupported(false)

{
    m_location = QString();
    m_bootToSuspendArgs = QString();
    m_settingList = QStringList();
    m_keyList = QList<uint32_t>();

    qDebug() << "Initializing with default Constructor";
}

PreIntAppConfig::~PreIntAppConfig ()
{
    qDebug() << "Terminating with default Destructor";
}

/**
 * @brief loadData() loads all configuration of Pre-Integrated App by reading & parsing config data.
 * @param name - Name of the Pre-Integrated Application for which config needs to be loaded.
 * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
 */
eAFM_Status PreIntAppConfig::loadData(QString name)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;  // Return Status of API
    eAFM_Status status = AFM_STATUS_FAILED;  // Status of called API's
    QJsonObject appConfigObjJson = QJsonObject(); //Contains Config Data of Pre-Integrated App

    qTrace() << "Load Config data for Pre-Integrated App:" << name;

    /* Read Config Data from AFM Config File */
    appConfigObjJson = readAppConfigData(name);
    if (false == appConfigObjJson.isEmpty())
    {
        qInfo() << "Successfully Read Pre-Integrated App Config Data";

        /* Parse OTT App Config Data */
        status = parseAppConfigData(name, appConfigObjJson);
        if (AFM_STATUS_SUCCESS == status)
        {
            qInfo() << "Successfully Parsed Pre-Integrated App Config Data";
            retStatus = AFM_STATUS_SUCCESS;
        }
        else
        {
            qWarning() << "Failed to Parse Pre-Integrated App Config Data";
        }
    }
    else
    {
        qWarning() << "Failed to Read Pre-Integrated App Config Data file";
    }

    return retStatus;
}


/**
 * @brief isSuspendSupported() Gets Suspend Support Status of Pre-Integrated App.
 * @param None.
 * @return true if Suspend is supported, else false.
 */
bool PreIntAppConfig::isSuspendSupported()
{
    return m_isSuspendSupported;
}


/**
 * @brief isAppSupportedSetting () Checks if given setting is supported by Pre-Integrated App.
 * @param settingName - name of Setting.
 * @return Returns true on Success & false on failure.
 */
bool PreIntAppConfig::isAppSupportedSetting(QString settingName)
{
    bool isSettingSupported = false;   //Return Status of this API

    qTrace() << "settingName:" << settingName;

    /* Check if given setting is a supported Setting for Pre-Integrated App */
    isSettingSupported = m_settingList.contains(settingName, Qt::CaseSensitive);
    if (true == isSettingSupported)
    {
        qDebug() << settingName<< " is a App Supported setting";
    }
    else
    {
        qDebug() << settingName << " is not a App Supported setting";
    }

    return isSettingSupported;
}


/**
 * @brief getAppLocation() Gets Location of Pre-Integrated App.
 * @param None.
 * @return Valid Location on Success, else Empty String.
 */
QString PreIntAppConfig::getAppLocation()
{
    return m_location;
}


/**
 * @brief getBootToSuspendLaunchArgs() Gets Launch Arguments of Pre-Integrated App to be used
 *                                     during Boot to Suspend Scenario.
 * @param None.
 * @return Valid Launch Arguments if Available & Empty String if Launch Arguments are not Applicable.
 */
QString PreIntAppConfig::getBootToSuspendLaunchArgs()
{
    return m_bootToSuspendArgs;
}


/**
 * @brief readAppConfigData - Reads Pre-Integrated App Specific Config Data,
 *        which includes App Location, SuspendSupport Flag & Bootup Suspend Arguments.
 * @param appName - Name of the Pre-Integrated App for which Configuration needs to be read.
 * @return Returns Parsed Json Config Data on Success &
 *                 Empty Json Config Data on Failure.
 */
QJsonObject PreIntAppConfig::readAppConfigData(const QString appName)
{
    QString appConfigFileName = AFM_CONFIG_FILE_PATH; // Variable holding AFM config File Name
    QJsonObject configJsonData = QJsonObject();  // Variable holding JSON Data read from Config File
    QJsonObject appConfigJsonObj = QJsonObject(); // Return variable holding App Specific JSON Config Data

    appConfigFileName.append(AFM_CONFIG_FILE_NAME);

    qTrace() << "Read Pre-Integrated App Config File:" << appConfigFileName;

    /* Check if Pre-Integrated App Name is Empty */
    if(true == appName.isEmpty())
    {
        qWarning() << "Pre-Integrated App Name is empty";
    }
    else
    {
        /* Read Data from Pre-Integrated App Config File */
        configJsonData = readConfigData(appConfigFileName);
        if (true == configJsonData.isEmpty())
        {
            qWarning() << "Error parsing config file: " << appConfigFileName;
        }
        else
        {
            qInfo() << "Successfully read Config File";

            /* Check if Config data, for the given Pre-Integrated App is available */
            if ((false == configJsonData.contains(appName)) ||
                 (false == configJsonData[appName].isObject()))
            {
                qWarning() << "AppInfo data not found for " << appName;
            }
            else
            {
                appConfigJsonObj = configJsonData[appName].toObject();
            }
        }
    }

    return appConfigJsonObj;
}


/**
 * @brief isAppSupportedKey () Checks if key is supported by Pre-Integrated App.
 * @param Key - value of Key.
 * @return Returns true on Success & false on failure.
 */
bool PreIntAppConfig::isAppSupportedKey(uint32_t key)
{
    bool isSupportedKey = false;   //Return Status of this API
    int keyIdx = 0; //Index of the Key in the List

    qTrace() << "key:" << hex << key;

    /* Check if key is supported by Pre-Integrated App */
    keyIdx = m_keyList.indexOf(key);
    if (-1 != keyIdx)
    {
        qDebug() << hex << key << " is a App Supported Key";
        isSupportedKey = true;
    }
    else
    {
        qDebug() << hex << key << " is not a App Supported Key";
    }
    return isSupportedKey;
}


}
