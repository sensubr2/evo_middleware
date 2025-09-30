/*
 * Copyright Synamedia, All rights reserved
 */
#ifndef APPSEQSERVICE_H
#define APPSEQSERVICE_H

#include "Service.h"
#include "FIAInfo.h"
#include "Intent.h"

#include <QTimer>
#include <QTimerEvent>

// for IB we don't use this configuration presently
static const bool USE_CLOUD_DEFAULT = false;

#if defined(STB_PROFILE)
    static const QString APP_SEQ_TEMPLATE_DIR = "/mnt/flash/cmaf/" ;
#else
    static const QString APP_SEQ_TEMPLATE_DIR = "/tmp/cmaf/";
#endif

static const QString APP_SEQ_TEMPLATE_FILE = "appseqtemplate.json";
static const QString APP_SEQ_TEMPLATE_URL(APP_SEQ_TEMPLATE_DIR+APP_SEQ_TEMPLATE_FILE);
static const QString APP_SEQ_TEMPLATE_BACKUP = APP_SEQ_TEMPLATE_URL+".backup";
static const QString APP_SEQ_TEMPLATE_PREV = APP_SEQ_TEMPLATE_URL+".prev";

class QDBusInterface;
class CloudOfflineCheck : public QObject
{
    Q_OBJECT
public:
    CloudOfflineCheck();
    ~CloudOfflineCheck();

    void start(int timeout);
    void stop();

    static const QString &getAppId();
    void setAppStatus(bool bStarted);
    bool isAppAlive() { return m_appAlive; }

private slots:
    void launchApp();

private:
    QTimer m_CloudOfflineTimer;
    cmaf::Intent m_Intent;
    bool m_appAlive;
};

class AppSeqService : public cmaf::Service
{
    Q_OBJECT
public:
    AppSeqService();
    AppSeqService(const AppSeqService& other);
    virtual ~AppSeqService();

    virtual void onStart();
    virtual void onStop();
    virtual void receive(const QString& type, const QString& senderName, const QString& string1 = QString(), const QString& string2 = QString());
    virtual void receive(const QString& type, const QString& senderName, const QByteArray& binaryPayload);

protected:
    void timerEvent(QTimerEvent *event);
    bool appSeqTemplateMerge(const QString& templateOld, QString& templateNew);
    bool appSeqTemplateMergeCheck(const QString& templateOld);

private:
    bool parseAppSeqTemplate();
    bool parseAppSeqTemplateImpl(const QString &url);
    QStringList parseServicesBlock(const QVariantMap& parsedJson, const QString& serviceblock);
    bool checkAppSeqFileDir(const QString& dirpath);
    bool checkAppSeqFile();
    QString readFile(const QString& absoluteFilePath);
    int writeFile(const QString& filepath, const QString& content);
    bool updateAppSeqFileContent();
    void sendSOMMessage(const QString& canonicalId);

    // Restart the Service/UI after process returns CrashExit
    void restartService(QString canonicalId);

    void startCloudServices();
    void startServicesInOrder(const QStringList& serviceIds);

    void startService(const QString& canonicalId);
    void stopService(const QString& canonicalId);
    void launchUIApp(const QString& canonicalId);

   // To start all backgroundUIAPP
    void launchBackgroundUIApp(const QString& canonicalId);
    void startBackgroundApplications(const QStringList& backgroundAppIds);

    void destroyUIApp(const QString& canonicalId);

    // Restart the UI App and increment the retry count
    void restartUIApp(const QString& canonicalId);

    // Enable or disable WebDriver
    void enableWebDriver(bool enable);
    // Restart all UI when WebDriver is enabled or disabled
    void restartAllUIApps();

    // start the next FIA in m_FIAList if needed, start order is important
    // returns true if a FIA is started, false otherwise
    bool startNextFIA();

    // start default application if cloud is connected
    void startDefaultAppIfCloudConnected();

    void finishInstallPackage(const QString &packageId, bool bSuccess);
    bool isInstallInProgress() { return !m_pkgIdforServices.isEmpty(); }

