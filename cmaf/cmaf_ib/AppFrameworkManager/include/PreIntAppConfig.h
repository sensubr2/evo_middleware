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

#ifndef __PREINTAPPCONFIG_H__
#define __PREINTAPPCONFIG_H__

#include <QObject>
#include <QStringList>
#include <QMap>
#include "AFMDefs.h"
#include "Configuration.h"

/*
 *======================
 * PreIntAppConfig.h
 *======================
 * This base class defines list of Configuration used by Pre-Integrated Applications.
 * This include data like App Location, SuspendSupport Flag & Bootup Suspend Arguments.
 */

namespace cmaf_appframeworkmgr
{

/**
 * @brief PreIntAppConfig, defines list of Configuration used by Pre-Integrated Application.
 *        This include data like App Location, SuspendSupport Flag & Bootup Suspend Arguments.
 */
class PreIntAppConfig: public Configuration
{
Q_OBJECT

public:
    PreIntAppConfig();
    ~PreIntAppConfig();

protected:
    QString             m_location;     //Location of the Pre-Integrated Application
    bool                m_isSuspendSupported;   //Flag which indicates Suspend State Support
    QString             m_bootToSuspendArgs;    //Launch Arguments for Boot to Suspend Scenario
    QStringList         m_settingList;  // List of Supported settings
    QList<uint32_t>     m_keyList;      // List of Supported App keys

public:
    /**
     * @brief isAppSupportedKey () Checks if key is supported by Pre-Integrated App.
     * @param Key - value of Key.
     * @return Returns true on Success & false on failure.
     */
    bool isAppSupportedKey(uint32_t key);

    /**
     * @brief isAppHotKey () Checks if given key is an hot key for Pre-Integrated App.
     * @param hotKey - Id of hot Key.
     * @return Returns true on Success & false on failure.
     */
    virtual bool isAppHotKey(uint32_t hotKey) = 0;

    /**
     * @brief isAppExitKey () Checks if given key is an exit key for Pre-Integrated App.
     * @param exitKey - value of Key.
     * @return Returns true on Success & false on failure.
     */
    virtual bool isAppExitKey(uint32_t exitKey) = 0;

    /**
     * @brief isDialSupported() Gets DIAL Feature Support Status of Pre-Integrated App.
     * @param None.
     * @return true if DIAL Feature is supported, else false.
     */
    virtual bool isDialSupported() = 0;

    /**
     * @brief isFormatLaunchArgRequired() Checks if formatting of launch params required for Application.
     * @param None.
     * @return true if formatting of launch params required, else false.
     */
    virtual bool isFormatLaunchArgRequired() = 0;

    /**
     * @brief isLoadingScreenRequired() Checks if app required Loading screen.
     * @param None.
     * @return true if app required Loading screen, else false.
     */
    virtual bool isLoadingScreenRequired() = 0;

    /**
     * @brief getDepAppIdForLoadingScreen() fetches the dependent app Id for Loading Screen.
     * @param None.
     * @return depAppId , if dependent app required loading screen, else it will be AFM_APP_ID_INVALID.
     */
    virtual int getDepAppIdForLoadingScreen() = 0;

    /**
     * @brief getDepAppLaunchParamForLoadingScreen() fetches the dependent app launch param required for Loading Screen.
     * @param None.
     * @return Launch Param , if dependent app required loading screen, else NULL.
     */
    virtual QString getDepAppLaunchParamForLoadingScreen() = 0;

    /**
     * @brief getDependentAppIdList() Gets List of Ids of dependent Pre-Integrated Apps.
     * @param None.
     * @return Valid Depdendent App Id List if available, else Empty List.
     */
    virtual QList<int> getDependentAppIdList() = 0;

    /**
     * @brief getLaunchSrcValueMapList() Gets List of Values Mapped for each of the Launch Sources
     *                                   of the given Pre-Integrated App.
     * @return Valid Value if Launch Source Mapping is available, else Empty String.
     */
    virtual QMap<QString, QString> getLaunchSrcValueMapList() = 0;

    /**
     * @brief loadData() loads all configuration of Pre-Integrated App by reading & parsing config data.
     * @param name - Name of the Pre-Integrated Application for which config needs to be loaded.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status loadData(QString name);

    /**
     * @brief isSuspendSupported() Gets Suspend Support Status of Pre-Integrated OTT App.
     * @param None.
     * @return true if Suspend is supported, else false.
     */
    bool isSuspendSupported();

    /**
     * @brief isAppSupportedSetting () Checks if given setting is supported by Pre-Integrated App.
     * @param settingName - name of Setting.
     * @return Returns true on Success & false on failure.
     */
    bool isAppSupportedSetting(QString settingName);

    /**
     * @brief getAppLocation() Gets Location of Pre-Integrated App.
     * @param None.
     * @return Valid Location on Success, else Empty String.
     */
    QString getAppLocation();

    /**
     * @brief getBootToSuspendLaunchArgs() Gets Launch Arguments of Pre-Integrated App to be used
     *                                     during Boot to Suspend Scenario.
     * @param None.
     * @return Valid Launch Arguments if Available & Empty String if Launch Arguments are not Applicable.
     */
    QString getBootToSuspendLaunchArgs();

private:
    /**
     * @brief resetData() resets all configuration of Pre-Integrated App to default values.
     * @return None.
     */
    virtual void resetData() = 0;

    /**
     * @brief readAppConfigData - Reads Pre-Integrated App Specific Config Data.
     * @param sysAppName - Name of the Pre-Integrated App for which Configuration needs to be read.
     * @return Returns Parsed Json Config Data on Success &
     *                 Empty Json Config Data on Failure.
     */
    QJsonObject readAppConfigData(const QString appName);

    /**
     * @brief parseAppConfigData - Parses Pre-Integrated App Info and returns the info.
     * @param sysAppName - Name of the Pre-Integrated App for which Configuration needs to be parsed.
     * @param sysAppObjJson - Pre-Integrated App Info Data in JsonObject Format.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
     */
    virtual eAFM_Status parseAppConfigData(const QString appName, QJsonObject appObjJson) = 0;
};

}
#endif /* __PREINTAPPCONFIG_H__ */
