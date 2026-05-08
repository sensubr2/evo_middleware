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
 * @file QDBusPendingReply.h
 * @brief Mock implementation of QDBusPendingReply for unit testing
 * @details This mock shadows the real Qt QDBusPendingReply header so that L1
 *          test builds do not require actual D-Bus infrastructure.  It follows
 *          the same pattern used for QDBusConnection.h in this directory.
 * @author Mock Generator
 * @date 21-10-2025
 */

#ifndef QDBUSPENDINGREPLY_H
#define QDBUSPENDINGREPLY_H

/**
 * @brief Mock implementation of QDBusPendingReply for testing
 * @details Simple template class that mimics the QDBusPendingReply interface
 *          without requiring actual D-Bus functionality.
 */
template<typename T = void>
class QDBusPendingReply
{
public:
    QDBusPendingReply() : m_finished(true), m_valid(true), m_error(false) {}

    bool isFinished() const { return m_finished; }
    bool isValid() const { return m_valid; }
    bool isError() const { return m_error; }
    void waitForFinished() { /* Mock implementation - no-op */ }

    T value() const { return T(); }

private:
    bool m_finished;
    bool m_valid;
    bool m_error;
};

/**
 * @brief Explicit specialization for the void case (no value())
 */
template<>
class QDBusPendingReply<void>
{
public:
    QDBusPendingReply() : m_finished(true), m_valid(true), m_error(false) {}

    bool isFinished() const { return m_finished; }
    bool isValid() const { return m_valid; }
    bool isError() const { return m_error; }
    void waitForFinished() { /* Mock implementation - no-op */ }

private:
    bool m_finished;
    bool m_valid;
    bool m_error;
};

#endif // QDBUSPENDINGREPLY_H
