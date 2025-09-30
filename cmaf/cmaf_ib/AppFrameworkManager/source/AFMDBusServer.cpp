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

/**
 *==============
 * AFMDBusServer.cpp
 *==============
 * @brief This File contains Application Framework Manager DBus communication which provide services to Dial and other component
 *        Using DBus commincation handling Launch/Exit/Suspend/AFM state and Pre-Integrated OTT Appstatus.
 */
#include "AFMDBusServer.h"
#include "cmaflogger.h"
#include "AFMUtils.h"
#ifdef FEATURE_ANALYTICS_LOGGER
#include "LaunchParameter.h"
#endif /* FEATURE_ANALYTICS_LOGGER */
#include "xAppHelperInterface.h"

using namespace cmaf_appframeworkmgr;

/*
 **************************************************************************
 * List of Global Variables
 **************************************************************************
 */
AFMDBusServer* AFMDBusServer::m_psDbusServerInstance        = NULL;
AFMOsUtils* AFMDBusServer::m_psOsUtilInstance               = NULL;

/*
 **************************************************************************
 * Function Definitions
 **************************************************************************
 */

/**
 * @brief  AFMDBusServer is the constructor for AFMDBusServer
 * @param QObject *parent object of Parent classes
 * @return None.
 */
AFMDBusServer::AFMDBusServer(QObject *parent) : QObject(parent)
{
    qInfo() << "AFMDBusServer :: AFMDBusServer constructor ";
    m_isInitialized         = false;
    m_afmState              = AFM_STATE_STATUS_STOPPED;
    m_ottAppInfoList        = QList<PreIntOttApplnInfo>();
    m_ottAppState           = QMap<QString, QString>();
    m_ottAppStateLock       = NULL;
    m_ottAppServicesAdaptor = NULL;
#ifdef FEATURE_ANALYTICS_LOGGER
    m_isIVPAInitialized     = false;
    m_loggingServiceAdaptor = NULL;
#endif /* FEATURE_ANALYTICS_LOGGER */
}

/**
 * @brief  registerDBus - Register AFMDBus Server on DBus
 * @param None.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMDBusServer::registerDBus()
{
    eAFM_Status     retStatus   = AFM_STATUS_FAILED;

    m_ottAppServicesAdaptor = new OTTAppServicesAdaptor(this);

    // Object path is in the form of "cisco.afm"
    QString dbusObjectPath(AFM_DBUS_APPSERVICE_PATH);
    QString dbusObjectName(AFM_DBUS_APPSERVICE_NAME);

    qDebug() << "AFMDBusServer::registerDbus: DBUS object path: " << dbusObjectPath
             << "DBUS object Name:" << dbusObjectName;

    // register Dbus service name and path
    QDBusConnection dbus = QDBusConnection::sessionBus();
    if(true == dbus.registerObject(dbusObjectName, this))
    {
        if(false == dbus.registerService(dbusObjectPath))
        {
            qCritical() << "ERR: AFMDbusDBUS registerService failed";
            QDBusConnection::sessionBus().unregisterObject(dbusObjectPath);
        }
        else
        {
            retStatus   = AFM_STATUS_SUCCESS;
        }
    }
    else
    {
        qCritical() << "DBUS Connection Object creation failed";
    }
    qDebug() << "ERR: AFMDBusServer::registerAFMDbus()" << dbus.lastError();
    qDebug() << dbus.name() << "registering dbus";
    if(retStatus != AFM_STATUS_SUCCESS)
    {
        if (m_ottAppServicesAdaptor)
        {
            delete (m_ottAppServicesAdaptor);
        }
        qWarning() << "registering dbus got failed";
    }

    return retStatus;
}

/**
 * @brief  deRegisterDBus - UnRegister AFMDBus Server on DBus
 * @param None.
 * @return None.
 */
void AFMDBusServer::deRegisterDBus()
{
    // Object path is in the form of "cisco.afm"
    QString dbusObjectPath(AFM_DBUS_APPSERVICE_PATH);
    QString dbusObjectName(AFM_DBUS_APPSERVICE_NAME);
    qDebug() << "AFMDBusServer::deRegisterDBus: DBUS object path: " << dbusObjectPath
             << "DBUS object Name:" << dbusObjectName;

    // unregister Dbus service name and path
    QDBusConnection::sessionBus().unregisterService(dbusObjectName);
    QDBusConnection::sessionBus().unregisterObject(dbusObjectPath);

    if (m_ottAppServicesAdaptor)
    {
        delete (m_ottAppServicesAdaptor);
    }

}

#ifdef FEATURE_ANALYTICS_LOGGER
/**
 * @brief  registerIVPADBus - Register AFMDBus Server for IVPA on DBus
 * @param None.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMDBusServer::registerIVPADBus()
{
    eAFM_Status retStatus   = AFM_STATUS_FAILED;
    m_loggingServiceAdaptor = new LoggingServiceAdaptor(this);

    // DBus Object for IVPA Logging
    QString dbusObjectLoggerPath(AFM_DBUS_APPSERVICE_PATH);
    QString dbusObjectLoggerName(AFM_DBUS_LOGGINGSERVICE_NAME);

    qDebug() << "AFMDBusServer::registerIVPADbus: DBUS object path: " << dbusObjectLoggerPath
             << "DBUS object Name:" << dbusObjectLoggerName;

    // register Dbus service name and path
    QDBusConnection loggerDbus = QDBusConnection::sessionBus();
    if(true == loggerDbus.registerObject(dbusObjectLoggerName, this))
    {
        if(false == loggerDbus.registerService(dbusObjectLoggerPath))
        {
            qCritical() << "ERR: AFMDbusIVPADBUS registerService failed";
            QDBusConnection::sessionBus().unregisterObject(dbusObjectLoggerPath);
        }
        else
        {
            retStatus   = AFM_STATUS_SUCCESS;
        }
    }
    else
    {
        qCritical() << "Logger DBUS Connection Object creation failed";
    }
    qDebug() << "ERR: AFMDBusServer::registerIVPADbus(): loggingService" << loggerDbus.lastError();
    qDebug() << loggerDbus.name() << "registering loggerDbus";
    if(retStatus != AFM_STATUS_SUCCESS)
    {
        if (m_loggingServiceAdaptor)
        {
            delete (m_loggingServiceAdaptor);
            m_loggingServiceAdaptor = NULL;
        }
        qWarning() << "registering dbus got failed";
    }

    return retStatus;
}

/**
 * @brief  deRegisterIVPADBus - UnRegister AFMDBus Server for IVPA on DBus
 * @param None.
 * @return None.
 */
