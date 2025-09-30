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
*  Task/Module Name    :  Wynk Logging Proxy
*  File Name           :  WynkLoggingProxy.h
*  Author              :  Rajath Pai
*  Originated          :  04/03/21
*
*  Description         :  This class is responsible for formatting, processing
*                         and uploading the logs to the Wynk backend.
*
******************************************************************************/

#ifndef WYNK_LOGGINGPROXY_H_
#define WYNK_LOGGINGPROXY_H_

#include <string>
#include <QObject>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QTimer>
#include <QNetworkReply>
#include <QUuid>

#include "LoggingServiceDefines.h"

typedef struct playSessionProperties_ {
    double      streamingApiRespTime;         // set in "play_init" flow.
    quint32     clickToPlayTime;              // set in "play_start" flow.
    quint32     initialBufferTime;            // set in "play_start" flow.
    QTimer*     playStatusTimer;              // used to control getPlayStatusInfo() calls.
    QJsonObject playerEventBaseSchemaObj;     // stores the fixed values of the base schema json object for player events.
    QJsonObject playerEventExtendedSchemaObj; // stores the fixed values of the schema json object for play_start event.
} playSessionProperties;

class WynkLoggingProxy : public QObject {

    Q_OBJECT

public:

    static WynkLoggingProxy* GetInstance(QObject *parent = nullptr);

    /**
     * This method parses the configuration for the Wynk proxy and creates the
     * eventList. These lists are used when logReceivedSlot()
     * is triggered to find out if the received event is relevant for Wynk and hence
     * needs further processing.
     */
    void processProxyConfiguration(QJsonObject& loggingConfigurationsObj);

    void create(void);

    void destroy(void);

    enum WynkEvents {
                      // click events.
                      APP_CLICK = 1, ASSET_CLICK, TAB_CLICK, POPUP_VISIBLE, PAYMENT_CALLBACK,
                      // playback session creation error.
                      STREAM_URL_ERROR,
                      // player events.
                      PLAY_START, PLAY_FORWARD, PLAY_REWIND, PLAY_PAUSE,
                      PLAY_RESUME, PLAY_STOP, PLAY_ERROR
                      };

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
    * @brief onEventUploadFinished, this slot will be triggered whenever the critical/non-critical
    * event upload request is finished.
    */
    void onEventUploadFinished(void);

    /**
     * @brief getWiFiNetworkInfoSlot, this slot will be triggered whenever the /network/wifi/
     * request is finished.
     */
    void getWiFiNetworkInfoSlot(void);

    /**
     * @brief notifyPlayerInit, this method is called from QML when ABR playback is initiated.
     */
    void notifyPlayerInit(const QString& eventPayload);

    /**
     * @brief notifyClickEvent, this method is called from QML when tab/asset/app click event occurs.
     */
    void notifyClickEvent(const QString& eventType, const QString& eventPayload);

    /**
     * @brief notifyWynkTpTokenChanged, this method is called from QML when Wynk TP token changes.
     * This is normally called when Wynk TP token object is retrieved from ctap/init/ response.
     */
    void notifyWynkTpTokenChanged(QString tokenInfo);

    /**
     * @brief uploadNonCriticalEvents, this slot will be triggered whenever the non-critical
     * upload timer expires. The non-critical events that occur in the timer interval are
     * processed for upload here.
     * If any previous requests have failed, those failed payloads are appended here.
     */
    void uploadNonCriticalEvents(void);

    /**
     * @brief createPlayerStatusEvent, this slot will be triggered whenever the play status
     * info timer expires. The getPlayStatusInfo() method of client is called here and the
     * retrieved info is processed for upload.
     */
    void createPlayerStatusEvent(void);

private:
    // methods

    explicit WynkLoggingProxy(QObject *parent = nullptr);

    ~WynkLoggingProxy();

    /**
     * @brief generateBaseSchema, this method creates the basic JSON object and fills the fixed values.
     * This schema is used for every Wynk event.
     */
    void generateBaseSchema();

    /**
     * @brief getWiFiNetworkInfo, used to retrieve WiFi connection info.
     */
    void getWiFiNetworkInfo();

    /**
     * @brief createDeviceBootCompleteEvent, used to create the device_boot_complete event when
     * STB_CONNECT is received for the very first time.
     */
    void createDeviceBootCompleteEvent(QJsonObject metaJsonObj);

    /* Player event methods */

    /**
     * @brief generatePlayerEventSchema, this method creates the basic JSON object
     * for the meta object of the player events and fills the fixed values.
     * This schema is used for every Wynk player event.
     * This method returns the contentId of the asset being played. This contentId
     * is used for retrieving session-specific info when logging other player events.
     */
    QString generatePlayerEventSchema(QJsonObject& eventPayloadObj);

    /**
     * @brief parseLogString, this method will parse the log string received
     * from logging client and creates a JSON out of the fields needed for an
     * event. The map passed to the method maps the Wynk version of the key
     * name to the key name as sent from the logging client.
     */
    void parseLogString(QString logString,
            QJsonObject& eventMetaObj, QMap<QString, QString> keyMap);

