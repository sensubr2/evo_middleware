/*
 * Copyright Synamedia, All rights reserved
 */
#include <QMetaType>

#include "RegisterMetaTypes.h"
#include "%ProjectName%.%CppHeaderSuffix%"

void registerMetaTypes()
{
    // Register here all your Services
    qRegisterMetaType<%ProjectName%>("%SERVICEID%");
}
