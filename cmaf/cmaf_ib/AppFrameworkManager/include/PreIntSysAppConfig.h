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

#ifndef __PREINTSYSAPPCONFIG_H__
#define __PREINTSYSAPPCONFIG_H__

#include "PreIntAppConfig.h"

/*
 *======================
 * PreIntSysAppConfig.h
 *======================
 * This class defines list of Configuration used by Pre-Integrated Sys Application.
 * This include data like App Location, App HotKey, App Keys, App ExitKeys,
 * App Settings & SuspendSupport Flag.
 */

namespace cmaf_appframeworkmgr
{

/**
 * @brief PreIntSysAppConfig, defines list of Configuration used by Pre-Integrated Sys Application.
 *        This include data like App Location, App HotKey, App Keys, App ExitKeys,
 *        App Settings & SuspendSupport Flag.
 */
class PreIntSysAppConfig: public PreIntAppConfig
{
Q_OBJECT

public:
    PreIntSysAppConfig();
    ~PreIntSysAppConfig();

public:
    /**
     * @brief isAppHotKey () Checks if given key is an hot key for Pre-Integrated Sys App.
     * @param hotKey - Id of hot Key.
     * @return Returns true on Success & false on failure.
     */
    bool isAppHotKey(uint32_t hotKey);

    /**
     * @brief isAppExitKey () Checks if given key is an exit key for Pre-Integrated Sys App.
     * @param exitKey - value of Key.
     * @return Returns true on Success & false on failure.
     */
    bool isAppExitKey(uint32_t exitKey);

    /**
     * @brief isDialSupported() Gets DIAL Feature Support Status of Pre-Integrated Sys App.
     * @param None.
     * @return true if DIAL Feature is supported, else false.
     */
    bool isDialSupported();

    /**
    * @brief isFormatLaunchArgRequired() Checks if formatting of launch params required for Application.
    * @param None.
    * @return true if formatting of launch params required, else false.
    */
    bool isFormatLaunchArgRequired();

    /**
    * @brief isLoadingScreenRequired() Checks if app required Loading screen.
    * @param None.
    * @return true if app required Loading screen, else false.
    */
    bool isLoadingScreenRequired();

    /**
     * @brief getDepAppIdForLoadingScreen() fetches the dependent app Id for Loading Screen.
     * @param None.
     * @return depAppId, if dependent app required loading screen, else it will be AFM_APP_ID_INVALID.
     */
    int getDepAppIdForLoadingScreen();

    /**
     * @brief getDepAppLaunchParamForLoadingScreen() fetches the dependent app launch param required for Loading Screen.
     * @param None.
     * @return Launch Param , if dependent app required loading screen, else NULL.
     */
    QString getDepAppLaunchParamForLoadingScreen();

    /**
     * @brief getDependentAppIdList() Gets List of Ids of dependent Pre-Integrated Sys App.
     * @param None.
     * @return Valid Depdendent App Id List if available, else Empty List.
     */
    QList<int> getDependentAppIdList();

    /**
     * @brief getLaunchSrcValueMapList() Gets List of Values Mapped for each of the Launch Sources
     *                                   of the given Pre-Integrated Sys App.
     * @return Valid Value if Launch Source Mapping is available, else Empty String.
     */
     QMap<QString, QString> getLaunchSrcValueMapList();

private:
    /**
     * @brief resetData() resets all configuration of Pre-Integrated Sys App to default values.
     * @return None.
     */
    void resetData();

    /**
     * @brief parseAppConfigData - Parses Sys Apps Info and returns the info.
     * @param sysAppName - Name of the Sys App for which Configuration needs to be parsed.
     * @param sysAppObjJson - Sys App Info Data in JsonObject Format.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
     */
    eAFM_Status parseAppConfigData(const QString sysAppName, QJsonObject sysAppObjJson);

};

}
#endif /* __PREINTSYSAPPCONFIG_H__ */