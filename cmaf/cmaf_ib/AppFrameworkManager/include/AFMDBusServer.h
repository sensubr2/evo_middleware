/**
* Copyright (c) Synamedia Limited 2020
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

/**
*==================
* AFMDBusServer header
*==================
* @brief This Class defines for AFMDBus Server communication which provide services to Dial and also other for component.
*        Using Dbus commincation handling Launch/Exit/Suspend/AFM state and Pre-Integrated OTT Appstatus.
*/


#ifndef AFMDBUSSERVER_H
#define AFMDBUSSERVER_H

#include <QObject>
#include <QReadWriteLock>
#include "afm_adaptor.h"
#include "AFMConfiguration.h"
#include "AFMDefs.h"
#include "AFMOsUtils.h"
#include "PreIntOttAppln.h"

using namespace cmaf_appframeworkmgr;

/*
**************************************************************************
* List of Defines and Qstring const Variables
**************************************************************************
*/

#define AFM_OTTAPP_STATUS_NOT_FOUND     "NOT_FOUND"
#define AFM_OTTAPP_STATUS_RUNNING       "RUNNING"
#define AFM_OTTAPP_STATUS_STOPPED       "STOPPED"
#define AFM_OTTAPP_STATUS_HIDDEN        "HIDDEN"

#define AFM_STATE_STATUS_STOPPED        "STOPPED"
#define AFM_STATE_STATUS_STARTED        "STARTED"

const static QString AFM_DBUS_APPSERVICE_NAME = "/AfmOttAppServices";
const static QString AFM_DBUS_APPSERVICE_PATH = "cisco.afm";

#ifdef ENABLE_WPE_BASED_PRIMEVIDEO_DIAL_SUPPORT
/**
 * @brief AFM_WPE_BASED_PRIMEVIDEO_WEB_APP_NAME, defines App Name used for Amazon Prime Video Web App based on WPE Browser.
 */
#define AFM_WPE_BASED_PRIMEVIDEO_WEB_APP_NAME       "WpeAmazonInstantVideo"

/**
 * @brief AFM_WPE_BASED_WEB_APP_NAME_TAG, defines App Name Tag used for Amazon Prime Video Web App based on WPE Browser.
 */
#define AFM_WPE_BASED_WEB_APP_NAME_TAG              "app"
#endif /* ENABLE_WPE_BASED_PRIMEVIDEO_DIAL_SUPPORT */


