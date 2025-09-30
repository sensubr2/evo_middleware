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
*  File Name           :  SensaraLoggingProxy.cpp
*  Author              :  Rajath Pai
*  Originated          :  26/05/21
*
*  Description         :  This class is responsible for formatting, processing
*                         and uploading the logs to the Sensara backend.
*
******************************************************************************/

#include <iostream>
#include <QtNetwork/QNetworkAccessManager>
#include <QtNetwork/QNetworkReply>

#include "LoggingService.h"
#include "SensaraLoggingProxy.h"

SensaraLoggingProxy* SensaraLoggingProxy::GetInstance(QObject *parent) {

    static SensaraLoggingProxy* m_pInstance;

    if (!m_pInstance)
    {
        m_pInstance = new SensaraLoggingProxy(parent);
    }
    return m_pInstance;
}

SensaraLoggingProxy::SensaraLoggingProxy(QObject *parent) :
                             QObject(parent),
                             m_networkStatus(LoggingServiceEnums::STATE_IDLE),
                             m_uploadToLocalServer(false),
                             m_uploadToSensaraBackend(false),
                             m_hostnameForSensaraBackend(""),
                             m_clientKey(""),
                             m_authToken(""),
                             m_channelReferrer("Custom"),
                             m_heartbeatEventTimer(NULL) {

    qDebug() << Q_FUNC_INFO;

    // Connect to signals on parent object.
    LoggingService* serviceObj = qobject_cast<LoggingService*>(this->parent());

    connect(serviceObj, SIGNAL(networkStatusChanged(const QString&)),
            this, SLOT(onConnectionStatusChanged (const QString&)));

    connect(serviceObj, SIGNAL(logReceived(const QString&, const QString&, const qint32&, const QString&)),
            this, SLOT(logReceivedSlot(const QString&, const QString&, const qint32&, const QString&)));

    // Re-use QNetworkAccessManager instance from LoggingService.
    m_networkManager = serviceObj->getNetworkManagerInstance();
    m_ignoreSslErrors = serviceObj->getIgnoredSSLErrorList();
}

SensaraLoggingProxy::~SensaraLoggingProxy() {

    qDebug() << Q_FUNC_INFO;

    if (m_networkManager)
    {
        m_networkManager = NULL;
    }

    if (m_heartbeatEventTimer)
    {
        disconnect(m_heartbeatEventTimer, SIGNAL(timeout()),
                   this, SLOT(createHeartbeatEvent()));
        delete m_heartbeatEventTimer;
        m_heartbeatEventTimer = NULL;
    }
}

void SensaraLoggingProxy::processProxyConfiguration(QJsonObject& loggingConfigurationsObj) {

    qDebug() << Q_FUNC_INFO;

    QJsonValue sensaraConfigVal = loggingConfigurationsObj.value("Sensara");
    if (!sensaraConfigVal.isObject())
    {
        qDebug() << Q_FUNC_INFO << "Sensara config object has wrong schema!";
        return;
    }
    QJsonObject sensaraConfigObj = sensaraConfigVal.toObject();
    if (sensaraConfigObj.isEmpty())
    {
        qDebug() << Q_FUNC_INFO << "Sensara config object is empty!";
        return;
    }
    qDebug() << Q_FUNC_INFO << "Sensara config obj: " << sensaraConfigObj;

    QVariantMap sensaraConfigMap = sensaraConfigObj.toVariantMap();

    m_eventList = sensaraConfigMap["eventList"].toStringList();
    if (m_eventList.isEmpty())
    {
        qDebug() << Q_FUNC_INFO << "Event List is empty!";
    }
    qDebug() << Q_FUNC_INFO << "Event List :" << m_eventList;
}

void SensaraLoggingProxy::create() {
     qDebug() << Q_FUNC_INFO;

    /* In order to upload to a local S3 bucket alongside Sensara,
     * two environment variables must be present:
     * - TEST_UPLOAD_URL: local server URL serving as the POST endpoint.
     *   Currently, we use "https://events.airtel.ivpdth.in/tv/events/v1/event".
     * - UPLOAD_TO_LOCAL_SERVER: a runtime switch (YES/NO) to control
     *   the upload.
     */
    QString uploadPath = (QString) getenv("TEST_UPLOAD_URL");
    QString uploadToLocal = (QString) getenv("UPLOAD_TO_LOCAL_SERVER");

    if ((uploadPath != NULL) && (uploadToLocal != NULL) &&
                   (uploadToLocal.compare("YES", Qt::CaseSensitive) == 0))
    {
        m_uploadToLocalServer = true;
        m_uploadUrlForLocalServer = QUrl(uploadPath, QUrl::TolerantMode);
    }

    // create event map
    m_eventStringToEnumMap.insert(SENSARA_EVENT_NAME_FOR_CHANNEL_SWITCH, SensaraEvents::SWITCH_IN);
    m_eventStringToEnumMap.insert(SENSARA_EVENT_NAME_FOR_SWITCH_OUT, SensaraEvents::SWITCH_OUT);
    m_eventStringToEnumMap.insert(SENSARA_EVENT_NAME_FOR_ADD_FAV, SensaraEvents::FAV_ADDED);
    m_eventStringToEnumMap.insert(SENSARA_EVENT_NAME_FOR_DEL_FAV, SensaraEvents::FAV_DELETED);
    m_eventStringToEnumMap.insert(SENSARA_EVENT_NAME_FOR_HEARTBEAT, SensaraEvents::HEARTBEAT);
}

void SensaraLoggingProxy::destroy(void) {
    qDebug() << Q_FUNC_INFO;

    cleanupResources();
}

