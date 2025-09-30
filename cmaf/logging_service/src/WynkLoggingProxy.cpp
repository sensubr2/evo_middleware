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
*  File Name           :  WynkLoggingProxy.cpp
*  Author              :  Rajath Pai
*  Originated          :  04/03/21
*
*  Description         :  This class is responsible for formatting, processing
*                         and uploading the logs to the Wynk backend.
*
******************************************************************************/

#include <iostream>
#include <QtNetwork/QNetworkAccessManager>
#include <QtNetwork/QHttpMultiPart>
#include <QtNetwork/QNetworkReply>

#include "LoggingService.h"
#include "WynkLoggingProxy.h"

// to report "device_boot_complete" event the first time that box goes to CONNECTED mode.
static bool deviceBootCompleted;

// to store is_registered log information with condition !(uid.isNullOrEmpty() || token.isNullOrEmpty())
static QString isRegistered = "false";

// to control when "device_boot_complete" event must be sent.
static QString deviceBootCompleteUploadStatus = "NOT_SENT";

WynkLoggingProxy* WynkLoggingProxy::GetInstance(QObject *parent) {

    static WynkLoggingProxy* m_pInstance;

    if (!m_pInstance)
    {
        m_pInstance = new WynkLoggingProxy(parent);
    }
    return m_pInstance;
}

WynkLoggingProxy::WynkLoggingProxy(QObject *parent) :
                             QObject(parent),
                             m_networkStatus(LoggingServiceEnums::STATE_IDLE),
                             m_uploadToLocalServer(false),
                             m_nonCriticalLogUploadTimer(NULL) {

    qDebug() << Q_FUNC_INFO;

    // Connect to signals on parent object.
    LoggingService* serviceObj = qobject_cast<LoggingService*>(this->parent());

    connect(serviceObj, SIGNAL(deviceInfoJsonConstructed(const QByteArray&)),
            this, SLOT(processDeviceInfoJson(const QByteArray&)));

    connect(serviceObj, SIGNAL(networkStatusChanged(const QString&)),
            this, SLOT(onConnectionStatusChanged (const QString&)));

    connect(serviceObj, SIGNAL(logReceived(const QString&, const QString&, const qint32&, const QString&)),
            this, SLOT(logReceivedSlot(const QString&, const QString&, const qint32&, const QString&)));

    // Re-use QNetworkAccessManager instance from LoggingService.
    m_networkManager = serviceObj->getNetworkManagerInstance();
    m_ignoreSslErrors = serviceObj->getIgnoredSSLErrorList();
}

WynkLoggingProxy::~WynkLoggingProxy() {

    qDebug() << Q_FUNC_INFO;

    if (m_networkManager)
    {
        m_networkManager = NULL;
    }

    if (m_nonCriticalLogUploadTimer)
    {
        disconnect(m_nonCriticalLogUploadTimer, SIGNAL(timeout()),
                   this, SLOT(uploadNonCriticalEvents()));
        delete m_nonCriticalLogUploadTimer;
        m_nonCriticalLogUploadTimer = NULL;
    }
}

void WynkLoggingProxy::processProxyConfiguration(QJsonObject& loggingConfigurationsObj) {

    qDebug() << Q_FUNC_INFO;

    QJsonValue wynkConfigVal = loggingConfigurationsObj.value("Wynk");
    if (!wynkConfigVal.isObject())
    {
        qDebug() << Q_FUNC_INFO << "Wynk config object has wrong schema!";
        return;
    }
    QJsonObject wynkConfigObj = wynkConfigVal.toObject();
    if (wynkConfigObj.isEmpty())
    {
        qDebug() << Q_FUNC_INFO << "Wynk config object is empty!";
        return;
    }
    qDebug() << Q_FUNC_INFO << "Wynk config obj: " << wynkConfigObj;

    QVariantMap wynkConfigMap = wynkConfigObj.toVariantMap();

    m_eventList = wynkConfigMap["eventList"].toStringList();
    if (m_eventList.isEmpty())
    {
        qDebug() << Q_FUNC_INFO << "Event List is empty!";
    }
    qDebug() << Q_FUNC_INFO << "Event List :" << m_eventList;
}

void WynkLoggingProxy::create() {
     qDebug() << Q_FUNC_INFO;

    /* Non-critical events need to be sent every 2 minutes.
     * The timer interval is sent from client in the Wynk TP
     * token object.
     */
    m_nonCriticalLogUploadTimer = new QTimer(this);
    m_nonCriticalLogUploadTimer->setSingleShot(false);

    connect(m_nonCriticalLogUploadTimer, SIGNAL(timeout()),
            this, SLOT(uploadNonCriticalEvents()));

    /* In order to upload to a local S3 bucket alongside Wynk,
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
    m_eventStringToEnumMap.insert("screen_visible", WynkEvents::TAB_CLICK);
    m_eventStringToEnumMap.insert("asset_click", WynkEvents::ASSET_CLICK);
    m_eventStringToEnumMap.insert("app_click", WynkEvents::APP_CLICK);
    m_eventStringToEnumMap.insert("popup_visible", WynkEvents::POPUP_VISIBLE);
    m_eventStringToEnumMap.insert("payment_callback", WynkEvents::PAYMENT_CALLBACK);
    m_eventStringToEnumMap.insert("stream_url_error", WynkEvents::STREAM_URL_ERROR);

    m_eventStringToEnumMap.insert("PLAY_START_EX", WynkEvents::PLAY_START);
    m_eventStringToEnumMap.insert("FORWARD_EX", WynkEvents::PLAY_FORWARD);
    m_eventStringToEnumMap.insert("REWIND_EX", WynkEvents::PLAY_REWIND);
    m_eventStringToEnumMap.insert("PAUSE_EX", WynkEvents::PLAY_PAUSE);
    m_eventStringToEnumMap.insert("RESUME", WynkEvents::PLAY_RESUME);
    m_eventStringToEnumMap.insert("STOP_EX", WynkEvents::PLAY_STOP);
    m_eventStringToEnumMap.insert("ERROR_EX", WynkEvents::PLAY_ERROR);
}

void WynkLoggingProxy::destroy(void) {
    qDebug() << Q_FUNC_INFO;

    cleanupResources();
}

void WynkLoggingProxy::processDeviceInfoJson(const QByteArray& deviceInfoJson) {

    qDebug() << Q_FUNC_INFO << "deviceInfo obj received!";

    QJsonObject deviceInfoObj;
    QJsonValue operatingSystemName, operatingSystemVersion;
    QJsonParseError err;
    err.error = QJsonParseError::NoError;
    QJsonDocument deviceInfoDoc = QJsonDocument::fromJson(deviceInfoJson, &err);

    if (err.error != QJsonParseError::NoError)
    {
        qWarning() << Q_FUNC_INFO << "Unable to parse json " << err.errorString();
        goto errorHandler;
    }

    deviceInfoObj = deviceInfoDoc.object();

    // Parse and store operatingSystemName.
    operatingSystemName = deviceInfoObj["operatingSystemName"];
    if (!operatingSystemName.isNull() && operatingSystemName.isString())
    {
        qDebug() << Q_FUNC_INFO << "operatingSystemName parsed! Adding to base schema!" << operatingSystemName;
        // Adding os name to base schema.
        m_baseSchemaObj["os"] = operatingSystemName;
    }

    // Parse and store operatingSystemVersion.
    operatingSystemVersion = deviceInfoObj["operatingSystemVersion"];
    if (!operatingSystemVersion.isNull() && operatingSystemVersion.isString())
    {
        qDebug() << Q_FUNC_INFO << "operatingSystemVersion parsed! Adding to base schema!" << operatingSystemVersion;
        // Adding os version to base schema.
        m_baseSchemaObj["ov"] = operatingSystemVersion;
    }

    // Construct the rest of base schema object.
    generateBaseSchema();

    errorHandler:
    disconnect(parent(), SIGNAL(deviceInfoJsonConstructed(const QByteArray&)),
               this, SLOT(processDeviceInfoJson(const QByteArray&)));
}

void WynkLoggingProxy::logReceivedSlot(const QString &category,
                                const QString &event,
                                const qint32 &level,
                                const QString &msg) {

    qDebug() << Q_FUNC_INFO << "EVENT::" << event << " MSG: " << msg;

    Q_UNUSED(category);
    Q_UNUSED(level);

    if (!m_eventList.contains(event))
    {
        qDebug() << Q_FUNC_INFO << event << "is not relevant for Wynk! Skipping.";
        return;
    }

    // capture epoch time (in UTC/ms) for player event.
    qint64 eventTs = QDateTime::currentMSecsSinceEpoch();

    switch(m_eventStringToEnumMap[event])
    {
        // play start
        case WynkEvents::PLAY_START:
            {
                qDebug() << Q_FUNC_INFO << "Play start event received!";
                createPlayerStartEvent(msg, eventTs);
            }
            break;

        // play pause
        case WynkEvents::PLAY_PAUSE:
            {
                qDebug() << Q_FUNC_INFO << "Play pause event received!";
                createPlayerPauseEvent(msg, eventTs);
            }
            break;

        // play resume
        case WynkEvents::PLAY_RESUME:
            {
                qDebug() << Q_FUNC_INFO << "Play resume event received!";
                QString contentId = getFieldValue(msg, "contentId");
                resumePlayerStatusTimer(contentId);
            }
            break;

        // play stop
        case WynkEvents::PLAY_STOP:
            {
                qDebug() << Q_FUNC_INFO << "Play stop event received!";
                createPlayerStopEvent(msg, eventTs);
            }
            break;

        // play rewind
        case WynkEvents::PLAY_REWIND:
            {
                qDebug() << Q_FUNC_INFO << "Play rewind event received!";
                createPlayerSeekEvent(msg, eventTs, "rewind");
            }
            break;

        // play forward
        case WynkEvents::PLAY_FORWARD:
            {
                qDebug() << Q_FUNC_INFO << "Play forward event received!";
                createPlayerSeekEvent(msg, eventTs, "forward");
            }
            break;

        // playback error
        case WynkEvents::PLAY_ERROR:
            {
                qDebug() << Q_FUNC_INFO << "Playback error event received!";
                createPlaybackErrorEvent(msg, eventTs);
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

void WynkLoggingProxy::onConnectionStatusChanged(const QString& nwStatusChangedEvent) {

    qDebug() << Q_FUNC_INFO << "event: " << nwStatusChangedEvent;

    // Update network state.
    if (nwStatusChangedEvent == "STB_DISCONNECT")
    {
        setNetworkState(LoggingServiceEnums::STATE_DISCONNECTED);
    }
    else if (nwStatusChangedEvent == "STB_CONNECT")
    {
        setNetworkState(LoggingServiceEnums::STATE_CONNECTED);

        // Report "device_boot_complete" event the first time that box goes to CONNECTED mode.
        if (!deviceBootCompleted)
        {
            /* Upload status of "device_boot_complete" event is set to
             * "AWAITING_TP_TOKEN" as device-specific info is needed for
             * the event payload.
             */
            qDebug() << Q_FUNC_INFO << "Setting deviceBootCompleteUploadStatus "
                     << "to AWAITING_TP_TOKEN";
            deviceBootCompleteUploadStatus = "AWAITING_TP_TOKEN";
            deviceBootCompleted = true;
        }
    }
    else
    {
        qDebug() << Q_FUNC_INFO << " onConnectionStatusChanged:: Invalid event";
    }
}

void WynkLoggingProxy::generateBaseSchema() {

    qDebug() << Q_FUNC_INFO;

    // Insert fixed, constant schema values.
    m_baseSchemaObj.insert("brand", "Airtel");
    m_baseSchemaObj.insert("dname", "XStreamHD");
    m_baseSchemaObj.insert("dt", "STB");
    m_baseSchemaObj.insert("nt", "2");
    m_baseSchemaObj.insert("model", "HY0002");
    m_baseSchemaObj.insert("box_version", "4.0");
}

