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

#ifndef __PREINTAPPLICATION_H__
#define __PREINTAPPLICATION_H__

#include <QObject>
#include <QStringList>
#include "AFMDefs.h"
#include "xAppHelperInterface.h"
#include "Application.h"
#include "PreIntAppConfig.h"

/*
 *======================
 * PreIntApplication.h
 *======================
 * This base abstract class defines Pre-Integrated Application which will be controlled by App Framework Mgr.
 */

namespace cmaf_appframeworkmgr
{

/**
 * @brief PreIntApplication, defines base abstract class for Pre-Integrated Application which will be controlled by App Framework Mgr.
 */
class PreIntApplication: public Application {
Q_OBJECT

public:
    PreIntApplication ();
    PreIntApplication (int appId, QString appName);
    virtual ~PreIntApplication () = 0;

protected:
    QString                     m_launchParam;  //Launch Parameter of the Pre-Integrated Application
    QString                     m_location;     //Location of the Pre-Integrated Application. Mostly downloaded location
    QString                     m_metaInfo;     //Metadata of the Pre-Integrated Application ex:- ESN Data, DTID
    XAppHelperInterface         *m_xAppHelperInstance;  //Instance of App Helper Interface
    PreIntAppConfig             *m_pConfigInfo;   //Pre-Integrated App Config data like location, settings, suspendSupport
#ifdef FEATURE_ANALYTICS_LOGGER
    QJsonObject                 m_appIVPAObj; //IVPA Info of the Application(e.g. appId, appName, appLaunch Source)
#endif /* FEATURE_ANALYTICS_LOGGER */
public:
    /**
     * @brief registerAppInterface() Registers the App Helper Interface.
     * @param None.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status registerAppInterface();


    /**
     * @brief deRegisterAppInterface() De-Registers the App Helper Interface.
     * @param None.
     * @return None.
     */
    void deRegisterAppInterface();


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
    bool isAppHotKey(uint32_t hotKey);


    /**
     * @brief isAppExitKey () Checks if given key is an exit key for Pre-Integrated App.
     * @param exitKey - value of Key.
     * @return Returns true on Success & false on failure.
     */
    bool isAppExitKey(uint32_t exitKey);


    /**
     * @brief isAppSupportedSetting () Checks if given setting is supported by Pre-Integrated App.
     * @param settingName - name of Setting.
     * @return Returns true on Success & false on failure.
     */
    bool isAppSupportedSetting(QString settingName);


    /**
     * @brief isSuspendSupported() Gets Suspend Support Status of Pre-Integrated App.
     * @param None.
     * @return true if Suspend is supported, else false.
     */
    bool isSuspendSupported();


    /**
     * @brief isDialSupported() Gets DIAL Feature Support Status of Pre-Integrated App.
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
     * @brief getBootToSuspendLaunchArgs() Gets Launch Arguments to be used by Pre-Integrated Application
     *                                     during Boot to Suspend Scenario.
     * @param None.
     * @return Valid Launch Arguments if Available & Empty String if Launch Arguments are not Applicable.
     */
    QString getBootToSuspendLaunchArgs();


    /**
     * @brief getAppInfo() Gets List of Information about the Pre-Integrated App.
     * @param infoIdList - List of Id of Info required from the Pre-Integrated App.
     * @return List of Information about the Pre-Integrated App On Success, Empty List on Failure.
     */
    QMap<int, QVariant> getAppInfo(QList<int> infoIdList);


    /**
     * @brief getDependentAppIdList() Gets List of Ids of dependent Apps.
     * @param None.
     * @return Valid Depdendent App Id List if available, else Empty List.
     */
    virtual QList<int> getDependentAppIdList() = 0;


    /**
     * @brief getLaunchSrcValueMapList() Gets List of Values Mapped for each of the Launch Sources
     *                                   of the given Pre-Integrated App.
     * @return Valid Value if Launch Source Mapping is available, else Empty String.
     */
    QMap<QString, QString> getLaunchSrcValueMapList();


    /**
     * @brief setAppState() Sets Application State of the Pre-Integrated App.
     * @param appState - Application State to be set for the Pre-Integrated App.
     * @@return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    virtual eAFM_Status setAppState(eAFM_AppState appState) = 0;


    /**
     * @brief setAppLocation() Sets Location of the Pre-Integrated App. Mostly Downloaded Location.
     * @param location - Location of the Pre-Integrated App.
     * @@return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status setAppLocation(QString location);


    /**
     * @brief setVersion() Sets version of the Pre-Integrated App.
     * @param appVersion - version of the Pre-Integrated App.
     * @@return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status setVersion(QString appVersion);


    /**
     * @brief setMetaInfo() Sets Meta Info of the Pre-Integrated App.
     * @param appMetaInfo - Meta Info of the Pre-Integrated App.
     * @@return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status setMetaInfo(QString appMetaInfo);

    /**
     * @brief initApp() initializes Pre-Integrated App by loading App specific Config Data.
     * @param None
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    virtual eAFM_Status initApp() = 0;


    /**
     * @brief termApp() terminates Pre-Integrated App by clearing App Specific Data.
     * @param None
     * @return None.
     */
    void termApp();


    /**
     * @brief launchApp() launches Pre-Integrated App.
     * @param appState - State of the Pre-Integrated App to be launched into.
     * @param launchParam - launch parameters required by Pre-Integrated App like Dial Data, launch point info, etc..,
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status launchApp(eAFM_AppState appState, QString launchParam);


    /**
     * @brief requestAppStateChange() requests Pre-Integrated App to move to particular State.
     * @param appState - State of the Pre-Integrated App to be launched into.
     * @param appParams - Resume Params for Pre-Integrated App.
     * @param exitReason - reason for exiting the Pre-Integrated App.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status requestAppStateChange(eAFM_AppState appState, QString appParams, eAFM_ExitReason exitReason);


    /**
     * @brief resetApp() resets Pre-Integrated App.
     * @param None.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    virtual eAFM_Status resetApp() = 0;


    /**
     * @brief processKey() sends key to Pre-Integrated OTT App or System App for processing.
     * @param key - key to be sent to either Pre-Integrated OTT App  or System App for processing.
     * @param keyState - State of key sent for processing.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status processKey(uint32_t key, eAFM_KeyState keyState);


    /**
     * @brief changeAppSetting() requests to change Pre-Integrated App setting.
     * @param settingName - Name of the setting changed.
     * @param settingValue - value of the setting changed.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status changeAppSetting(QString settingName, QString settingValue);


    /**
     * @brief sendPayload() Send app payload (updated dial Launch Param) to active Pre-Integrated App.
     * @param appPayloadType - App Payload type sent to Pre-Integrated App.
     * @param appPayload - App Payload sent to Pre-Integrated App.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    virtual eAFM_Status sendPayload(eAFM_AppPayloadType appPayloadType, QString appPayload) = 0;

    /**
      * @brief systemResponse    system response for given request reqType.
      * @param reqType           request type
      * @param respInfo          response information
      * @param respStatus        respStatus: success/failure
      * @param  errMessage       error string on respStatus failure
      * @return SUCESS/FAILURE
      */
    virtual eAFM_Status systemResponse(QString reqType, QString respInfo,
                                        QString respStatus, QString errMessage) = 0;
};

}
#endif /* __PREINTAPPLICATION_H__ */
