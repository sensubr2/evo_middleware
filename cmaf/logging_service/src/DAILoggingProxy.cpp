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
*  File Name           :  DAILoggingProxy.cpp
*  Author              :  Surya Bhagavan Surampudi
*  Originated          :  10/06/2020
*
*  Description         :  This is responsible for DAI logs.
*                      :
******************************************************************************/

#include "DAILoggingProxy.h"
#include "AWSLoggingClient.h"
#include "LoggingService.h"

#include <QThread>
#include <QDebug>
#include <QDateTime>
#include <QJsonObject>
#include <QJsonDocument>

DAILoggingProxy* DAILoggingProxy::GetInstance(QObject *parent)
{
   static DAILoggingProxy* m_pInstance;

   if(!m_pInstance)
       m_pInstance= new DAILoggingProxy(parent);

   return m_pInstance;
}

DAILoggingProxy::DAILoggingProxy(QObject *parent) :
                                                        QObject(parent),
                                                        m_networkStatus(LoggingServiceEnums::STATE_IDLE)
{
    qDebug() << Q_FUNC_INFO;

    m_ibloggerInterface = new CiscoIbLoggerInterface(
       LOGGER_DBUS_NAME, LOGGER_DBUS_PATH, QDBusConnection::sessionBus(), this);

    connect(m_ibloggerInterface,
        SIGNAL(NotifyDAILoggingEvent(const QString &, const QString &,
                                     const qint32 &, const QString &)),
        this,
        SLOT(notifyDAILoggingEventSlot(const QString &, const QString &,
                                       const qint32 &,const QString &)));

    m_thread = new QThread(this);

    m_awsLoggingClient = new AWSLoggingClient();

    m_awsLoggingClient->moveToThread(m_thread);

    connect(this,
            SIGNAL(daiLogProcessed(const QString &)),
            m_awsLoggingClient,
            SLOT(awsLoggingClientEvent(const QString &)));

    connect(m_thread,
            SIGNAL(started()),
            m_awsLoggingClient,
            SLOT(AwsInit()));

    connect(m_thread,
            SIGNAL(finished()),
            m_awsLoggingClient,
            SLOT(deleteLater()));

    // Connect to signals on parent object.
    LoggingService* serviceObj = qobject_cast<LoggingService*>(this->parent());

    connect(serviceObj, SIGNAL(deviceInfoJsonConstructed(const QByteArray&)),
            this, SLOT(processDeviceInfoJson(const QByteArray&)));

    connect(serviceObj, SIGNAL(networkStatusChanged(const QString&)),
            this, SLOT(onConnectionStatusChanged (const QString&)));

    // Re-use QNetworkAccessManager instance from LoggingService.
    m_networkManager = serviceObj->getNetworkManagerInstance();

    m_Timer = new QTimer(this);
    m_Timer->setSingleShot(true);

    connect(m_Timer,
            SIGNAL(timeout()),
            this,
            SLOT(startThread()));
}

void DAILoggingProxy::create() {

    QNetworkReply *providerReply = m_networkManager->get(QNetworkRequest(
                                              QUrl(AWS_CLIENT_S3_BUCKET_URL)));

    connect(providerReply, SIGNAL(finished()), this,
                                            SLOT(awsFetchConfigurations()));


    m_Timer->start(AWS_LOGGING_CLIENT_THREAD_DELAY);
}

void DAILoggingProxy::destroy(void)
{
    qDebug() << "DAILoggingProxy::destroy()";

    if (m_Timer != NULL)
    {
        delete m_Timer;
    }

    if (m_awsLoggingClient != NULL)
    {
        delete m_awsLoggingClient;
    }

    if (m_thread != NULL)
    {
        m_thread->quit();
        m_thread->wait();
    }

}

DAILoggingProxy::~DAILoggingProxy()
{
    qDebug() << "DAILoggingProxy::~DAILoggingProxy";

    if (m_networkManager)
    {
        m_networkManager = NULL;
    }
}

void DAILoggingProxy::startThread(void)
{
    qDebug() << "DAILoggingProxy::startThread()";

    m_thread->start();
}

