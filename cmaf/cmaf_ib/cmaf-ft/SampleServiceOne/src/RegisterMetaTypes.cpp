/*
 * Copyright Synamedia, All rights reserved
 */
#include <QMetaType>

#include "RegisterMetaTypes.h"
#include "SampleServiceOne.h"

void registerMetaTypes()
{
    // Register here all your Services
    qRegisterMetaType<SampleServiceOne>("SampleService");
}

