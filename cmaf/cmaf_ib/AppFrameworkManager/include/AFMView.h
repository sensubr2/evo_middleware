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
* AFMView header
* ======================
* @brief This Class defines the view of AppFrameworkManager UserInterface.
*        This view handles Intents to launch/exit various Pre Integrated OTT Applications.
*        After processing these intents it provides intent result which includes success/failure
*        of the intent along with other metadata like exit reason, system notifications etc..,
*/

#ifndef AFMVIEW_H
#define AFMVIEW_H

#include <QString>
#include <QList>
#include <QVector>

#include "KeyController.h"

#include "View.h"
#include "Intent.h"
#include "IntentInfo.h"
#include "IntentResponse.h"
#include "AFMDefs.h"
#include "AFMConfiguration.h"
#include "xAppHelperInterface.h"
#include "Application.h"
#include "AFMOsUtils.h"
#include "AFMKeyInterface.h"
#include "SettingsAndSystemStatusInterface.h"
#include "AFMDBusServer.h"
#include "AFMRPCClient.h"
#include "DiagnosticsInterface.h"
#include "AppResetInterface.h"
#ifdef ENABLE_AVS
#include "AFMVCDBusClient.h"
#endif


namespace cmaf_appframeworkmgr
{
using namespace cmaf;

/**
 * @brief This is the view for this component. The logic of this component use interact with
 * (AppFrameworkManager) AFM task Basic message to @see AFMUserInterface.cpp
 */

class AFMView : public QObject, public View
{
    Q_OBJECT

public:
    AFMView(const QString& canonicalId);

    ~AFMView();

    /**
     * @brief create-  this gets called from OnCreate in userinterface ;
     * while the view is actually being created here, it initializes the dbus interface
     * and registering slots to the signals here.
     */
    void create();

    /**
     * @brief destroy- it does the cleanup of the initalized items (done in Create) here
     * gets invoked from the cmaf proxy
     */
    void destroy();

    /**
     * @brief show - this gets called from cmaf via the proxy to bring this app in focus.
     */
    void show();

    /**
     * @brief hide - this is called by cmaf while switching to another/previous application
     */
    void hide();

    /**
     * @brief the keycontroller object is used to raise the back key; invoked by parent methods
     */
    void setKeyController(cmaf::KeyController *controller);

    /**
     * @brief the handleIntent is invoked by the userinterface, the intent handling implemented in
     * AppFrameworkManager is to validate the uri and launch/exit Applications based on Intent
     */
    bool handleIntent(cmaf::Intent intent);

    /**
     * @brief getInitStatus() - returns Init Status of App Framework Mgr
     * @param None
     * @return - Init Status of App Framework Mgr.
     */
    inline int getInitStatus()
    {
        return m_initStatus;
    }

    /**
     * @brief getAFMTaskMsgQ() - returns Msg Queue of App Framework Mgr Task
     * @param None
     * @return - Msg Queue of App Framework Mgr Task.
     */
    inline mqd_t getAFMTaskMsgQ()
    {
        return m_afmTaskMsgQ;
    }

    /**
     * @brief getApp() - returns Application having requested App Id
     * @param appId - Id of Application
     * @return - On Success returns Application having requested App Id or NULL on failure.
     */
    Application* getApp(int appId);

    /**
     * @brief getCurrentPrimaryApp() - returns Current Primary Application
     * @param None
     * @return - On Success returns Current Primary Application or NULL if there is no Current Primary App.
     */
    inline Application* getCurrentPrimaryApp()
    {
        return m_pCurrentPrimaryApp;
    }

    /**
     * @brief setCurrentPrimaryApp() - sets Current Primary Application
     * @param pCurrentPrimaryApp - Current Primary Application.
     * @return - None.
     */
    inline void setCurrentPrimaryApp(Application* pCurrentPrimaryApp)
    {
        m_pCurrentPrimaryApp = pCurrentPrimaryApp;
    }

    /**
     * @brief getOsUtilInstance() - returns OS Util Instance of App Framework Mgr
     * @param None
     * @return - OS Util Instance of App Framework Mgr.
     */
    inline AFMOsUtils* getOsUtilInstance()
    {
        return m_pOsUtilInstance;
    }

