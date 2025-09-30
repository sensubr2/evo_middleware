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
* AFMConfiguration
* ======================
* @brief This Class defines the configuration used by Application Framework Manager
*        The Configuration include xAppHelper Priority, MaxNumOfOttXAppsAlive , System HotKeys, System Settings,
*        System Status Notifications, Pre Integrated OTT Apps to be Suspended OnBootUp.
*/

#ifndef __AFMCONFIGURATION_H__
#define __AFMCONFIGURATION_H__

#include <QMap>
#include <QStringList>
#include <QJsonArray>
#include "AFMDefs.h"
#include "Configuration.h"

namespace cmaf_appframeworkmgr
{

/**
 * @brief This Class defines the configuration used by Application Framework Manager
 *        The Configuration include xAppHelper Priority, MaxNumOfOttXAppsAlive, System HotKeys, System Settings,
 *        System Notifications, Pre Integrated OTT Apps to be Suspended OnBootUp.
 */

class AFMConfiguration : public Configuration
{
    Q_OBJECT

public:
    AFMConfiguration();

    ~AFMConfiguration();

    /**
     * @brief loadData - Loads all the configuration data related to Application Framework Manager.
     * @param None.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
    */
    eAFM_Status loadData();

    /**
     * @brief resetData - resets all the configuration data related to Application Framework Manager.
     * @param None.
     * @return None.
     */
    void resetData();

    /**
     * @brief getAppHelperPriority() - returns Priority of App Helper Library.
     * @param None
     * @return - On Success returns Priority of App Helper Library.
     */
    inline uint32_t getAppHelperPriority()
    {
        return m_appHelperPrio;
    }

    /**
     * @brief getMaxNumOfOttXAppsAlive() - returns Max Num of OTT XApps for Alive[Running/Suspended State].
     * @param None
     * @return - On Success returns Max Num of OTT XApps for Alive[Running/Suspended State].
     */
    inline uint32_t getMaxNumOfOttXAppsAlive()
    {
        return m_maxNumOfOttXAppsAlive;
    }

    /**
     * @brief getSupportedKeys() - returns List of Supported Keys
     * @param None
     * @return - On Success returns List of Supported Keys.
     */
    inline QMap<uint32_t, uint32_t> getSupportedKeys()
    {
        return m_supportedKeys;
    }

    /**
     * @brief getSysHotKeys() - returns List of System Hot Keys
     * @param None
     * @return - On Success returns List of System Hot Keys.
     */
    inline QList<uint32_t> getSysHotKeys()
    {
        return m_sysHotKeys;
    }

    /**
     * @brief getSupportedSysSettings() - returns List of Supported System Settings
     * @param None
     * @return - On Success returns List of Supported System Settings.
     */
    inline QStringList getSupportedSysSettings()
    {
        return m_supportedSysSettings;
    }

    /**
     * @brief getListOfAppsToSuspendOnBootup - provides List of Apps to be suspended on bootup.
     * @param None.
     * @return List Of Apps to be Suspended on Bootup on Sucess and Empty List on failure.
     */
    inline QList<int> getListOfAppsToSuspendOnBootup()
    {
        return m_supendOnBootUpApps;
    }

    /**
     * @brief getListOfSystemStatusToExit - provides List of System Status for which
     *                                      Pre-Integrated OTT Apps should Exit.
     * @param None.
     * @return List of System Status for which Pre-Integrated OTT Apps should Exit on Success
     *         and Empty List on Failure.
     */
    inline QMap<int, QString> getListOfSystemStatusToExit()
    {
        return m_exitOnSysStatus;
    }

    /**
     * @brief getListOfKeyActionMap - provides List of Keys for which Action configured.
     * @param None.
     * @return List of Keys and action mapped on Success
     *         and Empty List on Failure.
     */
    inline QMap<int, QString> getListOfKeyActionMap()
    {
        return m_keyActionMap;
    }