void WynkLoggingProxy::notifyWynkTpTokenChanged(QString tokenInfo) {

    qDebug() << Q_FUNC_INFO;

    QJsonParseError err;
    err.error = QJsonParseError::NoError;
    QJsonDocument tokenInfoDoc = QJsonDocument::fromJson(tokenInfo.toUtf8(), &err);
    QJsonObject tokenInfoObj;
    QJsonValue uid, did, nonCriticalEventTimerDuration, lc, token, url;

    if (err.error != QJsonParseError::NoError)
    {
        qWarning() << Q_FUNC_INFO << "Unable to parse json " << err.errorString();

        qDebug() << Q_FUNC_INFO << "url could not be parsed!"
                 << "Adding default value for Wynk backend upload URL: "
                 << WYNK_EVENTS_UPLOAD_URL_PRODUCTION;

        m_uploadUrlForWynkBackend = WYNK_EVENTS_UPLOAD_URL_PRODUCTION;

        // Fill base schema with default values
        m_baseSchemaObj.insert("did", "");
        m_baseSchemaObj.insert("uid", "");
        m_baseSchemaObj.insert("sId", "");
        m_baseSchemaObj.insert("av", "");
        m_baseSchemaObj.insert("bn", "");
        m_baseSchemaObj.insert("appid", "");

        // Start the non-critical upload timer if it has not been started yet.
        if (!m_nonCriticalLogUploadTimer->isActive())
            m_nonCriticalLogUploadTimer->start(
                            WYNK_NON_CRITICAL_EVENT_UPLOAD_INTERVAL*1000);

        // If "device_boot_complete" event has not yet been sent, send it.
        if ("AWAITING_TP_TOKEN" == deviceBootCompleteUploadStatus)
        {
            qDebug() << Q_FUNC_INFO << "Tokens received! "
                     << "Processing device_boot_complete for upload!";
            getWiFiNetworkInfo();
            deviceBootCompleteUploadStatus = "SENT";
        }

        return;
    }

    tokenInfoObj = tokenInfoDoc.object();

    // Parse and store "url" from tokenInfo.
    url = tokenInfoObj["url"];
    if (!url.isNull() && url.isString())
    {
        qDebug() << Q_FUNC_INFO << "url parsed!" << url
                 << "Setting upload URL for Wynk backend.";
        m_uploadUrlForWynkBackend = url.toString();

        // Parse and store "appId" which is a query param in "url".
        qDebug() << Q_FUNC_INFO << "Parsing appId from url...";
        QString appId = "";
        QStringList urlParts = url.toString().split("?", QString::SkipEmptyParts);

        if (urlParts.length() < 2)
            qDebug() << Q_FUNC_INFO << "appId query param not present!";
        else {
            QStringList queryParamList = urlParts[1].split("&", QString::SkipEmptyParts);
            for (const auto& i : queryParamList) {
                QStringList keyValuePair = i.split("=", QString::SkipEmptyParts);
                if (keyValuePair[0] == "appId") {
                    appId = keyValuePair[1];
                    break;
                }
            }
        }
        qDebug() << Q_FUNC_INFO << "Adding appId=[" << appId << "] to base schema.";
        m_baseSchemaObj["appid"] = appId;
    }
    else
    {
        qDebug() << Q_FUNC_INFO << "url could not be parsed!"
                 << "Adding default value for Wynk backend upload URL: "
                 << WYNK_EVENTS_UPLOAD_URL_PRODUCTION;
        m_uploadUrlForWynkBackend = WYNK_EVENTS_UPLOAD_URL_PRODUCTION;

        qDebug() << Q_FUNC_INFO << "Setting empty appId as url could not be parsed";
        m_baseSchemaObj.insert("appid", "");
    }

    // Parse and store "x-atv-did" from tokenInfo.
    did = tokenInfoObj["x-atv-did"];
    if (!did.isNull() && did.isString())
    {
        qDebug() << Q_FUNC_INFO << "x-atv-did parsed!" << did;
        m_baseSchemaObj["did"] = did.toString();

        /* x-atv-did will be of the form:
         * sId|deviceType|platform|osVersion|appVerCode|appVerName
         */
        QStringList didParts = did.toString().split("|", QString::SkipEmptyParts);

        if (didParts.length() < WYNK_EXPECTED_NO_OF_FIELDS_IN_X_ATV_DID)
        {
            qDebug() << Q_FUNC_INFO << "x-atv-did has incorrect format!"
                     << "Setting empty values for sId, av, bn";
            m_baseSchemaObj["sId"] = "";
            m_baseSchemaObj["bn"] = "";
            m_baseSchemaObj["av"] = "";
        }
        else
        {
            qDebug() << Q_FUNC_INFO << "Inserting sId, av, bn into base schema";

            m_baseSchemaObj["sId"] = didParts[0];
            m_baseSchemaObj["bn"] = didParts[4];
            m_baseSchemaObj["av"] = didParts[5];
        }
    }
    else
    {
        qDebug() << Q_FUNC_INFO << "x-atv-did could not be parsed!"
                 << "Adding empty value for did, sId, av and bn";
        m_baseSchemaObj["did"] = "";
        m_baseSchemaObj["sId"] = "";
        m_baseSchemaObj["bn"] = "";
        m_baseSchemaObj["av"] = "";
    }

    // Parse and store "uid" from tokenInfo.
    uid = tokenInfoObj["uid"];
    if (!uid.isNull() && uid.isString())
    {
        qDebug() << Q_FUNC_INFO << "uid parsed!" << uid;
        m_baseSchemaObj["uid"] = uid.toString();
    }
    else
    {
        qDebug() << Q_FUNC_INFO << "uid could not be parsed!"
                 << "Adding empty value for uid";
        m_baseSchemaObj["uid"] = "";
    }

    // Parse "token" from tokenInfo
    token = tokenInfoObj["token"];
    if (!uid.isNull() && uid.toString() != "" && !token.isNull() && token.toString() != "")
    {
        qDebug() << Q_FUNC_INFO << "isRegistered is set to true";
        isRegistered = "true";
    }
    else
    {
        qDebug() << Q_FUNC_INFO << "isRegistered is set to false";
        isRegistered = "false";
    }

    // Parse "lc" from tokenInfo.
    lc = tokenInfoObj["lc"];
    if (!lc.isNull() && lc.isString())
    {
        qDebug() << Q_FUNC_INFO << "lc parsed!" << lc;
        m_baseSchemaObj["lc"] = lc;
    }
    else
    {
        qDebug() << Q_FUNC_INFO << "lc could not be parsed!"
                 << "Adding empty value for lc";
        m_baseSchemaObj["lc"] = "";
    }

    // If "device_boot_complete" event has not yet been sent, send it.
    if ("AWAITING_TP_TOKEN" == deviceBootCompleteUploadStatus)
    {
        qDebug() << Q_FUNC_INFO << "Tokens received! "
                 << "Processing device_boot_complete for upload!";
        getWiFiNetworkInfo();
        deviceBootCompleteUploadStatus = "SENT";
    }

    // Timer interval need be parsed only if timer has not started.
    if (m_nonCriticalLogUploadTimer->isActive())
    {
        qDebug() << Q_FUNC_INFO << "Non-critical upload timer has already "
                 << "started. Skipping interval parsing!";
        return;
    }

    // Parse "nonCriticalEventTimerDuration" from tokenInfo to start timer.
    nonCriticalEventTimerDuration =
                        tokenInfoObj["nonCriticalEventTimerDuration"];
    if (!nonCriticalEventTimerDuration.isNull() &&
            nonCriticalEventTimerDuration.isDouble())
    {
        qDebug() << Q_FUNC_INFO << "nonCriticalEventTimerDuration parsed!"
                 << nonCriticalEventTimerDuration;
        m_nonCriticalLogUploadTimer->start(
                            nonCriticalEventTimerDuration.toDouble()*1000);
    }
    else
    {
        qDebug() << Q_FUNC_INFO << "nonCriticalEventTimerDuration could not "
                 << "be parsed! Using default interval: "
                 << WYNK_NON_CRITICAL_EVENT_UPLOAD_INTERVAL;
        m_nonCriticalLogUploadTimer->start(
                            WYNK_NON_CRITICAL_EVENT_UPLOAD_INTERVAL*1000);
    }

    // Retain some base schema properties for local server upload.
    if (m_uploadToLocalServer)
    {
        m_userPropertiesForLocalServer["did"] = m_baseSchemaObj["did"];
        m_userPropertiesForLocalServer["uid"] = m_baseSchemaObj["uid"];
        m_userPropertiesForLocalServer["sId"] = m_baseSchemaObj["sId"];
    }
}

void WynkLoggingProxy::getWiFiNetworkInfo() {

    qDebug() << Q_FUNC_INFO;

    QNetworkReply *reply;
    QString url = QString(STB_REF_BASE_URL) +
                        QString(DEVICES_ME_SETTINGS_NETWORK_URL) + "wifi";

    reply = m_networkManager->get(QNetworkRequest(QUrl(url)));
    connect(reply, SIGNAL(finished()), this, SLOT(getWiFiNetworkInfoSlot()));
}

void WynkLoggingProxy::getWiFiNetworkInfoSlot(void) {

    qDebug() << Q_FUNC_INFO;

    QJsonValue nwInfoValue;
    QNetworkReply *reply = (QNetworkReply *)sender();
    QJsonObject metaJsonObj;

    /* Add RAM, ROM and CPU info.
     * CPU info is extracted using cat /proc/cpuinfo:
     *   - implementer: 0x41
     *   - architecture: 8
     *   - variant: 0x2
     *   - part: 0xd05
     *   - revision: 0
     */
     QString cpuInfo = "CPU: implementer = 0x41, Architecture = 8, Variant = 0x2, part = 0xd05, revision = 0";

    // Insert fixed/known values into meta object.
    metaJsonObj.insert("rom_avail", "1600");    // 1.5GB
    metaJsonObj.insert("ram_avail", "260");     // 260 MB.
    metaJsonObj.insert("cpu_info", cpuInfo);

    switch (reply->error())
    {
        case QNetworkReply::NoError:
        {
            QString str = QString(reply->readAll());
            qDebug() << Q_FUNC_INFO << "QNetworkReply::NO ERROR" << endl << str;
            QJsonParseError err;
            err.error = QJsonParseError::NoError;
            QJsonDocument document = QJsonDocument::fromJson(str.toUtf8(), &err);

            if (err.error == QJsonParseError::NoError)
            {
                QJsonObject wifiObj = document.object();
                if(wifiObj.contains("wifiAccessPoint"))
                {
                    QJsonObject wifiAccessPoint = wifiObj.value("wifiAccessPoint").toObject();

                    // Parse SSID.
                    nwInfoValue = wifiAccessPoint.value("ssid");
                    if (!nwInfoValue.isUndefined() && nwInfoValue.isString())
                    {
                        qDebug() << Q_FUNC_INFO << "WiFi SSID: ["
                                 << nwInfoValue.toString() << "]";
                        // Add SSID to meta object.
                        metaJsonObj.insert("wifi_ssid", nwInfoValue.toString());
                    }

                    // Parse encryptionType.
                    nwInfoValue = wifiAccessPoint.value("encryptionType");
                    if (!nwInfoValue.isUndefined() && nwInfoValue.isString())
                    {
                        qDebug() << Q_FUNC_INFO << "WiFi Security Type: ["
                                 << nwInfoValue.toString() << "]";
                        // Add SSID to meta object.
                        metaJsonObj.insert("wifi_security_type", nwInfoValue.toString());
                    }

                    // Parse signalStrength.
                    nwInfoValue = wifiAccessPoint.value("signalStrength");
                    if (!nwInfoValue.isUndefined())
                    {
                        /* "signalStrength" provided in the response is RSSI value.
                         * Wynk expects signal strength in dBm units.
                         * Signal strength (in dBm) = signal strength (RSSI) - 256.
                         */
                        int wifiStrengthRssi = nwInfoValue.toInt();
                        int wifiStrengthDBm = wifiStrengthRssi - 256;

                        qDebug() << Q_FUNC_INFO << "WiFi Signal Strength (RSSI): ["
                                 << wifiStrengthRssi << "]";
                        qDebug() << Q_FUNC_INFO << "WiFi Signal Strength (dBm): ["
                                 << wifiStrengthDBm << "]";

                        // Add signal strength to meta object.
                        metaJsonObj.insert("wifi_rss", QString::number(wifiStrengthDBm));
                    }
                }
            }
            else
            {
                qWarning() << Q_FUNC_INFO << "Unable to parse json "
                           << err.errorString();
                goto errorHandler;
            }
        }
        break;
        default:
        {
            qDebug() << Q_FUNC_INFO <<"Error occured: " << reply->error() << " : "
                                                        << reply->errorString();
            goto errorHandler;
        }
        break;
    }

    errorHandler:
    disconnect(reply, SIGNAL(finished()), this,  SLOT(getWiFiNetworkInfoSlot()));
    reply->deleteLater(); // prevent memory leak
    reply = NULL;


    // create the device boot complete event.
    createDeviceBootCompleteEvent(metaJsonObj);
}

void WynkLoggingProxy::createDeviceBootCompleteEvent(QJsonObject metaJsonObj) {

    qDebug() << Q_FUNC_INFO;

    QJsonObject deviceBootEventObj, deviceBootEventPayload;
    QJsonArray eventObjArray, customHeaderArr;

    // capture epoch time (in UTC/ms) for device boot complete event.
    qint64 eventTs = QDateTime::currentMSecsSinceEpoch();
    QString eventTsStr = QDateTime::fromMSecsSinceEpoch(eventTs).toString(ISO_8601_DATE_TIME_STRING_FORMAT);

    // Append failed payloads, if any, to the events object array.
    appendFailedPayloads(eventObjArray, customHeaderArr);

    // Add event_type.
    QString eventType = "device_boot_complete";

    qDebug() << eventType << " event generated at [" << eventTsStr << "]";

    QString customHeader = eventType + CUSTOM_HEADER_SEPARATOR + eventTsStr;
    customHeaderArr.push_back(customHeader);

    // Set event object to base schema first.
    deviceBootEventObj = m_baseSchemaObj;

    // Add event timestamp and event type fields to event object.
    deviceBootEventObj.insert("ts", QJsonValue(eventTs));
    deviceBootEventObj.insert("event_type", eventType);

    // Add device boot event-specific meta object to event object.
    deviceBootEventObj.insert("meta", metaJsonObj);

    // Add to "events" array.
    eventObjArray.push_back(deviceBootEventObj);

    // Create final "device_boot_complete" event payload.
    deviceBootEventPayload.insert("events", eventObjArray);

    qDebug() << Q_FUNC_INFO << "device_boot_complete event payload created."
             << "Calling upload!";

    // Upload "device_boot_complete" event.
    addPayloadsToMap(metaJsonObj, customHeader);
    uploadCriticalEvent(deviceBootEventPayload, customHeaderArr);
}

void WynkLoggingProxy::notifyPlayerInit(const QString& eventPayload) {

    qDebug() << Q_FUNC_INFO << "playerInit event received.\n " << eventPayload;

    // capture epoch time (in UTC/ms) for player init event.
    qint64 eventTs = QDateTime::currentMSecsSinceEpoch();

    createPlayerInitEvent(eventPayload, eventTs);
}