    /**
     * @brief getKeyInterface() - returns AFM Key Interface Instance of App Framework Mgr
     * @param None
     * @return - AFM Key Interface Instance of App Framework Mgr.
     */
    inline AFMKeyInterface* getKeyInterface()
    {
        return m_pKeyInterface;
    }

    /**
     * @brief getIntent() - returns App Framework Mgr Intent
     * @param None
     * @return - App Framework Mgr Intent.
     */
    inline Intent getIntent()
    {
        return m_intent;
    }

    /**
     * @brief getSupportedKeys() - returns List of Supported Keys
     * @param None
     * @return - On Success returns List of Supported Keys.
     */
    QMap<uint32_t, uint32_t> getSupportedKeys();

    /**
     * @brief getSysHotKeys() - returns List of System Hot Keys
     * @param None
     * @return - On Success returns List of System Hot Keys.
     */
    QList<uint32_t> getSysHotKeys();

    /**
     * @brief getMaxNumOfOttXAppsAlive() - returns Max Num of OTT XApps for Alive[Running/Suspended State].
     * @param None
     * @return - On Success returns Max Num of OTT XApps for Alive[Running/Suspended State].
     */
    uint32_t getMaxNumOfOttXAppsAlive();

    /**
     * @brief getSupportedSysSettings() - returns List of Supported System Settings
     * @param None
     * @return - On Success returns List of Supported System Settings.
     */
    QStringList getSupportedSysSettings();

    /**
     * @brief getLastSentKeyId() - returns Key Id of Last Key Sent to Primary App
     * @param None
     * @return - On Success returns Key Id of Last Key Sent to Primary App.
     */
    inline uint32_t getLastSentKeyId()
    {
        return m_lastKeySent;
    }

    /**
     * @brief setLastSentKeyId() - sets Key Id of Last Key Sent to Primary App
     * @param keyId - Key Id of Last Key Sent to Primary App
     * @return - None.
     */
    inline void setLastSentKeyId(uint32_t keyId)
    {
        m_lastKeySent = keyId;
    }

    /**
     * @brief getExitSysStatusInfo() - returns Info of System Status that caused exit of Primary App
     * @param None
     * @return - On Success returns Info of System Status that caused exit of OTT App.
     */
    inline tAFM_SystemStatusInfo getExitSysStatusInfo()
    {
        return m_exitSysStatusInfo;
    }

    /**
     * @brief setExitSysStatusInfo() - sets Info of System Status that caused exit of Primary App
     * @param sysStatusId - Id of System Status
     * @param sysStatusInfo - Info of System Status
     * @return - None.
     */
    inline void setExitSysStatusInfo(int sysStatusId, QString sysStatusInfo)
    {
        m_exitSysStatusInfo.m_sysStatusNotifyId = sysStatusId;
        m_exitSysStatusInfo.m_sysStatusInfo = sysStatusInfo;
    }

    /**
     * @brief getListOfSystemStatusToExit - provides List of System Status for which
     *                                      Pre-Integrated OTT Apps should Exit.
     * @param None.
     * @return List of System Status for which Primary Apps should Exit on Success
     *         and Empty List on Failure.
     */
    QMap<int, QString> getListOfSystemStatusToExit();

    /**
     * @brief getListOfAppsInState - provides List of Apps based on Application Sub Type and requested States.
     * @param appSubType - Sub Type of App .
     * @param appStates -  App State/s.
     * @return List of App in Requested States on Success and Empty List on failure.
     */
    QList<int> getListOfAppsInState(int appSubType,QList<eAFM_AppState>appStates);


    /**
     * @brief getPendingAppStateChangeList - provides List of Pending App State Change Requests.
     * @param None.
     * @return List of Pending App State Change Requests on Sucess and Empty List on failure.
     */
    inline QList<tAFM_AppStateChangeInfo> getPendingAppStateChangeList()
    {
        return m_appStateChangePendList;
    }

    /**
     * @brief isAppStateChangeReqAlreadyExists - Checks if the given App State Change Request Already exists.
     * @param appStateChangeInfo - App State Change Info.
     * @return true if given App State Change Request already exists and false otherwise.
     */
    bool isAppStateChangeReqAlreadyExists(tAFM_AppStateInfo appStateChangeInfo);