void SensaraLoggingProxy::logReceivedSlot(const QString &category,
                                const QString &event,
                                const qint32 &level,
                                const QString &msg) {

    qDebug() << Q_FUNC_INFO << "EVENT::" << event << " MSG: " << msg;

    Q_UNUSED(category);
    Q_UNUSED(level);

    if (!m_eventList.contains(event))
    {
        qDebug() << Q_FUNC_INFO << event << "is not relevant for Sensara! Skipping.";
        return;
    }

    // capture current time in ISO 8601 format.
    QString currentTime =
            QDateTime::currentDateTimeUtc().toString("yyyy-MM-dd'T'hh:mm:ssZ");

    switch(m_eventStringToEnumMap[event])
    {
        // channel switch
        case SensaraEvents::SWITCH_IN:
            {
                qDebug() << Q_FUNC_INFO << "Switch IN event received!";
                createSwitchInEvent(msg, currentTime);
            }
            break;

        // switch out
        case SensaraEvents::SWITCH_OUT:
            {
                qDebug() << Q_FUNC_INFO << "Switch OUT event received!";
                createSwitchOutEvent(currentTime);
            }
            break;

        // service added as favourite.
        case SensaraEvents::FAV_ADDED:
            {
                qDebug() << Q_FUNC_INFO << "Favourite ADDED event received!";
                createFavAddedEvent(msg, currentTime);
            }
            break;

        // service removed as favourite.
        case SensaraEvents::FAV_DELETED:
            {
                qDebug() << Q_FUNC_INFO << "Favourite DELETED event received!";
                createFavDeletedEvent(msg, currentTime);
            }
            break;

        // default
        default:
            {
                qDebug() << Q_FUNC_INFO << "Wrong Event! Not doing anything.";
            }
            break;

    }

}

void SensaraLoggingProxy::onConnectionStatusChanged(const QString& nwStatusChangedEvent) {

    qDebug() << Q_FUNC_INFO << "event: " << nwStatusChangedEvent;

    // Update network state.
    if (nwStatusChangedEvent == "STB_DISCONNECT")
    {
        setNetworkState(LoggingServiceEnums::STATE_DISCONNECTED);
    }
    else if (nwStatusChangedEvent == "STB_CONNECT")
    {
        setNetworkState(LoggingServiceEnums::STATE_CONNECTED);
    }
    else
    {
        qDebug() << Q_FUNC_INFO << " onConnectionStatusChanged:: Invalid event";
    }
}

void SensaraLoggingProxy::notifySensaraTpTokenChanged(QString tokenInfo) {

    qDebug() << Q_FUNC_INFO;

    QJsonParseError err;
    err.error = QJsonParseError::NoError;
    QJsonDocument tokenInfoDoc = QJsonDocument::fromJson(tokenInfo.toUtf8(), &err);
    QJsonObject tokenInfoObj;
    QJsonValue clientKey, token, hostname;

    if (err.error != QJsonParseError::NoError)
    {
        qWarning() << Q_FUNC_INFO << "Unable to parse json " << err.errorString();

        qDebug() << Q_FUNC_INFO << "hostname, client key, token could not be parsed! "
                 << "Sensara events must not be sent: Setting m_uploadToSensaraBackend to false!";

        m_uploadToSensaraBackend = false;

        return;
    }

    tokenInfoObj = tokenInfoDoc.object();

    // Parse and store "url" from tokenInfo.
    hostname = tokenInfoObj["url"];
    if (!hostname.isNull() && hostname.isString())
    {
        qDebug() << Q_FUNC_INFO << "hostname parsed!" << hostname;
        m_hostnameForSensaraBackend = hostname.toString();
        m_uploadToSensaraBackend = true;
    }
    else
    {
        qDebug() << Q_FUNC_INFO << "hostname could not be parsed!"
                 << "Setting m_uploadToSensaraBackend to false!";
        m_uploadToSensaraBackend = false;
        return;
    }

    // Parse and store "x-client-key" from tokenInfo.
    clientKey = tokenInfoObj["x-client-key"];
    if (!clientKey.isNull() && clientKey.isString())
    {
        qDebug() << Q_FUNC_INFO << "x-client-key parsed!" << clientKey;
        m_clientKey = clientKey.toString();
    }
    else
    {
        qDebug() << Q_FUNC_INFO << "x-client-key could not be parsed!"
                 << "Setting m_uploadToSensaraBackend to false!";
        m_uploadToSensaraBackend = false;
        return;
    }

    // Parse and store "token" from tokenInfo.
    token = tokenInfoObj["token"];
    if (!token.isNull() && token.isString())
    {
        qDebug() << Q_FUNC_INFO << "token parsed!" << token;
        // The auth token header must be prefixed with the string "Token ".
        m_authToken = "Token " + token.toString();
    }
    else
    {
        qDebug() << Q_FUNC_INFO << "token could not be parsed!"
                 << "Setting m_uploadToSensaraBackend to false!";
        m_uploadToSensaraBackend = false;
    }
}

void SensaraLoggingProxy::notifySwitchIn(const QString& eventPayload) {

    qDebug() << Q_FUNC_INFO;

    QJsonParseError err;
    err.error = QJsonParseError::NoError;
    QJsonDocument eventPayloadDoc = QJsonDocument::fromJson(eventPayload.toUtf8(), &err);
    QJsonObject eventPayloadObj;
    QJsonValue channelName, channelNumber, referrer;

    if (err.error != QJsonParseError::NoError)
    {
        qWarning() << Q_FUNC_INFO << "Unable to parse json " << err.errorString();
        return;
    }

    qDebug() << Q_FUNC_INFO << "SWITCH IN event received from QML. payload: ["
             << eventPayload << "]";

    eventPayloadObj = eventPayloadDoc.object();

    // Parse "channel_name" from eventPayload.
    channelName = eventPayloadObj["channel_name"];
    if (!channelName.isNull() && channelName.isString())
    {
        qDebug() << Q_FUNC_INFO << "channel_name parsed!" << channelName;
        m_channelName = channelName.toString();
    }

    // Parse "lcn" from eventPayload.
    channelNumber = eventPayloadObj["lcn"];
    if (!channelNumber.isNull() && channelNumber.isDouble())
    {
        qDebug() << Q_FUNC_INFO << "lcn parsed!" << channelNumber;
        m_channelNumber = QString::number(channelNumber.toInt());
    }

    // Parse "referrer" from eventPayload.
    referrer = eventPayloadObj["referrer"];
    if (!referrer.isNull() && referrer.isString())
    {
        qDebug() << Q_FUNC_INFO << "referrer parsed!" << referrer;
        m_channelReferrer = referrer.toString();
    }
}