    /**
     * @brief getFieldValue, this method is used to retrieve the value for a
     * given fieldName in a given logLine.
     */
    QString getFieldValue(QString logLine, QString fieldName);

    /**
     * @brief createSessionPropObj, this method is used to dynamically create an empty
     * playSessionProperties instance.
     * It returns the address of the allocated instance.
     */
    playSessionProperties* createSessionPropObj();

    /**
     * @brief destroySessionPropObj, this method is used to destroy a playSessionProperties
     * instance given its address.
     * Typically used when freeing up resources at the end of a session.
     */
    void destroySessionPropObj(playSessionProperties* sessionProp);

    /**
     * @brief removeSessionPropFromMap, this method is used to remove an entry from the
     * m_contentIdToSessionPropsMap map and free any memory allocated for playSessionProperties.
     */
    void removeSessionPropFromMap(QString contentId);

    /**
     * @brief createPlayerInitEvent, used to process the player init payload
     * sent from QML and generate the base schema for the meta object of player
     * events.
     */
    void createPlayerInitEvent(QString eventPayload, qint64 eventTs);

    /**
     * @brief createPlayerStartEvent, used to process the player start event.
     */
    void createPlayerStartEvent(QString eventPayload, qint64 eventTs);

    /**
     * @brief createPlayerPauseEvent, used to process the player pause event.
     */
    void createPlayerPauseEvent(QString eventPayload, qint64 eventTs);

    /**
     * @brief createPlayerStopEvent, used to process the player stop event.
     */
    void createPlayerStopEvent(QString eventPayload, qint64 eventTs);

    /**
     * @brief createPlayerSeekEvent, used to process the player seek events.
     * Both the rewind and forward events sent from logging client are processed
     * here.
     */
    void createPlayerSeekEvent(QString eventPayload, qint64 eventTs,
                               QString seekDirection);

    /**
     * @brief createPlayerStatusTimer, creates and starts the playStatusInfoTimer
     * timer. This is usually called during play init.
     * It uses the contentId sent to it to manage the correct QTimer instance.
     */
    void createPlayerStatusTimer(QString contentId);

    /**
     * @brief suspendPlayerStatusTimer, stops the playStatusInfoTimer timer when play
     * is paused as status need not be sent as long as playback is paused.
     * It uses the contentId sent to it to manage the correct QTimer instance.
     */
    void suspendPlayerStatusTimer(QString contentId);

    /**
     * @brief resumePlayerStatusTimer, restarts the playStatusInfoTimer when playback
     * resumes. Same interval is set once again on the timer.
     * It uses the contentId sent to it to manage the correct QTimer instance.
     */
    void resumePlayerStatusTimer(QString contentId);

    /**
     * @brief destroyPlayerStatusTimer, stops and destroys the playStatusInfoTimer
     * timer. This is usually called during play stop.
     * It uses the contentId sent to it to manage the correct QTimer instance.
     */
    void destroyPlayerStatusTimer(QString contentId);

    /**
     * @brief createStreamUrlErrorEvent, stream URL errors are those that occur before
     * VOD playback session is created. The payload for the event is processed here.
     */
    void createStreamUrlErrorEvent(QString eventPayload);

    /**
     * @brief createPlaybackErrorEvent, errors occurring during VOD playback are processed
     * for upload here.
     */
    void createPlaybackErrorEvent(QString eventPayload, qint64 eventTs);

    /**
     * @brief uploadCriticalEvent, used to upload a critical event payload to Wynk backend.
     * If any previous requests have failed, those failed payloads are appended here.
     */
    void uploadCriticalEvent(QJsonObject eventPayload, QJsonArray customHeaderArr);

    /* Non-critical events */

    /**
     * @brief createAppClickEvent, used to process the app launch event.
     */
    void createAppClickEvent(QString eventPayload);

    /**
     * @brief createAssetClickEvent, used to process the asset click event.
     */
    void createAssetClickEvent(QString eventPayload);

    /**
     * @brief createTabClickEvent, used to process the menu click event.
     */
    void createTabClickEvent(QString eventPayload);

    /**
     * @brief uploadToLocalServer, used to upload Wynk payloads to local S3 bucket when needed.
     * "eventHeaders" contains the headers for the payloads that have succeeded.
     */
    void uploadToLocalServer(QJsonArray eventHeaders);

    /**
     * @brief uploadErrToLocalServer, used to upload any errors seen with event upload to
     * local S3 bucket when needed.
     * "eventHeaders" contains the headers for the payloads that have failed.
     * "errorCode" and "errorString" describe the error which caused the failure.
     */
    void uploadErrToLocalServer(QJsonArray eventHeaders,
                                qint32 errorCode, QString errorString);

