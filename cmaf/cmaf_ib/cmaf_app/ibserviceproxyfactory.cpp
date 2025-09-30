/*
 * Copyright Synamedia, All rights reserved
 */


#include <QDebug>

#include "ibserviceproxyfactory.h"
#include "ibservice.h"
#include "Context.h"
#include "defaultproxytype.h"
#include "cmaf.h"
#ifndef NO_DBUS_SUPPORT
#include "RemoteServiceProxy.h"
#include "PackageManagerService.h"
#include <QDBusConnection>
#include "ServiceAdaptor.h"
#include "ServiceProxyManagerDBusInterface.h"
#endif

#include "ServiceProxyManagerDBusInterface.h"

namespace cmaf_app {

const QString IbServiceProxyFactory::TEST_SERVICE = "TestService";

const QString PACKAGE_MANAGER_SERVICE_DBUS_NAME = "com.cisco.vss.packageManager";
const QString PACKAGE_MANAGER_SERVICE_PATH = "/com/cisco/vss/packageManager";
const QString DBUS_INTERFACE_NAME = "com.cisco.vss";
const QString CMAF_RECEIVE_METHOD = "receive";

IbServiceProxyFactory::IbServiceProxyFactory()
{
    registerMetaTypes();
}

Service* IbServiceProxyFactory::createServiceProxy(const ServiceInfo& serviceInfo, IServiceManager *serviceProxyManager)
{
    qDebug() << "TestServiceProxyFactory::createServiceProxy" << serviceInfo.getCanonicalId();

    Service* service = NULL;

    if (serviceInfo.getCanonicalId() == "QT_MULTISCREEN/TestService") {
        service = new IbService();
        service->setContext(new Context(Cmaf::getUiManagerInterface(), serviceProxyManager, Cmaf::getDataSourceManagerInterface()));
    	service->setServiceInfo(serviceInfo);
#ifndef NO_DBUS_SUPPORT
    } else if(serviceInfo.getCanonicalId() == "com.cisco.vss.packageManager/PackageManager") {
        service = new PackageManagerService();

        new ServiceAdaptor(service);

        QDBusConnection connection = QDBusConnection::sessionBus();

        if (connection.registerService(cmaf_app::PACKAGE_MANAGER_SERVICE_DBUS_NAME)) {

            connection.connect("", "", cmaf_app::DBUS_INTERFACE_NAME, cmaf_app::CMAF_RECEIVE_METHOD, service, SLOT(receive(QString, QString, QString, QString)));
            connection.connect("", "", cmaf_app::DBUS_INTERFACE_NAME, cmaf_app::CMAF_RECEIVE_METHOD, service, SLOT(receive(QString, QString, QByteArray)));

            if (connection.registerObject(cmaf_app::PACKAGE_MANAGER_SERVICE_PATH, service)) {
                service->setContext(new Context(Cmaf::getUiManagerInterface(), Cmaf::getServiceManagerInterface(), Cmaf::getDataSourceManagerInterface()));
                service->setServiceInfo(serviceInfo);
            } else {
                qCritical() << "Cannot register object " << cmaf_app::PACKAGE_MANAGER_SERVICE_PATH;
            }
        } else {
            qCritical() << "Cannot register service " << cmaf_app::PACKAGE_MANAGER_SERVICE_DBUS_NAME;
        }

    } else if ((serviceInfo.getType() == DefaultProxyType::UNITY_QT) ||
               (serviceInfo.getType() == DefaultProxyType::VSS_QT)) {
        service = new RemoteServiceProxy();
        service->setContext(new Context(Cmaf::getUiManagerInterface(), serviceProxyManager, Cmaf::getDataSourceManagerInterface()));
        service->setServiceInfo(serviceInfo);
#endif
    }

    return service;
}

void IbServiceProxyFactory::registerMetaTypes()
{
    QString testServiceS = "QT_MULTISCREEN/" + TEST_SERVICE;

    qRegisterMetaType<IbService>(testServiceS.toLatin1().constData());
}

} // namespace cmaf_app
