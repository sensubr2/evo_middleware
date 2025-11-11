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
*  File Name           :  LoggingService.cpp
*  Author              :  Rajath Pai, Ruchi Gupta
*  Originated          :
*
*  Description         :  This class is responsible for receiving logs from
*                         logging_client and forwarding them to the proxies
*                         with the required device-specific data.
*
******************************************************************************/

#include <QHostAddress>
#include <QNetworkInterface>
#include <QSysInfo>

#include "LoggingService.h"
#include "ServiceClient.h"

#include "IVPALoggingProxy.h"

#ifdef ENABLE_DAI_LOGGING
#include "DAILoggingProxy.h"
#endif /*ENABLE_DAI_LOGGING*/

#ifdef ENABLE_CONVIVA
#include "ConvivaLoggingProxy.h"
#endif /*ENABLE_CONVIVA*/

#include "SensaraLoggingProxy.h"

#include "WynkLoggingProxy.h"

#ifdef ENABLE_CLARISSA
#include "ClarissaLoggingProxy.h"
#endif

static QEventLoop loop;

using namespace cmaf;

LoggingService::LoggingService()
#ifdef MERGE_CMAF_SERVICES
                     : cmaf::UIService()
#else
                     : cmaf::Service()
#endif
{
    qDebug() << Q_FUNC_INFO;
    m_ibloggerInterface = NULL;
    m_AFMInterface = NULL;

    m_networkManager = new QNetworkAccessManager(this);
    // set SSL config for manager instance.
    setSslConfiguration();

    // instantiate relevant logging proxy objects.
    createLoggingProxies();
#ifdef TEST_ENABLED
    m_writeToFile = 0;

    QString writeToFile = getenv("LOGGER_ENABLE_WRITE_TO_TMPFS");
    if (!writeToFile.isEmpty() && (writeToFile.toInt() == 1)) {
        m_writeToFile = 1;
    }
#endif
}

LoggingService::~LoggingService()
{
    qDebug() << "LoggingService::~LoggingService: terminating ";

    if (m_networkManager)
    {
        delete m_networkManager;
        m_networkManager = NULL;
    }

    // destroy the created proxies.
    destroyLoggingProxies();
}

void LoggingService::onStart()
{
    qDebug() << "LoggingService::onStart";

    // Create the interface to connect the signals.
    m_ibloggerInterface = new CiscoIbLoggerInterface(
       LOGGER_DBUS_NAME, LOGGER_DBUS_PATH, QDBusConnection::sessionBus(), this);

    connect(m_ibloggerInterface,
            SIGNAL(NotifyLoggingEvent(const QString &, const QString &,
                        const qint32 &, const QString &)),
            this,
            SLOT(notifyLoggingEventSlot(const QString &, const QString &,
                        const qint32 &,const QString &)));

    qDebug() << Q_FUNC_INFO << "connecting the notifyAFMLoggingEvent signal. Status: "
             << connect(getAFMInterface(),
                        SIGNAL(notifyAFMLoggingEvent(const QString &, const QString &,
                            const qint32 &, const QString &)),
                        this,
                        SLOT(notifyAFMLoggingEventSlot(const QString &, const QString &,
                            const qint32 &, const QString &)));

    // Create the adaptor to receive method calls.
    qDebug() << Q_FUNC_INFO << "Creating adaptor to fulfil method calls from client.";

    m_loggingServiceAdaptor = new LoggingServiceAdaptor(this);

    QString dbusServiceName = QString(LOGGER_ADAPTOR_DBUS_NAME);
    QString dbusObjectPath  = QString(LOGGER_ADAPTOR_DBUS_PATH);
    QDBusConnection dbus = QDBusConnection::sessionBus();  // Use session bus.

    /* Register the object(this) at dbusObjectPath */
    if (true == dbus.registerObject(dbusObjectPath, this))
    {
        qCritical() << Q_FUNC_INFO << " DBus object registration at "
                    << dbusObjectPath << " succeeded.";

         /* Register the service name on the D-Bus server */
        if (false == dbus.registerService(dbusServiceName))
        {
            QDBusConnection::sessionBus().unregisterObject(dbusObjectPath);
            qCritical() << Q_FUNC_INFO << " DBus service registration at "
                        << dbusServiceName << " failed.";
        }
        else
        {
            qCritical() << Q_FUNC_INFO << " DBus service registration at "
                        << dbusServiceName << " succeeded.";
        }
    }
    else
    {
        qCritical() << Q_FUNC_INFO << " DBus object registration at "
                    << dbusObjectPath << " failed.";
    }

    if (NULL != m_networkManager)
    {
        // get IP Address (interface eth)
        QString ipAddressSTB = "localhost";
        qDebug() << "LoggingService::ipAddressSTB" << ipAddressSTB;

        // Get port number
        QString portNumber = getPortNumber();
        qDebug() << "LoggingService::portNumber" << portNumber;

        QString deviceUrl = "http://" + ipAddressSTB + ":" + portNumber + "/devices";
        qDebug() << "LoggingService::deviceUrl" << deviceUrl;
        // Sending GET request to get device id
        QNetworkReply *reply1 = m_networkManager->get(QNetworkRequest(QUrl(deviceUrl)));
        connect(reply1, SIGNAL(finished()), this,
                                   SLOT(saveDevicesResponseSlot()));

        // Sending GET request to get device id
        QString depModeUrl = "http://" + ipAddressSTB + ":" + portNumber + DEVICES_SETTINGS_ME_DEPLOYMENTMODE;
        QNetworkReply *reply2 = m_networkManager->get(QNetworkRequest(QUrl(depModeUrl)));
        connect(reply2, SIGNAL(finished()), this,
                                   SLOT(saveDepModeResponseSlot()));
    }

#ifndef MERGE_CMAF_SERVICES
    // Tell everyone that we've started
    QString jsonData = "{\"what\":   \"onStarted\",\"status\": \"success\",\"clientContext\": \"ctx\",   \"payload\": {\"canonicalId\" : \""
           +   getServiceInfo().getCanonicalId() + "\"}}";

    getServiceClient()->broadcast(QString("typeBroadcast"), QString(),jsonData);
#endif
    m_ibloggerInterface->isServiceStarted(true);
    m_AFMInterface->isLoggingServiceStarted(true);

    qDebug() << "LoggingService  OnStartEvent Done";
}