    /**
     * @brief getNetworkQuality, this method is used to get the network quality value from playback bandwidth.
     * AWFUL (Bandwidth under 20 kbps) -> 0,
     * INDIAN_POOR (Bandwidth under 50 kbps) -> 1,
     * POOR (Bandwidth under 150 kbps) -> 2,
     * MODERATE (Bandwidth between 150 and 550 kbps) -> 3,
     * GOOD (Bandwidth between 550 and 2000 kbps) -> 4,
     * EXCELLENT (Bandwidth over 2000 kbps) -> 5,
     * default -> -1
     */
    QString getNetworkQuality(int);

    /**
     * @brief constructEventBodyUsingHeader, given a custom Header, this method recreates the full event
     * payload by retrieving the meta object from the payloads map (m_attemptedPayloadMap), the base schema
     * and the "event_type", "ts" and "nq" properties. The latter properties are parsed from the header itself.
     */
    QJsonObject constructEventBodyUsingHeader(QString customHeader);

    /**
     * @brief addPayloadsToMap, this method adds the given meta object to the payloads map (m_attemptedPayloadMap)
     * using the given custom header as key. The object is removed from the map either when payload for that event
     * succeeds or if the limit on the failed payload buffer has been exhausted.
     */
    void addPayloadsToMap(QJsonObject metaEventObj, QString customHeader);

    /**
     * @brief addHeadersToResendList, in case of upload failure, the custom header value is parsed from the request
     * and the custom event headers are parsed from it. This array of custom headers is then added to a failed payload
     * buffer. The buffer is used to append the failed payloads in the next query.
     */
    void addHeadersToResendList(QJsonArray headerArr);

    /**
     * @brief appendFailedPayloads, this method appends the payloads that have failed previously to the current payload.
     */
    void appendFailedPayloads(QJsonArray &eventObjArray,
                              QJsonArray &customHeaderArr);

    /**
     * @brief cleanupPayloadsMap, this method is used for cleaning up the payloads map.
     */
    void cleanupPayloadsMap(QJsonArray headerArr, bool attemptSucceeded);

    /**
     * @brief cleanupResources, this method is used for cleanup in case of failures.
     */
    void cleanupResources(void);

    void setNetworkState(LoggingServiceEnums::eLOGGING_Service_State networkStatus)
     {
         qDebug() << Q_FUNC_INFO << "networkStatus:" << networkStatus;
         m_networkStatus = networkStatus;
     }

    /**
     * @brief getUuidString, a Universally Unique IDentifier (UUID) is required to be sent as part of every
     * event payload. UUID v4 is required. This id is generated in this method and the string version of the
     * UUID is returned to the caller.
     */
    QString getUuidString(void)
    {
        QUuid uuid = QUuid::createUuid();
        qDebug() << Q_FUNC_INFO << "UUID: " << uuid.toString();

        /* QUuid.toString() formats the UUID as  five hex fields
         *separated by '-' and enclosed in curly braces, i.e.,
         * "{xxxxxxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx}"
         */
        return uuid.toString().replace("{", "").replace("}", "");
    }

    /**
     * @brief createPopupVisibleEvent, used to process the popup visible event.
     */
    void createPopupVisibleEvent(QString eventPayload);

    /**
     * @brief createPaymentCallbackEvent, used to process the payment callback event.
     */
    void createPaymentCallbackEvent(QString eventPayload);

    // data members

    QNetworkAccessManager *m_networkManager; // to process HTTP requests.
    QList<QSslError> m_ignoreSslErrors;
    LoggingServiceEnums::eLOGGING_Service_State m_networkStatus; // monitors connection status.

    bool m_uploadToLocalServer;
    QUrl m_uploadUrlForLocalServer;
    QJsonObject m_userPropertiesForLocalServer; // stores a subset of the base schema for local upload.

    QString m_uploadUrlForWynkBackend;
    QString m_deviceId;
    QString m_playSessionId;
    QJsonObject m_baseSchemaObj; // stores the fixed values of the base schema json object.

    QStringList m_eventList; // stores the events that have to be processed for Wynk.
    QMap<QString, WynkEvents> m_eventStringToEnumMap;

    // maps properties specific to a play session using contentId as a key.
    QMap<QString, playSessionProperties*> m_contentIdToSessionPropsMap;

    // Non-critical logs are collected and cached internally until this timer expires.
    QTimer *m_nonCriticalLogUploadTimer;
    QJsonArray m_nonCriticalEventList;

    /* Resend members */
    /* If the events api fails, in order to attempt resend of any payload, each payload is tracked with
     * a custom header of the form: <event_type>^_^<event_timestamp>^_^<network quality>.
     * The "network quality" is sent only for some events. This header is used as a key in the payload maps.
     * As multiple events can be sent as part of a single payload to the events api, the headers are kept in
     * a json object which is then used as the value for the custom request header.
     */

    // This map stores the payloads as they are attempted for upload.
    QMap<QString, QJsonObject> m_attemptedPayloadMap;
    // The custom headers of the failed payloads are kept here.
    QList<QString> m_failedPayloadHeaderList;
    // Custom headers generated for non-critical events are maintained in this list and are cleared at the time of upload.
    QJsonArray m_nonCriticalEventCustomHeaderList;
};

#endif /* WYNK_LOGGINGPROXY_H_ */