void AFMDBusServer::deRegisterIVPADBus()
{
    // Object path is in the form of "cisco.afm"
    QString dbusObjectLoggerPath(AFM_DBUS_APPSERVICE_PATH);
    QString dbusObjectLoggerName(AFM_DBUS_LOGGINGSERVICE_NAME);
    qDebug() << "AFMDBusServer::deRegisterIVPADBus: DBUS object path: " << dbusObjectLoggerPath
             << "Logger DBUS object Name:" << dbusObjectLoggerName;

    // unregister Dbus service name and path
    QDBusConnection::sessionBus().unregisterService(dbusObjectLoggerName);
    QDBusConnection::sessionBus().unregisterObject(dbusObjectLoggerPath);

    if (m_loggingServiceAdaptor)
    {
        delete (m_loggingServiceAdaptor);
    }

}
#endif /* FEATURE_ANALYTICS_LOGGER */

/**
 * @brief init - Initializes Application Framework Manager DBus server communication for Pre-Integrated OTT Application.
 * @param QList ottAppsInfoList - Contains list of supported Pre-Integrated OTT Applications and suspend status.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMDBusServer::init(QList<PreIntOttApplnInfo> &ottAppsInfoList)
{
    eAFM_Status             retStatus   = AFM_STATUS_FAILED;

    qDebug() << "AFMDBusServer::init()" << m_isInitialized;
    do
    {
        if(m_isInitialized)
        {
            qWarning() << " AFMDBusServer::init() is already initialized";
            retStatus = AFM_STATUS_SUCCESS;
            break;
        }
        if(true == ottAppsInfoList.isEmpty())
        {
            qWarning() << "ERR: AFMDBusServer::init() ottAppsInfoList is empty";
            break;
        }
        m_psOsUtilInstance = getOsUtilInstance();
        /* m_psOsUtilInstance is not NULL */
        if (NULL == m_psOsUtilInstance)
        {
            qDebug() << "ERR: AFMDBusServer::init() Failed to Create AFMOsUtils Instance";
            break;
        }
        m_ottAppStateLock = new QReadWriteLock();
        if (NULL == m_ottAppStateLock)
        {
            qDebug() << "ERR:  AFMDBusServer::init() QReadWriteLock() failed";
            break;
        }

        m_ottAppStateLock->lockForWrite();
        qDebug() << "m_ottAppStateLock : Write Lock acquired";
        for (QList<PreIntOttApplnInfo>::iterator it = ottAppsInfoList.begin(); it != ottAppsInfoList.end(); ++it)
        {
            qInfo() << "Initializing m_ottAppState for " << it->m_name;
            m_ottAppState[it->m_name] = AFM_OTTAPP_STATUS_STOPPED;
        }
        m_ottAppStateLock->unlock();
        qDebug() << "m_ottAppStateLock : Write Lock released";

        retStatus = registerDBus();
        if (AFM_STATUS_SUCCESS == retStatus)
        {
            qDebug() << "AFMDBusServer::init() successfully registered DBUS";
            m_ottAppInfoList = ottAppsInfoList;
            m_isInitialized = true;
        }
    }while(false);
#ifdef FEATURE_ANALYTICS_LOGGER
    if (!m_isIVPAInitialized)
    {
        eAFM_Status status = registerIVPADBus();
        if (AFM_STATUS_SUCCESS == status)
        {
            qDebug() << "AFMDBusServer::init() successfully registered IVPA DBUS";
            m_isIVPAInitialized = true;
        }
    }
#endif /* FEATURE_ANALYTICS_LOGGER */
    return retStatus;
}

/**
 * @brief  getInstance gets Singleton instance of AFMDBusServer
 * @param  None.
 * @return Returns AFMDBusServer object.
 *         Returns Instance if already exists or creates new instance.
 */
AFMDBusServer* AFMDBusServer::getInstance(void)
{
    qInfo() << "AFMDBusServer::getInstance() without Param none ";

    if (NULL == m_psDbusServerInstance)
    {
        qDebug() << "Creating new Instance of AFMDBusServer ";
        m_psDbusServerInstance = new AFMDBusServer();

        if (NULL == m_psDbusServerInstance)
        {
            qWarning() << "Failed to Create AFMDBusServer Instance";
        }
    }

    qDebug() << "Return Instance of AFMDBusServer ";
    return(m_psDbusServerInstance);
}

/**
 * @brief  getOsUtilInstanceance Gets instance of AFMOsUtils
 * @param  None.
 * @return Returns AFMOsUtils object.
 */
AFMOsUtils* AFMDBusServer::getOsUtilInstance(void)
{
    qInfo() << "AFMDBusServer::getOsUtilInstance()Get Instance of AFMOsUtils ";

    if (m_psOsUtilInstance == NULL)
    {
        qDebug() << "Create a new Instance of AFMOsUtils ";
        m_psOsUtilInstance = new AFMOsUtils();

        if (NULL == m_psOsUtilInstance)
        {
            qWarning() << "Failed to Create AFMOsUtils Instance";
        }
    }

    qDebug() << "Return Instance of AFMOsUtils ";
    return(m_psOsUtilInstance);
}

/**
 * @brief reqPreIntOttAppListInfo() - In Bootup ReqRegister call is trigger from Dial Application
 *                                    for all supported apps via DBUS
 * @param  None.
 * @return None.
 */
