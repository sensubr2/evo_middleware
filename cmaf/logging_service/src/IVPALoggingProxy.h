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
*  File Name           :  IVPALoggingProxy.h
*  Author              :  Rajath Pai, Ruchi Gupta
*  Originated          :
*
*  Description         :  This class is responsible for formatting, processing
*                         and uploading the logs to the Client Event Reporter
*                         microservice for IVP-Analytics.
*
******************************************************************************/

#ifndef IVPA_LOGGINGPROXY_H_
#define IVPA_LOGGINGPROXY_H_

#include <string>
#include <QObject>
#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QTimer>

#include "LoggingServiceDefines.h"

class IVPALoggingProxy : public QObject {

    Q_OBJECT

public:

    static IVPALoggingProxy* GetInstance(QObject *parent = nullptr);

    /**
     * This method parses the configuration for the IVP-A proxy and creates the
     * eventList. This list is used when logReceivedSlot()
     * is triggered to find out if the received event is relevant for IVP-A and hence
     * needs further processing.
     */
    void processProxyConfiguration(QJsonObject& loggingConfigurationsObj);

    void create(void);

    void destroy(void);

public slots:

    /**
     * @brief processDeviceInfoJson, this slot will be triggered when deviceInfoJsonConstructed()
     * signal is emitted from LoggingService. The signal contains the device information.
     */
    void processDeviceInfoJson(const QByteArray& deviceInfoJson);

    /**
     * @brief onConnectionStatusChanged, this slot will be triggered when networkStatusChanged()
     * signal is emitted from LoggingService. The signal contains the box connection status.
     */
    void onConnectionStatusChanged(const QString& nwStatusChangedEvent);

    /**
     * @brief logReceivedSlot, this slot will be triggered when logReceived()
     * signal is emitted from LoggingService. The signal contains the actual log.
     */
    void logReceivedSlot(const QString &category,
                                const QString &event,
                                const qint32 &level,
                                const QString &msg);

    /**
     * @brief setDepMode, this slot will be triggered when deploymentModeChanged()
     * signal is emitted from LoggingService. The signal contains the new deployment mode.
     */
    void setDepMode(const QString& mode)
    {
        qDebug() << Q_FUNC_INFO << "mode:" << mode;
        m_depMode = mode;
    }

    /**
     * @brief raiseUploadEventSlot, this slot will be invoked by the timeout()
     * signal emitted when m_heartbeatTimer expires.
     * This slot triggers a STORE event to store the heartbeat log.
     */
    void raiseUploadEventSlot(void);

    /**
     * @brief raiseHeartbeatEventSlot, this slot will be invoked by the timeout()
     * signal emitted when m_logUploadTimer expires.
     * This slot triggers an UPLOAD event which triggers the upload of logs.
     */
    void raiseHeartbeatEventSlot(void);

    /**
     * @brief onCERConfigReceived, this slot will be invoked by the finished()
     * signal emitted when GET /clienteventreporter/config finishes.
     * The aforementioned GET query is fired when the logging service comes up
     * and this slot is used to parse the response and retrieve the time of first upload.
     */
    void onCERConfigReceived(void);

   /**
    * @brief This slot is triggered whenever a pending network reply is finished.
    * The reply parameter will contain a pointer to the reply that has just
    * finished.
    */
    void onJSONUploadFinished(void);
    /**
     * @brief This slot is triggered when pending network reply on the POST settings
     * query is finished. The m_settingsReply will contain a pointer to the
     * reply that has just finished.
     */
    void onSettingsUploadFinished(void);

    /**
     * @brief This slot is triggered to update userProfileId and householdId info.
     */
    void notifyDeviceInfo(const QString &payload);

#ifdef ENABLE_CRASH_REPORTING
    /**
     * @brief This slot is triggered when crash log is successfully uploaded to CTAP/ELK.
     */
    void eventLogged(const QString &payload);
#endif

private:
    // methods

    explicit IVPALoggingProxy(QObject *parent = nullptr);

