/*
 * Copyright Synamedia, All rights reserved
 */
#include "SampleLib.h"
#include "ServiceClient.h"
#include "stdlib.h"

using namespace cmaf;

SampleLib::SampleLib()
    : cmaf::Service()
{
}

SampleLib::SampleLib(const SampleLib& other)
    : cmaf::Service(other)
{

}

SampleLib::~SampleLib()
{
    qDebug() << "SampleLib::dtor() ";

}

void SampleLib::onStart() {
    qDebug() << "SampleLib::onStart()";
    ServiceInfo si = getServiceInfo();
    QString jsonData = "{\"what\": \"onStarted\",\"status\": \"success\",\"clientContext\": \"ctx\", \"payload\": {\"canonicalId\" : \"" + si.getCanonicalId() + "\"}}";
    getServiceClient()->broadcast( QString("type"), QString(), jsonData);

    // To Send message to another service
    // getServiceClient()->send("ServiceId_of_Another_Service", "type", "Hello", "Another Service!");

}

void SampleLib::onStop() {

    qDebug() << "SampleLib::onStop() " << getServiceInfo().getCanonicalId();

    ServiceInfo si = getServiceInfo();
    QString jsonData = "{\"what\": \"onStopped\",\"status\": \"success\", \"clientContext\": \"ctx\",\"payload\": {\"canonicalId\" : \"" + si.getCanonicalId() + "\"}}";
    getServiceClient()->broadcast( QString("type"), QString(), jsonData);
    qDebug() << "SampleLib::onStop() end";

   //The following are testing code to demonstrate service taking time to finish its onStop call
   //At the end, it will send dbus message to call CMAF ServiceProxyManager::onStopFinished()
  /*
   for (int i=0; i<3; i++ )
   {
       qDebug() << "SampleLib::onStop() sleep 3 secs";
       //sleep 3 secs
       QThread::sleep(3);
   }
    qDebug() << "SampleLib::onStop() calling  onStopFinished";
    QString cmdstr = "dbus-send  --type=method_call --dest='com.cisco.cmaf.serviceproxymanager' '/serviceproxymanager' 'com.cisco.cmaf.serviceproxymanager.onStopFinished' string:'SampleLibPid/SampleLibSid' ";
    qDebug() << "SampleLib send out msg: " <<cmdstr.toLatin1().constData();
    system(cmdstr.toLatin1().constData());
    */
}

void SampleLib::receive(const QString& type, const QString& senderName, const QString& string1, const QString& string2)
{
    qDebug() << "SampleLib::receive" << type << senderName << string1 << string2;
}

void SampleLib::receive(const QString& type, const QString& senderName, const QByteArray& binaryPayload)
{
    Q_UNUSED(type);
    Q_UNUSED(senderName);
    Q_UNUSED(binaryPayload);
}