    /**
     * @brief setOttAppsDiagInfo - sets OTT App Info required for App Diagnostics.
     * @param None.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status setOttAppsDiagInfo();

    /**
     * @brief handleAppStartRequest - Handles Start Request for given Application.
     * @param appStartEventInfo - Contains Application Start Event Information.
     * @return None.
     */
    void handleAppStartRequest(const tAFM_AppStartEventInfo &appStartEventInfo);

    /**
     * @brief handleAppPayloadRequest - Handle App Paylaoad data and sent to Application.
     * @param appPayloadData - Contains App id, Payload type and Payload (Update Launch Param).
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
     */
    eAFM_Status handleAppPayloadRequest(const tAFM_AppPayloadEventInfo &appPayloadData);

    /**
     * @brief handleAppStopRequest - Handles Stop Request for given Application.
     * @param appStopEventInfo - Contains Application Stop Event Information.
     * @return None.
     */
    void handleAppStopRequest(const tAFM_AppStopEventInfo &appStopEventInfo);

    /**
     * @brief handleSuspendAppsOnBootUpRequest - Handles Suspend Apps Request on Bootup.
     * @param None.
     * @return None.
     */
    void handleSuspendAppsOnBootUpRequest(void);

    /**
     * @brief handleLowResourceResolved - Handles Suspend Requests of apps
     *                                    that are killed due to AFM_APP_EXIT_REASON_LOW_RESOURCE.
     * @param None.
     * @return None.
     */
    void handleLowResourceResolved(void);

    /**
     * @brief handleAppStateAck - Handles State Acknowledgement for the Application.
     * @param appStateChngAckInfo - Contains Application State Change Acknowledgement Information.
     * @return None.
     */
    void handleAppStateAck(const tAFM_AppStateChangeAckInfo &appStateChngAckInfo);

    /**
     * @brief handleKeyEvent - Handles Key Event for Primary Application.
     * @param keyEventInfo - Contains Key Event Information.
     * @return None.
     */
    void handleKeyEvent(const tAFM_KeyEventInfo &keyEventInfo);

    /**
     * @brief handleSystemStatusEvent - Handles System Status Event for Primary Application.
     * @param sysStatusEventInfo - Contains System Status Event Information.
     * @return None.
     */
    void handleSystemStatusEvent(const tAFM_SysStateNotifyInfo &sysStatusEventInfo);

    /**
     * @brief handleReportedSTBSettingsChange - Handles STB Settings Change Event reported by MW.
     * @param stbSettingChangeInfo - Contains reported STB Settings Changed Event Information.
     * @return None.
     */
    void handleReportedSTBSettingsChange(const tAFM_STBSettingChangeEventInfo &stbSettingChangeInfo);

    /**
     * @brief handleBootUpSTBSettingsAcquireCompletedEvent - Handles Bootup STB Settings Acquire Completed Event.
     * @param None.
     * @return None.
     */
    void handleBootUpSTBSettingsAcquireCompletedEvent(void);

    /**
     * @brief handleReportedAppSettingsChange - Handles Settings Changed Event reported from the Application.
     * @param appSettingChangeInfo - Contains Reported Application Settings Change Event Information.
     * @return None.
     */
    void handleReportedAppSettingsChange(const tAFM_AppSettingChangeEventInfo &appSettingChangeInfo);

    /**
     * @brief handleAppResetEvent - Handles App Reset for all supported Apps.
     * @param tAFM_AppResetInfo - Contains Reset mode and appid Information.
     * @param pAppsResetFlag [OUT] - bool variable set to TRUE once App Reset is requested.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
     */
    eAFM_Status handleAppResetEvent(const tAFM_AppResetInfo &appResetEventInfo, bool &pAppsResetFlag);

    /**
     * @brief handleAppResetEventAck - Handle acknowledgement of App Reset status.
     * @param tAFM_AppResetInfo - Contains Reset status and appid Information.
     * @param pAppsResetFlag [OUT] - bool variable set to FALSE once all App reset is done.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
     */
    eAFM_Status handleAppResetEventAck(const tAFM_AppResetInfo &appResetEventInfo, bool &pAppsResetFlag);

