#include "cmaflistener.h"
#include "cmafserviceadaptor.h"
#include "cmafevent.h"

CmafListener::CmafListener(QObject *parent) : QObject(parent)
{
    new CmafServiceAdaptor(this);
    QDBusConnection bus = QDBusConnection::sessionBus();
    bus.registerObject("/com/cisco/vss/TestService", this);
    bus.registerService("com.cisco.vss.TestService");
}

CmafListener *CmafListener::getInstance()
{
    static CmafListener *instance = 0;
    if (instance == 0) {
        instance = new CmafListener();
    }
    return instance;
}

void CmafListener::receive(const QString &senderName, const QString &destinationService,
                           const QString &type, QByteArray binaryPayload)
{
    Q_UNUSED(senderName);
    Q_UNUSED(destinationService);
    Q_UNUSED(type);
    Q_UNUSED(binaryPayload);
}

void CmafListener::receive(const QString &senderName, const QString &destinationService,
                           const QString &type, const QString &string1, const QString &string2)
{
    Q_UNUSED(senderName);
    Q_UNUSED(destinationService);

    qDebug() << "received :""type :" << type << " str1 : " << string1 ;

    emit(onCmafEvent(CmafEvent(type, string1, string2)));
}

