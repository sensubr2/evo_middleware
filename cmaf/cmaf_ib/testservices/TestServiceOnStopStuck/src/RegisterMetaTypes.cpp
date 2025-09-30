/*
 * Copyright Synamedia, All rights reserved
 */
#include <QMetaType>

#include "RegisterMetaTypes.h"
#include "TestServiceOnStopStuck.h"

void registerMetaTypes()
{
    // Register here all your Services
    qRegisterMetaType<TestServiceOnStopStuck>("TestServiceOnStopStuck");
}

