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
*  Task/Module Name    :  Logging Service
*  File Name           :  LoggingService.h
*  Author              :  Rajath Pai, Ruchi Gupta
*  Originated          :
*
*  Description         :  This class is responsible for receiving logs from
*                         logging_client and forwarding them to the proxies
*                         with the required device-specific data.
*
******************************************************************************/

#ifndef LOGGING_SERVICE_H
#define LOGGING_SERVICE_H

#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QObject>
#include <QTimer>

// DBus interfaces
#include "afm_interface.h"
#include "logger_interface.h"

// DBus adaptors
#include "loggingservice_adaptor.h"

#include "LoggingServiceDefines.h"

#ifdef MERGE_CMAF_SERVICES
#include "UIService.h"
#else
#include "Service.h"
#endif

class LoggingService :
#ifdef MERGE_CMAF_SERVICES
                       public cmaf::UIService
#else
                       public cmaf::Service
#endif
{
    Q_OBJECT

public:

    LoggingService();
    virtual ~LoggingService();

    virtual void onStart();
    virtual void onStop();
    virtual void receive(const QString& type,
                         const QString& senderName,
                         const QString& string1,
                         const QString& string2);
    virtual void receive(const QString& type,
                         const QString& senderName,
                         const QByteArray& binaryPayload);

    CiscoIbLoggerInterface* getLoggingInterface() {
        return m_ibloggerInterface;
    }

    QNetworkAccessManager* getNetworkManagerInstance() {
        return m_networkManager;
    }

    QList<QSslError> getIgnoredSSLErrorList() {
        return m_ignoreSslErrors;
    }

    CiscoAFMLoggingServiceInterface* getAFMInterface();

    void sendCrashPayloadToQml(const QString &payload);

    void sendCrashEvent();

public:
    LoggingServiceEnums::eLOGGING_Event_Type m_loggingEventType;

    enum Feature {IVPA = 1, CONVIVA, DAI, WYNK, SENSARA, CLARISSA};

signals:
    /**
     * @brief networkStatusChanged, this signal will be emitted when "STB_CONNECT"/"STB_DISCONNECT"
     * event is received in notifyLoggingEventSlot().
     * This signal conveys the connection status change information.
     */
    void networkStatusChanged(const QString& newNetworkState);

    /**
     * @brief deploymentModeChanged, this signal will be emitted when "STB_DEV_MODE"
     * event is received in notifyLoggingEventSlot().
     * This signal conveys the new deployment mode.
     */
    void deploymentModeChanged(const QString& newDeploymentMode);

    /**
     * @brief deviceInfoJsonConstructed, this signal will be emitted when device information is fully prepared.
     * This signal conveys the device information.
     */
    void deviceInfoJsonConstructed(const QByteArray& deviceInfoJson);

    /**
     * @brief logReceived, this signal will be emitted for all events except "STB_DEV_MODE" received in notifyLoggingEventSlot().
     * This signal forwards the log received from logging_client to the proxies.
     */
    void logReceived(const QString &category,
                                const QString &event,
                                const qint32 &level,
                                const QString &msg);

    /**
     * @brief logEvent, this signal is emitted on when trying to process any crash logs. The intended destination is
     * QML where the payload sent is forwarded to ELK through a CTAP query.
     */
    void logEvent(const QString &payload);

    /**
     * @brief crashEvent, this signal is emitted when STB process crash is detected
     */
    void crashEvent();

public slots:

    void notifyLoggingEventSlot(const QString &category,
                                const QString &event,
                                const qint32 &level,
                                const QString &msg);
    void notifyAFMLoggingEventSlot(const QString &category,
                                   const QString &event,
                                   const qint32 &level,
                                   const QString &msg);
    void saveDevicesResponseSlot(void);
    void saveDeviceStatusResponseSlot(void);
    void saveDepModeResponseSlot(void);

    /**
     * @brief notifySwitchIn, this method is called from QML when channel change is initiated.
     */
    void notifySwitchIn(const QString& eventPayload);

    /**
     * @brief notifySensaraTpTokenChanged, this method is called from QML when Sensara TP token changes.
     * This is normally called when the Sensara TP token object is retrieved from ctap/init/ response.
     */
    void notifySensaraTpTokenChanged(QString tokenInfo);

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
     * This is normally called when the Wynk TP token object is retrieved from ctap/init/ response.
     */
    void notifyWynkTpTokenChanged(QString tokenInfo);

    /**
     * @brief eventLogged, this method is called from QML when crash log is successfully uploaded
     * to ELK/CTAP.
     */
    void eventLogged(const QString &payload);

    /**
     * @brief This slot is triggered to update userProfileId and householdId info.
     */
    void notifyDeviceInfo(const QString &payload);

    /**
     * @brief This slot is triggered to fetch diagnostic information related to logging service
     */
    QString diagnostics();

private:   // methods

    /**
     * @brief setSslConfiguration, This method reads and sets the SSL
     * certificate.hence allowing HTTPS calls when needed.
     */
    void setSslConfiguration();

    /**
     * @brief ignoreSslErrors, this method ignores non-critical SSL errors.
     */
    QList<QSslError> ignoreSslErrors(const QList<QSslCertificate>& certList);

    void createLoggingProxies(void);
    void destroyLoggingProxies(void);
    QString getPortNumber(void);
    QString getManufacturer(QString deviceModel);
    QString getDeviceType(QString manufacturer);
    void prepareDeviceModel(QJsonObject managedDeviceInfo);

private:   // data
    CiscoIbLoggerInterface *m_ibloggerInterface;
    CiscoAFMLoggingServiceInterface *m_AFMInterface;

    LoggingServiceAdaptor *m_loggingServiceAdaptor;

    QNetworkAccessManager *m_networkManager;
    QList<QSslError> m_ignoreSslErrors;

    QString m_deviceId;
    QString m_deviceModelName;
    QString m_MRSReleaseNumber;
    qint16 m_devStatusRetryCount;
    bool m_isDevStatusRetryRequired;
    QStringList m_featuresNeeded;
    QString m_householdId;
#ifdef TEST_ENABLED
    int m_writeToFile;
#endif
};
#endif // LOGGING_SERVICE_H
