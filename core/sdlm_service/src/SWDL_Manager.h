/*
 * Copyright Synamedia, All rights reserved
 */
#ifndef SWDL_MANAGER_H
#define SWDL_MANAGER_H

#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QUrl>
#include <QDir>
#include <QFile>
#include <QDebug>
#include <QNetworkConfigurationManager>
#include <QTimer>

#include "downloader.h"
#include "SDLMServiceEnumurations.h"


#define DOWNLOAD_PROGRESS_TIMEOUT  5000 //wait timeout for to check whether download in progress or not

struct PackageStatus;

/*
SWDL_Manager
==========
This class handles interaction with swdl micro service.
 */

typedef struct downloadManifest
{
    QString packageName;
    QString packageVersion;
    QString downloadUrl;
    QString packageType;
    QString rebootInfo;
    bool    mandatory;
    QString softwareVersion;
    QString artifactVersion;

    downloadManifest() {
        initData();
    }
    downloadManifest(const downloadManifest &other){
        packageName = other.packageName;
        packageVersion = other.packageVersion;
        downloadUrl = other.downloadUrl;
        packageType = other.packageType;
        rebootInfo = other.rebootInfo;
        mandatory = other.mandatory;
        softwareVersion = other.softwareVersion;
        artifactVersion = other.artifactVersion;
    }
    ~downloadManifest(){}
    void initData() {
        packageName = "";
        packageVersion = "";
        downloadUrl = "";
        packageType = "";
        rebootInfo = "";
        mandatory = false;
        softwareVersion = "";
        artifactVersion = "";
    }

    bool operator!=(const downloadManifest& other) const {
        return ((other.packageName.compare(packageName) != 0) || (other.packageVersion.compare(packageVersion) != 0) || \
            (other.downloadUrl.compare(downloadUrl) != 0) || (other.packageType.compare(packageType) != 0) || \
            (other.rebootInfo.compare(rebootInfo) != 0) || (other.mandatory != mandatory) || \
            (other.softwareVersion.compare(softwareVersion) != 0) || (other.artifactVersion.compare(artifactVersion) != 0));
    }

    bool operator==(const downloadManifest& other) const {
        return ((other.packageName.compare(packageName) == 0) && (other.packageVersion.compare(packageVersion) == 0) && \
            (other.downloadUrl.compare(downloadUrl) == 0) && (other.packageType.compare(packageType) == 0) && \
            (other.rebootInfo.compare(rebootInfo) == 0) && (other.mandatory == mandatory) && \
            (other.softwareVersion.compare(softwareVersion) == 0) && (other.artifactVersion.compare(artifactVersion) == 0));
    }
} downloadManifestData;

typedef struct reportURLs
{
    QString href;
    QString method;
    reportURLs() {
        href = "";
        method = METHOD_GET;
    }
    reportURLs(const reportURLs &other){
        href = other.href;
        method = other.method;
    }
    ~reportURLs(){}
} reportURLsData;

class StringMap : public QMap<QString, QString> {};

class SWDL_Manager : public QObject
{
    Q_OBJECT
public:

    typedef enum
    {
        SWDL_STATE_NONE,
        SWDL_STATE_GET_OTA_SIGNING_VERSION, /*Initial State*/
        SWDL_STATE_BOOTSTRAP,	/*bootstrap State*/
        SWDL_STATE_WAIT,     /* when bootstrap response is WAIT   */
        SWDL_STATE_UPDATE,   /* when bootstrap response is UPDATE */
        SWDL_STATE_REBOOT    /* when bootstrap response is REBOOT */
    } eSWDL_ManagerStates;

    SWDL_Manager(QObject *parent = 0);
    ~SWDL_Manager();
    Q_INVOKABLE void handleIPDownloadPercentage(int percentage);

signals:
    void finished();
    void error(QString err);
    void processVSCvtMsg(QString msg);
    void notifySWDLUrl(QString msg);
    void notifyOTAUpdateStatus(SDLMServiceEnums::SDLM_API_OTA_UPDATED_STATUS otaUpdateStatus);
    void getConfigPackageDetails();
    void notifyUpdateDBData(QString packageName, QString packageVersion);

public slots:
    void init(QMap<QString, QString>  &supportedPackgs, qint64 waitTimer, qint64 retryTime);

