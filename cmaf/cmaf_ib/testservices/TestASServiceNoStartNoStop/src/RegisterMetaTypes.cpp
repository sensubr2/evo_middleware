/*
 * Copyright Synamedia, All rights reserved
 */
#include <QMetaType>

#include "RegisterMetaTypes.h"
#include "TestASServiceNoStartNoStop.h"

void registerMetaTypes()
{
    // Register here all your Services
    qRegisterMetaType<TestASServiceNoStartNoStop>("TestASServiceNoStartNoStop");
}

