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
*  File Name           :  ConvivaLoggingProxy.cpp
*  Author              :  Ruchi Gupta, Rajath Pai
*  Originated          :
*
*  Description         :  This class is responsible for processing the logs
*                         needed for Conviva.
*
******************************************************************************/

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QJsonValue>
#include <QNetworkReply>
#include <QNetworkConfigurationManager>
#include <QDBusPendingReply>

#include "ConvivaLoggingProxy.h"
#include "LoggingService.h"
#include "LoggingServiceDefines.h"

extern "C"
{
/* SafeC includes */
#include "safe_lib.h"
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
}

/* Content type string length */
#define CONTENT_TYPE_LIVE_LEN 4

ConvivaLoggingProxy* ConvivaLoggingProxy::GetInstance(QObject *parent)
{
   static ConvivaLoggingProxy* m_pInstance;

   if (!m_pInstance)
       m_pInstance = new ConvivaLoggingProxy(parent);
   return m_pInstance;
}

ConvivaLoggingProxy::ConvivaLoggingProxy(QObject *parent) :
                                                QObject(parent),
                                                m_networkStatus(LoggingServiceEnums::STATE_IDLE),
                                                m_crashEventTimer(nullptr)
{
    qDebug() << Q_FUNC_INFO;

    m_convivaDBusInterface = new CiscoIbLoggerInterface(
           LOGGER_DBUS_NAME, LOGGER_DBUS_PATH, QDBusConnection::sessionBus(), this);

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

    connect(serviceObj, SIGNAL(crashEvent()),
            this, SLOT(handleCrashEvent()));

    // Re-use QNetworkAccessManager instance from LoggingService.
    m_networkManager = serviceObj->getNetworkManagerInstance();

    m_platformInstance = ConvivaPlatform::GetInstance();
    m_platformInstance->setNetworkAccessManager(m_networkManager);
    m_platformInstance->setIgnoredSslErrorList(serviceObj->getIgnoredSSLErrorList());

    memset(&m_playerData, 0, sizeof(PlayerData));
    memset(&m_adBreakPlayerData, 0, sizeof(PlayerData));

    m_isAdbreakStartEventCreated = false;
    m_event = Event::_DEFAULT;
#ifdef TEST_ENABLED
    m_writeToFile = 0;

    QString writeToFile = getenv("LOGGER_ENABLE_WRITE_TO_TMPFS");
    if (!writeToFile.isEmpty() && (writeToFile.toInt() == 1))
    {
        m_writeToFile = 1;
    }
#endif
}

ConvivaLoggingProxy::~ConvivaLoggingProxy()
{
    qDebug() << Q_FUNC_INFO;
    m_convivaDBusInterface = NULL;
}

void ConvivaLoggingProxy::processProxyConfiguration(QJsonObject& loggingConfigurationsObj) {
    qDebug() << Q_FUNC_INFO;

    QJsonValue convivaConfigVal = loggingConfigurationsObj.value("Conviva");
    if (!convivaConfigVal.isObject())
    {
        qDebug() << Q_FUNC_INFO << "Conviva config object has wrong schema!";
        return;
    }
    QJsonObject convivaConfigObj = convivaConfigVal.toObject();
    if (convivaConfigObj.isEmpty())
    {
        qDebug() << Q_FUNC_INFO << "Conviva config object is empty!";
        return;
    }
    qDebug() << Q_FUNC_INFO << "Conviva config obj: " << convivaConfigObj;

    QVariantMap convivaConfigMap = convivaConfigObj.toVariantMap();

    m_eventList = convivaConfigMap["eventList"].toStringList();
    if (m_eventList.isEmpty())
    {
        qDebug() << Q_FUNC_INFO << "Event List is empty!";
    }
    qDebug() << Q_FUNC_INFO << "Event List :" << m_eventList;
}

void ConvivaLoggingProxy::create(void) {

    // Create an string-to-enum mapping for the Conviva events.
    m_QStringToEnum.insert("CREATE_CONVIVA_SESSION", Event::CREATE_CONVIVA_SESSION);
    m_QStringToEnum.insert("UPDATE_CONVIVA_SESSION", Event::UPDATE_CONVIVA_SESSION);
    m_QStringToEnum.insert("PLAY", Event::PLAY);
    m_QStringToEnum.insert("RESUME", Event::RESUME);
    m_QStringToEnum.insert("PAUSE", Event::PAUSE);
    m_QStringToEnum.insert("TRICKMODE", Event::TRICKMODE);
    m_QStringToEnum.insert("BUFFERING_START", Event::BUFFERING_START);
    m_QStringToEnum.insert("BUFFERING_END", Event::BUFFERING_END);
    m_QStringToEnum.insert("AUDIOLANGUAGE_CHANGED", Event::AUDIOLANGUAGE_CHANGED);
    m_QStringToEnum.insert("SUBTITLELANGUAGE_CHANGED", Event::SUBTITLELANGUAGE_CHANGED);
    m_QStringToEnum.insert("BITRATE_SWITCH", Event::BITRATE_SWITCH);
    m_QStringToEnum.insert("EOF", Event::ENDOFFILE);
    m_QStringToEnum.insert("STOP", Event::STOP);
    m_QStringToEnum.insert("ERROR", Event::ERROR);
    m_QStringToEnum.insert("ADBREAK_START", Event::ADBREAK_START);
    m_QStringToEnum.insert("ADBREAK_END", Event::ADBREAK_END);

    /* Create a map of the VOD type received from logging_client and the type
     * to be provided for the contentInstances query.
     */
    m_contentInstanceTypeMap.insert("VOD", "vod");
    m_contentInstanceTypeMap.insert("CDVR", "pvr");
    m_contentInstanceTypeMap.insert("TSTV-RESTART", "restart");
    m_contentInstanceTypeMap.insert("TSTV-CATCHUP", "catchup");
    m_contentInstanceTypeMap.insert("VOD-PREVIEW", "vod");

}

void ConvivaLoggingProxy::destroy(void)
{
    qDebug() << Q_FUNC_INFO;
}

void ConvivaLoggingProxy::onConnectionStatusChanged(const QString& nwStatusChangedEvent)
{
    qDebug() << Q_FUNC_INFO << "event: " << nwStatusChangedEvent;

    // Update network state.
    if (nwStatusChangedEvent == "STB_DISCONNECT")
    {
        m_networkStatus = LoggingServiceEnums::STATE_DISCONNECTED;
    }
    else if (nwStatusChangedEvent == "STB_CONNECT")
    {
        m_networkStatus = LoggingServiceEnums::STATE_CONNECTED;
    }
    else
    {
        qDebug() << Q_FUNC_INFO << "Invalid event";
    }
}

void ConvivaLoggingProxy::processDeviceInfoJson(const QByteArray& deviceInfoJson) {
    qDebug() << Q_FUNC_INFO << "deviceInfo obj received!";

    QJsonObject deviceInfoObj;
    QJsonValue deviceId, manufacturer, driverVersion;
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
    if (!deviceId.isNull() && deviceId.isString())
    {
       m_deviceId = deviceId.toString();
       qDebug() << Q_FUNC_INFO << "DeviceId parsed! " << m_deviceId;
    }

    // Parse and store driverVersion.
    driverVersion = deviceInfoObj["driverVersion"];
    if (!driverVersion.isNull() && driverVersion.isString())
    {
       m_driverVersion = driverVersion.toString();
       qDebug() << Q_FUNC_INFO << "Driver version parsed! " << m_driverVersion;
    }

    // Setting device brand.
    if (manufacturer == "KAON 7356 SkyNZ")
        m_platformInstance->setDeviceBrand("SkyNZ");
    else
        m_platformInstance->setDeviceBrand("Astro");

    // Setting deviceInfoObj in Conviva::Platform for further processing.
    m_platformInstance->updateDeviceInfo(deviceInfoObj);
    
    //Calling parseHDMISmartcardIdAndNetworkInfo to get the smart card info
    parseHDMISmartcardIdAndNetworkInfo();


    errorHandler:
    disconnect(parent(), SIGNAL(deviceInfoJsonConstructed(const QByteArray&)),
            this, SLOT(processDeviceInfoJson(const QByteArray&)));
}

void ConvivaLoggingProxy::logReceivedSlot(const QString &category,
                                const QString &event,
                                const qint32 &level,
                                const QString &msg) {
    qDebug() << Q_FUNC_INFO << "EVENT::" << event << " MSG: " << msg;

    Q_UNUSED(category);
    Q_UNUSED(level);

    if (!m_eventList.contains(event))
    {
        qDebug() << Q_FUNC_INFO << event << "is not relevant for Conviva! Skipping.";
        return;
    }

    if (msg.contains("#contentType=VOD") ||
        msg.contains("#contentType=CDVR") ||
        msg.contains("#contentType=TSTV-RESTART") ||
        msg.contains("#contentType=TSTV-CATCHUP") ||
        (msg.contains("#contentType=LIVE") && m_depMode == "iptvUnicast"))
    {
        qDebug() << Q_FUNC_INFO << "Notifying to Conviva:" << event;
        notifyConviva(event, msg);
    }
    else
    {
        qDebug() << Q_FUNC_INFO << event << "is not relevant for Conviva! Skipping.";
        return;
    }
}


void ConvivaLoggingProxy::notifyDeviceInfo(const QString &payload)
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

        if(jsonObjDeviceinfo.contains("householdId"))
        {
            qDebug() << Q_FUNC_INFO <<"current householdId: "<< m_householdId;
            m_householdId = jsonObjDeviceinfo["householdId"].toString();
            qDebug() << Q_FUNC_INFO << "updated householdId as " << m_householdId;
        }
        if(jsonObjDeviceinfo.contains("userProfileId"))
        {
            qDebug() << Q_FUNC_INFO <<"current userProfileId: "<< jsonObjDeviceinfo["userProfileId"].toString();
            /* when ever profile is updated, clientToken needs to be fetched again, so clear it.*/
            m_clientToken.clear();
        }

    }while(0);
}

