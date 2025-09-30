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
*  Task/Module Name    :  Sensara Logging Proxy
*  File Name           :  SensaraLoggingProxy.h
*  Author              :  Rajath Pai
*  Originated          :  26/05/21
*
*  Description         :  This class is responsible for formatting, processing
*                         and uploading the logs to the Sensara backend.
*
******************************************************************************/

#ifndef SENSARA_LOGGINGPROXY_H_
#define SENSARA_LOGGINGPROXY_H_

#include <string>
#include <QObject>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTimer>
#include <QUrlQuery>
#include <QNetworkReply>

#include "LoggingServiceDefines.h"

typedef struct retryEventData_ {
    QString eventName;
    QString eventEndpoint;
    QString payloadStr;
} retryEventData;

class SensaraLoggingProxy : public QObject {

    Q_OBJECT

public:

    static SensaraLoggingProxy* GetInstance(QObject *parent = nullptr);

    /**
     * This method parses the configuration for the Sensara proxy and creates the
     * eventList. These lists are used when logReceivedSlot()
     * is triggered to find out if the received event is relevant for Sensara and hence
     * needs further processing.
     */
    void processProxyConfiguration(QJsonObject& loggingConfigurationsObj);

    void create(void);

    void destroy(void);

    enum SensaraEvents {
                  SWITCH_IN = 1, // channel switch.
                  SWITCH_OUT,    // switch out.
                  FAV_ADDED,     // channel has been added to favourites list.
                  FAV_DELETED,   // channel has been removed from favourites list.
                  HEARTBEAT      // heartbeat event.
                  };

public slots:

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
    * @brief onEventUploadFinished, this slot will be triggered whenever the critical
    * event upload request is finished.
    */
    void onEventUploadFinished(void);

    /**
     * @brief notifySensaraTpTokenChanged, this method is called from QML when Sensara TP token changes.
     * This is normally called when Sensara TP token object is retrieved from CTAP/init response.
     */
    void notifySensaraTpTokenChanged(QString tokenInfo);

    /**
     * @brief notifySwitchIn, this method is called from QML when channel change is initiated.
     */
    void notifySwitchIn(const QString& eventPayload);

    /**
     * @brief createHeartbeatEvent, used to create and upload the HEARTBEAT event
     * every time the m_heartbeatEventTimer expires.
     * Heartbeat timer is started with a fixed value. There is no randomization
     * introduced in the timer interval as the timer start itself is random and
     * different for different boxes.
     */
    void createHeartbeatEvent();

private:
    // methods

    explicit SensaraLoggingProxy(QObject *parent = nullptr);

    ~SensaraLoggingProxy();

    /**
     * @brief getFieldValue, this method is used to retrieve the value for a
     * given fieldName in a given logLine.
     */
    QString getFieldValue(QString logLine, QString fieldName);

    /**
     * @brief startHeartbeatTimer, this method is used to create and start the
     * heartbeat timer with the interval of SENSARA_HEARTBEAT_TIME_INTERVAL_IN_MSEC.
     */
    void startHeartbeatTimer();

    /**
     * @brief stopHeartbeatTimer, this method is used to stop and destroy the
     * heartbeat timer.
     */
    void stopHeartbeatTimer();

    /**
     * @brief triggerRetryTimer, this method is used to retrieve the retry attempt
     * number and accordingly start the retry timer. When the timer expires, the
     * attemptRetry() method is called.
     */
    void triggerRetryTimer(QByteArray customHeader);

    /**
     * @brief fetchRetryEventData, this method is used to retrieve the retryEventData
     * from the m_retryPayloadMap.
     */
    retryEventData* fetchRetryEventData(QString customHeader);

    /**
     * @brief createSwitchInEvent, used to process the SWITCH IN payload
     * sent from QML.
     */
    void createSwitchInEvent(QString eventPayload, QString currentTime);

    /**
     * @brief createSwitchOutEvent, used to process SWITCH OUT event sent from
     * logging client.
     */
    void createSwitchOutEvent(QString currentTime);

    /**
     * @brief createFavAddedEvent, used to process FAVOURITE ADDED event sent from
     * logging client.
     */
    void createFavAddedEvent(QString eventPayload, QString currentTime);

    /**
     * @brief createFavDeletedEvent, used to process FAVOURITE DELETED event sent from
     * logging client.
     */
    void createFavDeletedEvent(QString eventPayload, QString currentTime);

    /**
     * @brief attemptRetry, this method is triggered when the retry timer expires.
     * Retry is done based on the exponential backoff algorithm. The suggested retry
     * intervals are 5, 15 and 45 minutes.
     * This method uses the retryEventData returned by fetchRetryEventData() for the
     * upload attempt.
     */
    void attemptRetry(QString customHeader);

    /**
     * @brief uploadToLocalServer, used to upload Sensara payloads to local
     * S3 bucket when needed.
     */
    void uploadToLocalServer(QByteArray customHeader);

    /**
     * @brief uploadErrToLocalServer, used to upload any errors that occur with
     * Sensara client events API to local S3 bucket when needed.
     */
    void uploadErrToLocalServer(QString eventName,
                                qint32 errorCode, QString errorString);

    /**
     * @brief cleanupRetryMaps, used to remove entries from the retry maps.
     */
    void cleanupRetryMaps(QString customHeader, bool attemptSucceeded);

    /**
     * @brief cleanupResources, this method is used for cleanup in case of failures.
     */
    void cleanupResources(void);

    void setNetworkState(LoggingServiceEnums::eLOGGING_Service_State networkStatus)
     {
         qDebug() << Q_FUNC_INFO << "networkStatus:" << networkStatus;
         m_networkStatus = networkStatus;
     }

    // data members

    QNetworkAccessManager *m_networkManager; // to process HTTP requests.
    QList<QSslError> m_ignoreSslErrors;
    LoggingServiceEnums::eLOGGING_Service_State m_networkStatus; // monitors connection status.

    bool m_uploadToLocalServer;
    QUrl m_uploadUrlForLocalServer;

    bool m_uploadToSensaraBackend;
    QString m_hostnameForSensaraBackend;
    QString m_deviceId;

    // auth-related members
    QString m_clientKey;
    QString m_authToken;

    // switch in event-related members
    QString m_channelName;
    QString m_channelNumber;
    QString m_channelReferrer;

    QTimer *m_heartbeatEventTimer; // heartbeat timer.

    // Retry members
    QMap<QString, QJsonObject> m_retryPayloadMap;
    QMap<QString, qint32> m_retryCounterMap;

    QStringList m_eventList; // stores the events that have to be processed for Sensara.
    QMap<QString, SensaraEvents> m_eventStringToEnumMap;
};

#endif /* SENSARA_LOGGINGPROXY_H_ */

