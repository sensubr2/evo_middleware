/*
 * Copyright Synamedia, All rights reserved
 */
#include <QDebug>
#include <QDir>
#include <QJsonArray>
#include <QJsonParseError>
#include <QJsonDocument>
#include <QJsonObject>
#include <QFile>
#include <QFileInfo>
#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusPendingCall>

#include <QEventLoop>
#include <QNetworkRequest>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QTimer>
#include <QThread>

#ifdef STB_PROFILE
    #include <unistd.h>
    #include <errno.h>
#endif // STB_PROFILE

#include "Service.h"
#include "ServiceInfo.h"

#include "cmaf.h"
#include "cmaflogger.h"
#include "ServiceProxyManager.h"
#include "IUserInterfaceManager.h"
#include "AppSeqService.h"
#include "ServiceClient.h"
#include "Context.h"
#include "dbuscommon.h"

using namespace cmaf;

static const QString APP_SEQ_DESCRIPTION_FIELD = "description";
static const QString APP_SEQ_DESCRIPTION ="Application Sequencer Template";
static const QString APP_SEQ_VERSION_FIELD = "version";
static const QString APP_SEQ_VERSION ="2.0";
static const QString APP_SEQ_CLOUD_OFFLINE_TIMEOUT ="cloudOfflineTimeout";
static const QString APP_SEQ_FIA_BLOCK_FIELD = "firstInstallApplications";
static const QString APP_SEQ_BACKGROUND_UI_BLOCK_FIELD = "backgroundUIApplications";
static const QString APP_SEQ_SERVICES_BLOCK_FIELD = "services";
static const QString APP_SEQ_PLATFORM_SERVICES_FIELD = "platformservices";
static const QString APP_SEQ_DEFAULT_APPLICATION_FIELD = "defaultApplication";
static const QString APP_SEQ_ENABLE_CLOUD_CHECK_FIELD = "enableCloudCheck";
static const QString APP_SEQ_APP_ID_FIELD = "app_id";
static const QString APP_SEQ_SERVICE_ID_FIELD = "service_id";
static const QString APP_SEQ_RUNALWAYS_FIELD = "runAlways";
static const QString APP_SEQ_STATE_FIELD = "state";

static const int MAX_UI_RESTART_COUNT = 3;    // Attempt to restart a UI 3 times only
static const int MAX_SERVICE_RETRY_COUNT = 2; // Attempt to retry launching a crashing service twice

static const int INSTALL_TIMEOUT = 20000;     // 20 seconds, make it longer than the onStart default timeout of 15 seconds
static const int CLOUD_CONNECTIVITY_TIMEOUT = 5000; // 5 seconds, to wait for rest api
static const int CLOUD_CONNECTIVITY_INTERVAL = 5000;    // 5 seconds, to wait to re-check
static const int DEFAULT_CLOUD_OFFLINE_TIMEOUT = 120000; // 2 minutes default timeout
static const int PROXY_DESTROYED_TIMEOUT = 9000;  // it might take 8 sec to destroy epgapp if stuck (3 sec UI onStopped timeout + 5 sec systemd stop timeout)


// Boot up state flags
static const int FIA_READY = 1;
static const int CLOUD_CONNECTED = 2;
static const int SERVICES_READY = 4;
static const int DEFAULTAPP_LAUNCHED = 8;

#define READY_TO_START_DEFAULT_APP (FIA_READY | SERVICES_READY)

static const QString CLOUD_CONNECTIVITY = "CloudConnectivity";
static const QString CLOUD_CONNECTIVITY_ONLINE = "online";
static const QString CLOUD_CONNECTIVITY_OFFLINE = "offline";
static const QString CLOUD_CONNECTIVITY_URL = "http://localhost:8081/vws/csd/CloudConnectivity";
static const QString TR69_PROVISION_COMPLETE_PARAM = "ProvisionComplete";

// VWS csda dbus signals
static const QString CSDA_SERVICE = "csda.dbus.interface";
static const QString CSDA_SERVICE_PATH = "/csda/dbus/interface";
static const QString CSDA_SERVICE_INTERFACE = "csda.dbus.interface";
static const QString CSDA_SERVICE_METHOD = "CSDA_DBUS_SignalServerBroadcast";


static const QString PACKAGE_ID = "packageId";
static const QString PAYLOAD = "payload";
static const QString WHAT = "what";
static const QString GET_INFO = "getInfo";
static const QString INSTALL = "install";
static const QString UNINSTALL = "uninstall";
static const QString SERVICE_LIST = "serviceList";
static const QString UI_LIST = "uiList";
static const QString ID_FIELD = "id";
static const QString STATUS_FIELD = "status";
static const QString MESSAGE = "message";
static const QString ERROR = "error";
static const QString URL = "url";
static const QString PACKAGE_MANAGER_CMD_METHOD = "cmd.packageManager";
static const QString PACKAGE_MANAGER_SERVICE_NAME = "com.cisco.vss.packageManager";
static const QString APPLICATION_TYPE = "applicationType";
static const QString APPLICATION_TYPE_CORE = "CORE";
static const QString ICS_CANONICALID = "IARMControlService/IARMControlService";
static const QString NSA_CANONICALID = "FIA_NSA/FIA_NSA";

static const QString ONSTARTED = "onStarted";
static const QString ONSTOPPED = "onStopped";
static const QString PROXYDESTROYED = "proxyDestroyed";
static const QString ENABLEWEBDRIVER = "enableWebDriver";
static const QString CMAFTERMINATING = "cmafTerminating";
static const QString CRITICALPACKAGEINSTALLED = "criticalPackageInstalled";
static const QString PARAMS = "params";
static const QString EPG = "epgapp/EpgAppProxy";

static const QString AFM_APP = "AppFrameworkManager/AppFrameworkManager";
static const QString BYOUX_APP = "epgapp/EpgAppProxy";
static const QString FACTORY_APP = "factoryApp/factoryAppProxy";
static const QString TR69_SERVICE_NAME="com.cisco.vss.tr69HostIfMgr";
static const QString TR69_OBJECT_PATH="/com/cisco/vss/tr69HostIfMgr";
static const QString TR69_INTERFACE_NAME="com.cisco.vss.tr69HostIfMgr";
static const QString TR69_SIGNAL_NAME="DMUpdate";
static const QString DM_NSAOFFLINETIMEOUT="Device.X_CISCO-COM_Diagnostics.NsaOfflineTimeOut";
static const QString DM_STANDBY_INACTIVE_TIMER_TIMEOUT = "Device.DeviceInfo.X_CISCO-COM_PowerManagement.StandbyInactiveTimeOut";
static const QString DM_STANDBY_CONFIRMATION_TIMER_TIMEOUT = "Device.DeviceInfo.X_CISCO-COM_PowerManagement.StandbyUserConfirmTimeOut";
static const QString DM_WEBDRIVER_ENABLE = "Device.DeviceInfo.X_CISCO-COM_WebDriverEnable";

// switch logging category to AppSeqService
#undef LOGGING_CATEGORY
#define LOGGING_CATEGORY APPSEQ_LOGGING

CloudOfflineCheck::CloudOfflineCheck()
{
    m_appAlive = false;
    m_Intent = Intent("http://www.cisco.com/FIA_NSAlaunch", "text/uri-list", "{\"resetSettings\":false,\"showDisclaimer\":false,\"forceReconfigureNetwork\":false,\"defaultWired\":true}");
    connect(&m_CloudOfflineTimer, SIGNAL(timeout()), this, SLOT(launchApp()));
}

CloudOfflineCheck::~CloudOfflineCheck()
{
    if (m_CloudOfflineTimer.isActive()) {
        m_CloudOfflineTimer.stop();
    }
    disconnect(&m_CloudOfflineTimer, SIGNAL(timeout()), this, SLOT(launchApp()));
}

void CloudOfflineCheck::start(int timeout)
{
    m_CloudOfflineTimer.setInterval(timeout);
    m_CloudOfflineTimer.start();
}

void CloudOfflineCheck::stop()
{
    m_CloudOfflineTimer.stop();
}

const QString &CloudOfflineCheck::getAppId()
{
    return NSA_CANONICALID;
}

void CloudOfflineCheck::launchApp()
{
    qMilestone() << "Cloud Offline Timeout - Start NSA";
    m_CloudOfflineTimer.stop();

    QDBusInterface interface("com.cisco.cmaf.appproxymanager", "/appproxymanager", "com.cisco.cmaf.appproxymanager");
    interface.asyncCall("start", QVariant::fromValue(m_Intent));

    m_appAlive = true;
}

void CloudOfflineCheck::setAppStatus(bool bStarted)
{
    m_appAlive = bStarted;

    QString content = "TimeoutValue=" + QString::number(m_CloudOfflineTimer.interval()) + ",";
    if (bStarted)
        content += "NSA relaunch due to cloud offline timeout";
    else
        content += "NSA relaunch succeeded with connectivity";
    qWarning() << content;
}


AppSeqService::AppSeqService()
    : cmaf::Service(),
      m_FIAList(),
      m_indexFIAInProgress(-1),
      m_platformserviceIds(QStringList()),
      m_serviceIds(QStringList()),
      m_backgroundAppIds(QStringList()),
      m_appLaunchedCount(0),
      m_initializationDone(false),
      m_serviceRetryCounter(),
      m_pkgIdforServices(QString()),
      m_pkgIdOld(),
      m_serviceIdsWait(),
      m_serviceIdsNew(),
      m_installTimerId(0),

      /* This refers to the state of the defaultApplication configured in appseqtemplate.json file*/
      m_defaultAppLaunched(false),
      m_factoryAppLaunched(false),
      m_FactoryApp_CanonicalID(FACTORY_APP),
      m_CloudConnectivityTimerId(0),
      m_CloudConnectivityInterval(CLOUD_CONNECTIVITY_INTERVAL),
      m_CloudOfflineTimeout(DEFAULT_CLOUD_OFFLINE_TIMEOUT),
      m_CloudOfflineCheck(NULL),
      m_defaultAppId(BYOUX_APP),
      m_bootUpCheck(0),
      m_useSystemd(true),
      m_useCloud(),
      m_wdChangeInProgress(false),
      m_webDriverEnabled(false),
      m_wdDestroyAppId(),
      m_wdProxyDestroyTimer(),
      m_aliveIds(QStringList()),
      m_isTerminating(false)
{
    connect(&m_wdProxyDestroyTimer, SIGNAL(timeout()), this, SLOT(proxyDestroyTimeout()));
}

