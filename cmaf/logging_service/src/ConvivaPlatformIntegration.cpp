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
*  Task/Module Name    :  Conviva
*  File Name           :  ConvivaPlatformIntegration.cpp
*  Author              :  Ruchi Gupta, Rajath Pai
*  Originated          :
*
*  Description         :  This class is responsible for interfacing with the
*                         Conviva C SDK and uploading the logs to Conviva.
*
******************************************************************************/

#include <QFile>
#include <QJsonObject>
#include <QMutex>
#include <QtNetwork/QNetworkAccessManager>
#include <QtNetwork/QNetworkReply>
#include <QTimerEvent>
#include <QReadWriteLock>
#include <QSslCertificate>
#include <QSslConfiguration>

#include "ConvivaPlatformIntegration.h"
#include "ConvivaLoggingProxy.h"
#include "ConvivaNetworkReplyHandler.h"

extern "C"
{
/* SafeC includes */
#include "safe_lib.h"
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
}

ConvivaPlatform* ConvivaPlatform::GetInstance()
{
   static ConvivaPlatform* m_pInstance;

   if (!m_pInstance)
       m_pInstance= new ConvivaPlatform();

   return m_pInstance;
}

ConvivaPlatform::ConvivaPlatform(void)
{
    qDebug() << Q_FUNC_INFO;

    m_isCCLInitialised = false;
    m_networkManager = NULL;

#ifdef TEST_ENABLED
    m_numBytesUploaded = 0;
    m_sessionDurationInMins = 0;
    m_byteUploadTimer = NULL;
    m_byteUploadTimer = new QTimer(this);

    m_byteUploadTimer->setSingleShot(false);
    connect(m_byteUploadTimer, SIGNAL(timeout()),
            this, SLOT(byteUploadTimerExpired()));
#endif
}

ConvivaPlatform::~ConvivaPlatform()
{
    qDebug() << Q_FUNC_INFO;
    if (m_networkManager)
    {
        m_networkManager = NULL;
    }

    // Clean up all session timers
    QMapIterator<QTimer*, ConvivaHeartBeatSessionTimerData*> iter(m_heartBeatSessionTimersMap);
    while (iter.hasNext())
    {
        iter.next();
        QTimer *timer = iter.key();
        ConvivaHeartBeatSessionTimerData *timerData = iter.value();
        
        if (timer)
        {
            timer->stop();
            timer->disconnect();
            delete timer;
        }
        if (timerData)
        {
            delete timerData;
        }
    }
    m_heartBeatSessionTimersMap.clear();

#ifdef TEST_ENABLED
    if (m_byteUploadTimer)
    {
        m_byteUploadTimer->stop();
        disconnect(m_byteUploadTimer, SIGNAL(timeout()),
                   this, SLOT(byteUploadTimerExpired()));
        delete m_byteUploadTimer;
        m_byteUploadTimer = NULL;
    }
#endif

    m_isCCLInitialised = false;
    ccl_cleanup();
}

/**
 * Initializes the ccl library.
 */
