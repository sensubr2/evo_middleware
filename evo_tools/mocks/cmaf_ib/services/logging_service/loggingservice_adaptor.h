/*
 * Copyright (c) Synamedia Limited 2025
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

/**
 * @file loggingservice_adaptor.h
 * @brief Dummy LoggingService Adaptor header for unit testing
 * @details This is a simplified mock implementation that eliminates DBus dependencies
 *          while maintaining interface compatibility for testing purposes.
 * @author Mock Generator
 * @date 21-10-2025
 */

#ifndef LOGGINGSERVICE_ADAPTOR_H_MOCK
#define LOGGINGSERVICE_ADAPTOR_H_MOCK

// Include common DBus mock implementations
#include "dbus_mocks_common.h"

// Forward declarations
QT_BEGIN_NAMESPACE
class QByteArray;
template<class T> class QList;
template<class Key, class Value> class QMap;
class QString;
class QStringList;
class QVariant;
QT_END_NAMESPACE

/**
 * @brief Mock adaptor class for interface cisco.ib.loggingService
 * @details Dummy implementation for logging service DBus adaptor
 */
class LoggingServiceAdaptor : public MockQDBusAbstractAdaptor
{
public:
    LoggingServiceAdaptor(QObject *parent = nullptr) : MockQDBusAbstractAdaptor(parent) {}
    virtual ~LoggingServiceAdaptor() {}

public slots:
    /**
     * @brief Mock implementation of diagnostics
     * @return Empty JSON string for testing
     */
    QString diagnostics()
    {
        return "{}"; // Return empty JSON for mock
    }

    /**
     * @brief Mock implementation of eventLogged
     * @param payload Event payload (unused in mock)
     */
    void eventLogged(const QString &payload)
    {
        Q_UNUSED(payload);
        // Mock implementation - no-op
    }

    /**
     * @brief Mock implementation of notifyClickEvent
     * @param eventType Event type (unused in mock)
     * @param eventPayload Event payload (unused in mock)
     */
    void notifyClickEvent(const QString &eventType, const QString &eventPayload)
    {
        Q_UNUSED(eventType);
        Q_UNUSED(eventPayload);
        // Mock implementation - no-op
    }

    /**
     * @brief Mock implementation of notifyDeviceInfo
     * @param payload Device info payload (unused in mock)
     */
    void notifyDeviceInfo(const QString &payload)
    {
        Q_UNUSED(payload);
        // Mock implementation - no-op
    }

    /**
     * @brief Mock implementation of notifyPlayerInit
     * @param streamingObject Streaming object info (unused in mock)
     */
    void notifyPlayerInit(const QString &streamingObject)
    {
        Q_UNUSED(streamingObject);
        // Mock implementation - no-op
    }

    /**
     * @brief Mock implementation of notifySensaraTpTokenChanged
     * @param tokenInfo Token information (unused in mock)
     */
    void notifySensaraTpTokenChanged(const QString &tokenInfo)
    {
        Q_UNUSED(tokenInfo);
        // Mock implementation - no-op
    }

    /**
     * @brief Mock implementation of notifySwitchIn
     * @param switchInPayload Switch-in payload (unused in mock)
     */
    void notifySwitchIn(const QString &switchInPayload)
    {
        Q_UNUSED(switchInPayload);
        // Mock implementation - no-op
    }

    /**
     * @brief Mock implementation of notifyWynkTpTokenChanged
     * @param tokenInfo Token information (unused in mock)
     */
    void notifyWynkTpTokenChanged(const QString &tokenInfo)
    {
        Q_UNUSED(tokenInfo);
        // Mock implementation - no-op
    }

signals:
    /**
     * @brief Signal for log events
     * @param payload Log event payload
     */
    void logEvent(const QString &payload);
};

#endif // LOGGINGSERVICE_ADAPTOR_H_MOCK
