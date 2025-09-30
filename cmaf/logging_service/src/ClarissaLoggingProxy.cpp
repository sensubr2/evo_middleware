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
*  Task/Module Name    :  Clarissa Logging Proxy
*  File Name           :  ClarissaLoggingProxy.cpp
*  Author              :  Ruchi Gupta
*  Originated          :  24/03/22
*
*  Description         :  This class is responsible for formatting, processing
*                         and uploading the logs to the Clarissa backend.
*
******************************************************************************/

#include <QtNetwork/QNetworkAccessManager>
#include <QtNetwork/QNetworkReply>
#include <map>

#include "LoggingService.h"
#include "ClarissaLoggingProxy.h"
#include "TokenProvider.h"

using namespace CCL;

class DeviceInfoProvider : public DeviceInfoSupplier {
public:
    // default constructor
    DeviceInfoProvider() {
        m_lnbTypeMap["none"] = "Not Connected";
        m_lnbTypeMap["superSatcr"] = "dCSS";
        m_lnbTypeMap["satcrDevice1"] = "SatCr";
        m_lnbTypeMap["satcrDevice2"] = "SatCr";
        m_lnbTypeMap["universal"] = "Universal";
        m_lnbTypeMap["diseqc"] = "DiSEqC";
    }
    void setName(const QString& name)
    {
        m_name = name.toStdString();
    }

    void setOS(const QString& os)
    {
        m_os = os.toStdString();
    }

    void setAppVersion(const QString& appVersion)
    {
        m_appVersion = appVersion.toStdString();
    }

    void setSatelliteInfo(const QJsonObject& obj)
    {
        int notConnected = 0;
        SatelliteInfo satelliteInfo;
        satelliteInfo.setHomeSatellite(obj["homeSatellite"].toString().toStdString());

        if (!obj["rfConnectionTypes"].isArray())
        {
            return;
        }

        QJsonArray rfConnections = obj["rfConnectionTypes"].toArray();

        for (int i = 0; i < rfConnections.size(); i++)
        {
            QJsonValue js = rfConnections.at(i);
            if (!js.isObject()) {
                continue;
            }
            QJsonObject rfConn = js.toObject();
            auto lnbType = rfConn["lnbType"].toString().toStdString();

            if (m_lnbTypeMap.find(lnbType) != m_lnbTypeMap.end()) {
                lnbType = m_lnbTypeMap[lnbType];
            }

            if (lnbType == "Not Connected") {
                notConnected++;
            }

            satelliteInfo.emplace_back(lnbType, rfConn["satelliteName"].toString().toStdString());
        }

        // Before FTI all lnbType will be set as `Not Connected`
        // do not report FTI scenarios
        if (notConnected != rfConnections.size()) {
            m_satelliteInfo = satelliteInfo;
        }
    }

    std::string getName() const override
    {
        return m_name;
    }

    std::string getOs() const override
    {
        return m_os;
    }

    std::string getScreenSize() const override
    {
        return "auto";
    }

    std::string getScreenResolution() const override
    {
        return "auto";
    }

    std::string getAppVersion() const override
    {
        return m_appVersion;
    }

    const SatelliteInfo& getSatelliteInfo() const override
    {
        return m_satelliteInfo;
    }

private:
    std::string m_os;
    std::string m_name;
    std::string m_appVersion;
    SatelliteInfo m_satelliteInfo;
    std::map<std::string, std::string> m_lnbTypeMap;
};

ClarissaLoggingProxy* ClarissaLoggingProxy::GetInstance(QObject *parent) {

    qDebug() << Q_FUNC_INFO;
    static ClarissaLoggingProxy* m_pInstance;

    if (!m_pInstance)
    {
        m_pInstance = new ClarissaLoggingProxy(parent);
    }
    return m_pInstance;
}

ClarissaLoggingProxy::ClarissaLoggingProxy(QObject *parent) :
                             QObject(parent),
                             m_networkStatus(LoggingServiceEnums::STATE_IDLE),
                             m_client(NULL),
                             m_playerReporterInstance(NULL),
                             m_discoveryTimer(new QTimer(this)),
                             m_forceDiscovery(false)
{

    qDebug() << Q_FUNC_INFO;

    // Connect to signals on parent object.
    LoggingService* serviceObj = qobject_cast<LoggingService*>(this->parent());
    if(NULL == serviceObj)
        return;

    connect(serviceObj, SIGNAL(networkStatusChanged(const QString&)),
            this, SLOT(onConnectionStatusChanged (const QString&)));

    connect(serviceObj, SIGNAL(logReceived(const QString&, const QString&, const qint32&, const QString&)),
            this, SLOT(logReceivedSlot(const QString&, const QString&, const qint32&, const QString&)));

    connect(serviceObj, SIGNAL(deviceInfoJsonConstructed(const QByteArray&)),
            this, SLOT(processDeviceInfoJson(const QByteArray&)));

    connect(this, &ClarissaLoggingProxy::performDiscovery, this, &ClarissaLoggingProxy::performDiscoverySlot);

    m_discoveryParamsProvider = std::make_shared<DiscoveryParamsProvider>();
    m_tokenProvider = std::make_shared<TokenProvider>();
    m_deviceInfoProvider = std::make_shared<DeviceInfoProvider>();

    // Re-use QNetworkAccessManager instance from LoggingService.
    m_networkManager = serviceObj->getNetworkManagerInstance();
    m_tokenProvider->setNetworkAccessManager(m_networkManager);

    //To get discovery service url
    readCCLProxyConfig();

    // To get satellite info
    fetchRfConnectionsType();

    // discovery timer with 24Hrs interval
    m_discoveryTimer->setInterval(24 * 60 * 60 * 1000);

    // Connect the timer's timeout signal to a slot for handling the timer trigger.
    QObject::connect(m_discoveryTimer, &QTimer::timeout, [&]() {
        qDebug() << "Discovery Timer triggered! This will be called every 24 hours.";
        m_forceDiscovery = true;
        fetchRfConnectionsType();
    });

    m_discoveryTimer->start();
}

ClarissaLoggingProxy::~ClarissaLoggingProxy() {
    qDebug() << Q_FUNC_INFO;
}

void ClarissaLoggingProxy::fetchRfConnectionsType()
{
    QNetworkRequest req(QUrl(RF_CONNECTIONS_URL));
    QNetworkReply *reply = m_networkManager->get(req);

    connect(reply, &QNetworkReply::finished, this,
            &ClarissaLoggingProxy::processRfConnectionSlot);
}

void ClarissaLoggingProxy::processRfConnectionSlot()
{
    QNetworkReply *reply = qobject_cast<QNetworkReply*> (sender());

    if (!reply)
    {
        // fatal, this should never be the case
        qDebug() << "invalid reply object";
        return;
    }

    qDebug() << "HTTP " << reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() << " url=" << reply->request().url();

    if (reply->error() != QNetworkReply::NoError)
    {
        qDebug() << "CCL error fetching rfConnectionTypes\n\t" << reply->errorString();
        return;
    }

    if (reply->error() == QNetworkReply::NoError)
    {
        QJsonParseError err;
        QJsonDocument deviceInfoDoc = QJsonDocument::fromJson(reply->readAll(), &err);

        if (err.error == QJsonParseError::NoError)
        {
            /* success fetching response */
            m_deviceInfoProvider->setSatelliteInfo(deviceInfoDoc.object());
        }
        else
        {
            qWarning() << Q_FUNC_INFO << "Unable to parse json " << err.errorString();
        }
    }

    if (m_forceDiscovery) {
        fetchNWMConnectionState();
    }

    reply->deleteLater();
}

