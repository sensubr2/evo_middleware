/*
 * Copyright Synamedia, All rights reserved
 */
#include <QMetaType>

#include "RegisterMetaTypes.h"
#include "DownloadProgressApp.h"

void registerMetaTypes()
{
    // Register here all your Services
    qRegisterMetaType<DownloadProgressApp>("DownloadProgressApp");
}