bool ConvivaPlatform::initialiseCCL(void)
{
    qDebug() << Q_FUNC_INFO;
    bool status = false;
    QMap<QString, QString> configMap;

    QFile pFile(LoggingServiceEnums::CONVIVA_CONFIG_FILE_PATH);
    if (pFile.open(QIODevice::ReadOnly))
    {
        QTextStream stream(&pFile);
        while(!stream.atEnd())
        {
            QString line = stream.readLine();
            qDebug() << Q_FUNC_INFO << "line::" << line;
            if (line.contains("///"))
                continue;
            QStringList parts = line.split("=");
            if (!parts[0].isEmpty() && !parts[1].isEmpty()) {
                qDebug() << Q_FUNC_INFO << "keyname:" << parts[0] << ","
                                        << "fieldname:" << parts[1];
                configMap.insert(parts[0], parts[1]);
            }
        }
    }
    else
    {
         qCritical() << Q_FUNC_INFO << "Error reading conviva.cfg file ";
    }
    pFile.flush();
    pFile.close();

    m_configStoragePath = configMap.value("CONVIVA_CONFIG_STORAGE_PATH");
    qDebug() << Q_FUNC_INFO << "m_configStoragePath:" << m_configStoragePath;

    ccl_settings_t *settings = (ccl_settings_t *) malloc(sizeof(ccl_settings_t));

    if (NULL == settings)
    {
        qDebug() << Q_FUNC_INFO << "ccl_settings_create failed: returned NULL pointer";
        return false;
    }

    ccl_settings_create(settings);

    //TODO make it configurable at run time.
    settings->log_level =
                (ccl_log_level_t)configMap.value("CONVIVA_DEBUG_MODE").toInt();
    snprintf(settings->gateway_url, sizeof(settings->gateway_url),"%s://%s.%s",
               configMap.value("CONVIVA_URL_SCHEMA").toUtf8().data(),
               configMap.value("CONVIVA_CUSTOMER_KEY").toUtf8().data(),
               configMap.value("CONVIVA_CUSTOMER_GATEWAY_URL").toUtf8().data());
    qDebug() << Q_FUNC_INFO << "settings->gateway_url" << settings->gateway_url;
    settings->enable_player_state_inference = false;

    if (CCL_ERROR == ccl_init(configMap.value("CONVIVA_CUSTOMER_KEY").toUtf8().data(),
                                               initialisePlatform(), settings))
    {
        qDebug() << Q_FUNC_INFO << "ccl_init failed";
        status = false;
    }
    else
    {
        m_isCCLInitialised = true;
        status = true;
    }

    ccl_settings_destroy(settings);
    free(settings);
    configMap.clear(); // removes all items from the map
    return status;
}

#ifdef TEST_ENABLED
void ConvivaPlatform::startByteUploadMonitor(void)
{
    qDebug() << Q_FUNC_INFO << "Start monitoring byte uploads to Conviva...";
    m_numBytesUploaded = 0;
    m_sessionDurationInMins = 0;
    m_byteUploadTimer->start(ONE_MINUTE_IN_MS);
}

void ConvivaPlatform::stopByteUploadMonitor(void)
{
    qDebug() << Q_FUNC_INFO << "Stop monitoring byte uploads to Conviva.";
    qDebug() << Q_FUNC_INFO << "Bytes uploaded till now: ["
       << m_numBytesUploaded << "]"
       << "Minutes elapsed in this playback session : [" << m_sessionDurationInMins << "]"
       << "Average number of bytes uploaded this session per sec: ["
       << m_numBytesUploaded/(((m_sessionDurationInMins == 0) ? 1 : m_sessionDurationInMins)*SIXTY_SECONDS) << "]";
    m_numBytesUploaded = 0;
    m_sessionDurationInMins = 0;
    m_byteUploadTimer->stop();
}
#endif

/**
 * Initializes the platform.
 */
const ccl_platform_t * ConvivaPlatform::initialisePlatform(void)
{
    qDebug() << Q_FUNC_INFO;
    static ccl_platform_t pif;

    pif.save_data = ConvivaPlatform::saveData;
    pif.load_data = ConvivaPlatform::loadData;
    pif.http_post_request =ConvivaPlatform::httpPostRequest;
    pif.console_log = ConvivaPlatform::consoleLog;
    pif.epoch_time_ms = ConvivaPlatform::epochTimeMs;
    pif.get_platform_metadata = ConvivaPlatform::getPlatformMetadata;
    pif.create_timer = ConvivaPlatform::createTimer;
    pif.destroy_timer = ConvivaPlatform::destroyTimer;
    pif.rand = ConvivaPlatform::generateRand;
    pif.mutex_init = ConvivaPlatform::mutexInit;
    pif.mutex_lock = ConvivaPlatform::mutexLock;
    pif.mutex_unlock = ConvivaPlatform::mutexUnlock;
    pif.mutex_destroy = ConvivaPlatform::mutexDestroy;
    pif.rwlock_init = ConvivaPlatform::rwLockInit;
    pif.rwlock_rdlock = ConvivaPlatform::rwLockRDLock;
    pif.rwlock_wrlock = ConvivaPlatform::rwLockWRLock;
    pif.rwlock_unlock = ConvivaPlatform::rwLockUnlock;
    pif.rwlock_destroy = ConvivaPlatform::rwLockDestroy;
    pif.mem_alloc = ConvivaPlatform::memAlloc;
    pif.mem_free = ConvivaPlatform::memFree;
    pif.generate_uuid = ConvivaPlatform::generateUuid;
    pif.get_encoded_data = ConvivaPlatform::getCompressedData;
    pif.http_get_request = ConvivaPlatform::httpGetRequest;
    pif.http_post_with_headers = ConvivaPlatform::httpPostRequestWithHeaders;
    return &pif;
}