QString SensaraLoggingProxy::getFieldValue(QString logLine, QString fieldName) {

    qDebug() << Q_FUNC_INFO;

    QStringList fieldList = logLine.split("#", QString::SkipEmptyParts);

    for (const auto& i : fieldList)
    {
        QStringList keyValuePair = i.split('=');
        if (keyValuePair[0] == fieldName) {
            qDebug() << Q_FUNC_INFO << fieldName << " found! [" << keyValuePair[1] << "]";
            return  keyValuePair[1];
        }
    }

    return NULL;
}

void SensaraLoggingProxy::startHeartbeatTimer() {

    qDebug() << Q_FUNC_INFO;

    // create heartbeat timer.
    if (NULL == m_heartbeatEventTimer)
    {
        m_heartbeatEventTimer = new QTimer(this);
        m_heartbeatEventTimer->setSingleShot(false);

        connect(m_heartbeatEventTimer, SIGNAL(timeout()),
                this, SLOT(createHeartbeatEvent()));

        qDebug() << Q_FUNC_INFO << "Timer created! Starting heartbeat timer!";

        m_heartbeatEventTimer->start(SENSARA_HEARTBEAT_TIME_INTERVAL_IN_MSEC);
    }
    // timer created but not running.
    else if (!m_heartbeatEventTimer->isActive())
    {
        qDebug() << Q_FUNC_INFO << "Timer was inactive! Starting heartbeat timer!";

        m_heartbeatEventTimer->start(SENSARA_HEARTBEAT_TIME_INTERVAL_IN_MSEC);
    }
}

void SensaraLoggingProxy::stopHeartbeatTimer() {

    qDebug() << Q_FUNC_INFO;

    if (m_heartbeatEventTimer && m_heartbeatEventTimer->isActive())
    {
        qDebug() << Q_FUNC_INFO << "Stopping heartbeat timer!";
        m_heartbeatEventTimer->stop();
    }
}

void SensaraLoggingProxy::triggerRetryTimer(QByteArray customHeader) {

    qDebug() << Q_FUNC_INFO << "Retry attempt no. [" << m_retryCounterMap[customHeader]
             << "]: Starting retry timer for [" << customHeader << "]";

    qint32 timerInterval =
           SENSARA_RETRY_INTERVAL_LIST[m_retryCounterMap[customHeader]]*60*1000;

    /* A functor is used here to allow passing customHeader as an
     * argument to the attemptRetry() method.
     */
    QTimer::singleShot(timerInterval, this,
                                [this, customHeader] {
                                    attemptRetry(QString(customHeader));
                                 });
}

retryEventData* SensaraLoggingProxy::fetchRetryEventData(QString customHeader) {

    qDebug() << Q_FUNC_INFO << "Custom header: [" << customHeader << "]";

    // customHeader is of the form: "<eventName>^_^<eventGenerationTimeStamp>".
    QString eventName = customHeader.split(
            CUSTOM_HEADER_SEPARATOR, QString::SkipEmptyParts)[0];

    if (eventName.isNull() || eventName.isEmpty())
    {
        qDebug() << Q_FUNC_INFO << "Event name could not be parsed properly! Returning.";
        return NULL;
    }

    qDebug() << Q_FUNC_INFO << "Event name: [" << eventName << "]";

    if (!m_retryPayloadMap.contains(customHeader))
    {
        qDebug() << Q_FUNC_INFO << "Retry payload not found in map! Returning.";
        return NULL;
    }

    QString eventEndpoint;
    QJsonObject retryPayloadObj = m_retryPayloadMap[customHeader];

    // Parse query payload.
    QJsonValue queryPayloadVal;
    QString payloadStr;

    queryPayloadVal = retryPayloadObj["queryPayload"];
    if (!queryPayloadVal.isNull() && queryPayloadVal.isString())
    {
        qDebug() << Q_FUNC_INFO << "queryPayload parsed!" << queryPayloadVal;
        payloadStr = queryPayloadVal.toString();
    }
    else
    {
        qDebug() << Q_FUNC_INFO << "queryPayload could not be parsed!"
                 << "Invalid payload! Returning.";
        return NULL;
    }

    switch(m_eventStringToEnumMap[eventName])
    {
        // channel switch
        case SensaraEvents::SWITCH_IN:
            {
                qDebug() << Q_FUNC_INFO << "Switch IN event!";
                eventEndpoint = SENSARA_CHANNEL_SWITCH_ENDPOINT;
            }
            break;

        // switch out
        case SensaraEvents::SWITCH_OUT:
            {
                qDebug() << Q_FUNC_INFO << "Switch OUT event!";
                eventEndpoint = SENSARA_SWITCH_OUT_ENDPOINT;
            }
            break;

        // service added as favourite.
        case SensaraEvents::FAV_ADDED:
            {
                qDebug() << Q_FUNC_INFO << "Favourite ADDED event!";
                eventEndpoint = SENSARA_FAV_EVENTS_ENDPOINT;
            }
            break;

        // service removed as favourite.
        case SensaraEvents::FAV_DELETED:
            {
                qDebug() << Q_FUNC_INFO << "Favourite DELETED event!";
                eventEndpoint = SENSARA_FAV_EVENTS_ENDPOINT;
            }
            break;

        // heartbeat.
        case SensaraEvents::HEARTBEAT:
            {
                qDebug() << Q_FUNC_INFO << "Heartbeat event!";
                eventEndpoint = SENSARA_HEARTBEAT_ENDPOINT;
            }
            break;

        // default
        default:
            {
                qDebug() << Q_FUNC_INFO << "Wrong Event! Not doing anything.";
            }
            break;
    }

    retryEventData *retryEventDataPtr = new retryEventData();
    retryEventDataPtr->eventName = eventName;
    retryEventDataPtr->eventEndpoint = eventEndpoint;
    retryEventDataPtr->payloadStr = payloadStr;

    return retryEventDataPtr;
}

