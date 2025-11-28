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
*  Task/Module Name    :  Logging Service Mock
*  File Name           :  LoggingServiceMock.cpp
*  Author              :  Mock Generator
*  Originated          :
*
*  Description         :  Minimal mock implementation for LoggingService
*                         to support IVPALoggingProxy unit testing.
*
******************************************************************************/

#include "LoggingService.h"
#include <QDebug>
#include <QNetworkAccessManager>

// Constructor and destructor implementations
LoggingService::LoggingService() : cmaf::Service(nullptr) {
    qDebug() << "LoggingServiceMock::Default Constructor called";
    // Initialize the network manager that the real service would have
    m_networkManager = new QNetworkAccessManager(this);
    qDebug() << "LoggingServiceMock: Created QNetworkAccessManager instance:" << (void*)m_networkManager;
    
    // Initialize other members to nullptr since we're mocking
    m_ibloggerInterface = nullptr;
    m_AFMInterface = nullptr;
    m_loggingServiceAdaptor = nullptr;
    
    // Initialize device status retry counter
    m_devStatusRetryCount = 0;
    m_isDevStatusRetryRequired = false;
    
    // Initialize the SSL errors list to empty
    m_ignoreSslErrors.clear();
    
#ifdef TEST_ENABLED
    m_writeToFile = 0;
#endif
}

LoggingService::~LoggingService() {
    qDebug() << "LoggingServiceMock::Destructor called";
    // QNetworkAccessManager will be automatically deleted by Qt parent-child system
    if (m_networkManager) {
        m_networkManager = nullptr;
    }
}

// Virtual method implementations required by cmaf::Service base class
void LoggingService::onStart() {
    qDebug() << "LoggingServiceMock::onStart called";
    // Mock implementation - just log the call
}

void LoggingService::onStop() {
    qDebug() << "LoggingServiceMock::onStop called";
    // Mock implementation - just log the call
}

void LoggingService::receive(const QString& type,
                           const QString& senderName,
                           const QString& string1,
                           const QString& string2) {
    qDebug() << "LoggingServiceMock::receive called with type:" << type 
             << "sender:" << senderName 
             << "string1:" << string1 
             << "string2:" << string2;
    // Mock implementation - just log the call
}

void LoggingService::receive(const QString& type,
                           const QString& senderName,
                           const QByteArray& binaryPayload) {
    qDebug() << "LoggingServiceMock::receive called with type:" << type 
             << "sender:" << senderName 
             << "payload size:" << binaryPayload.size();
    // Mock implementation - just log the call
}

// Mock implementation of LoggingService methods that IVPALoggingProxy might call
void LoggingService::sendCrashPayloadToQml(const QString& payload) {
    Q_UNUSED(payload);
    qDebug() << "LoggingServiceMock::sendCrashPayloadToQml called with payload size:" << payload.size();
}

void LoggingService::sendCrashEvent() {
    qDebug() << "LoggingServiceMock::sendCrashEvent called";
    // Emit the signal without parameters to match real LoggingService implementation
    emit crashEvent();
}

// Get AFM interface - return nullptr in mock
CiscoAFMLoggingServiceInterface* LoggingService::getAFMInterface() {
    qDebug() << "LoggingServiceMock::getAFMInterface called - returning nullptr";
    return nullptr;
}

// Public slot implementations
void LoggingService::notifyLoggingEventSlot(const QString &category,
                                           const QString &event,
                                           const qint32 &level,
                                           const QString &msg) {
    qDebug() << "LoggingServiceMock::notifyLoggingEventSlot called";
    qDebug() << "Category:" << category << "Event:" << event << "Level:" << level << "Message:" << msg;
    // Mock implementation - just log the call
}

void LoggingService::notifyAFMLoggingEventSlot(const QString &category,
                                              const QString &event,
                                              const qint32 &level,
                                              const QString &msg) {
    qDebug() << "LoggingServiceMock::notifyAFMLoggingEventSlot called";
    qDebug() << "Category:" << category << "Event:" << event << "Level:" << level << "Message:" << msg;
    // Mock implementation - just log the call
}

void LoggingService::saveDevicesResponseSlot(void) {
    qDebug() << "LoggingServiceMock::saveDevicesResponseSlot called";
    // Mock implementation - just log the call
}

void LoggingService::saveDeviceStatusResponseSlot(void) {
    qDebug() << "LoggingServiceMock::saveDeviceStatusResponseSlot called";
    // Mock implementation - just log the call
}

void LoggingService::saveDepModeResponseSlot(void) {
    qDebug() << "LoggingServiceMock::saveDepModeResponseSlot called";
    // Mock implementation - just log the call
}

void LoggingService::notifySwitchIn(const QString& eventPayload) {
    qDebug() << "LoggingServiceMock::notifySwitchIn called with payload:" << eventPayload;
    // Mock implementation - just log the call
}

void LoggingService::notifySensaraTpTokenChanged(QString tokenInfo) {
    qDebug() << "LoggingServiceMock::notifySensaraTpTokenChanged called with token:" << tokenInfo;
    // Mock implementation - just log the call
}

void LoggingService::notifyPlayerInit(const QString& eventPayload) {
    qDebug() << "LoggingServiceMock::notifyPlayerInit called with payload:" << eventPayload;
    // Mock implementation - just log the call
}

void LoggingService::notifyClickEvent(const QString& eventType, const QString& eventPayload) {
    qDebug() << "LoggingServiceMock::notifyClickEvent called with type:" << eventType << "payload:" << eventPayload;
    // Mock implementation - just log the call
}

void LoggingService::notifyWynkTpTokenChanged(QString tokenInfo) {
    qDebug() << "LoggingServiceMock::notifyWynkTpTokenChanged called with token:" << tokenInfo;
    // Mock implementation - just log the call
}

void LoggingService::eventLogged(const QString &payload) {
    qDebug() << "LoggingServiceMock::eventLogged called with payload:" << payload;
    // Mock implementation - just log the call
}

void LoggingService::notifyDeviceInfo(const QString &payload) {
    qDebug() << "LoggingServiceMock::notifyDeviceInfo called with payload:" << payload;
    // Mock implementation - just log the call
}

QString LoggingService::diagnostics() {
    qDebug() << "LoggingServiceMock::diagnostics called";
    return QString("LoggingServiceMock diagnostics: All systems nominal");
}

// Note: CMAKE_AUTOMOC automatically handles MOC generation for Q_OBJECT classes
// Do not manually include moc files when using CMAKE_AUTOMOC