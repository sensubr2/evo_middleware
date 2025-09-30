/*
 * Copyright Synamedia, All rights reserved
 */


#ifndef IBSERVICEPROXYFACTORY_H
#define IBSERVICEPROXYFACTORY_H

#include <ServiceProxyFactory.h>

namespace cmaf {
class Service;
}

using namespace cmaf;

namespace cmaf_app {

class IbServiceProxyFactory : public ServiceProxyFactory
{
public:
    static const QString TEST_SERVICE;

   IbServiceProxyFactory();

    Service* createServiceProxy(const ServiceInfo& serviceInfo, IServiceManager *serviceProxyManager);

private:
    static void registerMetaTypes();
};

} // namespace cmaf_app

#endif //IbServiceProxyFactory_H