AppSeqService::AppSeqService(const AppSeqService& other)
    : cmaf::Service(other),
      m_FIAList(other.m_FIAList),
      m_indexFIAInProgress(other.m_indexFIAInProgress),
      m_platformserviceIds(other.m_platformserviceIds),
      m_serviceIds(other.m_serviceIds),
      m_backgroundAppIds(other.m_backgroundAppIds),
      m_appLaunchedCount(other.m_appLaunchedCount),
      m_initializationDone(other.m_initializationDone),
      m_serviceRetryCounter(other.m_serviceRetryCounter),
      m_pkgIdforServices(other.m_pkgIdforServices),
      m_pkgIdOld(other.m_pkgIdOld),
      m_serviceIdsWait(other.m_serviceIdsWait),
      m_serviceIdsNew(other.m_serviceIdsNew),
      m_installTimerId(other.m_installTimerId),
      m_defaultAppLaunched(other.m_defaultAppLaunched),
      m_factoryAppLaunched(other.m_factoryAppLaunched),
      m_FactoryApp_CanonicalID(other.m_FactoryApp_CanonicalID),
      m_CloudConnectivityTimerId(other.m_CloudConnectivityTimerId),
      m_CloudConnectivityInterval(other.m_CloudConnectivityInterval),
      m_CloudOfflineTimeout(other.m_CloudOfflineTimeout),
      m_CloudOfflineCheck(other.m_CloudOfflineCheck),
      m_defaultAppId(other.m_defaultAppId),
      m_bootUpCheck(other.m_bootUpCheck),
      m_useSystemd(other.m_useSystemd),
      m_useCloud(other.m_useCloud),
      m_wdChangeInProgress(other.m_wdChangeInProgress),
      m_webDriverEnabled(other.m_webDriverEnabled),
      m_wdDestroyAppId(other.m_wdDestroyAppId),
      m_wdProxyDestroyTimer(),
      m_aliveIds(other.m_aliveIds),
      m_isTerminating(false)
{
   connect(&m_wdProxyDestroyTimer, SIGNAL(timeout()), this, SLOT(proxyDestroyTimeout()));
}

AppSeqService::~AppSeqService()
{
    m_serviceRetryCounter.clear();
    disconnect(&m_wdProxyDestroyTimer, SIGNAL(timeout()), this, SLOT(proxyDestroyTimeout()));
}

bool AppSeqService::parseAppSeqTemplate()
{
    qTrace() << "parseAppSeqTemplate()";
    bool success = true;

    // Check the template file and parse it; restore the backup, if needed
    if ((!checkAppSeqFile()) || (!parseAppSeqTemplateImpl(APP_SEQ_TEMPLATE_URL))) {
        // Attempt to parse the backup template
        if (parseAppSeqTemplateImpl(APP_SEQ_TEMPLATE_BACKUP)) {
            qWarning() << "Reverted back to the backup template";
        }
        else {
            // Fall back to the original (built-in template)
            success = parseAppSeqTemplateImpl(APP_SEQ_TEMPLATE_URL);
            if (!success) {
                qCritical() << "FAILED to revert back to the built-in template";
            }
            else {
                qWarning() << "Reverted back to the built-in template";
            }
        }
    }
    return success;
}

bool AppSeqService::parseAppSeqTemplateImpl(const QString &url)
{
    bool parseResult = true;
    QJsonParseError err;
    QString ver;
    QString desc;

    QString asFileContent = readFile(url);
    if (asFileContent.isEmpty()) {
        qCritical() << "cannot read template " << url;
        return false;
    }

    qTrace() << "parseAppSeqTemplate() asFileContent = " << asFileContent;

    QJsonDocument configDoc = QJsonDocument::fromJson(asFileContent.toUtf8(), &err);
    if (err.error != QJsonParseError::NoError) {
        qWarning() << "Error parsing template file: " << err.errorString();
        parseResult = false;
    } else {
        QVariantMap parsedJson = configDoc.object().toVariantMap();

        if (parsedJson.contains(APP_SEQ_DESCRIPTION_FIELD)) {
            desc = parsedJson.value(APP_SEQ_DESCRIPTION_FIELD).toString();
            qTrace() << "Description: " << desc;
        }

        if (parsedJson.contains(APP_SEQ_VERSION_FIELD)) {
            ver = parsedJson.value(APP_SEQ_VERSION_FIELD).toString();
            qTrace() << "Version: " << ver;
        }

        if (parsedJson.contains(APP_SEQ_CLOUD_OFFLINE_TIMEOUT)) {
            m_CloudOfflineTimeout = parsedJson.value(APP_SEQ_CLOUD_OFFLINE_TIMEOUT).toInt();
            qTrace() << "CloudOffline Timeout: " << m_CloudOfflineTimeout;
        }

        if (parsedJson.contains(APP_SEQ_FIA_BLOCK_FIELD)) {
            QVariantList firstInstallApps = parsedJson.value(APP_SEQ_FIA_BLOCK_FIELD).toList();

            foreach (QVariant firstInstallAppElement, firstInstallApps) {
                QVariantMap app = firstInstallAppElement.toMap();
                QString id;
                bool isService = false;
                QString state = FIA_STATE_INITIAL;
                bool runAlways = false;

                if (app.contains(APP_SEQ_SERVICE_ID_FIELD)) {
                    id = app.value(APP_SEQ_SERVICE_ID_FIELD).toString();
                    isService = true;
                }
                else if (app.contains(APP_SEQ_APP_ID_FIELD)) {
                    id = app.value(APP_SEQ_APP_ID_FIELD).toString();
                }
                else {
                    qWarning() << "FIA_BLOCK_FIELD not formatted correctly. \"service_id\" or \"app_id\" field missing";
                    parseResult = false;
                }

                if (parseResult) {
                    if (app.contains(APP_SEQ_STATE_FIELD))
                        state = app.value(APP_SEQ_STATE_FIELD).toString();
                    if (app.contains(APP_SEQ_RUNALWAYS_FIELD))
                        runAlways = app.value(APP_SEQ_RUNALWAYS_FIELD).toBool();

                    qTrace() << "FIA id:" << id << ", state:" << state << ", runAlways:" << runAlways;
                    m_FIAList.append(FIAInfo(id, isService, state, runAlways));
                }
            }
        } else {
            qTrace() << "No first install applications in template file";
        }

        if (parseResult) {

            QStringList servIds = parseServicesBlock(parsedJson,APP_SEQ_PLATFORM_SERVICES_FIELD);
            if (!servIds.isEmpty()) {
                m_platformserviceIds << servIds;
                qTrace() << "m_platformserviceIds = " << m_platformserviceIds;
            } else {
                qTrace() << "No platform services in template file";
            }

            servIds = parseServicesBlock(parsedJson,APP_SEQ_SERVICES_BLOCK_FIELD);
            if (!servIds.isEmpty()) {
                m_serviceIds << servIds;
                qTrace() << "m_serviceIds = " << m_serviceIds;
            } else {
                qTrace() << "No services in template file";
            }
        }

        if (parseResult) {
            if (parsedJson.contains(APP_SEQ_BACKGROUND_UI_BLOCK_FIELD)) {
                QStringList backgroundAppIds = parseServicesBlock(parsedJson,APP_SEQ_BACKGROUND_UI_BLOCK_FIELD);
                if (!backgroundAppIds.isEmpty()) {
                    m_backgroundAppIds << backgroundAppIds;
                    qTrace() << "m_backgroundAppIds= " << m_backgroundAppIds;
                } else {
                    qTrace() << "No Background UI apps in template file";
                }
            }
            else
            {
                qTrace() << "APP_SEQ_BACKGROUND_UI_BLOCK_FIELD no contains";
            }
        }

        if (parseResult) {
            if (parsedJson.contains(APP_SEQ_DEFAULT_APPLICATION_FIELD)) {
                m_defaultAppId = parsedJson.value(APP_SEQ_DEFAULT_APPLICATION_FIELD).toString();
                qTrace() << "Default application is " << m_defaultAppId;
            } else {
                qTrace() << "No default application in template file, will use " << m_defaultAppId;
            }
        }

        if (parseResult) {
            if (parsedJson.contains(APP_SEQ_ENABLE_CLOUD_CHECK_FIELD)) {
                m_useCloud = parsedJson.value(APP_SEQ_ENABLE_CLOUD_CHECK_FIELD).toBool() ? "true" : "false";
                qDebug() << "Enable cloud check is " << m_useCloud;
            } else {
                qDebug() << "No enable cloud check in template file, will use " << USE_CLOUD_DEFAULT;
            }
        }
    }

    if (!parseResult) {
        qCritical() << "parsing error in template " << url;
    }

    return parseResult;
}

QStringList AppSeqService::parseServicesBlock(const QVariantMap& parsedJson , const QString& serviceBlock)
{
    QStringList servIds;
    if (parsedJson.contains(serviceBlock)) {
        QVariantList services = parsedJson.value(serviceBlock).toList();

        foreach (QVariant serviceElement, services) {
            QVariantMap service = serviceElement.toMap();
            QString serviceId;

            if ( !service.contains(ID_FIELD) ) {
                qDebug() << " [ " << serviceBlock << "] field not formatted correctly. \"id\" field missing";
             } else {
                serviceId = service.value(ID_FIELD).toString();
                qTrace() << "Service id: " << serviceId;
                servIds << serviceId;
            }
        }
    } else {
        qTrace() << "No services in template file for " << serviceBlock;
    }
    return servIds;
}