void SensaraLoggingProxy::createSwitchInEvent(QString eventPayload,
                                              QString currentTime) {

    qDebug() << Q_FUNC_INFO;

    QString channelName, channelNumber;
    QString customHeader = SENSARA_EVENT_NAME_FOR_CHANNEL_SWITCH +
                           CUSTOM_HEADER_SEPARATOR + currentTime;

    if (LoggingServiceEnums::STATE_DISCONNECTED == m_networkStatus)
    {
        qDebug() << Q_FUNC_INFO << "Logging service is in STATE_DISCONNECTED. Skipping upload.";
        // aborting upload
        cleanupResources();
        return;
    }
    else if (!m_uploadToSensaraBackend)
    {
        qDebug() << Q_FUNC_INFO << "Either hostname, client key or token is not sent! Skipping upload.";
        // aborting upload
        cleanupResources();
        return;
    }

    // Start heartbeat timer, if not already started, when SWITCH IN event is received.
    if ((NULL == m_heartbeatEventTimer) || !m_heartbeatEventTimer->isActive())
    {
        qDebug() << Q_FUNC_INFO << "Heartbeat timer has not been started yet! Starting it now...";
        startHeartbeatTimer();
    }

    if (eventPayload.isEmpty())
    {
        qDebug() << Q_FUNC_INFO << "eventPayload is empty! "
                 << "Not logging anything. Returning.";
        return;
    }

    channelName = getFieldValue(eventPayload, "serviceName");
    channelNumber = getFieldValue(eventPayload, "lcn");

    if ((channelName.isNull() || channelName.isEmpty()) ||
        (channelNumber.isNull() || channelNumber.isEmpty()))
    {
        qDebug() << Q_FUNC_INFO << "Either channel name or lcn is empty/NULL!"
                 << "Not logging anything. Returning.";
        return;
    }

    if (!((channelName == m_channelName) && (channelNumber == m_channelNumber)))
    {
        qDebug() << Q_FUNC_INFO << "channel name and lcn DO NOT match the eventPayload! "
                 << "Setting referrer as \"Custom\"";
        m_channelReferrer = "Custom";
        m_channelName = channelName;
        m_channelNumber = channelNumber;
    }
    else
    {
        qDebug() << Q_FUNC_INFO << "stored channel name and lcn match the eventPayload! "
                << "Using stored referrer.";
    }

    qDebug() << Q_FUNC_INFO
             << "Preparing request payload for SWITCH IN event - channel name:["
             << m_channelName << "], referrer:[" << m_channelReferrer << "]";

    // Form the query payload as key-value pairs.
    QUrlQuery queryPayload;

    // Add channel name.
    queryPayload.addQueryItem("channel_name", m_channelName);

    // Add referrer.
    queryPayload.addQueryItem("referrer", m_channelReferrer);

    // Add timestamp.
    queryPayload.addQueryItem("timestamp", currentTime);

    QString payloadStr = queryPayload.query(QUrl::FullyEncoded);

    QString url = m_hostnameForSensaraBackend + SENSARA_CHANNEL_SWITCH_ENDPOINT;

    // Create a copy of the payload in JSON format for retry and local server upload.
    QJsonObject switchInPayloadObj;

    switchInPayloadObj.insert("queryPayload", payloadStr);
    if (m_uploadToLocalServer)
    {
        switchInPayloadObj.insert("event", SENSARA_EVENT_NAME_FOR_CHANNEL_SWITCH);
        switchInPayloadObj.insert("channel_name", m_channelName);
        switchInPayloadObj.insert("referrer", m_channelReferrer);
        switchInPayloadObj.insert("timestamp", currentTime);
        switchInPayloadObj.insert("x-client-key", m_clientKey);
        switchInPayloadObj.insert("authorization", m_authToken);
        switchInPayloadObj.insert("url", url);
    }

    // Do a HTTPS POST of the SWITCH IN event to Sensara backend.
    qDebug() << Q_FUNC_INFO
             << "Uploading SWITCH IN event using HTTPS POST to SENSARA...";

    QNetworkRequest request(QUrl(url, QUrl::TolerantMode));
    // Sensara expects "x-www-form-urlencoded" as the content-type header
    // as simple text/ASCII data is being sent.
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");
    request.setRawHeader(QByteArray("Accept"), QByteArray("application/json"));
    request.setRawHeader(QByteArray("Authorization"), m_authToken.toUtf8());
    request.setRawHeader(QByteArray("X-Client-Key"), m_clientKey.toUtf8());

    // Add custom Synamedia header for tracking payload when parsing the response.
    request.setRawHeader(QByteArray(SYNAMEDIA_CUSTOM_HEADER_NAME), customHeader.toUtf8());

    // Add payload to retry map.
    m_retryPayloadMap[customHeader] = switchInPayloadObj;

    QNetworkReply *reply = m_networkManager->post(request, payloadStr.toUtf8());
    connect(reply, SIGNAL(finished()), this, SLOT(onEventUploadFinished()));

    if (reply && !m_ignoreSslErrors.isEmpty())
    {
        reply->ignoreSslErrors(m_ignoreSslErrors);
    }

    qDebug() << Q_FUNC_INFO << "Resetting channel referrer to \"Custom\"...";
    m_channelReferrer = "Custom";
}

void SensaraLoggingProxy::createSwitchOutEvent(QString currentTime) {

    qDebug() << Q_FUNC_INFO;

    QString customHeader = SENSARA_EVENT_NAME_FOR_SWITCH_OUT +
                           CUSTOM_HEADER_SEPARATOR + currentTime;

    if (LoggingServiceEnums::STATE_DISCONNECTED == m_networkStatus)
    {
        qDebug() << Q_FUNC_INFO << "Logging service is in STATE_DISCONNECTED. Skipping upload.";
        // aborting upload
        cleanupResources();
        return;
    }
    else if (!m_uploadToSensaraBackend)
    {
        qDebug() << Q_FUNC_INFO << "Either hostname, client key or token is not sent! Skipping upload.";
        // aborting upload
        cleanupResources();
        return;
    }

    // Stop heartbeat timer when SWITCH OUT event is received.
    if (m_heartbeatEventTimer)
    {
        qDebug() << Q_FUNC_INFO << "SWITCH OUT received! Stopping heartbeat timer...";
        stopHeartbeatTimer();
    }

    // empty request payload for Switch Out.
    QString payloadStr;

    QString url = m_hostnameForSensaraBackend + SENSARA_SWITCH_OUT_ENDPOINT;

    // Create a copy of the payload in JSON format for retry and local server upload.
    QJsonObject switchOutPayloadObj;

    switchOutPayloadObj.insert("queryPayload", payloadStr);
    if (m_uploadToLocalServer)
    {
        switchOutPayloadObj.insert("event", SENSARA_EVENT_NAME_FOR_SWITCH_OUT);
        switchOutPayloadObj.insert("timestamp", currentTime);
        switchOutPayloadObj.insert("x-client-key", m_clientKey);
        switchOutPayloadObj.insert("authorization", m_authToken);
        switchOutPayloadObj.insert("url", url);
    }

    // Do a HTTPS POST of the SWITCH OUT event to Sensara backend.
    qDebug() << Q_FUNC_INFO
             << "Uploading SWITCH OUT event using HTTPS POST to SENSARA...";

    QNetworkRequest request(QUrl(url, QUrl::TolerantMode));
    request.setRawHeader(QByteArray("Accept"), QByteArray("application/json"));
    request.setRawHeader(QByteArray("Authorization"), m_authToken.toUtf8());
    request.setRawHeader(QByteArray("X-Client-Key"), m_clientKey.toUtf8());

    // Add custom Synamedia header for tracking payload when parsing the response.
    request.setRawHeader(QByteArray(SYNAMEDIA_CUSTOM_HEADER_NAME), customHeader.toUtf8());

    // Add payload to retry map.
    m_retryPayloadMap[customHeader] = switchOutPayloadObj;

    QNetworkReply *reply = m_networkManager->post(request, payloadStr.toUtf8());
    connect(reply, SIGNAL(finished()), this, SLOT(onEventUploadFinished()));

    if (reply && !m_ignoreSslErrors.isEmpty())
    {
        reply->ignoreSslErrors(m_ignoreSslErrors);
    }
}

