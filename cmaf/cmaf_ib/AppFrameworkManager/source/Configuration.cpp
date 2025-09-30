/**
* Copyright (c) Synamedia Limited 2019
*
* P R O P R I E T A R Y & C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* Synamedia Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with Synamedia Limited.
* Use of this material without an express license from Synamedia Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*/

/*
* ======================
* Configuration
* ======================
* @brief This Class defines API's used to read & parse configuration used by 
*        Application Framework Manager.
*/

#include <QJsonObject>
#include <QJsonParseError>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonValue>
#include <QFileInfo>

#include "cmaflogger.h"
#include "Configuration.h"
#include "AFMConfigDefs.h"
#include "AFMKeyDefs.h"
#include "AFMUtils.h"
#include "SettingsAndSystemStatusUtils.h"


namespace cmaf_appframeworkmgr
{


/*
 **************************************************************************
 * Function Definitions
 **************************************************************************
 */

Configuration::Configuration()
{
    qDebug() << "Configuration::Configuration getting constructed here ";
}

Configuration::~Configuration()
{
    qDebug() << "Configuration::~Configuration: terminating ";
}


/**
 * @brief readFile - Reads and returns file content as byte array.
 * @param absoluteFilePath - Absolute path of the file to opened.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */

QString Configuration::readFile(const QString &absoluteFilePath)
{
    QString fileContent = QString();

    /* Check if File path is valid */
    if (false == absoluteFilePath.isEmpty())
    {
        /* Open File */
        QFile file(absoluteFilePath);

        /* Check if File opened successfully */
        if (true == file.open(QIODevice::ReadOnly))
        {
            /* Read the File and close it */
            fileContent = file.readAll();
            qTrace() << "Successfully read from file:" << absoluteFilePath;
            file.close();
        }
        else
        {
            qWarning() << "Unable to read file:" << absoluteFilePath;
        }
    }
    else
    {
        qWarning() << "Invalid fileName:" << absoluteFilePath;
    }

    return fileContent;
}


/**
 * @brief readConfigData - Reads App Framework Mgr Config Data from JSON Config File
 *                         and returns data as a JSON Object.
 * @param configFileName - Name of the Config File.
 * @return Returns Parsed Json Config Data on Success &
 *                 Empty Json Config Data on Failure.
 */
QJsonObject Configuration::readConfigData(QString configFileName)
{
    QJsonObject configObj = QJsonObject();

    do
    {
        qTrace() << "Read Config File:" << configFileName;

        /* Read Data from Config File */
        QString configFileContent = readFile(configFileName);
        if (true == configFileContent.isEmpty())
        {
            qWarning() << "Failed to read from file:" << configFileName;
            break;
        }

        qInfo() << "Successfully read from file:" << configFileName;

        /* Convert the data read from Config File to Json */
        QJsonParseError err;
        err.error = QJsonParseError::NoError;
        QJsonDocument configDoc = QJsonDocument::fromJson(configFileContent.toUtf8(), &err);
        if (QJsonParseError::NoError != err.error)
        {
            qWarning() << "Error parsing config file: " << err.errorString();
            break;
        }


        /* Validate Json Data from Config File */
        if ((true == configDoc.isNull()) || (false == configDoc.isObject()))
        {
            qWarning() << "Invalid config file " << configFileName;
            break;
        }

        configObj = configDoc.object();
        qInfo() << "Successfully read Config Data";

    } while (0);

    return configObj;
}


/**
 * @brief parseKeyConfigData - Parses App Framework Mgr Key List data,
 *        Validates keys & stores in the list.
 * @param keysArrayJson - Key list Config Data in JsonArray Format.
 * @return Returns List of Keys Parsed & Validated on Success &
 *                 Empty StringList on failure.
 */
QList<uint32_t> Configuration::parseKeyConfigData(QJsonArray keysArrayJson)
{
    QList<uint32_t> validKeyList = QList<uint32_t>();   //List of valid keys returned
    uint32_t validKeyCount = 0; //Counter for Valid Keys
    eAFM_Status status = AFM_STATUS_FAILED;  //Return Status of getMatchingHDIKeyId API

    do
    {
        /* Check if Key List Json is Empty */
        if(true == keysArrayJson.isEmpty())
        {
            qWarning() << "Key List is empty";
            break;
        }

        /* Check if each Key is valid */
        foreach(const QJsonValue &keyJson, keysArrayJson)
        {
            /* Check if each Key is String */
            if(true == keyJson.isString())
            {
                QString keyString = keyJson.toString();
                uint32_t hdiKeyId = 0;
                int keyIdx = 0;
                qTrace() << "key String:" << keyString;

                /* Check if each Key is Valid */
                status = getMatchingHDIKeyId(keyString, &hdiKeyId);
                if (AFM_STATUS_SUCCESS == status)
                {
                    /* If it is a duplicate, then ignore */
                    keyIdx = validKeyList.indexOf(hdiKeyId);
                    if (-1 == keyIdx)
                    {
                        validKeyList.append(hdiKeyId);
                        qDebug() << "Valid key " << keyString << ":" << hex << hdiKeyId;
                        validKeyCount++;
                    }
                    else
                    {
                        qDebug() << "Duplicate key " << keyString << ". Found at " << keyIdx;
                    }
                }
            }
            else
            {
                qTrace() << "inValid key:" << keyJson;
            }
        }
    } while(0);

    return validKeyList;
}


/**
 * @brief parseSettingsConfigData - Parses Master Settings List data,
 *        Validates settings & stores in the list.
 * @param settingsArrayJson - Settings list Config Data in JsonArray Format.
 * @return Returns List of Settings Parsed & Validated on Success &
 *                 Empty StringList on failure.
 */
QStringList Configuration::parseSettingsConfigData(QJsonArray settingsArrayJson)
{
    QStringList validSettingsList = QStringList();   //List of valid settings returned
    uint32_t validSettingCount = 0; //Counter for Valid settings
    SettingsAndSystemStatusUtils settingNSysStatusUtil = SettingsAndSystemStatusUtils(); //Settings Util

    do
    {
        /* Check if Settings List Json is Empty */
        if(true == settingsArrayJson.isEmpty())
        {
            qWarning() << "Settings List is empty";
            break;
        }

        /* Check if each Setting String is valid */
        foreach(const QJsonValue &settingJson, settingsArrayJson)
        {
            /* Check if each Setting is String */
            if(true == settingJson.isString())
            {
                QString settingString = settingJson.toString();
                qTrace() << "setting String:" << settingString;

                /* Check if each Setting is Valid */
                if (true == settingNSysStatusUtil.isValidSettingName(settingString))
                {
                    validSettingsList.append(settingString);
                    qDebug() << "Valid Setting:" << settingString;
                    validSettingCount++;
                }
            }
            else
            {
                qTrace() << "inValid Setting:" << settingJson;
            }
        }

        /* Removes duplicates, if any */
        if (0 < validSettingCount)
        {
            qDebug() << validSettingCount << " Valid Settings Found";

            int duplicates = validSettingsList.removeDuplicates();
            if (0 < duplicates)
            {
                qTrace() << "Successfully removed " << duplicates << " Duplicates.";
            }
        }
    } while(0);

    return validSettingsList;
}


} // namespace cmaf_appframeworkmgr