// Restart the Service/UI after process returns CrashExit
void AppSeqService::restartService(QString canonicalId)
{
    // Services are added to this hash table, UIs are not
    if (m_serviceRetryCounter.contains(canonicalId))
    {
        int retryCounter = m_serviceRetryCounter.value(canonicalId);
        if (retryCounter < MAX_SERVICE_RETRY_COUNT)
        {
             qMilestone() << "restarting service " << canonicalId;
             startService(canonicalId);
        }
        else
            qCritical() << "will not restart service " << canonicalId << " since it already failed " << MAX_SERVICE_RETRY_COUNT << " times";
    }
    else
    {
        // Store the canonicalId to be evaluated when getInfo is received
        // This should be a UI but getInfo will confirm this
        m_crashedUI = canonicalId;

        // Query the package info to determine if a UI crashed
        QString jsonData = "{\"what\": \"getInfo\", \"clientContext\": \"ctx\", \"params\": {\"packageId\" : \"" + m_crashedUI.split("/").at(0) + "\"}}";
        getContext()->getServiceManager()->send(DBUS_COMMON::APP_SEQUENCER_SERVICE, PACKAGE_MANAGER_SERVICE_NAME, "type", PACKAGE_MANAGER_CMD_METHOD, jsonData);
    }
}

void AppSeqService::startCloudServices()
{
    bool bCloudConnected = ((m_bootUpCheck & CLOUD_CONNECTED) == CLOUD_CONNECTED);
    qDebug() << "startCloudServices() cloud connected = " << bCloudConnected;

    if (bCloudConnected) {
        startServicesInOrder(m_serviceIds);

        // Update the status and launch the UI if FIA completed
        processStatusUpdate(SERVICES_READY);
    }
}

void AppSeqService::startServicesInOrder(const QStringList& serviceIds)
{
    foreach (QString service, serviceIds) {
        qMilestone() << "starting service " << service;
        startService(service);
    }
}

void AppSeqService::startBackgroundApplications(const QStringList& backgroundAppIds)
{

    for (int i = 0; i < backgroundAppIds.size(); ++i) {
        if (m_appLaunchedCount == i) {
            launchBackgroundUIApp(backgroundAppIds.at(i).toLocal8Bit().constData());
        }
    }

}

bool AppSeqService:: getPackageList()
{

    QString jsonData = "{\"clientContext\":\"ctx\",\"what\":\"list\"}";
    getContext()->getServiceManager()->send(DBUS_COMMON::APP_SEQUENCER_SERVICE,
        PACKAGE_MANAGER_SERVICE_NAME, "type", PACKAGE_MANAGER_CMD_METHOD,
        jsonData);
    qWarning() << "AppSeqService list request sent ";

    return true;
}

void AppSeqService::onStart()
{
    // Check if we need to merge a new AppSeq template with the previous version
    // This may be necessary after a new image is flashed
    appSeqTemplateMergeCheck(APP_SEQ_TEMPLATE_PREV);

    if (!parseAppSeqTemplate()) {
        qCritical() << "ERROR parseAppSeqTemplate. Exiting...";
        return;
    }

    // Cache the systemd enabled flag from cmaf first so we don't need to query again later
    m_useSystemd = getContext()->getServiceManager()->isSystemdEnabled();

    ServiceInfo si = getServiceInfo();
    QString jsonData = "{\"what\": \"onStarted\",\"status\": \"success\",\"clientContext\": \"ctx\", \"payload\": {\"canonicalId\" : \"" + si.getCanonicalId() + "\"}}";
    getServiceClient()->broadcast( QString("type"), QString(), jsonData);

    foreach (FIAInfo info, m_FIAList) {
        if (info.isService())
           {qDebug() << "AppSeqService::FIAInfo is Service :"<< info.getId();}
        else
        {
            qDebug() << "AppSeqService::FIAInfo is App ( Factory APP ) :"<< info.getId();
            m_FactoryApp_CanonicalID = info.getId();
            break;
        }
    }

    qDebug() << "AppSeqService:: Default App :" << m_defaultAppId << ", Factory App : " << m_FactoryApp_CanonicalID;

#ifdef ACTIVATE_WEBDRIVER
    /* For K-EPG selenium build, enable webdriver during startup */
    getContext()->getUserInterfaceManager()->enableWebDriver(true);
#endif

    qMilestone() << "launching backgroundAppIds services " ;
    startBackgroundApplications(m_backgroundAppIds);

    //launch platform services without checking any condition
    qMilestone() << "launching platform services " ;
    startServicesInOrder(m_platformserviceIds);

    // If there are no BGD-UI apps, start Default App
    if (m_backgroundAppIds.size() == 0) {
        getPackageList();
    }

}

void AppSeqService::onStop()
{
    ServiceInfo si = getServiceInfo();
    QString jsonData = "{\"what\": \"onStopped\",\"status\": \"success\", \"clientContext\": \"ctx\",\"payload\": {\"canonicalId\" : \"" + si.getCanonicalId() + "\"}}";
    getServiceClient()->broadcast( QString("type"), QString(), jsonData);
}

void AppSeqService::launchBackgroundUIApp(const QString& canonicalId)
{
    QDBusInterface interface("com.cisco.cmaf.appproxymanager", "/appproxymanager", "com.cisco.cmaf.appproxymanager");

    if(canonicalId == AFM_APP) {
        /* With intent */
        qDebug() << "launchBackgroundUIApp backgroundLaunch ";
        Intent intent = Intent("http://www.cisco.com/launchafm", "text/uri-list", "");
        interface.asyncCall("start", QVariant::fromValue(intent));
        m_aliveIds.append(canonicalId);
    }
    else
    {
        /* Without intent */
        qDebug() << "launching " << canonicalId;
        interface.asyncCall("start", canonicalId);
        m_aliveIds.append(canonicalId);
    }
}

