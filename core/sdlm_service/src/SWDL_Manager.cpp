/*
 * Copyright Synamedia, All rights reserved
 */
/*
 *
 *  Task/Module Name    :SDLM_Service
 *  File Name           :SWDL_Manager.cpp
 *
 *  Description         :This file contains functions to handle the swdl micro
 *                       service interaction
 *
 ******************************************************************************/
#include <QDebug>
#include <QJsonDocument>
#include <QJsonValue>
#include <QJsonArray>
#include <QJsonObject>
#include <QVariantMap>
#include <QStringList>

#include "SWDL_Manager.h"
#include "SDLM_Service.h"

#define CONVERT_DEPLOYMENT_MODE(dep_mode) (1<<dep_mode)
#define DEFAULT_BOOTSTRAP_DEPLOYMENT_MODE 7

static const QString DEVICE_INFO= "managedDeviceInfo";
static const QString MANUFACTURE_ID= "manufactureId";
static const QString MODEL_ID= "modelId";
static const QString HARDWARE_REVISION= "hardwareRevision";
static const QString SW_VERSIONS= "swVersions";
static const QString SW_VERSION= "swVersion";
static const QString SW_COMPONENT = "swComponent";
static const QString SWCOMPONENT_MAIN   = "swStackVersion";
static const QString SWCOMPONENT_BL   = "bootLoader";
static const QString SWCOMPONENT_LC   = "loaderConfig";
static const QString SWCOMPONENT_BL3   = "bootLoader3";
static const QString COMMAND = "command";
static const QString DEVICE_SUBTYPE = "deviceSubtype";
static const QString NEXT_HEARTBEAT_DELAYSECS = "nextHeartbeatDelaySecs";
static const QString LINKS = "links";
static const QString REPORT_URLS = "reportURLs";
//static const QString HEARTBEAT_URL = "heartbeatUrl";

static const QString COMMAND_WAIT = "WAIT";
static const QString COMMAND_UPDATE = "UPDATE";
static const QString COMMAND_REBOOT = "REBOOT";

//static const QString EVENTS = "events";
static const QString REPORT_HEARTBEAT = "heartbeatUrl";
static const QString REPORT_DOWNLOAD_ERROR = "downloadErrorResultUrl";
static const QString REPORT_DOWNLOAD_COMPLETE = "downloadCompleteResultUrl";
static const QString HREF = "href";
static const QString METHOD = "method";

static const QString PLACEHOLDER_PACKAGE_NAME = "{packagename}";
static const QString PLACEHOLDER_PACKAGE_VERSION = "{package_version}";
static const QString PLACEHOLDER_ERROR_CODE = "{errorCode}";
static const QString PLACEHOLDER_TOTALBYTES_DOWNLOADED = "{totalBytesDownloaded}";
static const QString PLACEHOLDER_DOWNLOAD_BITRATE = "{downloadBitRate}";
static const QString PLACEHOLDER_DOWNLOAD_STARTTIME_UTC = "{startTimeUTC}";
static const QString PLACEHOLDER_DOWNLOAD_ENDTIME_UTC = "{endTimeUTC}";

static const QString DOWNLOAD_MANIFEST = "downloadManifest";
static const QString PACKAGES = "packages";
/* <packagename> is dynamic as per project requirement */
static const QString PACKAGE_DOWNLOAD_URL = "url";
static const QString PACKAGE_VERSION = "packageVersion";
static const QString PACKAGE_TYPE = "packageType";
static const QString PACKAGE_NAME = "packageName";
static const QString REBOOT_NEEDED = "reboot_needed";
static const QString REBOOT_IMMEDIATE = "IMMEDIATE";
static const QString REBOOT_DEFERRED = "DEFERRED";
static const QString SOFTWARE_VERSION = "software_version";
static const QString ARTIFACT_VERSION = "artifact_version";
static const QString MANDATORY = "mandatory";
static const QString DOWNLOAD_URL = "FileURI";
static const QString DOWNLOAD_TYPE = "download_type";
static const QString CANCEL_DOWNLOAD = "cancelDownload";

static const QString REBOOT_CONTROL = "rebootControl";

static const QString VWS_HOST = "http://localhost:8081";

static const QString SDLM_CONFIG_FILE_PATH = "/NDS/config/sdlm.cfg";
static const QString MAIN_IMAGE_NAME = "MAIN_IMAGE_NAME";
static const QString BL2_IMAGE_NAME = "BL2_IMAGE_NAME";
static const QString BL2CFG_IMAGE_NAME = "BL2CFG_IMAGE_NAME";
static const QString BL3_IMAGE_NAME = "BL3_IMAGE_NAME";
static const QString IMAGE_NAME_TEMPLATE = "_IMAGE_NAME";
static const QString BOOTSTRAP_ENABLED_MODES = "BOOTSTRAP_ENABLED_MODES";

static const QString DOWLOADED_PACKAGE_NAME     = "packageName";
static const QString DOWLOADED_PACKAGE_VERSION  = "packageVersion";
static const QString DOWLOADED_PACKAGE_INFO     = "packageInfo";

SWDL_Manager::SWDL_Manager(QObject *parent) :
            QObject(parent),
            m_isOTAUpdateStatusSucess(false),
            m_swdlState(SWDL_STATE_NONE),
            m_command(""),
            m_nextHeartBeat(0),
            m_heartBeatTimer(NULL),
            m_isNetworkActive(false),
            m_swDownloadMgr(NULL),
            m_deviceSubType(""),
            m_sacStatus(SDLM_VGDRM_SAC_STATUS_UNKNOWN),
            m_deploymentMode(SDLM_STB_DEPLOYMENT_MODE_INVALID),
            m_appInstallationStatus(SDLM_APP_INSTALLATION_STATUS_UNKNOWN),
            m_inWaitingRoom(false),
            m_isSwdlMgrReady(false),
            m_mainImageName(""),
            m_bl2ImageName(""),
            m_bl2cfgImageName(""),
            m_bl3ImageName("")
{
    qDebug() << "SWDL_Manager constructor ";
}
SWDL_Manager::~SWDL_Manager()
{
}