#ifdef FEATURE_ANALYTICS_LOGGER
#define AFM_ANALYTICS_IVPA                          "ivpa"
#define AFM_ANALYTICS_APPID                         "appId"
#define AFM_ANALYTICS_APPNAME                       "appName"
#define AFM_ANALYTICS_APPTYPE                       "appType"
#define AFM_ANALYTICS_CATEGORY                      "APPS"
#define AFM_ANALYTICS_EVENT_LAUNCH                  "APP_LAUNCHED"
#define AFM_ANALYTICS_EVENT_EXIT                    "APP_EXIT"
#define AFM_ANALYTICS_CLASSIFICATION_ID             "classificationId"
#define AFM_ANALYTICS_SERVICE_ID                    "serviceId"
#define AFM_ANALYTICS_DEEPLINK_CONTENT_TITLE        "deeplinkContentTitle"
#define AFM_ANALYTICS_SWIMLANE_NAME                 "swimLaneName"
#define AFM_ANALYTICS_REQUEST_FAIL                  "REQUEST_FAIL"
#define AFM_ANALYTICS_HASH_TAG                      "#"
#define AFM_ANALYTICS_EQUAL_TAG                     "="
#define AFM_ANALYTICS_LAUNCH_SUCCESS                true
#define AFM_ANALYTICS_LAUNCH_FAILURE                false
#define AFM_ANALYTICS_LANGUAGE_TAG                  "#lang="
#define AFM_ANALYTICS_APPVERSION_TAG                "#appVersion="
#define AFM_ANALYTICS_LAUNCHPOINT_TAG               "#appLaunchPoint="
#define AFM_ANALYTICS_LAUNCH_SUCCESS_TAG            "#appLaunchStatus=SUCCESS"
#define AFM_ANALYTICS_LAUNCH_FAILED_TAG             "#appLaunchStatus=FAILED"
#define AFM_ANALYTICS_FAIL_REASON_TAG               "#appLaunchFailureReason="
#define AFM_ANALYTICS_SWIMLANE_ID_TAG               "#swimLaneId="
#define AFM_ANALYTICS_EXIT_REASON_TAG               "#appExitReason="
#define AFM_ANALYTICS_SWIMLANE                      "SWIMLANE"
#define AFM_ANALYTICS_SEARCH                        "SEARCH"
#define AFM_ANALYTICS_RESERVED                      "RESERVED"
#define AFM_ANALYTICS_USER_KILL                     "USER_KILL"
#define AFM_ANALYTICS_USER_NAV                      "USER_NAV"
#define AFM_ANALYTICS_DIAL_STOP                     "DIAL_STOP"
#define AFM_ANALYTICS_LOW_MEMORY                    "LOW_MEMORY"
#define AFM_ANALYTICS_LOW_POWER_STANDBY             "LOW_POWER_STANDBY"
#define AFM_ANALYTICS_SCREENSAVER                   "SCREENSAVER"
#define AFM_ANALYTICS_SHUTDOWN                      "SHUTDOWN"
#define AFM_ANALYTICS_CA_ERROR                      "CA_ERROR"
#define AFM_ANALYTICS_SOFTWARE_ERROR                "SOFTWARE_ERROR"
#define AFM_ANALYTICS_INTERNAL_ERROR                "INTERNAL_ERROR"
#define AFM_ANALYTICS_APP_CRASHED                   "APP_CRASHED"
#define AFM_ANALYTICS_UNKNOWN_EXIT                  "UNKNOWN_EXIT"
#define AFM_ANALYTICS_REMOTE_KEY_CODE               "remoteKeyCode"
#define AFM_ANALYTICS_APPTYPE_NATIVE                "NATIVE"
#define AFM_ANALYTICS_EXIT_STATUS_TAG               "appExitStatus"
#define AFM_ANALYTICS_SUCCESS                       "SUCCESS"
#define AFM_ANALYTICS_FAILED                        "FAILED"
#define AFM_ANALYTICS_DEEPLINK_URL                  "deeplinkURL"
#define AFM_ANALYTICS_DEEPLINK                      "DEEPLINK"
#define AFM_ANALYTICS_VOICE_ASSISTANCE_REQUEST      "VA_EXIT_REQUEST"

/* Logging Service DBus interface */
const static QString AFM_DBUS_LOGGINGSERVICE_NAME = "/AfmLoggingService";

/* LogLevel for Logging Service */
typedef enum
{
    AFM_ANALYTICS_WARNING,
    AFM_ANALYTICS_INFO,
    AFM_ANALYTICS_FATAL
} eAFM_AnalyticsLogLevel;
#endif /* FEATURE_ANALYTICS_LOGGER */

class AFMDBusServer : public QObject
{
    Q_OBJECT
private:
    static AFMDBusServer*           m_psDbusServerInstance;     // Singleton Instance of the AFMDBusServer Implemention
    static AFMOsUtils*              m_psOsUtilInstance;         // Instance of OS Utils
    bool                            m_isInitialized;            // Variable holding AFMDBusServer Initialization status
    QString                         m_afmState;                 // Variable holding AppFrameworkManager State;
    QList<PreIntOttApplnInfo>       m_ottAppInfoList;           // Variable holding OttAppInfoList
    QMap<QString, QString>          m_ottAppState;              // Variable holding OttAppState
    QReadWriteLock                  *m_ottAppStateLock;         // Mutex lock used for accessing m_ottAppState
    OTTAppServicesAdaptor           *m_ottAppServicesAdaptor;   // Instance of OTTAppServicesAdaptor
#ifdef FEATURE_ANALYTICS_LOGGER
    bool                            m_isIVPAInitialized;        // IVP is optional, having separate flag to indicate its init status
    LoggingServiceAdaptor           *m_loggingServiceAdaptor;   // Instance of LoggingServiceAdaptor
#endif /* FEATURE_ANALYTICS_LOGGER */