QString WynkLoggingProxy::generatePlayerEventSchema(QJsonObject& eventPayloadObj) {

    qDebug() << Q_FUNC_INFO;

    QJsonObject playerEventBaseSchemaObj, playerEventExtendedSchemaObj,
                tpCpBlobObj, userConfigObj, playbackObj, tpTokensObj;
    QJsonValue contentTitle, contentId, contentType, providerName,
               circle, op, playUrl, uid, extendedSchemaVal;

    // create an empty object to hold playing session properties.
    playSessionProperties* sessionProp = createSessionPropObj();
    if (NULL == sessionProp)
    {
        qDebug() << Q_FUNC_INFO << "Something went terribly wrong when "
                 << "creating sessionProp! Returning.";
        return "";
    }

    QStringList schemaKeyList {"dt", "recInProg", "isDth", "dth", "ut", "os",
            "lg", "rg", "currSeg", "refresh", "chromecast"};

    /* First create the base schema meant to be used for the meta obj
     * of all the player events.
     * Next, create an extended schema meant for only the play_start event.
     */

    /* CREATING THE BASE SCHEMA */

    // add fixed values to player base schema.
    playerEventBaseSchemaObj.insert("orientation", "landscape");
    playerEventBaseSchemaObj.insert("app_type", "STB");
    playerEventBaseSchemaObj.insert("network_type", "WiFi");
    playerEventBaseSchemaObj.insert("source_name", "Player");

    // Parse and store "contentId" from eventPayload.
    contentId = eventPayloadObj["contentId"];
    if (!contentId.isNull() && contentId.isString())
    {
        qDebug() << Q_FUNC_INFO << "contentId parsed!" << contentId;
        playerEventBaseSchemaObj["content_id"] = contentId.toString();
    }
    else
    {
        qDebug() << Q_FUNC_INFO << "contentId could not be parsed! Returning!";
        destroySessionPropObj(sessionProp);
        return "";
    }

    // Parse and store "contentTitle" from eventPayload.
    contentTitle = eventPayloadObj["contentTitle"];
    if (!contentTitle.isNull() && contentTitle.isString())
    {
        qDebug() << Q_FUNC_INFO << "contentTitle parsed!" << contentTitle;
        playerEventBaseSchemaObj["content_name"] = contentTitle.toString();
    }
    else
    {
        qDebug() << Q_FUNC_INFO << "contentTitle could not be parsed!"
                 << "Adding \"Player\" as contentTitle" << contentTitle;
        playerEventBaseSchemaObj["content_name"] = "Player";
    }

    // Parse and store "contentType" from eventPayload.
    contentType = eventPayloadObj["contentType"];
    if (!contentType.isNull() && contentType.isString())
    {
        qDebug() << Q_FUNC_INFO << "contentType parsed!" << contentType;
        playerEventBaseSchemaObj["content_type"] = contentType.toString();
    }

    // Parse and store "providerId" from eventPayload.
    providerName = eventPayloadObj["providerId"];
    if (!providerName.isNull() && providerName.isString())
    {
        qDebug() << Q_FUNC_INFO << "providerId parsed!" << providerName;
        playerEventBaseSchemaObj["cp_name"] = providerName.toString();
    }

    // Parse "tpCpBlob" obj from eventPayload.
    tpCpBlobObj = eventPayloadObj["tpCpBlob"].toObject();
    if (tpCpBlobObj.isEmpty())
    {
        qDebug() << Q_FUNC_INFO << " tpCpBlob obj not found!";
    }
    else
    {
        qDebug() << Q_FUNC_INFO << " tpCpBlob obj found!";

        // Parse "userConfig" obj from "tpCpBlob".
        userConfigObj = tpCpBlobObj["userConfig"].toObject();
        if (userConfigObj.isEmpty())
        {
            qDebug() << Q_FUNC_INFO << " userConfig obj not found!";
        }
        else
        {
            qDebug() << Q_FUNC_INFO << " userConfig obj found!";

            // Parse and store "cl" from "userConfig".
            circle = userConfigObj["cl"];
            if (!circle.isNull() && circle.isString())
            {
                qDebug() << Q_FUNC_INFO << "cl parsed!" << circle;
                playerEventBaseSchemaObj["circle"] = circle.toString();
            }

            // Parse and store "op" from "userConfig".
            op = userConfigObj["op"];
            if (!op.isNull() && op.isString())
            {
                qDebug() << Q_FUNC_INFO << "op parsed!" << op;
                playerEventBaseSchemaObj["operator"] = op.toString();
            }
        }
    }

    // Parse "playback" obj from "tpCpBlob".
    playbackObj = tpCpBlobObj["playback"].toObject();
    if (playbackObj.isEmpty())
    {
        qDebug() << Q_FUNC_INFO << " playback obj not found!";
    }
    else
    {
        qDebug() << Q_FUNC_INFO << " playback obj found!";

        // Parse and store "playUrl" from "playback".
        playUrl = playbackObj["playUrl"];
        if (!playUrl.isNull() && playUrl.isString())
        {
            qDebug() << Q_FUNC_INFO << "playUrl parsed!" << playUrl;

            // playUrl will be of the form: https://<hostname>/<content path>
            QStringList playUrlParts = playUrl.toString().split("/", QString::SkipEmptyParts);

            // add to player base schema object.
            playerEventBaseSchemaObj["playback_host"] = playUrlParts[1];
        }
    }

    // Parse "tpTokens" obj from eventPayload.
    tpTokensObj = eventPayloadObj["tpTokens"].toObject();
    if (tpTokensObj.isEmpty())
    {
        qDebug() << Q_FUNC_INFO << " tpTokens obj not found!";
    }
    else
    {
        qDebug() << Q_FUNC_INFO << " tpTokens obj found!";

        // Parse "uid" from "tpTokens" for creating play session id.
        uid = tpTokensObj["uid"];
        if (!uid.isNull() && uid.isString())
        {
            qDebug() << Q_FUNC_INFO << "uid parsed:[" << uid << "]. Creating play session id";

            // create play session id to be used throughout the session.
            m_playSessionId = uid.toString() + "-" +
                              QString::number(QDateTime::currentMSecsSinceEpoch());

            // add to player base schema object.
            playerEventBaseSchemaObj["play_session_id"] = m_playSessionId;
        }
    }

    qDebug() << Q_FUNC_INFO << "Player events base schema generated: ["
             << playerEventBaseSchemaObj << "]";

    /* CREATING THE EXTENDED SCHEMA */

    /* add fixed values to extended schema.
     * Some values from base schema are reused.
     */
    playerEventExtendedSchemaObj.insert("bn", m_baseSchemaObj["bn"]);
    playerEventExtendedSchemaObj.insert("op", playerEventBaseSchemaObj["operator"]);
    playerEventExtendedSchemaObj.insert("cl", playerEventBaseSchemaObj["circle"]);
    playerEventExtendedSchemaObj.insert("cp", playerEventBaseSchemaObj["cp_name"]);

    // Parse further values from "userConfig" obj in eventPayload.
    if (userConfigObj.isEmpty())
    {
        qDebug() << Q_FUNC_INFO << " userConfig not found!"
                 << "Some values for extended schema cannot be added.";
        destroySessionPropObj(sessionProp);
        return "";
    }

    for (const auto& key : schemaKeyList)
    {
        extendedSchemaVal = userConfigObj[key];

        if (extendedSchemaVal.isNull())
        {
            qDebug() << Q_FUNC_INFO << key << "not found!";
            continue;
        }

        qDebug() << Q_FUNC_INFO << key << " parsed!" << extendedSchemaVal;

        if (extendedSchemaVal.isString())
        {
            qDebug() << Q_FUNC_INFO << key << "has string val!";
            playerEventExtendedSchemaObj[key] = extendedSchemaVal.toString();
        }

        if (extendedSchemaVal.isBool())
        {
            qDebug() << Q_FUNC_INFO << key << "has bool val!";
            playerEventExtendedSchemaObj[key] =
                                extendedSchemaVal.toBool() ? "true" : "false";
        }
    }

    qDebug() << Q_FUNC_INFO << "Player events extended schema generated: ["
             << playerEventExtendedSchemaObj << "]";

    qDebug() << Q_FUNC_INFO << "Setting player event base schema and extended"
             << "schema as session properties...";

    sessionProp->playerEventBaseSchemaObj = playerEventBaseSchemaObj;
    sessionProp->playerEventExtendedSchemaObj = playerEventExtendedSchemaObj;

    qDebug() << Q_FUNC_INFO << "Setting player event base schema and extended"
             << "schema as session properties with key: [" << contentId << "]";
    m_contentIdToSessionPropsMap[contentId.toString()] = sessionProp;

    return contentId.toString();
}

void WynkLoggingProxy::parseLogString(QString logString,
            QJsonObject& eventMetaObj, QMap<QString, QString> keyMap) {

    qDebug() << Q_FUNC_INFO << "log string" << logString;

    QStringList hashFieldList;

    /* Log string will be of the format #<key1>=<val1>#<key2>=<val2>.
     * Split using '#' first to retrieve individual info fields.
     * Split these in turn using '=' as the separator.
     * Extract the key and value. Replace the key sent from the client
     * with the one needed for Wynk from the key map.
     */
    hashFieldList = logString.split("#", QString::SkipEmptyParts);
    for (int i = hashFieldList.size() - 1; i >= 0; i--)
    {
        QStringList keyValuePair = hashFieldList[i].split('=');

        if (keyMap.contains(keyValuePair[0]))
        {
            qDebug() << Q_FUNC_INFO
                     << "KEY: " << keyMap[keyValuePair[0]] << " "
                     << "VALUE: " << keyValuePair[1];
            eventMetaObj.insert(keyMap[keyValuePair[0]], keyValuePair[1]);
        }
    }
}