void ConvivaLoggingProxy::handleCrashEvent()
{
    cat_app_error_info_t app_error;
    cat_app_info_t app_info = {};
    char* user_id = NULL;
    char* app_version_str = NULL;
    qint64 epochTimeInMSecs = 0;
    QString jsonMessage = QString();
    QString appVersion = QString();
    errno_t safec_status = EOK;

    if (!m_cardId.isEmpty())
    {
        user_id = strdup(m_cardId.toUtf8().constData());
        qDebug() << Q_FUNC_INFO << "Report conviva that STB Crash event detected with m_cardId: "<< m_cardId;
    }

    /* Log STB crash event for Conviva monitoring */
    cat_start_tracker((char*)APP_NAME, user_id);

    appVersion = m_platformInstance->getAppVersion();
    if (!(appVersion.isNull() || appVersion.isEmpty()))
    {
        qDebug() << Q_FUNC_INFO << "appVersion retrieved:" << appVersion;
        app_version_str = strdup(appVersion.toUtf8().constData());
        if (NULL != app_version_str)
        {
            qDebug() << Q_FUNC_INFO << "app_version_str: " << app_version_str;

            snprintf(app_info.app_build, sizeof(app_info.app_build), "%s", APP_BUILD_ID);
            snprintf(app_info.app_version, sizeof(app_info.app_version), "%s", app_version_str);

            qDebug() << Q_FUNC_INFO << "app_info.app_build: " << app_info.app_build;
            qDebug() << Q_FUNC_INFO << "app_info.app_version: " << app_info.app_version;
            if (CAT_SUCCESS != cat_set_application_info(&app_info))
            {
                qDebug() << Q_FUNC_INFO << "Failure in cat_set_application_info()";
            }
            free(app_version_str);
            app_version_str = NULL;
        }
        else
        {
            qDebug() << Q_FUNC_INFO << "strdup failed for appVersion";
        }
    }
    else
    {
        qDebug() << Q_FUNC_INFO << "appVersion is Null or Empty";
    }

    safec_status = memset_s(&app_error, sizeof(cat_app_error_info_t), 0, sizeof(cat_app_error_info_t));
    if (safec_status != EOK)
    {
        qDebug() << Q_FUNC_INFO << "Failed in memset_s with status: " << safec_status;
    }

    app_error.error_lang = CAT_ERROR_LANG_C;

    /* Construct JSON string with message and timestamp */
    epochTimeInMSecs = QDateTime::currentDateTimeUtc().toMSecsSinceEpoch();
    jsonMessage = QString("{\"message\" : \"STB Crashed\", \"reportTimeStamp\": %1}").arg(epochTimeInMSecs);
    app_error.error_msg = strdup(jsonMessage.toUtf8().constData());

    cat_track_application_error(&app_error);

    if (NULL != app_error.error_msg)
    {
        free(app_error.error_msg);
        app_error.error_msg = NULL;
    }

    if (NULL != user_id)
    {
        free(user_id);
        user_id = NULL;
    }

    /* Start a QTimer to call cat_stop_tracker() after 10 seconds */
    if (m_crashEventTimer == nullptr)
    {
        m_crashEventTimer = new QTimer(this);
        connect(m_crashEventTimer, SIGNAL(timeout()), this, SLOT(onCrashEventTimerExpired()));
    }
    else if (m_crashEventTimer->isActive())
    {
        m_crashEventTimer->stop();
    }

    m_crashEventTimer->start(10000);  // 10 seconds in milliseconds
    qDebug() << Q_FUNC_INFO << "timer started for 10 seconds, to stop Conviva tracker";
}

QString ConvivaLoggingProxy::getFieldValue(QString logLine, QString fieldName)
{
    qDebug() << Q_FUNC_INFO;
    QStringList fieldList = logLine.split("#", QString::SkipEmptyParts);

    for (const auto& i : fieldList)
    {
        QStringList keyValuePair = i.split('=');
        if (keyValuePair[0] == fieldName)
        {
            qDebug() << Q_FUNC_INFO << fieldName << " found! [" << keyValuePair[1] << "]";
            return  keyValuePair[1];
        }
    }

    return NULL;
}

/**
 * Creates the content info.
 */
ccl_content_info_t * ConvivaLoggingProxy::createContentInfo(const char *type,
                                                      const char *streamUrl)
{
    qDebug() << Q_FUNC_INFO << "type:" << type;
    qDebug() << Q_FUNC_INFO << "streamUrl:" << streamUrl;
    qDebug() << Q_FUNC_INFO << "householdId:" << m_householdId;

    ccl_content_info_t *info = ccl_content_info_create();
    if (NULL == info || NULL == type || NULL == streamUrl)
    {
        qDebug() << Q_FUNC_INFO << " failed NULL pointer";
    }
    else
    {
        info->default_cdn = strdup(CDN_NAME);
        if (0 == strncmp(type, "LIVE", 4))
            info->is_live = 1;
        else
            info->is_live = 0;

        info->player_name = strdup(PLAYER_NAME);
        info->viewer_id = strdup((const char*)m_householdId.toUtf8().data());
        info->default_resource = strdup(RESOURCE_NAME);
        info->stream_url = strdup(streamUrl);
    }
    return info;
}

/**
 * Destroys the content info.
 */
void ConvivaLoggingProxy::destroyContentInfo(ccl_content_info_t *info)
{
    qDebug() << Q_FUNC_INFO;

    if (NULL == info)
    {
        qDebug() << Q_FUNC_INFO <<"info is null";
        return;
    }

    if(NULL != info->asset_name)
        free(info->asset_name);

    if(NULL != info->default_cdn)
        free(info->default_cdn);

    if(NULL != info->default_resource)
        free(info->default_resource);

    if(NULL != info->viewer_id)
        free(info->viewer_id);

    if(NULL != info->player_name)
        free(info->player_name);

    if(NULL != info->stream_url)
        free(info->stream_url);

    if (NULL != info->tags)
        ccl_dictionary_destroy(info->tags);

    ccl_content_info_destroy(info);
}

/**
 * Creates a session.
 */
 CclLib* ConvivaLoggingProxy::createSession(ccl_content_info_t *info)
{
    qDebug() << Q_FUNC_INFO;

    CclLib *ccl = (CclLib *)calloc(1, sizeof(CclLib));
    if (NULL != ccl)
    {
        ccl->session = ccl_session_create(info);
        if (NULL == ccl->session)
            qDebug() << Q_FUNC_INFO <<"ccl_session_create failed";

        destroyContentInfo(info);
    }
    else
    {
        qDebug() << Q_FUNC_INFO <<"malloc failed";
    }

#ifdef TEST_ENABLED
    if (m_writeToFile == 1)
    {
        m_platformInstance->startByteUploadMonitor();
    }
#endif

    return ccl;
}

/**
 * Destroys the session.
 */
void ConvivaLoggingProxy::destroySession(void)
{
    qDebug() << Q_FUNC_INFO;

    if (m_adBreakPlayerData.ccl)
    {
        if (m_adBreakPlayerData.ccl->session)
        {
            ccl_session_destroy(m_adBreakPlayerData.ccl->session);
            m_adBreakPlayerData.ccl->session = NULL;
        }
        free(m_adBreakPlayerData.ccl);
        m_adBreakPlayerData.ccl = NULL;
    }
    m_isAdbreakStartEventCreated = false;

    if (m_playerData.ccl)
    {
        if (m_playerData.ccl->session)
        {
            ccl_session_player_detach(m_playerData.ccl->session);
            ccl_session_destroy(m_playerData.ccl->session);
        }
        free(m_playerData.ccl);
        m_playerData.ccl = NULL;
    }

#ifdef TEST_ENABLED
    if (m_writeToFile == 1)
    {
        m_platformInstance->stopByteUploadMonitor();
    }
#endif
}

/**
 * Attaches a session to the player.
 * Used for both the main video session and the ad session.
 */
bool ConvivaLoggingProxy::attachSession(ccl_session_t *session)
{
    qDebug() << Q_FUNC_INFO;
    static ccl_player_t playerif = {0}; // Static - shared function pointers for all sessions
    PlayerData* playerData = NULL;

    if (NULL == session)
    {
        qDebug() << Q_FUNC_INFO <<" session is NULL";
        return false;
    }

    // Initialize player interface once (same for both video and ad sessions)
    playerif.start_monitoring =ConvivaLoggingProxy::startMonitoring;
    playerif.stop_monitoring = ConvivaLoggingProxy::stopMonitoring;
    playerif.get_playhead_time = ConvivaLoggingProxy::getPlayheadTime;
    playerif.get_buffer_length = ConvivaLoggingProxy::getBufferLength;
    playerif.get_rendered_framerate = ConvivaLoggingProxy::getRenderedFramerate;
    playerif.get_min_buffer_length = ConvivaLoggingProxy::getMinBufferLength;
    playerif.get_player_type = ConvivaLoggingProxy::getPlayerType;
    playerif.get_player_version = ConvivaLoggingProxy::getPlayerVersion;

    // Determine which player data context to use based on session type
    if (m_adBreakPlayerData.ccl && session == m_adBreakPlayerData.ccl->session)
    {
        // This is an ad session - use separate ad player data
        playerData = &m_adBreakPlayerData;
        qDebug() << Q_FUNC_INFO << "Attaching ad session with separate player data";
    }
    else if (m_playerData.ccl && session == m_playerData.ccl->session)
    {
        // This is the main video session
        playerData = &m_playerData;
        qDebug() << Q_FUNC_INFO << "Attaching video session with main player data";
    }
    else
    {
        qDebug() << Q_FUNC_INFO << "Error: session does not match any known session";
        return false;
    }

    if (CCL_SUCCESS == ccl_session_player_attach(session, &playerif, playerData))
    {
        qDebug() << Q_FUNC_INFO <<" ccl_session_player_attach succeeded";
        return true;
    }
    else
    {
        qDebug() << Q_FUNC_INFO <<" ccl_session_player_attach failed";
        return false;
    }
}