void ClarissaLoggingProxy::performDiscoverySlot()
{
    m_client->termSession();
    m_client->initSession(false);
    m_forceDiscovery = false;
}

void ClarissaLoggingProxy::processProxyConfiguration(const QJsonObject& loggingConfigurationsObj) {

    qDebug() << Q_FUNC_INFO;

    QJsonValue clarissaConfigVal = loggingConfigurationsObj.value("Clarissa");
    if (!clarissaConfigVal.isObject())
    {
        qDebug() << Q_FUNC_INFO << "Clarissa config object has wrong schema!";
        return;
    }
    QJsonObject clarissaConfigObj = clarissaConfigVal.toObject();
    if (clarissaConfigObj.isEmpty())
    {
        qDebug() << Q_FUNC_INFO << "Clarissa config object is empty!";
        return;
    }
    qDebug() << Q_FUNC_INFO << "Clarissa config obj: " << clarissaConfigObj;

    QVariantMap clarissaConfigMap = clarissaConfigObj.toVariantMap();

    m_eventList = clarissaConfigMap["eventList"].toStringList();
    if (m_eventList.isEmpty())
    {
        qDebug() << Q_FUNC_INFO << "Event List is empty!";
    }

    qDebug() << Q_FUNC_INFO << "Event List :" << m_eventList;

    m_tokenProvider->setIssuer(clarissaConfigMap["issuer"].toString());
    m_tokenProvider->setScope(clarissaConfigMap["scope"].toString());
    m_tokenProvider->setSoftwareId(clarissaConfigMap["softwareId"].toString());
    m_tokenProvider->setPersistedClientIdFilePath(clarissaConfigMap["clientIdFilePath"].toString());

    QJsonObject genreMappingObj = clarissaConfigObj["genreMapping"].toObject();
    if (genreMappingObj.isEmpty())
    {
        qDebug() << Q_FUNC_INFO << "genreMapping config object is empty!";
    }
    qDebug() << Q_FUNC_INFO << "genreMapping config obj: " << genreMappingObj;

    foreach(const QString& key, genreMappingObj.keys()) {
        QJsonValue value = genreMappingObj.value(key);
        qDebug() << "Key = " << key << ", Value = " << value.toString();
        m_genreMap.insert(key, value.toString());
    }
}

void ClarissaLoggingProxy::create(void) {
    qDebug() << Q_FUNC_INFO;

    // Create an string-to-enum mapping for the Clarissa events.
    m_QStringToEnum.insert("STB_POWER_ON", ClarissaEvent::STB_POWER_ON);
    m_QStringToEnum.insert("STB_STANDBY_IN", ClarissaEvent::STB_STANDBY_IN);
    m_QStringToEnum.insert("STB_STANDBY_OUT", ClarissaEvent::STB_STANDBY_OUT);
    m_QStringToEnum.insert("CREATE_CONVIVA_SESSION", ClarissaEvent::CREATE_SESSION);
    m_QStringToEnum.insert("CREATE_SESSION", ClarissaEvent::CREATE_SESSION);
    m_QStringToEnum.insert("UPDATE_SESSION", ClarissaEvent::UPDATE_SESSION);
    m_QStringToEnum.insert("BUFFERING_START", ClarissaEvent::BUFFERING_START);
    m_QStringToEnum.insert("BUFFERING_END", ClarissaEvent::BUFFERING_END);
    m_QStringToEnum.insert("PLAY", ClarissaEvent::PLAY);
    m_QStringToEnum.insert("RESUME", ClarissaEvent::RESUME);
    m_QStringToEnum.insert("PAUSE", ClarissaEvent::PAUSE);
    m_QStringToEnum.insert("EOF", ClarissaEvent::ENDOFFILE);
    m_QStringToEnum.insert("STOP", ClarissaEvent::STOP);
    m_QStringToEnum.insert("ERROR", ClarissaEvent::ERROR);
    m_QStringToEnum.insert("AUDIOLANGUAGE_CHANGED", ClarissaEvent::AUDIO_CHANGED);
    m_QStringToEnum.insert("SUBTITLELANGUAGE_CHANGED", ClarissaEvent::SUBTITLE_CHANGED);
    m_QStringToEnum.insert("SKIP_FORWARD", ClarissaEvent::SKIP_FORWARD);
    m_QStringToEnum.insert("SKIP_BACKWARD", ClarissaEvent::SKIP_BACKWARD);
    m_QStringToEnum.insert("TRICKMODE", ClarissaEvent::TRICKMODE);
    m_QStringToEnum.insert("BITRATE_SWITCH", ClarissaEvent::BITRATE_SWITCH);
    m_QStringToEnum.insert("STB_DISKSPIN_ON", ClarissaEvent::DISKSPIN_ON);
    m_QStringToEnum.insert("STB_DISKSPIN_OFF", ClarissaEvent::DISKSPIN_OFF);
    m_QStringToEnum.insert("SIGNAL_FAILURE", ClarissaEvent::SIGNAL_FAILURE);
    m_QStringToEnum.insert("SIGNAL_REGAINED", ClarissaEvent::SIGNAL_REGAINED);

    m_contentTypeMap.insert("LIVE", DictionaryEvent::CONTENT_TYPE::LIVE);
    m_contentTypeMap.insert("RECORDING", DictionaryEvent::CONTENT_TYPE::PVR);
    m_contentTypeMap.insert("CDVR", DictionaryEvent::CONTENT_TYPE::CDVR);
    m_contentTypeMap.insert("VOD", DictionaryEvent::CONTENT_TYPE::VOD);
    m_contentTypeMap.insert("VOD-PREVIEW", DictionaryEvent::CONTENT_TYPE::VOD);
    m_contentTypeMap.insert("TSTV-RESTART", DictionaryEvent::CONTENT_TYPE::RESTART);
    m_contentTypeMap.insert("TSTV-CATCHUP", DictionaryEvent::CONTENT_TYPE::CATCHUP);

    m_client= new ClarissaClient(
                          std::dynamic_pointer_cast<DiscoveryParamsSupplier>(m_discoveryParamsProvider),
                          std::dynamic_pointer_cast<TokenSupplier>(m_tokenProvider),
                          std::dynamic_pointer_cast<DeviceInfoSupplier>(m_deviceInfoProvider));

    /* Fetch NWM connection state and call CCL initSession() if NWM state is connected */
    fetchNWMConnectionState();

    qDebug() << Q_FUNC_INFO << "Exit";
}

void ClarissaLoggingProxy::destroy(void) {
    qDebug() << Q_FUNC_INFO;
    if (m_client)
    {
        delete m_client;
        m_client = NULL;
    }
}