void SWDL_Manager::init(QMap<QString, QString> &supportedPackgs, qint64 waitTimer, qint64 retryTime)
{
    qDebug() << "SWDL_Manager initSwdlManager ";
    m_swdlState = SWDL_STATE_NONE;
    m_currentlyProcessPkg.initData();
    m_packageUpdated.initData();
    m_retryTime = retryTime;
    m_dbPkgs = supportedPackgs;
    m_waitTimerStartSupportedPkgs = waitTimer;
    m_swdlBootStrapDelay = 0;
    m_swdlBootStrapSupportMode = DEFAULT_BOOTSTRAP_DEPLOYMENT_MODE;
    m_isSwdlMgrReady = false;

    m_swDownloadMgr = Downloader::getInstance();
    if (m_swDownloadMgr)
    {
        readSdlmCfgFile();
        m_isNetworkActive = m_swDownloadMgr->getDeviceOnlineStatus();
        connect(m_swDownloadMgr, SIGNAL(notifySWDLMgrDownloadStatus(QNetworkReply::NetworkError, QByteArray)),this,SLOT(notifyIPDownloadStatusSlot(QNetworkReply::NetworkError, QByteArray)));
        connect(m_swDownloadMgr, SIGNAL(notifyNetworkConnectionStateChanged(bool)),this,SLOT(slotNetworkStatusChanged(bool)));
        m_heartBeatTimer = new QTimer(this);
        connect(m_heartBeatTimer, SIGNAL(timeout()),this,SLOT(handleHeartBeatTimeOut()));
        m_retryTimer = new QTimer(this);
        connect(m_retryTimer, SIGNAL(timeout()),this,SLOT(handleRetryTimeOut()));
        m_randomTimer = new QTimer(this);
        connect(m_randomTimer, SIGNAL(timeout()),this,SLOT(handleRandomTimeOut()));
        m_waitsForSupportedPkgs = new QTimer(this);
        connect(m_waitsForSupportedPkgs, SIGNAL(timeout()),this,SLOT(handleWaitsForSupportedPkgs()));
        processState(SWDL_STATE_GET_OTA_SIGNING_VERSION);
    }

    qDebug() << "SWDL_Manager initSwdlManager done";

}

void SWDL_Manager::readSdlmCfgFile(void)
{
    QFile pFile(SDLM_CONFIG_FILE_PATH);
    bool status = false;

/* Default values */
    m_mainImageName = "MAIN";
    if(pFile.open(QIODevice::ReadOnly))
    {
        QTextStream stream(&pFile);
        QString line;
        QString word;

        while (!stream.atEnd())
        {
            line = stream.readLine();
            if ( !(line.contains(IMAGE_NAME_TEMPLATE) || line.contains(BOOTSTRAP_ENABLED_MODES)) ) {
                continue;
            }

            QStringList parts = line.split("=");
            if (!parts[0].isEmpty() && !parts[1].isEmpty()) {
                if (parts[0].contains(MAIN_IMAGE_NAME)) {
                    /* Remove the space and "" read from the config value */
                    m_mainImageName = parts[1].trimmed();
                    m_mainImageName.remove(0,1);
                    m_mainImageName.remove(m_mainImageName.size()-1, 1);
                    qDebug() << "MRS:"<<m_mainImageName;
                }

                if (parts[0].contains(BL2_IMAGE_NAME)) {
                    m_bl2ImageName = parts[1].trimmed();
                    m_bl2ImageName.remove(0,1);
                    m_bl2ImageName.remove(m_bl2ImageName.size()-1, 1);
                    qDebug() << "BL2:" << m_bl2ImageName;
                }

                if (parts[0].contains(BL2CFG_IMAGE_NAME)) {
                    m_bl2cfgImageName = parts[1].trimmed();
                    m_bl2cfgImageName.remove(0,1);
                    m_bl2cfgImageName.remove(m_bl2cfgImageName.size()-1, 1);
                    qDebug() << "LC:" << m_bl2cfgImageName;
                }

                if (parts[0].contains(BL3_IMAGE_NAME)) {
                    m_bl3ImageName = parts[1].trimmed();
                    m_bl3ImageName.remove(0,1);
                    m_bl3ImageName.remove(m_bl3ImageName.size()-1, 1);
                    qDebug() << "BL3:" << m_bl3ImageName;
                }

                if (parts[0].contains(BOOTSTRAP_ENABLED_MODES)) {
                    m_swdlBootStrapSupportMode = parts[1].trimmed().toInt(&status,10);
                    qDebug() << "bootstrap request mod from sdlm.cfg : " <<m_swdlBootStrapSupportMode << " Int conversion status "<< status;
                }
            }
        }
        pFile.flush();
        pFile.close();
    }
    else
    {
         qCritical() << "Error reading sdlm.cfg file ";
    }
}



void SWDL_Manager::notifyIPDownloadStatusSlot(QNetworkReply::NetworkError errorCode, QByteArray responseData)
{

    do
    {
        qDebug() << "SWDL_Manager::notifyIPDownloadStatusSlot m_swdlState: "<< m_swdlState <<" m_lastRequestURL.href: "<<m_lastRequestURL.href;
        if ( QNetworkReply::NoError != errorCode )
        {
            // Need to handle error cases
            qCritical()<< Q_FUNC_INFO  << " error: "<<errorCode;
            //retry the state
            startRetryTime();
            break;
        }
        if(processResponse(responseData) == false) {
            qCritical()<< Q_FUNC_INFO  << " response parsing error ";
            break;
            // needs to handle which state it has to start
        }
        qDebug() << "SWDL_Manager::notifyIPDownloadStatusSlot m_isOTAUpdateStatusSucess: "<<m_isOTAUpdateStatusSucess;
        if(m_swdlState == SWDL_STATE_WAIT || m_swdlState == SWDL_STATE_UPDATE)
        {
            if(m_isOTAUpdateStatusSucess == true)
            {
                m_isSwdlMgrReady = true;
                processState(m_swdlState);
            } else {
                QString initCpeUrl = VWS_HOST+"/swdownload/initcpe?";

                if(m_lastRequestURL.href.contains(initCpeUrl)) {
                    qDebug() << "SWDL_Manager::notifyIPDownloadStatusSlot emitting notifyOTAUpdateStatus ";
                    emit notifyOTAUpdateStatus(SDLMServiceEnums::SDLM_API_OTA_UPDATED_STATUS_SUCCESS);
                    m_isOTAUpdateStatusSucess = true;
                    /* waits for configured time to start supported external packages by cmaf and then start initcpe response processing */
                    m_waitsForSupportedPkgs->setSingleShot(true);
                    m_waitsForSupportedPkgs->start(SECONDS_TO_MILLISECS(m_waitTimerStartSupportedPkgs));
                } else {
                    /* process bootstrap response immediately */
                    processState(m_swdlState);
                }
            }
        } else {
            processState(m_swdlState);
        }

    }while (0);

}
void SWDL_Manager::slotNetworkStatusChanged(bool isActive)
{
    m_isNetworkActive = isActive;
    qDebug() << Q_FUNC_INFO << "isActive: "<<isActive;

}
void SWDL_Manager::handleHeartBeatTimeOut()
{
    qDebug() <<Q_FUNC_INFO;
    if(m_swdlState == SWDL_STATE_WAIT || m_swdlState == SWDL_STATE_UPDATE) {
        //request the heart beat url
        if(m_eventsMap.contains(REPORT_HEARTBEAT)) {
            reportURLsData event = m_eventsMap.value(REPORT_HEARTBEAT);
            QString uri = VWS_HOST + event.href;
            m_lastRequestURL.href = uri;
            qDebug()<< "EVENT_HEARTBEAT url: "<<uri;
            if(m_isNetworkActive && !m_inWaitingRoom) {
                QMetaObject::invokeMethod(m_swDownloadMgr, "requestSwdlService", Q_ARG(QString, uri));
            } else {
                qDebug()<< "Delaying heartBeat as isNetworkActive: "<< m_isNetworkActive <<" inWaitingRoom: "<< m_inWaitingRoom;
                startRetryTime();
            }
        } else {
            qDebug()<<"EVENT_HEARTBEAT not available in events list";
        }
    } else {
        qDebug() << "SWDL state not in SWDL_STATE_WAIT";
        // different state need to take an action accordingly
    }
}