void AppSeqService::receive(const QString& type, const QString& senderName, const QString& string1, const QString& string2)
{
    qDebug() << "AppSeqService receive " << type << ", " << senderName << ", " << string1 << ", " << string2;

    if (!string2.isEmpty()) {
        QJsonParseError err;
        QJsonDocument configDoc = QJsonDocument::fromJson(string2.toUtf8(), &err);
        if (err.error != QJsonParseError::NoError) {
            qWarning() << "Unable to parse json " << err.errorString();
            return ;
        }

        QVariantMap parsedJson = configDoc.object().toVariantMap();
        if (parsedJson.contains(WHAT)) {
            QString what = parsedJson.value(WHAT).toString();
            if (what == GET_INFO || what == INSTALL || what == UNINSTALL) {
                processPackageMessages(what, parsedJson);

            } else if (what == DBUS_COMMON::RESTART_SERVICE) {
                if (parsedJson.contains(PAYLOAD)) {
                    QString canonicalId = parsedJson.value(PAYLOAD).toMap()[DBUS_COMMON::CANONICAL_ID].toString();

                    // Restart the Service/UI after process returns CrashExit
                    restartService(canonicalId);
                }
            } else if (what == ONSTARTED || what == ONSTOPPED) {

                QString status = parsedJson.value(STATUS_FIELD).toString();
                QString canonicalId;
                QString message;
                bool bStarted = (what == ONSTARTED);
                bool bStopped = (what == ONSTOPPED);
                bool bSuccess = (status == "success");
                bool bFIAMessage = false;

                if (bSuccess) {
                    canonicalId = parsedJson.value(PAYLOAD).toMap()[DBUS_COMMON::CANONICAL_ID].toString();
                }
                else {
                    canonicalId = parsedJson.value(ERROR).toMap()[DBUS_COMMON::CANONICAL_ID].toString();
                    message = parsedJson.value(ERROR).toMap()[MESSAGE].toString();
                }

#if defined(STB_PROFILE) && !defined(IB_PROFILE)
                // HACK: Check if EPG is started
                // and restore the background color to black 60s after the EPG starts
                if ((bStarted) && (canonicalId == EPG)) {
                    QString command = "sleep 60 && touch /tmp/.removesplash &";
                    int ret = system(command.toStdString().c_str());
                    qTrace() << command << " returns: " << ret;
                }
#endif // STB_PROFILE

                // JIRA-IPDTH-48566: When webappcontainer and EPG is launched parallely, and app
                // stack is checked, there will be no apps, but when EPG comesup which takes time
                // webappcontainer is already launched and in STARTED State. Since state handling
                // is done during launch only, webappcontainer is in wrong state, becasue of which
                // when it tries to launch next time, it restarts as its already in launched state.
                if (bStarted && m_backgroundAppIds.contains(canonicalId)) {

                    // int overflow is not problem, 1sec  we launch an app takes 60+ yrs to overflow
                    m_appLaunchedCount++;
                    if (m_appLaunchedCount < m_backgroundAppIds.size()) {
                        startBackgroundApplications(m_backgroundAppIds);
                    } else if (!m_initializationDone) {
                        m_initializationDone = true;
                        getPackageList();
                    }
                }

                if ((bStarted) && (canonicalId == m_defaultAppId)) {
                    m_defaultAppLaunched = true;

                    if ( m_factoryAppLaunched == true )
                    {
                        qDebug() << "Destroying Factory App " ;
                        destroyUIApp(m_FactoryApp_CanonicalID);
                        m_factoryAppLaunched = false;
                    }
                    qDebug() << " m_defaultAppLaunched = true, Default APP Launched " ;
                }
                else if ((bStopped) && (canonicalId == m_defaultAppId)) {
                    qDebug() << " m_defaultAppLaunched = false " ;
                }


               if ((bStarted) && (canonicalId == m_FactoryApp_CanonicalID)) {
                    qDebug() << " Factory App Launched" ;
                    m_factoryAppLaunched = true;
                }
                else if ((bStopped) && (canonicalId == m_FactoryApp_CanonicalID)) {
                    qDebug() << "Factory App Stopped " ;
                }


                if (!(m_bootUpCheck & FIA_READY)) {
                 // Do not process any msgs related to FIA Apps for IB.
                }
                else if (m_CloudOfflineCheck && canonicalId == m_CloudOfflineCheck->getAppId()) {
                    m_CloudOfflineCheck->setAppStatus(bStarted);
                }

                if (!bFIAMessage && bStarted && bSuccess) { // onStarted success
                    //Broadcast Standard Operation mode message
                    sendSOMMessage (canonicalId);
                    //reset retryCounter to 0 when the service is started successfully
                    if (m_serviceRetryCounter.contains(canonicalId)){
                         m_serviceRetryCounter[canonicalId]= 0;
                    }

                    //qDebug() << "onStart: m_pkgIdOld (" << m_pkgIdOld << ") m_serviceIdsWait " << m_serviceIdsWait;
                    if (m_pkgIdOld.isEmpty() && !m_serviceIdsWait.isEmpty())
                    {
                        // Check services we are waiting to start
                        if (m_serviceIdsWait.contains(canonicalId))
                        {
                            m_serviceIdsWait.removeOne(canonicalId);
                            m_serviceIdsNew.append(PackageInfo::getCanonicalIdWithoutVersion(canonicalId));

                            if (m_serviceIdsWait.isEmpty()) // All services we are waiting for have been started
                            {
                                qDebug() << "All services we are waiting for in " << m_pkgIdforServices << " have started";

                                // Update the newly installed services to appSeqTemplateFile
                                m_serviceIds = m_serviceIdsNew;
                                qTrace() << "m_serviceIds updated to " << m_serviceIds;
                                updateAppSeqFileContent();

                                finishInstallPackage(m_pkgIdforServices, true); // success
                            }
                        }
                    }
                }
            } else if (what == PROXYDESTROYED) {
                QString canonicalId = parsedJson.value(PAYLOAD).toMap()[DBUS_COMMON::CANONICAL_ID].toString();

                m_aliveIds.removeAll(canonicalId);
                if (canonicalId == m_wdDestroyAppId)
                {
                    m_wdProxyDestroyTimer.stop();

                    // wait for systemd to complete the process destroy
                    if (m_useSystemd) {
                        QThread* t = QThread::currentThread();
                        t->sleep(1);
                    }
                    // current app destroyed
                    restartAllUIApps();
                }
                else
                if (!m_pkgIdOld.isEmpty()) // upgrade
                {
                    // Check services we are waiting for destroy
                    if (m_serviceIdsWait.contains(canonicalId))
                    {
                        m_serviceIdsNew.removeOne(canonicalId);
                        m_serviceIdsWait.removeOne(canonicalId);
                    }

                    // If all the services in the old package have been destroyed, then continue with the upgrade
                    if (m_serviceIdsWait.isEmpty())
                    {
                        // wait for systemd to complete the process destroy
                        if (m_useSystemd) {
                            QThread* t = QThread::currentThread();
                            t->sleep(1);
                        }
                        qDebug() << "All services we are waiting for in " << m_pkgIdOld << " have been destroyed";
                        m_pkgIdOld.clear(); // clear this variable so we know the next getInfo is for the new package
                        QString jsonData = "{\"what\": \"getInfo\", \"clientContext\": \"ctx\", \"params\": {\"packageId\" : \"" + m_pkgIdforServices + "\"}}";
                        getContext()->getServiceManager()->send(DBUS_COMMON::APP_SEQUENCER_SERVICE, PACKAGE_MANAGER_SERVICE_NAME, "type", PACKAGE_MANAGER_CMD_METHOD, jsonData);
                    }
                }
                else if (m_serviceIdsWait.contains(canonicalId)) // waiting for onStarted but got destroyed instead
                {
                    qDebug() << "We are waiting for onStarted but received proxyDestroyed for " << canonicalId;

                    // Send failure to PackageManagerService when install/upgrade failed
                    finishInstallPackage(m_pkgIdforServices, false); // error
                }
            } else if (what == DBUS_COMMON::FIA_RESET_COMMAND) {
                qMilestone() << "received " << DBUS_COMMON::FIA_RESET_COMMAND << " signal";
                if (parsedJson.contains(PAYLOAD)) {
                    //reset targeted First Install App
                    QString canonicalId = parsedJson.value(PAYLOAD).toMap()[DBUS_COMMON::CANONICAL_ID].toString();
                    resetFIAStatus(canonicalId);
                } else {
                    //reset all First Install App
                    resetFIAStatus();
                }
            }

            else if (what == "list")
            {
                qDebug() << "AppSeqService::received LIST ";
                if (m_defaultAppLaunched == false)
                {
                    bool bDefaultAppLaunched = false;
                    int count = 0;

                    if(parsedJson.contains(PAYLOAD))
                    {
                        count = parsedJson.value(PAYLOAD).toMap()["count"].toInt();
                    }
                    qDebug() << "AppSeqService::received LIST Count "<< count;

                    if(count > 0)
                    {
                        QVariant payload = parsedJson.value(PAYLOAD);

                        qDebug() <<"payload: " <<payload;

                        QVariantList packageList = payload.toMap().value("packageList").toList();

                        foreach(QVariant package, packageList)
                        {
                           QVariantMap list = package.toMap();
                           if(list.contains("packageId"))
                           {
                               QString pkgId = list.value("packageId").toString();
                               qDebug () <<"pkgId: "<< pkgId;

                               int i = m_defaultAppId.indexOf('/');
                               if (i > 0 && m_defaultAppId.left(i) == pkgId)
                               {
                                   // found Default. Launch it.
                                   qDebug() << "received list response with Default app  " <<pkgId;
                                   bDefaultAppLaunched = true;
                                   launchUIApp(m_defaultAppId);
                                   break;
                               }
                           }
                           else
                           {
                               qDebug() << "received list response without packageId data ";
                           }
                        }
                    }
                    else
                    {
                        qDebug() << "AppSeqService received list response with invalid count";
                    }

                    if(bDefaultAppLaunched == false)
                    {
                        qDebug() << "Default App not installed Launching Factory App : " << m_FactoryApp_CanonicalID;
                        launchUIApp(m_FactoryApp_CanonicalID);
                    }

                }
                else
                {
                    qDebug() << "received list response, m_defaultAppLaunched: "<<m_defaultAppLaunched;
                }

            }
            else if (what == ENABLEWEBDRIVER)
            {
                bool enable = parsedJson.value("enable").toBool();
                enableWebDriver(enable);
            }
            else if (what == CMAFTERMINATING)
            {
                m_isTerminating = true;
            }
            else if (what == CRITICALPACKAGEINSTALLED)
            {
                QString packageId = parsedJson.value(PARAMS).toMap()[PACKAGE_ID].toString();
                /*
                 Appsequncer template would be configured to have all critical packages and the required
                 action to be taken on above events. For example, on CRITICAL package events,

                 DOWNLOAD_STARTED    - Start the critical package download progress UI App
                 DOWNLOAD_COMPLETED  - Destroy the critical package download progress UI App
                 INSTALL_COMPLETED   - Based on appsequencer template, start the package
                 UNINSTALL_COMPLETED - Based on appsequencer template, destroy the package

                 Hence to handle all critical package related events, this interaction between sdlm service
                 and AppSequencer would be enhanced/refactored in future.
                */
                qDebug() << "received CRITICALPACKAGEINSTALLED for pkgid "<< packageId;
                startDefaultUI(packageId);
            }

        }//WHAT
    }
}

void AppSeqService::receive(const QString& type, const QString& senderName, const QByteArray& binaryPayload)
{
    Q_UNUSED(type);
    Q_UNUSED(senderName);
    Q_UNUSED(binaryPayload);
}

void AppSeqService::sendSOMMessage(const QString& canonicalId){
    if(canonicalId == ICS_CANONICALID ){
        qDebug()<<"Sending SOM message";
        QString jsonData = "{\"what\": \"STBState\",\"state\": \"On\" ,\"clientContext\": \"ctx\", \"payload\": {\"canonicalId\" : \"" + getServiceInfo().getCanonicalId() + "\"}}";
        getServiceClient()->broadcast(QString("type"),QString("LEDMgmt"),jsonData);
    }
}