/**
  * Returns the current epoch time in millisecond.
  */
uint64_t ConvivaPlatform::epochTimeMs(void)
{
    uint64_t timeInMsec = QDateTime::currentDateTimeUtc().toMSecsSinceEpoch();
    return timeInMsec;
}

/**
 * Prints a log message.
 */
void ConvivaPlatform::consoleLog(const char *message)
{
    if (message) {
       qDebug() << "[Conviva]" << message;
    }
}

/**
 * Sets the platform data.
 */
void ConvivaPlatform::getPlatformMetadata(ccl_platform_metadata_t *metadata)
{
    qDebug() << Q_FUNC_INFO;

    ConvivaPlatform *platformInstance = ConvivaPlatform::GetInstance();
    QJsonObject deviceInfoObj = platformInstance->m_deviceInfo;
    char metadataStr[CCL_MAX_PLATFORM_METADATA_LENGTH];
    errno_t safec_status = EOK;

    if (NULL == metadata)
    {
        qDebug() << Q_FUNC_INFO << "getPlatformMetadata::metadata is NULL";
        return;
    }

    foreach(const QString& key, deviceInfoObj.keys())
    {
        QString val = deviceInfoObj.value(key).toString();
        qDebug() << Q_FUNC_INFO << "Key = " << key << ", Value = " << val;

        memset(metadataStr, 0x0, CCL_MAX_PLATFORM_METADATA_LENGTH);
        memcpy(metadataStr, val.toStdString().c_str(), val.size());

        if (key.contains("manufacturer")){
            safec_status = strncpy_s(metadata->device_manufacturer,CCL_MAX_PLATFORM_METADATA_LENGTH, metadataStr, strnlen_s(metadataStr, CCL_MAX_PLATFORM_METADATA_LENGTH-1));
            if(safec_status != EOK){
                qCritical()<<Q_FUNC_INFO<<"The copying of metadata->device_manufacturer  was unsuccessful ,error :"<<safec_status;
            }
        }
        else if (key.contains("model")){
            safec_status = strncpy_s(metadata->device_model,CCL_MAX_PLATFORM_METADATA_LENGTH, metadataStr, strnlen_s(metadataStr, CCL_MAX_PLATFORM_METADATA_LENGTH-1));
            if(safec_status != EOK){
                qCritical()<<Q_FUNC_INFO<<"The copying of metadata->device_model  was unsuccessful ,error :"<<safec_status;
            }
        }
        else if (key.contains("operatingSystemName")){
            safec_status = strncpy_s(metadata->operating_system_name,CCL_MAX_PLATFORM_METADATA_LENGTH, metadataStr, strnlen_s(metadataStr, CCL_MAX_PLATFORM_METADATA_LENGTH-1));
            if(safec_status != EOK){
                qCritical()<<Q_FUNC_INFO<<"The copying of metadata->operating_system_name  was unsuccessful ,error :"<<safec_status;
            }
        }
        else if (key.contains("operatingSystemVersion")){
            safec_status = strncpy_s(metadata->operating_system_version,CCL_MAX_PLATFORM_METADATA_LENGTH, metadataStr, strnlen_s(metadataStr, CCL_MAX_PLATFORM_METADATA_LENGTH-1));
            if(safec_status != EOK){
                qCritical()<<Q_FUNC_INFO<<"The copying of metadata->operating_system_version  was unsuccessful ,error :"<<safec_status;
            }
        }
        else if (key.contains("applicationVersion"))
            platformInstance->m_ivpAppVersion = val;
    }

    metadata->device_type = CCL_DEVICE_TYPE_SETTOP;
    /* DPI system needs device_category to support app crashevent reporting */
    metadata->device_category = CCL_DEVICE_CATEGORY_LNX;
    // TODO: make device brand as configurable.
    safec_status = strncpy_s(metadata->device_brand,CCL_MAX_PLATFORM_METADATA_LENGTH, platformInstance->getDeviceBrand().toStdString().c_str(),
                    strnlen_s(platformInstance->getDeviceBrand().toStdString().c_str(), CCL_MAX_PLATFORM_METADATA_LENGTH-1));
    if(safec_status != EOK){
        qCritical()<<Q_FUNC_INFO<<"The copying of metadata->device_brand  was unsuccessful ,error :"<<safec_status;
    }
    safec_status = strncpy_s(metadata->device_version, CCL_MAX_PLATFORM_METADATA_LENGTH, platformInstance->getAppVersion().toStdString().c_str(),
     strnlen_s(platformInstance->getAppVersion().toStdString().c_str(), CCL_MAX_PLATFORM_METADATA_LENGTH-1));
    if(safec_status != EOK){
        qCritical()<<Q_FUNC_INFO<<"The copying of metadata->device_version  was unsuccessful ,error :"<<safec_status;
    }
    safec_status = strncpy_s(metadata->framework_name, CCL_MAX_PLATFORM_METADATA_LENGTH, FRAMEWORK_NAME, strnlen_s( FRAMEWORK_NAME, CCL_MAX_PLATFORM_METADATA_LENGTH-1));
    if(safec_status != EOK){
        qCritical()<<Q_FUNC_INFO<<"The copying of metadata->framework_name  was unsuccessful ,error :"<<safec_status;
    }
    safec_status = strncpy_s(metadata->framework_version, CCL_MAX_PLATFORM_METADATA_LENGTH, FRAMEWORK_VERSION, strnlen_s( FRAMEWORK_VERSION, CCL_MAX_PLATFORM_METADATA_LENGTH-1));
    if(safec_status != EOK){
        qCritical()<<Q_FUNC_INFO<<"The copying of metadata->framework_version  was unsuccessful ,error :"<<safec_status;
    }
}

