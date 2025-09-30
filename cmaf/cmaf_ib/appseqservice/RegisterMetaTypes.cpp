/*
 * Copyright Synamedia, All rights reserved
 */
#include <QMetaType>

#include "RegisterMetaTypes.h"
#include "AppSeqService.h"
#include "cmaflogger.h"

void registerMetaTypes()
{
    qDebug() << "registerMetaTypes";
    // Register here all your Services
    qRegisterMetaType<AppSeqService>("AppSeqService");
}

