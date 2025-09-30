/*
 * Copyright Synamedia, All rights reserved
 */
#include "SampleServiceOne.h"
#include "ServiceClient.h"
#include "stdlib.h"

using namespace cmaf;

SampleServiceOne::SampleServiceOne()
    : cmaf::Service()
{
}

SampleServiceOne::SampleServiceOne(const SampleServiceOne& other)
    : cmaf::Service(other)
{

}

SampleServiceOne::~SampleServiceOne()
{
    qDebug() << "SampleServiceOne::dtor() ";

}

void SampleServiceOne::onStart() {
    qDebug() << "SampleServiceOne::onStart()";
    ServiceInfo si = getServiceInfo();
    QString jsonData = "{\"what\": \"onStarted\",\"status\": \"success\",\"clientContext\": \"ctx\", \"payload\": {\"canonicalId\" : \"" + si.getCanonicalId() + "\"}}";
    getServiceClient()->broadcast( QString("type"), QString(), jsonData);

    // To Send message to another service
    // getServiceClient()->send("ServiceId_of_Another_Service", "type", "Hello", "Another Service!");

}

void SampleServiceOne::onStop() {

    qDebug() << "SampleServiceOne::onStop() " << getServiceInfo().getCanonicalId();

    ServiceInfo si = getServiceInfo();
    QString jsonData = "{\"what\": \"onStopped\",\"status\": \"success\", \"clientContext\": \"ctx\",\"payload\": {\"canonicalId\" : \"" + si.getCanonicalId() + "\"}}";
    getServiceClient()->broadcast( QString("type"), QString(), jsonData);
    qDebug() << "SampleServiceOne::onStop() end";

   //The following are testing code to demonstrate service taking time to finish its onStop call
   //At the end, it will send dbus message to call CMAF ServiceProxyManager::onStopFinished()
  /*
   for (int i=0; i<3; i++ )
   {
       qDebug() << "SampleServiceOne::onStop() sleep 3 secs";
       //sleep 3 secs
       QThread::sleep(3);
   }
    qDebug() << "SampleServiceOne::onStop() calling  onStopFinished";
    QString cmdstr = "dbus-send  --type=method_call --dest='com.cisco.cmaf.serviceproxymanager' '/serviceproxymanager' 'com.cisco.cmaf.serviceproxymanager.onStopFinished' string:'SampleServiceOnePid/SampleServiceOneSid' ";
    qDebug() << "SampleServiceOne send out msg: " <<cmdstr.toLatin1().constData();
    system(cmdstr.toLatin1().constData());
    */
}

void SampleServiceOne::receive(const QString& type, const QString& senderName, const QString& string1, const QString& string2)
{
    qDebug() << "SampleServiceOne::receive" << type << senderName << string1 << string2;
}

void SampleServiceOne::receive(const QString& type, const QString& senderName, const QByteArray& binaryPayload)
{
    Q_UNUSED(type);
    Q_UNUSED(senderName);
    Q_UNUSED(binaryPayload);
}