    explicit AFMDBusServer(QObject *parent=0);             // @brief AFMDBusServer is the constructor for AFMDBusServer
  /**
    * @brief  registerDBus - Register AFMDBus Server on DBus
    * @param None.
    * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
    */
    eAFM_Status registerDBus(void);

  /**
    * @brief  deRegisterDBus - UnRegister AFMDBus Server on DBus
    * @param None.
    * @return None.
    */
    void deRegisterDBus(void);

#ifdef FEATURE_ANALYTICS_LOGGER
  /**
    * @brief  registerIVPADBus - Register AFMDBus Server for IVPA on DBus
    * @param None.
    * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
    */
    eAFM_Status registerIVPADBus(void);

  /**
    * @brief  deRegisterIVPADBus - UnRegister AFMDBus Server for IVPA on DBus
    * @param None.
    * @return None.
    */
    void deRegisterIVPADBus(void);
#endif /* FEATURE_ANALYTICS_LOGGER */

public:
  /**
    * @brief  getInstance gets Singleton instance of AFMDBusServer
    * @param  None.
    * @return Returns AFMDBusServer object.
    *         Returns Instance if already exists or creates new instance.
    */
    static AFMDBusServer* getInstance();

  /**
    * @brief  getOsUtilInstanceance Gets instance of AFMOsUtils
    * @param  None.
    * @return Returns AFMOsUtils object.
    */
    static AFMOsUtils* getOsUtilInstance(void);

    /**
    * @brief init - Initializes Application Framework Manager DBus server communication for Pre-Integrated OTT Application.
    * @param QList ottAppsInfoList - Contains list of supported Pre-Integrated OTT Applications and suspend status.
    * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
    */
    eAFM_Status init(QList<PreIntOttApplnInfo> &ottAppsInfoList);

    /**
    * @brief init - Terminate the Application Framework Manager DBus server communication for Pre-Integrated OTT Application.
    * @param None.
    * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
    */
    eAFM_Status term(void);

    /**
    * @brief setAFMState() - Set the Current AFM State whether running or stopped.
    * @param  afmState - set the state to STARTED and STOPPED.
    * @return None.
    */
    inline void setAFMState (const QString &afmState){m_afmState = afmState; };

    /**
    * @brief notifyPreIntOttAppStatus() - Internal API which is called from AFM for current App with
    *                                     Name and Status which is emitted to DIAL Server.
    * @param 1  appName .- ottAppName (YouTube,Netflix and AmazonInstantVideo)
    * @param 2  appState .- ottAppState (RUNNING, STOPPED,HIDDEN and NOT_FOUND).
    * @param 3  appLaunchParam - OTT Application Launch Parameter.
    * @return None.
    */
    void notifyPreIntOttAppStatus(const QString &appName, eAFM_AppState appState, QString appLaunchParam);

  /**
    * @brief  destroyOsUtilInstanceance Destroys instance of AFMOsUtils
    * @param  None.
    * @return None
    */
    void destroyOsUtilInstance(void);

#ifdef FEATURE_ANALYTICS_LOGGER
/**
 * @brief  notifyAppIVPAInfo Notify Application Event info to IVPA.
 * @param1  eventType  - Application Event Type(LAUNCH/EXIT).
 * @param2  appIVPAObj - IVPA info of Application.
 * @param3  appexitReason - Exit Reason for Application.
 * @param4  launchStatus - AFM_ANALYTICS_LAUNCH_SUCCESS/AFM_ANALYTICS_LAUNCH_FAILURE.
 * @param5  appVersion - Application Version.
 * @param6  language - Application Language Code Value.
 * @return  retStatus - AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
 */
eAFM_Status notifyAppIVPAInfo(const QString &eventType,
                              const QJsonObject &appIVPAObj,
                              const QString &appExitReason,
                              bool launchStatus,
                              const QString &appVersion,
                              const QString &language);
#endif /* FEATURE_ANALYTICS_LOGGER */