    /**
     * @brief enableBootupSettingsNotification - Inform middleware to notify the settings.
     * @param None.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status enableBootupSettingsNotification(void);

    /**
     * @brief handleProvisionStatusEvent - Handles Provision Status Event(ok/notOk).
     * @param provisionStatusInfo - Contains App's Provision info Event Information.
     * @return None.
     */
    void handleProvisionStatusEvent( tAFM_ProvisionStatusInfo &provisionStatusInfo);

#ifdef ENABLE_AVS
    /**
     * @brief handleVCNotification - Handles data notified from voice controller
     * @param pVCNotificationData  - pointer to the Data notified from voice controller
     * @return None.
     */
    void handleVCNotification(char* pVCNotificationData);
#endif

    /**
     * @brief handleSystemRequest - Handles system requests like pin validation etc.
     * @param appPayloadData - Contains App name, request type and info required for req type
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status handleSystemRequest(const tAFM_SystemRequestInfo &appPayloadData);

#ifdef FEATURE_ANALYTICS_LOGGER
    /**
     * @brief logAppIVPAInfo - Log App Info for IVPA Logging.
     * @param1 pApplication - App Information.
     * @param2 eventType - IVPA Event Type.
     * @param3 exitReason - Exit Reason for Application.
     * @param4 launchStatus - AFM_ANALYTICS_LAUNCH_SUCCESS/AFM_ANALYTICS_LAUNCH_FAILURE.
     * @return None.
     */
    void logAppIVPAInfo(Application *pApplication, QString eventType, QString exitReason, bool launchStatus);

    /**
     * @brief getIVPAExitReason - Get Exit Reason String for IVPA.
     * @param exitReason - Exit Reason for Application.
     * @return Exit Reason String for IVPA.
     */
    QString getIVPAExitReason(eAFM_ExitReason exitReason);
#endif /* FEATURE_ANALYTICS_LOGGER */

private:

    /**
     * @brief raiseBackKey- will create a back key and raise it to cmaf.
     * cmaf, on recieving the back key will - ideally hide this and bring the
     * previous/calling application in focus.
    */
    void raiseBackKey();

    /**
     * @brief init - Initializes App Helper Library and all other App Framework Mgr Interfaces
     *        and App Framework Mgr Task.
     * @param None.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status init();

    /**
     * @brief term - Terminates App Helper Library and all other App Framework Mgr Interfaces
     *        and App Framework Mgr Task.
     * @param None.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status term();

    /**
     * @brief term - Terminates App Helper Library and all other App Framework Mgr Interfaces
     *        and App Framework Mgr Task based on the init status requested.
     * @param termStatus - End Init Status till which interfaces will be terminated.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status term(int endInitStatus);

    /**
     * @brief initOSResources - Initializes App Framework Mgr OS related resources,
     *        which includes OS Utils, AFM Task & AFM Message Queue.
     * @param None.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status initOSResources();

    /**
     * @brief initAFMKeyInterface - Initializes App Framework Mgr Key Interface.
     * @param None.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status initAFMKeyInterface();

    /**
     * @brief initXAppHelperInterface - Initializes App Framework Mgr xAppHelper Interface.
     * @param None.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status initXAppHelperInterface();

    /**
     * @brief initSettingNSysStatusInterface - Initializes AFM's Settings & System Status Interface.
     * @param None.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status initSettingNSysStatusInterface();

    /**
     * @brief initAFMRPCClient - Initializes AFM's RPC Client.
     * @param None.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status initAFMRPCClient();

    /**
     * @brief initDiagInterface - Initializes AFM's OTT App Diagnostics Interface.
     * @param None.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status initDiagInterface();

    /**
     * @brief initAllApps - Initializes all the Apps managed by Application Framework Manager.
     * @param None.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status initAllApps();

    /**
     * @brief initXApps - Fetches the required Pre-Integrated App List based on App Type from
     *         xAppHelper Library and initializes Pre-Integrated Apps based on App Type.
     * @param None.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status initXApps(eAFM_AppType appType);

    /**
     * @brief initAFMVCDBusClient - Initialize the DBUS client of VoIce controller DBUS server
     * @param None.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status initAFMVCDBusClient(void);

    /**
     * @brief initAFMDBusServer - Initializes AFMDBusServer communication for DIAL component and set AppInfo(AppName and Suspend State).
     * @param None.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status initAFMDBusServer();

    /**
     * @brief initAppResetInterface - Initializes App Reset Interface to initate RESET for all OTT Apps.
     * @param None.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status initAppResetInterface();

    /**
     * @brief termAllApps - Terminates all the Apps managed by Application Framework Manager.
     * @param None.
     * @return None.
     */
    void termAllApps();