void DAILoggingProxy::notifyDAILoggingEventSlot(const QString &category,
                                             const QString &event,
                                             const qint32 &level,
                                             const QString &msg)
{

    qDebug() << "notifyDAILoggingEventSlot() " << event << " " << category
             << " " << " " << level << " " << msg;

    if (category != "DAI_REPORTING") {
        qDebug() << "Reported Category is not DAI_REPORTING";
        qDebug() << "Category = " << category ;
        return;
    }

    if (m_deviceId.isEmpty()) {
        qDebug() << "m_deviceId is NULL!";
        return;
    }

    QJsonObject daiJsonObject;

    daiJsonObject.insert("Category", category);
    qDebug() << "Category = " << category;

    daiJsonObject.insert("Event", event);
    qDebug() << "Event = " << event;

    QDateTime dateTime = QDateTime::currentDateTimeUtc();

    daiJsonObject.insert("DateTime", dateTime.toString(ISO_8601_DATE_TIME_STRING_FORMAT));
    qDebug() << "DateTime = " << dateTime;

    QString severity = (level == 1) ? "INFO" : "WARN";
    daiJsonObject.insert("Severity", severity);
    qDebug() << "Severity = " << severity;

    daiJsonObject.insert("DeviceId", m_deviceId);
    qDebug() << "DeviceId = " << m_deviceId;

    QStringList hashFieldList = msg.split("#", QString::SkipEmptyParts);

    for (int i = hashFieldList.size() - 1; i >= 0; i--)
    {
        QStringList keyValuePair = hashFieldList[i].split('=');
        daiJsonObject.insert(keyValuePair[0], keyValuePair[1]);
        qDebug() << keyValuePair[0] << " = " << keyValuePair[1] ;
    }

    qDebug() << "daiJsonObject " << daiJsonObject;

    QJsonDocument jsonDocument(daiJsonObject);
    QString daiLogJsonString(jsonDocument.toJson(QJsonDocument::Compact));

    qDebug() << "daiLogJsonString " << daiLogJsonString;

    emit daiLogProcessed(daiLogJsonString);
}

void DAILoggingProxy::awsFetchConfigurations() {
    qDebug() << "DAILoggingProxy::awsFetchConfigurations ENTRY";

    QNetworkReply *reply = (QNetworkReply *)sender();

    QByteArray bts = reply->readAll();

    switch (reply->error()) {
        case QNetworkReply::NoError: {

            qDebug() << "DAILoggingProxy::QNetworkReply::NoError";
            QJsonParseError err;
            QJsonDocument document = QJsonDocument::fromJson(bts, &err);

            if (err.error != QJsonParseError::NoError) {
                qWarning() << "Unable to parse json " << err.errorString();
                return ;
            }

            QJsonObject mainObj = document.object();
            QJsonObject stackOutputsObj = mainObj[STACK_OUTPUTS].toObject();

            QString deliveryStreamName = stackOutputsObj[DELIVERY_STREAM].toString();
            m_awsLoggingClient->setDeliveryStreamName(deliveryStreamName);

            QString identityPoolId = stackOutputsObj[IDENTITY_POOL_ID].toString();
            m_awsLoggingClient->setIdentityPoolId(identityPoolId);

            QString region = mainObj[REGION].toString();
            m_awsLoggingClient->setRegion(region);

            qDebug() << "DAILoggingProxy::awsFetchConfigurations() "
                     << "deliveryStreamName : " << deliveryStreamName;
            qDebug() << "DAILoggingProxy::awsFetchConfigurations() "
                     << "identityPoolId : " << identityPoolId;
            qDebug() << "DAILoggingProxy::awsFetchConfigurations() "
                     << "region : " << region;
        }
            break;

        case QNetworkReply::TimeoutError :
        case QNetworkReply::HostNotFoundError :
             qCritical() << "DAILoggingProxy::NETWORK REPLY ERROR" << reply->error();
             break;

        default:
             break;

    }
    qDebug() << "DAILoggingProxy::awsFetchConfigurations EXIT";
}

void DAILoggingProxy::onConnectionStatusChanged(const QString& nwStatusChangedEvent)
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

    // Update network state is AWS logging client.
    m_awsLoggingClient->setNetworkStatus(m_networkStatus);
}

void DAILoggingProxy::processDeviceInfoJson(const QByteArray& deviceInfoJson) {
    qDebug() << Q_FUNC_INFO << "deviceInfo obj received!";

    QJsonObject deviceInfoObj;
    QJsonValue deviceId;
    QJsonParseError err;
    QJsonDocument deviceInfoDoc = QJsonDocument::fromJson(deviceInfoJson, &err);

    if (err.error != QJsonParseError::NoError)
    {
        qWarning() << Q_FUNC_INFO << "Unable to parse json " << err.errorString();
        goto errorHandler;
    }

    deviceInfoObj = deviceInfoDoc.object();

    // Parse and store deviceId.
    deviceId = deviceInfoObj["deviceId"];
    if (!deviceId.isNull() && deviceId.isString()) {
        m_deviceId = deviceId.toString();
       qDebug() << Q_FUNC_INFO << "DeviceId parsed! " << m_deviceId;
       // deviceId should not be uploaded as part of this object to UPM.
        deviceInfoObj.remove("deviceId");
    }

    errorHandler:
    disconnect(parent(), SIGNAL(deviceInfoJsonConstructed(const QByteArray&)),
            this, SLOT(processDeviceInfoJson(const QByteArray&)));
}


