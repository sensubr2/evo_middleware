/*****************************************************************************
*  Copyright (c) 2021  : SYNAMEDIA
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Limited without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Task/Module Name    :  IVP-A Logging Proxy
*  File Name           :  IVPALoggingProxy.cpp
*  Author              :  Rajath Pai, Ruchi Gupta
*  Originated          :
*
*  Description         :  This class is responsible for formatting, processing
*                         and uploading the logs to the Client Event Reporter
*                         microservice for IVP-Analytics.
*
******************************************************************************/

#include <fstream>
#include <iostream>
#include <unistd.h>
#include <QDir>
#include <QDateTime>
#include <QSslCertificate>
#include <QSslConfiguration>
#include <QSslError>
#include <QDebug>
#include <QList>
#include <QUrlQuery>
#include <QtNetwork/QNetworkAccessManager>
#include <QtNetwork/QHttpMultiPart>
#include <QtNetwork/QNetworkReply>
#include <QRegularExpression>

#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"

#include "LoggingService.h"
#include "IVPALoggingProxy.h"

#ifdef ENABLE_CRASH_REPORTING
#include "crashlogger.h"
#endif

// to track the successful upload of device settings to UPM.
static bool firstUploadSuccess;

IVPALoggingProxy* IVPALoggingProxy::GetInstance(QObject *parent) {

   static IVPALoggingProxy* m_pInstance;

   if (!m_pInstance) {
       m_pInstance = new IVPALoggingProxy(parent);
   }
   return m_pInstance;
}

IVPALoggingProxy::IVPALoggingProxy(QObject *parent) :
                             QObject(parent),
                             m_loggingSvcState(LoggingServiceEnums::STATE_IDLE)
{

    qDebug() << Q_FUNC_INFO;

    // Connect to signals on parent object.
    LoggingService* serviceObj = qobject_cast<LoggingService*>(this->parent());

    connect(serviceObj, SIGNAL(deviceInfoJsonConstructed(const QByteArray&)),
            this, SLOT(processDeviceInfoJson(const QByteArray&)));

    connect(serviceObj, SIGNAL(networkStatusChanged(const QString&)),
            this, SLOT(onConnectionStatusChanged (const QString&)));

    connect(serviceObj, SIGNAL(logReceived(const QString&, const QString&, const qint32&, const QString&)),
            this, SLOT(logReceivedSlot(const QString&, const QString&, const qint32&, const QString&)));

    connect(serviceObj, SIGNAL(deploymentModeChanged(const QString&)),
            this, SLOT(setDepMode(const QString&)));

    m_jsonReply = NULL;

    m_settingsReply = NULL;
    m_resendCounter= 0;

    m_logUploadTimer = NULL;
    m_heartbeatTimer = NULL;

    m_timeToNextUpload = ANALYTICS_LOGGER_MAX_LOG_INTERVAL_FOR_CACHING_IN_MSEC;
    m_heartbeatIntervalInSec = ANALYTICS_LOGGER_HEARTBEAT_TIME_INTERVAL_IN_MSEC/1000;

    // Re-use QNetworkAccessManager instance from LoggingService.
    m_manager = serviceObj->getNetworkManagerInstance();
#ifdef TEST_ENABLED
    m_writeToFile = 0;

    QString writeToFile = getenv("LOGGER_ENABLE_WRITE_TO_TMPFS");
    if (!writeToFile.isEmpty() && (writeToFile.toInt() == 1)) {
        m_writeToFile = 1;
    }
#endif
}

IVPALoggingProxy::~IVPALoggingProxy()
{
    qDebug() << Q_FUNC_INFO;

    if (m_logUploadTimer)
    {
        disconnect(m_logUploadTimer, SIGNAL(timeout()), this,
                                     SLOT(raiseUploadEventSlot()));
        delete m_logUploadTimer;
        m_logUploadTimer = NULL;
    }

    if (m_heartbeatTimer)
    {
        disconnect(m_heartbeatTimer, SIGNAL(timeout()), this,
                                     SLOT(raiseHeartbeatEventSlot()));
        delete m_heartbeatTimer;
        m_heartbeatTimer = NULL;
    }

    if (m_manager)
    {
        m_manager = NULL;
    }
}

void IVPALoggingProxy::processProxyConfiguration(QJsonObject& loggingConfigurationsObj)
{
    qDebug() << Q_FUNC_INFO;

    QJsonValue ivpaConfigVal = loggingConfigurationsObj.value("IVP-A");
    if (!ivpaConfigVal.isObject()) {
        qDebug() << Q_FUNC_INFO << "IVP-A config object has wrong schema!";
        return;
    }
    QJsonObject ivpaConfigObj = ivpaConfigVal.toObject();
    if (ivpaConfigObj.isEmpty()) {
        qDebug() << Q_FUNC_INFO << "IVP-A config object is empty!";
        return;
    }
    qDebug() << Q_FUNC_INFO << "IVP-A config obj: " << ivpaConfigObj;

    QVariantMap ivpaConfigMap = ivpaConfigObj.toVariantMap();

    m_eventList = ivpaConfigMap["eventList"].toStringList();
    if (m_eventList.isEmpty()) {
        qDebug() << Q_FUNC_INFO << "Event List is empty!";
    }
    qDebug() << Q_FUNC_INFO << "Event List :" << m_eventList;

    if (ivpaConfigMap["heartbeatIntervalInSec"].toInt() != 0) {
        m_heartbeatIntervalInSec = ivpaConfigMap["heartbeatIntervalInSec"].toInt() * 1000;
    } else {
        m_heartbeatIntervalInSec = ANALYTICS_LOGGER_HEARTBEAT_TIME_INTERVAL_IN_MSEC/1000;
    }
    qDebug() << Q_FUNC_INFO << "Heartbeat interval: [" << m_heartbeatIntervalInSec << "]";

}

void IVPALoggingProxy::create()
{
     /* Create a map of the Deployment Mode and the type
      * to be provided for the Service Delivery type.
      */
     m_depModeMap.insert("dth", "DTH");
     m_depModeMap.insert("ipMDU", "IP_MULTICAST");
     m_depModeMap.insert("iptvUnicast", "ABR");

     // create the log upload timer and connect it to the timer expiry slot.
     m_logUploadTimer = new QTimer(this);
     m_logUploadTimer->setSingleShot(true);
     connect(m_logUploadTimer, SIGNAL(timeout()), this,
                               SLOT(raiseUploadEventSlot()));

     // Heartbeat timer is created to generate a HEARTBEAT log every 5 minutes.
     m_heartbeatTimer = new QTimer(this);
     m_heartbeatTimer->setSingleShot(false);

     // start heartbeat timer.
     connect(m_heartbeatTimer, SIGNAL(timeout()), this,
                               SLOT(raiseHeartbeatEventSlot()));
     m_heartbeatTimer->start(m_heartbeatIntervalInSec*1000);

     QDir d;
     const QDir &tmpStoragePath = QDir(LoggingServiceEnums::TMP_STORAGE_PATH);
     if (!tmpStoragePath.exists()) {
         bool tmpStoragePathCreation =
                              d.mkpath(LoggingServiceEnums::TMP_STORAGE_PATH);
         qDebug() << "unzip path creation " << tmpStoragePathCreation;
     }
}

void IVPALoggingProxy::destroy(void) {
    qDebug() << Q_FUNC_INFO;

    cleanupResources();
}

