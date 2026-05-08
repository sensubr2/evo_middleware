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
*  File Name           :  ConvivaPlatformIntegration.h (Test-specific version)
*  Author              :  Ruchi Gupta, Rajath Pai
*  Originated          :
*
*  Description         :  This class is responsible for interfacing with the
*                         Conviva C SDK and uploading the logs to Conviva.
*
*                         NOTE: This is a test-specific version of the header
*                         that extends the production interface with test-only
*                         methods. It should be used only in L1 test builds.
*
******************************************************************************/

#ifndef CONVIVAPLATFORMINTEGRATION_H_
#define CONVIVAPLATFORMINTEGRATION_H_

#include <QJsonObject>
#include <QMap>
#include <QObject>
#include <QNetworkReply>
#include <QTimer>

#include "LoggingServiceDefines.h"

extern "C" {
#include "ccl.h"
}

#define SIXTY_SECONDS 60
#define ONE_MINUTE_IN_MS SIXTY_SECONDS*1000

// Conviva Metadata.
// TODO: 'CloudFront' should not be hardcoded.
#define CDN_NAME "CloudFront"
#define FRAMEWORK_NAME "UMP"
#define FRAMEWORK_VERSION "1.0"
#define PLAYER_NAME "Synamedia Player"
#define PLAYER_VENDOR_NAME "Synamedia"
#define PLAYER_VERSION "1.0"
// TODO: 'Astro-HybridSTB' should not be hardcoded. This must be parsed from brandId eventually.
#define PRODUCT_ID "Astro-HybridSTB"
#define RESOURCE_NAME "OTHER"
#define STREAM_PROTOCOL "DASH"
// category, carrier, community, pubDate, subGenre & rating values are set to 'N/A'
#define NOT_AVAILABLE "N/A"

#define APP_NAME "Synamedia App"

#ifndef APP_BUILD_ID
#define APP_BUILD_ID "1.0"
#endif /* APP_BUILD_ID */

typedef struct _ConvivaHeartBeatSessionTimerData {
    QTimer *timer;                  // Qt timer object
    ccl_session_t *session;         // Session this timer belongs to
    ccl_timer_callback callback;    // Heartbeat callback function
    unsigned int interval;          // Heartbeat interval
} ConvivaHeartBeatSessionTimerData;

class ConvivaPlatform : public QObject{

    Q_OBJECT

public:
    static ConvivaPlatform* GetInstance();

    void setNetworkAccessManager(QNetworkAccessManager* nwManagerInstance)
    {
        m_networkManager = nwManagerInstance;
    }

    void setIgnoredSslErrorList(QList<QSslError> ignoreSslErrors)
    {
        m_ignoreSslErrors = ignoreSslErrors;
    }

    QString getAppVersion(void)
    {
        return m_ivpAppVersion;
    }

    // TODO: Device brand must be read from a config file.
    void setDeviceBrand(QString deviceBrand)
    {
        m_deviceBrand = deviceBrand;
    }

    QString getDeviceBrand(void)
    {
        return m_deviceBrand;
    }

    bool initialiseCCL(void);

    void updateDeviceInfo(QJsonObject deviceModelJsonObj)
    {
        m_deviceInfo = deviceModelJsonObj;
        // Now that metadata is available, initialise CCL;
        qDebug() << "Initialising CCL...";
        initialiseCCL();
    }

    bool isCCLInitialised(void)
    {
        return m_isCCLInitialised;
    }

#ifdef TEST_ENABLED
    void startByteUploadMonitor(void);
    void stopByteUploadMonitor(void);
#endif

    /* Test-only public wrappers for private timer methods */
    /* Inline implementations in this test header for self-contained testing */
    
    /**
     * @brief Test wrapper for private createTimer method
     * @param func Timer callback function
     * @param arg Session argument passed to callback
     * @param init Initial delay in milliseconds
     * @param interval Repeat interval in milliseconds
     * @return Timer handle (QTimer pointer) or NULL on failure
     */
    static void* testCreateTimer(ccl_timer_callback func, void* arg,
                                  unsigned int init, unsigned int interval)
    {
        return createTimer(func, arg, init, interval);
    }

    /**
     * @brief Test wrapper for private destroyTimer method
     * @param ptimer Timer handle to destroy
     */
    static void testDestroyTimer(void* ptimer)
    {
        destroyTimer(ptimer);
    }
    
    /**
     * @brief Test helper to get the current size of the timer map
     * @return Number of active timers in the map
     */
    int testGetTimerMapSize()
    {
        return m_heartBeatSessionTimersMap.size();
    }
    
    /**
     * @brief Test helper to check if a specific timer exists in the map
     * @param ptimer Timer handle to check
     * @return true if timer exists in map, false otherwise
     */
    bool testTimerExistsInMap(void* ptimer)
    {
        QTimer* timer = static_cast<QTimer*>(ptimer);
        return m_heartBeatSessionTimersMap.contains(timer);
    }