void AppSeqService::processPackageMessages(const QString what, const QVariantMap &parsedJson)
{
    qTrace() << "processPackageMessages() " << what;

    // (1) Sequence of messages when installing a new package:
    // PackageManager -> AppSeqService:   "install" packageId
    // AppSeqService  -> PackageManager:  "getInfo" packageId
    // PackageManager -> AppSeqService:   "getInfo" packageInfo
    // AppSeqService start all services in packageInfo and wait for onStarted
    // broadcast onStarted -> AppSeqService
    // After all services started, AppSeqService-> PackageManager: "install" packageId

    // (2) Sequence of messages when upgrading a package:
    // PackageManager -> AppSeqService:   "install" packageIdWithVersion
    // AppSeqService checks packageId and found that it has version appended
    // AppSeqService  -> PackageManager:  "getInfo" oldPackageId (i.e. packageId without version)
    // PackageManager -> AppSeqService:   "getInfo" oldPackageInfo
    // AppSeqService stops all services in oldPackageInfo and wait for proxyDestroyed
    // broadcast proxyDestroyed -> AppSeqService
    // After all services are destroyed, AppSeqService-> PackageManager "getInfo" packageIdWithVersion
    // PackageManager -> AppSeqService:   "getInfo" packageInfoWithVersion
    // AppSeqService start all services in packageInfoWithVersion and wait for onStarted
    // broadcast onStarted -> AppSeqService
    // After all services started, AppSeqService-> PackageManager: "install" packageIdWithVersion

    if (what == GET_INFO) {

        if (parsedJson.contains(PAYLOAD)) {
            QVariantList services = parsedJson.value(PAYLOAD).toMap()[SERVICE_LIST].toList();
            foreach (QVariant serviceElement, services) {
                QVariantMap service = serviceElement.toMap();

                if (service.contains(ID_FIELD)) {
                    QString serviceId = service.value(ID_FIELD).toString();
                    if (m_pkgIdOld.isEmpty()) // New package
                    {
                        QString canId = m_pkgIdforServices + "/" + serviceId;

                        startService(canId);
                        m_serviceIdsWait.append(canId);
                        qTrace() << "starting service " << canId << " and wait...";
                    }
                    else // old package
                    {
                        // This is an upgrade, need to stop services in the old package and then start the services in the new package
                        // Stop the service(s) in the old package first
                        if (service.contains(STATUS_FIELD))
                        {
                            QString status = service.value(STATUS_FIELD).toString();
                            QString canId = m_pkgIdOld + "/" + serviceId;

                            qTrace() << "status of old package service " << canId << " is " << status;
                            if (status == "STARTED")
                            {
                                qTrace() << "destroy service " << canId << " and wait...";
                                QDBusInterface interface("com.cisco.cmaf.serviceproxymanager", "/serviceproxymanager", "com.cisco.cmaf.serviceproxymanager");
                                interface.asyncCall("destroy", canId);
                                m_serviceIdsWait.append(canId);
                            }
                        }
                    }
                }
            }

            // Check for uiList in case a UI crashed and we requested its manifest using getInfo
            QVariantList userIds = parsedJson.value(PAYLOAD).toMap()[UI_LIST].toList();
            QString packageId = parsedJson.value(PACKAGE_ID).toString();
            QString appType = parsedJson.value(APPLICATION_TYPE).toString();

            if (userIds.size() == 1)
            {
                qTrace() << "Log:: This is the upgrade scenario with only one UI in package";
                QVariant uiElement = userIds[0];
                upgradeUI(uiElement);
            }
            else
            {
                // Traverse the uiList
                foreach (QVariant uiElement, userIds)
                {
                    QVariantMap ui = uiElement.toMap();

                    if (ui.contains(ID_FIELD))
                    {
                        QString uiId = ui.value(ID_FIELD).toString();

                        // Check if this is a crashed UI
                        if ((!m_crashedUI.isEmpty()) && (uiId == m_crashedUI.split("/").at(1)) && (packageId == m_crashedUI.split("/").at(0)))
                        {
                            // At this point, we only restart "CORE" type UI Applications
                            if (appType != APPLICATION_TYPE_CORE)
                            {
                                qMilestone() << "NOT restarting crashed UI " << m_crashedUI << ". It is of type " << appType << " and not " << APPLICATION_TYPE_CORE;
                            }
                            else
                            {
                                // Check the restart counter
                                if ((!m_uiRetryCounter.contains(m_crashedUI)) || (m_uiRetryCounter[m_crashedUI] < MAX_UI_RESTART_COUNT))
                                {
                                    // Restart the UI
                                    restartUIApp(m_crashedUI);
                                    qMilestone() << "Restarting crashed UI " << m_crashedUI << ". Restart count = " << m_uiRetryCounter[m_crashedUI];
                                }
                                else
                                {
                                    qCritical() << "NOT restarting UI " << m_crashedUI << ". It already crashed " << MAX_UI_RESTART_COUNT << " times";
                                }
                            }

                            // Reset the canonicalId
                            m_crashedUI = "";
                        }
                    }
                }
            }

            if (!m_pkgIdOld.isEmpty() && m_serviceIdsWait.isEmpty())
            {
                qTrace() << "AppSeqService: no service(s) in old package " << m_pkgIdOld << " is STARTED, calling getInfo on new package " << m_pkgIdforServices;
                m_pkgIdOld.clear(); // clear this variable so we know the next getInfo is for the new package
                QString jsonData = "{\"what\": \"getInfo\", \"clientContext\": \"ctx\", \"params\": {\"packageId\" : \"" + m_pkgIdforServices + "\"}}";
                getContext()->getServiceManager()->send(DBUS_COMMON::APP_SEQUENCER_SERVICE, PACKAGE_MANAGER_SERVICE_NAME, "type", PACKAGE_MANAGER_CMD_METHOD, jsonData);
            }
        }
    }
    else if (what == INSTALL) {

        if (parsedJson.contains(PAYLOAD)) {

            QString packageId = parsedJson.value(PAYLOAD).toMap()[PACKAGE_ID].toString();

            if (isInstallInProgress()) // only allow one active installation
            {
                finishInstallPackage(packageId, false); // error
            }
            else
            {
                m_installTimerId = startTimer(INSTALL_TIMEOUT);
                qTrace() << "Install timer started " << m_installTimerId;

                //store the packageId for the services to generate the canonical Id
                //the packageId is not available when getInfo() is returned from packageManagerService
                m_pkgIdforServices = parsedJson.value(PAYLOAD).toMap()[PACKAGE_ID].toString();

                QString originalPackageId = PackageInfo::getPackageIdWithoutVersion(m_pkgIdforServices);
                if (originalPackageId != m_pkgIdforServices)
                {
                    // This is an upgrade
                    m_pkgIdOld = originalPackageId;

                    // Get the status of services in the old package
                    QString jsonData = "{\"what\": \"getInfo\", \"clientContext\": \"ctx\", \"params\": {\"packageId\" : \"" + m_pkgIdOld + "\"}}";
                    getContext()->getServiceManager()->send(DBUS_COMMON::APP_SEQUENCER_SERVICE, PACKAGE_MANAGER_SERVICE_NAME, "type", PACKAGE_MANAGER_CMD_METHOD, jsonData);
                }
                else
                {
                    // This is a new install
                    m_pkgIdOld.clear();

                    // Get the services in the new package
                    QString jsonData = "{\"what\": \"getInfo\", \"clientContext\": \"ctx\", \"params\": {\"packageId\" : \"" + m_pkgIdforServices + "\"}}";
                    getContext()->getServiceManager()->send(DBUS_COMMON::APP_SEQUENCER_SERVICE, PACKAGE_MANAGER_SERVICE_NAME, "type", PACKAGE_MANAGER_CMD_METHOD, jsonData);
                }
                m_serviceIdsWait.clear();
                m_serviceIdsNew = m_serviceIds; // make a temporary copy for use during install/upgrade
            }
        }
    }
    else if (what == UNINSTALL) {

        if (parsedJson.contains(PAYLOAD)) {
            QString pkgId = parsedJson.value(PAYLOAD).toMap()[PACKAGE_ID].toString();

            bool bneedUpdated = false;
            foreach (QString id, m_serviceIds) {
                int i = id.indexOf('/');
                if (i > 0 && id.left(i) == pkgId) {
                    m_serviceIds.removeOne(id);
                    qTrace() << "remove service id " << id << " from m_serviceIds " << m_serviceIds;
                    bneedUpdated = true;
                }
            }
            if (bneedUpdated)
                updateAppSeqFileContent();
        }
    }
}

void AppSeqService::upgradeUI(const QVariant &uiElement)
{
    QVariantMap ui = uiElement.toMap();
    QString canId = NULL;

    if (ui.contains(ID_FIELD))
    {
        QString uiId = ui.value(ID_FIELD).toString();
        if (m_pkgIdOld.isEmpty()) // New package
        {
            // We save this variable before calling finishInsallPackage because
            // finishInsallPackage will clear m_pkgIdforServices and we will loose the packageId
            QString originalPackageId = PackageInfo::getPackageIdWithoutVersion(m_pkgIdforServices);
            finishInstallPackage(m_pkgIdforServices,true);
            canId = originalPackageId + "/" + uiId;
            launchUIApp(canId);
            qDebug() << "starting UI " << canId ;
        }
        else if (ui.contains(STATUS_FIELD))
        {
            QString status = ui.value(STATUS_FIELD).toString();

            qDebug() << "Log:: status of old package UI" << canId << " is " << status;
            if (status == "STARTED" || status == "STOPPED" || status == "CREATED" || status == "STOPPING")
            {
                canId = m_pkgIdOld + "/" + uiId;
                qDebug() << "destroy UI" << canId << " and wait...";
                QDBusInterface interface("com.cisco.cmaf.appproxymanager", "/appproxymanager", "com.cisco.cmaf.appproxymanager");
                interface.asyncCall("destroy", canId);
                m_serviceIdsWait.append(canId);
            }
            else
            {
                qDebug() << "Log:: finishInstall as previous UI is not started";
                finishInstallPackage(m_pkgIdforServices,true);
            }
        }
    }
}


void AppSeqService::startDefaultUI(const QString packageId)
{
//starting default app if it is installed by CMAF as a critical package
    if ( m_defaultAppLaunched == false )
    {
        int i = m_defaultAppId.indexOf('/');
        if (i > 0 && m_defaultAppId.left(i) == packageId)
        {
            qDebug() << "Launching DefaultApp "<<m_defaultAppId;
            launchUIApp(m_defaultAppId);
        }
    }
}


bool AppSeqService::checkAppSeqFileDir(const QString& dirpath)
{
    bool retval = true;
    if (!dirpath.isEmpty()) {

        QDir ls_dir(dirpath);
        if(ls_dir.exists() == false) {
            if (ls_dir.mkpath(dirpath)==false) {
                retval = false;
                qCritical() << "Unable to create path " << dirpath;
            }
        }
    } else {
        retval= false;
    }
    return retval;
}

QString AppSeqService::readFile(const QString &absoluteFilePath)
{
    QString content = QString();

    QFile file(absoluteFilePath);
    if (!file.open(QIODevice::ReadOnly)) {
        qDebug() << "Unable to read file at " << absoluteFilePath;
    } else {
        content = file.readAll();
        qTrace() << "Read from absoluteFilePath: " << absoluteFilePath;
        file.close();
    }

    return content;
}

int AppSeqService::writeFile(const QString& filepath, const QString& content)
{
    QFile file(filepath);
    if (!file.open(QIODevice::WriteOnly)) {
        qWarning() << "Error writing to file " << filepath;
        return -1;
    }

    int written = file.write(content.toStdString().c_str());
    qTrace() << "Wrote " << written << " bytes to " << filepath;
#ifdef STB_PROFILE
    int ret;
    file.flush();
    ret = fsync(file.handle()); // Flush the contents to avoid file corruption (KDDM-721)
    if (ret != 0)
        qDebug() << "fsync returned " << QString::number(ret) << ". errno = " << QString::number(errno);
#endif // STB_PROFILE
    file.close();

    // Return the number of bytes written
    return written;
}

// Check if the AppSeq template is empty and revert to the backup, if possible
bool AppSeqService::checkAppSeqFile()
{
    QFile file0(APP_SEQ_TEMPLATE_BACKUP);
    QFile file1(APP_SEQ_TEMPLATE_URL);
    bool success = false;

    // Check if the template is empty
    int size1 = 0;
    if (file1.open(QIODevice::ReadOnly)) {
        size1 = file1.size();
        file1.close();
    }
    if (size1 > 0)
        success = true;
    else {
        qWarning() << "The template " << APP_SEQ_TEMPLATE_URL << " is empty! Reverting to the backup";
        int size0 = 0;
        if (file0.open(QIODevice::ReadOnly)) {
            size0 = file0.size();
            file0.close();
        }
        if (size0 > 0) {

            // Remove the empty template and restore the backup
            if ((!file1.remove()) || (!file0.rename(APP_SEQ_TEMPLATE_URL))) {
                qCritical() << "Failed to restore the backup template " << APP_SEQ_TEMPLATE_BACKUP;
            }
            else {
                success = true;
            }
        }
        else {
            qCritical() << "The backup template " << APP_SEQ_TEMPLATE_BACKUP << " is empty!";
        }
    }
    return success;
}