    /**
     * @brief getXApps - get List of Pre-Integrated Apps configured based on App Type.
     * @param xAppType - Type of Pre-Integrated Application List to be fetched.
     * @return Returns List of Pre-Integrated OTT Apps configured on Success &
     *                 Empty List on failure.
     */
    inline QList<int> getXApps(eAFM_AppType xAppType)
    {
        QList<int> xApps = QList<int> (); //Return Value of this API
        if (true == m_xApps.contains(xAppType))
        {
            xApps = m_xApps.value(xAppType);
        }
        return xApps;
    }

    /**
     * @brief isAppProvisionSupport() - returns Whether Provision Supported or not.
     * @param None
     * @return - a bool whether App provision support is enabled or not.
     */
    inline bool isAppProvisionSupport(void)
    {
        return m_isAppProvisionSupported;
    }

#ifdef ENABLE_AVS
    /**
     * @brief getVCConfig - get voice controller configuration List
     * @param None
     * @return Returns QJsonArray which contains VC configurations
     */
    inline QJsonArray getVCConfig(void)
    {
        return m_vcConfigJsonArray;
    }
#endif

    /**
     * @brief isSysHotKey - Checks if the key is a common system Hot Key.
     * @param key - value of the key.
     * @return Returns true on Success & false on failure.
     */
    bool isSysHotKey(QString key);

private:
    /**
     * @brief readAndParseUserKeyMapConfigData - Reads and parses User KeyMap Config Data,
     *        which provides HDI to CDI Key Mapping for given platform.
     * @param None.
     * @return Returns List of Key Info on Success & Empty List on failure.
     */
    QMap<uint32_t, uint32_t> readAndParseUserKeyMapConfigData();

    /**
     * @brief readAndParseUserAFMConfigData - Reads and parses App Framework Mgr Config Data,
     *        which provides HDI to CDI Key Mapping for given platform.
     * @param None.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status readAndParseAFMConfigData();

    /**
     * @brief readAFMConfigData - Reads App Framework Mgr Config Data,
     *        which includes supported App Key List, App Exit Keys List,
     *        App Supported System Settings & System Notifications.
     * @param None.
     * @return Returns AFM Json Config Data on Success &
     *                 Empty Json Config Data on Failure.
     */
    QJsonObject readAFMConfigData();

    /**
     * @brief parseAFMConfigData - Parses App Framework Mgr Config Data,
     *        which includes supported App Key List, App Exit Keys List,
     *        App Supported System Settings & System Notifications.
     * @param configJsonData - Config Data in Json Format.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
     eAFM_Status parseAFMConfigData(QJsonObject configJsonData);

    /**
     * @brief parseSystemStatusConfigData - Parses Master System Status List data.
     * @param sysStatusArrayJson - System Status list Config Data in JsonArray Format.
     * @return Returns List of Valid System Status on Success &
     *                 Empty QStringList on Failure.
     */
    QStringList parseSystemStatusConfigData(QJsonArray sysStatusArrayJson);

    /**
     * @brief parseExitOnSystemStatusConfigData - Parses System Status Info for each of the System
     *        Status sent along with associated action & stores exit System Status Info in the list.
     * @param sysStatusList - List os System Status for which Configuration data has to be parsed.
     * @param configJsonData - Config Data in Json Format.
     * @return Returns Map of Id of System Status with Exit System Status Info Parsed & Validated on Success &
     *                 Empty QMap on failure.
     */
    QMap<int, QString> parseExitOnSystemStatusConfigData(QStringList sysStatusList,
                                                         QJsonObject configJsonData);

    /**
     * @brief parseSuspendOnBootupApps - Parses List of Apps to be suspended on bootup
     *        and stores in the list.
     * @param suspendOnBootupAppsArrayJson - Apps List to be suspended on bootup in JsonArray Format.
     * @return Returns List of Apps to be suspended on bootup on Success &
     *                 Empty List on failure or if no apps needs to be suspended.
     */
    QList<int> parseSuspendOnBootupApps(QJsonArray suspendOnBootupAppsArrayJson);

    /**
     * @brief parseApps - Parses List of Apps supported and stores in the list.
     * @param appsArrayJson - Apps List supported in JsonArray Format.
     * @return Returns List of Apps supported on Success &
     *                 Empty List on failure.
     */
    QList<int> parseApps(QJsonArray appsArrayJson);

