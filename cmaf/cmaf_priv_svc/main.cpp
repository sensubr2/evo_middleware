/*
 * Copyright Synamedia, All rights reserved
 */

#include <QCoreApplication>
#include <QDBusConnection>
#include <QDebug>
#include "systemd/sd-daemon.h"
#include "privsvc.h"
#include "privsvc_adaptor.h"
#include "SudoAdaptorImpl.h"

int main(int argc, char *argv[])
{
    QCoreApplication a(argc, argv);

    QDBusConnection conn = QDBusConnection::sessionBus();
    SudoAdaptorImpl *adaptor = new SudoAdaptorImpl(&a);
    new PrivSvcAdaptor(adaptor);

    if(!conn.registerService(PRIV_SVC_DBUS_NAME))
    {
        qDebug() << conn.lastError().message();
        exit(1);
    }
    if(!conn.registerObject(PRIV_SVC_DBUS_PATH, adaptor))
    {
        qDebug() << conn.lastError().message();
        exit(1);
    }

    // notify always, cmaf_priv_svc is enabled only if
    // systemd is enabled
    sd_notify(0, "READY=1");

    return a.exec();
}