    /**
     * @brief destroyAllApps - Destroys all Apps Instances.
     * @param None.
     * @return None.
     */
    void destroyAllApps();

    /**
     * @brief notifySTBSettingsToApps - Notifies all Apps with given STB Setting.
     * @param settingName - Name of System Setting.
     * @param settingValue - Value of System Setting.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status notifySTBSettingsToApps(QString settingName, QString settingValue);

    /**
     * @brief isSysHotKey - Checks if the key is a common system Hot Key.
     * @param key - value of the key.
     * @return Returns true on Success & false on failure.
     */
    bool isSysHotKey(QString key);

    /**
     * @brief handleAFMIntent() - handles default intent related to App Framework Mgr
     * @param intentData - Intent Data
     * @return None.
    */
    void handleAFMIntent(QString intentData);

    /**
     * @brief handleOTTAppIntent() - handles intents related to App Launch
     * @param intentData - Intent Data
     * @param appId - App Id of OTT Application
     * @return None.
     */
    void handleOTTAppIntent(QString intentData, eAFM_AppId appId);

    /**
     * @brief checkMemoryForAppLaunch - Checks Memory Availability for App Launch of given App Id.
     * @param appId - Id of App for which memory is needed for App Launch
     * @return true if memory available or false is memory is unavailable.
     */
    bool checkMemoryForAppLaunch(int appId);

    /**
     * @brief processAppLaunchRequest - Processes App Launch Request.
     * @param appStartInfo - Contains Application State Change Info for Start Request.
     * @param launchAppAction - App Launch Action.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
     */
    eAFM_Status processAppLaunchRequest(tAFM_AppStateChangeInfo appStartInfo,
                                        eAFM_AppStateSwitchAction launchAppAction);

    /**
     * @brief processDepAppLaunch - Processes Dep App Launch Request.
     * @param primaryLaunchAppId - primary Launch App Id.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
     */
    eAFM_Status processDepAppLaunch(eAFM_AppId primaryLaunchAppId);

    /**
     * @brief processAppExitRequest - Processes App Exit Request.
     * @param exitAppId - Exit App Id.
     * @param exitState - Exit State of App.
     * @param exitReason - Exit Reason for App.
     * @param exitAppAction - App Exit Action.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
     */
    eAFM_Status processAppExitRequest(eAFM_AppId exitAppId,
                                      eAFM_AppState exitState, eAFM_ExitReason exitReason,
                                      eAFM_AppStateSwitchAction exitAppAction);

    /**
     * @brief processAppReStartRequest - Processes App Re-Start Request.
     * @param appId - Id of Application to be Re-Started.
     * @param appStateReq - State of Application on Re-Start.
     * @param launchSource - App Launch Source.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
     */
    eAFM_Status processAppReStartRequest(eAFM_AppId appId, eAFM_AppState appStateReq,
                                         QString launchSource);

    /**
     * @brief processAppBootOnSuspendRequest - Processes App Boot on Suspend Request.
     * @param appId - Id of Application to be Suspended on Bootup.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
     */
    eAFM_Status processAppBootOnSuspendRequest(eAFM_AppId appId);

    /**
     * @brief handleDefferedSuspendMode - Checks and puts the app in suspend mode if due to some reason it was deferred
     * @param provisionAppId - Id of Application to be Suspended on Bootup.
     * @param appName:OTT app name
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
     */
    eAFM_Status handleDefferedSuspendMode(eAFM_AppId provisionAppId,QString appName);


    /**
     * @brief handleActiveStateAck - Handles Active State Acknowledgement for Application.
     * @param pCurrentPrimaryApp - Contains Current Primary Application Information.
     * @param appId - App Id for which Active State Event was received.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
     */
    eAFM_Status handleActiveStateAck(Application *pCurrentPrimaryApp, eAFM_AppId appId);