/**
 * Creates a new thread to load data from the local storage.
 */
void ConvivaPlatform::loadData(ccl_load_callback func)
{
    qDebug() << Q_FUNC_INFO << ConvivaPlatform::GetInstance()->m_configStoragePath;

    if(func == NULL)
        return;

    QFile configFile(ConvivaPlatform::GetInstance()->m_configStoragePath);
    if (!configFile.open(QIODevice::ReadOnly)) {
        QString err = "Error: can't read " +
                        ConvivaPlatform::GetInstance()->m_configStoragePath;
        func(CCL_ERROR, err.toUtf8().data(), err.length());
    }
    else
    {
        QString clientId = configFile.readAll();
        if(!clientId.isEmpty())
            func(CCL_SUCCESS, clientId.toUtf8().data(), clientId.length());
        else {
            QString err = "Local data not available";
            func(CCL_ERROR, err.toUtf8().data(), err.length());
        }
        configFile.close();
    }
}

/**
 * Save data to the local storage.
 */
void ConvivaPlatform::saveData(const char *data, unsigned int length, ccl_save_callback func)
{
    qDebug() << Q_FUNC_INFO;
    QString error;

    if(func == NULL)
        return;

    if (length > CONVIVA_BUFSIZE) {
        error = "saveData: data length is too large to save";
        func(CCL_ERROR, error.toUtf8().data(), error.length());
        return;
    }

    if (!data || !length) {
        error = "saveData: null data or zero data length";
        func(CCL_ERROR, error.toUtf8().data(), error.length());
        return;
    }

    // Create a new file
    QFile file(ConvivaPlatform::GetInstance()->m_configStoragePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text))
    {
        error = "file not writable";
        func(CCL_ERROR, error.toUtf8().data(), error.length());
    }
    else
    {
        QString str = QString::fromUtf8(data);
        QTextStream out(&file);
        if(!str.isEmpty())
        {
           out << str;
        }
        file.close();
        func(CCL_SUCCESS, NULL, 0);
    }
}

/**
 * Creates a new thread to send a http request.
 */