    /**
     * @brief Test helper to set the app version string for testing
     * @param version The version string to set
     */
    void testSetAppVersion(const QString& version)
    {
        m_ivpAppVersion = version;
    }

public slots:
    /**
    *This signal is emitted when the heart beat timer expires and will be used
    *to send a heartbeat to the server.
    *@param timerData Per-session timer data containing the session, callback,
    *       and interval for multi-session heartbeat support (video + ad sessions)
    */
    void heartBeatTimeOutSlot(ConvivaHeartBeatSessionTimerData *timerData);
    /**
    *This signal is emitted when the inital timer expires.and will be used
    *to start the actual heart beat timer.
    *@param timerData Per-session timer data containing the session, callback,
    *       and interval for multi-session heartbeat support (video + ad sessions)
    */
    void initTimeOutSlot(ConvivaHeartBeatSessionTimerData *timerData);

#ifdef TEST_ENABLED
    /**
    * This slot is triggered when the timer which monitors byte upload expires.
    */
    void byteUploadTimerExpired(void);
#endif

private:
     ConvivaPlatform();
     ~ConvivaPlatform();
    const ccl_platform_t * initialisePlatform(void);
    /**
      * Returns the current epoch time in millisecond.
      */
    static uint64_t epochTimeMs(void);
    /**
     * Prints a log message.
     */
    static void consoleLog(const char *message);
    /**
     * Sets the platform data.
     */
    static void getPlatformMetadata(ccl_platform_metadata_t *metadata);
    /**
     * Retrieve data from persistent storage.
     */
    static void loadData(ccl_load_callback func);
    /**
     * Save data on persistent storage.
     */
    static void saveData(const char *data, unsigned int length,
                             ccl_save_callback func);
    /**
     * Send a request over the HTTP post method.
     */
    static void httpPostRequest(const char *url, const char *contentType,
                               const char *request, unsigned int requestLength,
                               unsigned int timeout,
                               ccl_http_callback func, void *httpData);
    /**
     * Creates a new timer, starts it after the initial time from the
     * current time, and periodically runs it every specified interval.
     */
    static void * createTimer(ccl_timer_callback func, void *arg,
                               unsigned int init, unsigned int interval);
    /**
     * Destroys the timer.
     */
    static void destroyTimer(void *ptimer);
    /**
     * Generates a random integer.  The random seed must be initialized.
     */
    static int generateRand(void);
    /**
     * Initialize a mutex.
     */
    static void* mutexInit(void);
    /**
     * Lock a mutex.
     */
    static void mutexLock(void * lock);
    /**
     * Unlock a mutex.
     */
    static void mutexUnlock(void *lock);
    /**
     * Destroy the mutex.
     */
    static void mutexDestroy(void *lock);
    /**
     * Initialize a read-write lock object.
     */
    static void* rwLockInit();
    /**
     * Lock a read-write lock object for reading.
     */
    static void rwLockRDLock(void *rwlock);
    /**
     * Lock a read-write lock object for writing.
     */
    static void rwLockWRLock(void *rwlock);
    /**
     * Unlock a read-write lock object.
     */
    static void rwLockUnlock(void *rwlock);
    /**
     * Destroy a read-write lock object.
     */
    static void rwLockDestroy(void *rwlock);
    /**
     * Memory alloacation object.
     */
    static void* memAlloc(size_t size);
    /**
     * Memory free object.
     */
    static void memFree(void *memory);

    /**
     * Generate uuid.
     */
    static char* generateUuid(void);
    /**
     * Get encoded data for gzip compression.
     */
    static char* getCompressedData(const char *input, int len, ccl_compression_type_t type, int *output_len);
    /**
     * Send a request over the HTTP post method with headers.
     */
    static void httpPostRequestWithHeaders(ccl_http_request_t *req);

    /**
     * @brief This slot is triggered when a GET request initiated by
     * httpGetRequest() is finished.
     */
    void onHttpGetFinished(void);

    /**
     * @brief Send a request over the HTTP GET method.
     */
    static void httpGetRequest(const char *url, ccl_http_get_callback func);

    // data members
    bool m_isCCLInitialised;
    QNetworkAccessManager *m_networkManager;
    QList<QSslError> m_ignoreSslErrors;
    // Support multiple concurrent sessions (video + multiple ads)
    QMap<QTimer*, ConvivaHeartBeatSessionTimerData*> m_heartBeatSessionTimersMap;
    
    QJsonObject m_deviceInfo;
    QString m_deviceBrand;
    QString m_ivpAppVersion;
    QString m_configStoragePath;
#ifdef TEST_ENABLED
    quint64 m_numBytesUploaded; /* to monitor the number of bytes uploaded */
    quint64 m_sessionDurationInMins; /* minutes lapsed in the current session */
    QTimer *m_byteUploadTimer; /* a timer of 1 min to print num. of bytes */
#endif
};

Q_DECLARE_METATYPE(ccl_http_callback);
#endif /* CONVIVAPLATFORMINTEGRATION_H_ */
