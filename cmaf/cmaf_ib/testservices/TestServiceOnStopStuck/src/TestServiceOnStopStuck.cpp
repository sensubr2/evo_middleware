/*
 * Copyright Synamedia, All rights reserved
 */
#include "TestServiceOnStopStuck.h"
#include "ServiceClient.h"
#include <QThread>

using namespace cmaf;

TestServiceOnStopStuck::TestServiceOnStopStuck()
    : cmaf::Service()
{
}

TestServiceOnStopStuck::TestServiceOnStopStuck(const TestServiceOnStopStuck& other)
    : cmaf::Service(other)
{
}

TestServiceOnStopStuck::~TestServiceOnStopStuck()
{
}

void TestServiceOnStopStuck::onStart() {
    qDebug() << "TestServiceOnStopStuck::onStart()";

    QString jsonData = "{\"what\": \"onStarted\",\"status\": \"success\", \"payload\": {\"canonicalId\" : \"" + getServiceInfo().getCanonicalId() + "\"}}";
    getServiceClient()->broadcast( QString("type"), QString(), jsonData);

}

void TestServiceOnStopStuck::onStop()
{
    qDebug() << "TestServiceOnStopStuck::onStop()";

    for (int i=0; i<5; i++ )
    {
        //sleep 3 secs
        QThread::sleep(3);
    }
}

void TestServiceOnStopStuck::receive(const QString& type, const QString& senderName, const QString& string1, const QString& string2)
{
    qDebug() << "TestServiceOnStopStuck::receive" << type << senderName << string1 << string2;
}

void TestServiceOnStopStuck::receive(const QString& type, const QString& senderName, const QByteArray& binaryPayload)
{
    Q_UNUSED(type);
    Q_UNUSED(senderName);
    Q_UNUSED(binaryPayload);
}