void IVPALoggingProxy::processDeviceInfoJson(const QByteArray& deviceInfoJson) {
    qDebug() << Q_FUNC_INFO << "deviceInfo obj received!";

    QJsonObject deviceInfoObj;
    QJsonValue deviceId, deviceType, mrsReleaseNumber, driverVersion, model;
    QJsonParseError err;
    err.error = QJsonParseError::NoError;
    QJsonDocument deviceInfoDoc = QJsonDocument::fromJson(deviceInfoJson, &err);

    if (err.error != QJsonParseError::NoError)
    {
        qWarning() << Q_FUNC_INFO << "Unable to parse json " << err.errorString();
        goto errorHandler;
    }

    deviceInfoObj = deviceInfoDoc.object();

    // Parse and store deviceId.
    deviceId = deviceInfoObj["deviceId"];
    if (!deviceId.isNull() && deviceId.isString()) {
        m_deviceId = deviceId.toString();
       qDebug() << Q_FUNC_INFO << "DeviceId parsed! " << m_deviceId;
       // deviceId should not be uploaded as part of this object to UPM.
        deviceInfoObj.remove("deviceId");
    }

    // Parse and store deviceType.
    deviceType = deviceInfoObj["deviceType"];
    if (!deviceType.isNull() && deviceType.isString()) {
        m_deviceType = deviceType.toString();
        qDebug() << Q_FUNC_INFO << "DeviceType parsed! " << m_deviceType;
        // deviceType should not be uploaded as part of this object to UPM.
        deviceInfoObj.remove("deviceType");
    }

    // Parse and store MRS release number.
    mrsReleaseNumber = deviceInfoObj["applicationVersion"];
    if (!mrsReleaseNumber.isNull() && mrsReleaseNumber.isString()) {
        m_MRSReleaseNumber = mrsReleaseNumber.toString();
       qDebug() << Q_FUNC_INFO << "MRS release number parsed! " << m_MRSReleaseNumber;
    }

    // Parse and store manufacturer.
    model = deviceInfoObj["model"];
    if (!model.isNull() && model.isString()) {
        // get manufacturer using the deviceModel.
        m_manufacturer = getManufacturer(model.toString());
       qDebug() << Q_FUNC_INFO << "device manufacturer parsed! " << m_manufacturer;
    }

    // Remove driver version.
    deviceInfoObj.remove("driverVersion");

    // Remove deviceModelName.
    deviceInfoObj.remove("deviceModelName");

    // Setting m_deviceModelJsonDoc for upload to UPM.
    m_deviceModelJsonDoc = QJsonDocument(deviceInfoObj);

    errorHandler:
    disconnect(parent(), SIGNAL(deviceInfoJsonConstructed(const QByteArray&)),
            this, SLOT(processDeviceInfoJson(const QByteArray&)));
}

void IVPALoggingProxy::logReceivedSlot(const QString &category,
                                const QString &event,
                                const qint32 &level,
                                const QString &msg) {
    qDebug() << Q_FUNC_INFO << "EVENT::" << event << " MSG: " << msg;

    if (!m_eventList.contains(event)) {
        qDebug() << Q_FUNC_INFO << event << "is not relevant for IVP-A! Skipping.";
        return;
    }

    // Post-Processing the data in the required format.
    QString log = prepareLogString(category, event, level, msg);

    // storing the received log.
    raiseEvent(log, LoggingServiceEnums::STORE);
}

void IVPALoggingProxy::onConnectionStatusChanged(const QString& nwStatusChangedEvent)
{
    qDebug() << Q_FUNC_INFO << "event: " << nwStatusChangedEvent;

    // Update network state.
    if (nwStatusChangedEvent == "STB_DISCONNECT")
    {
        setLoggingSvcState(LoggingServiceEnums::STATE_DISCONNECTED);
    }
    else if (nwStatusChangedEvent == "STB_CONNECT")
    {
        setLoggingSvcState(LoggingServiceEnums::STATE_CONNECTED);

        /* STB can report CER Events, when NWM "STB_CONNECT" event arrives.
           So inserting all reserved event logs in to m_logEventList and
           clear the reserved event list. */
        m_logEventList.insert(m_logEventList.end(),
                              m_logEventReserveList.begin(),
                              m_logEventReserveList.end());

        m_logEventReserveList.clear();

        /* Jira:IPDTH-20916 Fix: When logging service receives NWM STB_CONNECT
           event(i.e. from TLC to Connect), added a check for upload timer
           (Timer for next upload) is running or not. if timer is not running,
           then call initLogUploadTimer(), so that will get next upload timer
           value from CER and then start the upload timer with timeout value
           received from CER. */
        if (!m_logUploadTimer->isActive())
        {
            qDebug() << Q_FUNC_INFO << "starting m_logUploadTimer...";
            initLogUploadTimer();
        }
    }
    else
    {
        qDebug() << Q_FUNC_INFO << " onConnectionStatusChanged:: Invalid event";
    }
}

void IVPALoggingProxy::initLogUploadTimer(void)
{
    // Do an HTTP GET to get the time at which first upload must take place.
    qDebug() << Q_FUNC_INFO << "Doing an HTTP GET to CER...";
    m_jsonReply = m_manager->get(QNetworkRequest(QUrl(CER_CONFIG_URL)));
    connect(m_jsonReply, SIGNAL(finished()), this, SLOT(onCERConfigReceived()));
}

void IVPALoggingProxy::onCERConfigReceived()
{
    // get the response
    QString response = (QString) m_jsonReply->readAll();
    qDebug() << Q_FUNC_INFO << "Response after GET CER/config";

    switch (m_jsonReply->error()) {
        case QNetworkReply::NoError:
        {
            qDebug() << Q_FUNC_INFO << "QNetworkReply::NO ERROR"
                     << endl << response;
#ifdef TEST_ENABLED
            if (m_writeToFile) {
                // save response to a file.
                QString filePath =
                    LoggingServiceEnums::GET_CER_CONFIG_RESPONSE_STORAGE_PATH;
                qDebug() << Q_FUNC_INFO << "Storing response in path: "
                         << filePath << endl;
                QFile file(filePath);
                if(file.open(QIODevice::WriteOnly | QIODevice::Text))
                {
                    QTextStream out(&file);
                    out << response;
                }
                else
                {
                    qCritical() << "Error writing file ";
                }
                file.flush();
                file.close();
            }
#endif
            /* Parse response to retrieve milliseconds remaining
             * until next upload and restart timer with the same.
             */
            setTimeToNextUpload(response);
        }
        break;

        default:
        case QNetworkReply::TimeoutError :
        case QNetworkReply::HostNotFoundError :
            qCritical() << "NETWORK REPLY ERROR:[" << response
                        << "]. Falling back on default timer." << endl;
            m_timeToNextUpload = ANALYTICS_LOGGER_MAX_LOG_INTERVAL_FOR_CACHING_IN_MSEC;
            break;
    }

    qDebug() << Q_FUNC_INFO << "Seconds remaining till next upload:["
             << m_timeToNextUpload/1000 << "]" << endl;

    m_logUploadTimer->start(m_timeToNextUpload);

    disconnect(m_jsonReply, SIGNAL(finished()), this, SLOT(onCERConfigReceived()));
    m_jsonReply->deleteLater(); // prevent memory leak
}

void IVPALoggingProxy::setTimeToNextUpload(QString queryResponse)
{
    QJsonParseError err;
    err.error = QJsonParseError::NoError;
    QJsonDocument doc = QJsonDocument::fromJson(queryResponse.toUtf8(), &err);
    if (err.error != QJsonParseError::NoError)
    {
        qWarning() << "Unable to parse json." << err.errorString()
                   << " Use default log upload interval of "
                   << ANALYTICS_LOGGER_MAX_LOG_INTERVAL_FOR_CACHING_IN_MSEC/1000 << "seconds - ";
        m_timeToNextUpload = ANALYTICS_LOGGER_MAX_LOG_INTERVAL_FOR_CACHING_IN_MSEC;
        return;
    }
    /* Parse JSON response to locate "reportTime" key. Then, calculate number of
     * seconds from present time till the reportTime parsed.
     */
    QString reportTimeStr = doc.object().value("reportTime").toString();
    qDebug() << Q_FUNC_INFO << "Report time from CER Response: "
             << reportTimeStr << endl;
    if (!reportTimeStr.isEmpty())
    {
        QDateTime reportTime = QDateTime::fromString(reportTimeStr, Qt::ISODate);
        m_timeToNextUpload = QDateTime::currentDateTimeUtc().msecsTo(reportTime);
    } else {
        m_timeToNextUpload = ANALYTICS_LOGGER_MAX_LOG_INTERVAL_FOR_CACHING_IN_MSEC;
    }
}