    /**
    * @brief  ~AFMDBusServer is the destructor for AFMDBusServer
    */
    ~AFMDBusServer ();

#ifdef ENABLE_WPE_BASED_PRIMEVIDEO_DIAL_SUPPORT
private:
    /**
     * @brief parseWPEAppName Parses WPE based Web App Name from Launch Parameter.
     * @param launchParam - Launch Parameter for WPE based Web Apps.
     * @param webAppName - Ouptut Parameter Containing App Name of WPE based Web App on Success.
     *                   - Empty String on Failure.
     * @return retStatus - AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
     */
    eAFM_Status parseWPEAppName(QString launchParam, QString &webAppName);
#endif /* ENABLE_WPE_BASED_PRIMEVIDEO_DIAL_SUPPORT */


public Q_SLOTS: // METHODS
    /**
    * @brief reqPreIntOttAppListInfo() - In Bootup ReqRegister call is trigger from Dial Application for all supported apps via DBUS
    * @param  None.
    * @return None.
    */
    void reqPreIntOttAppListInfo();

    /**
    * @brief startPreIntOttApplication() - Dial application trigger the start application with
    *                                      OTT AppName and AppData(as Lanuch Parm) via AFMDBusServer.
    * @param 1  ottAppName .- ottAppName (YouTube,Netflix and AmazonInstantVideo) to launch
    * @param 2  ottAppData .- Contain launch app data like launch param etc
    * @param 3  launchParamUpdate .- If true - it will send update launch param to application
    *                                                      false - it is fresh start for dial requested app
    * @return None.
    */
    void startPreIntOttApplication(const QString &ottAppName, const QString &ottAppData, bool launchParamUpdate);

    /**
    * @brief stopPreIntOttApplication() - Dial application trigger the stop for current
    *                                     active OTT application via AFMDBusServer.
    * @param 1  ottAppName .- ottAppName (YouTube,Netflix and AmazonInstantVideo) to stop
    * @return None.
    */
    void stopPreIntOttApplication(const QString &ottAppName);

    /**
    * @brief hidePreIntOttApplication() - Dial application trigger the hide for current
    *                                     active OTT application via AFMDBusServer
    * @param 1  ottAppName .- ottAppName (YouTube,Netflix and AmazonInstantVideo) to hide
    * @return None.
    */
    void hidePreIntOttApplication(const QString &ottAppName);

    /**
    * @brief getAFMState() - When the AFM is Started or Stopped it will set via setAFMState and get the current state via getAFMState API.
    * @param  None.
    * @return Returns QString (State is STARTED or STOPPED).
    */
    QString getAFMState();

#ifdef FEATURE_ANALYTICS_LOGGER
    /**
    * @brief isLoggingServiceStarted() - Notifies to the AFM whether Logging Service is started & stopped.
    * @param 1 bool (serviceStatus is true(STARTED) or false(STOPPED)).
    * @return None.
    */
    void isLoggingServiceStarted(bool serviceStatus);
#endif /* FEATURE_ANALYTICS_LOGGER */

Q_SIGNALS: // SIGNALS
    /**
    * @brief preIntOttAppStatusChanged() -Returns current OttAPP AppName with status and emmitted to DIAL Server.
    * @param 1  ottAppName .- OttAppName (YouTube,Netflix and AmazonInstantVideo).
    * @param 2  ottAppState .- ottAppState (RUNNING, STOPPED, HIDDEN & NOT_FOUND).
    * @return None.
    */
    void preIntOttAppStatusChanged(const QString &ottAppName, const QString &ottAppState);

    /**
    * @brief notifyPreIntOttAppList() -Dial Application will request the register Ott Apps and result of that request will emit via this api in the form of Json Data format.
    * @param 1  ottAppInfoList .- OttAppName (YouTube,Netflix and AmazonInstantVideo)
    * @return None.
    */
    void notifyPreIntOttAppList(const QString &ottAppInfoList);

#ifdef FEATURE_ANALYTICS_LOGGER
    /**
    * @brief notifyAFMLoggingEvent() - Notifying AFM APP launch/exit events to Logging service to report to IVPA.
    * @param 1 category - Category of the Event (e.g. APPS)
    * @param 2 event - event type (AppLaunch/AppExit)
    * @param 3 level - Log Level (INFO/)
    * @param 4 msg - App data for Logging
    * @return None.
    */
    void notifyAFMLoggingEvent(const QString& category,
                               const QString& event,
                               const int& level,
                               const QString& msg);
#endif /* FEATURE_ANALYTICS_LOGGER */
};

#endif // AFMDBUSSERVER_H
