/*
 * Copyright Synamedia, All rights reserved
 */
#include "%ProjectName%.%CppHeaderSuffix%"
#include "ServiceClient.h"

using namespace cmaf;

%ProjectName%::%ProjectName%()
    : cmaf::Service()
{
}

%ProjectName%::%ProjectName%(const %ProjectName%& other)
    : cmaf::Service(other)
{
}

%ProjectName%::~%ProjectName%()
{
}

void %ProjectName%::onStart() {
    qDebug() << "%ProjectName%::onStart()";
    // To Send message to another service
    // getServiceClient()->send("ServiceId_of_Another_Service", "type", "Hello", "Another Service!");

    // Specify how long it takes (in seconds) to complete this function in "onstart-timeout" of manifest.json file, default is 1 seconds.
	
    // MUST broadcast onStarted() message in the end of this function to notify CMAF that onStart() has completed.
    // Sample Dbus message to CMAF with service canonical Id

    //for successful case
    QString jsonData = "{\"what\": \"onStarted\",\"status\": \"success\", \"clientContext\": \"ctx\",\"payload\": {\"canonicalId\" : \"" + getServiceInfo().getCanonicalId() + "\"}}";

    //for failure case
    //QString jsonData = "{\"what\": \"onStarted\",\"status\": \"failure\", \"clientContext\": \"ctx\",\"error\": {\"canonicalId\" : \"" + getServiceInfo().getCanonicalId() + "\", \"message\": \"Service not started\"}}";
    getServiceClient()->broadcast( QString("type"), QString(), jsonData);

}

void %ProjectName%::onStop()
{
    qDebug() << "%ProjectName%::onStop()";

    //Specify how long it takes (in seconds) to complete this function in "onstop-timeout" of manifest.json file, default is 6 second.
	
    //MUST broadcast onStopped() message in the end of this function to notify CMAF that onStop() has completed.
    //Sample Dbus message to CMAF with service canonical Id
    //for successful case
    QString jsonData = "{\"what\": \"onStopped\",\"status\": \"success\",\"clientContext\": \"ctx\", \"payload\": {\"canonicalId\" : \"" + getServiceInfo().getCanonicalId() + "\"}}";

    //for failure case
    //QString jsonData = "{\"what\": \"onStopped\",\"status\": \"failure\", \"clientContext\": \"ctx\",\"error\": {\"canonicalId\" : \"" + getServiceInfo().getCanonicalId() + "\", \"message\": \"Service not stopped\"}}";
    getServiceClient()->broadcast( QString("type"), QString(), jsonData);
  }

void %ProjectName%::receive(const QString& type, const QString& senderName, const QString& string1, const QString& string2)
{
    qDebug() << "%ProjectName%::receive" << type << senderName << string1 << string2;
}

void %ProjectName%::receive(const QString& type, const QString& senderName, const QByteArray& binaryPayload)
{
    Q_UNUSED(type);
    Q_UNUSED(senderName);
    Q_UNUSED(binaryPayload);
}