void SWDL_Manager::handleRetryTimeOut()
{
    qDebug() <<Q_FUNC_INFO;
    qDebug() <<"retry url: "<<m_lastRequestURL.href;
    if(m_isNetworkActive && !m_inWaitingRoom) {
        QMetaObject::invokeMethod(m_swDownloadMgr, "requestSwdlService", Q_ARG(QString, m_lastRequestURL.href),
                Q_ARG(QString, m_lastRequestURL.method));
    } else {
        qDebug()<< "Delaying retry url as isNetworkActive: "<< m_isNetworkActive <<" inWaitingRoom: "<< m_inWaitingRoom;
        startRetryTime();
    }
}

void SWDL_Manager::handleWaitsForSupportedPkgs()
{
    // request get package detail
    emit getConfigPackageDetails();
}

void SWDL_Manager::startRetryTime()
{
    m_retryTimer->setSingleShot(true);
    qint64 backOffTime = SECONDS_TO_MILLISECS(SDLM_Service::getBackOffTime());
    qDebug()<<" get back off time: "<<backOffTime;
    m_retryTimer->start( SECONDS_TO_MILLISECS(m_retryTime) + backOffTime );
}

void SWDL_Manager::handleIPDownloadPercentage(int percentage)
{
    qDebug() <<Q_FUNC_INFO<< "percentage: "<<percentage;
}


/*
Initial box bootup: GET /swdownload/bootstrap?browser=&MAIN=<OTA Version>&deviceSubtype=<deivceSubtype>
Next time box bootup: GET /swdownload/bootstrap?browser=<installed version>&MAIN=<OTA Version>&deviceSubtype=<deivceSubtype>
Typical Response :
{
    "command": "WAIT",
    "timeStamp": 1537863163,
    "nextHeartbeatDelaySecs": 0,
    "links": {
        "reportURLs": {
            "heartbeatUrl": {
                "href": "/swdownload/initcpe?deviceId=3397318261&householdId=3397318261_HH&community=SWDL&browser=&MAIN=",
                "method": "GET"
            }
        }
    }
}

GET /swdownload/initcpe?deviceId=3397318261&householdId=3397318261_HH&community=SWDL
{
    "command": "UPDATE",
    "timeStamp": 1537863237,
    "nextHeartbeatDelaySecs": 120,
    "downloadManifest": [
        {
            "url": "https://10.225.83.27/app/AstroIVP/aophysb1_IVP/1_0/IweInit.crx",
            "packageVersion": "1.0",
            "reboot_needed": false,
            "packageName": "IweInit"
        }
    ],
    "links": {
        "reportURLs": {
            "downloadErrorResultUrl": {
                "href": "/swdownload/downloadError?deviceId=3397318261&householdId=3397318261_HH&community=SWDL&deviceType=DMT5&errorCount=1&package_name=IweInit&package_version=1.0&errorCode={errorCode}&reboot_needed=false&totalBytesDownloaded={totalBytesDownloaded}&downloadBitRate={downloadBitRate}&startTimeUTC={startTimeUTC}&endTimeUTC={endTimeUTC}",
                "method": "GET"
            },
            "downloadCompleteResultUrl": {
                "href": "/swdownload/downloadComplete?deviceId=3397318261&householdId=3397318261_HH&community=SWDL&deviceType=DMT5&package_name=IweInit&package_version=1.0&reboot_needed=false&totalBytesDownloaded={totalBytesDownloaded}&downloadBitRate={downloadBitRate}&startTimeUTC={startTimeUTC}&endTimeUTC={endTimeUTC}",
                "method": "GET"
            },
            "heartbeatUrl": {
                "href": "/swdownload/heartbeat?deviceId=3397318261&householdId=3397318261_HH&community=SWDL&deviceType=DMT5&package_name=IweInit&package_version=1.0&reboot_needed=false&totalBytesDownloaded={totalBytesDownloaded}&downloadBitRate={downloadBitRate}&startTimeUTC={startTimeUTC}",
                "method": "GET"
            }
        }
    }
}

 */

bool SWDL_Manager::processResponse(QByteArray data) {
    qDebug() <<Q_FUNC_INFO;
    QJsonParseError err;
    err.error = QJsonParseError::NoError;
    QString responseData(data);
    QJsonObject jsonObj;
    bool pStatus = false;

    qDebug()<< "response JSON Data: "<<responseData;

    QJsonDocument configDoc = QJsonDocument::fromJson(responseData.toUtf8(), &err);
    do {
        if (err.error != QJsonParseError::NoError)
        {
            qWarning() << Q_FUNC_INFO << "Unable to parse json " << err.errorString();
            break;
        }
        jsonObj = configDoc.object();
        QString keyValue = jsonObj[COMMAND].toString();
        if (keyValue.isEmpty())
        {
            qDebug()<< Q_FUNC_INFO <<" command empty in response";
            QJsonObject managedDeviceInfo = jsonObj[DEVICE_INFO].toObject();
            if(!managedDeviceInfo.isEmpty()) {
                if(parseDeviceInfo(managedDeviceInfo)) {
                    pStatus = true;
                }
            } else {
                qDebug()<<Q_FUNC_INFO <<" device Info empty";
            }
            break;
        } else {
            m_command = keyValue;
        }
        m_nextHeartBeat = jsonObj[NEXT_HEARTBEAT_DELAYSECS].toInt();
        QJsonObject linksObj = jsonObj[LINKS].toObject();

        qDebug()<< Q_FUNC_INFO << "###SWDL### m_command = " << m_command;

        if(m_command.compare(COMMAND_WAIT) == 0) {
            if ((m_swdlState == SWDL_STATE_UPDATE) && (m_packageUpdated.packageName.compare("") != 0)) {
                QString msg;
                /* Switching from update state to wait state */
                qDebug()<< Q_FUNC_INFO <<"#### Switching from update state to wait state";
                qDebug()<< Q_FUNC_INFO <<"#### Cancel update for image type " << m_packageUpdated.packageName;
                msg = getCancelSWDLMsg();
                m_packageUpdated.initData();
                emit notifySWDLUrl(msg);
            }
            m_swdlState = SWDL_STATE_WAIT;
            QJsonObject heartbeatUrl = jsonObj[LINKS].toObject()[REPORT_URLS].toObject()[REPORT_HEARTBEAT].toObject();
            if(heartbeatUrl.isEmpty()) {
                qDebug()<< "heartbeatUrl section not available";
                break;
            }
            QVariantMap varMap = heartbeatUrl.toVariantMap();
            if(!varMap.isEmpty()) {
                //read href and method
                reportURLsData event;
                event.href = varMap.value(HREF).toString();
                event.method = varMap.value(METHOD).toString();
                m_eventsMap.insert(REPORT_HEARTBEAT, event);
                pStatus = true;
            }

        } else if (m_command.compare(COMMAND_UPDATE) == 0) {
            m_swdlState = SWDL_STATE_UPDATE;

            //parsing <DOWNLOAD_MANIFEST> section
            QJsonValue packages = jsonObj[DOWNLOAD_MANIFEST];
            QJsonArray packagesList = packages.toArray();
            if(packagesList.isEmpty()) {
                qDebug()<< "no package details";
                break;
            } else {
                foreach (QJsonValue package, packagesList) {
                    downloadManifestData packageInfo;
                    QVariantMap varMap = package.toObject().toVariantMap();
                    QString msg;
                    packageInfo.packageName = varMap.value(PACKAGE_NAME).toString();
                    packageInfo.packageVersion = varMap.value(PACKAGE_VERSION).toString();
                    packageInfo.downloadUrl = varMap.value(PACKAGE_DOWNLOAD_URL).toString();
                    packageInfo.artifactVersion = varMap.value(ARTIFACT_VERSION).toString();
                    packageInfo.softwareVersion = varMap.value(SOFTWARE_VERSION).toString();
                    packageInfo.rebootInfo = varMap.value(REBOOT_NEEDED).toString();
                    packageInfo.mandatory = varMap.value(MANDATORY).toBool();

                    if ((m_mainImageName.compare(packageInfo.packageName) == 0) || \
                            (m_bl2ImageName.compare(packageInfo.packageName) == 0) || \
                            (m_bl2cfgImageName.compare(packageInfo.packageName) == 0) || \
                            (m_bl3ImageName.compare(packageInfo.packageName) == 0)) {
                        // If the new UPDATE is same as previous skip this UPDATE
                        if (m_packageUpdated != packageInfo)
                        {
                            msg = getSWDLMsg(packageInfo);
                            m_packageUpdated = packageInfo;
                            qDebug()<< Q_FUNC_INFO <<"#### Updating " << m_packageUpdated.packageName;
                            emit notifySWDLUrl(msg);
                        }
                    } else {
                        m_packageUpdated.initData(); //m_packageUpdated is applicable only for resident softwares
                        m_processPkgList.push_back(packageInfo);
                    }
                }
            }

            //parsing <reportURLs> section
            QJsonObject reportUrls = jsonObj[LINKS].toObject()[REPORT_URLS].toObject();
            bool eParseStatus = parseReportUrls(reportUrls);
            if(eParseStatus == false) {
                qDebug()<< "Under <"<<DOWNLOAD_MANIFEST<<">"<< "section" <<"<"<<REPORT_URLS<<">"<< " section not found";
                pStatus = false;
                break;
            }
            pStatus = true;

        } else if (m_command.compare(COMMAND_REBOOT) == 0) {
            m_swdlState = SWDL_STATE_REBOOT;
            //reboot info already present in 'UPDATE' command, need to get clarification for, is really handle separately or not
        } else {
            qDebug()<<"Un-handled command received: "<<m_command;
            break;
        }
    }while(0);

    return pStatus;
}