void AFMDBusServer::reqPreIntOttAppListInfo()
{
    QJsonObject             appListObj;
    QJsonArray              appListArray;
    QJsonArray::iterator    iterator = appListArray.begin();
    PreIntOttApplnInfo      ottAppInfo = PreIntOttApplnInfo();

    qDebug() << "REQUEST AFMDBusServer :: reqPreIntOttAppListInfo : " << m_isInitialized;
    do
    {
        if(!m_isInitialized)
        {
            qWarning() << "ERR :reqPreIntOttAppListInfo() is not initailized ";
            break;
        }
        if ((true == m_ottAppInfoList.isEmpty()) || (AFM_APP_ID_MAX < m_ottAppInfoList.size()))
        {
            qWarning() << "ERR : AFMDBusServer :: reqPreIntOttAppListInfo() AppInfo List is empty or No of apps exceeded";
            break;
        }
        for (int ottAppIdx = 0; ottAppIdx < m_ottAppInfoList.size(); ottAppIdx++)
        {
            ottAppInfo = m_ottAppInfoList[ottAppIdx];
            /* Even if ottAppName is empty then we will report the error log and move to next item
             * to get the complete list for Dial Server
             */
            if (false == ottAppInfo.m_name.isEmpty())
            {
                QJsonObject appObj;
                QString appName = ottAppInfo.m_name;

                /*Create Object and insert*/
#ifdef ENABLE_WPE_BASED_PRIMEVIDEO_DIAL_SUPPORT
                /* To Support DIAL for Prime Video Web App, If its WPE Browser Report as Prime Video */
                if (0 == QString::compare(ottAppInfo.m_name, XAPP_NAME_METRO, Qt::CaseSensitive))
                {
                    appName = AFM_WPE_BASED_PRIMEVIDEO_WEB_APP_NAME;
                }
#endif /* ENABLE_WPE_BASED_PRIMEVIDEO_DIAL_SUPPORT */

                appObj.insert("appName", appName);
                appObj.insert("appSuspend", (ottAppInfo.m_suspendSupport));
                /* Dial Server can restart when the app is running, due to network change.
                 * Dial Server needs the current status of application. So, it is included
                 * as part of application registration.
                 */
                qDebug() << "AFMDBus: ottAppInfo.m_suspendSupport = " << ottAppInfo.m_suspendSupport;
                if (m_ottAppStateLock)
                {
                    m_ottAppStateLock->lockForRead();
                    qDebug() << "m_ottAppStateLock : Read Lock acquired";
                    appObj.insert("appStatus", m_ottAppState[ottAppInfo.m_name]);
                    m_ottAppStateLock->unlock();
                    qDebug() << "m_ottAppStateLock : Read Lock released";
                }
                iterator = appListArray.insert(iterator, appObj);
            }
            else
            {
                qWarning() << "ERR : AFMDBusServer :: OttAppName is empty"<< ottAppInfo.m_name;
            }
        }
        appListArray.end();
        appListObj.insert("appList", QJsonValue(appListArray));
        QJsonDocument appListDoc(appListObj);
        QString strJson(appListDoc.toJson(QJsonDocument::Compact));

        /* emit list of appname and suspend flag in the form of Json Data to Dial server -
         * via notifyPreIntOttAppList()
         */
        emit notifyPreIntOttAppList(strJson);
    }while(0);
}

/**
 * @brief startPreIntOttApplication() - Dial application trigger the start application with
 *                                      OTT AppName and AppData(as Lanuch Parm) via AFMDBusServer.
 * @param 1  ottAppName .- ottAppName (YouTube,Netflix and AmazonInstantVideo) to launch
 * @param 2  ottAppData .- Contain launch app data like launch param etc
 * @param 3  launchParamUpdate .- If true - it will send update launch param to application
 *                                                      false - it is fresh start for dial requested app
 * @return None.
 */
