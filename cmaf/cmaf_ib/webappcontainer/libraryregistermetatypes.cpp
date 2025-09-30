/*
 * Copyright Synamedia, All rights reserved
 */

#include "libraryregistermetatypes.h"
#include "WebAppContainer.h"

#include <QDebug>

void registerMetaTypes() {
    qDebug() << "registerMetaTypes";
    qRegisterMetaType<WebAppContainer>("webappcontainer");
}