    // Check and request CloudConnectivity status
    bool isCloudConnectivityEnabled();
    bool checkCloudConnectivity();
    bool requestCloudConnectivity();

    // process messages related to package install and upgrade
    void processPackageMessages(const QString what, const QVariantMap &parsedJson);

    // method to process onStarted and onStopped messages from FIA applications
    // bStarted: true means onStarted received, false means onStopped received
    // canonicalId: id of the FIA application that sent the message
    bool processFIAMessage(bool bStarted, QString canonicalId);

    // update status and launch default application if possible
    void processStatusUpdate(int status);

    // reset the status of each FIA app to be initial
    void resetFIAStatus();

    // reset the status of targeted FIA app to be initial
    void resetFIAStatus(QString canonicalId);

    // get the list of all installed packages
    bool getPackageList();

    // This method is used to upgrade if the package contains only one UI app with no services
    void upgradeUI(const QVariant &uiElement);

    /* This method is used to start Default UI if factroyApp is running and
       Default UI is newly installed */
    void startDefaultUI(const QString packageId);

private slots:
    void csdaCloudConnectivity(QString what, QString status);

    //handle DMUpdate signal
    void DMUpdateSlot(QString key, QString value);

    void proxyDestroyTimeout();

private:
    // ids of first install applications
    QList<FIAInfo> m_FIAList;

    // index of the FIA in progress
    int m_indexFIAInProgress;

    // ids of platform services that needs to be started by AppSequencer
    QStringList m_platformserviceIds;

    // ids of services that needs to be started by AppSequencer
    QStringList m_serviceIds;

    // ids of background UI application that needs to be started by AppSequencer
    QStringList m_backgroundAppIds;

    // count for background Apps
    int m_appLaunchedCount;

    // Check if initialization is done. Used to launch default App only once
    bool m_initializationDone;

    QHash<QString, int> m_serviceRetryCounter;

    // packageId for newly installed package containing the services that will be started
    QString m_pkgIdforServices;

    // packageId for old package where services need to be stopped prior to upgrading to the new one
    QString m_pkgIdOld;

    // ids of services we are waiting for proxyDestroyed or onStarted
    QStringList m_serviceIdsWait;

    // This temporarily stores the list of services that needs to be started by AppSequencer during package installation and upgrade.
    // If package is installed or upgraded successfully, we will copy m_serviceIdsNew to m_serviceIds.
    QStringList m_serviceIdsNew;

    // install timer for timing out the install request
    int m_installTimerId;

    // flag to indicate the status of Default app launch
    bool m_defaultAppLaunched;

    // flag to indicate the status of Factory App app launch
    bool m_factoryAppLaunched;

    // Factory app canonical ID
    QString m_FactoryApp_CanonicalID;

    // Cloud Connectivity timer/interval for periodically checking connectivity
    int m_CloudConnectivityTimerId;
    int m_CloudConnectivityInterval;

    // cloud offline timer from appseqtemplate.json
    int m_CloudOfflineTimeout;
    CloudOfflineCheck * m_CloudOfflineCheck;

    // default application canonical id
    QString m_defaultAppId;

    // boot up status check to see if FIA/base services/provision complete signal are ready
    int m_bootUpCheck;

    // The canonicalId of a crashed UI
    QString m_crashedUI;
    QHash<QString, int> m_uiRetryCounter;

    // cache systemd enabled flag queried from cmaf
    bool m_useSystemd;

    // cache cloud enabled flag read in template file
    QString m_useCloud;

    // The following are used in enabling or disabling WebDriver
    bool m_wdChangeInProgress; // true if in the processing of enabling or disabling WebDriver
    bool m_webDriverEnabled; // true if WebDriver is enabled, false otherwise
    QString m_wdDestroyAppId; // the app currently being destroyed i.e. waiting for proxyDestroyed, can be service or UI
    QTimer m_wdProxyDestroyTimer; // the timer to wait for proxyDestroyed
    QStringList m_aliveIds; // contains proxies that are currently started

    // flag indicating if cmaf is terminating
    bool m_isTerminating;
    void startNsa(QDBusInterface &interface);
};

#endif // APPSEQSERVICE_H