void AFMDBusServer::startPreIntOttApplication(const QString &ottAppName, const QString &ottAppData, bool launchParamUpdate)
{
    eAFM_Status             status          = AFM_STATUS_FAILED;
    eAFM_AppId              ottAppId        = AFM_APP_ID_INVALID;
    int                     lParamLen       = 0;
    mqd_t                   msgQueue        = -1;
    QString                 launchParam     = ottAppData;
    QString                 appName         = ottAppName;
    tAFM_EventInfo          appEvtInfo;

    qInfo() << "AFMDBusServer::startPreIntOttApplication AppName :" << ottAppName
            << " launchParamUpdate :"<< launchParamUpdate << "AppData :"<< ottAppData;


    qPerformanceDebug("AppName:%s ottAppData:%s launchParamUpdate:%d ",
           ottAppName.toUtf8().constData(),ottAppData.toUtf8().constData(),launchParamUpdate);

    do
    {
        if(!m_isInitialized)
        {
            qWarning() << "ERR :startPreIntOttApplication() is not initailized ";
            break;
        }
        /* only for update launch param we do ottAppData empty check.
                * For future based on requirement need to do empty check for ottAppData */
        if ( (true == ottAppData.isEmpty()) && ( true == launchParamUpdate ) )
        {
            qWarning() << "ERR : AFMDBusServer::startPreIntOttApplication() AppName is empty";
            break;
        }
        if (true == ottAppName.isEmpty())
        {
            qWarning() << "ERR : AFMDBusServer::startPreIntOttApplication() AppName is empty";
            break;
        }

#ifdef ENABLE_WPE_BASED_PRIMEVIDEO_DIAL_SUPPORT
        /* To Support DIAL for Prime Video Web App, If its Prime Video Web App Request as WPE Browser */
        if (0 == QString::compare(ottAppName, AFM_WPE_BASED_PRIMEVIDEO_WEB_APP_NAME, Qt::CaseSensitive))
        {
            appName = XAPP_NAME_METRO;
        }
#endif /* ENABLE_WPE_BASED_PRIMEVIDEO_DIAL_SUPPORT */

        ottAppId    = (eAFM_AppId)getMatchingAppId(appName);
        if(ottAppId == AFM_APP_ID_INVALID)
        {
            qWarning() << "ERR : AFMDBusServer::ottAppId is INVALID";
            break;
        }

        /* Check if it is a Valid Pre-Integrated OTT Application Id */
        bool ottAppIdValidFlag = isValidAppId(AFM_APP_TYPE_PREINT_OTT_APP, ottAppId);
        if(false == ottAppIdValidFlag)
        {
            qWarning() << "ERR : AFMDBusServer::ottAppId is INVALID";
            break;
        }
        lParamLen   = launchParam.length() + 1; //Adding 1 for Null Character

        /* TODO - Right Now Launch Param Update for Amazon Web App via Browser is not required.
                  If Required in Future, we need to check the Internal State & decide internally
                  if its a launch Param Update usecase for WPE Browser. This is because DIAL doesn't
                  know the state of WPE Browser */

        /* Sending updated launch param to AFM Task. Right now only DIAL has an use-case to send
           launch parameter update. In future, if the launch param update is needed by other clients,
           then we have to add more types */
        if (true == launchParamUpdate)
        {
            if (lParamLen > AFM_MAX_SEND_APP_PAYLOAD_SIZE)
            {
                qWarning() << "ERR: Length of Updated payload size exceeds the allowed limit:"
                   << AFM_MAX_SEND_APP_PAYLOAD_SIZE;
                break;
            }
            appEvtInfo.m_eventId = AFM_EVENT_SEND_APP_PAYLOAD;
            /* Copy String as per the length of the updated Launch Parameter */
            strncpy(appEvtInfo.m_eventPayload.m_appPayloadEventData.m_appPayload,
            launchParam.toUtf8(), lParamLen);
            appEvtInfo.m_eventPayload.m_appPayloadEventData.m_appPayload[lParamLen - 1] = '\0';
            appEvtInfo.m_eventPayload.m_appPayloadEventData.m_appId = ottAppId;
            appEvtInfo.m_eventPayload.m_appPayloadEventData.m_appPayloadType = AFM_APP_PAYLOAD_TYPE_DIAL_LAUNCH_PARAM_UPDATE;
        }
        else         //Fresh start for new App requested by Dial.
        {
            if (lParamLen > AFM_MAX_APP_LAUNCH_PARAM_SIZE)
            {
                qWarning() << "ERR: Length of Launch Param exceeds allowed limit:"
                           << AFM_MAX_APP_LAUNCH_PARAM_SIZE;
                break;
            }
            appEvtInfo.m_eventId = AFM_EVENT_START_APP;
            /* Copy String as per the length of the Launch Parameter */
            strncpy(appEvtInfo.m_eventPayload.m_appStartEventData.m_launchParam,
            launchParam.toUtf8(), lParamLen);
            appEvtInfo.m_eventPayload.m_appStartEventData.m_launchParam[lParamLen - 1]   = '\0';
            appEvtInfo.m_eventPayload.m_appStartEventData.m_appId = ottAppId;
            appEvtInfo.m_eventPayload.m_appStartEventData.m_requestType = AFM_REQUEST_TYPE_DBUS;
        }
        msgQueue = m_psOsUtilInstance->msgQueueOpen(AFM_TASK_MSQ_INDEX);
        if (-1 != msgQueue)
        {
            /* Send Request to launch OTT App */
            status = m_psOsUtilInstance->msgQueueSend(msgQueue,
                                                        &appEvtInfo,
                                                        sizeof(appEvtInfo),
                                                        AFM_MSGQ_PRIO_HIGH);
            if (AFM_STATUS_SUCCESS != status)
            {
                qWarning() << "Unable to send msg to queue";
            }
            /* AFMDBusServer Dial start application close the msg queue */
            status = m_psOsUtilInstance->msgQueueClose(&msgQueue);
            if (AFM_STATUS_SUCCESS != status)
            {
                qDebug() << "ERR: msgQueueClose failed";
            }
            qInfo() << "Successfully requested to START OTT App";
        }
    } while(0);
}

/**
 * @brief stopPreIntOttApplication() - Dial application trigger the stop for current
 *                                     active OTT application via AFMDBusServer.
 * @param 1  ottAppName .- ottAppName (YouTube,Netflix and AmazonInstantVideo) to stop
 * @return None.
 */