void IVPALoggingProxy::raiseUploadEventSlot(void)
{
    qDebug() << Q_FUNC_INFO << "raiseUploadEventSlot::Timer Expired";

    // raising UPLOAD event.
    raiseEvent(NULL, LoggingServiceEnums::UPLOAD);
}

void IVPALoggingProxy::raiseHeartbeatEventSlot(void)
{
    qDebug() << Q_FUNC_INFO << "raiseHeartbeatEventSlot::Timer Expired";

    if (!m_deviceId.isEmpty())
    {
        // Post-Processing the data in the required format
        QString heartbeatLog = prepareLogString("BOOT", "HEARTBEAT", 1, NULL);

        // storing heartbeat log
        raiseEvent(heartbeatLog, LoggingServiceEnums::STORE);
    }
    else
    {
        qDebug() << Q_FUNC_INFO << "m_deviceId is NULL" << m_deviceId;
    }
}

void IVPALoggingProxy::raiseEvent(QString log,
                             LoggingServiceEnums::eLOGGING_Event_Type eventType)
{
    bool status = false;

    switch (eventType)
    {
        case LoggingServiceEnums::STORE:
        {
            // No point in logging if there is no connection at the client side.
            if(LoggingServiceEnums::STATE_CONNECTED == m_loggingSvcState)
            {
                qDebug() << Q_FUNC_INFO << "raiseEvent eventType:: STORE";
                if (log.isEmpty())
                    return;

                if (m_resendCounter != 0)
                {
                    // IN process of sending previous file so caching the log.
                    qDebug() << Q_FUNC_INFO
                             << "log upload in progress caching the new log";
                    m_logEventCacheList.push_back(log);
                }
                else
                {
                    // Store event in the vector.
                    m_logEventList.push_back(log);
                }
            }
            else
            {
                /* Store (WAITINGROOM_ENTRY/WAITINGROOM_EXIT/STB_DISCONNECT/
                   STB_POWER_ON/APP_LAUNCHED/APP_EXIT/ERROR) event logs in
                   m_logEventReserveList for logging
                   service disconnected state. */
                if (log.contains("#event=WAITINGROOM_ENTRY") ||
                    log.contains("#event=WAITINGROOM_EXIT") ||
                    log.contains("#event=STB_DISCONNECT") ||
                    log.contains("#event=STB_POWER_ON") ||
                    log.contains("#event=APP_LAUNCHED") ||
                    log.contains("#event=APP_EXIT") ||
                    log.contains("#event=ERROR"))
                {
                    m_logEventReserveList.push_back(log);
                    qDebug() << Q_FUNC_INFO
                             << "raiseEvent ::STATE_DISCONNECTED eventType:: STORE";
                }
            }
            break;
        }

        // UPLOAD logs collected till this point.
        case LoggingServiceEnums::UPLOAD:
        {
            // No point in Uploading if there is no connection at the client side
            if(LoggingServiceEnums::STATE_CONNECTED == m_loggingSvcState)
            {
                qDebug() << Q_FUNC_INFO << "raiseEvent eventType:: UPLOAD";
                status = dumpToFileAndUpload();
                qDebug() << Q_FUNC_INFO << "dumpToFileAndUpload status ["
                         << status << "]";
            }
            break;
        }
        default:
            break;
    }
}

bool IVPALoggingProxy::dumpEventsIntoTmpFile(QString fileName)
{
    qDebug() << Q_FUNC_INFO << " logFile=" << fileName;

    QFile file(fileName);
    // Trying to open in WriteOnly and Text mode
    if(!file.open(QFile::WriteOnly | QFile::Text))
    {
        qCritical() << " Could not open file for writing";
        return false;
    }

    // To write text, we use operator<<(),
    // which is overloaded to take
    // a QTextStream on the left
    // and data types (including QString) on the right
    QTextStream out(&file);

    std::vector<QString>::const_iterator it;
    for (it = m_logEventList.begin(); it!= m_logEventList.end(); ++it)
    {
        QString str = *it;
        out << str;
        out << "\n";
    }

    file.flush();
    file.close();
    return true;
}

bool IVPALoggingProxy::dumpToFileAndUpload(void)
{
    QDateTime dateTime = QDateTime::currentDateTimeUtc();
    m_lastPathSent = LoggingServiceEnums::TMP_STORAGE_PATH
                      + "log_" + dateTime.toString("yyyy-MM-dd'T'hh:mm:ss.ss");
#ifdef ENABLE_CRASH_REPORTING
    /* api to process the crash and notify to CTAP/ELK */
    processCrashInfoEx();

    if(!firstUploadSuccess)
    {
        /* Process crash events to notify Conviva once after reboot - ie only once per bootup*/
        processCrashEvent();

        /* Waiting for the optimal time to read the crash info in order to avoid
         * losing the data.
        */
        processCrashInfo();
    }
#endif

    if(false == dumpEventsIntoTmpFile(m_lastPathSent))
    {
        qDebug() << Q_FUNC_INFO << "dumpEventsIntoTmpFile failed";
        return false;
    }

    if(false == uploadJSON(m_lastPathSent))
    {
        qDebug() << Q_FUNC_INFO << "uploadJSON failed";
        return false;
    }

     qDebug() << Q_FUNC_INFO << "dumpToFileAndUpload Succeeded";
     return true;
}

bool IVPALoggingProxy::uploadJSON(QString fileName)
{

    // Device settings have to be updated in UPM before the first upload.
    // This is to be done only once after the box boots.
    // In case this upload fails, retry at the next JSON upload episode.
    if ((!firstUploadSuccess) &&
            (LoggingServiceEnums::STATE_CONNECTED == m_loggingSvcState))
    {
        qDebug() << Q_FUNC_INFO << "Posting device settings to UPM... ";
        postDeviceSettingsToUPM();
    }

    qDebug() << Q_FUNC_INFO << "Uploading JSON...";
    if (LoggingServiceEnums::STATE_DISCONNECTED == m_loggingSvcState)
    {
        // aborting upload
        cleanupResources();
        m_resendCounter = 0;
        return false;
    }

    // increment the resend counter
    m_resendCounter++;

    QFile *file = new QFile(fileName);
    if (!file->exists())
    {
        qCritical() << "File Does not exist" << fileName;
        delete file;
        return false;
    }

    if (m_resendCounter == 1) {
        qDebug() << Q_FUNC_INFO << "Calling JSONifyLogFile...";
        JSONifyLogFile(file);
    }

    QNetworkRequest request(QUrl(CER_REPORT_URL));
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    // Do a HTTP PUT of the JSON object to CER.
    qDebug() << Q_FUNC_INFO << "Doing an HTTP PUT to CER...";
    // Upload compacted version of the JSON.
    QByteArray payload = m_doc.toJson(QJsonDocument::Compact);
    qDebug() << Q_FUNC_INFO << "PUT payload size = [" << payload.size() << "]";
    m_jsonReply = m_manager->put(request, payload);
    connect(m_jsonReply, SIGNAL(finished()), this,
                     SLOT(onJSONUploadFinished()));

    // Upload to local server - BEGIN
    {
        /* In order to upload to a local server alongside CER,
         * two environment variables must be present:
         * - TEST_UPLOAD_URL: local server URL serving as the POST endpoint.
         *   Currently, we use "http://10.197.44.157:9200/stblogs/logs".
         * - UPLOAD_TO_LOCAL_SERVER: a runtime switch (YES/NO) to control
         *   the upload.
         */
        QString uploadPath = NULL;
        QString uploadToLocal = NULL;

        uploadPath = (QString) getenv("TEST_UPLOAD_URL");
        uploadToLocal = (QString) getenv("UPLOAD_TO_LOCAL_SERVER");

        if ((uploadPath != NULL) && (uploadToLocal != NULL) &&
                       (uploadToLocal.compare("YES", Qt::CaseSensitive) == 0))
        {
            qDebug() << Q_FUNC_INFO << "LOCAL_UPLOAD "
                     << "uploading to local server...";

            QUrl uploadUrl = QUrl(uploadPath, QUrl::TolerantMode);
            QNetworkRequest testRequest(uploadUrl);
            testRequest.setHeader(QNetworkRequest::ContentTypeHeader,
                                                           "application/json");

            /* Do a HTTP POST of a compacted version of the JSON object
             * to VM server to be viewed in Kibana.
             */
            qDebug() << Q_FUNC_INFO << "Doing an HTTP POST to ["
                     << uploadUrl << "]...";
            m_manager->post(testRequest, m_doc.toJson(QJsonDocument::Compact));
        } else {
            qDebug() << Q_FUNC_INFO << "LOCAL_UPLOAD "
                     << "Not uploading to local server!";
        }
    }     // Upload to local server - END
    if (file)
    {
        delete file;
    }
    return true;
}

