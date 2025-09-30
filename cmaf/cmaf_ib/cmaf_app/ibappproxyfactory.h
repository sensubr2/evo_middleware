/*
 * Copyright Synamedia, All rights reserved
 */

#ifndef CMAFAPPPROXYFACTORY_H
#define CMAFAPPPROXYFACTORY_H

#include "UserInterfaceFactory.h"

#include <QString>

namespace cmaf {
class UserInterface;
class PackageInfo;
class UserInterfaceInfo;
}

class IbAppProxyFactory : public cmaf::UserInterfaceFactory
{
public:
    virtual cmaf::UserInterface* createUserInterface(const cmaf::UserInterfaceInfo & uiInfo, cmaf::IUserInterfaceManager *uiManager);

    cmaf::UserInterface* createAppProxyUsingRegisteredType(const QString& type, const cmaf::UserInterfaceInfo &uiInfo, cmaf::IUserInterfaceManager *uiManager);

#ifdef WEBENGINE_ENABLED
    static void registerMetaTypes();
#endif

    static const QString WEBURL_PROXY;
};

#endif // CMAFAPPPROXYFACTORY_H
