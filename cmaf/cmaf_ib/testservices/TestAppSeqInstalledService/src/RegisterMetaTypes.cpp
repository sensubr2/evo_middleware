/*
 * Copyright Synamedia, All rights reserved
 */
#include <QMetaType>

#include "RegisterMetaTypes.h"
#include "TestAppSeqInstalledService.h"

void registerMetaTypes()
{
    // Register here all your Services
    qRegisterMetaType<TestAppSeqInstalledService>("TestAppSeqInstalledService");
}

