/*
 * Copyright Synamedia, All rights reserved
 */
#include "IweInit.h"
#include <cmaf/ServiceClient.h>
#include "stdlib.h"

using namespace cmaf;

IweInit::IweInit()
    : cmaf::Service()
{
}

IweInit::IweInit(const IweInit& other)
    : cmaf::Service(other)
{

}

IweInit::~IweInit()
{
    qDebug() << "IweInit::dtor() ";

}

void IweInit::onStart() {
    qDebug() << "***************************************************";
    qDebug() << "      IweInit::onStart() HELLO         ";
    qDebug() << "***************************************************";
    ServiceInfo si = getServiceInfo();
    QString jsonData = "{\"what\": \"onStarted\",\"status\": \"success\",\"clientContext\": \"ctx\", \"payload\": {\"canonicalId\" : \"" + si.getCanonicalId() + "\"}}";
    getServiceClient()->broadcast( QString("type"), QString(), jsonData);
}

void IweInit::onStop() {

    qDebug() << "IweInit::onStop() " << getServiceInfo().getCanonicalId();

    ServiceInfo si = getServiceInfo();
    QString jsonData = "{\"what\": \"onStopped\",\"status\": \"success\", \"clientContext\": \"ctx\",\"payload\": {\"canonicalId\" : \"" + si.getCanonicalId() + "\"}}";
    getServiceClient()->broadcast( QString("type"), QString(), jsonData);
    qDebug() << "IweInit::onStop() end";
}

void IweInit::receive(const QString& type, const QString& senderName, const QString& string1, const QString& string2)
{
    qDebug() << "IweInit::receive" << type << senderName << string1 << string2;
}

void IweInit::receive(const QString& type, const QString& senderName, const QByteArray& binaryPayload)
{
    Q_UNUSED(type);
    Q_UNUSED(senderName);
    Q_UNUSED(binaryPayload);
}