QString WynkLoggingProxy::getFieldValue(QString logLine, QString fieldName) {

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

playSessionProperties* WynkLoggingProxy::createSessionPropObj() {

    qDebug() << Q_FUNC_INFO;

    playSessionProperties* sessionProp = new playSessionProperties();

    if (NULL == sessionProp)
    {
        qDebug() << Q_FUNC_INFO << "Something went terribly wrong! Returning.";
        return NULL;
    }

    qDebug() << Q_FUNC_INFO << "Setting default values for all session properties.";

    sessionProp->streamingApiRespTime = 0;
    sessionProp->clickToPlayTime = 0;
    sessionProp->initialBufferTime = 0;

    sessionProp->playStatusTimer = NULL;
    sessionProp->playerEventBaseSchemaObj = QJsonObject();
    sessionProp->playerEventExtendedSchemaObj = QJsonObject();

    return sessionProp;
}

void WynkLoggingProxy::destroySessionPropObj(playSessionProperties* sessionProp) {

    qDebug() << Q_FUNC_INFO;

    if (NULL == sessionProp)
    {
        qDebug() << Q_FUNC_INFO << "Nothing to destroy! Returning.";
        return;
    }

    delete sessionProp->playStatusTimer;
    sessionProp->playStatusTimer = NULL;

    delete sessionProp;
    sessionProp = NULL;
}

void WynkLoggingProxy::removeSessionPropFromMap(QString contentId) {

    qDebug() << Q_FUNC_INFO;

    playSessionProperties* sessionProp = m_contentIdToSessionPropsMap[contentId];

    qDebug() << Q_FUNC_INFO << "Clearing session properties of [" << contentId << "]";

    destroySessionPropObj(sessionProp);

    m_contentIdToSessionPropsMap.remove(contentId);
}

void WynkLoggingProxy::createPlayerInitEvent(QString eventPayload, qint64 eventTs) {

    qDebug() << Q_FUNC_INFO;

    QJsonParseError err;
    err.error = QJsonParseError::NoError;
    QJsonDocument eventPayloadDoc = QJsonDocument::fromJson(eventPayload.toUtf8(), &err);
    QJsonObject eventPayloadObj, playerInitMetaObj, tpCpBlobObj;
    QJsonValue streamingApiRespTime;
    QString contentId;
    playSessionProperties* sessionProp;

    if (err.error != QJsonParseError::NoError)
    {
        qWarning() << Q_FUNC_INFO << "Unable to parse json " << err.errorString();
        return;
    }

    eventPayloadObj = eventPayloadDoc.object();

    /* Create meta object for player init event */

    // Create a base schema for all player events.
    contentId = generatePlayerEventSchema(eventPayloadObj);
    sessionProp = m_contentIdToSessionPropsMap[contentId];
    if (contentId.isEmpty())
    {
        qDebug() << Q_FUNC_INFO << "contentId not found!"
                 << "Not logging anything! Returning.";
        return;
    }
    else if (NULL == sessionProp)
    {
        qDebug() << Q_FUNC_INFO << "session properties empty for ["
                 << contentId << "]!"
                 << "Not logging anything! Returning.";
        return;
    }

    // Initialize meta obj with player event base schema.
    qDebug() << Q_FUNC_INFO << "Adding player base schema values to "
             << "player init meta obj: ";
    playerInitMetaObj = sessionProp->playerEventBaseSchemaObj;

    // Add fixed values to player init meta obj.
    playerInitMetaObj.insert("bitrate", "-1");
    playerInitMetaObj.insert("auto_playback", "false");

    // Parse "tpCpBlob" obj from eventPayload.
    tpCpBlobObj = eventPayloadObj["tpCpBlob"].toObject();
    if (tpCpBlobObj.isEmpty())
    {
        qDebug() << Q_FUNC_INFO << " tpCpBlob not found! Skipping event.";
        return;
    }

    // Parse and store "streamingAPIResponseTime" from "tpCpBlob".
    streamingApiRespTime = tpCpBlobObj["streamingAPIResponseTime"];
    if (!streamingApiRespTime.isNull() && streamingApiRespTime.isDouble())
    {
        qDebug() << Q_FUNC_INFO << "streamingAPIResponseTime parsed!"
                 << "Adding to meta obj" << streamingApiRespTime;

        double streamingApiRespTimeVal = streamingApiRespTime.toDouble();
        playerInitMetaObj["streaming_api_response_time"] =
                            QString::number(streamingApiRespTimeVal);

        qDebug() << Q_FUNC_INFO << "Setting streamingApiRespTime "
                 << streamingApiRespTimeVal << " as session property...";
        sessionProp->streamingApiRespTime = streamingApiRespTimeVal;
        m_contentIdToSessionPropsMap[contentId] = sessionProp;
    }
    /* Meta object for player init event created. */

    // Create and start the timer for reporting player status.
    createPlayerStatusTimer(contentId);

    QJsonObject playerInitEventObj, playerInitEventPayload;
    QJsonArray eventObjArray, customHeaderArr;

    // Append failed payloads, if any, to the events object array.
    appendFailedPayloads(eventObjArray, customHeaderArr);

    // Add event_type.
    QString eventType = "play_init";

    QString eventTsStr = QDateTime::fromMSecsSinceEpoch(eventTs).toString(ISO_8601_DATE_TIME_STRING_FORMAT);

    qDebug() << eventType << " event generated at [" << eventTsStr << "]";

    QString customHeader = eventType + CUSTOM_HEADER_SEPARATOR + eventTsStr;
    customHeaderArr.push_back(customHeader);

    // Set event object to base schema first.
    playerInitEventObj = m_baseSchemaObj;

    // Add event timestamp and event type fields to event object.
    playerInitEventObj.insert("ts", QJsonValue(eventTs));
    playerInitEventObj.insert("event_type", eventType);

    // Add player init event-specific meta object to event object.
    playerInitEventObj.insert("meta", playerInitMetaObj);

    // Add to "events" array.
    eventObjArray.push_back(playerInitEventObj);

    // Create final "play_init" event payload.
    playerInitEventPayload.insert("events", eventObjArray);

    qDebug() << Q_FUNC_INFO << "play_init event payload created."
             << "Calling upload!";

    // Upload "play_init" event.
    addPayloadsToMap(playerInitMetaObj, customHeader);
    uploadCriticalEvent(playerInitEventPayload, customHeaderArr);

}

void WynkLoggingProxy::createPlayerStartEvent(QString eventPayload,
                                              qint64 eventTs) {

    qDebug() << Q_FUNC_INFO;

    QJsonObject playerStartMetaObj;
    QJsonValue playbackBandwidth, clickToPlay;
    QString contentId = getFieldValue(eventPayload, "contentId");
    playSessionProperties* sessionProp;

    sessionProp = m_contentIdToSessionPropsMap[contentId];
    if (contentId.isEmpty())
    {
        qDebug() << Q_FUNC_INFO << "contentId not found!"
                 << "Not logging anything! Returning.";
        return;
    }
    else if (NULL == sessionProp)
    {
        qDebug() << Q_FUNC_INFO << "session properties empty for ["
                 << contentId << "]!"
                 << "Not logging anything! Returning.";
        return;
    }

    /* Create meta object for player start event */

    // Initialize meta obj with player event base schema.
    qDebug() << Q_FUNC_INFO << "Adding player base schema values to "
             << "player start meta obj: ";
    playerStartMetaObj = sessionProp->playerEventBaseSchemaObj;

    // add extended schema value to meta obj.
    for (auto key: sessionProp->playerEventExtendedSchemaObj.keys())
    {
        playerStartMetaObj[key] = sessionProp->playerEventExtendedSchemaObj[key];
    }

    // Convert the log payload sent from client to json.
    QMap<QString, QString> startEventKeyMap;
    startEventKeyMap.insert("bitRate", "bitrate");
    startEventKeyMap.insert("clickToPlay", "click_to_play");
    startEventKeyMap.insert("playbackBandwidth", "playbackBandwidth");

    parseLogString(eventPayload, playerStartMetaObj, startEventKeyMap);

    // Re-calculate "click_to_play" and "initial_buffer_time".
    clickToPlay = playerStartMetaObj["click_to_play"];
    if (!clickToPlay.isNull() && clickToPlay.isString())
    {
        qDebug() << Q_FUNC_INFO << "clickToPlayTime from client" << clickToPlay;

        /* Calculate initial buffer time and click to play time.
         * Initial buffer time = (click to play from client) + expected overhead time.
         * Click to play time (actual) = initial buffer time +  streaming API resp time.
         */
        int initialBufferTime = (clickToPlay.toString()).toInt() +
                        WYNK_CLICK_TO_PLAY_EXPECTED_OVERHEAD_IN_MS;
        int clickToPlayTime = initialBufferTime + sessionProp->streamingApiRespTime;

        qDebug() << Q_FUNC_INFO
                 << "Calculated initial buffer time: " << initialBufferTime
                 << "Calculated click to play time: " << clickToPlayTime;

        /* Set initial buffer time and click to play time as session properties
         * to be reused for "play_status" events.
         */
        qDebug() << Q_FUNC_INFO << "Storing initial buffer time and "
                 << "click to play time as session properties...";

        sessionProp->initialBufferTime = initialBufferTime;
        sessionProp->clickToPlayTime = clickToPlayTime;

        m_contentIdToSessionPropsMap[contentId] = sessionProp;

        playerStartMetaObj.insert("click_to_play",
                    QString::number(clickToPlayTime));
        playerStartMetaObj.insert("initial_buffer_time",
                    QString::number(initialBufferTime));
    }


    /* Meta object for player start event created. */

    QJsonObject playerStartEventObj, playerStartEventPayload;
    QJsonArray eventObjArray, customHeaderArr;

    // Append failed payloads, if any, to the events object array.
    appendFailedPayloads(eventObjArray, customHeaderArr);

    // Add event_type.
    QString eventType = "play_start";

    QString eventTsStr = QDateTime::fromMSecsSinceEpoch(eventTs).toString(ISO_8601_DATE_TIME_STRING_FORMAT);

    qDebug() << eventType << " event generated at [" << eventTsStr << "]";

    QString customHeader = eventType + CUSTOM_HEADER_SEPARATOR + eventTsStr;

    // Set event object to base schema first.
    playerStartEventObj = m_baseSchemaObj;

    // Add event timestamp and event type fields to event object.
    playerStartEventObj.insert("ts", QJsonValue(eventTs));
    playerStartEventObj.insert("event_type", eventType);

    playbackBandwidth = playerStartMetaObj["playbackBandwidth"];
    if (!playbackBandwidth.isNull() && playbackBandwidth.isString())
    {
        int bandwidth = (playbackBandwidth.toString()).toInt();
        qDebug() << Q_FUNC_INFO << "Playback bandwidth" << bandwidth;

        QString nq = getNetworkQuality(bandwidth);
        playerStartEventObj.insert("nq", QJsonValue(nq));

        // Remove from the meta object
        playerStartMetaObj.remove("playbackBandwidth");

        // Add "nq" to the custom header.
        customHeader += CUSTOM_HEADER_SEPARATOR + nq;
        customHeaderArr.push_back(customHeader);
    }

    // Add player start event-specific meta object to event object.
    playerStartEventObj.insert("meta", playerStartMetaObj);

    // Add to "events" array.
    eventObjArray.push_back(playerStartEventObj);

    // Create final "play_start" event payload.
    playerStartEventPayload.insert("events", eventObjArray);

    qDebug() << Q_FUNC_INFO << "play_start event payload created."
             << "Calling upload!";

    // Upload "play_start" event.
    addPayloadsToMap(playerStartMetaObj, customHeader);
    uploadCriticalEvent(playerStartEventPayload, customHeaderArr);
}

void WynkLoggingProxy::createPlayerPauseEvent(QString eventPayload,
                                              qint64 eventTs) {

    qDebug() << Q_FUNC_INFO;

    QJsonObject playerPauseMetaObj;
    QJsonValue playbackBandwidth;
    QString contentId = getFieldValue(eventPayload, "contentId");
    playSessionProperties* sessionProp;

    sessionProp = m_contentIdToSessionPropsMap[contentId];
    if (contentId.isEmpty())
    {
        qDebug() << Q_FUNC_INFO << "contentId not found!"
                 << "Not logging anything! Returning.";
        return;
    }
    else if (NULL == sessionProp)
    {
        qDebug() << Q_FUNC_INFO << "session properties empty for ["
                 << contentId << "]!"
                 << "Not logging anything! Returning.";
        return;
    }

    // Suspend player status timer.
    suspendPlayerStatusTimer(contentId);

    /* Create meta object for player pause event */

    // Initialize meta obj with player event base schema.
    qDebug() << Q_FUNC_INFO << "Adding player base schema values to "
             << "player pause meta obj: ";
    playerPauseMetaObj = sessionProp->playerEventBaseSchemaObj;

    // Add fixed values to meta obj.
    playerPauseMetaObj.insert("action", "pause");
    playerPauseMetaObj.insert("license_call_time", "-1");
    playerPauseMetaObj.insert("license_roundtrip_time", "-1");

    // Convert the log payload sent from client to json.
    QMap<QString, QString> pauseEventKeyMap;
    pauseEventKeyMap.insert("bitRate", "bitrate");
    pauseEventKeyMap.insert("playTime", "play_time");
    pauseEventKeyMap.insert("playbackBandwidth", "playbackBandwidth");

    parseLogString(eventPayload, playerPauseMetaObj, pauseEventKeyMap);
    /* Meta object for player pause event created. */

    QJsonObject playerPauseEventObj, playerPauseEventPayload;
    QJsonArray eventObjArray, customHeaderArr;

    // Append failed payloads, if any, to the events object array.
    appendFailedPayloads(eventObjArray, customHeaderArr);

    // Add event_type.
    QString eventType = "play_pause";

    QString eventTsStr = QDateTime::fromMSecsSinceEpoch(eventTs).toString(ISO_8601_DATE_TIME_STRING_FORMAT);

    qDebug() << eventType << " event generated at [" << eventTsStr << "]";

    QString customHeader = eventType + CUSTOM_HEADER_SEPARATOR + eventTsStr;

    // Set event object to base schema first.
    playerPauseEventObj = m_baseSchemaObj;

    // Add event timestamp and event type fields to event object.
    playerPauseEventObj.insert("ts", QJsonValue(eventTs));
    playerPauseEventObj.insert("event_type", eventType);

    playbackBandwidth = playerPauseMetaObj["playbackBandwidth"];
    if (!playbackBandwidth.isNull() && playbackBandwidth.isString())
    {
        int bandwidth = (playbackBandwidth.toString()).toInt();
        qDebug() << Q_FUNC_INFO << "Playback bandwidth" << bandwidth;

        QString nq = getNetworkQuality(bandwidth);
        playerPauseEventObj.insert("nq", QJsonValue(nq));

        // Remove from the meta object
        playerPauseMetaObj.remove("playbackBandwidth");

        // Add "nq" to the custom header.
        customHeader += CUSTOM_HEADER_SEPARATOR + nq;
        customHeaderArr.push_back(customHeader);
    }

    // Add player pause event-specific meta object to event object.
    playerPauseEventObj.insert("meta", playerPauseMetaObj);

    // Add to "events" array.
    eventObjArray.push_back(playerPauseEventObj);

    // Create final "play_pause" event payload.
    playerPauseEventPayload.insert("events", eventObjArray);

    qDebug() << Q_FUNC_INFO << "play_pause event payload created."
             << "Calling upload!";

    // Upload "play_pause" event.
    addPayloadsToMap(playerPauseMetaObj, customHeader);
    uploadCriticalEvent(playerPauseEventPayload, customHeaderArr);
}

void WynkLoggingProxy::createPlayerStopEvent(QString eventPayload,
                                             qint64 eventTs) {

    qDebug() << Q_FUNC_INFO;

    QJsonObject playerStopMetaObj;
    QJsonValue playbackBandwidth;
    QString contentId = getFieldValue(eventPayload, "contentId");
    playSessionProperties* sessionProp;

    sessionProp = m_contentIdToSessionPropsMap[contentId];
    if (contentId.isEmpty())
    {
        qDebug() << Q_FUNC_INFO << "contentId not found!"
                 << "Not logging anything! Returning.";
        return;
    }
    else if (NULL == sessionProp)
    {
        qDebug() << Q_FUNC_INFO << "session properties empty for ["
                 << contentId << "]!"
                 << "Not logging anything! Returning.";
        removeSessionPropFromMap(contentId);
        return;
    }

    /* Create meta object for player stop event */

    // Initialize meta obj with player event base schema.
    qDebug() << Q_FUNC_INFO << "Adding player base schema values to "
             << "player stop meta obj: ";
    playerStopMetaObj = sessionProp->playerEventBaseSchemaObj;

    // Add fixed values to meta obj.
    playerStopMetaObj.insert("action_trigger", "user");

    // Convert the log payload sent from client to json.
    QMap<QString, QString> stopEventKeyMap;
    stopEventKeyMap.insert("bitRate", "bitrate");
    stopEventKeyMap.insert("playTime", "play_time");
    stopEventKeyMap.insert("playbackBandwidth", "playbackBandwidth");

    parseLogString(eventPayload, playerStopMetaObj, stopEventKeyMap);
    /* Meta object for player stop event created. */

    // Stop and destroy player status timer.
    destroyPlayerStatusTimer(contentId);

    // Remove stopped session contentId from session properties map.
    removeSessionPropFromMap(contentId);

    QJsonObject playerStopEventObj, playerStopEventPayload;
    QJsonArray eventObjArray, customHeaderArr;

    // Append failed payloads, if any, to the events object array.
    appendFailedPayloads(eventObjArray, customHeaderArr);

    // Add event_type.
    QString eventType = "play_stop";

    QString eventTsStr = QDateTime::fromMSecsSinceEpoch(eventTs).toString(ISO_8601_DATE_TIME_STRING_FORMAT);

    qDebug() << eventType << " event generated at [" << eventTsStr << "]";

    QString customHeader = eventType + CUSTOM_HEADER_SEPARATOR + eventTsStr;

    // Set event object to base schema first.
    playerStopEventObj = m_baseSchemaObj;

    // Add event timestamp and event type fields to event object.
    playerStopEventObj.insert("ts", QJsonValue(eventTs));
    playerStopEventObj.insert("event_type", eventType);

    playbackBandwidth = playerStopMetaObj["playbackBandwidth"];
    if (!playbackBandwidth.isNull() && playbackBandwidth.isString())
    {
        int bandwidth = (playbackBandwidth.toString()).toInt();
        qDebug() << Q_FUNC_INFO << "Playback bandwidth" << bandwidth;

        QString nq = getNetworkQuality(bandwidth);
        playerStopEventObj.insert("nq", QJsonValue(nq));

        // Remove from the meta object
        playerStopMetaObj.remove("playbackBandwidth");

        // Add "nq" to the custom header.
        customHeader += CUSTOM_HEADER_SEPARATOR + nq;
        customHeaderArr.push_back(customHeader);
    }

    // Add player stop event-specific meta object to event object.
    playerStopEventObj.insert("meta", playerStopMetaObj);

    // Add to "events" array.
    eventObjArray.push_back(playerStopEventObj);

    // Create final "play_stop" event payload.
    playerStopEventPayload.insert("events", eventObjArray);

    qDebug() << Q_FUNC_INFO << "play_stop event payload created."
             << "Calling upload!";

    // Upload "play_stop" event.
    addPayloadsToMap(playerStopMetaObj, customHeader);
    uploadCriticalEvent(playerStopEventPayload, customHeaderArr);
}

void WynkLoggingProxy::createPlayerSeekEvent(QString eventPayload,
                                    qint64 eventTs, QString seekDirection) {

    qDebug() << Q_FUNC_INFO;

    QJsonObject playerSeekMetaObj;
    QJsonValue playbackBandwidth;
    QString contentId = getFieldValue(eventPayload, "contentId");
    playSessionProperties* sessionProp;

    sessionProp = m_contentIdToSessionPropsMap[contentId];
    if (contentId.isEmpty())
    {
        qDebug() << Q_FUNC_INFO << "contentId not found!"
                 << "Not logging anything! Returning.";
        return;
    }
    else if (NULL == sessionProp)
    {
        qDebug() << Q_FUNC_INFO << "session properties empty for ["
                 << contentId << "]!"
                 << "Not logging anything! Returning.";
        return;
    }

    /* Create meta object for player seek event */

    // Initialize meta obj with player event base schema.
    qDebug() << Q_FUNC_INFO << "Adding player base schema values to "
             << "player " << seekDirection << " meta obj: ";
    playerSeekMetaObj = sessionProp->playerEventBaseSchemaObj;

    // Add fixed values to meta obj.
    playerSeekMetaObj.insert("action", seekDirection);
    playerSeekMetaObj.insert("fullscreen", "true");

    // Convert the log payload sent from client to json.
    QMap<QString, QString> seekEventKeyMap;
    seekEventKeyMap.insert("bitRate", "bitrate");
    seekEventKeyMap.insert("playbackBandwidth", "playbackBandwidth");

    parseLogString(eventPayload, playerSeekMetaObj, seekEventKeyMap);
    /* Meta object for player seek event created. */

    QJsonObject playerSeekEventObj, playerSeekEventPayload;
    QJsonArray eventObjArray, customHeaderArr;

    // Append failed payloads, if any, to the events object array.
    appendFailedPayloads(eventObjArray, customHeaderArr);

    // Add event_type.
    QString eventType = (seekDirection == "rewind") ? "player_rewind"
                                                    : "player_forward";

    QString eventTsStr = QDateTime::fromMSecsSinceEpoch(eventTs).toString(ISO_8601_DATE_TIME_STRING_FORMAT);

    qDebug() << eventType << " event generated at [" << eventTsStr << "]";

    QString customHeader = eventType + CUSTOM_HEADER_SEPARATOR + eventTsStr;

    // Set event object to base schema first.
    playerSeekEventObj = m_baseSchemaObj;

    // Add event timestamp and event type fields to event object.
    playerSeekEventObj.insert("ts", QJsonValue(eventTs));
    playerSeekEventObj.insert("event_type", eventType);

    playbackBandwidth = playerSeekMetaObj["playbackBandwidth"];
    if (!playbackBandwidth.isNull() && playbackBandwidth.isString())
    {
        int bandwidth = (playbackBandwidth.toString()).toInt();
        qDebug() << Q_FUNC_INFO << "Playback bandwidth" << bandwidth;

        QString nq = getNetworkQuality(bandwidth);
        playerSeekEventObj.insert("nq", QJsonValue(nq));

        // Remove from the meta object
        playerSeekMetaObj.remove("playbackBandwidth");

        // Add "nq" to the custom header.
        customHeader += CUSTOM_HEADER_SEPARATOR + nq;
        customHeaderArr.push_back(customHeader);
    }

    // Add player seek event-specific meta object to event object.
    playerSeekEventObj.insert("meta", playerSeekMetaObj);

    // Add to "events" array.
    eventObjArray.push_back(playerSeekEventObj);

    // Create final seek event payload.
    playerSeekEventPayload.insert("events", eventObjArray);

    qDebug() << Q_FUNC_INFO << eventType << " event payload created."
             << "Calling upload!";

    // Upload seek event.
    addPayloadsToMap(playerSeekMetaObj, customHeader);
    uploadCriticalEvent(playerSeekEventPayload, customHeaderArr);
}

void WynkLoggingProxy::createPlayerStatusEvent() {

    qDebug() << Q_FUNC_INFO;

    QString playStatusInfoStr;
    // capture epoch time (in UTC/ms) for player status event.
    qint64 eventTs = QDateTime::currentMSecsSinceEpoch();
    QString contentId;
    playSessionProperties* sessionProp;

    // Connect to signals on parent object.
    LoggingService* serviceObj = qobject_cast<LoggingService*>(this->parent());

    // Get play status info from client.
    QDBusPendingReply<QString> playStatusInfoReply =
                    serviceObj->getLoggingInterface()->getPlayStatusInfo();
    playStatusInfoReply.waitForFinished();

    qDebug() << Q_FUNC_INFO << "playStatusInfoReply obj:" << playStatusInfoReply;

    if (playStatusInfoReply.isError())
    {
        qCritical() << Q_FUNC_INFO << "playStatusInfoReply is in error!"
                    << "Method call failed!";
        return;
    }
    else if (playStatusInfoReply.isFinished())
    {
        qDebug() << Q_FUNC_INFO << "playStatusInfoReply is finished!";

        playStatusInfoStr = playStatusInfoReply.value();
    }
    qDebug() << Q_FUNC_INFO << "playStatusInfoStr [" << playStatusInfoStr << "]";

    if (playStatusInfoStr.isEmpty())
    {
        qCritical() << Q_FUNC_INFO << "playStatusInfoStr is empty!"
                    <<" Not sending status event!";
        return;
    }

    contentId = getFieldValue(playStatusInfoStr, "contentId");
    sessionProp = m_contentIdToSessionPropsMap[contentId];
    if (contentId.isEmpty())
    {
        qDebug() << Q_FUNC_INFO << "contentId not found!"
                 << "Not logging anything! Returning.";
        return;
    }
    else if (NULL == sessionProp)
    {
        qDebug() << Q_FUNC_INFO << "session properties empty for ["
                 << contentId << "]!"
                 << "Not logging anything! Returning.";
        return;
    }

    QJsonObject playerStatusMetaObj;

    /* Create meta object for player status event */

    // Initialize meta obj with player event base schema.
    qDebug() << Q_FUNC_INFO << "Adding player base schema values to "
             << "player status meta obj: ";
    playerStatusMetaObj = sessionProp->playerEventBaseSchemaObj;

    // Convert the log payload sent from client to json.
    QMap<QString, QString> playStatusInfoKeyMap;
    playStatusInfoKeyMap.insert("currentResolution", "resolution");
    playStatusInfoKeyMap.insert("averageSegmentResponseTime", "average_segment_response_time");
    playStatusInfoKeyMap.insert("averageSegmentSize", "average_segment_size");
    playStatusInfoKeyMap.insert("averageSegmentTime", "average_segment_time");
    playStatusInfoKeyMap.insert("bitRate", "manifest_selected_bitrate");
    playStatusInfoKeyMap.insert("playbackBandwidth", "playback_bandwidth");
    playStatusInfoKeyMap.insert("playTime", "play_time");
    playStatusInfoKeyMap.insert("rebufferCount", "rebuffer_count");
    playStatusInfoKeyMap.insert("rebufferPercentage", "rebuffer_percentage");
    playStatusInfoKeyMap.insert("rebufferTime", "rebuffer_time");
    playStatusInfoKeyMap.insert("totalSegmentResponseTime", "total_segment_response_time");
    playStatusInfoKeyMap.insert("totalSegmentSize", "total_segment_size");

    parseLogString(playStatusInfoStr, playerStatusMetaObj, playStatusInfoKeyMap);

    // Insert initial buffer time and click to play time from session properties.
    playerStatusMetaObj.insert("initial_buffer_time",
                QString::number(sessionProp->initialBufferTime));
    playerStatusMetaObj.insert("click_to_play",
                QString::number(sessionProp->clickToPlayTime));
    /* Meta object for player status event created. */

    QJsonObject playerStatusEventObj, playerStatusEventPayload;
    QJsonArray eventObjArray, customHeaderArr;

    // Append failed payloads, if any, to the events object array.
    appendFailedPayloads(eventObjArray, customHeaderArr);

    // Add event_type.
    QString eventType = "play_status";

    QString eventTsStr = QDateTime::fromMSecsSinceEpoch(eventTs).toString(ISO_8601_DATE_TIME_STRING_FORMAT);

    qDebug() << eventType << " event generated at [" << eventTsStr << "]";

    QString customHeader = eventType + CUSTOM_HEADER_SEPARATOR + eventTsStr;
    customHeaderArr.push_back(customHeader);

    // Set event object to base schema first.
    playerStatusEventObj = m_baseSchemaObj;

    // Add event timestamp and event type fields to event object.
    playerStatusEventObj.insert("ts", QJsonValue(eventTs));
    playerStatusEventObj.insert("event_type", eventType);

    // Add play status event-specific meta object to event object.
    playerStatusEventObj.insert("meta", playerStatusMetaObj);

    // Add to "events" array.
    eventObjArray.push_back(playerStatusEventObj);

    // Create final play status event payload.
    playerStatusEventPayload.insert("events", eventObjArray);

    qDebug() << Q_FUNC_INFO << eventType << " event payload created."
             << "Calling upload!";

    // Upload player status event.
    addPayloadsToMap(playerStatusMetaObj, customHeader);
    uploadCriticalEvent(playerStatusEventPayload, customHeaderArr);
}

void WynkLoggingProxy::createPlayerStatusTimer(QString contentId) {

    qDebug() << Q_FUNC_INFO;

    QTimer* playStatusInfoTimer;
    playSessionProperties* sessionProp = m_contentIdToSessionPropsMap[contentId];

    playStatusInfoTimer = new QTimer(this);
    playStatusInfoTimer->setSingleShot(false);

    connect(playStatusInfoTimer, SIGNAL(timeout()),
            this, SLOT(createPlayerStatusEvent()));

    qDebug() << Q_FUNC_INFO << "Starting player status timer!";

    playStatusInfoTimer->start(WYNK_PLAYER_STATUS_INTERVAL*1000);

    qDebug() << "Setting play status timer instance as session property...";
    sessionProp->playStatusTimer = playStatusInfoTimer;
    m_contentIdToSessionPropsMap[contentId] = sessionProp;
}

void WynkLoggingProxy::suspendPlayerStatusTimer(QString contentId) {

    qDebug() << Q_FUNC_INFO;

    playSessionProperties* sessionProp = m_contentIdToSessionPropsMap[contentId];

    if (NULL == sessionProp)
    {
        qDebug() << Q_FUNC_INFO << "session properties empty for ["
                 << contentId << "]!"
                 << "No action taken! Returning.";
        return;
    }

    if (NULL == sessionProp->playStatusTimer)
    {
        qDebug() << Q_FUNC_INFO << "Timer is NULL! Returning!";
        return;
    }

    if (sessionProp->playStatusTimer->isActive())
    {
        qDebug() << Q_FUNC_INFO << "Suspending player status timer!";
        sessionProp->playStatusTimer->stop();
    }
}

void WynkLoggingProxy::resumePlayerStatusTimer(QString contentId) {

    qDebug() << Q_FUNC_INFO;

    playSessionProperties* sessionProp = m_contentIdToSessionPropsMap[contentId];

    if (NULL == sessionProp)
    {
        qDebug() << Q_FUNC_INFO << "session properties empty for ["
                 << contentId << "]!"
                 << "No action taken! Returning.";
        return;
    }

    if (NULL == sessionProp->playStatusTimer)
    {
        qDebug() << Q_FUNC_INFO << "Timer is NULL! Returning!";
        return;
    }

    if (!sessionProp->playStatusTimer->isActive())
    {
        qDebug() << Q_FUNC_INFO << "Resuming player status timer!";
        sessionProp->playStatusTimer->start(WYNK_PLAYER_STATUS_INTERVAL*1000);
    }
}

void WynkLoggingProxy::destroyPlayerStatusTimer(QString contentId) {

    qDebug() << Q_FUNC_INFO;

    playSessionProperties* sessionProp = m_contentIdToSessionPropsMap[contentId];

    if (NULL == sessionProp)
    {
        qDebug() << Q_FUNC_INFO << "session properties empty for ["
                 << contentId << "]!"
                 << "No action taken! Returning.";
        return;
    }

    if (NULL == sessionProp->playStatusTimer)
    {
        qDebug() << Q_FUNC_INFO << "Timer is NULL! Returning!";
        return;
    }

    qDebug() << Q_FUNC_INFO << "Stopping player status timer!";

    disconnect(sessionProp->playStatusTimer, SIGNAL(timeout()),
               this, SLOT(createPlayerStatusEvent()));
    delete sessionProp->playStatusTimer;
    sessionProp->playStatusTimer = NULL;
}

void WynkLoggingProxy::createStreamUrlErrorEvent(QString eventPayload) {

    qDebug() << Q_FUNC_INFO;

    QJsonParseError err;
    err.error = QJsonParseError::NoError;
    QJsonDocument eventPayloadDoc = QJsonDocument::fromJson(eventPayload.toUtf8(), &err);
    QJsonObject eventPayloadObj, streamUrlErrorMetaObj,
                streamUrlErrorEventObj, streamUrlErrorEventPayload;
    QJsonValue contentId, cpName, errCode, errMsg;
    QJsonArray eventObjArray, customHeaderArr;

    if (err.error != QJsonParseError::NoError)
    {
        qWarning() << Q_FUNC_INFO << "Unable to parse json " << err.errorString();
        return;
    }

    eventPayloadObj = eventPayloadDoc.object();

    streamUrlErrorMetaObj.insert("is_registered", QJsonValue(isRegistered));

    // Parse and store "content_id" from eventPayload.
    contentId = eventPayloadObj["content_id"];
    if (!contentId.isNull() && contentId.isString())
    {
        qDebug() << Q_FUNC_INFO << "content_id parsed! Adding to meta obj" << contentId;
        streamUrlErrorMetaObj["content_id"] = contentId;
    }

    // Parse and store "cp_name" from eventPayload.
    cpName = eventPayloadObj["cp_name"];
    if (!cpName.isNull() && cpName.isString())
    {
        qDebug() << Q_FUNC_INFO << "cp_name parsed! Adding to meta obj" << cpName;
        streamUrlErrorMetaObj["cp_name"] = cpName;
    }

    // Parse and store "error_code" from eventPayload.
    errCode = eventPayloadObj["error_code"];
    if (!errCode.isNull() && errCode.isString())
    {
        qDebug() << Q_FUNC_INFO << "error_code parsed! Adding to meta obj" << errCode;
        streamUrlErrorMetaObj["error_code"] = errCode;
    }

    // Parse and store "error_message" from eventPayload.
    errMsg = eventPayloadObj["error_message"];
    if (!errMsg.isNull() && errMsg.isString())
    {
        qDebug() << Q_FUNC_INFO << "error_message parsed! Adding to meta obj" << errMsg;
        streamUrlErrorMetaObj["error_message"] = errMsg;
    }

    // play session id is created freshly for the stream url event.
    QString playSessionId;
    playSessionId = m_baseSchemaObj["uid"].toString() + "-" +
                    QString::number(QDateTime::currentMSecsSinceEpoch());
    streamUrlErrorMetaObj["play_session_id"] = playSessionId;

    // capture epoch time (in UTC/ms) for app click event.
    qint64 eventTs = QDateTime::currentMSecsSinceEpoch();

    // Append failed payloads, if any, to the events object array.
    appendFailedPayloads(eventObjArray, customHeaderArr);

    // Add event_type.
    QString eventType = "stream_url_error";

    QString eventTsStr = QDateTime::fromMSecsSinceEpoch(eventTs).toString(ISO_8601_DATE_TIME_STRING_FORMAT);

    qDebug() << eventType << " event generated at [" << eventTsStr << "]";

    QString customHeader = eventType + CUSTOM_HEADER_SEPARATOR + eventTsStr;
    customHeaderArr.push_back(customHeader);

    // Set event object to base schema first.
    streamUrlErrorEventObj = m_baseSchemaObj;

    // Add event timestamp and event type fields to event object.
    streamUrlErrorEventObj.insert("ts", QJsonValue(eventTs));
    streamUrlErrorEventObj.insert("event_type", eventType);

    // Add device boot event specific meta object to event object.
    streamUrlErrorEventObj.insert("meta", streamUrlErrorMetaObj);

    // Add to "events" array.
    eventObjArray.push_back(streamUrlErrorEventObj);

    // Create final stream url error event payload.
    streamUrlErrorEventPayload.insert("events", eventObjArray);

    qDebug() << Q_FUNC_INFO << eventType << " event payload created."
             << "Calling upload!";

    // Upload stream url error event.
    addPayloadsToMap(streamUrlErrorMetaObj, customHeader);
    uploadCriticalEvent(streamUrlErrorEventPayload, customHeaderArr);
}

void WynkLoggingProxy::createPlaybackErrorEvent(QString eventPayload,
                                              qint64 eventTs) {

    qDebug() << Q_FUNC_INFO;

    QJsonObject playbackErrMetaObj;
    QJsonValue isDrmContent;
    QString contentId = getFieldValue(eventPayload, "contentId");
    playSessionProperties* sessionProp;

    sessionProp = m_contentIdToSessionPropsMap[contentId];
    if (contentId.isEmpty())
    {
        qDebug() << Q_FUNC_INFO << "contentId not found!"
                 << "Not logging anything! Returning.";
        return;
    }
    else if (NULL == sessionProp)
    {
        qDebug() << Q_FUNC_INFO << "session properties empty for ["
                 << contentId << "]!"
                 << "Not logging anything! Returning.";
        return;
    }

    /* Create meta object for playback error event */

    // Initialize meta obj with player event base schema.
    qDebug() << Q_FUNC_INFO << "Adding player base schema values to "
             << "playback error meta obj: ";
    playbackErrMetaObj = sessionProp->playerEventBaseSchemaObj;

    // Add fixed values to meta obj.
    // TODO: currently these values are sent as NULL/zero.
    playbackErrMetaObj.insert("server_error_code", "0");
    playbackErrMetaObj.insert("server_error_notify_id", "null");
    playbackErrMetaObj.insert("bitrate", "-1");

    // Convert the log payload sent from client to json.
    QMap<QString, QString> playbackErrEventKeyMap;
    playbackErrEventKeyMap.insert("httpCode", "http_response_code");
    playbackErrEventKeyMap.insert("errorCode", "error_code");
    playbackErrEventKeyMap.insert("error", "error_message");
    playbackErrEventKeyMap.insert("isDRMContent", "is_drm_content");

    parseLogString(eventPayload, playbackErrMetaObj, playbackErrEventKeyMap);

    /* Meta object for playback error event created. */

    QJsonObject playbackErrEventObj, playbackErrEventPayload;
    QJsonArray eventObjArray, customHeaderArr;

    // Append failed payloads, if any, to the events object array.
    appendFailedPayloads(eventObjArray, customHeaderArr);

    // Add event_type.
    QString eventType = "error_playback";

    QString eventTsStr = QDateTime::fromMSecsSinceEpoch(eventTs).toString(ISO_8601_DATE_TIME_STRING_FORMAT);

    qDebug() << eventType << " event generated at [" << eventTsStr << "]";

    QString customHeader = eventType + CUSTOM_HEADER_SEPARATOR + eventTsStr;
    customHeaderArr.push_back(customHeader);

    // Set event object to base schema first.
    playbackErrEventObj = m_baseSchemaObj;

    // Add event timestamp and event type fields to event object.
    playbackErrEventObj.insert("ts", QJsonValue(eventTs));
    playbackErrEventObj.insert("event_type", eventType);
    isDrmContent = playbackErrMetaObj["is_drm_content"];
    if (!isDrmContent.isNull() && isDrmContent.isString())
    {
        qDebug() << Q_FUNC_INFO << "is_drm_content" << isDrmContent.toString();
        isDrmContent.toString() == "0" ? playbackErrMetaObj.insert("is_drm_content", QJsonValue("false"))
                                       : playbackErrMetaObj.insert("is_drm_content", QJsonValue("true"));
    }
    // Add playback error event-specific meta object to event object.
    playbackErrEventObj.insert("meta", playbackErrMetaObj);

    // Add to "events" array.
    eventObjArray.push_back(playbackErrEventObj);

    // Create final "error_playback" event payload.
    playbackErrEventPayload.insert("events", eventObjArray);

    qDebug() << Q_FUNC_INFO << "error_playback event payload created."
             << "Calling upload!";

    // Upload "error_playback" event.
    addPayloadsToMap(playbackErrMetaObj, customHeader);
    uploadCriticalEvent(playbackErrEventPayload, customHeaderArr);
}

void WynkLoggingProxy::uploadCriticalEvent(QJsonObject eventPayload,
                                           QJsonArray customHeaderArr) {

    qDebug() << Q_FUNC_INFO;
    if (LoggingServiceEnums::STATE_DISCONNECTED == m_networkStatus)
    {
        qDebug() << Q_FUNC_INFO << "Logging service is in STATE_DISCONNECTED. Skipping upload.";
        // aborting upload
        cleanupResources();
        return;
    }

    // capture epoch time (in UTC/ms) for event payload.
    qint64 payloadTs = QDateTime::currentMSecsSinceEpoch();
    eventPayload.insert("ts", QJsonValue(payloadTs));

    // create and add UUID before upload.
    eventPayload.insert("id", getUuidString());

    // Do a HTTPS POST of the critical event to Wynk backend.
    qDebug() << Q_FUNC_INFO
             << "Uploading CRITICAL event using HTTPS POST to WYNK...";

    // Upload compacted version of the JSON.
    QJsonDocument uploadDoc = QJsonDocument(eventPayload);
    QByteArray payload = uploadDoc.toJson(QJsonDocument::Compact);

    QNetworkRequest request(QUrl(m_uploadUrlForWynkBackend, QUrl::TolerantMode));
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    /* Format and add custom Synamedia header for tracking the payload. To be used
     * when parsing the response.
     */
    QJsonObject customHeaderObj;
    customHeaderObj.insert(WYNK_CUSTOM_HEADER_OBJECT_KEY, customHeaderArr);

    QJsonDocument customHeaderDoc = QJsonDocument(customHeaderObj);
    QByteArray headerStr = customHeaderDoc.toJson(QJsonDocument::Compact);

    request.setRawHeader(QByteArray(SYNAMEDIA_CUSTOM_HEADER_NAME), headerStr);

    QNetworkReply *reply = m_networkManager->post(request, payload);
    connect(reply, SIGNAL(finished()), this, SLOT(onEventUploadFinished()));

    if (reply && !m_ignoreSslErrors.isEmpty())
    {
        reply->ignoreSslErrors(m_ignoreSslErrors);
    }
}

void WynkLoggingProxy::onEventUploadFinished(void) {

    // get the response
    QNetworkReply *reply = (QNetworkReply *)sender();
    QString data = (QString) reply->readAll();

    qDebug() << Q_FUNC_INFO << "Response after Wynk event upload: " << data;

    if (reply->error() > 0)
    {
        qCritical() << Q_FUNC_INFO << "Error occured: " << reply->error() << " : "
            << reply->errorString();
    }

    // Parse the custom header object from the request to determine the request payload sent.
    QNetworkRequest request = reply->request();
    QByteArray customHeader = request.rawHeader(SYNAMEDIA_CUSTOM_HEADER_NAME);

    QJsonParseError err;
    err.error = QJsonParseError::NoError;
    QJsonDocument headerDoc = QJsonDocument::fromJson(customHeader, &err);
    QJsonArray headerArr;

    qDebug() << Q_FUNC_INFO << "Custom header value:" << headerDoc;

    if (err.error != QJsonParseError::NoError)
    {
        qCritical() << Q_FUNC_INFO << "Custom header could not be parsed!";
    }
    else
    {
        QJsonObject headerObj = headerDoc.object();

        QJsonValue headerVal = headerObj.value(WYNK_CUSTOM_HEADER_OBJECT_KEY);

        if (headerVal.isArray())
        {
            headerArr = headerVal.toArray();
            qDebug() << Q_FUNC_INFO << " Custom header array is: " << headerArr;
        }
    }

    switch (reply->error())
    {
        case QNetworkReply::NoError:
        {
            qDebug() << Q_FUNC_INFO << "NO ERROR" << endl;

            /* UPLOAD TO LOCAL S3 BUCKET WHEN EVENT UPLOAD SUCCEEDS.
             * The intention is to upload only the payloads of the succeeded
             * requests to the local server.
             */
            if (m_uploadToLocalServer && !headerArr.isEmpty())
            {
                uploadToLocalServer(headerArr);
            }
            else
            {
                qDebug() << Q_FUNC_INFO << "LOCAL_UPLOAD:: Not uploading to local server!";
            }

            // As upload has succeeded, the relevant headers can be cleared from m_attemptedPayloadMap.
            cleanupPayloadsMap(headerArr, true);
        }
        break;

        default:
        case QNetworkReply::TimeoutError :
        case QNetworkReply::HostNotFoundError :
        {
            qDebug() << Q_FUNC_INFO << "NETWORK REPLY ERROR";

            // Parse HTTP status code to see if query needs to be retried.
            QVariant errorCodeVal = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute);
            qint32 errorCode = 0;

            if (!errorCodeVal.isNull() && errorCodeVal.isValid())
            {
                errorCode = errorCodeVal.toInt();
                qDebug() << Q_FUNC_INFO << "ERROR CODE: [" << errorCode << "]";
                if (m_uploadToLocalServer)
                {
                    uploadErrToLocalServer(headerArr, errorCode, reply->errorString());
                }
            }
            else
            {
                qDebug() << Q_FUNC_INFO << "Error code not valid!";
            }

            // Resend is required only when http status code is 500, 502, 503.
            if (errorCode >= HTTP_STATUS_500 && errorCode <= HTTP_STATUS_503 &&
                errorCode != HTTP_STATUS_501)
            {
                qDebug() << Q_FUNC_INFO << "VALID ERROR SEEN! MUST RETRY UPLOAD!!!";
                addHeadersToResendList(headerArr);
            }
            else
            {
                // Remove concerned entries from payload map as resend is not needed.
                qDebug() << Q_FUNC_INFO << "Resend not needed since err code is [" << errorCode
                         << "]. Abandoning upload!";
                cleanupPayloadsMap(headerArr, false);
                cleanupResources();

                break;
            }
        }
        break;
    }

    reply->deleteLater(); // prevent memory leak
}