void SensaraLoggingProxy::createFavAddedEvent(QString eventPayload,
                                              QString currentTime) {

    qDebug() << Q_FUNC_INFO;

    QString channelName, channelNumber;
    QString customHeader = SENSARA_EVENT_NAME_FOR_ADD_FAV +
                           CUSTOM_HEADER_SEPARATOR + currentTime;

    if (LoggingServiceEnums::STATE_DISCONNECTED == m_networkStatus)
    {
        qDebug() << Q_FUNC_INFO << "Logging service is in STATE_DISCONNECTED. Skipping upload.";
        // aborting upload
        cleanupResources();
        return;
    }
    else if (!m_uploadToSensaraBackend)
    {
        qDebug() << Q_FUNC_INFO << "Either hostname, client key or token is not sent! Skipping upload.";
        // aborting upload
        cleanupResources();
        return;
    }

    if (eventPayload.isEmpty())
    {
        qDebug() << Q_FUNC_INFO << "eventPayload is empty! "
                 << "Not logging anything. Returning.";
        return;
    }

    channelName = getFieldValue(eventPayload, "serviceName");

    if (channelName.isNull() || channelName.isEmpty())
    {
        qDebug() << Q_FUNC_INFO << "Channel name is empty/NULL!"
                 << "Not logging anything. Returning.";
        return;
    }

    channelNumber = getFieldValue(eventPayload, "lcn");

    if (channelNumber.isNull() || channelNumber.isEmpty())
    {
        qDebug() << Q_FUNC_INFO << "Channel number is empty/NULL!"
                 << "Not logging anything. Returning.";
        return;
    }

    qDebug() << Q_FUNC_INFO
             << "Preparing request payload for FAVOURITE ADDED event - "
             << "channel name:[" << channelName << "] lcn:[" << channelNumber << "]";

    // Form the query payload as key-value pairs.
    QUrlQuery queryPayload;

    // Add item type.
    queryPayload.addQueryItem("item_type", SENSARA_ITEM_TYPE_FOR_FAV_EVENTS);

    // Add item id.
    queryPayload.addQueryItem("item_id", channelName);

    QString payloadStr = queryPayload.query(QUrl::FullyEncoded);

    QString url = m_hostnameForSensaraBackend + SENSARA_FAV_EVENTS_ENDPOINT;

    // Create a copy of the payload in JSON format for retry and local server upload.
    QJsonObject favAddedPayloadObj;

    favAddedPayloadObj.insert("queryPayload", payloadStr);
    if (m_uploadToLocalServer)
    {
        favAddedPayloadObj.insert("event", SENSARA_EVENT_NAME_FOR_ADD_FAV);
        favAddedPayloadObj.insert("item_type", SENSARA_ITEM_TYPE_FOR_FAV_EVENTS);
        favAddedPayloadObj.insert("item_id", channelName);
        favAddedPayloadObj.insert("timestamp", currentTime);
        favAddedPayloadObj.insert("x-client-key", m_clientKey);
        favAddedPayloadObj.insert("authorization", m_authToken);
        favAddedPayloadObj.insert("url", url);
    }

    // Do a HTTPS POST of the FAV ADDED event to Sensara backend.
    qDebug() << Q_FUNC_INFO
             << "Uploading FAV ADDED event using HTTPS POST to SENSARA...";

    QNetworkRequest request(QUrl(url, QUrl::TolerantMode));
    request.setRawHeader(QByteArray("Accept"), QByteArray("application/json"));
    request.setRawHeader(QByteArray("Authorization"), m_authToken.toUtf8());
    request.setRawHeader(QByteArray("X-Client-Key"), m_clientKey.toUtf8());

    // Add custom Synamedia header for tracking payload when parsing the response.
    request.setRawHeader(QByteArray(SYNAMEDIA_CUSTOM_HEADER_NAME), customHeader.toUtf8());

    // Add payload to retry map.
    m_retryPayloadMap[customHeader] = favAddedPayloadObj;

    QNetworkReply *reply = m_networkManager->post(request, payloadStr.toUtf8());
    connect(reply, SIGNAL(finished()), this, SLOT(onEventUploadFinished()));

    if (reply && !m_ignoreSslErrors.isEmpty())
    {
        reply->ignoreSslErrors(m_ignoreSslErrors);
    }
}

