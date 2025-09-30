/*
 * Copyright Synamedia, All rights reserved
 */
#include <QMetaType>

#include "RegisterMetaTypes.h"
#include "SampleServiceTwo.h"

void registerMetaTypes()
{
    // Register here all your Services
    qRegisterMetaType<SampleServiceTwo>("SampleService");
}

