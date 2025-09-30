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

#ifndef __APPLICATION_H__
#define __APPLICATION_H__

#include <QObject>
#include <QStringList>
#ifdef FEATURE_ANALYTICS_LOGGER
#include <QJsonObject>
#endif /* FEATURE_ANALYTICS_LOGGER */
#include "AFMDefs.h"

/*
 *====================
 * Application.h
 *====================
 * This is the base class for the Applications which will be controlled by App Framework Mgr.
 */

namespace cmaf_appframeworkmgr
{

/**
 * @brief Application, defines base class for the Applications which will be controlled by App Framework Mgr.
 */

class Application: public QObject {
Q_OBJECT

public:
    Application ();
    Application (int appId, QString appName);
    virtual ~Application () = 0;

protected:
    QString                     m_name;  //Name of the Application
    int                         m_id;    //Application Identifier
    eAFM_AppState               m_state; //State of the Application
    eAFM_AppSubType             m_subType; //Sub Type of the Application like Primary/Dependent/Background
    QString                     m_version; //Version of the Application

public:

    /**
     * @brief isAppSupportedKey () Checks if key is supported by Application.
     * @param Key - value of Key.
     * @return Returns true on Success & false on failure.
     */
    virtual bool isAppSupportedKey(uint32_t key) = 0;


    /**
     * @brief isAppHotKey () Checks if given key is an hot key for Application.
     * @param hotKey - Id of hot Key.
     * @return Returns true on Success & false on failure.
     */
    virtual bool isAppHotKey(uint32_t hotKey) = 0;


    /**
     * @brief isAppExitKey () Checks if given key is an exit key for Application.
     * @param exitKey - value of Key.
     * @return Returns true on Success & false on failure.
     */
    virtual bool isAppExitKey(uint32_t exitKey) = 0;


    /**
     * @brief isAppSupportedSetting () Checks if given setting is supported by Application.
     * @param settingName - name of Setting.
     * @return Returns true on Success & false on failure.
     */
    virtual bool isAppSupportedSetting(QString settingName) = 0;


    /**
     * @brief isSuspendSupported() Gets Suspend Support Status of Application.
     * @param None.
     * @return true if Suspend is supported, else false.
     */
    virtual bool isSuspendSupported() = 0;


    /**
     * @brief isDialSupported() Gets DIAL Feature Support Status of Application.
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
     * @brief getAppId() Gets Id of Application.
     * @param None.
     * @return Valid App Id on Success & AFM_APP_ID_INVALID on failure.
     */
    inline int getAppId()
    {
        return m_id;
    }


    /**
     * @brief getAppName() Gets Name of Application.
     * @param None.
     * @return Valid App Name on Success & Empty String on failure.
     */
    inline QString getAppName()
    {
        return m_name;
    }


    /**
     * @brief getAppState() Gets State of Application.
     * @param None.
     * @return Current App State on Success.
     */
    inline eAFM_AppState getAppState()
    {
        return m_state;
    }


    /**
     * @brief getAppSubType() Gets Sub Type of the Application.
     * @param None.
     * @return Application Sub Type on Success.
     */
    inline eAFM_AppSubType getAppSubType()
    {
        return m_subType;
    }

#ifdef FEATURE_ANALYTICS_LOGGER
    /**
     * @brief getAppIVPAInfo() Gets IVPA info of the Application.
     * @param None.
     * @return IVPA info of the Application.
     */
    virtual QJsonObject getAppIVPAInfo() = 0;

    /**
     * @brief setAppIVPAInfo() Sets IVPA info of the Application.
     * @param launchSource - Application Info.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    virtual eAFM_Status setAppIVPAInfo(QJsonObject appIVPAObj) = 0;
#endif /* FEATURE_ANALYTICS_LOGGER */

    /**
     * @brief getBootToSuspendLaunchArgs() Gets Launch Arguments to be used by Application during
     *                                     Boot to Suspend Scenario.
     * @param None.
     * @return Valid Launch Arguments if Available & Empty String if Launch Arguments are not Applicable.
     */
    virtual QString getBootToSuspendLaunchArgs() = 0;