void AFMDBusServer::stopPreIntOttApplication(const QString &ottAppName)
{
    eAFM_Status     status          = AFM_STATUS_FAILED;
    eAFM_AppId      ottAppId        = AFM_APP_ID_INVALID;
    mqd_t           msgQueue        = -1;
    QString         appName         = ottAppName;
    tAFM_EventInfo  exitAppEvtInfo;

    qInfo() << "AFMDBusServer::stopPreIntOttApplication APPNAME : " << ottAppName;
    qPerformanceDebug("AppName:%s",ottAppName.toUtf8().constData());

    do
    {
        if(!m_isInitialized)
        {
            qWarning() << "ERR :startPreIntOttApplication() is not initailized ";
            break;
        }
        if (true == ottAppName.isEmpty())
        {
            qWarning() << "ERR : AFMDBusServer::stopPreIntOttApplication() AppName is empty";
            break;
        }

#ifdef ENABLE_WPE_BASED_PRIMEVIDEO_DIAL_SUPPORT
        /* To Support DIAL for Prime Video Web App, If its Prime Video Web App Request as WPE Browser */
        if (0 == QString::compare(ottAppName, AFM_WPE_BASED_PRIMEVIDEO_WEB_APP_NAME, Qt::CaseSensitive))
        {
            appName = XAPP_NAME_METRO;
        }
#endif /* ENABLE_WPE_BASED_PRIMEVIDEO_DIAL_SUPPORT */

        ottAppId    = (eAFM_AppId)getMatchingAppId(appName);
        if(ottAppId == AFM_APP_ID_INVALID)
        {
            qWarning() << "ERR : AFMDBusServer::stopPreIntOttApplication() ottAppId is INVALID";
            break;
        }

        /* Check if it is a Valid Pre-Integrated OTT Application Id */
        bool ottAppIdValidFlag = isValidAppId(AFM_APP_TYPE_PREINT_OTT_APP, ottAppId);
        if(false == ottAppIdValidFlag)
        {
            qWarning() << "ERR : AFMDBusServer::stopPreIntOttApplication() ottAppId is INVALID";
            break;
        }

        exitAppEvtInfo.m_eventId                                       = AFM_EVENT_STOP_APP;
        exitAppEvtInfo.m_eventPayload.m_appStopEventData.m_appId       = ottAppId;
        exitAppEvtInfo.m_eventPayload.m_appStopEventData.m_appStateReq = AFM_APP_STATE_NOT_RUNNING;
        exitAppEvtInfo.m_eventPayload.m_appStopEventData.m_exitReason  = AFM_APP_EXIT_REASON_DIAL_STOP;
        exitAppEvtInfo.m_eventPayload.m_appStopEventData.m_requestType = AFM_REQUEST_TYPE_DBUS;

        msgQueue    = m_psOsUtilInstance->msgQueueOpen(AFM_TASK_MSQ_INDEX);
        if (-1 != msgQueue)
        {
            status = m_psOsUtilInstance->msgQueueSend(msgQueue,
                                                       &exitAppEvtInfo,
                                                       sizeof(exitAppEvtInfo),
                                                       AFM_MSGQ_PRIO_HIGH);
            if (AFM_STATUS_SUCCESS != status)
            {
                qWarning() << "Unable to send msg to queue";
                /* Update response status as Failed & error code as Launch App Failed */
            }
            /* AFMDBusServer Dial stop application close the msg queue */
            status = m_psOsUtilInstance->msgQueueClose(&msgQueue);
            if (AFM_STATUS_SUCCESS != status)
            {
                qDebug() << "msgQueueClose failed";
            }
        }
        qInfo() << "Successfully requested to STOP OTT App";
    } while(0);
}

/**
 * @brief hidePreIntOttApplication() - Dial application trigger the hide for current
 *                                     active OTT application via AFMDBusServer
 * @param 1  ottAppName .- ottAppName (YouTube,Netflix and AmazonInstantVideo) to hide
 * @return None.
 */
 /*ToDo due to functionality is not idetified in dial side so not tested only Compilation is got succeeded */
void AFMDBusServer::hidePreIntOttApplication(const QString &ottAppName)
{
    eAFM_Status     status          = AFM_STATUS_FAILED;
    eAFM_AppId      ottAppId        = AFM_APP_ID_INVALID;
    mqd_t           msgQueue        = -1;
    QString         appName         = ottAppName;
    tAFM_EventInfo  hideAppEvtInfo;

    qInfo() << "AFMDBusServer::hidePreIntOttApplication APPNAME : " << ottAppName;

    qPerformanceDebug("AppName:%s",ottAppName.toUtf8().constData());

    do
    {
        if(!m_isInitialized)
        {
            qWarning() << "ERR: startPreIntOttApplication() is not initailized ";
            break;
}
        if (true == ottAppName.isEmpty())
        {
            qWarning() << "ERR: AFMDBusServer::reqPreIntOttApplistInfo() AppInfo List is empty or No of apps exceeded";
            break;
        }

#ifdef ENABLE_WPE_BASED_PRIMEVIDEO_DIAL_SUPPORT
        /* To Support DIAL for Prime Video Web App, If its Prime Video Web App Request as WPE Browser */
        /* Right Now, Hide usecase for Amazon Web App is not Required.*/
        if (0 == QString::compare(ottAppName, AFM_WPE_BASED_PRIMEVIDEO_WEB_APP_NAME, Qt::CaseSensitive))
        {
            appName = XAPP_NAME_METRO;
        }
#endif /* ENABLE_WPE_BASED_PRIMEVIDEO_DIAL_SUPPORT */

        ottAppId    = (eAFM_AppId)getMatchingAppId(appName);
        if(ottAppId == AFM_APP_ID_INVALID)
        {
            qWarning() << "ERR : AFMDBusServer::hidePreIntOttApplication() ottAppId is INVALID";

            break;
        }

        /* Check if it is a Valid Pre-Integrated OTT Application Id */
        bool ottAppIdValidFlag = isValidAppId(AFM_APP_TYPE_PREINT_OTT_APP, ottAppId);
        if(false == ottAppIdValidFlag)
        {
            qWarning() << "ERR : AFMDBusServer::hidePreIntOttApplication() ottAppId is INVALID";
            break;
        }

        hideAppEvtInfo.m_eventId                                       = AFM_EVENT_STOP_APP;
        hideAppEvtInfo.m_eventPayload.m_appStopEventData.m_appId       = ottAppId;
        hideAppEvtInfo.m_eventPayload.m_appStopEventData.m_appStateReq = AFM_APP_STATE_SUSPENDED;
        hideAppEvtInfo.m_eventPayload.m_appStopEventData.m_exitReason  = AFM_APP_EXIT_REASON_DIAL_STOP;
        hideAppEvtInfo.m_eventPayload.m_appStopEventData.m_requestType = AFM_REQUEST_TYPE_DBUS;

        msgQueue    = m_psOsUtilInstance->msgQueueOpen(AFM_TASK_MSQ_INDEX);
        if (-1 != msgQueue)
        {
            status = m_psOsUtilInstance->msgQueueSend(msgQueue,
                                                       &hideAppEvtInfo,
                                                       sizeof(hideAppEvtInfo),
                                                       AFM_MSGQ_PRIO_HIGH);
            if (AFM_STATUS_SUCCESS != status)
            {
                qWarning() << "Unable to send msg to queue";
                /* Update response status as Failed & error code as Launch App Failed */
            }
            /* AFMDBusServer Dial stop application close the msg queue */
            status = m_psOsUtilInstance->msgQueueClose(&msgQueue);
            if (AFM_STATUS_SUCCESS != status)
            {
                qDebug() << "msgQueueClose failed";
            }
        }
        qInfo() << "Successfully requested to HIDE OTT App";
    } while(0);
}