void LoggingService::onStop()
{
    qDebug() << "LoggingService::onStop";

#ifndef MERGE_CMAF_SERVICES
    // Tell everyone that we've stopped
    QString jsonData = "{\"what\":   \"onStopped\",\"status\": \"success\",\"clientContext\": \"ctx\",  \"payload\": {\"canonicalId\" : \""
                     +   getServiceInfo().getCanonicalId() + "\"}}";

    getServiceClient()->broadcast(QString("typeBroadcast"), QString(),jsonData);
#endif

    m_ibloggerInterface->stop();
    m_AFMInterface->isLoggingServiceStarted(false);

    if(m_ibloggerInterface)
    {
        delete m_ibloggerInterface;
        m_ibloggerInterface = NULL;
    }

    qDebug() << "Loggingservice QDbus signal disconnection notifyAFMLoggingEvent status: "
             << QObject::disconnect(getAFMInterface(),
                SIGNAL(notifyAFMLoggingEvent()),
                this, SLOT(notifyAFMLoggingEventSlot()));

    if(m_AFMInterface)
    {
        delete m_AFMInterface;
        m_AFMInterface = NULL;
    }

    if (m_loggingServiceAdaptor)
    {
        delete m_loggingServiceAdaptor;
        m_loggingServiceAdaptor = NULL;
    }
}

CiscoAFMLoggingServiceInterface* LoggingService::getAFMInterface()
{
    /* CiscoAFMLoggingserviceInterface is implemented in QDbus interface
     *  Refer generated file afm_interface.cpp and afm_interface.h
     **/
    if (!m_AFMInterface)
    {
        m_AFMInterface = new CiscoAFMLoggingServiceInterface(AFM_LOGGER_DBUS_PATH,
                                                            AFM_LOGGER_DBUS_NAME,
                                                            QDBusConnection::sessionBus(), 0);
    }
    qDebug() << Q_FUNC_INFO << " CiscoAFMLoggingServiceInterface:" << m_AFMInterface;
    return m_AFMInterface;
}

void LoggingService::setSslConfiguration() {

    qDebug() << Q_FUNC_INFO;

    QList<QSslCertificate> certList;
    QSslConfiguration config = QSslConfiguration::defaultConfiguration();

    certList = QSslCertificate::fromPath(
                    LoggingServiceEnums::SSL_CERTIFICATE_PATH, QSsl::Pem);
    if (config.caCertificates() != certList)
    {
        config.setCaCertificates(certList);
        QSslConfiguration::setDefaultConfiguration(config);
        m_ignoreSslErrors = ignoreSslErrors(certList);
    }
}

QList<QSslError> LoggingService::ignoreSslErrors(
                                 const QList<QSslCertificate>& certList) {

    qDebug() << Q_FUNC_INFO;

    QList<QSslError> ignoreErrors;

    foreach (QSslCertificate certificate, certList)
    {
        if (certificate.isSelfSigned())
        {
            ignoreErrors.append(QSslError(QSslError::HostNameMismatch, certificate));
        }
    }

    return ignoreErrors;
}