void WynkLoggingProxy::uploadToLocalServer(QJsonArray eventHeaders) {

    qDebug() << Q_FUNC_INFO;

    QJsonArray eventListForLocalUpload;

    if (eventHeaders.isEmpty())
    {
        qDebug() << Q_FUNC_INFO << "LOCAL_UPLOAD:: invalid header info sent! Returning.";
        return;
    }

    qDebug() << Q_FUNC_INFO << "Header list:" << eventHeaders;

    for (int i = 0; i < eventHeaders.size(); i++)
    {
        QJsonValue headerVal = eventHeaders[i];
        QString headerStr;

        if (!headerVal.isNull() && headerVal.isString())
        {
            headerStr = headerVal.toString();
        }

        if (headerStr.isNull() || headerStr.isEmpty())
        {
            continue;
        }

        if (m_attemptedPayloadMap.contains(headerStr))
        {
            // Construct the event payload using custom header.
            QJsonObject eventObj = constructEventBodyUsingHeader(headerStr);
            eventListForLocalUpload.push_back(eventObj);
        }
    }

    if (eventListForLocalUpload.isEmpty())
    {
        qDebug() << Q_FUNC_INFO << "LOCAL_UPLOAD:: no payloads found! Returning.";
        return;
    }

    qDebug() << Q_FUNC_INFO << "LOCAL_UPLOAD:: Uploading to local S3 bucket."
             << "Check bucket in 5 mins...";

    QNetworkRequest testRequest(m_uploadUrlForLocalServer);
    testRequest.setHeader(QNetworkRequest::ContentTypeHeader,
                                                   "application/json");

    QJsonObject localUploadObj;
    localUploadObj["wynkEvents"] = eventListForLocalUpload;
    QJsonDocument localUploadDoc(localUploadObj);

    /* Do a HTTPS POST of a compacted version of the JSON object
     * to local URL which will forward logs to S3 bucket.
     */
    qDebug() << Q_FUNC_INFO << "Doing an HTTPS POST to ["
             << m_uploadUrlForLocalServer << "]...";
    m_networkManager->post(testRequest, localUploadDoc.toJson(QJsonDocument::Compact));
}