void IVPALoggingProxy::onJSONUploadFinished(void)
{
    // get the response
    QString data = (QString) m_jsonReply->readAll();
    qDebug() << Q_FUNC_INFO << "Response after CER report " << data;

    if (m_jsonReply->error() > 0)
    {
        qDebug() << Q_FUNC_INFO << "Error occured: "
            << m_jsonReply->error() << " : " << m_jsonReply->errorString();
    }

    switch (m_jsonReply->error())
    {
        case QNetworkReply::NoError:
        {
            qDebug() << Q_FUNC_INFO << "NO ERROR" << endl;
#ifdef TEST_ENABLED
            if (m_writeToFile == 1) {
                // save response to a file.
                QFile file(LoggingServiceEnums::POST_RESPONSE_STORAGE_PATH);
                if(file.open(QIODevice::WriteOnly | QIODevice::Text))
                {
                    QTextStream out(&file);
                    out << data;
                }
                else
                {
                     qCritical() << "Error reading file on post response ";
                }
                file.flush();
                file.close();
            }
#endif
            cleanupResources();
            m_resendCounter = 0;

            /* Parse response to retrieve milliseconds remaining until next
             * upload and restart timer with the same.
             */
            setTimeToNextUpload(data);
            qDebug() << Q_FUNC_INFO << "Restarting timer with "
                     << m_timeToNextUpload << " seconds";
            m_logUploadTimer->start(m_timeToNextUpload);
        }
        break;

        default:
        case QNetworkReply::TimeoutError :
        case QNetworkReply::HostNotFoundError :
        {
            qDebug() << Q_FUNC_INFO << "NETWORK REPLY ERROR resendCounter "
                     << m_resendCounter;
            // resend the file if the counter is < 3
            if (m_resendCounter < ANALYTICS_LOGGER_MAX_RETRY_ATTEMPTS)
            {
                // To avoid hogging of the CPU, add a sleep.
                qDebug() << Q_FUNC_INFO << "uploadJSON::Going to sleep for "
                         << m_resendCounter << " seconds...";
                sleep(m_resendCounter);

                qDebug() << Q_FUNC_INFO << "calling uploadJSON for "
                         << m_lastPathSent;
                uploadJSON(m_lastPathSent);
            }
            else
            {
                /* After ANALYTICS_LOGGER_MAX_RETRY_ATTEMPTS attempts at upload,
                 * we're probably sure that the network/CER is down.
                 * Since no response is received from CER, start the upload timer
                 * with default interval.
                 */
                qCritical() << Q_FUNC_INFO
                            << "File could not be sent. Restart upload timer with "
                            << ANALYTICS_LOGGER_MAX_LOG_INTERVAL_FOR_CACHING_IN_MSEC << endl;
                m_logUploadTimer->start(ANALYTICS_LOGGER_MAX_LOG_INTERVAL_FOR_CACHING_IN_MSEC);
                cleanupResources();
                m_resendCounter = 0;
            }
        }
        break;
    }
}

void IVPALoggingProxy::JSONifyLogFile(QFile* logFile)
{
    QJsonObject finalObj;

    if (logFile->open(QIODevice::ReadOnly | QIODevice::Text))
    {
        QTextStream in(logFile);
        while (!in.atEnd())
        {
            QString logLine = in.readLine();
            // JSONify each log line from log file.
            qDebug() << Q_FUNC_INFO << "Log Line is :: " << logLine << " END";

            if (!logLine.isNull())
                JSONifyLogLine(logLine);
        }
        logFile->close();
    }
    else
    {
        qDebug() << Q_FUNC_INFO << "File open failed!";
    }

    finalObj.insert("events", QJsonValue(m_jsonObjArray));

    setJSONDoc(finalObj);

#ifdef TEST_ENABLED
    if (m_writeToFile == 1) {
        m_lastJsonPathSent = m_lastPathSent+ ".json";

        QFile jsonFile(m_lastJsonPathSent);

        if (!jsonFile.open(QIODevice::WriteOnly))
        {
            qWarning("Couldn't open save file.");
        }
        else
        {
            qDebug() << Q_FUNC_INFO << "Path is " << jsonFile.fileName();
        }

        // write an indented, readable version of the JSON to the file.
        jsonFile.write(m_doc.toJson(QJsonDocument::Indented));
        jsonFile.close();
    }
#endif
}

void IVPALoggingProxy::JSONifyLogLine(const QString &logLine)
{
    // Each log line in the file will be of the format:
    // <dateTime>, <subsystem>, <nodeType>, <msgType>,
    // #deviceId=, #deviceVersion=, #className=,
    // #category=, #event=, #screen=, #filter=,
    // #msg=
    QJsonObject jsonObj;
    QStringList commaFieldList, hashFieldList;

    // Retrieve comma separated fields.
    commaFieldList = logLine.split(",", QString::SkipEmptyParts);

    if (commaFieldList.size() < 5)
    {
        qDebug() << Q_FUNC_INFO << "logLine in " << m_lastPathSent << "is invalid";
        return;
    }

    // Add <dateTime>, <subsystem>, <nodeType>, <msgType> to JSON object.
    jsonObj.insert("dateTime", commaFieldList[0]);
    jsonObj.insert("component", "STB");
    jsonObj.insert("subsystem", "STB");
    jsonObj.insert("msgType", commaFieldList[3]);

    if(!m_depMode.isEmpty())
        jsonObj.insert("deviceMode", m_depMode);

    // Retrieve hash separated fields.
    hashFieldList = commaFieldList[4].split("#", QString::SkipEmptyParts);

    if (!hashFieldList.contains("#householdId="))
    {
        if (!m_householdId.isEmpty())
        {
            jsonObj.insert("householdId", m_householdId);
        }
        else
        {
            qDebug() << Q_FUNC_INFO << "householdId empty";
        }
    }

    if (!hashFieldList.contains("#userProfileId="))
    {
        if (!m_userProfileId.isEmpty())
        {
            jsonObj.insert("userProfileId", m_userProfileId);
        }
        else
        {
            qDebug() << Q_FUNC_INFO << "userProfileId empty";
        }
    }

    for (int i = hashFieldList.size() - 1; i >= 0; i--)
    {
        QStringList keyValuePair ={"",""};
        qint32 indx = hashFieldList[i].indexOf('=');
        qint32 len = 0;
        keyValuePair[0] = hashFieldList[i].left(indx);
        len = hashFieldList[i].length();
        /* check for empty value after '=' like "msg=" */
        if (len > (indx+1))
        {
            keyValuePair[1] = hashFieldList[i].right(len - (indx+1));
        }

        if (keyValuePair.size() <= 1 )
        {
            qDebug() << Q_FUNC_INFO <<"skipping as key val pair missing, on iteration num:"<<i;
            continue;
        }

        if ((keyValuePair[0] == "position") ||
                    (keyValuePair[0] == "bitRate") ||
                    (keyValuePair[0] == "recordDuration"))
        {
            jsonObj.insert(keyValuePair[0], keyValuePair[1].toDouble());
        }
#ifdef ENABLE_CRASH_REPORTING
        else if (keyValuePair[0] == "crashContext") // Insert crashContext info as JSON object
        {
            QJsonObject crashConObj;
            QStringList crashFieldList;

            // Retrieve ';' separated fields.
            crashFieldList = keyValuePair[1].split(";", QString::SkipEmptyParts);
            for (int i = 0; i < crashFieldList.size(); i++)
            {
                QStringList crashKeyValue = crashFieldList[i].split(':');
                if (!crashKeyValue.isEmpty())
                    crashConObj.insert(crashKeyValue[0], crashKeyValue[1]);
            }
            if (!crashConObj.isEmpty())
                jsonObj.insert(keyValuePair[0], crashConObj);
        }
#endif
        else if ((keyValuePair[0] == "contentType") && keyValuePair[1].contains("-PREVIEW"))
        {
            /* IVPA does not process "VOD-PREVIEW", so report it as "VOD" */
            keyValuePair[1] = keyValuePair[1].remove("-PREVIEW");
            jsonObj.insert(keyValuePair[0], keyValuePair[1]);
        }
        else if ((keyValuePair[0] == "deeplinkURL") && keyValuePair[1].contains("<hash>"))
        {
            keyValuePair[1] = keyValuePair[1].replace("<hash>", "#");
            jsonObj.insert(keyValuePair[0], keyValuePair[1]);
        }
        else
        {
            jsonObj.insert(keyValuePair[0], keyValuePair[1]);
        }

        // Insert Service Delivery type in case of Playback/Signal(FAILURE/REGAINED)
        if ((keyValuePair[0] == "contentType") ||
            (keyValuePair[1] == "SIGNAL_FAILURE") ||
            (keyValuePair[1] == "SIGNAL_REGAINED"))
        {
            QString serviceDeliveryType = getServiceDeliveryType(keyValuePair[1]);

            if(!serviceDeliveryType.isEmpty())
                jsonObj.insert("serviceDeliveryType", serviceDeliveryType);
        }
    }

    m_jsonObjArray.push_back(jsonObj);

}