/* GET /devices/me/deviceStatus
Typical Response :
 *  {
        "managedDeviceInfo": {
            "manufactureId": "0x9e",
            "modelId": "0x1e",
            "hardwareRevision": "0x42",
            .,
            .,
            "swVersions": [
                {
                    "swComponent": "drivers",
                    "swVersion": "7271_CP0914_V0035-Promo\n"
                },
                {
                    "swComponent": "bootLoader",
                    "swVersion": "0"
                },
                {
                    "swComponent": "swStackVersion",
                    "swVersion": "@@ReceiverSw@ObjectVer@0.0.0.000@BCM7271@PRODUCT@Nov 21 2018@"
                },
                {
                    "swComponent": "swSigningVersion",
                    "swVersion": "0"
                }
            ],
            "deviceMode": "NONE",
            "bouquetVersion": "13",
            "bouquetId": "0x60e0"
        }
        .,
        .,
        .,
    }
*/
bool SWDL_Manager::parseDeviceInfo(QJsonObject &managedDeviceInfo)
{
    QVariantMap parsedJson = managedDeviceInfo.toVariantMap();
    QString mRSReleaseNumber;
    bool pStatus = false;

    qDebug() << Q_FUNC_INFO;
    do {
        bool hexaStatus = false;
        //reading device subtype
        if(parsedJson.contains(MANUFACTURE_ID))
        {
            quint32 manufactureId = parsedJson.value(MANUFACTURE_ID).toString().toUInt(&hexaStatus, 16);
            m_deviceSubType = QString::number(manufactureId,16).toUpper() + "-";
            qDebug() << "manufactureId: " << parsedJson.value(MANUFACTURE_ID).toString()<<" convert to hexa status: "<<hexaStatus;
        }

        if(parsedJson.contains(HARDWARE_REVISION))
        {
            quint32 hardwareRevision = parsedJson.value(HARDWARE_REVISION).toString().toUInt(&hexaStatus, 16);
            m_deviceSubType = m_deviceSubType + QString::number(hardwareRevision,16).toUpper() + "-";
            qDebug() << "hardwareRevision: " << parsedJson.value(HARDWARE_REVISION).toString()<<" convert to hexa status: "<<hexaStatus;
        }

        if(parsedJson.contains(MODEL_ID))
        {
            quint32 modelId = parsedJson.value(MODEL_ID).toString().toUInt(&hexaStatus, 16);
            m_deviceSubType = m_deviceSubType + QString::number(modelId,16).toUpper();
            qDebug() << "modelId: " << parsedJson.value(MODEL_ID).toString()<<" convert to hexa status: "<<hexaStatus;
        }

        // reading software signing version
        if (parsedJson.contains(SW_VERSIONS))
        {
            QList<QVariant> list = parsedJson[SW_VERSIONS].toList();
            foreach (const QVariant& value, list)
            {
                QVariantMap swVersionsMap = value.toMap();
                QString swComponent = swVersionsMap[SW_COMPONENT].toString();
                if ((swComponent.compare(SWCOMPONENT_MAIN) == 0) && !m_mainImageName.isEmpty())
                {
                    QString releaseVersion = "0.00.000"; /*Default MAIN version used in daily,debug,developer builds */
                    QString swStackVersion = swVersionsMap[SW_VERSION].toString();
                    /* Sample swStackVersion
                    "@@ReceiverSw@ObjectVer@v10.1(SFH1)#20.1.7.18.CTAP.20.2.1.26#NARMADA@BCM7271@PRODUCT@Jul 10 2020@"
                    "@@ReceiverSw@ObjectVer@v10.1\(SFH1\)#20.2.5.CI.1115#NARMADA@BCM7271@PRODUCT@Jul 10 2020@"
                    "@@ReceiverSw@ObjectVer@20.2.4_AKP_REL_BLD_5_CUE_Plugin_Latest@BCM7271@debug@Jul 10 2020@"
                    "@@ReceiverSw@ObjectVer@0.00.000 @BCM7271@PRODUCT@Jul 10 2020@"
                    */

                    QStringList softwareVersionList = swStackVersion.split("#", QString::SkipEmptyParts);

                    qDebug() << "swStackVersion: "  << swStackVersion;
                    /* if 'CI' is found then its Daily CI builds, send default value*/
                    if(softwareVersionList.size() > 1 && !softwareVersionList[1].contains("CI") )
                    {
                        releaseVersion = softwareVersionList[1];
                    }

                    qDebug() << "Parse SUCESS for swVersion " << releaseVersion;
                    if (!m_mainImageName.isEmpty()) {
                        m_dbPkgs.insert(m_mainImageName, releaseVersion);
                    }

                    pStatus = true;
                }
                else if ((swComponent.compare(SWCOMPONENT_BL) == 0) && !m_bl2ImageName.isEmpty())
                {
                    QString swStackVersion = swVersionsMap[SW_VERSION].toString();
                    m_dbPkgs.insert(m_bl2ImageName, swStackVersion);
                    pStatus = true;
                }
                else if ((swComponent.compare(SWCOMPONENT_LC) == 0) && !m_bl2cfgImageName.isEmpty())
                {
                    QString swStackVersion = swVersionsMap[SW_VERSION].toString();
                    m_dbPkgs.insert(m_bl2cfgImageName, swStackVersion);
                    pStatus = true;
                }
                else if ((swComponent.compare(SWCOMPONENT_BL3) == 0) && !m_bl3ImageName.isEmpty())
                {
                    QString swStackVersion = swVersionsMap[SW_VERSION].toString();
                    m_dbPkgs.insert(m_bl3ImageName, swStackVersion);
                    pStatus = true;
                }
                else
                {
                    qDebug() << "swComponent " << swComponent << " ignored";
                }
            }
            if(pStatus == true) {
                m_swdlState = SWDL_STATE_BOOTSTRAP;
                qDebug()<<"moving state to SWDL_STATE_BOOTSTRAP from SWDL_STATE_GET_OTA_SIGNING_VERSION";
            } else {
                qDebug() << "Parse ERROR for swVersion" << endl;
            }
        }
        else
        {
            qDebug() << "Parse ERROR for swVersions" << endl;
        }
    } while(0);

    return pStatus;
}