void ClarissaLoggingProxy::notifyPlayerInit(const QString& eventPayload) {
    qDebug() << Q_FUNC_INFO;

    QJsonParseError err;
    QJsonDocument eventPayloadDoc = QJsonDocument::fromJson(eventPayload.toUtf8(), &err);
    QJsonObject eventPayloadObj;
    QJsonValue contentTitle, contentId, url, channelName, genre, seasonNumber, episodeNumber, seriesTitle;

    if (err.error != QJsonParseError::NoError)
    {
        qWarning() << Q_FUNC_INFO << "Unable to parse json " << err.errorString();
        return;
    }

    qDebug() << Q_FUNC_INFO << "playerInit event received.\n " << eventPayload;
    eventPayloadObj = eventPayloadDoc.object();

    // Parse "contentTitle" from eventPayload.
    contentTitle = eventPayloadObj["contentTitle"];
    if (!contentTitle.isNull() && contentTitle.isString())
    {
        qDebug() << Q_FUNC_INFO << "contentTitle parsed!" << contentTitle;
        m_playerSessionInfo.contentTitle = contentTitle.toString();
    }

    // Parse "contentId" from eventPayload.
    contentId = eventPayloadObj["contentId"];
    if (!contentId.isNull() && contentId.isString())
    {
        qDebug() << Q_FUNC_INFO << "contentId parsed!" << contentId;
        m_playerSessionInfo.contentId = contentId.toString();
    }

    // Parse "url" from eventPayload.
    url = eventPayloadObj["url"];
    if (!url.isNull() && url.isString())
    {
        qDebug() << Q_FUNC_INFO << "url parsed!" << url;
        m_playerSessionInfo.url = url.toString();
    }

    // Parse "channelName" from eventPayload.
    channelName = eventPayloadObj["channelName"];
    if (!channelName.isNull() && channelName.isString())
    {
        qDebug() << Q_FUNC_INFO << "channelName parsed!" << channelName;
        m_playerSessionInfo.channelName = channelName.toString();
    } else {
        m_playerSessionInfo.channelName = QString();
    }

    // Parse "genre" from eventPayload.
    genre = eventPayloadObj["genre"];
    if (!genre.isNull() && genre.isString())
    {
        qDebug() << Q_FUNC_INFO << "genre parsed!" << genre;
    }
    else if (!genre.isNull() && genre.isDouble())
    {
        qDebug() << Q_FUNC_INFO << "genre parsed!" << genre;
        genre = QString::number(genre.toDouble());
    }
    m_playerSessionInfo.genre = genre.toString();

    // Parse "seasonNumber" from eventPayload.
    seasonNumber = eventPayloadObj["seasonNumber"];
    if (!seasonNumber.isNull() && seasonNumber.isString())
    {
        qDebug() << Q_FUNC_INFO << "seasonNumber parsed!" << seasonNumber;
    }
    m_playerSessionInfo.seasonNumber = seasonNumber.toInt();

    // Parse "episodeNumber" from eventPayload.
    episodeNumber = eventPayloadObj["episodeNumber"];
    if (!episodeNumber.isNull() && episodeNumber.isString())
    {
        qDebug() << Q_FUNC_INFO << "episodeNumber parsed!" << episodeNumber;
    }
    m_playerSessionInfo.episodeNumber = episodeNumber.toInt();

    // Parse "seriesTitle" from eventPayload.
    seriesTitle = eventPayloadObj["seriesTitle"];
    if (!seriesTitle.isNull() && seriesTitle.isString())
    {
        qDebug() << Q_FUNC_INFO << "seriesTitle parsed!" << seriesTitle;
    }
    m_playerSessionInfo.seriesTitle = seriesTitle.toString();
}

void ClarissaLoggingProxy::notifySwitchIn(const QString& eventPayload) {
    qDebug() << Q_FUNC_INFO;

    QJsonParseError err;
    QJsonDocument eventPayloadDoc = QJsonDocument::fromJson(eventPayload.toUtf8(), &err);
    QJsonObject eventPayloadObj;
    QJsonValue channelName, contentId;

    if (err.error != QJsonParseError::NoError)
    {
        qWarning() << Q_FUNC_INFO << "Unable to parse json " << err.errorString();
        return;
    }

    qDebug() << Q_FUNC_INFO << "notifySwitchIn event received.\n " << eventPayload;
    eventPayloadObj = eventPayloadDoc.object();

    // Parse "channel_name" from eventPayload.
    channelName = eventPayloadObj["channel_name"];
    if (!channelName.isNull() && channelName.isString())
    {
        qDebug() << Q_FUNC_INFO << "channel_name parsed!" << channelName;
        m_playerSessionInfo.channelName = channelName.toString();
    } else {
        m_playerSessionInfo.channelName = QString();
    }

    // Parse "contentId" from eventPayload.
    contentId = eventPayloadObj["contentId"];
    if (!contentId.isNull() && contentId.isString())
    {
        qDebug() << Q_FUNC_INFO << "contentId parsed!" << contentId;
        m_playerSessionInfo.contentId = contentId.toString().toLower();
    }
}

void ClarissaLoggingProxy::writeEvent(const QString &event, const QString &msg) {

    qDebug() << Q_FUNC_INFO;

    // Check if ccl is already initialised.
    if (!m_client)
    {
        qDebug() << Q_FUNC_INFO << "CCL has not been initialised.";
        return;
    }

    ClarissaEvent clarissaEvent = m_QStringToEnum[event];
    qDebug() << Q_FUNC_INFO << "msg::" << msg << " event::" << event;

    switch (clarissaEvent)
    {
        case STB_POWER_ON:
        {
            std::shared_ptr<CE_AppDeviceMsg> powerOnMsg = CE_AppDeviceMsg::builder()
                                     .withEventType(CE_AppDeviceMsg::EVENT_TYPE::POWER_ON);

            qDebug() << Q_FUNC_INFO << "Calling writeEvent for STB_POWER_ON";
            m_client->writeEvent(std::move(powerOnMsg));
        }
        break;

        case STB_STANDBY_IN:
        {
            std::shared_ptr<CE_AppDeviceMsg> standbyInMsg = CE_AppDeviceMsg::builder()
                                        .withEventType(CE_AppDeviceMsg::EVENT_TYPE::STANDBY_ENTER);

            qDebug() << Q_FUNC_INFO << "Calling writeEvent for STB_STANDBY_IN";
            m_client->writeEvent(std::move(standbyInMsg));
        }
        break;

        case STB_STANDBY_OUT:
        {
            std::shared_ptr<CE_AppDeviceMsg> standbyOutMsg = CE_AppDeviceMsg::builder()
                                        .withEventType(CE_AppDeviceMsg::EVENT_TYPE::STANDBY_EXIT);

            qDebug() << Q_FUNC_INFO << "Calling writeEvent for STB_STANDBY_OUT";
            m_client->writeEvent(std::move(standbyOutMsg));
        }
        break;

        case DISKSPIN_ON:
        {
            std::shared_ptr<CE_AppDeviceMsg> diskReadyMsg = CE_AppDeviceMsg::builder()
                                        .withEventType(CE_AppDeviceMsg::EVENT_TYPE::DISK_READY);

            qDebug() << Q_FUNC_INFO << "Calling writeEvent for DISK_READY";
            m_client->writeEvent(std::move(diskReadyMsg));
        }
        break;

        case DISKSPIN_OFF:
        {
            std::shared_ptr<CE_AppDeviceMsg> diskSleepMsg = CE_AppDeviceMsg::builder()
                                        .withEventType(CE_AppDeviceMsg::EVENT_TYPE::DISK_SLEEP);

            qDebug() << Q_FUNC_INFO << "Calling writeEvent for DISK_SLEEP";
            m_client->writeEvent(std::move(diskSleepMsg));
        }
        break;

        case SIGNAL_FAILURE:
            notifySignalFailure();
        break;

        case SIGNAL_REGAINED:
            notifySignalRegain();
        break;

        case CREATE_SESSION:
        case UPDATE_SESSION:
        case BUFFERING_START:
        case BUFFERING_END:
        case PLAY:
        case PAUSE:
        case RESUME:
        case ENDOFFILE:
        case STOP:
        case ERROR:
        case AUDIO_CHANGED:
        case SUBTITLE_CHANGED:
        case SKIP_FORWARD:
        case SKIP_BACKWARD:
        case TRICKMODE:
        case BITRATE_SWITCH:
            notifyPlayerEvent(clarissaEvent, msg);
            break;

        case _DEFAULT:
        default:
            break;

    }
}

