/**
 * The Class CmafListener impliments the slot and the interface used to interact with the QDbus
 * that are exposed on QDbus.
 */

#ifndef CMAFLISTENER_H
#define CMAFLISTENER_H

#include <QObject>
#include "cmafevent.h"

class CmafListener : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "com.cisco.vss")

public:
    static CmafListener *getInstance();

signals:
    void onCmafEvent(CmafEvent event);

public slots:
    void receive(const QString &senderName, const QString &destinationService, const QString &type,
                 QByteArray binaryPayload);
    void receive(const QString &senderName, const QString &destinationService, const QString &type,
                 const QString &string1 = QString(), const QString &string2 = QString());

private:
    explicit CmafListener(QObject *parent = 0);
};

#endif // CMAFLISTENER_H
