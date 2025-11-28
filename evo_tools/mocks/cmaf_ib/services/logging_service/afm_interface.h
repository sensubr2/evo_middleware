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
 * @file afm_interface.h
 * @brief Dummy AFM Interface header for unit testing
 * @details This is a simplified mock implementation that eliminates DBus dependencies
 *          while maintaining interface compatibility for testing purposes.
 * @author Mock Generator
 * @date 21-10-2025
 */

#ifndef AFM_INTERFACE_H_MOCK
#define AFM_INTERFACE_H_MOCK

// Include common DBus mock implementations
#include "dbus_mocks_common.h"

// Forward declaration to avoid external dependencies
class QDBusConnection;

/**
 * @brief Mock proxy class for interface cisco.AFM.LoggingService
 * @details Dummy implementation for AFM logging service interface
 */
class CiscoAFMLoggingServiceInterface : public MockQDBusAbstractInterface
{
public:
    static inline const char *staticInterfaceName()
    { 
        return "cisco.AFM.LoggingService"; 
    }

    CiscoAFMLoggingServiceInterface(const QString &service, const QString &path, 
                                   const QDBusConnection &connection, QObject *parent = nullptr)
        : MockQDBusAbstractInterface(parent)
    {
        Q_UNUSED(service);
        Q_UNUSED(path);
        Q_UNUSED(connection);
    }

    virtual ~CiscoAFMLoggingServiceInterface() {}

public slots:
    /**
     * @brief Mock implementation of isLoggingServiceStarted
     * @param serviceStatus Service status flag
     * @return Mock pending reply
     */
    QDBusPendingReply<> isLoggingServiceStarted(bool serviceStatus)
    {
        Q_UNUSED(serviceStatus);
        return QDBusPendingReply<>();
    }

signals:
    /**
     * @brief Signal for AFM logging events
     * @param category Log category
     * @param event Log event
     * @param level Log level
     * @param msg Log message
     */
    void notifyAFMLoggingEvent(const QString &category, const QString &event, 
                              int level, const QString &msg);
};

/**
 * @brief Mock proxy class for interface cisco.AFM.OTTAppServices
 * @details Dummy implementation for AFM OTT app services interface
 */
class CiscoAFMOTTAppServicesInterface : public MockQDBusAbstractInterface
{
public:
    static inline const char *staticInterfaceName()
    { 
        return "cisco.AFM.OTTAppServices"; 
    }

    CiscoAFMOTTAppServicesInterface(const QString &service, const QString &path, 
                                   const QDBusConnection &connection, QObject *parent = nullptr)
        : MockQDBusAbstractInterface(parent)
    {
        Q_UNUSED(service);
        Q_UNUSED(path);
        Q_UNUSED(connection);
    }

    virtual ~CiscoAFMOTTAppServicesInterface() {}

public slots:
    QDBusPendingReply<QString> getAFMState()
    {
        return QDBusPendingReply<QString>();
    }

    QDBusPendingReply<> hidePreIntOttApplication(const QString &ottAppName)
    {
        Q_UNUSED(ottAppName);
        return QDBusPendingReply<>();
    }

    QDBusPendingReply<> reqPreIntOttAppListInfo()
    {
        return QDBusPendingReply<>();
    }

    QDBusPendingReply<> startPreIntOttApplication(const QString &ottAppName, 
                                                 const QString &ottAppData, 
                                                 bool launchParamUpdate)
    {
        Q_UNUSED(ottAppName);
        Q_UNUSED(ottAppData);
        Q_UNUSED(launchParamUpdate);
        return QDBusPendingReply<>();
    }

    QDBusPendingReply<> stopPreIntOttApplication(const QString &ottAppName)
    {
        Q_UNUSED(ottAppName);
        return QDBusPendingReply<>();
    }

signals:
    void notifyPreIntOttAppList(const QString &ottAppInfoList);
    void preIntOttAppStatusChanged(const QString &ottAppName, const QString &ottAppState);
};

// Namespace aliases for compatibility with existing code
namespace cisco {
  namespace AFM {
    typedef ::CiscoAFMLoggingServiceInterface LoggingService;
    typedef ::CiscoAFMOTTAppServicesInterface OTTAppServices;
  }
}

#endif // AFM_INTERFACE_H_MOCK