void SWDL_Manager::processState(eSWDL_ManagerStates swdlState) {
    qDebug() <<Q_FUNC_INFO;
    switch (swdlState)
    {
    case SWDL_STATE_GET_OTA_SIGNING_VERSION:
    {
        //build the query and request
        QString uri = VWS_HOST + "/devices/me/deviceStatus";
        m_lastRequestURL.href = uri;
        QMetaObject::invokeMethod(m_swDownloadMgr, "requestSwdlService", Q_ARG(QString, uri));
        m_swdlState = SWDL_STATE_GET_OTA_SIGNING_VERSION;
        break;
    }
    case SWDL_STATE_BOOTSTRAP:
    {
        m_swdlState = SWDL_STATE_BOOTSTRAP;
        qDebug()<<Q_FUNC_INFO<<"m_swdlBootStrapDelay: "<<m_swdlBootStrapDelay<<"Timer Status : "<<m_randomTimer->isActive()<<"m_deploymentMode : "<<m_deploymentMode;
        // start timer with randomDealy (In MS) if below condition matchs and handleRandomTimeOut() will called on timer elapse
        if(m_swdlBootStrapDelay > 0 && m_randomTimer->isActive() == FALSE && (m_deploymentMode != SDLM_STB_DEPLOYMENT_MODE_INVALID) &&
           (CONVERT_DEPLOYMENT_MODE(m_deploymentMode) & m_swdlBootStrapSupportMode)) {
            m_randomTimer->setSingleShot(true);
            m_randomTimer->start(m_swdlBootStrapDelay);
            qDebug()<<Q_FUNC_INFO<<"Timer Started with random delay m_swdlBootStrapDelay : "<< m_swdlBootStrapDelay<<" Ms to  processing state SWDL_STATE_BOOTSTRAP ";
        }
        else{
            handleRandomTimeOut();
        }
        break;
    }
    case SWDL_STATE_WAIT:
        //start the timer, on timeout request heart beat url
        if(m_eventsMap.contains(REPORT_HEARTBEAT)) {
            m_currentlyProcessPkg.initData();
            if(m_nextHeartBeat > 0) {
                m_heartBeatTimer->setSingleShot(true);
                m_heartBeatTimer->start(SECONDS_TO_MILLISECS(m_nextHeartBeat));
            }
            else {
                //request the heart beat url
                if(m_eventsMap.contains(REPORT_HEARTBEAT)) {
                    reportURLsData event = m_eventsMap.value(REPORT_HEARTBEAT);
                    QString heartBeaturl = VWS_HOST + event.href;
                    qDebug()<<"heart beat wait timeout 0, hence requesting heart beat url: "<<heartBeaturl;
                    m_lastRequestURL.href = heartBeaturl;
                    QMetaObject::invokeMethod(m_swDownloadMgr, "requestSwdlService", Q_ARG(QString, heartBeaturl));
                }
            }
        }
        break;
    case SWDL_STATE_UPDATE:
        //currently handling only one package
        if(m_processPkgList.count() > 0) {
            m_currentlyProcessPkg = m_processPkgList.first();
            QString msg = getVSCvtMsg(m_currentlyProcessPkg);
            m_processPkgList.pop_front();
            emit processVSCvtMsg(msg);
        } else {
            if(m_eventsMap.contains(REPORT_HEARTBEAT)) {
                m_currentlyProcessPkg.initData();
                if(m_nextHeartBeat > 0) {
                    m_heartBeatTimer->setSingleShot(true);
                    m_heartBeatTimer->start(SECONDS_TO_MILLISECS(m_nextHeartBeat));
                }
                else {
                    //request the heart beat url
                    if(m_eventsMap.contains(REPORT_HEARTBEAT)) {
                        reportURLsData event = m_eventsMap.value(REPORT_HEARTBEAT);
                        QString heartBeaturl = VWS_HOST + event.href;
                        m_lastRequestURL.href = heartBeaturl;
                        QMetaObject::invokeMethod(m_swDownloadMgr, "requestSwdlService", Q_ARG(QString, heartBeaturl));
                    }
                }
            }
        }
        break;
    case SWDL_STATE_REBOOT:
        // 'UPDATE' command itself have reboot info, once the package installed based on status should take an action
        break;
    default:
        qDebug()<<"invalid state";
    }
}

/*
 * Example structure for reportURLs
"reportURLs": {
    "downloadErrorResultUrl": {
        "href": "/swdownload/downloadError?deviceId=3397318261&householdId=3397318261_HH&community=SWDL&deviceType=DMT5&errorCount=1&package_name=IweInit&package_version=1.0&errorCode={errorCode}&reboot_needed=false&totalBytesDownloaded={totalBytesDownloaded}&downloadBitRate={downloadBitRate}&startTimeUTC={startTimeUTC}&endTimeUTC={endTimeUTC}",
        "method": "GET"
    },
    "downloadCompleteResultUrl": {
        "href": "/swdownload/downloadComplete?deviceId=3397318261&householdId=3397318261_HH&community=SWDL&deviceType=DMT5&package_name=IweInit&package_version=1.0&reboot_needed=false&totalBytesDownloaded={totalBytesDownloaded}&downloadBitRate={downloadBitRate}&startTimeUTC={startTimeUTC}&endTimeUTC={endTimeUTC}",
        "method": "GET"
    },
    "heartbeatUrl": {
        "href": "/swdownload/heartbeat?deviceId=3397318261&householdId=3397318261_HH&community=SWDL&deviceType=DMT5&package_name=IweInit&package_version=1.0&reboot_needed=false&totalBytesDownloaded={totalBytesDownloaded}&downloadBitRate={downloadBitRate}&startTimeUTC={startTimeUTC}",
        "method": "GET"
    }
}
 */

