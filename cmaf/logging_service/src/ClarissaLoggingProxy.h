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
*  File Name           :  ClarissaLoggingProxy.h
*  Author              :
*  Originated          :
*
*  Description         :  This class is responsible for formatting, processing
*                         and uploading the logs to the Clarissa backend.
*
******************************************************************************/

#ifndef CLARISSA_LOGGINGPROXY_H_
#define CLARISSA_LOGGINGPROXY_H_

#include <string>
#include <QObject>
#include <QJsonDocument>
#include <QJsonObject>
#include <QUrlQuery>
#include <QNetworkReply>
#include <iostream>

#include "ccl/CE_AppDeviceMsg.h"
#include "ccl/CE_NetworkChange.h"
#include "ccl/ClarissaClient.h"
#include "ccl/DiscoveryParamsSupplier.h"
#include "ccl/TokenSupplier.h"
#include "ccl/DeviceInfoSupplier.h"

#include "LoggingServiceDefines.h"
#include "logger_interface.h"
#include "TokenProvider.h"
#include "DiscoveryParamsProvider.h"
#include "STBPlayerEventReporter.h"

#define NWM_CONNECTION_STATE_URL "http://localhost:8081/middleware/test/connectionState"

typedef struct PlayerSessionInfo_ {
    QString contentId;
    QString url;
    QString channelName;
    QString contentTitle;
    QString genre;
    QString seriesTitle;
    int seasonNumber;
    int episodeNumber;
} PlayerSessionInfo;

class DeviceInfoProvider;

class ClarissaLoggingProxy : public QObject {

    Q_OBJECT

public:

    static ClarissaLoggingProxy* GetInstance(QObject *parent = nullptr);

    std::shared_ptr<TokenProvider> getTokenProvider(void)
    {
        return m_tokenProvider;
    }

    CCL::ClarissaClient* getClarissaClient(void)
    {
        return m_client;
    }

    /**
     * This method parses the configuration for the Clarissa proxy and creates the
     * eventList. These lists are used when logReceivedSlot()
     * is triggered to find out if the received event is relevant for Clarissa and hence
     * needs further processing.
     */
    void processProxyConfiguration(const QJsonObject& loggingConfigurationsObj);

    /**
     * @brief notifyPlayerInit, this method is called from QML when VOD/PVR/Restart playback is initiated.
     */
    void notifyPlayerInit(const QString& eventPayload);

    /**
     * @brief notifySwitchIn, this method is called from QML when linear channel change is initiated.
     */
    void notifySwitchIn(const QString& eventPayload);

    void create(void);

    void destroy(void);

    /**
     * @brief diagnostics, fetch clarissa specific diagnostic information
     */
    QString diagnostics() const;

    enum ClarissaEvent {
        _DEFAULT,
        STB_POWER_ON,
        STB_STANDBY_IN,
        STB_STANDBY_OUT,
        CREATE_SESSION,
        UPDATE_SESSION,
        BUFFERING_START,
        BUFFERING_END,
        PLAY,
        PAUSE,
        RESUME,
        ENDOFFILE,
        STOP,
        ERROR,
        AUDIO_CHANGED,
        SUBTITLE_CHANGED,
        SKIP_FORWARD,
        SKIP_BACKWARD,
        TRICKMODE,
        BITRATE_SWITCH,
        DISKSPIN_ON,
        DISKSPIN_OFF,
        SIGNAL_FAILURE,
        SIGNAL_REGAINED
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

    void processDeviceInfoJson(const QByteArray& deviceInfoJson);

    void readNetworkTypeAndNotifyNetworkStateSlot(void);

    void NWMConnectionStateSlot(void);

private slots:
    void processRfConnectionSlot();

    void performDiscoverySlot();

private:
    // methods

    explicit ClarissaLoggingProxy(QObject *parent = nullptr);

    ~ClarissaLoggingProxy();

    /**
     * @brief getFieldValue, this method is used to retrieve the value for a
     * given fieldName in a given logLine.
     */
    QString getFieldValue(const QString &logLine, const QString &fieldName);

    void fetchNetworkTypeAndNotifyNetworkState(void);

    void fetchNWMConnectionState(void);

    void setNetworkState(LoggingServiceEnums::eLOGGING_Service_State networkStatus)
     {
         qDebug() << Q_FUNC_INFO << "networkStatus:" << networkStatus;
         m_networkStatus = networkStatus;
         fetchNetworkTypeAndNotifyNetworkState();
     }

    void writeEvent(const QString &event, const QString &msg);

    void notifyPlayerEvent(const ClarissaEvent &event, const QString &msg);

    void createClarissaSession(const QString &msg);

    void stopClarissaSession(const QString &msg, bool forceStop = false);

    void updateLiveClarissaSession(const QString &msg);

    void notifyAudioChanged(const QString &msg);

    void notifySubtitleChanged(const QString &msg);

    void notifyPlayerError(const QString &msg);

    void notifyBufferStartState(const QString &msg);

    void notifyPauseState(const QString &msg);

    void notifyPlayState(const QString &msg);

    void notifyStoppedState(const QString &msg);

    void notifyEof(const QString &msg);

    void notifyPositionChange(const QString &msg);

    void notifySeek(const QString &msg);

    void notifySignalFailure();

    void notifySignalRegain();

    void notifyBitRateSwitch(const QString &msg);

    void cleanup();

    void readCCLProxyConfig(void);

    void fetchRfConnectionsType(void);

    // data members
    QNetworkAccessManager *m_networkManager;
    LoggingServiceEnums::eLOGGING_Service_State m_networkStatus; // monitors connection status.
    QMap<QString, ClarissaEvent> m_QStringToEnum;
    QMap<QString, CCL::DictionaryEvent::CONTENT_TYPE> m_contentTypeMap;
    QMap<QString, QString> m_genreMap;
    QStringList m_eventList; // stores the events that have to be processed for Clarissa.
    CCL::ClarissaClient *m_client;
    std::shared_ptr<DiscoveryParamsProvider> m_discoveryParamsProvider;
    std::shared_ptr<TokenProvider> m_tokenProvider;
    std::shared_ptr<DeviceInfoProvider> m_deviceInfoProvider;

    std::shared_ptr<STBPlayerEventReporter> m_playerReporterInstance;
    QString m_contentId;
    CCL::DictionaryEvent::CONTENT_TYPE m_contentType;
    PlayerSessionInfo m_playerSessionInfo;

    QTimer* m_discoveryTimer;
    bool m_forceDiscovery;

signals:
    void performDiscovery();
};

#endif /* CLARISSA_LOGGINGPROXY_H_ */