    /**
     * @brief handleSuspendStateAck - Handles Suspend State Acknowledgement for Application.
     * @param pCurrentPrimaryApp - Contains Current Primary Application Information.
     * @param appId - App Id for which Suspend State Event was received.
     * @param exitReason - App Exit Reason.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
     */
    eAFM_Status handleSuspendStateAck(Application *pCurrentPrimaryApp, eAFM_AppId appId,
                                      eAFM_ExitReason exitReason);

    /**
     * @brief handleKilledStateAck - Handles Killed State Acknowledgement for Application.
     * @param pCurrentPrimaryApp - Contains Current Primary Application Information.
     * @param appId - App Id for which Killed State Event was received.
     * @param exitReason - App Exit Reason.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
     */
    eAFM_Status handleKilledStateAck(Application *pCurrentPrimaryApp, eAFM_AppId appId,
                                     eAFM_ExitReason exitReason);

    /**
     * @brief handleKilledStateAck - Handles Killed State Acknowledgement for Background Application.
     * @param appId - App Id of Background App for which Killed State Event was received
     * @param exitReason - App Exit Reason
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
     */
    eAFM_Status handleKilledStateAck(eAFM_AppId appId, eAFM_ExitReason exitReason);

    /**
     * @brief handlePendingStateChangeRequest - Handles Pending State Change Request of Application.
     * @param None.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
     */
    eAFM_Status handlePendingStateChangeRequest();

    /**
     * @brief getPendingStateChangeRequestIndex - Checks if the App State Change request is already a Pending Request.
     * @param appId - Id of App in State Change Pending List.
     * @param appState - State of App in Pending List
     * @return valid index if it is a pending request is found, else false -1.
     */
    int getPendingStateChangeRequestIndex(eAFM_AppId appId, eAFM_AppState appState);

    /**
     * @brief getRecentPendingStateChangeRequestIndex - Gets Recent Pending App State Change Request for the given App.
     * @param appId - Id of App in State Change Pending List.
     * @param requestState - State of the Request to be found.
     * @return valid index if it is a pending request is found, else false -1.
     */
    int getRecentPendingStateChangeRequestIndex(eAFM_AppId appId, bool requestState);

    /**
     * @brief addDepAppsStateChangeRequestToPendingList - Adds Dependent Apps State Change Request to Pending List.
     * @param appIdList - List of App Ids of Dependent Apps whose State Change Request be added to Pending List.
     * @param appState - State of App in Pending List
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
     */
    eAFM_Status addDepAppsStateChangeRequestToPendingList(QList<int> appIdList, eAFM_AppState appState);

    /**
     * @brief getIndexOfSupportedSystemSetting - Gets Index of the setting if it is found in the master supported setting List.
     * @param settingName - Name of the System Setting.
     * @return Index if it is a setting is found in master supported setting List, else false -1.
     */
    int getIndexOfSupportedSystemSetting(QString settingName);

    /**
     * @brief processAppStateRequest - Processes App State Request like Launch/StateChange for the Application.
     * @param appStateChangeInfo - Contains App State Information
     * @return AFM_STATUS_FAILED on Failure & AFM_STATUS_SUCCESS on Success.
     */
    eAFM_Status processAppStateRequest(tAFM_AppStateChangeInfo appStateChangeInfo);

    /**
     * @brief sendIntentResult - Sends Intent Result back to CMAF.
     * @param intentStatus - Status of Intent to be sent.
     * @param exitAction - Exit Action of Intent to be sent.
     * @param isIntentPassed - Flag indicates intent is passed or failed.
     * @param launchAppId - App ID of launched application
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
     */
    eAFM_Status sendIntentResult(QString intentStatus,
                                    QString exitAction,
                                    bool isIntentPassed,
                                    eAFM_AppId launchAppId);

    /**
     * @brief sendIntentResult - Sends Intent Result back to CMAF.
     * @param exitReason - App Exit Reason.
     * @param isIntentPassed - Flag indicates intent is passed or failed.
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
     */
    eAFM_Status sendIntentResult(eAFM_ExitReason exitReason, bool isIntentPassed);

    /**
     * @brief processAppSupportedKey - sends key to Application for processing.
     * @param pApp - app instance.
     * @param hdiKeyId - hdi key id.
     * @param keyState - key state like AFM_KEY_DOWN/AFM_KEY_UP
     * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
     */
    eAFM_Status processAppSupportedKey(Application *pApp,
                                        uint32_t hdiKeyId,
                                        eAFM_KeyState keyState);