bool SWDL_Manager::parseReportUrls(QJsonObject& reportUrls) {
    bool eParseStatus = false;
    do {
        if(reportUrls.isEmpty()) {
            qDebug()<< Q_FUNC_INFO << " reportUrls Object empty";
        }
        QVariantMap eventsMap = reportUrls.toVariantMap();
        QMapIterator<QString, QVariant> eventsItr(eventsMap);
        if(eventsMap.isEmpty()) {
            qDebug()<< "reportUrlsObj empty";
            break;
        } else {
            while (eventsItr.hasNext()) {
                eventsItr.next();
                qDebug()<<"event name: "<<eventsItr.key();
                QVariantMap eventMap = eventsItr.value().toMap();
                qDebug()<<"event href: "<<eventMap[HREF].toString();
                qDebug()<<"event method: "<<eventMap[METHOD].toString();
                reportURLsData event;
                event.href = eventMap[HREF].toString();
                event.method = eventMap[METHOD].toString();
                m_eventsMap.insert(eventsItr.key(), event);
            }
            eParseStatus = true;
        }
    }while(0);
    return eParseStatus;
}

void SWDL_Manager::cleanUpResources() {
    m_swdlState = SWDL_STATE_NONE;
    m_command = "";
    m_processPkgList.clear();
    m_eventsMap.clear();
}

void SWDL_Manager::handlePackageInstallationStatus(PackageStatus pkgStatus) {
    qDebug()<<Q_FUNC_INFO;
    if(m_swdlState == SWDL_STATE_UPDATE) {
        qDebug()<<Q_FUNC_INFO<<" packageName: "<<pkgStatus.m_packageName<<" version: "<<pkgStatus.m_packageVersion<<" status: "<<pkgStatus.m_status;
        qDebug()<<"currently process packagName: "<<m_currentlyProcessPkg.packageName<<" version: "<<m_currentlyProcessPkg.packageVersion;
        if(pkgStatus.m_packageName.compare(m_currentlyProcessPkg.packageName) == 0
                && pkgStatus.m_packageVersion.compare(m_currentlyProcessPkg.packageVersion) == 0) {
            qDebug()<< "currently processing packageName matched";
            reportURLsData reportUrlData;
            switch (pkgStatus.m_status) {
            case SDLMServiceEnums::SDLM_SERVICE_DOWNLOAD_SUCCESS:
            case SDLMServiceEnums::SDLM_SERVICE_INSTALL_SUCCESS:
            case SDLMServiceEnums::SDLM_SERVICE_CHECKVERSION_PACKAGE_ALREADY_INSTALLED:
                reportUrlData = getReportUrl(REPORT_DOWNLOAD_COMPLETE);
                m_dbPkgs[pkgStatus.m_packageName] = pkgStatus.m_packageVersion;

                notifyUpdateDBData(pkgStatus.m_packageName, pkgStatus.m_packageVersion);
                break;
            case SDLMServiceEnums::SDLM_SERVICE_DOWNLOAD_TIMEOUT:
            case SDLMServiceEnums::SDLM_SERVICE_DOWNLOAD_FAILED:
            case SDLMServiceEnums::SDLM_SERVICE_DOWNLOAD_CONNECTION_REFUSED:
            case SDLMServiceEnums::SDLM_SERVICE_DOWNLOAD_CONTENT_NOT_FOUND:
            case SDLMServiceEnums::SDLM_SERVICE_INSTALL_FAILED:
                reportUrlData = getReportUrl(REPORT_DOWNLOAD_ERROR);
                break;
            default:
                reportUrlData = getReportUrl(REPORT_DOWNLOAD_ERROR);
                break;
            }
            fillPlaceHolders(reportUrlData.href, pkgStatus);
            qDebug()<<"reportUrl, after filling place-holders: "<<reportUrlData.href;
            QString requestUrl = VWS_HOST + reportUrlData.href;
            m_lastRequestURL.href = requestUrl;
            m_lastRequestURL.method = reportUrlData.method;
            m_currentlyProcessPkg.initData();
            cleanUpResources();
            //reporting package status to swdl-microservice
            QMetaObject::invokeMethod(m_swDownloadMgr, "requestSwdlService", Q_ARG(QString, requestUrl),
                    Q_ARG(QString, reportUrlData.method));
        }
    }
    else if(m_swdlState == SWDL_STATE_WAIT){
        reportURLsData event;
        switch (pkgStatus.m_status) {

                case SDLMServiceEnums::SDLM_SERVICE_UNINSTALL_SUCCESS:
                    notifyUpdateDBData(pkgStatus.m_packageName,"");//send empty package version
                    m_dbPkgs[pkgStatus.m_packageName] ="";
                    qDebug()<<"After updating the the DB the m_dbPkgs packages have: "<<m_dbPkgs;

                    if(m_eventsMap.contains(REPORT_HEARTBEAT)) {
                        event = m_eventsMap.value(REPORT_HEARTBEAT);
                        qDebug()<<"current href state is :  "<< event.href;
                        QString existingString = pkgStatus.m_packageName+'='+pkgStatus.m_packageVersion;
                        QString replaceString = pkgStatus.m_packageName+'=';
                        qDebug()<<"replaceString  "<< replaceString <<"toErase  "<<existingString;
                        event.href.replace(existingString,replaceString);
                        qDebug()<<"After correcting the Heartbeat current href state is :  "<< event.href;
                        m_eventsMap.insert(REPORT_HEARTBEAT, event);
                        handleHeartBeatTimeOut();
                    }
                break;

                case SDLMServiceEnums::SDLM_SERVICE_UNINSTALL_FAILED:
                    if (m_heartBeatTimer && m_heartBeatTimer->isActive() == FALSE)
                    {
                        if(m_nextHeartBeat > 0) {
                            m_heartBeatTimer->setSingleShot(true);
                            m_heartBeatTimer->start(SECONDS_TO_MILLISECS(m_nextHeartBeat));
                        }
                    }
                break;
            }
        }
    else {
        qDebug()<<"current state is either UPDATE nor WAIT "<<pkgStatus.m_packageName<<pkgStatus.m_packageVersion;
        qDebug()<<"m_swdlState state is "<<m_swdlState;
        m_dbPkgs[pkgStatus.m_packageName] = pkgStatus.m_packageVersion;
        notifyUpdateDBData(pkgStatus.m_packageName, pkgStatus.m_packageVersion);
    }
}