    /**
     * @brief getAppInfo() Gets List of Information about the Application.
     * @param infoIdList - List of Id of Info required from the Application.
     * @return List of Information about the Application On Success, Empty List on Failure.
     */
    virtual QMap<int, QVariant> getAppInfo(QList<int> infoIdList) = 0;


    /**
     * @brief getDependentAppIdList() Gets List of Ids of dependent Apps.
     * @param None.
     * @return Valid Depdendent App Id List if available, else Empty List.
     */
    virtual QList<int> getDependentAppIdList() = 0;


    /**
     * @brief getLaunchSrcValueMapList() Gets List of Values Mapped for each of the Launch Sources
     *                                   of the given Application.
     * @return Valid Value if Launch Source Mapping is available, else Empty String.
     */
    virtual QMap<QString, QString> getLaunchSrcValueMapList() = 0;


    /**
     * @brief setAppExitReason() Sets Application exit reason of the Application.
     *                           Currently used for killed state Only
     * @param exitReason - Application exit reason to be set for the Application.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    virtual eAFM_Status setAppExitReason(eAFM_ExitReason exitReason) = 0;


    /**
     * @brief getAppExitReason() Gets Exit reason of Application.
     *                           Currently used for killed state Only
     * @param None.
     * @return Exit Reason.
     */
    virtual eAFM_ExitReason getAppExitReason() = 0;


    /**
     * @brief setAppState() Sets Application State of the Application.
     * @param appState - Application State to be set for the Application.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    virtual eAFM_Status setAppState(eAFM_AppState appState) = 0;


    /**
     * @brief setAppLocation() Sets Location of the Application. Mostly Downloaded Location.
     * @param location - Location of the Application.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    virtual eAFM_Status setAppLocation(QString location) = 0;


    /**
     * @brief setVersion() Sets version of the Application.
     * @param appVersion - version of the Application.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    virtual eAFM_Status setVersion(QString appVersion) = 0;


    /**
     * @brief setMetaInfo() Sets Meta Info of the Application.
     * @param appMetaInfo - Meta Info of the Application.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    virtual eAFM_Status setMetaInfo(QString appMetaInfo) = 0;


    /**
     * @brief initApp() initializes Application by loading App specific Config Data.
     * @param None
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    virtual eAFM_Status initApp() = 0;


    /**
     * @brief termApp() terminates Application by clearing App Specific Data.
     * @param None
     * @return None.
     */
    virtual void termApp() = 0;


    /**
     * @brief launchApp() launches Application.
     * @param appState - State of the Application to be launched into.
     * @param launchParam - launch parameters required by Application like Dial Data, launch point info, etc..,
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
     virtual eAFM_Status launchApp(eAFM_AppState appState, QString launchParam) = 0;


    /**
     * @brief requestAppStateChange() requests Application to move to particular State.
     * @param appState - State of the Application to be launched into.
     * @param appParams - Resume Params for Application.
     * @param exitReason - reason for exiting the Application.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
     virtual eAFM_Status requestAppStateChange(eAFM_AppState appState, QString appParams, eAFM_ExitReason exitReason) = 0;


    /**
     * @brief resetApp() resets Application.
     * @param None.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
     virtual eAFM_Status resetApp() = 0;


    /**
     * @brief processKey() sends key to Application for processing.
     * @param key - key to be sent to Application for processing.
     * @param keyState - State of key sent for processing.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
     virtual eAFM_Status processKey(uint32_t key, eAFM_KeyState keyState) = 0;


    /**
     * @brief changeAppSetting() requests to change Application Setting.
     * @param settingName - Name of the setting changed.
     * @param settingValue - value of the setting changed.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
     virtual eAFM_Status changeAppSetting(QString settingName, QString settingValue) = 0;


    /**
     * @brief sendPayload() Send app payload (updated dial Launch Param) to  Application.
     * @param appPayloadType - App Payload type sent to Application.
     * @param appPayload - App payload sent to Application.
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
#endif /* __APPLICATION_H__ */