void ConvivaLoggingProxy::sendCustomEvent(QString name, QString value)
{
    if (NULL == m_playerData.ccl || NULL == m_playerData.ccl->session)
    {
        qDebug() << Q_FUNC_INFO << " ccl or ccl->session or data is NULL";
        return;
    }

    ccl_dictionary_t *data = ccl_dictionary_create();
    if (NULL == data)
    {
         qDebug() <<Q_FUNC_INFO << " ccl_dictionary_create failed";
         return;
    }

    qDebug() << Q_FUNC_INFO << " name:" << name << "value:" << value;
    if (CCL_SUCCESS == ccl_dictionary_put(data, name.toUtf8().data(),
                                                        value.toUtf8().data()))
    {
        if (CCL_SUCCESS != ccl_session_send_event(m_playerData.ccl->session,
                (const char*)name.toUtf8().data(), data))
        {
            qDebug() << Q_FUNC_INFO << " ccl_session_send_event failed";
        }
    }
    else
    {
        qDebug() << Q_FUNC_INFO << " ccl_dictionary_put failed";
    }

    ccl_dictionary_destroy(data);
}

/**
 * Sends the DRM-related error message.
 */
void ConvivaLoggingProxy::setSessionError(QString errorStr, int isFatal)
{
    if (NULL == m_playerData.ccl || NULL == m_playerData.ccl->session)
    {
        qDebug() << Q_FUNC_INFO << " ccl or ccl->session or data is NULL";
        return;
    }

    qDebug() << Q_FUNC_INFO << errorStr << " " << isFatal;

    if (-1 != ccl_session_report_error(m_playerData.ccl->session,
                              (const char*)errorStr.toUtf8().data(), isFatal))
        qDebug() << Q_FUNC_INFO << " ccl_session_report_error succeeded";
    else
        qDebug() << Q_FUNC_INFO << " ccl_session_report_error failed";
}

/**
 * Sends the player-related error message.
 */
void ConvivaLoggingProxy::setError(QString errorStr, int isFatal)
{
    if (NULL == m_playerData.ccl || NULL == m_playerData.ccl->notifier)
    {
        qDebug() << Q_FUNC_INFO << " ccl or ccl->notifier or data is NULL";
        return;
    }

    qDebug() << Q_FUNC_INFO << errorStr << " " << isFatal;

    m_playerData.ccl->notifier->set_error(m_playerData.ccl->notifier_context,
                             (const char*)errorStr.toUtf8().data(), isFatal);
    // For adBreak session
    if (m_adBreakPlayerData.ccl == NULL || m_adBreakPlayerData.ccl->notifier == NULL)
    {
        qDebug() << Q_FUNC_INFO << " ad session ccl or ccl->notifier or data is NULL";
        return;
    }
    // Report to adbreak session
    qDebug() << Q_FUNC_INFO << "Reporting Error state to ad session"<< isFatal;
    m_adBreakPlayerData.ccl->notifier->set_error(m_adBreakPlayerData.ccl->notifier_context,
                                 (const char*)errorStr.toUtf8().data(), isFatal);
}

/**
 * Sends the duration of the current stream in seconds.
 */
 void ConvivaLoggingProxy::setNotifierDuration(uint64_t duration)
{
    if (NULL == m_playerData.ccl || NULL == m_playerData.ccl->notifier)
    {
        qDebug() << Q_FUNC_INFO << " ccl or ccl->notifier or data is NULL";
        return;
    }

    qDebug() << Q_FUNC_INFO << duration;
    m_playerData.ccl->notifier->set_duration(m_playerData.ccl->notifier_context,
                                             (int) duration);
}

/**
 * Sends the bitrate of the current stream in kbps.
 */
void ConvivaLoggingProxy::setNotifierBitrate(uint64_t bitrate)
{
    if (m_playerData.ccl == NULL || m_playerData.ccl->notifier == NULL)
    {
        qDebug() << Q_FUNC_INFO << " Either video session data or ccl->notifier is NULL";
        return;
    }

    // Report to video session
    qDebug() << Q_FUNC_INFO << bitrate;
    m_playerData.ccl->notifier->set_stream(m_playerData.ccl->notifier_context,
                                       bitrate, NULL, NULL);

    if (m_adBreakPlayerData.ccl == NULL || m_adBreakPlayerData.ccl->notifier == NULL)
    {
        qDebug() << Q_FUNC_INFO << " ad session ccl or ccl->notifier or data is NULL";
        return;
    }

    // Report to adbreak session
    qDebug() << Q_FUNC_INFO << bitrate;
    m_adBreakPlayerData.ccl->notifier->set_stream(m_adBreakPlayerData.ccl->notifier_context,
                                       bitrate, NULL, NULL);
}

void ConvivaLoggingProxy::setNotifierPlayState(ccl_player_state_t state)
{
    if (NULL == m_playerData.ccl || NULL == m_playerData.ccl->notifier)
    {
        qDebug() << Q_FUNC_INFO << " video session ccl or ccl->notifier or data is NULL";
        return;
    }
    // Report to video session
    qDebug() << Q_FUNC_INFO << "state " << state;
    m_playerData.ccl->notifier->set_state(m_playerData.ccl->notifier_context, state);
    // For adBreak session
    if (m_adBreakPlayerData.ccl == NULL || m_adBreakPlayerData.ccl->notifier == NULL)
    {
        qDebug() << Q_FUNC_INFO << " ad session ccl or ccl->notifier or data is NULL";
        return;
    }
    // Report to adbreak session
    qDebug() << Q_FUNC_INFO << "Reporting play state to ad session"<< state;
    m_adBreakPlayerData.ccl->notifier->set_state(m_adBreakPlayerData.ccl->notifier_context, state);

}

void ConvivaLoggingProxy::setNotifierSeek(ccl_seek_action_t action, int seekToPosition)
{
    if (NULL == m_playerData.ccl || NULL == m_playerData.ccl->notifier)
    {
        qDebug() << Q_FUNC_INFO << "ccl or ccl->notifier or data is NULL";
        return;
    }

    qDebug() << Q_FUNC_INFO << "::state " << action
                            << "seekToPosition:" << seekToPosition;
    m_playerData.ccl->notifier->set_seek(m_playerData.ccl->notifier_context,
                                         action, seekToPosition);
}

ccl_content_info_t *ConvivaLoggingProxy::createAdContentInfo(const QString &msg)
{
    qDebug() << Q_FUNC_INFO;

    ccl_content_info_t *ad_content_info = NULL;
    int contentTypeDiff = 0;

    do
    {
        ad_content_info = ccl_content_info_create();
        if (NULL == ad_content_info)
        {
            qDebug() << Q_FUNC_INFO << "ccl_content_info_create failed";
            break;
        }

        QString assetName = getFieldValue(msg, "assetName");
        if (assetName.isEmpty())
        {
            qDebug() << Q_FUNC_INFO << "assetName is empty, using default: Astro_Ad";
            assetName = "Astro_Ad";
        }
        else
        {
            qDebug() << Q_FUNC_INFO << "assetName retrieved:" << assetName;
        }

        QString adDurationStr = getFieldValue(msg, "adDuration");
        if (adDurationStr.isEmpty())
        {
            qDebug() << Q_FUNC_INFO << "adDuration is empty, using default: 0";
            adDurationStr = "0";
        }
        else
        {
            qDebug() << Q_FUNC_INFO << "adDuration retrieved:" << adDurationStr;
        }

        QString streamUrl = getFieldValue(msg, "streamUrl");
        if (streamUrl.isEmpty())
        {
            qDebug() << Q_FUNC_INFO << "streamUrl is empty, using default: N/A";
            streamUrl = "N/A";
        }
        else
        {
            qDebug() << Q_FUNC_INFO << "streamUrl retrieved:" << streamUrl;
        }

        QString adId = getFieldValue(msg, "adId");
        if (adId.isEmpty())
        {
            qDebug() << Q_FUNC_INFO << "adId is empty, using default: N/A";
            adId = "N/A";
        }
        else
        {
            qDebug() << Q_FUNC_INFO << "adId retrieved:" << adId;
        }

        QString adPosition = getFieldValue(msg, "adPosition");
        if (adPosition.isEmpty())
        {
            qDebug() << Q_FUNC_INFO << "adPosition is empty, using default: N/A";
            adPosition = "N/A";
        }
        else
        {
            qDebug() << Q_FUNC_INFO << "adPosition retrieved:" << adPosition;
        }

        QString appVersion = m_platformInstance->getAppVersion();
        if (appVersion.isEmpty())
        {
            qDebug() << Q_FUNC_INFO << "appVersion is empty, using default: N/A";
            appVersion = "N/A";
        }
        else
        {
            qDebug() << Q_FUNC_INFO << "appVersion retrieved:" << appVersion;
        }

        QString contentType = getFieldValue(msg, "contentType");
        if (contentType.isEmpty())
        {
            qDebug() << Q_FUNC_INFO << "contentType is empty, using default: N/A";
            contentType = "N/A";
        }
        else
        {
            qDebug() << Q_FUNC_INFO << "contentType retrieved:" << contentType;
        }

        ad_content_info->asset_name = strdup(assetName.toUtf8().constData());
        if (NULL == ad_content_info->asset_name)
        {
            qDebug() << Q_FUNC_INFO << "strdup failed for asset_name";
            destroyContentInfo(ad_content_info);
            ad_content_info = NULL;
            break;
        }

        ad_content_info->stream_url = strdup(streamUrl.toUtf8().constData());
        if (NULL == ad_content_info->stream_url)
        {
            qDebug() << Q_FUNC_INFO << "strdup failed for stream_url";
            destroyContentInfo(ad_content_info);
            ad_content_info = NULL;
            break;
        }

        ad_content_info->duration = adDurationStr.toInt();

        QByteArray contentTypeUtf8 = contentType.toUtf8();
        ad_content_info->is_live = (ERR_IS_OK(strncmp_s(
                                        contentTypeUtf8.constData(),
                                        contentTypeUtf8.size(),
                                        "LIVE", CONTENT_TYPE_LIVE_LEN,
                                        &contentTypeDiff)) &&
                                    (contentTypeDiff == 0)) ? 1 : 0;

        ad_content_info->tags = ccl_dictionary_create();
        if (NULL == ad_content_info->tags)
        {
            qDebug() << Q_FUNC_INFO << "ccl_dictionary_create failed";
            destroyContentInfo(ad_content_info);
            ad_content_info = NULL;
            break;
        }

        if (CCL_SUCCESS != ccl_dictionary_put(ad_content_info->tags,
                                              "c3.ad.id",
                                              adId.toUtf8().constData()))
        {
            qDebug() << Q_FUNC_INFO << "ccl_dictionary_put failed for c3.ad.id";
        }

        if (CCL_SUCCESS != ccl_dictionary_put(ad_content_info->tags,
                                              "c3.app.version",
                                              appVersion.toUtf8().constData()))
        {
            qDebug() << Q_FUNC_INFO << "ccl_dictionary_put failed for c3.app.version";
        }

        if (CCL_SUCCESS != ccl_dictionary_put(ad_content_info->tags,
                                              "c3.ad.position",
                                              adPosition.toUtf8().constData()))
        {
            qDebug() << Q_FUNC_INFO << "ccl_dictionary_put failed for c3.ad.position";
        }

        if (CCL_SUCCESS != ccl_dictionary_put(ad_content_info->tags,
                                              "c3.ad.technology",
                                              "Server Side"))
        {
            qDebug() << Q_FUNC_INFO << "ccl_dictionary_put failed for c3.ad.technology";
        }

        qDebug() << Q_FUNC_INFO << "Ad content info created - assetName:" << assetName
                 << "adId:" << adId << "adPosition:" << adPosition
                 << "duration:" << ad_content_info->duration;

    } while (false);

    return ad_content_info;
}