void LoggingService::createLoggingProxies() {

    qDebug() << Q_FUNC_INFO;

    QFile configFile(LOGGING_CONFIGURATION_FILE_PATH);

    if (!configFile.open(QIODevice::ReadOnly)) {
        qCritical() << LOGGING_CONFIGURATION_FILE_PATH << "file open failed!";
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
    QJsonValue configVal = mainObj.value("loggingConfigurations");
    if (configVal.type() != QJsonValue::Object) {
        qCritical() << Q_FUNC_INFO << "logging configurations have wrong schema!";
        return;
    }

    QJsonObject loggingConfigurationsObj = configVal.toObject();
    m_featuresNeeded = loggingConfigurationsObj.keys();
    qDebug() << Q_FUNC_INFO << "Features used:" << m_featuresNeeded;

    // Create a map using the feature key string and the enum value to simplify the factory code.
    QMap<QString, Feature> featureStringToEnumMap;
    featureStringToEnumMap.insert("IVP-A", Feature::IVPA);
    featureStringToEnumMap.insert("Conviva", Feature::CONVIVA);
    featureStringToEnumMap.insert("DAI", Feature::DAI);
    featureStringToEnumMap.insert("Sensara", Feature::SENSARA);
    featureStringToEnumMap.insert("Wynk", Feature::WYNK);
    featureStringToEnumMap.insert("Clarissa", Feature::CLARISSA);

    for (int i = 0; i < m_featuresNeeded.size(); i++) {
        qDebug() << "Feature needed:" << m_featuresNeeded[i];

        switch(featureStringToEnumMap[m_featuresNeeded[i]]) {
            // IVP-A
            case Feature::IVPA: {
                    // IVP-Analytics proxy is instantiated.
                    qDebug() << Q_FUNC_INFO << "Creating IVPALoggingProxy instance...";
                    IVPALoggingProxy::GetInstance(this)->processProxyConfiguration(loggingConfigurationsObj);
                    IVPALoggingProxy::GetInstance(this)->create();
                }
                break;

#ifdef ENABLE_CONVIVA
            // Conviva
            case Feature::CONVIVA: {
                    // Conviva proxy is instantiated.
                    QString disableConviva = getenv("DISABLE_CONVIVA");
                    if (!disableConviva.isEmpty() && (disableConviva.toInt() == 0)) {
                        qDebug() << Q_FUNC_INFO << "Creating Conviva instance...";
                        ConvivaLoggingProxy::GetInstance(this)->processProxyConfiguration(loggingConfigurationsObj);
                        ConvivaLoggingProxy::GetInstance(this)->create();
                    } else {
                        qDebug() << Q_FUNC_INFO << "Skipping Conviva instantiation...";
                    }
                }
                break;
#endif

#ifdef ENABLE_DAI_LOGGING
            // DAI
            case Feature::DAI: {
                    // DAI proxy is instantiated.
                    qDebug() << Q_FUNC_INFO << "Creating DAI instance...";
                    DAILoggingProxy::GetInstance(this)->create();
                }
                break;
#endif

            // Sensara
            case Feature::SENSARA: {
                    // Sensara proxy is instantiated.
                    qDebug() << Q_FUNC_INFO << "Creating Sensara instance...";
                    SensaraLoggingProxy::GetInstance(this)->processProxyConfiguration(loggingConfigurationsObj);
                    SensaraLoggingProxy::GetInstance(this)->create();
                }
                break;

            // Wynk
            case Feature::WYNK: {
                    // Wynk proxy is instantiated.
                    qDebug() << Q_FUNC_INFO << "Creating Wynk instance...";
                    WynkLoggingProxy::GetInstance(this)->processProxyConfiguration(loggingConfigurationsObj);
                    WynkLoggingProxy::GetInstance(this)->create();
                }
                break;
#ifdef ENABLE_CLARISSA
            // Clarissa
            case Feature::CLARISSA: {
                    // Clarissa proxy is instantiated.
                    qDebug() << Q_FUNC_INFO << "Creating Clarissa instance...";
                    ClarissaLoggingProxy::GetInstance(this)->processProxyConfiguration(loggingConfigurationsObj);
                    ClarissaLoggingProxy::GetInstance(this)->create();
                }
                break;
#endif
            default:
                qDebug() << Q_FUNC_INFO << "Invalid feature name!";
                break;
        }// end of switch

    } // end of for

}

void LoggingService::destroyLoggingProxies(void) {
    qDebug() << Q_FUNC_INFO;

    // Create a map using the feature key string and the enum value to simplify the factory code.
    QMap<QString, Feature> featureStringToEnumMap;
    featureStringToEnumMap.insert("IVP-A", Feature::IVPA);
    featureStringToEnumMap.insert("Conviva", Feature::CONVIVA);
    featureStringToEnumMap.insert("DAI", Feature::DAI);
    featureStringToEnumMap.insert("Sensara", Feature::SENSARA);
    featureStringToEnumMap.insert("Wynk", Feature::WYNK);

    for (int i = 0; i < m_featuresNeeded.size(); i++) {
        qDebug() << "Feature being destroyed:" << m_featuresNeeded[i];

        switch(featureStringToEnumMap[m_featuresNeeded[i]]) {
            // IVP-A
            case Feature::IVPA: {
                    // IVP-Analytics proxy is destroyed.
                    qDebug() << Q_FUNC_INFO << "Destroying IVPALoggingProxy instance...";
                    IVPALoggingProxy::GetInstance()->destroy();
                }
                break;

#ifdef ENABLE_CONVIVA
            // Conviva
            case Feature::CONVIVA: {
                    // Conviva proxy is destroyed.
                    QString disableConviva = getenv("DISABLE_CONVIVA");
                    if (!disableConviva.isEmpty() && (disableConviva.toInt() == 0)) {
                        qDebug() << Q_FUNC_INFO << "Destroying Conviva instance...";
                        ConvivaLoggingProxy::GetInstance()->destroy();
                    }
                }
                break;
#endif

#ifdef ENABLE_DAI_LOGGING
            // DAI
            case Feature::DAI: {
                    // DAI proxy is destroyed.
                    qDebug() << Q_FUNC_INFO << "Destroying DAI instance...";
                    DAILoggingProxy::GetInstance(this)->destroy();
                }
                break;
#endif

            // Sensara
            case Feature::SENSARA: {
                    // Sensara proxy is destroyed.
                    qDebug() << Q_FUNC_INFO << "Destroying Sensara instance...";
                    SensaraLoggingProxy::GetInstance(this)->destroy();
                }
                break;

            // Wynk
            case Feature::WYNK: {
                    // Wynk proxy is destroyed.
                    qDebug() << Q_FUNC_INFO << "Destroying Wynk instance...";
                    WynkLoggingProxy::GetInstance(this)->destroy();
                }
                break;
#ifdef ENABLE_CLARISSA
            // Clarissa
            case Feature::CLARISSA: {
                    // Clarissa proxy is destroyed.
                    qDebug() << Q_FUNC_INFO << "Destroying Clarissa instance...";
                    ClarissaLoggingProxy::GetInstance(this)->destroy();
                }
                break;
#endif
            default:
                qDebug() << Q_FUNC_INFO << "Invalid feature name!";
                break;
        }

    }
}

void LoggingService::receive(const QString& type,
                                    const QString& senderName,
                                    const QString& string1,
                                    const QString& string2)
{
    qDebug() << "LoggingService::receive" << type << senderName <<
                                            string1 << string2;
    Q_UNUSED(type);
    Q_UNUSED(senderName);
    Q_UNUSED(string1);
    Q_UNUSED(string2);
}

void LoggingService::receive(const QString& type,
                                    const QString& senderName,
                                    const QByteArray& binaryPayload)
{
    Q_UNUSED(type);
    Q_UNUSED(senderName);
    Q_UNUSED(binaryPayload);
}

void LoggingService::notifyLoggingEventSlot(const QString &category,
                                             const QString &event,
                                             const qint32 &level,
                                             const QString &msg)
{
    qDebug() << Q_FUNC_INFO << event << category << level << msg;
    if (!m_deviceId.isEmpty())
    {
        /* Notifying network state to proxies based on NWM connection change
           status events recieved */
        if (event == "STB_DISCONNECT" || event == "STB_CONNECT")
        {
            emit networkStatusChanged(event);
        }

        /* STB_DEV_MODE is not an event for IVPA/Conviva.
         * It is used to update the log field "deviceMode",
         * when user selects deployment value in FTI screen.
         * It looks like: ["BOOT", "STB_DEV_MODE", INFO, msg]
         * where 'msg' can have the values: "dth"/"ipMDU"/"iptvUnicast".
         */
        if (event == "STB_DEV_MODE")
        {
            emit deploymentModeChanged(msg);
            return;
        }

        // Sending log received from logging_client to proxies.
        emit logReceived(category, event, level, msg);
    }
    else
    {
        qDebug() << "m_deviceId is NULL" << m_deviceId;
    }
}

void LoggingService::notifyAFMLoggingEventSlot(const QString &category,
                                               const QString &event,
                                               const qint32 &level,
                                               const QString &msg)
{
    qDebug() << Q_FUNC_INFO << event << category << level << msg;
    if (!m_deviceId.isEmpty())
    {
        // Sending log received from AFM to proxies.
        emit logReceived(category, event, level, msg);
    }
    else
    {
        qDebug() << "m_deviceId is NULL" << m_deviceId;
    }
}

void LoggingService::saveDevicesResponseSlot(void)
{
    // get the response
    QNetworkReply *reply = (QNetworkReply *)sender();
    QByteArray bts = reply->readAll();

    switch (reply->error()) {
        case QNetworkReply::NoError: {
            qDebug() << "QNetworkReply::NO ERROR" << endl;
#ifdef TEST_ENABLED
            if (m_writeToFile) {
                QString str(bts);
                qDebug() << "response str" << str;
                // save response to a file.
                QString newPath =
                      LoggingServiceEnums::GET_DEVICE_RESPONSE_STORAGE_PATH;
                qDebug() << "Storing response in path: " << newPath << endl;
                QFile file(newPath);
                if(file.open(QIODevice::WriteOnly | QIODevice::Text))
                {
                    QTextStream out(&file);
                    out << str;
                }
                else
                {
                    qCritical() << "Error writing file ";
                }
                file.flush();
                file.close();
            }
#endif
            QJsonParseError err;
            err.error = QJsonParseError::NoError;
            QJsonDocument document = QJsonDocument::fromJson(bts, &err);
            if (err.error != QJsonParseError::NoError)
            {
                qWarning() << "Unable to parse json " << err.errorString();
                return ;
            }
            QJsonObject object = document.object();
            QJsonValue value = object.value("devices");
            QJsonArray array = value.toArray();

            foreach (const QJsonValue& v, array)
            {
                QJsonObject device = v.toObject();
                QJsonValue jsonValue = device.value("id");
                if(!jsonValue.isNull())
                    m_deviceId = jsonValue.toString();
                m_deviceId = m_deviceId.left(10);

                if (device.contains("settings") && device.value("settings").isObject()) {
                    m_deviceModelName = device.value("settings").toObject().value("model").toString();
                }
                qDebug() << "deviceId::" <<m_deviceId << " deviceModelName::" << m_deviceModelName;

                break;
            }
        }
        break;

        default:
        case QNetworkReply::TimeoutError :
        case QNetworkReply::HostNotFoundError :
            qCritical() << "NETWORK REPLY ERROR" << endl;
            break;
    }

    if(!m_deviceId.isEmpty())
    {
        // Get port number
        QString portNumber = getPortNumber();
        qDebug() << "LoggingService::portNumber" << portNumber;

        // 'me' endpoint is added to VWS hence, deviceId is not needed for the
        // settings query.
        QString url = "http://localhost:" + portNumber
                                          + "/devices/me/deviceStatus";
        qDebug() << "LoggingService::url" << url;
        // Initializing Dev status retry required as false.
        m_isDevStatusRetryRequired = false;
        for (m_devStatusRetryCount = 0;
             m_devStatusRetryCount < DEVICE_STATUS_RETRY_MAX;
             m_devStatusRetryCount++)
        {
            // Sending GET request to get version
            QNetworkReply *reply = m_networkManager->get(QNetworkRequest(QUrl(url)));
            connect(reply, SIGNAL(finished()), this,
                                  SLOT(saveDeviceStatusResponseSlot()));
            if((reply!= NULL) && (reply->isRunning()))
            {
               qDebug() << "DeviceStatusResponse is not ready , sleeping";
               loop.exec();
            }
            if (m_isDevStatusRetryRequired == false)
            {
               break;
            }
            reply = NULL;
        }
    }
}

void LoggingService::saveDeviceStatusResponseSlot(void)
{
    // get the response
    QNetworkReply *reply = (QNetworkReply *)sender();
    QByteArray bts = reply->readAll();

    switch (reply->error()) {
        case QNetworkReply::NoError: {
            qDebug() << "QNetworkReply::NO ERROR" << endl<<bts;
            QString str(bts);
#ifdef TEST_ENABLED
            if (m_writeToFile == 1) {
                // save response to a file.
                QString newPath =
                    LoggingServiceEnums::GET_DEVICE_STATUS_RESPONSE_STORAGE_PATH;
                qDebug() << "Storing response in path: " << newPath << endl;
                QFile file(newPath);
                if(file.open(QIODevice::WriteOnly | QIODevice::Text))
                {
                    QTextStream out(&file);
                    out << str;
                }
                else
                {
                    qCritical() << "Error writing file ";
                }
                file.flush();
                file.close();
            }
#endif
            QJsonParseError err;
            err.error = QJsonParseError::NoError;
            QJsonDocument document =
                          QJsonDocument::fromJson(str.toUtf8(), &err);
            if (err.error != QJsonParseError::NoError)
            {
                qWarning() << "Unable to parse json " << err.errorString();
                goto EXIT;
            }
            QJsonObject managedDeviceInfo =
                   document.object().value("managedDeviceInfo").toObject();
            // Prepare and set the deviceModel info.
            prepareDeviceModel(managedDeviceInfo);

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
    loop.exit();
}

void LoggingService::saveDepModeResponseSlot(void)
{
    QNetworkReply *reply = (QNetworkReply *)sender();
    QStringList depMode;

    switch (reply->error()) {
        case QNetworkReply::NoError: {
            QString replyStr = QString(reply->readAll());
            qDebug() << Q_FUNC_INFO << "QNetworkReply::NO ERROR" << endl<<replyStr;
            QJsonParseError err;
            err.error = QJsonParseError::NoError;
            QJsonDocument document = QJsonDocument::fromJson(replyStr.toUtf8(), &err);
            if (err.error != QJsonParseError::NoError)
            {
                qWarning() << "Unable to parse json " << err.errorString();
                goto errorHandler ;
            }
            QJsonObject object = document.object();
            QJsonValue value = object.value("depMode");
            QJsonArray array = value.toArray();

            foreach (const QJsonValue& v, array)
            {
                qDebug() << Q_FUNC_INFO << v.toString();
                depMode << v.toString();
            }
        }
        break;

        default:
        case QNetworkReply::TimeoutError :
        case QNetworkReply::HostNotFoundError :
            qCritical() << Q_FUNC_INFO << "NETWORK REPLY ERROR" << endl;
            goto errorHandler;
            break;
    }

    if(!depMode.isEmpty())
    {
        qDebug() << Q_FUNC_INFO << "count:" << depMode.count();
        /* Note: Currently hybrid mode is not supported. In future
         * this implementation will be changed based on the deployment
         * mode Enum definition.*/

        emit deploymentModeChanged(depMode[0]);
    }

    //TODO Raise a separate event in case depMode is not available.
    errorHandler:
    disconnect(reply, SIGNAL(finished()), this, SLOT(saveDepModeResponseSlot()));
    reply->deleteLater(); // prevent memory leak
    reply = NULL;
}

void LoggingService::prepareDeviceModel(QJsonObject managedDeviceInfo)
{
    QVariantMap parsedJson = managedDeviceInfo.toVariantMap();
    QSysInfo sysInfo = QSysInfo();
    QString manufacturerId, hardwareId, modelId;
    QString osName, osVersion, deviceModel, manufacturer, deviceType, driverVersion;

    qDebug() << "Preparing device model...";

    if (parsedJson.contains("mrsReleaseNumber"))
    {
        m_MRSReleaseNumber = parsedJson["mrsReleaseNumber"].toString();
    } else {
        if (parsedJson.contains("swVersions"))
        {
            QList<QVariant> list = parsedJson["swVersions"].toList();
            foreach (const QVariant& value, list)
            {
                QVariantMap swVersionsMap = value.toMap();
                QString swComponent = swVersionsMap["swComponent"].toString();
                qDebug() << "swComponent" << swComponent;

                if(swComponent.contains("drivers"))
                {
                    driverVersion = swVersionsMap["swVersion"].toString();
                    qDebug() << "driver version:" << swVersionsMap["swVersion"].toString();
                }

                if(swComponent.contains("swStackVersion"))
                {
                    QStringList versionList =
                        swVersionsMap["swVersion"].toString()
                                     .split("#", QString::SkipEmptyParts);

                    // The software version can be of the form:
                    // @@ReceiverSw@ObjectVer@KernelHardenedReleaseVersion#SprintVersion#Tenant@Chipset@PRODUCT@Date
                    // In that case, log only the sprint version.
                    if (versionList.size() > 1)
                        m_MRSReleaseNumber = versionList[1];
                    // Else, log whatever is contained in "swVersion".
                    else if (versionList.size() == 1)
                        m_MRSReleaseNumber = versionList[0];
                    // If software version is empty, log a default string.
                    else
                        m_MRSReleaseNumber = "STB_VERSION_UNAVAILABLE";

                    qDebug() << "swComponent" << swComponent;
                    break;
                }
            }
        }
        else
        {
            qCritical() << "Parse ERROR for swVersions" << endl;
        }
    }
    qDebug() << "MRS Release Number: [" << m_MRSReleaseNumber << "]";

    // deviceModel has the format "<Manufacturer ID>-<Hardware ID>-<Model ID>".

    if (parsedJson.contains("manufactureId"))
    {
        manufacturerId = parsedJson["manufactureId"].toString().toUpper();
        if (manufacturerId.contains(DEVICE_INFO_PREFIX))
        {
            manufacturerId = manufacturerId.remove(0, 2);
        }
    } else {
        qDebug() << "manufactureId not available in deviceStatus response!";
    }

    if (parsedJson.contains("hardwareRevision"))
    {
        hardwareId = parsedJson["hardwareRevision"].toString().toUpper();
        if (hardwareId.contains(DEVICE_INFO_PREFIX))
        {
            hardwareId = hardwareId.remove(0, 2);
        }
    } else {
        qDebug() << "hardwareRevision not available in deviceStatus response!";
    }


    if (parsedJson.contains("modelId"))
    {
        modelId = parsedJson["modelId"].toString().toUpper();
        if (modelId.contains(DEVICE_INFO_PREFIX))
        {
            modelId = modelId.remove(0, 2);
        }
    } else {
        qDebug() << "modelId not available in deviceStatus response!";
    }

    /* Checking Device status Retry is less than DEVICE_STATUS_RETRY_MAX - 1 &
     * manufacturerId, hardwareId and modelId having empty or zero values, then
     * retrying Device status ref. query. Should proceed with the values,
     * in case Max retry reaches.*/
    if ((m_devStatusRetryCount < (DEVICE_STATUS_RETRY_MAX - 1)) &&
        ((manufacturerId.isEmpty() || manufacturerId == ZERO_VALUE_STRING) ||
         (hardwareId.isEmpty() || hardwareId == ZERO_VALUE_STRING) ||
         (modelId.isEmpty() || modelId == ZERO_VALUE_STRING)))
    {
        m_isDevStatusRetryRequired = true;
        return;
    }
    else
    {
        m_isDevStatusRetryRequired = false;
    }

    // construct deviceModel string.
    deviceModel = manufacturerId + "-" + hardwareId + "-" + modelId;

    // get manufacturer using the deviceModel string.
    manufacturer = getManufacturer(deviceModel);

    // get deviceType using the manufacturer string.
    deviceType = getDeviceType(manufacturer);

    // Retrieve OS name and version.
    osName = sysInfo.kernelType();
    osVersion = sysInfo.kernelVersion();

    qDebug() << "Manufacturer Id: [" << manufacturerId << "]"
             << "Hardware Id: [" << hardwareId << "]"
             << "Model Id: [" << modelId << "]"
             << "Device Model: [" << deviceModel << "]"
             << "Manufacturer: [" << manufacturer << "]"
             << "Device Type: [" << deviceType << "]"
             << "OS Name: [" << osName << "]"
             << "OS Version: [" << osVersion << "]"
             << "Driver Version: [" << driverVersion << "]";

    // create the payload for the devices/me/settings POST query.
    QJsonObject deviceModelJsonObj;

    // BE MINDFUL WHEN EDITING THE KEYS IN THIS OBJECT. THE SAME ARE USED TO ACCESS THE VALUES IN THE PROXY SLOTS.
    deviceModelJsonObj.insert("deviceId", m_deviceId);
    deviceModelJsonObj.insert("deviceModelName", m_deviceModelName);
    deviceModelJsonObj.insert("displayName", m_deviceId);
    deviceModelJsonObj.insert("manufacturer", manufacturer);
    deviceModelJsonObj.insert("deviceType", deviceType);
    deviceModelJsonObj.insert("model", deviceModel);
    deviceModelJsonObj.insert("operatingSystemName", osName);
    deviceModelJsonObj.insert("operatingSystemVersion", osVersion);
    deviceModelJsonObj.insert("applicationVersion", m_MRSReleaseNumber);
    deviceModelJsonObj.insert("driverVersion", driverVersion);
    deviceModelJsonObj.insert("lastChannel", "");

    qDebug() << Q_FUNC_INFO << "dispatching deviceModelJsonObj!";

    QJsonDocument deviceInfoDoc = QJsonDocument(deviceModelJsonObj);
    emit deviceInfoJsonConstructed(deviceInfoDoc.toJson(QJsonDocument::Compact));

#ifdef TEST_ENABLED
    if (m_writeToFile == 1) {
        QString jsonFilePath =
                    LoggingServiceEnums::POST_SETTINGS_PAYLOAD_STORAGE_PATH;

        QFile jsonFile(jsonFilePath);

        if (!jsonFile.open(QIODevice::WriteOnly))
        {
            qWarning("Couldn't open save file.");
        }
        else
        {
            qDebug() << "Path is " << jsonFile.fileName();
        }

        jsonFile.write(QJsonDocument(deviceModelJsonObj).toJson());

        jsonFile.close();
    }
#endif

}

QString LoggingService::getManufacturer(QString deviceModel)
{
    QMap<QString, QString> deviceModelMap;
    QString manufacturer;

    /* Create a map of "deviceModel":"Manufacturer"
     * deviceModel has the format "<Manufacturer ID>-<Hardware ID>-<Model ID>".
     */
    deviceModelMap.insert("9E-42-1E", "SAMSUNG DMT V2");
    deviceModelMap.insert("9E-6C-1E", "SAMSUNG DMT V1");
    deviceModelMap.insert("01-6C-EE", "PACE(ARRIS) DMT V1");
    deviceModelMap.insert("1-6C-EE", "PACE(ARRIS) DMT V1"); // Arris boxes can have manufacturerId as either "1" or "01"
    deviceModelMap.insert("9E-DB-30", "Samsung Centaur (Linux MRS)");
    deviceModelMap.insert("9E-DB-40", "Samsung Centaur (Linux MRS)");
    deviceModelMap.insert("9E-DB-34", "Samsung Centaur (Android MRS)");
    deviceModelMap.insert("4D-6C-31", "KAON 7356 SkyNZ");
    deviceModelMap.insert("95-EE-60", "PRIME ULTRA BOX V2");
    deviceModelMap.insert("4D-ED-50", "KAON HD ZAPPER PLUS");

    if (deviceModelMap.contains(deviceModel))
        manufacturer = deviceModelMap[deviceModel];
    else
        manufacturer = "Unknown Manufacturer";

    return manufacturer;
}

QString LoggingService::getDeviceType(QString manufacturer) {

    QMap<QString, QString> deviceManufacturerMap;
    QString deviceType;

    // Create a map of "Manufacturer":"deviceType"
    deviceManufacturerMap.insert("Samsung Centaur (Linux MRS)", "STB-4K");
    deviceManufacturerMap.insert("PRIME ULTRA BOX V2", "STB-4K");
    deviceManufacturerMap.insert("KAON HD ZAPPER PLUS", "STB-HD");

    if (deviceManufacturerMap.contains(manufacturer))
        deviceType = deviceManufacturerMap[manufacturer];
    else
        deviceType = "STB";

    return deviceType;
}

QString LoggingService::getPortNumber(void)
{
    QString port_no;

    QFile pFile(LoggingServiceEnums::VWS_CONFIG_FILE_PATH);
    if(pFile.open(QIODevice::ReadOnly))
    {
        QTextStream stream(&pFile);
        QString line;
        while (!stream.atEnd())
        {
            line = stream.readLine();
            if(line.contains("vwsc_httpserver_portnum"))
            {
                qDebug()<<"found"<<line;
                QStringList parts = line.split("= ", QString::KeepEmptyParts);
                if (parts.length() == 2)
                {
                    port_no = parts[1];
                    qDebug()<<"port_no"<<port_no;
                }
                break;
            }
        }
    }
    else
    {
         qCritical() << "Error reading vws.cfg file ";
    }
    pFile.flush();
    pFile.close();
    return port_no;
}

void LoggingService::notifySwitchIn(const QString& eventPayload) {
    qDebug() << Q_FUNC_INFO;

    if (m_featuresNeeded.contains("Sensara"))
    {
        SensaraLoggingProxy::GetInstance(this)->notifySwitchIn(eventPayload);
    }
#ifdef ENABLE_CLARISSA
    if (m_featuresNeeded.contains("Clarissa"))
    {
        ClarissaLoggingProxy::GetInstance(this)->notifySwitchIn(eventPayload);
    }
#endif
}

void LoggingService::notifySensaraTpTokenChanged(QString tokenInfo){
    qDebug() << Q_FUNC_INFO;

    if (m_featuresNeeded.contains("Sensara"))
    {
        SensaraLoggingProxy::GetInstance(this)->notifySensaraTpTokenChanged(tokenInfo);
    }

}

void LoggingService::notifyPlayerInit(const QString& eventPayload){
    qDebug() << Q_FUNC_INFO;

    if (m_featuresNeeded.contains("Wynk"))
    {
        WynkLoggingProxy::GetInstance(this)->notifyPlayerInit(eventPayload);
    }
#ifdef ENABLE_CLARISSA
    if (m_featuresNeeded.contains("Clarissa"))
    {
        ClarissaLoggingProxy::GetInstance(this)->notifyPlayerInit(eventPayload);
    }
#endif
}

void LoggingService::notifyClickEvent(const QString& eventType, const QString& eventPayload){
    qDebug() << Q_FUNC_INFO;

    if (m_featuresNeeded.contains("Wynk"))
    {
        WynkLoggingProxy::GetInstance(this)->notifyClickEvent(eventType, eventPayload);
    }
}

void LoggingService::notifyWynkTpTokenChanged(QString tokenInfo){
    qDebug() << Q_FUNC_INFO;

    if (m_featuresNeeded.contains("Wynk"))
    {
        WynkLoggingProxy::GetInstance(this)->notifyWynkTpTokenChanged(tokenInfo);
    }
}

void LoggingService::notifyDeviceInfo(const QString &payload){
    qDebug() << Q_FUNC_INFO;

    if (m_featuresNeeded.contains("IVP-A"))
    {
        IVPALoggingProxy::GetInstance(this)->notifyDeviceInfo(payload);
    }
#ifdef ENABLE_CONVIVA
    if (m_featuresNeeded.contains("Conviva"))
    {
        ConvivaLoggingProxy::GetInstance(this)->notifyDeviceInfo(payload);
    }
#endif
    if (m_ibloggerInterface)
    {
        m_ibloggerInterface->sendCachedEvents();
    }
}

QString LoggingService::diagnostics() {
    QString clarissa_diag;
    QJsonObject diag;

    qDebug() << Q_FUNC_INFO;

#ifdef ENABLE_CLARISSA
    if (m_featuresNeeded.contains("Clarissa"))
    {
        clarissa_diag = ClarissaLoggingProxy::GetInstance(this)->diagnostics();
    }

    if (!clarissa_diag.isEmpty())
    {
        diag["clarissa"] = QJsonDocument::fromJson(clarissa_diag.toUtf8()).object();
    }
#endif

    QJsonDocument json {diag};
    return json.toJson();
}

void LoggingService::eventLogged(const QString &payload){
    qDebug() << Q_FUNC_INFO;

    if (m_featuresNeeded.contains("IVP-A"))
    {
        IVPALoggingProxy::GetInstance(this)->eventLogged(payload);
    }
}

void LoggingService::sendCrashPayloadToQml(const QString& payload) {
    qDebug() << Q_FUNC_INFO;
    emit logEvent(payload);
}

void LoggingService::sendCrashEvent() {
    qDebug() << Q_FUNC_INFO << "Emitting crashEvent";
    emit crashEvent();
}