    ~IVPALoggingProxy();

    /**
     * @brief initLogUploadTimer is used to initiate the log upload process.
     * CER/config query is fired. The success response will contain the time
     * at which the first CER/report query must be attempted.
     */
    void initLogUploadTimer(void);

    void setTimeToNextUpload(QString queryResponse);

    void raiseEvent(QString str,
                        LoggingServiceEnums::eLOGGING_Event_Type eventType);

    bool dumpEventsIntoTmpFile(QString fileName);

    bool dumpToFileAndUpload(void);

    bool uploadJSON(QString fileName);

    void JSONifyLogLine(const QString& logLine);

    void JSONifyLogFile(QFile* logFile);

    // Responsible for uploading the deviceModel information to UPM.
    void postDeviceSettingsToUPM(void);

    QString prepareLogString(const QString &category,
                             const QString &event,
                             const qint32 &level,
                             const QString &msg);

    void trimLogData(QString &msg);

    void cleanupResources(void);

    QString getServiceDeliveryType(QString serviceDeliveryType);

    void processAppLaunchedEvent(QString &eventMsg);

#ifdef ENABLE_CRASH_REPORTING
    void processCrashInfo(void);
    /*
        @brief processCrashInfoEx will be called on timer to read a crash info from a
        file a signal to qml over dbus
    */
    void processCrashInfoEx(void);

    /*
        @brief processCrashEvent will be called to process STB crash events,
        filtering VERIFIER, MW, NSCLIENT processes and reporting latest crash
    */
    void processCrashEvent(void);

    /*
        @brief read logIndex from query which is signalled in processCrashInfoEx api
        and update the stucutre in file
    */
    int getCrashLogIndex(QString payload);
#endif

     /*
         @brief gets the device type in short form (UBV1, UBV2, etc) using deviceModel (9E-DB-40, 95-EE-60)
     */
     QString getManufacturer(QString deviceModel);

     void setJSONDoc(QJsonObject jsonObj)
     {
        m_doc = QJsonDocument(jsonObj);
     }

    void setLoggingSvcState(LoggingServiceEnums::eLOGGING_Service_State loggingSvcState)
     {
         qDebug() << Q_FUNC_INFO << "loggingSvcState:" << loggingSvcState;
         m_loggingSvcState = loggingSvcState;
     }

    // data members

    std::vector<QString> m_logEventList;
    std::vector<QString> m_logEventCacheList;
    std::vector<QString> m_logEventReserveList;
    QNetworkAccessManager *m_manager; // to process HTTP request
    LoggingServiceEnums::eLOGGING_Service_State m_loggingSvcState;

    // Logs are collected and cached internally until this timer expires.
    QTimer *m_logUploadTimer;
    // Heartbeat logs are generated when this timer expires.
    QTimer *m_heartbeatTimer;

    QNetworkReply *m_jsonReply;
    QString m_lastJsonPathSent; // to be used currently only for testing purpose.
    QJsonArray m_jsonObjArray;
    QJsonDocument m_doc; // actual json object to be pushed to CER.
    QString m_lastPathSent;
    qint64 m_resendCounter;
    qint64 m_timeToNextUpload; // milliseconds left till the next log upload.
    // required for the devices/me/settings POST query.
    QJsonDocument m_deviceModelJsonDoc;
    QNetworkReply *m_settingsReply;

    QString m_deviceId;
    QString m_deviceType;
    QString m_depMode;
    QMap<QString, QString> m_depModeMap;
    QString m_MRSReleaseNumber;
    QString m_manufacturer; // stores like "UBV1", "UBV2" "ULTI"
    QStringList m_eventList;
    quint32 m_heartbeatIntervalInSec;
    QString m_householdId;
    QString m_appLaunchID;
    QString m_userProfileId;
#ifdef TEST_ENABLED
    int m_writeToFile;
#endif
};

#endif /* IVPA_LOGGINGPROXY_H_ */
