/*****************************************************************************
*  Copyright (c) 2013  : Cisco Systems.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  QT Browser
*  Task/Module Name    :  QT Browser Script Injection
*  File Name           :  EvoDefaultInjectList.h
*  Author              :  Saravanan KR
*
*  Description         :  Provides infrastructure for other modules to inject
*                         javascript code and objects to webframe
*
******************************************************************************/
#ifndef __EVODEFAULTINJECTLIST_H__
#define __EVODEFAULTINJECTLIST_H__

#include "EvoInjectable.h"

class EvoDefaultInjectList
{
public:
    static void init();
    static bool isDefaultInjectable(const QString& clusterName);
    static EvoInjectable* createInjectable(const QString& clusterName);
};


class EvoFormInjectable : public EvoInjectable
{
    Q_OBJECT

public:
    Q_INVOKABLE EvoFormInjectable();
    Q_INVOKABLE EvoFormInjectable(const EvoFormInjectable& other);
    virtual ~EvoFormInjectable() {};
};

class EvoPluginInjectable : public EvoInjectable
{
    Q_OBJECT

public:
    Q_INVOKABLE EvoPluginInjectable();
    Q_INVOKABLE EvoPluginInjectable(const EvoPluginInjectable& other);
    virtual ~EvoPluginInjectable() {};
};

#endif /* __EVODEFAULTINJECTLIST_H__ */

