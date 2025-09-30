/*
 * Copyright Synamedia, All rights reserved
 */

#include "ibappproxyfactory.h"

#include "UserInterface.h"
#include "PackageInfo.h"
#include "UserInterfaceInfo.h"

#include "Context.h"
#include "defaultproxytype.h"

#ifdef WEBENGINE_ENABLED
#include "WebUserInterface.h"
#endif

#ifndef NO_DBUS_SUPPORT
#include "remoteappproxy.h"
#endif

#include <QDebug>
#include "cmaflogger.h"

using namespace cmaf;


const QString IbAppProxyFactory::WEBURL_PROXY      = "WebUrlApp";

#ifdef WEBENGINE_ENABLED
void IbAppProxyFactory::registerMetaTypes()
{

    qRegisterMetaType<cmaf::WebUserInterface>(cmaf::DefaultProxyType::UNITY_WEB.toLatin1().constData());
    qRegisterMetaType<cmaf::WebUserInterface>(cmaf::DefaultProxyType::VSS_WEB.toLatin1().constData());
}
#endif

cmaf::UserInterface* IbAppProxyFactory::createUserInterface(const UserInterfaceInfo &uiInfo, IUserInterfaceManager *uiManager)
{
    QString canonicalId = uiInfo.getCanonicalId();
    QString proxyType = uiInfo.getType();
    QString proxyId = uiInfo.getId();
    QString packageId = uiInfo.getPackageId();

    qDebug() << "IbAppProxyFactory::canonical id: " << canonicalId << " type: " << proxyType;

    cmaf::UserInterface *ui = NULL;


    if ((proxyType == cmaf::DefaultProxyType::UNITY_WEB) ||
        (proxyType == cmaf::DefaultProxyType::VSS_WEB)
        #ifdef COBALT
        || (proxyType == cmaf::DefaultProxyType::VSS_COBALT)
        #endif
        ) {
#ifdef WEBENGINE_ENABLED
        qDebug() << "IbAppProxyFactory::createAppProxy UNITY_WEB proxyId" << proxyId << "packageId" << packageId;

        // Check if we are launching from the -web_url cli argument
        if ((proxyId == "UnityWebAppProxy") && (packageId == WEBURL_PROXY))
        {
            qDebug() << "Detected -web_url argument";
            ui = createAppProxyUsingRegisteredType(proxyType, uiInfo, uiManager);
        }
        else
        {
            ui = new RemoteAppProxy();
            if (ui) {
                ui->setContext(new Context(uiManager, NULL, NULL));
                ui->setUserInterfaceInfo(uiInfo);
            }
        }
#else
	qWarning() << "Cmaf built without Webkit dependency. Can't create a WebUI for proxyId" << proxyId << " and packageId" << packageId;
	return NULL;
#endif
    } else if ((proxyType == cmaf::DefaultProxyType::UNITY_QT) ||
               (proxyType == cmaf::DefaultProxyType::VSS_QT) ||
               (proxyType == cmaf::DefaultProxyType::UNITY_QML) ||
               (proxyType == cmaf::DefaultProxyType::VSS_QML) ||
               (proxyType == cmaf::DefaultProxyType::VSS_IBJVM) ||
               (proxyType == cmaf::DefaultProxyType::VSS_PRE_INTEGRATED_OTT)) {
        qDebug() << "It's a" << proxyType  << "APP";
//        ui = createAppProxyUsingRegisteredType(canonicalId, uiInfo, uiManager);
        ui = new RemoteAppProxy();
        if (ui) {
            ui->setContext(new Context(uiManager, NULL, NULL));
            ui->setUserInterfaceInfo(uiInfo);
        }
    } else if ((proxyType == cmaf::DefaultProxyType::UNITY_QML) ||
                (proxyType == cmaf::DefaultProxyType::VSS_QML)) {
    }

    return ui;
}

cmaf::UserInterface* IbAppProxyFactory::createAppProxyUsingRegisteredType(const QString& type, const UserInterfaceInfo &uiInfo, IUserInterfaceManager *uiManager)
{
    cmaf::UserInterface *ui = NULL;

    int qtInternalType = QMetaType::type(type.toLatin1().constData());
    if (qtInternalType) {
        qDebug() << "TYPE REGISTERED WITH ? " << type << " internal " << qtInternalType;
#if QT_VERSION < 0x050000
        QObject *object = (QObject*)QMetaType::construct(qtInternalType);
#else
        QObject *object = (QObject*)QMetaType::create(qtInternalType);
#endif
        if (object) {
            ui = qobject_cast<cmaf::UserInterface*>(object);
            if (!ui) { // !
                delete object;
            }
        }
    }

    if (!ui) { // !
        qWarning() << "impossible to create a valid UserInterface for" << uiInfo.getCanonicalId();
    }
    else {
        ui->setContext(new Context(uiManager, NULL, NULL));
        ui->setUserInterfaceInfo(uiInfo);
    }

    return ui;
}