int SWDL_Manager::reInstallPackage(const QString &pkgName)
{
    qDebug()<<Q_FUNC_INFO;
    int pStatus=0;
    if(m_swdlState == SWDL_STATE_WAIT && m_heartBeatTimer && m_heartBeatTimer->isActive() == TRUE)
    {
        QString msg = getUninstallVSCvtMsg(pkgName);
        if (false == msg.isEmpty())
        {
            emit processVSCvtMsg(msg);
            m_heartBeatTimer->stop();
            pStatus = 1;
        }
        else
        {
            pStatus=0;
        }
    }
    qDebug()<<"reInstallPackage status : "<< pStatus;
    return pStatus;
}

bool SWDL_Manager::isSWDLReady(void)
{
    qDebug()<<Q_FUNC_INFO;
    bool ready=false;

    if( (m_swdlState == SWDL_STATE_WAIT || m_swdlState == SWDL_STATE_UPDATE) && m_isSwdlMgrReady) {
        qDebug()<<"SWDL ready.";
        ready = true;
    } else {
        qDebug()<<"SWDL Not ready.";
    }
    return ready;
}

QString SWDL_Manager::getUninstallVSCvtMsg(const QString &pkgName) {
    QJsonObject uninstallMsgJson;
    QString uninstallMsg;

    qDebug()<<Q_FUNC_INFO<<"db packages: "<<m_dbPkgs;

    if(m_dbPkgs.contains(pkgName))
    {
        QString dbVersion = m_dbPkgs.value(pkgName);
        qDebug()<<"db packagesVersion : " <<dbVersion;

        if (! dbVersion.isEmpty())
        {
            uninstallMsgJson.insert("Version", dbVersion);    /*retrieve package version from m_dbPkgs*/
            uninstallMsgJson.insert("Source", "HTTP");
            uninstallMsgJson.insert("ObjectContent", "app-pkgInfo");
            uninstallMsgJson.insert("Name",pkgName);
            uninstallMsgJson.insert(DOWNLOAD_URL,  "@@@@@@@@");
            uninstallMsgJson.insert("Identifier",pkgName);
            uninstallMsgJson.insert("PlatformVersion", "@@@@@@@@");
            uninstallMsgJson.insert("PackageAction", "uninstall");
            uninstallMsgJson.insert("DownloadAction", "non-critical");

            QJsonDocument doc(uninstallMsgJson);
            uninstallMsg = doc.toJson(QJsonDocument::Compact);
            qDebug()<<"VSCvt message: "<<uninstallMsgJson;
        }
        else
        {
            qDebug()<<"Return has uninstallMsg is NULL as we are not allowing to create the VSCvt Msg";
        }
    }
    return uninstallMsg;
}

QString SWDL_Manager::getVSCvtMsg(downloadManifestData &packageInfo) {
    QJsonObject installMsgJson;
    installMsgJson.insert("Source", "HTTP");
    installMsgJson.insert("ObjectContent", "app-pkgInfo");
    QFileInfo info(packageInfo.downloadUrl);
    installMsgJson.insert("Name", info.fileName());
    installMsgJson.insert("Version", packageInfo.packageVersion);
    installMsgJson.insert("Identifier", packageInfo.packageName);
    installMsgJson.insert(DOWNLOAD_URL, packageInfo.downloadUrl);
    installMsgJson.insert("PlatformVersion", "@@@@@@@@");
    installMsgJson.insert("PackageAction", "install");
    installMsgJson.insert("DownloadAction", "non-critical");

    QJsonDocument doc(installMsgJson);
    QString installMsg = doc.toJson(QJsonDocument::Compact);

    qDebug()<<"VSCvt message: "<<installMsg;
    return installMsg;
}

QString SWDL_Manager::getCancelSWDLMsg(void) {
    QJsonObject installMsgJson;

    installMsgJson.insert(CANCEL_DOWNLOAD, "true");
    QJsonDocument doc(installMsgJson);
    QString installMsg = doc.toJson(QJsonDocument::Compact);
    qDebug()<<"####SWDLMsg message: "<<installMsg;
    return installMsg;
}


QString SWDL_Manager::getSWDLMsg(downloadManifestData &packageInfo) {
    QJsonObject installMsgJson;

    installMsgJson.insert(DOWNLOAD_URL, packageInfo.downloadUrl);
    installMsgJson.insert(REBOOT_NEEDED, packageInfo.rebootInfo);
    installMsgJson.insert(MANDATORY, packageInfo.mandatory);
    installMsgJson.insert(ARTIFACT_VERSION, packageInfo.artifactVersion.toInt());
    installMsgJson.insert(DOWNLOAD_TYPE, packageInfo.packageName);
    QJsonDocument doc(installMsgJson);
    QString installMsg = doc.toJson(QJsonDocument::Compact);
    qDebug()<<"####SWDLMsg message: "<<installMsg;
    return installMsg;
}

reportURLsData SWDL_Manager::getReportUrl(QString eventName) {
    reportURLsData reportUrl;
    qDebug()<<Q_FUNC_INFO<<" event Name: "<<eventName;
    if(!m_eventsMap.empty() && m_eventsMap.contains(eventName)) {
        reportUrl = m_eventsMap.value(eventName);
        qDebug()<<"reportUrl, before filling place-holders: "<<reportUrl.href;
    } else {
        qDebug()<<"Un-known event/reportUrl";
    }
    return reportUrl;
}

void SWDL_Manager::fillPlaceHolders(QString& reportUrl, PackageStatus &packageStaus) {
    QString errorString = SDLMServiceEnums::convertStateToString(packageStaus.m_status);
    reportUrl.replace(PLACEHOLDER_ERROR_CODE, "{"+errorString+"}");
    reportUrl.replace(PLACEHOLDER_DOWNLOAD_STARTTIME_UTC, "{"+packageStaus.m_downloadStartTimeUTC+"}");
    reportUrl.replace(PLACEHOLDER_DOWNLOAD_ENDTIME_UTC, "{"+packageStaus.m_downloadStartTimeUTC+"}");
    reportUrl.replace(PLACEHOLDER_TOTALBYTES_DOWNLOADED, "{"+QString::number(packageStaus.m_totalBytesDownloaded)+"}");
    reportUrl.replace(PLACEHOLDER_DOWNLOAD_BITRATE, "{"+packageStaus.m_downloadBitRate+"}");
}

// check cmaf reported packages versions and db packages versions
// if different Update db data and request bootstrap again
// otherwise continue process the WAIT/UPDATE state
void SWDL_Manager::checkPackagesDetails(StringMap cmafGetPkges) {
    qDebug()<<Q_FUNC_INFO;
    bool versionCheckFails = false;
    qDebug()<<"db packages: "<<m_dbPkgs;
    foreach(QString packageName, m_dbPkgs.keys()) {
        if(cmafGetPkges.contains(packageName)) {
            if(m_dbPkgs.value(packageName) != cmafGetPkges.value(packageName)) {
                versionCheckFails = true;
                qDebug()<<"package Name: "<<packageName<<" db version: "<<m_dbPkgs.value(packageName)<<" cmaf version: "<<cmafGetPkges.value(packageName);
                m_dbPkgs[packageName] = cmafGetPkges.value(packageName);
                notifyUpdateDBData(packageName, cmafGetPkges.value(packageName));
            }
        }
    }
    if(versionCheckFails) {
        m_swdlState = SWDL_STATE_BOOTSTRAP;
        qDebug()<<"check version failed for db packages and cmaf reported packages";
    }
    processState(m_swdlState);
}