/**
 * @brief notifyPreIntOttAppStatus() - Internal API which is called from AFM for current App with
 *                                     Name and Status which is emitted to DIAL client.
 * @param 1  appName .- ottAppName (YouTube,Netflix and AmazonInstantVideo)
 * @param 2  appState .- ottAppState (RUNNING, STOPPED,HIDDEN and NOT_FOUND).
 * @param 3  appLaunchParam - OTT Application Launch Parameter.
 * @return None.
 */
void AFMDBusServer::notifyPreIntOttAppStatus(const QString &appName, eAFM_AppState appState, QString appLaunchParam)
{
    QString appStatus = QString(AFM_OTTAPP_STATUS_NOT_FOUND);

    qInfo() << "AFMDBusServer::NotifyAppStatus APPNAME: " << appName << " AppState : " << appState;

    if(m_isInitialized)
    {
        switch (appState)
        {
            case AFM_APP_STATE_RUNNING:
                appStatus = AFM_OTTAPP_STATUS_RUNNING;
                break;

            case AFM_APP_STATE_NOT_RUNNING:
                appStatus = AFM_OTTAPP_STATUS_STOPPED;
                break;

            case AFM_APP_STATE_SUSPENDED:
                appStatus = AFM_OTTAPP_STATUS_HIDDEN;
                break;

            /* For all other States, As of now Notification is not required */
            case AFM_APP_STATE_LAUNCH_IN_PROGRESS:
            case AFM_APP_STATE_SUSPEND_IN_PROGESS:
            case AFM_APP_STATE_KILL_IN_PROGRESS:
            default:
            {
                appStatus = AFM_OTTAPP_STATUS_NOT_FOUND;
                qInfo() << "WARN: AFMDBusServer::NotifyAppStatus App Name : " << appName
                        << " .Ignore OTT App Status : " << appStatus;
            }
        }

        qInfo() << "AFMDBusServer::NotifyAppStatus APPNAME: " << appName << " AppStatus : " << appStatus;

#ifdef ENABLE_WPE_BASED_PRIMEVIDEO_DIAL_SUPPORT
        QString ottAppName = QString(appName);
        QString ottAppStatus = appStatus;

        /* To Support DIAL for Prime Video Web App, If its WPE Browser Parse and Check If Web App
            launched is Prime Video, then only Report App Status */
        if (0 == QString::compare(appName, XAPP_NAME_METRO, Qt::CaseSensitive))
        {
            QString webAppName = QString();
            eAFM_Status status = parseWPEAppName(appLaunchParam, webAppName);

            if (AFM_STATUS_SUCCESS == status)
            {
                if (0 == QString::compare(webAppName, AFM_STRINGIFY(AFM_APP_NAME_ID_PRIMEVIDEO_WEB_APP), Qt::CaseSensitive))
                {
                    /* This Name is only used to update to DIAL. Internally it is stored as WPE Browser */
                    ottAppName = AFM_WPE_BASED_PRIMEVIDEO_WEB_APP_NAME;
                    ottAppStatus = appStatus;
                }
                else
                {
                    /* Dial Server need not be notified about Other Web Application Status */
                    ottAppStatus = AFM_OTTAPP_STATUS_NOT_FOUND;
                }
            }
            /* Dial Server need not be notified about Other Web Application Status */
            else
            {
                ottAppStatus = AFM_OTTAPP_STATUS_NOT_FOUND;
            }
        }

        qInfo() << "AFMDBusServer::NotifyAppStatus OTTAppName: " << ottAppName << " OttAppStatus : " << ottAppStatus;
#else
        Q_UNUSED(appLaunchParam);
#endif /* ENABLE_WPE_BASED_PRIMEVIDEO_DIAL_SUPPORT */

        /* Dial Server need not be notified about unhandled application status */
        if (appStatus != AFM_OTTAPP_STATUS_NOT_FOUND)
        {

            /* Store the application status for it to be sent during restart of Dial Server */
            if (m_ottAppStateLock)
            {
                m_ottAppStateLock->lockForWrite();
                qDebug() << "m_ottAppStateLock : Write Lock acquired";
                m_ottAppState[appName] = appStatus;
                m_ottAppStateLock->unlock();
                qDebug() << "m_ottAppStateLock : Write Lock released";
            }

            /* emit signal to Dial server - via preIntOttAppStatusChanged()
             * Returns name of current active AppName and App status to DIAL Server */
#ifdef ENABLE_WPE_BASED_PRIMEVIDEO_DIAL_SUPPORT
            /* Dial Server need not be notified about Other Web Application Status */
            if (ottAppStatus != AFM_OTTAPP_STATUS_NOT_FOUND)
            {
                emit preIntOttAppStatusChanged(ottAppName, ottAppStatus);
            }
#else
            emit preIntOttAppStatusChanged(appName, appStatus);
#endif /* ENABLE_WPE_BASED_PRIMEVIDEO_DIAL_SUPPORT */
        }
    }
}

/**
 * @brief getAFMState() - When the AFM is Started or Stopped it will set via setAFMState and get the current state via getAFMState API.
 * @param  None.
 * @return Returns QString (State is STARTED or STOPPED).
 */
QString AFMDBusServer::getAFMState()
{
    QString  afmState = AFM_STATE_STATUS_STOPPED;

    if(m_isInitialized)
    {
        qDebug() << "AFMDBusServer::getAFMState "<<m_afmState;
        afmState = m_afmState;
    }
    return afmState;
}

/**
 * @brief  destroyOsUtilInstance Destroys instance of AFMOsUtils
 * @param  None.
 * @return None
 */
void AFMDBusServer::destroyOsUtilInstance(void)
{
    qDebug() << "AFMDBusServer :: destroyOsUtilInstance Destroy Instance of AFMOsUtils ";

    if (NULL != m_psOsUtilInstance)
    {
        delete m_psOsUtilInstance;
        m_psOsUtilInstance = NULL;
        qDebug() << "Delete m_psappOsUtilInstance";
    }
}