void ClarissaLoggingProxy::createClarissaSession(const QString &msg) {

    qDebug() << Q_FUNC_INFO;

    QString contentId;
    std::shared_ptr<CE_PlayerSessionEvent::Metadata> metadata;
    QString contentPlaybackType = getFieldValue(msg, "contentType");
    if (contentPlaybackType.isEmpty()) {
        qDebug() << Q_FUNC_INFO << "contentPlaybackType is invalid!";
        return;
    }

    m_contentType = m_contentTypeMap[contentPlaybackType];

    switch (m_contentType)
    {
        case DictionaryEvent::CONTENT_TYPE::LIVE:
            contentId = getFieldValue(msg, "contentId");
            if (contentId.isEmpty()) {
                qDebug() << Q_FUNC_INFO << "contentId is invalid!";
                return;
            }

            if (contentId == m_playerSessionInfo.contentId && m_playerSessionInfo.channelName.isEmpty()) {
                QString channelName = getFieldValue(msg, "channelName");
                qDebug() << Q_FUNC_INFO << "Updating channelName from CREATE_SESSION data " << channelName;
                if (!channelName.isEmpty()) {
                    m_playerSessionInfo.channelName = channelName;
                }
            }

            metadata = CE_PlayerSessionEvent::metadataBuilder()
                       .withChannelId(contentId.toStdString())
                       .withContentSource(CE_PlayerSessionEvent::Metadata::CONTENT_SOURCE::BROADCAST)
                       .withContentType(m_contentType)
                       .withChannelName(m_playerSessionInfo.contentId == contentId ? m_playerSessionInfo.channelName.toStdString() : "");
            break;
        case DictionaryEvent::CONTENT_TYPE::PVR:
            contentId = getFieldValue(msg, "contentId");
            if (contentId.isEmpty()) {
                qDebug() << Q_FUNC_INFO << "contentId is invalid!";
                return;
            }

            /* Event quadruplet from dCTAP is coming in the format dvb://a.b.c;d whereas the one from middleware is in the format dvb://a.b.c.d
             * So changing the semi-colon(;) to dot(.)
            */
            m_playerSessionInfo.contentId = m_playerSessionInfo.contentId.replace(";", ".").toLower();

            if (!m_playerSessionInfo.seriesTitle.isEmpty()) {
                metadata = CE_PlayerSessionEvent::metadataBuilder()
                                       .withContentId(m_playerSessionInfo.url == contentId ? m_playerSessionInfo.contentId.toStdString() : contentId.toStdString())
                                       .withContentSource(CE_PlayerSessionEvent::Metadata::CONTENT_SOURCE::LOCAL)
                                       .withContentType(m_contentType)
                                       .withContentTitle(m_playerSessionInfo.url == contentId ? m_playerSessionInfo.contentTitle.toStdString() : "")
                                       .withSeriesName(m_playerSessionInfo.url == contentId ? m_playerSessionInfo.seriesTitle.toStdString() : "")
                                       .withContentGenre(m_genreMap[m_playerSessionInfo.genre].toStdString());
            } else {
                metadata = CE_PlayerSessionEvent::metadataBuilder()
                                       .withContentId(m_playerSessionInfo.url == contentId ? m_playerSessionInfo.contentId.toStdString() : contentId.toStdString())
                                       .withContentSource(CE_PlayerSessionEvent::Metadata::CONTENT_SOURCE::LOCAL)
                                       .withContentType(m_contentType)
                                       .withContentTitle(m_playerSessionInfo.url == contentId ? m_playerSessionInfo.contentTitle.toStdString() : "")
                                       .withContentGenre(m_genreMap[m_playerSessionInfo.genre].toStdString());
            }

            /* Storing event quadruplet as contentId because all other PVR actions are getting notified with event quadruplet and not PEL:PVR://<id>*/
            contentId = m_playerSessionInfo.contentId;
            break;
        case DictionaryEvent::CONTENT_TYPE::CDVR:
        case DictionaryEvent::CONTENT_TYPE::VOD:
            contentId = getFieldValue(msg, "contentId");
            if (contentId.isEmpty()) {
                qDebug() << Q_FUNC_INFO << "contentId is invalid!";
                return;
            }

            if (m_playerSessionInfo.seasonNumber && m_playerSessionInfo.episodeNumber && !m_playerSessionInfo.seriesTitle.isEmpty()) {
                metadata = CE_PlayerSessionEvent::metadataBuilder()
                                       .withContentId(contentId.toStdString())
                                       .withContentSource(CE_PlayerSessionEvent::Metadata::CONTENT_SOURCE::STREAM)
                                       .withContentType(m_contentType)
                                       .withContentTitle(m_playerSessionInfo.contentId == contentId ? m_playerSessionInfo.contentTitle.toStdString() : "")
                                       .withSeriesSeasonNumber(m_playerSessionInfo.seasonNumber)
                                       .withSeriesEpisodeNumber(m_playerSessionInfo.episodeNumber)
                                       .withSeriesName(m_playerSessionInfo.contentId == contentId ? m_playerSessionInfo.seriesTitle.toStdString() : "")
                                       .withContentGenre(m_playerSessionInfo.genre.toStdString());
            } else {
                metadata = CE_PlayerSessionEvent::metadataBuilder()
                                       .withContentId(contentId.toStdString())
                                       .withContentSource(CE_PlayerSessionEvent::Metadata::CONTENT_SOURCE::STREAM)
                                       .withContentType(m_contentType)
                                       .withContentTitle(m_playerSessionInfo.contentId == contentId ? m_playerSessionInfo.contentTitle.toStdString() : "")
                                       .withContentGenre(m_playerSessionInfo.genre.toStdString());
            }
            break;
        case DictionaryEvent::CONTENT_TYPE::RESTART:
        case DictionaryEvent::CONTENT_TYPE::CATCHUP:
            contentId = getFieldValue(msg, "contentId");
            if (contentId.isEmpty()) {
                qDebug() << Q_FUNC_INFO << "contentId is invalid!";
                return;
            }

            if (m_playerSessionInfo.seasonNumber && m_playerSessionInfo.episodeNumber && !m_playerSessionInfo.seriesTitle.isEmpty()) {
                metadata = CE_PlayerSessionEvent::metadataBuilder()
                                       .withContentId(contentId.toStdString())
                                       .withContentSource(CE_PlayerSessionEvent::Metadata::CONTENT_SOURCE::STREAM)
                                       .withContentType(m_contentType)
                                       .withContentTitle(m_playerSessionInfo.contentId == contentId ? m_playerSessionInfo.contentTitle.toStdString() : "")
                                       .withChannelName(m_playerSessionInfo.contentId == contentId ? m_playerSessionInfo.channelName.toStdString() : "")
                                       .withSeriesSeasonNumber(m_playerSessionInfo.seasonNumber)
                                       .withSeriesEpisodeNumber(m_playerSessionInfo.episodeNumber)
                                       .withSeriesName(m_playerSessionInfo.contentId == contentId ? m_playerSessionInfo.seriesTitle.toStdString() : "")
                                       .withContentGenre(m_playerSessionInfo.genre.toStdString());
            } else {
                metadata = CE_PlayerSessionEvent::metadataBuilder()
                                       .withContentId(contentId.toStdString())
                                       .withContentSource(CE_PlayerSessionEvent::Metadata::CONTENT_SOURCE::STREAM)
                                       .withContentType(m_contentType)
                                       .withContentTitle(m_playerSessionInfo.contentId == contentId ? m_playerSessionInfo.contentTitle.toStdString() : "")
                                       .withChannelName(m_playerSessionInfo.contentId == contentId ? m_playerSessionInfo.channelName.toStdString() : "")
                                       .withContentGenre(m_playerSessionInfo.genre.toStdString());
            }
            break;
        default:
            break;
    }

    m_playerReporterInstance = std::make_shared<STBPlayerEventReporter>();
    m_client->addEventReporter(m_playerReporterInstance);
    m_playerReporterInstance->startSession(metadata);
    m_contentId = contentId;

}