    /**
     * @brief parseAppList - Parses App List.
     * @param appListArrayJson - Apps List in JsonArray Format.
     * @return Returns App List on Success & Empty List on failure.
     */
    QList<int> parseAppList(QJsonArray appListArrayJson);

    /**
     * @brief parseKeyActionMapConfigData - Parses KeyAction map List.
     * @param configJsonData - Config Data in Json Format.
     * @return Returns KeyAction List on Success & Empty List on failure.
     */
    QMap<int, QString> parseKeyActionMapConfigData(QJsonObject configJsonData);

#ifdef ENABLE_AVS
    /**
     * @brief ValidateVCInputConfigAndFormCompData - Checks if the input config field names are valid
     * @param vcInputInfo - Voice controller input configuration
     * @param compDataToBeMatched - Composite data formed from the valid input config values
     * @return Returns true if the given vcInputInfo is valid false otherwise
     */
    bool ValidateVCInputConfigAndFormCompData(QJsonObject vcInputInfo, QString & compDataToBeMatched);

    /**
     * @brief ValidateAndGetAFMActionConfig - checks if the target action configurations are valid
     * @param afmActionConfig - target action related cofiguration
     * @param notificationTarget - name of the app which need to take corresponding action
     * @param afmAction - target action
     * @param targetActionParams - params for the target action
     * @return Returns true if the target action configuration is valid, false otherwise
     */
    bool ValidateAndGetAFMActionConfig(QJsonObject afmActionConfig, QString & notificationTarget,
                                                                      QString & afmAction, QString & targetActionParams);

    /**
     * @brief validateActionFieldsForInputConfigVal - Validates if the action provided in config
              for the corresponding input config values is proper
     * @param compositeData - composite input values formed from vc input config info
     * @param afmAction - target action
     * @return Returns true if the target action for the composite input config values is valid
     */
    bool validateActionFieldsForInputConfigVal(QString compositeData, QString afmAction);

    /**
     * @brief parseVCNotificationConfig - Parses VC Config Data
     * @param vcConfigJson - voice controller configuration
     * @return Returns Valid Json array (with VC input config and corresponding App action)
               on Success & Empty JSon array on failure.
     */
    QJsonArray parseVCNotificationConfig(QJsonArray vcConfigJsonArray);
#endif

private:
    /**
     * @brief m_supportedKeys - List of Supported App Keys
     */
    QMap<uint32_t, uint32_t> m_supportedKeys;

    /**
     * @brief m_appHelperPrio - Priority of App Helper Library
     */
    uint32_t m_appHelperPrio;

    /**
     * @brief m_maxNumOfOttXAppsAlive - Max Num of OTT XApps for Alive
     */
    uint32_t m_maxNumOfOttXAppsAlive;

    /**
     * @brief m_sysHotKeys - List of Supported System Hot Keys
     */
    QList<uint32_t> m_sysHotKeys;

    /**
     * @brief m_supportedSysSettings - List of Supported System Settings
     */
    QStringList m_supportedSysSettings;

    /**
     * @brief m_exitOnSysStatus - List of System Status for which Pre Integrated OTT Apps should Exit.
     */
    QMap<int, QString> m_exitOnSysStatus;

    /**
     * @brief m_keyActionMap - List of Keys and corresponding Action required.
     */
    QMap<int, QString> m_keyActionMap;

    /**
     * @brief m_supendOnBootUpApps - List of Apps to be Suspended on Bootup
     */
    QList<int> m_supendOnBootUpApps;

    /**
     * @brief m_xApps - A Map containing List of Pre-Integrated Apps for the desired App Type
     */
    QMap<int, QList<int> > m_xApps;

    /**
     * @brief m_isAppProvisionSupported - A flag to indicate whether Provision supported.
     */
    bool m_isAppProvisionSupported;

#ifdef ENABLE_AVS
    /**
     * @brief m_vcConfigJsonArray - Voice controller notification related configuration json array
     */
    QJsonArray m_vcConfigJsonArray;
#endif

};

}// namespace cmaf_appframeworkmgr
#endif // __AFMCONFIGURATION_H__