void ConvivaLoggingProxy::createAdConvivaSession(QString msg)
{
    qDebug() << Q_FUNC_INFO;

    if (NULL == m_playerData.ccl || NULL == m_playerData.ccl->session)
    {
        qDebug() << Q_FUNC_INFO << "Main session not available";
        return;
    }

    if (!m_isAdbreakStartEventCreated)
    {
        qDebug() << Q_FUNC_INFO << "Sending Conviva.PodStart event";
        ccl_dictionary_t *attr = ccl_dictionary_create();
        if (NULL == attr)
        {
            qDebug() << Q_FUNC_INFO << "ccl_dictionary_create failed for PodStart";
        }
        else
        {
            ccl_dictionary_put(attr, "adType", "Server Side");
            if (CCL_SUCCESS == ccl_session_send_event(m_playerData.ccl->session,
                                                      "Conviva.PodStart", attr))
            {
                m_isAdbreakStartEventCreated = true;
            }
            else
            {
                qDebug() << Q_FUNC_INFO << "ccl_session_send_event PodStart failed";
            }
            ccl_dictionary_destroy(attr);
        }
    }

    ccl_content_info_t *adInfo = createAdContentInfo(msg);
    if (NULL == adInfo)
    {
        qDebug() << Q_FUNC_INFO << "createAdContentInfo returned NULL";
        return;
    }

    if (NULL == m_adBreakPlayerData.ccl)
    {
        qDebug() << Q_FUNC_INFO << "Creating new ad session";
        // Allocate separate CclLib structure for ad session in m_adBreakPlayerData
        m_adBreakPlayerData.ccl = (CclLib *)calloc(1, sizeof(CclLib));
        if (NULL == m_adBreakPlayerData.ccl)
        {
            qDebug() << Q_FUNC_INFO << "Failed to allocate m_adBreakPlayerData.ccl structure";
        }
        else
        {
            m_adBreakPlayerData.ccl->session = ccl_ad_session_create(
                                         m_playerData.ccl->session, adInfo);
            if (NULL == m_adBreakPlayerData.ccl->session)
            {
                qDebug() << Q_FUNC_INFO << "ccl_ad_session_create failed";
                free(m_adBreakPlayerData.ccl);
                m_adBreakPlayerData.ccl = NULL;
            }
            else
            {
                // Attach ad session with separate player data context
                if (false == attachSession(m_adBreakPlayerData.ccl->session))
                {
                    qDebug() << Q_FUNC_INFO << "attachSession for ad session failed";
                    ccl_session_destroy(m_adBreakPlayerData.ccl->session);
                    free(m_adBreakPlayerData.ccl);
                    m_adBreakPlayerData.ccl = NULL;
                }
                else
                {
                    // After successful attach, startMonitoring has been called and notifier is ready
                    // Since this is server-side ad (continuous stream), player is already playing
                    // Set initial state to ad session immediately
                    qDebug() << Q_FUNC_INFO << "Ad session attached, setting initial PLAYING state";
                    if (m_adBreakPlayerData.ccl->notifier != NULL)
                    {
                        m_adBreakPlayerData.ccl->notifier->set_state(
                            m_adBreakPlayerData.ccl->notifier_context, CCL_PLAYER_STATE_PLAYING);
                    }
                }
            }
        }
    }

    destroyContentInfo(adInfo);
}

void ConvivaLoggingProxy::destroyAdSession(bool endAdBreak)
{
    qDebug() << Q_FUNC_INFO << "endAdBreak:" << endAdBreak;

    if (NULL != m_adBreakPlayerData.ccl)
    {
        if (NULL != m_adBreakPlayerData.ccl->session)
        {
            ccl_session_destroy(m_adBreakPlayerData.ccl->session);
            m_adBreakPlayerData.ccl->session = NULL;
        }
        free(m_adBreakPlayerData.ccl);
        m_adBreakPlayerData.ccl = NULL;
    }

    if (endAdBreak)
    {
        if (NULL != m_playerData.ccl && NULL != m_playerData.ccl->session)
        {
            qDebug() << Q_FUNC_INFO << "Sending Conviva.PodEnd event";
            ccl_dictionary_t *attr = ccl_dictionary_create();
            if (NULL == attr)
            {
                qDebug() << Q_FUNC_INFO << "ccl_dictionary_create failed for PodEnd";
            }
            else
            {
                ccl_dictionary_put(attr, "adType", "Server Side");
                if (CCL_SUCCESS != ccl_session_send_event(m_playerData.ccl->session,
                                                          "Conviva.PodEnd", attr))
                {
                    qDebug() << Q_FUNC_INFO << "ccl_session_send_event PodEnd failed";
                }
                ccl_dictionary_destroy(attr);
            }
        }

        /* Reset ad break tracking flags */
        m_isAdbreakStartEventCreated = false;
    }
}