    /**
     * @brief isDependentAppSupportedKey - check and get dependent app
     *                                      for the given key
     * @param *pPrimaryApp - Pre integrated primary App instance.
     * @param hdiKeyId - input key.
     * @param **pDependentApp - output is Dependent App that supports
     *                          given key.
     * @return true Success & false on Failure.
     */
    bool isDependentAppSupportedKey(Application *pPrimaryApp,
                                        uint32_t hdiKeyId,
                                        Application **pDependentApp);

    /**
     * @brief isAppProvisionSupport() - returns Whether Provision Supported or not.
     * @param None
     * @return - a bool whether App provision support is enabled or not.
     */
    bool isAppProvisionSupport(void);

    /**
     * @brief isAppLaunchAllowed() - API to check whether App Launch is Allowed in both
     *                               Normal & Boot on Suspend Scenarios.
     * @param appName - Name of the application to launch.
     * @param launchFailureReason - Launch failure reason.
     * @param isBootOnSuspendLaunch - bool value of boot on suspend launch and normal launch.
     * @return true for Launch allowed  & false for Launch not allowed
     */
    bool isAppLaunchAllowed(QString appName, int &launchFailureReason, bool isBootOnSuspendLaunch);

    /**
     * @brief updateIVPAInfo - Update the IVPA info incase of Hot key or
     *                         DBUS based app launch handled with in AFM
     * @param requestType - Type of app launch request.
     * @param *pAppToStart - Application to be started
     * @return None.
     */
     void updateIVPAInfo(eAFM_RequestType requestType, Application *pAppToStart);

    /**
     * @brief verifyPin() - request to validate pin
     * @param pin         - pin to validate.
     * @param errStatus   - validation status in string
     * @param errMessage  - error string if errStatus is not OK
     */
    eAFM_Status verifyPin(QString pin, QString &errStatus, QString &errMessage);

    /**
     * @brief getProvisionStatus() - Gets the current provision status from core
     * @param ottAppName - Name of the OTT App.
     * @return QString : Provision status string
     * @return QString : Provision error code string
     */
    eAFM_Status getProvisionStatus(QString ottAppName, QString &provStatus, QString &provErrorCode);


#ifdef ENABLE_AVS
        /**
         * @brief sendPayload - Sends payload to the corresponding app
         * @param appPayloadType - refer eAFM_AppPayloadType
         * @param targetParams - params requied while sending payload
         * @param ottAppId - identifier of the App. refer eAFM_AppId
         * @return eAFM_Status. AFM_STATUS_SUCCESS if all ok AFM_STATUS_FAILED otherwise
         */
        eAFM_Status sendAppPayload(eAFM_AppPayloadType appPayloadType, QString targetParams, eAFM_AppId ottAppId);

        /**
         * @brief handleDependentAppVCAction - Handles action to be taken on dependant App
         * @param afmActionInfo - action to be taken for the notiifed data from VC
         * @return eAFM_Status. AFM_STATUS_SUCCESS if all ok AFM_STATUS_FAILED otherwise
         */
        eAFM_Status handleDependentAppVCAction(QJsonObject afmActionInfo);

        /**
         * @brief handlePrimayAppVCAction - Handles action to be taken on primary App
         * @param afmActionInfo - action to be taken for the notiifed data from VC
         * @param vcNotificationData - Data notified from voice controller
         * @return eAFM_Status. AFM_STATUS_SUCCESS if all ok AFM_STATUS_FAILED otherwise
         */
        eAFM_Status handlePrimayAppVCAction(QJsonObject afmActionInfo, QJsonObject vcNotificationData);

        /**
         * @brief notifyAppFocusChangeToVc - Notify the change in focus to VC server
         * @param appName - Name of the application for which the focus changed
         * @param focus - If app got focus or lost focus
         * @return None.
         */
        void notifyAppFocusChangeToVc(QString appName, int focus);
#endif

    /**
     * @brief m_initStatus - init status of App Framework Mgr
     */
    int m_initStatus;

    /**
     * @brief m_canonicalId - saves the canonical id, currently only used for debugging
     */
    QString m_canonicalId;

