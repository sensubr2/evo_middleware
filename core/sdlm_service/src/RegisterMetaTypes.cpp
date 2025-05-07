/*
 * Copyright Synamedia, All rights reserved
 */
#include <QMetaType>
#ifdef EXPORT_ENUMS
#include <QDBusMetaType>
#include <QDBusArgument>
#endif /*EXPORT_ENUMS*/
#include "RegisterMetaTypes.h"
#include "SDLM_Service.h"

#ifdef EXPORT_ENUMS
QDBusArgument &operator<<(QDBusArgument &argument, const SDLM_SERVICE_STATE& source)
{
    argument.beginStructure();
    argument << static_cast<int>(source);
    argument.endStructure();
    return argument;
}

const QDBusArgument &operator>>(const QDBusArgument &argument, SDLM_SERVICE_STATE &dest)
{
    int a;
    argument.beginStructure();
    argument >> a;
    argument.endStructure();

    dest = static_cast<SDLM_SERVICE_STATE>(a);

    return argument;
}
#endif /*EXPORT_ENUMS*/

#ifndef MERGE_CMAF_SERVICES
void registerMetaTypes()
{
    // Register here all your Services
    qRegisterMetaType<SDLM_Service>("SDLM_Service");
    registerSDLMBaseTypes();
}
#endif

void registerSDLMBaseTypes()
{
#ifdef EXPORT_ENUMS
    qRegisterMetaType<SDLM_SERVICE_STATE>("SDLM_SERVICE_STATE");
    qDBusRegisterMetaType<SDLM_SERVICE_STATE>();
#endif /*EXPORT_ENUMS*/
    qRegisterMetaType<StringMap>("QMap<QString,QString>");
    qRegisterMetaType<PackageStatus>("PackageStatus");
}

