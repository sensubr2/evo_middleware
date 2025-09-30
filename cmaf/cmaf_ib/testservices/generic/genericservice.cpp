#include "genericservice.h"
#include "ServiceClient.h"

#include <QDBusInterface>
#include <QDBusPendingCall>

using namespace cmaf;

GenericService::GenericService()
    : cmaf::Service(), m_timer(new QTimer(this)), m_timeoutCount(0), m_timer1(new QTimer(this))
{

}

GenericService::GenericService(const GenericService& other)
    : cmaf::Service(other), m_timer(new QTimer(this)), m_timeoutCount(0), m_timer1(new QTimer(this))
{
}

GenericService::~GenericService()
{
    delete m_timer;
    delete m_timer1;
}

void GenericService::onStart() {
    qDebug() << "GenericService, GenericService::onStart";
    ServiceInfo si = getServiceInfo();
    QString jsonData = "{\"what\": \"onStarted\",\"status\": \"success\",\"clientContext\": \"ctx\", \"payload\": {\"canonicalId\" : \"" + si.getCanonicalId() + "\"}}";
    getServiceClient()->broadcast( QString("type"), QString(), jsonData);

    toto();

    connect(m_timer, SIGNAL(timeout()), this, SLOT(stopUI()));
    m_timer->start(10000);

}

void GenericService::onStop() {
    qDebug() << "GenericService, GenericService::onStop";
    m_timer->stop();
    m_timer1->stop();
    disconnect(m_timer, SIGNAL(timeout()), this, SLOT(stopUI()));
    disconnect(m_timer1, SIGNAL(timeout()), this, SLOT(stopService()));
    QString jsonData = "{\"what\": \"onStopped\",\"status\": \"success\", \"clientContext\": \"ctx\", \"payload\": {\"canonicalId\" : \""
            + getServiceInfo().getCanonicalId() + "\"}}";
    getServiceClient()->broadcast( QString("type"), QString(), jsonData);
}

void GenericService::receive(const QString& type, const QString& senderName, const QString& string1, const QString& string2)
{
    qDebug() << "GenericService::receive" << type << senderName << string1 << string2;
}

void GenericService::receive(const QString& type, const QString& senderName, const QByteArray& binaryPayload)
{
    Q_UNUSED(type);
    Q_UNUSED(senderName);
    Q_UNUSED(binaryPayload);
}

void GenericService::toto()
{
    // add switch for different manual test
#ifdef false
    m_timeoutCount++;
    QString count = QString::number(m_timeoutCount);

    qDebug() << "GenericService::timeout()";

    getServiceClient()->send("InternalService", "type", "string1 content", count);

    if (m_timeoutCount % 10 == 0) {
        getServiceClient()->broadcast("typeBroadcast", "string1 contentBroadcast", "string2 contentBroadcast");
    } else {
        qDebug() << "GenericService::timeout() is not a multiple of 10 don't use broadcast";
    }
#else

    // Sample call to a UI proxy residing in the same package
    QDBusInterface interface("com.cisco.cmaf.appproxymanager", "/appproxymanager", "com.cisco.cmaf.appproxymanager");
    interface.asyncCall("start", "Generic/BpaUi");

#endif
}


void GenericService::stopUI()
{
   m_timer->stop();

   // Sample call to a UI proxy residing in the same package
   QDBusInterface interface("com.cisco.cmaf.appproxymanager", "/appproxymanager", "com.cisco.cmaf.appproxymanager");
   interface.asyncCall("destroy", "Generic/GenericService","Generic/BpaUi");

   connect(m_timer1, SIGNAL(timeout()), this, SLOT(stopService()));
   m_timer1->start(3000);

}

void GenericService::stopService()
{
    m_timer1->stop();

    // ask CMAF to kill us
    getServiceClient()->stopService(getServiceInfo().getCanonicalId());
}