void SensaraLoggingProxy::createFavDeletedEvent(QString eventPayload,
                                              QString currentTime) {

    qDebug() << Q_FUNC_INFO;

    QString channelName, channelNumber;
    QString customHeader = SENSARA_EVENT_NAME_FOR_DEL_FAV +
                           CUSTOM_HEADER_SEPARATOR + currentTime;

    if (LoggingServiceEnums::STATE_DISCONNECTED == m_networkStatus)
    {
        qDebug() << Q_FUNC_INFO << "Logging service is in STATE_DISCONNECTED. Skipping upload.";
        // aborting upload
        cleanupResources();
        return;
    }
    else if (!m_uploadToSensaraBackend)
    {
        qDebug() << Q_FUNC_INFO << "Either hostname, client key or token is not sent! Skipping upload.";
        // aborting upload
        cleanupResources();
        return;
    }

    if (eventPayload.isEmpty())
    {
        qDebug() << Q_FUNC_INFO << "eventPayload is empty! "
                 << "Not logging anything. Returning.";
        return;
    }

    channelName = getFieldValue(eventPayload, "serviceName");

    if (channelName.isNull() || channelName.isEmpty())
    {
        qDebug() << Q_FUNC_INFO << "Channel name is empty/NULL!"
                 << "Not logging anything. Returning.";
        return;
    }

    channelNumber = getFieldValue(eventPayload, "lcn");

    if (channelNumber.isNull() || channelNumber.isEmpty())
    {
        qDebug() << Q_FUNC_INFO << "Channel number is empty/NULL!"
                 << "Not logging anything. Returning.";
        return;
    }

    qDebug() << Q_FUNC_INFO
             << "Preparing request payload for FAVOURITE DELETED event - "
             << "channel name:[" << channelName << "] lcn:[" << channelNumber << "]";

    // Form the query payload as key-value pairs.
    QUrlQuery queryPayload;

    // Add item type.
    queryPayload.addQueryItem("item_type", SENSARA_ITEM_TYPE_FOR_FAV_EVENTS);

    // Add item id.
    queryPayload.addQueryItem("item_id", channelName);

    /* For DELETE FAV, the same endpoint as ADD FAV is used with the exception
     * of the "method" field in the request body.
     * "method" : "DEL" is included for the DELETE FAV payload.
     */
    queryPayload.addQueryItem("method", SENSARA_METHOD_VALUE_FOR_DEL_FAV_EVENT);

    QString payloadStr = queryPayload.query(QUrl::FullyEncoded);

    QString url = m_hostnameForSensaraBackend + SENSARA_FAV_EVENTS_ENDPOINT;

    // Create a copy of the payload in JSON format for retry and local server upload.
    QJsonObject favDeletedPayloadObj;

    favDeletedPayloadObj.insert("queryPayload", payloadStr);
    if (m_uploadToLocalServer)
    {
        favDeletedPayloadObj.insert("event", SENSARA_EVENT_NAME_FOR_DEL_FAV);
        favDeletedPayloadObj.insert("item_type", SENSARA_ITEM_TYPE_FOR_FAV_EVENTS);
        favDeletedPayloadObj.insert("item_id", channelName);
        favDeletedPayloadObj.insert("method", SENSARA_METHOD_VALUE_FOR_DEL_FAV_EVENT);
        favDeletedPayloadObj.insert("timestamp", currentTime);
        favDeletedPayloadObj.insert("x-client-key", m_clientKey);
        favDeletedPayloadObj.insert("authorization", m_authToken);
        favDeletedPayloadObj.insert("url", url);
    }

    // Do a HTTPS POST of the FAV DELETED event to Sensara backend.
    qDebug() << Q_FUNC_INFO
             << "Uploading FAV DELETED event using HTTPS POST to SENSARA...";

    QNetworkRequest request(QUrl(url, QUrl::TolerantMode));
    request.setRawHeader(QByteArray("Accept"), QByteArray("application/json"));
    request.setRawHeader(QByteArray("Authorization"), m_authToken.toUtf8());
    request.setRawHeader(QByteArray("X-Client-Key"), m_clientKey.toUtf8());

    // Add custom Synamedia header for tracking payload when parsing the response.
    request.setRawHeader(QByteArray(SYNAMEDIA_CUSTOM_HEADER_NAME), customHeader.toUtf8());

    // Add payload to retry map.
    m_retryPayloadMap[customHeader] = favDeletedPayloadObj;

    QNetworkReply *reply = m_networkManager->post(request, payloadStr.toUtf8());
    connect(reply, SIGNAL(finished()), this, SLOT(onEventUploadFinished()));

    if (reply && !m_ignoreSslErrors.isEmpty())
    {
        reply->ignoreSslErrors(m_ignoreSslErrors);
    }
}

void SensaraLoggingProxy::createHeartbeatEvent() {

    qDebug() << Q_FUNC_INFO;

    // capture current time in ISO 8601 format.
    QString currentTime =
            QDateTime::currentDateTimeUtc().toString("yyyy-MM-dd'T'hh:mm:ssZ");

    QString customHeader = SENSARA_EVENT_NAME_FOR_HEARTBEAT +
                           CUSTOM_HEADER_SEPARATOR + currentTime;

    if (LoggingServiceEnums::STATE_DISCONNECTED == m_networkStatus)
    {
        qDebug() << Q_FUNC_INFO << "Logging service is in STATE_DISCONNECTED. Skipping upload.";
        // aborting upload
        cleanupResources();
        return;
    }
    else if (!m_uploadToSensaraBackend)
    {
        qDebug() << Q_FUNC_INFO << "Either hostname, client key or token is not sent! Skipping upload.";
        // aborting upload
        cleanupResources();
        return;
    }

    // empty request payload for Heartbeat.
    QString payloadStr;

    QString url = m_hostnameForSensaraBackend + SENSARA_HEARTBEAT_ENDPOINT;

    // Create a copy of the payload in JSON format for retry and local server upload.
    QJsonObject heartbeatPayloadObj;

    heartbeatPayloadObj.insert("queryPayload", payloadStr);
    if (m_uploadToLocalServer)
    {
        heartbeatPayloadObj.insert("event", SENSARA_EVENT_NAME_FOR_HEARTBEAT);
        heartbeatPayloadObj.insert("timestamp", currentTime);
        heartbeatPayloadObj.insert("x-client-key", m_clientKey);
        heartbeatPayloadObj.insert("authorization", m_authToken);
        heartbeatPayloadObj.insert("url", url);
    }

    // Do a HTTPS POST of the HEARTBEAT event to Sensara backend.
    qDebug() << Q_FUNC_INFO
             << "Uploading HEARTBEAT event using HTTPS POST to SENSARA...";

    QNetworkRequest request(QUrl(url, QUrl::TolerantMode));
    request.setRawHeader(QByteArray("Accept"), QByteArray("application/json"));
    request.setRawHeader(QByteArray("Authorization"), m_authToken.toUtf8());
    request.setRawHeader(QByteArray("X-Client-Key"), m_clientKey.toUtf8());

    // Add custom Synamedia header for tracking payload when parsing the response.
    request.setRawHeader(QByteArray(SYNAMEDIA_CUSTOM_HEADER_NAME), customHeader.toUtf8());

    // Add payload to retry map.
    m_retryPayloadMap[customHeader] = heartbeatPayloadObj;

    QNetworkReply *reply = m_networkManager->post(request, payloadStr.toUtf8());
    connect(reply, SIGNAL(finished()), this, SLOT(onEventUploadFinished()));

    if (reply && !m_ignoreSslErrors.isEmpty())
    {
        reply->ignoreSslErrors(m_ignoreSslErrors);
    }
}

