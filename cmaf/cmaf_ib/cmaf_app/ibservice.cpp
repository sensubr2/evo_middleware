/*
 * Copyright Synamedia, All rights reserved
 */

#include <QDebug>

#include "ibservice.h"

IbService::IbService()
    : Service(), m_startCounter(0), m_isStarted(false)
{}

void IbService::onStart() {
    if (m_isStarted) {
        qDebug() << "Start service while it's not stopped!!!";
    }
    m_startCounter++;
    m_isStarted = true;
    qDebug() << "//==================================================";
    qDebug() << "// Service" << getServiceInfo().getCanonicalId() << "started" << m_startCounter << "times";
    qDebug() << "//==================================================";
}

void IbService::onStop() {
    if (!m_isStarted) {
        qDebug() << "Stop service while it's not started!!!";
    }
    qDebug() << "//==================================================";
    qDebug() << "// Service" << getServiceInfo().getCanonicalId() << "stopped";
    qDebug() << "//==================================================";
    m_isStarted = false;
}

void IbService::receive(const QString& type, const QString& senderName, const QString& string1, const QString& string2)
{
    qDebug() << "//==================================================";
    qDebug() << "// Service" << getServiceInfo().getCanonicalId() << "receive" << type << senderName << string1 << string2;
    qDebug() << "//==================================================";
}

void IbService::receive(const QString& type, const QString& senderName, const QByteArray& binaryPayload)
{
    Q_UNUSED(binaryPayload);
    qDebug() << "//==================================================";
    qDebug() << "// Service" << getServiceInfo().getCanonicalId() << "receive" << type << senderName;
    qDebug() << "//==================================================";
}