void ConvivaPlatform::httpPostRequest(const char *url, const char *contentType,
                              const char *request, unsigned int requestLength,
                              unsigned int timeout,
                              ccl_http_callback func, void *httpData)
{
    qDebug() << Q_FUNC_INFO << "url:" << url;
    qDebug() << Q_FUNC_INFO <<" content_type:" << contentType;
    qDebug() << Q_FUNC_INFO << "request_length:" << requestLength;
    qDebug() << Q_FUNC_INFO << "timeout:"<< timeout;

    ConvivaPlatform *instance = ConvivaPlatform::GetInstance();
    QNetworkReply *reply;

    if (!url || !contentType || !request || !requestLength) {
        const char *error = "httpPostRequest: invalid argument";
        func(CCL_ERROR, httpData, error, (unsigned int) strlen(error));
        return;
    }

    QNetworkRequest postRequest(QUrl(QString::fromUtf8(url)));
    postRequest.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    qDebug() << Q_FUNC_INFO << QDateTime::currentDateTime();
    /* This is a common platform integration method and so far it used PUT method to send video event data to VSI system.
       The DPI system fails when PUT method is used as it supporting only POST
       Check if URL contains "/ctp" then use POST, otherwise use PUT */
    QString urlString = QString::fromUtf8(url);
    if (urlString.contains("/ctp"))
    {
        reply = instance->m_networkManager->post(postRequest,
                                            QByteArray(request, requestLength));
    }
    else
    {
        reply = instance->m_networkManager->put(postRequest,
                                            QByteArray(request, requestLength));
    }

    if (reply && !instance->m_ignoreSslErrors.isEmpty()) {
        reply->ignoreSslErrors(instance->m_ignoreSslErrors);
    }
    reply->setProperty("data", QVariant::fromValue(httpData));
    /* Handle reply timeout and response:
     * If we dont get the response in the given time, cancel the request.
     */
    ConvivaNetworkReplyHandler::set(reply, timeout, func);
#ifdef TEST_ENABLED
    instance->m_numBytesUploaded += requestLength;
#endif
    return;
}

/**
* Creates a new timer, starts it after the initial time from the
* current time, and periodically runs it every specified interval.
* Allocates unique ConvivaHeartBeatSessionTimerData per session.
* Stores callback, session, and interval
* Returns unique pointer for each session
* Supports unlimited concurrent video + ad sessions
*/
void * ConvivaPlatform::createTimer(ccl_timer_callback func, void *arg,
                           unsigned int init, unsigned int interval)
{
    /* Multi-session support: Each video/ad session needs its own independent
     * heartbeat timer. A QMap stores per-session timer data so concurrent
     * sessions (e.g., video + ad) each receive heartbeats independently. */
    ConvivaPlatform *instance = ConvivaPlatform::GetInstance();
    ConvivaHeartBeatSessionTimerData *timerData = new ConvivaHeartBeatSessionTimerData();

    qDebug() << Q_FUNC_INFO << " initial time to wait for the actual timer to start:"<<init;
    qDebug() << Q_FUNC_INFO << ": actual interval:"<<interval;
    qDebug() << Q_FUNC_INFO << ": session:"<<arg;

    if (!timerData) {
        qCritical() << Q_FUNC_INFO << "Failed to allocate ConvivaHeartBeatSessionTimerData";
        return NULL;
    }

    timerData->session = (ccl_session_t *) arg;   // Store session pointer
    timerData->callback = func;                    // Store callback function
    timerData->interval = interval;                // Store interval
    timerData->timer = new QTimer(instance);       // Create unique Qt timer

    // Store in map for multi-session support
    instance->m_heartBeatSessionTimersMap.insert(timerData->timer, timerData);

    timerData->timer->setSingleShot(true);

    // Pass timerData to callback (CRITICAL: ensures each timer knows its session)
    QObject::connect(timerData->timer, &QTimer::timeout, instance, [instance, timerData]() {
        instance->initTimeOutSlot(timerData);
    });

    timerData->timer->start(init);

    qDebug() << Q_FUNC_INFO << "Created timer for session:" << timerData->session 
             << "Total active timers:" << instance->m_heartBeatSessionTimersMap.size();
    return (void *)timerData->timer;  // Return unique timer pointer
}