#ifdef FEATURE_ANALYTICS_LOGGER
/**
 * @brief  isLoggingServiceStarted Notification call from Logging service is started or stopped.
 * @param  serviceStatus - true(started) false (stopped).
 * @return None
 * @@TODO: Need to implement the Cache to store the events info, when App Launch event triggered,
 *         but Logging service is not started.
 */
void AFMDBusServer::isLoggingServiceStarted(bool serviceStatus)
{
    qDebug() << "Call from LoggingService: status = " << serviceStatus;
}

/**
 * @brief  notifyAppIVPAInfo Notify Application Event info to IVPA.
 * @param1  eventType  - Application Event Type(LAUNCH/EXIT).
 * @param2  appIVPAObj - Application Info.
 * @param3  appexitReason - exitReason for Application exit.
 * @param4  launchStatus - AFM_ANALYTICS_LAUNCH_SUCCESS/AFM_ANALYTICS_LAUNCH_FAILURE.
 * @param5  appVersion - Application Version.
 * @param6  language - Application Language Code Value.
 * @return  retStatus - AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
 */
eAFM_Status AFMDBusServer::notifyAppIVPAInfo(const QString &eventType,
                                             const QJsonObject &appIVPAObj,
                                             const QString &appExitReason,
                                             bool launchStatus,
                                             const QString &appVersion,
                                             const QString &language)
{
    eAFM_Status retStatus   = AFM_STATUS_FAILED;
    QString     appId = appIVPAObj[AFM_ANALYTICS_APPID].toString();
    QString     appType = appIVPAObj[AFM_ANALYTICS_APPTYPE].toString();
    QString     appName = appIVPAObj[AFM_ANALYTICS_APPNAME].toString();
    QString     appLaunchSource = appIVPAObj[AFM_LAUNCH_PARAM_LAUNCH_SOURCE_JSON_HEADER].toString();

    if(!m_isIVPAInitialized)
    {
        qWarning() << "ERR :notifyAppLaunchInfo() is not initailized ";
        return retStatus;
    }

    QString msg = QString(AFM_ANALYTICS_HASH_TAG) + QString(AFM_ANALYTICS_APPID) + \
                  QString(AFM_ANALYTICS_EQUAL_TAG) + appId + \
                  QString(AFM_ANALYTICS_HASH_TAG) + QString(AFM_ANALYTICS_APPNAME) + \
                  QString(AFM_ANALYTICS_EQUAL_TAG) + appName + \
                  QString(AFM_ANALYTICS_HASH_TAG) + QString(AFM_ANALYTICS_APPTYPE) + \
                  QString(AFM_ANALYTICS_EQUAL_TAG) + appType + \
                  QString(AFM_ANALYTICS_APPVERSION_TAG) + appVersion.trimmed();

    if (appLaunchSource == AFM_LAUNCH_PARAM_LAUNCH_SOURCE_HUB_HOME_JSON_VALUE)
    {
        appLaunchSource = AFM_ANALYTICS_SWIMLANE;
    }
    else if (appLaunchSource == AFM_LAUNCH_PARAM_LAUNCH_SOURCE_HUB_SEARCH_RESULTS_JSON_VALUE)
    {
        appLaunchSource = AFM_ANALYTICS_SEARCH;
    }

    if (AFM_ANALYTICS_EVENT_LAUNCH == eventType)
    {
        msg.append(AFM_ANALYTICS_LAUNCHPOINT_TAG + appLaunchSource.toUpper() + \
                   AFM_ANALYTICS_LANGUAGE_TAG + language);

        if (AFM_ANALYTICS_LAUNCH_SUCCESS == launchStatus)
        {
            msg.append(AFM_ANALYTICS_LAUNCH_SUCCESS_TAG);
        }
        else
        {
            msg.append(QString(AFM_ANALYTICS_LAUNCH_FAILED_TAG) + \
                       AFM_ANALYTICS_FAIL_REASON_TAG + appExitReason);
        }

        if (appIVPAObj.contains(AFM_ANALYTICS_CLASSIFICATION_ID))
        {
            msg.append(AFM_ANALYTICS_SWIMLANE_ID_TAG + \
                       appIVPAObj[AFM_ANALYTICS_CLASSIFICATION_ID].toString());
        }

        if (appIVPAObj.contains(AFM_ANALYTICS_SWIMLANE_NAME))
        {
            msg.append(QString(AFM_ANALYTICS_HASH_TAG) + QString(AFM_ANALYTICS_SWIMLANE_NAME) + \
                       QString(AFM_ANALYTICS_EQUAL_TAG) + appIVPAObj[AFM_ANALYTICS_SWIMLANE_NAME].toString());
        }

        if (appIVPAObj.contains(AFM_ANALYTICS_DEEPLINK_CONTENT_TITLE))
        {
            msg.append(QString(AFM_ANALYTICS_HASH_TAG) + QString(AFM_ANALYTICS_DEEPLINK_CONTENT_TITLE) + \
                       QString(AFM_ANALYTICS_EQUAL_TAG) + appIVPAObj[AFM_ANALYTICS_DEEPLINK_CONTENT_TITLE].toString());
        }

        if (appIVPAObj.contains(AFM_ANALYTICS_SERVICE_ID))
        {
            msg.append(QString(AFM_ANALYTICS_HASH_TAG) + QString(AFM_ANALYTICS_SERVICE_ID) + \
                       QString(AFM_ANALYTICS_EQUAL_TAG) + appIVPAObj[AFM_ANALYTICS_SERVICE_ID].toString());
        }

        if (appIVPAObj.contains(AFM_ANALYTICS_REMOTE_KEY_CODE))
        {
            msg.append(QString(AFM_ANALYTICS_HASH_TAG) + QString(AFM_ANALYTICS_REMOTE_KEY_CODE) + \
                       QString(AFM_ANALYTICS_EQUAL_TAG) + appIVPAObj[AFM_ANALYTICS_REMOTE_KEY_CODE].toString());
        }

        if (appIVPAObj.contains(AFM_ANALYTICS_DEEPLINK_URL))
        {
            QString tmpDeepLinkVal = appIVPAObj[AFM_ANALYTICS_DEEPLINK_URL].toString();
            tmpDeepLinkVal = tmpDeepLinkVal.replace("#", "<hash>");
            msg.append(QString(AFM_ANALYTICS_HASH_TAG) + QString(AFM_ANALYTICS_DEEPLINK_URL) + \
                       QString(AFM_ANALYTICS_EQUAL_TAG) + tmpDeepLinkVal);
        }

    }
    else if (AFM_ANALYTICS_EVENT_EXIT == eventType)
    {
        msg.append(AFM_ANALYTICS_EXIT_REASON_TAG + appExitReason);

        if (AFM_ANALYTICS_APP_CRASHED == appExitReason)
        {
            msg.append(QString(AFM_ANALYTICS_HASH_TAG) + QString(AFM_ANALYTICS_EXIT_STATUS_TAG) + \
                QString(AFM_ANALYTICS_EQUAL_TAG) + QString(AFM_ANALYTICS_FAILED));
        }
        else
        {
            msg.append(QString(AFM_ANALYTICS_HASH_TAG) + QString(AFM_ANALYTICS_EXIT_STATUS_TAG) + \
                QString(AFM_ANALYTICS_EQUAL_TAG) + QString(AFM_ANALYTICS_SUCCESS));
        }
    }

    qDebug() << "msg = " << msg;

    qPerformanceDebug("Category:%s Event:%s AnalyticsInfo:%d Event Msg:%s",
               QString(AFM_ANALYTICS_CATEGORY).toUtf8().constData(),eventType.toUtf8().constData(),
               AFM_ANALYTICS_INFO,msg.toUtf8().constData());

    emit notifyAFMLoggingEvent(AFM_ANALYTICS_CATEGORY, eventType, AFM_ANALYTICS_INFO, msg);
    retStatus = AFM_STATUS_SUCCESS;

    return retStatus;
}
#endif /* FEATURE_ANALYTICS_LOGGER */