void SensaraLoggingProxy::attemptRetry(QString customHeader) {

    qDebug() << Q_FUNC_INFO << "customHeader: [" << customHeader << "]";

    if (LoggingServiceEnums::STATE_DISCONNECTED == m_networkStatus)
    {
        qDebug() << Q_FUNC_INFO << "Logging service is in STATE_DISCONNECTED. Skipping upload.";

        // aborting upload - remove concerned payload from retry maps.
        cleanupRetryMaps(customHeader, false);
        cleanupResources();
        return;
    }
    else if (!m_uploadToSensaraBackend)
    {
        qDebug() << Q_FUNC_INFO << "Either hostname, client key or token is not sent! Skipping upload.";

        // aborting upload - remove concerned payload from retry maps.
        cleanupRetryMaps(customHeader, false);
        cleanupResources();
        return;
    }

    retryEventData* retryEventDataPtr = fetchRetryEventData(customHeader);

    if (NULL == retryEventDataPtr)
    {
        qDebug() << Q_FUNC_INFO << "Retry event data could not be parsed properly! Returning.";

        // aborting upload - remove concerned payload from retry maps.
        cleanupRetryMaps(customHeader, false);
        cleanupResources();
        return;
    }

    QString payloadStr = retryEventDataPtr->payloadStr;
    QString url = m_hostnameForSensaraBackend + retryEventDataPtr->eventEndpoint;

    QNetworkRequest request(QUrl(url, QUrl::TolerantMode));
    request.setRawHeader(QByteArray("Accept"), QByteArray("application/json"));
    request.setRawHeader(QByteArray("Authorization"), m_authToken.toUtf8());
    request.setRawHeader(QByteArray("X-Client-Key"), m_clientKey.toUtf8());

    // Add custom Synamedia header for tracking payload when parsing the response.
    request.setRawHeader(QByteArray(SYNAMEDIA_CUSTOM_HEADER_NAME), customHeader.toUtf8());

    qDebug() << Q_FUNC_INFO
             << "Retrying " << retryEventDataPtr->eventName << " event with payload ["
             << payloadStr << "] using HTTPS POST to SENSARA."
             << "Header is: [" << customHeader << "]";

    QNetworkReply *reply = m_networkManager->post(request, payloadStr.toUtf8());
    connect(reply, SIGNAL(finished()), this, SLOT(onEventUploadFinished()));

    if (reply && !m_ignoreSslErrors.isEmpty())
    {
        reply->ignoreSslErrors(m_ignoreSslErrors);
    }

    // free retryEventDataPtr allocated in fetchRetryEventData().
    delete retryEventDataPtr;
}

void SensaraLoggingProxy::onEventUploadFinished(void) {

    // get the response
    QNetworkReply *reply = (QNetworkReply *)sender();
    QString data = (QString) reply->readAll();

    qDebug() << Q_FUNC_INFO << "Response after Sensara event upload: " << data;

    if (reply->error() > 0)
    {
        qDebug() << Q_FUNC_INFO << "Error occured: " << reply->error() << " : "
            << reply->errorString();
    }

    QNetworkRequest request = reply->request();
    QByteArray customHeader = request.rawHeader(SYNAMEDIA_CUSTOM_HEADER_NAME);

    switch (reply->error())
    {
        case QNetworkReply::NoError:
        {
            qDebug() << Q_FUNC_INFO << "NO ERROR" << endl;

            /* UPLOAD TO LOCAL S3 BUCKET WHEN EVENT UPLOAD SUCCEEDS.
             * The intention is to upload only the payloads of the succeeded
             * requests to the local server.
             */
            if (m_uploadToLocalServer)
            {
                uploadToLocalServer(customHeader);
            }
            else
            {
                qDebug() << Q_FUNC_INFO << "LOCAL_UPLOAD:: Not uploading to local server!";
            }

            // Remove concerned entry from both retry maps as upload has succeeded.
            qDebug() << Q_FUNC_INFO << "Upload succeeded!";
            cleanupRetryMaps(QString(customHeader), true);
        }
        break;

        default:
        case QNetworkReply::TimeoutError :
        case QNetworkReply::HostNotFoundError :
        {
            qDebug() << Q_FUNC_INFO << "NETWORK REPLY ERROR";

            QString eventName = QString(customHeader).split(
                CUSTOM_HEADER_SEPARATOR, QString::SkipEmptyParts)[0];

            // Parse HTTP status code to see if query needs to be retried.
            QVariant errorCodeVal = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute);
            qint32 errorCode = 0;

            if (!errorCodeVal.isNull() && errorCodeVal.isValid())
            {
                errorCode = errorCodeVal.toInt();
                qDebug() << Q_FUNC_INFO << "ERROR CODE: [" << errorCode << "]";
                if (m_uploadToLocalServer)
                {
                    uploadErrToLocalServer(eventName, errorCode, reply->errorString());
                }
            }
            else
            {
                qDebug() << Q_FUNC_INFO << "Error code not valid!";
            }

            /* Retry is required only when http status code is
             * 429 (Too Many Requests) or 5xx (server errors).
             * 429 code must be ignored for heartbeat and considered for other events.
             */
            if ((errorCode == HTTP_STATUS_429 &&
                    m_eventStringToEnumMap[eventName] != SensaraEvents::HEARTBEAT) ||
                 errorCode >= HTTP_STATUS_500)
            {
                qDebug() << Q_FUNC_INFO << "VALID ERROR SEEN! MUST RETRY UPLOAD!!!";
            }
            else
            {
                // Remove concerned entry from both retry maps as retry is not needed.
                qDebug() << Q_FUNC_INFO << "Retry not needed since err code is [" << errorCode
                         << "]. Abandoning upload!";
                cleanupRetryMaps(QString(customHeader), false);

                return;
            }

            /* If upload for this payload has failed for the very first time,
             * add an entry to retry counter map using the unique custom header as key.
             * The counter is incremented for every successive retry attempt.
             * Number of retry attempts are defined by SENSARA_MAX_NUMBER_OF_RETRY_ATTEMPTS.
             * If this limit is met, abandon retry and clean the concerned maps accordingly.
             */
            if (!m_retryCounterMap.contains(customHeader))
            {
                m_retryCounterMap[customHeader] = 1;
                triggerRetryTimer(customHeader);
            }
            else
            {
                // limit met.
                if (m_retryCounterMap[customHeader] == SENSARA_MAX_NUMBER_OF_RETRY_ATTEMPTS)
                {
                    qDebug() << Q_FUNC_INFO << "All retry attempts exhausted!"
                             << "Abandoning upload for [" << customHeader << "]";

                    // Remove concerned payloads from maps.
                    cleanupRetryMaps(QString(customHeader), false);
                    cleanupResources();
                }
                else
                {
                    // Increment retry counter and trigger retry timer.
                    m_retryCounterMap[customHeader]++;
                    triggerRetryTimer(customHeader);

                }
            }
        }
        break;
    }

    reply->deleteLater(); // prevent memory leak
}

