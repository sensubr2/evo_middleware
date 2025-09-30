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

#ifndef __CONFIGURATION_H__
#define __CONFIGURATION_H__

#include <QObject>
#include <QString>
#include <QList>
#include <QVector>

#include "AFMDefs.h"

namespace cmaf_appframeworkmgr
{

/**
 * @brief This Class defines API's used to read & parse configuration used by 
 *        Application Framework Manager.
 */

class Configuration : public QObject
{
    Q_OBJECT

public:
    Configuration();
    ~Configuration();

public:
    /**
     * @brief readFile - Reads and returns file content as byte array.
     * @param absoluteFilePath - Absolute path of the file to opened.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */

    QString readFile(const QString &absoluteFilePath);

    /**
     * @brief readConfigData - Reads App Framework Mgr Config Data from JSON Config File
     *                         and returns data as a JSON Object.
     * @param configFileName - Name of the Config File.
     * @return Returns Parsed Json Config Data on Success &
     *                 Empty Json Config Data on Failure.
     */
    QJsonObject readConfigData(QString configFileName);

    /**
     * @brief parseKeyConfigData - Parses App Framework Mgr Key List data,
     *        Validates keys & stores in the list.
     * @param keysArrayJson - Key list Config Data in JsonArray Format.
     * @return Returns List of Keys Parsed & Validated on Success &
     *                 Empty StringList on failure.
     */
    QList<uint32_t> parseKeyConfigData(QJsonArray keysArrayJson);

    /**
     * @brief parseSettingsConfigData - Parses Master Settings List data,
     *        Validates settings & stores in the list.
     * @param settingsArrayJson - Settings list Config Data in JsonArray Format.
     * @return Returns List of Settings Parsed & Validated on Success &
     *                 Empty StringList on failure.
     */
    QStringList parseSettingsConfigData(QJsonArray settingsArrayJson);

};

}// namespace cmaf_appframeworkmgr
#endif // __CONFIGURATION_H__
