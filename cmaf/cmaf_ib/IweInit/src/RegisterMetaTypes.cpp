/*
 * Copyright Synamedia, All rights reserved
 */
#include <QMetaType>

#include "RegisterMetaTypes.h"
#include "IweInit.h"

void registerMetaTypes()
{
    // Register here all your Services
    // here "browser" refers to Infinite web engine (Blink Browser)
    qRegisterMetaType<IweInit>("browser");
}

