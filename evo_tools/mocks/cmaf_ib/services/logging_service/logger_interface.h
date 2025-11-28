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
 * @file logger_interface.h
 * @brief Dummy Logger Interface header for unit testing
 * @details This is a simplified mock implementation that eliminates DBus dependencies
 *          while maintaining interface compatibility for testing purposes.
 * @author Mock Generator
 * @date 21-10-2025
 */

#ifndef LOGGER_INTERFACE_H_MOCK
#define LOGGER_INTERFACE_H_MOCK

// Include common DBus mock implementations
#include "dbus_mocks_common.h"

// Forward declaration to avoid external dependencies
class QDBusConnection;

/**
 * @brief Mock proxy class for interface cisco.ib.logger
 * @details Dummy implementation for IB logger service interface
 */
class CiscoIbLoggerInterface : public MockQDBusAbstractInterface
{
public:
    static inline const char *staticInterfaceName()
    { 
        return "cisco.ib.logger"; 
    }

    CiscoIbLoggerInterface(const QString &service, const QString &path, 
                          const QDBusConnection &connection, QObject *parent = nullptr)
        : MockQDBusAbstractInterface(parent)
    {
        Q_UNUSED(service);
        Q_UNUSED(path);
        Q_UNUSED(connection);
    }

    virtual ~CiscoIbLoggerInterface() {}

public slots:
    /**
     * @brief Mock implementation of getBufferLength
     * @return Mock pending reply with integer result
     */
    QDBusPendingReply<int> getBufferLength()
    {
        return QDBusPendingReply<int>();
    }

    /**
     * @brief Mock implementation of getClientToken
     * @return Mock pending reply with string result
     */
    QDBusPendingReply<QString> getClientToken()
    {
        return QDBusPendingReply<QString>();
    }

    /**
     * @brief Mock implementation of getPlayStatusInfo
     * @return Mock pending reply with string result
     */
    QDBusPendingReply<QString> getPlayStatusInfo()
    {
        return QDBusPendingReply<QString>();
    }

    /**
     * @brief Mock implementation of getPlayheadTime
     * @return Mock pending reply with integer result
     */
    QDBusPendingReply<int> getPlayheadTime()
    {
        return QDBusPendingReply<int>();
    }

    /**
     * @brief Mock implementation of getRenderedFramerate
     * @return Mock pending reply with double result
     */
    QDBusPendingReply<double> getRenderedFramerate()
    {
        return QDBusPendingReply<double>();
    }

    /**
     * @brief Mock implementation of getServiceKeyUsingServiceId
     * @param serviceId Service ID to look up
     * @return Mock pending reply with string result
     */
    QDBusPendingReply<QString> getServiceKeyUsingServiceId(qulonglong serviceId)
    {
        Q_UNUSED(serviceId);
        return QDBusPendingReply<QString>();
    }

    /**
     * @brief Mock implementation of isServiceStarted
     * @param serviceStatus Service status flag
     * @return Mock pending reply
     */
    QDBusPendingReply<> isServiceStarted(bool serviceStatus)
    {
        Q_UNUSED(serviceStatus);
        return QDBusPendingReply<>();
    }

    /**
     * @brief Mock implementation of sendCachedEvents
     * @return Mock pending reply
     */
    QDBusPendingReply<> sendCachedEvents()
    {
        return QDBusPendingReply<>();
    }

    /**
     * @brief Mock implementation of stop
     * @return Mock pending reply
     */
    QDBusPendingReply<> stop()
    {
        return QDBusPendingReply<>();
    }

signals:
    /**
     * @brief Signal for DAI logging events
     * @param category Log category
     * @param event Log event
     * @param level Log level
     * @param msg Log message
     */
    void NotifyDAILoggingEvent(const QString &category, const QString &event, 
                              int level, const QString &msg);

    /**
     * @brief Signal for general logging events
     * @param category Log category
     * @param event Log event
     * @param level Log level
     * @param msg Log message
     */
    void NotifyLoggingEvent(const QString &category, const QString &event, 
                           int level, const QString &msg);
};

// Namespace aliases for compatibility with existing code
namespace cisco {
  namespace ib {
    typedef ::CiscoIbLoggerInterface logger;
  }
}

#endif // LOGGER_INTERFACE_H_MOCK