void SensaraLoggingProxy::uploadToLocalServer(QByteArray customHeader) {

    QJsonObject eventPayloadObj;

    if (customHeader.isEmpty())
    {
        qDebug() << Q_FUNC_INFO << "LOCAL_UPLOAD:: customHeader sent is empty! Returning.";
        return;
    }

    if (!m_retryPayloadMap.contains(customHeader))
    {
        qDebug() << Q_FUNC_INFO << "LOCAL_UPLOAD:: [" << customHeader
                 << "] key is not found in retry payload map! Nothing to upload!";
        return;
    }

    eventPayloadObj = m_retryPayloadMap[customHeader];

    qDebug() << Q_FUNC_INFO << "LOCAL_UPLOAD:: Adding retry count to local upload obj.";
    eventPayloadObj["retryAttempt"] = m_retryCounterMap[customHeader];

    qDebug() << Q_FUNC_INFO << "LOCAL_UPLOAD:: Uploading to local S3 bucket."
             << "Check bucket in 5 mins...";

    QJsonObject localUploadJsonObj;
    QJsonArray localUploadJsonArray;

    localUploadJsonArray.push_back(eventPayloadObj);

    localUploadJsonObj["sensaraEvents"] = localUploadJsonArray;
    QJsonDocument localUploadDoc(localUploadJsonObj);

    QNetworkRequest testRequest(m_uploadUrlForLocalServer);
    testRequest.setHeader(QNetworkRequest::ContentTypeHeader,
                                                   "application/json");

    /* Do a HTTPS POST of a compacted version of the JSON object
     * to local URL which will forward logs to S3 bucket.
     */
    qDebug() << Q_FUNC_INFO << "Doing an HTTPS POST to ["
             << m_uploadUrlForLocalServer << "]...";
    m_networkManager->post(testRequest, localUploadDoc.toJson(QJsonDocument::Compact));
}

void SensaraLoggingProxy::uploadErrToLocalServer(QString eventName,
                                    qint32 errorCode, QString errorString) {

    QJsonObject errObj;
    // capture current time in ISO 8601 format.
    QString currentTime =
            QDateTime::currentDateTimeUtc().toString("yyyy-MM-dd'T'hh:mm:ssZ");

    if ((eventName.isNull() || errorString.isNull())
        || (eventName.isEmpty() || errorString.isEmpty()))
    {
        qDebug() << Q_FUNC_INFO << "LOCAL_ERR_UPLOAD:: invalid info sent! Returning.";
        return;
    }

    errObj.insert("eventName", eventName);
    errObj.insert("errorCode", errorCode);
    errObj.insert("errorString", errorString);
    errObj.insert("timestamp", currentTime);
    errObj.insert("x-client-key", m_clientKey);
    errObj.insert("authorization", m_authToken);

    qDebug() << Q_FUNC_INFO << "LOCAL_UPLOAD:: Uploading to local S3 bucket."
             << "Check bucket in 5 mins...";

    QJsonObject localUploadJsonObj;
    QJsonArray localUploadJsonArray;

    localUploadJsonArray.push_back(errObj);

    localUploadJsonObj["sensaraEvents"] = localUploadJsonArray;
    QJsonDocument localUploadDoc(localUploadJsonObj);

    QNetworkRequest testRequest(m_uploadUrlForLocalServer);
    testRequest.setHeader(QNetworkRequest::ContentTypeHeader,
                                                   "application/json");

    /* Do a HTTPS POST of a compacted version of the JSON object
     * to local URL which will forward logs to S3 bucket.
     */
    qDebug() << Q_FUNC_INFO << "Doing an HTTPS POST to ["
             << m_uploadUrlForLocalServer << "]...";
    m_networkManager->post(testRequest, localUploadDoc.toJson(QJsonDocument::Compact));
}

void SensaraLoggingProxy::cleanupRetryMaps(QString customHeader,
                                           bool attemptSucceeded) {

    qDebug() << Q_FUNC_INFO << "Removing [" << customHeader
             << "] key from retry payload map!";
    m_retryPayloadMap.remove(customHeader);

    if (m_retryCounterMap.contains(customHeader))
    {
        if (attemptSucceeded)
            qDebug() << Q_FUNC_INFO << "Retry has succeeded on attempt no. ["
                 << m_retryCounterMap[customHeader] << "]!";

        qDebug() << Q_FUNC_INFO << "Removing entry from counter map.";
        m_retryCounterMap.remove(customHeader);
    }
}

void SensaraLoggingProxy::cleanupResources() {

    qDebug() << Q_FUNC_INFO << ": start";

    qDebug() << Q_FUNC_INFO << ": end";
}

