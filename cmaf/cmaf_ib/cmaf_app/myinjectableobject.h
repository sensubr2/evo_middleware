/*
 * Copyright Synamedia, All rights reserved
 */

#ifndef MYINJECTABLEOBJECT_H
#define MYINJECTABLEOBJECT_H

#include "AbstractInjectable.h"

#include <QString>

class MyInjectableObject : public AbstractInjectable
{
    Q_OBJECT

public:
    Q_INVOKABLE MyInjectableObject();
    virtual ~MyInjectableObject();

public slots:
    QString getPortalList();
};

#endif // MYINJECTABLEOBJECT_H