/**
 * @brief term - Terminate the Application Framework Manager DBus server communication for Pre-Integrated OTT Application.
 * @param None.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMDBusServer::term()
{
    eAFM_Status     retStatus   = AFM_STATUS_SUCCESS;
    qDebug() << "AFMDBusServer::term: " << m_isInitialized;
    if(m_isInitialized)
    {
        if (NULL != m_psOsUtilInstance)
        {
            delete m_psOsUtilInstance;
            m_psOsUtilInstance = NULL;
            qDebug() << "Delete m_psappOsUtilInstance";
        }
        deRegisterDBus();
#ifdef FEATURE_ANALYTICS_LOGGER
        if(m_isIVPAInitialized)
        {
            deRegisterIVPADBus();
            m_isIVPAInitialized = false;
        }
#endif /* FEATURE_ANALYTICS_LOGGER */
        m_ottAppInfoList.clear();
        m_isInitialized = false;
        m_afmState      = AFM_STATE_STATUS_STOPPED;
        if (m_ottAppStateLock)
        {
            m_ottAppStateLock->lockForWrite();
            qDebug() << "m_ottAppStateLock : Write Lock acquired";
            m_ottAppState.clear();
            m_ottAppStateLock->unlock();
            qDebug() << "m_ottAppStateLock : Write Lock released";
            delete m_ottAppStateLock;
            m_ottAppStateLock = NULL;
        }
    }
    return retStatus;
}

/**
 * @brief  ~AFMDBusServer is the destructor for AFMDBusServer
 */
AFMDBusServer::~AFMDBusServer ()
{
    qInfo() << "AFMDBusServer :: ~AFMDBusServer destructor ";
    m_psDbusServerInstance  = NULL;
    m_isInitialized         = false;
#ifdef FEATURE_ANALYTICS_LOGGER
    m_isIVPAInitialized     = false;
#endif /* FEATURE_ANALYTICS_LOGGER */
}

#ifdef ENABLE_WPE_BASED_PRIMEVIDEO_DIAL_SUPPORT
/**
 * @brief parseWPEAppName Parses WPE based Web App Name from Launch Parameter.
 * @param launchParam - Launch Parameter for WPE based Web Apps.
 * @param webAppName - Ouptut Parameter Containing App Name of WPE based Web App on Success.
 *                   - Empty String on Failure.
 * @return retStatus - AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
 */
eAFM_Status AFMDBusServer::parseWPEAppName(QString launchParam, QString &webAppName)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED; //API Return Status

    QJsonParseError jsonParseErr;
    QJsonDocument jsonDocLaunchParam = QJsonDocument::fromJson(launchParam.toUtf8(), &jsonParseErr);
    if ((QJsonParseError::NoError != jsonParseErr.error) ||
        (true == jsonDocLaunchParam.isNull()) || (false == jsonDocLaunchParam.isObject()))
    {
        qWarning() << "WPE Launch Param: Json Parse Error:" << jsonParseErr.error;
    }
    else
    {
        /* Check if Launch Param is of Json Object Format */
        QJsonObject jsonObjLaunchParam = jsonDocLaunchParam.object();
        if (true == jsonDocLaunchParam.isEmpty())
        {
            qWarning() << "WPE Launch Param: Json Parse Error:" << jsonParseErr.error;
        }
        else
        {
            /* Check if Launch Param Contains Web App Name */
            if ((true == jsonObjLaunchParam.contains(AFM_WPE_BASED_WEB_APP_NAME_TAG)) &&
                (true == jsonObjLaunchParam[AFM_WPE_BASED_WEB_APP_NAME_TAG].isString()))
            {
                webAppName = jsonObjLaunchParam[AFM_WPE_BASED_WEB_APP_NAME_TAG].toString();
                retStatus = AFM_STATUS_SUCCESS;
            }
        }
    }

    return retStatus;
}
#endif /* ENABLE_WPE_BASED_PRIMEVIDEO_DIAL_SUPPORT */


/* AFMDBusServer.cpp */