void ClarissaLoggingProxy::stopClarissaSession(const QString &msg, bool forceStop) {

    qDebug() << Q_FUNC_INFO;

    QString contentPlaybackType = getFieldValue(msg, "contentType");
    if (contentPlaybackType.isEmpty()) {
        qDebug() << Q_FUNC_INFO << "contentPlaybackType is invalid!";
        return;
    }

    DictionaryEvent::CONTENT_TYPE contentType = m_contentTypeMap[contentPlaybackType];
    QString contentId;
    QString stopReason;

    if (contentType == DictionaryEvent::CONTENT_TYPE::LIVE) {
        contentId = getFieldValue(msg, "serviceId");
        stopReason = getFieldValue(msg, "stopReason");
    }
    else {
        contentId = getFieldValue(msg, "contentId");
    }
    qDebug() << Q_FUNC_INFO << "contentId=" << contentId << ", m_contentId=" << m_contentId << ", forceStop=" << forceStop;

    /* In case of moving from RB Playback to live, middleware is notifying stop with contentType as LIVE and reason as USER_RB_STOP.
    * So ignoring this notification as live still goes on. */
    if (stopReason == "USER_RB_STOP") {
        qDebug() << Q_FUNC_INFO << "Ignoring RB stop";
    }
    /* All events should be reported only after Clarissa session is created */
    else if (m_playerReporterInstance && m_playerReporterInstance->shouldReportEvents() && (contentId == m_contentId || forceStop)) {
        /* Notify player state */
        notifyStoppedState(msg);
        m_playerReporterInstance->stopSession();
        cleanup();
    } else {
        qDebug() << Q_FUNC_INFO << "there is no active player instance for the given contentId=" << contentId;
    }
}

void ClarissaLoggingProxy::notifyAudioChanged(const QString &msg) {

    qDebug() << Q_FUNC_INFO;

    QString audioLanguage, audioFormat;
    double position = -1;
    std::shared_ptr<CE_PlayerSettings::Metadata> playerSettingsMetadata;

    /* All events should be reported only after Clarissa session is created */
    if (m_playerReporterInstance && m_playerReporterInstance->shouldReportEvents()) {
        audioLanguage = getFieldValue(msg, "lang");
        if (audioLanguage.isEmpty()) {
            qDebug() << Q_FUNC_INFO << "audioLanguage is invalid!";
            return;
        }
        playerSettingsMetadata = CE_PlayerSettings::metadataBuilder()
                                           .withAudioTrack(audioLanguage.toStdString());
        m_playerReporterInstance->updateSettings(playerSettingsMetadata, position);

        audioFormat = getFieldValue(msg, "audioFormat");
        if (!audioFormat.isEmpty()) {
            std::shared_ptr<STBPlayerEventReporter::AudioTrack> audioTrack = std::make_shared<STBPlayerEventReporter::AudioTrack>(audioFormat.toStdString());
            m_playerReporterInstance->onTrackChange(audioTrack, position);
        }
    } else {
        qDebug() << Q_FUNC_INFO << "there is no active player instance";
    }
}

void ClarissaLoggingProxy::notifySubtitleChanged(const QString &msg) {

    qDebug() << Q_FUNC_INFO;

    QString subtitleLanguage;
    double position = -1;
    std::shared_ptr<CE_PlayerSettings::Metadata> playerSettingsMetadata;

    /* All events should be reported only after Clarissa session is created */
    if (m_playerReporterInstance && m_playerReporterInstance->shouldReportEvents()) {
        subtitleLanguage = getFieldValue(msg, "subtitleLanguage");
        if (subtitleLanguage.isEmpty()) {
            qDebug() << Q_FUNC_INFO << "subtitleLanguage is invalid!";
            return;
        }
        playerSettingsMetadata = CE_PlayerSettings::metadataBuilder()
                                           .withSubtitleTrack(subtitleLanguage.toStdString());
        m_playerReporterInstance->updateSettings(playerSettingsMetadata, position);
    } else {
        qDebug() << Q_FUNC_INFO << "there is no active player instance";
    }
}

void ClarissaLoggingProxy::notifyPlayerError(const QString &msg) {

    qDebug() << Q_FUNC_INFO;

    QString error;
    double position = -1;

    /* All events should be reported only after Clarissa session is created */
    if (m_playerReporterInstance && m_playerReporterInstance->shouldReportEvents()) {
        error = getFieldValue(msg, "error");
        if (error.isEmpty()) {
            qDebug() << Q_FUNC_INFO << "error string is invalid!";
            return;
        }
        m_playerReporterInstance->onError(error.toStdString(), position);
    } else {
        qDebug() << Q_FUNC_INFO << "there is no active player instance";
    }
}

void ClarissaLoggingProxy::notifyBufferStartState(const QString &msg) {

    qDebug() << Q_FUNC_INFO;

    QString positionStr;
    double position = -1;

    /* All events should be reported only after Clarissa session is created */
    if (m_playerReporterInstance && m_playerReporterInstance->shouldReportEvents()) {
        positionStr = getFieldValue(msg, "position");
        if (positionStr.isEmpty()) {
            qDebug() << Q_FUNC_INFO << "position is invalid!";
        }
        else {
            position = positionStr.toDouble();
        }

        m_playerReporterInstance->onStateChange(STBPlayerEventReporter::PLAYER_STATE::BUFFERING, position);
    } else {
        qDebug() << Q_FUNC_INFO << "there is no active player instance";
    }
}

void ClarissaLoggingProxy::notifyPauseState(const QString &msg) {

    qDebug() << Q_FUNC_INFO;

    QString positionStr;
    double position = -1;

    /* All events should be reported only after Clarissa session is created */
    if (m_playerReporterInstance && m_playerReporterInstance->shouldReportEvents()) {
        positionStr = getFieldValue(msg, "position");
        if (positionStr.isEmpty()) {
            qDebug() << Q_FUNC_INFO << "position is invalid!";
        }
        else {
            position = positionStr.toDouble();
        }

        m_playerReporterInstance->onStateChange(STBPlayerEventReporter::PLAYER_STATE::PAUSED, position);
    } else {
        qDebug() << Q_FUNC_INFO << "there is no active player instance";
    }
}

void ClarissaLoggingProxy::notifyPlayState(const QString &msg) {

    qDebug() << Q_FUNC_INFO;

    QString positionStr, audioLanguage, subtitleLanguage, audioFormat;
    double position = -1;
    std::shared_ptr<CE_PlayerSettings::Metadata> playerSettingsMetadata;

    /* All events should be reported only after Clarissa session is created */
    if (m_playerReporterInstance && m_playerReporterInstance->shouldReportEvents()) {
        positionStr = getFieldValue(msg, "position");
        if (positionStr.isEmpty()) {
            qDebug() << Q_FUNC_INFO << "position is invalid!";
        }
        else {
            position = positionStr.toDouble();
        }

        audioLanguage = getFieldValue(msg, "lang");
        subtitleLanguage = getFieldValue(msg, "subtitleLanguage");
        audioFormat = getFieldValue(msg, "audioFormat");

        m_playerReporterInstance->onStateChange(STBPlayerEventReporter::PLAYER_STATE::PLAYING, position);

        if (!audioLanguage.isEmpty() || !subtitleLanguage.isEmpty()) {
            playerSettingsMetadata = CE_PlayerSettings::metadataBuilder()
                                                       .withAudioTrack(audioLanguage.toStdString())
                                                       .withSubtitleTrack(subtitleLanguage.toStdString());
            m_playerReporterInstance->updateSettings(playerSettingsMetadata, position);
        }

        if (!audioFormat.isEmpty()) {
            std::shared_ptr<STBPlayerEventReporter::AudioTrack> audioTrack = std::make_shared<STBPlayerEventReporter::AudioTrack>(audioFormat.toStdString());
            m_playerReporterInstance->onTrackChange(audioTrack, position);
        }

    } else {
        qDebug() << Q_FUNC_INFO << "there is no active player instance";
    }
}

