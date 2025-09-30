/*
 * Copyright Synamedia, All rights reserved
 */

#ifndef IBDATACLUSTERSERVERFACTORY_H
#define IBDATACLUSTERSERVERFACTORY_H

#include "DataSource.h"
#include "DataSourceInfo.h"
#include "DataSourceFactory.h"
#include "DataSourceManager.h"

using namespace cmaf;

namespace cmaf_app {

class IbDataClusterServerFactory : public DataSourceFactory
{
public:
    static const QString DATA_PROVIDER;
    static const QString WEB_DATA_PROVIDER;

    IbDataClusterServerFactory();
    virtual ~IbDataClusterServerFactory();

    virtual cmaf::DataSource* createDataSource(const DataSourceInfo& dataSourceInfo,
                                                 IDataSourceManager *dataSourceManager);
private:
    static void registerMetaTypes();

};

} // namespace cmaf_app

#endif // IbDataClusterServerFactory_H