/**
 * Destroys a specific timer without affecting other concurrent sessions.
 */
void ConvivaPlatform::destroyTimer(void *ptimer)
{
    ConvivaPlatform *instance = ConvivaPlatform::GetInstance();
    QTimer *timer = (QTimer*)ptimer;
    ConvivaHeartBeatSessionTimerData *timerData = NULL;

    qDebug() <<Q_FUNC_INFO <<QDateTime::currentDateTime();

    if (!ptimer)
    {
        qDebug() << Q_FUNC_INFO <<" ptimer is NULL";
        return;
    }

    // Find and remove only this specific timer from map
    if (instance->m_heartBeatSessionTimersMap.contains(timer))
    {
        timerData = instance->m_heartBeatSessionTimersMap.value(timer);
        qDebug() << Q_FUNC_INFO << "Destroying timer for session:" << timerData->session;
        
        timer->stop();
        timer->disconnect();
        instance->m_heartBeatSessionTimersMap.remove(timer);

        delete timerData;  // Free the structure
        delete timer;

        qDebug() << Q_FUNC_INFO << "Timer destroyed, remaining active timers:" << instance->m_heartBeatSessionTimersMap.size();
    }
    else
    {
        qDebug() << Q_FUNC_INFO << "Timer not found in session timer map";
    }
}

/**
 * Generates a random integer.  The random seed must be initialized.
 */
int ConvivaPlatform::generateRand(void)
{
    qDebug() << Q_FUNC_INFO;
    QDateTime cd = QDateTime::currentDateTime();
    qsrand(cd.toTime_t());
    return qrand();
}

void * ConvivaPlatform::mutexInit(void)
{
    QMutex *mutex = new QMutex();
    return (void *) mutex;
}

void ConvivaPlatform::mutexLock(void * lock)
{
    if (lock)
        ((QMutex*)lock)->lock();
}

void ConvivaPlatform::mutexUnlock(void *lock)
{
    if (lock)
        ((QMutex*)lock)->unlock();
}

void ConvivaPlatform::mutexDestroy(void *lock)
{
    if(lock)
    {
        delete (QMutex*)lock;
        lock = NULL;
    }
}

void * ConvivaPlatform::rwLockInit(void)
{
    qDebug() << Q_FUNC_INFO;
    QReadWriteLock *rwlock = new QReadWriteLock();
    return (void*)rwlock;
}

void ConvivaPlatform::rwLockRDLock(void *rwlock)
{
    if (rwlock)
        ((QReadWriteLock*)rwlock)->lockForRead();
}

void ConvivaPlatform::rwLockWRLock(void *rwlock)
{
    if (rwlock)
        ((QReadWriteLock*)rwlock)->lockForWrite();
}

void ConvivaPlatform::rwLockUnlock(void *rwlock)
{
    if (rwlock)
        ((QReadWriteLock*)rwlock)->unlock();
}

void ConvivaPlatform::rwLockDestroy(void *rwlock)
{
    if (rwlock)
    {
        delete (QReadWriteLock*)rwlock;
        rwlock = NULL;
    }
}

void * ConvivaPlatform::memAlloc(size_t size)
{
    if(size > 0)
    {
        return malloc(size);
    }

    return NULL;
}

void ConvivaPlatform::memFree(void *memory)
{
    if(NULL != memory)
    {
        free(memory);
    }
}

void ConvivaPlatform::heartBeatTimeOutSlot(ConvivaHeartBeatSessionTimerData *timerData)
{
    qDebug() << Q_FUNC_INFO <<QDateTime::currentDateTime();
    if (timerData && timerData->callback)
    {
        qDebug() << Q_FUNC_INFO << "Calling heartbeat for session:" << timerData->session;
        // For appTracker events, session will not be there, so session check not required.
        timerData->callback(timerData->session);
    }
    else
    {
        qDebug() << Q_FUNC_INFO << "Invalid timerData";
    }
}