void ClarissaLoggingProxy::notifyStoppedState(const QString &msg) {

    qDebug() << Q_FUNC_INFO;

    QString positionStr;
    double position = -1;

    /* All events should be reported only after Clarissa session is created */
    if (m_playerReporterInstance && m_playerReporterInstance->shouldReportEvents()) {
        positionStr = getFieldValue(msg, "position");
        if (positionStr.isEmpty()) {
            qDebug() << Q_FUNC_INFO << "position is invalid!";
        }
        else {
            position = positionStr.toDouble();
        }

        m_playerReporterInstance->onStateChange(STBPlayerEventReporter::PLAYER_STATE::STOPPED, position);
    } else {
        qDebug() << Q_FUNC_INFO << "there is no active player instance";
    }
}

void ClarissaLoggingProxy::notifyEof(const QString &msg) {

    qDebug() << Q_FUNC_INFO;

    QString positionStr;
    double position = -1;

    /* All events should be reported only after Clarissa session is created */
    if (m_playerReporterInstance && m_playerReporterInstance->shouldReportEvents()) {
        positionStr = getFieldValue(msg, "position");
        if (positionStr.isEmpty()) {
            qDebug() << Q_FUNC_INFO << "position is invalid!";
        }
        else {
            position = positionStr.toDouble();
        }

        m_playerReporterInstance->onEndOfContent(position);
    } else {
        qDebug() << Q_FUNC_INFO << "there is no active player instance";
    }
}

void ClarissaLoggingProxy::notifyPositionChange(const QString &msg) {

    qDebug() << Q_FUNC_INFO;

    QString positionStr;

    /* All events should be reported only after Clarissa session is created */
    if (m_playerReporterInstance && m_playerReporterInstance->shouldReportEvents()) {
        positionStr = getFieldValue(msg, "position");
        if (positionStr.isEmpty()) {
            qDebug() << Q_FUNC_INFO << "position is invalid!";
            return;
        }

        m_playerReporterInstance->onPositionDiscontinuity(positionStr.toDouble());
    } else {
        qDebug() << Q_FUNC_INFO << "there is no active player instance";
    }
}

void ClarissaLoggingProxy::notifySeek(const QString &msg) {

    qDebug() << Q_FUNC_INFO;

    QString positionStr;

    /* All events should be reported only after Clarissa session is created */
    if (m_playerReporterInstance && m_playerReporterInstance->shouldReportEvents()) {
        positionStr = getFieldValue(msg, "position");
        if (positionStr.isEmpty()) {
            qDebug() << Q_FUNC_INFO << "position is invalid!";
            return;
        }

        m_playerReporterInstance->onSeek(positionStr.toDouble());
    } else {
        qDebug() << Q_FUNC_INFO << "there is no active player instance";
    }
}

void ClarissaLoggingProxy::notifyBitRateSwitch(const QString &msg) {

    qDebug() << Q_FUNC_INFO;

    QString bitRate;
    QString positionStr;
    double position = -1;

    /* All events should be reported only after Clarissa session is created */
    if (m_playerReporterInstance && m_playerReporterInstance->shouldReportEvents()) {
        bitRate = getFieldValue(msg, "bitRate");
        if (bitRate.isEmpty()) {
            qDebug() << Q_FUNC_INFO << "bitRate is invalid!";
            return;
        }

        positionStr = getFieldValue(msg, "position");
        if (positionStr.isEmpty()) {
            qDebug() << Q_FUNC_INFO << "position is invalid!";
        }
        else {
            position = positionStr.toDouble();
        }

        std::shared_ptr<STBPlayerEventReporter::VideoTrack> videoTrack = std::make_shared<STBPlayerEventReporter::VideoTrack>(
                                                                                bitRate.toInt(),
                                                                                STBPlayerEventReporter::VideoTrack::VALUE_NOT_SET,
                                                                                STBPlayerEventReporter::VideoTrack::VALUE_NOT_SET,
                                                                                STBPlayerEventReporter::VideoTrack::VALUE_NOT_SET,
                                                                                "");
        m_playerReporterInstance->onTrackChange(videoTrack, position);
    } else {
        qDebug() << Q_FUNC_INFO << "there is no active player instance";
    }
}

void ClarissaLoggingProxy::updateLiveClarissaSession(const QString &msg) {

    qDebug() << Q_FUNC_INFO;

    QString contentTitle, eventId, serviceId, genre, channelName;
    std::shared_ptr<CE_PlayerSessionEvent::Metadata> metadata;

    /* All events should be reported only after Clarissa session is created */
    if (m_playerReporterInstance && m_playerReporterInstance->shouldReportEvents()) {
        contentTitle = getFieldValue(msg, "contentTitle");
        if (contentTitle.isEmpty()) {
            qDebug() << Q_FUNC_INFO << "contentTitle is invalid!";
            return;
        }

        eventId = getFieldValue(msg, "eventId");
        if (eventId.isEmpty()) {
            qDebug() << Q_FUNC_INFO << "eventId is invalid!";
            return;
        }

        serviceId = getFieldValue(msg, "serviceId");
        if (serviceId.isEmpty()) {
            qDebug() << Q_FUNC_INFO << "serviceId is invalid!";
            return;
        }

        genre = getFieldValue(msg, "genre");
        if (genre.isEmpty()) {
            qDebug() << Q_FUNC_INFO << "genre is not sent!";
        }

        if (m_playerSessionInfo.channelName.isEmpty()) {
            channelName = getFieldValue(msg, "channelName");
            qDebug() << Q_FUNC_INFO << "updating channelName from UPDATE_SESSION data " << channelName;
            if (!channelName.isEmpty()) {
                m_playerSessionInfo.channelName = channelName;
            }
        }

        metadata = CE_PlayerSessionEvent::metadataBuilder()
                       .withChannelId(serviceId.toStdString())
                       .withContentSource(CE_PlayerSessionEvent::Metadata::CONTENT_SOURCE::BROADCAST)
                       .withContentType(DictionaryEvent::CONTENT_TYPE::LIVE)
                       .withChannelName(m_playerSessionInfo.channelName.toStdString())
                       .withContentId(eventId.toStdString())
                       .withContentTitle(contentTitle.toStdString())
                       .withContentGenre(m_genreMap[genre].toStdString())
                       .withChannelGenre(m_genreMap[genre].toStdString());

        m_playerReporterInstance->updateSession(metadata);
    } else {
        qDebug() << Q_FUNC_INFO << "there is no active player instance";
    }
}

void ClarissaLoggingProxy::notifySignalFailure() {

    qDebug() << Q_FUNC_INFO;

    double position = -1;

    if (m_playerReporterInstance && m_playerReporterInstance->shouldReportEvents()) {
        if (m_contentType == DictionaryEvent::CONTENT_TYPE::LIVE) {
            m_playerReporterInstance->onError("SIGNAL_LOST", position);
            m_playerReporterInstance->onStateChange(STBPlayerEventReporter::PLAYER_STATE::STOPPED, position);
        } else {
            qDebug() << Q_FUNC_INFO << "ignoring signal_lost msg as it occurred during non-linear playback";
        }
    } else {
        qDebug() << Q_FUNC_INFO << "there is no active player instance. so reporting as appDeviceMsg";
        std::shared_ptr<CE_AppDeviceMsg> signalLostMsg = CE_AppDeviceMsg::builder()
                                        .withEventType(CE_AppDeviceMsg::EVENT_TYPE::SIGNAL_LOST);

        m_client->writeEvent(std::move(signalLostMsg));
    }
}

