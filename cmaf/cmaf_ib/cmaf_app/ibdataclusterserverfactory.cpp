/*
 * Copyright Synamedia, All rights reserved
 */
#include "ibdataclusterserverfactory.h"
#include "defaultproxytype.h"
#include <QDebug>
#include <QMetaType>
#include "ibdataprovider.h"

#ifndef NO_DBUS_SUPPORT
#include "RemoteDataSourceProxy.h"
#endif
#include "Context.h"
#include "DataSourceManager.h"
#include "cmaf.h"

namespace cmaf_app {

const QString IbDataClusterServerFactory::DATA_PROVIDER = "Data Provider";

IbDataClusterServerFactory::IbDataClusterServerFactory()
{
    registerMetaTypes();
}

IbDataClusterServerFactory::~IbDataClusterServerFactory()
{
}

DataSource* IbDataClusterServerFactory::createDataSource( const DataSourceInfo& dataSourceInfo,
                                                            IDataSourceManager *dataSourceManager)
{
    qDebug() << "IbDataClusterServerFactory::createDataClusterServer" << dataSourceInfo.getCanonicalId();

    QString providerType = dataSourceInfo.getType();
    QString dcProviderId = dataSourceInfo.getCanonicalId();

    qDebug() << "IbDataClusterServerFactory::createDataClusterServer" << dcProviderId;

    DataSource *dataSource = NULL;

#ifndef NO_DBUS_SUPPORT
    if (dcProviderId == "Service_NSM/DataSource") {
        dataSource = new RemoteDataSourceProxy();
    } else if (dcProviderId == "remoteDataSourceProvider/remoteDataSourceProvider") {
        dataSource = new RemoteDataSourceProxy();
    } else if (dcProviderId == "console_proxy/remoteDataSourceClient") {
        dataSource = new RemoteDataSourceProxy();
    } else
#endif
    if ((providerType == cmaf::DefaultProxyType::UNITY_QT) ||
        (providerType == cmaf::DefaultProxyType::VSS_QT)) {
        int qtInternalType = QMetaType::type(dcProviderId.toLatin1().constData());
        if (qtInternalType) {
#if QT_VERSION < 0x050000
            QObject *object = (QObject*)QMetaType::construct(qtInternalType);
#else
            QObject *object = (QObject*)QMetaType::create(qtInternalType);
#endif
            if (object) {
            	dataSource = qobject_cast<cmaf::DataSource*>(object);
            	if (!dataSource) { // !
            		delete object;
            	}
            }
        }
    }

    if (dataSource) {
        dataSource->setContext(new Context(Cmaf::getUiManagerInterface(), Cmaf::getServiceManagerInterface(), dataSourceManager));
    	dataSource->setDataSourceInfo(dataSourceInfo);
    }

    return dataSource;
}

void IbDataClusterServerFactory::registerMetaTypes()
{
    QString dataSourceS = "QT_MULTISCREEN/" + DATA_PROVIDER;

    qRegisterMetaType<IbDataSource>(dataSourceS.toLatin1().constData());
}

} // namespace cmaf_app