void ConvivaPlatform::initTimeOutSlot(ConvivaHeartBeatSessionTimerData *timerData)
{
    qDebug() << Q_FUNC_INFO << QDateTime::currentDateTime();

    if (!timerData || !timerData->timer)
    {
        qDebug() << Q_FUNC_INFO << "Invalid timerData or timer";
        return;
    }

    ConvivaPlatform *instance = ConvivaPlatform::GetInstance();

    if(timerData->timer->isSingleShot())
    {
         timerData->timer->setSingleShot(false);
    }

    timerData->timer->disconnect();
    
    // Pass timerData to heartbeat callback (ensures correct session)
    QObject::connect(timerData->timer, &QTimer::timeout, instance, [instance, timerData]() {
        instance->heartBeatTimeOutSlot(timerData);
    });

    qDebug() << Q_FUNC_INFO << "Starting heartbeat timer with interval:" << timerData->interval
             << "for session:" << timerData->session;
    timerData->timer->start(timerData->interval);
}

#ifdef TEST_ENABLED
void ConvivaPlatform::byteUploadTimerExpired(void)
{
    qDebug() << Q_FUNC_INFO << "Bytes uploaded till now: ["
             << ConvivaPlatform::GetInstance()->m_numBytesUploaded << "]";
    ConvivaPlatform::GetInstance()->m_sessionDurationInMins += 1;
}
#endif

char*  ConvivaPlatform::generateUuid(void)
{
    ConvivaPlatform *platformInstance = ConvivaPlatform::GetInstance();
    QJsonObject deviceInfoObj = platformInstance->m_deviceInfo;
    char *pcUuid = NULL;

    if (deviceInfoObj.contains("deviceId") && deviceInfoObj["deviceId"].isString())
    {
        QString deviceId = deviceInfoObj["deviceId"].toString();
        if (!deviceId.isEmpty())
        {
            QByteArray deviceIdBytes = deviceId.toUtf8();
            // The caller (Conviva SDK) is responsible for freeing this memory.
            pcUuid = static_cast<char*>(ConvivaPlatform::memAlloc(deviceIdBytes.size() + 1));
            if (pcUuid)
            {
                errno_t safec_status = strncpy_s(pcUuid, deviceIdBytes.size() + 1, deviceIdBytes.constData(), deviceIdBytes.size());
                if (safec_status != EOK)
                {
                    qCritical() << Q_FUNC_INFO << "The copying of deviceId to pcUuid was unsuccessful, error:" << safec_status;
                    // Free the allocated memory on failure and return NULL
                    ConvivaPlatform::memFree(pcUuid);
                    pcUuid = NULL;
                }
            }
        }
    }

    qDebug() << Q_FUNC_INFO << ": using deviceId as UUID:" << (pcUuid ? pcUuid : "NULL");

    return pcUuid;
}

char* ConvivaPlatform::getCompressedData(const char *input, int len, ccl_compression_type_t type, int *output_len)
{
    Q_UNUSED(type);

    if (!input || !output_len || len <= 0)
    {
        if (output_len)
        {
            *output_len = 0;
        }
        return NULL;
    }

    // Allocate memory and copy the data without compression.
    char *output_data = static_cast<char*>(ConvivaPlatform::memAlloc(len));
    if (!output_data)
    {
        qCritical() << Q_FUNC_INFO << "output_data is NULL.";
        *output_len = 0;
        return NULL;
    }

    errno_t safec_status = memcpy_s(output_data, len, input, len);
    if (safec_status != EOK)
    {
        qCritical() << Q_FUNC_INFO << "The copying of input to output_data was unsuccessful, error:" << safec_status;
        ConvivaPlatform::memFree(output_data);
        *output_len = 0;
        return NULL;
    }

    *output_len = len;

    qDebug() << Q_FUNC_INFO << "output_data:" << output_data;
    return output_data;
}