void ClarissaLoggingProxy::notifySignalRegain() {

    qDebug() << Q_FUNC_INFO;

    double position = -1;

    if (m_playerReporterInstance && m_playerReporterInstance->shouldReportEvents()) {
        if (m_contentType == DictionaryEvent::CONTENT_TYPE::LIVE) {
            m_playerReporterInstance->onStateChange(STBPlayerEventReporter::PLAYER_STATE::PLAYING, position);
        } else {
            qDebug() << Q_FUNC_INFO << "ignoring signal_regained msg as it occurred during non-linear playback";
        }
    } else {
        qDebug() << Q_FUNC_INFO << "there is no active player instance. so reporting as appDeviceMsg";
        std::shared_ptr<CE_AppDeviceMsg> signalRegainMsg = CE_AppDeviceMsg::builder()
                                        .withEventType(CE_AppDeviceMsg::EVENT_TYPE::SIGNAL_AQUIRED);

        m_client->writeEvent(std::move(signalRegainMsg));
    }
}

void ClarissaLoggingProxy::cleanup() {

    qDebug() << Q_FUNC_INFO;

    m_playerReporterInstance = nullptr;
    m_contentId = QString();
}
void ClarissaLoggingProxy::notifyPlayerEvent(const ClarissaEvent &event, const QString &msg) {

    qDebug() << Q_FUNC_INFO;

    QString contentPlaybackType = getFieldValue(msg, "contentType");
    if (contentPlaybackType.isEmpty()) {
        qDebug() << Q_FUNC_INFO << "contentPlaybackType is invalid!";
    }

    DictionaryEvent::CONTENT_TYPE contentType = m_contentTypeMap[contentPlaybackType];
    QString contentId;

    if (contentType == DictionaryEvent::CONTENT_TYPE::LIVE) {
        contentId = getFieldValue(msg, "serviceId");
        if (contentId.isEmpty()) {
            qDebug() << Q_FUNC_INFO << "serviceId is empty, trying contentId!";
            contentId = getFieldValue(msg, "contentId");
        }

    }
    else {
        contentId = getFieldValue(msg, "contentId");
    }

    qDebug() << Q_FUNC_INFO << "contentId=" << contentId << ", m_contentId=" << m_contentId <<", event=" << event;

    if ((!contentId.isEmpty()) && (!m_contentId.isEmpty())
        && (m_contentId != contentId)) {
        if (event == CREATE_SESSION) {
           stopClarissaSession(msg, true);
        } else {
            qDebug() << Q_FUNC_INFO << "Event received after session close!"
                << "Mismatched event received:" << event;
            return;
        }
    }

    switch (event) {
        case CREATE_SESSION:
            createClarissaSession(msg);
            break;
        case UPDATE_SESSION:
            updateLiveClarissaSession(msg);
            break;
        case BITRATE_SWITCH:
            notifyBitRateSwitch(msg);
            break;
        case BUFFERING_START:
            notifyBufferStartState(msg);
            break;
        case PAUSE:
            notifyPauseState(msg);
            break;
        case BUFFERING_END:
        case PLAY:
        case RESUME:
            notifyPlayState(msg);
            break;
        case ENDOFFILE:
            notifyEof(msg);
            break;
        case STOP:
            stopClarissaSession(msg);
            break;
        case ERROR:
            notifyPlayerError(msg);
            break;
        case AUDIO_CHANGED:
            notifyAudioChanged(msg);
            break;
        case SUBTITLE_CHANGED:
            notifySubtitleChanged(msg);
            break;
        case SKIP_FORWARD:
        case SKIP_BACKWARD:
            notifyPositionChange(msg);
            break;
        case TRICKMODE:
            notifySeek(msg);
            break;
        case _DEFAULT:
        default:
            break;
    }
}

void ClarissaLoggingProxy::logReceivedSlot(const QString &category,
                                const QString &event,
                                const qint32 &level,
                                const QString &msg) {

    qDebug() << Q_FUNC_INFO << "CLARISSA - CATEGORY::" << category << "EVENT::" << event << " MSG: " << msg;

    Q_UNUSED(category);
    Q_UNUSED(level);

    if (!m_eventList.contains(event))
    {
        qDebug() << Q_FUNC_INFO << event << "is not relevant for Clarissa! Skipping.";
        return;
    }

    writeEvent(event, msg);
}

void ClarissaLoggingProxy::processDeviceInfoJson(const QByteArray &deviceInfoJson)
{
    qDebug() << Q_FUNC_INFO << "deviceInfo obj received!";


    do {
        QJsonParseError err;
        QJsonDocument deviceInfoDoc = QJsonDocument::fromJson(deviceInfoJson, &err);
        QString os;

        if (err.error != QJsonParseError::NoError)
        {
            qWarning() << Q_FUNC_INFO << "Unable to parse json " << err.errorString();
            break;
        }

        QJsonObject deviceInfoObj = deviceInfoDoc.object();

        // Parse and operatingSystemName.
        const QJsonValueRef& operatingSystemName = deviceInfoObj["operatingSystemName"];
        if (!operatingSystemName.isNull() && operatingSystemName.isString())
        {
            qDebug() << Q_FUNC_INFO << "operatingSystemName parsed # " << operatingSystemName;
            os += operatingSystemName.toString();
        }

        // Parse operatingSystemVersion.
        const QJsonValueRef& operatingSystemVersion = deviceInfoObj["operatingSystemVersion"];
        if (!operatingSystemVersion.isNull() && operatingSystemVersion.isString())
        {
            qDebug() << Q_FUNC_INFO << "operatingSystemVersion parsed # " << operatingSystemVersion;
            os += " " + operatingSystemVersion.toString();
        }

        m_deviceInfoProvider->setOS(os);

        // Parse MRS version
        const QJsonValueRef& mrsReleaseNumber = deviceInfoObj["applicationVersion"];
        if (!mrsReleaseNumber.isNull() && mrsReleaseNumber.isString()) {
            qDebug() << Q_FUNC_INFO << "MRS release number parsed # " << mrsReleaseNumber.toString();
            m_deviceInfoProvider->setAppVersion(mrsReleaseNumber.toString());
        }

        // Parse deviceModel
        const QJsonValueRef& deviceModelName = deviceInfoObj["deviceModelName"];
        if (!deviceModelName.isNull() && deviceModelName.isString()) {
            qDebug() << Q_FUNC_INFO << "deviceModelName parsed # " << deviceModelName.toString();
            m_deviceInfoProvider->setName(deviceModelName.toString());
        }
    } while (false);

    disconnect(parent(), SIGNAL(deviceInfoJsonConstructed(const QByteArray&)),
               this, SLOT(processDeviceInfoJson(const QByteArray&)));
}

void ClarissaLoggingProxy::onConnectionStatusChanged(const QString& nwStatusChangedEvent) {

    qDebug() << Q_FUNC_INFO << "event: " << nwStatusChangedEvent;
    // Update network state.
    if (nwStatusChangedEvent == "STB_DISCONNECT")
    {
        setNetworkState(LoggingServiceEnums::STATE_DISCONNECTED);
    }
    else if (nwStatusChangedEvent == "STB_CONNECT")
    {
        setNetworkState(LoggingServiceEnums::STATE_CONNECTED);
        qDebug() << "Calling CCL initSession as the NWM status is connected. m_forceDiscovery: " << m_forceDiscovery << endl;
        if (m_forceDiscovery)
        {
            emit performDiscovery();
        }
        else
        {
            m_client->initSession(false);
        }
    }
    else
    {
        qDebug() << Q_FUNC_INFO << " onConnectionStatusChanged:: Invalid event";
    }
}

