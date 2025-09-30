/*****************************************************************************
*  Copyright (c) 2014  : Cisco Systems.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems, without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  QT Browser
*  Task/Module Name    :  JSPA
*  File Name           :  EvoAppmgrInjectable.h
*  Author              :  prashanth
*
*  Description         :  JSPA interface for Multi Application Framework
******************************************************************************/
#ifndef _EVOAPPMGRINJECTABLE__
#define _EVOAPPMGRINJECTABLE__ 

#include <QVariant>
#include "EvoInjectable.h"

class EvoAppmgrInjectable : public EvoInjectable
{
    Q_OBJECT

public:
    Q_INVOKABLE EvoAppmgrInjectable();
    Q_INVOKABLE EvoAppmgrInjectable(const EvoAppmgrInjectable& appMgrInjectable);
    virtual ~EvoAppmgrInjectable();

    Q_INVOKABLE void install(const QVariantMap& options = QVariantMap());
    Q_INVOKABLE void list(const QVariantMap& options = QVariantMap());
    Q_INVOKABLE void uninstall(const QVariantMap& options = QVariantMap());
    Q_INVOKABLE void launch(const QVariantMap& options = QVariantMap());
    Q_INVOKABLE void destroy(const QVariantMap& options = QVariantMap());
};

#endif