void ConvivaPlatform::httpGetRequest(const char *url, ccl_http_get_callback func)
{
    qDebug() << Q_FUNC_INFO << "url:" << url;

    if (!url || !func)
    {
        qWarning() << Q_FUNC_INFO << "Invalid arguments: url or callback is NULL.";
        if (func)
        {
            const char *error = "httpGetRequest: invalid arguments";
            qWarning() << Q_FUNC_INFO << "Invalid arguments: url is NULL.";
            func(CCL_ERROR, error, strnlen_s(error,CCL_MAX_PLATFORM_METADATA_LENGTH-1));
        }
        return;
    }

    ConvivaPlatform *instance = ConvivaPlatform::GetInstance();
    QNetworkRequest getRequest(QUrl(QString::fromUtf8(url)));

    QNetworkReply *reply = instance->m_networkManager->get(getRequest);
    if (reply && !instance->m_ignoreSslErrors.isEmpty())
    {
        reply->ignoreSslErrors(instance->m_ignoreSslErrors);
    }

    // Store the callback function pointer in a QVariant property of the reply
    reply->setProperty("ccl_get_callback", QVariant::fromValue(reinterpret_cast<void*>(func)));

    connect(reply, &QNetworkReply::finished, instance, &ConvivaPlatform::onHttpGetFinished);
}

void ConvivaPlatform::onHttpGetFinished()
{
    QNetworkReply *reply = qobject_cast<QNetworkReply*>(sender());
    if (!reply)
    {
        qCritical() << Q_FUNC_INFO << "Invalid arguments reply is NULL.";
        return;
    }

    ccl_http_get_callback func = reinterpret_cast<ccl_http_get_callback>(reply->property("ccl_get_callback").value<void*>());
    if (!func)
    {
        qCritical() << Q_FUNC_INFO << "func  is NULL.";
        return;
    }

    if (reply->error() == QNetworkReply::NoError)
    {
        QByteArray responseData = reply->readAll();
        qDebug() << Q_FUNC_INFO << "onHttpGetFinished is success.";
        func(CCL_SUCCESS, responseData.constData(), responseData.length());
    }
    else
    {
        qDebug() << Q_FUNC_INFO << "onHttpGetFinished error.";
        QString errorString = QString("http status code=%1, error message=\"%2\"")
                                  .arg(reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt())
                                  .arg(reply->errorString());
        QByteArray errorData = errorString.toUtf8();
        func(CCL_ERROR, errorData.constData(), errorData.length());
    }

    reply->deleteLater();
}

void ConvivaPlatform::httpPostRequestWithHeaders(ccl_http_request_t *req)
{
    if (req == NULL) {
        qDebug() << Q_FUNC_INFO << "Request is NULL.";
        return;
    }

    qDebug() << Q_FUNC_INFO << "url:" << req->url;
    qDebug() << Q_FUNC_INFO << "content_type:" << req->content_type;
    qDebug() << Q_FUNC_INFO << "data_len:" << req->data_len;
    qDebug() << Q_FUNC_INFO << "timeout_secs:" << req->timeout_secs;

    ConvivaPlatform *instance = ConvivaPlatform::GetInstance();
    QNetworkReply *reply = NULL;

    if (!req->url || !req->content_type || !req->data || req->data_len == 0)
    {
        qCritical() << Q_FUNC_INFO << "Invalid arguments in req.";
        const char *error = "httpPostWithHeaders: invalid arguments";
        req->cbk_func(CCL_ERROR, req->data, error, strnlen_s(error,CCL_MAX_PLATFORM_METADATA_LENGTH-1));
        return;
    }

    QNetworkRequest postRequest(QUrl(QString::fromUtf8(req->url)));
    postRequest.setHeader(QNetworkRequest::ContentTypeHeader, QString::fromUtf8(req->content_type));

    // Add custom headers
    if (req->header_count > 0 && req->header_keys && req->header_values)
    {
        for (int i = 0; i < req->header_count; ++i) {
            if (req->header_keys[i] && req->header_values[i]) {
                postRequest.setRawHeader(QByteArray(req->header_keys[i]), QByteArray(req->header_values[i]));
                qDebug() << Q_FUNC_INFO << "Header:" << req->header_keys[i] << ":" << req->header_values[i];
            }
        }
    }
    reply = instance->m_networkManager->put(postRequest, QByteArray(static_cast<const char*>(req->data), req->data_len));
    if (reply && !instance->m_ignoreSslErrors.isEmpty())
    {
        reply->ignoreSslErrors(instance->m_ignoreSslErrors);
    }
    reply->setProperty("data", QVariant::fromValue(req->data));

    ConvivaNetworkReplyHandler::set(reply, req->timeout_secs * 1000, req->cbk_func);
}
