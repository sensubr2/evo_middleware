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
 * @file dbus_mocks_common.h
 * @brief Common DBus mock implementations for unit testing
 * @details This header provides shared mock implementations to avoid
 *          duplicate definitions across multiple interface headers.
 * @author Mock Generator
 * @date 21-10-2025
 */

#ifndef DBUS_MOCKS_COMMON_H
#define DBUS_MOCKS_COMMON_H

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QList>
#include <QMap>
#include <QByteArray>

// Use explicit relative paths to guarantee the mock implementations are always
// selected, regardless of include-path ordering at the build level.
#include "../../../qt_plugins/qt_notifications/QDBusPendingReply.h"
#include "../../../qt_plugins/qt_notifications/QDBusConnection.h"

/**
 * @brief Mock base class for DBus interfaces
 * @details Provides basic functionality without actual DBus dependencies
 */
class MockQDBusAbstractInterface : public QObject
{
public:
    MockQDBusAbstractInterface(QObject *parent = nullptr) : QObject(parent) {}
    virtual ~MockQDBusAbstractInterface() {}

protected:
    /**
     * @brief Mock implementation of async call method
     * @param method Method name (unused in mock)
     * @param args Argument list (unused in mock)
     * @return Mock pending reply
     */
    template<typename T = void>
    QDBusPendingReply<T> asyncCallWithArgumentList(const QString &method, const QList<QVariant> &args)
    {
        Q_UNUSED(method);
        Q_UNUSED(args);
        return QDBusPendingReply<T>();
    }
};

/**
 * @brief Mock base class for DBus adaptors
 * @details Provides basic functionality without actual DBus dependencies
 */
class MockQDBusAbstractAdaptor : public QObject
{
public:
    MockQDBusAbstractAdaptor(QObject *parent = nullptr) : QObject(parent) {}
    virtual ~MockQDBusAbstractAdaptor() {}
    
    // Mock methods that might be called by the real adaptor
    void setAutoRelaySignals(bool enable) { Q_UNUSED(enable); }
};

// Aliases for easier use
using QDBusAbstractInterface = MockQDBusAbstractInterface;
using QDBusAbstractAdaptor = MockQDBusAbstractAdaptor;

#endif // DBUS_MOCKS_COMMON_H