bool AppSeqService::updateAppSeqFileContent()
{
    bool bSuccess = false;
    QJsonObject newJsonObject;
    QJsonArray fiaListJsonArray;
    QJsonArray platformServiceListJsonArray;
    QJsonArray serviceListJsonArray;

    newJsonObject[APP_SEQ_DESCRIPTION_FIELD]= APP_SEQ_DESCRIPTION ;
    newJsonObject[APP_SEQ_VERSION_FIELD]=APP_SEQ_VERSION;
    newJsonObject[APP_SEQ_CLOUD_OFFLINE_TIMEOUT]= m_CloudOfflineTimeout;

    foreach (FIAInfo info, m_FIAList) {
        QJsonObject fiaElement;
        if (info.isService())
            fiaElement[APP_SEQ_SERVICE_ID_FIELD] = info.getId();
        else
            fiaElement[APP_SEQ_APP_ID_FIELD] = info.getId();

        fiaElement[APP_SEQ_RUNALWAYS_FIELD] = info.shouldAlwaysRun();
        fiaElement[APP_SEQ_STATE_FIELD] = info.getState();
        fiaListJsonArray.append(fiaElement);
    }
    newJsonObject[APP_SEQ_FIA_BLOCK_FIELD] = fiaListJsonArray;

    foreach (QString pserviceId, m_platformserviceIds) {
        QJsonObject serviceElement;
        serviceElement[ID_FIELD] = pserviceId;
        platformServiceListJsonArray.append(serviceElement);
    }
    newJsonObject[APP_SEQ_PLATFORM_SERVICES_FIELD] = platformServiceListJsonArray;

    foreach (QString serviceId, m_serviceIds) {
        QJsonObject serviceElement;
        serviceElement[ID_FIELD] = serviceId;
        serviceListJsonArray.append(serviceElement);
    }
    newJsonObject[APP_SEQ_SERVICES_BLOCK_FIELD] = serviceListJsonArray;

    if (!m_defaultAppId.isEmpty())
        newJsonObject[APP_SEQ_DEFAULT_APPLICATION_FIELD] = m_defaultAppId;

    if (!m_useCloud.isEmpty())
        newJsonObject[APP_SEQ_ENABLE_CLOUD_CHECK_FIELD] = (m_useCloud == "true") ? true : false;

    QJsonDocument newJsonDoc;
    newJsonDoc.setObject(newJsonObject);

    // Make sure the output folder exists (this should be a nop, the folder is created at start-up)
    if (!checkAppSeqFileDir(APP_SEQ_TEMPLATE_DIR)) {
        qCritical() << "FAILED to create template " << APP_SEQ_TEMPLATE_DIR;
        return false;
    }

    // Generate a new template string and make sure it has contents
    QString content = newJsonDoc.toJson();
    if (!content.size()) {
        qCritical() << "Generated template is empty!";
    }
    else {
        // Back up the current template; Remove any existing backup
        // (only if the current template is not empty to avoid overwriting the only good copy)
        QFile file0(APP_SEQ_TEMPLATE_BACKUP);
        QFile file1(APP_SEQ_TEMPLATE_URL);
        int size1 = 0;
        if (file1.open(QIODevice::ReadOnly)) {
            size1 = file1.size();
            file1.close();
        }
        if (size1 > 0) {
            file0.remove();

            // Back up the existing template
            // If that fails, rename it instead
            if (!file1.copy(APP_SEQ_TEMPLATE_BACKUP)) {
                qCritical() << "FAILED to back up the current template " << APP_SEQ_TEMPLATE_URL;
                file1.rename(APP_SEQ_TEMPLATE_BACKUP);
            }
        }

        int written = writeFile(APP_SEQ_TEMPLATE_URL, content);
        if (written != content.size()) {
            qCritical() << "FAILED to write out entire template " << APP_SEQ_TEMPLATE_URL << "! Wrote " << written << " of " << content.size() << " bytes";;
        }
        else {
            // appseqtemplate.json was successfully updated
            bSuccess = true;
        }
    }
    return bSuccess;
}

void AppSeqService::startService(const QString& canonicalId)
{
    if (!m_serviceRetryCounter.contains(canonicalId)){
         m_serviceRetryCounter.insert(canonicalId,0);
    } else {
        m_serviceRetryCounter[canonicalId] += 1;
    }

    if (m_useSystemd)
    {
        qTrace() << "Systemd is enabled, calling startAsync";
        getContext()->getServiceManager()->startAsync(canonicalId);
    }
    else
    {
        qTrace() << "Systemd is not enabled, calling start";
        getContext()->getServiceManager()->start(canonicalId);
    }

    m_aliveIds.append(canonicalId);
}

void AppSeqService::stopService(const QString& canonicalId)
{
    getContext()->getServiceManager()->destroy(canonicalId);
}

void AppSeqService::restartUIApp(const QString& canonicalId)
{
    // Add the UI to the retry counter hash table
    if (!m_uiRetryCounter.contains(canonicalId)) {
         m_uiRetryCounter.insert(canonicalId, 1);
    } else {
        m_uiRetryCounter[canonicalId] += 1;
    }

    // Launch the UI App
    launchUIApp(canonicalId);
}

void AppSeqService::enableWebDriver(bool enable)
{
    bool isService = false;

    if (m_webDriverEnabled == enable)
        return;

    if (m_wdChangeInProgress)
    {
        qWarning() << "Changing WebDriver setting in progress, cannot " << (enable? "enable" : "disable") << " WebDriver";
        return;
    }

    qWarning() << "Changing WebDriver setting from " << m_webDriverEnabled << " to " << enable;

    m_wdChangeInProgress = true;
    m_webDriverEnabled = enable;

    // Stop current running FIA, default app or CloudOfflineCheck app.
    // Only one of them can be running at any given time...
    if (m_bootUpCheck & DEFAULTAPP_LAUNCHED)
    {
        if (m_aliveIds.contains(m_defaultAppId))
            m_wdDestroyAppId = m_defaultAppId;
    }
    else if (!(m_bootUpCheck & FIA_READY))
    {
        if (m_indexFIAInProgress >= 0)
        {
            // current FIA app
            FIAInfo &info = (FIAInfo &) m_FIAList.at(m_indexFIAInProgress);
            if (m_aliveIds.contains(info.getId()))
            {
                m_wdDestroyAppId = info.getId();
                isService = info.isService();
            }
        }
    }
    else if (m_CloudOfflineCheck && m_CloudOfflineCheck->isAppAlive())
    {
        m_wdDestroyAppId = m_CloudOfflineCheck->getAppId();
        delete m_CloudOfflineCheck;
        m_CloudOfflineCheck = NULL;
    }

    if (!m_wdDestroyAppId.isEmpty())
    {
        // Found an app that is running, so stop it now and wait for proxyDestroyed
        qDebug() << "stopping " << m_wdDestroyAppId << ", isService " << isService;
        if (isService)
            stopService(m_wdDestroyAppId);
        else
            destroyUIApp(m_wdDestroyAppId);
        // Add timer to wait for proxyDestroyed message
        m_wdProxyDestroyTimer.start(PROXY_DESTROYED_TIMEOUT);
    }
    else
    {
        // Did not find any app that needs to be stopped, so restart all UI apps
        restartAllUIApps();
    }
}

void AppSeqService::restartAllUIApps()
{
    // notify CMAF of webdriver setting change
    getContext()->getUserInterfaceManager()->enableWebDriver(m_webDriverEnabled);

    if (m_webDriverEnabled)
    {
        qDebug() << "restarting all FIAs";

        // Reset the following so we can start all FIAs and default app again
        m_wdDestroyAppId.clear();
        m_indexFIAInProgress = -1;
        m_bootUpCheck &= ~(DEFAULTAPP_LAUNCHED | FIA_READY);

        if (!startNextFIA())
        {
            m_wdChangeInProgress = false;
            // no FIA started, update and process FIA_READY status,
            // which might start the default app
            processStatusUpdate(FIA_READY);
        }
    }
    else if (!m_wdDestroyAppId.isEmpty())
    {
        // only need to relaunch the current app when disabling web driver
        QString appId = m_wdDestroyAppId;
        qDebug() << "restarting " << m_wdDestroyAppId;
        m_wdDestroyAppId.clear();

        if (m_indexFIAInProgress >= 0)
        {
            // current FIA app
            FIAInfo &info = (FIAInfo &) m_FIAList.at(m_indexFIAInProgress);
            if (appId != info.getId())
                qWarning() << "this should not happen, launching " << info.getId() << " instead of " << appId;
            if (info.isService())
                startService(info.getId());
            else
                launchUIApp(info.getId());
        }
        else if (appId == CloudOfflineCheck::getAppId())
        {
            m_CloudOfflineCheck = new CloudOfflineCheck();
            m_CloudOfflineCheck->start(0);  // start immediately
        }
        else
        {
            // default app
            launchUIApp(appId);
        }
    }

    m_wdChangeInProgress = false;
}

void AppSeqService::proxyDestroyTimeout()
{
    // Timed out waiting for proxyDestroyed from m_wdDestroyAppId
    m_wdProxyDestroyTimer.stop();
    qCritical() << "Cannot " << (m_webDriverEnabled? "enable" : "disable") << " WebDriver. Did not receive "
               << PROXYDESTROYED << " from " << m_wdDestroyAppId << " within " << m_wdProxyDestroyTimer.interval() << "ms";

    m_wdDestroyAppId.clear();
    m_webDriverEnabled = !m_webDriverEnabled; // reset the webDriverEnabled flag so we can try again
}