    void slotNetworkStatusChanged(bool isActive);
    void notifyIPDownloadStatusSlot(QNetworkReply::NetworkError errorCode, QByteArray responseData);
    void handleHeartBeatTimeOut();
    void handleRetryTimeOut();
    void handleWaitsForSupportedPkgs();
    void handlePackageInstallationStatus(PackageStatus pkgStatus);
    void checkPackagesDetails(StringMap cmafGetPkges);
    void handleSACStatus(int sacStatus, int swdlBootStrapDelay);
    void handleDeploymentMode(int deploymentMode);
    void handleAppInstallationComplete(int appInstallationStatus);
    void handleWaitingRoomStatus(bool inWaitingRoom);
    void handleRandomTimeOut(void);
    bool isBootStrapAllowed(void);
    int  isSWDLUpdateInProgress();
    int reInstallPackage(const QString &pkgName);
    QString getSDLMPackageInfo(QStringList &supportedExtPkgList);
    bool isSWDLReady(void);

private:   ///functions
    void readSdlmCfgFile(void);
    bool processResponse(QByteArray data);
    bool parseDeviceInfo(QJsonObject &managedDeviceInfo);
    void processState(eSWDL_ManagerStates swdlState);
    bool parseReportUrls(QJsonObject &reportUrls);
    void cleanUpResources();
    QString getVSCvtMsg(downloadManifestData &packageInfo);
    QString getCancelSWDLMsg(void);
    QString getSWDLMsg(downloadManifestData &packageInfo);
    reportURLsData getReportUrl(QString eventName);
    void fillPlaceHolders(QString &reportUrl, PackageStatus &pkgStatus);
    void startRetryTime();
    QString getUninstallVSCvtMsg(const QString &pkgName);
private:  ///data
    bool m_isOTAUpdateStatusSucess;
    eSWDL_ManagerStates m_swdlState;
    downloadManifestData m_packageUpdated;  // The previously updated package details
    QString m_command;
    qint64  m_nextHeartBeat;     /* In Seconds */
    QList<downloadManifestData> m_processPkgList;
    downloadManifestData m_currentlyProcessPkg;
    QMap<QString, reportURLsData> m_eventsMap;
    QTimer *m_heartBeatTimer;
    QTimer *m_retryTimer;
    QTimer *m_randomTimer;
    QTimer *m_waitsForSupportedPkgs;
    bool m_isNetworkActive; //holds the device online status
    Downloader *m_swDownloadMgr; /* To send http://localhost:8080/swdl/ * requests */
    qint64 m_retryTime; //wait timeout for retry the swdl manager state
    qint64 m_swdlBootStrapDelay;
    qint64 m_waitTimerStartSupportedPkgs;
    qint64 m_swdlBootStrapSupportMode;
    reportURLsData m_lastRequestURL;
    QMap<QString, QString> m_dbPkgs;
    QString m_deviceSubType;
    SDLM_VGDRM_SAC_STATUS m_sacStatus;
    SDLM_STB_DEPLOYMENT_MODE m_deploymentMode;
    SDLM_APP_INSTALLATION_STATUS m_appInstallationStatus;
    bool m_inWaitingRoom; /* Holds the waiting room status */
    QString m_mainImageName;
    QString m_bl2ImageName;
    QString m_bl2cfgImageName;
    QString m_bl3ImageName;
    bool m_isSwdlMgrReady;
};

struct PackageStatus
{
public:
    PackageStatus(){
        m_status = SDLMServiceEnums::SDLM_SERVICE_STATE_NONE;
        m_packageName = "";
        m_packageVersion = "";
        m_downloadStartTimeUTC = "";
        m_downloadEndTimeUTC = "";
        m_downloadBitRate = "";
        m_totalBytesDownloaded = 0;
    }
    PackageStatus(QString package, QString pkgVersion) {
        m_status = SDLMServiceEnums::SDLM_SERVICE_STATE_NONE;
        m_packageName = package;
        m_packageVersion = pkgVersion;
        m_downloadStartTimeUTC = "";
        m_downloadEndTimeUTC = "";
        m_downloadBitRate = "";
        m_totalBytesDownloaded = 0;

    }
    PackageStatus(const PackageStatus &other){
        m_status = other.m_status;
        m_packageName = other.m_packageName;
        m_packageVersion = other.m_packageVersion;
        m_downloadStartTimeUTC = other.m_downloadStartTimeUTC;
        m_downloadEndTimeUTC = other.m_downloadEndTimeUTC;
        m_totalBytesDownloaded = other.m_totalBytesDownloaded;
        m_downloadBitRate = other.m_downloadBitRate;
    }
    ~PackageStatus(){}

    SDLMServiceEnums::SDLM_SERVICE_STATE m_status;
    QString m_packageName;
    QString m_packageVersion;
    QString m_downloadStartTimeUTC;
    QString m_downloadEndTimeUTC;
    QString m_downloadBitRate;
    qint64 m_totalBytesDownloaded;
};

Q_DECLARE_METATYPE(StringMap);

#endif // SWDL_MANAGER_H

