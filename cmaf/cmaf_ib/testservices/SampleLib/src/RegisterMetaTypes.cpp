/*
 * Copyright Synamedia, All rights reserved
 */
#include <QMetaType>

#include "RegisterMetaTypes.h"
#include "SampleLib.h"

void registerMetaTypes()
{
    // Register here all your Services
    qRegisterMetaType<SampleLib>("SampleLibSid");
}