void IVPALoggingProxy::postDeviceSettingsToUPM()
{
    qDebug() << Q_FUNC_INFO << " BEGIN";

    QNetworkRequest request(QUrl(DEVICE_SETTINGS_POST_ENDPOINT));
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    if (m_deviceModelJsonDoc.isNull())
    {
        qDebug() << Q_FUNC_INFO << "Settings payload is NULL. Not uploading!";
        qDebug() << Q_FUNC_INFO << "postDeviceSettingsToUPM END";
        return;
    }

    // Do a HTTP POST of the device settings JSON object to CTAP
    // which will in turn update UPM.
    qDebug() << Q_FUNC_INFO << "Doing an HTTP POST to UPM...";
    m_settingsReply = m_manager->post(request, m_deviceModelJsonDoc.toJson(QJsonDocument::Compact));
    connect(m_settingsReply, SIGNAL(finished()), this,
                                      SLOT(onSettingsUploadFinished()));

    qDebug() << Q_FUNC_INFO << " END";
}

void IVPALoggingProxy::onSettingsUploadFinished()
{
    qDebug() << Q_FUNC_INFO
             << "Response after HTTP POST of settings to UPM";

    // get the response
    QByteArray response = m_settingsReply->readAll();

    switch (m_settingsReply->error())
    {
        case QNetworkReply::NoError:
            qDebug() << Q_FUNC_INFO << " QNetworkReply::NO ERROR ["
                     << response << "]" << endl;
            firstUploadSuccess = true;
            break;

        default:
        case QNetworkReply::TimeoutError :
        case QNetworkReply::HostNotFoundError :
            qCritical() << Q_FUNC_INFO << " NETWORK REPLY ERROR ["
                        << response << "]" << endl;
            break;
    }

    disconnect(m_settingsReply, SIGNAL(finished()), this,
                                    SLOT(onSettingsUploadFinished()));
    m_settingsReply->deleteLater(); // prevent memory leak
    m_settingsReply = NULL;
}

inline QString IVPALoggingProxy::prepareLogString(
                                     const QString &category,
                                     const QString &event,
                                     const qint32 &level,
                                     const QString &msg)
{
    // <dateTime>, <subsystem>, <component>, <msgType>,
    // #deviceId=, #deviceVersion=, #className=,
    // #category=, #event=, #screen=, #filter=,
    // #msg=

    QDateTime dateTime = QDateTime::currentDateTimeUtc();
    QString dateTimeStr = dateTime.toString(ISO_8601_DATE_TIME_STRING_FORMAT);
    QString msgType = (level == 1) ? "INFO" : "WARN";
    QString logData = msg;

    if (event == "ERROR") {
        trimLogData(logData);
    }

    // Post-Processing the data in the required format
    QString str = dateTimeStr + ", " +
                  // timestamp in UTC
                  "STB" + ", " +               // <subsystem>
                  "STB" + ", " +               // <component>
                  msgType + "," +              // <msgType>
                  // hash separated fields begin here
                  "deviceId=" + m_deviceId + "#" +
                  "deviceType=" + m_deviceType + "#" +
                  "deviceVersion=" + m_MRSReleaseNumber + "#" +
                  "category=" + category + "#" +
                  "event=" + event +
                  logData +                    // log data
                  "#msg=";
    if (!m_householdId.isEmpty())
    {
        str.append("#householdId=" + m_householdId);
    }

    if (!m_userProfileId.isEmpty())
    {
        str.append("#userProfileId=" + m_userProfileId);
    }

   /* Creating appLaunchID for the OTT app launch. This is randomly generated unique ID
      while launching application and used in LAUNCH & EXIT.
      The format is : <deviceId>-<appName>-<AppLaunch_TimeStamp>.
      First extracting appName value from logData(sample string: #appId=Netflix#appName=Netflix
      #appType=NATIVE#appVersion=BCM97271 B0 20.2_CDI31MAR_NRDP5.3.2_20210804
      #appLaunchPoint=hubHome#lang=eng#appLaunchStatus=SUCCESS) and then adding into
      deviceId and currentTimeStamp. */
    if (category == "APPS") {
        if (event == "APP_LAUNCHED")
        {
            QString temp = logData;
            qint32 idx  = temp.indexOf(APP_NAME_FIELD);
            temp.remove(0, idx + APP_NAME_FIELD_LEN);
            idx = temp.indexOf("#");
            temp.remove(idx, (temp.size() - idx));
            m_appLaunchID = m_deviceId + "-" + temp + "-" + dateTimeStr;
        }

        qDebug() << "event = "<< event << "m_appLaunchID = " << m_appLaunchID;
        str.append("#appLaunchID=" + m_appLaunchID);

        if (event == "APP_EXIT")
        {
            m_appLaunchID = "";
        }

    }

    if (event == "APP_LAUNCHED") {
        processAppLaunchedEvent(str);
    }

    return str;
}

/* Trimming the logData: Removing isFatal error info
 * from logData for "ERROR" event.
 */
void IVPALoggingProxy::trimLogData(QString &logData)
{
    qint32 idx = 0;
    qint32 fatalLen = FATAL_ERROR_LOG_LEN; /* "#isFatal=x" */

    /* isFatal field is not required for IVPA. */
    idx = logData.indexOf("#isFatal");
    if(idx != 0)
    {
        qDebug() << "indexOf #isFatal = " << idx;
        logData.remove(idx, fatalLen);
    }
}