void ConvivaLoggingProxy::notifyConviva(const QString &event, const QString &msg)
{
    static bool isSeeking = false;
    static bool isBuffering = false;
    static int pausePos = 0;
    QString adBreakSessionEndedStr = QString();
    bool isAdBreakSessionEnded = false;

    // Check if ccl is already initialised.
    if (!m_platformInstance->isCCLInitialised())
    {
        qDebug() << Q_FUNC_INFO << "CCL has not been initialised.";
        return;
    }

    m_event = m_QStringToEnum[event];
    qDebug() << Q_FUNC_INFO << "msg::" << msg << " m_event::" << m_event;

    QString sessionId = getFieldValue(msg, "sessionId");
    qDebug() << Q_FUNC_INFO << "sessionId=" << sessionId << ", m_sessionId=" << m_sessionId;

    if ((!sessionId.isEmpty()) && (!m_sessionId.isEmpty())
        && (m_sessionId != sessionId)) {
        if (m_event == CREATE_CONVIVA_SESSION)
        {
           setNotifierPlayState(CCL_PLAYER_STATE_STOPPED);
           destroySession();
           m_playerData.isSessionCreated = false;
           m_sessionId = QString();
        }
        else
        {
            qDebug() << Q_FUNC_INFO << "Event received after session close!"
                << "Mismatched event received:" << m_event;
            return;
        }
    }
    switch (m_event)
    {
        /* Create a Conviva session as soon as viewer clicks PLAY on the asset.
         * And send the BUFFERING event.
         */
        case CREATE_CONVIVA_SESSION:
        {
            if (!m_playerData.isSessionCreated)
            {
                qDebug() << Q_FUNC_INFO << "Creating the session with Conviva...";
                createConvivaSession(msg);
                setNotifierPlayState(CCL_PLAYER_STATE_BUFFERING);
            }
        }
        break;

        case UPDATE_CONVIVA_SESSION:
        {
            qDebug() << Q_FUNC_INFO << "Updating the session with Conviva...";
            updateConvivaSession(msg);
        }

        break;

        case PLAY:
        case RESUME:
        case BUFFERING_END:
        {
            if (NULL != m_playerData.ccl)
            {
                if (isSeeking)
                {
                    QString speed = getFieldValue(msg, "speed");
                    if (speed.isEmpty())
                    {
                        speed = "X1";
                    }
                    qDebug() << Q_FUNC_INFO << " speed = " << speed;

                    /* Setting Seek End only in case of Normal PLAY(skipping for Trickmode PLAY) */
                    if (speed == "X1")
                    {
                        int position = 0;
                        QString str = getFieldValue(msg, "position");
                        if (!str.isEmpty())
                        {
                            position = str.toInt();
                            setNotifierSeek(CCL_PLAYER_SEEK_END, position);
                            isSeeking = false;
                        }
                    }
                }
                else if (m_event == RESUME)
                {
                    QString str = getFieldValue(msg, "position");

                    /* In case of thumbnail scrubbing, need to report Player Seek End event
                       when there is a difference in play position b/w pause initiated via
                       launching Thumbnail Timeline & resume playback via selecting Thumbnail,
                       along with existing events for states Paused & Playing. */
                    if (!str.isEmpty() && pausePos!= str.toInt() && pausePos != 0)
                    {
                        setNotifierSeek(CCL_PLAYER_SEEK_END, str.toInt());
                    }
                }

                /* To avoid setting PLAY state during Trick mode for the
                   event sequence play BUFFERING->PLAY(HAS_ENOUGH_DATA)->Trick mode.*/
                if (isBuffering)
                {
                   isBuffering = false;
                }
                setNotifierPlayState(CCL_PLAYER_STATE_PLAYING);
            }
        }
        break;

        case PAUSE:
        {
            if (NULL != m_playerData.ccl)
            {
                pausePos = 0;
                QString str = getFieldValue(msg, "position");
                if (!str.isEmpty())
                {
                    int position = str.toInt();
                    qDebug() << Q_FUNC_INFO << " position = " << position;
                    if (isSeeking)
                    {
                        setNotifierSeek(CCL_PLAYER_SEEK_END, position);
                        isSeeking = false;
                    }
                    else {
                        pausePos = position; /* for thumbnail scrubbing usecase */
                    }
                }
                setNotifierPlayState(CCL_PLAYER_STATE_PAUSED);
            }
        }
        break;

        case TRICKMODE:
        {
            if (NULL != m_playerData.ccl && !isSeeking)
            {
                int position = 0;

                /* IPDTH-21671 Fix: When Trick mode starts during play BUFFERING,
                   Middleware sends Trick mode event and discards next expected
                   event HAS_ENOUGH_DATA. So in this case need to change the Conviva
                   state from BUFFERING to PLAY and then continue with Trick mode.*/
                if (isBuffering == true)
                {
                    setNotifierPlayState(CCL_PLAYER_STATE_PLAYING);
                    isBuffering = false;
                }
                QString str = getFieldValue(msg, "position");
                if (!str.isEmpty())
                {
                    position = str.toInt();
                    setNotifierSeek(CCL_PLAYER_SEEK_START, position);
                    isSeeking = true;
                }
            }
        }
        break;

        case BUFFERING_START:
        {
            setNotifierPlayState(CCL_PLAYER_STATE_BUFFERING);
            QString speed = getFieldValue(msg, "speed");
            if (speed.isEmpty())
            {
                speed = "X1";
            }
            qDebug() << Q_FUNC_INFO << " speed = " << speed;

            /* Setting isBuffering true only in case buffering during Normal PLAY */
            if (speed == "X1")
            {
                isBuffering = true;
            }
        }
        break;

        case BITRATE_SWITCH:
        {
            uint64_t bitrate = 0;
            // #contentType=#contentId=#bitRate=#sessionId="
            bitrate = getFieldValue(msg, "bitRate").toInt();
            setNotifierBitrate(bitrate);
        }
        break;

        case ENDOFFILE:
        {
            qDebug() << Q_FUNC_INFO << "EOF received."
                     << "Conviva session will be closed with STOP event.";

            /* [IPDTH-7153]-[Conviva]:Seek end cleanup, if isSeeking is true. */
            if (isSeeking)
            {
                if (NULL != m_playerData.ccl)
                {
                    /* Setting Seek End string and Ignores putting position value
                     * in CCL Dictionary(by setting position = -1),
                     *  becuase End of File is reached. */
                    int position = -1;
                    setNotifierSeek(CCL_PLAYER_SEEK_END, position);
                    isSeeking = false;
                }
            }
        }
        break;

        case STOP:
        {
            if (NULL != m_playerData.ccl)
            {
                if (isSeeking)
                   
                {
                    int position = 0;
                    QString str = getFieldValue(msg, "position");
                    if (!str.isEmpty()) {
                        position = str.toInt();
                        setNotifierSeek(CCL_PLAYER_SEEK_END, position);
                        isSeeking = false;
                    }
                }

                if (sessionId == m_sessionId)
                {
                    setNotifierPlayState(CCL_PLAYER_STATE_STOPPED);
                    if (m_isAdbreakStartEventCreated)
                    {
                        destroyAdSession(false);
                        m_isAdbreakStartEventCreated = false;
                    }
                    destroySession();
                    m_playerData.isSessionCreated = false;
                    m_sessionId = QString();
                    qDebug() << Q_FUNC_INFO << "event=STOP: isSessionCreated made false";
                }
            }
        }
        break;

        case ERROR:
        {
            QString errorStr = getFieldValue(msg, "error");
            int isDRMError = getFieldValue(msg, "isDRMError").toInt();
            int isFatal = getFieldValue(msg, "isFatal").toInt();

            if (!errorStr.isEmpty())
            {
                if (isDRMError)
                {
                    qDebug() << Q_FUNC_INFO << "Setting DRM error : ["
                             << errorStr << "]";
                    setSessionError(errorStr, isFatal);
                }
                else
                {
                    qDebug() << Q_FUNC_INFO << "Setting player error : ["
                             << errorStr << "]";
                    setError(errorStr, isFatal);
                }

                // Destroy the session if fatal errors are seen.
                if (isFatal && (NULL != m_playerData.ccl))
                {
                    qDebug() << Q_FUNC_INFO << "Fatal error seen! Stopping the session...";
                    setNotifierPlayState(CCL_PLAYER_STATE_STOPPED);
                    if (m_isAdbreakStartEventCreated)
                    {
                        destroyAdSession(false);
                        m_isAdbreakStartEventCreated = false;
                    }
                    destroySession();
                    m_playerData.isSessionCreated = false;
                    m_sessionId = QString();
                    qDebug() << Q_FUNC_INFO << "event=ERROR: isSessionCreated made false";
                }
            }
        }
        break;

        case AUDIOLANGUAGE_CHANGED:
        {
            QString language = getFieldValue(msg, "lang");

            if(!language.isEmpty())
            {
                sendCustomEvent("audioTrack", language);
            }
            QString audioFormat = getFieldValue(msg, "audioFormat");

            if (!audioFormat.isEmpty())
            {
                sendCustomEvent("audioFormat", audioFormat);
            }
        }
        break;

        case SUBTITLELANGUAGE_CHANGED:
        {
            QString language = getFieldValue(msg, "subtitleLanguage");

            if(!language.isEmpty())
            {
                sendCustomEvent("subtitleTrack", language);
            }
        }
        break;

        case ADBREAK_START:
        {
            qDebug() << Q_FUNC_INFO << "ADBREAK_START msg::" << msg;
            createAdConvivaSession(msg);
        }
        break;

        case ADBREAK_END:
        {
            qDebug() << Q_FUNC_INFO << "ADBREAK_END msg::" << msg;
            adBreakSessionEndedStr = getFieldValue(msg, "adBreakSessionEnded");
            isAdBreakSessionEnded = (adBreakSessionEndedStr == "true");
            /* Notifying play state as Stopped to ad sesion after Ad playback for each ad is ended */
            if(m_adBreakPlayerData.ccl != NULL)
            {
                m_adBreakPlayerData.ccl->notifier->set_state(
                            m_adBreakPlayerData.ccl->notifier_context, CCL_PLAYER_STATE_STOPPED);
            }
            destroyAdSession(isAdBreakSessionEnded);
        }
        break;

        case _DEFAULT:
        default:
            break;
    }
}

void ConvivaLoggingProxy::createConvivaSession(QString msg)
{
    qDebug() << Q_FUNC_INFO;
    QMap<QString, QString> contentInfoMap;
    QString contentInstanceType;
   
    //Calling parseHDMISmartcardIdAndNetworkInfo to get the smart card info
    if (m_cardId.isEmpty())
    {
        parseHDMISmartcardIdAndNetworkInfo();
    }

    QString contentPlaybackType = getFieldValue(msg, "contentType");
    if (contentPlaybackType.isEmpty())
    {
        qDebug() << Q_FUNC_INFO << "contentPlaybackType is invalid!";
        return;
    }

    QString streamUrl = getFieldValue(msg, "streamUrl");
    if (streamUrl.isEmpty())
    {
        // Ideally, this would never happen.
        qDebug() << Q_FUNC_INFO
    << "streamUrl is empty! Setting to default value";
        streamUrl = "N/A";
    }

    if(m_householdId.isEmpty()) {
        qDebug() << Q_FUNC_INFO << "m_householdId is invalid!";
        return;
    }

    qDebug() << Q_FUNC_INFO << "contentPlaybackType:" << contentPlaybackType;

    /* contentInstanceType is not required for LIVE */
    if ("LIVE" != contentPlaybackType)
    {
        contentInstanceType = m_contentInstanceTypeMap[contentPlaybackType];
        qDebug() << Q_FUNC_INFO << "contentInstanceType:" << contentInstanceType;
    }

    m_playerData.ccl = createSession(createContentInfo(
                            (const char*)contentPlaybackType.toUtf8().data(),
                            (const char*)streamUrl.toUtf8().data()));

    if (NULL == m_playerData.ccl)
    {
        qDebug() << Q_FUNC_INFO << "createSession failed returned NULL pointer";
        return;
    }

    if (false == attachSession(m_playerData.ccl->session))
    {
        qDebug() << Q_FUNC_INFO << "attachSession failed";
        ccl_session_destroy(m_playerData.ccl->session);
        m_playerData.ccl->session = NULL;
        if (NULL != m_playerData.ccl)
        {
            free(m_playerData.ccl);
            m_playerData.ccl = NULL;
        }
        m_playerData.isSessionCreated = false;
        m_sessionId = QString();
        return;
    }

    QString contentInstanceId = getFieldValue(msg, "contentId");
    QString sessionId = getFieldValue(msg, "sessionId");
    QString appVersion = m_platformInstance->getAppVersion();
    QString tvModelName = getFieldValue(msg, "tvModelName");

    m_playerData.isSessionCreated = true;
    m_sessionId = sessionId;     // set sessionId.
    qDebug() << Q_FUNC_INFO <<"updated m_sessionId  with " << sessionId;
    qDebug() << Q_FUNC_INFO << "isSessionCreated made true";

    if (!contentInstanceId.isEmpty()) 
    {
        qDebug() << Q_FUNC_INFO << "contentInstanceId:" << contentInstanceId;
        // Insert "contentId" custom tag.
        contentInfoMap.insert("contentId", contentInstanceId);
        m_contentID = contentInstanceId;
    }
    if (!contentPlaybackType.isEmpty()) 
    {
        qDebug() << Q_FUNC_INFO << "contentPlaybackType:" << contentPlaybackType;
        // Insert "contentPlaybackType" custom tag.
        contentInfoMap.insert("contentPlaybackType", contentPlaybackType);
    }
    if (!m_deviceId.isEmpty()) 
    {
        qDebug() << Q_FUNC_INFO << "deviceId:" << m_deviceId;
        // Insert "deviceId" custom tag.
        contentInfoMap.insert("deviceId", m_deviceId);
    }
    if (!sessionId.isEmpty()) 
    {
        qDebug() << Q_FUNC_INFO << "sessionId:" << sessionId;
        // Insert "sessionId" custom tag.
        contentInfoMap.insert("sessionId", sessionId);
    }
    if (!appVersion.isEmpty()) {
        qDebug() << Q_FUNC_INFO << "ivpAppVersion:" << appVersion;
        // Insert "ivpAppVersion" custom tag.
        contentInfoMap.insert("ivpAppVersion", appVersion);
    }

    if (!tvModelName.isEmpty()) 
    {
        qDebug() << Q_FUNC_INFO << "tvModelName:" << tvModelName;
        // Insert "tvModelName" custom tag.
        contentInfoMap.insert("tvModelName", tvModelName);
    }

    if (!m_driverVersion.isEmpty()) 
    {
        qDebug() << Q_FUNC_INFO << "stbDriverVersion:" << m_driverVersion;
        // Insert "stbDriverVersion" custom tag.
        contentInfoMap.insert("stbDriverVersion", m_driverVersion);
    }

    // Insert "streamProtocol" custom tag.
    contentInfoMap.insert("streamProtocol", STREAM_PROTOCOL);
    // Insert "playerVendor" custom tag.
    contentInfoMap.insert("playerVendor", PLAYER_VENDOR_NAME);
    // Insert "playerVersion" custom tag.
    contentInfoMap.insert("playerVersion", PLAYER_VERSION);
    // Insert "productId" custom tag.
    contentInfoMap.insert("productId", PRODUCT_ID);
    // Insert "community" custom tag.
    contentInfoMap.insert("community", NOT_AVAILABLE);

    updateContentInfo(contentInfoMap);

    if (m_clientToken.isEmpty() && ("VOD" == contentPlaybackType || "VOD-PREVIEW" == contentPlaybackType))
    {
        fetchClientToken();
    }

    // Parse Live Content Metadata for ABR Linear
    if ("LIVE" == contentPlaybackType)
    {
        parseLiveContentMetadata(msg);
    }
    else if(("VOD" == contentPlaybackType || "VOD-PREVIEW" == contentPlaybackType) && (!m_clientToken.isEmpty()))
    {
        /* uses /ctap/r1.6.0/shared/asset/ API to get asset details */
        parseVodAssetMetadata(contentInstanceId, contentInstanceType);
    } else {
        /* uses /ctap/r1.3.0/contentInstances/ API to get asset details for TSTV-RESTART, CDVR */
        parseAdditionalContentMetadata(contentInstanceId, contentInstanceType);
    }

}