    /**
     * @brief m_intent- saves the requested intent details in the object
     */
    Intent m_intent;

    /**
     * @brief m_afmTaskMsgQ - Message Queue of App Framework Mgr Task
     */
    mqd_t m_afmTaskMsgQ;

    /**
     * @brief m_afmTaskInfo - Task Id of App Framework Mgr Task
     */
    pthread_t m_afmTaskInfo;

    /**
     * @brief keycontroller - object, set by the parent, used to raise the backkey
     */
    KeyController* m_keyController;

    /**
     * @brief m_afmConfigInfo - Contains Application Framework Manager Configuration Details.
     */
     AFMConfiguration m_afmConfigInfo;

    /**
     * @brief m_pApps - Contains Application Details managed by Application Framework Manager.
     */
    Application* m_pApps[AFM_APP_ID_MAX];

    /**
     * @brief m_pCurrentPrimaryApp - Current Primary Application.
     */
    Application* m_pCurrentPrimaryApp;

    /**
     * @brief m_pXAppHelperInstance - Instance of App Helper Interface
     */
    XAppHelperInterface *m_pXAppHelperInstance;

    /**
     * @brief m_pOsUtilInstance - Instance of OS Utils
     */
    AFMOsUtils *m_pOsUtilInstance;

    /**
     * @brief m_pKeyInterface - Instance of AFM Key Interface
     */
    AFMKeyInterface *m_pKeyInterface;

    /**
     * @brief m_pAFMDBusServer - Instance of AFM DBUS Server
     */
    AFMDBusServer *m_pAFMDBusServer;

#ifdef ENABLE_AVS
     /**
     * @brief m_pAFMVCDBusClient - Instance of AFM VC (voice controller) DBUS client
     */
    AFMVCDBusClient *m_pAFMVCDBusClient;
#endif

    /**
     * @brief AppResetInterface - Instance of AppResetInterface
     */
    AppResetInterface   *m_pAppResetInterface;

    /**
     * @brief m_pSettingsNSysStatusIntf - Instance of AFM Settings and System Status Interface
     */
    SettingsAndSystemStatusInterface *m_pSettingsNSysStatusIntf;

    /**
     * @brief m_pRPCClient - Instance of AFM RPC Client.
     */
    AFMRPCClient *m_pRPCClient;

    /**
     * @brief m_pDiagInterface - Instance of AFM Diagnostics Interface.
     */
    DiagnosticsInterface *m_pDiagInterface;

    /**
     * @brief m_appCount - Counter for Apps available
     */
    uint8_t m_appCount;

    /**
     * @brief m_lastKeySent - Id of last Key sent to Primary Application
     */
    uint32_t m_lastKeySent;

    /**
     * @brief m_exitSysStatusInfo - Info of System Status that caused exit of Primary Application
     */
    tAFM_SystemStatusInfo m_exitSysStatusInfo;

    /**
     * @brief m_VCExitEventInfo - Info of Voice controller event that caused exit of Primary Application
     */
    QString  m_VCExitEventInfo;

    /**
     * @brief m_isSettingsAcquired - Flag to indicate whether all the System Settings are acquired
     */
    bool m_isSettingsAcquired;

    /**
     * @brief m_sysSettingsInfoList - List of System Setting Info required by OTT Applications
     */
    QList<tAFM_SystemSettingInfo> m_sysSettingsInfoList;

    /**
     * @brief m_resetAppIdList - contains list of App Id for Reset request.
     */
    QList<eAFM_AppId> m_resetAppIdList;

    /**
     * @brief m_primaryAppExitReason - Exit Reason of Primary Application
     */
    eAFM_ExitReason m_primaryAppExitReason;

    /**
     * @brief m_appStateChangePendList - Pending App State change Request List
     */
    QList<tAFM_AppStateChangeInfo> m_appStateChangePendList;

    /**
     * @brief m_recentPrimaryLaunchAppId - Store recently launched Primary App
     */
     eAFM_AppId m_recentPrimaryLaunchAppId;

    /**
     * @brief m_bootOnSuspendDeferAppList - Contains List of Apps for which Boot On Suspend to be Deferred
     */
    QList<eAFM_AppId> m_bootOnSuspendDeferAppList;
};

}// namespace cmaf_appframeworkmgr
#endif // AFMVIEW_H
