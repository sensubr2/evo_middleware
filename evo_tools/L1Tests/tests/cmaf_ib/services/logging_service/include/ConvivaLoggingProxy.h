/*****************************************************************************
*  Copyright (c) 2026  : SYNAMEDIA
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Limited without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Task/Module Name    :  Conviva
*  File Name           :  ConvivaLoggingProxy.h
*  Author              :  Krishna Kishore Reddy S
*  Originated          :
*
*  Description         :  This class is responsible for processing the logs
*                         needed for Conviva.
*
******************************************************************************/

#ifndef CONVIVA_LOGGINGPROXY_H_
#define CONVIVA_LOGGINGPROXY_H_

#include <QObject>
#include <QTimer>
#include <QEventLoop>
#include "ConvivaPlatformIntegration.h"
#include "logger_interface.h"

extern "C" {
#include "ccl.h"
}

/**
 * Ccl Library Data Structure
 */
typedef struct _CclLib CclLib;
struct _CclLib
{
    ccl_session_t          *session;
    ccl_notifier_t         *notifier;
    ccl_notifier_context_t *notifier_context;
};

/** * Player Data Structure */
typedef struct _PlayerData PlayerData;
struct _PlayerData
{
    CclLib         *ccl;
    bool           isSessionCreated;
};

class ConvivaLoggingProxy : public QObject{

    Q_OBJECT

public:
    static ConvivaLoggingProxy* GetInstance(QObject *parent = nullptr);

    /**
     * This method parses the configuration for the Conviva proxy and creates the
     * eventList. This list is used when logReceivedSlot()
     * is triggered to find out if the received event is relevant for Conviva and hence
     * needs further processing.
     */
    void processProxyConfiguration(QJsonObject &loggingConfigurationsObj);

    void create();

    void destroy();

    enum Event
        {
            _DEFAULT,
            AUDIOLANGUAGE_CHANGED,
            BITRATE_SWITCH,
            BUFFERING_END,
            BUFFERING_START,
            CREATE_CONVIVA_SESSION,
            ENDOFFILE,
            ERROR,
            PAUSE,
            PLAY,
            RESUME,
            STOP,
            SUBTITLELANGUAGE_CHANGED,
            TRICKMODE,
            UPDATE_CONVIVA_SESSION,
            ADBREAK_START,
            ADBREAK_END
        };

public slots:
    void parseAdditionalContentMetadataSlot(void);
    void parseVodAssetMetadataSlot(void);
    void parseHDMISmartcardIdAndNetworkInfoSlot(void);

    void parseExtendedNetworkInfoSlot(void);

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
    void setDepMode(const QString& depMode)
    {
        m_depMode = depMode;
    }

    /**
     * @brief This slot is triggered to update userProfileId and householdId info.
     */
    void notifyDeviceInfo(const QString &payload);

    /**
     * @brief This slot report crash events to conviva
     */
    void handleCrashEvent();

    /**
     * @brief This slot is triggered when crash event timer expires to stop the tracker
     */
    void onCrashEventTimerExpired();

private:
    // methods

     explicit ConvivaLoggingProxy(QObject *parent = nullptr);

    ~ConvivaLoggingProxy();

    void notifyConviva(const QString &event, const QString &msg);


    QString getFieldValue(QString logLine, QString fieldName);

    /**
     * Creates a session.
     */
    CclLib *createSession(ccl_content_info_t *info);

    /**
     * Destroys the session.
     */
    void destroySession(void);

    /**
     * Attaches a session to the player.
     * Used for both the main video session and the ad session.
     */
    bool attachSession(ccl_session_t *session);

    void sendCustomEvent(QString name, QString value);

    ccl_content_info_t *createContentInfo(const char *type, const char* streamUrl);
    void createConvivaSession(QString msg);
    void updateConvivaSession(QString msg);
    void parseLiveContentMetadata(QString msg);
    void parseAdditionalContentMetadata(QString contentInstanceId,
                                                     QString contentInstanceType);
    void parseVodAssetMetadata(QString contentInstanceId,
                                                     QString contentInstanceType);
    void fetchClientToken(void);
    void parseHDMISmartcardIdAndNetworkInfo(void);
    void parseExtendedNetworkInfo(QString networkName);
    void updateContentInfo(QMap<QString, QString> contentInfoMap);

    void destroyContentInfo(ccl_content_info_t *info);

    /**
     * Creates Conviva content info for an ad from message metadata.
     */
    ccl_content_info_t *createAdContentInfo(const QString &msg);

    /**
     * Creates or updates the Conviva ad session for an ad break.
     */
    void createAdConvivaSession(QString msg);

    /**
     * Destroys the ad session.
     * @param endAdBreak If true, signals end of the entire ad break.
     */
    void destroyAdSession(bool endAdBreak);

    /**
     * Sends the DRM-related error message.
     */
    void setSessionError(QString errorStr, int isFatal);

    /**
     * Sends the player-related error message.
     */
    void setError(QString errorStr, int isFatal);

    /**
     * Sends the duration of the current stream in seconds.
     */
    void setNotifierDuration(uint64_t duration);

    /**
     * Sends the bitrate of the current stream in kbps.
     */
    void setNotifierBitrate(uint64_t bitrate);

    void setNotifierPlayState(ccl_player_state_t state);

    void setNotifierSeek(ccl_seek_action_t action, int seekToPosition);

    /**
     * Invoked when the ccl monitoring is started.
     */
     static void startMonitoring(void *data, ccl_notifier_t *notifier,
                                            ccl_notifier_context_t *context);

    /**
     * Invoked when the ccl monitoring is stopped.
     */
    static void stopMonitoring(void *data);

    /**
     * Returns the current position of the playback in milliseconds.
     */
    static int getPlayheadTime(void *data);

    /**
     * Returns the length of the data in millisecond present in the buffer.
     */
    static int getBufferLength(void *data);

    /**
     * Returns the framerate of the current stream.
     */
    static double getRenderedFramerate(void *data);

    /**
     * Returns the buffer length threshold (in milliseconds) at which the
     * player will transition from playing to buffering.
     */
    static int getMinBufferLength(void *data);

    /**
     * Returns an identifier of the player;
     */
    static const char *getPlayerType(void *data);

    /**
     * Returns a version of the player.
     */
    static const char *getPlayerVersion(void *data);

    // data

    ConvivaPlatform *m_platformInstance;
    CiscoIbLoggerInterface *m_convivaDBusInterface;
    PlayerData m_playerData;
    PlayerData m_adBreakPlayerData;  // Separate player data for ad session
    Event m_event;
    bool m_isAdbreakStartEventCreated;

    QMap<QString, Event> m_QStringToEnum;
    QMap<QString, QString> m_contentInstanceTypeMap;
    QNetworkAccessManager *m_networkManager;
    LoggingServiceEnums::eLOGGING_Service_State m_networkStatus;

    QString m_contentID;
    QString m_deviceId;
    QString m_householdId;
    QString m_driverVersion;
    QString m_sessionId;
    QString m_cardId;
    QEventLoop loop;
    QString m_depMode;
    QStringList m_eventList;
    QString m_clientToken;
    QTimer *m_crashEventTimer;
#ifdef TEST_ENABLED
    int m_writeToFile;
#endif
#ifdef L1_TEST_BUILD
public:
    void testSetCardId(const QString& cardId) { m_cardId = cardId; }
    QTimer* testGetCrashEventTimer() { return m_crashEventTimer; }
#endif
};

#endif /* CONVIVA_LOGGINGPROXY_H_ */