void AppSeqService::finishInstallPackage(const QString &packageId, bool bSuccess)
{
    // Stop install timer if started
    if (m_installTimerId != 0)
    {
        qTrace() << "Install timer " << m_installTimerId << " killed";
        int timerId = m_installTimerId;
        m_installTimerId = 0;
        killTimer(timerId);
    }

    // Create the "installed" event
    QJsonObject installedJsonEvent;
    QJsonObject payload;

    installedJsonEvent[WHAT] = INSTALL;
    payload[PACKAGE_ID] = packageId;

    if (bSuccess)
    {
        installedJsonEvent[STATUS_FIELD] = "success";

        // Add the payload
        payload[URL] = "";
        installedJsonEvent[PAYLOAD] = payload;
    }
    else
    {
        installedJsonEvent[STATUS_FIELD] = "failure";

        // Add the payload
        payload[MESSAGE] = QString("Package not installed");
        installedJsonEvent[ERROR] = payload;
    }

    QJsonDocument resultJsonDocument(installedJsonEvent);
    qTrace() << resultJsonDocument.toJson(QJsonDocument::Compact);

    if (!bSuccess)
    {
        // Install new package failed, stop all services that we have started in the new package
        foreach (QString service, m_serviceIdsNew)
        {
            if (!m_serviceIds.contains(service))
            {
                qDebug() << "finishInstallPackage() upgrade failed - destroying service " + service;
                QDBusInterface interface("com.cisco.cmaf.serviceproxymanager", "/serviceproxymanager", "com.cisco.cmaf.serviceproxymanager");
                interface.asyncCall("destroy", service);
            }
        }
        // For upgrades, services in original package will be restarted by PackageManager when it finish the upgrade request
        // after receiving the message sent below
    }

    // Send message to PackageManager service to finish the install/upgrade
    getContext()->getServiceManager()->send(DBUS_COMMON::APP_SEQUENCER_SERVICE, PACKAGE_MANAGER_SERVICE_NAME,
                                            "type", PACKAGE_MANAGER_CMD_METHOD, resultJsonDocument.toJson(QJsonDocument::Compact));

    // Cleanup
    m_pkgIdforServices.clear();
    m_pkgIdOld.clear();
    m_serviceIdsWait.clear();
    m_serviceIdsNew.clear();
}

bool AppSeqService::processFIAMessage(bool bStarted, QString canonicalId)
{
    bool bProcessed = false;
    qDebug() << "processFIAMessage() " << (bStarted? "onStarted" : "onStopped") << " received for " << canonicalId;

    FIAInfo &info = (FIAInfo &) m_FIAList.at(m_indexFIAInProgress);

    // Update the state of FIA application (with canonicalId)
    if (canonicalId == info.getId())
    {
        if (bStarted)
        {
            info.setState(FIA_STATE_STARTED);
            qMilestone() << "received onStarted signal from FIA " << canonicalId;
        }
        else // onStopped success
        {
            // do not update the state of FIA if FIA is stopped by cmaf when terminating
            if (!m_isTerminating)
            {
                info.setState(FIA_STATE_SUCCESS);
                qMilestone() << "received onStopped signal from FIA " << canonicalId;

                if (!m_wdChangeInProgress)
                {
                    // start the next FIA in the list
                    if (!startNextFIA())
                    {
                        // if no FIA started
                        processStatusUpdate(FIA_READY);
                    }
                }
                else
                {
                    qWarning() << "Changing WebDriver setting in progress, not starting next FIA";
                }
            }
        }
        bProcessed = true;
        // Update template file
        updateAppSeqFileContent();
    }
    return bProcessed;
}

bool AppSeqService::startNextFIA(void)
{
    bool bNewFIAStarted = false;
    for (int i = m_indexFIAInProgress+1; i < m_FIAList.size(); i++)
    {
        FIAInfo info = m_FIAList.at(i);
        if (info.shouldAlwaysRun() || info.getState() != FIA_STATE_SUCCESS)
        {
            if (info.isService())
            {
                qDebug() << "Starting FIA Service " << info.getId();
                startService(info.getId());
            }
            else
            {
                qDebug() << "Launching FIA UI " << info.getId();
                launchUIApp(info.getId());
            }
            qMilestone() << "launching FIA " << info.getId();
            m_indexFIAInProgress = i;
            bNewFIAStarted = true;
            break;
        }
    }

    if (!bNewFIAStarted)
        m_indexFIAInProgress = -1;

    return bNewFIAStarted;
}

void AppSeqService::resetFIAStatus()
{
    if (!m_FIAList.isEmpty()) {
        int count = m_FIAList.size();
        for (int i = 0; i <count; i++ ) {
            FIAInfo &info = (FIAInfo &) m_FIAList.at(i);
            info.setState(FIA_STATE_INITIAL);
        }
        updateAppSeqFileContent();
    }
}

void AppSeqService::resetFIAStatus(QString canonicalId)
{
    if (!m_FIAList.isEmpty()) {
        int count = m_FIAList.size();
        for (int i = 0; i <count; i++ ) {
            FIAInfo &info = (FIAInfo &) m_FIAList.at(i);
            if (canonicalId == info.getId())
            {
                info.setState(FIA_STATE_INITIAL);
                updateAppSeqFileContent();
                break;
            }
        }
    }
}

void AppSeqService::processStatusUpdate(int status)
{
    int prevVal = m_bootUpCheck;
    m_bootUpCheck |= status;
    qTrace() << "processStatusUpdate() updating m_bootUpCheck from " << prevVal << " to " << m_bootUpCheck;

    if (m_bootUpCheck != prevVal) // status has changed
    {
        switch(status)
        {
            case FIA_READY:
            {
                // no more FIA apps to be launched, start the offline check here
                if (!m_CloudOfflineCheck) {
                    m_CloudOfflineCheck = new CloudOfflineCheck();
                    m_CloudOfflineCheck->start(m_CloudOfflineTimeout);
                }

                // intentional fall thru'
            }
            case SERVICES_READY:
            {
                if (status == SERVICES_READY)
                    qMilestone() << "Services launched";
                else
                    qMilestone() << "FIA completed";

                if ((m_bootUpCheck & READY_TO_START_DEFAULT_APP) == READY_TO_START_DEFAULT_APP)
                {
                    // Need to re-check if cloud is connected first before launching default app
                    startDefaultAppIfCloudConnected();
                }
                break;
            }
            case CLOUD_CONNECTED:
            {
                qMilestone() << "received " << CLOUD_CONNECTIVITY << " signal,status=" << CLOUD_CONNECTIVITY_ONLINE;
                startCloudServices();
                break;
            }
            default:
                break;
        }
    }
}

void AppSeqService::startDefaultAppIfCloudConnected()
{
    // stop the cloud connectivity timer, if it is running
    if (m_CloudOfflineCheck) {
        m_CloudOfflineCheck->stop();

        delete m_CloudOfflineCheck;
        m_CloudOfflineCheck = NULL;
    }

    if (m_wdChangeInProgress) {
        qWarning() << "Changing WebDriver setting in progress, not starting default app " << m_defaultAppId;
        return;
    }

    if (isCloudConnectivityEnabled()) {
        // Make sure cloud is connected before launching default app
        if (requestCloudConnectivity())
        {
            qMilestone() << "cloud online, launching default application " << m_defaultAppId;
            launchUIApp(m_defaultAppId);
            processStatusUpdate(DEFAULTAPP_LAUNCHED);
        }
        else
        {
            qWarning() << "cloud offline, cannot launch default application " << m_defaultAppId << ", start timer to re-check cloud connectivity";
            m_CloudConnectivityTimerId = startTimer(m_CloudConnectivityInterval);
        }
    }
    else
    {
        launchUIApp(m_defaultAppId);
        processStatusUpdate(DEFAULTAPP_LAUNCHED);
    }
}

void AppSeqService::timerEvent(QTimerEvent *event)
{
    if (event->timerId() == m_installTimerId)
    {
        qTrace() << "Install timer " << m_installTimerId << " timed out in " << INSTALL_TIMEOUT << "ms";

        finishInstallPackage(m_pkgIdforServices, false); // error
    }
    else if (event->timerId() == m_CloudConnectivityTimerId)
    {
        // Kill the timer
        killTimer(m_CloudConnectivityTimerId);
        m_CloudConnectivityTimerId = 0;

        startDefaultAppIfCloudConnected();
    }
}

void AppSeqService::startNsa(QDBusInterface& interface)
{
    QString state;
    foreach (FIAInfo iInfo, m_FIAList) {
        if (iInfo.getId() == NSA_CANONICALID) {
            state = iInfo.getState();
            break;
        }
    }
    if (state != FIA_STATE_INITIAL ) {
        qDebug() << "Starting NSA by intent" ;
        Intent intent = Intent("http://www.cisco.com/FIA_NSAlaunch", "text/uri-list", "{\"resetSettings\":false,\"showDisclaimer\":false,\"forceReconfigureNetwork\":false,\"defaultWired\":true}");
        interface.asyncCall("start", QVariant::fromValue(intent));
    }
    else {
        qDebug() << "Starting NSA by canonicalId" ;
        interface.asyncCall("start", NSA_CANONICALID);
    }
}

void AppSeqService::launchUIApp(const QString& canonicalId)
{
    qDebug() << "launching " << canonicalId;

    QDBusInterface interface("com.cisco.cmaf.appproxymanager", "/appproxymanager", "com.cisco.cmaf.appproxymanager");

    if (canonicalId == NSA_CANONICALID) {
        startNsa(interface);
    }
    else {
        interface.asyncCall("start", canonicalId);
    }
    m_aliveIds.append(canonicalId);
}

void AppSeqService::destroyUIApp(const QString& canonicalId)
{
    qDebug() << "destroying " << canonicalId;
    QDBusInterface interface("com.cisco.cmaf.appproxymanager", "/appproxymanager", "com.cisco.cmaf.appproxymanager");
    interface.asyncCall("destroy", canonicalId);
}

void AppSeqService::csdaCloudConnectivity(QString what, QString status)
{
    qWarning() << "got csda signal " << what << " status " << status;
    if (what == "CloudConnectivity" && status == "online") {
        qDebug() << "got csda signal CloudConnectivity status online";
        processStatusUpdate(CLOUD_CONNECTED);
    }
}