void IVPALoggingProxy::cleanupResources()
{
     qDebug() << "cleanupResources: start";

    // Removes all the elements from the vector
    m_logEventList.clear();

    // Copy cache list(m_logEventCacheList) into the main vector(m_logEventList)
    m_logEventList.assign(m_logEventCacheList.begin(),
                          m_logEventCacheList.end());

    m_logEventCacheList.clear();

    disconnect(m_jsonReply, SIGNAL(finished()), this,
                            SLOT(onJSONUploadFinished()));

    // Clean up CER report reply object.
    if (m_jsonReply)
    {
        m_jsonReply->deleteLater();
        m_jsonReply = NULL;

        // clear the json object array.
        while (!m_jsonObjArray.isEmpty())
            m_jsonObjArray.removeLast();
        // clear the json document.
        m_doc = QJsonDocument(m_jsonObjArray);
    }

#ifdef TEST_ENABLED
    if (m_writeToFile == 0)
    {
        // once upload is success remove files
        QDir dir(LoggingServiceEnums::TMP_STORAGE_PATH);
        dir.setNameFilters(QStringList() << "*");
        dir.setFilter(QDir::Files);
        foreach(QString dirFile, dir.entryList())
        {
            dir.remove(dirFile);
        }
    }
#else
    // once upload is success remove files
    QDir dir(LoggingServiceEnums::TMP_STORAGE_PATH);
    dir.setNameFilters(QStringList() << "*");
    dir.setFilter(QDir::Files);
    foreach(QString dirFile, dir.entryList())
    {
        dir.remove(dirFile);
    }
#endif
    qDebug() << "cleanupResources: end";
}

QString IVPALoggingProxy::getServiceDeliveryType(QString keyValue)
{
    QString serviceDeliveryType;

    qDebug() << Q_FUNC_INFO << "keyValue: " << keyValue;

    if ((keyValue == "LIVE") || (keyValue == "SIGNAL_FAILURE") ||
                                (keyValue == "SIGNAL_REGAINED"))
    {
        serviceDeliveryType = m_depModeMap[m_depMode];
    }
    else if ((keyValue == "VOD") ||
             (keyValue == "CDVR") ||
             (keyValue == "TSTV-RESTART") ||
             (keyValue == "TSTV-CATCHUP"))
    {
        serviceDeliveryType = "ABR";
    }
    else if (keyValue == "RECORDING")
    {
        serviceDeliveryType = "DTH";
    }

    return serviceDeliveryType;
}

/*
 Used to convert the serviceId of triplet value into service key (SEK) using service DB call.
 Sample input:
 #appId=Netflix#appName=#appType=NATIVE#appVersion=BCM97271 B0 20.2_210812_rev3074#appLaunchPoint=guide#lang=#appLaunchStatus=SUCCESS#serviceId=4290672328704"
 Sample output:
 #appId=Netflix#appName=#appType=NATIVE#appVersion=BCM97271 B0 20.2_210812_rev3074#appLaunchPoint=guide#lang=#appLaunchStatus=SUCCESS#serviceId=999"
*/
void IVPALoggingProxy::processAppLaunchedEvent(QString &eventMsg)
{
    QString inEventMsg = eventMsg;
    qint32 idx  = 0;
    qint32 serviceIdBegin = 0;
    qint32 serviceIdEnd = 0;
    quint64 serviceId = 0;
    bool ok = false;
    QString servicekeyStr;

    qDebug() << "depMode:" <<m_depMode;

    if (m_depMode == "dth")
    {
        idx = inEventMsg.indexOf(SERVICE_ID_FIELD);
        if (idx != -1)
        {
            serviceIdBegin = idx;
            inEventMsg.remove(0, idx + SERVICE_ID_FIELD_LEN);
            idx = inEventMsg.indexOf("#");

            if(idx != -1)
            {
                inEventMsg.remove(idx, (inEventMsg.size() - idx));
                serviceIdEnd = idx;
            }
            else
            {
                serviceIdEnd = inEventMsg.size();
            }
            serviceId = inEventMsg.toULongLong(&ok);
            qDebug() << "Recieved serviceId : "<< serviceId;
        }

        if (ok == true && serviceId != 0)
        {
            LoggingService* serviceObj = qobject_cast<LoggingService*>(this->parent());
            QDBusPendingReply<QString> serviceKeyReply =
                            serviceObj->getLoggingInterface()->getServiceKeyUsingServiceId(serviceId);
            serviceKeyReply.waitForFinished();

            if (serviceKeyReply.isError())
            {
                qCritical() << Q_FUNC_INFO << "serviceKeyReply is in error!"
                            << "Method call failed!";
            }
            else if (serviceKeyReply.isFinished())
            {
                servicekeyStr = serviceKeyReply.value();
                qDebug() << Q_FUNC_INFO << "servicekeyStr [" << servicekeyStr << "]";
                eventMsg.replace(serviceIdBegin, (serviceIdEnd+SERVICE_ID_FIELD_LEN), servicekeyStr);
            }
        }
    }
}

QString IVPALoggingProxy::getManufacturer(QString deviceModel)
{
    QMap<QString, QString> deviceModelMap;
    QString manufacturer;

    /* Create a map of "deviceModel":"Manufacturer"
     * deviceModel has the format "<Manufacturer ID>-<Hardware ID>-<Model ID>".
     */
    deviceModelMap.insert("9E-DB-30", "UBV1");
    deviceModelMap.insert("9E-DB-40", "UBV1");
    deviceModelMap.insert("95-EE-60", "UBV2");
    deviceModelMap.insert("4D-ED-50", "ULTI");

    if (deviceModelMap.contains(deviceModel))
        manufacturer = deviceModelMap[deviceModel];
    else
        manufacturer = "Unknown Manufacturer";

    return manufacturer;
}

void IVPALoggingProxy::notifyDeviceInfo(const QString &payload)
{
    QJsonParseError jsonParseErr;
    jsonParseErr.error = QJsonParseError::NoError;
    do
    {
        if (payload.isEmpty())
        {
            qCritical() << Q_FUNC_INFO << "device info payload empty";
            break;
        }
        QJsonDocument jsonDocDeviceinfo = QJsonDocument::fromJson(payload.toUtf8(), &jsonParseErr);

        if ((QJsonParseError::NoError != jsonParseErr.error) ||
            (true == jsonDocDeviceinfo.isNull()) ||
            (false == jsonDocDeviceinfo.isObject()))
        {
            qCritical() << Q_FUNC_INFO << "json parse error device info payload";
            break;
        }

        /* Check if payload is of Json Object Format */
        QJsonObject jsonObjDeviceinfo = jsonDocDeviceinfo.object();
        if (jsonObjDeviceinfo.isEmpty())
        {
            qCritical() << Q_FUNC_INFO << "empty device info object";
            break;
        }

        if(jsonObjDeviceinfo.contains("userProfileId"))
        {
            qDebug() << Q_FUNC_INFO <<"current userProfileId: "<< m_userProfileId;
            m_userProfileId = jsonObjDeviceinfo["userProfileId"].toString();
            qDebug() << Q_FUNC_INFO << "updated userProfileId as " << m_userProfileId;
        }

        if(jsonObjDeviceinfo.contains("householdId"))
        {
            qDebug() << Q_FUNC_INFO <<"current householdId: "<< m_householdId;
            m_householdId = jsonObjDeviceinfo["householdId"].toString();
            qDebug() << Q_FUNC_INFO << "updated householdId as " << m_householdId;
        }
    }while(0);
}