void ConvivaLoggingProxy::updateConvivaSession(QString msg)
{
    qDebug() << Q_FUNC_INFO << msg;
    QMap<QString, QString> contentInfoMap;

    // Insert "audioFormat" custom tag default setting.
    contentInfoMap.insert("audioFormat", NOT_AVAILABLE);
    // Insert "audioTrack" custom tag  default setting.
    contentInfoMap.insert("audioTrack", NOT_AVAILABLE);
    // Insert "subtitleTrack" custom tag  default setting.
    contentInfoMap.insert("subtitleTrack", NOT_AVAILABLE);

    QString audioTrack = getFieldValue(msg, "lang");
    if (!audioTrack.isEmpty())
    {
        qDebug() << Q_FUNC_INFO << "audioTrack:" << audioTrack;
        // Insert "audioTrack" custom tag.
        contentInfoMap.insert("audioTrack", audioTrack);
    }

    QString audioFormat = getFieldValue(msg, "audioFormat");
    if (!audioFormat.isEmpty())
    {
        qDebug() << Q_FUNC_INFO << "audioFormat:" << audioFormat;
        // Insert "audioFormat" custom tag.
        contentInfoMap.insert("audioFormat", audioFormat);
    }

    QString subtitleTrack = getFieldValue(msg, "subtitleLanguage");
    if (!subtitleTrack.isEmpty())
    {
        qDebug() << Q_FUNC_INFO << "subtitleTrack:" << subtitleTrack;
        // Insert "subtitleTrack" custom tag.
        contentInfoMap.insert("subtitleTrack", subtitleTrack);
    }

    updateContentInfo(contentInfoMap);
}

void ConvivaLoggingProxy::parseLiveContentMetadata(QString msg)
{
    qDebug() << Q_FUNC_INFO << msg;
    QMap<QString, QString> contentInfoMap;

   
    QString channelName = getFieldValue(msg, "channelName");
    QString eventName = getFieldValue(msg, "eventName");

    if (!channelName.isEmpty())
    {
        qDebug() << Q_FUNC_INFO << "channelName:" << channelName;
        // Insert "channel" custom tag.
        contentInfoMap.insert("channel", channelName);
    }

    if (!eventName.isEmpty())
    {
        qDebug() << Q_FUNC_INFO << "eventName:" << eventName;
        // Insert eventName for "show" custom tag.
        contentInfoMap.insert("show", eventName);
    }

    updateContentInfo(contentInfoMap);
}

void ConvivaLoggingProxy::parseAdditionalContentMetadata(QString contentInstanceId,
                                                   QString contentInstanceType)
{
    qDebug() << Q_FUNC_INFO;
    ConvivaLoggingProxy *proxyInstance = ConvivaLoggingProxy::GetInstance();
    QNetworkReply *reply;
    if (!contentInstanceId.isEmpty())
    {
        QString url = QString(STB_REF_BASE_URL) + QString(CONTENTINSTANCES_URL)
                                                + contentInstanceId + "~" + contentInstanceType;
        qDebug() << Q_FUNC_INFO << "::url" << url;

        // Sending GET request to get version
        if (proxyInstance->m_platformInstance)
        {
            reply = m_networkManager->get(QNetworkRequest(QUrl(url)));
            connect(reply, SIGNAL(finished()), proxyInstance,
                                   SLOT(parseAdditionalContentMetadataSlot()));
        }
    }
    else
    {
        ccl_content_info_t *info = ccl_content_info_create();
        if (NULL != info)
        {
            qDebug() << Q_FUNC_INFO << "Setting asset_name to N/A";
            info->asset_name = strdup((char *)NOT_AVAILABLE);
            ccl_session_update_content_info(m_playerData.ccl->session, info);
            destroyContentInfo(info);
        }
    }
}

void ConvivaLoggingProxy::parseVodAssetMetadata(QString contentInstanceId,
                                                 QString contentInstanceType)
{
    qDebug() << Q_FUNC_INFO;
    ConvivaLoggingProxy *proxyInstance = ConvivaLoggingProxy::GetInstance();
    QNetworkReply *reply;
    if (!contentInstanceId.isEmpty())
    {
        QString url = QString(STB_REF_BASE_URL) + QString(SHARED_ASSET_URL)
            + contentInstanceId + "~" + contentInstanceType + "?clientToken=" + m_clientToken;
        qDebug() << Q_FUNC_INFO << "::url" << url;

        // Sending GET request to get version
        if (proxyInstance->m_platformInstance)
        {
            reply = m_networkManager->get(QNetworkRequest(QUrl(url)));
            connect(reply, SIGNAL(finished()), proxyInstance,
                                   SLOT(parseVodAssetMetadataSlot()));
        }
    }
    else
    {
        ccl_content_info_t *info = ccl_content_info_create();
        if (NULL != info)
        {
            qDebug() << Q_FUNC_INFO << "Setting asset_name to N/A";
            info->asset_name = strdup((char *)NOT_AVAILABLE);
            ccl_session_update_content_info(m_playerData.ccl->session, info);
            destroyContentInfo(info);
        }
    }
}

       
void ConvivaLoggingProxy::fetchClientToken(void)
{
    qDebug() << Q_FUNC_INFO;

    if (m_clientToken.isEmpty())
    {
        // Get clientToken over dbus call
        QDBusPendingReply<QString> clientTokenReply =
             ConvivaLoggingProxy::GetInstance()->m_convivaDBusInterface->getClientToken();
        clientTokenReply.waitForFinished();

        if (clientTokenReply.isError())
        {
            qDebug() << Q_FUNC_INFO
                     << "clientTokenReply is in error! Method call failed!";
        }
        else if (clientTokenReply.isFinished())
        {
            m_clientToken = clientTokenReply.value();
        }
    }
    qDebug() << Q_FUNC_INFO << "m_clientToken [" << m_clientToken << "]\n";
}

void ConvivaLoggingProxy::parseHDMISmartcardIdAndNetworkInfo(void)
{
    qDebug() << Q_FUNC_INFO;
    ConvivaLoggingProxy *player = ConvivaLoggingProxy::GetInstance();
    QNetworkReply *reply;
    QString url = QString(STB_REF_BASE_URL) + QString(DEVICES_ME_STATUS_URL);

    // This ref query is required since we need to update the netwok status
    //for every conviva session.
    if (player->m_platformInstance)
    {
        reply = player->m_networkManager->get(QNetworkRequest(QUrl(url)));
        connect(reply, SIGNAL(finished()), player, SLOT(parseHDMISmartcardIdAndNetworkInfoSlot()));
    }
}

void ConvivaLoggingProxy::parseExtendedNetworkInfo(QString networkName)
{
    qDebug() << Q_FUNC_INFO;
    ConvivaLoggingProxy *player = ConvivaLoggingProxy::GetInstance();
    QNetworkReply *reply;
    QString url = QString(STB_REF_BASE_URL) + QString(DEVICES_ME_SETTINGS_NETWORK_URL) + \
                  networkName + QString(CONVIVA_QUERY_PARAM_NAME_SEP) + \
                  QString(CONVIVA_QUERY_PARAM_WIFI_INFO_NAME) + QString(CONVIVA_QUERY_PARAM_VAL_SEP) + \
                  QString(CONVIVA_QUERY_PARAM_WIFI_INFO_VAL);

    if (player->m_platformInstance)
    {
        reply = player->m_networkManager->get(QNetworkRequest(QUrl(url)));
        connect(reply, SIGNAL(finished()), player, SLOT(parseExtendedNetworkInfoSlot()));
    }
}