bool AppSeqService::isCloudConnectivityEnabled()
{
    if (!m_useCloud.isEmpty()) {
        return (m_useCloud == "true") ? true : false;
    }
    return USE_CLOUD_DEFAULT;
}

bool AppSeqService::checkCloudConnectivity()
{
    bool bCloudConnected;

    // Check if we received the D-Bus signal from VWS
    if (m_bootUpCheck&CLOUD_CONNECTED)
    {
        // No need to check again
        bCloudConnected = true;
    }
    else
    {
        // Check for cloud connectivity
        bCloudConnected = requestCloudConnectivity();

        // Check the status
        if (bCloudConnected) {
            // Update the status and launch the UI if all pre-requisites are met
            processStatusUpdate(CLOUD_CONNECTED);
        }
    }
    return bCloudConnected;
}

bool AppSeqService::requestCloudConnectivity()
{
    bool bCloudConnected = false;
    QEventLoop eventLoop;
    QNetworkAccessManager mgr;
    QTimer timer;

    // Add a timeout for the REST Api call
    timer.setSingleShot(true);
    QObject::connect(&mgr, SIGNAL(finished(QNetworkReply*)), &eventLoop, SLOT(quit()));
    QObject::connect(&timer, SIGNAL(timeout()), &eventLoop, SLOT(quit()));
    timer.start(CLOUD_CONNECTIVITY_TIMEOUT);

    qDebug() << "Sending http request '" << CLOUD_CONNECTIVITY_URL << "'";
    QUrl url(CLOUD_CONNECTIVITY_URL);
    QNetworkRequest req(url);
    QNetworkReply *reply = mgr.get(req);
    eventLoop.exec(); // blocks stack until "finished()" has been called, or timeout occurs

    // Check if the request timed out
    // TODO: This log line can be demoted to info or debug once VWS has been confirmed working
    if (!timer.isActive()) {
        qWarning() << "http request '" << CLOUD_CONNECTIVITY_URL << "' timed out";
    }

    // Parse the response, if one was received
    if (reply->error() == QNetworkReply::NoError) {
        QString msg = QString((reply->readAll()));
        qDebug() << "Response: Success" << msg;
        QJsonParseError err;
        QJsonDocument configDoc = QJsonDocument::fromJson(msg.toUtf8(), &err);
        if (err.error == QJsonParseError::NoError) {
            QVariantMap parsedJson = configDoc.object().toVariantMap();
            if (parsedJson.contains(CLOUD_CONNECTIVITY)) {
                QString conn = parsedJson.value(CLOUD_CONNECTIVITY).toString();
                qDebug() << "connectivity = " << conn;
                if (!conn.compare(CLOUD_CONNECTIVITY_ONLINE)) {
                    bCloudConnected = true;
                }
            }
        }
    }
    else {
        qWarning() << "Error = " << reply->errorString();  // method name is already logged
    }

    delete reply;
    qDebug() << "Ended. Cloud connectivity = " << bCloudConnected ;
    return bCloudConnected;
}

bool AppSeqService::appSeqTemplateMergeCheck(const QString& templateOld)
{
    bool ret = false;

    // Attempt to read the previous template file
    QString appSeqTemplateIn = readFile(templateOld);
    if (appSeqTemplateIn.size() > 0) {

        // Attempt to read the new template file
        QString appSeqTemplateOut = readFile(APP_SEQ_TEMPLATE_URL);
        if (appSeqTemplateOut.size() > 0) {

            // Merge the templates
            if (appSeqTemplateMerge(appSeqTemplateIn, appSeqTemplateOut)) {

                // Check the merged template size
                if (appSeqTemplateOut.size() == 0) {
                    qWarning() << "Merged template json is empty!";
                }

                // Write the merged template file
                else if (writeFile(APP_SEQ_TEMPLATE_URL, appSeqTemplateOut) != appSeqTemplateOut.size()) {
                    qWarning() << "Failed to write the merged template!";
                }
                else {
                    // The merged template was successfully written to the disk
                    QFile::remove(templateOld);
                    ret = true;
                }
            }
        }
    }

    // Keep the old template as a backup (If the merge failed)
    if (!ret)
        QFile::rename(templateOld, APP_SEQ_TEMPLATE_BACKUP);
    return ret;
}

bool AppSeqService::appSeqTemplateMerge(const QString& templateOld, QString& templateNew)
{
    QHash<QString, QString> fiaAppsState;
    QJsonParseError err;
    bool ret = false;

    // Parse the old template
    QJsonDocument configDoc = QJsonDocument::fromJson(templateOld.toUtf8(), &err);
    if (err.error != QJsonParseError::NoError) {
        qWarning() << "Error parsing template file (old): " << err.errorString();
    } else {
        QVariantMap parsedJson = configDoc.object().toVariantMap();

        // Check for FIA Apps in the old template
        if (parsedJson.contains(APP_SEQ_FIA_BLOCK_FIELD)) {
            QVariantList firstInstallApps = parsedJson.value(APP_SEQ_FIA_BLOCK_FIELD).toList();

            foreach (QVariant firstInstallAppElement, firstInstallApps) {
                QVariantMap app = firstInstallAppElement.toMap();
                QString id;
                QString state = FIA_STATE_INITIAL;

                // Get the App ID
                if (app.contains(APP_SEQ_APP_ID_FIELD)) {
                    id = app.value(APP_SEQ_APP_ID_FIELD).toString();
                } else if (app.contains(APP_SEQ_SERVICE_ID_FIELD)) {
                    id = app.value(APP_SEQ_SERVICE_ID_FIELD).toString();
                }

                if ((!id.isEmpty()) && (app.contains(APP_SEQ_STATE_FIELD))) {
                    state = app.value(APP_SEQ_STATE_FIELD).toString();

                    // Save the FIA App's current state
                    qTrace() << "info:FIA id:" << id << ", state:" << state;
                    fiaAppsState.insert(id, state);
                }
            }
        } else {
            qTrace() << "No FIA Apps in old template file";
        }
    }

    // The merged FIA array
    QJsonArray fiaListJsonArray;

    // Parse the new template
    configDoc = QJsonDocument::fromJson(templateNew.toUtf8(), &err);
    if (err.error != QJsonParseError::NoError) {
        qWarning() << "Error parsing template file (new): " << err.errorString();
    } else {
        QVariantMap parsedJson = configDoc.object().toVariantMap();

        // Check the FIA Apps in the new template
        if (parsedJson.contains(APP_SEQ_FIA_BLOCK_FIELD)) {
            QVariantList firstInstallApps = parsedJson.value(APP_SEQ_FIA_BLOCK_FIELD).toList();

            foreach (QVariant firstInstallAppElement, firstInstallApps) {
                QVariantMap app = firstInstallAppElement.toMap();
                QString id;
                QString state = FIA_STATE_INITIAL;
                QJsonObject fiaElement;

                // Get the App ID
                if (app.contains(APP_SEQ_APP_ID_FIELD)) {
                    id = app.value(APP_SEQ_APP_ID_FIELD).toString();
                } else if (app.contains(APP_SEQ_SERVICE_ID_FIELD)) {
                    id = app.value(APP_SEQ_SERVICE_ID_FIELD).toString();
                }

                // Check if this App is in our list
                if (fiaAppsState.contains(id)) {
                    // Restore the previous state
                    qTrace() << "info:FIA " << id << ": From state " << app.value(APP_SEQ_STATE_FIELD).toString() << " to state " << fiaAppsState[id];
                    fiaElement[APP_SEQ_STATE_FIELD] = fiaAppsState[id];
                    app[APP_SEQ_STATE_FIELD] = fiaAppsState[id];
                    ret = true; // Use the updated AppSeq template
                }

                // Copy the element
                fiaElement = fiaElement.fromVariantMap(app);

                // Add the app
                fiaListJsonArray.append(fiaElement);
            }
        } else {
            qTrace() << "No FIA Apps in new template file";
        }

        // Update the FIA Apps section
        QJsonObject newJsonObject = newJsonObject.fromVariantMap(parsedJson);
        newJsonObject[APP_SEQ_FIA_BLOCK_FIELD] = fiaListJsonArray;
        QJsonDocument newJsonDoc;
        newJsonDoc.setObject(newJsonObject);
        templateNew = newJsonDoc.toJson();
    }
    return ret;
}

void AppSeqService::DMUpdateSlot (QString key, QString value)
{
    int connectivitytimeout=0;
    bool isInt = false;

    qDebug() << "DMUpdateSlot key:" << key << " value: " << value;

    if(!key.isNull() && !key.isEmpty() && !value.isNull() && !value.isEmpty())
    {
        if (key == DM_NSAOFFLINETIMEOUT)
        {
            connectivitytimeout = value.toInt(&isInt);
            //convert min to milliseconds
            connectivitytimeout = connectivitytimeout*60*1000;
            if(isInt)
            {
                m_CloudOfflineTimeout = connectivitytimeout;
                if(updateAppSeqFileContent () != true)
                {
                    qWarning() << "Unable to update appseqtemplate";
                }
            }
            else
            {
                qWarning() << "Received value"<< value<<"is not an integer";
            }
        }
        else if (key == DM_STANDBY_INACTIVE_TIMER_TIMEOUT)
        {
            QString jsonData = "{\"what\":\"AutomaticStandby\", \"Type\":\"InactivityTimeoutUpdate\", \"Value\":\""+ value +"\"}";
            getServiceClient()->send(QString("IARMControlService"),QString("type"),QString("PowerMgmt"),jsonData);
        }
        else if (key == DM_STANDBY_CONFIRMATION_TIMER_TIMEOUT)
        {
            QString jsonData = "{\"what\":\"AutomaticStandby\", \"Type\":\"UserConfirmTimeoutUpdate\", \"Value\":\""+ value +"\"}";
            getServiceClient()->send(QString("IARMControlService"),QString("type"),QString("PowerMgmt"),jsonData);
        }
        else if (key == DM_WEBDRIVER_ENABLE)
        {
            QVariant v(value);
            enableWebDriver(v.toBool());
        }
    }
}