void WynkLoggingProxy::uploadErrToLocalServer(QJsonArray eventHeaders,
                                    qint32 errorCode, QString errorString) {

    QJsonObject errObj;
    // capture current time in ISO 8601 format.
    QString currentTime = QDateTime::currentDateTimeUtc().toString(ISO_8601_DATE_TIME_STRING_FORMAT);

    if (eventHeaders.isEmpty() || errorString.isNull() || errorString.isEmpty())
    {
        qDebug() << Q_FUNC_INFO << "LOCAL_ERR_UPLOAD:: invalid header info sent! Returning.";
        return;
    }

    errObj.insert("failedEventHeaders", eventHeaders);
    errObj.insert("errorCode", errorCode);
    errObj.insert("errorString", errorString);
    errObj.insert("timestamp", currentTime);
    errObj.insert("userProperties", m_userPropertiesForLocalServer);

    qDebug() << Q_FUNC_INFO << "LOCAL_UPLOAD:: Uploading to local S3 bucket."
             << "Check bucket in 5 mins...";

    QJsonObject localUploadJsonObj;
    QJsonArray localUploadJsonArray;

    localUploadJsonArray.push_back(errObj);

    localUploadJsonObj["wynkEvents"] = localUploadJsonArray;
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

void WynkLoggingProxy::notifyClickEvent(const QString& eventType, const QString& eventPayload) {

    qDebug() << Q_FUNC_INFO << eventType << eventPayload;

    // Forward eventPayload tot the correct parser based on eventType.
    switch(m_eventStringToEnumMap[eventType])
    {
        // app click
        case WynkEvents::APP_CLICK:
            {
                qDebug() << Q_FUNC_INFO << "App click event received!";
                createAppClickEvent(eventPayload);
            }
            break;

        // asset click
        case WynkEvents::ASSET_CLICK:
            {
                qDebug() << Q_FUNC_INFO << "Asset click event received!";
                createAssetClickEvent(eventPayload);
            }
            break;

        // tab click
        case WynkEvents::TAB_CLICK:
            {
                qDebug() << Q_FUNC_INFO << "Tab click event received!";
                createTabClickEvent(eventPayload);
            }
            break;

        // popup visible
        case WynkEvents::POPUP_VISIBLE:
            {
                qDebug() << Q_FUNC_INFO << "Popup visible event received!";
                createPopupVisibleEvent(eventPayload);
            }
            break;

        // payment callback
        case WynkEvents::PAYMENT_CALLBACK:
            {
                qDebug() << Q_FUNC_INFO << "Payment callback event received!";
                createPaymentCallbackEvent(eventPayload);
            }
            break;

        // stream url error: error when creating playback session
        case WynkEvents::STREAM_URL_ERROR:
            {
                qDebug() << Q_FUNC_INFO << "Stream URL error event received!";
                createStreamUrlErrorEvent(eventPayload);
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

void WynkLoggingProxy::createAppClickEvent(QString eventPayload) {

    qDebug() << Q_FUNC_INFO;

    QJsonParseError err;
    err.error = QJsonParseError::NoError;
    QJsonDocument eventPayloadDoc = QJsonDocument::fromJson(eventPayload.toUtf8(), &err);
    QJsonObject eventPayloadObj, appClickMetaObj, appClickEventObj;
    QJsonValue action, sourceName;

    if (err.error != QJsonParseError::NoError)
    {
        qWarning() << Q_FUNC_INFO << "Unable to parse json " << err.errorString();
        return;
    }

    eventPayloadObj = eventPayloadDoc.object();

    // Parse and store "action" from eventPayload.
    action = eventPayloadObj["action"];
    if (!action.isNull() && action.isString())
    {
        qDebug() << Q_FUNC_INFO << "action parsed! Adding to meta obj" << action;
        appClickMetaObj["action"] = action;
    }

    // Parse and store "source_name" from eventPayload.
    sourceName = eventPayloadObj["source_name"];
    if (!sourceName.isNull() && sourceName.isString())
    {
        qDebug() << Q_FUNC_INFO << "source_name parsed! Adding to meta obj" << sourceName;
        appClickMetaObj["source_name"] = sourceName;
    }

    // capture epoch time (in UTC/ms) for app click event.
    qint64 eventTs = QDateTime::currentMSecsSinceEpoch();
    QString eventTsStr = QDateTime::fromMSecsSinceEpoch(eventTs).toString(ISO_8601_DATE_TIME_STRING_FORMAT);

    // Add event_type.
    QString eventType = "click";

    qDebug() << eventType << " event generated at [" << eventTsStr << "]";

    // Set event object to base schema first.
    appClickEventObj = m_baseSchemaObj;

    // Add event timestamp and event type fields to event object.
    appClickEventObj.insert("ts", QJsonValue(eventTs));
    appClickEventObj.insert("event_type", eventType);

    // Add device boot event specific meta object to event object.
    appClickEventObj.insert("meta", appClickMetaObj);

    // Add to non-critical event list.
    qDebug() << Q_FUNC_INFO << "Adding to non-critical event list!" << action;
    m_nonCriticalEventList.push_back(appClickEventObj);

    // Store custom header of non-critical event for later processing.
    QString customHeader = eventType + CUSTOM_HEADER_SEPARATOR + eventTsStr;
    addPayloadsToMap(appClickMetaObj, customHeader);
    m_nonCriticalEventCustomHeaderList.push_back(customHeader);
}

void WynkLoggingProxy::createAssetClickEvent(QString eventPayload) {

    qDebug() << Q_FUNC_INFO;

    QJsonParseError err;
    err.error = QJsonParseError::NoError;
    QJsonDocument eventPayloadDoc = QJsonDocument::fromJson(eventPayload.toUtf8(), &err);
    QJsonObject eventPayloadObj, assetClickMetaObj, assetClickEventObj;
    QJsonValue action, assetPosition, contentId, cpName, railId, railPosition, sourceName, assetName, cpId;
    QJsonValue planId, paymentStatus, paymentMethod, tId, customerId;

    if (err.error != QJsonParseError::NoError)
    {
        qWarning() << Q_FUNC_INFO << "Unable to parse json " << err.errorString();
        return;
    }

    eventPayloadObj = eventPayloadDoc.object();

    // Parse and store "action" from eventPayload.
    action = eventPayloadObj["action"];
    if (!action.isNull() && action.isString())
    {
        qDebug() << Q_FUNC_INFO << "action parsed! Adding to meta obj" << action;
        assetClickMetaObj["action"] = action;
    }

    // Parse and store "asset_position" from eventPayload.
    assetPosition = eventPayloadObj["asset_position"];
    if (!assetPosition.isNull() && assetPosition.isString())
    {
        qDebug() << Q_FUNC_INFO << "asset_position parsed! Adding to meta obj" << assetPosition;
        assetClickMetaObj["asset_position"] = assetPosition;
    }

    // Parse and store "content_id" from eventPayload.
    contentId = eventPayloadObj["content_id"];
    if (!contentId.isNull() && contentId.isString())
    {
        qDebug() << Q_FUNC_INFO << "content_id parsed! Adding to meta obj" << contentId;
        assetClickMetaObj["content_id"] = contentId;
    }

    // Parse and store "cp_name" from eventPayload.
    cpName = eventPayloadObj["cp_name"];
    if (!cpName.isNull() && cpName.isString())
    {
        qDebug() << Q_FUNC_INFO << "cp_name parsed! Adding to meta obj" << cpName;
        assetClickMetaObj["cp_name"] = cpName;
    }

    // Parse and store "rail_id" from eventPayload.
    railId = eventPayloadObj["rail_id"];
    if (!railId.isNull() && railId.isString())
    {
        // Rail id sent from CTAP will be of the form: "<rail_id>~<rail_position>".
        QString railIdStr = railId.toString().split("~", QString::SkipEmptyParts)[0];
        qDebug() << Q_FUNC_INFO << "rail_id parsed! Adding to meta obj" << railIdStr;
        assetClickMetaObj["rail_id"] = railIdStr;
    }

    // Parse and store "rail_position" from eventPayload.
    railPosition = eventPayloadObj["rail_position"];
    if (!railPosition.isNull() && railPosition.isString())
    {
        qDebug() << Q_FUNC_INFO << "railPosition parsed! Adding to meta obj" << railPosition;
        assetClickMetaObj["rail_position"] = railPosition;
    }

    // Parse and store "source_name" from eventPayload.
    sourceName = eventPayloadObj["source_name"];
    if (!sourceName.isNull() && sourceName.isString())
    {
        qDebug() << Q_FUNC_INFO << "source_name parsed! Adding to meta obj" << sourceName;
        assetClickMetaObj["source_name"] = sourceName;

        if (sourceName == "View Packs")
        {
            assetClickMetaObj["app_version"] = m_baseSchemaObj["av"];
            assetClickMetaObj["deviceId"] = m_baseSchemaObj["did"];
            assetClickMetaObj["box_version"] = m_baseSchemaObj["box_version"];
        }
    }

    // Parse and store "asset_name" from eventPayload.
    assetName = eventPayloadObj["asset_name"];
    if (!assetName.isNull() && assetName.isString())
    {
        qDebug() << Q_FUNC_INFO << "asset_name parsed! Adding to meta obj" << assetName;
        assetClickMetaObj["asset_name"] = assetName;
    }

    // Parse and store "cp_id" from eventPayload.
    cpId = eventPayloadObj["cp_id"];
    if (!cpId.isNull() && cpId.isString())
    {
        qDebug() << Q_FUNC_INFO << "cp_id parsed! Adding to meta obj" << cpId;
        assetClickMetaObj["cp_id"] = cpId;
    }

    // Parse and store "plan_id" from eventPayload.
    planId = eventPayloadObj["plan_id"];
    if (!planId.isNull() && planId.isString())
    {
        qDebug() << Q_FUNC_INFO << "plan_id parsed! Adding to meta obj" << planId;
        assetClickMetaObj["plan_id"] = planId;
    }

    // Parse and store "payment_status" from eventPayload.
    paymentStatus = eventPayloadObj["payment_status"];
    if (!paymentStatus.isNull() && paymentStatus.isString())
    {
        qDebug() << Q_FUNC_INFO << "payment_status parsed! Adding to meta obj" << paymentStatus;
        assetClickMetaObj["payment_status"] = paymentStatus;
    }

    // Parse and store "payment_method" from eventPayload.
    paymentMethod = eventPayloadObj["payment_method"];
    if (!paymentMethod.isNull() && paymentMethod.isString())
    {
        qDebug() << Q_FUNC_INFO << "payment_method parsed! Adding to meta obj" << paymentMethod;
        assetClickMetaObj["payment_method"] = paymentMethod;
    }

    // Parse and store "tid" from eventPayload.
    tId = eventPayloadObj["tid"];
    if (!tId.isNull() && tId.isString())
    {
        qDebug() << Q_FUNC_INFO << "tid parsed! Adding to meta obj" << tId;
        assetClickMetaObj["tid"] = tId;
    }

    // Parse and store "customer_id" from eventPayload.
    customerId = eventPayloadObj["customer_id"];
    if (!customerId.isNull() && customerId.isString())
    {
        qDebug() << Q_FUNC_INFO << "customer_id parsed! Adding to meta obj" << customerId;
        assetClickMetaObj["customer_id"] = customerId;
    }

    // capture epoch time (in UTC/ms) for app click event.
    qint64 eventTs = QDateTime::currentMSecsSinceEpoch();
    QString eventTsStr = QDateTime::fromMSecsSinceEpoch(eventTs).toString(ISO_8601_DATE_TIME_STRING_FORMAT);

    // Add event_type.
    QString eventType = "click";

    qDebug() << eventType << " event generated at [" << eventTsStr << "]";

    // Set event object to base schema first.
    assetClickEventObj = m_baseSchemaObj;

    // Add event timestamp and event type fields to event object.
    assetClickEventObj.insert("ts", QJsonValue(eventTs));
    assetClickEventObj.insert("event_type", eventType);

    // Add device boot event specific meta object to event object.
    assetClickEventObj.insert("meta", assetClickMetaObj);

    // Add to non-critical event list.
    qDebug() << Q_FUNC_INFO << "Adding to non-critical event list!" << action;
    m_nonCriticalEventList.push_back(assetClickEventObj);

    // Store custom header of non-critical event for later processing.
    QString customHeader = eventType + CUSTOM_HEADER_SEPARATOR + eventTsStr;
    addPayloadsToMap(assetClickMetaObj, customHeader);
    m_nonCriticalEventCustomHeaderList.push_back(customHeader);
}

void WynkLoggingProxy::createTabClickEvent(QString eventPayload) {

    qDebug() << Q_FUNC_INFO;

    QJsonParseError err;
    err.error = QJsonParseError::NoError;
    QJsonDocument eventPayloadDoc = QJsonDocument::fromJson(eventPayload.toUtf8(), &err);
    QJsonObject eventPayloadObj, tabClickMetaObj, tabClickEventObj;
    QJsonValue sourceName, assetName, cpId, paymentMethod, planId, tId;

    if (err.error != QJsonParseError::NoError)
    {
        qWarning() << Q_FUNC_INFO << "Unable to parse json " << err.errorString();
        return;
    }

    eventPayloadObj = eventPayloadDoc.object();

    // Parse and store "source_name" from eventPayload.
    sourceName = eventPayloadObj["source_name"];
    if (!sourceName.isNull() && sourceName.isString())
    {
        qDebug() << Q_FUNC_INFO << "source_name parsed! Adding to meta obj" << sourceName;
        tabClickMetaObj["source_name"] = sourceName;
    }

    // Parse and store "asset_name" from eventPayload.
    assetName = eventPayloadObj["asset_name"];
    if (!assetName.isNull() && assetName.isString())
    {
        qDebug() << Q_FUNC_INFO << "asset_name parsed! Adding to meta obj" << assetName;
        tabClickMetaObj["asset_name"] = assetName;
    }

    // Parse and store "cpid" from eventPayload.
    cpId = eventPayloadObj["cpid"];
    if (!cpId.isNull() && cpId.isString())
    {
        qDebug() << Q_FUNC_INFO << "cpid parsed! Adding to meta obj" << cpId;
        tabClickMetaObj["cpid"] = cpId;
    }

    // Parse and store "payment_method" from eventPayload.
    paymentMethod = eventPayloadObj["payment_method"];
    if (!paymentMethod.isNull() && paymentMethod.isString())
    {
        qDebug() << Q_FUNC_INFO << "payment_method parsed! Adding to meta obj" << paymentMethod;
        tabClickMetaObj["payment_method"] = paymentMethod;
    }

    // Parse and store "plan_id" from eventPayload.
    planId = eventPayloadObj["plan_id"];
    if (!planId.isNull() && planId.isString())
    {
        qDebug() << Q_FUNC_INFO << "plan_id parsed! Adding to meta obj" << planId;
        tabClickMetaObj["plan_id"] = planId;
    }

    // Parse and store "tid" from eventPayload.
    tId = eventPayloadObj["tid"];
    if (!tId.isNull() && tId.isString())
    {
        qDebug() << Q_FUNC_INFO << "tid parsed! Adding to meta obj" << tId;
        tabClickMetaObj["tid"] = tId;
    }

    // capture epoch time (in UTC/ms) for app click event.
    qint64 eventTs = QDateTime::currentMSecsSinceEpoch();
    QString eventTsStr = QDateTime::fromMSecsSinceEpoch(eventTs).toString(ISO_8601_DATE_TIME_STRING_FORMAT);

    // Add event_type.
    QString eventType = "screen_visible";

    qDebug() << eventType << " event generated at [" << eventTsStr << "]";

    // Set event object to base schema first.
    tabClickEventObj = m_baseSchemaObj;

    // Add event timestamp and event type fields to event object.
    tabClickEventObj.insert("ts", QJsonValue(eventTs));
    tabClickEventObj.insert("event_type", eventType);

    // Add device boot event specific meta object to event object.
    tabClickEventObj.insert("meta", tabClickMetaObj);

    // Add to non-critical event list.
    qDebug() << Q_FUNC_INFO << "Adding to non-critical event list!" << eventType;
    m_nonCriticalEventList.push_back(tabClickEventObj);

    // Store custom header of non-critical event for later processing.
    QString customHeader = eventType + CUSTOM_HEADER_SEPARATOR + eventTsStr;
    addPayloadsToMap(tabClickMetaObj, customHeader);
    m_nonCriticalEventCustomHeaderList.push_back(customHeader);
}

void WynkLoggingProxy::uploadNonCriticalEvents() {

    qDebug() << Q_FUNC_INFO;

    QJsonObject eventPayload;

    if (LoggingServiceEnums::STATE_DISCONNECTED == m_networkStatus)
    {
        qDebug() << Q_FUNC_INFO << "Either logging service is in STATE_DISCONNECTED OR "
            << "there are no critical events waiting for upload. "
            << "Skipping upload...";

        // aborting upload
        cleanupResources();
        return;
    }

    if (m_nonCriticalEventList.isEmpty() && m_failedPayloadHeaderList.isEmpty())
    {
        qDebug() << Q_FUNC_INFO << "No events to upload! Returning!";
        return;
    }

    // capture epoch time (in UTC/ms) for event payload.
    qint64 payloadTs = QDateTime::currentMSecsSinceEpoch();
    eventPayload.insert("ts", QJsonValue(payloadTs));

    // create and add UUID before upload.
    eventPayload.insert("id", getUuidString());

    QJsonArray eventObjArray, customHeaderArr;

    // Append failed payloads, if any, to the events object array.
    appendFailedPayloads(eventObjArray, customHeaderArr);

    /* Add non-critical events collected hitherto to events object array.
     * and clear the non-critical event list.
     */
    while (!m_nonCriticalEventList.isEmpty())
    {
        eventObjArray.push_back(m_nonCriticalEventList.last());
        m_nonCriticalEventList.removeLast();
    }

    // Generate custom header array for the accumulated non-critical events.
    while (!m_nonCriticalEventCustomHeaderList.isEmpty())
    {
        customHeaderArr.push_back(m_nonCriticalEventCustomHeaderList.last());
        m_nonCriticalEventCustomHeaderList.removeLast();
    }

    eventPayload.insert("events", eventObjArray);

    // TODO: see how to handle events that occur once this insert is done.

    // Do a HTTPS POST of the non-critical event to Wynk backend.
    qDebug() << Q_FUNC_INFO
             << "Uploading NON-CRITICAL event using HTTPS POST to WYNK...";

    // Upload compacted version of the JSON.
    QJsonDocument uploadDoc = QJsonDocument(eventPayload);
    QByteArray payload = uploadDoc.toJson(QJsonDocument::Compact);

    QNetworkRequest request(QUrl(m_uploadUrlForWynkBackend, QUrl::TolerantMode));
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    /* Format and add custom Synamedia header for tracking the payload. To be used
     * when parsing the response.
     */
    QJsonObject customHeaderObj;
    customHeaderObj.insert(WYNK_CUSTOM_HEADER_OBJECT_KEY, customHeaderArr);

    QJsonDocument customHeaderDoc = QJsonDocument(customHeaderObj);
    QByteArray headerStr = customHeaderDoc.toJson(QJsonDocument::Compact);

    request.setRawHeader(QByteArray(SYNAMEDIA_CUSTOM_HEADER_NAME), headerStr);

    QNetworkReply *reply = m_networkManager->post(request, payload);
    connect(reply, SIGNAL(finished()), this, SLOT(onEventUploadFinished()));

    if (reply && !m_ignoreSslErrors.isEmpty())
    {
        reply->ignoreSslErrors(m_ignoreSslErrors);
    }
}

QString WynkLoggingProxy::getNetworkQuality(int playbackBandwidth)
{
    // bps to kbps
    int bandwidth = playbackBandwidth/1000;
    QString networkQuality = "-1";

    if (bandwidth < WYNK_BW_LEVEL_AWFUL)
    {
        networkQuality = "0";
    }
    else if (bandwidth < WYNK_BW_LEVEL_INDIAN_POOR)
    {
        networkQuality = "1";
    }
    else if (bandwidth < WYNK_BW_LEVEL_POOR)
    {
        networkQuality = "2";
    }
    else if (bandwidth < WYNK_BW_LEVEL_MODERATE)
    {
        networkQuality = "3";
    }
    else if (bandwidth < WYNK_BW_LEVEL_GOOD)
    {
        networkQuality = "4";
    }
    else if (bandwidth >= WYNK_BW_LEVEL_GOOD)
    {
        networkQuality = "5";
    }

    qDebug() << Q_FUNC_INFO << "Network Quality" << networkQuality;

    return networkQuality;
}

QJsonObject WynkLoggingProxy::constructEventBodyUsingHeader(QString customHeader) {

    qDebug() << Q_FUNC_INFO << " header: " << customHeader;

    QString eventType;
    qint64 eventTs;

    /* Parse the "event_type", "ts" and "nq" (if present) fields from the header
     * to add to the body. As the "ts" is stored in the string format, convert it to ms.
     */
    QStringList eventInfo = customHeader.split(
                CUSTOM_HEADER_SEPARATOR, QString::SkipEmptyParts);

    eventType = eventInfo[0];
    eventTs = QDateTime::fromString(eventInfo[1],
                          ISO_8601_DATE_TIME_STRING_FORMAT).toMSecsSinceEpoch();

    qDebug() << Q_FUNC_INFO << " eventTs " << eventTs;

    QJsonObject metaObj = m_attemptedPayloadMap[customHeader];

    // Set event object to base schema first.
    QJsonObject eventObj = m_baseSchemaObj;

    // Add event timestamp, event type and nq (if present) fields to event object.
    eventObj.insert("ts", QJsonValue(eventTs));
    eventObj.insert("event_type", eventType);
    if (eventInfo.size() == 3)
    {
        eventObj.insert("nq", eventInfo[2]);
    }

    // Add meta object fetched from payload map to event object.
    eventObj.insert("meta", metaObj);

    qDebug() << Q_FUNC_INFO << "Event obj generated for [" << customHeader << "]";

    return eventObj;
}

void WynkLoggingProxy::addPayloadsToMap(QJsonObject metaEventObj,
                                        QString customHeader) {

    qDebug() << Q_FUNC_INFO;

    if (customHeader.isNull() || customHeader.isEmpty())
    {
        qDebug() << Q_FUNC_INFO << "Header sent is invalid! Returning.";
        return;
    }

    qDebug() << Q_FUNC_INFO << "Header list:" << m_failedPayloadHeaderList;

    /* If the buffer of resend payload headers is full, remove the first
     * element in the buffer and clean up the attempted payload map accordingly.
     * This way, newer events will be prioritised.
     */
    if (m_failedPayloadHeaderList.size() == WYNK_MAX_NO_OF_PAYLOADS_FOR_RESEND)
    {
        QString headerToBeRemoved = m_failedPayloadHeaderList.first();

        qDebug() << Q_FUNC_INFO << "Abandoning upload for [" << headerToBeRemoved
                 << "] as resend header buffer is full!";
        m_attemptedPayloadMap.remove(headerToBeRemoved);
        m_failedPayloadHeaderList.removeFirst();
    }

    qDebug() << Q_FUNC_INFO << "Adding payload for [" << customHeader << "] to map!";
    m_attemptedPayloadMap[customHeader] = metaEventObj;
}

void WynkLoggingProxy::addHeadersToResendList(QJsonArray headerArr) {

    qDebug() << Q_FUNC_INFO;

    if (headerArr.isEmpty())
    {
        qDebug() << Q_FUNC_INFO << "No headers sent! Nothing is added to resend key list.";
        return;
    }

    qDebug() << Q_FUNC_INFO << "Header list:" << headerArr;

    for (int i = 0; i < headerArr.size(); i++)
    {
        QJsonValue headerVal = headerArr[i];
        QString headerStr;

        if (!headerVal.isNull() && headerVal.isString())
        {
            headerStr = headerVal.toString();
        }

        if (headerStr.isNull() || headerStr.isEmpty())
        {
            continue;
        }

        /* If the buffer of resend payload headers is full, remove the first
         * element in the buffer and clean up the attempted payload map accordingly.
         */
        if (m_failedPayloadHeaderList.size() == WYNK_MAX_NO_OF_PAYLOADS_FOR_RESEND)
        {
            QString headerToBeRemoved = m_failedPayloadHeaderList.first();

            qDebug() << Q_FUNC_INFO << "Abandoning upload for [" << headerToBeRemoved
                     << "] as resend header buffer is full!";
            m_attemptedPayloadMap.remove(headerToBeRemoved);
            m_failedPayloadHeaderList.removeFirst();
        }
        qDebug() << Q_FUNC_INFO << "Adding [" << headerStr << "] to resend header list";
        m_failedPayloadHeaderList.push_back(headerStr);
    }

    qDebug() << Q_FUNC_INFO << "Resend header list is [" << m_failedPayloadHeaderList << "]";
}

void WynkLoggingProxy::appendFailedPayloads(QJsonArray &eventObjArray,
                                            QJsonArray &customHeaderArr) {

    qDebug() << Q_FUNC_INFO;

    if (0 == m_failedPayloadHeaderList.size())
    {
        qDebug() << Q_FUNC_INFO << "No failed payloads! Nothing to append!";
        return;
    }

    for (int i = 0; i < m_failedPayloadHeaderList.size(); i++)
    {
        QString failedPayloadHeader = m_failedPayloadHeaderList[i];

        if (m_attemptedPayloadMap.contains(failedPayloadHeader))
        {
            qDebug() << Q_FUNC_INFO << "Failed payload with header ["
                     << failedPayloadHeader << " found! Adding to events array.";

            // Construct event object using the custom header to retrieve payload.
            QJsonObject eventObj = constructEventBodyUsingHeader(failedPayloadHeader);

            // Add to "events" array.
            eventObjArray.push_back(eventObj);

            // Add the custom header of this payload to the custom header list.
            customHeaderArr.push_back(failedPayloadHeader);
        }
        else
        {
            qDebug() << Q_FUNC_INFO << "Header [" << failedPayloadHeader
                     << "] not found in payload map!";
        }
    }

    qDebug() << Q_FUNC_INFO << " Custom header array:" << customHeaderArr;

    // Clear failed payload header list.
    m_failedPayloadHeaderList.clear();
}

void WynkLoggingProxy::createPopupVisibleEvent(QString eventPayload) {

    qDebug() << Q_FUNC_INFO;

    QJsonParseError err;
    err.error = QJsonParseError::NoError;
    QJsonDocument eventPayloadDoc = QJsonDocument::fromJson(eventPayload.toUtf8(), &err);
    QJsonObject eventPayloadObj, popupVisibleMetaObj, popupVisibleEventObj, popupVisibleEventPayload;
    QJsonValue assetName, cpName, planId, popupTitle, popupSubTitle, sourcePage;
    QJsonArray eventObjArray, customHeaderArr;

    if (err.error != QJsonParseError::NoError)
    {
        qWarning() << Q_FUNC_INFO << "Unable to parse json " << err.errorString();
        return;
    }

    eventPayloadObj = eventPayloadDoc.object();

    // Parse and store "asset_name" from eventPayload.
    assetName = eventPayloadObj["asset_name"];
    if (!assetName.isNull() && assetName.isString())
    {
        qDebug() << Q_FUNC_INFO << "asset_name parsed! Adding to meta obj" << assetName;
        popupVisibleMetaObj["asset_name"] = assetName;
    }

    // Parse and store "cp_name" from eventPayload.
    cpName = eventPayloadObj["cp_name"];
    if (!cpName.isNull() && cpName.isString())
    {
        qDebug() << Q_FUNC_INFO << "cp_name parsed! Adding to meta obj" << cpName;
        popupVisibleMetaObj["cp_name"] = cpName;
    }

    // Parse and store "plan_id" from eventPayload.
    planId = eventPayloadObj["plan_id"];
    if (!planId.isNull() && planId.isString())
    {
        qDebug() << Q_FUNC_INFO << "plan_id parsed! Adding to meta obj" << planId;
        popupVisibleMetaObj["plan_id"] = planId;
    }

    // Parse and store "popup_subtitle" from eventPayload.
    popupSubTitle = eventPayloadObj["popup_subtitle"];
    if (!popupSubTitle.isNull() && popupSubTitle.isString())
    {
        qDebug() << Q_FUNC_INFO << "popup_subtitle parsed! Adding to meta obj" << popupSubTitle;
        popupVisibleMetaObj["popup_subtitle"] = popupSubTitle;
    }

    // Parse and store "popup_title" from eventPayload.
    popupTitle = eventPayloadObj["popup_title"];
    if (!popupTitle.isNull() && popupTitle.isString())
    {
        qDebug() << Q_FUNC_INFO << "popup_title parsed! Adding to meta obj" << popupTitle;
        popupVisibleMetaObj["popup_title"] = popupTitle;
    }

    // Parse and store "source_page" from eventPayload.
    sourcePage = eventPayloadObj["source_page"];
    if (!sourcePage.isNull() && sourcePage.isString())
    {
        qDebug() << Q_FUNC_INFO << "source_page parsed! Adding to meta obj" << sourcePage;
        popupVisibleMetaObj["source_page"] = sourcePage;
    }

    // capture epoch time (in UTC/ms) for app click event.
    qint64 eventTs = QDateTime::currentMSecsSinceEpoch();
    QString eventTsStr = QDateTime::fromMSecsSinceEpoch(eventTs).toString(ISO_8601_DATE_TIME_STRING_FORMAT);

    // Append failed payloads, if any, to the events object array.
    appendFailedPayloads(eventObjArray, customHeaderArr);

    // Add event_type.
    QString eventType = "popup_visible";

    qDebug() << eventType << " event generated at [" << eventTsStr << "]";

    // Set event object to base schema first.
    popupVisibleEventObj = m_baseSchemaObj;

    // Add event timestamp and event type fields to event object.
    popupVisibleEventObj.insert("ts", QJsonValue(eventTs));
    popupVisibleEventObj.insert("event_type", eventType);

    // Add device boot event specific meta object to event object.
    popupVisibleEventObj.insert("meta", popupVisibleMetaObj);

    // Add to "events" array.
    eventObjArray.push_back(popupVisibleEventObj);

    // Create final popup visibla event payload.
    popupVisibleEventPayload.insert("events", eventObjArray);

    qDebug() << Q_FUNC_INFO << eventType << " event payload created."
                 << "Calling upload!";

    // Store custom header of non-critical event for later processing.
    QString customHeader = eventType + CUSTOM_HEADER_SEPARATOR + eventTsStr;
    customHeaderArr.push_back(customHeader);

    addPayloadsToMap(popupVisibleMetaObj, customHeader);
    uploadCriticalEvent(popupVisibleEventPayload, customHeaderArr);
}

void WynkLoggingProxy::createPaymentCallbackEvent(QString eventPayload) {

    qDebug() << Q_FUNC_INFO;

    QJsonParseError err;
    err.error = QJsonParseError::NoError;
    QJsonDocument eventPayloadDoc = QJsonDocument::fromJson(eventPayload.toUtf8(), &err);
    QJsonObject eventPayloadObj, paymentCallbackMetaObj, paymentCallbackEventObj, paymentCallbackEventPayload;
    QJsonValue assetName, sourceName, cpId, paymentStatus, paymentMethod, planId, tId;
    QJsonArray eventObjArray, customHeaderArr;

    if (err.error != QJsonParseError::NoError)
    {
        qWarning() << Q_FUNC_INFO << "Unable to parse json " << err.errorString();
        return;
    }

    eventPayloadObj = eventPayloadDoc.object();

    // Parse and store "asset_name" from eventPayload.
    assetName = eventPayloadObj["asset_name"];
    if (!assetName.isNull() && assetName.isString())
    {
        qDebug() << Q_FUNC_INFO << "asset_name parsed! Adding to meta obj" << assetName;
        paymentCallbackMetaObj["asset_name"] = assetName;
    }

    // Parse and store "source_name" from eventPayload.
    sourceName = eventPayloadObj["source_name"];
    if (!sourceName.isNull() && sourceName.isString())
    {
        qDebug() << Q_FUNC_INFO << "source_name parsed! Adding to meta obj" << sourceName;
        paymentCallbackMetaObj["source_name"] = sourceName;
    }

    // Parse and store "cp_id" from eventPayload.
    cpId = eventPayloadObj["cp_id"];
    if (!cpId.isNull() && cpId.isString())
    {
        qDebug() << Q_FUNC_INFO << "cp_id parsed! Adding to meta obj" << cpId;
        paymentCallbackMetaObj["cp_id"] = cpId;
    }

    // Parse and store "payment_status" from eventPayload.
    paymentStatus = eventPayloadObj["payment_status"];
    if (!paymentStatus.isNull() && paymentStatus.isString())
    {
        qDebug() << Q_FUNC_INFO << "payment_status parsed! Adding to meta obj" << paymentStatus;
        paymentCallbackMetaObj["payment_status"] = paymentStatus;
    }

    // Parse and store "payment_method" from eventPayload.
    paymentMethod = eventPayloadObj["payment_method"];
    if (!paymentMethod.isNull() && paymentMethod.isString())
    {
        qDebug() << Q_FUNC_INFO << "payment_method parsed! Adding to meta obj" << paymentMethod;
        paymentCallbackMetaObj["payment_method"] = paymentMethod;
    }

    // Parse and store "plan_id" from eventPayload.
    planId = eventPayloadObj["plan_id"];
    if (!planId.isNull() && planId.isString())
    {
        qDebug() << Q_FUNC_INFO << "plan_id parsed! Adding to meta obj" << planId;
        paymentCallbackMetaObj["plan_id"] = planId;
    }

    // Parse and store "tid" from eventPayload.
    tId = eventPayloadObj["tid"];
    if (!tId.isNull() && tId.isString())
    {
        qDebug() << Q_FUNC_INFO << "tid parsed! Adding to meta obj" << tId;
        paymentCallbackMetaObj["tid"] = tId;
    }

    // capture epoch time (in UTC/ms) for app click event.
    qint64 eventTs = QDateTime::currentMSecsSinceEpoch();
    QString eventTsStr = QDateTime::fromMSecsSinceEpoch(eventTs).toString(ISO_8601_DATE_TIME_STRING_FORMAT);

    // Append failed payloads, if any, to the events object array.
    appendFailedPayloads(eventObjArray, customHeaderArr);

    // Add event_type.
    QString eventType = "payment_callback";

    qDebug() << eventType << " event generated at [" << eventTsStr << "]";

    // Set event object to base schema first.
    paymentCallbackEventObj = m_baseSchemaObj;

    // Add event timestamp and event type fields to event object.
    paymentCallbackEventObj.insert("ts", QJsonValue(eventTs));
    paymentCallbackEventObj.insert("event_type", eventType);

    // Add device boot event specific meta object to event object.
    paymentCallbackEventObj.insert("meta", paymentCallbackMetaObj);

    // Add to "events" array.
    eventObjArray.push_back(paymentCallbackEventObj);

    // Create final popup visibla event payload.
    paymentCallbackEventPayload.insert("events", eventObjArray);

    qDebug() << Q_FUNC_INFO << eventType << " event payload created."
                 << "Calling upload!";

    // Store custom header of non-critical event for later processing.
    QString customHeader = eventType + CUSTOM_HEADER_SEPARATOR + eventTsStr;
    customHeaderArr.push_back(customHeader);

    addPayloadsToMap(paymentCallbackMetaObj, customHeader);
    uploadCriticalEvent(paymentCallbackEventPayload, customHeaderArr);
}

void WynkLoggingProxy::cleanupPayloadsMap(QJsonArray headerArr,
                                          bool attemptSucceeded) {

    if (headerArr.isEmpty())
    {
        qDebug() << Q_FUNC_INFO << "No headers sent! Nothing to clean up.";
        return;
    }

    for (int i = 0; i < headerArr.size(); i++)
    {
        qDebug() << Q_FUNC_INFO << "Upload for event with header [" << headerArr[i]
                 << (attemptSucceeded ? "] has succeeded! " : "] has been abandoned! ")
                 << "Removing from payload map.";
        m_attemptedPayloadMap.remove(headerArr[i].toString());
    }
}

void WynkLoggingProxy::cleanupResources() {

    qDebug() << Q_FUNC_INFO << ": start";

    qDebug() << Q_FUNC_INFO << ": end";
}