#ifdef ENABLE_CRASH_REPORTING
void IVPALoggingProxy::processCrashInfo(void)
{
    qDebug() << Q_FUNC_INFO;
    QStringList crashInfoMsgList;
    QDateTime dateTime = QDateTime::currentDateTimeUtc();

    if (m_deviceId.isEmpty() || m_MRSReleaseNumber.isEmpty())
    {
        qDebug() << Q_FUNC_INFO << "deviceid or MRSReleaseNumber is empty!"
                 << "Crash info is NOT processed.";
        return;
    }

    QFile crashLogFile(PLATFORM_ANALYTICS_LOGGER_CRASH_REPORT_STORAGE_PATH);
    if (!crashLogFile.open(QIODevice::ReadOnly))
    {
        qDebug() << Q_FUNC_INFO << "File open failed! Crash info is NOT processed.";
        return;
    }

    if (crashLogFile.size() == 0)
    {
        qDebug() << Q_FUNC_INFO << "Empty file. Nothing to process.";
        crashLogFile.close();
        return;
    }

    while(!crashLogFile.atEnd())
    {
        crashInfo obj;
        memset(&obj, 0x0, sizeof(crashInfo));
        QDateTime timestamp;
        QString stackFrames = QString();

        qint64 bytes = crashLogFile.read((char*)&obj, sizeof(crashInfo));
        qDebug() << Q_FUNC_INFO << "bytes read:" << bytes;

        // stacktrace with frames delimited by |^| as mentioned in below e.g.
        if (strlen(obj.stackFrames) != 0)
        {
            stackFrames = QString::fromUtf8(obj.stackFrames);
            qDebug() << "stack trace:" << stackFrames;
            /*Remove all newline, comma, equal to characters from nodejs (dCTAP crash msg), so that
            JSONifyLogLine can report all this data as part of crashStackTrace key to IVPA. */
            stackFrames = stackFrames.simplified();
            stackFrames = stackFrames.remove(QRegularExpression(QString("=|,|\n")));

            qDebug() << "After removal stack trace:" << stackFrames;
        }

        timestamp.setMSecsSinceEpoch(obj.timeInSeconds * 1000);

        /* reading deviceContext info from crashInfo.deviceContext
           e.g. {"screen":"guide","deviceState":"NORMAL"} */
        QString crashContext;
        QString deviceState;
        QJsonDocument doc(QJsonDocument::fromJson(obj.deviceContext));
        if (!doc.isEmpty())
        {
            QJsonObject json = doc.object();
            foreach(const QString& key, json.keys())
            {
                QJsonValue value = json.value(key);
                if (key == "deviceState")
                {
                    deviceState = value.toString();
                }
                else
                {
                    /* Packing all crashContext info with ':' for key-value seperator and
                       ';' for seperating each fields. */
                    crashContext += (key + ":" + value.toString() + ";");
                }
            }
        }
        else
        {
            qDebug() << Q_FUNC_INFO << "error:: reading from crashInfo.deviceContext";
        }

        /*
        e.g.: category=DEBUG#event=CRASH#crashProcessId=10#crashSignal=4#crashTimestamp=2019-10-15T09:38:23.000Z#
        crashStackTrace=|^|/NDS/lib/libqt_glue.so(getBackTrace+0x38) [0x7f95870618]
        |^|/NDS/lib/libqt_glue.so(+    0x1184c) [0x7f9587084c]
        |^|linux-vdso.so.1(__kernel_rt_sigreturn+0) [0x7f982e8690]
        |^|/lib64/libpthread.so.0(pthread_cond_wait+0x13c) [0x7f95de9264]
        |^|/NDS/lib/libQt5Core.so.5(_ZN14QWaitCondition4waitEP6QMutexm+0x11c) [0x7f9659e2ac]
        #msg=
        */
        QString message = "#crashProcessId=" + QString::number(obj.pPid) + "#" +
                  "crashSignal=" + QString::number(obj.signal) + "#"+
                  "crashTimestamp=" + timestamp.toString(ISO_8601_DATE_TIME_STRING_FORMAT)+ "#" +
                  "crashDeviceState=" + deviceState + "#" +
                  "crashContext=" + crashContext + "#" +
                  "crashStackTrace=" + stackFrames;
        qDebug() << Q_FUNC_INFO << "message:" << message;

        // Post-Processing the data in the required format
        QString log = dateTime.toString(ISO_8601_DATE_TIME_STRING_FORMAT) + ", " +
                  // timestamp in UTC
                  "STB" + ", " +               // <subsystem>
                  "STB" + ", " +               // <component>
                  "FATAL" + "," +              // <msgType>
                  // hash separated fields begin here
                  "deviceId=" + m_deviceId + "#" +
                  "deviceType=" + m_deviceType + "#" +
                  "deviceVersion=" + m_MRSReleaseNumber + "#" +
                  "category=" + "DEBUG" + "#" +
                  "event=" + "CRASH" +
                  message +                        // log data
                  "#msg=";
        qDebug() << Q_FUNC_INFO << "log:" << log;
        // storing the received log.
        raiseEvent(log, LoggingServiceEnums::STORE);
    }

    crashLogFile.close();
    /* Clear the contents of the file, how it works:
     * When you open a file with "w" flag it creates an empty file for writing.
     * If a file with the same name already exists, its contents are erased and
     * the file is treated as an empty new file.
     */
    qDebug() << Q_FUNC_INFO << "Creating an empty file...";
    if (!crashLogFile.open(QIODevice::WriteOnly | QIODevice::Truncate))
    {
        qDebug() << Q_FUNC_INFO << "Empty file creation failed!";
        return;
    }
    else
    {
        crashLogFile.close();
    }
    // TODO: Need to handle this scenario - while deleting the content , it might
    //so happen, any other process might update the file.
}

/*
    @brief read logIndex from query which is signalled in processCrashInfoEx api
    and update the stucutre in file
*/
int IVPALoggingProxy::getCrashLogIndex(QString payload)
{
    int logIdx = -1;
    QString logIndexVal = "";
    bool ok = false;

    QUrlQuery query(payload);
    logIndexVal = query.queryItemValue("logIdx");
    qDebug() << "logIndexVal:" << logIndexVal;
    if (logIndexVal.isEmpty())
    {
        qDebug() << Q_FUNC_INFO << "logIndex not found in query params.";
    }
    else
    {
        logIdx = logIndexVal.toInt(&ok, 10);
        if (ok != true)
        {
            logIdx = -1;
        }
    }

    return logIdx;
}

void IVPALoggingProxy::eventLogged(const QString &payload)
{
    crashInfo obj = {};
    qint64 bytes = 0;
    qint64 currPos = 0;
    int logIdx = -1;

    qDebug() << Q_FUNC_INFO;
    QFile crashLogFile(PLATFORM_ANALYTICS_LOGGER_CRASH_REPORT_STORAGE_PATH);

    qDebug() << "payload:" << payload;

    if (payload.isEmpty() || !crashLogFile.open(QIODevice::ReadWrite))
    {
        qDebug() << "Event not notified or not able to open file for payload:" << payload;
        return;
    }

    if (crashLogFile.size() == 0)
    {
        qDebug() << Q_FUNC_INFO << "Empty file. Nothing to process.";
        goto Exit;
    }

    logIdx = getCrashLogIndex(payload);
    if (logIdx == -1)
    {
        qDebug() << Q_FUNC_INFO << "logIndex not found.";
        goto Exit;
    }

    if (!crashLogFile.seek(logIdx*sizeof(crashInfo)))
    {
        qDebug() << Q_FUNC_INFO << "Could not able to seek to pos:" << logIdx*sizeof(crashInfo);
        goto Exit;
    }

    bytes = crashLogFile.read((char*)&obj, sizeof(crashInfo));
    qDebug() << Q_FUNC_INFO << "bytes read:" << bytes;

    if (bytes != sizeof(crashInfo))
    {
        qDebug() << Q_FUNC_INFO << "complete structure not read: sizeof(crashInfo)" << sizeof(crashInfo);
        goto Exit;
    }

    obj.isReported = 1;
    bytes = 0;
    currPos = crashLogFile.pos();
    qDebug() << "currPos after reading: " << currPos;

    if (!crashLogFile.seek(currPos - sizeof(crashInfo)))
    {
        qDebug() << Q_FUNC_INFO << "not able to seek to position: currPos - sizeof(crashInfo): " << currPos - sizeof(crashInfo);
        goto Exit;
    }

    bytes = crashLogFile.write((char*)&obj, sizeof(crashInfo));
    qDebug() << "writtenBytes:" << bytes;

    if (bytes == 0)
    {
        qDebug() << Q_FUNC_INFO << "write to a crash file failed";
        goto Exit;
    }

    Exit:
        crashLogFile.close();
}

