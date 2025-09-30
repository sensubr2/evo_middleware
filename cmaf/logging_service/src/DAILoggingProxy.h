/*****************************************************************************
*  Copyright (c) 2020  : SYNAMEDIA
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Limited without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Task/Module Name    :  Logging Service
*  File Name           :  DAILoggingProxy.h
*  Author              :  Surya Bhagavan Surampudi
*  Originated          :  10/06/2020
*
*  Description         :  This is responsible for DAI logs.
*                      :
******************************************************************************/

#ifndef DAI_LOGGINGPROXY_H__
#define DAI_LOGGINGPROXY_H__

#include <QObject>
#include <QThread>
#include <QNetworkReply>

#include "AWSLoggingClient.h"
#include "LoggingServiceDefines.h"
#include "logger_interface.h"

class DAILoggingProxy : public QObject
{
    Q_OBJECT

public:

    static DAILoggingProxy* GetInstance(QObject *parent);

    void create();

    void destroy();

public slots:
    void startThread(void);

    void notifyDAILoggingEventSlot(const QString &category, const QString &event,
                                    const qint32 &level, const QString &msg);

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

    void awsFetchConfigurations();

signals:
    void daiLogProcessed(const QString &daiLogJsonString);

private:
    // methods

    explicit DAILoggingProxy(QObject *parent = nullptr);

    ~DAILoggingProxy();

    // data

    CiscoIbLoggerInterface *m_ibloggerInterface;
    QThread *m_thread;
    AWSLoggingClient *m_awsLoggingClient;
    QTimer *m_Timer;
    QNetworkAccessManager *m_networkManager;
    QString m_deviceId;
    LoggingServiceEnums::eLOGGING_Service_State m_networkStatus;
};

#endif /* DAI_LOGGINGPROXY_H__ */
