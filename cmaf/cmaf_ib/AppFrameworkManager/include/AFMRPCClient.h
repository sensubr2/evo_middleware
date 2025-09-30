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


#ifndef __AFMRPCCLIENT_H__
#define __AFMRPCCLIENT_H__

/*
 *===================
 * AFMRPCClient.h
 *===================
 * This Class is responsible for providing AppEngine RPC Client Interface. This includes Initialization
 * and Termination of AppEngine RPC Client. It also sends Diagnostics Information of the Pre-Integrated
 * OTT Application to Middleware Process using the AppEngine Client.
 */

#include <QObject>
#include "AFMDefs.h"

using namespace cmaf_appframeworkmgr;

/*
 **************************************************************************
 * List of common Structures
 **************************************************************************
 */

/**
 * @brief tRPC_AppLaunchDenialReasonMap, defines Structure that maps
 *        App Launch Denial Reason.
 */
typedef struct _RPC_AppLaunchDenialReasonMap {
   int m_rpcAppLaunchDenialReason;
   int m_appLaunchDenialReason;
} tRPC_AppLaunchDenialReasonMap;

/**
 * @brief tRPC_AppStateMap, defines Structure that maps App State.
 */
typedef struct _RPC_AppStateMap {
   eAFM_AppState m_appState;
   uint32_t      m_rpcAppState;
} tRPC_AppStateMap;


namespace cmaf_appframeworkmgr
{

/**
 * @brief AFMRPCClient, this Class is responsible for providing AppEngine RPC Client Interface.
 * This includes Initialization and Termination of AppEngine RPC Client. It also sends Diagnostics
 * Information of the Pre-Integrated OTT Application to Middleware Process using the AppEngine Client.
 */

class AFMRPCClient : public QObject {
    Q_OBJECT

private:
    /**
     * @brief AFMRPCClient() - constructor for AFMRPCClient.
     */
    AFMRPCClient ();

public:
    /**
     * @brief ~AFMRPCClient() - destructor for AFMRPCClient.
     */
    ~AFMRPCClient ();

private:
    static AFMRPCClient    *m_pAFMRPCClientInstance;   // Singleton Instance of the AFM RPC Client
    bool                   m_isInitialized;            // AppEngine RPC Client Initialization Status

public:
    /**
     * @brief  getInstance() - returns Singleton Instance of AFMRPCClient.
     * @param  None.
     * @return Returns AFMRPCClient Instance on Success and NULL on Failure.
     */
    static AFMRPCClient* getInstance(void);

    /**
     * @brief init() - Initializes Application Framework Manager RPC Client.
     * @param  None.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status init();

    /**
     * @brief term() - Destroys Application Framework Manager RPC Client.
     * @param None.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status term();

    /**
     * @brief setOttAppCount() - Sets OTT App Count required for App Diagnostics using RPC Client.
     * @param appCount - OTT Application Count.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status setOttAppCount(uint8_t appCount);

    /**
     * @brief setOttAppDiagInfo() - Sets OTT App Info required for App Diagnostics using RPC Client.
     * @param appIndex - OTT Application Index.
     * @param appName - OTT Application Name.
     * @param appVersion - OTT Application Version.
     * @param appMetadata - OTT Application Metadata like ESN Information.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status setOttAppDiagInfo(uint8_t appIndex, QString appName, QString appVersion, QString appMetadata);

    /**
    * @brief registerOttAppsResetCallback() - Register OTT Apps Reset Callback via AFM RPC AppEngine Client.
     * @param None.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status registerOttAppsResetCallback();

    /**
    * @brief deRegisterOttAppsResetCallback() - De Register OTT Apps Reset Callback via AFM RPC AppEngine Client.
     * @param None.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status deRegisterOttAppsResetCallback();

    /**
     * @brief resetOttAppsCallback() - Register OTT Apps Reset Callback.
     * @param None.
     * @return None.
     */
    static void resetOttAppsCallback(void);

    /**
     * @brief notifyOttAppsResetStatusAck() - Send the acknowledgment status of Apps reset
     * @param None.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status notifyOttAppsResetStatusAck();

    /**
     * @brief enableBootupSettingsNotification() - Inform middleware to initiate the settings notification
     * @param None
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status enableBootupSettingsNotification(void);

    /**
     * @brief changeSTBSettings() - Request to change STB settings.
     * @param settingName - Name of the setting
     * @param settingValue - Value of the setting
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status changeSTBSettings(QString settingName, QString settingValue);

    /**
     * @brief isAppLaunchAllowed() - Requesting whether App Launch is allowed or not
     *                               for both Normal and Boot on Suspend via AppEngine RPC Client
     * @param appName - Name of the application to launch.
     * @param launchFailureReason - Launch failure reason.
     * @param isBootOnSuspendLaunch - bool value of boot on suspend launch and normal launch.
     * @return true for Launch allowed  & false for Launch not allowed
     */
    bool isAppLaunchAllowed(QString appName, int &launchFailureReason, bool isBootOnSuspendLaunch);

    /**
     * @brief verifyPin() - request to verify pin
     * @param pin - pin to validate.
     * @param pinValidationResult - validation status in string
     * @param status - error string if pinValidationResult is not OK
     */
    eAFM_Status verifyPin(QString pin, QString &pinValidationResult, QString &status);

    /**
     * @brief setOTTAppFocusState() - Sets the focus state of OTT Apps via AppEngine RPC Client.
     * @param ottAppFocusStatus - bool value true when app in foucs and false when app not in focus.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status setOTTAppFocusState(bool ottAppFocusStatus);

    /**
     * @brief setOTTAppState() - Sets the state of the OTT App via AppEngine RPC Client.
     * @param ottAppName - Name of the OTT App.
     * @param ottAppStatue - Current State of the OTT App.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status setOTTAppState(QString ottAppName, eAFM_AppState ottAppState);

    /**
     * @brief getProvisionStatus() - Gets the current provision status from core
     * @param ottAppName - Name of the OTT App.
     * @return QString : Provision status string
     * @return QString : Provision error code string
     */
    eAFM_Status getProvisionStatus(QString ottAppName,QString &provStatus, QString &provErrorCode);


private:
    /**
     * @brief initAppEngineRPCClient() - Initializes AppEngine RPC Client for Application Framework Manager.
     * @param None.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status initAppEngineRPCClient(void);

    /**
     * @brief termAppEngineRPCClient() - Destroys AppEngine RPC Client of Application Framework Manager.
     * @param None.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status termAppEngineRPCClient(void);

    /**
     * @brief getPinErrorSring() - maps and returns error string
     * @param errStatus - app engine error to map.
     * @return QString  - error string
     */
    QString getPinErrorSring(uint32_t errStatus);
};

}
#endif /* __AFMRPCCLIENT_H__ */
