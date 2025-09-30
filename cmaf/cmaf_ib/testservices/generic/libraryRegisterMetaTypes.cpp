#include "libraryRegisterMetaTypes.h"

#include "genericdatasource.h"
#include "genericservice.h"

#include <QDebug>

void registerMetaTypes() {
    qDebug() << "registerMetaTypes";
    qRegisterMetaType<GenericDataSource>("GenericDataSource");
    qRegisterMetaType<GenericService>("GenericService");
}