/*
    @brief processCrashInfoEx will be called on timer to read a crash info from a
    file a signal to qml over dbus
*/
void IVPALoggingProxy::processCrashInfoEx(void)
{
    qDebug() << Q_FUNC_INFO << "Connection state: " << m_loggingSvcState;

    if (LoggingServiceEnums::STATE_CONNECTED != m_loggingSvcState)
    {
        qDebug() << Q_FUNC_INFO << "No connectivty not processing";
        return;
    }

    QFile crashLogFile(PLATFORM_ANALYTICS_LOGGER_CRASH_REPORT_STORAGE_PATH);
    if (!crashLogFile.open(QIODevice::ReadWrite))
    {
        qDebug() << Q_FUNC_INFO << "File open failed! Crash info is NOT processed.";
        return;
    }

    if (crashLogFile.size() == 0)
    {
        qDebug() << Q_FUNC_INFO << "Empty file. Nothing to process.";
        crashLogFile.close();
        return;
    }

    while(!crashLogFile.atEnd())
    {
        crashInfo obj = {};
        QDateTime timestamp;
        QString queryPayload = "";

        qint64 bytes = crashLogFile.read((char*)&obj, sizeof(crashInfo));
        qDebug() << Q_FUNC_INFO << "bytes read:" << bytes;

        if (bytes == 0 || bytes != sizeof(crashInfo))
        {
            qDebug() << Q_FUNC_INFO << "read invalid bytes of data. breaking from loop";
            break;
        }

        if (obj.isReported == 1)
        {
            qDebug() << Q_FUNC_INFO << "event alredy reported moving to next event";
            continue;
        }

        if (strlen(obj.stackFrames) != 0)
        {
            qDebug() << Q_FUNC_INFO << "stack trace:" << QString::fromUtf8(obj.stackFrames);
        }

        timestamp.setMSecsSinceEpoch(obj.timeInSeconds * 1000);

        queryPayload.append("clientCode=CrashEvent");
        /* Add Device Type sample - UBV1, UBV2, ULTI */
        queryPayload.append("&DT=" + m_manufacturer);
        /* Add Device version sample - "23.4.4.17.CTAP.23.4.4.17" */
        queryPayload.append("&DV=" + m_MRSReleaseNumber);
        queryPayload.append("&TS=" + timestamp.toString("yyyy-MM-dd'T'hh:mm:ss.zzzZ"));
        queryPayload.append("&SG=" + QString::number(obj.signal));
        queryPayload.append("&PID=" + QString::number(obj.pPid));
        queryPayload.append("&TR=" + QString::fromUtf8(obj.stackFrames));

        // reading from crashInfo.deviceContext and adding to queryPayload params
        QJsonDocument doc(QJsonDocument::fromJson(obj.deviceContext));
        if (!doc.isEmpty())
        {
            QJsonObject json = doc.object();
            foreach(const QString& key, json.keys()) {
                QJsonValue value = json.value(key);
                qDebug() << Q_FUNC_INFO << "Key = " << key << ", Value = " << value.toString();
                queryPayload.append("&" + key + "=" + value.toString());
            }
        }
        else
        {
            qDebug() << Q_FUNC_INFO << "error:: reading from crashInfo.deviceContext";
        }

        // call dbus api to upload json to cloud.
        int logIndex = crashLogFile.pos()/sizeof(crashInfo);
        queryPayload.append("&logIdx=" + QString::number(logIndex - 1));
        qDebug() << Q_FUNC_INFO << "crashLogFile.pos(): " << crashLogFile.pos() << " sizeof(crashInfo): "
                 << sizeof(crashInfo) << " logIdx: " << QString::number(logIndex-1);

        // Sending the query payload created to LoggingService to be forwarded to QML.
        qDebug() << Q_FUNC_INFO << "forwarding queryPayload to LoggingService. queryPayload: " << queryPayload;

        LoggingService* serviceObj = qobject_cast<LoggingService*>(this->parent());
        serviceObj->sendCrashPayloadToQml(queryPayload);

    }
    crashLogFile.close();
}

/*
    @brief processCrashEvent will be called to process STB crash events,
    filtering VERIFIER, MW, NSCLIENT processes and reporting latest crash
*/
void IVPALoggingProxy::processCrashEvent(void)
{
    qDebug() << Q_FUNC_INFO << "Connection state: " << m_loggingSvcState;

    if (LoggingServiceEnums::STATE_CONNECTED != m_loggingSvcState)
    {
        qDebug() << Q_FUNC_INFO << "No connectivity, not processing";
        return;
    }

    QFile crashLogFile(PLATFORM_ANALYTICS_LOGGER_CRASH_REPORT_STORAGE_PATH);
    if (!crashLogFile.open(QIODevice::ReadOnly))
    {
        qDebug() << Q_FUNC_INFO << "File open failed! Crash info is NOT processed.";
        return;
    }

    if (crashLogFile.size() == 0)
    {
        qDebug() << Q_FUNC_INFO << "Empty file. Nothing to process.";
        crashLogFile.close();
        return;
    }

    QString latestProcessName = "";
    time_t latestCrashTimestamp = 0;

    while(!crashLogFile.atEnd())
    {
        crashInfo obj = {};

        qint64 bytes = crashLogFile.read((char*)&obj, sizeof(crashInfo));
        qDebug() << Q_FUNC_INFO << "bytes read:" << bytes;

        if (bytes == 0 || bytes != sizeof(crashInfo))
        {
            qDebug() << Q_FUNC_INFO << "read invalid bytes of data. breaking from loop";
            break;
        }

        // Filter for VERIFIER, MW, NSCLIENT processes
        if (obj.pPid == VERIFIER || obj.pPid == MW || obj.pPid == NSCLIENT)
        {
            // Check device state in deviceContext - skip if device state is STANDBY
            QString deviceState;
            QJsonDocument doc(QJsonDocument::fromJson(obj.deviceContext));
            if (!doc.isEmpty())
            {
                QJsonObject json = doc.object();
                foreach(const QString& key, json.keys()) {
                    QJsonValue value = json.value(key);
                    if (key == "deviceState")
                    {
                        deviceState = value.toString();
                        break;
                    }
                }
            }

            // Skip crash events, which occurred in STANDBY state
            if (deviceState == "STANDBY")
            {
                qDebug() << Q_FUNC_INFO << "Skipping crash event - device state is STANDBY";
                continue;
            }

            QString processName;
            switch(obj.pPid)
            {
                case VERIFIER:
                    processName = "VERIFIER";
                    break;
                case MW:
                    processName = "MW";
                    break;
                case NSCLIENT:
                    processName = "NSCLIENT";
                    break;
                default:
                    qDebug() << Q_FUNC_INFO << "Skipping crash event - process pPid is " << obj.pPid;
                    continue;
            }

            qDebug() << Q_FUNC_INFO << "Found STB process crash: " << processName << " at time: " << obj.timeInSeconds;

            /* loop through all the crash records and identify only one latest crash event to report conviva. */
            if (obj.timeInSeconds > latestCrashTimestamp)
            {
                latestCrashTimestamp = obj.timeInSeconds;
                latestProcessName = processName;
            }
        }
    }

    crashLogFile.close();

    // Report the latest crash event if found
    if (!latestProcessName.isEmpty())
    {
        qDebug() << Q_FUNC_INFO << "Reporting latest STB crash event for process: " << latestProcessName;
        LoggingService* serviceObj = qobject_cast<LoggingService*>(this->parent());
        serviceObj->sendCrashEvent();
    }
    else
    {
        qDebug() << Q_FUNC_INFO << "No STB process crashes found";
    }
}
#endif