void ConvivaLoggingProxy::parseHDMISmartcardIdAndNetworkInfoSlot(void)
{
    qDebug() << Q_FUNC_INFO;
    QJsonValue tvResolutionValue;
    QNetworkReply *reply = (QNetworkReply *)sender();
    QMap<QString, QString> contentInfoMap;

    switch (reply->error())
    {
        case QNetworkReply::NoError: {
            QString str = QString(reply->readAll());
            qDebug() << Q_FUNC_INFO << "QNetworkReply::NO ERROR" << endl<<str;
            QJsonParseError err;
            err.error = QJsonParseError::NoError;
            QJsonDocument document =
                          QJsonDocument::fromJson(str.toUtf8(), &err);
            if (err.error != QJsonParseError::NoError)
            {

                qDebug() << Q_FUNC_INFO << "Unable to parse json " << err.errorString();
                goto errorHandler;
            }
            QJsonObject devStatusObj = document.object();

            // Parse HDMI related info
            qDebug() << Q_FUNC_INFO << "Parse HDMI related info" <<endl;

            if(devStatusObj.contains("hdmiStatus"))
            {
                QJsonObject hdmiStatus = devStatusObj.value("hdmiStatus").toObject();
                qDebug() << Q_FUNC_INFO << "Parse TV resolution" <<endl;
                //Parse TV resolution
                tvResolutionValue = hdmiStatus.value("videoResolution");

                if (!tvResolutionValue.isUndefined() && tvResolutionValue.isString())
                {
                    qDebug() << Q_FUNC_INFO << tvResolutionValue.toString();
                    contentInfoMap.insert("videoResolution", tvResolutionValue.toString());
               }
            }

            // Parse smartCardInfo
            qDebug() << Q_FUNC_INFO << "Parse smartCard info" <<endl;

            if (devStatusObj.contains("smartCardInfo"))
            {
                QJsonObject smartCardInfo = document.object().value("smartCardInfo").toObject();

                if (smartCardInfo.contains("cardId"))
                {
                    qDebug() << Q_FUNC_INFO << "Smart card Id is :"
                             << smartCardInfo["cardId"].toString();
                    // Insert "smartCardId" custom tag.
                    contentInfoMap.insert("smartCardId", smartCardInfo["cardId"].toString());
                    // Store cardId in member variable for crash tracking
                    m_cardId = smartCardInfo["cardId"].toString();
                }
                else
                {
                    contentInfoMap.insert("smartCardId", NOT_AVAILABLE);
                }
            }

            //Parse network name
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
                        contentInfoMap.insert("connectionType", "WiFi");
                        parseExtendedNetworkInfo("wifi");
                    }
                    else
                        contentInfoMap.insert("connectionType", obj["interfaceType"].toString());
                    break;
                }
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

    updateContentInfo(contentInfoMap);

    errorHandler:
    disconnect(reply, SIGNAL(finished()), ConvivaLoggingProxy::GetInstance(),
                                          SLOT(parseHDMISmartcardIdAndNetworkInfoSlot()));
    reply->deleteLater(); // prevent memory leak
    reply = NULL;
}

void ConvivaLoggingProxy::parseExtendedNetworkInfoSlot(void)
{
    qDebug() << Q_FUNC_INFO;
    QJsonValue nwInfoValue;
    QNetworkReply *reply = (QNetworkReply *)sender();
    QMap<QString, QString> contentInfoMap;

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

                    //parse signalStrength
                    nwInfoValue = wifiAccessPoint.value("signalStrength");
                    if (!nwInfoValue.isUndefined())
                    {
                        qDebug() << Q_FUNC_INFO << nwInfoValue.toInt();
                        contentInfoMap.insert("wifiSignalStrength",
                               QString::number(nwInfoValue.toInt()));
                    }

                    //parse encryptionType
                    nwInfoValue = wifiAccessPoint.value("encryptionType");
                    if (!nwInfoValue.isUndefined() && nwInfoValue.isString())
                    {
                        qDebug() << Q_FUNC_INFO << nwInfoValue.toString();
                        contentInfoMap.insert("wifiSecurity", nwInfoValue.toString());
                    }
                }

                // Insert "carrier" custom tag.
                contentInfoMap.insert("carrier", NOT_AVAILABLE);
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
    updateContentInfo(contentInfoMap);
    errorHandler:
    disconnect(reply, SIGNAL(finished()), ConvivaLoggingProxy::GetInstance(),
                                         SLOT(parseExtendedNetworkInfoSlot()));
    reply->deleteLater(); // prevent memory leak
    reply = NULL;
}

void ConvivaLoggingProxy::parseAdditionalContentMetadataSlot(void)
{
    qDebug() << Q_FUNC_INFO;
    QMap<QString, QString> contentInfoMap;
    QString value;
    QNetworkReply *reply = (QNetworkReply *)sender();

    QMap<QString, QString> customTagKeyMap;
    customTagKeyMap.insert("seasonNumber", "season");
    customTagKeyMap.insert("episodeTitle", "episodeName");
    customTagKeyMap.insert("title", "show");
    customTagKeyMap.insert("genres", "genre");

    const QStringList responseKeyList {"contentType", "channel", "title", "seasonNumber",
      "episodeNumber", "episodeTitle","genres", "category", "pubDate", "subGenre", "rating"};

    if (NULL == m_playerData.ccl || NULL == m_playerData.ccl->session) {
        qDebug() << Q_FUNC_INFO
                 << "Conviva session has been closed/is not created. Returning.";
        goto errorHandler;
    }


    switch (reply->error()) {
        case QNetworkReply::NoError:
        {
            qDebug() << Q_FUNC_INFO << "QNetworkReply::NO ERROR" << endl;
            QJsonParseError err;
            err.error = QJsonParseError::NoError;
            QString response = QString(reply->readAll());
            QJsonDocument respJsonDoc = QJsonDocument::fromJson(response.toUtf8(), &err);
            if (err.error != QJsonParseError::NoError)
            {
                qWarning() << Q_FUNC_INFO << "Unable to parse json " << err.errorString();
                goto errorHandler;
            }
            QJsonObject respJsonObj = respJsonDoc.object();
            QJsonObject contentObj = respJsonObj["content"].toObject();
            for (const auto& key : responseKeyList)
            {
                value = QString(); // clear the previous content.
                if (!contentObj[key].isNull())
                {
                    qDebug() << Q_FUNC_INFO << "Found content key: " << key <<" value " << contentObj[key]
                             << "str" << contentObj[key].toString();

                    // Check the type of the field.
                    if (contentObj[key].isDouble())
                        value = QString::number(contentObj[key].toDouble()/1000);
                    else if (contentObj[key].isString())
                        value = contentObj[key].toString();
                    else if (contentObj[key].isArray())
                    {
                        QJsonValue agentsArrayValue = contentObj[key].toArray();
                        QJsonArray agentsArray = agentsArrayValue.toArray();
                        foreach (const QJsonValue& v, agentsArray)
                        {
                            if (!v.isNull() && v.isObject() && v.toObject().contains("name"))
                            {
                                qDebug() << Q_FUNC_INFO
                                         << v.toObject().value("name").toString();
                                value += v.toObject().value("name").toString() + " ";
                            }
                        }
                    }
                }
                // Insert in the main content metadata map.
                if (!value.isNull() && !value.isEmpty())
                {
                    // Rename the custom tag key if necessary.
                    if (customTagKeyMap.contains(key))
                        contentInfoMap.insert(customTagKeyMap[key], value);
                    else
                        contentInfoMap.insert(key, value);
                }
                else
                {
                    // Rename the custom tag key if necessary.
                    if (customTagKeyMap.contains(key))
                    {
                        /* Copying "title" value for "episodeName", if "episodeTitle"
                           is not ingested in the Asset for "episode" contentType. */
                        if ((key == "episodeTitle") && (contentInfoMap.value("contentType") == "episode"))
                        {
                             contentInfoMap.insert(customTagKeyMap[key], contentInfoMap.value("show"));
                        }
                        else
                        {
                            contentInfoMap.insert(customTagKeyMap[key], "N/A");
                        }
                    }
                    else
                    {
                        contentInfoMap.insert(key, "N/A");
                    }

                }
            }

            // Insert content duration
            if (!respJsonObj["duration"].isNull())
            {
                value = QString::number(respJsonObj["duration"].toDouble()/1000);

                qDebug() << Q_FUNC_INFO << "duration" << respJsonObj["duration"]
                         << "str" << value;
                contentInfoMap.insert("duration", value);
            }
        }
        break;
        default:
        {
            qDebug() << Q_FUNC_INFO << "Error occured: " << reply->error()
                     << " : " << reply->errorString();
            goto errorHandler;
        }
        break;

    }
    updateContentInfo(contentInfoMap);
    errorHandler:
    disconnect(reply, SIGNAL(finished()), ConvivaLoggingProxy::GetInstance(),
                                   SLOT(parseAdditionalContentMetadataSlot()));
    reply->deleteLater();
    reply = NULL;
}