int SWDL_Manager::isSWDLUpdateInProgress()
{
    int isUpdateInProgress = 0;

    if (m_swdlState == SWDL_STATE_UPDATE)
    {
        isUpdateInProgress = 1;
    }
    qDebug()<<Q_FUNC_INFO<<" returns isUpdateInProgress: "<<isUpdateInProgress;

    return isUpdateInProgress;
}

bool SWDL_Manager::isBootStrapAllowed(void) {
    bool is_bootstrap_allowed = false;
    qDebug()<<Q_FUNC_INFO<<"m_deploymentMode : "<<m_deploymentMode<<"m_swdlBootStrapSupportMode cfg : "<< m_swdlBootStrapSupportMode;
    if((m_sacStatus == SDLM_VGDRM_SAC_STATUS_OK)&& (m_deploymentMode != SDLM_STB_DEPLOYMENT_MODE_INVALID) &&
       (CONVERT_DEPLOYMENT_MODE(m_deploymentMode) & m_swdlBootStrapSupportMode)&&
       ( m_appInstallationStatus == SDLM_APP_INSTALLATION_STATUS_OK)&&
       (m_swdlState == SWDL_STATE_BOOTSTRAP)&&
       (m_randomTimer->isActive() == FALSE)) {
        is_bootstrap_allowed = true;
    }

    if(is_bootstrap_allowed == true && m_inWaitingRoom == true ) {
        /*All conditions met to trigger bootstrap request but if we are in waiting
          room state, then start exponential back off timer to wait till
          waiting room period is over.
         */
         qDebug()<<Q_FUNC_INFO<< " Delaying bootstrap due to waiting room state";
         is_bootstrap_allowed = false;
         qint64 backOffTime = SECONDS_TO_MILLISECS(SDLM_Service::getBackOffTime());
         qDebug()<<" get back off time: "<<backOffTime;

         m_randomTimer->setSingleShot(true);
         m_randomTimer->start(backOffTime);
    }
    return is_bootstrap_allowed;
}

void SWDL_Manager::handleSACStatus(int sacStatus, int swdlBootStrapDelay) {
    qDebug()<<Q_FUNC_INFO<<"acStatus : "<<sacStatus<<"swdlBootStrapDelay : "<<swdlBootStrapDelay;
    m_sacStatus = (SDLM_VGDRM_SAC_STATUS)sacStatus;
    m_swdlBootStrapDelay = swdlBootStrapDelay;
    if(isBootStrapAllowed()){
        processState(m_swdlState);
    } else {
        qDebug()<<Q_FUNC_INFO<<"SWDL_Manager bypass bootsrap intialisation, sacStatus::"<<sacStatus << " m_deploymentMode::" << m_deploymentMode;
    }
}

void SWDL_Manager::handleDeploymentMode(int deploymentMode)
{
    qDebug()<<Q_FUNC_INFO<<" "<<deploymentMode;
    m_deploymentMode = (SDLM_STB_DEPLOYMENT_MODE)deploymentMode;
    if(isBootStrapAllowed()){
        processState(SWDL_STATE_BOOTSTRAP);
    } else {
        qDebug()<<"SWDL_Manager bypass bootsrap intialisation sac status :: " << m_sacStatus << ",m_swdlState ::" << m_swdlState;
    }
}

void SWDL_Manager::handleAppInstallationComplete(int appInstallationStatus)
{
    qDebug()<<Q_FUNC_INFO<<" "<<appInstallationStatus;
    m_appInstallationStatus = (SDLM_APP_INSTALLATION_STATUS)appInstallationStatus;
    if(isBootStrapAllowed()){
        processState(SWDL_STATE_BOOTSTRAP);
    } else {
        qDebug()<<"SWDL_Manager bypass bootsrap intialisation sac status :: " << m_sacStatus << ",m_swdlState ::" << m_swdlState;
    }
}
void SWDL_Manager::handleWaitingRoomStatus(bool inWaitingRoom)
{
    qDebug()<<Q_FUNC_INFO<<" Received waiting room status as: "<<inWaitingRoom;
    m_inWaitingRoom = inWaitingRoom;
}


void SWDL_Manager::handleRandomTimeOut(void)
{
    qDebug()<<Q_FUNC_INFO<<"Random BOOTSTRAP Timer elapsed and processing state SWDL_STATE_BOOTSTRAP ";
    m_swdlState = SWDL_STATE_BOOTSTRAP;
    if(isBootStrapAllowed()) {
       //build the query with supported packages and request
        QString uri = VWS_HOST + "/swdownload/bootstrap";
        QMap<QString, QString>::iterator itr;
        int count;
        for (itr = m_dbPkgs.begin(),count=0; itr != m_dbPkgs.end(); ++itr,++count) {
            qDebug() << itr.key() << ": " << itr.value() << endl;
            if(count == 0) {
                uri = uri + "?" + itr.key() + "=" + itr.value();
            } else {
                uri = uri + "&" + itr.key() + "=" + itr.value();
            }
        }
        uri = uri + "&" + DEVICE_SUBTYPE + "=" + m_deviceSubType;
        qDebug()<<"url of bootrstrap: "<<uri;
        m_lastRequestURL.href = uri;
        if(m_isNetworkActive) {
            QMetaObject::invokeMethod(m_swDownloadMgr, "requestSwdlService", Q_ARG(QString, uri));
        } else {
            startRetryTime();
        }
        m_swdlBootStrapDelay= 0;
    } else {
        qDebug()<<"SAC not yet success, and waits for sac status ok"<< "Deployment mode : "<<m_deploymentMode<<" -  "<<CONVERT_DEPLOYMENT_MODE(m_deploymentMode) <<"bootStrap Supported Mode : "<< m_swdlBootStrapSupportMode;
    }
}

/*
"packageInfo": [{
                "packageName": "bundledapps",
                "packageVersion": "02.00.08"
            }]
*/
QString SWDL_Manager::getSDLMPackageInfo(QStringList &supportedExtPkgList)
{
    QJsonArray pkgInfoJsonArray;
    QJsonObject rootJsonObject;
    QString packageInfo;

    foreach(QString package, supportedExtPkgList)
    {
        QJsonObject pkg;
        if(!package.isEmpty() && ! m_dbPkgs.value(package).isEmpty())
        {
            pkg[DOWLOADED_PACKAGE_NAME] = package;
            pkg[DOWLOADED_PACKAGE_VERSION] = m_dbPkgs.value(package);
            pkgInfoJsonArray.append(pkg);
        }
    }
    if(! pkgInfoJsonArray.isEmpty())
    {
        rootJsonObject[DOWLOADED_PACKAGE_INFO] = pkgInfoJsonArray;
        QJsonDocument doc(rootJsonObject);
        packageInfo = doc.toJson(QJsonDocument::Compact);
        qDebug()<<"supported Ext Package Info : "<<packageInfo;
    }
    else
    {
        packageInfo="";
         qDebug()<<"Package info is empty, so returning empty string ";
    }

    return packageInfo;
}