QString ClarissaLoggingProxy::getFieldValue(const QString &logLine, const QString &fieldName) {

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

std::shared_ptr<CCL::TokenRequest> TokenProvider::proxy_generateTokenAsync(TokenRequestCb cb)
{
    qDebug() << Q_FUNC_INFO;
    QUrlQuery query;

    QUrl url(TOKEN_EXCHANGE_URL);
    // Query params are referred from this page
    // https://confluence01.engit.synamedia.com/display/IPCLIENT/CCL+for+Android%3A+How+to+setup+Discovery+and+use+of+MT-SaaS+token
    query.addQueryItem("vwsFlags", "addOauthTokenInUri");
    query.addQueryItem("subject_token_type", "urn:ietf:params:oauth:token-type:access_token");
    query.addQueryItem("grant_type", "urn:ietf:params:oauth:grant-type:token-exchange");
    query.addQueryItem("scope", "urn:synamedia:vcs:mt_saas_idp");
    url.setQuery(query.query());

    qDebug() << Q_FUNC_INFO << "setting request for url::" << TOKEN_EXCHANGE_URL;

    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");

    auto *reply = m_networkManager->post(request, QByteArray());
    auto tokenRequest = std::make_shared<QTokenRequest>(reply, cb);
    return std::dynamic_pointer_cast<TokenRequest>(tokenRequest);
}

void ClarissaLoggingProxy::readCCLProxyConfig(void) {
    qDebug() << Q_FUNC_INFO;

    QFile configFile(LoggingServiceEnums::CCL_PROXY_CONFIG_FILE_PATH);
    if (!configFile.open(QIODevice::ReadOnly)) {
        qCritical() << LoggingServiceEnums::CCL_PROXY_CONFIG_FILE_PATH << "file open failed!";
        return;
    }

    QByteArray configData = configFile.readAll();
    configFile.close();

    QJsonParseError parseErr;
    QJsonDocument configDoc = QJsonDocument::fromJson(configData, &parseErr);
    if (configDoc.isNull()) {
        qCritical() << Q_FUNC_INFO << "Parse failed";
        return;
    }

    QJsonObject mainObj = configDoc.object();
    QJsonValue jsonValue = mainObj.value("clarissaDiscoveryUrl");
    if(!jsonValue.isNull()) {
        QString uploadParams = jsonValue.toString();
        m_discoveryParamsProvider->setDiscoveryUrl(uploadParams.toStdString());
        qDebug() << "uploadParams" << uploadParams;
    }
}

void ClarissaLoggingProxy::fetchNetworkTypeAndNotifyNetworkState(void) {
    qDebug() << Q_FUNC_INFO;
    QUrl url(DEVICE_STATUS_URL);
    QNetworkRequest request(url);
    QNetworkReply *reply = m_networkManager->get(request);

    if (!m_client)
    {
        qDebug() << Q_FUNC_INFO << "CCL has not been initialised.";
    }
    else
    {
        connect(reply, SIGNAL(finished()), this,
                  SLOT(readNetworkTypeAndNotifyNetworkStateSlot()));
    }
    qDebug() << Q_FUNC_INFO << "EXIT";
}


void ClarissaLoggingProxy::readNetworkTypeAndNotifyNetworkStateSlot(void)
{
    qDebug() << Q_FUNC_INFO;

    QNetworkReply *reply = (QNetworkReply *)sender();
    QByteArray bts = reply->readAll();
    CE_NetworkChange::TYPE networkType = CE_NetworkChange::TYPE::WIFI;

    switch (reply->error()) {
        case QNetworkReply::NoError: {
            qDebug() << "QNetworkReply::NO ERROR" << endl<<bts;
            QString str(bts);
            QJsonParseError err;
            QJsonDocument document =
                          QJsonDocument::fromJson(str.toUtf8(), &err);

            if (err.error != QJsonParseError::NoError)
            {
                qWarning() << "Unable to parse json " << err.errorString();
                goto EXIT;
            }

            QJsonObject devStatusObj = document.object();
            QJsonArray jsonArray = devStatusObj["networksInfo"].toArray();

            foreach (const QJsonValue & value, jsonArray)
            {
                QJsonObject obj = value.toObject();
                qDebug() << Q_FUNC_INFO << obj["internetConnectionState"].toString();

                if (obj["internetConnectionState"].toString() == "connected")
                {
                    qDebug() << Q_FUNC_INFO << obj["interfaceType"].toString();

                    if (obj["interfaceType"].toString() == "wifi")
                    {
                        networkType = CE_NetworkChange::TYPE::WIFI;
                    }
                    else if (obj["interfaceType"].toString() == "ethernet")
                    {
                        networkType = CE_NetworkChange::TYPE::WIRED;
                    }
                    break;
                }
            }
        }

        m_client->notifyNetworkStateChange(m_networkStatus == LoggingServiceEnums::STATE_CONNECTED, networkType);
        break;

        default:
        case QNetworkReply::TimeoutError :
        case QNetworkReply::HostNotFoundError :
            qCritical() << "NETWORK REPLY ERROR" << endl;
            break;
    }

EXIT:
    reply->deleteLater(); // prevent memory leak
    qDebug() << Q_FUNC_INFO << "EXIT";
}

void ClarissaLoggingProxy::fetchNWMConnectionState(void) {
    qDebug() << Q_FUNC_INFO;
    QUrl url(NWM_CONNECTION_STATE_URL);
    QNetworkRequest request(url);
    QNetworkReply *reply = m_networkManager->get(request);

    if (!m_client)
    {
        qDebug() << Q_FUNC_INFO << "CCL has not been initialised.";
    }
    else
    {
        connect(reply, SIGNAL(finished()), this, SLOT(NWMConnectionStateSlot()));
    }

    qDebug() << Q_FUNC_INFO << "EXIT";
}

void ClarissaLoggingProxy::NWMConnectionStateSlot(void)
{
    qDebug() << Q_FUNC_INFO;

    QNetworkReply *reply = (QNetworkReply *)sender();
    QByteArray bts = reply->readAll();

    switch (reply->error()) {
        case QNetworkReply::NoError: {
            qDebug() << "QNetworkReply::NO ERROR" << endl<<bts;
            QString str(bts);
            QJsonParseError err;
            QJsonDocument document =
                          QJsonDocument::fromJson(str.toUtf8(), &err);

            if (err.error != QJsonParseError::NoError)
            {
                qWarning() << "Unable to parse json " << err.errorString();
                goto EXIT;
            }

            QJsonObject nwmStatusObj = document.object();
            QString jsonArray = nwmStatusObj["connectionState"].toString();

            if (nwmStatusObj["connectionState"] == "connected")
            {
                qDebug() << "Calling CCL initSession as the NWM status is connected. m_forceDiscovery: " << m_forceDiscovery << endl;
                if (m_forceDiscovery)
                {
                    emit performDiscovery();
                }
                else
                {
                    m_client->initSession(false);
                }
            }
        }

        break;

        default:
        case QNetworkReply::TimeoutError :
        case QNetworkReply::HostNotFoundError :
            qCritical() << "NETWORK REPLY ERROR" << endl;
            break;
    }

EXIT:
    reply->deleteLater(); // prevent memory leak
    qDebug() << Q_FUNC_INFO << "EXIT";
}

QString ClarissaLoggingProxy::diagnostics() const
{
    return QString::fromUtf8(m_client->diagnostics().c_str());
}