void ConvivaLoggingProxy::parseVodAssetMetadataSlot(void)
{
    qDebug() << Q_FUNC_INFO;
    QMap<QString, QString> contentInfoMap;
    QString value;
    QNetworkReply *reply = (QNetworkReply *)sender();

    QMap<QString, QString> customTagKeyMap;
    customTagKeyMap.insert("seasonNumber", "season");
    customTagKeyMap.insert("episodeTitle", "episodeName");
    customTagKeyMap.insert("title", "show");
    customTagKeyMap.insert("genres", "genre");

    const QStringList responseKeyList {"contentType", "channel", "title", "seasonNumber",
      "episodeNumber", "episodeTitle","genres", "category", "pubDate", "subGenre", "rating"};

    if (NULL == m_playerData.ccl || NULL == m_playerData.ccl->session) {
        qDebug() << Q_FUNC_INFO
                 << "Conviva session has been closed/is not created. Returning.";
        goto errorHandler;
    }


    switch (reply->error()) {
        case QNetworkReply::NoError:
        {
            qDebug() << Q_FUNC_INFO << "QNetworkReply::NO ERROR" << endl;
            QJsonParseError err;
            err.error = QJsonParseError::NoError;
            QString response = QString(reply->readAll());
            QJsonDocument respJsonDoc = QJsonDocument::fromJson(response.toUtf8(), &err);
            if (err.error != QJsonParseError::NoError)
            {
                qWarning() << Q_FUNC_INFO << "Unable to parse json " << err.errorString();
                goto errorHandler;
            }

            QJsonObject respJsonObj = respJsonDoc.object();
            for (const auto& key : responseKeyList)
            {
                value = QString(); // clear the previous content.
                if (!respJsonObj[key].isNull())
                {
                    qDebug() << Q_FUNC_INFO << "Found key: " << key <<" value:" << respJsonObj[key]
                             << "str" << respJsonObj[key].toString();

                    // Check the type of the field.
                    if (respJsonObj[key].isDouble())
                        value = QString::number(respJsonObj[key].toDouble()/1000);
                    else if (respJsonObj[key].isString())
                        value = respJsonObj[key].toString();
                    else if (respJsonObj[key].isArray())
                    {
                        QJsonValue agentsArrayValue = respJsonObj[key].toArray();
                        QJsonArray agentsArray = agentsArrayValue.toArray();
                        foreach (const QJsonValue& v, agentsArray)
                        {
                            if (!v.isNull() && v.isObject() && v.toObject().contains("name"))
                            {
                                qDebug() << Q_FUNC_INFO
                                         << v.toObject().value("name").toString();
                                value += v.toObject().value("name").toString() + " ";
                            }
                        }
                    }
                }
                // Insert in the main content metadata map.
                if (!value.isNull() && !value.isEmpty())
                {
                    // Rename the custom tag key if necessary.
                    if (customTagKeyMap.contains(key))
                        contentInfoMap.insert(customTagKeyMap[key], value);
                    else
                        contentInfoMap.insert(key, value);
                }
                else
                {
                    // Rename the custom tag key if necessary.
                    if (customTagKeyMap.contains(key))
                    {
                        /* Copying "title" value for "episodeName", if "episodeTitle"
                           is not ingested in the Asset for "episode" contentType. */
                        if ((key == "episodeTitle") && (contentInfoMap.value("contentType") == "episode"))
                        {
                             contentInfoMap.insert(customTagKeyMap[key], contentInfoMap.value("show"));
                        }
                        else
                        {
                            contentInfoMap.insert(customTagKeyMap[key], "N/A");
                        }
                    }
                    else
                    {
                        contentInfoMap.insert(key, "N/A");
                    }

                }
            }

            // Insert content duration
            if (!respJsonObj["duration"].isNull())
            {
                value = QString::number(respJsonObj["duration"].toDouble());

                qDebug() << Q_FUNC_INFO << "duration" << respJsonObj["duration"]
                         << "str" << value;
                contentInfoMap.insert("duration", value);
            }
        }
        break;
        default:
        {
            qDebug() << Q_FUNC_INFO << "Error occured: " << reply->error()
                     << " : " << reply->errorString();
            goto errorHandler;
        }
        break;

    }
    updateContentInfo(contentInfoMap);
    errorHandler:
    disconnect(reply, SIGNAL(finished()), ConvivaLoggingProxy::GetInstance(),
                                   SLOT(parseVodAssetMetadataSlot()));
    reply->deleteLater();
    reply = NULL;

}

void ConvivaLoggingProxy::updateContentInfo(QMap<QString, QString> contentInfoMap)
{
    qDebug() << Q_FUNC_INFO;

    if(true == contentInfoMap.isEmpty())
    {
        qDebug() << Q_FUNC_INFO << "contentInfoMap is empty";
        return;
    }

    if (NULL == m_playerData.ccl)
    {
        qDebug() << Q_FUNC_INFO << "m_playerData.ccl is NULL";
        return;
    }

    ccl_content_info_t *info = ccl_content_info_create();
    if (NULL == info)
    {
        qDebug() << Q_FUNC_INFO << "ccl_content_info_create failed returned NULL pointer";
        return;
    }
    else
    {
        // Update device information accordingly.
        if (contentInfoMap.contains("show"))
        {
            info->asset_name = strdup((char *)contentInfoMap.value("show").toUtf8().data());
        }
        if (contentInfoMap.contains("duration"))
        {
            info->duration = contentInfoMap.value("duration").toDouble();
            qDebug() << Q_FUNC_INFO << "duration" << info->duration;
            contentInfoMap.remove("duration");
        }
    }

    /* optional tags */
    ccl_dictionary_t *tags = ccl_dictionary_create();
    QMap<QString, QString>::const_iterator i = contentInfoMap.constBegin();
    while (i != contentInfoMap.constEnd()) {
        qDebug() << Q_FUNC_INFO << i.key() << "::" << i.value();
        ccl_dictionary_put(tags, i.key().toUtf8().data(), i.value().toUtf8().data());
        ++i;
    }

    info->tags = tags;

    ccl_session_update_content_info(m_playerData.ccl->session, info);
    destroyContentInfo(info);
}

/******************************************************************************/
/*                                                                            */
/* Player Interface, which implements ccl_player_t for the ccl library
 * to get the player's data. */
/*                                                                            */
/******************************************************************************/

/**
 * Invoked when the ccl monitoring is started.
 */
 void ConvivaLoggingProxy::startMonitoring(void *data,
                             ccl_notifier_t *notifier,
                             ccl_notifier_context_t *context)
{
    qDebug() << Q_FUNC_INFO;
    PlayerData *playerdata = (PlayerData *) data;
    
    // Store notifier in the ccl context of whichever PlayerData instance this is
    if (playerdata->ccl != NULL)
    {
        playerdata->ccl->notifier = notifier;
        playerdata->ccl->notifier_context = context;
    }
}

/**
 * Invoked when the ccl monitoring is stopped.
 */
void ConvivaLoggingProxy::stopMonitoring(void *data)
{
    qDebug() << Q_FUNC_INFO;
    PlayerData *playerdata = (PlayerData *) data;
    
    if (playerdata->ccl != NULL)
    {
        playerdata->ccl->notifier = NULL;
        playerdata->ccl->notifier_context = NULL;
    }
}

/**
 * Returns the current position of the playback in milliseconds.
 */
int ConvivaLoggingProxy::getPlayheadTime(void __attribute__((unused)) *data)
{
    qDebug() << Q_FUNC_INFO;
    int position = 0;

    // Get playheadTime.
    QDBusPendingReply<int> playheadTimeReply =
         ConvivaLoggingProxy::GetInstance()->m_convivaDBusInterface->getPlayheadTime();
    playheadTimeReply.waitForFinished();

    if (playheadTimeReply.isError()) {
        qDebug() << Q_FUNC_INFO
                 << "playheadTimeReply is in error! Method call failed!";
        position = -1;
    } else if (playheadTimeReply.isFinished()) {
        position = playheadTimeReply.value();
    }
    qDebug() << Q_FUNC_INFO << "Position [" << position << "]\n";

    return position;
}

/**
 * Returns the length of the data in millisecond present in the buffer.
 */
int ConvivaLoggingProxy::getBufferLength(void __attribute__((unused)) *data)
{
    qDebug() << Q_FUNC_INFO;
    int bufferLength = 0;

    // Get bufferLength.
    QDBusPendingReply<int> bufferLengthReply =
       ConvivaLoggingProxy::GetInstance()->m_convivaDBusInterface->getBufferLength();
    bufferLengthReply.waitForFinished();

    if (bufferLengthReply.isError()) {
        qDebug() << Q_FUNC_INFO
                 << "bufferLengthReply is in error! Method call failed!";
        bufferLength = -1;
    } else if (bufferLengthReply.isFinished()) {
        bufferLength = bufferLengthReply.value();
    }
    qDebug() << Q_FUNC_INFO << "BufferLength [" << bufferLength << "]\n";

    return bufferLength;
}

/**
 * Returns the framerate of the current stream.
 */
double ConvivaLoggingProxy::getRenderedFramerate(void __attribute__((unused)) *data)
{
    qDebug() << Q_FUNC_INFO;
    ConvivaLoggingProxy* player = ConvivaLoggingProxy::GetInstance();
    CclLib* ccl = player->m_playerData.ccl;
    double framerate = 0.0;
    static double prevFramerate = 0.0;

    // Get framerate.
    QDBusPendingReply<double> renderedFramerateReply =
                        player->m_convivaDBusInterface->getRenderedFramerate();
    renderedFramerateReply.waitForFinished();

    if (renderedFramerateReply.isError()) {
        qDebug() << Q_FUNC_INFO
                 << "renderedFramerateReply is in error! Method call failed!";
        framerate = -1;
    } else if (renderedFramerateReply.isFinished()) {
        framerate = renderedFramerateReply.value();
    }

    if (prevFramerate != framerate)
    {
        prevFramerate = framerate;
        // Call set_encoded_framerate() of CCL.
        ccl->notifier->set_encoded_framerate(ccl->notifier_context, (int)framerate);
    }
    qDebug() << Q_FUNC_INFO << "Framerate [" << framerate << "]\n";

    return framerate;
}

/**
 * Returns the buffer length threshold (in milliseconds) at which the
 * player will transition from playing to buffering.
 */
int ConvivaLoggingProxy::getMinBufferLength(void __attribute__((unused)) *data)
{
    qDebug() << Q_FUNC_INFO;
    return -1;
}

/**
 * Returns an identifier of the player.
 */
const char * ConvivaLoggingProxy::getPlayerType(void __attribute__((unused)) *data)
{
    qDebug() << Q_FUNC_INFO;
    return "Native";
}

/**
 * Returns a version of the player.
 */
const char * ConvivaLoggingProxy::getPlayerVersion(void __attribute__((unused)) *data)
{
    qDebug() << Q_FUNC_INFO;
    return "1.0";
}

/**
 * Timer callback to stop the Conviva tracker after crash event processing
 */
void ConvivaLoggingProxy::onCrashEventTimerExpired()
{
    qDebug() << Q_FUNC_INFO << "Crash event timer expired, stopping Conviva tracker";

    /* Stop the tracker to flush all events raised */
    cat_stop_tracker();

    if (m_crashEventTimer != nullptr)
    {
        m_crashEventTimer->stop();
        qDebug() << Q_FUNC_INFO << "Conviva tracker stopped successfully";
    }
}
